# the new form of a monster: all poses of one kind share one list of strips; a pose only holds its points (place and normal, 12 bytes each).
# drawn by idx.S / idx.c in the game. Everything that isn't converted stays in the old form.
import sys,os,math,struct,collections;sys.path.insert(0,'@ROOT@/mon')
import numpy as np
import mons
from mons import *
import strips
MAGIC=0x47444C50;MAXP=460
def points_of(r):
    """corner -> point number: corners at the same place with the same normal in every pose are one point"""
    rep=collections.defaultdict(list);pid=np.zeros(r.F.shape,int);src=[]
    for i,f in enumerate(r.F):
        for c in range(3):
            v=int(f[c]);n=r.N[:,i,c]
            for k in rep[v]:
                if np.abs(r.N[:,src[k][1],src[k][2]]-n).max()<.02:pid[i,c]=k;break
            else:rep[v].append(len(src));pid[i,c]=len(src);src.append((v,i,c))
    return pid,src
def count(r):
    """number of points without writing anything"""
    return len(points_of(r)[1])
def kind_block(r,a,pid,tries=1):
    o=a.L[0];subs=[];nv=0
    for k in range(len(o.subs)):
        C={};L=[];T=[]
        for i in np.where(r.S==k)[0]:
            t=[]
            for c in range(3):
                uv=tuple(int(x) for x in np.floor(r.T[i][c]+.5));key=(int(pid[i,c]),uv)
                if key not in C:C[key]=len(L);L.append(key)
                t.append(C[key])
            T.append(tuple(t))
        big=any(u>255 or v>255 for _,(u,v) in L);b=b''
        for s,odd in strips.best(T,tries):
            ids=list(s) if odd else [s[0]]+list(s)                 # every strip shows the same side
            b+=struct.pack('>H',len(ids));nv+=len(ids);e=b''
            for x in ids:p,(u,v)=L[x];e+=struct.pack('>HHH',p,u,v) if big else struct.pack('>HBB',p,u,v)
            b+=e
        b+=b'\0\0';subs.append((big,b+b'\0'*(-len(b)%4)))
    n=len(subs);head=struct.pack('>HH',0,n);at=4+4*n
    for big,b in subs:head+=struct.pack('>I',at|(1 if big else 0));at+=len(b)
    B=head+b''.join(b for _,b in subs);return B+b'\0'*(-len(B)%16),nv
def pose_points(r,src):
    """x, y, z, normal: six shorts in 1/128"""
    v=np.array([s[0] for s in src]);P=np.rint(r.V[:,v]*U);n=unit(np.stack([r.N[:,i,c] for _,i,c in src],1));A=np.concatenate([P,np.rint(n*128)],2);assert np.abs(A).max()<32768
    A=np.ascontiguousarray(A.astype('>i2')).view(np.uint8).reshape(len(r.V),-1);return np.pad(A,((0,0),(0,-A.shape[1]%16)))
