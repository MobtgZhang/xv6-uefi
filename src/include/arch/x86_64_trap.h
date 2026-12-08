#ifndef XV6_X86_64_TRAP_H
#define XV6_X86_64_TRAP_H

struct trapframe {
    uint64 r15, r14, r13, r12, r11, r10, a5, a4;
    uint64 rbp, a0, a1, a2, a3, rbx, a7;
    uint64 vector, error, epc, cs, flags, sp, ss;
};

#endif
