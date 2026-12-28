/* Gauntlet Dark Legacy (GUNE5D, Rev. 1), version 20: monsters in the compact form (mon/idx.py): the strips are shared by all poses of a kind,
   a pose only holds its points (x, y, z, normal; six shorts). Every point is mixed, turned and lit once, then the strips only copy.
   i_pts(out, n, p0, p1, p2, p3, w, others): up to four poses with their weights; i_strips(strips, points, wide texture places) */
    .text
    .set CA,4;.set CB,5;.set C2,6;.set C3,7;.set NZXY,8;.set NZ2,9;.set NZ3,10;.set A01,11;.set A23,12;.set B01,13
    .set B23,14;.set L0,15;.set L12,16;.set ZERO,17;.set ONE,18;.set W0,19;.set W1,20;.set W2,21;.set W3,22;.set T0,23;.set T1,24;.set T2,25
    .set PIPE,-0x8000
    .globl i_pts
i_pts:
    stwu 1,-0x80(1)
    stfd 14,0x10(1)
    stfd 15,0x18(1)
    stfd 16,0x20(1)
    stfd 17,0x28(1)
    stfd 18,0x30(1)
    stfd 19,0x38(1)
    stfd 20,0x40(1)
    stfd 21,0x48(1)
    stfd 22,0x50(1)
    stfd 23,0x58(1)
    stfd 24,0x60(1)
    stfd 25,0x68(1)
    lis 11,IQ@ha
    addi 11,11,IQ@l
    lwz 0,0(11)
    mfspr 12,917
    cmpw 12,0
    beq 1f
    mtspr 917,0                     /* GQR5: s16 / 128 */
1:  lwz 0,4(11)
    mfspr 12,915
    cmpw 12,0
    beq 1f
    mtspr 915,0                     /* GQR3: u8 */
1:  lis 12,0x802C7378@ha
    addi 12,12,0x802C7378@l         /* light; +0x30 ground light; +0x40 matrix; +0x80 direction */
    lfs 0,0x40(12)
    lfs 1,0x50(12)
    ps_merge00 CA,0,1               /* x */
    lfs 0,0x44(12)
    lfs 1,0x54(12)
    ps_merge00 CB,0,1               /* y */
    lfs 0,0x48(12)
    lfs 1,0x58(12)
    ps_merge00 C2,0,1
    lfs 0,0x4C(12)
    lfs 1,0x5C(12)
    ps_merge00 C3,0,1
    psq_l NZXY,0x60(12),0,0
    ps_neg NZXY,NZXY
    lfs 2,8(11)                     /* -0.5 */
    lfs 0,0x68(12)
    fmuls NZ2,0,2
    lis 7,0x8034
    lfs 0,0x506C(7)
    lfs 1,12(11)
    fmuls 0,0,1
    lfs 1,0x6C(12)
    fadds 0,1,0
    fmuls NZ3,0,2
    psq_l A01,0(12),0,0
    psq_l A23,8(12),0,0
    psq_l B01,0x30(12),0,0
    psq_l B23,0x38(12),0,0
    lfs L0,0x80(12)
    psq_l L12,0x84(12),0,0
    lfs ZERO,16(11)
    lfs ONE,20(11)
    mtctr 4
    addi 3,3,-16
    addi 5,5,-4
    .macro LIGHT
    ps_madds0 2,CA,0,C3             /* place on the screen side */
    ps_madds1 2,CB,0,2
    ps_madds0 2,C2,1,2
    fmadds 3,NZ2,1,NZ3
    ps_madd 0,NZXY,0,3
    ps_sum0 3,0,0,0
    psq_stu 2,16(3),0,0
    stfs 3,8(3)
    ps_mul 0,T2,L12                 /* light */
    ps_sum0 0,0,0,0
    ps_madds1 0,L0,1,0
    fsel 0,0,0,ZERO
    fsubs 1,ONE,0
    fsel 0,1,0,ONE
    ps_madds0 1,A01,0,B01
    ps_madds0 2,A23,0,B23
    psq_st 1,12(3),0,3
    psq_st 2,14(3),0,3
    .endm
    cmpwi 10,0
    bne 2f
    .balign 16
1:  psq_lu 0,4(5),0,5               /* one pose */
    psq_lu 1,4(5),0,5
    psq_lu T2,4(5),0,5
    LIGHT
    bdnz 1b
    b 9f
2:  lfs W0,0(9)
    lfs W1,4(9)
    lfs W2,8(9)
    lfs W3,12(9)
    lwz 7,0x18(9)
    lwz 6,0x14(9)
    lwz 8,0x1C(9)
    addi 6,6,-4
    addi 7,7,-4
    addi 8,8,-4
    .balign 16
