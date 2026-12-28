# rounder monsters. A monster is stored as hundreds of finished poses. All poses of one kind are built the same way, so every pose gets the same new
# triangles: the original corner points stay, edges that bend get a new point in the middle (curved subdivision, as for the heroes).
# The original files use many short strips; the new ones use few long ones. That saves about 30 %, and exactly this space is used for the new triangles:
# no file gets bigger, so the game needs no more memory and no more time.
import sys,os,math,struct,collections,hashlib;sys.path.insert(0,'@ROOT@/v16')
import numpy as np,cover
from mesh import rd_file,tris
from smooth import strip,rebuild,WEAP
U=128.
unit=lambda v:v/np.maximum(np.sqrt((v*v).sum(-1,keepdims=True)),1e-9)
dot=lambda a,b:(a*b).sum(-1)
def pack(n):q=np.clip(np.rint(n*15)+15,0,30).astype(int);return q[...,0]|q[...,1]<<5|q[...,2]<<10
def unpack(N):return np.stack([(N&31)-15,((N>>5)&31)-15,((N>>10)&31)-15],-1)/15.
SKIP=('SHADOW','GEN_','GLOW','BLOB','STINK','FX','RING','BEAM','EXPL','EX17','PLANE','FIRE','CFX','POOL_')   # POOL_: the slime in the tub of the level (K5). A rounder rim came through the planks
class G:pass
def groups(O):
    g=collections.OrderedDict()
    for o in O:
        if not o.subs:continue
        s=hashlib.md5()
        for sb,l in o.subs:
            s.update(repr(sb[1:3]).encode())
            for x in l:s.update(repr((x['cnt'],x['K'].tolist(),x['T'].tolist(),x['cf'],x['flat'],x['c2'] is None)).encode())
        g.setdefault(s.hexdigest(),[]).append(o)
    return list(g.values())
def load(L):
    """all poses of one kind at once: P[pose,point], corner ids that are the same in every pose, faces"""
    a=G();a.L=L;o=L[0];a.pk=[(k,j) for k,(s,l) in enumerate(o.subs) for j in range(len(l))]
    P=np.stack([np.concatenate([q.subs[k][1][j]['P'] for k,j in a.pk]) for q in L]);N=np.stack([np.concatenate([q.subs[k][1][j]['N'] for k,j in a.pk]) for q in L])
    T=np.concatenate([o.subs[k][1][j]['T'][:,:2] for k,j in a.pk]);ids={};a.id=np.zeros(P.shape[1],int);first=[]
    for i in range(P.shape[1]):
        key=P[:,i].tobytes()
        if key not in ids:ids[key]=len(ids);first.append(i)
        a.id[i]=ids[key]
    a.V=P[:,first].astype(float)/U;nf=unit(unpack(N));F=[];C=[];S=[];off=0
    for k,j in a.pk:
        pk=o.subs[k][1][j]
        for t in tris(pk):
            c=[off+x for x in t];f=[a.id[x] for x in c]
            if len(set(f))==3:F.append(f);C.append(c);S.append(k)
        off+=pk['cnt']
    a.F=np.array(F,int).reshape(-1,3);C=np.array(C,int).reshape(-1,3);a.S=np.array(S,int);a.Q=np.arange(len(F));a.N=nf[:,C] if len(C) else None;a.T=T[C].astype(float) if len(C) else None
    return a
