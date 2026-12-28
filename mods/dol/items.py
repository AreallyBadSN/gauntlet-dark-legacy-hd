import sys;sys.path.insert(0,'@ROOT@/dol')
from gdis import *
from unicorn import *; from unicorn.ppc_const import *
def br(a,t): return 0x48000000|((t-a)&0x3fffffc)
def bc(a,t): return 0x41820000|((t-a)&0xfffc)
A=0x80002800;B=0x80002820
W={}
def put(a,ws):
    for i,w in enumerate(ws): W[a+4*i]=w
# reuse check: a used-up slot (timeleft==0) is treated as free
put(A,[0xC0670130,0xC802A030,0xFC030000])
W[A+12]=0x40820008             # bne +8 (still live)
W[A+16]=br(A+16,0x8007F644); W[A+20]=br(A+20,0x8007F5D4)
W[0x8007F5D0]=br(0x8007F5D0,A)
# after loading a character: every item starts off
put(B,[0x3C000303,0x60000303,0x901D01E0,0x901D01E4,0xB01D01E8,0x981D01EA,0x7C7DD214]);W[B+28]=br(B+28,0x8007A9F0)
W[0x8007A9EC]=br(0x8007A9EC,B)
M={0x8007E984:0x2C000258,0x8007EB64:0x2C040078,0x8007EB6C:0x38600014,0x8007EC08:0x38000258}
for a in sorted(W): 
    for i in md.disasm(struct.pack(">I",W[a]),a): print(hex(a),i.mnemonic,i.op_str)
print("mikey");[ (dis(a,4),[print("  ->",i.mnemonic,i.op_str) for i in md.disasm(struct.pack(">I",w),a)]) for a,w in M.items()]
PL=0x80275AE0
def mk(p):
    u=Uc(UC_ARCH_PPC,UC_MODE_PPC32|UC_MODE_BIG_ENDIAN);u.mem_map(0x80000000,0x1000000)
    for o,x,s in zip(off,adr,sz):
        if s:u.mem_write(x,b[o:o+s])
    if p:
        for a,w in list(W.items())+list(M.items()):u.mem_write(a,struct.pack(">I",w))
    u.mem_write(0x80282930,struct.pack(">I",0x80700000));u.mem_write(0x80700058,struct.pack(">f",1.0))
    return u
def call(u,fn,regs,f1=0.,f2=0.):
    base={UC_PPC_REG_1:0x80900000,UC_PPC_REG_2:0x8034D720,UC_PPC_REG_13:0x8034BB00,UC_PPC_REG_LR:0x80A00000};base.update(regs)
    for r,v in base.items():u.reg_write(r,v)
    u.reg_write(UC_PPC_REG_FPR1,struct.unpack(">Q",struct.pack(">d",f1))[0]);u.reg_write(UC_PPC_REG_FPR2,struct.unpack(">Q",struct.pack(">d",f2))[0])
    u.reg_write(UC_PPC_REG_MSR,u.reg_read(UC_PPC_REG_MSR)|0x2000);u.emu_start(S[fn][0],0x80A00000,count=400000)
def slots(u): return [(round(struct.unpack(">f",u.mem_read(PL+0x130+16*i,4))[0],1),struct.unpack(">i",u.mem_read(PL+0x134+16*i,4))[0],round(struct.unpack(">f",u.mem_read(PL+0x138+16*i,4))[0],1),hex(struct.unpack(">I",u.mem_read(PL+0x13c+16*i,4))[0]),u.mem_read(PL+0x1e0+i,1)[0]) for i in range(11)]
def st(u,i,t,ty,add,fl,s): u.mem_write(PL+0x130+16*i,struct.pack(">fifI",t,ty,add,fl));u.mem_write(PL+0x1e0+i,bytes([s]))
add=lambda u,dur,ty,fl,strg:call(u,'PlayerAddPowerup',{UC_PPC_REG_3:PL,UC_PPC_REG_4:ty,UC_PPC_REG_5:fl},dur,strg)
for p in(0,1):
    print("=== patched" if p else "=== original")
    u=mk(p);add(u,0,9,1,30);print("new item",slots(u)[0])
    u=mk(p);st(u,0,12.0,9,0,1,2);add(u,0,9,1,30);print("top-up while running",slots(u)[0])
    u=mk(p);st(u,0,0.0,9,0,1,3);add(u,0,9,1,30);print("pickup after used up (30s item)",slots(u)[0])
    u=mk(p);st(u,0,-1.0,5,1.0,0x100000,2);call(u,'player_get_powerup_state',{UC_PPC_REG_3:PL,UC_PPC_REG_4:5,UC_PPC_REG_5:0x100000},1.0);print("last super shot fired",slots(u)[0]);add(u,3.0,5,0x100000,-1.0);print("  then pick up 3 more",slots(u)[0])
    u=mk(p);[st(u,i,10.0+i,9,0,1<<i,1) for i in range(10)];st(u,3,0,9,0,8,3);add(u,0,6,0x8,30);print("reuse empty middle slot ok",slots(u)[3],"count live",sum(1 for s in slots(u) if s[0]))
    # load a character whose saved items sit in slots left switched on by the previous one
    u=mk(p)
    for i in range(11): u.mem_write(PL+0x1e0+i,b'\x02')
    u.mem_write(PL+0xA90+24*1,struct.pack(">if",5000,700.0));u.mem_write(PL+0x1EC,struct.pack(">i",0))
    for i in range(3): u.mem_write(PL+0xDD0+0xF0+0x34+16*i,struct.pack(">fifI",25.0,9,0.0,1<<i))
    for f in("PlayerUpdateAtts","check_player_atts"):
        u.mem_write(S[f][0],bytes.fromhex("4E800020"))
    def mc(uc,ad,s,d):
        r=[uc.reg_read(x) for x in(UC_PPC_REG_3,UC_PPC_REG_4,UC_PPC_REG_5)];uc.mem_write(r[0],bytes(uc.mem_read(r[1],r[2])))
    u.mem_write(0x8000516c,bytes.fromhex("4E800020"));u.hook_add(UC_HOOK_CODE,mc,begin=0x8000516c,end=0x8000516c)
    call(u,'player_get_from_save',{UC_PPC_REG_3:PL,UC_PPC_REG_4:1});print("loaded character",slots(u)[:4],"lvl",struct.unpack(">i",u.mem_read(PL+0x3324,4))[0],"npow",u.mem_read(PL+0x1ec,4).hex())
open("@ROOT@/dol/itemfix.txt","w").write("".join(f"04{a&0xffffff:06X} {w:08X}\n" for a,w in sorted(W.items())))
open("@ROOT@/dol/mikey.txt","w").write("".join(f"04{a&0xffffff:06X} {w:08X}\n" for a,w in sorted(M.items())))
