/*
 * Kernel entry point for RISC-V 64.
 * a0 = pointer to BootInfo (first argument).
 */
    .section .text.entry, "ax"
    .globl _start
    .extern kmain

_start:
    la      sp, kernel_stack_top
    call    kmain

halt_loop:
    wfi
    j       halt_loop

    .section .bss
    .align  16
kernel_stack_bottom:
    .space  16384
kernel_stack_top:
