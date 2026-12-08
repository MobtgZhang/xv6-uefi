#include "defs.h"

static uint64 period;

static void arm_timer(void)
{
    register uint64 count asm("$16") = period;
    asm volatile("sys_call %1" : "+r"(count) : "i"(SW64_HMC_WRTIMER)
                 : "$1", "$22", "$23", "$24", "$25", "memory");
}

void timer_init(uint32 frequency)
{
    period = 1000000000UL / frequency;
    arm_timer();
}

void timer_tick(void)
{
    arm_timer();
    clock_tick();
    uartintr();
}
