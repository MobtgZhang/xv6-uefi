# xv6-uefi

xv6-uefi is a teaching operating system that boots through UEFI. Six 64-bit ports share the xv6 process, virtual memory, system call, and file system code. Each port runs on a single QEMU CPU with a serial console. The system disk contains an xv6 root file system and a small FAT32 volume for hands-on exercises.

| `ARCH` | QEMU machine | Default compiler prefix | Firmware | Root disk transport |
| --- | --- | --- | --- | --- |
| `x86_64` (default) | `pc` | Native GCC | OVMF | VirtIO PCI |
| `aarch64` | `virt` with GICv2 | `aarch64-linux-gnu-` | EDK II | VirtIO MMIO |
| `riscv64` | `virt` | `riscv64-linux-gnu-` | OpenSBI and EDK II | VirtIO MMIO |
| `loong64` | `virt` | `loongarch64-linux-gnu-` | EDK II | VirtIO PCI |
| `mips64el` | `loongson3-virt` | `mips64el-linux-gnuabi64-` | Loongson community UEFI | VirtIO PCI |
| `sw64` | `core4` with TCG | `sw_64-sunway-linux-gnu-` | `c4-uefi-bios-sw` | VirtIO PCI |

## Build and Run

Install GNU Make, a native C compiler, GCC and binutils for the target, Perl, Python 3, and `mkfs.fat` from dosfstools. To boot the result, install the QEMU system emulator for your target. LoongArch uses `qemu-system-loongarch64`. All other targets use `qemu-system-<ARCH>`.

```bash
make ARCH=x86_64 info
make ARCH=x86_64 firmware
make -j ARCH=x86_64 run
```

`info` prints the selected compiler, emulator, and firmware path. You can override `CROSS_COMPILE`, `QEMU`, `FIRMWARE`, and `FIRMWARE_VARS` on the `make` command line as needed. For example, use `CROSS_COMPILE=x86_64-linux-gnu-` to cross-compile the x86-64 port.

| `ARCH` | Default `FIRMWARE` | Default `FIRMWARE_VARS` |
| --- | --- | --- |
| `x86_64` | `/usr/share/qemu/OVMF.fd` | |
| `aarch64` | `/usr/share/qemu-efi-aarch64/QEMU_EFI.fd` | |
| `riscv64` | `/usr/share/qemu-efi-riscv64/RISCV_VIRT_CODE.fd` | `/usr/share/qemu-efi-riscv64/RISCV_VIRT_VARS.fd` |
| `loong64` | `/usr/share/qemu-efi-loongarch64/QEMU_EFI.fd` | `/usr/share/qemu-efi-loongarch64/QEMU_VARS.fd` |
| `mips64el` | `build/mips64el/bios_loongson3.bin` | |
| `sw64` | `share/qemu/c4-uefi-bios-sw` under the QEMU installation prefix | |

MIPS64EL uses the N64 ABI. The `firmware` target uses `curl` to download `uefi/loongson3-virt/bios_loongson3.bin` from the pinned commit `10b1d147c08812843b2053fa214a7b73b44a8c3a` and verifies it with `sha256sum`. If you already have the firmware, pass `FIRMWARE=/path/to/bios_loongson3.bin` to `make run`. The generated `startup.nsh` starts `BOOTMIPS64.EFI` from the UEFI shell. See the [Loongson community firmware repository](https://github.com/loongson-community/firmware-nonfree/tree/main/uefi).

```bash
make ARCH=mips64el firmware
make -j ARCH=mips64el run
```

For SW64, put the cross-toolchain and UEFI-capable QEMU on `PATH`. If the firmware is installed separately, set `FIRMWARE` to the full path to `c4-uefi-bios-sw`.

```bash
make ARCH=sw64 info
make ARCH=sw64 firmware
make -j ARCH=sw64 run
```

The build puts the EFI application and `kernel.elf` in `build/<ARCH>/esp/` and the kernel with debug symbols in `build/<ARCH>/kernel/kernel.elf`. The build also creates `build/<ARCH>/fs.img` and uses it as the writable system disk. Rebuilding `fs.img` replaces its contents, including any files created in the guest. Press `Ctrl-A`, then `X`, to exit QEMU from the host terminal.

## Using the Shell

The serial shell starts in `/root` with the prompt `root@xv6:~$`. After `cd /tmp`, the prompt becomes `root@xv6:/tmp$`.

| Path | Contents |
| --- | --- |
| `/bin` | Shell and user commands |
| `/sbin` | The `init` program |
| `/dev` | The console device |
| `/etc` | A copy of the project README |
| `/root` | The root user's home directory |
| `/tmp` | Space for temporary files |
| `/tests` | Guest tests and stress programs |
| `/fat` | The FAT32 demo volume |

```sh
help
ls /
export LESSON=hello
echo "$LESSON" | wc
cd /tmp; pwd
```

`help` lists built-ins and installed commands. `env` prints the environment. `export` and `unset` update the current shell's environment, which child processes inherit. The shell searches `PATH` for commands. Single quotes preserve literal text, and double quotes allow variable expansion.

`clear` clears the serial terminal. `reboot` restarts the VM after waiting for the xv6 journal to commit. `halt` and `shutdown` both wait for the journal and power off the VM.

## FAT32

`/fat` mounts a 64 MiB FAT32 volume at a 2 MiB offset in `fs.img`. The volume supports creating, reading, overwriting, appending to, truncating, and deleting files. You can also create directories and remove empty directories.

```sh
mkdir /fat/demo
cd /fat/demo
touch note.txt
echo first > note.txt
echo revised > note.txt
echo appended >> note.txt
cat NOTE.TXT
rm note.txt
cd ..; rmdir demo
```

Names are case-insensitive and follow the 8.3 format. Long filenames, hard links, and journaling are outside the scope of this FAT32 implementation. Close files and release any working-directory references before removing those entries. The xv6 journaled file system manages the system root and installed programs.

## Testing

| Target | What it checks |
| --- | --- |
| `check` | UEFI boot, shell pipelines, and `usertests -q` |
| `check-full` | The full `usertests` suite, including disk space, inode, and memory stress tests |
| `check-recovery` | Journal replay and reclamation of unlinked file and directory inodes after an unclean shutdown |
| `check-fat32` | File I/O across clusters, directory growth, deletion, and persistence across reboot |
| `check-power` | Shell prompt, screen clearing, reboot, power-off, and file persistence |

The first two targets use a disk snapshot. The remaining targets use a temporary copy of the system disk.

```bash
make ARCH=x86_64 check
make ARCH=riscv64 check-full
make ARCH=x86_64 check-recovery
make ARCH=sw64 check-fat32
make ARCH=sw64 check-power
```

The SW64 port boots to the shell and runs the FAT32 demo under QEMU 8.2.0 Core4 TCG. In that emulator, the high-address direct map bypasses user-mode permission checks. This causes the `kernmem` test to fail in `check` and `check-full`. Use this SW64 configuration only with trusted teaching programs.

## Source Guide

The UEFI application loads the kernel ELF segments, zeroes BSS, reserves a 128 MiB page arena, and exits boot services. The kernel then follows the xv6 startup path.

```text
_entry → kmain → userinit → scheduler → forkret
       → mount the root file system and replay the journal
       → exec("/sbin/init") → open the console → fork and exec("/bin/sh")
```

| Topic | Where to start | What to follow |
| --- | --- | --- |
| Boot | `src/boot/elf_loader.c`, `src/kernel/main.c` | ELF loading, the UEFI handoff, and kernel initialization |
| Processes and scheduling | `src/kernel/proc/proc.c` | `fork`, `scheduler`, `swtch`, timer-driven `yield`, and `wait` |
| Virtual memory | `src/kernel/mm/`, `src/kernel/proc/exec.c` | ELF segments, the user stack and guard page, and `copyin` and `copyout` |
| System calls | `src/user/usys.pl`, `src/kernel/arch/<ARCH>/trap.c`, `src/kernel/proc/syscall.c` | User stubs, trap entry, and kernel dispatch |
| File systems | `src/kernel/fs/{fs,bio,log,fat32}.c` | Path lookup, inodes, the block cache, the xv6 journal, and FAT32 cluster chains |
| Shell | `src/user/{init,sh}.c` | Shell startup, command execution, redirection, and pipelines |

Shared kernel code lives in `src/kernel/{proc,mm,fs,drivers,lib}/`. The per-port entry code, trap handlers, context switches, timers, and page table setup live in `src/kernel/arch/<ARCH>/`, with register interfaces in `src/include/arch/`.

RISC-V retains the xv6 Sv39 page tables and trampoline. MIPS64EL refills the TLB in software from its CP0 exception handlers. LoongArch sets up direct-mapped windows and a TLB refill entry. x86-64 and AArch64 use hardware page table walks. SW64 Core4 uses 8 KiB pages, four-level page tables, and HMcode trap entry and return. Physical boards, multiple CPUs, and floating-point context switching are outside the scope of this demonstration.

The kernel and user programs use MIT's [xv6-riscv at `fa2ddcb`](https://github.com/mit-pdos/xv6-riscv/tree/fa2ddcb7ca87a77af579380a6eafd5aff163b44f) as a baseline and draw on the x86 implementation in [xv6-public at `eeb7b41`](https://github.com/mit-pdos/xv6-public/tree/eeb7b415dbcb12cc362d0783e41c3d1f44066b17).

## License

This project is distributed under the MIT License. Imported xv6 code retains the upstream notices in `src/LICENSE.xv6`. External firmware is subject to the terms of its own repository.
