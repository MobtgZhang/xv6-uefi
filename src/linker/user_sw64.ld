ENTRY(_start)
PHDRS {
    text PT_LOAD FLAGS(5);
    data PT_LOAD FLAGS(6);
}
SECTIONS {
    . = 0;
    .text : { KEEP(*(.text.entry)) *(.text .text.*) } :text
    .rodata : { *(.srodata .srodata.* .rodata .rodata.*) } :text
    . = ALIGN(8192);
    .data : { *(.data .data.*) } :data
    _gp = ALIGN(16) + 0x8000;
    .got : { *(.got .got.plt) } :data
    .sdata : { *(.sdata .sdata.*) } :data
    .sbss : { *(.sbss .sbss.*) } :data
    .bss : { *(.bss .bss.* COMMON) } :data
    /DISCARD/ : { *(.note*) *(.eh_frame*) }
}
