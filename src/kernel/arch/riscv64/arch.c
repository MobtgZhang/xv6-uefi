/*
 * RISC-V 64 architecture abstraction implementation.
 */
#include "types.h"
#include "defs.h"
#include "arch.h"

extern void trap_vector(void);

void arch_init(void)
{
    uart_init();
    uart_puts("xv6-uefi-riscv64: UART initialized\n");
    console_puts("[OK] UART initialized\n");

    irq_init();
    CSR_SET(sie, SIE_SEIE);
    uart_puts("xv6-uefi-riscv64: PLIC initialized\n");
    console_puts("[OK] PLIC initialized\n");

    timer_init(100);
    uart_puts("xv6-uefi-riscv64: Timer initialized\n");
    console_puts("[OK] Timer initialized (100 Hz)\n");

    kbd_init();
    uart_puts("xv6-uefi-riscv64: Keyboard initialized\n");
    console_puts("[OK] Keyboard initialized\n");

    CSR_WRITE(stvec, (uint64)trap_vector);
    uart_puts("xv6-uefi-riscv64: Trap vector set\n");
    console_puts("[OK] Trap vector set\n");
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

void arch_reboot(void)
{
    for (;;)
        wfi();
}

void arch_cpuinfo(void)
{
    uint64 hartid;
    asm volatile("csrr %0, mhartid" : "=r"(hartid));
    console_printf("RISC-V 64-bit, Hart ID: %lu\n", (unsigned long)hartid);
}
