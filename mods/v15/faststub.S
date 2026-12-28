    .text
    .globl t_fast
t_fast:                         /* sDrawGeom, before the loop over the points of a strip */
    lis 5,0x8034
    lbz 3,0x5041(5)
    lbz 0,0x2b0(1)
    or. 3,3,0
    bne 1f
    lbz 0,0x5040(5)
    cmpwi 0,0
    beq 2f
    cmpwi 18,0                  /* light of a wall without its colours: the old way */
    beq 1f
    lis 4,0x8011
    stw 18,-0x2C30(4)           /* COLOURS */
2:
    mr 3,27
    lwz 4,0x2c4(1)
    mr 5,26
    mr 6,25
    mr 7,17
    mr 8,19
    mr 9,14
    mr 10,28
    bl fast
    b back_done
1:  b back_old
