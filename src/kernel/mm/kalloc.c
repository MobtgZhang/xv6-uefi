/*
 * Physical page allocator, inspired by xv6.
 * Uses a free list of 4KB pages.
 */
#include "types.h"
#include "defs.h"
#include "memlayout.h"
#include "spinlock.h"
#include "bootinfo.h"

struct run {
    struct run *next;
};

static struct {
    struct spinlock lock;
    struct run *freelist;
    uint64 free_count;
    uint64 total_count;
} kmem;

static void kfree_range(void *start, void *end)
{
    char *p = (char*)PGROUNDUP((uint64)start);
    for (; p + PGSIZE <= (char*)end; p += PGSIZE)
        kfree(p);
}

void kalloc_init(BootInfo *info)
{
    initlock(&kmem.lock, "kmem");
    kmem.freelist = NULL;
    kmem.free_count = 0;
    kmem.total_count = 0;

    for (uint32 i = 0; i < info->memory_map_count; i++) {
        MemoryMapEntry *e = &info->memory_map[i];

        int usable = (e->type == EFI_CONVENTIONAL_MEMORY) ||
                     (e->type == EFI_BOOT_SERVICES_CODE) ||
                     (e->type == EFI_BOOT_SERVICES_DATA);

        if (!usable)
            continue;

        uint64 start = e->phys_start;
        uint64 end   = e->phys_start + e->num_pages * PGSIZE;

        if (start < 0x200000)
            start = 0x200000;
        if (end <= start)
            continue;

        if (end > 0x4000000)
            end = 0x4000000;
        if (end <= start)
            continue;

        kfree_range((void*)start, (void*)end);
    }

    kmem.total_count = kmem.free_count;
}

void kfree(void *pa)
{
    uint64 addr = (uint64)pa;
    if (addr % PGSIZE || addr < 0x200000)
        return;

    acquire(&kmem.lock);
    struct run *r = (struct run*)pa;
    r->next = kmem.freelist;
    kmem.freelist = r;
    kmem.free_count++;
    release(&kmem.lock);
}

void *kalloc(void)
{
    acquire(&kmem.lock);
    struct run *r = kmem.freelist;
    if (r) {
        kmem.freelist = r->next;
        kmem.free_count--;
    }
    release(&kmem.lock);

    if (r)
        memset(r, 0, PGSIZE);
    return (void*)r;
}

uint64 kmem_free_pages(void)
{
    return kmem.free_count;
}

uint64 kmem_total_pages(void)
{
    return kmem.total_count;
}
