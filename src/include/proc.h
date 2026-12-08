#ifndef XV6_PROC_H
#define XV6_PROC_H

#include "param.h"
#include "cpu.h"

// Saved registers for kernel context switches.
struct context {
  uint64 ra;
  uint64 sp;

  // callee-saved
  uint64 s0;
  uint64 s1;
  uint64 s2;
  uint64 s3;
  uint64 s4;
  uint64 s5;
  uint64 s6;
  uint64 s7;
  uint64 s8;
  uint64 s9;
  uint64 s10;
  uint64 s11;
};

// Per-CPU state.
struct cpu {
  struct proc *proc;      // The process running on this cpu, or null.
  struct context context; // swtch() here to enter scheduler().
  int noff;               // Depth of push_off() nesting.
  int intena;             // Were interrupts enabled before push_off()?
};

extern struct cpu cpus[NCPU];

// per-process data for the trap handling code in trampoline.S.
// sits in a page by itself just under the trampoline page in the
// user page table. not specially mapped in the kernel page table.
// uservec in trampoline.S saves user registers in the trapframe,
// then initializes registers from the trapframe's
// kernel_sp, kernel_hartid, kernel_satp, and jumps to kernel_trap.
// prepare_return() and userret in trampoline.S set up
// the trapframe's kernel_*, restore user registers from the
// trapframe, switch to the user page table, and enter user space.
#if defined(ARCH_MIPS64EL)
#include "arch/mips64el_trap.h"
#elif defined(ARCH_RISCV64)
#include "arch/riscv64_trap.h"
#elif defined(ARCH_X86_64)
#include "arch/x86_64_trap.h"
#elif defined(ARCH_AARCH64)
#include "arch/aarch64_trap.h"
#elif defined(ARCH_LOONG64)
#include "arch/loong64_trap.h"
#elif defined(ARCH_SW64)
#include "arch/sw64_trap.h"
#endif

static inline uint64 arch_syscall_number(const struct trapframe *frame)
{
    return frame->a7;
}

static inline uint64 arch_user_initial_sp(uint64 stack)
{
#ifdef ARCH_X86_64
    return stack - sizeof(uint64);
#else
    return stack;
#endif
}

static inline void arch_set_syscall_result(struct trapframe *frame, uint64 result)
{
#if defined(ARCH_MIPS64EL) || defined(ARCH_X86_64) || defined(ARCH_SW64)
    frame->a7 = result;
#else
    frame->a0 = result;
#endif
}

enum procstate { UNUSED, USED, SLEEPING, RUNNABLE, RUNNING, ZOMBIE };

// Per-process state
struct proc {
  struct spinlock lock;

  // p->lock must be held when using these:
  enum procstate state; // Process state
  void *chan;           // If non-zero, sleeping on chan
  int killed;           // If non-zero, have been killed
  int xstate;           // Exit status to be returned to parent's wait
  int pid;              // Process ID

  // wait_lock must be held when using this:
  struct proc *parent; // Parent process

  // these are private to the process, so p->lock need not be held.
  uint64 kstack;               // Virtual address of kernel stack
  uint64 sz;                   // Size of process memory (bytes)
  pagetable_t pagetable;       // User page table
  struct trapframe *trapframe; // data page for trampoline.S
  struct context context;      // swtch() here to run process
  struct file *ofile[NOFILE];  // Open files
  struct inode *cwd;           // Current directory
  char name[16];               // Process name (debugging)
};

#endif
