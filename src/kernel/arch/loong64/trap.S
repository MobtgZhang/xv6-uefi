.section .text,"ax"
.balign 4096
.globl trap_entry
trap_entry:
    csrwr $t0, 0x31
    csrrd $t0, 0x1
    andi $t0, $t0, 3
    beqz $t0, kernel_entry
    csrwr $sp, 0x30
    addi.d $sp, $sp, -272
    csrrd $t0, 0x30
    b save_frame
kernel_entry:
    addi.d $sp, $sp, -272
    addi.d $t0, $sp, 272
save_frame:
    st.d $t0, $sp, 24
    csrrd $t0, 0x31
.irp reg,0,1,2,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    st.d $r\reg, $sp, (8*\reg)
.endr
    csrrd $t0, 0x6
    st.d $t0, $sp, 256
    csrrd $t0, 0x1
    st.d $t0, $sp, 264
    move $a0, $sp
    bl trap_handler
    move $a0, $sp
    b restore_frame

.globl loong_restore
loong_restore:
    csrwr $a1, 0x30
restore_frame:
    ld.d $t0, $a0, 256
    csrwr $t0, 0x6
    ld.d $t0, $a0, 264
    csrwr $t0, 0x1
.irp reg,1,2,3,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    ld.d $r\reg, $a0, (8*\reg)
.endr
    ld.d $a0, $a0, 32
    ertn

.balign 4096
.globl loong_refill
loong_refill:
    csrwr $t0, 0x8b
    csrrd $t0, 0x1b
    lddir $t0, $t0, 2
    bstrins.d $t0, $zero, 11, 0
    beqz $t0, empty_pair
    lddir $t0, $t0, 1
    bstrins.d $t0, $zero, 11, 0
    beqz $t0, empty_pair
    ldpte $t0, 0
    ldpte $t0, 1
    b fill_pair
empty_pair:
    csrwr $zero, 0x8c
    csrwr $zero, 0x8d
fill_pair:
    tlbfill
    csrrd $t0, 0x8b
    ertn
