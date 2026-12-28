import os,sys,re,subprocess,struct
os.chdir('@ROOT@/v13');sys.path.insert(0,'@ROOT@/dol')
from gdis import S,rd
bl=lambda f,to:0x48000001|((to-f)&0x03FFFFFC)
br=lambda f,to:0x48000000|((to-f)&0x03FFFFFC)
BASE=0x800E1E80;END=0x800E22AC;NAME='$HD Videos (Rev. 1)'
CC=['clang','--target=powerpc-none-eabi','-mcpu=750','-Os','-ffreestanding','-fno-pic','-fno-builtin','-fno-jump-tables','-fomit-frame-pointer','-Wall']
subprocess.run(CC+['-c','hdm.c','-o','hdm.o'],check=True);subprocess.run(CC+['-c','stubs.S','-o','stubs.o'],check=True)
nm=lambda *a:subprocess.run(['llvm-nm',*a],capture_output=True,text=True).stdout
O=['hdm.o','stubs.o'];und=set(re.findall(r'^\s+U (\S+)',nm('-u',*O),re.M));loc=set(re.findall(r'^\S+ T (\S+)',nm(*O),re.M));SP={'PlayVQMovie_4':S['PlayVQMovie'][0]+4}
ds=[f'{u} = 0x{SP.get(u) or S[u][0]:08X};' for u in sorted(und-loc)]
open('l.ld','w').write('\n'.join(ds)+f'\nSECTIONS {{ . = 0x{BASE:08X}; .text : {{ *(.text .text.*) *(.rodata .rodata.*) }} /DISCARD/ : {{ *(.comment) *(.note*) *(.gnu*) *(.eh_frame*) }} }}\n')
subprocess.run(['ld.lld','-T','l.ld','-o','hdm.elf',*O,'--no-relax'],check=True);subprocess.run(['llvm-objcopy','-O','binary','hdm.elf','hdm.bin'],check=True)
b=open('hdm.bin','rb').read();b+=bytes(-len(b)%4);assert BASE+len(b)<=END
sym={m[1]:int(m[0],16) for m in re.findall(r'^(\S+) \S (\S+)',nm('hdm.elf'),re.M)}
src='@ROOT@/base/GUNE5D.ini';raw=open(src,'rb').read();nl=b'\r\n' if b'\r\n' in raw else b'\n';t=raw.decode().replace('\r\n','\n')
n0=len(re.findall(r'^04',t,re.M));i=t.index(NAME+'\n');j=i+1+re.search(r'^[$\[]',t[i+1:],re.M).start();old=t[i:j];t=t[:i]+t[j:];assert t.count(NAME+'\n')==1;t=t.replace(NAME+'\n','');print('old section',old.count('\n')-1,'lines')
used={int(x,16)|0x80000000 for x in re.findall(r'^04([0-9A-F]{6}) ',t,re.M)};assert not used&set(range(BASE,BASE+len(b),4)),'overlap'
a=S['PlayVQMovie'][0];assert rd(a,4)==bytes.fromhex('7C0802A6') and a not in used
assert rd(0x80068034,4)==bytes.fromhex('4804EEA5') and 0x80068034 not in used
L=[(BASE+i,struct.unpack('>I',b[i:i+4])[0]) for i in range(0,len(b),4)]+[(a,0x48000000|((sym['movie']-a)&0x03FFFFFC)),(0x80068034,0x48000001|((sym['first_screen']-0x80068034)&0x03FFFFFC))]
eng=NAME+'\n'+'\n'.join(f'04{x&0xffffff:06X} {w:08X}' for x,w in L)+'\n'
i=t.index('$Smoother Animations (Rev. 1)\n');j=re.search(r'^\$',t[i+1:],re.M).start()+i+1;t=t[:j]+eng+t[j:]
k=t.index('[ActionReplay_Enabled]\n');t=t[:k]+t[k:].replace('$Smoother Animations (Rev. 1)\n','$Smoother Animations (Rev. 1)\n'+NAME+'\n',1);assert t.count(NAME+'\n')==2
# ---- background save: Dolphin keeps 0x800018A8 for its own cheat handler. Running over it writes a counter to 0x80001800 (the first
#      instruction of bg_step) and throws away all translated code. A small detour leaves that address out, nothing else moves.
def word(a):
    w=re.findall(r'^04%06X ([0-9A-F]{8})$'%(a&0xffffff),t,re.M);assert len(w)==1,hex(a);return int(w[0],16)
