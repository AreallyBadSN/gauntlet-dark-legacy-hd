# finds small pieces (badges, straps, gems) that the rounder shape under them now covers, and the faces that cover them
import ctypes as C,numpy as np,math,os
D_=os.path.dirname(os.path.abspath(__file__))
if not os.path.exists(D_+'/front.so'):import subprocess;subprocess.run(['gcc','-O3','-march=native','-shared','-fPIC',D_+'/front.c','-o',D_+'/front.so','-lm'],check=True)
lib=C.CDLL(D_+'/front.so');S=160
def basis(d):
    d=np.array(d);u=np.array([0,1,0.]) if abs(d[1])<.9 else np.array([1.,0,0]);x=np.cross(u,d);x/=np.linalg.norm(x);return np.array([x,np.cross(d,x),d])
B=[]
for i in range(26):
    y=1-2*(i+.5)/26;r=math.sqrt(1-y*y);a=i*2.399963;B.append(basis((r*math.cos(a),y,r*math.sin(a))))
def pieces(m):
    P=list(range(len(m.V)))
    def f(x):
        while P[x]!=x:P[x]=P[P[x]];x=P[x]
        return x
    for t in m.F:
        a=f(t[0]);P[f(t[1])]=a;P[f(t[2])]=a
    n={};return np.array([n.setdefault(f(t[0]),len(n)) for t in m.F],np.int32),n
def views(m,c,R):
    V=(np.array(m.V)-c)*(S*.48/R);F=np.array(m.F);z=np.empty(S*S,np.float32);p_=lambda a:a.ctypes.data_as(C.c_void_p)
    for M in B:
        p=V@M.T;p[:,:2]+=S/2;q=np.ascontiguousarray(p[F].reshape(-1,9).astype(np.float32));b=np.empty(S*S,np.int32);lib.front(S,len(F),p_(q),p_(z),p_(b));yield b
class Look:
    def __init__(s,a):
        s.id,n=pieces(a);s.n=len(n)
        if s.n<2:return
        V=np.array(a.V);s.c=(V.max(0)+V.min(0))/2;s.R=max(np.linalg.norm(V-s.c,axis=1).max(),1e-3);s.v=[]
        s.A=np.zeros(s.n,int)
        for b in views(a,s.c,s.R):
            k=np.where(b>=0,s.id[np.maximum(b,0)],-1);s.v.append(k);s.A+=np.bincount(k[k>=0],minlength=s.n)
    def covered(s,r,part):
        """share of every piece that another piece now covers, and the original faces that do it"""
        if s.n<2:return {},set()
        Q=np.array(r.Q);lost=np.zeros(s.n,int);hits=[]
        for k0,b in zip(s.v,views(r,s.c,s.R)):
            q=np.where(b>=0,Q[np.maximum(b,0)],-1);k1=np.where(q>=0,s.id[np.maximum(q,0)],-1)
            w=(k0>=0)&(k1>=0)&(k0!=k1);lost+=np.bincount(k0[w],minlength=s.n);hits.append(np.stack([k0[w],q[w]],1))
        bad={k:lost[k]/s.A[k] for k in range(s.n) if s.A[k]>26*12 and lost[k]>part*s.A[k]}
        h=np.concatenate(hits);h=h[np.isin(h[:,0],list(bad))]
        u,c=np.unique(h,axis=0,return_counts=True) if len(h) else (np.empty((0,2),int),[])
        return bad,{int(x[1]) for x,n in zip(u,c) if n>=4}
