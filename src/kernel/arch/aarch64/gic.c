/*
 * GICv2 driver skeleton for QEMU virt machine.
 * GICD at 0x08000000, GICC at 0x08010000.
 */
#include "types.h"
#include "defs.h"
#include "arch.h"

#define GICD_BASE  0x08000000
#define GICC_BASE  0x08010000

/* GIC Distributor registers */
#define GICD_CTLR           0x000
#define GICD_TYPER          0x004
#define GICD_ISENABLER(n)   (0x100 + (n) * 4)
#define GICD_ICENABLER(n)   (0x180 + (n) * 4)

/* GIC CPU interface registers */
#define GICC_CTLR           0x000
#define GICC_PMR            0x004
#define GICC_IAR            0x00C
#define GICC_EOIR           0x010

void gic_init(void)
{
    mmio_write32(GICD_BASE + GICD_CTLR, 0);
    mmio_write32(GICC_BASE + GICC_CTLR, 0);
    uint32 banks = (mmio_read32(GICD_BASE + GICD_TYPER) & 31) + 1;
    for (uint32 bank = 0; bank < banks; bank++)
        mmio_write32(GICD_BASE + GICD_ICENABLER(bank), 0xffffffff);

    /* Set priority mask to allow all */
    mmio_write32(GICC_BASE + GICC_PMR, 0xFF);

    /* Enable distributor and CPU interface */
    mmio_write32(GICD_BASE + GICD_CTLR, 1);
    mmio_write32(GICC_BASE + GICC_CTLR, 1);
}

void gic_eoi(uint32 intid)
{
    mmio_write32(GICC_BASE + GICC_EOIR, intid);
}

uint32 gic_get_intid(void)
{
    return mmio_read32(GICC_BASE + GICC_IAR);
}

void irq_init(void)
{
    gic_init();
}

void irq_eoi(uint8 irq)
{
    gic_eoi((uint32)irq);
}

void irq_mask(uint8 irq)
{
    uint32 n = irq / 32;
    uint32 bit = 1U << (irq % 32);
    mmio_write32(GICD_BASE + GICD_ICENABLER(n), bit);
}

void irq_unmask(uint8 irq)
{
    uint32 n = irq / 32;
    uint32 bit = 1U << (irq % 32);
    if (irq >= 32)
        *(volatile uint8 *)((uint64)GICD_BASE + 0x800 + irq) = 1;
    mmio_write32(GICD_BASE + GICD_ISENABLER(n), bit);
}
