#ifndef XV6_AARCH64_PLATFORM_H
#define XV6_AARCH64_PLATFORM_H

#define KERNEL_BASE    0x48000000UL
#define KERNEL_DIRECT_BASE 0UL
#define MAXVA          (1UL << 30)

#define VIRTIO0        0x0a000000
#define VIRTIO0_IRQ    48
#define VIRTIO_SLOTS   32
#define VIRTIO_STRIDE  0x200

#endif
