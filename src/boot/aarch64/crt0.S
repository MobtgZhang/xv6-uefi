.section .text.efi_entry, "ax"
.globl efi_entry
efi_entry:
    b efi_main
.section .note.GNU-stack,"",%progbits
