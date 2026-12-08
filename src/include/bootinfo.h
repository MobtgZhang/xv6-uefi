#ifndef _BOOTINFO_H_
#define _BOOTINFO_H_

#include <stdint.h>

#define BOOT_MEMORY_MAP_MAX 256

typedef struct {
    uint32_t type;
    uint64_t phys_start;
    uint64_t virt_start;
    uint64_t num_pages;
    uint64_t attribute;
} MemoryMapEntry;

typedef struct BootInfo {
    uint64_t framebuffer_base;
    uint64_t framebuffer_size;
    uint32_t screen_width;
    uint32_t screen_height;
    uint32_t pixels_per_scan_line;
    uint32_t pixel_format;

    MemoryMapEntry memory_map[BOOT_MEMORY_MAP_MAX];
    uint32_t memory_map_count;

    uint64_t runtime_services;
    uint64_t page_arena_base;
    uint64_t page_arena_size;
} BootInfo;

#define PIXEL_FORMAT_RGBX 0
#define PIXEL_FORMAT_BGRX 1

#define EFI_CONVENTIONAL_MEMORY 7
#define EFI_LOADER_CODE         1
#define EFI_LOADER_DATA         2
#define EFI_BOOT_SERVICES_CODE  3
#define EFI_BOOT_SERVICES_DATA  4

#endif
