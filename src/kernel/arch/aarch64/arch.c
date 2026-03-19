/*
 * aarch64 architecture abstraction implementation.
 * Provides the standard arch_*() interface for the common kernel code.
 */
#include "types.h"
#include "defs.h"
#include "arch.h"

extern void vectors(void);

static void vectors_setup(void)
{
    /* TODO: Write VBAR_EL1 with vectors address.
     * Requires proper alignment - vectors is in .align 11 section. */
    uint64 vbar = (uint64)&vectors;
    __asm__ volatile("msr vbar_el1, %0" : : "r"(vbar) : "memory");
    __asm__ volatile("isb" ::: "memory");
}

void arch_init(void)
{
    uart_init();
    uart_puts("xv6-uefi-aarch64: UART initialized\n");
    console_puts("[OK] UART initialized\n");

    gic_init();
    uart_puts("xv6-uefi-aarch64: GIC initialized\n");
    console_puts("[OK] GIC initialized\n");

    timer_init(100);
    uart_puts("xv6-uefi-aarch64: Timer initialized\n");
    console_puts("[OK] Timer initialized (100 Hz)\n");

    kbd_init();
    uart_puts("xv6-uefi-aarch64: Keyboard initialized\n");
    console_puts("[OK] Keyboard initialized\n");

    vectors_setup();
    uart_puts("xv6-uefi-aarch64: Exception vectors installed\n");
    console_puts("[OK] Exception vectors installed\n");
}

void arch_enable_irq(void)
{
    __asm__ volatile("msr daifclr, #0xf" ::: "memory");
}

void arch_disable_irq(void)
{
    __asm__ volatile("msr daifset, #0xf" ::: "memory");
}

void arch_halt(void)
{
    __asm__ volatile("wfi");
}

void arch_reboot(void)
{
    /* TODO: Implement proper reboot via PSCI or platform-specific method */
    while (1) __asm__ volatile("wfi");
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
