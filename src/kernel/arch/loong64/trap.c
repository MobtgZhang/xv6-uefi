#include "defs.h"
#include "spinlock.h"
#include "proc.h"

extern char trap_entry[];
void loong_restore(struct trapframe *, uint64) __attribute__((noreturn));

_Static_assert(sizeof(struct trapframe) == 272, "LoongArch exception frame size");

void trapinit(void)
{
    initlock(&tickslock, "time");
}

void trapinithart(void)
{
    __builtin_loongarch_csrwr_d((uint64)trap_entry, LOONGARCH_CSR_EENTRY);
    __builtin_loongarch_csrwr_d(1U << 11, LOONGARCH_CSR_ECFG);
}

void arch_user_return(void)
{
    intr_off();
    struct proc *process = myproc();
    process->trapframe->status = 7;
    arch_switch_vm(process->pagetable);
    loong_restore(process->trapframe, process->kstack + PGSIZE);
}

void trap_handler(struct trapframe *frame)
{
    uint64 status = __builtin_loongarch_csrrd_d(LOONGARCH_CSR_ESTAT);
    uint64 address = __builtin_loongarch_csrrd_d(LOONGARCH_CSR_BADV);
    int exception = (status >> 16) & 63;
    int timer = exception == 0 && (status & (1U << 11));

    if (timer)
        timer_tick();

    if (frame->status & 3) {
        if (exception == 11)
            frame->epc += 4;
        *myproc()->trapframe = *frame;
        usertrap_handle(exception == 11, timer, exception == 1 || exception == 2, address);
    }
    if (timer) {
        if (myproc())
            yield();
        return;
    }
    printk("LoongArch trap %lx pc %lx address %lx\n", status, frame->epc, address);
    panic("LoongArch kernel trap");
}
