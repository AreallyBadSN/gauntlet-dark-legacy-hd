# the flat ring under a hero as a model in the game's own format: one strip, the soft edge comes from the picture of a colour spot (P_RED ...)
import math,struct
def ring(r0=1.72,r1=2.06,n=32,y=2/128):
    P=[];T=[];K=[]
    for k in range(n+1):
        a=2*math.pi*k/n
        for r,u in((r1,1.0),(r0,0.0)):P.append((r*math.cos(a),y,r*math.sin(a)));T.append((u,.5))
    c=len(P);q=[(round(x*128),round(b*128),round(z*128)) for x,b,z in P];q.append(q[-1] if 0 else (0,0,0))
    def words(b,extra):return b+bytes(extra*4-len(b))
    pos=b''.join(struct.pack('<3h',*v) for v in q);np_=((c+1)*0x30+0x1f)>>5
    nrm=b''.join(struct.pack('<H',0x3FCF|(0x8000 if i<2 else 0)) for i in range(c));nn=((c<<4)+0x1f)>>5
    uv=b''.join(struct.pack('<2B',round(a*128),round(b*128)) for a,b in T)
    w=struct.pack('<5I',0x6c018000,c,0x2d000000,0x3f800000,0xbf800000)
    w+=struct.pack('<I',0x69000000|((c+1)&0xff)<<16|0x8001)+words(pos,np_)+struct.pack('<I',0x6f000000|c<<16|0x8002)+words(nrm,nn)+struct.pack('<I',0x66000000|c<<16|0xc004)+words(uv,nn)+struct.pack('<I',0x14000000)
    body=struct.pack('<I',0)+w;body+=bytes(-(len(body)+4)%16);qwc=(len(body)+4)//16
    return struct.pack('<I',0x60000000|(qwc-1))+body,qwc
if __name__=='__main__':
    # read back with the same routine that reads the game's files, and compare the layout with a shadow of the game
    import sys;sys.path.insert(0,'@ROOT@/tx');from meshl import strips,tris
    b,q=ring();s=strips(b,0);print(len(b),'bytes',q,'qwc',[(k['cnt'],k['P'][:3].tolist(),k['T'][:3].tolist(),hex(k['tr'])) for k in s],len(tris(s[0])))
