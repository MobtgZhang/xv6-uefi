#ifndef _MEMLAYOUT_H_
#define _MEMLAYOUT_H_

#include "platform.h"

#ifndef PGSHIFT
#define PGSHIFT         12
#endif
#define PGSIZE          (1 << PGSHIFT)
#define PGMASK          (PGSIZE - 1)
#define PGROUNDUP(a)    (((a) + PGSIZE - 1) & ~PGMASK)
#define PGROUNDDOWN(a)  ((a) & ~PGMASK)
#define USER_TOP        (MAXVA - 2 * PGSIZE)

#endif
