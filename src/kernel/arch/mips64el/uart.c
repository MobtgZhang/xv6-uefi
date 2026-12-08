/*
 * NS16550 UART at MMIO 0x1FE001E0 (typical Loongson/MIPS).
 */
#include "types.h"
#include "defs.h"
#include "arch.h"

#define UART_BASE  0x1FE001E0UL
#define UART_RBR   (UART_BASE + 0)
#define UART_THR   (UART_BASE + 0)
#define UART_DLL   (UART_BASE + 0)
#define UART_IER   (UART_BASE + 1)
#define UART_DLH   (UART_BASE + 1)
#define UART_IIR   (UART_BASE + 2)
#define UART_FCR   (UART_BASE + 2)
#define UART_LCR   (UART_BASE + 3)
#define UART_MCR   (UART_BASE + 4)
#define UART_LSR   (UART_BASE + 5)

#define LSR_THRE   (1 << 5)
#define LSR_DR     (1 << 0)

static uint8 uart_read(uint64 addr)
{
    return *(volatile uint8 *)(0xffffffffa0000000UL + addr);
}

static void uart_write(uint64 addr, uint8 value)
{
    *(volatile uint8 *)(0xffffffffa0000000UL + addr) = value;
}

void uart_init(void)
{
    uart_write(UART_IER, 0x00);
    uart_write(UART_LCR, 0x80);
    uart_write(UART_DLL, 0x01);
    uart_write(UART_DLH, 0x00);
    uart_write(UART_LCR, 0x03);
    uart_write(UART_FCR, 0xC7);
    uart_write(UART_MCR, 0x0B);
}

static int uart_tx_ready(void)
{
    return uart_read(UART_LSR) & LSR_THRE;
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
    return (int)uart_read(UART_RBR);
}
