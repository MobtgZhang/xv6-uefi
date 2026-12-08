#include "defs.h"

extern char etext[], end[];
extern uint64 arena_start, arena_end;

void kvm_map_ram(pagetable_t table)
{
    kvmmap(table, KERNEL_BASE, KERNEL_BASE, (uint64)etext - KERNEL_BASE, PTE_R | PTE_X);
    kvmmap(table, (uint64)etext, (uint64)etext, (uint64)end - (uint64)etext, PTE_R | PTE_W);
    kvmmap(table, arena_start, arena_start, arena_end - arena_start, PTE_R | PTE_W);
}

pagetable_t kvm_identity(void)
{
    pagetable_t table = uvmcreate();
    if (!table || arena_start < MAXVA || KERNEL_BASE < MAXVA)
        panic("kernel direct map");
    kvm_map_ram(table);
    proc_mapstacks(table);
    return table;
}

#ifndef ARCH_RISCV64
uint64 arch_map_kstack(pagetable_t table, int slot, uint64 address)
{
    return address;
}

int arch_map_trapframe(pagetable_t table, uint64 address)
{
    return 0;
}

void arch_unmap_trapframe(pagetable_t table)
{
}
#endif
