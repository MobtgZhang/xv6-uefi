/*
 * NS16550 UART driver for QEMU virt.
 * Base: 0x10000000 (QEMU virt machine)
 */
#include "types.h"
#include "defs.h"
#include "arch.h"

#define UART_BASE   0x10000000UL

#define UART_RBR    (UART_BASE + 0)
#define UART_THR    (UART_BASE + 0)
#define UART_IER    (UART_BASE + 1)
#define UART_IIR    (UART_BASE + 2)
#define UART_FCR    (UART_BASE + 2)
#define UART_LCR    (UART_BASE + 3)
#define UART_LSR    (UART_BASE + 5)

#define LCR_8N1     0x03
#define LCR_DLAB    0x80
#define LSR_THRE    0x20
#define LSR_DR      0x01

void uart_init(void)
{
    mmio_write32(UART_IER, 0);
    mmio_write32(UART_LCR, LCR_DLAB);
    mmio_write32(UART_RBR, 0x01);
    mmio_write32(UART_IER, 0);
    mmio_write32(UART_LCR, LCR_8N1);
    mmio_write32(UART_FCR, 0x07);
    mmio_write32(UART_IER, 0x01);
}

static int uart_tx_ready(void)
{
    return (mmio_read32(UART_LSR) & LSR_THRE) != 0;
}

void uart_putc(char c)
{
    int i;
    for (i = 0; i < 128 && !uart_tx_ready(); i++)
        ;
    mmio_write32(UART_THR, (uint32)c);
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
    if (!(mmio_read32(UART_LSR) & LSR_DR))
        return -1;
    return (int)(mmio_read32(UART_RBR) & 0xFF);
}
