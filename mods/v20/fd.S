/* Gauntlet Dark Legacy (GUNE5D, Rev. 1), v17: the drawing loop once more, for the plain case that makes up most of a picture.
   Points go straight into the graphics pipe, two numbers at a time ("paired singles"), and all strips face the same way: a strip that would
   need the other side culled starts with its first point twice. So the graphics chip no longer has to be switched over for every second strip,
   which cost a new draw call each time.
   fast2(p, n, t, cnt, pf, cf, flat, k): places, normals (bit 15: a new strip starts), texture places, number of points, their formats,
   which side the first triangle shows, second colour set (walls that carry their light).
   Heroes and monsters between two of their pictures: every point is the sum of up to four pictures (see an.c), done here as well. */
    .text
    .set CA,4;.set CB,5;.set C2,6;.set C3,7;.set NZXY,8;.set NZ2,9;.set NZ3,10;.set SC,11;.set OF,12;.set A01,13
    .set A23,24;.set B01,25;.set B23,26;.set L0,27;.set L1,28;.set L2,29;.set ZERO,30;.set ONE,31
    .set W0,14;.set W1,15;.set W2,16;.set W3,17
    .set PIPE,-0x8000
    .set MOV,0x80326F60+6000        /* the other pictures: 3 x 56 bytes; +20 weight, +24 places, +28 normals */
    .globl fast2
fast2:
    mflr 0
    stw 0,4(1)
    stwu 1,-0x100(1)
    stmw 14,0x98(1)
    lis 12,0x8000
    lwz 0,0x2FA4(12)
    stw 0,0x24(1)                   /* a moving model? */
    mr 31,3
    mr 30,4
    mr 29,5
    mr 28,6
    mr 27,10
    clrlwi 26,9,31
    lis 12,0x8034                   /* one side for all */
    lwz 0,0x503C(12)
    cmpwi 0,1
    beq 1f
    li 0,1
    stw 0,0x503C(12)
    lis 3,0x801283B4@ha
    lwz 3,0x801283B4@l(3)
    stw 7,0x18(1)
    stw 8,0x1C(1)
    bl GXSetCullMode
    lwz 7,0x18(1)
    lwz 8,0x1C(1)
1:  li 25,6
    cmpwi 5,7,0x6A
    bne 5,1f
    li 25,3
1:  li 24,4
    cmpwi 6,8,0x66
    bne 6,1f
    li 24,2
1:  cmpwi 8,0x6D
    bne 1f
    li 24,8
1:  li 23,0                         /* first point of the strip */
    li 22,0                         /* set when the first strip was started */
strip:
    addi 20,23,2
    cmpw 20,28
    bge done
    slwi 0,20,1
    add 8,30,0
    addi 8,8,-1
    subf 0,20,28
    mtctr 0
2:  lbzu 0,2(8)
    andi. 0,0,0x80
    bne 3f
    addi 20,20,1
    bdnz 2b
3:  subf 21,23,20                   /* r20 = end, r21 = number of points */
    cmpwi 21,3
    blt next
    clrlwi 0,23,31
    xor 0,0,26
    xori 0,0,1                      /* 1: this strip shows the other side, so its first point comes twice */
    add 5,21,0
    stw 0,0x1C(1)
    cmpwi 22,0
    bne 4f
    li 3,0x98
    li 4,0
    mfcr 0
    stw 0,0x18(1)
    bl GXBegin                      /* the first time through the library: it sends what is still waiting */
    lwz 0,0x18(1)
    mtcrf 0xFF,0
    li 22,1
    bl setup
    b 5f
4:  lis 12,0xCC01
    li 0,0x98
    stb 0,PIPE(12)
    sth 5,PIPE(12)
5:  lwz 11,0x1C(1)
    mtctr 21
    cmpwi 11,0
    beq 6f
    li 0,1
    mtctr 0
6:  mullw 3,23,25
    mullw 5,23,24
    slwi 4,23,1
    add 6,27,4
    add 3,31,3
    add 5,29,5
    add 4,30,4
    beq 7,8f                        /* walls with their own light */
    lwz 0,0x24(1)
    cmpwi 0,0
    bne 9f
    beq 5,7f
    beq 6,lit16_8
    b lit16_16
7:  beq 6,lit8_8
    b lit8_16
8:  beq 5,pre8
    b pre16
9:  lis 7,MOV@ha
    addi 7,7,MOV@l
    mullw 8,23,25
    slwi 10,23,1
    mr 14,3
    mr 15,4
    mr 16,3
    mr 17,4
    lwz 18,24(7)
    lwz 19,28(7)
    add 18,18,8
    add 19,19,10
    cmpwi 0,2
    blt 1f
    lwz 14,56+24(7)
    lwz 15,56+28(7)
    add 14,14,8
    add 15,15,10
    beq 1f
    lwz 16,112+24(7)
    lwz 17,112+28(7)
    add 16,16,8
    add 17,17,10
1:  li 10,4
    beq 5,7f
    beq 6,mov16_8
    b mov16_16
7:  beq 6,mov8_8
    b mov8_16
strip_end:
    cmpwi 11,0
    beq next
    li 11,0
    mtctr 21
    b 6b
next:
    addi 23,20,-1
    cmpw 20,28
    blt strip
done:
    cmpwi 22,0
    beq 1f
    lfd 24,0x50(1)
    lfd 25,0x58(1)
    lfd 26,0x60(1)
    lfd 27,0x68(1)
    lfd 28,0x70(1)
    lfd 29,0x78(1)
    lfd 30,0x80(1)
    lfd 31,0x88(1)
    lwz 0,0x24(1)
    cmpwi 0,0
    beq 1f
    lfd 14,0x30(1)
    lfd 15,0x38(1)
    lfd 16,0x40(1)
    lfd 17,0x48(1)
1:  lmw 14,0x98(1)
    lwz 0,0x104(1)
    addi 1,1,0x100
    mtlr 0
    blr

    .macro POINT pos,uv,pre,mov
1:  lis 12,0xCC01
    .if \pos==8
    psq_l 0,0(3),0,6
    psq_l 1,2(3),1,6
    addi 3,3,3
    .if \mov
    psq_l 2,0(18),0,6
    psq_l 3,2(18),1,6
    addi 18,18,3
    ps_muls0 0,0,W0
    fmuls 1,1,W0
    ps_madds0 0,2,W1,0
    fmadds 1,3,W1,1
    psq_l 2,0(14),0,6
    psq_l 3,2(14),1,6
    addi 14,14,3
    ps_madds0 0,2,W2,0
    fmadds 1,3,W2,1
    psq_l 2,0(16),0,6
    psq_l 3,2(16),1,6
    addi 16,16,3
    ps_madds0 0,2,W3,0
    fmadds 1,3,W3,1
    .endif
    .elseif \mov
    lwbrx 7,0,3                     /* y, x */
    lhbrx 8,3,10
    addi 3,3,6
    stw 7,8(1)
    sth 8,12(1)
    lwbrx 7,0,18
    lhbrx 8,18,10
    addi 18,18,6
    stw 7,0xE0(1)
    sth 8,0xE4(1)
    lwbrx 7,0,14
    lhbrx 8,14,10
    addi 14,14,6
    stw 7,0xE8(1)
    sth 8,0xEC(1)
    lwbrx 7,0,16
    lhbrx 8,16,10
    addi 16,16,6
    stw 7,0xF0(1)
    sth 8,0xF4(1)
    psq_l 0,8(1),0,5
    psq_l 1,12(1),1,5
    psq_l 2,0xE0(1),0,5
    psq_l 3,0xE4(1),1,5
    ps_muls0 0,0,W0
    fmuls 1,1,W0
    ps_madds0 0,2,W1,0
    fmadds 1,3,W1,1
    psq_l 2,0xE8(1),0,5
    psq_l 3,0xEC(1),1,5
    ps_madds0 0,2,W2,0
    fmadds 1,3,W2,1
    psq_l 2,0xF0(1),0,5
    psq_l 3,0xF4(1),1,5
    ps_madds0 0,2,W3,0
    fmadds 1,3,W3,1
    .else
    lwbrx 7,0,3                     /* y, x */
    li 8,4
    lhbrx 8,3,8
    addi 3,3,6
    stw 7,8(1)
    sth 8,12(1)
    psq_l 0,8(1),0,5
    psq_l 1,12(1),1,5
    .endif
    ps_madds0 2,CA,0,C3
    fmadds 3,NZ2,1,NZ3
    ps_madds1 2,CB,0,2
    ps_madd 0,NZXY,0,3
    ps_madds0 2,C2,1,2
    ps_sum0 3,0,0,0
    stfs 2,PIPE(12)
    ps_merge11 2,2,2
    stfs 2,PIPE(12)
    stfs 3,PIPE(12)
    .if \pre
    lhbrx 7,0,6
    addi 6,6,2
    rlwinm 8,7,27,0,4
    rlwimi 8,7,14,8,12
    rlwimi 8,7,1,16,20
    stw 8,16(1)
    psq_l 0,16(1),0,3
    psq_l 1,18(1),0,3
    ps_mul 0,0,B01
    ps_madd 1,1,A23,B23
    .else
    lhbrx 7,0,4
    addi 4,4,2
    rlwinm 8,7,2,25,29
    lfsx 0,9,8
    rlwinm 8,7,29,25,29
    lfsx 1,9,8
    rlwinm 8,7,24,25,29
    lfsx 2,9,8
    .if \mov
    fmuls 0,0,W0
    fmuls 1,1,W0
    fmuls 2,2,W0
    NRM 19,W1
    NRM 15,W2
    NRM 17,W3
    .endif
    fmuls 3,L0,0
    fmadds 3,L1,1,3
    fmadds 3,L2,2,3
    fsel 3,3,3,ZERO
    fsubs 0,ONE,3
    fsel 3,0,3,ONE
    ps_madds0 0,A01,3,B01
    ps_madds0 1,A23,3,B23
    .endif
    psq_st 0,16(1),0,3
    psq_st 1,18(1),0,3
    lhz 7,16(1)
    sth 7,PIPE(12)
    lhz 7,18(1)
    sth 7,PIPE(12)
    .if \uv==8
    lhbrx 7,0,5                     /* v, u */
    sth 7,20(1)
    psq_l 0,20(1),0,4
    .else
    lwbrx 7,0,5
    stw 7,20(1)
    psq_l 0,20(1),0,7
    .endif
    ps_madd 0,0,SC,OF
    ps_merge11 1,0,0
    stfs 1,PIPE(12)
    stfs 0,PIPE(12)
    .if \pre
    li 8,4
    lwbrx 7,5,8
    stw 7,0x28(1)
    psq_l 0,0x28(1),0,7
    ps_merge11 1,0,0
    stfs 1,PIPE(12)
    stfs 0,PIPE(12)
    .endif
    add 5,5,24
    bdnz 1b
    b strip_end
    .endm
    .macro NRM r,w
    lhbrx 7,0,\r
    addi \r,\r,2
    rlwinm 8,7,2,25,29
    lfsx 3,9,8
    rlwinm 8,7,29,25,29
    fmadds 0,3,\w,0
    lfsx 3,9,8
    rlwinm 8,7,24,25,29
    fmadds 1,3,\w,1
    lfsx 3,9,8
    fmadds 2,3,\w,2
    .endm
lit8_8:   POINT 8,8,0,0
lit8_16:  POINT 8,16,0,0
lit16_8:  POINT 16,8,0,0
lit16_16: POINT 16,16,0,0
pre8:     POINT 8,16,1,0
pre16:    POINT 16,16,1,0
mov8_8:   POINT 8,8,0,1
mov8_16:  POINT 8,16,0,1
mov16_8:  POINT 16,8,0,1
mov16_16: POINT 16,16,0,1

setup:                              /* numbers that stay the same for the whole list; sets cr7: walls with their own light */
    stfd 24,0x50(1)
    stfd 25,0x58(1)
    stfd 26,0x60(1)
    stfd 27,0x68(1)
    stfd 28,0x70(1)
    stfd 29,0x78(1)
    stfd 30,0x80(1)
    stfd 31,0x88(1)
    lis 10,Q@ha
    addi 10,10,Q@l
    addi 9,10,Q_T-Q
    lwz 7,0(10)
    mfspr 8,919
    cmpw 8,7
    beq 1f
    mtspr 919,7                     /* GQR7: 2 x u16 / 32768 */
    lwz 7,4(10)
    mtspr 918,7                     /* GQR6: s8 / 128 */
    lwz 7,8(10)
    mtspr 917,7                     /* GQR5: s16 / 128 */
    lwz 7,12(10)
    mtspr 916,7                     /* GQR4: u8 / 32768 */
    lwz 7,16(10)
    mtspr 915,7                     /* GQR3: u8 */
1:  lwz 0,0x24(1)
    cmpwi 0,0
    beq 1f
    stfd 14,0x30(1)
    stfd 15,0x38(1)
    stfd 16,0x40(1)
    stfd 17,0x48(1)
    lis 8,MOV@ha
    addi 8,8,MOV@l
    lfs W0,180(8)
    lfs W1,20(8)
    lfs W2,28(10)
    lfs W3,28(10)
    cmpwi 0,2
    blt 1f
    lfs W2,56+20(8)
    beq 1f
    lfs W3,112+20(8)
1:  lis 8,0x802C7378@ha
    addi 8,8,0x802C7378@l           /* light; +0x30 ground light; +0x40 matrix; +0x80 direction */
    lis 7,0x8034
    lbz 0,0x5040(7)
    cmpwi 7,0,0
    crnot 30,30
    lfs 0,0x40(8)
    lfs 1,0x50(8)
    ps_merge00 CB,0,1               /* x */
    lfs 0,0x44(8)
    lfs 1,0x54(8)
    ps_merge00 CA,0,1               /* y */
    lfs 0,0x48(8)
    lfs 1,0x58(8)
    ps_merge00 C2,0,1
    lfs 0,0x4C(8)
    lfs 1,0x5C(8)
    ps_merge00 C3,0,1
    psq_l NZXY,0x60(8),0,0
    ps_neg NZXY,NZXY
    bne 5,1f
    fmr 0,CA                        /* bytes come as x, y; the others as y, x */
    ps_mr 0,CA
    ps_mr CA,CB
    ps_mr CB,0
    b 2f
1:  ps_merge10 NZXY,NZXY,NZXY
2:  lfs 2,20(10)                    /* -0.5 */
    lfs 0,0x68(8)
    fmuls NZ2,0,2
    lfs 0,0x506C(7)
    lfs 1,24(10)
    fmuls 0,0,1
    lfs 1,0x6C(8)
    fadds 0,1,0
    fmuls NZ3,0,2
    lis 7,0x80128380@ha
    addi 7,7,0x80128380@l
    psq_l SC,0(7),0,0
    psq_l OF,16(7),0,0
    ps_merge10 SC,SC,SC
    ps_merge10 OF,OF,OF
    lfs ZERO,28(10)
    lfs ONE,32(10)
    psq_l A01,0(8),0,0
    psq_l A23,8(8),0,0
    psq_l B01,0x30(8),0,0
    psq_l B23,0x38(8),0,0
    beq 7,1f
    lfs L0,0x80(8)
    lfs L1,0x84(8)
    lfs L2,0x88(8)
    blr
1:  ps_merge01 A23,B23,ZERO         /* blue times B2; nothing times 0 */
    ps_merge01 B23,ZERO,B23         /* 0; alpha */
    blr
    .align 2
Q:  .long 0x0F050000,0x07060000,0x07070000,0x0F040000,0x00040004
    .float -0.5,-1.1920742e-07,0.0,1.0
Q_T:.float -1,-.93333333,-.86666667,-.8,-.73333333,-.66666667,-.6,-.53333333,-.46666667,-.4,-.33333333,-.26666667,-.2,-.13333333,-.06666667,0
    .float .06666667,.13333333,.2,.26666667,.33333333,.4,.46666667,.53333333,.6,.66666667,.73333333,.8,.86666667,.93333333,1,1.0666667

    .globl t_fast2
t_fast2:                            /* sDrawGeom, before the loop over the points of a list */
    lis 5,0x8034
    lbz 3,0x5041(5)                 /* mirror-like surface */
    lbz 0,0x2b0(1)
    or 3,3,0
    lwz 0,0x5044(5)                 /* lamps */
    or 3,3,0
    cmpwi 3,0
    bne old
    lis 4,0x8000
    lwz 0,0x2FA4(4)
    cmpwi 1,0,0                     /* cr1: not a moving model */
    cmpwi 17,0x69
    beq 1f
    cmpwi 17,0x6A
    bne old
1:  lbz 0,0x5040(5)
    lwz 3,0x5038(5)                 /* number of texture places that are sent */
    cmpwi 0,0
    beq 2f
    bne 1,old
    cmpwi 18,0
    beq old
    cmpwi 3,1
    bne old
    cmpwi 19,0x6D
    bne old
    b 3f
2:  cmpwi 3,1
    beq old
    beq 1,3f
    mr 3,28
    mr 4,17
    bl moving
    cmpwi 3,0
    beq old
3:  mr 3,27
    lwz 4,0x2c4(1)
    mr 5,26
    mr 6,25
    mr 7,17
    mr 8,19
    mr 9,14
    mr 10,18
    bl fast2
    b back_list
old:
    .ifdef DBG
    lis 4,0x8000CE80@ha
    addi 4,4,0x8000CE80@l
    lis 5,0x8034
    .macro CNT o
    lwz 3,\o(4)
    add 3,3,25
    stw 3,\o(4)
    .endm
    CNT 0
    lbz 0,0x5041(5)
    cmpwi 0,0
    beq 1f
    CNT 4
1:  lbz 0,0x2b0(1)
    cmpwi 0,0
    beq 1f
    CNT 8
1:  lwz 0,0x5044(5)
    cmpwi 0,0
    beq 1f
    CNT 12
1:  cmpwi 17,0x69
    beq 1f
    cmpwi 17,0x6A
    beq 1f
    CNT 16
1:  lbz 0,0x5040(5)
    cmpwi 0,0
    beq 1f
    CNT 20
    cmpwi 18,0
    bne 1f
    CNT 24
1:
    .endif
    b t_fast_old
