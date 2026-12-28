# v12 on top of v11b: items in the right place, costume scene (and later the menu in the shop)
import os,sys,re,subprocess,struct
os.chdir('@ROOT@/v12');sys.path.insert(0,'@ROOT@/dol');sys.path.insert(0,'@ROOT@/v12')
from gdis import S,rd
import place
CC=['clang','--target=powerpc-none-eabi','-mcpu=750','-Os','-ffreestanding','-fno-pic','-fno-builtin','-fno-jump-tables','-fomit-frame-pointer','-Wall','-Wno-unused-function']
SP=dict(lbl_80120598=0x80120598)
nm=lambda *a:subprocess.run(['llvm-nm',*a],capture_output=True,text=True).stdout
def piece(name,src,base,end,keep=()):
    O=[]
    for f in src:
        o=f.rsplit('.',1)[0]+'.o';subprocess.run(CC+['-c',f,'-o',o],check=True);O.append(o)
    und=set(re.findall(r'^\s+U (\S+)',nm('-u',*O),re.M));loc=set(re.findall(r'^\S+ [TRDB] (\S+)',nm(*O),re.M));ds=[]
    for u in sorted(und-loc):
        a=SP.get(u) or S.get(u,S.get(u.rstrip('_'),(None,)))[0];assert a,(name,u);ds.append(f'{u} = 0x{a:08X};')
    open('l.ld','w').write('\n'.join(ds)+f'\nSECTIONS {{ . = 0x{base:08X}; .text : {{ *(.text .text.*) *(.rodata .rodata.*) *(.data .data.* .sdata* .bss .bss.* .sbss*) }} /DISCARD/ : {{ *(.comment) *(.note*) *(.gnu*) *(.eh_frame*) }} }}\n')
    subprocess.run(['ld.lld','-T','l.ld','-o',name+'.elf',*O,'--no-relax'],check=True,stderr=subprocess.DEVNULL);subprocess.run(['llvm-objcopy','-O','binary',name+'.elf',name+'.bin'],check=True)
    b=open(name+'.bin','rb').read();b+=bytes(-len(b)%4);assert base+len(b)<=end,(name,len(b),end-base)
    sym={m[1]:int(m[0],16) for m in re.findall(r'^(\S+) \S (\S+)',nm(name+'.elf'),re.M)};skip={sym[k] for k in keep}
    if __name__=='__main__':print(name,'code',len(b),'of',end-base)
    return [(base+i,struct.unpack('>I',b[i:i+4])[0]) for i in range(0,len(b),4) if base+i not in skip],sym
bl=lambda f,t:0x48000001|((t-f)&0x03FFFFFC)
br=lambda f,t:0x48000000|((t-f)&0x03FFFFFC)
def hook(a,old,new):assert rd(a,4)==struct.pack('>I',old),(hex(a),rd(a,4).hex(),hex(old));return (a,new)
fn=lambda n:S[n][0]
C=[('$Items in the Right Place (Rev. 1)',place.words())]
h,s=piece('scene',['scene.c'],0x800054E0,0x80008700)
C.append(('$Costume Scene in the Tower (Rev. 1)',h+[hook(0x80076d00,bl(0x80076d00,fn('TowerCheckMessages')),bl(0x80076d00,s['t_tower'])),hook(0x800a3a70,bl(0x800a3a70,fn('TowerCheckMessages')),bl(0x800a3a70,s['t_enter'])),
  hook(0x8002f134,0x906D8A7C,bl(0x8002f134,s['t_tick'])),hook(0x8007a070,bl(0x8007a070,fn('load_player_geo')),bl(0x8007a070,s['t_geo']))]))
SCENE=s
h,s=piece('menu',['menu.c'],0x80006A00,0x80008700)
C.append(('$Save Menu on the Inventory Page (Rev. 1)',h+[hook(0x8006cc60,bl(0x8006cc60,fn('MBNewTempBlit')),bl(0x8006cc60,s['t_icon'])),hook(0x8006cc78,bl(0x8006cc78,fn('DrawGlowText')),bl(0x8006cc78,s['t_cont'])),
  hook(0x80098e54,bl(0x80098e54,fn('init_panel_blits')),bl(0x80098e54,s['t_begin'])),hook(0x80098e90,bl(0x80098e90,fn('init_inventory_panel')),bl(0x80098e90,s['t_leave'])),
  hook(0x80054c64,bl(0x80054c64,fn('init_player_select')),bl(0x80054c64,s['t_sel'])),hook(0x8008cb64,bl(0x8008cb64,fn('do_optmenu')),bl(0x8008cb64,s['t_opt']))]))
if __name__=='__main__':
    src='@WORK@/out/dolphin_v11b/GUNE5D.ini';raw=open(src,'rb').read();nl=b'\r\n' if b'\r\n' in raw else b'\n';t=raw.decode().replace('\r\n','\n')
    used={int(x,16)|0x80000000 for x in re.findall(r'^04([0-9A-F]{6}) ',t,re.M)};seen=set()
    for n,L in C:
        a=[x for x,_ in L];assert len(set(a))==len(a) and not set(a)&used and not set(a)&seen,(n,[hex(x) for x in set(a)&(used|seen)]);seen|=set(a)
    LAST='$Shop Button Pictures (Rev. 1)\n'
    i=t.index(LAST);j=re.search(r'^[\$\[]',t[i+1:],re.M).start()+i+1
    t=t[:j]+''.join(n+'\n'+'\n'.join(f'04{x&0xffffff:06X} {w:08X}' for x,w in L)+'\n' for n,L in C)+t[j:]
    k=t.index('[ActionReplay_Enabled]\n');t=t[:k]+t[k:].replace(LAST,LAST+''.join(n+'\n' for n,_ in C),1)
    for n,_ in C:assert t.count(n+'\n')==2,n
    out=sys.argv[1];os.makedirs(os.path.dirname(out),exist_ok=True);open(out,'wb').write(t.encode().replace(b'\n',nl));print(out,'lines',sum(len(L) for _,L in C),'file',len(t))
