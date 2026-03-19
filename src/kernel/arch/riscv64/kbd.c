/*
 * Keyboard stub for RISC-V 64.
 * Reads from UART (no dedicated keyboard controller on QEMU virt).
 */
#include "types.h"
#include "defs.h"
#include "arch.h"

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