def layers(F):
    """surfaces that are drawn from both sides hold every triangle twice; the faces of the back layer: they follow the front, whatever it does"""
    T=collections.defaultdict(list);D=collections.defaultdict(list);turn=lambda f:min((f[0],f[1],f[2]),(f[1],f[2],f[0]),(f[2],f[0],f[1]))
    for i,f in enumerate(F.tolist()):T[frozenset(f)].append(i);[D[(f[j],f[(j+1)%3])].append(i) for j in range(3)]
    twin={}
    for l in T.values():
        for i in l:
            for j in l:
                if i<j and i not in twin and j not in twin and turn(F[i].tolist())!=turn(F[j].tolist()):twin[i]=j;twin[j]=i
    if not twin:return set()
    front=set(i for i in range(len(F)) if i not in twin);back=set();todo=list(front);rest=sorted(twin)
    while 1:
        while todo:
            f=F[todo.pop()].tolist()
            for j in range(3):
                for k in D.get((f[(j+1)%3],f[j]),()):
                    if k in twin and k not in front and k not in back:front.add(k);back.add(twin[k]);todo.append(k)
        rest=[i for i in rest if i not in front and i not in back]
        if not rest:return back
        front.add(rest[0]);back.add(twin[rest[0]]);todo.append(rest[0])
def edges(F,back=()):
    E={}
    for i,f in enumerate(F):
        if i in back:continue
        for j in range(3):
            x,y=int(f[j]),int(f[(j+1)%3]);E.setdefault((min(x,y),max(x,y)),[]).append((i,j,x<y))
    return E
def fnormals(V,F):return -unit(np.cross(V[:,F[:,1]]-V[:,F[:,0]],V[:,F[:,2]]-V[:,F[:,0]]))
def classify(a,E,fn,crease,hard=95.,soft=WEAP):
    ch=math.cos(math.radians(hard));cs=math.cos(math.radians(soft));smooth={};op=collections.defaultdict(list);sq=set()
    if crease is None:
        for (x,y),l in E.items():
            if len(l)==1:op[x].append(y);op[y].append(x)
        c65=math.cos(math.radians(65))
        for v,l in op.items():
            if len(l)!=2 or np.median(dot(unit(a.V[:,v]-a.V[:,l[0]]),unit(a.V[:,l[1]]-a.V[:,v])))<c65:sq.add(v)
    for e,l in E.items():
        ok=len(l)==2 and l[0][2]!=l[1][2]
        if ok and crease is not None:ok=e not in crease
        elif ok:
            (i,j,_),(p,q,_)=l;v=a.F[i][j];n0,n1=a.N[:,i,j],a.N[:,i,(j+1)%3];m0,m1=a.N[:,p,q],a.N[:,p,(q+1)%3]
            if a.F[p][q]!=v:m0,m1=m1,m0
            f=dot(fn[:,i],fn[:,p]);w=(dot(n0,m0)>.97)&(dot(n1,m1)>.97)&(f>ch)
            if not(e[0] in sq or e[1] in sq):
                x=a.V[:,a.F[p][(q+2)%3]]-a.V[:,v];w=w|((f>cs)&(dot(x,fn[:,i])<=1e-4))
            ok=w.mean()>.6
        smooth[e]=bool(ok)
    return smooth
