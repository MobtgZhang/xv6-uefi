#include "elf_loader.h"

EFI_STATUS efi_main(EFI_HANDLE image, EFI_SYSTEM_TABLE *system)
{
    const struct boot_platform platform = {
        .kernel_base = KERNEL_BASE,
        .direct_base = 0xffffffff80000000UL,
        .firmware_base = 0x9800000000000000UL,
        .arena_limit = 0x10000000UL,
        .elf_machine = 8,
    };
    return boot_elf_kernel(image, system, &platform);
}
