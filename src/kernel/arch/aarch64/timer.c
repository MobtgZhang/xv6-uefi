/*
 * ARM Generic Timer using CNTV (Virtual Counter-Timer).
 * CNTFRQ_EL0, CNTV_CTL_EL0, CNTV_TVAL_EL0.
 */
#include "types.h"
#include "defs.h"
#include "arch.h"

static volatile uint64 ticks_count = 0;

/* Read CNTFRQ_EL0 - counter frequency in Hz */
static uint32 read_cntfrq(void)
{
    uint64 val;
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(val));
    return (uint32)val;
}

void timer_init(uint32 freq)
{
    uint32 cntfrq = read_cntfrq();
    if (cntfrq == 0)
        cntfrq = 62500000; /* typical QEMU virt default */

    /* Timer reload = cntfrq / freq */
    uint32 reload = cntfrq / freq;

    /* Disable timer, set TVAL, enable */
    __asm__ volatile("msr cntv_ctl_el0, xzr");
    __asm__ volatile("msr cntv_tval_el0, %0" : : "r"((uint64)reload));
    __asm__ volatile("mov x0, #1; msr cntv_ctl_el0, x0");

    /* TODO: Route CNTV IRQ to GIC, enable interrupt */
}

void timer_tick(void)
{
    ticks_count++;
}

uint64 timer_ticks(void)
{
    return ticks_count;
}
