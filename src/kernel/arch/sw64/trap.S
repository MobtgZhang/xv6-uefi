#include "arch/sw64_regs.h"

.text
.set noat
.macro trap_vector slot
.balign 16
.globl sw64_vector_\slot
sw64_vector_\slot:
    csrw $30, SW64_CSR_SP
    csrw $1, SW64_CSR_SCRATCH
    csrr $1, SW64_CSR_PS
    and $1, SW64_USER_MODE, $1
    beq $1, 1f
    csrr $1, SW64_CSR_KTP
    ldl $30, 0($1)
1:  ldi $30, -SW64_TF_SIZE($30)
    stl $0, 0($30)
    ldi $0, \slot($31)
    br sw64_save_trap
.endm

trap_vector 0
trap_vector 1
trap_vector 2
trap_vector 3
trap_vector 4
trap_vector 5

.globl sw64_set_kernel_stack
sw64_set_kernel_stack:
    csrw $16, SW64_CSR_KTP
    ret $31, ($26), 1

sw64_save_trap:
    csrr $1, SW64_CSR_SCRATCH
    csrr $1, SW64_CSR_SCRATCH
    .irp reg,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29
    stl $\reg, (\reg * 8)($30)
    .endr
    csrr $1, SW64_CSR_SP
    csrr $1, SW64_CSR_SP
    csrr $2, SW64_CSR_PS
    csrr $3, SW64_CSR_PC
    csrr $4, SW64_CSR_EARG0
    csrr $5, SW64_CSR_CAUSE
    stl $1, SW64_TF_SP($30)
    stl $2, SW64_TF_STATUS($30)
    stl $3, SW64_TF_PC($30)
    stl $4, SW64_TF_ADDRESS($30)
    stl $5, SW64_TF_CAUSE($30)
    br $27, 1f
1:  ldgp $29, 0($27)
    mov $30, $16
    mov $0, $17
    call $26, sw64_trap
    mov $30, $16

.globl sw64_restore
sw64_restore:
    mov $16, $30
    ldl $1, SW64_TF_STATUS($30)
    ldl $2, SW64_TF_PC($30)
    csrw $1, SW64_CSR_PS
    csrw $2, SW64_CSR_PC
    .irp reg,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29
    ldl $\reg, (\reg * 8)($30)
    .endr
    ldl $30, SW64_TF_SP($30)
    sys_call SW64_HMC_RTI

.section .note.GNU-stack,"",@progbits
