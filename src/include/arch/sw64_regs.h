#ifndef XV6_SW64_REGS_H
#define XV6_SW64_REGS_H

#define SW64_CSR_PS      0xe8
#define SW64_CSR_PC      0xe9
#define SW64_CSR_EARG0   0xea
#define SW64_CSR_SCRATCH 0xed
#define SW64_CSR_SP      0xee
#define SW64_CSR_KTP     0xef
#define SW64_CSR_CAUSE   0xf0

#define SW64_USER_MODE   8
#define SW64_TIMER_IRQ   9

#define SW64_HMC_HALT    0x00
#define SW64_HMC_WRAP_ASID 0x10
#define SW64_HMC_WRENT   0x34
#define SW64_HMC_SWPIPL  0x35
#define SW64_HMC_WRTIMER 0x3b
#define SW64_HMC_RTI     0x3f

#define SW64_TF_SP      240
#define SW64_TF_STATUS  248
#define SW64_TF_PC      256
#define SW64_TF_ADDRESS 264
#define SW64_TF_CAUSE   272
#define SW64_TF_SIZE    288

#endif
