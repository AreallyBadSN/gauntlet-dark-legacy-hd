# build the new GUNE5D.ini from the user's current one
import sys;sys.path.insert(0,'@ROOT@/dol')
from build60 import W,FIX
def lines(d):return [f"04{a&0xffffff:06X} {w:08X}" for a,w in sorted(d.items())]
def build(src,dst,extra=None,enable_block=True):
    raw=open(src,'rb').read();crlf=b'\r\n' in raw;t=raw.decode('utf-8').replace('\r\n','\n')
    w=dict(W)
    if extra:w.update(extra)
    old='$Smooth 60 FPS v2 (Rev. 1)\n';new='$Smooth 60 FPS v3 (Rev. 1)\n'
    assert t.count(old)==2,t.count(old)
    i=t.index(old);j=t.index('\n$',i+5)      # end of the v2 block
    block=t[i:j].rstrip('\n');rest=t[j:]
    nb=new+block[len(old):]+'\n'+'\n'.join(lines(w))
    nb+='\n$Shop Sell Fix (Rev. 1)\n'+'\n'.join(lines(FIX['shop']))+'\n$Full Block (Rev. 1)\n'+'\n'.join(lines(FIX['block']))
    t=t[:i]+nb+rest
    k=t.index('[ActionReplay_Enabled]');head,tail=t[:k],t[k:]
    tail=tail.replace(old,new+'$Shop Sell Fix (Rev. 1)\n'+('$Full Block (Rev. 1)\n' if enable_block else ''))
    t=head+tail
    open(dst,'wb').write(t.replace('\n','\r\n').encode() if crlf else t.encode())
    return t
if __name__=='__main__':
    t=build('@WORK@/out/dolphin_inv3/GUNE5D.ini','@WORK@/out/dolphin_v3/GUNE5D.ini')
    import re
    # check: no address is written by two enabled codes
    en=[l[1:].strip() for l in t.split('[ActionReplay_Enabled]')[1].split('\n[')[0].splitlines() if l.startswith('$')]
    print('enabled',en)
    codes={};cur=None
    for l in t.split('[ActionReplay]')[1].split('\n[')[0].splitlines():
        if l.startswith('$'):cur=l[1:].strip();codes[cur]=[]
        elif re.match(r'^[0-9A-F]{8} [0-9A-F]{8}$',l.strip()):codes[cur].append(l.strip())
        elif l.strip():print('odd line',repr(l))
    seen={}
    for n in en:
        if n not in codes:print('MISSING',n);continue
        for l in codes[n]:
            a=l[:8]
            if a in seen:print('CLASH',a,n,seen[a])
            seen[a]=n
    print({n:len(codes[n]) for n in en if n in codes},'total',len(seen))
