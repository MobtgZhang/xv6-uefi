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

static uint8 uart_read(uint64 addr)
{
    return *(volatile uint8 *)(addr);
}

static void uart_write(uint64 addr, uint8 value)
{
    *(volatile uint8 *)(addr) = value;
}

void uart_init(void)
{
    uart_write(UART_IER, 0);
    uart_write(UART_LCR, LCR_DLAB);
    uart_write(UART_RBR, 0x01);
    uart_write(UART_IER, 0);
    uart_write(UART_LCR, LCR_8N1);
    uart_write(UART_FCR, 0x07);
    uart_write(UART_IER, 0x01);
}

static int uart_tx_ready(void)
{
    return (uart_read(UART_LSR) & LSR_THRE) != 0;
}

void uart_putc(char c)
{
    while (!uart_tx_ready())
        ;
    uart_write(UART_THR, (uint32)c);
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
    if (!(uart_read(UART_LSR) & LSR_DR))
        return -1;
    return (int)(uart_read(UART_RBR) & 0xFF);
}
