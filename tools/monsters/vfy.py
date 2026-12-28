# vfy.py <image>: reads the file table of a disc image and compares every file with the original disc files, the smoother heroes and the new monsters
import struct,sys,os,hashlib,collections
def table(p):
    f=open(p,'rb');f.seek(0x424);fo,fn=struct.unpack('>II',f.read(8));f.seek(fo);b=f.read(fn);n=struct.unpack('>I',b[8:12])[0];s=b[12*n:];i=1;path=[];ends=[];R={}
    while i<n:
        while ends and i>=ends[-1]:ends.pop();path.pop()
        t,a,c=struct.unpack('>III',b[12*i:12*i+12]);nm=s[t&0xffffff:].split(b'\0')[0].decode()
        if t>>24:path.append(nm);ends.append(c)
        else:R['/'.join(path+[nm])]=(a,c)
        i+=1
    return f,R
def read(f,e):f.seek(e[0]);return f.read(e[1])
f,R=table(sys.argv[1]);g,Q=table('@ROOT@/run/iso/hd2.iso');h,H=table('@ROOT@/run/iso/hero_test2.iso');c=collections.Counter();bad=[];size=os.path.getsize(sys.argv[1])
assert set(R)==set(Q)==set(H)
for k,e in R.items():
    d=read(f,e)
    if e[0]+e[1]>size or len(d)!=e[1]:bad.append((k,'behind the end'));continue
    if d==read(g,Q[k]):c['original']+=1
    elif d==read(h,H[k]):c['smoother hero']+=1
    else:
        p='@ROOT@/mon/final/'+k.replace('Gauntlet/MONSTERS/','')
        if k.startswith('Gauntlet/MONSTERS/') and os.path.exists(p) and open(p,'rb').read()==d:c['new monster']+=1
        else:bad.append((k,e))
f.seek(0);g.seek(0);same=f.read(0x2440)==g.read(0x2440)
print(dict(c),'wrong',bad[:5],len(bad),'header the same',same,'size',size)
