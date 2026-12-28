import struct,sys,re
from capstone import *
b=open("@ROOT@/dol/main.dol","rb").read()
off=struct.unpack(">18I",b[0:72]);adr=struct.unpack(">18I",b[72:144]);sz=struct.unpack(">18I",b[144:216])
def rd(a,n):
    for o,x,s in zip(off,adr,sz):
        if s and x<=a<x+s:return b[o+a-x:o+a-x+n]
S={}
for l in open("@ROOT@/gdl/d/config/GUNE5D/symbols.txt"):
    m=re.match(r"(\S+) = \S+:0x([0-9A-F]+);",l);z=re.search(r"size:0x([0-9A-F]+)",l)
    if m:S[m[1]]=(int(m[2],16),int(z[1],16) if z else 4)
md=Cs(CS_ARCH_PPC,CS_MODE_32|CS_MODE_BIG_ENDIAN);md.skipdata=True
def dis(a,n):
    for i in md.disasm(rd(a,n),a):print(f"{i.address:08X} {i.bytes.hex().upper()} {i.mnemonic} {i.op_str}")
if __name__=="__main__":
    for n in sys.argv[1:]:
        print("==",n,hex(S[n][0]),hex(S[n][1]));dis(*S[n])
