/*
 * UEFI CRT0 for x86_64
 * UEFI firmware uses Microsoft x64 ABI (rcx, rdx, r8, r9).
 * Our C code uses System V AMD64 ABI (rdi, rsi, rdx, rcx).
 * This stub converts the calling convention.
 */
    .section .text.head, "ax"
    .globl _start
_start:
    subq    $8, %rsp
    movq    %rcx, %rdi
    movq    %rdx, %rsi
    call    efi_main
    addq    $8, %rsp
    ret
