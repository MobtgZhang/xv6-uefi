#include "elf_loader.h"

EFI_STATUS EFIAPI efi_main(EFI_HANDLE image, EFI_SYSTEM_TABLE *system)
{
    const struct boot_platform platform = {
        .kernel_base = KERNEL_BASE,
        .direct_base = KERNEL_DIRECT_BASE,
        .firmware_base = 0,
        .arena_limit = 0x60000000UL,
        .elf_machine = 183,
    };
    return boot_elf_kernel(image, system, &platform);
}
