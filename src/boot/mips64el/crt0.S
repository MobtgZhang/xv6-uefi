/*
 * UEFI CRT0 for MIPS64EL.
 * UEFI uses a0=ImageHandle, a1=SystemTable (matches LoongArch/MIPS convention).
 */
    .section .text.head, "ax"
    .globl _start
    .extern efi_main

_start:
    daddiu  $sp, $sp, -16
    sd      $ra, 0($sp)
    move    $a0, $a0
    move    $a1, $a1
    jal     efi_main
    ld      $ra, 0($sp)
    daddiu  $sp, $sp, 16
    jr      $ra
