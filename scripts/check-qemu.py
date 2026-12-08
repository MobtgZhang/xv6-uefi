import argparse
from contextlib import contextmanager
from pathlib import Path
import re
import selectors
import shutil
import struct
import subprocess
import sys
import tempfile
import time


PROMPT = rb'root@xv6:[~/][^\r\n]*\$ '
HOME_PROMPT = b'root@xv6:~$ '
SHELL = rb'init: starting sh\r?\n' + re.escape(HOME_PROMPT)
FAILURE = rb'(?P<failure>SOME TESTS FAILED|panic:)'
BLOCK_SIZE = 1024


@contextmanager
def boot(command):
    with subprocess.Popen(command, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT) as guest, selectors.DefaultSelector() as events:
        events.register(guest.stdout, selectors.EVENT_READ)
        pending = bytearray()

        def expect(pattern, timeout=20):
            deadline = time.monotonic() + timeout
            while True:
                match = re.search(pattern + b'|' + FAILURE, bytes(pending))
                if match:
                    if match.group('failure'):
                        raise RuntimeError('xv6 reported a test failure')
                    del pending[:match.end()]
                    return match
                remaining = deadline - time.monotonic()
                if remaining <= 0 or not events.select(remaining):
                    raise RuntimeError(f'timed out waiting for {pattern!r}')
                chunk = guest.stdout.read1(4096)
                if not chunk:
                    raise RuntimeError('QEMU exited before the test completed')
                sys.stdout.buffer.write(chunk)
                sys.stdout.buffer.flush()
                pending.extend(chunk)

        def send(line):
            guest.stdin.write(line + b'\n')
            guest.stdin.flush()

        try:
            yield expect, send, guest
        finally:
            if guest.poll() is None:
                guest.terminate()
            try:
                guest.wait(timeout=5)
            except subprocess.TimeoutExpired:
                guest.kill()


def check(command, full):
    with boot(command) as (expect, send, _):
        expect(SHELL, 90)
        shell_command(expect, send, b'help', rb'Built-ins: help, cd')
        shell_command(expect, send, b'ls /', rb'\r?\nfat +1 ')
        shell_command(expect, send, b'export XV6=works; env | grep XV6', rb'\r?\nXV6=works\r?\n')
        shell_command(expect, send, b'''echo "a | $XV6" '$XV6' \\>''',
                      rb'\r?\na \| works \$XV6 >\r?\n')
        shell_command(expect, send, b'echo "unfinished', rb'sh: unterminated quote or escape')
        shell_command(expect, send, b'cd /tmp; echo ${XV6}; pwd', rb'\r?\nworks\r?\n/tmp\r?\n')
        shell_command(expect, send, b'(cd /; pwd); pwd', rb'\r?\n/\r?\n/tmp\r?\n')
        shell_command(expect, send, b'echo >', rb'sh: missing file for redirection')
        shell_command(expect, send, b'echo xv6-check | wc', rb'1 1 10 *\r?\n')
        send(b'/tests/usertests' + (b'' if full else b' -q'))
        expect(rb'ALL TESTS PASSED', 900 if full else 300)
        expect(PROMPT)


def shell_command(expect, send, command, output=None, prompt=PROMPT):
    send(command)
    expect(re.escape(command) + rb'\r?\n')
    result = expect(rb'[\s\S]*?' + prompt)
    if output is not None:
        if not re.search(output, b'\n' + result.group()):
            raise RuntimeError(f'{command!r} did not produce {output!r}')
    elif b'\n' in result.group():
        raise RuntimeError(f'{command!r} unexpectedly produced output')


def copy_root_disk(command, image, disk):
    drive = f'file={image}'
    copied = [arg.replace(drive, f'file={disk},cache=directsync') for arg in command]
    if copied == command:
        raise RuntimeError('QEMU command is missing the root disk')
    shutil.copyfile(image, disk)
    return copied


def check_power(command, image):
    with tempfile.TemporaryDirectory(prefix='xv6-power-') as tmp:
        persistent = copy_root_disk(command, image, Path(tmp) / 'fs.img')
        with boot(persistent) as (expect, send, guest):
            expect(SHELL, 90)
            shell_command(expect, send, b'help', rb'Commands: .*clear .*halt .*reboot .*shutdown ')
            shell_command(expect, send, b'mkdir /root/demo; cd demo',
                          prompt=re.escape(b'root@xv6:~/demo$ '))
            shell_command(expect, send, b'cd /tmp', prompt=re.escape(b'root@xv6:/tmp$ '))
            shell_command(expect, send, b'cd', prompt=re.escape(HOME_PROMPT))
            shell_command(expect, send, b'clear', re.escape(b'\x1b[2J\x1b[H' + HOME_PROMPT))
            shell_command(expect, send, b'reboot extra', rb'usage: reboot\r?\n')
            shell_command(expect, send, b'echo rebooted > /root/power.txt')
            send(b'reboot')
            expect(rb'reboot\r?\n')
            expect(SHELL, 90)
            shell_command(expect, send, b'cat /root/power.txt', rb'\r?\nrebooted\r?\n')
            shell_command(expect, send, b'echo poweredoff > /fat/power.txt')
            send(b'shutdown')
            expect(rb'shutdown\r?\n')
            if guest.wait(timeout=20) != 0:
                raise RuntimeError('QEMU reported an error on shutdown')
        with boot(persistent) as (expect, send, guest):
            expect(SHELL, 90)
            shell_command(expect, send, b'cat /fat/power.txt', rb'\r?\npoweredoff\r?\n')
            send(b'/bin/halt')
            expect(rb'/bin/halt\r?\n')
            if guest.wait(timeout=20) != 0:
                raise RuntimeError('QEMU reported an error on halt')
        print('POWER TESTS PASSED')


