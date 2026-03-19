#ifndef _ARCH_AARCH64_H_
#define _ARCH_AARCH64_H_

#include "types.h"

static inline void wfi(void) {
    asm volatile("wfi");
}

static inline void isb(void) {
    asm volatile("isb" ::: "memory");
}

static inline void dsb(void) {
    asm volatile("dsb sy" ::: "memory");
}

static inline void dmb(void) {
    asm volatile("dmb sy" ::: "memory");
}

static inline uint64 mrs_daif(void) {
    uint64 val;
    asm volatile("mrs %0, daif" : "=r"(val));
    return val;
}

static inline void msr_daifclr(uint64 bits) {
    asm volatile("msr daifclr, %0" : : "i"(0xF));
    (void)bits;
}

static inline void msr_daifset(uint64 bits) {
    asm volatile("msr daifset, %0" : : "i"(0xF));
    (void)bits;
}

static inline uint64 mrs_mpidr(void) {
    uint64 val;
    asm volatile("mrs %0, mpidr_el1" : "=r"(val));
    return val;
}

static inline uint64 mrs_midr(void) {
    uint64 val;
    asm volatile("mrs %0, midr_el1" : "=r"(val));
    return val;
}

static inline uint32 mmio_read32(uint64 addr) {
    return *(volatile uint32 *)addr;
}

static inline void mmio_write32(uint64 addr, uint32 val) {
    *(volatile uint32 *)addr = val;
}

/* aarch64-specific function declarations */
void    gic_init(void);
void    gic_eoi(uint32 intid);
uint32  gic_get_intid(void);

#endif
