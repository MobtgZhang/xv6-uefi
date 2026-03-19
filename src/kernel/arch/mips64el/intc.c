/*
 * MIPS64 interrupt controller stub.
 * MIPS uses CP0 Status IM bits for interrupt masking.
 */
#include "types.h"
#include "defs.h"
#include "arch.h"
#include "traps.h"

void intc_init(void)
{
}

void intc_complete(uint32 irq)
{
    (void)irq;
}

void irq_init(void)
{
    intc_init();
}

void irq_eoi(uint8 irq)
{
    intc_complete(irq);
}

void irq_mask(uint8 irq)
{
    (void)irq;
}

void irq_unmask(uint8 irq)
{
    (void)irq;
}
