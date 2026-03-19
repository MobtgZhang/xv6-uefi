#ifndef _ARCH_H_
#define _ARCH_H_

#include "types.h"

struct BootInfo;

/*
 * Architecture abstraction layer.
 * Each architecture implements these functions
 * in src/kernel/arch/<arch>/arch.c.
 */
void arch_init(void);
void arch_enable_irq(void);
void arch_disable_irq(void);
void arch_halt(void);
void arch_reboot(void);
void arch_cpuinfo(void);

#if defined(ARCH_X86_64)
#include "arch/x86_64.h"
#elif defined(ARCH_AARCH64)
#include "arch/aarch64.h"
#elif defined(ARCH_RISCV64)
#include "arch/riscv64.h"
#elif defined(ARCH_LOONG64)
#include "arch/loong64.h"
#elif defined(ARCH_MIPS64EL)
#include "arch/mips64el.h"
#else
#error "Unsupported architecture. Define one of: ARCH_X86_64, ARCH_AARCH64, ARCH_RISCV64, ARCH_LOONG64, ARCH_MIPS64EL"
#endif

#endif
