#include "types.h"
#include "cpu.h"
#include "param.h"
#include "defs.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "fs.h"
#include "buf.h"
#include "virtio.h"
#include "arch/pci_io.h"

static uint64 dma_address(const volatile void *address)
{
  return (uint64)address - KERNEL_DIRECT_BASE;
}

enum {
  GUEST_FEATURES = 4,
  QUEUE_PFN = 8,
  QUEUE_SIZE = 12,
  QUEUE_SELECT = 14,
  QUEUE_NOTIFY = 16,
  DEVICE_STATUS = 18,
  ISR_STATUS = 19,
  QUEUE_PAGE_SHIFT = 12,
  QUEUE_ALIGNMENT = 1 << QUEUE_PAGE_SHIFT,
};

static struct {
  struct virtq_desc desc[NUM];
  struct virtq_avail avail;
  struct virtq_used used __attribute__((aligned(QUEUE_ALIGNMENT)));
} queue __attribute__((aligned(QUEUE_ALIGNMENT)));

static struct virtio_blk_req request;
static volatile uint8 status;
static struct spinlock disk_lock;

void virtio_disk_init(void)
{
  initlock(&disk_lock, "virtio-pci");
  if (pci_config_read(0) != 0x10011af4)
    panic("virtio-pci root disk missing at 00:05.0");
  pci_config_write(4, 0);
  pci_config_write(0x10, ROOT_DISK_PORT | 1);
  pci_config_write(4, 0x405);
  PCI_WRITE8(DEVICE_STATUS, 0);
  PCI_WRITE8(DEVICE_STATUS, VIRTIO_CONFIG_S_ACKNOWLEDGE);
  PCI_WRITE8(DEVICE_STATUS, VIRTIO_CONFIG_S_ACKNOWLEDGE | VIRTIO_CONFIG_S_DRIVER);
  PCI_WRITE32(GUEST_FEATURES, 0);
  PCI_WRITE16(QUEUE_SELECT, 0);
  if (PCI_READ16(QUEUE_SIZE) != NUM)
    panic("virtio-pci queue size");
  memset(&queue, 0, sizeof(queue));
  queue.avail.flags = 1;
  PCI_WRITE32(QUEUE_PFN, dma_address(&queue) >> QUEUE_PAGE_SHIFT);
  PCI_WRITE8(DEVICE_STATUS, PCI_READ8(DEVICE_STATUS) | VIRTIO_CONFIG_S_DRIVER_OK);
}

void virtio_disk_rw(struct buf *buffer, int write)
{
  acquire(&disk_lock);
  request.type = write ? VIRTIO_BLK_T_OUT : VIRTIO_BLK_T_IN;
  request.sector = (uint64)buffer->blockno * (BSIZE / 512);
  status = 0xff;
  queue.desc[0] = (struct virtq_desc){dma_address(&request), sizeof(request), VRING_DESC_F_NEXT, 1};
  queue.desc[1] = (struct virtq_desc){dma_address(buffer->data), BSIZE,
    VRING_DESC_F_NEXT | (write ? 0 : VRING_DESC_F_WRITE), 2};
  queue.desc[2] = (struct virtq_desc){dma_address(&status), 1, VRING_DESC_F_WRITE, 0};
  uint16 expected = queue.avail.idx + 1;
  queue.avail.ring[queue.avail.idx % NUM] = 0;
  io_fence();
  queue.avail.idx = expected;
  io_fence();
  PCI_WRITE16(QUEUE_NOTIFY, 0);
  uint64 attempts = 0;
  while (*(volatile uint16 *)&queue.used.idx != expected) {
    if (++attempts > 100000000UL)
      panic("virtio-pci I/O timeout");
  }
  io_fence();
  (void)PCI_READ8(ISR_STATUS);
  if (status != 0)
    panic("virtio-pci I/O failed");
  release(&disk_lock);
}
