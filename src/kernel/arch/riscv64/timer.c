#include "defs.h"
#include "spinlock.h"

void
timer_start(void)
{
  register uint64 deadline asm("a0") = r_time() + 100000;
  register uint64 error_value asm("a1");
  register uint64 function asm("a6") = 0;
  register uint64 extension asm("a7") = 0x54494d45;
  asm volatile("ecall" : "+r"(deadline), "=r"(error_value)
               : "r"(function), "r"(extension) : "memory");
  if (deadline != 0)
    panic("SBI TIME");
}

void
timer_tick(void)
{
  if (cpuid() == 0)
    clock_tick();
  timer_start();
}
