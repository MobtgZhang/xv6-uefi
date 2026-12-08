#ifndef XV6_PCI_IO_H
#define XV6_PCI_IO_H

#define ROOT_DISK_SLOT 5
#define ROOT_DISK_PORT 0x6000

#if defined(ARCH_X86_64)
static inline uint32 pci_config_read(uint16 offset)
{
    outl(0xcf8, 0x80000000U | (ROOT_DISK_SLOT << 11) | offset);
    return inl(0xcfc);
}

static inline void pci_config_write(uint16 offset, uint32 value)
{
    outl(0xcf8, 0x80000000U | (ROOT_DISK_SLOT << 11) | offset);
    outl(0xcfc, value);
}

#define PCI_READ8(offset) inb(ROOT_DISK_PORT + (offset))
#define PCI_READ16(offset) inw(ROOT_DISK_PORT + (offset))
#define PCI_WRITE8(offset, value) outb(ROOT_DISK_PORT + (offset), value)
#define PCI_WRITE16(offset, value) outw(ROOT_DISK_PORT + (offset), value)
#define PCI_WRITE32(offset, value) outl(ROOT_DISK_PORT + (offset), value)
#else
#ifndef PCI_SLOT_SHIFT
#ifdef ARCH_SW64
#define PCI_SLOT_SHIFT 19
#else
#define PCI_SLOT_SHIFT 15
#endif
#endif
#if defined(ARCH_MIPS64EL)
#define PCI_CONFIG_BASE 0xffffffffba000000UL
#define PCI_IO_BASE 0xffffffffb8000000UL
#elif defined(ARCH_LOONG64)
#define PCI_CONFIG_BASE 0x8000000020000000UL
#define PCI_IO_BASE 0x8000000018000000UL
#elif defined(ARCH_SW64)
#define PCI_CONFIG_BASE SW64_PCI_CONFIG
#define PCI_IO_BASE SW64_PCI_IO
#endif
#define PCI_CONFIG32(offset) (*(volatile uint32 *)(PCI_CONFIG_BASE + (ROOT_DISK_SLOT << PCI_SLOT_SHIFT) + (offset)))
#define PCI_PORT(type, offset) (*(volatile type *)(PCI_IO_BASE + ROOT_DISK_PORT + (offset)))

static inline uint32 pci_config_read(uint16 offset)
{
    return PCI_CONFIG32(offset);
}

static inline void pci_config_write(uint16 offset, uint32 value)
{
    PCI_CONFIG32(offset) = value;
}

#define PCI_READ8(offset) PCI_PORT(uint8, offset)
#define PCI_READ16(offset) PCI_PORT(uint16, offset)
#define PCI_WRITE8(offset, value) (PCI_PORT(uint8, offset) = (value))
#define PCI_WRITE16(offset, value) (PCI_PORT(uint16, offset) = (value))
#define PCI_WRITE32(offset, value) (PCI_PORT(uint32, offset) = (value))
#endif

#endif
