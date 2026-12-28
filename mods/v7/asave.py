# auto-save: builds the code lines for a separate, switched-off code
import sys;sys.path.insert(0,'@ROOT@/dol')
from gdis import S,rd,md
from keystone import *
ks=Ks(KS_ARCH_PPC,KS_MODE_PPC32|KS_MODE_BIG_ENDIAN)
CAVE=0x80002600;END=0x80002800;HOOK=0x80054908
A={k:S[k][0] for k in('AudioMusicVolUpdate','fn_80055F68','vmu_directory_exists','PlayerWriteSaveFile','add_vmu_file')}
R13=0x8034BB00
def sd(a):
    o=a-R13;assert -0x8000<=o<0x8000;return o
G={'demo':0x803449A0,'world':0x803448D0,'busy':0x80344568,'scr':0x803447BC,'trg':0x803443B4,'pau':0x80344770,'opt':0x80344A98,'x7b8':0x803447B8}
WAIT=120
def build():
    prog=[]   # (label or None, text) ; branches written as 'b? @label' or 'bl/ b #address'
    def L(l):prog.append((l,None))
    def I(t):prog.append((None,t))
    I('stwu 1,-0x20(1)');I('mflr 0');I('stw 0,0x24(1)');I('stmw 28,0x10(1)')
    I('lis 31,0x8000')
    I(f'lwz 3,{sd(G["demo"])}(13)');I('cmpwi 3,0');I('bne @out')
    I(f'lwz 3,{sd(G["world"])}(13)');I('cmpwi 3,0xC');I('beq @out');I('bgt @tower')
    I('li 0,1');I('stw 0,0x2F04(31)');I('li 0,0');I('stw 0,0x2F08(31)');I('b @out')
    L('tower')
    I('lwz 0,0x2F04(31)');I('cmpwi 0,0');I('beq @out')
    I(f'lwz 0,{sd(G["busy"])}(13)')
    for k in('scr','trg','pau','opt','x7b8'):I(f'lwz 3,{sd(G[k])}(13)');I('or 0,0,3')
    I('cmpwi 0,0');I('li 3,0');I('bne @store')
    I('lwz 3,0x2F08(31)');I('addi 3,3,1')
    L('store')
    I('stw 3,0x2F08(31)');I(f'cmpwi 3,{WAIT}');I('blt @out')
    I('li 3,0');I('li 4,0');I(('bl',A['fn_80055F68']));I('cmpwi 3,0');I('beq @out')
    I('li 0,0');I('stw 0,0x2F04(31)');I('stw 0,0x2F08(31)')
    I(('bl',A['vmu_directory_exists']));I('cmpwi 3,1');I('blt @out')
    I('li 28,0');I('li 30,0');I('lis 29,0x8027');I('ori 29,29,0x5AE0')
    L('loop')
    I('lwz 0,0xE8(29)');I('cmpwi 0,1');I('bne @next')
    I('lwz 4,0x3358(29)');I('cmplwi 4,7');I('bgt @next')
    I('stw 4,0x3354(29)');I('mr 3,30');I(('bl',A['PlayerWriteSaveFile']));I('cmpwi 3,0');I('beq @next')
    # put this player's line (level, class, name) in the save list held in memory
    I('lwz 3,0x334C(29)');I('lwz 4,0x3350(29)');I('add 3,3,4');I('mulli 3,3,132');I('lwz 5,0x3354(29)');I('slwi 5,5,4');I('add 3,3,5')
    I('lis 4,0x8027');I('ori 4,4,0x4578');I('add 3,3,4')
    I('lhz 0,0xA8E(29)');I('stw 0,0(3)');I('lwz 0,0xC(29)');I('stw 0,4(3)');I('lwz 0,0xA80(29)');I('stw 0,8(3)');I('lwz 0,0xA84(29)');I('stw 0,12(3)')
    I('mr 28,29')
    L('next')
    I('addi 30,30,1');I('addi 29,29,0x335C');I('cmpwi 30,4');I('blt @loop')
    # write that list to the card once, after the last player
    I('cmpwi 28,0');I('beq @out')
    I('lwz 3,0x334C(28)');I('lwz 4,0x3350(28)');I('lwz 5,0x3354(28)');I('addi 6,28,0xA80');I('lhz 7,0xA8E(28)');I('lwz 8,0xC(28)');I(('bl',A['add_vmu_file']))
    L('out')
    I('lmw 28,0x10(1)');I('lwz 0,0x24(1)');I('mtlr 0');I('addi 1,1,0x20');I(('b',A['AudioMusicVolUpdate']))
    lab={};a=CAVE
    for l,t in prog:
        if t is None:lab[l]=a
        else:a+=4
    assert a<=END,hex(a)
    out=[];a=CAVE
    bo={'beq':(12,2),'bne':(4,2),'blt':(12,0),'bge':(4,0),'bgt':(12,1),'ble':(4,1)}
    for l,t in prog:
        if t is None:continue
        if isinstance(t,tuple):w=0x48000000|((t[1]-a)&0x03FFFFFC)|(1 if t[0]=='bl' else 0)
        elif '@' in t:
            op,to=t.split(' @');to=lab[to]
            if op=='b':w=0x48000000|((to-a)&0x03FFFFFC)
            else:w=0x40000000|(bo[op][0]<<21)|(bo[op][1]<<16)|((to-a)&0xFFFC)
        else:
            e,_=ks.asm(t);assert e and len(e)==4,t;w=int.from_bytes(bytes(e),'big')
        out.append((a,w));a+=4
    assert rd(HOOK,4)==(0x48000001|((A['AudioMusicVolUpdate']-HOOK)&0x03FFFFFC)).to_bytes(4,'big'),rd(HOOK,4).hex()
    out.append((HOOK,0x48000001|((CAVE-HOOK)&0x03FFFFFC)))
    return out
if __name__=='__main__':
    o=build();print(len(o),'words, ends',hex(o[-2][0]))
    b=b''.join(w.to_bytes(4,'big') for a,w in o[:-1])
    for i in md.disasm(b,CAVE):print(f'{i.address:08X} {i.mnemonic} {i.op_str}')
