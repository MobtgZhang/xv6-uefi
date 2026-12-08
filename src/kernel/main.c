#include "defs.h"
#include "bootinfo.h"
#include "spinlock.h"

void kmain(BootInfo *info)
{
    consoleinit();
    printkinit();
    printk("xv6-uefi kernel booting...\n");
    kalloc_init(info);
    printk("Memory: %lu free pages\n", kmem_free_pages());
    kvminit();
    kvminithart();
    procinit();
    trapinit();
    trapinithart();
    arch_init();
    binit();
    iinit();
    fileinit();
    virtio_disk_init();
    userinit();
    scheduler();
}

uint ticks;
struct spinlock tickslock;

void clock_tick(void)
{
    acquire(&tickslock);
    ticks++;
    wakeup(&ticks);
    release(&tickslock);
}
