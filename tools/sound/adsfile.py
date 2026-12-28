import struct,os,numpy as np,ctypes
D='@ROOT@/run/gamef/files/Gauntlet/STREAMS/';L=ctypes.CDLL('@ROOT@/snd/adp.so')
def dec(raw,co,n):
    o=np.zeros(n,np.int16);c=np.array(co,np.int16);k=L.dec(raw,len(raw),c.ctypes.data_as(ctypes.c_void_p),o.ctypes.data_as(ctypes.c_void_p),n);return o[:k]
def ads(f,sec=None):
    b=open(D+f,'rb').read();i,s,fmt,rate,ch,blk=struct.unpack('>4s5I',b[:24])
    if ch not in(1,2):return None
    q=0x28;H=[]
    for c in range(ch):
        h=b[q+0x60*c:q+0x60*c+0x60];ns,nn,r=struct.unpack('>3I',h[:12]);H.append((ns,struct.unpack('>16h',h[28:60])))
    q+=0x60*ch;d=b[q:];o=[]
    for c in range(ch):
        parts=[d[k:k+blk] for k in range(c*blk,len(d),blk*ch)];raw=b''.join(parts)
        if sec:raw=raw[:int(sec*rate/14*8)]
        o.append(dec(raw,H[c][1],len(raw)//8*14))
    return rate,o
if __name__=='__main__':
    import sys;sys.path.insert(0,'@WORK@/t2612');from wv import bands
    for f in sorted(os.listdir(D)):
        r=ads(f,40)
        if not r:print(f,'other');continue
        rate,o=r;x=[a.astype(np.float32) for a in o];n=min(map(len,x));e=[round(float(20*np.log10(a.std()/32768+1e-9)),1) for a in x]
        c=round(float(np.corrcoef(x[0][:n],x[1][:n])[0,1]),2) if len(x)>1 else None
        print(f.ljust(14),rate,'channels',len(o),'level dB',e,'similarity',c,'peak',[int(np.abs(a).max()) for a in x])
