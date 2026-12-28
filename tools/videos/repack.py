# put the current player into the packed movies without coding them again
import sys,glob
from pack import module,DATA
import struct
for f in glob.glob('@ROOT@/vid/final/*.hd'):
    b=bytearray(open(f,'rb').read());fr,_,_,a,_,_,_,z=struct.unpack('>8I',b[32:64]);assert z==len(b)-DATA;b[:DATA]=module(fr,a,z,struct.unpack('>I',b[DATA:DATA+4])[0]);open(f,'wb').write(b)
print('ok')
