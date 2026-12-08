#include "arch/mips64el.h"
.set noreorder
.section .text.entry, "ax"
.globl _entry
_entry:
    li $t0, 0x004000e0
    mtc0 $t0, $12
    ehb
    dla $sp, boot_stack_top
    jal kmain
    nop
1:
    b 1b
    nop

.section .bss
.balign 16
    .space 16384
boot_stack_top:
