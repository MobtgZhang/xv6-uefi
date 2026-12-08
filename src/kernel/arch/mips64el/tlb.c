#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "cpu.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"

enum {
  TLB_VALID = 2,
  TLB_DIRTY = 4,
  TLB_CACHED = 3 << 3,
};

static uint tlb_size;

void kvminit(void)
{
  proc_mapstacks(0);
}

void mips_tlb_flush(void)
{
  MIPS_WRITE(2, 0, 0);
  MIPS_WRITE(3, 0, 0);
  for (uint slot = 0; slot < tlb_size; slot++) {
    MIPS_WRITE(0, 0, slot);
    MIPS_WRITE(10, 0, MIPS_DIRECT_BASE + ((uint64)slot << 13));
    asm volatile("tlbwi\n\tehb" ::: "memory");
  }
  MIPS_WRITE(10, 0, 0);
}

void kvminithart(void)
{
  tlb_size = ((MIPS_READ(16, 1) >> 25) & 63) + 1;
  MIPS_WRITE(5, 0, 0);
  MIPS_WRITE(6, 0, 0);
  mips_tlb_flush();
}

static uint64 tlb_entry(pte_t *entry)
{
  if (entry == 0 || (*entry & (PTE_V | PTE_U)) != (PTE_V | PTE_U))
    return 0;
  const uint64 physical = mips_phys((void *)pte_address(*entry));
  return (physical >> 6) | TLB_CACHED | TLB_VALID | ((*entry & PTE_W) ? TLB_DIRTY : 0);
}

int mips_tlb_refill(struct proc *process, uint64 address, int store)
{
  if (address >= process->sz || address >= USER_TOP)
    return -1;
  pte_t *entry = walk(process->pagetable, address, 0);
  if (entry == 0 || (*entry & PTE_V) == 0) {
    if (!vmfault(process->pagetable, process->sz, address, !store))
      return -1;
    entry = walk(process->pagetable, address, 0);
  }
  if ((*entry & PTE_U) == 0 || (store && (*entry & PTE_W) == 0))
    return -1;

  uint64 pair = address & ~(2UL * PGSIZE - 1);
  MIPS_WRITE(10, 0, pair);
  asm volatile("tlbp\n\tehb" ::: "memory");
  int index = MIPS_READ(0, 0);
  MIPS_WRITE(2, 0, tlb_entry(walk(process->pagetable, pair, 0)));
  MIPS_WRITE(3, 0, tlb_entry(walk(process->pagetable, pair + PGSIZE, 0)));
  if (index < 0)
    asm volatile("tlbwr\n\tehb" ::: "memory");
  else
    asm volatile("tlbwi\n\tehb" ::: "memory");
  return 0;
}

