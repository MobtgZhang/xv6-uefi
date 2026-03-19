/*
 * Stub keyboard driver for aarch64.
 * kbd_getc reads from UART.
 */
#include "types.h"
#include "defs.h"
#include "arch.h"

void kbd_init(void)
{
    /* TODO: Nothing for now - UART-based input */
}

int kbd_getc(void)
{
    return uart_getc();
}

void kbd_intr(void)
{
    /* TODO: Nothing - keyboard via UART poll */
}
