#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "cpu.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"

enum {
  EXC_MOD = 1,
  EXC_TLBL = 2,
  EXC_TLBS = 3,
  EXC_SYSCALL = 8,
};

uint64 mips_trap_stack;
static struct proc *tlb_owner;

extern char mips_vectors[];
void mips_restore(struct trapframe *) __attribute__((noreturn));

_Static_assert(sizeof(struct trapframe) == 288, "MIPS trap frame size");
_Static_assert(__builtin_offsetof(struct trapframe, epc) == 272, "MIPS EPC offset");

void trapinit(void)
{
  initlock(&tickslock, "time");
}

void trapinithart(void)
{
  MIPS_WRITE(15, 1, (uint64)mips_vectors);
  MIPS_WRITE(13, 0, 0);
  timer_start();
  MIPS_WRITE(12, 0, MIPS_STATUS_KERNEL);
}

static void prepare_user(struct proc *process)
{
  intr_off();
  if (tlb_owner != process) {
    mips_tlb_flush();
    tlb_owner = process;
  }
  mips_trap_stack = process->kstack + PGSIZE;
  process->trapframe->status = MIPS_STATUS_USER;
}

void arch_user_return(void)
{
  struct proc *process = myproc();
  prepare_user(process);
  mips_restore(process->trapframe);
}

void mips_trap(struct trapframe *frame, uint64 cause, uint64 address)
{
  const int exception = (cause >> 2) & 31;
  const int from_user = (frame->status & MIPS_KSU) == MIPS_USER;
  struct proc *process = myproc();

  if (!from_user) {
    if (exception == 0 && (cause & MIPS_IP7)) {
      timer_tick();
      if (process)
        yield();
      return;
    }
    printk("kernel trap: cause %lx epc %lx address %lx\n", cause, frame->epc, address);
    panic("MIPS kernel trap");
  }

  *process->trapframe = *frame;
  if (exception == EXC_SYSCALL && !(cause & (1UL << 31))) {
    if (killed(process))
      kexit(-1);
    process->trapframe->epc += 4;
    intr_on();
    syscall();
    intr_off();
    tlb_owner = 0;
  } else if (exception == 0 && (cause & MIPS_IP7)) {
    timer_tick();
    yield();
  } else if ((exception != EXC_TLBL && exception != EXC_TLBS && exception != EXC_MOD) ||
             mips_tlb_refill(process, address, exception != EXC_TLBL) < 0) {
    setkilled(process);
  }

  if (killed(process))
    kexit(-1);
  arch_user_return();
}
