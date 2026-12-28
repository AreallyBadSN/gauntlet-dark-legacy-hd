# the 39 items the game adds to its levels: 15 of them were typed in wrongly by the developers (level name or position)
import struct,sys
sys.path.insert(0,'@ROOT@/dol')
from gdis import rd
T=0x8012028C
f=lambda v:struct.unpack('>I',struct.pack('>f',v))[0]
tag=lambda s:struct.unpack('>I',s.encode().ljust(4,b'\0'))[0]
#       entry: (new level name or None, new x or None)
FIX={1:(None,172.3),2:(None,-1.2),3:(None,-67.3),5:('A2',179.6),6:('A3',60.6),7:('K2',None),8:('K3',None),9:('K4',None),10:('K1',None),11:('K1',None),13:(None,-111.8),14:(None,-32.0),15:(None,-86.8),37:('J6',None),38:('J6',None)}
def words():
    o=[]
    for i,(t,x) in sorted(FIX.items()):
        a=T+20*i;old=rd(a,20)
        if t:assert old[1:2]!=t[1:].encode();o.append((a,tag(t)))
        if x is not None:o.append((a+8,f(x)))
    return o
if __name__=='__main__':
    for a,w in words():print(hex(a),rd(a,4).hex(),'->','%08x'%w)
