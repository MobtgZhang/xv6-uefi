#ifndef XV6_RISCV64_PLATFORM_H
#define XV6_RISCV64_PLATFORM_H

#define KERNEL_BASE    0x84000000UL
#define KERNEL_DIRECT_BASE 0UL
#define MAXVA          (1UL << 38)

#define UART0          0x10000000L
#define UART0_IRQ      10
#define VIRTIO0        0x10001000L
#define VIRTIO0_IRQ    1
#define VIRTIO_SLOTS   1
#define VIRTIO_STRIDE  0x1000

#define PLIC                 0x0c000000L
#define PLIC_PRIORITY        (PLIC + 0x0)
#define PLIC_SENABLE(hart)   (PLIC + 0x2080 + (hart) * 0x100)
#define PLIC_SPRIORITY(hart) (PLIC + 0x201000 + (hart) * 0x2000)
#define PLIC_SCLAIM(hart)    (PLIC + 0x201004 + (hart) * 0x2000)

#define TRAMPOLINE (MAXVA - PGSIZE)
#define TRAPFRAME USER_TOP
#define KSTACK(slot) (TRAMPOLINE - ((slot) + 1) * 2 * PGSIZE)

#endif
