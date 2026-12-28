# checks every converted hero with the same reading rules as the game: old corner points kept, no new gaps, right side out, limits
import sys,os,glob,json,collections;sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import conv
from mesh import *
from smooth import fnormals,load,edges
from multiprocessing import Pool
def one(p):
    r=p[len(conv.B):-12];a,b=rd_file(p),rd_file(conv.O+r+'/objects.ngc');bad=[]
    if len(a[2])!=len(b[2]):bad.append('parts')
    if [o.name for o in a[2]]!=[o.name for o in b[2]]:bad.append('names')
    A=[a[1][k] for k in(1,2,3,4)];
    if A!=[b[1][k] for k in(1,2,3,4)]:bad.append('header')
    for k,s in((7,24*a[1][3]),(8,36*a[1][4]),(6,64*a[1][2])):
        if a[0][a[1][k]:a[1][k]+s]!=b[0][b[1][k]:b[1][k]+s]:bad.append('table %d'%k)
    if len(b[0])&15 or len(b[0])>0xB800:bad.append('size')
    grow=0
    for o,q in zip(a[2],b[2]):
        if [s[1:] for s,_ in o.subs]!=[s[1:] for s,_ in q.subs]:bad.append(o.name+' parts of the skin');continue
        if not o.subs:continue
        for _,l in q.subs:
            for pk in l:
                if pk['cnt']>200 or len(tris(pk))==0:bad.append(o.name+' packet')
        m,n=load(o),load(q)
        if not m.F:continue
        V=lambda x:{tuple(np.rint(v*128).astype(int)) for v in x.V};
        if V(m)-V(n):bad.append(o.name+' lost points %d'%len(V(m)-V(n)))
        nt=sum(len(tris(pk)) for _,l in q.subs for pk in l)
        if nt!=q.tc:bad.append(o.name+' count')
        fn=fnormals(n);w=sum(float(fn[i]@sum(n.N[i]))<-.3 for i in range(len(n.F)))
        fm=fnormals(m);w0=sum(float(fm[i]@sum(m.N[i]))<-.3 for i in range(len(m.F)))
        if w>w0*4:bad.append(o.name+' inside out %d (%d)'%(w,w0))
        # open edges: total length may not grow more than a little (curved openings)
        L=lambda x:sum(float(np.linalg.norm(x.V[e[0]]-x.V[e[1]])) for e,l in edges(x).items() if len(l)==1)
        l0,l1=L(m),L(n)
        if l1>l0*1.12+.02:bad.append(o.name+' gap %.2f -> %.2f'%(l0,l1))
        R=lambda x:max(float(np.linalg.norm(v)) for v in x.V)
        grow=max(grow,R(n)/max(R(m),.01))
    return r,bad,round(grow,3)
if __name__=='__main__':
    L=[p for p in sorted(glob.glob(glob.escape(conv.B)+'*/*/objects.ngc')) if '/SFX' not in p and '/SEL' not in p]
    with Pool(2) as q:R=q.map(one,L,4)
    B=[r for r in R if r[1]];print(len(R),'heroes checked, with remarks',len(B),'largest growth',max(r[2] for r in R))
    c=collections.Counter(' '.join(x.split()[1:]) .split(' (')[0][:12] for r in B for x in r[1]);print(c)
    for r in B[:25]:print(r)
