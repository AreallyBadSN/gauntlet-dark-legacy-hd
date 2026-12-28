# maps.py <part> <parts>: the loading picture and the map of every level: put together, enlarged as one picture, cut apart again
import sys,os,re,json,time;sys.path.insert(0,'@ROOT@/tx')
from make import *
from dots import undot,stars,dots
import ngc
K,KN=int(sys.argv[1]),int(sys.argv[2]);ONLY=sys.argv[3] if len(sys.argv)>3 else '';Q='@WORK@/in/Downloads/Gauntlet system/files/Gauntlet/';B='@ROOT@/run/game8/files/Gauntlet/';OUT='@ROOT@/tx/out/maps3';os.makedirs(OUT,exist_ok=True)
J={}
U,WD='ultramix-balanced-4x','RealESRGAN_General_WDN_x4_v3'
def photo(a,mix=((U,.75),(WD,.25))):
    """whole pictures: 8x. First the coarse dots go, then two networks together, then the fast one for the last doubling"""
    r=a[...,:3].astype(np.float32)/255;st=stars(r);r=r-st;q=undot(r);t=(False,False);o=0
    for m,g in mix:o=o+g*true(x4(q,m,t),q,1 if m==WD else .8,1)
    h=cv2.resize(o,None,fx=.5,fy=.5,interpolation=cv2.INTER_AREA);n=limit(true(x4(h,M2,t),h,.6,1),h,.8,t);n=true(n,q,.9,1)
    k=np.ones((3,3),np.uint8);big=lambda x:cv2.resize(x,None,fx=8,fy=8,interpolation=cv2.INTER_LINEAR);d=dots(r)[...,None];z=r*(1-d)+q*d;n=np.clip(n,big(cv2.erode(np.minimum(z,q),k))-.004,big(cv2.dilate(np.maximum(z,q),k))+.012)      # no dark rings around stars and lamps
    n=n+np.clip(cv2.resize(st,None,fx=8,fy=8,interpolation=cv2.INTER_CUBIC),0,1)*1.15
    q=(n.clip(0,1)*255+.5).astype(np.uint8)
    return np.dstack([q,np.full(q.shape[:2],255,np.uint8)])
def nm(x):
    pal,pix,fm=split(x);return hname(x['w'],x['h'],fm,pix,pal)
F=[(Q,'MAPS/'+d) for d in sorted(os.listdir(Q+'MAPS'))]+[(B,'MAPS/level'+d) for d in('B1','G1','G2','G5')]
for root,f in F:
    T,_=ngc.load(f,root);G={}
    for x in T:
        for n in x['names']:
            m=re.match(r'^(.*)_0([0-3])$',n)
            if m:G.setdefault(m[1],{})[int(m[2])]=x
            elif 'GLOW' in n or 'DASH' in n or n.endswith('_1') or n.endswith('_2'):J.setdefault(('one',nm(x)),(f,n,[x]))
    for g,p in G.items():
        if set(p)=={0,1,2,3}:J.setdefault(('pic',)+tuple(nm(p[k]) for k in range(4)),(f,g,[p[k] for k in range(4)]))
        else:print('odd',f,g,sorted(p),[(x['w'],x['h']) for x in p.values()])
L=sorted(J.items(),key=lambda j:(j[0][0],j[1][1].startswith('MAP'),j[1][0],j[1][1]))
if __name__=='__main__':
    print(len(L),'pictures',sum(j[0][0]=='pic' for j in L),flush=True);t0=time.time();done=0
    def dds1(im,path):
        h,w=im.shape[:2];d=bc7(im);head=b'DDS '+struct.pack('<7I',124,0x1|0x2|0x4|0x1000|0x80000,h,w,len(d),0,1)+bytes(44)+struct.pack('<2I4s5I',32,4,b'DX10',0,0,0,0,0)+struct.pack('<5I',0x1000,0,0,0,0)+struct.pack('<5I',98,3,0,1,0);open(path+'.tmp','wb').write(head+d);os.replace(path+'.tmp',path)
    for k,(key,(f,g,X)) in enumerate(L[K::KN]):
        if ONLY and not g.startswith(ONLY):continue
        N=key[1:]
        if all(os.path.exists(OUT+'/'+n+'.dds') for n in N):continue
        if key[0]=='one':dds(icon(picture(X[0]),8,s=(.5,.7)),OUT+'/'+N[0]+'.dds');continue
        P=[picture(x) for x in X];w=P[0].shape[1];h=P[0].shape[0];h2=P[2].shape[0];a=np.zeros((h+h2,2*w,4),np.uint8);a[:h,:w]=P[0];a[:h,w:]=P[1];a[h:,:w]=P[2];a[h:,w:]=P[3]
        b=photo(a) if g.startswith('LD') else photo(a,((M,.6),(WD,.4)));b=cv2.resize(b,(2*w*6,(h+h2)*6),interpolation=cv2.INTER_AREA)
        for n,(y0,y1,x0,x1) in zip(N,((0,h,0,w),(0,h,w,2*w),(h,h+h2,0,w),(h,h+h2,w,2*w))):dds1(b[y0*6:y1*6,x0*6:x1*6],OUT+'/'+n+'.dds')
        done+=1;print(k+1,f,g,round((time.time()-t0)/done,1),'s each',time.strftime('%H:%M:%S'),flush=True)
    print('ALL DONE',flush=True)
