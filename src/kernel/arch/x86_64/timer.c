#include "types.h"
#include "defs.h"
#include "arch.h"
#include "traps.h"

#define PIT_CH0   0x40
#define PIT_CMD   0x43
#define PIT_FREQ  1193182

static volatile uint64 ticks_count = 0;

void timer_init(uint32 freq)
{
    uint32 divisor = PIT_FREQ / freq;
    outb(PIT_CMD, 0x36);
    outb(PIT_CH0, (uint8)(divisor & 0xFF));
    outb(PIT_CH0, (uint8)((divisor >> 8) & 0xFF));

    pic_unmask(IRQ_TIMER);
}

void timer_tick(void)
{
    ticks_count++;
}

uint64 timer_ticks(void)
{
    return ticks_count;
}
