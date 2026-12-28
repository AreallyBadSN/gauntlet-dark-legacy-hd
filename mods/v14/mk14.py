# mk14.py <out.ini> : version 14 = version 13 + the new sound. Needs ../v13/g/GUNE5D.ini (made by ../v13/mk13.py)
import os,sys,re,subprocess,struct
HERE='@ROOT@/v14';os.chdir(HERE);sys.path.insert(0,'@ROOT@/dol')
from gdis import S,rd
bl=lambda f,to:0x48000001|((to-f)&0x03FFFFFC)
br=lambda f,to:0x48000000|((to-f)&0x03FFFFFC)
CC=['clang','--target=powerpc-none-eabi','-mcpu=750','-Os','-ffreestanding','-fno-pic','-fno-builtin','-fno-jump-tables','-fomit-frame-pointer','-Wall','-ffast-math','-fno-strict-aliasing','-fno-vectorize','-fno-slp-vectorize','-fno-unroll-loops']
nm=lambda *a:subprocess.run(['llvm-nm',*a],capture_output=True,text=True).stdout
def piece(name,src,base,end,SP):
    O=[]
    for f in src:o=f.rsplit('.',1)[0]+'.o';subprocess.run(CC+['-c',f,'-o',o],check=True);O.append(o)
    und=set(re.findall(r'^\s+U (\S+)',nm('-u',*O),re.M));loc=set(re.findall(r'^\S+ [TRDB] (\S+)',nm(*O),re.M));ds=[]
    for u in sorted(und-loc):
        a=SP.get(u) or S.get(u,(None,))[0];assert a,(name,u);ds.append(f'{u} = 0x{a:08X};')
    open('l.ld','w').write('\n'.join(ds)+f'\nSECTIONS {{ . = 0x{base:08X}; .text : {{ *(.text .text.*) *(.rodata .rodata.*) *(.data .data.* .sdata* .bss .bss.* .sbss*) }} /DISCARD/ : {{ *(.comment) *(.note*) *(.gnu*) *(.eh_frame*) }} }}\n')
    subprocess.run(['ld.lld','-T','l.ld','-o',name+'.elf',*O,'--no-relax'],check=True);subprocess.run(['llvm-objcopy','-O','binary',name+'.elf',name+'.bin'],check=True)
    b=open(name+'.bin','rb').read();b+=bytes(-len(b)%4);assert base+len(b)<=end,(name,len(b),end-base);print(name,'code',len(b),'of',end-base)
    return [(base+i,struct.unpack('>I',b[i:i+4])[0]) for i in range(0,len(b),4)],{m[1]:int(m[0],16) for m in re.findall(r'^(\S+) \S (\S+)',nm(name+'.elf'),re.M)}
def orig(a,h):assert rd(a,len(h)//2)==bytes.fromhex(h),(hex(a),rd(a,len(h)//2).hex())
raw=open(os.environ.get('BASEINI','@ROOT@/v13/g/GUNE5D.ini'),'rb').read();nl=b'\r\n' if b'\r\n' in raw else b'\n';t=raw.decode().replace('\r\n','\n')
used={int(x,16)|0x80000000 for x in re.findall(r'^04([0-9A-F]{6}) ',t,re.M)}
U,n=S['sndVoiceUpdateAll'];A,s1=piece('dsp',['dsp.c'],U,U+n,{});D,s3=piece('pos',['pos.c'],0x8000B480,0x8000BE24,{})
B,s2=piece('snd',['snd.c'],0x80006A00,0x80007048,dict(mix=s1['mix']))
P=[]
orig(0x80043174,'%08X'%bl(0x80043174,U));P.append((0x80043174,bl(0x80043174,s2['snd_upd'])))                       # every 5 ms: where each sound goes
P+=[(0x803453E0,s2['snd_nop']),(0x803453E4,s2['snd_aux'])]                                                           # the two effect calls of the audio library
a=S['AudioAng'][0];orig(a,'7C0802A6');P.append((a,br(a,s3['snd_ang'])))
a=S['dcsChannelSetVolPan'][0];orig(a,'7C0802A6') if rd(a,4)==bytes.fromhex('7C0802A6') else print('first word',rd(a,4).hex());P.append((a,br(a,s3['snd_pan'])))
for x,to,mv in((0x8001571C,0x80015808,0x7C671B78),(0x80015B2C,0x80015C18,0x7C601B78),(0x80015930,0x80015A1C,None)):     # the three "play at this place" routines ask snd_ang too
    orig(x,'800D8808');q=[0x7F83E378,0];q[1]=bl(x+4,s3['snd_ang'])
    if mv:q.append(mv)
    q.append(br(x+4*len(q),to));P+=[(x+4*i,w) for i,w in enumerate(q)]
L=A+B+D+P;ad=[x for x,_ in L];assert len(set(ad))==len(ad) and not used&set(ad),[hex(x) for x in used&set(ad)]
M=[(0x800D6E74,0x7CA42B78)];orig(0x800D6E74,'38800000');assert not used&{0x800D6E74}                              # right side of the music: the volume was put into the wrong register
sec=lambda name,L:name+'\n'+''.join('04%06X %08X\n'%(x&0xffffff,w) for x,w in L)
N1,N2='$Clean Surround Sound (Rev. 1)','$Both Sides of the Music (Rev. 1)'
e='[ActionReplay_Enabled]\n';assert t.count(e)==1;t=t.replace(e,sec(N1,L)+sec(N2,M)+e+N1+'\n'+N2+'\n')
v='[Core]\n';assert t.count(v)==1 and 'DSPHLE' not in t and 'DPL2' not in t and '[DSP]' not in t
if os.environ.get('SURROUND','1')=='1':t=t.replace(v,v+'DSPHLE = False\nDPL2Decoder = True\nDPL2Quality = 1\n').replace('[Video_Enhancements]\n','[DSP]\nDSPThread = False\n[Video_Enhancements]\n',1);assert t.count('[DSP]\n')==1
out=sys.argv[1];os.makedirs(os.path.dirname(out),exist_ok=True);open(out,'wb').write(t.encode().replace(b'\n',nl))
print(len(L)+len(M),'new lines,',len(re.findall(r'^04',t,re.M)),'in all;',{k:hex(v) for k,v in {**s1,**s2,**s3}.items() if k in('mix','snd_ang','snd_pan','snd_upd','snd_aux')},'state',hex(S['sndVoice'][0]),os.path.getsize(out),'bytes')
