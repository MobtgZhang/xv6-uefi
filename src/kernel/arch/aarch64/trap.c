#include "defs.h"
#include "spinlock.h"
#include "proc.h"

extern char vectors[];
extern int virtio_disk_irq;
void arm_restore(struct trapframe *, uint64) __attribute__((noreturn));

_Static_assert(sizeof(struct trapframe) == 272, "ARM exception frame size");

void trapinit(void)
{
    initlock(&tickslock, "time");
}

void trapinithart(void)
{
    asm volatile("msr vbar_el1, %0; isb" :: "r"(vectors) : "memory");
}

void arch_user_return(void)
{
    intr_off();
    struct proc *process = myproc();
    process->trapframe->status &= 0xf0000000UL;
    arch_switch_vm(process->pagetable);
    arm_restore(process->trapframe, process->kstack + PGSIZE);
}

void trap_handler(struct trapframe *frame, int type)
{
    uint64 syndrome, address;
    asm volatile("mrs %0, esr_el1; mrs %1, far_el1" : "=r"(syndrome), "=r"(address));
    int user = (frame->status & 15) == 0;
    int timer = 0;
    if (user)
        arch_switch_vm(0);

    if (type == 1) {
        uint32 token = gic_get_intid();
        uint32 irq = token & 1023;
        if (irq == 27) {
            timer_tick();
            timer = 1;
        } else if (irq == (uint32)virtio_disk_irq) {
            virtio_disk_intr();
        }
        if (irq < 1020)
            gic_eoi(token);
    }

    if (user) {
        *myproc()->trapframe = *frame;
        uint64 exception = syndrome >> 26;
        if (type == 1 && !timer)
            arch_user_return();
        usertrap_handle(type == 0 && exception == 0x15, timer,
                        type == 0 && exception == 0x24 && (syndrome & 0x3c) == 4, address);
    }
    if (type == 1) {
        if (timer && myproc())
            yield();
        return;
    }
    printk("ARM trap %lx pc %lx address %lx\n", syndrome, frame->epc, address);
    panic("ARM kernel trap");
}
