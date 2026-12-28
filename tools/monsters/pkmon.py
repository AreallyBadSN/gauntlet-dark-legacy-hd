# makes the package for his PC: the converted monsters in zip files + monsters.txt (where each one's entry in the file table of the disc image is)
import struct,os,sys,hashlib,zipfile
ISO='@ROOT@/run/iso/hero_test2.iso';O=os.environ.get('OUT','@ROOT@/mon/final/');D=sys.argv[1];os.makedirs(D,exist_ok=True)
f=open(ISO,'rb');f.seek(0x424);fo,fn=struct.unpack('>II',f.read(8));f.seek(fo);b=f.read(fn);n=struct.unpack('>I',b[8:12])[0];s=b[12*n:]
i=1;path=[];ends=[];R=[];rel=0
while i<n:
    while ends and i>=ends[-1]:ends.pop();path.pop()
    t,a,c=struct.unpack('>III',b[12*i:12*i+12]);nm=s[t&0xffffff:].split(b'\0')[0].decode()
    if t>>24:path.append(nm);ends.append(c)
    else:
        p='/'.join(path+[nm]);q=O+p.replace('Gauntlet/MONSTERS/','')
        if p.startswith('Gauntlet/MONSTERS/') and nm.lower()=='objects.ngc' and os.path.exists(q):
            x=open(q,'rb').read();f.seek(a);assert f.read(c)==open('@ROOT@/run/game8/files/'+p,'rb').read(),p
            R.append((fo+12*i+4,a,c,rel,len(x),p.replace('Gauntlet/MONSTERS/','').replace('/objects.ngc','').replace('/','_')+'.ngc',hashlib.sha256(x).hexdigest(),x));rel+=(len(x)+2047)//2048*2048
    i+=1
L=['table %d %d'%(fo,fn),'data %d'%rel];z=None;k=0;used=0;P=[]
def close():
    if z:z.close();p=D+'/monsters%d.zip'%k;P.append('pack monsters%d.zip %s'%(k,hashlib.sha256(open(p,'rb').read()).hexdigest()));assert os.path.getsize(p)<25_000_000,(p,os.path.getsize(p))
for r in R:
    import zlib
    m=len(zlib.compress(r[7],6))
    if z is None or used+m>23_500_000:
        close();k+=1;z=zipfile.ZipFile(D+'/monsters%d.zip'%k,'w',zipfile.ZIP_DEFLATED,compresslevel=9);used=0
    z.writestr(zipfile.ZipInfo(r[5],(2026,12,26,0,0,0)),r[7],zipfile.ZIP_DEFLATED,9);used+=m
    L.append('file %d %d %d %d %d %s %s monsters%d.zip'%(r[0],r[1],r[2],r[3],r[4],r[5],r[6],k))
close();open(D+'/monsters.txt','w',newline='').write('\r\n'.join(L+P)+'\r\n');print(len(R),'files',rel,'bytes behind the image,',k,'packs',sum(os.path.getsize(D+'/monsters%d.zip'%(j+1)) for j in range(k)))
