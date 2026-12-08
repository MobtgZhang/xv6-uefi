#ifndef XV6_LOONG64_MMU_H
#define XV6_LOONG64_MMU_H

#define PTE_SOFTWARE_SHIFT 55
#include "../../mm/pte64.h"

static inline pte_t pte_table(uint64 address)
{
    return (address - KERNEL_DIRECT_BASE) | PTE_V;
}

static inline pte_t pte_leaf(uint64 address, unsigned flags)
{
    pte_t entry = pte_encode_access(address, flags);
    entry |= (1UL << 4) | (1UL << 7);
    if (flags & PTE_U)
        entry |= 3UL << 2;
    if (flags & PTE_W)
        entry |= 2 | (1UL << 8);
    if (!(flags & PTE_X))
        entry |= 1UL << 62;
    return entry;
}

#endif
