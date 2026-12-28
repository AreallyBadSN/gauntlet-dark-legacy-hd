# read a Gauntlet objects.ngc into indexed triangles and write it again
import struct,numpy as np
class Obj: pass
BAD=[]
def rd_file(p):
    m=open(p,'rb').read();v=struct.unpack_from('<I',m,0x44)[0];assert v<20000,'big endian file'
    H=struct.unpack_from('<20I',m,0x40);nobj,ntex,ndef,nt2,objs,texs,defs,tdefs,subs,geom=H[1:11];out=[]
    names={}
    for k in range(ndef):
        o=defs+24*k;names[struct.unpack_from('<h',m,o+20)[0]]=m[o:o+16].split(b'\0')[0].decode('latin1')
    for i in range(nobj):
        o=objs+64*i;inv,rad,fl,cnt,qwc,tex,lm,lod,sub,data,vc,tc,idn,od=struct.unpack_from('<ffIiHHHhIIiiiI',m,o)
        O=Obj();O.i=i;O.name=names.get(i,'?');O.rad=rad;O.inv=inv;O.flags=fl;O.vc=vc;O.tc=tc;O.data=data;O.subs=[]
        S=[(qwc,tex,lm,lod)]+[struct.unpack_from('<HHHh',m,sub+8*k) for k in range(cnt-1)];S=S[:max(cnt,0)]
        off=data
        for s in S:
            try:O.subs.append((s,strips(m,off)))
            except Exception:BAD.append((p,i,O.name))
            off+=16*s[0]
        out.append(O)
    return m,H,out
def strips(m,data):
    """list of packets: header words, positions (int), normals (int 15 bit), kicks, uv (int), second colour set"""
    d=lambda i:struct.unpack_from('<I',m,data+4*i)[0];out=[];idx=2;end=((d(0)&0xffff)+1)*4
    while idx<end:
        if d(idx)==0:break
        h=[d(idx+k) for k in range(6)];cnt=h[1];pos=data+4*(idx+6);idx+=5;pf=h[5]>>24
        if pf==0x69:idx+=(((cnt+1)*0x30+0x1f)>>5)+1;t='<i2'
        elif pf==0x6a:idx+=(((cnt+1)*0x18+0x1f)>>5)+1;t='i1'
        else:idx+=(cnt+1)*3+1;t='<i4'
        P=np.frombuffer(m,t,(cnt+1)*3,pos).reshape(-1,3).astype(int);step=(((cnt<<4)+0x1f)>>5)+1;nh=d(idx)
        N=np.frombuffer(m,'<u2',cnt,data+4*(idx+1)).astype(int);nx=idx+step;c2=None
        if (d(nx)&0xfff)==3:c2=np.frombuffer(m,'<u2',cnt,data+4*(nx+1)).astype(int);nx+=step
        ch=d(nx);cf=ch>>24;col=data+4*(nx+1)
        if cf==0x6d:T=np.frombuffer(m,'<u2',cnt*4,col).reshape(-1,4);nx+=cnt*2+1
        elif cf==0x66:T=np.frombuffer(m,'u1',cnt*2,col).reshape(-1,2);nx+=step
        else:T=np.frombuffer(m,'<u2',cnt*2,col).reshape(-1,2);nx+=cnt+1
        tr=d(nx);idx=nx+1
        out.append(dict(h=h,cnt=cnt,pf=pf,P=P[:cnt],extra=P[cnt],N=N&0x7fff,K=N>>15,nh=nh,c2=c2,cf=cf,ch=ch,T=T.astype(int),tr=tr,flat=struct.unpack('<f',struct.pack('<I',h[3]))[0]==1.0))
    return out
def tris(pk):
    """triangles of a packet in the winding that the game shows, as vertex numbers"""
    K=pk['K'];n=pk['cnt'];out=[];start=0
    S=[]
    for j in range(n):
        if K[j] and j-start>1:S.append((start,j));start=j-1
    S.append((start,n))
    for a,b in S:
        if b-a<3:continue
        # cull byte of the first vertex: flat toggles before every store
        c=(pk['flat']+(a+1))&1
        for k in range(a,b-2):
            t=(k,k+1,k+2) if ((k-a)&1)==0 else (k+1,k,k+2)
            out.append(t if c else (t[1],t[0],t[2]))
    return out
def nrm(N):
    N=np.asarray(N);return np.stack([(N&31)-15,((N>>5)&31)-15,((N>>10)&31)-15],-1)/15.
