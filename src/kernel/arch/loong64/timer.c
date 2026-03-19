/*
 * LoongArch timer using TCFG/TVAL CSRs.
 */
#include "types.h"
#include "defs.h"
#include "arch.h"

#define CPU_FREQ_MHZ 1000

static volatile uint64 ticks_count = 0;

void timer_init(uint32 freq)
{
    uint64 period = CPU_FREQ_MHZ * 1000000 / freq;
    __builtin_loongarch_csrwr_d(period, 0x41);
    __builtin_loongarch_csrwr_d(period, 0x42);
}

void timer_tick(void)
{
    ticks_count++;
}

uint64 timer_ticks(void)
{
    return ticks_count;
}
