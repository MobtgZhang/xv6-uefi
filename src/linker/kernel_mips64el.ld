ENTRY(_entry)
PHDRS {
    text PT_LOAD FLAGS(5);
    data PT_LOAD FLAGS(6);
}
SECTIONS {
    . = 0xffffffff80400000;
    PROVIDE(kernel_base = .);
    .text : {
        KEEP(*(.text.entry))
        KEEP(*(.text.mips_vectors))
        *(.text .text.*)
        . = ALIGN(4096);
        PROVIDE(etext = .);
    } :text
    .rodata : { *(.srodata .srodata.* .rodata .rodata.*) } :text
    . = ALIGN(4096);
    .data : { *(.sdata .sdata.* .data .data.* .got .got.plt) } :data
    .bss : { *(.sbss .sbss.* .bss .bss.* COMMON) } :data
    . = ALIGN(4096);
    PROVIDE(end = .);
    /DISCARD/ : { *(.note*) *(.eh_frame*) *(.MIPS.abiflags) *(.MIPS.options) }
}
