/*
 * RISC-V 64 architecture abstraction implementation.
 */
#include "types.h"
#include "defs.h"
#include "arch.h"

#define SBI_EXT_SRST 0x53525354UL
#define SBI_SHUTDOWN 0
#define SBI_COLD_REBOOT 1

void arch_init(void)
{
    irq_init();
}

void arch_enable_irq(void)
{
    CSR_SET(sstatus, SSTATUS_SIE);
}

void arch_disable_irq(void)
{
    CSR_CLEAR(sstatus, SSTATUS_SIE);
}

void arch_halt(void)
{
    wfi();
}

static void sbi_system_reset(uint64 type)
{
    register uint64 reset_type asm("a0") = type;
    register uint64 reason asm("a1") = 0;
    register uint64 function asm("a6") = 0;
    register uint64 extension asm("a7") = SBI_EXT_SRST;
    asm volatile("ecall" : "+r"(reset_type), "+r"(reason)
                 : "r"(function), "r"(extension) : "memory");
}

void arch_reboot(void)
{
    sbi_system_reset(SBI_COLD_REBOOT);
}

void arch_poweroff(void)
{
    sbi_system_reset(SBI_SHUTDOWN);
}

void arch_cpuinfo(void)
{
    console_printf("RISC-V 64-bit, Hart ID: %d\n", cpuid());
}
