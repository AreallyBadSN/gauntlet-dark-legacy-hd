import conv,cover,glob,sys
from smooth import *
seen={}
for p in sorted(glob.glob(glob.escape(conv.B)+'*/*/objects.ngc')):
    if '/SFX' in p or '/SEL' in p:continue
    h=p[len(conv.B):-12]
    if '/BLU' not in h and h.split('/')[1][:3] in('RED','GRE','YEL'):continue
    _,_,O=rd_file(p)
    for o in O:
        if not o.subs or not('WEAP' in o.name):continue
        a=load(o)
        if not a.F:continue
        id,n=cover.pieces(a);r=refine(load(o),(.012,.016),*how(o,O))
        for k in range(len(n)):
            F=[f for f,i in zip(a.F,id) if i==k];V=np.array([a.V[v] for v in {v for f in F for v in f}]);C=V-V.mean(0);w,E=np.linalg.eigh(C.T@C);e=np.ptp(V@E,0)
            nf=sum(id[q]==k for q in r.Q)
            if nf>len(F) and e[0]<.45*e[1]:
                vv={v for f,q in zip(r.F,r.Q) if id[q]==k for v in f if v>=len(a.V)}
                seen.setdefault((h,round(float(e[0]),3)),(h,o.name,k,len(F),nf,[round(float(x),2) for x in e]))
for x in seen.values():print(*x)
