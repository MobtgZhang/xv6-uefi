#ifndef _MEMLAYOUT_H_
#define _MEMLAYOUT_H_

#define KERNEL_BASE     0x100000
#define KERNEL_STACK_SZ 0x4000

#define PGSIZE          4096
#define PGSHIFT         12
#define PGMASK          (PGSIZE - 1)
#define PGROUNDUP(a)    (((a) + PGSIZE - 1) & ~PGMASK)
#define PGROUNDDOWN(a)  ((a) & ~PGMASK)

#define V2P(a)          ((uint64)(a))
#define P2V(a)          ((void*)(a))

#endif
