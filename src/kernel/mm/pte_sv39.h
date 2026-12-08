#ifndef XV6_PTE_SV39_H
#define XV6_PTE_SV39_H

static inline uint64 pte_address(pte_t entry)
{
    return KERNEL_DIRECT_BASE + ((entry >> 10) << PGSHIFT);
}

static inline int pte_flags(pte_t entry)
{
    return entry & (PTE_V | PTE_R | PTE_W | PTE_X | PTE_U);
}

static inline pte_t pte_table(uint64 address)
{
    return (((address - KERNEL_DIRECT_BASE) >> PGSHIFT) << 10) | PTE_V;
}

static inline pte_t pte_leaf(uint64 address, unsigned flags)
{
    return pte_table(address) | flags | (1UL << 6) | (1UL << 7);
}

#endif
