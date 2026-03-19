#include "types.h"
#include "defs.h"
#include "arch.h"
#include "memlayout.h"
#include "bootinfo.h"

static BootInfo kernel_bootinfo;

void kmain(BootInfo *info)
{
    memcpy(&kernel_bootinfo, info, sizeof(BootInfo));

    console_init(
        (uint32*)kernel_bootinfo.framebuffer_base,
        kernel_bootinfo.screen_width,
        kernel_bootinfo.screen_height,
        kernel_bootinfo.pixels_per_scan_line,
        kernel_bootinfo.pixel_format
    );

    console_clear();
    console_set_color(0x00AADDFF, 0x00000000);
    console_puts("xv6-uefi kernel booting...\n\n");
    console_set_color(0x00FFFFFF, 0x00000000);

    arch_init();

    kalloc_init(&kernel_bootinfo);
    console_printf("[OK] Memory: %d free pages (%d KB)\n",
        (int)kmem_free_pages(),
        (int)(kmem_free_pages() * 4));

    arch_enable_irq();
    console_puts("[OK] Interrupts enabled\n\n");

    console_set_color(0x0000FF00, 0x00000000);
    console_puts("All subsystems initialized successfully.\n\n");
    console_set_color(0x00FFFFFF, 0x00000000);

    shell_run();

    arch_disable_irq();
    while (1) arch_halt();
}
