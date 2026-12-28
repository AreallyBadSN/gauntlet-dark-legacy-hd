.text
.globl s_turbo,orig_add,s_pick,s_paid,s_sell,s_cnt,full
orig_add: lwz 7,0(3); b add_4
s_pick: mflr 0; stwu 1,-16(1); stw 0,20(1); bl t_add; lwz 0,20(1); addi 1,1,16; mtlr 0; cmpwi 3,0; bnelr; b pick_none
s_paid: lis 3,full@ha; lwz 0,full@l(3); lis 4,0x4655; ori 4,4,0x4C4C; cmpw 0,4; bne 1f; li 0,0; stw 0,full@l(3); li 17,0
1: cmpwi 17,0; blr
s_sell: mflr 0; stwu 1,-32(1); stw 0,36(1); stw 3,8(1); mr 4,3; mr 3,31; bl t_sell; mr 5,3; lwz 3,8(1); lwz 0,36(1); addi 1,1,32; mtlr 0; cmpwi 5,0; slwi 0,3,4; beqlr; li 21,1; b sell_done
s_cnt: mflr 0; stwu 1,-16(1); stw 0,20(1); lwz 3,0x58(1); mr 4,26; lwz 5,0x28(1); mr 6,30; mr 7,25; lwz 8,0(18); bl t_cnt; lwz 0,20(1); addi 1,1,16; mtlr 0; lwz 0,0x54(1); blr
/* one turbo filler is used up at a time; the rest of the stack is switched off again */
s_turbo: lfs 8,8(4); lfs 9,0(4); fcmpu 0,8,3; ble 1f; fsubs 9,9,8; fadds 10,9,9; fcmpu 0,10,8; ble 1f; stfs 9,0(4); li 0,3; stb 0,0(5); blr
1: stfs 3,0(4); blr
full: .long 0
