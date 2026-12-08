#include "defs.h"

static pagetable_t kernel_table;
static pte_t user_root[512] __attribute__((aligned(PGSIZE)));

void kvminit(void)
{
    kernel_table = kvm_identity();
    memcpy(user_root, kernel_table, PGSIZE);
    kvmmap(kernel_table, 0x08000000, 0x08000000, PGSIZE, PTE_R | PTE_W);
    kvmmap(kernel_table, 0x08010000, 0x08010000, PGSIZE, PTE_R | PTE_W);
    kvmmap(kernel_table, 0x09000000, 0x09000000, PGSIZE, PTE_R | PTE_W);
    kvmmap(kernel_table, VIRTIO0, VIRTIO0, VIRTIO_SLOTS * VIRTIO_STRIDE, PTE_R | PTE_W);
}

void arch_switch_vm(pagetable_t user)
{
    if (user)
        user_root[0] = user[0];
    uint64 root = (uint64)(user ? user_root : kernel_table);
    asm volatile("dsb ishst; msr ttbr0_el1, %0; isb; tlbi vmalle1; dsb ish; isb"
                 :: "r"(root) : "memory");
}

void kvminithart(void)
{
    uint64 sctlr;
    uint64 tcr = 25 | (1UL << 8) | (1UL << 10) | (3UL << 12) |
                 (1UL << 23) | (2UL << 32);
    asm volatile("mrs %0, sctlr_el1" : "=r"(sctlr));
    asm volatile("dsb sy; msr sctlr_el1, %0; isb" :: "r"(sctlr & ~1UL) : "memory");
    asm volatile("msr mair_el1, %0; msr tcr_el1, %1; isb"
                 :: "r"(0x04ffUL), "r"(tcr) : "memory");
    arch_switch_vm(0);
    asm volatile("msr sctlr_el1, %0; isb"
                 :: "r"((sctlr | 1UL | (1UL << 2) | (1UL << 12)) & ~(1UL << 19)) : "memory");
}
