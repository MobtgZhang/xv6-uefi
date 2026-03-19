/*
 * PLIC driver for QEMU virt machine (base 0x0C000000).
 */
#include "types.h"
#include "defs.h"
#include "arch.h"

#define PLIC_BASE           0x0C000000ULL
#define PLIC_PRIORITY       (PLIC_BASE + 0)
#define PLIC_PENDING        (PLIC_BASE + 0x1000)
#define PLIC_ENABLE(hart)   (PLIC_BASE + 0x2000 + (hart) * 0x80)
#define PLIC_THRESHOLD(h)   (PLIC_BASE + 0x200000 + (h) * 0x1000)
#define PLIC_CLAIM(h)       (PLIC_BASE + 0x200004 + (h) * 0x1000)
#define PLIC_COMPLETE(h)    (PLIC_BASE + 0x200004 + (h) * 0x1000)

#define UART_IRQ            10
#define HART_SUPERVISOR     0

static inline uint32 plic_read(uint64 addr)
{
    return mmio_read32(addr);
}

static inline void plic_write(uint64 addr, uint32 val)
{
    mmio_write32(addr, val);
}

void plic_init(void)
{
    plic_write(PLIC_THRESHOLD(HART_SUPERVISOR), 0);
    plic_write(PLIC_ENABLE(HART_SUPERVISOR), (1U << UART_IRQ));
    plic_write(PLIC_PRIORITY + UART_IRQ * 4, 1);
}

uint32 plic_claim(void)
{
    return plic_read(PLIC_CLAIM(HART_SUPERVISOR));
}

void plic_complete(uint32 irq)
{
    plic_write(PLIC_CLAIM(HART_SUPERVISOR), irq);
}

void irq_init(void)
{
    plic_init();
}

void irq_eoi(uint8 irq)
{
    plic_complete((uint32)irq);
}

void irq_mask(uint8 irq)
{
    uint32 en = plic_read(PLIC_ENABLE(HART_SUPERVISOR));
    en &= ~(1U << irq);
    plic_write(PLIC_ENABLE(HART_SUPERVISOR), en);
}

void irq_unmask(uint8 irq)
{
    uint32 en = plic_read(PLIC_ENABLE(HART_SUPERVISOR));
    en |= (1U << irq);
    plic_write(PLIC_ENABLE(HART_SUPERVISOR), en);
}
