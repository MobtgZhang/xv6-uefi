/*
 * LoongArch 64 kernel entry point.
 * a0 = BootInfo* (first argument per LoongArch ABI).
 * Set up stack and call kmain.
 */
    .section .text.entry, "ax"
    .globl _start
    .extern kmain

_start:
    la.pcrel  $sp, kernel_stack_top
    bl        kmain

halt_loop:
    idle      0
    b         halt_loop

    .section .bss
    .align 16
kernel_stack_bottom:
    .space  16384
kernel_stack_top:
