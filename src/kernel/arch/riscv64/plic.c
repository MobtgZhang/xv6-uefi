/*
 * PLIC driver for QEMU virt machine (base 0x0C000000).
 */
#include "types.h"
#include "defs.h"
#include "arch.h"

#include "memlayout.h"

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
    plic_write(PLIC_SPRIORITY(0), 0);
    plic_write(PLIC_SENABLE(0), (1U << UART0_IRQ) | (1U << VIRTIO0_IRQ));
    plic_write(PLIC_PRIORITY + UART0_IRQ * 4, 1);
    plic_write(PLIC_PRIORITY + VIRTIO0_IRQ * 4, 1);
}

uint32 plic_claim(void)
{
    return plic_read(PLIC_SCLAIM(0));
}

void plic_complete(uint32 irq)
{
    plic_write(PLIC_SCLAIM(0), irq);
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
    uint32 en = plic_read(PLIC_SENABLE(0));
    en &= ~(1U << irq);
    plic_write(PLIC_SENABLE(0), en);
}

void irq_unmask(uint8 irq)
{
    uint32 en = plic_read(PLIC_SENABLE(0));
    en |= (1U << irq);
    plic_write(PLIC_SENABLE(0), en);
}
