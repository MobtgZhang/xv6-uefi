/*
 * LoongArch Extended I/O Interrupt controller stub.
 */
#include "types.h"
#include "defs.h"
#include "arch.h"
#include "traps.h"

void extioi_init(void)
{
}

void extioi_complete(uint32 irq)
{
    (void)irq;
}

void irq_init(void)
{
    extioi_init();
}

void irq_eoi(uint8 irq)
{
    extioi_complete(irq);
}

void irq_mask(uint8 irq)
{
    (void)irq;
}

void irq_unmask(uint8 irq)
{
    (void)irq;
}
