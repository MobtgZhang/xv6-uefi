#ifndef _SPINLOCK_H_
#define _SPINLOCK_H_

#include "types.h"

struct spinlock {
    volatile uint32 locked;
    char *name;
};

void initlock(struct spinlock *lk, char *name);
void acquire(struct spinlock *lk);
void release(struct spinlock *lk);

#endif
