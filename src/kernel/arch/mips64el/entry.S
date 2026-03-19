/*
 * MIPS64EL kernel entry point.
 * a0 ($4) = BootInfo* (first argument per MIPS O32/N64 ABI).
 * Set up stack and call kmain.
 */
    .section .text.entry, "ax"
    .globl _start
    .extern kmain

_start:
    dla      $sp, kernel_stack_top
    jal      kmain

halt_loop:
    wait
    b        halt_loop

    .section .bss
    .align 16
kernel_stack_bottom:
    .space  16384
kernel_stack_top:
