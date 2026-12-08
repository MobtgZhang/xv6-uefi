#ifndef XV6_SW64_TRAP_H
#define XV6_SW64_TRAP_H

struct trapframe {
    uint64 a7;
    uint64 scratch[15];
    uint64 a0, a1, a2, a3, a4, a5;
    uint64 temporary[8];
    uint64 sp;
    uint64 status;
    uint64 epc;
    uint64 address;
    uint64 cause;
    uint64 padding;
};

_Static_assert(sizeof(struct trapframe) == SW64_TF_SIZE, "SW64 trapframe size");
_Static_assert(offsetof(struct trapframe, sp) == SW64_TF_SP, "SW64 trapframe SP");
_Static_assert(offsetof(struct trapframe, epc) == SW64_TF_PC, "SW64 trapframe PC");

#endif
