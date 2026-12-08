#include "defs.h"

#define CORE4_SPBU_POWER (*(volatile uint64 *)(KERNEL_DIRECT_BASE + 0x803000050000UL))
#define CORE4_RESET 0
#define CORE4_POWEROFF 1

void arch_init(void)
{
    timer_init(100);
}

static void set_ipl(uint64 level)
{
    register uint64 argument asm("$16") = level;
    asm volatile("sys_call %1" : "+r"(argument) : "i"(SW64_HMC_SWPIPL)
                 : "$0", "$1", "$22", "$23", "$24", "$25", "memory");
}

void arch_enable_irq(void) { set_ipl(0); }
void arch_disable_irq(void) { set_ipl(7); }

void arch_halt(void)
{
    asm volatile("sys_call %0" :: "i"(SW64_HMC_HALT) : "memory");
}

void arch_reboot(void)
{
    CORE4_SPBU_POWER = CORE4_RESET;
    asm volatile("memb" ::: "memory");
}

void arch_poweroff(void)
{
    CORE4_SPBU_POWER = CORE4_POWEROFF;
    asm volatile("memb" ::: "memory");
}

void arch_cpuinfo(void) { console_printf("SW64 Core4\n"); }
