#include "defs.h"

static pagetable_t kernel_table;
static pte_t pml4[512] __attribute__((aligned(PGSIZE)));
static pte_t user_root[512] __attribute__((aligned(PGSIZE)));

void kvminit(void)
{
    kernel_table = kvm_identity();
    memcpy(user_root, kernel_table, PGSIZE);
}

void arch_switch_vm(pagetable_t user)
{
    if (user)
        user_root[0] = user[0];
    pml4[0] = pte_table((uint64)(user ? user_root : kernel_table));
    asm volatile("mov %0, %%cr3" :: "r"(pml4) : "memory");
}

void kvminithart(void)
{
    uint64 cr0, cr4;
    wrmsr(0xc0000080, rdmsr(0xc0000080) | (1UL << 11));
    asm volatile("mov %%cr4, %0" : "=r"(cr4));
    cr4 &= ~((1UL << 7) | (1UL << 20) | (1UL << 21));
    asm volatile("mov %0, %%cr4" :: "r"(cr4) : "memory");
    arch_switch_vm(0);
    asm volatile("mov %%cr0, %0" : "=r"(cr0));
    asm volatile("mov %0, %%cr0" :: "r"(cr0 | (1UL << 16) | (1UL << 3)) : "memory");
}
