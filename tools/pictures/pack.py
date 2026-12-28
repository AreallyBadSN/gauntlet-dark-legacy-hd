# packs the finished pictures into zip files of at most 24 MB for the install script
import os,sys,zipfile,hashlib,json
O='@ROOT@/tx/out/';P=sys.argv[1];MAX=24_000_000;os.makedirs(P,exist_ok=True)
F=[(d+'/'+f,O+g+'/'+f) for g,d in(('shop','!Sharper shop'),('menus','!Sharper menus'),('levels','!Sharper levels'),('maps3','!Sharper loading screens'),('rest','~More sharp pictures')) if os.path.isdir(O+g) for f in sorted(os.listdir(O+g)) if f.endswith('.dds')]
L=[];k=0;z=None;size=0
def close():
    global z
    if z:z.close();p=P+'/pic%03d.zip'%(k-1);L.append('pack pic%03d.zip %s %d %d'%(k-1,hashlib.sha256(open(p,'rb').read()).hexdigest(),cnt,raw));assert os.path.getsize(p)<=25_000_000,p
for name,src in F:
    n=os.path.getsize(src)
    if z is None or used+n>MAX:
        close();z=zipfile.ZipFile(P+'/pic%03d.zip'%k,'w',zipfile.ZIP_DEFLATED,compresslevel=6);k+=1;used=cnt=raw=0
    z.write(src,name);used+=z.getinfo(name).compress_size+300;cnt+=1;raw+=n
close();open(P+'/files.txt','w').write('\r\n'.join(L)+'\r\n');print(len(F),'pictures',len(L),'packs',round(sum(os.path.getsize(P+'/'+f) for f in os.listdir(P))/1e6),'MB')
