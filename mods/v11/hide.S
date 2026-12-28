/* no item titles and no pick-up counter while a lever, bullseye or arrival scene is on the screen */
.text
.globl s_hide,s_hidec
s_hide:  lis 12,gTriggerCameraState@ha; lwz 0,gTriggerCameraState@l(12); lis 12,lbl_803447B8@ha; lwz 12,lbl_803447B8@l(12); or. 0,0,12; bnelr; b mini_inventory_draw_label
s_hidec: lis 12,gTriggerCameraState@ha; lwz 0,gTriggerCameraState@l(12); lis 12,lbl_803447B8@ha; lwz 12,lbl_803447B8@l(12); or. 0,0,12; bnelr; b show_crystals
