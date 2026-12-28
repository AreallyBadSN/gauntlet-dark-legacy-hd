import sys;sys.path.insert(0,'@ROOT@/dol')
from gdis import *
from unicorn import *; from unicorn.ppc_const import *
R2=0x8034D720;R13=0x8034BB00
def br(a,t): return 0x48000000|((t-a)&0x3fffffc)
def dbl(v): return struct.unpack(">II",struct.pack(">d",v))
HALFK=struct.unpack('>d',rd(0x80348048,8))[0]/2
W={}   # corrections to the 60 FPS code
def put(a,ws):
    for i,w in enumerate(ws): W[a+4*i]=w&0xffffffff
def putd(a,v):
    h,l=dbl(v);W[a]=h;W[a+4]=l
# 1. player knockback: same total distance as at 30 (0.667 -> 0.8335)
putd(0x80347C18,0.8335)
# 2. moving textures advance 30 times a second (gate on the frame counter in MBEndFrame)
T1=0x80002880
put(T1,[0x808D936C,0x70840001,0x41820008,0,0x80A30050,0x2C050000,0x41810008,0,0x808D8A80,0x5484F87E,0])
W[T1+12]=br(T1+12,0x800189C4);W[T1+28]=br(T1+28,0x80018814);W[T1+40]=br(T1+40,0x80018804)
W[0x800187F4]=br(0x800187F4,T1)
T2=0x800028C0
put(T2,[0x806D936C,0x70630001,0x41820008,0,0x809C0050,0x2C040000,0x41810008,0,0x806D8A80,0x5463F87E,0])
W[T2+12]=br(T2+12,0x80018490);W[T2+28]=br(T2+28,0x80018444);W[T2+40]=br(T2+40,0x80018434)
W[0x80018424]=br(0x80018424,T2)
# 3. particles: carry the leftover fraction instead of rounding it
W[0x800D10D4]=0x60000000;W[0x800D10DC]=0x60000000
W[0x800D1170]=0xC07E0018      # lfs f3,0x18(r30)
W[0x800D1174]=0xEC40182A      # fadds f2,f0,f3
W[0x800D117C]=0xFC00101E      # fctiwz f0,f2
W[0x800D1190]=0x60000000
# 4. flying debris: gravity per frame halved
W[0x800627C4]=0xFC20E828      # fsub f1,f0,f29 (0.5)
W[0x8006280C]=0xFC217828      # fsub f1,f1,f15 (1.0)
W[0x80062854]=0xFC217828
# 5. boss / big monster hit flash and fade
W[0x80038CBC]=0x38000004;W[0x80038CDC]=0x38000004;W[0x8003ED70]=0x3803FFF8
# 6. light flashes
putd(0x80347198,0.6**.5);putd(0x803471A0,0.025);putd(0x803471A8,-0.125)
# 7. player glow
putd(0x803478E8,0.9**.5)
# 8. gold pile / stats count-up in the shop: 1.5 ticks per frame like the original
C1=0x80002900
W[C1]=0x80CD936C;W[C1+4]=0x54C607FE;W[C1+8]=br(C1+8,0x80099D14);W[0x80099D10]=br(0x80099D10,C1)   # show_piles r6
C2=0x80002910
W[C2]=0x808D936C;W[C2+4]=0x548407FE;W[C2+8]=br(C2+8,0x80099E98);W[0x80099E94]=br(0x80099E94,C2)   # show_gold r4
# 9. pulsing button icon in the character menu: same rhythm, twice as smooth
W[0x80090E28]=0x5400067E;W[0x80090E34]=0x2C000040;W[0x80090E3C]=0x540006BE;W[0x80090E40]=0x20000040
putd(0x80348048,HALFK)
EXTRA=W
FIX={"shop":{0x8009C2FC:0x4182001C},"block":{0x80078830:0x41810010}}
if __name__=="__main__":
    for a in sorted(W):
        o=rd(a,4);old=''
        if a>=0x80003100 and a<0x80110000:
            old=' '.join(f"{i.mnemonic} {i.op_str}" for i in md.disasm(o,a))
        new=' '.join(f"{i.mnemonic} {i.op_str}" for i in md.disasm(struct.pack(">I",W[a]),a)) if a<0x80110000 else ''
        print(hex(a),(o.hex() if o else '--------'),f"{W[a]:08x}",old,"=>",new)
    for k,d in FIX.items():
        for a,w in d.items():
            print(k,hex(a),[f"{i.mnemonic} {i.op_str}" for i in md.disasm(rd(a,4),a)],"=>",[f"{i.mnemonic} {i.op_str}" for i in md.disasm(struct.pack('>I',w),a)])
    # are f15/f23/f29 ever rewritten in the item function?
    a0,n=S['fn_800606FC']
    for a in range(a0,a0+n,4):
        w=struct.unpack(">I",rd(a,4))[0];op=w>>26;D=(w>>21)&31
        if D in(15,23,29) and (op in(48,49,50,51) or (op in(59,63) and ((w>>1)&0x3ff) not in(0,32))): print("writes f%d at %x"%(D,a))
