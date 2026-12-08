ENTRY(_entry)
PHDRS {
    text PT_LOAD FLAGS(5);
    data PT_LOAD FLAGS(6);
}
SECTIONS {
    . = 0xfff0000002000000;
    PROVIDE(kernel_base = .);
    .text : {
        KEEP(*(.text.entry))
        *(.text .text.*)
        . = ALIGN(8192);
        PROVIDE(etext = .);
    } :text
    .rodata : { *(.srodata .srodata.* .rodata .rodata.*) } :text
    . = ALIGN(8192);
    .data : { *(.data .data.*) } :data
    _gp = ALIGN(16) + 0x8000;
    .got : { *(.got .got.plt) } :data
    .sdata : { *(.sdata .sdata.*) } :data
    .sbss : { *(.sbss .sbss.*) } :data
    .bss : { *(.bss .bss.* COMMON) } :data
    . = ALIGN(8192);
    PROVIDE(end = .);
    /DISCARD/ : { *(.note*) *(.eh_frame*) }
}
