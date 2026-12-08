/*
 * MIPS64EL architecture abstraction implementation.
 */
#include "types.h"
#include "defs.h"
#include "arch.h"

#define LOONGSON3_PM_CONTROL (*(volatile uint8 *)0xffffffffb0080010UL)
#define LOONGSON3_PM_RESET 0x00
#define LOONGSON3_PM_POWEROFF 0xff

void arch_init(void)
{
}

void arch_enable_irq(void)
{
    uint64 status = MIPS_READ(12, 0);
    status |= MIPS_IE;
    MIPS_WRITE(12, 0, status);
}

void arch_disable_irq(void)
{
    uint64 status = MIPS_READ(12, 0);
    status &= ~MIPS_IE;
    MIPS_WRITE(12, 0, status);
}

void arch_halt(void)
{
    asm volatile("wait");
}

void arch_reboot(void)
{
    LOONGSON3_PM_CONTROL = LOONGSON3_PM_RESET;
}

void arch_poweroff(void)
{
    LOONGSON3_PM_CONTROL = LOONGSON3_PM_POWEROFF;
}

void arch_cpuinfo(void)
{
    uint64 prid = MIPS_READ(15, 0);
    console_printf("CPU PRId: 0x%lx\n", prid);
}
