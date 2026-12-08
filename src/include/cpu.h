#ifndef XV6_CPU_H
#define XV6_CPU_H

#include "memlayout.h"

#ifndef __ASSEMBLER__
#include "arch.h"

typedef uint64 pte_t;
typedef uint64 *pagetable_t;

enum {
    PTE_V = 1 << 0,
    PTE_R = 1 << 1,
    PTE_W = 1 << 2,
    PTE_X = 1 << 3,
    PTE_U = 1 << 4,
};

#include "mmu.h"
#endif

#ifndef PT_LEVELS
#define PT_LEVELS 3
#endif
#define PT_INDEX_BITS (PGSHIFT - 3)
#define PT_ENTRIES (1 << PT_INDEX_BITS)
#define PXSHIFT(level) (PGSHIFT + (PT_INDEX_BITS * (level)))
#define PX(level, va) (((va) >> PXSHIFT(level)) & (PT_ENTRIES - 1))

#endif
