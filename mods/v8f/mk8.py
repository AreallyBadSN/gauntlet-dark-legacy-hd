import os,sys,re,subprocess
sys.path.insert(0,'@ROOT@/v8f');os.chdir('@ROOT@/v8f')
CC=['clang','--target=powerpc-none-eabi','-mcpu=750','-Os','-ffreestanding','-fno-pic','-fno-builtin','-fno-jump-tables','-fomit-frame-pointer','-Wall']
subprocess.run(CC+['-c','bg.c','-o','bg.o'],check=True);subprocess.run(['clang','--target=powerpc-none-eabi','-mcpu=750','-c','stubs.S','-o','stubs.o'],check=True)
import link
src='@WORK@/out/dolphin_v7a/GUNE5D.ini'
raw=open(src,'rb').read();nl=b'\r\n' if b'\r\n' in raw else b'\n';t=raw.decode().replace('\r\n','\n')
o,H=link.build()
eng='$Save Without Pausing (Rev. 1)\n'+'\n'.join(f'04{a&0xffffff:06X} {w:08X}' for a,w in o+H)+'\n'
auto='$Auto-Save in the Tower\n04002F3C 00000001\n'
i=t.index('$Auto-Save in the Tower\n');j=re.search(r'^\$',t[i+1:],re.M).start()+i+1
t=t[:i]+auto+eng+t[j:]
k=t.index('[ActionReplay_Enabled]\n')
assert '$Auto-Save in the Tower\n' in t[k:]
t=t[:k]+t[k:].replace('$Auto-Save in the Tower\n','$Auto-Save in the Tower\n$Save Without Pausing (Rev. 1)\n',1)
# no address may be written by two different codes with different values (looks excepted)
sec=t[:k];w={};cur=None
for l in sec.split('\n'):
    if l.startswith('$'):cur=l
    m=re.match(r'^04([0-9A-F]{6}) ([0-9A-F]{8})$',l)
    if m and not cur.startswith(('$$60',)):
        assert w.setdefault(m[1],(m[2],cur))[0]==m[2],(l,w[m[1]],cur)
out=sys.argv[1];os.makedirs(os.path.dirname(out),exist_ok=True);open(out,'wb').write(t.encode().replace(b'\n',nl));print(out,len(o),'+',len(H),'lines',len(t))
