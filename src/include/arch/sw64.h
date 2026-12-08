#ifndef XV6_SW64_H
#define XV6_SW64_H

#include "sw64_regs.h"

#define USER_ELF_MACHINE 0x9916

static inline uint64 sw64_status(void)
{
    register uint64 status asm("$0");
    asm volatile("sys_call 0x36" : "=r"(status) :: "$1", "$16", "$22", "$23", "$24", "$25");
    return status;
}

static inline int intr_get(void) { return (sw64_status() & 7) == 0; }
static inline void intr_on(void) { arch_enable_irq(); }
static inline void intr_off(void) { arch_disable_irq(); }
static inline uint64 r_tp(void) { return 0; }
static inline uint64 r_sp(void)
{
    uint64 stack;
    asm volatile("mov $30, %0" : "=r"(stack));
    return stack;
}

static inline void wait_for_interrupt(void)
{
    intr_on();
    asm volatile("nop" ::: "memory");
    intr_off();
}

static inline void arch_sync_code(uint64 address, uint64 size)
{
    (void)address;
    (void)size;
    asm volatile("memb; imemb" ::: "memory");
}

static inline void io_fence(void)
{
    asm volatile("memb" ::: "memory");
}

#endif
