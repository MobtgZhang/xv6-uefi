#ifndef XV6_ELF_LOADER_H
#define XV6_ELF_LOADER_H

#include "efi.h"
#include "bootinfo.h"
#include "memlayout.h"

#define XV6_ARENA_BYTES (128UL * 1024 * 1024)
#define XV6_KERNEL_WINDOW (4UL * 1024 * 1024)

struct boot_platform {
    UINT64 kernel_base;
    UINT64 direct_base;
    UINT64 firmware_base;
    UINT64 arena_limit;
    UINT16 elf_machine;
    BOOLEAN use_firmware_addresses;
};

EFI_STATUS boot_elf_kernel(EFI_HANDLE image, EFI_SYSTEM_TABLE *system,
                           const struct boot_platform *platform);

#endif
