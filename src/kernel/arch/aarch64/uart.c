/*
 * PL011 UART driver for QEMU virt at 0x09000000.
 */
#include "types.h"
#include "defs.h"
#include "arch.h"

#define UART_BASE   0x09000000

#define UARTDR     0x000
#define UARTFR     0x018
#define UARTIBRD   0x024
#define UARTFBRD   0x028
#define UARTLCR_H  0x02C
#define UARTCR     0x030
#define UARTIMSC   0x038

#define UARTFR_TXFF (1 << 5)
#define UARTFR_RXFE (1 << 4)
#define UARTCR_UARTEN (1 << 0)
#define UARTCR_TXE    (1 << 8)
#define UARTCR_RXE    (1 << 9)
#define UARTLCR_H_FEN (1 << 4)
#define UARTLCR_H_WLEN_8 (3 << 5)

void uart_init(void)
{
    /* Disable UART */
    mmio_write32(UART_BASE + UARTCR, 0);

    /* 115200 baud, 8n1 - TODO: use proper divisor for QEMU */
    mmio_write32(UART_BASE + UARTIBRD, 3);
    mmio_write32(UART_BASE + UARTFBRD, 16);
    mmio_write32(UART_BASE + UARTLCR_H, UARTLCR_H_FEN | UARTLCR_H_WLEN_8);

    /* Enable UART, TX, RX */
    mmio_write32(UART_BASE + UARTCR, UARTCR_UARTEN | UARTCR_TXE | UARTCR_RXE);
}

static int uart_tx_ready(void)
{
    return !(mmio_read32(UART_BASE + UARTFR) & UARTFR_TXFF);
}

void uart_putc(char c)
{
    int i;
    for (i = 0; i < 128 && !uart_tx_ready(); i++)
        ;
    mmio_write32(UART_BASE + UARTDR, (uint32)(unsigned char)c);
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
    if (mmio_read32(UART_BASE + UARTFR) & UARTFR_RXFE)
        return -1;
    return (int)(mmio_read32(UART_BASE + UARTDR) & 0xFF);
}