def renormal(a,E,smooth,fn):
    n=len(a.F)*3;par=list(range(n))
    def find(x):
        while par[x]!=x:par[x]=par[par[x]];x=par[x]
        return x
    for e,l in E.items():
        if smooth[e]:(i,j,_),(p,q,_)=l;par[find(3*i+j)]=find(3*p+(q+1)%3);par[find(3*i+(j+1)%3)]=find(3*p+q)
    g=collections.defaultdict(list)
    for c in range(n):g[find(c)].append(c)
    a.G=a.N.copy();a.N=a.N.copy()
    for l in g.values():
        if len(l)<2:continue
        N=a.N[:,[c//3 for c in l],[c%3 for c in l]];bad=dot(N[:,:1],N).min(1)<=.97
        if not bad.any():continue
        s=0
        for c in l:
            f=a.F[c//3];k=c%3;x=unit(a.V[:,f[(k+1)%3]]-a.V[:,f[k]]);y=unit(a.V[:,f[(k+2)%3]]-a.V[:,f[k]]);s=s+fn[:,c//3]*np.arccos(np.clip(dot(x,y),-1,1))[:,None]
        s=unit(s)
        for c in l:a.G[bad,c//3,c%3]=s[bad]
        # the light on the surface stays as the artists made it; only where they had drawn a sharp edge on a round body, both sides get the same normal
        fit=np.stack([dot(a.N[:,c//3,c%3],fn[:,c//3]) for c in l]).min(0)>.55
        ok=bad&fit
        for c in l:a.N[ok,c//3,c%3]=s[ok]
def points(a,E,smooth,fn,corner,flat,turn=65.,cap=.16,pointy=80.):
    """for every edge the way from its straight middle to the new point, in every pose: array [edge,pose,3]"""
    ct=math.cos(math.radians(turn));cr=collections.defaultdict(list);V=a.V;np_=len(V)
    for (x,y),l in E.items():
        if not smooth[(x,y)]:cr[x].append(y);cr[y].append(x)
    if corner is None:
        fan=collections.defaultdict(list);corner=set();cp=math.cos(math.radians(pointy))
        for i,f in enumerate(a.F):
            if i in a.back:continue
            for v in f:fan[int(v)].append(i)
        for v,l in fan.items():
            if not cr[v]:
                n=fn[:,l];s=unit(n.sum(1));
                if np.median(dot(s[:,None],n).min(1))<cp:corner.add(v)
    tan={}
    for v,l in cr.items():
        if len(l)==2:
            d1=unit(V[:,v]-V[:,l[0]]);d2=unit(V[:,l[1]]-V[:,v])
            if np.median(dot(d1,d2))>ct:t=unit(d1+d2);tan[(v,l[0])]=-t;tan[(v,l[1])]=t
    K=list(E);off=np.zeros((len(K),np_,3))
    for k,(x,y) in enumerate(K):
        l=E[(x,y)]
        if (x,y) in flat:continue
        d=V[:,y]-V[:,x];L=np.sqrt(dot(d,d));ok=L>1e-6
        if smooth[(x,y)]:
            i,j,_=l[0];na,nb=a.G[:,i,j],a.G[:,i,(j+1)%3]
            if a.F[i][j]!=x:na,nb=nb,na
            o=np.zeros((np_,3))
            if x not in corner:o-=dot(d,na)[:,None]*na/8
            if y not in corner:o+=dot(d,nb)[:,None]*nb/8
        else:
            if len(l)>2:continue
            u=d/np.maximum(L,1e-9)[:,None];ta=tan.get((x,y),u);tb=-tan.get((y,x),-u);o=(ta-tb)*L[:,None]/8
        q=np.sqrt(dot(o,o));h=L.copy()
        for i,j,_ in l:
            z=V[:,a.F[i][(j+2)%3]]-V[:,x];z=z-d*(dot(z,d)/np.maximum(L*L,1e-12))[:,None];h=np.minimum(h,1.6*np.sqrt(dot(z,z)))
        s=np.where(q>cap*h,cap*h/np.maximum(q,1e-9),1.);off[k]=o*(s*ok)[:,None]
    return K,off,corner
def split(a,E,K,off,smooth,cut):
    """cut the chosen edges; the same new faces in every pose"""
    r=G();r.L=a.L;V=[a.V];nv=a.V.shape[1];mid={};crease=set()
    if len(cut):
        for n,k in enumerate(cut):mid[K[k]]=nv+n
        x=np.array([K[k] for k in cut]);V.append((a.V[:,x[:,0]]+a.V[:,x[:,1]])/2+off[cut].transpose(1,0,2))
    r.V=np.concatenate(V,1)
    for e,s in smooth.items():
        if not s:
            if e in mid:crease|={(e[0],mid[e]),(e[1],mid[e])}
            else:crease.add(e)
    F=[];Nn=[];Gn=[];T=[];S=[];Q=[];med=np.median
    for i,f in enumerate(a.F):
        n=a.G[:,i];s=a.N[:,i];t=a.T[i];pt=[(int(f[k]),n[:,k],t[k],s[:,k]) for k in range(3)];mp=[]
        for k in range(3):
            x,y=int(f[k]),int(f[(k+1)%3]);e=(min(x,y),max(x,y))
            if e in mid:
                na,nb=n[:,k],n[:,(k+1)%3]
                if smooth[e]:d=a.V[:,y]-a.V[:,x];w=2*dot(d,na+nb)/np.maximum(dot(d,d),1e-9);z=unit(na+nb+2*unit(na+nb-w[:,None]*d))
                else:z=unit(na+nb)
                mp.append((mid[e],z,(t[k]+t[(k+1)%3])/2,unit(s[:,k]+s[:,(k+1)%3])))
            else:mp.append(None)
        c=sum(x is not None for x in mp)
        if c==0:out=[pt]
        elif c==3:out=[(pt[0],mp[0],mp[2]),(mp[0],pt[1],mp[1]),(mp[2],mp[1],pt[2]),(mp[0],mp[1],mp[2])]
        elif c==1:k=[x is not None for x in mp].index(True);out=[(pt[k],mp[k],pt[(k+2)%3]),(mp[k],pt[(k+1)%3],pt[(k+2)%3])]
        else:
            k=[x is None for x in mp].index(True);A,B,q=pt[k],pt[(k+1)%3],pt[(k+2)%3];x,y=mp[(k+1)%3],mp[(k+2)%3];out=[(y,x,q)]
            d1=r.V[:,A[0]]-r.V[:,x[0]];d2=r.V[:,B[0]]-r.V[:,y[0]];out+=[(A,B,x),(A,x,y)] if med(dot(d1,d1)-dot(d2,d2))<=0 else [(A,B,y),(B,x,y)]
        for z in out:F.append([q[0] for q in z]);Nn.append(np.stack([q[3] for q in z],1));Gn.append(np.stack([q[1] for q in z],1));T.append([q[2] for q in z]);S.append(a.S[i]);Q.append(a.Q[i])
    r.F=np.array(F);r.N=np.stack(Nn,1);r.G=np.stack(Gn,1);r.T=np.array(T);r.S=np.array(S);r.Q=np.array(Q);r.back={i for i,q in enumerate(Q) if q in a.hind};r.hind=a.hind;return r,crease
def prepare(a):
    if os.environ.get('IDENT'):a.E=edges(a.F);a.G=a.N;a.fn=a.sm=None;return a       # test: the old shape in the new form
    a.back=layers(a.F);a.E=edges(a.F,a.back);a.fn=fnormals(a.V,a.F);a.sm=classify(a,a.E,a.fn,None);renormal(a,a.E,a.sm,a.fn);return a
HALF=(1.,.5,.25,0.)
def scales(F,Q,flat):
    """edge -> how far it may bend: a face under a badge or a strap bends only half, a quarter, or not at all"""
    s={}
    if not flat:return s
    for i,f in enumerate(F.tolist()):
        l=flat.get(int(Q[i]),0)
        if l:
            for x,y in((f[0],f[1]),(f[1],f[2]),(f[2],f[0])):e=(min(x,y),max(x,y));s[e]=min(s.get(e,1.),HALF[min(l,3)])
    return s
def refine(a,tol,flat=None,second=1.6):
    """one step for every edge that bends more than tol, a second one for what still bends more than second*tol"""
    def cuts(K,off,s,lim):
        for k,e in enumerate(K):
            if e in s:off[k]*=s[e]
        q=np.quantile(np.sqrt(dot(off,off)),.85,axis=1) if len(K) else np.zeros(0);return np.where(q>lim)[0]
    a.hind=a.back                               # by the numbers of the original faces
    K,off,corner=points(a,a.E,a.sm,a.fn,None,());cut=cuts(K,off,scales(a.F,a.Q,flat),tol)
    if not len(cut):return a
    r,crease=split(a,a.E,K,off,a.sm,cut)
    if second:
        E=edges(r.F,r.back);fn=fnormals(r.V,r.F);sm=classify(r,E,fn,crease);K,off,_=points(r,E,sm,fn,corner,());cut=cuts(K,off,scales(r.F,r.Q,flat),second*tol)
        if len(cut):r,_=split(r,E,K,off,sm,cut)
    return r
def encode(r,a,maxv=100,size_only=False):
    """the same strips for every pose; returns per sub (qwc, [bytes per pose]) and the number of faces"""
    o=a.L[0];np_=len(r.V);Pi=np.rint(r.V*U).astype(int);Nq=pack(r.N);out=[];tc=0
    for k,(s,pks) in enumerate(o.subs):
        C={};L=[];T=[];tm=pks[0]
        for i in np.where(r.S==k)[0]:
            t=[]
            for c in range(3):
                uv=tuple(int(x) for x in np.floor(r.T[i][c]+.5));key=(int(r.F[i][c]),Nq[:,i,c].tobytes(),uv)
                if key not in C:C[key]=len(L);L.append((int(r.F[i][c]),(i,c),uv))
                t.append(C[key])
            T.append(tuple(t))
        gr=[]
        for s_,odd in sorted(strip(T),key=lambda x:-len(x[0])):
            for g in gr:
                pad=(g['n']+odd+g['odd'])&1
                if g['n']+pad+len(s_)<=maxv:
                    if pad:g['v'].append((s_[0],1));g['n']+=1
                    g['v']+=[(x,1 if j<2 else 0) for j,x in enumerate(s_)];g['n']+=len(s_);break
            else:gr.append(dict(v=[(x,1 if j<2 else 0) for j,x in enumerate(s_)],n=len(s_),odd=odd))
        words=2;first=True;parts=[]
        for g in gr:
            ids=[x for x,_ in g['v']];Kk=np.array([x for _,x in g['v']]);n=len(ids);pv=np.array([L[x][0] for x in ids]);ni=np.array([L[x][1] for x in ids]);Q=np.array([L[x][2] for x in ids])
            pos=Pi[:,pv];small=pos.min()>=-128 and pos.max()<=127;flat=0 if not g['odd'] else 1
            pos=np.concatenate([pos,np.zeros((np_,1,3),int)],1).reshape(np_,-1).astype('i1' if small else '<i2');raw=np.ascontiguousarray(pos).view(np.uint8).reshape(np_,-1);raw=np.pad(raw,((0,0),(0,-raw.shape[1]%4)))
            size=(((n+1)*(0x18 if small else 0x30)+0x1f)>>5)*4;assert raw.shape[1]==size,(raw.shape,size)
            hd=struct.pack('<6I',tm['h'][0],n,tm['h'][2],0x3f800000 if flat else 0xbf800000,0xbf800000,(0x6a if small else 0x69)<<24|((n+1)&0xff)<<16|0x8001)
            nn=np.ascontiguousarray((Nq[:,ni[:,0],ni[:,1]]|Kk<<15).astype('<u2')).view(np.uint8).reshape(np_,-1);nn=np.pad(nn,((0,0),(0,-nn.shape[1]%4)))
            if Q.max()<256 and Q.min()>=0:tq=Q.astype('u1').tobytes();tq+=b'\0'*(-len(tq)%4);h=0x66
            else:tq=Q.astype('<u2').tobytes();h=0x65
            parts.append((hd,raw,struct.pack('<I',0x6f000000|(n&0xff)<<16|(tm['nh']&0xffff)),nn,struct.pack('<I',h<<24|(n&0xff)<<16|(tm['ch']&0xffff))+tq+struct.pack('<I',0x14000000 if first else 0x17000000)));first=False
            words+=(24+raw.shape[1]+4+nn.shape[1]+len(parts[-1][4]))//4
        q=(words+3)//4;tc+=len(T)
        if size_only:out.append((q,None));continue
        A=[np.frombuffer(struct.pack('<2I',0x60000000|(q-1),0),np.uint8)[None].repeat(np_,0)]
        for hd,raw,h2,nn,tail in parts:
            for z in(hd,raw,h2,nn,tail):A.append(z if isinstance(z,np.ndarray) else np.frombuffer(z,np.uint8)[None].repeat(np_,0))
        A=np.concatenate(A,1);A=np.pad(A,((0,0),(0,16*q-A.shape[1])));out.append((q,A))
    return out,tc
class One:pass
def view(a,p):
    m=One();m.V=a.V[p];m.F=a.F;m.Q=a.Q;return m
cover.S=224
def near(P,A,B,C):
    """distance of every point to the nearest of the triangles"""
    best=np.full(len(P),1e9)
    for s in range(0,len(A),256):
        a,b,c=A[s:s+256],B[s:s+256],C[s:s+256];p=P[:,None];n=np.cross(b-a,c-a);nn=np.maximum(dot(n,n),1e-12);h=dot(p-a,n);q=p-(h/nn)[...,None]*n;ins=np.ones(h.shape,bool);d=np.full(h.shape,1e9)
        for x,y in((a,b),(b,c),(c,a)):
            e=y-x;ins&=dot(np.cross(e,q-x),n)>=0;u=np.clip(dot(p-x,e)/np.maximum(dot(e,e),1e-12),0,1);z=p-x-u[...,None]*e;d=np.minimum(d,np.sqrt(dot(z,z)))
        d=np.where(ins,np.minimum(d,np.abs(h)/np.sqrt(nn)),d);best=np.minimum(best,d.min(1))
    return best
CLOTH=float(os.environ.get('CLOTH','.02'));WING=.4
def sheet(V,f):
    """a kilt, a belt, a badge: all of it looks the same way, or it is drawn from both sides. Arms, legs and spikes look to all sides"""
    seen={}
    for x in f.tolist():seen.setdefault(frozenset(x),x)
    g=np.array(list(seen.values()));a=np.cross(V[g[:,1]]-V[g[:,0]],V[g[:,2]]-V[g[:,0]])
    return len(g)<.7*len(f) or np.linalg.norm(a.sum(0))>.5*np.sqrt((a*a).sum(1)).sum()
def limits(ms,id,n):
    """how much of a piece may be covered: cloth and badges 2 %, other things that lie on the body 6 %, arms and spikes stick out of it (35 %),
    and so do wings, ears and weapons: they stand away from the body in at least one pose"""
    m=ms[len(ms)//2];F=np.array(m.F);V=np.array(m.V);L=np.full(n,.06)
    def away(V,f,o):v=V[np.unique(f)];return near(v,V[o[:,0]],V[o[:,1]],V[o[:,2]]).max()/max(np.linalg.norm(v.max(0)-v.min(0)),1e-6)
    for k in range(n):
        f=F[id==k];o=F[id!=k];v=V[np.unique(f)]
        if not len(o):L[k]=.35;continue
        if any(sheet(np.array(x.V),f) for x in ms):L[k]=.35 if max(away(np.array(x.V),f,o) for x in ms)>WING else CLOTH;continue
        if len(v)>120 or away(V,f,o)>.35:L[k]=.35
    return L
class Look(cover.Look):
    """what is to be seen of a pose from all sides, with the number of the face in every point"""
    def __init__(s,m):
        s.id,n=cover.pieces(m);s.n=len(n)
        V=np.array(m.V);s.c=(V.max(0)+V.min(0))/2;s.R=max(np.linalg.norm(V-s.c,axis=1).max(),1e-3);s.f=[];s.A=np.zeros(s.n,int);s.Av=[];F=np.array(m.F);X=(V-s.c)*(cover.S*.48/s.R);s.P=[((X@W.T)[:,:2]+cover.S/2)[F].astype(np.float32) for W in cover.B]
        for b in cover.views(m,s.c,s.R):
            k=s.id[b[b>=0]];n=np.bincount(k,minlength=s.n);s.f.append(b.astype(np.int16));s.A+=n;s.Av.append(n)
VIEW=float(os.environ.get('VIEW','.04'));THRU=float(os.environ.get('THRU','.3'));THRUPX=int(os.environ.get('THRUPX','14'))
def covered(l,r,lim):
    """what the rounder shape hides: the original faces that do it, and the faces that got lost.
    1. pieces that lose too much to a neighbour. Cloth and badges must not lose more than 4 % from any side
    2. something comes through from below: a thigh through the kilt that lies on it, also when both belong to one piece"""
    Q=np.array(r.Q);lost=np.zeros(l.n,int);H=[];M=np.array(r.F).max()+1;by=set()
    for f0,b,av,B,P in zip(l.f,cover.views(r,l.c,l.R),l.Av,cover.B,l.P):
        w=np.where((f0>=0)&(b>=0))[0];f=f0[w].astype(int);q=Q[b[w]];d=f!=q;w,f,q=w[d],f[d],q[d]
        # was the face that is in front now already there, behind the other one?
        T=P[q];x=w%cover.S;y=w//cover.S;e=lambda u,v:(T[:,v,0]-T[:,u,0])*(y-T[:,u,1])-(T[:,v,1]-T[:,u,1])*(x-T[:,u,0]);s0,s1,s2=e(0,1),e(1,2),e(2,0)
        thru=((s0>0)&(s1>0)&(s2>0))|((s0<0)&(s1<0)&(s2<0))
        if l.n>1:
            k0=l.id[f];k=k0!=l.id[q];n=np.bincount(k0[k],minlength=l.n);lost+=n;bad=n>np.maximum(np.where(lim==CLOTH,VIEW,9.)*av,8);H.append(np.stack([k0[k],q[k],f[k],bad[k0[k]]],1))
        if thru.any():
            a0=np.bincount(f0[f0>=0],minlength=len(P));c=np.bincount(f[thru],minlength=len(P));hit=np.where((c>=THRUPX)&(c>THRU*a0))[0]
            if len(hit):
                z=thru&np.isin(f,hit);u,n=np.unique(q[z],return_counts=True);by|={int(v) for v,m in zip(u,n) if m>=4}
    if not H:return by,set()
    H=np.concatenate(H);tot=(l.A>26*8)&(lost>lim*l.A);H=H[(H[:,3]>0)|tot[H[:,0]]];o=[]
    for c in(1,2):u,n=np.unique(H[:,c],return_counts=True);o.append({int(x) for x,k in zip(u,n) if k>=4})
    return o[0]|by,o[1]
def flatten(a,tol,second,ps=12,start=None):
    """faces under badges, straps, cloth and eyes bend less: look at some poses from all sides"""
    lev=dict(start or {})
    if a.V.shape[1]<3 or len(a.F)<8:return lev
    if not hasattr(a,'look'):
        pp=sorted(set(np.linspace(0,len(a.V)-1,ps).astype(int)));a.look=[(p,Look(view(a,p))) for p in pp]
        a.lims=np.ones(1)
        if a.look[0][1].n>1:a.lims=limits([view(a,p) for p in pp],a.look[0][1].id,a.look[0][1].n)
    for turn in range(24):
        r=refine(a,tol,lev,second)
        if r is a:break
        by=set();of=set()
        for p,l in a.look:x,y=covered(l,view(r,p),a.lims);by|=x;of|=y
        by={q for q in by if lev.get(q,0)<3} or {q for q in of if lev.get(q,0)<3}      # when nothing in front can get any flatter: the cloth itself
        if not by:break
        for q in by:lev[q]=lev.get(q,0)+1
    return lev
def wanted(L):
    n=L[0].name.upper();return L[0].tc>=20 and not any(s in n for s in SKIP) and not any(p['c2'] is not None or p['cf']==0x6d for _,l in L[0].subs for p in l)
