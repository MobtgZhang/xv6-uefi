/*
 * Physical page allocator, inspired by xv6.
 * Uses a free list of 4KB pages.
 */
#include "types.h"
#include "defs.h"
#include "memlayout.h"
#include "spinlock.h"
#include "bootinfo.h"

uint64 arena_start;
uint64 arena_end;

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

    uint64 start = info->page_arena_base;
    uint64 size = info->page_arena_size;
    if (size == 0 || ((start | size) & PGMASK) || start + size < start)
        panic("invalid UEFI page arena");
    arena_start = start;
    arena_end = start + size;
    kfree_range((void *)arena_start, (void *)arena_end);
    kmem.total_count = kmem.free_count;
}

void kfree(void *pa)
{
    uint64 addr = (uint64)pa;
    if ((addr & PGMASK) || addr < arena_start || addr >= arena_end)
        panic("kfree");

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
