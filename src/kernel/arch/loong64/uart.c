/*
 * NS16550 UART for LoongArch (typical Loongson MMIO base).
 */
#include "types.h"
#include "defs.h"
#include "arch.h"

#define UART_BASE 0x800000001fe001e0UL
#define UART_RBR  (UART_BASE + 0)
#define UART_THR  (UART_BASE + 0)
#define UART_DLL  (UART_BASE + 0)
#define UART_IER  (UART_BASE + 1)
#define UART_DLH  (UART_BASE + 1)
#define UART_FCR  (UART_BASE + 2)
#define UART_LCR  (UART_BASE + 3)
#define UART_LSR  (UART_BASE + 5)

#define LSR_TXRDY  (1 << 5)
#define LSR_RXRDY  (1 << 0)
#define LCR_DLAB   (1 << 7)
#define UART(address) (*(volatile uint8 *)(address))

void uart_init(void)
{
    UART(UART_IER) = 0;
    UART(UART_LCR) = LCR_DLAB;
    UART(UART_DLL) = 1;
    UART(UART_DLH) = 0;
    UART(UART_LCR) = 3;
    UART(UART_FCR) = 0xc7;
}

static int uart_tx_ready(void)
{
    return UART(UART_LSR) & LSR_TXRDY;
}

void uart_putc(char c)
{
    int i;
    for (i = 0; i < 128 && !uart_tx_ready(); i++)
        ;
    UART(UART_THR) = c;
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
    if (!(UART(UART_LSR) & LSR_RXRDY))
        return -1;
    return UART(UART_RBR);
}
