.section .text.efi_entry, "ax"
.globl efi_entry
efi_entry:
    jmp efi_main
.section .note.GNU-stack,"",%progbits
