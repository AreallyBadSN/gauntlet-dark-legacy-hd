# makes one picture: 4x, 8x or 16x, always starting from the original, and saves it as BC7 with all smaller sizes
import sys,json,os,struct,time;sys.path.insert(0,'@ROOT@/tx')
from sr import *
from ngc import *
import etcpak
M='4xLSDIRplusC'
M2='4xLSDIRCompactC3'                          # small and fast: good enough for the last doubling (0.6 to 5 of 255 difference, 10 times faster)
def alpha(a,f,t):
    """holes and see-through parts"""
    x=a.astype(np.float32)/255;u=np.mean((a<16)|(a>239))
    if u>.9:                                      # cut out: a clean edge
        b=np.repeat(x[...,None],3,2)
        o=true(x4(b,M,t),b,.8,1).mean(2)
        if f>4:o=cv2.resize(o,None,fx=f/4,fy=f/4,interpolation=cv2.INTER_CUBIC)
        return np.clip((o-.5)*(1.6 if f==4 else 2.4)+.5,0,1)
    p=pad(x,4,t);o=cv2.resize(p,None,fx=f,fy=f,interpolation=cv2.INTER_CUBIC);return np.clip(o[4*f:-4*f,4*f:-4*f],0,1)
def limit(o,r,c,tile):
    """new detail may only be as strong as the finest detail that is already there, place by place: stone gets rough, clouds stay soft"""
    f=o.shape[0]//r.shape[0];p=8;R=pad(r,p,tile);U=cv2.resize(R,None,fx=f,fy=f,interpolation=cv2.INTER_CUBIC)[p*f:-p*f,p*f:-p*f];N=o-U
    b=R-cv2.GaussianBlur(R,(0,0),1.0);sb=np.sqrt(cv2.GaussianBlur((b*b).mean(2),(0,0),1.6))[p:-p,p:-p]
    sn=np.sqrt(cv2.GaussianBlur((N*N).mean(2),(0,0),1.6*f));sn=cv2.resize(sn,(r.shape[1],r.shape[0]),interpolation=cv2.INTER_AREA)
    g=np.minimum(1,(c*sb+.6/255)/(sn+1e-4));g=cv2.resize(pad(g,p,tile),None,fx=f,fy=f,interpolation=cv2.INTER_LINEAR)[p*f:-p*f,p*f:-p*f]
    return np.clip(U+N*g[...,None],0,1)
CL=(1.0,.8)
def up_soft(a,f,cl=(.6,.35)):
    """skies, mist, water: first the coarse dots of the 256 colours are smoothed away, then only a little new detail"""
    t=seam(a[...,:3]);r=fill(a[...,:3],a[...,3]).astype(np.float32)/255;p=pad(r,6,t)
    q=cv2.bilateralFilter(p,7,.07,1.6);q=.5*q+.5*cv2.bilateralFilter(q,5,.05,1.2);r2=q[6:-6,6:-6]
    o=limit(true(x4(r2,'RealESRGAN_General_WDN_x4_v3',t),r2),r2,cl[0],t);k=4
    while k<f:
        h=cv2.resize(o,None,fx=.5,fy=.5,interpolation=cv2.INTER_AREA);o=limit(true(x4(h,M if 2*k<f else M2,t),h,.6,1),h,cl[1],t);k*=2
    o=true(o,r2,.9,1);al=None
    if a[...,3].min()<255:al=alpha(a[...,3],f,t)
    n=np.random.default_rng(1).normal(0,.35/255,o.shape[:2]).astype(np.float32)[...,None]      # no colour steps in slow changes
    q=(np.clip(o+n,0,1)*255+.5).astype(np.uint8);return np.dstack([q,np.full(q.shape[:2],255,np.uint8) if al is None else (al*255+.5).astype(np.uint8)])
def up(a,f):
    """a: RGBA 8 bit"""
    t=seam(a[...,:3]);r=fill(a[...,:3],a[...,3]).astype(np.float32)/255
    o=limit(true(x4(r,M,t),r),r,CL[0],t) if CL else true(x4(r,M,t),r)
    k=4
    while k<f:
        h=cv2.resize(o,None,fx=.5,fy=.5,interpolation=cv2.INTER_AREA);n=true(x4(h,M if 2*k<f else M2,t),h,.6,1);o=limit(n,h,CL[1],t) if CL else n;k*=2
    if f>4:                                       # the colours of the original once more
        o=true(o,r,.9,1)
    al=None if a[...,3].min()==255 else alpha(a[...,3],f,t)
    q=(o*255+.5).astype(np.uint8);A=np.full(q.shape[:2],255,np.uint8) if al is None else (al*255+.5).astype(np.uint8)
    return np.dstack([q,A])
