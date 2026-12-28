    .text
    .globl t_open
t_open:                         /* xReadFileSection: the file could not be opened. r1+0x118 path, r29 texts, r30 length, r31 target */
    addi 3,1,0x118
    mr 4,30
    mr 5,31
    addi 6,29,0x24c
    bl f_read
    b back_read
