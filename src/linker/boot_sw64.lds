ENTRY(efi_entry)
SECTIONS {
    .boot 0 : {
        KEEP(*(.text.efi_entry))
        *(.text .text.*)
        *(.rodata .rodata.* .srodata .srodata.*)
        *(.data .data.* .sdata .sdata.*)
        . = ALIGN(8);
        HIDDEN(boot_got = .);
        *(.got .got.plt)
        HIDDEN(boot_got_end = .);
        *(.bss .bss.* .sbss .sbss.* COMMON)
        BYTE(0);
    }
    . = ALIGN(4096);
    .rela.dyn : { *(.rela*) }
    .dynsym : { *(.dynsym) }
    .dynstr : { *(.dynstr) }
    .dynamic : { *(.dynamic) }
    /DISCARD/ : { *(.note*) *(.eh_frame*) *(.comment) }
}
