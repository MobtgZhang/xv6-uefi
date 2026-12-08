.section .text.entry,"ax"
.globl _entry
_entry:
    li.d $t0, 4
    csrxchg $zero, $t0, 0
    li.d $t0, 0x9000000000000011
    csrwr $t0, 0x181
    li.d $t0, 0x8000000000000001
    csrwr $t0, 0x180
    csrwr $zero, 0x182
    csrwr $zero, 0x183
    csrwr $zero, 2
    li.d $t0, 0x10
    csrwr $t0, 0
    la.abs $t0, 1f
    jr $t0
1:
    la.pcrel $sp, boot_stack_top
    bl kmain
2:  idle 0
    b 2b
.section .bss
.balign 4096
.space 16384
boot_stack_top:
