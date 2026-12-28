/* A hero's model is loaded over another one while the game runs (new clothes in the tower, another hero for the same player). The game keeps a
   list of the 47 colour tables that are in the graphics chip, and the entries of the old model stay in it. As soon as such a place is needed
   again, the game marks the old texture as "gone" - but by then there is something else at that address, if the new model has fewer textures.
   The number of points of the yellow knight's model at level 20 was overwritten like that, and the game crashed.
   Now the old model gives its places back first, with the game's own routine (it does nothing for a place that was never filled). */
    .text
    .globl t_reuse
t_reuse:                        /* in MBOX_LoadModelFixed, r28: model number, r29: its entry */
    mr 3,28
    bl fn_800C70C8
    lis 3,-0x7FD6
    li 0,2
    stw 0,0xC(29)
    b back_reuse
