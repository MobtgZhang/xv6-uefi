/*
 * MIPS64 C trap handler.
 * a0 = Cause, a1 = EPC, a2 = BadVAddr.
 */
#include "types.h"
#include "defs.h"
#include "arch.h"
#include "traps.h"

#define CAUSE_EXCCODE_SHIFT  2
#define CAUSE_EXCCODE_MASK   (0x1F << CAUSE_EXCCODE_SHIFT)
#define CAUSE_IP7            (1U << 15)
#define CAUSE_IP2            (1U << 10)

void trap_handler(uint64 cause, uint64 epc, uint64 badv)
{
    if (cause & CAUSE_IP7) {
        timer_tick();
        return;
    }
    if (cause & CAUSE_IP2) {
        kbd_intr();
        intc_complete(IRQ_KBD);
        return;
    }

    uint32 excode = (uint32)((cause & CAUSE_EXCCODE_MASK) >> CAUSE_EXCCODE_SHIFT);
    console_printf("\n!!! EXCEPTION: Cause=0x%lx EPC=0x%lx BadVAddr=0x%lx (exccode=%u)\n",
        cause, epc, badv, excode);
    console_puts("    System halted.\n");
    while (1) wait_insn();
}
