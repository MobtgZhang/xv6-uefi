#include "types.h"
#include "defs.h"
#include "arch.h"

#define IDT_ENTRIES 256

struct idt_entry {
    uint16 offset_lo;
    uint16 selector;
    uint8  ist;
    uint8  type_attr;
    uint16 offset_mid;
    uint32 offset_hi;
    uint32 reserved;
} __attribute__((packed));

struct idt_ptr {
    uint16 limit;
    uint64 base;
} __attribute__((packed));

static struct idt_entry idt[IDT_ENTRIES];
static struct idt_ptr idtp;

extern void isr64(void);
extern uint64 isr_stub_addrs[];

static void set_idt_entry(int n, uint64 handler, uint8 ist, uint8 type)
{
    idt[n].offset_lo  = handler & 0xFFFF;
    idt[n].selector   = 0x08;
    idt[n].ist        = ist;
    idt[n].type_attr  = type;
    idt[n].offset_mid = (handler >> 16) & 0xFFFF;
    idt[n].offset_hi  = (handler >> 32) & 0xFFFFFFFF;
    idt[n].reserved   = 0;
}

void idt_init(void)
{
    memset(idt, 0, sizeof(idt));

    for (int i = 0; i < 48; i++)
        set_idt_entry(i, isr_stub_addrs[i], 0, 0x8E);
    set_idt_entry(64, (uint64)isr64, 0, 0xee);

    idtp.limit = sizeof(idt) - 1;
    idtp.base  = (uint64)&idt;
    lidt(&idtp);
}
