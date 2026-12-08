.section .text.vectors,"ax"
.balign 2048
.globl vectors
vectors:
.macro slot handler
    b \handler
    .balign 128
.endm
.rept 4
    slot sync_entry
    slot irq_entry
    slot unexpected_entry
    slot unexpected_entry
.endr

.macro save_frame type
    sub sp, sp, #272
    stp x0, x1, [sp, #0]
    stp x2, x3, [sp, #16]
    stp x4, x5, [sp, #32]
    stp x6, x7, [sp, #48]
    stp x8, x9, [sp, #64]
    stp x10, x11, [sp, #80]
    stp x12, x13, [sp, #96]
    stp x14, x15, [sp, #112]
    stp x16, x17, [sp, #128]
    stp x18, x19, [sp, #144]
    stp x20, x21, [sp, #160]
    stp x22, x23, [sp, #176]
    stp x24, x25, [sp, #192]
    stp x26, x27, [sp, #208]
    stp x28, x29, [sp, #224]
    mrs x0, elr_el1
    stp x30, x0, [sp, #240]
    mrs x0, spsr_el1
    mrs x1, sp_el0
    stp x0, x1, [sp, #256]
    mov x1, #\type
    b handle_frame
.endm

sync_entry:
    save_frame 0
irq_entry:
    save_frame 1
unexpected_entry:
    save_frame 2

handle_frame:
    mov x0, sp
    bl trap_handler
    mov x30, sp
    add sp, sp, #272
    b restore_frame

.globl arm_restore
arm_restore:
    mov x30, x0
    mov sp, x1

restore_frame:
    ldp x0, x1, [x30, #256]
    msr spsr_el1, x0
    msr sp_el0, x1
    ldr x0, [x30, #248]
    msr elr_el1, x0
    ldp x0, x1, [x30, #0]
    ldp x2, x3, [x30, #16]
    ldp x4, x5, [x30, #32]
    ldp x6, x7, [x30, #48]
    ldp x8, x9, [x30, #64]
    ldp x10, x11, [x30, #80]
    ldp x12, x13, [x30, #96]
    ldp x14, x15, [x30, #112]
    ldp x16, x17, [x30, #128]
    ldp x18, x19, [x30, #144]
    ldp x20, x21, [x30, #160]
    ldp x22, x23, [x30, #176]
    ldp x24, x25, [x30, #192]
    ldp x26, x27, [x30, #208]
    ldp x28, x29, [x30, #224]
    ldr x30, [x30, #240]
    eret
