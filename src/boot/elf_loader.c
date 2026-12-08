#include <stddef.h>
#include "efi.h"
#include "elf_loader.h"
#include "memlayout.h"

enum { PAGE = 4096 };

struct elf_header {
    UINT8 ident[16];
    UINT16 type, machine;
    UINT32 version;
    UINT64 entry, phoff, shoff;
    UINT32 flags;
    UINT16 ehsize, phentsize, phnum, shentsize, shnum, shstrndx;
};

struct elf_segment {
    UINT32 type, flags;
    UINT64 offset, vaddr, paddr, filesz, memsz, align;
};

static EFI_GUID loaded_guid = EFI_LOADED_IMAGE_PROTOCOL_GUID;
static EFI_GUID fs_guid = EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_GUID;
static EFI_GUID info_guid = EFI_FILE_INFO_GUID;

static void report_status(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *out, CHAR16 *message,
                          EFI_STATUS status)
{
    CHAR16 digits[] = u"0123456789abcdef";
    CHAR16 value[21] = u"0x0000000000000000\r\n";
    for (unsigned index = 0; index < 16; index++)
        value[17 - index] = digits[(status >> (index * 4)) & 15];
    out->OutputString(out, message);
    out->OutputString(out, value);
}

static EFI_STATUS read_kernel(EFI_BOOT_SERVICES *bs, EFI_HANDLE image,
                              UINT8 **buffer, UINTN *size)
{
    EFI_LOADED_IMAGE_PROTOCOL *loaded;
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *fs;
    EFI_FILE_PROTOCOL *root, *file;
    EFI_STATUS status = bs->HandleProtocol(image, &loaded_guid, (VOID **)&loaded);
    if (EFI_ERR(status))
        return status;
    status = bs->HandleProtocol(loaded->DeviceHandle, &fs_guid, (VOID **)&fs);
    if (EFI_ERR(status))
        return status;
    status = fs->OpenVolume(fs, &root);
    if (EFI_ERR(status))
        return status;
    status = root->Open(root, &file, u"\\kernel.elf", EFI_FILE_MODE_READ, 0);
    root->Close(root);
    if (EFI_ERR(status))
        return status;

    union {
        EFI_FILE_INFO info;
        UINT8 bytes[256];
    } info;
    UINTN info_size = sizeof(info);
    status = file->GetInfo(file, &info_guid, &info_size, &info);
    if (!EFI_ERR(status)) {
        *size = info.info.FileSize;
        if (*size < sizeof(struct elf_header) || *size > XV6_KERNEL_WINDOW) {
            status = EFI_LOAD_ERROR;
        } else {
            status = bs->AllocatePool(EfiLoaderData, *size, (VOID **)buffer);
            if (!EFI_ERR(status)) {
                UINTN actual = *size;
                status = file->Read(file, &actual, *buffer);
                if (actual != *size && !EFI_ERR(status))
                    status = EFI_LOAD_ERROR;
                if (EFI_ERR(status))
                    bs->FreePool(*buffer);
            }
        }
    }
    file->Close(file);
    return status;
}

static int load_kernel(const UINT8 *buffer, UINTN size, const struct boot_platform *platform,
                       UINT64 *entry)
{
    const struct elf_header *header = (const void *)buffer;
    const UINT64 start = platform->kernel_base;
    const UINT64 limit = start + XV6_KERNEL_WINDOW;
    if (header->ident[0] != 0x7f || header->ident[1] != 'E' ||
        header->ident[2] != 'L' || header->ident[3] != 'F' ||
        header->ident[4] != 2 || header->ident[5] != 1 || header->ident[6] != 1 ||
        header->type != 2 || header->machine != platform->elf_machine ||
        header->version != 1 || header->phoff % 8 || header->phoff > size ||
        header->phentsize != sizeof(struct elf_segment) ||
        header->phnum > (size - header->phoff) / sizeof(struct elf_segment))
        return 0;

    const struct elf_segment *segments = (const void *)(buffer + header->phoff);
    int executable_entry = 0;
    for (UINTN index = 0; index < header->phnum; index++) {
        const struct elf_segment *segment = &segments[index];
        if (segment->type != 1)
            continue;
        if (segment->filesz > segment->memsz)
            return 0;
        if (segment->memsz == 0)
            continue;
        if (segment->vaddr < start || segment->vaddr >= limit ||
            segment->memsz > limit - segment->vaddr ||
            segment->offset > size || segment->filesz > size - segment->offset)
            return 0;
        if ((segment->flags & 1) && header->entry >= segment->vaddr &&
            header->entry - segment->vaddr < segment->filesz)
            executable_entry = 1;
        UINT64 address = segment->vaddr;
        if (platform->use_firmware_addresses)
            address = address - platform->direct_base + platform->firmware_base;
        UINT8 *destination = (void *)address;
        for (UINT64 offset = 0; offset < segment->filesz; offset++)
            destination[offset] = buffer[segment->offset + offset];
        for (UINT64 offset = segment->filesz; offset < segment->memsz; offset++)
            destination[offset] = 0;
    }
    *entry = header->entry;
    return executable_entry;
}

