#ifndef XV6_LOONG64_TRAP_H
#define XV6_LOONG64_TRAP_H

struct trapframe {
    uint64 zero, ra, tp, sp, a0, a1, a2, a3;
    uint64 a4, a5, a6, a7, t0, t1, t2, t3;
    uint64 t4, t5, t6, t7, t8, r21, fp, s0;
    uint64 s1, s2, s3, s4, s5, s6, s7, s8;
    uint64 epc, status;
};

#endif
