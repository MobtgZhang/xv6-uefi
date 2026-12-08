#include "types.h"
#include "spinlock.h"

#include "proc.h"
#include "defs.h"

void initlock(struct spinlock *lk, char *name)
{
    lk->name = name;
    lk->locked = 0;
    lk->cpu = NULL;
}

void acquire(struct spinlock *lk)
{
    push_off();
    if (holding(lk))
        panic("acquire");
    while (__atomic_exchange_n(&lk->locked, 1, __ATOMIC_ACQUIRE) != 0)
        ;
    lk->cpu = mycpu();
}

void release(struct spinlock *lk)
{
    if (!holding(lk))
        panic("release");
    lk->cpu = NULL;
    __atomic_store_n(&lk->locked, 0, __ATOMIC_RELEASE);
    pop_off();
}

int holding(struct spinlock *lk)
{
    return lk->locked && lk->cpu == mycpu();
}

void push_off(void)
{
    int enabled = intr_get();
    intr_off();
    struct cpu *cpu = mycpu();
    if (cpu->noff++ == 0)
        cpu->intena = enabled;
}

void pop_off(void)
{
    struct cpu *cpu = mycpu();
    if (intr_get() || cpu->noff < 1)
        panic("pop_off");
    if (--cpu->noff == 0 && cpu->intena)
        intr_on();
}
