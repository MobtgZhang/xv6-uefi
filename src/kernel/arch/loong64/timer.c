/*
 * LoongArch timer using TCFG/TVAL CSRs.
 */
#include "types.h"
#include "defs.h"
#include "arch.h"

void timer_init(uint32 freq)
{
    uint64 base, ratio;
    asm volatile("cpucfg %0, %1" : "=r"(base) : "r"(4UL));
    asm volatile("cpucfg %0, %1" : "=r"(ratio) : "r"(5UL));
    uint64 scale = ratio >> 16;
    if (!base || !scale)
        panic("LoongArch timer frequency");
    uint64 period = base * (ratio & 0xffff) / scale / freq;
    __builtin_loongarch_csrwr_d(1, LOONGARCH_CSR_TICLR);
    __builtin_loongarch_csrwr_d((period & ~3UL) | 3, LOONGARCH_CSR_TCFG);
}

void timer_tick(void)
{
    __builtin_loongarch_csrwr_d(1, LOONGARCH_CSR_TICLR);
    clock_tick();
    uartintr();
}
