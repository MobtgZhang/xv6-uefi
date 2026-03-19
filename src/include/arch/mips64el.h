#ifndef _ARCH_MIPS64EL_H_
#define _ARCH_MIPS64EL_H_

#include "types.h"

static inline void wait_insn(void) {
    asm volatile("wait");
}

static inline void sync_insn(void) {
    asm volatile("sync" ::: "memory");
}

static inline void ehb(void) {
    asm volatile("ehb");
}

/* CP0 register access macros */
#define MFC0(rd, sel) ({                            \
    uint64 __val;                                   \
    asm volatile("dmfc0 %0, $" #rd ", " #sel        \
        : "=r"(__val));                             \
    __val;                                          \
})

#define MTC0(rd, sel, val)                          \
    asm volatile("dmtc0 %0, $" #rd ", " #sel        \
        : : "r"((uint64)(val)))

/* CP0 register numbers */
#define CP0_STATUS      12
#define CP0_CAUSE       13
#define CP0_EPC         14
#define CP0_PRID        15
#define CP0_COUNT       9
#define CP0_COMPARE     11
#define CP0_EBASE       15

/* Status register bits */
#define ST_IE           (1U << 0)
#define ST_EXL          (1U << 1)
#define ST_ERL          (1U << 2)
#define ST_IM_SHIFT     8
#define ST_IM_MASK      (0xFF << ST_IM_SHIFT)

static inline uint32 mmio_read32(uint64 addr) {
    return *(volatile uint32 *)addr;
}

static inline void mmio_write32(uint64 addr, uint32 val) {
    *(volatile uint32 *)addr = val;
}

/* mips64el-specific function declarations */
void    intc_init(void);
void    intc_complete(uint32 irq);

#endif
