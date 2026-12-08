.section .text.efi_entry, "ax"
.globl efi_entry
efi_entry:
    ldi $30, -16($30)
    stl $26, 0($30)
    stl $29, 8($30)
    br $27, 1f
1:  ldgp $29, 0($27)
    ldi $1, boot_got
    ldi $2, boot_got_end
    br $3, 2f
2:  ldi $3, -(2b - efi_entry)($3)
    addl $1, $3, $1
    addl $2, $3, $2
3:  cmpeq $1, $2, $4
    bne $4, 4f
    ldl $4, 0($1)
    addl $4, $3, $4
    stl $4, 0($1)
    ldi $1, 8($1)
    br 3b
4:  call $26, efi_main
    ldl $29, 8($30)
    ldl $26, 0($30)
    ldi $30, 16($30)
    ret $31, ($26), 1

.section .note.GNU-stack,"",@progbits
