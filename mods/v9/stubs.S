    .text
    .globl t_eval
t_eval:                         /* CalcAnimation: pose of one node */
    mr 9,24
    b an_eval
    .globl t_part
t_part:                         /* CritterBossAI: a part copies its parent */
    addi 7,31,0x78
    b an_part
    .globl t_tex29
t_tex29:
    mr 6,29
    b an_seqtex
    .globl t_tex30
t_tex30:
    mr 6,30
    b an_seqtex
    .globl t_tex31
t_tex31:
    mr 6,31
    b an_seqtex
    .globl t_obj
t_obj:                          /* AnimateNode: next picture of a model */
    mr 7,30
    b an_obj
    .globl t_vtx
t_vtx:                          /* sDrawGeom: one corner point */
    lis 5,0x8000
    lwz 0,0x2FA4(5)
    cmpwi 0,0
    beq 1f
    mflr 0
    stwu 1,-16(1)
    stw 0,20(1)
    mr 4,20
    mr 5,28
    bl an_vtx
    lwz 0,20(1)
    mtlr 0
    addi 1,1,16
    addi 3,1,0x144
    mr 4,3
1:  lfs 1,-0x47b4(2)
    b vec3Div__FR4vec3R4vec3f
    .globl t_len
t_len:                          /* CalcAnimInfo: is the sequence over?  At 60 FPS the original test is met 1/60 s too early */
    bne 9f
    lis 4,k30@ha
    lfs 6,k30@l(4)
    lfs 4,0x30(31)
    lfs 5,0x20(31)
    fsubs 4,4,5
    fmuls 4,4,6                 /* time since the start in 1/30 s */
    frsp 5,0                    /* number of frames - 0.5 */
    fmuls 5,5,31
    fmuls 5,5,6
    lis 4,k99@ha
    lfs 7,k99@l(4)
    fadds 5,5,7
    fctiwz 5,5
    stfd 5,0x18(1)
    lwz 4,0x1c(1)               /* 1/30 s steps the original game needs */
    lis 5,k25@ha
    lfs 7,k25@l(5)
    fadds 4,4,7
    fctiwz 4,4
    stfd 4,0x18(1)
    lwz 5,0x1c(1)
    cmpw 5,4
    bge 8f
    fsub 30,0,2                 /* not yet: stay on the last frame */
    b len_store
8:  b len_done
9:  b len_run
    .section .rodata
    .balign 4
k30: .float 30.0
k99: .float 0.99
k25: .float 0.25
