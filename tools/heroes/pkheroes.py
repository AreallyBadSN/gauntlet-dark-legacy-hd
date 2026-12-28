# makes heroes.dat + heroes.txt for the disc image with the HD videos: the new models go behind the end of the image, only their entries in the file table change
import struct,json,os,sys,hashlib
ISO='@ROOT@/run/iso/hd2.iso';O='@ROOT@/v16/out/';D=sys.argv[1];os.makedirs(D,exist_ok=True)
f=open(ISO,'rb');f.seek(0,2);end=f.tell();assert end==1273384960 and end%2048==0;f.seek(0x424);fo,fn=struct.unpack('>II',f.read(8));f.seek(fo);b=f.read(fn);n=struct.unpack('>I',b[8:12])[0];s=b[12*n:]
i=1;path=[];ends=[];R=[]
# save states remember where the first set of heroes was: every model stays at its old place; the few that got bigger go to the end, and the old one stays there
OLD=[l.split() for l in open('@ROOT@/v15/ship/data/heroes.txt') if l.startswith('file')];OLD={int(p[1]):(int(p[4]),int(p[5])) for p in OLD}
blob=bytearray(open('@ROOT@/v15/ship/data/heroes.dat','rb').read());moved=0
while i<n:
    while ends and i>=ends[-1]:ends.pop();path.pop()
    t,a,c=struct.unpack('>III',b[12*i:12*i+12]);nm=s[t&0xffffff:].split(b'\0')[0].decode()
    if t>>24:path.append(nm);ends.append(c)
    else:
        p='/'.join(path+[nm]);q=O+p.replace('Gauntlet/PLAYERS/','')
        if p.startswith('Gauntlet/PLAYERS/') and nm.lower()=='objects.ngc' and os.path.exists(q):
            x=open(q,'rb').read();assert len(x)<=0xB800
            o,ol=OLD[fo+12*i+4];slot=(ol+2047)//2048*2048
            if len(x)<=slot:blob[o-end:o-end+slot]=x+bytes(slot-len(x));R.append((fo+12*i+4,a,c,o,len(x),p))
            else:moved+=1;R.append((fo+12*i+4,a,c,end+len(blob),len(x),p));blob+=x+bytes(-len(x)%2048)
    i+=1
assert len(R)==412
open(D+'/heroes.dat','wb').write(blob)
L=['size %d'%end,'data %d %s'%(len(blob),hashlib.sha256(blob).hexdigest()),'table %d %d'%(fo,fn)]+['file %d %d %d %d %d'%r[:5] for r in R]
open(D+'/heroes.txt','w',newline='').write('\r\n'.join(L)+'\r\n');print(moved,'at a new place;',len(R),'files',len(blob),'bytes, table at',hex(fo),fn,'new size of the image',end+len(blob))
