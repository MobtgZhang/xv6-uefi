#include "arch/sw64_regs.h"

.section .text.entry, "ax"
.globl _entry
_entry:
    br $27, 1f
1:  ldgp $29, 0($27)
    mov $16, $9
    ldi $16, 7($31)
    sys_call SW64_HMC_SWPIPL
    mov $9, $16
    ldi $30, boot_stack_top
    call $26, kmain
    sys_call SW64_HMC_HALT

.section .bss
.balign 16
boot_stack:
    .space 8192
boot_stack_top:

.section .note.GNU-stack,"",@progbits
