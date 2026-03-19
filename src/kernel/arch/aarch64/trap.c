/*
 * aarch64 trap handler.
 * Handles timer IRQ (ID 27 for CNTV), other exceptions.
 */
#include "types.h"
#include "defs.h"
#include "arch.h"
#include "traps.h"

#define IRQ_CNTV 27

/* ESR exception class bits [31:26] */
#define ESR_EC_SVC64      0x15
#define ESR_EC_IRQ        0x11
#define ESR_EC_FIQ        0x12
#define ESR_EC_SERROR     0x13

extern uint32 gic_get_intid(void);

/* For IRQ/FIQ, ESR is not updated by hardware - we use vector_type to distinguish. */
void trap_handler(uint64 esr, uint64 elr, uint64 far_val, uint64 vector_type)
{
    /* vector_type: 1 = IRQ (from vector_irq), 0 = sync/fiq/serror */
    if (vector_type == 1) {
        uint32 intid = gic_get_intid();
        if (intid >= 1020)
            return; /* spurious */

        switch (intid) {
        case IRQ_CNTV:
            timer_tick();
            break;
        default:
            break;
        }
        gic_eoi(intid);
        return;
    }

    /* Synchronous: decode from ESR */
    uint32 ec = (uint32)(esr >> 26) & 0x3F;
    (void)ec;

    /* TODO: Handle other exception classes */
    console_printf("\n!!! EXCEPTION: ESR=0x%lx ELR=0x%lx FAR=0x%lx\n",
        esr, elr, far_val);
    console_puts("    System halted.\n");
    while (1) __asm__ volatile("wfi");
}
