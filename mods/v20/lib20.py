# helpers for building version 19: compile a piece of C to a fixed address, hooks, checks
import os,sys,re,subprocess,struct
HERE='@ROOT@/v20';sys.path.insert(0,'@ROOT@/dol')
from gdis import S,rd
bl=lambda f,to:0x48000001|((to-f)&0x03FFFFFC)
br=lambda f,to:0x48000000|((to-f)&0x03FFFFFC)
CC=['clang','--target=powerpc-none-eabi','-mcpu=750','-ffreestanding','-fno-pic','-fno-builtin','-fno-jump-tables','-fomit-frame-pointer','-Wall','-Wno-unused-function','-ffast-math','-fno-strict-aliasing','-fno-vectorize','-fno-slp-vectorize','-fno-unroll-loops','-I@ROOT@/v12']
nm=lambda *a:subprocess.run(['llvm-nm',*a],capture_output=True,text=True).stdout
def piece(name,src,base,end,SP={},opt='-Os',where=HERE):
    os.makedirs(where+'/o',exist_ok=True);O=[]
    for f in src:
      if f.endswith('.S') and open(HERE+'/'+f if f[0]!='/' else f).read().find('ps_')>=0:   # paired singles: GNU assembler (GAS)
        o=f'{where}/o/'+os.path.basename(f).rsplit('.',1)[0]+'_g.o';subprocess.run(['powerpc-linux-gnu-as','-mregnames','-mbroadway','-o',o,f if f[0]=='/' else HERE+'/'+f],check=True);O.append(o);continue
      o=f'{where}/o/'+os.path.basename(f).rsplit('.',1)[0]+'.o';subprocess.run(CC+[opt,'-c',f if f[0]=='/' else HERE+'/'+f,'-o',o],check=True);O.append(o)
    und=set(re.findall(r'^\s+U (\S+)',nm('-u',*O),re.M));loc=set(re.findall(r'^\S+ [TRDBtrdb] (\S+)',nm(*O),re.M));ds=[]
    for u in sorted(und-loc):
        a=SP.get(u) or S.get(u,S.get(u.rstrip('_'),(None,)))[0];assert a,(name,u);ds.append(f'{u} = 0x{a:08X};')
    l=f'{where}/o/l.ld';open(l,'w').write('\n'.join(ds)+f'\nSECTIONS {{ . = 0x{base:08X}; .text : {{ *(.text .text.*) *(.rodata .rodata.*) *(.data .data.* .sdata* .bss .bss.* .sbss*) }} /DISCARD/ : {{ *(.comment) *(.note*) *(.gnu*) *(.eh_frame*) }} }}\n')
    e=f'{where}/o/{name}';subprocess.run(['ld.lld','-T',l,'-o',e+'.elf',*O,'--no-relax'],check=True,stderr=subprocess.DEVNULL);subprocess.run(['llvm-objcopy','-O','binary',e+'.elf',e+'.bin'],check=True)
    b=open(e+'.bin','rb').read();b+=bytes(-len(b)%4);assert base+len(b)<=end,(name,len(b),end-base);print(name,'code',len(b),'of',end-base)
    return [(base+i,struct.unpack('>I',b[i:i+4])[0]) for i in range(0,len(b),4)],{m[1]:int(m[0],16) for m in re.findall(r'^(\S+) \S (\S+)',nm(e+'.elf'),re.M)}
def orig(a,h):assert rd(a,len(h)//2)==bytes.fromhex(h),(hex(a),rd(a,len(h)//2).hex())
def hook(a,old,to):
    """replace a call of the game's function <old> at address a"""
    orig(a,'%08X'%bl(a,S[old][0]));return (a,bl(a,to))
sec=lambda name,L:name+'\n'+''.join('04%06X %08X\n'%(x&0xffffff,w) for x,w in L)