assert [word(a) for a in(0x800018A4,0x800018A8,0x800018AC,0x800018B0)]==[0x546406FE,0x28040001,0x907C0004,0x408202BC]
CV=0x800027C0;cv=[0x546406FE,0x28040001,0x907C0004,0x40820000|((0x80001B6C-(CV+12))&0xFFFC),br(CV+16,0x800018B4)]
u2={int(x,16)|0x80000000 for x in re.findall(r'^04([0-9A-F]{6}) ',t,re.M)};assert not u2&set(range(CV,CV+20,4))
t=t.replace('040018A4 546406FE\n','040018A4 %08X\n'%br(0x800018A4,CV)).replace('040018A8 28040001\n','').replace('040018AC 907C0004\n','040018AC 907C0004\n'+''.join('04%06X %08X\n'%((CV+4*q)&0xffffff,w) for q,w in enumerate(cv)))
v='[Video_Settings]\n';assert t.count(v)==1 and 'AspectRatio' not in t;t=t.replace(v,v+'AspectRatio = 1\n')
v='[Core]\n';assert t.count(v)==1 and 'FastDiscSpeed' not in t
if os.environ.get('FAST','1')=='1':t=t.replace(v,v+'FastDiscSpeed = True\n')
assert 'CPUThread' not in t;t=t.replace(v,v+'CPUThread = False\n',1)          # save states made with dual core can freeze when they are loaded
for x in (0x8025EE38,0x803450A8):assert x not in used
# ---- menu after a level: saves before Quit, Load and the credits
def piece(name,src,base,end,SP):
    O=[]
    for f in src:
        o=f.rsplit('.',1)[0]+'.o';subprocess.run(CC+['-Wno-unused-function','-c',f,'-o',o],check=True);O.append(o)
    und=set(re.findall(r'^\s+U (\S+)',nm('-u',*O),re.M));loc=set(re.findall(r'^\S+ [TRDB] (\S+)',nm(*O),re.M));ds=[]
    for u in sorted(und-loc):
        a=SP.get(u) or S.get(u,S.get(u.rstrip('_'),(None,)))[0];assert a,(name,u);ds.append(f'{u} = 0x{a:08X};')
    open('l.ld','w').write('\n'.join(ds)+f'\nSECTIONS {{ . = 0x{base:08X}; .text : {{ *(.text .text.*) *(.rodata .rodata.*) *(.data .data.* .sdata* .bss .bss.* .sbss*) }} /DISCARD/ : {{ *(.comment) *(.note*) *(.gnu*) *(.eh_frame*) }} }}\n')
    subprocess.run(['ld.lld','-T','l.ld','-o',name+'.elf',*O,'--no-relax'],check=True,stderr=subprocess.DEVNULL);subprocess.run(['llvm-objcopy','-O','binary',name+'.elf',name+'.bin'],check=True)
    b=open(name+'.bin','rb').read();b+=bytes(-len(b)%4);assert base+len(b)<=end,(name,len(b),end-base)
    sym={m[1]:int(m[0],16) for m in re.findall(r'^(\S+) \S (\S+)',nm(name+'.elf'),re.M)};print(name,'code',len(b),'of',end-base)
    return [(base+i,struct.unpack('>I',b[i:i+4])[0]) for i in range(0,len(b),4)],sym
fn=lambda n:S[n][0]
def hook(a,old,to):assert rd(a,4)==struct.pack('>I',bl(a,fn(old))),hex(a);return (a,bl(a,to))
MN='$Save Menu on the Inventory Page (Rev. 1)\n'
bg={m[1]:int(m[0],16) for m in re.findall(r'^(\S+) \S (\S+)',nm('../v8f/bg.elf'),re.M)}['bg_menu']
bb=open('../v8f/bg.bin','rb').read();o0=bg-0x80001800                       # the auto-save in this file really is that build
for q in range(0,0xC0,4):
    w=re.search(r'^04%06X ([0-9A-F]{8})'%((bg+q)&0xffffff),t,re.M);assert w and int(w[1],16)==struct.unpack('>I',bb[o0+q:o0+q+4])[0],hex(bg+q)
h,s2=piece('menu',['menu.c'],0x80007400,0x80008700,dict(bg_menu=bg))      # not over the v12 code: older save states still run that one
ML=h+[hook(0x8006cc60,'MBNewTempBlit',s2['t_icon']),hook(0x8006cc78,'DrawGlowText',s2['t_cont']),hook(0x80098e54,'init_panel_blits',s2['t_begin']),hook(0x80098e90,'init_inventory_panel',s2['t_leave']),
  hook(0x80054c64,'init_player_select',s2['t_sel']),hook(0x8008cb64,'do_optmenu',s2['t_opt']),hook(0x8008e22c,'ShowLoading',s2['t_load'])]
i=t.index(MN);j=i+1+re.search(r'^[$\[]',t[i+1:],re.M).start();rest=t[:i]+t[j:]
ru={int(x,16)|0x80000000 for x in re.findall(r'^04([0-9A-F]{6}) ',rest,re.M)};a_=[x for x,_ in ML];assert len(set(a_))==len(a_) and not ru&set(a_),[hex(x) for x in ru&set(a_)]
print('menu section',t[i:j].count('\n')-1,'->',len(ML),'lines')
t=t[:i]+MN+'\n'.join(f'04{x&0xffffff:06X} {w:08X}' for x,w in ML)+'\n'+t[j:]
# ---- guard against a lost "picture finished" signal: only needed with dual core
if os.environ.get('GUARD'):
  GN='$Graphics Freeze Guard (Rev. 1)\n'
  g,s3=piece('guard',['guard.c'],0x80007E80,0x80008000,{});GL=g+[hook(0x800EB02C,'OSWakeupThread',s3['t_vi'])]
  u3={int(x,16)|0x80000000 for x in re.findall(r'^04([0-9A-F]{6}) ',t,re.M)};assert not u3&{x for x,_ in GL};assert not u3&set(range(0x80008780,0x80008790,4))
  i=t.index(MN);j=i+1+re.search(r'^[$\[]',t[i+1:],re.M).start();t=t[:j]+GN+'\n'.join(f'04{x&0xffffff:06X} {w:08X}' for x,w in GL)+'\n'+t[j:]
  k=t.index('[ActionReplay_Enabled]\n');t=t[:k]+t[k:].replace(MN,MN+GN,1);assert t.count(GN)==2
out=sys.argv[1];os.makedirs(os.path.dirname(out),exist_ok=True);open(out,'wb').write(t.encode().replace(b'\n',nl));print('lines before',n0,'after',len(re.findall(r'^04',t,re.M)));print(out,'code',len(b),'of',END-BASE,'lines',len(L),'file',len(t))
