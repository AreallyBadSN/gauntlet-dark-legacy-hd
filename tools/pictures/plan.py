# which picture gets how much detail
import sys,json,collections;sys.path.insert(0,'@ROOT@/tx')
from ngc import *
import cv2
C=json.load(open('@ROOT@/tx/cat.json'));D=json.load(open('@ROOT@/tx/dens.json'))
PACK={e['name'].split('/')[-1][:-4] for e in json.load(open('@WORK@/v17/tex_list.json')) if e['type']=='file'}
KNOWN=('128x128','128x16','128x256','128x32')
def inpack(n):return True if n in PACK else (False if n.split('_')[1] in KNOWN else None)
# moving pictures: rows of unnamed pictures of the same size after a named one
ANI={}
for f in [x for x in folders() if x.startswith('LEVELS/')]:
    T,_=load(f);i=0
    nm=lambda x:(lambda s:hname(x['w'],x['h'],s[2],s[1],s[0]) if s[2] else None)(split(x)) if any(x['raw'][:4096]) else None
    while i<len(T):
        j=i+1
        while j<len(T) and not T[j]['names'] and (T[j]['w'],T[j]['h'],T[j]['kind'])==(T[i]['w'],T[i]['h'],T[i]['kind']):j+=1
        if T[i]['names'] and j-i>=4:
            try:P=[cv2.resize(picture(T[k])[...,:3],(16,16),interpolation=cv2.INTER_AREA).astype(float).ravel() for k in range(i,min(j,i+6))]
            except Exception:i=j;continue
            cc=[np.corrcoef(P[k],P[k+1])[0,1] for k in range(len(P)-1)]
            if np.nanmedian(cc)>.5:
                for k in range(i,j):ANI[nm(T[k])]=(f.split('/')[1],T[i]['names'][0],k-i)
        i=j
R={}
for k,v in D.items():
    if v['kind'] not in(0x32,0x30,0x12,0x10,0,2,0x92):continue
    if k.split('_')[3]=='f93583ff8fb090e4' or v['kind']>=0x80:continue             # light maps
    L=[l for l in v['lv'] if l[0] not in('DEMO1','levelL2')]
    if not L:continue
    a=sum(l[2] for l in L);d=sum(l[2]*l[3] for l in L)/a;w,h=v['w'],v['h'];sky=d<1.5
    f=4 if d>=18.75 else 8 if d>=9.4 else 16
    while f>4 and max(w,h)*f>(2048 if sky else 1024):f//=2
    R[k]=dict(f=f,d=round(d,2),a=round(a),w=w,h=h,ani=k in ANI,pack=inpack(k),lv=sorted({l[0][5:] for l in L}),name=next((l[4] for l in L if l[4]),''))
json.dump(R,open('@ROOT@/tx/plan.json','w'))
c=collections.Counter((r['f'],r['ani']) for r in R.values());print(len(R),'pictures',sorted(c.items()))
def cost(r):
    w,h=r['w'],r['h'];s=0;p=lambda x:(x+16+31)//32*32
    s+=p(w)*p(h)
    if r['f']>=8:s+=p(2*w)*p(2*h)
    if r['f']>=16:s+=p(4*w)*p(4*h)
    return s/1e6
for f in(4,8,16):print(f,'x: network input',round(sum(cost(r) for r in R.values() if r['f']==f and not r['ani']),1),'million; moving ones',round(sum(cost(r) for r in R.values() if r['f']==f and r['ani']),1),'; output',round(sum(r['w']*r['h']*f*f for r in R.values() if r['f']==f and not r['ani'])/1e6),'MB; sure to be in the pack',sum(1 for r in R.values() if r['f']==f and r['pack'] is True),'sure not',sum(1 for r in R.values() if r['f']==f and r['pack'] is False))
