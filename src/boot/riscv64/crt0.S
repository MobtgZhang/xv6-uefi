/*
 * UEFI CRT0 for RISC-V 64.
 * RISC-V calling convention matches UEFI: a0=ImageHandle, a1=SystemTable.
 * Save ra, call efi_main(a0, a1).
 */
    .section .text.head, "ax"
    .globl  _start
_start:
    addi    sp, sp, -16
    sd      ra, 8(sp)
    call    efi_main
    ld      ra, 8(sp)
    addi    sp, sp, 16
    ret
