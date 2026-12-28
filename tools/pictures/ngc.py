# reads the pictures of the game's model files (objects.ngc + textures.ngc) and gives them the names that Dolphin looks for
import struct,xxhash,numpy as np,os,sys
R='@ROOT@/run/game8/files/Gauntlet/'
def load(folder,R=R):
    b=open(R+folder+'/objects.ngc','rb').read();t=open(R+folder+'/textures.ngc','rb').read()
    h=struct.unpack('<32I',b[0x40:0xC0]);n,nt,rom,defs=h[2],h[4],h[6],h[8]
    N={};o=defs
    for k in range(nt):
        nm=b[o:o+30].split(b'\0')[0].decode('latin1');ix,w,hh=struct.unpack('<hHH',b[o+30:o+36]);o+=0x24
        if nm:N.setdefault(ix,[]).append(nm)
    E=[struct.unpack('<16I',b[rom+64*i:rom+64*i+64]) for i in range(n)]
    off=sorted(set(e[3] for e in E))+[len(t)];r=[]
    for i,e in enumerate(E):
        w,hh=1<<(e[1]&0xffff),1<<(e[1]>>16);size=off[off.index(e[3])+1]-e[3]
        r.append(dict(i=i,names=N.get(i,[]),w=w,h=hh,kind=e[0]&0xff,flags=e[0],off=e[3],size=size,raw=t[e[3]:e[3]+size],e=e))
    return r,h
# formats: kind>>4: 1/2 -> 16 colours, 3/4 -> 256 colours, 0 -> plain; 8/9 -> grey ramp palettes made by the game
FMT={1:8,2:8,3:9,4:9}
def split(x):
    """palette, pixels, dolphin format"""
    t=x['kind']>>4;w,h=x['w'],x['h']
    if t in(1,2):return x['raw'][:32],x['raw'][32:32+w*h//2],8
    if t in(3,4):return x['raw'][:512],x['raw'][512:512+w*h],9
    if t==0:
        s=x['kind']&7
        if s in(0,2):return None,x['raw'][:w*h*2],5          # RGB5A3 (GX format 5)
    if t==8:return bytes().join(struct.pack('>H',(i*128)|0xFFF) for i in range(256)) if 0 else 'ramp256',x['raw'][:w*h],9
    if t==9:return 'ramp16',x['raw'][:w*h//2],8
    return None,None,None
RAMP={'ramp256':b''.join(struct.pack('>H',((i*128)|0xFFF)&0xFFFF) for i in range(256)),'ramp16':b''.join(struct.pack('>H',((i*2048)|0xFFF)&0xFFFF) for i in range(16))}
def hname(w,h,fmt,pix,pal,mip=''):
    if isinstance(pal,str):pal=RAMP[pal]
    if pal is None:return f"tex1_{w}x{h}{mip}_{xxhash.xxh64_intdigest(pix):016x}_{fmt}"
    a=np.frombuffer(pix,np.uint8)
    if fmt==8:lo=min((a&15).min(),(a>>4).min());hi=max((a&15).max(),(a>>4).max())
    else:lo,hi=a.min(),a.max()
    lo,hi=int(lo),int(hi)
    return f"tex1_{w}x{h}{mip}_{xxhash.xxh64_intdigest(pix):016x}_{xxhash.xxh64_intdigest(pal[2*lo:2*hi+2]):016x}_{fmt}"
def folders():
    F=[]
    for dp,dn,fn in os.walk(R):
        l=[x.lower() for x in fn]
        if 'objects.ngc' in l and 'textures.ngc' in l:F.append(os.path.relpath(dp,R))
    return sorted(F)
def untile(pix,w,h,fmt):
    a=np.frombuffer(pix,np.uint8)
    if fmt==9:return a[:w*h].reshape(max(h//4,1),max(w//8,1),4,8).transpose(0,2,1,3).reshape(h,w)
    if fmt==8:
        a=a[:w*h//2];a=np.stack([a>>4,a&15],-1).reshape(-1);return a.reshape(h//8,w//8,8,8).transpose(0,2,1,3).reshape(h,w)
    a=np.frombuffer(pix[:w*h*2],'>u2');return a.reshape(h//4,w//4,4,4).transpose(0,2,1,3).reshape(h,w)
def rgb5a3(p):
    p=np.frombuffer(p,'>u2') if isinstance(p,(bytes,bytearray)) else p
    s=p.shape;p=p.reshape(-1).astype(np.uint32);o=np.zeros((len(p),4),np.uint8);m=(p&0x8000)!=0
    e=lambda v:((v<<3)|(v>>2)).astype(np.uint8);q=lambda v:(v*17).astype(np.uint8)
    o[m,0]=e(p[m]>>10&31);o[m,1]=e(p[m]>>5&31);o[m,2]=e(p[m]&31);o[m,3]=255
    n=~m;o[n,0]=q(p[n]>>8&15);o[n,1]=q(p[n]>>4&15);o[n,2]=q(p[n]&15);a=p[n]>>12&7;o[n,3]=((a<<5)|(a<<2)|(a>>1)).astype(np.uint8);return o.reshape(s+(4,))
def picture(x):
    pal,pix,fm=split(x)
    if isinstance(pal,str):pal=RAMP[pal]
    i=untile(pix,x['w'],x['h'],fm)
    return rgb5a3(i) if fm==5 else rgb5a3(pal)[i]
_L={}
def by_name(C,n):
    f,i,_=C[n]['use'][0]
    if f not in _L:
        if len(_L)>12:_L.clear()
        _L[f]=load(f)[0]
    return picture(_L[f][i])
