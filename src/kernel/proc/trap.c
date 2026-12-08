#include "defs.h"
#include "spinlock.h"
#include "proc.h"

void usertrap_handle(int system_call, int timer, int page_fault, uint64 address)
{
    struct proc *process = myproc();
    if (system_call) {
        if (killed(process))
            kexit(-1);
        intr_on();
        syscall();
        intr_off();
    } else if (timer) {
        yield();
    } else if (!page_fault || !vmfault(process->pagetable, process->sz, address, 0)) {
        setkilled(process);
    }

    if (killed(process))
        kexit(-1);
    arch_user_return();
}
