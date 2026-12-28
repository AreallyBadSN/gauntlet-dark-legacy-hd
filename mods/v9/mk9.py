import os,sys,re,subprocess
sys.path.insert(0,'@ROOT@/v9');os.chdir('@ROOT@/v9')
CC=['clang','--target=powerpc-none-eabi','-mcpu=750','-Os','-ffp-contract=fast','-fno-math-errno','-ffreestanding','-fno-pic','-fno-builtin','-fno-jump-tables','-fomit-frame-pointer','-Wall','-Wno-unused']+os.environ.get('DEF','').split()
subprocess.run(CC+['-c','an.c','-o','an.o'],check=True);subprocess.run(['clang','--target=powerpc-none-eabi','-mcpu=750','-c','stubs.S','-o','stubs.o'],check=True)
import link
src='@WORK@/out/dolphin_v8/GUNE5D.ini'
raw=open(src,'rb').read();nl=b'\r\n' if b'\r\n' in raw else b'\n';t=raw.decode().replace('\r\n','\n')
o,H=link.build()
eng='$Smoother Animations (Rev. 1)\n'+'\n'.join(f'04{a&0xffffff:06X} {w:08X}' for a,w in o+H)+'\n'
i=t.index('$Smooth 60 FPS v3 (Rev. 1)\n');j=re.search(r'^\$',t[i+1:],re.M).start()+i+1
t=t[:j]+eng+t[j:]
k=t.index('[ActionReplay_Enabled]\n')
t=t[:k]+t[k:].replace('$Smooth 60 FPS v3 (Rev. 1)\n','$Smooth 60 FPS v3 (Rev. 1)\n$Smoother Animations (Rev. 1)\n',1)
assert t.count('$Smoother Animations (Rev. 1)\n')==2
w={};cur=None
for l in t[:k].split('\n'):
    if l.startswith('$'):cur=l
    m=re.match(r'^04([0-9A-F]{6}) ([0-9A-F]{8})$',l)
    if m and not cur.startswith(('$$60',)):assert w.setdefault(m[1],(m[2],cur))[0]==m[2],(l,w[m[1]],cur)
out=sys.argv[1];os.makedirs(os.path.dirname(out),exist_ok=True);open(out,'wb').write(t.encode().replace(b'\n',nl));print(out,len(o),'+',len(H),'lines',len(t))
