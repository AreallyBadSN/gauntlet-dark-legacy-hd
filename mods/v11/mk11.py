# builds the four new codes on top of v10
import os,sys,re,subprocess,struct
os.chdir('@ROOT@/v11');sys.path.insert(0,'@ROOT@/dol')
from gdis import S,rd
CC=['clang','--target=powerpc-none-eabi','-mcpu=750','-Os','-ffreestanding','-fno-pic','-fno-builtin','-fno-jump-tables','-fomit-frame-pointer','-Wall','-Wno-unused-function']
SP=dict(add_4=S['PlayerAddPowerup'][0]+4,pick_none=0x8005E850,sell_done=0x8009AE3C,text_on=0x800B61AC)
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
    print(name,'code',len(b),'of',end-base)
    return [(base+i,struct.unpack('>I',b[i:i+4])[0]) for i in range(0,len(b),4) if base+i not in skip],sym
bl=lambda f,t:0x48000001|((t-f)&0x03FFFFFC)
br=lambda f,t:0x48000000|((t-f)&0x03FFFFFC)
def hook(a,old,new):assert rd(a,4)==struct.pack('>I',old),(hex(a),rd(a,4).hex(),hex(old));return (a,new)
fn=lambda n:S[n][0]
C=[]
h,s=piece('hide',['hide.S'],0x80008800,0x80008900)
C.append(('$Hide Item Titles in Scenes (Rev. 1)',h+[hook(0x80080630,bl(0x80080630,fn('mini_inventory_draw_label')),bl(0x80080630,s['s_hide'])),hook(0x80074AC4,bl(0x80074AC4,fn('show_crystals')),bl(0x80074AC4,s['s_hidec']))]))
h,s=piece('coins',['coins.c'],0x80008900,0x80009C00)
C.append(('$Boss Coins Stay on the Stage (Rev. 1)',h+[hook(0x8003D068,bl(0x8003D068,fn('BossSpewCoins')),bl(0x8003D068,s['t_spew'])),hook(0x800567F4,bl(0x800567F4,fn('ProcessSpewItems')),bl(0x800567F4,s['t_proc']))]))
COINS=s
h,s=piece('stack',['stack.c','stack_s.S'],0x80009C00,0x8000B000,keep=('full',))
GROW=0x80122ED0+188+0x13*8                                                # Growth is missing from the shop's own list of items
C.append(('$Stack Items to Three (Rev. 1)',h+[hook(GROW,0,9),hook(GROW+4,0,0x100),hook(fn('PlayerAddPowerup'),0x80E30000,br(fn('PlayerAddPowerup'),s['t_add'])),
  hook(0x8005E3C0,bl(0x8005E3C0,fn('PlayerAddPowerup')),bl(0x8005E3C0,s['s_pick'])),hook(0x8009B380,0x2C110000,bl(0x8009B380,s['s_paid'])),hook(0x8009ADFC,0x54602036,bl(0x8009ADFC,s['s_sell'])),
  hook(0x8009BCAC,0x80010054,bl(0x8009BCAC,s['s_cnt'])),hook(0x8007D018,0xD0640000,bl(0x8007D018,s['s_turbo'])),hook(fn('mini_inventory_draw_label'),struct.unpack('>I',rd(fn('mini_inventory_draw_label'),4))[0],br(fn('mini_inventory_draw_label'),s['t_label']))]))
STACK=s
h,s=piece('shop',['shop.c','shop_s.S'],0x8000B000,0x8000B800)
w4=lambda t:[struct.unpack('>I',(t+bytes(8))[i:i+4])[0] for i in(0,4)]
C.append(('$Shop Button Pictures (Rev. 1)',h+[hook(0x8009B7C4,bl(0x8009B7C4,fn('DrawTextKeepScale')),bl(0x8009B7C4,s['s_title'])),hook(0x8009BD38,0x38FA0020,bl(0x8009BD38,s['s_name'])),hook(0x800B61A8,0x9001003C,br(0x800B61A8,s['s_alpha'])),
  hook(0x8009BDAC,0x38A5FFD8,0x38A50000|(int(os.environ.get('ARROW','-28'))&0xffff)),hook(0x8009BBDC,bl(0x8009BBDC,fn('sprintf')),bl(0x8009BBDC,s['s_price'])),hook(0x8009BBA8,0x3B83FFC0,0x3B83FFBB),(0x8034841C,w4(b'*O%d')[0]),(0x80348420,0)]))
SHOP=s
if __name__=='__main__':
    src='@WORK@/out/dolphin_v10/GUNE5D.ini';raw=open(src,'rb').read();nl=b'\r\n' if b'\r\n' in raw else b'\n';t=raw.decode().replace('\r\n','\n')
    used={int(x,16)|0x80000000 for x in re.findall(r'^04([0-9A-F]{6}) ',t,re.M)};seen=set()
    for n,L in C:
        a=[x for x,_ in L];assert len(set(a))==len(a) and not set(a)&used and not set(a)&seen,(n,[hex(x) for x in set(a)&(used|seen)]);seen|=set(a)
    LAST='$HD Videos (Rev. 1)\n'
    i=t.index(LAST);j=re.search(r'^\$',t[i+1:],re.M).start()+i+1
    t=t[:j]+''.join(n+'\n'+'\n'.join(f'04{x&0xffffff:06X} {w:08X}' for x,w in L)+'\n' for n,L in C)+t[j:]
    k=t.index('[ActionReplay_Enabled]\n');t=t[:k]+t[k:].replace(LAST,LAST+''.join(n+'\n' for n,_ in C),1)
    for n,_ in C:assert t.count(n+'\n')==2,n
    out=sys.argv[1];os.makedirs(os.path.dirname(out),exist_ok=True);open(out,'wb').write(t.encode().replace(b'\n',nl));print(out,'lines',sum(len(L) for _,L in C),'file',len(t))
