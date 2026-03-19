OUTPUT_FORMAT("elf64-x86-64")

SECTIONS {
    . = 0;
    ImageBase = .;

    .hash : { *(.hash) }
    .eh_frame : { *(.eh_frame) }

    .text : ALIGN(0x20) {
        _text = .;
        *(.text.head)
        *(.text)
        *(.text.*)
        *(.gnu.linkonce.t.*)
    }

    .reloc : { *(.reloc) }

    .rodata : {
        *(.rodata*)
        *(.gnu.linkonce.r.*)
    }

    .data : ALIGN(0x20) {
        _data = .;
        *(.sdata)
        *(.data)
        *(.data.*)
        *(.got.plt)
        *(.got)
        *(.gnu.linkonce.d.*)
    }

    .dynamic : { *(.dynamic) }
    .dynsym  : { *(.dynsym) }
    .dynstr  : { *(.dynstr) }

    .bss : {
        _bss = .;
        *(.sbss)
        *(.scommon)
        *(.dynbss)
        *(.bss)
        *(.bss.*)
        *(COMMON)
        _bss_end = .;
    }

    .rel : {
        *(.rel.data)
        *(.rel.data.*)
        *(.rel.got)
        *(.rel.stab)
    }
    .rel.dyn  : { *(.rel.dyn) }
    .rela : {
        *(.rela.data)
        *(.rela.data.*)
        *(.rela.got)
        *(.rela.stab)
    }
    .rela.dyn : { *(.rela.dyn) }

    /DISCARD/ : {
        *(.note.GNU-stack)
        *(.interp)
        *(.note)
        *(.comment)
    }
}
