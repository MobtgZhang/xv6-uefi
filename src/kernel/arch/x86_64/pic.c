#include "types.h"
#include "defs.h"
#include "arch.h"
#include "traps.h"

#define PIC1_CMD   0x20
#define PIC1_DATA  0x21
#define PIC2_CMD   0xA0
#define PIC2_DATA  0xA1

#define ICW1_INIT  0x11
#define ICW4_8086  0x01

void pic_init(void)
{
    outb(PIC1_CMD,  ICW1_INIT);
    io_wait();
    outb(PIC2_CMD,  ICW1_INIT);
    io_wait();

    outb(PIC1_DATA, IRQ_OFFSET);
    io_wait();
    outb(PIC2_DATA, IRQ_OFFSET + 8);
    io_wait();

    outb(PIC1_DATA, 4);
    io_wait();
    outb(PIC2_DATA, 2);
    io_wait();

    outb(PIC1_DATA, ICW4_8086);
    io_wait();
    outb(PIC2_DATA, ICW4_8086);
    io_wait();

    outb(PIC1_DATA, 0xFF);
    outb(PIC2_DATA, 0xFF);
}

void pic_eoi(uint8 irq)
{
    if (irq >= 8)
        outb(PIC2_CMD, 0x20);
    outb(PIC1_CMD, 0x20);
}

void pic_unmask(uint8 irq)
{
    uint16 port;
    if (irq < 8) {
        port = PIC1_DATA;
    } else {
        port = PIC2_DATA;
        irq -= 8;
    }
    outb(port, inb(port) & ~(1 << irq));

    if (port == PIC2_DATA)
        outb(PIC1_DATA, inb(PIC1_DATA) & ~(1 << 2));
}

void pic_mask(uint8 irq)
{
    uint16 port;
    if (irq < 8) {
        port = PIC1_DATA;
    } else {
        port = PIC2_DATA;
        irq -= 8;
    }
    outb(port, inb(port) | (1 << irq));
}

/* Standard irq_* interface wrappers */
void irq_init(void)  { pic_init(); }
void irq_eoi(uint8 irq) { pic_eoi(irq); }
void irq_mask(uint8 irq) { pic_mask(irq); }
void irq_unmask(uint8 irq) { pic_unmask(irq); }