3:  psq_lu 0,4(5),0,5               /* between poses */
    psq_lu 1,4(5),0,5
    psq_lu T2,4(5),0,5
    ps_muls0 0,0,W0
    ps_muls0 1,1,W0
    ps_muls0 T2,T2,W0
    .macro POSE r,w
    psq_lu T0,4(\r),0,5
    psq_lu T1,4(\r),0,5
    ps_madds0 0,T0,\w,0
    psq_lu T0,4(\r),0,5
    ps_madds0 1,T1,\w,1
    ps_madds0 T2,T0,\w,T2
    .endm
    POSE 6,W1
    POSE 7,W2
    POSE 8,W3
    LIGHT
    bdnz 3b
9:  lfd 14,0x10(1)
    lfd 15,0x18(1)
    lfd 16,0x20(1)
    lfd 17,0x28(1)
    lfd 18,0x30(1)
    lfd 19,0x38(1)
    lfd 20,0x40(1)
    lfd 21,0x48(1)
    lfd 22,0x50(1)
    lfd 23,0x58(1)
    lfd 24,0x60(1)
    lfd 25,0x68(1)
    addi 1,1,0x80
    blr

    .globl i_strips
i_strips:                           /* r3: number of points of the first strip; r4: points; r5: 1 = texture places of 16 bits */
    mflr 0
    stw 0,4(1)
    stwu 1,-0x20(1)
    lhz 6,0(3)
    cmpwi 6,0
    beq 9f
    stw 3,0x10(1)
    stw 4,0x14(1)
    stw 5,0x18(1)
    mr 5,6
    li 3,0x98
    li 4,0
    bl GXBegin                      /* the first time through the library: it sends what is still waiting */
    lwz 3,0x10(1)
    lwz 4,0x14(1)
    lwz 5,0x18(1)
    lhz 6,0(3)
    lis 11,IQ@ha
    addi 11,11,IQ@l
    lwz 0,24(11)
    mfspr 12,919
    cmpw 12,0
    beq 1f
    mtspr 919,0                     /* GQR7: u16 / 32768 */
1:  lwz 0,28(11)
    mfspr 12,916
    cmpw 12,0
    beq 1f
    mtspr 916,0                     /* GQR4: u8 / 32768 */
1:  lis 7,0x80128380@ha
    addi 7,7,0x80128380@l
    psq_l 4,0(7),0,0                /* scale and shift of the texture */
    psq_l 5,16(7),0,0
    cmpwi 5,0
    bne 5f
    b 2f
1:  lis 12,0xCC01
    li 0,0x98
    stb 0,PIPE(12)
    sth 6,PIPE(12)
2:  mtctr 6
    addi 3,3,-2
3:  lis 12,0xCC01
    lwzu 7,4(3)
    rlwinm 8,7,20,12,27
    add 8,8,4
    lfd 0,0(8)
    lfd 1,8(8)
    stfd 0,PIPE(12)
    stfd 1,PIPE(12)
    psq_l 2,2(3),0,4
    ps_madd 2,2,4,5
    ps_merge11 3,2,2
    stfs 2,PIPE(12)
    stfs 3,PIPE(12)
    bdnz 3b
    lhzu 6,4(3)
    cmpwi 6,0
    bne 1b
    b 9f
4:  lis 12,0xCC01
    li 0,0x98
    stb 0,PIPE(12)
    sth 6,PIPE(12)
5:  mtctr 6
    addi 3,3,-4
6:  lis 12,0xCC01
    lhzu 7,6(3)
    slwi 8,7,4
    add 8,8,4
    lfd 0,0(8)
    lfd 1,8(8)
    stfd 0,PIPE(12)
    stfd 1,PIPE(12)
    psq_l 2,2(3),0,7
    ps_madd 2,2,4,5
    ps_merge11 3,2,2
    stfs 2,PIPE(12)
    stfs 3,PIPE(12)
    bdnz 6b
    lhzu 6,6(3)
    cmpwi 6,0
    bne 4b
9:  lwz 0,0x24(1)
    addi 1,1,0x20
    mtlr 0
    blr
    .align 2
IQ: .long 0x07070000,0x00040004
    .float -0.5,-1.1920742e-07,0.0,1.0
    .long 0x0F050000,0x0F040000

    .globl t_idx,t_same
t_idx:                              /* sDrawGeom, before its loop over the packets: r28 = the model's data */
    lwz 0,4(28)
    lis 3,0x4744
    ori 3,3,0x4C50
    cmpw 0,3
    beq 1f
    lwz 0,0(28)
    b back_idx
1:  mr 3,28
    bl i_draw
    b end_idx
t_same:                             /* may two poses be mixed? r30, r29: their models */
    lwz 3,0x1C(30)
    lwz 4,0x1C(29)
    lis 5,0x4744
    ori 5,5,0x4C50
    lwz 6,4(3)
    lwz 7,4(4)
    cmpw 0,6,5
    cmpw 1,7,5
    beq 1f
    beq 1,3f
    lwz 24,0xC(30)
    b back_same
1:  bne 1,3f
    bl i_same
    cmpwi 3,0
    beq 3f
    b same_yes
3:  b same_no
