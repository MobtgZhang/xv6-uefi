/*
 * aarch64 architecture abstraction implementation.
 * Provides the standard arch_*() interface for the common kernel code.
 */
#include "types.h"
#include "defs.h"
#include "arch.h"

#define PSCI_SYSTEM_OFF   0x84000008UL
#define PSCI_SYSTEM_RESET 0x84000009UL

void arch_init(void)
{
    uart_init();
    gic_init();
    timer_init(100);
}

void arch_enable_irq(void)
{
    __asm__ volatile("msr daifclr, #2" ::: "memory");
}

void arch_disable_irq(void)
{
    __asm__ volatile("msr daifset, #0xf" ::: "memory");
}

void arch_halt(void)
{
    __asm__ volatile("wfi");
}

static void psci_system_call(uint64 function)
{
    register uint64 call asm("x0") = function;
    asm volatile("hvc #0" : "+r"(call) :: "memory");
}

void arch_reboot(void)
{
    psci_system_call(PSCI_SYSTEM_RESET);
}

void arch_poweroff(void)
{
    psci_system_call(PSCI_SYSTEM_OFF);
}

void arch_cpuinfo(void)
{
    uint64 midr = mrs_midr();
    uint32 implementer = (midr >> 24) & 0xFF;
    uint32 variant = (midr >> 20) & 0xF;
    uint32 partnum = (midr >> 4) & 0xFFF;
    uint32 revision = midr & 0xF;

    console_printf("CPU MIDR_EL1: 0x%lx\n", midr);
    console_printf("  Implementer: 0x%x  PartNum: 0x%x  Variant: %d  Revision: %d\n",
        implementer, partnum, variant, revision);
}
