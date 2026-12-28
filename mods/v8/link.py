import subprocess,sys,re,struct
sys.path.insert(0,'@ROOT@/dol')
from gdis import S,rd,md
BASE=0x80001800;END=0x80002800;BASE2=0x80002AB0;END2=0x80002BA0
und=set(re.findall(r'^\s+U (\S+)',subprocess.run(['llvm-nm','-u','bg.o','stubs.o'],capture_output=True,text=True).stdout,re.M))
loc=set(re.findall(r'^\S+ T (\S+)',subprocess.run(['llvm-nm','bg.o','stubs.o'],capture_output=True,text=True).stdout,re.M))
SP={'saveMount_4':S['saveMount'][0]+4,'beginSaveCacheTransaction_4':S['beginSaveCacheTransaction'][0]+4,'FreeUnlockedMem_4':S['FreeUnlockedMem'][0]+4,'get_vmu_directory_4':S['get_vmu_directory'][0]+4,'saveLoad_4':S['saveLoad'][0]+4,'menu_step_end':0x8008DADC,'options_end':0x80071DE0}
ds=[]
for u in sorted(und-loc):
    a=SP.get(u) or (S[u][0] if u in S else None)
    assert a,u;ds.append(f'{u} = 0x{a:08X};')
open('l.ld','w').write('\n'.join(ds)+f'\nSECTIONS {{ . = 0x{BASE:08X}; .text : {{ *(.text .text.*) *(.rodata .rodata.*) }} .text2 0x{BASE2:08X} : {{ *(.text2) }} /DISCARD/ : {{ *(.comment) *(.note*) *(.gnu*) *(.eh_frame*) }} }}\n')
subprocess.run(['ld.lld','-T','l.ld','-o','bg.elf','bg.o','stubs.o','--no-relax'],check=True)
def sec(n,o):
    subprocess.run(['llvm-objcopy','-O','binary','--only-section='+n,'bg.elf',o],check=True);b=open(o,'rb').read();return b+bytes(-len(b)%4)
b2=sec('.text2','bg2.bin');assert 0<len(b2)<=END2-BASE2,len(b2)
b=sec('.text','bg.bin');assert len(b)<=END-BASE,len(b)
sym={m[1]:int(m[0],16) for m in re.findall(r'^(\S+) \S (\S+)',subprocess.run(['llvm-nm','bg.elf'],capture_output=True,text=True).stdout,re.M)}
print('size',len(b),'of',END-BASE,'+',len(b2),'of',END2-BASE2,{k:hex(v) for k,v in sym.items() if k in loc})
def build():
    out=[(BASE+i,struct.unpack('>I',b[i:i+4])[0]) for i in range(0,len(b),4)]+[(BASE2+i,struct.unpack('>I',b2[i:i+4])[0]) for i in range(0,len(b2),4)]
    def bl(f,to):return 0x48000001|((to-f)&0x03FFFFFC)
    def br(f,to):return 0x48000000|((to-f)&0x03FFFFFC)
    H=[]
    # main loop: bl PlayerControls
    a,z=S['main'];t=S['PlayerControls'][0]
    c=[x.address for x in md.disasm(rd(a,z),a) if x.mnemonic=='bl' and x.op_str==hex(t)];assert len(c)==1,c
    H.append((c[0],bl(c[0],sym['s_main'])))
    assert rd(0x80054908,4)==struct.pack('>I',bl(0x80054908,S['AudioMusicVolUpdate'][0]));H.append((0x80054908,bl(0x80054908,sym['s_play'])))
    assert rd(0x8008D9CC,4)==struct.pack('>I',bl(0x8008D9CC,S['PlayerWriteSaveFile'][0]));H.append((0x8008D9CC,bl(0x8008D9CC,sym['s_menu'])))
    assert rd(0x8008D9FC,4)==struct.pack('>I',bl(0x8008D9FC,S['add_vmu_file'][0]));H.append((0x8008D9FC,0x60000000))
    for f,s,w in(('saveMount','s_saveMount','7C0802A6'),('beginSaveCacheTransaction','s_beginCache','7C0802A6'),('FreeUnlockedMem','s_freeMem','3C80802C'),('get_vmu_directory','s_list','7C0802A6'),('saveLoad','s_load','7C0802A6')):
        assert rd(S[f][0],4)==bytes.fromhex(w),f;H.append((S[f][0],br(S[f][0],sym[s])))
    assert rd(0x80071028,4)==bytes.fromhex('1C9E335C');H.append((0x80071028,br(0x80071028,sym['s_both'])))
    # name of the temporary save file: '!' instead of '~', so that a file named after it sorts before old copies
    for a,o,n in((0x800DC6FC,'2C00007E',0x2C000021),(0x800DC70C,'3800007E',0x38000021),(0x800DCB9C,'2C00007E',0x2C000021)):
        assert rd(a,4)==bytes.fromhex(o),hex(a);H.append((a,n))
    return out,H
if __name__=='__main__':
    o,H=build();print(len(o),'words +',len(H),'hooks',[(hex(a),hex(w)) for a,w in H])
