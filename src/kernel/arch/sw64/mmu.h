#ifndef XV6_SW64_MMU_H
#define XV6_SW64_MMU_H

#define SW64_PTE_FOR  0x0002UL
#define SW64_PTE_FOW  0x0004UL
#define SW64_PTE_FOE  0x0008UL
#define SW64_PTE_LEAF 0x0040UL
#define SW64_PTE_KERN 0x2000UL
#define SW64_PFN_SHIFT 24

static inline pte_t pte_table(uint64 address)
{
    return (((address - KERNEL_DIRECT_BASE) >> PGSHIFT) << SW64_PFN_SHIFT) | PTE_V;
}

static inline uint64 pte_address(pte_t pte)
{
    return KERNEL_DIRECT_BASE + ((pte >> SW64_PFN_SHIFT) << PGSHIFT);
}

static inline pte_t pte_leaf(uint64 address, int flags)
{
    pte_t pte = pte_table(address) | SW64_PTE_LEAF;
    if (!(flags & PTE_R)) pte |= SW64_PTE_FOR;
    if (!(flags & PTE_W)) pte |= SW64_PTE_FOW;
    if (!(flags & PTE_X)) pte |= SW64_PTE_FOE;
    if (!(flags & PTE_U))
        pte |= SW64_PTE_KERN | SW64_PTE_FOR | SW64_PTE_FOW | SW64_PTE_FOE;
    return pte;
}

static inline int pte_flags(pte_t pte)
{
    if (!(pte & SW64_PTE_LEAF))
        return pte & PTE_V;
    return (pte & PTE_V) |
        (pte & SW64_PTE_FOR ? 0 : PTE_R) |
        (pte & SW64_PTE_FOW ? 0 : PTE_W) |
        (pte & SW64_PTE_FOE ? 0 : PTE_X) |
        (pte & SW64_PTE_KERN ? 0 : PTE_U);
}

#endif
