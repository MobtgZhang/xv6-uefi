#ifndef XV6_AARCH64_MMU_H
#define XV6_AARCH64_MMU_H

#define PTE_SOFTWARE_SHIFT 54
#include "../../mm/pte64.h"

static inline pte_t pte_table(uint64 address)
{
    return address | 3;
}

static inline pte_t pte_leaf(uint64 address, unsigned flags)
{
    pte_t entry = pte_encode_access(address, flags);
    entry |= 3 | (1UL << 10) | (3UL << 8);
    if (!(flags & PTE_U) && address < 0x40000000UL)
        entry |= 1UL << 2;
    if (flags & PTE_U)
        entry |= (1UL << 6) | (1UL << 53) | (1UL << 11);
    if (!(flags & PTE_W))
        entry |= 1UL << 7;
    if (!(flags & PTE_X) || !(flags & PTE_U))
        entry |= 1UL << 54;
    if (!(flags & PTE_X))
        entry |= 1UL << 53;
    return entry;
}

#endif
