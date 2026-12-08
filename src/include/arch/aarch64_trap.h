#ifndef XV6_AARCH64_TRAP_H
#define XV6_AARCH64_TRAP_H

struct trapframe {
    uint64 a0, a1, a2, a3, a4, a5, x6, x7, a7, x9;
    uint64 x10, x11, x12, x13, x14, x15, x16, x17, x18, x19;
    uint64 x20, x21, x22, x23, x24, x25, x26, x27, x28, x29;
    uint64 x30, epc, status, sp;
};

#endif
