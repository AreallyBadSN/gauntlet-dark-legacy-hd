import re,struct,os,sys
sys.path.insert(0,'@ROOT@/dol');sys.path.insert(0,'@ROOT@/v7')
from gdis import S,rd
import asave
src='@WORK@/out/dolphin_v6/GUNE5D.ini'
raw=open(src,'rb').read();nl=b'\r\n' if b'\r\n' in raw else b'\n';t=raw.decode().replace('\r\n','\n')
br=lambda f,to:0x48000000|((to-f)&0x03FFFFFC)
L=[]
def put(a,w,old=None):
    if old is not None:assert rd(a,4)==old.to_bytes(4,'big'),(hex(a),rd(a,4).hex(),hex(old))
    L.append(f'04{a&0xffffff:06X} {w:08X}')
# 1. hit rumble: same length in seconds (the timer counts frames)
for a,o,n in((0x80078B2C,0x1E,0x3C),(0x80078B48,0x14,0x28),(0x80078B64,0xF,0x1E),(0x80078B78,0xA,0x14)):put(a,0x38A00000|n,0x38A00000|o)
# 2. music fades: half the step per frame
put(0x800A1044,0x3884FFFE,0x3884FFFD);put(0x800A10A8,0x2C000004,0x2C000008);put(0x800A10B0,0x38830004,0x38830008)
put(0x800A10B4,0x2C00FFFC,0x2C00FFF8);put(0x800A10BC,0x3883FFFC,0x3883FFF8)
# 3. enemies blocked by each other or by objects: count every other frame while they wait
c=0x80002BA0
C=[0x2C000000,          # cmpwi r0,0
   0x41810008,          # bgt +8
   br(c+8,0x8004D04C),  # b  back
   0x80AD936C,          # lwz r5,-0x6C94(r13)   frame counter
   0x70A50001,          # andi. r5,r5,1
   0x4D820020,          # beqlr
   0xA8A30364,          # lha r5,0x364(r3)
   0x2C050000,          # cmpwi r5,0
   0x4C810020,          # blelr
   0x38A5FFFF,          # addi r5,r5,-1
   0xB0A30364,          # sth r5,0x364(r3)
   0x4E800020]          # blr
for i,w in enumerate(C):put(c+4*i,w)
assert c+4*len(C)<=0x80002BE0
assert rd(0x8004D048,4)==bytes.fromhex('4D810020')
put(0x8004D044,br(0x8004D044,c),0x2C000000)
have=set(re.findall(r'^(04[0-9A-F]{6}) ',t,re.M));assert not [l for l in L if l[:8] in have]
h='$Smooth 60 FPS v3 (Rev. 1)\n';i=t.index(h);j=t.index('\n$',i+5)
t=t[:j].rstrip('\n')+'\n'+'\n'.join(L)+t[j:]
# 4. separate code: after dying, ignore buttons on the "A Wait In Tower / B Quit Game" prompt for 2 seconds
ks=asave.ks;c=0x80002A60;D=[]
def A(x):
    e,_=ks.asm(x);assert e and len(e)==4,x;return int.from_bytes(bytes(e),'big')
EXIT=0x800779B8;CONT=0x80077248
def at():return c+4*len(D)
D+=[A('cmpwi 0,1'),A('beq 8')];D.append(br(at(),EXIT))
D+=[A(f'lwz 3,{0x80344580-0x8034BB00}(13)'),A('lis 4,0x8000'),A('ori 4,4,0x2F10'),A('slwi 5,22,3'),A('add 4,4,5'),
    A('lwz 5,4(4)'),A('stw 3,4(4)'),A('subf 5,5,3'),A('cmplwi 5,1'),A('ble 8'),A('stw 3,0(4)'),
    A('lwz 5,0(4)'),A('subf 5,5,3'),A('cmplwi 5,120'),A('bge 8')]
D.append(br(at(),EXIT));D.append(br(at(),CONT))
assert c+4*len(D)<=0x80002B00 and rd(0x80077240,4)==bytes.fromhex('2C000001') and rd(0x80077244,4)==bytes.fromhex('40820774')
G=[f'04{(c+4*i)&0xffffff:06X} {w:08X}' for i,w in enumerate(D)]+[f'04077240 {br(0x80077240,c):08X}']
if not os.environ.get('NOGUARD'):
    k=t.index('$Shop Sell Fix (Rev. 1)\n');t=t[:k]+'$Safe Death Prompt (Rev. 1)\n'+'\n'.join(G)+'\n'+t[k:]
    t=t.replace('$Shop Sell Fix (Rev. 1)\n$Full Block','$Shop Sell Fix (Rev. 1)\n$Safe Death Prompt (Rev. 1)\n$Full Block',1) if '$Shop Sell Fix (Rev. 1)\n$Full Block' in t else t
AS=os.environ.get('ASAVE')       # test builds only: add (and enable) the auto-save
if AS:
    code='$Auto-Save in the Tower\n'+'\n'.join(f'04{a&0xffffff:06X} {w:08X}' for a,w in asave.build())+'\n'
    k=t.index('$$60 FPS (Rev. 1)') if '$$60 FPS (Rev. 1)' in t else t.index('$Smooth 60')
    t=t[:k]+code+t[k:]
    if AS=='on':t=t.replace('[ActionReplay_Enabled]\n','[ActionReplay_Enabled]\n$Auto-Save in the Tower\n')
if os.environ.get('FAST'):t=t.replace('[Core]\n','[Core]\nFastDiscSpeed = True\n')
if not os.environ.get('KEEPLOG'):t=re.sub(r'^LogRenderTimeToFile *= *True$','LogRenderTimeToFile = False',t,flags=re.M)
out=sys.argv[1];os.makedirs(os.path.dirname(out),exist_ok=True)
open(out,'wb').write(t.encode().replace(b'\n',nl));print(out,len(L),'new lines',len(t))