def mips(im):
    L=[im];
    while max(im.shape[:2])>1:
        h,w=max(im.shape[0]//2,1),max(im.shape[1]//2,1)
        if im[...,3].min()<255:                   # colours of invisible points must not leak in: weigh them
            w_=im[...,3:4].astype(np.float32)+1;c=cv2.resize(im[...,:3]*w_,(w,h),interpolation=cv2.INTER_AREA).reshape(h,w,3)/cv2.resize(w_,(w,h),interpolation=cv2.INTER_AREA).reshape(h,w,1);al=cv2.resize(im[...,3],(w,h),interpolation=cv2.INTER_AREA).reshape(h,w,1);im=np.dstack([(c+.5).clip(0,255).astype(np.uint8),al])
        else:im=cv2.resize(im,(w,h),interpolation=cv2.INTER_AREA).reshape(h,w,4)
        L.append(im)
    return L
def bc7(im):
    h,w=im.shape[:2];H,W=(h+3)//4*4,(w+3)//4*4
    if (H,W)!=(h,w):im=cv2.copyMakeBorder(im,0,H-h,0,W-w,cv2.BORDER_REPLICATE)
    q=etcpak.BC7CompressBlockParams();q.m_max_partitions=8;q.m_uber_level=0
    return etcpak.compress_bc7(np.ascontiguousarray(im).tobytes(),W,H,q)
def dds(im,path):
    h,w=im.shape[:2];L=[bc7(x) for x in mips(im)]
    head=b'DDS '+struct.pack('<7I',124,0x1|0x2|0x4|0x1000|0x80000|0x20000,h,w,len(L[0]),0,len(L))+bytes(44)+struct.pack('<2I4s5I',32,4,b'DX10',0,0,0,0,0)+struct.pack('<5I',0x401008,0,0,0,0)+struct.pack('<5I',98,3,0,1,0)
    open(path+'.tmp','wb').write(head+b''.join(L));os.replace(path+'.tmp',path)
def _bl(x,s):return cv2.GaussianBlur(cv2.copyMakeBorder(x,6,6,6,6,cv2.BORDER_REPLICATE),(0,0),s)[6:-6,6:-6] if s else x
def edge(A,f,s=.8,k=2.2):
    """the outline of a small picture without stair steps"""
    x=np.repeat(_bl(A,s)[...,None],3,2);al=.5*x4(x,'digital-art-4x',(False,False)).mean(2)+.5*x4(x,'ultramix-balanced-4x',(False,False)).mean(2)
    if f>4:al=cv2.resize(al,None,fx=f/4,fy=f/4,interpolation=cv2.INTER_CUBIC)
    al=cv2.GaussianBlur(al,(0,0),f*.18);return np.clip((al-.5)*k+.5,0,1)
def icon(a,f=8,w=.55,s=(.5,.7)):
    """small item pictures"""
    A=a[...,3].astype(np.float32)/255;r=fill(a[...,:3],a[...,3]).astype(np.float32)/255;t=(False,False);o=0
    for m,sg,g in(('digital-art-4x',s[0],w),('ultramix-balanced-4x',s[1],1-w)):q=_bl(r,sg);o=o+g*true(x4(q,m,t),q,.7,1)
    if f>4:
        o=cv2.resize(o,None,fx=f/4,fy=f/4,interpolation=cv2.INTER_CUBIC);b=cv2.GaussianBlur(o,(0,0),1.2);o=o+.6*(o-b)
        o=true(np.clip(o,0,1),r,.6,1)
    q=(np.clip(o,0,1)*255+.5).astype(np.uint8)
    if a[...,3].min()==255:return np.dstack([q,np.full(q.shape[:2],255,np.uint8)])
    part=((a[...,3]>16)&(a[...,3]<239)).astype(np.float32);soft=part.mean()>.25
    cub=np.clip(cv2.resize(A,None,fx=f,fy=f,interpolation=cv2.INTER_CUBIC),0,1)
    if soft:al=cub
    else:                                              # a glow around something stays a glow
        g=np.clip((cv2.GaussianBlur(part,(0,0),1.3)-.45)*4,0,1);al=edge(A,f,s[1]+.1)
        if g.max()>0:g=np.clip(cv2.resize(g,None,fx=f,fy=f,interpolation=cv2.INTER_LINEAR),0,1);al=al*(1-g)+cub*g
    if not soft:                                       # tiny leftovers at the rim of the picture
        n,lab,st,_=cv2.connectedComponentsWithStats((al>.25).astype(np.uint8));H,W=al.shape
        for i in range(1,n):
            x,y,w_,h_,ar=st[i]
            if ar<.012*H*W and (x==0 or y==0 or x+w_==W or y+h_==H):al[cv2.dilate((lab==i).astype(np.uint8),np.ones((7,7),np.uint8))>0]=0
    return np.dstack([q,(al*255+.5).astype(np.uint8)])
