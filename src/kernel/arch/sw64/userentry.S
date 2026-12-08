.section .text.entry, "ax"
.globl _start
_start:
    br $27, 1f
1:  ldgp $29, 0($27)
    call $26, start
2:  br 2b

.section .note.GNU-stack,"",@progbits
