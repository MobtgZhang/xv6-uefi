#ifndef _ARCH_LOONG64_H_
#define _ARCH_LOONG64_H_

#include "types.h"

static inline uint64 r_sp(void)
{
    uint64 stack;
    asm volatile("move %0, $sp" : "=r"(stack));
    return stack;
}

static inline void idle(void) {
    asm volatile("idle 0");
}

static inline void dbar(void) {
    asm volatile("dbar 0" ::: "memory");
}

static inline void ibar(void) {
    asm volatile("ibar 0" ::: "memory");
}

/*
 * LoongArch CSR access.
 * CSR numbers are immediate operands in the instruction.
 */
#define LOONGARCH_CSR_CRMD      0x0
#define LOONGARCH_CSR_PRMD      0x1
#define LOONGARCH_CSR_EUEN      0x2
#define LOONGARCH_CSR_ECFG      0x4
#define LOONGARCH_CSR_ESTAT     0x5
#define LOONGARCH_CSR_ERA       0x6
#define LOONGARCH_CSR_BADV      0x7
#define LOONGARCH_CSR_EENTRY    0xC
#define LOONGARCH_CSR_TLBIDX    0x10
#define LOONGARCH_CSR_CPUID     0x20
#define LOONGARCH_CSR_TICLR     0x44
#define LOONGARCH_CSR_TCFG      0x41
#define LOONGARCH_CSR_TVAL      0x42

/* CRMD bit definitions */
#define CSR_CRMD_IE     (1U << 2)

static inline uint32 mmio_read32(uint64 addr) {
    return *(volatile uint32 *)addr;
}

static inline void mmio_write32(uint64 addr, uint32 val) {
    *(volatile uint32 *)addr = val;
}

/* loong64-specific function declarations */
void    extioi_init(void);
void    extioi_complete(uint32 irq);


#define USER_ELF_MACHINE 258

static inline void intr_on(void) { arch_enable_irq(); }
static inline void intr_off(void) { arch_disable_irq(); }
static inline int intr_get(void)
{
    return (__builtin_loongarch_csrrd_d(0) & 4) != 0;
}

static inline uint64 r_tp(void) { return 0; }

static inline void arch_sync_code(uint64 address, uint64 length)
{
    (void)address;
    (void)length;
    asm volatile("dbar 0; ibar 0" ::: "memory");
}

static inline void wait_for_interrupt(void)
{
    intr_on();
    asm volatile("idle 0" ::: "memory");
    intr_off();
}

static inline void io_fence(void)
{
    asm volatile("dbar 0" ::: "memory");
}

#endif
