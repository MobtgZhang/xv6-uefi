/*
 * LoongArch 64 architecture abstraction implementation.
 */
#include "types.h"
#include "defs.h"
#include "arch.h"

void arch_init(void)
{
    uart_init();
    uart_puts("xv6-uefi-loong64: UART initialized\n");
    console_puts("[OK] UART initialized\n");

    extioi_init();
    uart_puts("xv6-uefi-loong64: EXTIOI initialized\n");
    console_puts("[OK] EXTIOI initialized\n");

    timer_init(100);
    uart_puts("xv6-uefi-loong64: Timer initialized\n");
    console_puts("[OK] Timer initialized (100 Hz)\n");

    kbd_init();
    uart_puts("xv6-uefi-loong64: Keyboard initialized\n");
    console_puts("[OK] Keyboard initialized\n");

    extern void trap_entry(void);
    __builtin_loongarch_csrwr_d((uint64)trap_entry, LOONGARCH_CSR_EENTRY);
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
    (void)0;
}

void arch_cpuinfo(void)
{
    uint64 cpuid = __builtin_loongarch_csrrd_d(LOONGARCH_CSR_CPUID);
    console_printf("CPU ID: 0x%lx\n", cpuid);
}
