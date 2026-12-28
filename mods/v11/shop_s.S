.text
.globl s_title,s_name,s_alpha,s_price
s_title: mflr 0; stwu 1,-16(1); stw 0,20(1); bl DrawTextKeepScale; mr 3,30; bl t_legend; lwz 0,20(1); addi 1,1,16; mtlr 0; blr
s_name: cmpwi 20,0; addi 7,26,0x20; bnelr; lis 7,exitb@ha; addi 7,7,exitb@l; blr
s_alpha: sth 0,0x3e(1); stb 0,0x3d(1); b text_on
s_price: lwz 4,0x48(1); mr 5,26; b t_price
