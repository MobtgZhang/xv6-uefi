#include "param.h"
#include "types.h"
#include "memlayout.h"
#include "elf.h"
#include "cpu.h"
#include "defs.h"
#include "spinlock.h"
#include "proc.h"
#include "fs.h"

/*
 * the kernel's page table.
 */
pagetable_t kernel_pagetable;

extern char trampoline[]; // trampoline.S

uint64
arch_map_kstack(pagetable_t table, int slot, uint64 address)
{
  uint64 va = KSTACK(slot);
  kvmmap(table, va, address, PGSIZE, PTE_R | PTE_W);
  return va;
}

int
arch_map_trapframe(pagetable_t table, uint64 address)
{
  if (mappages(table, TRAMPOLINE, PGSIZE, (uint64)trampoline, PTE_R | PTE_X) < 0)
    return -1;
  if (mappages(table, TRAPFRAME, PGSIZE, address, PTE_R | PTE_W) < 0) {
    uvmunmap(table, TRAMPOLINE, 1, 0);
    return -1;
  }
  return 0;
}

void
arch_unmap_trapframe(pagetable_t table)
{
  uvmunmap(table, TRAMPOLINE, 1, 0);
  uvmunmap(table, TRAPFRAME, 1, 0);
}

// Make a direct-map page table for the kernel.
pagetable_t
kvmmake(void)
{
  pagetable_t kpgtbl;

  kpgtbl = (pagetable_t)kalloc();
  if (kpgtbl == 0)
    panic("kernel pagetable");
  memset(kpgtbl, 0, PGSIZE);

  // uart registers
  kvmmap(kpgtbl, UART0, UART0, PGSIZE, PTE_R | PTE_W);

  // virtio mmio disk interface
  kvmmap(kpgtbl, VIRTIO0, VIRTIO0, PGSIZE, PTE_R | PTE_W);

  // PLIC
  kvmmap(kpgtbl, PLIC, PLIC, 0x4000000, PTE_R | PTE_W);

  kvm_map_ram(kpgtbl);

  // map the trampoline for trap entry/exit to
  // the highest virtual address in the kernel.
  kvmmap(kpgtbl, TRAMPOLINE, (uint64)trampoline, PGSIZE, PTE_R | PTE_X);

  // allocate and map a kernel stack for each process.
  proc_mapstacks(kpgtbl);

  return kpgtbl;
}

// Initialize the kernel_pagetable, shared by all CPUs.
void
kvminit(void)
{
  kernel_pagetable = kvmmake();
}

// Switch the current CPU's h/w page table register to
// the kernel's page table, and enable paging.
void
kvminithart()
{
  // wait for any previous writes to the page table memory to finish.
  sfence_vma();

  w_satp(MAKE_SATP(kernel_pagetable));

  // flush stale entries from the TLB.
  sfence_vma();
}

