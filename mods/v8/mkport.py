"""python3 mkport.py <model> <scale> <name...> : run one model over portraits; result is kept as a float16 array"""
import sys,json,os;sys.path.insert(0,'@ROOT@/v8')
from ups import *
from PIL import Image
D='@WORK@/in/Dolphin-x64/User/Load/Textures/GUNE5D/';M=json.load(open('@WORK@/selmap.json'));O='@ROOT@/v8/port/'
def src(n):
    im=Image.open(D+M[n]+'.png').convert('RGBA');return im
def small(n,sc):
    im=src(n);w,h=int(round(512*sc)),int(round(1024*sc));a=np.asarray(im).astype(np.float32)/255
    r=np.stack([np.asarray(Image.fromarray(a[...,c]).resize((w,h),Image.LANCZOS)) for c in range(4)],-1);return np.clip(r,0,1)
if __name__=='__main__':
    m,sc=sys.argv[1],float(sys.argv[2]);u=Up(m);t0=time.time()
    for n in sys.argv[3:]:
        p=f'{O}{n}.{m}.{sc}.npy'
        if os.path.exists(p):continue
        t=time.time();r=u(small(n,sc)[...,:3],tile=192,pad=16);np.save(p+'.tmp.npy',r.astype(np.float16));os.replace(p+'.tmp.npy',p);print(n,m,sc,r.shape,round(time.time()-t,1),'s',flush=True)
