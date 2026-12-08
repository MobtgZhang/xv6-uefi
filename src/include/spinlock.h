#ifndef _SPINLOCK_H_
#define _SPINLOCK_H_

#include "types.h"

struct cpu;

struct spinlock {
    volatile uint32 locked;
    char *name;
    struct cpu *cpu;
};

void initlock(struct spinlock *lk, char *name);
void acquire(struct spinlock *lk);
void release(struct spinlock *lk);

#endif
