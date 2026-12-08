.section .text.entry, "ax"
.globl _entry
_entry:
    cli
    leaq boot_stack_top(%rip), %rsp
    cld
    call kmain
1:  hlt
    jmp 1b
.section .bss
.balign 4096
.space 16384
boot_stack_top:
.section .note.GNU-stack,"",@progbits