static void sync_kernel_code(const struct boot_platform *platform)
{
#ifdef __mips__
    const UINT64 start = platform->kernel_base;
    for (UINT64 address = start; address < start + XV6_KERNEL_WINDOW; address += 4)
        __asm__ volatile("synci 0(%0)" :: "r"(address) : "memory");
    __asm__ volatile("sync" ::: "memory");
#elif defined(ARCH_RISCV64)
    (void)platform;
    __asm__ volatile("fence.i" ::: "memory");
#elif defined(ARCH_AARCH64)
    for (UINT64 line = platform->kernel_base; line < platform->kernel_base + XV6_KERNEL_WINDOW; line += 64)
        asm volatile("dc cvau, %0" :: "r"(line) : "memory");
    asm volatile("dsb ish; ic iallu; dsb ish; isb" ::: "memory");
#elif defined(ARCH_LOONG64)
    (void)platform;
    asm volatile("dbar 0; ibar 0" ::: "memory");
#else
    (void)platform;
#endif
}

EFI_STATUS boot_elf_kernel(EFI_HANDLE image, EFI_SYSTEM_TABLE *system,
                           const struct boot_platform *platform)
{
    EFI_BOOT_SERVICES *bs = system->BootServices;
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *out = system->ConOut;
    UINT8 *buffer;
    UINTN size;
    UINT64 entry;
    EFI_PHYSICAL_ADDRESS kernel = platform->firmware_base + platform->kernel_base - platform->direct_base;
    EFI_PHYSICAL_ADDRESS arena = platform->firmware_base + platform->arena_limit - 1;
    const UINTN kernel_pages = XV6_KERNEL_WINDOW / PAGE;
    const UINTN handoff_pages = (sizeof(BootInfo) + PAGE - 1) / PAGE;
    const UINTN arena_pages = XV6_ARENA_BYTES / PAGE + handoff_pages + (PGSIZE - PAGE) / PAGE;
    const UINTN map_pages = 16;
    EFI_PHYSICAL_ADDRESS map = 0;

    bs->SetWatchdogTimer(0, 0, 0, NULL);
    out->OutputString(out, u"xv6-uefi: loading kernel.elf\r\n");
    EFI_STATUS status = read_kernel(bs, image, &buffer, &size);
    if (EFI_ERR(status))
        goto failed;
    status = bs->AllocatePages(AllocateAddress, EfiLoaderCode, kernel_pages, &kernel);
    if (EFI_ERR(status)) {
        report_status(out, u"Allocate kernel pages: ", status);
        goto free_buffer;
    }
    if (!load_kernel(buffer, size, platform, &entry)) {
        status = EFI_LOAD_ERROR;
        goto free_kernel;
    }
    bs->FreePool(buffer);
    status = bs->AllocatePages(AllocateMaxAddress, EfiLoaderData, arena_pages, &arena);
    if (EFI_ERR(status)) {
        report_status(out, u"Allocate page arena: ", status);
        goto free_loaded_kernel;
    }
    status = bs->AllocatePages(AllocateAnyPages, EfiLoaderData, map_pages, &map);
    if (EFI_ERR(status))
        goto free_arena;

    out->OutputString(out, u"xv6-uefi: exiting boot services\r\n");
    UINT64 arena_base = platform->direct_base + (arena - platform->firmware_base);
    BootInfo *info = (void *)(platform->use_firmware_addresses ? arena : arena_base);
    for (UINTN offset = 0; offset < sizeof(*info); offset++)
        ((UINT8 *)info)[offset] = 0;
    info->page_arena_base = PGROUNDUP(arena_base + handoff_pages * PAGE);
    info->page_arena_size = XV6_ARENA_BYTES;
    sync_kernel_code(platform);
    int exit_attempted = 0;
    for (unsigned attempt = 0; attempt < 4; attempt++) {
        UINTN map_size = map_pages * PAGE;
        UINTN key, descriptor_size;
        UINT32 version;
        status = bs->GetMemoryMap(&map_size, (void *)map, &key, &descriptor_size, &version);
        if (EFI_ERR(status))
            break;
        if (descriptor_size < sizeof(EFI_MEMORY_DESCRIPTOR)) {
            status = EFI_LOAD_ERROR;
            break;
        }
        UINTN count = map_size / descriptor_size;
        if (count > BOOT_MEMORY_MAP_MAX)
            count = BOOT_MEMORY_MAP_MAX;
        info->memory_map_count = count;
        for (UINTN index = 0; index < count; index++) {
            const EFI_MEMORY_DESCRIPTOR *desc = (const void *)(map + index * descriptor_size);
            info->memory_map[index] = (MemoryMapEntry){
                desc->Type, desc->PhysicalStart, desc->VirtualStart,
                desc->NumberOfPages, desc->Attribute
            };
        }
        exit_attempted = 1;
        status = bs->ExitBootServices(image, key);
        if (!EFI_ERR(status)) {
            typedef void (*kernel_entry)(BootInfo *) __attribute__((noreturn));
            if (platform->use_firmware_addresses)
                entry = entry - platform->direct_base + platform->firmware_base;
            ((kernel_entry)entry)((BootInfo *)arena_base);
        }
        if (status != EFI_INVALID_PARAMETER)
            break;
    }
    if (exit_attempted)
        for (;;)
            __asm__ volatile("");
    bs->FreePages(map, map_pages);

free_arena:
    bs->FreePages(arena, arena_pages);
free_loaded_kernel:
    bs->FreePages(kernel, kernel_pages);
    goto failed;
free_kernel:
    bs->FreePages(kernel, kernel_pages);
free_buffer:
    bs->FreePool(buffer);
failed:
    report_status(out, u"xv6-uefi: kernel load failed: ", status);
    return status;
}
