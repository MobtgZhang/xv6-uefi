/*
 * Kernel entry point for aarch64 UEFI boot.
 * UEFI has already set up EL1 and basic MMU if needed.
 * AAPCS64: x0 = pointer to BootInfo (first argument).
 */
    .section .text.entry, "ax"
    .globl _start
    .extern kmain

_start:
    /* Set up stack (stack grows down) */
    adrp    x1, kernel_stack_top
    add     x1, x1, :lo12:kernel_stack_top
    mov     sp, x1

    /* x0 already contains BootInfo pointer (AAPCS64) */
    bl      kmain

halt_loop:
    wfi
    b       halt_loop

    .section .bss
    .align  16
kernel_stack_bottom:
    .space  16384
kernel_stack_top:
