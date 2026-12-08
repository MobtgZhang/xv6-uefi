import pathlib
import struct
import sys


def efi_image(machine, payload):
    alignment = 4096
    raw_size = (len(payload) + alignment - 1) & -alignment
    header = bytearray(alignment)
    header[:2] = b'MZ'
    struct.pack_into('<I', header, 0x3c, 0x40)
    header[0x40:0x44] = b'PE\0\0'
    struct.pack_into('<HHIIIHH', header, 0x44, machine, 1, 0, 0, 0, 240, 0x22)
    opt = 0x58
    struct.pack_into('<HBBIIIIIQII', header, opt, 0x20b, 0, 0, raw_size, 0,
                     0, alignment, alignment, 0, alignment, alignment)
    struct.pack_into('<IIIHH', header, opt + 56, alignment + raw_size,
                     alignment, 0, 10, 0)
    struct.pack_into('<I', header, opt + 108, 16)
    struct.pack_into('<8sIIIIIIHHI', header, opt + 240, b'.text', len(payload),
                     alignment, raw_size, alignment, 0, 0, 0, 0, 0xe0000020)
    return header + payload + bytes(raw_size - len(payload))


if __name__ == '__main__':
    machine, source, output = sys.argv[1:]
    pathlib.Path(output).write_bytes(efi_image(int(machine, 0), pathlib.Path(source).read_bytes()))
