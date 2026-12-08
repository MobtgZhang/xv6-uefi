#include "defs.h"

#define UART_BASE (SW64_PCI_IO + 0x3f8)
#define UART(offset) (*(volatile uint8 *)(UART_BASE + (offset)))

void uart_init(void)
{
    UART(1) = 0;
    UART(3) = 0x80;
    UART(0) = 1;
    UART(1) = 0;
    UART(3) = 3;
    UART(2) = 0xc7;
}

void uart_putc(char character)
{
    while (!(UART(5) & 0x20))
        ;
    UART(0) = character;
}

void uart_puts(const char *text)
{
    while (*text) {
        if (*text == '\n')
            uart_putc('\r');
        uart_putc(*text++);
    }
}

int uart_getc(void)
{
    return UART(5) & 1 ? UART(0) : -1;
}
