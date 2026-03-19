#include "types.h"
#include "defs.h"
#include "arch.h"
#include "traps.h"

static const char *exception_names[] = {
    "Division Error", "Debug", "NMI", "Breakpoint",
    "Overflow", "Bound Range Exceeded", "Invalid Opcode",
    "Device Not Available", "Double Fault", "Coprocessor Segment Overrun",
    "Invalid TSS", "Segment Not Present", "Stack Fault",
    "General Protection Fault", "Page Fault", "Reserved",
    "x87 FPU Error", "Alignment Check", "Machine Check",
    "SIMD Floating-Point"
};

void trap_handler(uint64 trapno, uint64 errcode, uint64 rip)
{
    if (trapno >= IRQ_OFFSET && trapno < IRQ_OFFSET + 16) {
        uint8 irq = trapno - IRQ_OFFSET;

        switch (irq) {
        case IRQ_TIMER:
            timer_tick();
            break;
        case IRQ_KBD:
            kbd_intr();
            break;
        default:
            break;
        }

        pic_eoi(irq);
        return;
    }

    if (trapno < 20) {
        console_printf("\n!!! EXCEPTION: %s (#%d)\n", exception_names[trapno], (int)trapno);
        console_printf("    Error code: 0x%lx\n", errcode);
        console_printf("    RIP: 0x%lx\n", rip);
        if (trapno == T_PGFLT)
            console_printf("    CR2: 0x%lx\n", rcr2());
        console_puts("    System halted.\n");
        cli();
        while (1) hlt();
    }

    if (trapno < 32) {
        return;
    }
}
