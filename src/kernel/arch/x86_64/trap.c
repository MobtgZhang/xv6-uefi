#include "defs.h"
#include "spinlock.h"
#include "proc.h"
#include "traps.h"

void x86_set_kernel_stack(uint64);
void x86_restore(struct trapframe *) __attribute__((noreturn));

_Static_assert(sizeof(struct trapframe) == 176, "x86 interrupt frame size");

void trapinit(void)
{
    initlock(&tickslock, "time");
}

void trapinithart(void)
{
}

void arch_user_return(void)
{
    intr_off();
    struct proc *process = myproc();
    struct trapframe *frame = process->trapframe;
    frame->cs = 0x1b;
    frame->ss = 0x23;
    frame->flags = (frame->flags & 0x8d5) | 0x202;
    x86_set_kernel_stack(process->kstack + PGSIZE);
    arch_switch_vm(process->pagetable);
    x86_restore(frame);
}

void trap_handler(struct trapframe *frame)
{
    int user = (frame->cs & 3) == 3;
    int timer = frame->vector == IRQ_OFFSET + IRQ_TIMER;
    uint64 address = rcr2();
    if (user)
        arch_switch_vm(0);

    if (timer) {
        pic_eoi(IRQ_TIMER);
        clock_tick();
        uartintr();
    }
    if (user) {
        *myproc()->trapframe = *frame;
        usertrap_handle(frame->vector == T_SYSCALL, timer,
                        frame->vector == T_PGFLT && !(frame->error & 17), address);
    }
    if (timer) {
        if (myproc())
            yield();
        return;
    }
    printk("x86 trap %lu error %lx pc %lx address %lx\n",
           frame->vector, frame->error, frame->epc, address);
    panic("x86 kernel trap");
}
