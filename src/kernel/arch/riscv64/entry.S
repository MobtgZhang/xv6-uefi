.section .text.entry, "ax"
.globl _entry
_entry:
    csrci sstatus, 2
    csrw sie, zero
    csrw satp, zero
    sfence.vma
    li tp, 0
    la sp, boot_stack_top
    tail kmain

.section .bss
.balign 16
    .space 16384
boot_stack_top:
