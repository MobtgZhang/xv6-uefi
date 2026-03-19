/*
 * Kernel entry point for x86-64 UEFI boot.
 * UEFI has already set up long mode and identity paging.
 * rdi = pointer to BootInfo (System V ABI, first argument).
 */
    .section .text.entry, "ax"
    .globl _start
    .extern kmain

_start:
    leaq    kernel_stack_top(%rip), %rsp
    cld
    call    kmain

halt_loop:
    cli
    hlt
    jmp     halt_loop

    .section .bss
    .align 16
kernel_stack_bottom:
    .space  16384
kernel_stack_top:

    .section .note.GNU-stack, "", @progbits
