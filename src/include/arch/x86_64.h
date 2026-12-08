#ifndef _ARCH_X86_64_H_
#define _ARCH_X86_64_H_

#include "types.h"

static inline uint64 r_sp(void)
{
    uint64 stack;
    asm volatile("mov %%rsp, %0" : "=r"(stack));
    return stack;
}

static inline void outb(uint16 port, uint8 data) {
    asm volatile("outb %0, %1" : : "a"(data), "Nd"(port));
}

static inline uint8 inb(uint16 port) {
    uint8 data;
    asm volatile("inb %1, %0" : "=a"(data) : "Nd"(port));
    return data;
}

static inline void outw(uint16 port, uint16 data) {
    asm volatile("outw %0, %1" : : "a"(data), "Nd"(port));
}

static inline uint16 inw(uint16 port) {
    uint16 data;
    asm volatile("inw %1, %0" : "=a"(data) : "Nd"(port));
    return data;
}

static inline void outl(uint16 port, uint32 data) {
    asm volatile("outl %0, %1" : : "a"(data), "Nd"(port));
}

static inline uint32 inl(uint16 port) {
    uint32 data;
    asm volatile("inl %1, %0" : "=a"(data) : "Nd"(port));
    return data;
}

static inline void io_wait(void) {
    outb(0x80, 0);
}

static inline void cli(void) {
    asm volatile("cli");
}

static inline void sti(void) {
    asm volatile("sti");
}

static inline void hlt(void) {
    asm volatile("hlt");
}

static inline void lidt(void *p) {
    asm volatile("lidt (%0)" : : "r"(p));
}

static inline void lgdt(void *p) {
    asm volatile("lgdt (%0)" : : "r"(p));
}

static inline void ltr(uint16 sel) {
    asm volatile("ltr %0" : : "r"(sel));
}

static inline uint64 rcr2(void) {
    uint64 val;
    asm volatile("mov %%cr2, %0" : "=r"(val));
    return val;
}

static inline void lcr3(uint64 val) {
    asm volatile("mov %0, %%cr3" : : "r"(val));
}

static inline uint64 rcr3(void) {
    uint64 val;
    asm volatile("mov %%cr3, %0" : "=r"(val));
    return val;
}

static inline uint64 read_rflags(void) {
    uint64 flags;
    asm volatile("pushfq; popq %0" : "=r"(flags));
    return flags;
}

static inline void wrmsr(uint32 msr, uint64 val) {
    uint32 lo = (uint32)val;
    uint32 hi = (uint32)(val >> 32);
    asm volatile("wrmsr" : : "c"(msr), "a"(lo), "d"(hi));
}

static inline uint64 rdmsr(uint32 msr) {
    uint32 lo, hi;
    asm volatile("rdmsr" : "=a"(lo), "=d"(hi) : "c"(msr));
    return ((uint64)hi << 32) | lo;
}

static inline void stosb(void *addr, int data, int cnt) {
    asm volatile("cld; rep stosb"
        : "=D"(addr), "=c"(cnt)
        : "0"(addr), "1"(cnt), "a"(data)
        : "memory", "cc");
}

/* x86_64-specific function declarations */
void    gdt_init(void);
void    idt_init(void);
void    pic_init(void);
void    pic_eoi(uint8 irq);
void    pic_mask(uint8 irq);
void    pic_unmask(uint8 irq);


#define USER_ELF_MACHINE 62

static inline void intr_on(void) { arch_enable_irq(); }
static inline void intr_off(void) { arch_disable_irq(); }
static inline int intr_get(void)
{
    uint64 flags;
    asm volatile("pushfq; popq %0" : "=r"(flags));
    return (flags & (1UL << 9)) != 0;
}

static inline uint64 r_tp(void) { return 0; }

static inline void arch_sync_code(uint64 address, uint64 length)
{
    (void)address;
    (void)length;
    asm volatile("" ::: "memory");
}

static inline void wait_for_interrupt(void)
{
    asm volatile("sti; hlt; cli" ::: "memory");
}

static inline void io_fence(void)
{
    asm volatile("mfence" ::: "memory");
}

#endif
