#ifndef XV6_MIPS64EL_H
#define XV6_MIPS64EL_H

#define USER_ELF_MACHINE 8
#define MIPS_IE 0x0001
#define MIPS_EXL 0x0002
#define MIPS_KSU 0x0018
#define MIPS_USER 0x0010
#define MIPS_UX 0x0020
#define MIPS_IP7 0x8000
#define MIPS_STATUS_KERNEL 0x80e0
#define MIPS_STATUS_USER (MIPS_STATUS_KERNEL | MIPS_IE | MIPS_EXL | MIPS_USER)
#define MIPS_DIRECT_BASE 0xffffffff80000000UL

#ifndef __ASSEMBLER__
#define MIPS_READ(cp, sel) ({                                              \
  uint64 value;                                                           \
  asm volatile("dmfc0 %0,$" #cp "," #sel : "=r"(value));                   \
  value;                                                                  \
})
#define MIPS_WRITE(cp, sel, value)                                         \
  asm volatile("dmtc0 %0,$" #cp "," #sel "\n\tehb"                         \
               :: "r"((uint64)(value)) : "memory")

static inline void intr_on(void)
{
  MIPS_WRITE(12, 0, MIPS_READ(12, 0) | MIPS_IE);
}

static inline void intr_off(void)
{
  MIPS_WRITE(12, 0, MIPS_READ(12, 0) & ~MIPS_IE);
}

static inline int intr_get(void)
{
  return (MIPS_READ(12, 0) & MIPS_IE) != 0;
}

static inline uint64 r_tp(void)
{
  return 0;
}

static inline uint64 r_sp(void)
{
  uint64 stack;
  asm volatile("move %0,$sp" : "=r"(stack));
  return stack;
}

static inline void io_fence(void)
{
  asm volatile("sync" ::: "memory");
}

static inline void arch_sync_code(uint64 address, uint64 length)
{
  uint64 step;
  asm volatile("rdhwr %0,$1" : "=r"(step));
  if (step != 0) {
    uint64 end = address + length;
    for (address &= ~(step - 1); address < end; address += step)
      asm volatile("synci 0(%0)" :: "r"(address) : "memory");
  }
  io_fence();
}

static inline void wait_for_interrupt(void)
{
  intr_on();
  asm volatile("wait" ::: "memory");
  intr_off();
}

static inline uint64 mips_phys(const void *address)
{
  return (uint64)address - MIPS_DIRECT_BASE;
}

struct proc;
void mips_tlb_flush(void);
int mips_tlb_refill(struct proc *process, uint64 address, int store);

#endif
#endif
