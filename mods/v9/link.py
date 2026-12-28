import subprocess,sys,re,struct
sys.path.insert(0,'@ROOT@/dol')
from gdis import S,rd,md
BASE=0x800DFA98;END=0x800E22AC
def nm(*a):return subprocess.run(['llvm-nm',*a],capture_output=True,text=True).stdout
OB=['an.o','stubs.o']
und=set(re.findall(r'^\s+U (\S+)',nm('-u',*OB),re.M));loc=set(re.findall(r'^\S+ T (\S+)',nm(*OB),re.M))
SP={'len_store':0x8000F160,'len_done':0x8000F0E4,'len_run':0x8000F150,'DoTexModSub_body':S['DoTexModSub'][0],'pbDrawObject':S['fn_800C38C0'][0]}
ds=[]
for u in sorted(und-loc):
    a=SP.get(u) or (S[u][0] if u in S else None);assert a,u;ds.append(f'{u} = 0x{a:08X};')
open('l.ld','w').write('\n'.join(ds)+f'\nSECTIONS {{ . = 0x{BASE:08X}; .text : {{ *(.text .text.*) *(.rodata .rodata.*) *(.data .data.* .sdata .sdata.*) *(.bss .bss.* .sbss .sbss.*) }} /DISCARD/ : {{ *(.comment) *(.note*) *(.gnu*) *(.eh_frame*) }} }}\n')
subprocess.run(['ld.lld','-T','l.ld','-o','an.elf',*OB,'--no-relax'],check=True,stderr=subprocess.DEVNULL)
subprocess.run(['llvm-objcopy','-O','binary','an.elf','an.bin'],check=True)
b=open('an.bin','rb').read();sym={m[1]:int(m[0],16) for m in re.findall(r'^(\S+) \S (\S+)',nm('an.elf'),re.M)}
VAR=sorted(v for k,v in sym.items() if k in('part',));e=len(b)
b+=bytes(-len(b)%4)
bl=lambda f,t:0x48000001|((t-f)&0x03FFFFFC)
br=lambda f,t:0x48000000|((t-f)&0x03FFFFFC)
def build():
    skip={v&~3 for v in VAR}
    out=[(BASE+i,struct.unpack('>I',b[i:i+4])[0]) for i in range(0,len(b),4) if BASE+i not in skip]   # variables are not rewritten every frame
    assert BASE+len(b)<=END,len(b)
    H=[]
    def hook(a,old,new):assert rd(a,4)==struct.pack('>I',old),(hex(a),rd(a,4).hex());H.append((a,new))
    G=S['GetAnimAngXYZVal'][0]
    hook(0x8000F57C,bl(0x8000F57C,G),bl(0x8000F57C,sym['t_eval']))
    hook(0x8000F0E0,0x40820070,br(0x8000F0E0,sym['t_len']))
    hook(0x80039FF4,bl(0x80039FF4,S['DoAnimateTreeFrame'][0]),bl(0x80039FF4,sym['t_part']))
    for a,s in((0x800110C4,'t_tex31'),(0x800112F4,'t_tex29'),(0x8001146C,'t_tex30')):hook(a,bl(a,S['DoTexModSeqSub'][0]),bl(a,sym[s]))
    hook(0x80010A84,bl(0x80010A84,S['DoTexModSub'][0]),bl(0x80010A84,sym['an_scroll']))
    hook(0x80011458,bl(0x80011458,S['DoObjAnimation'][0]),bl(0x80011458,sym['t_obj']))
    for a in(0x800b95cc,0x800b9b0c):hook(a,bl(a,S['fn_800C38C0'][0]),bl(a,sym['an_draw']))
    hook(0x800C5248,bl(0x800C5248,S['vec3Div__FR4vec3R4vec3f'][0]),bl(0x800C5248,sym['t_vtx']))
    hook(0x80011178,bl(0x80011178,S['AnimateTree'][0]),bl(0x80011178,sym['an_step']))
    hook(0x800113F8,bl(0x800113F8,S['DoAnimation'][0]),bl(0x800113F8,sym['an_bone']))
    return out,H
print('size',len(b),'of',END-BASE,{k:hex(v) for k,v in sym.items() if k in loc or k=='part'})
