import ctypes,numpy as np,subprocess,sys,os,re
sys.path.insert(0,'@WORK@/v14');from auxr import *
def build(defs='',name='dsp'):
    src=open('@ROOT@/v14/dsp.c').read()
    for k,v in dict(x.split('=') for x in defs.split()).items():src,n=re.subn(r'#define %s .*'%k,'#define %s %s'%(k,v),src);assert n==1,k
    open(f'@WORK@/v14/{name}.c','w').write(src);subprocess.run(['gcc','-O2','-shared','-fPIC','-ffast-math','-fno-strict-aliasing','-I@ROOT@/v14','-o',f'@WORK@/v14/{name}.so',f'@WORK@/v14/{name}.c','-lm'],check=True)
    return ctypes.CDLL(f'@WORK@/v14/{name}.so')
def proc(L,duck,x):
    st=(ctypes.c_uint32*4096)();n=len(duck);V=[x[k].astype(np.int32).copy() for k in('FL','FR','ML','BL','BR','MR')];p=[v.ctypes.data for v in V];I=ctypes.POINTER(ctypes.c_int32)
    for b in range(n):L.mix(*[ctypes.c_void_p(q+b*640) for q in p],st,int(duck[b]>0))
    return np.stack([V[3],V[4]],1).astype(np.float32)
def wav(p,y,sr=32000):
    w=wave.open(p,'wb');w.setnchannels(y.shape[1]);w.setsampwidth(2);w.setframerate(sr);w.writeframes(np.clip(y,-32768,32767).astype('<i2').tobytes());w.close()
FSL=None
def surround(y,block=2048,sr=32000):
    """y: stereo in 16 bit units at 32 kHz -> 48 kHz six channels FL C FR BL BR LFE (as Dolphin's decoder gives them), aligned to the input"""
    global FSL
    from scipy.signal import resample_poly
    if FSL is None:FSL=ctypes.CDLL('@ROOT@/v14/fs/dec.so')
    z=resample_poly(y,3,2,axis=0).astype(np.float32)/32767;z=np.ascontiguousarray(z);n=len(z)//block*block;o=np.zeros((n,6),np.float32)
    FSL.decode(z.ctypes.data_as(ctypes.c_void_p),ctypes.c_long(n),block,48000,o.ctypes.data_as(ctypes.c_void_p));return z[:n],o
CH=('front left','centre','front right','behind left','behind right','sub')
