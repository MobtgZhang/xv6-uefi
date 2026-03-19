/*
 * UEFI bootloader for RISC-V 64.
 * Kernel loaded at 0x80200000.
 */
#include "efi.h"
#include "bootinfo.h"
#include <stddef.h>

static BootInfo boot_info;

static EFI_GUID gop_guid = EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID;
static EFI_GUID lip_guid = EFI_LOADED_IMAGE_PROTOCOL_GUID;
static EFI_GUID sfsp_guid = EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_GUID;
static EFI_GUID fi_guid = EFI_FILE_INFO_GUID;

static void print(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *ConOut, CHAR16 *s)
{
    ConOut->OutputString(ConOut, s);
}

static void print_hex(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *ConOut, UINT64 val)
{
    CHAR16 buf[19];
    CHAR16 hex[] = u"0123456789ABCDEF";
    buf[0] = u'0';
    buf[1] = u'x';
    for (int i = 15; i >= 0; i--)
        buf[2 + (15 - i)] = hex[(val >> (i * 4)) & 0xF];
    buf[18] = 0;
    print(ConOut, buf);
}

EFI_STATUS efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable)
{
    EFI_STATUS status;
    EFI_BOOT_SERVICES *BS = SystemTable->BootServices;
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *ConOut = SystemTable->ConOut;

    BS->SetWatchdogTimer(0, 0, 0, NULL);
    ConOut->ClearScreen(ConOut);

    print(ConOut, u"xv6-uefi-riscv64 UEFI Bootloader\r\n");
    print(ConOut, u"================================\r\n\r\n");

    EFI_GRAPHICS_OUTPUT_PROTOCOL *gop = NULL;
    status = BS->LocateProtocol(&gop_guid, NULL, (VOID**)&gop);
    if (EFI_ERR(status) || gop == NULL) {
        print(ConOut, u"ERROR: Cannot locate GOP\r\n");
        while (1) __asm__ volatile("wfi");
    }

    print(ConOut, u"Framebuffer: ");
    print_hex(ConOut, gop->Mode->FrameBufferBase);
    print(ConOut, u"\r\n");
    print(ConOut, u"Resolution:  ");
    print_hex(ConOut, gop->Mode->Info->HorizontalResolution);
    print(ConOut, u" x ");
    print_hex(ConOut, gop->Mode->Info->VerticalResolution);
    print(ConOut, u"\r\n");

    boot_info.framebuffer_base = gop->Mode->FrameBufferBase;
    boot_info.framebuffer_size = gop->Mode->FrameBufferSize;
    boot_info.screen_width = gop->Mode->Info->HorizontalResolution;
    boot_info.screen_height = gop->Mode->Info->VerticalResolution;
    boot_info.pixels_per_scan_line = gop->Mode->Info->PixelsPerScanLine;
    boot_info.pixel_format =
        (gop->Mode->Info->PixelFormat == PixelBlueGreenRedReserved8BitPerColor)
            ? PIXEL_FORMAT_BGRX : PIXEL_FORMAT_RGBX;

    EFI_LOADED_IMAGE_PROTOCOL *loaded_image;
    status = BS->HandleProtocol(ImageHandle, &lip_guid, (VOID**)&loaded_image);
    if (EFI_ERR(status)) {
        print(ConOut, u"ERROR: Cannot get LoadedImage\r\n");
        while (1) __asm__ volatile("wfi");
    }

    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *fs;
    status = BS->HandleProtocol(loaded_image->DeviceHandle, &sfsp_guid, (VOID**)&fs);
    if (EFI_ERR(status)) {
        print(ConOut, u"ERROR: Cannot open filesystem\r\n");
        while (1) __asm__ volatile("wfi");
    }

    EFI_FILE_PROTOCOL *root;
    status = fs->OpenVolume(fs, &root);
    if (EFI_ERR(status)) {
        print(ConOut, u"ERROR: Cannot open volume\r\n");
        while (1) __asm__ volatile("wfi");
    }

    EFI_FILE_PROTOCOL *kernel_file;
    status = root->Open(root, &kernel_file, u"kernel.bin",
                        EFI_FILE_MODE_READ, 0);
    if (EFI_ERR(status)) {
        print(ConOut, u"ERROR: Cannot open kernel.bin\r\n");
        while (1) __asm__ volatile("wfi");
    }

    UINT8 info_buf[256];
    UINTN info_size = sizeof(info_buf);
    status = kernel_file->GetInfo(kernel_file, &fi_guid, &info_size, info_buf);
    if (EFI_ERR(status)) {
        print(ConOut, u"ERROR: Cannot get kernel info\r\n");
        while (1) __asm__ volatile("wfi");
    }
    EFI_FILE_INFO *finfo = (EFI_FILE_INFO*)info_buf;
    UINTN kernel_size = finfo->FileSize;

    print(ConOut, u"Kernel size: ");
    print_hex(ConOut, kernel_size);
    print(ConOut, u" bytes\r\n");

    EFI_PHYSICAL_ADDRESS kernel_addr = 0x80200000;
    UINTN num_pages = (kernel_size + 4095) / 4096;
    status = BS->AllocatePages(AllocateAddress, EfiLoaderData,
                               num_pages, &kernel_addr);
    if (EFI_ERR(status)) {
        print(ConOut, u"ERROR: Cannot allocate pages for kernel\r\n");
        while (1) __asm__ volatile("wfi");
    }

    status = kernel_file->Read(kernel_file, &kernel_size, (VOID*)kernel_addr);
    if (EFI_ERR(status)) {
        print(ConOut, u"ERROR: Cannot read kernel\r\n");
        while (1) __asm__ volatile("wfi");
    }
    kernel_file->Close(kernel_file);
    root->Close(root);

    print(ConOut, u"Kernel loaded at 0x80200000\r\n");

    UINTN map_size = 0, map_key, desc_size;
    UINT32 desc_version;
    EFI_MEMORY_DESCRIPTOR *mmap = NULL;

    BS->GetMemoryMap(&map_size, mmap, &map_key, &desc_size, &desc_version);
    map_size += 2 * desc_size;
    BS->AllocatePool(EfiLoaderData, map_size, (VOID**)&mmap);
    status = BS->GetMemoryMap(&map_size, mmap, &map_key, &desc_size, &desc_version);
    if (EFI_ERR(status)) {
        print(ConOut, u"ERROR: GetMemoryMap failed\r\n");
        while (1) __asm__ volatile("wfi");
    }

    UINTN entry_count = map_size / desc_size;
    UINT32 bi_count = 0;
    for (UINTN i = 0; i < entry_count && bi_count < BOOT_MEMORY_MAP_MAX; i++) {
        EFI_MEMORY_DESCRIPTOR *desc =
            (EFI_MEMORY_DESCRIPTOR*)((UINT8*)mmap + i * desc_size);
        boot_info.memory_map[bi_count].type = desc->Type;
        boot_info.memory_map[bi_count].phys_start = desc->PhysicalStart;
        boot_info.memory_map[bi_count].virt_start = desc->VirtualStart;
        boot_info.memory_map[bi_count].num_pages = desc->NumberOfPages;
        boot_info.memory_map[bi_count].attribute = desc->Attribute;
        bi_count++;
    }
    boot_info.memory_map_count = bi_count;
    boot_info.runtime_services = (UINT64)SystemTable->RuntimeServices;

    print(ConOut, u"Memory map entries: ");
    print_hex(ConOut, bi_count);
    print(ConOut, u"\r\n");
    print(ConOut, u"\r\nExiting boot services & jumping to kernel...\r\n");

    map_size = 0;
    BS->GetMemoryMap(&map_size, NULL, &map_key, &desc_size, &desc_version);
    map_size += 2 * desc_size;
    BS->AllocatePool(EfiLoaderData, map_size, (VOID**)&mmap);
    status = BS->GetMemoryMap(&map_size, mmap, &map_key, &desc_size, &desc_version);

    status = BS->ExitBootServices(ImageHandle, map_key);
    if (EFI_ERR(status)) {
        map_size = 0;
        BS->GetMemoryMap(&map_size, NULL, &map_key, &desc_size, &desc_version);
        map_size += 2 * desc_size;
        BS->AllocatePool(EfiLoaderData, map_size, (VOID**)&mmap);
        BS->GetMemoryMap(&map_size, mmap, &map_key, &desc_size, &desc_version);
        BS->ExitBootServices(ImageHandle, map_key);
    }

    typedef void (*KernelEntry)(BootInfo*);
    KernelEntry entry = (KernelEntry)kernel_addr;
    entry(&boot_info);

    while (1) __asm__ volatile("wfi");
    return EFI_SUCCESS;
}
