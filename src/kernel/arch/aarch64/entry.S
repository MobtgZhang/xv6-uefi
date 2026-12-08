.section .text.entry,"ax"
.globl _entry
_entry:
    msr daifset, #15
    msr spsel, #1
    msr cpacr_el1, xzr
    isb
    adrp x9, boot_stack_top
    add x9, x9, :lo12:boot_stack_top
    mov sp, x9
    bl kmain
1:  wfi
    b 1b
.section .bss
.balign 4096
.space 16384
boot_stack_top:
