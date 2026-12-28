/* Gauntlet Dark Legacy (GUNE5D, Rev. 1), v17: three small routines that the game calls thousands of times in every picture.
   Same results to the last bit, two numbers at a time ("paired singles"). */
    .text
    .globl t_mat44
t_mat44:                            /* d = a * b, both 4 x 4 (r3, r4, r5) */
    psq_l 0,0(4),0,0
    psq_l 1,8(4),0,0
    psq_l 2,16(4),0,0
    psq_l 3,24(4),0,0
    psq_l 4,32(4),0,0
    psq_l 5,40(4),0,0
    psq_l 6,48(4),0,0
    psq_l 7,56(4),0,0
    .macro ROW o
    psq_l 8,\o(5),0,0
    psq_l 9,\o+8(5),0,0
    ps_muls0 10,0,8
    ps_muls0 11,1,8
    ps_madds1 10,2,8,10
    ps_madds1 11,3,8,11
    ps_madds0 10,4,9,10
    ps_madds0 11,5,9,11
    ps_madds1 10,6,9,10
    ps_madds1 11,7,9,11
    psq_st 10,\o(3),0,0
    psq_st 11,\o+8(3),0,0
    .endm
    ROW 0
    ROW 16
    ROW 32
    ROW 48
    blr
    .globl t_trans
t_trans:                            /* d = m * (v, 1) (r3, r4, r5) */
    psq_l 0,0(5),0,0
    lfs 1,8(5)
    psq_l 2,16(4),0,0
    psq_l 3,24(4),0,0
    ps_muls1 4,2,0
    ps_muls1 5,3,0
    psq_l 2,0(4),0,0
    psq_l 3,8(4),0,0
    ps_madds0 4,2,0,4
    ps_madds0 5,3,0,5
    psq_l 2,32(4),0,0
    psq_l 3,40(4),0,0
    ps_madds0 4,2,1,4
    ps_madds0 5,3,1,5
    psq_l 2,48(4),0,0
    psq_l 3,56(4),0,0
    ps_add 4,2,4
    ps_add 5,3,5
    psq_st 4,0(3),0,0
    psq_st 5,8(3),0,0
    blr
    .globl t_noflush
t_noflush:                          /* four dummy points after every change of settings: only the real graphics chip needs them */
    lwz 3,-0x7A48(13)
    li 0,1
    sth 0,2(3)
    blr