def check_fat32(command, image):
    with tempfile.TemporaryDirectory(prefix='xv6-fat32-') as tmp:
        disk = Path(tmp) / 'fs.img'
        persistent = copy_root_disk(command, image, disk)
        with boot(persistent) as (expect, send, _):
            expect(SHELL, 90)
            shell_command(expect, send, b'mkdir /fat/demo')
            shell_command(expect, send, b'cd /fat/DEMO')
            shell_command(expect, send, b'touch note.txt')
            shell_command(expect, send, b'echo old > note.txt')
            shell_command(expect, send, b'echo revised > note.txt; echo appended >> note.txt')
            shell_command(expect, send, b'cat NOTE.TXT', rb'\r?\nrevised\r?\nappended\r?\n')
            shell_command(expect, send, b'cat /etc/README > big.txt')
            shell_command(expect, send, b'wc < big.txt', rb'\r?\n\d+ \d+ [1-9]\d{3,}')
            for index in range(17):
                shell_command(expect, send, f'touch item{index}'.encode())
            shell_command(expect, send, b'ls .', rb'\r?\nITEM16 +2 \d+ 0\r?\n')
            shell_command(expect, send, b'cd ..; rmdir demo', rb'rmdir: cannot remove demo')
        with boot(persistent) as (expect, send, _):
            expect(SHELL, 90)
            shell_command(expect, send, b'cat /fat/demo/note.txt', rb'\r?\nrevised\r?\nappended\r?\n')
            shell_command(expect, send, b'cd /fat/demo')
            shell_command(expect, send, b'ls .', rb'\r?\nITEM16 +2 \d+ 0\r?\n')
            shell_command(expect, send, b'rm note.txt big.txt')
            items = b' '.join(f'item{index}'.encode() for index in range(17))
            shell_command(expect, send, b'rm ' + items)
            shell_command(expect, send, b'cd ..; rmdir demo')
            shell_command(expect, send, b'cat demo/note.txt', rb'cat: cannot open demo/note.txt')
            shell_command(expect, send, b'mkdir demo; rmdir demo')
        print('FAT32 TESTS PASSED')


def check_recovery(command, image):
    with tempfile.TemporaryDirectory(prefix='xv6-recovery-') as tmp:
        disk = Path(tmp) / 'fs.img'
        recovery = copy_root_disk(command, image, disk)
        payload = b'xv6 journal replay\n'.ljust(BLOCK_SIZE, b'\0')
        with disk.open('r+b') as fs:
            fs.seek(BLOCK_SIZE)
            magic, _, _, _, _, start = struct.unpack('<6I', fs.read(24))
            if magic != 0x10203040:
                raise RuntimeError('invalid xv6 file-system image')
            fs.seek(start * BLOCK_SIZE)
            fs.write(struct.pack('<II', 1, 0).ljust(BLOCK_SIZE, b'\0'))
            fs.write(payload)
        with boot(recovery) as (expect, _, __):
            expect(rb'recovering tail 0 dst 0\r?\n', 90)
            expect(SHELL)
        with disk.open('rb') as fs:
            if fs.read(BLOCK_SIZE) != payload:
                raise RuntimeError('log replay did not install the committed block')
            fs.seek(start * BLOCK_SIZE)
            if fs.read(4) != bytes(4):
                raise RuntimeError('log replay did not clear the committed header')

        for program in (b'forphan', b'dorphan'):
            shutil.copyfile(image, disk)
            with boot(recovery) as (expect, send, guest):
                expect(SHELL, 90)
                send(b'/tests/' + program)
                expect(rb'wait for kill and reclaim[^\n]*\n')
                guest.kill()
            with boot(recovery) as (expect, _, __):
                expect(rb'ireclaim: orphaned inode [0-9]+\r?\n', 90)
                expect(SHELL)
        print('RECOVERY TESTS PASSED')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--full', action='store_true')
    parser.add_argument('--recovery-image', type=Path)
    parser.add_argument('--fat32-image', type=Path)
    parser.add_argument('--power-image', type=Path)
    parser.add_argument('command', nargs=argparse.REMAINDER)
    options = parser.parse_args()
    if options.recovery_image:
        check_recovery(options.command, options.recovery_image)
    elif options.fat32_image:
        check_fat32(options.command, options.fat32_image)
    elif options.power_image:
        check_power(options.command, options.power_image)
    else:
        check(options.command, options.full)
