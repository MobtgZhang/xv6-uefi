#include "defs.h"

void kvminit(void)
{
    proc_mapstacks(0);
}

void kvminithart(void)
{
}

void arch_switch_vm(pagetable_t user)
{
    register uint64 asid asm("$16") = 0;
    register uint64 root asm("$17") = ((uint64)user - KERNEL_DIRECT_BASE) >> PGSHIFT;
    asm volatile("memb; sys_call %2" : "+r"(asid), "+r"(root) : "i"(SW64_HMC_WRAP_ASID)
                 : "$1", "$22", "$23", "$24", "$25", "memory");
}
