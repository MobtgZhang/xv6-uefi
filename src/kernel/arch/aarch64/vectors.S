/*
 * ARM64 exception vector table.
 * 4 exception levels x 4 types (Sync, IRQ, FIQ, SError) = 16 vectors.
 * Each vector jumps to a common handler that saves registers and calls trap_handler().
 * VBAR_EL1 requires 2^11 (2048) byte alignment.
 * Each entry is 128 bytes (2^7).
 */
    .section .text.vectors, "ax"
    .align  11
    .globl  vectors

vectors:
    /* Current EL with SP_EL0 */
    .align  7
    b       vector_sync_el0
    .align  7
    b       vector_irq_el0
    .align  7
    b       vector_fiq_el0
    .align  7
    b       vector_serror_el0

    /* Current EL with SP_ELx */
    .align  7
    b       vector_sync_elx
    .align  7
    b       vector_irq_elx
    .align  7
    b       vector_fiq_elx
    .align  7
    b       vector_serror_elx

    /* Lower EL using AArch64 with SP_EL0 */
    .align  7
    b       vector_sync_el0
    .align  7
    b       vector_irq_el0
    .align  7
    b       vector_fiq_el0
    .align  7
    b       vector_serror_el0

    /* Lower EL using AArch64 with SP_ELx */
    .align  7
    b       vector_sync_elx
    .align  7
    b       vector_irq_elx
    .align  7
    b       vector_fiq_elx
    .align  7
    b       vector_serror_elx

    .extern trap_handler

/* Common handler: save context, read ESR/ELR/FAR, call trap_handler, restore, eret */
vector_sync_el0:
vector_sync_elx:
vector_fiq_el0:
vector_fiq_elx:
vector_serror_el0:
vector_serror_elx:
    /* Save link register and x0 for scratch */
    stp     x0, x1, [sp, #-16]!
    mrs     x0, esr_el1
    mrs     x1, elr_el1
    mrs     x2, far_el1
    /* Restore x0,x1 before full save - we'll pass esr,elr,far in x0,x1,x2 */
    ldp     x0, x1, [sp], #16

    /* Full register save (minus sp which we'll adjust) */
    sub     sp, sp, #(32 * 8)
    stp     x0, x1, [sp, #0]
    stp     x2, x3, [sp, #16]
    stp     x4, x5, [sp, #32]
    stp     x6, x7, [sp, #48]
    stp     x8, x9, [sp, #64]
    stp     x10, x11, [sp, #80]
    stp     x12, x13, [sp, #96]
    stp     x14, x15, [sp, #112]
    stp     x16, x17, [sp, #128]
    stp     x18, x19, [sp, #144]
    stp     x20, x21, [sp, #160]
    stp     x22, x23, [sp, #176]
    stp     x24, x25, [sp, #192]
    stp     x26, x27, [sp, #208]
    stp     x28, x29, [sp, #224]
    str     x30, [sp, #240]

    /* Retrieve ESR, ELR, FAR (saved in vector_common prep) - actually we need to save
       them before the stp that overwrites. Redo: save esr/elr/far in callee-saved regs
       before we use them. Simpler: pass as args. */
    mrs     x0, esr_el1
    mrs     x1, elr_el1
    mrs     x2, far_el1
    mov     x3, #0                  /* vector_type: sync/fiq/serror */
    bl      trap_handler

    ldr     x30, [sp, #240]
    ldp     x28, x29, [sp, #224]
    ldp     x26, x27, [sp, #208]
    ldp     x24, x25, [sp, #192]
    ldp     x22, x23, [sp, #176]
    ldp     x20, x21, [sp, #160]
    ldp     x18, x19, [sp, #144]
    ldp     x16, x17, [sp, #128]
    ldp     x14, x15, [sp, #112]
    ldp     x12, x13, [sp, #96]
    ldp     x10, x11, [sp, #80]
    ldp     x8, x9, [sp, #64]
    ldp     x6, x7, [sp, #48]
    ldp     x4, x5, [sp, #32]
    ldp     x2, x3, [sp, #16]
    ldp     x0, x1, [sp, #0]
    add     sp, sp, #(32 * 8)
    eret

/* IRQ handlers - same save/restore but call trap_handler which reads GIC and handles */
vector_irq_el0:
vector_irq_elx:
    sub     sp, sp, #(32 * 8)
    stp     x0, x1, [sp, #0]
    stp     x2, x3, [sp, #16]
    stp     x4, x5, [sp, #32]
    stp     x6, x7, [sp, #48]
    stp     x8, x9, [sp, #64]
    stp     x10, x11, [sp, #80]
    stp     x12, x13, [sp, #96]
    stp     x14, x15, [sp, #112]
    stp     x16, x17, [sp, #128]
    stp     x18, x19, [sp, #144]
    stp     x20, x21, [sp, #160]
    stp     x22, x23, [sp, #176]
    stp     x24, x25, [sp, #192]
    stp     x26, x27, [sp, #208]
    stp     x28, x29, [sp, #224]
    str     x30, [sp, #240]

    mrs     x0, esr_el1
    mrs     x1, elr_el1
    mrs     x2, far_el1
    mov     x3, #1                  /* vector_type: IRQ */
    bl      trap_handler

    ldr     x30, [sp, #240]
    ldp     x28, x29, [sp, #224]
    ldp     x26, x27, [sp, #208]
    ldp     x24, x25, [sp, #192]
    ldp     x22, x23, [sp, #176]
    ldp     x20, x21, [sp, #160]
    ldp     x18, x19, [sp, #144]
    ldp     x16, x17, [sp, #128]
    ldp     x14, x15, [sp, #112]
    ldp     x12, x13, [sp, #96]
    ldp     x10, x11, [sp, #80]
    ldp     x8, x9, [sp, #64]
    ldp     x6, x7, [sp, #48]
    ldp     x4, x5, [sp, #32]
    ldp     x2, x3, [sp, #16]
    ldp     x0, x1, [sp, #0]
    add     sp, sp, #(32 * 8)
    eret
