/*
 * LoongArch 64 exception handler entry.
 * Save all GPRs ($r1-$r31), load exception info from CSRs
 * (ESTAT, ERA, BADV), call trap_handler, restore, ertn.
 */
    .section .text
    .globl trap_entry
    .extern trap_handler

    .macro SAVE_REG reg, off
    st.d   $\reg, $sp, \off
    .endm

    .macro RESTORE_REG reg, off
    ld.d   $\reg, $sp, \off
    .endm

trap_entry:
    addi.d  $sp, $sp, -256
    SAVE_REG 1, 0
    SAVE_REG 2, 8
    SAVE_REG 3, 16
    SAVE_REG 4, 24
    SAVE_REG 5, 32
    SAVE_REG 6, 40
    SAVE_REG 7, 48
    SAVE_REG 8, 56
    SAVE_REG 9, 64
    SAVE_REG 10, 72
    SAVE_REG 11, 80
    SAVE_REG 12, 88
    SAVE_REG 13, 96
    SAVE_REG 14, 104
    SAVE_REG 15, 112
    SAVE_REG 16, 120
    SAVE_REG 17, 128
    SAVE_REG 18, 136
    SAVE_REG 19, 144
    SAVE_REG 20, 152
    SAVE_REG 21, 160
    SAVE_REG 22, 168
    SAVE_REG 23, 176
    SAVE_REG 24, 184
    SAVE_REG 25, 192
    SAVE_REG 26, 200
    SAVE_REG 27, 208
    SAVE_REG 28, 216
    SAVE_REG 29, 224
    SAVE_REG 30, 232
    SAVE_REG 31, 240

    csrrd   $a0, 0x5
    csrrd   $a1, 0x6
    csrrd   $a2, 0x7

    bl      trap_handler

    RESTORE_REG 1, 0
    RESTORE_REG 2, 8
    RESTORE_REG 3, 16
    RESTORE_REG 4, 24
    RESTORE_REG 5, 32
    RESTORE_REG 6, 40
    RESTORE_REG 7, 48
    RESTORE_REG 8, 56
    RESTORE_REG 9, 64
    RESTORE_REG 10, 72
    RESTORE_REG 11, 80
    RESTORE_REG 12, 88
    RESTORE_REG 13, 96
    RESTORE_REG 14, 104
    RESTORE_REG 15, 112
    RESTORE_REG 16, 120
    RESTORE_REG 17, 128
    RESTORE_REG 18, 136
    RESTORE_REG 19, 144
    RESTORE_REG 20, 152
    RESTORE_REG 21, 160
    RESTORE_REG 22, 168
    RESTORE_REG 23, 176
    RESTORE_REG 24, 184
    RESTORE_REG 25, 192
    RESTORE_REG 26, 200
    RESTORE_REG 27, 208
    RESTORE_REG 28, 216
    RESTORE_REG 29, 224
    RESTORE_REG 30, 232
    RESTORE_REG 31, 240

    addi.d  $sp, $sp, 256
    ertn
