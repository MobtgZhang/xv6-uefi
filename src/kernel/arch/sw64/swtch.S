.text
.globl swtch
swtch:
    stl $26, 0($16)
    stl $30, 8($16)
    .irp reg,9,10,11,12,13,14,15
    stl $\reg, ((\reg - 7) * 8)($16)
    .endr
    ldl $26, 0($17)
    ldl $30, 8($17)
    .irp reg,9,10,11,12,13,14,15
    ldl $\reg, ((\reg - 7) * 8)($17)
    .endr
    mov $26, $27
    ret $31, ($26), 1

.section .note.GNU-stack,"",@progbits
