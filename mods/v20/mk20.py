# mk20.py <out.ini> : version 20 = version 15 + the pieces below. Needs ../v15/f/GUNE5D.ini. ONLY=a,b builds with some pieces only (tests)
import sys;sys.path.insert(0,'@ROOT@/v20')
from lib20 import *
raw=open(os.environ.get('BASEINI','@ROOT@/v15/f/GUNE5D.ini'),'rb').read();nl=b'\r\n' if b'\r\n' in raw else b'\n';t=raw.decode().replace('\r\n','\n')
used={int(x,16)|0x80000000 for x in re.findall(r'^04([0-9A-F]{6}) ',t,re.M)}
ONLY=os.environ.get('ONLY','').split(',') if os.environ.get('ONLY') else None
E='[ActionReplay_Enabled]\n';assert t.count(E)==1;SYM={}
def add(key,name,L):
    global t,used
    if ONLY and key not in ONLY:return
    a=[x for x,_ in L];assert len(set(a))==len(a) and not used&set(a),(name,[hex(x) for x in used&set(a)][:8]);used|=set(a)
    t=t.replace(E,sec(name,L)+E+name+'\n')
def cut(name):
    """take a section of an older version out"""
    global t,used
    i=t.index(name+'\n');j=i+1+re.search(r'^[$\[]',t[i+1:],re.M).start();old=t[i:j];t=t[:i]+t[j:];assert t.count(name+'\n')==1;t=t.replace(name+'\n','')
    used={int(x,16)|0x80000000 for x in re.findall(r'^04([0-9A-F]{6}) ',t,re.M)};return {int(a,16)|0x80000000:int(b,16) for a,b in re.findall(r'^04([0-9A-F]{6}) ([0-9A-F]{8})$',old,re.M)}
# 1 a second file while the music plays; both sides of the music in step
F,s=piece('file2',['file2.c','filestub.S'],0x80006608,0x80006A00,dict(back_read=0x800BFB7C));SYM.update(s)
orig(0x800BFAD8,'387D024C');add('file','$Load New Clothes While Music Plays (Rev. 1)',F+[(0x800BFAD8,br(0x800BFAD8,s['t_open'])),hook(0x800D64A8,'ARQPostRequest',s['f_post'])])
for f in ('pieces.py',):
    if os.path.exists(HERE+'/'+f):exec(open(HERE+'/'+f).read())
# times of the pictures on his PC, to see whether the game still slows down anywhere (User\Logs\render_times.txt)
assert t.count('LogRenderTimeToFile = False\n')==1;t=t.replace('LogRenderTimeToFile = False\n','LogRenderTimeToFile = True\n')
out=sys.argv[1];os.makedirs(os.path.dirname(os.path.abspath(out)),exist_ok=True);open(out,'wb').write(t.encode().replace(b'\n',nl))
import json;json.dump(SYM,open(HERE+'/o/sym.json','w'));print(len(re.findall(r'^04',t,re.M)),'lines,',os.path.getsize(out),'bytes')
