/*
 * UEFI CRT0 for LoongArch 64.
 * LoongArch UEFI convention: a0=ImageHandle, a1=SystemTable.
 */
    .section .text.head, "ax"
    .globl _start
    .extern efi_main

_start:
    addi.d  $sp, $sp, -16
    st.d    $ra, $sp, 0

    move    $a0, $a0
    move    $a1, $a1
    bl      efi_main

    ld.d    $ra, $sp, 0
    addi.d  $sp, $sp, 16
    jr      $ra
