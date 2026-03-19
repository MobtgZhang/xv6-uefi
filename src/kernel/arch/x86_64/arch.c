/*
 * x86_64 architecture abstraction implementation.
 * Provides the standard arch_*() interface for the common kernel code.
 */
#include "types.h"
#include "defs.h"
#include "arch.h"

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

    kbd_init();
    uart_puts("xv6-uefi-x86-64: Keyboard initialized\n");
    console_puts("[OK] Keyboard initialized\n");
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
    lidt((void*)0);
    asm volatile("int $0x03");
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
