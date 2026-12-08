#include "defs.h"
#include "spinlock.h"

enum { COUNT_INTERVAL = 4000000 };

void timer_start(void)
{
    MIPS_WRITE(11, 0, (uint32)MIPS_READ(9, 0) + (uint32)COUNT_INTERVAL);
}

void timer_tick(void)
{
  timer_start();
  clock_tick();
  uartintr();
}
