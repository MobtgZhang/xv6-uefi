#include "defs.h"

extern char loong_refill[];

void kvminit(void)
{
    proc_mapstacks(0);
}

void kvminithart(void)
{
    __builtin_loongarch_csrwr_d(12 | (9 << 5) | (21 << 10) | (9 << 15) |
                               (30UL << 20) | (9UL << 25), 0x1c);
    __builtin_loongarch_csrwr_d(0, 0x1d);
    __builtin_loongarch_csrwr_d(12, 0x1e);
    __builtin_loongarch_csrwr_d(12, 0x8e);
    __builtin_loongarch_csrwr_d((uint64)loong_refill - KERNEL_DIRECT_BASE, 0x88);
    asm volatile("invtlb 0, $zero, $zero" ::: "memory");
}

void arch_switch_vm(pagetable_t user)
{
    __builtin_loongarch_csrwr_d((uint64)user - KERNEL_DIRECT_BASE, 0x19);
    asm volatile("dbar 0; invtlb 0, $zero, $zero" ::: "memory");
}
