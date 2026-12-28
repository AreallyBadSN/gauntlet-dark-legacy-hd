# reads every converted monster with the rules of the game (idx.S) and compares it with the old file
import sys,os,collections;sys.path.insert(0,'@ROOT@/mon')
import numpy as np
import idx
from idx import *
from multiprocessing import Pool
R='@ROOT@/run/game8/files/Gauntlet/MONSTERS/';OUT=os.environ.get('OUT','@ROOT@/mon/final/')
def border(V,F):
    """length of all open edges, by place"""
    K=np.rint(V*128).astype(int);c=collections.Counter()
    for f in F:
        for x,y in((0,1),(1,2),(2,0)):
            a,b=tuple(K[f[x]]),tuple(K[f[y]]);
            if a!=b:c[(min(a,b),max(a,b))]+=1
    return sum(float(np.linalg.norm(np.subtract(a,b)))/128 for (a,b),n in c.items() if n==1)
def one(k):
    pa,pb=R+k+'/objects.ngc',OUT+k+'/objects.ngc'
    if not os.path.exists(pb):return k,['not converted'],{}
    a=open(pa,'rb').read();b=open(pb,'rb').read();bad=[];ma,Ha,Oa=rd_file(pa);Hb=struct.unpack_from('<20I',b,0x40);st=collections.Counter()
    if [Ha[i] for i in(1,2,3,4)]!=[Hb[i] for i in(1,2,3,4)]:bad.append('header')
    for i,s in((7,24*Ha[3]),(8,36*Ha[4]),(6,64*Ha[2])):
        if a[Ha[i]:Ha[i]+s]!=b[Hb[i]:Hb[i]+s]:bad.append('table %d'%i)
    new={i:(P,N,F,T,S_) for i,P,N,F,T,S_ in read_new(pb)};grow=1
    for o in Oa:
        if not o.subs:continue
        at=Hb[5]+64*o.i;x=struct.unpack_from('<ffIiHHHhIIiiiI',b,at);y=struct.unpack_from('<ffIiHHHhIIiiiI',a,Ha[5]+64*o.i)
        if (x[2],x[3],x[5],x[6],x[7],x[12],x[13])!=(y[2],y[3],y[5],y[6],y[7],y[12],y[13]):bad.append(o.name+' record')
        for q in range(o.subs and len(o.subs)-1):
            if struct.unpack_from('<HHh',a,y[8]+8*q+2)!=struct.unpack_from('<HHh',b,x[8]+8*q+2):bad.append(o.name+' part record')
        if o.i not in new:
            n=16*sum(s[0] for s,_ in o.subs)
            if a[y[9]:y[9]+n]!=b[x[9]:x[9]+n]:bad.append(o.name+' old geometry')
            st['old form']+=1;continue
        st['new form']+=1
        P,N,F,T,S_=new[o.i]
        if o.i%5 and len(Oa)>300:continue                                    # every fifth pose of the big files
        m=idx.load([o]);V=m.V[0];
        if len(P)>MAXP:bad.append(o.name+' too many points')
        old={tuple(v) for v in np.rint(np.clip(V[np.unique(m.F)],-255.9,255.9)*128).astype(int)};nw={tuple(v) for v in np.rint(P*128).astype(int)}
        miss=[v for v in old if v not in nw and not any((v[0]+dx,v[1]+dy,v[2]+dz) in nw for dx in(-1,0,1) for dy in(-1,0,1) for dz in(-1,0,1))]
        if miss:bad.append(o.name+' lost points %d'%len(miss))
        if len(F)==0:bad.append(o.name+' empty');continue
        fn=lambda V,F:-unit(np.cross(V[F[:,1]]-V[F[:,0]],V[F[:,2]]-V[F[:,0]]));w=((fn(P,F)*N[F].sum(1)).sum(1)<-.3).mean();w0=((fn(V,m.F)*m.N[0].sum(1)).sum(1)<-.3).mean() if m.N is not None else w
        if w>w0*1.35+.04:bad.append(o.name+' inside out %.2f (%.2f)'%(w,w0))
        l0,l1=border(V,m.F),border(P,F)
        if l1>l0*1.15+.05:bad.append(o.name+' gap %.2f -> %.2f'%(l0,l1))
        g=np.sqrt((P*P).sum(1)).max()/max(np.sqrt((V*V).sum(1)).max(),.01);grow=max(grow,g)
        if x[1]<np.sqrt((P*P).sum(1)).max()*.98 and x[1]<y[1]*.999:bad.append(o.name+' radius')
        if sorted(set(S_))!=sorted(set(m.S)):bad.append(o.name+' parts')
        st['checked']+=1
    st['grow']=round(grow,3);st['size']=round(len(b)/len(a),2);return k,bad,dict(st)
if __name__=='__main__':
    K=sorted(r[len(R):] for r,_,f in os.walk(R) if 'objects.ngc' in f)
    if len(sys.argv)>1:K=sys.argv[1].split(',')
    with Pool(2) as p:Q=p.map(one,K,1)
    c=collections.Counter()
    for k,bad,st in Q:
        for x in bad:c[' '.join(x.split()[1:])[:10] or x]+=1
        print(k,st,'remarks',len(bad),bad[:3])
    print(c,'largest growth',max(q[2].get('grow',1) for q in Q),'poses checked',sum(q[2].get('checked',0) for q in Q))
