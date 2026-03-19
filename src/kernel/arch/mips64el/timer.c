/*
 * MIPS64 timer using CP0 Count/Compare.
 */
#include "types.h"
#include "defs.h"
#include "arch.h"
#include "traps.h"

static volatile uint64 ticks_count = 0;

void timer_init(uint32 freq)
{
    MTC0(9, 0, 0);
    MTC0(11, 0, 50000000 / freq);
}

void timer_tick(void)
{
    ticks_count++;
    uint64 cmp = MFC0(11, 0) + (50000000 / 100);
    MTC0(11, 0, cmp);
}

uint64 timer_ticks(void)
{
    return ticks_count;
}
