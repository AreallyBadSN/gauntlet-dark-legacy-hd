    .text
    .globl t_vis
t_vis:                          /* DoTransporter asks whether the other pad can be seen; r29 is the hero */
    mr 4,29
    b f_vis
