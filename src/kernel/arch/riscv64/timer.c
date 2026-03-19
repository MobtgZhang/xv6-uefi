/*
 * RISC-V timer using SBI set_timer.
 * Uses SIE_STIE for supervisor timer interrupts.
 */
#include "types.h"
#include "defs.h"
#include "arch.h"

#define SBI_EXT_TIMER  0x54494D45
#define SBI_TIMER_SET  0

static volatile uint64 ticks_count = 0;
static uint64 timer_interval = 125000;

static void sbi_set_timer(uint64 time)
{
    register uint64 a0 asm("a0") = time;
    register uint64 a6 asm("a6") = SBI_TIMER_SET;
    register uint64 a7 asm("a7") = SBI_EXT_TIMER;
    asm volatile("ecall" : "+r"(a0) : "r"(a6), "r"(a7) : "memory");
}

void timer_init(uint32 freq)
{
    timer_interval = 12500000 / freq;
    uint64 now;
    asm volatile("rdtime %0" : "=r"(now));
    sbi_set_timer(now + timer_interval);
    CSR_SET(sie, SIE_STIE);
}

void timer_tick(void)
{
    ticks_count++;
    uint64 now;
    asm volatile("rdtime %0" : "=r"(now));
    sbi_set_timer(now + timer_interval);
}

uint64 timer_ticks(void)
{
    return ticks_count;
}
