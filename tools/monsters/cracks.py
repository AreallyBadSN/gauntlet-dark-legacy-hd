# thin gaps: background that shows through the new model where the old one was closed. cracks.py [names] ; pictures of the worst with SHOW=<png>
import sys,os,collections;sys.path.insert(0,'@ROOT@/mon')
from pics import *
import idx
from multiprocessing import Pool
R='@ROOT@/run/game8/files/Gauntlet/MONSTERS/';OUT=os.environ.get('OUT','@ROOT@/mon/final/')
K5=cv2.getStructuringElement(cv2.MORPH_ELLIPSE,(5,5));VW=[(y,p) for p in(-.3,.35,1.0) for y in(0.2,1.25,2.3,3.35,4.4,5.45)]
def holes(V,F,N,f,S,y,p):
    z=pic(V,F,N*0,y,p,S,f);c=(z<200).astype(np.uint8);b=cv2.copyMakeBorder(c,4,4,4,4,cv2.BORDER_CONSTANT);g=cv2.morphologyEx(b,cv2.MORPH_CLOSE,K5)[4:-4,4:-4];return z,c,(g>0)&(c==0)
def one(k):
    if not os.path.exists(OUT+k+'/objects.ngc'):return k,[]
    m,H,O=rd_file(R+k+'/objects.ngc');new={i:(P,N,F) for i,P,N,F,T,Su in idx.read_new(OUT+k+'/objects.ngc')};res=[];S=360
    for L in groups(O):
        if L[0].i not in new:continue
        for p in sorted({0,len(L)//3,2*len(L)//3,len(L)-1}):
            o=L[p]
            if o.i not in new:continue
            a=load([o]);V=np.clip(a.V[0],-255.9,255.9);P,N,F=new[o.i];f=frame(V[np.unique(a.F)]);n0=a.N[0]
            for y,q in VW:
                _,c0,h0=holes(V,a.F,n0,f,S,y,q);_,c1,h1=holes(P,F,N[F],f,S,y,q);x=int((h1&(c0>0)).sum());res.append((x,int(h0.sum()),int(c0.sum()),o.name,y,q))
    return k,res
if __name__=='__main__':
    K=sorted(r[len(OUT):] for r,_,f in os.walk(OUT) if 'objects.ngc' in f)
    if len(sys.argv)>1:K=sys.argv[1].split(',')
    with Pool(2) as p:Q=p.map(one,K,1)
    A=[]
    for k,r in Q:
        by=collections.defaultdict(list)
        for x in r:by[x[3]].append(x)
        s=sorted(((sum(x[0] for x in l)/max(1,sum(x[2] for x in l))*100,max(l)) for l in by.values()),reverse=True)
        print(k,len(by),'poses; worst: '+', '.join('%s %.2f%% (%d px, old %d)'%(w[1][3],w[0],w[1][0],w[1][1]) for w in s[:3]),flush=True);A+=[(w[0],k)+w[1] for w in s[:2]]
    A.sort(reverse=True);print('mean',np.mean([a[0] for a in A]))
    if os.environ.get('SHOW'):
        I=[];S=700
        for w,k,x,h,c,nm,y,q in A[:12]:
            m,H,O=rd_file(R+k+'/objects.ngc');o=[o for o in O if o.name==nm][0];new={i:(P,N,F) for i,P,N,F,T,Su in idx.read_new(OUT+k+'/objects.ngc')};a=load([o]);V=np.clip(a.V[0],-255.9,255.9);P,N,F=new[o.i];f=frame(V[np.unique(a.F)])
            im=[pic(V,a.F,a.N[0],y,q,S,f),pic(P,F,N[F],y,q,S,f)];im=np.concatenate([cv2.resize(i,(S//2,S//2),interpolation=cv2.INTER_AREA) for i in im],1);cv2.putText(im,'%s %s %.2f%%'%(k,nm,w),(4,12),0,.42,0,1);I.append(im)
        cv2.imwrite(os.environ['SHOW'],np.concatenate([np.concatenate(I[i:i+4],1) for i in range(0,len(I)//4*4,4)],0))
