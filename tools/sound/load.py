import sys,glob,os,struct,ctypes,numpy as np,pickle
sys.path.insert(0,'@ROOT@/run');from vbk import bank
A='@ROOT@/run/gamef/files/Gauntlet/AUDIO/'
L=ctypes.CDLL('@ROOT@/snd/adp.so')
def dec(raw,co,n):
    o=np.zeros(n,np.int16);c=np.array(co,np.int16);k=L.dec(raw,len(raw),c.ctypes.data_as(ctypes.c_void_p),o.ctypes.data_as(ctypes.c_void_p),n);return o[:k]
def samples(p):
    b=open(p,'rb').read();h,S,C,o,Ln=bank(p);pos=o
    # walk again to get the data offsets
    m=b[:4];le=m==b'VBNK';sw=lambda x,l:struct.unpack('<I' if l else '>I',x)[0]
    h=[sw(b[4*i:4*i+4],le) for i in range(5)];q=(16 if (h[2]&0xffff)==0x100 else 20)+h[1];out=[]
    for nm,ver,size,rate,x in S:
        q+=48+(96 if ver==0x28 else 0);raw=b[q:q+size];q+=size
        if x:
            ns,nn,sr=struct.unpack('>III',x[:12]);co=struct.unpack('>16h',x[28:60]);out.append((nm,rate,dec(raw,co,ns)))
        else:out.append((nm,rate,None))
    return out,C
if __name__=='__main__':
    D={}
    for p in sorted(glob.glob(A+'*.[vV][bB][kK]')):
        s,C=samples(p);D[os.path.basename(p)]=(s,C)
    pickle.dump(D,open('@ROOT@/snd/all.pkl','wb'));print(len(D),sum(len(v[0]) for v in D.values()))
    x=D['COMMON.VBK'][0][0];print(x[0],x[1],len(x[2]),x[2][:20],np.abs(x[2]).max())
