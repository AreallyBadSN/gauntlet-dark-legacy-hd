    .text
    .macro ENTRY_WAIT name, target
    .globl \name
\name:
    stwu 1,-32(1)
    mflr 0
    stw 0,36(1)
    stw 3,8(1)
    stw 4,12(1)
    stw 5,16(1)
    bl bg_wait
    lwz 5,16(1)
    lwz 4,12(1)
    lwz 3,8(1)
    lwz 0,36(1)
    mtlr 0
    addi 1,1,32
    .endm
    ENTRY_WAIT s_saveMount
    mflr 0
    b saveMount_4
    ENTRY_WAIT s_beginCache
    mflr 0
    b beginSaveCacheTransaction_4
    ENTRY_WAIT s_freeMem
    lis 4,0x802C
    b FreeUnlockedMem_4
    .globl s_list
s_list:                         /* get_vmu_directory */
    stwu 1,-32(1)
    mflr 0
    stw 0,36(1)
    stw 3,8(1)
    stw 4,12(1)
    bl bg_list
    lwz 4,12(1)
    lwz 3,8(1)
    lwz 0,36(1)
    mtlr 0
    addi 1,1,32
    mflr 0
    b get_vmu_directory_4
    .globl s_load
s_load:                         /* saveLoad */
    stwu 1,-32(1)
    mflr 0
    stw 0,36(1)
    stw 3,8(1)
    stw 4,12(1)
    stw 5,16(1)
    stw 6,20(1)
    bl bg_load
    cmpwi 3,0
    lwz 0,36(1)
    mtlr 0
    lwz 6,20(1)
    lwz 5,16(1)
    bne 1f
    lwz 4,12(1)
    lwz 3,8(1)
    addi 1,1,32
    mflr 0
    b saveLoad_4
1:  addi 1,1,32
    blr
    .globl s_main
s_main:                         /* instead of PlayerControls in the main loop */
    stwu 1,-16(1)
    mflr 0
    stw 0,20(1)
    bl bg_step
    lwz 0,20(1)
    mtlr 0
    addi 1,1,16
    b PlayerControls
    .globl s_play
s_play:                         /* instead of AudioMusicVolUpdate while playing */
    stwu 1,-16(1)
    mflr 0
    stw 0,20(1)
    bl bg_play
    lwz 0,20(1)
    mtlr 0
    addi 1,1,16
    b AudioMusicVolUpdate
    .section .text2,"ax"
    .globl s_menu
s_menu:                         /* instead of PlayerWriteSaveFile in the Save menu */
    stwu 1,-16(1)
    mflr 0
    stw 0,20(1)
    bl bg_menu
    lwz 0,20(1)
    mtlr 0
    addi 1,1,16
    cmpwi 3,0
    bgelr
    b menu_step_end             /* still writing: stay on this step, the other player keeps going */
    .globl s_both
s_both:                         /* Manage Character: give every player the menu */
    lis 3,0x8027
    ori 3,3,0x5AE0
    li 0,4
    mtctr 0
1:  lwz 0,0xE8(3)
    cmpwi 0,3
    bne 2f
    li 0,2
    stw 0,0xE8(3)
    li 0,1
    stw 0,0x3338(3)
    stw 0,0x333C(3)
2:  addi 3,3,0x335C
    bdnz 1b
    b options_end
