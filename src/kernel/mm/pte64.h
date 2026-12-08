#ifndef XV6_PTE64_H
#define XV6_PTE64_H

#define PTE_ADDRESS_MASK 0x0000fffffffff000UL

static inline uint64 pte_address(pte_t entry)
{
    return (entry & PTE_ADDRESS_MASK) + KERNEL_DIRECT_BASE;
}

static inline int pte_flags(pte_t entry)
{
    return (entry & PTE_V) | ((entry >> PTE_SOFTWARE_SHIFT) & (PTE_R | PTE_W | PTE_X | PTE_U));
}

static inline pte_t pte_encode_access(uint64 address, unsigned flags)
{
    return (address - KERNEL_DIRECT_BASE) | PTE_V |
           ((uint64)(flags & (PTE_R | PTE_W | PTE_X | PTE_U)) << PTE_SOFTWARE_SHIFT);
}

#endif
