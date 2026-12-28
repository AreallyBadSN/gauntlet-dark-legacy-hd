# rounder heroes: curved subdivision of the original models, original corner points stay where they are
import cover,sys,os,collections,math;sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from mesh import *
U=128.
def unit(v):
    l=math.sqrt(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);return v/l if l>1e-9 else v*0
class M:
    """corner based mesh: V positions, F = [vertex ids], per corner normal (float) and uv, sub number"""
    def __init__(s):s.V=[];s.F=[];s.N=[];s.T=[];s.S=[];s.Q=[]
def load(o):
    m=M();ids={}
    for k,(s,pks) in enumerate(o.subs):
        for pk in pks:
            n=nrm(pk['N'])
            for t in tris(pk):
                f=[]
                for c in t:
                    p=tuple(int(x) for x in pk['P'][c])
                    if p not in ids:ids[p]=len(m.V);m.V.append(np.array(p,float)/U)
                    f.append(ids[p])
                if len(set(f))<3:continue
                m.F.append(f);m.N.append([unit(n[c]) for c in t]);m.T.append([pk['T'][c][:2].astype(float) for c in t]);m.S.append(k);m.Q.append(len(m.Q))
    return m
def edges(m):
    E={}
    for i,f in enumerate(m.F):
        for j in range(3):
            a,b=f[j],f[(j+1)%3];E.setdefault((min(a,b),max(a,b)),[]).append((i,j,a<b))
    return E
def fnormals(m):
    return [-unit(np.cross(m.V[f[1]]-m.V[f[0]],m.V[f[2]]-m.V[f[0]])) for f in m.F]     # outwards, like the stored normals
SOFT=85.                                                   # hands, armour, the ball of a mace
WEAP=50.                                                   # blades and hammers keep their edges
def classify(m,E,fn,crease=None,hard=95.,soft=85.):
    """edge -> smooth or sharp: smooth where the artists smoothed it, and on bulging edges that turn less than SOFT degrees"""
    ch=math.cos(math.radians(hard));cs=math.cos(math.radians(soft));smooth={}
    op=collections.defaultdict(list);sq=set()              # corners of openings: what leads there stays as it was
    if crease is None:
        for (a,b),l in E.items():
            if len(l)==1:op[a].append(b);op[b].append(a)
        for v,l in op.items():
            if len(l)!=2 or float(unit(m.V[v]-m.V[l[0]])@unit(m.V[l[1]]-m.V[v]))<math.cos(math.radians(65)):sq.add(v)
    for e,l in E.items():
        ok=len(l)==2 and l[0][2]!=l[1][2]
        if ok and crease is not None:ok=not(e in crease)
        elif ok:
            (i,j,_),(p,q,_)=l;a=m.F[i][j]
            ni=(m.N[i][j],m.N[i][(j+1)%3]);np_=(m.N[p][q],m.N[p][(q+1)%3])
            if m.F[p][q]!=a:np_=np_[::-1]
            ok=float(ni[0]@np_[0])>.97 and float(ni[1]@np_[1])>.97 and float(fn[i]@fn[p])>ch
            if not ok and float(fn[i]@fn[p])>cs and not(e[0] in sq or e[1] in sq):
                x=m.V[m.F[p][(q+2)%3]]-m.V[a];ok=float(x@fn[i])<=1e-4     # the other face falls away: it bulges
        smooth[e]=ok
    return smooth
