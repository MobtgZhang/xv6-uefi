/*
 * LoongArch C trap handler.
 * a0 = ESTAT, a1 = ERA, a2 = BADV.
 */
#include "types.h"
#include "defs.h"
#include "arch.h"
#include "traps.h"

#define ESTAT_IS_Timer  (1 << 11)
#define ESTAT_IS_HW     (1 << 9)

void trap_handler(uint64 estat, uint64 era, uint64 badv)
{
    if (estat & ESTAT_IS_Timer) {
        timer_tick();
        __builtin_loongarch_csrwr_d(1, LOONGARCH_CSR_TICLR);
        return;
    }
    if (estat & ESTAT_IS_HW) {
        uint32 irq = (uint32)(estat >> 16) & 0xFF;
        switch (irq) {
        case IRQ_KBD:
            kbd_intr();
            break;
        default:
            break;
        }
        extioi_complete(irq);
        return;
    }

    console_printf("\n!!! EXCEPTION: ESTAT=0x%lx ERA=0x%lx BADV=0x%lx\n",
        estat, era, badv);
    console_puts("    System halted.\n");
    while (1) idle();
}
