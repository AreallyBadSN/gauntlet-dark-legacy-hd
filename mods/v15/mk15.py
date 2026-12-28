# mk15.py <out.ini> : version 15 = version 14 + a faster drawing loop. Needs ../v14/f/GUNE5D.ini
import os,sys,re,struct,subprocess
HERE='@ROOT@/v15';os.chdir(HERE);sys.path.insert(0,'@ROOT@/dol')
from gdis import S,rd
src=open('@ROOT@/v14/mk14.py').read();exec(src[src.index('bl=lambda'):src.index('raw=open(')].replace("'-Os'","'-O2'").replace("f.endswith('.S')",""))
raw=open(os.environ.get('BASEINI','@ROOT@/v14/f/GUNE5D.ini'),'rb').read();nl=b'\r\n' if b'\r\n' in raw else b'\n';t=raw.decode().replace('\r\n','\n')
used={int(x,16)|0x80000000 for x in re.findall(r'^04([0-9A-F]{6}) ',t,re.M)}
F,s=piece('fast',['fast.c','faststub.S'],0x8010C91C,0x8010D3D0,dict(an_vtx=0x800E1804,back_done=0x800C5490,back_old=0x800C5488))
orig(0x800C4D14,'48000774');F.append((0x800C4D14,br(0x800C4D14,s['t_fast'])))
a=S['pbDrawVerts'][0];orig(a,'7C0802A6');F.append((a,br(a,s['draw'])))
ad=[x for x,_ in F];assert len(set(ad))==len(ad) and not used&set(ad),[hex(x) for x in used&set(ad)]
sec=lambda name,L:name+'\n'+''.join('04%06X %08X\n'%(x&0xffffff,w) for x,w in L)
N2='$Faster Drawing (Rev. 1)'
e='[ActionReplay_Enabled]\n';assert t.count(e)==1;t=t.replace(e,sec(N2,F)+e+N2+'\n')
out=sys.argv[1];os.makedirs(os.path.dirname(os.path.abspath(out)),exist_ok=True);open(out,'wb').write(t.encode().replace(b'\n',nl))
print(len(F),'new lines,',len(re.findall(r'^04',t,re.M)),'in all;',{k:hex(v) for k,v in s.items()},os.path.getsize(out),'bytes')
