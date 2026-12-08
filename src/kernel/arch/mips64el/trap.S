#include "arch/mips64el.h"
.set noreorder
.set noat
.section .text.mips_vectors, "ax"
.balign 4096
.globl mips_vectors
mips_vectors:
    b mips_vector
    nop
    .org 0x80
    b mips_vector
    nop
    .org 0x180
    b mips_vector
    nop
    .org 0x200
    b mips_vector
    nop

.text
mips_vector:
    move $k1, $sp
    mfc0 $k0, $12
    andi $k0, $k0, MIPS_KSU
    beqz $k0, 1f
    nop
    dla $k0, mips_trap_stack
    ld $sp, 0($k0)
1:
    daddiu $sp, $sp, -288
    sd $zero, 0($sp)
    .irp reg,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,28,30,31
    sd $\reg, (8*\reg)($sp)
    .endr
    sd $k1, 232($sp)
    mfhi $k0
    sd $k0, 256($sp)
    mflo $k0
    sd $k0, 264($sp)
    dmfc0 $k0, $14
    sd $k0, 272($sp)
    mfc0 $k0, $12
    sd $k0, 280($sp)
    mfc0 $a1, $13
    dmfc0 $a2, $8
    li $k0, MIPS_STATUS_KERNEL
    mtc0 $k0, $12
    ehb
    jal mips_trap
    move $a0, $sp
    move $a0, $sp

.globl mips_restore
mips_restore:
    move $k1, $a0
    ld $k0, 256($k1)
    mthi $k0
    ld $k0, 264($k1)
    mtlo $k0
    ld $k0, 272($k1)
    dmtc0 $k0, $14
    ld $k0, 280($k1)
    mtc0 $k0, $12
    ehb
    .irp reg,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,28,29,30,31
    ld $\reg, (8*\reg)($k1)
    .endr
    eret
    nop
