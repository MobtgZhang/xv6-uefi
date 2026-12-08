#ifndef XV6_X86_64_MMU_H
#define XV6_X86_64_MMU_H

#define PTE_SOFTWARE_SHIFT 51
#include "../../mm/pte64.h"

static inline pte_t pte_table(uint64 address)
{
    return address | 7;
}

static inline pte_t pte_leaf(uint64 address, unsigned flags)
{
    pte_t entry = pte_encode_access(address, flags);
    if (flags & PTE_W)
        entry |= 2;
    if (flags & PTE_U)
        entry |= 4;
    if (!(flags & PTE_X))
        entry |= 1UL << 63;
    return entry;
}

#endif
