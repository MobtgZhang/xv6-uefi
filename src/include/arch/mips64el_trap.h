#ifndef XV6_MIPS64EL_TRAP_H
#define XV6_MIPS64EL_TRAP_H

struct trapframe {
  uint64 zero, at, a7, v1;
  uint64 a0, a1, a2, a3, a4, a5, a6, t3;
  uint64 t4, t5, t6, t7, s0, s1, s2, s3;
  uint64 s4, s5, s6, s7, t8, t9, k0, k1;
  uint64 gp, sp, fp, ra, hi, lo, epc, status;
};

#endif
