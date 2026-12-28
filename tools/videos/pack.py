import struct,sys,os,subprocess
from enc import *
from avi import parse
DATA=0xA000
def module(frames,tot,size,first,binf='hd.bin'):
    m=bytearray(open(binf,'rb').read());assert m[4:8]==b'HDP1' and len(m)<=DATA
    m[32:72]=struct.pack('>10I',frames,30,1,tot,W,H,RING,size,0,max(RING//2,first+0x8000&~0x7FFF));return bytes(m)+bytes(DATA-len(m))
def pack(n,q,dst,rate=14000,buf=3500,check=True):
    seq,fresh,m=encode(n,q,rate,buf);P=pictures(m);assert len(P)==len(seq),(len(P),len(seq))
    if check:
        with open('@WORK@/hd_pics.bin','wb') as f:
            for x in P:f.write(struct.pack('<I',len(x))+x)
        r=subprocess.run(f'ffmpeg -v error -y -idct simple -i {m} -f rawvideo -pix_fmt yuv420p - | ./chk @WORK@/hd_pics.bin /dev/stdin',shell=True,capture_output=True,text=True);print('  ',r.stdout.strip(),r.stderr.strip());assert r.returncode==0 and ' 0 differ' in r.stdout
        up,dn=[float(x) for x in __import__('re').search(r'up ([\d.]+) down ([\d.]+)',r.stdout).groups()];assert up<=63 and dn<=62.5
    i,A,V,o=parse(SRC[n]);assert len(V)==len(fresh);tot=sum(map(len,A));assert tot==i['a'][9]
    out=bytearray(DATA);big=0;assert i['v'][7]==30 and i['v'][6]==1
    it=iter(P)
    for k,f in enumerate(fresh):
        v=next(it) if f else bytes(32);a=A[k] if k<len(A) else b''
        v+=bytes(-len(v)%32);r=v+a;r+=bytes(-len(r)%32);z=32+len(r);big=max(big,z);assert z<=RING*3//4
        room=RING-(len(out)-DATA)%RING
        if z>room:out+=struct.pack('>8I',room,0,0,0xFFFFFFFF,0,0,0,0)+bytes(room-32)
        out+=struct.pack('>8I',z,len(a),len(v),k,0,0,0,0)+r
    first=struct.unpack('>I',out[DATA:DATA+4])[0];assert first<=RING*3//4
    out[:DATA]=module(len(fresh),tot,len(out)-DATA,first)
    os.makedirs(os.path.dirname(dst),exist_ok=True);open(dst,'wb').write(out)
    print(n,'q',q,'frames',len(fresh),'coded',len(P),'file',round(len(out)/1e6,2),'MB, original',round(os.path.getsize(SRC[n])/1e6,2),'MB, per second',round(len(out)/len(fresh)*30/1e6,2),'MB, largest record',big,flush=True)
if __name__=='__main__':
    for n in sys.argv[3:]:pack(n,sys.argv[1],sys.argv[2]+'/'+n+'.hd')
