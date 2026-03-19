#include "types.h"
#include "defs.h"
#include "arch.h"

#define COM1 0x3F8

void uart_init(void)
{
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x80);
    outb(COM1 + 0, 0x01);
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x03);
    outb(COM1 + 2, 0xC7);
    outb(COM1 + 4, 0x0B);
}

static int uart_tx_ready(void)
{
    return inb(COM1 + 5) & 0x20;
}

void uart_putc(char c)
{
    int i;
    for (i = 0; i < 128 && !uart_tx_ready(); i++)
        ;
    outb(COM1, c);
}

void uart_puts(const char *s)
{
    while (*s) {
        if (*s == '\n')
            uart_putc('\r');
        uart_putc(*s++);
    }
}

int uart_getc(void)
{
    if (!(inb(COM1 + 5) & 0x01))
        return -1;
    return inb(COM1);
}
