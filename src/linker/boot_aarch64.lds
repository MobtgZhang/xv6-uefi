ENTRY(efi_entry)
SECTIONS {
    .boot 0 : {
        KEEP(*(.text.efi_entry))
        *(.text .text.*)
        *(.srodata .srodata.* .rodata .rodata.*)
        *(.sdata .sdata.* .data .data.*)
        . = ALIGN(16);
        HIDDEN(boot_got = .);
        HIDDEN(_gp = . + 0x7ff0);
        *(.got .got.plt)
        HIDDEN(boot_got_end = .);
        *(.sbss .sbss.* .bss .bss.* COMMON)
        BYTE(0);
    }
    . = ALIGN(4096);
    .dynsym : { *(.dynsym) }
    .dynstr : { *(.dynstr) }
    .dynamic : { *(.dynamic) }
    /DISCARD/ : { *(.note*) *(.eh_frame*) *(.comment) *(.MIPS.abiflags) *(.MIPS.options) }
}
