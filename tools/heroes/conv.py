# convert every hero model; keeps each file below the memory limit of a hero (0xB800, so it fits without any change to the game)
import sys,os,glob,json;sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import smooth
from multiprocessing import Pool
B=os.environ.get('SRC','@WORK@/in/Downloads/Gauntlet system/files/Gauntlet/PLAYERS/');O=os.environ.get('OUT','@ROOT@/v16/out/');LIM=0xB800
def one(p):
    r=p[len(B):-12];m=open(p,'rb').read();t=(.012,.016)
    while 1:
        x,st=smooth.convert(m,t)
        if len(x)<=LIM:break
        t=(t[0]*1.12,t[1]*1.12)
    os.makedirs(O+r,exist_ok=True);open(O+r+'/objects.ngc','wb').write(x);return r,len(m),len(x),st[0],st[1],t[0],[y for y in st[2:] if y[2]]
if __name__=='__main__':
    L=[p for p in sorted(glob.glob(glob.escape(B)+'*/*/objects.ngc')) if '/SFX' not in p and '/SEL' not in p]
    with Pool(2) as q:R=q.map(one,L,4)
    json.dump(R,open(O+'../conv.json','w'));print(len(R),'heroes, bytes',sum(r[1] for r in R),'->',sum(r[2] for r in R),'largest',max(r[2] for r in R),'coarser',[r[0] for r in R if r[5]>.0121],'triangles',sum(r[3] for r in R)//len(R),'->',sum(r[4] for r in R)//len(R))
