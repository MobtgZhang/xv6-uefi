/*
 * MIPS64EL architecture abstraction implementation.
 */
#include "types.h"
#include "defs.h"
#include "arch.h"

void arch_init(void)
{
    uart_init();
    uart_puts("xv6-uefi-mips64el: UART initialized\n");
    console_puts("[OK] UART initialized\n");

    intc_init();
    uart_puts("xv6-uefi-mips64el: INTC initialized\n");
    console_puts("[OK] INTC initialized\n");

    timer_init(100);
    uart_puts("xv6-uefi-mips64el: Timer initialized\n");
    console_puts("[OK] Timer initialized (100 Hz)\n");

    kbd_init();
    uart_puts("xv6-uefi-mips64el: Keyboard initialized\n");
    console_puts("[OK] Keyboard initialized\n");

    extern void trap_entry(void);
    MTC0(15, 1, (uint64)trap_entry);
}

void arch_enable_irq(void)
{
    uint64 status = MFC0(12, 0);
    status |= ST_IE;
    MTC0(12, 0, status);
}

void arch_disable_irq(void)
{
    uint64 status = MFC0(12, 0);
    status &= ~ST_IE;
    MTC0(12, 0, status);
}

void arch_halt(void)
{
    wait_insn();
}

void arch_reboot(void)
{
    (void)0;
}

void arch_cpuinfo(void)
{
    uint64 prid = MFC0(15, 0);
    console_printf("CPU PRId: 0x%lx\n", prid);
}
