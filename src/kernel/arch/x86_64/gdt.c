#include "types.h"
#include "defs.h"
#include "arch.h"

struct gdt_entry {
    uint16 limit_lo;
    uint16 base_lo;
    uint8  base_mid;
    uint8  access;
    uint8  granularity;
    uint8  base_hi;
} __attribute__((packed));

struct tss_entry {
    uint16 limit_lo;
    uint16 base_lo;
    uint8  base_mid;
    uint8  access;
    uint8  granularity;
    uint8  base_hi;
    uint32 base_upper;
    uint32 reserved;
} __attribute__((packed));

struct gdt_ptr {
    uint16 limit;
    uint64 base;
} __attribute__((packed));

struct tss {
    uint32 reserved0;
    uint64 rsp0;
    uint64 rsp1;
    uint64 rsp2;
    uint64 reserved1;
    uint64 ist1;
    uint64 ist2;
    uint64 ist3;
    uint64 ist4;
    uint64 ist5;
    uint64 ist6;
    uint64 ist7;
    uint64 reserved2;
    uint16 reserved3;
    uint16 iomap_base;
} __attribute__((packed));

static struct {
    struct gdt_entry entries[5];
    struct tss_entry tss_desc;
} __attribute__((packed)) gdt;

static struct gdt_ptr gdt_pointer;
static struct tss tss;

void x86_set_kernel_stack(uint64 stack)
{
    tss.rsp0 = stack;
}

static void set_gdt_entry(int idx, uint32 base, uint32 limit,
                          uint8 access, uint8 gran)
{
    gdt.entries[idx].base_lo     = base & 0xFFFF;
    gdt.entries[idx].base_mid    = (base >> 16) & 0xFF;
    gdt.entries[idx].base_hi     = (base >> 24) & 0xFF;
    gdt.entries[idx].limit_lo    = limit & 0xFFFF;
    gdt.entries[idx].granularity = ((limit >> 16) & 0x0F) | (gran & 0xF0);
    gdt.entries[idx].access      = access;
}

void gdt_init(void)
{
    set_gdt_entry(0, 0, 0, 0, 0);
    set_gdt_entry(1, 0, 0xFFFFF, 0x9A, 0xA0);
    set_gdt_entry(2, 0, 0xFFFFF, 0x92, 0xC0);
    set_gdt_entry(3, 0, 0xFFFFF, 0xFA, 0xA0);
    set_gdt_entry(4, 0, 0xFFFFF, 0xF2, 0xC0);

    memset(&tss, 0, sizeof(tss));
    tss.iomap_base = sizeof(tss);

    uint64 tss_base = (uint64)&tss;
    uint32 tss_limit = sizeof(tss) - 1;

    gdt.tss_desc.limit_lo    = tss_limit & 0xFFFF;
    gdt.tss_desc.base_lo     = tss_base & 0xFFFF;
    gdt.tss_desc.base_mid    = (tss_base >> 16) & 0xFF;
    gdt.tss_desc.access      = 0x89;
    gdt.tss_desc.granularity = ((tss_limit >> 16) & 0x0F);
    gdt.tss_desc.base_hi     = (tss_base >> 24) & 0xFF;
    gdt.tss_desc.base_upper  = (uint32)(tss_base >> 32);
    gdt.tss_desc.reserved    = 0;

    gdt_pointer.limit = sizeof(gdt) - 1;
    gdt_pointer.base  = (uint64)&gdt;

    lgdt(&gdt_pointer);

    asm volatile(
        "movw $0x10, %%ax\n"
        "movw %%ax, %%ds\n"
        "movw %%ax, %%es\n"
        "movw %%ax, %%fs\n"
        "movw %%ax, %%gs\n"
        "movw %%ax, %%ss\n"
        "pushq $0x08\n"
        "leaq 1f(%%rip), %%rax\n"
        "pushq %%rax\n"
        "lretq\n"
        "1:\n"
        : : : "rax", "memory"
    );

    ltr(0x28);
}
