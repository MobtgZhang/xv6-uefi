/*
 * x86_64 architecture abstraction implementation.
 * Provides the standard arch_*() interface for the common kernel code.
 */
#include "types.h"
#include "defs.h"
#include "arch.h"

#define PIIX4_PM_BASE_CONFIG 0x80000b40U
#define PM1_CONTROL_OFFSET 4
#define PM1_SLEEP_ENABLE (1 << 13)
#define RESET_CONTROL_PORT 0xcf9
#define RESET_SYSTEM 0x06

void arch_init(void)
{
    uart_init();
    uart_puts("xv6-uefi-x86-64: UART initialized\n");
    console_puts("[OK] UART initialized\n");

    gdt_init();
    uart_puts("xv6-uefi-x86-64: GDT initialized\n");
    console_puts("[OK] GDT initialized\n");

    idt_init();
    uart_puts("xv6-uefi-x86-64: IDT initialized\n");
    console_puts("[OK] IDT initialized\n");

    pic_init();
    uart_puts("xv6-uefi-x86-64: PIC initialized\n");
    console_puts("[OK] PIC initialized\n");

    timer_init(100);
    uart_puts("xv6-uefi-x86-64: Timer initialized\n");
    console_puts("[OK] Timer initialized (100 Hz)\n");

}

void arch_enable_irq(void)
{
    sti();
}

void arch_disable_irq(void)
{
    cli();
}

void arch_halt(void)
{
    hlt();
}

void arch_reboot(void)
{
    outb(RESET_CONTROL_PORT, RESET_SYSTEM);
}

void arch_poweroff(void)
{
    outl(0xcf8, PIIX4_PM_BASE_CONFIG);
    uint16 pm_base = inl(0xcfc) & 0xffc0;
    outw(pm_base + PM1_CONTROL_OFFSET, PM1_SLEEP_ENABLE);
}

void arch_cpuinfo(void)
{
    uint32 eax, ebx, ecx, edx;
    char vendor[13];

    asm volatile("cpuid"
        : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx)
        : "a"(0));

    *(uint32*)(vendor + 0) = ebx;
    *(uint32*)(vendor + 4) = edx;
    *(uint32*)(vendor + 8) = ecx;
    vendor[12] = 0;

    console_printf("CPU Vendor: %s\n", vendor);

    asm volatile("cpuid"
        : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx)
        : "a"(1));

    uint32 family   = (eax >> 8) & 0xF;
    uint32 model    = (eax >> 4) & 0xF;
    uint32 stepping = eax & 0xF;
    console_printf("Family: %d  Model: %d  Stepping: %d\n",
        (int)family, (int)model, (int)stepping);
}
