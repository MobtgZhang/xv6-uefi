.set noreorder
.section .text.efi_entry, "ax"
.globl efi_entry
efi_entry:
    daddiu $sp, $sp, -16
    sd $ra, 0($sp)
    bal 1f
    nop
0:
    .dword boot_got
    .dword boot_got_end
    .dword efi_main
1:
    daddiu $t0, $ra, -(0b - efi_entry)
    ld $t1, 0($ra)
    ld $t2, 8($ra)
    ld $t9, 16($ra)
    daddu $t1, $t1, $t0
    daddu $t2, $t2, $t0
    daddu $t9, $t9, $t0
    daddiu $t1, $t1, 16
2:
    beq $t1, $t2, 3f
    nop
    ld $t3, 0($t1)
    daddu $t3, $t3, $t0
    sd $t3, 0($t1)
    b 2b
    daddiu $t1, $t1, 8
3:
    jalr $t9
    nop
    ld $ra, 0($sp)
    jr $ra
    daddiu $sp, $sp, 16

.section .note.GNU-stack,"",%progbits
