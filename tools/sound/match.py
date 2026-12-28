import pickle,numpy as np,sys
from scipy.signal import resample_poly
from fractions import Fraction
D=pickle.load(open('all.pkl','rb'));U=[];seen=set()
for b,(s,C) in D.items():
    for n,r,x in s:
        if x is None or len(x)<800:continue
        k=x[:4000].tobytes()
        if k in seen:continue
        seen.add(k);U.append((b,n,r,x.astype(np.float32)))
R=[2000,2667,3000,4000,5333,5512,6000,8000,11025,12000,16000,18000,22050,24000]
low=[u for u in U if u[2]<12000];hi=[u for u in U if len(u[3])/u[2]>.5]
def rs(x,a,b):
    f=Fraction(b,a).limit_denominator(400);return resample_poly(x,f.numerator,f.denominator) if f!=1 else x
import functools
@functools.lru_cache(maxsize=None)
def v_at(i,t):
    b,n,r,x=hi[i];y=rs(x[:r*6],r,t);y=y-y.mean();return y
res=[]
pick=sys.argv[1:]
for b,n,r,x in low:
    if pick and n not in pick:continue
    best=[]
    for t in R:                                    # suppose the recording really is at t samples per second
        a=x[:int(t*1.0)] if len(x)>t*1.0 else x;a=a-a.mean();na=np.sqrt((a*a).sum())
        if na==0:continue
        for i,(vb,vn,vr,vx) in enumerate(hi):
            if vx is x or (vb==b and vn==n) or vr<t*.6:continue
            y=v_at(i,t)
            if len(y)<len(a)*.5:continue
            L=1<<int(np.ceil(np.log2(len(y)+len(a))));c=np.fft.irfft(np.fft.rfft(y,L)*np.conj(np.fft.rfft(a,L)),L)
            k=int(np.argmax(np.abs(c)));kk=k if k<len(y) else k-L
            seg=y[max(0,kk):max(0,kk)+len(a)];e=np.sqrt((seg*seg).sum())
            if e>0 and len(seg)>len(a)*.3:best.append((abs(c[k])/(na*e),t,vb,vn,vr))
    best.sort(reverse=True);print(b,n,'labelled',r,'| best:',[(round(float(q[0]),2),)+q[1:] for q in best[:3]],flush=True)
