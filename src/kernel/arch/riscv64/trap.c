/*
 * RISC-V 64 C trap handler.
 * scause: interrupt (bit 63) + exception code
 * Supervisor timer = 5, supervisor external = 9
 */
#include "types.h"
#include "defs.h"
#include "arch.h"

#define SCAUSE_INT          (1UL << 63)
#define SCAUSE_CODE_MASK    0xFFF

#define EXC_SUPERVISOR_TIMER    5
#define EXC_SUPERVISOR_EXTERNAL 9

void trap_handler(uint64 scause, uint64 sepc, uint64 stval)
{
    uint64 code = scause & SCAUSE_CODE_MASK;
    int is_int = (scause & SCAUSE_INT) != 0;

    if (is_int) {
        switch (code) {
        case EXC_SUPERVISOR_TIMER:
            timer_tick();
            return;
        case EXC_SUPERVISOR_EXTERNAL: {
            uint32 irq = plic_claim();
            if (irq != 0) {
                if (irq == 10) {
                    kbd_intr();
                }
                plic_complete(irq);
            }
            return;
        }
        default:
            break;
        }
    }

    console_printf("\n!!! EXCEPTION: scause=0x%lx sepc=0x%lx stval=0x%lx\n",
        scause, sepc, stval);
    console_puts("    System halted.\n");
    arch_disable_irq();
    while (1) arch_halt();
}