def size_of(r,a,pid,src):
    return len(kind_block(r,a,pid)[0])+len(a.L)*((16+12*len(src)+15)//16*16+16*(len(a.L[0].subs)-1))
def rebuild(m,H,O,new):
    b=bytearray(m);geom=H[10];after=min(x for x in H[5:15] if x>geom);G=bytearray();kinds={}
    for o in O:
        if not o.subs:continue
        old=o.data;sp=struct.unpack_from('<I',m,H[5]+64*o.i+24)[0];x=new.get(o.i)
        if x is None:
            at=geom+len(G);struct.pack_into('<I',b,H[5]+64*o.i+28,at);G+=m[old:old+16*sum(s[0] for s,_ in o.subs)];continue
        if x['kind'] not in kinds:kinds[x['kind']]=len(G);G+=x['block']
        at=len(G);struct.pack_into('<I',b,H[5]+64*o.i+28,geom+at);kb=kinds[x['kind']]
        for k in range(len(o.subs)):
            off=(kb-len(G))>>4;assert -(1<<23)<=off<(1<<23) and (kb-len(G))&15==0 and k<256
            hd=struct.pack('<I',0x60000000)+struct.pack('>II',MAGIC,0)+struct.pack('>I',(off&0xffffff)<<8|k);d=hd+(x['pts'] if k==0 else b'');assert len(d)%16==0
            struct.pack_into('<H',b,H[5]+64*o.i+16 if k==0 else sp+8*(k-1),len(d)//16);G+=d
        struct.pack_into('<ff',b,H[5]+64*o.i,1/x['rad'] if o.inv else 0,x['rad']);struct.pack_into('<ii',b,H[5]+64*o.i+32,x['vc'],x['tc'])
    while (geom+len(G)-after)&15:G+=b'\0'
    d=len(G)-(after-geom)
    for k in range(5,15):
        if H[k]>geom:struct.pack_into('<I',b,0x40+4*k,H[k]+d)
    return bytes(b[:geom])+bytes(G)+bytes(b[after:])
TOL=float(os.environ.get('TOL','.015'));CAP=int(os.environ.get('CAP','900'));SECOND=1.6
# a file may get bigger only where the level has plenty of memory left (free memory per level measured with three heroes, 2.3 MB at least)
BUDGET={'CHIMERA':2.4,'SKORNE1':1.6,'SKORNE2':1.6,'PBOSS':1.6,'LICH':2.5,'GARM':2.5,'YETI':4,'DEATH':2,'GRM':1.5,'GOLEM':1.5,'GENERAL':2,'GAR':2,'GAR_EAGL':2,'GAR_LION':2,'GAR_SERP':2,
        'HAN':1.5,'RAT':1.5,'DOG':1.5,'WOL':1.5,'SPI':1.5,'SNA':1.5,'SCO':1.5,'MAG':1.5,'ACI':1.5}
def finest(a,t0):
    """as round as wanted, as long as the points fit into the list of the game and the number of triangles stays below the limit"""
    if os.environ.get('IDENT'):
        pid,src=points_of(a);return (a,pid,src,0) if len(src)<=MAXP else None
    t=t0;lim=max(CAP,int(1.3*len(a.F)))
    while 1:
        r=refine(a,t,a.flat,SECOND)
        if len(r.F)<=lim:
            pid,src=points_of(r)
            if len(src)<=MAXP:return r,pid,src,t
        if r is a:return None
        t*=1.12
        if t>1:return None
def convert(path,out=None,budget=None,log=None,tol=None):
    k=path.split('/MONSTERS/')[-1].split('/')[0];budget=budget or (1.0 if os.environ.get('SAME') else BUDGET.get(k,1.0))
    m,H,O=rd_file(path);g=groups(O);A=[];old=0;tol=tol or TOL
    for L in g:
        if not wanted(L):continue
        a=load(L)
        far=np.abs(a.V).max((1,2))>=250 if len(a.F) else np.ones(1,bool);a.V=np.clip(a.V,-255.9,255.9)      # an arrow that was shot is hidden far away
        if len(a.F) and far.mean()<.2:a.old=sum(16*s[0] for s,_ in L[0].subs)*len(L);A.append(prepare(a));old+=a.old      # places are shorts now
    if not A:return None
    for a in A:a.flat={}
    t=tol;keep=[]
    for a in A:
        a.t=t
        for turn in range(3):
            x=finest(a,a.t)
            if x is None:break
            a.r,a.pid,a.src,a.t=x
            if os.environ.get('IDENT'):break
            f=flatten(a,a.t,SECOND,start=a.flat)
            if f==a.flat:break
            a.flat=f
        if hasattr(a,'look'):del a.look                                     # that is a lot of memory
        if x is None:continue
        keep.append(a)
    # enough room? otherwise a little coarser
    def total():
        z=0
        for a in keep:a.size=size_of(a.r,a,a.pid,a.src);z+=a.size
        return z
    ok=sum(a.old for a in keep)
    while total()>ok*budget:
        for a in keep:
            x=finest(a,a.t*1.1)
            if x:a.r,a.pid,a.src,a.t=x
    new={};st=[0,0,0,0,0]
    for n,a in enumerate(keep):
        blk,nv=kind_block(a.r,a,a.pid,16);blk=struct.pack('>H',len(a.src))+blk[2:];pts=pose_points(a.r,a.src);R=np.sqrt(dot(a.r.V,a.r.V)).max(1);R0=np.sqrt(dot(a.V,a.V)).max(1);np_=len(a.L);a.nv=nv
        st[0]+=np_;st[1]+=np_*a.L[0].tc;st[2]+=np_*len(a.r.F);st[3]+=np_*sum(p['cnt'] for _,l in a.L[0].subs for p in l);st[4]+=np_*nv
        for p,o in enumerate(a.L):new[o.i]=dict(kind=n,block=blk,pts=pts[p].tobytes(),rad=o.rad*max(1,R[p]/max(R0[p],1e-6)),vc=len(a.src),tc=len(a.r.F))
    x=rebuild(m,H,O,new)
    if log is not None:log[:]=keep
    if out:os.makedirs(os.path.dirname(out),exist_ok=True);open(out,'wb').write(x)
    z=max(st[0],1);return dict(old=len(m),new=len(x),poses=st[0],tri=(round(st[1]/z),round(st[2]/z)),sent=(round(st[3]/z),round(st[4]/z)),kinds=len(keep),left=len(A)-len(keep),tol=(round(min(a.t for a in keep),3),round(max(a.t for a in keep),3)) if keep else 0,points=max((len(a.src) for a in keep),default=0),flat=sum(len(a.flat) for a in keep))
def read_new(path):
    """the other way round, for the check: poses in the new form as faces"""
    m=open(path,'rb').read();H=struct.unpack_from('<20I',m,0x40);out=[]
    for i in range(H[1]):
        o=H[5]+64*i;cnt=struct.unpack_from('<i',m,o+12)[0];data=struct.unpack_from('<I',m,o+28)[0]
        if cnt<=0 or struct.unpack_from('>I',m,data+4)[0]!=MAGIC:continue
        w=struct.unpack_from('>I',m,data+12)[0];off=(w>>8)-(1<<24 if w>>31 else 0);kb=data+16*off;np_,ns=struct.unpack_from('>HH',m,kb);assert ns==cnt
        P=np.frombuffer(m,'>i2',np_*6,data+16).reshape(-1,6)/U;N=P[:,3:];P=P[:,:3];F=[];S=[];T=[]
        for k in range(ns):
            q=kb+struct.unpack_from('>I',m,kb+4+4*k)[0];big=q&1;q&=~1
            while 1:
                n=struct.unpack_from('>H',m,q)[0];q+=2
                if not n:break
                E=[struct.unpack_from('>HHH' if big else '>HBB',m,q+j*(6 if big else 4)) for j in range(n)];q+=n*(6 if big else 4)
                for j in range(n-2):
                    x=(E[j],E[j+1],E[j+2]);x=(x[1],x[0],x[2]) if j%2==0 else x
                    if len({y[0] for y in x})==3:F.append([y[0] for y in x]);T.append([y[1:] for y in x]);S.append(k)
        out.append((i,P,N,np.array(F),np.array(T),np.array(S)))
    return out
if __name__=='__main__':
    import time
    R='@ROOT@/run/game8/files/Gauntlet/MONSTERS/'
    for k in sys.argv[1].split(','):
        t=time.time();x=convert(R+k+'/objects.ngc','@ROOT@/mon/out/'+k+'/objects.ngc');print(k,x,'%.0f s'%(time.time()-t),flush=True)
