OUTPUT_FORMAT("elf64-tradlittlemips")

SECTIONS {
    . = 0;
    ImageBase = .;

    .text : ALIGN(0x1000) {
        _text = .;
        *(.text.head)
        *(.text)
        *(.text.*)
    }

    .rodata : ALIGN(0x1000) {
        *(.rodata*)
    }

    .data : ALIGN(0x1000) {
        _data = .;
        *(.data)
        *(.data.*)
        *(.got)
    }

    .bss : ALIGN(0x1000) {
        _bss = .;
        *(.bss)
        *(.bss.*)
        *(COMMON)
        _bss_end = .;
    }

    .rel.dyn : { *(.rel.dyn) }

    /DISCARD/ : {
        *(.note.GNU-stack)
        *(.interp)
        *(.note)
        *(.comment)
        *(.eh_frame*)
        *(.MIPS.abiflags)
        *(.reginfo)
    }
}
