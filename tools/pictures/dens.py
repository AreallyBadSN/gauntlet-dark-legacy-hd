# how large every picture of the levels is in the world: points of the picture per world unit
import sys,json,os,collections,struct;sys.path.insert(0,'@ROOT@/tx');sys.path.insert(0,'@ROOT@/v15')
from ngc import *
import meshl as mesh
data=open('@ROOT@/dol/main.dol','rb').read();h=struct.unpack('>57I',data[:0xE4]);secs=[(h[i],h[18+i],h[36+i]) for i in range(18) if h[36+i]]
def rd(a,n):
    for o,ad,s in secs:
        if ad<=a<ad+s:return data[o+a-ad:o+a-ad+n]
su,sv=struct.unpack('>2f',rd(0x80128290+0xF0,8));print('uv scale',su,sv,struct.unpack('>8f',rd(0x80128290+0xF0,32)))
D={}
for f in [x for x in folders() if x.startswith('LEVELS/')]:
    T,_=load(f);m,H,O=mesh.rd_file(R+f+'/objects.ngc');names=[]
    for x in T:
        try:
            pal,pix,fm=split(x);names.append(hname(x['w'],x['h'],fm,pix,pal))
        except Exception:names.append(None)
    A=collections.defaultdict(lambda:[0.,0.,0])
    for ob in O:
        for (qwc,tex,lm,lod),pk in ob.subs:
            if tex>=len(T):continue
            for p in pk:
                t=mesh.tris(p)
                if not t:continue
                t=np.array(t);P=p['P']/128.;U=p['T'][:,:2]*np.array([su,sv])/32768. if p['cf']!=0x66 else p['T'][:,:2]*np.array([su,sv])/32768.
                a=P[t[:,1]]-P[t[:,0]];b=P[t[:,2]]-P[t[:,0]];wa=.5*np.linalg.norm(np.cross(a,b),axis=1)
                c=U[t[:,1]]-U[t[:,0]];d=U[t[:,2]]-U[t[:,0]];ua=.5*np.abs(c[:,0]*d[:,1]-c[:,1]*d[:,0])
                e=A[tex];e[0]+=wa.sum();e[1]+=ua.sum();e[2]+=len(t)
    for k,(wa,ua,n) in A.items():
        x=T[k];nm=names[k]
        if nm is None or ua<=0 or wa<=0:continue
        q=D.setdefault(nm,dict(w=x['w'],h=x['h'],kind=x['kind'],lv=[]));q['lv'].append([f.split('/')[1],k,round(wa,2),round((ua*x['w']*x['h']/wa)**.5,3),(x['names'] or [''])[0]])
json.dump(D,open('@ROOT@/tx/dens.json','w'));print(len(D),'unreadable pieces',len(mesh.BAD),mesh.BAD[:3])
