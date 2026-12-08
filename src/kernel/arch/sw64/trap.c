#include "defs.h"
#include "spinlock.h"
#include "proc.h"

extern struct spinlock tickslock;
extern void sw64_vector_0(void), sw64_vector_1(void), sw64_vector_2(void);
extern void sw64_vector_3(void), sw64_vector_4(void), sw64_vector_5(void);
extern void sw64_restore(struct trapframe *) __attribute__((noreturn));
extern void sw64_set_kernel_stack(uint64 *);

static uint64 kernel_sp;

void trapinit(void)
{
    initlock(&tickslock, "time");
}

void trapinithart(void)
{
    static void (*const vectors[])(void) = {
        sw64_vector_0, sw64_vector_1, sw64_vector_2,
        sw64_vector_3, sw64_vector_4, sw64_vector_5,
    };
    for (uint64 slot = 0; slot < sizeof(vectors) / sizeof(vectors[0]); slot++) {
        register uint64 entry asm("$16") = (uint64)vectors[slot];
        register uint64 index asm("$17") = slot;
        asm volatile("sys_call %2" : "+r"(entry), "+r"(index) : "i"(SW64_HMC_WRENT)
                     : "$1", "$22", "$23", "$24", "$25", "memory");
    }
    sw64_set_kernel_stack(&kernel_sp);
}

void arch_user_return(void)
{
    intr_off();
    struct proc *process = myproc();
    kernel_sp = process->kstack + PGSIZE;
    process->trapframe->status = SW64_USER_MODE;
    arch_switch_vm(process->pagetable);
    sw64_restore(process->trapframe);
}

void sw64_trap(struct trapframe *frame, uint64 vector)
{
    int timer = vector == 0 && frame->address == SW64_TIMER_IRQ;
    if (timer)
        timer_tick();
    if (frame->status & SW64_USER_MODE) {
        if (vector == 5)
            frame->epc += 4;
        *myproc()->trapframe = *frame;
        usertrap_handle(vector == 5, timer, vector == 2, frame->address);
    }
    if (vector == 0) {
        if (timer && myproc())
            yield();
        return;
    }
    printk("SW64 trap %lu cause %lx pc %lx address %lx\n",
           vector, frame->cause, frame->epc, frame->address);
    panic("SW64 kernel trap");
}
