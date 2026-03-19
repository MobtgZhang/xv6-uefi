#ifndef _ARCH_RISCV64_H_
#define _ARCH_RISCV64_H_

#include "types.h"

static inline void wfi(void) {
    asm volatile("wfi");
}

static inline void fence(void) {
    asm volatile("fence" ::: "memory");
}

static inline void fence_i(void) {
    asm volatile("fence.i" ::: "memory");
}

#define CSR_READ(csr) ({            \
    uint64 __val;                   \
    asm volatile("csrr %0, " #csr  \
        : "=r"(__val));             \
    __val;                          \
})

#define CSR_WRITE(csr, val)             \
    asm volatile("csrw " #csr ", %0"   \
        : : "r"((uint64)(val)))

#define CSR_SET(csr, val)               \
    asm volatile("csrs " #csr ", %0"   \
        : : "r"((uint64)(val)))

#define CSR_CLEAR(csr, val)             \
    asm volatile("csrc " #csr ", %0"   \
        : : "r"((uint64)(val)))

/* RISC-V CSR bit definitions */
#define SSTATUS_SIE     (1UL << 1)
#define SSTATUS_SPIE    (1UL << 5)
#define SSTATUS_SPP     (1UL << 8)

#define SIE_SSIE        (1UL << 1)
#define SIE_STIE        (1UL << 5)
#define SIE_SEIE        (1UL << 9)

#define SCAUSE_INT      (1UL << 63)

static inline uint32 mmio_read32(uint64 addr) {
    return *(volatile uint32 *)addr;
}

static inline void mmio_write32(uint64 addr, uint32 val) {
    *(volatile uint32 *)addr = val;
}

/* riscv64-specific function declarations */
void    plic_init(void);
uint32  plic_claim(void);
void    plic_complete(uint32 irq);

#endif
