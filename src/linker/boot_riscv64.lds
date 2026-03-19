OUTPUT_FORMAT("elf64-littleriscv")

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
        *(.sdata)
    }

    .bss : ALIGN(0x1000) {
        _bss = .;
        *(.sbss)
        *(.bss)
        *(.bss.*)
        *(COMMON)
        _bss_end = .;
    }

    .rela.dyn : { *(.rela.dyn) }

    /DISCARD/ : {
        *(.note.GNU-stack)
        *(.interp)
        *(.note)
        *(.comment)
        *(.eh_frame*)
    }
}
