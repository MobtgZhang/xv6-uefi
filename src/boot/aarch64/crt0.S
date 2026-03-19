/*
 * UEFI CRT0 for aarch64.
 * AAPCS64 matches UEFI calling convention: x0=ImageHandle, x1=SystemTable.
 * No ABI conversion needed - just save frame and call efi_main(x0, x1).
 */
    .section .text.head, "ax"
    .globl  _start

_start:
    /* Save frame pointer (x29) and link register (x30) */
    stp     x29, x30, [sp, #-16]!
    mov     x29, sp

    /* x0 = ImageHandle, x1 = SystemTable - pass through to efi_main */
    bl      efi_main

    ldp     x29, x30, [sp], #16
    ret
