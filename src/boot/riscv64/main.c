#include "elf_loader.h"

EFI_STATUS efi_main(EFI_HANDLE image, EFI_SYSTEM_TABLE *system)
{
    const struct boot_platform platform = {
        .kernel_base = KERNEL_BASE,
        .direct_base = 0,
        .firmware_base = 0,
        .arena_limit = 0x90000000UL,
        .elf_machine = 243,
    };
    return boot_elf_kernel(image, system, &platform);
}
