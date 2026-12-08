/*
 * LoongArch 64 architecture abstraction implementation.
 */
#include "types.h"
#include "defs.h"
#include "arch.h"

#define ACPI_GED_SLEEP_CONTROL (*(volatile uint8 *)0x80000000100e001cUL)
#define ACPI_GED_RESET (*(volatile uint8 *)0x80000000100e001eUL)
#define ACPI_GED_RESET_VALUE 0x42
#define ACPI_GED_SLEEP_S5 (5 << 2)
#define ACPI_GED_SLEEP_ENABLE (1 << 5)

void arch_init(void)
{
    uart_init();
    timer_init(100);
}

void arch_enable_irq(void)
{
    uint64 crmd = __builtin_loongarch_csrrd_d(LOONGARCH_CSR_CRMD);
    crmd |= CSR_CRMD_IE;
    __builtin_loongarch_csrwr_d(crmd, LOONGARCH_CSR_CRMD);
}

void arch_disable_irq(void)
{
    uint64 crmd = __builtin_loongarch_csrrd_d(LOONGARCH_CSR_CRMD);
    crmd &= ~CSR_CRMD_IE;
    __builtin_loongarch_csrwr_d(crmd, LOONGARCH_CSR_CRMD);
}

void arch_halt(void)
{
    idle();
}

void arch_reboot(void)
{
    ACPI_GED_RESET = ACPI_GED_RESET_VALUE;
}

void arch_poweroff(void)
{
    ACPI_GED_SLEEP_CONTROL = ACPI_GED_SLEEP_S5 | ACPI_GED_SLEEP_ENABLE;
}

void arch_cpuinfo(void)
{
    uint64 cpuid = __builtin_loongarch_csrrd_d(LOONGARCH_CSR_CPUID);
    console_printf("CPU ID: 0x%lx\n", cpuid);
}