def renormal(m,E,smooth,fn):
    """one normal for all corners that are joined by smooth edges"""
    n=len(m.F)*3;par=list(range(n))
    def find(x):
        while par[x]!=x:par[x]=par[par[x]];x=par[x]
        return x
    for e,l in E.items():
        if smooth[e]:
            (i,j,_),(p,q,_)=l;par[find(3*i+j)]=find(3*p+(q+1)%3);par[find(3*i+(j+1)%3)]=find(3*p+q)
    g=collections.defaultdict(list)
    for c in range(n):g[find(c)].append(c)
    for l in g.values():
        N=[m.N[c//3][c%3] for c in l]
        if min(float(N[0]@x) for x in N)>.97:continue
        s=np.zeros(3)
        for c in l:
            f=m.F[c//3];k=c%3;a=unit(m.V[f[(k+1)%3]]-m.V[f[k]]);b=unit(m.V[f[(k+2)%3]]-m.V[f[k]]);s=s+fn[c//3]*math.acos(max(-1,min(1,float(a@b))))
        s=unit(s)
        for c in l:m.N[c//3][c%3]=s
def points(m,E,smooth,fn,corner=None,turn=65.,cap=.16,pointy=80.):
    """new middle of every edge as an offset from the straight middle"""
    ct=math.cos(math.radians(turn));cr=collections.defaultdict(list)
    for (a,b),l in E.items():
        if not smooth[(a,b)]:cr[a].append(b);cr[b].append(a)
    if corner is None:
        fan=collections.defaultdict(list)
        for i,f in enumerate(m.F):
            for v in f:fan[v].append(i)
        corner=set();cp=math.cos(math.radians(pointy))
        for v,l in fan.items():
            if not cr[v]:                      # tip of a spike or a claw
                n=[fn[i] for i in l];s=unit(sum(n))
                if min(float(s@x) for x in n)<cp:corner.add(v)
    tan={}
    for v,l in cr.items():
        if len(l)==2:
            d1=unit(m.V[v]-m.V[l[0]]);d2=unit(m.V[l[1]]-m.V[v])
            if float(d1@d2)>ct:t=unit(d1+d2);tan[(v,l[0])]=-t;tan[(v,l[1])]=t
    off={}
    for (a,b),l in E.items():
        d=m.V[b]-m.V[a];L=math.sqrt(d@d)
        if L<1e-6:off[(a,b)]=d*0;continue
        if smooth[(a,b)]:
            i,j,_=l[0];na,nb=m.N[i][j],m.N[i][(j+1)%3]
            if m.F[i][j]!=a:na,nb=nb,na
            o=np.zeros(3)
            if a not in corner:o=o-(d@na)*na/8
            if b not in corner:o=o+(d@nb)*nb/8
        else:
            u=d/L;ta=tan.get((a,b),u);tb=-tan.get((b,a),-u);o=(ta-tb)*L/8
            if len(l)>2:o=o*0
        q=math.sqrt(o@o);h=L                                 # long thin faces (shafts, blades) must not lose their width
        for i,j,_ in l:
            x=m.V[m.F[i][(j+2)%3]]-m.V[a];y=x-d*(float(x@d)/(L*L));h=min(h,1.6*math.sqrt(y@y))
        if q>cap*h:o=o*(cap*h/q)
        off[(a,b)]=o
    return off,corner
def split(m,E,off,smooth,tol):
    """cut the edges that bend more than tol; returns the finer mesh and its sharp edges"""
    r=M();r.V=list(m.V);mid={};crease=set()
    for e,o in off.items():
        if math.sqrt(o@o)>tol:mid[e]=len(r.V);r.V.append((m.V[e[0]]+m.V[e[1]])/2+o)
    for e,s in smooth.items():
        if not s:
            if e in mid:crease|={(e[0],mid[e]),(e[1],mid[e])}      # ids of new points are higher
            else:crease.add(e)
    for i,f in enumerate(m.F):
        n,t=m.N[i],m.T[i];pt=[(f[k],n[k],t[k]) for k in range(3)];mp=[]
        for k in range(3):
            a,b=f[k],f[(k+1)%3];e=(min(a,b),max(a,b))
            if e in mid:
                na,nb=n[k],n[(k+1)%3];d=m.V[b]-m.V[a];w=2*float(d@(na+nb))/float(d@d);h=unit(na+nb-w*d);x=unit(na+nb+2*h) if smooth[e] else unit(na+nb)
                mp.append((mid[e],x,(t[k]+t[(k+1)%3])/2))
            else:mp.append(None)
        c=sum(x is not None for x in mp);out=[]
        if c==0:out=[pt]
        elif c==3:out=[(pt[0],mp[0],mp[2]),(mp[0],pt[1],mp[1]),(mp[2],mp[1],pt[2]),(mp[0],mp[1],mp[2])]
        elif c==1:
            k=[x is not None for x in mp].index(True);out=[(pt[k],mp[k],pt[(k+2)%3]),(mp[k],pt[(k+1)%3],pt[(k+2)%3])]
        else:
            k=[x is None for x in mp].index(True);a,b,q=pt[k],pt[(k+1)%3],pt[(k+2)%3];x,y=mp[(k+1)%3],mp[(k+2)%3]   # a-b straight, x on b-q, y on q-a
            out=[(y,x,q)]
            d1=r.V[a[0]]-r.V[x[0]];d2=r.V[b[0]]-r.V[y[0]]
            out+=[(a,b,x),(a,x,y)] if d1@d1<=d2@d2 else [(a,b,y),(b,x,y)]
        for z in out:
            r.F.append([q[0] for q in z]);r.N.append([q[1] for q in z]);r.T.append([q[2] for q in z]);r.S.append(m.S[i]);r.Q.append(m.Q[i])
    return r,crease
def refine(m,tols=(.010,.008),soft=SOFT,hard=95.,flat=()):
    crease=None;corner=None;keep={(min(a,b),max(a,b)) for i in flat for f in [m.F[i]] for a,b in((f[0],f[1]),(f[1],f[2]),(f[2],f[0]))}
    for t in tols:
        E=edges(m);fn=fnormals(m);sm=classify(m,E,fn,crease,hard,soft)
        if crease is None:renormal(m,E,sm,fn)
        off,corner=points(m,E,sm,fn,corner)
        for e in keep:
            if e in off:off[e]=off[e]*0                  # faces under a badge or a strap stay flat
        m,crease=split(m,E,off,sm,t)
    return m
# ---------------------------------------------------------------- writing
def pack(n):
    q=np.clip(np.rint(np.asarray(n)*15)+15,0,30).astype(int);return int(q[0]|q[1]<<5|q[2]<<10)
def strip(T):
    """greedy strips over index triangles that keep their winding; yields (list of ids) whose first triangle is as seen"""
    left=set(range(len(T)));ed=collections.defaultdict(list)
    for i,t in enumerate(T):
        for k in range(3):ed[(t[k],t[(k+1)%3])].append(i)
    def nxt(a,b,used):
        for i in ed.get((a,b),()):
            if i in left and i not in used:
                t=T[i];k=[(t[j],t[(j+1)%3]) for j in range(3)].index((a,b));return i,t[(k+2)%3]
        return None
    def run(i,k,odd,lim=96):
        # odd: the first triangle of the strip is shown the other way round
        t=T[i];s=[t[k],t[(k+1)%3],t[(k+2)%3]];used={i};p=0
        if odd:s=[s[1],s[0],s[2]];p=1
        while len(s)<lim:
            a,b=s[-2],s[-1]                    # next triangle: (a,b,x) as p even -> shown (a,b,x); odd -> shown (b,a,x)
            p^=1;r=nxt(a,b,used) if p==0 else nxt(b,a,used)
            if not r:break
            used.add(r[0]);s.append(r[1])
        return s,used
    def deg(i):
        t=T[i];return sum(any(j in left for j in ed.get((t[(k+1)%3],t[k]),())) for k in range(3))
    out=[]
    while left:
        lo=min(left,key=lambda i:(deg(i),i)) if len(left)<4000 else min(left)
        best=None
        for odd in(0,1):
            for k in range(3):
                s,u=run(lo,k,odd)
                if best is None or len(u)>len(best[1]):best=(s,u,odd)
        out.append((best[0],best[2]));left-=best[1]
    return out
def encode(m,k,tmpl,maxv=100):
    """the triangles of sub k as a geometry stream"""
    C={};L=[];T=[]
    for i,f in enumerate(m.F):
        if m.S[i]!=k:continue
        t=[]
        for c in range(3):
            p=tuple(int(x) for x in np.rint(m.V[f[c]]*U));uv=tuple(int(x) for x in np.floor(m.T[i][c]+.5));key=(p,pack(m.N[i][c]),uv)
            if key not in C:C[key]=len(L);L.append(key)
            t.append(C[key])
        if len({L[x][0] for x in t})==3:T.append(tuple(t))
    S=strip(T);groups=[]
    # strips behind each other in one packet; a strip may only start where the winding fits
    for s,odd in sorted(S,key=lambda x:-len(x[0])):
        for g in groups:
            pad=(g['n']+odd+g['odd'])&1
            if g['n']+pad+len(s)<=maxv:
                if pad:g['v'].append((s[0],1));g['n']+=1
                g['v']+=[(x,1 if j<2 else 0) for j,x in enumerate(s)];g['n']+=len(s);break
        else:groups.append(dict(v=[(x,1 if j<2 else 0) for j,x in enumerate(s)],n=len(s),odd=odd))
    W=[0x60000000,0];first=True
    for g in groups:
        ids=[x for x,_ in g['v']];K=[x for _,x in g['v']];n=len(ids);P=[L[x][0] for x in ids];N=[L[x][1] for x in ids];Q=[L[x][2] for x in ids]
        # odd: shown (1,0,2) -> flat 0; else flat 1 (flat toggles before it is stored)
        flat=0 if not g['odd'] else 1
        lo=min(min(p) for p in P);hi=max(max(p) for p in P);small=lo>=-128 and hi<=127
        W+=[tmpl['h'][0],n,tmpl['h'][2],0x3f800000 if flat else 0xbf800000,0xbf800000,(0x6a if small else 0x69)<<24|((n+1)&0xff)<<16|0x8001]
        raw=np.array([c for p in P for c in p]+[0,0,0],'i1' if small else '<i2').tobytes();raw+=b'\0'*(-len(raw)%4)
        size=(((n+1)*(0x18 if small else 0x30)+0x1f)>>5)*4;assert len(raw)==size,(len(raw),size);W+=list(struct.unpack('<%dI'%(len(raw)//4),raw))
        raw=np.array([a|b<<15 for a,b in zip(N,K)],'<u2').tobytes();raw+=b'\0'*(-len(raw)%4);W+=[0x6f000000|(n&0xff)<<16|(tmpl['nh']&0xffff)]+list(struct.unpack('<%dI'%(len(raw)//4),raw))
        if max(max(q) for q in Q)<256:raw=np.array(Q,'u1').tobytes();raw+=b'\0'*(-len(raw)%4);h=0x66
        else:raw=np.array(Q,'<u2').tobytes();h=0x65
        W+=[h<<24|(n&0xff)<<16|(tmpl['ch']&0xffff)]+list(struct.unpack('<%dI'%(len(raw)//4),raw))+[0x14000000 if first else 0x17000000];first=False
    while len(W)&3:W.append(0)
    q=len(W)//4;W[0]=0x60000000|(q-1);return struct.pack('<%dI'%len(W),*W),q,len(T)
def rebuild(m,H,O,new):
    """file with other geometry; new[i] = [(bytes,qwc)...] or None"""
    b=bytearray(m);geom=H[10];after=min(x for x in H[5:15] if x>geom);G=bytearray()
    subs=H[9];pos={}
    for o in O:
        if not o.subs:continue
        at=geom+len(G);old=o.data;struct.pack_into('<I',b,H[5]+64*o.i+28,at);sp=struct.unpack_from('<I',m,H[5]+64*o.i+24)[0]
        x=new.get(o.i)
        if x is None:
            n=sum(s[0] for s,_ in o.subs);G+=m[old:old+16*n];continue
        for k,(d,q) in enumerate(x['subs']):
            G+=d;struct.pack_into('<H',b,H[5]+64*o.i+16 if k==0 else sp+8*(k-1),q)
        struct.pack_into('<ff',b,H[5]+64*o.i,1/x['rad'] if o.inv else 0,x['rad']);struct.pack_into('<ii',b,H[5]+64*o.i+32,x['vc'],x['tc'])
    while (geom+len(G)-after)&15:G+=b'\0'
    d=len(G)-(after-geom)
    for k in range(5,15):
        if H[k]>geom:struct.pack_into('<I',b,0x40+4*k,H[k]+d)
    return bytes(b[:geom])+bytes(G)+bytes(b[after:])
def how(o,O):
    who={x.name[:3] for x in O}
    if not('WEAP' in o.name or 'THROW' in o.name) or 'UNI' in who:return SOFT,95.
    if who&{'DWF','MIN','VAL'}:return 30.,40.             # flat hammers, straight blades
    return WEAP,95.
def blades(a,o,O):
    """faces of long flat blades: straight swords stay straight"""
    if not('WEAP' in o.name or 'THROW' in o.name) or not {x.name[:3] for x in O}&{'VAL','FAL'}:return set()
    id,n=cover.pieces(a);r=set()
    for k in range(len(n)):
        l=[i for i in range(len(a.F)) if id[i]==k];V=np.array([a.V[v] for v in {v for i in l for v in a.F[i]}]);C=V-V.mean(0);e=np.ptp(V@np.linalg.eigh(C.T@C)[1],0)
        if e[0]<.4*e[1] and e[1]<.5*e[2]:r|=set(l)
    return r
def part(o,O,tols):
    """finer mesh of one part, without covering its badges, straps and gems"""
    a=load(o);L=cover.Look(a);flat=blades(a,o,O);n0=len(flat);r=refine(a,tols,*how(o,O),flat=flat)
    lim=.35 if ('WEAP' in o.name or 'THROW' in o.name) and {x.name[:3] for x in O}&{'UNI','OGR'} else .04   # the ball of a mace may grow around its spikes
    for turn in range(12):
        bad,by=L.covered(r,lim)
        if not bad:break
        if turn==11 or by<=flat:r=a;break                   # nothing helps: this part stays as it was
        flat|=by;a=load(o);r=refine(a,tols,*how(o,O),flat=flat)
    return a,r,(o.name,turn,len(flat),len(a.F),r is a)
def convert(m,tols=(.010,.008),skip=lambda o:False):
    import io,tempfile
    f=tempfile.NamedTemporaryFile(delete=False);f.write(m);f.close();mm,H,O=rd_file(f.name);os.unlink(f.name);new={};st=[0,0]
    for o in O:
        st[0]+=o.tc
        if not o.subs or skip(o) or any(p['c2'] is not None or p['cf']==0x6d for _,l in o.subs for p in l):st[1]+=o.tc;continue
        a=load(o)
        if not a.F:st[1]+=o.tc;continue
        a,r,y=part(o,O,tols);st.append(y)
        if len(r.F)==len(a.F):st[1]+=o.tc;continue
        S=[];tc=0
        for k,(s,pks) in enumerate(o.subs):
            d,q,n=encode(r,k,pks[0]);S.append((d,q));tc+=n
        R=max(math.sqrt(v@v) for v in r.V);R0=max(math.sqrt(v@v) for v in a.V)
        new[o.i]=dict(subs=S,rad=o.rad*max(1,R/R0),vc=len(r.V),tc=tc);st[1]+=tc
    return rebuild(m,H,O,new),st
if __name__=='__main__':
    a,b=sys.argv[1:3];m=open(a,'rb').read();x,st=convert(m);open(b,'wb').write(x);print(a.split('PLAYERS/')[-1],len(m),'->',len(x),'triangles',st)
