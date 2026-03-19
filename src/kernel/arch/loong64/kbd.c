/*
 * Keyboard stub for LoongArch: kbd_getc via uart.
 */
#include "types.h"
#include "defs.h"
#include "arch.h"
#include "kbd.h"

void kbd_init(void)
{
}

void kbd_intr(void)
{
}

int kbd_getc(void)
{
    return uart_getc();
}
