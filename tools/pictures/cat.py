# catalogue of all pictures: name -> where it is used
import sys,json,collections;sys.path.insert(0,'@ROOT@/tx')
from ngc import *
C={};bad=collections.Counter()
for f in folders():
    r,h=load(f)
    for x in r:
        if x['w']*x['h']<64 or not any(x['raw'][:4096]):bad['small or blank']+=1;continue
        pal,pix,fm=split(x)
        if fm is None:bad[hex(x['kind'])]+=1;continue
        need=x['w']*x['h']*{8:.5,9:1,5:2}[fm]
        if len(pix)<need:bad['short '+hex(x['kind'])]+=1;continue
        n=hname(x['w'],x['h'],fm,pix,pal);e=C.setdefault(n,dict(w=x['w'],h=x['h'],fmt=fm,kind=x['kind'],flags=[],use=[]));e['use'].append([f,x['i'],x['names'][:3]])
        if x['flags'] not in e['flags']:e['flags'].append(x['flags'])
json.dump(C,open('@ROOT@/tx/cat.json','w'));print(len(C),'different pictures',bad)
