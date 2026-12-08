.text
.set noat

.macro divide name, word, signed, remainder
.globl \name
.hidden \name
.balign 16
\name:
    ldi $30, -48($30)
    .irp reg,1,2,3,4,5
    stl $\reg, ((\reg - 1) * 8)($30)
    .endr
    .if \word && \signed
    addw $24, $31, $1
    addw $25, $31, $2
    .elseif \word
    zapnot $24, 15, $1
    zapnot $25, 15, $2
    .else
    mov $24, $1
    mov $25, $2
    .endif
    .if \signed
    .if \remainder
    mov $1, $5
    .else
    xor $1, $2, $5
    .endif
    bge $1, 1f
    subl $31, $1, $1
1:  bge $2, 2f
    subl $31, $2, $2
2:
    .endif
    clr $27
    beq $2, 6f
    ldi $3, 1($31)
    srll $1, 1, $4
3:  cmpule $2, $4, $28
    beq $28, 4f
    addl $2, $2, $2
    addl $3, $3, $3
    br 3b
4:  cmpule $2, $1, $28
    beq $28, 5f
    subl $1, $2, $1
    or $27, $3, $27
5:  srll $2, 1, $2
    srll $3, 1, $3
    bne $3, 4b
    .if \remainder
    mov $1, $27
    .endif
    .if \signed
    bge $5, 6f
    subl $31, $27, $27
    .endif
6:
    .if \word
    addw $27, $31, $27
    .endif
    .irp reg,1,2,3,4,5
    ldl $\reg, ((\reg - 1) * 8)($30)
    .endr
    ldi $30, 48($30)
    ret $31, ($23), 1
.endm

divide __divw,   1, 1, 0
divide __divwu,  1, 0, 0
divide __divl,   0, 1, 0
divide __divlu,  0, 0, 0
divide __remw,   1, 1, 1
divide __remwu,  1, 0, 1
divide __reml,   0, 1, 1
divide __remlu,  0, 0, 1

.section .note.GNU-stack,"",@progbits
