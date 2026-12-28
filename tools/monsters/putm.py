# puts converted monsters into the test copy gameM, filled up to the old size, so that the disc keeps its layout and all test states fit
import sys,os
R='@ROOT@/run/game%s/files/Gauntlet/MONSTERS/%s/objects.ngc'
for k in sys.argv[1:]:
    b=open('@ROOT@/mon/out/'+k+'/objects.ngc','rb').read();n=os.path.getsize(R%('A',k));assert len(b)<=n,(k,len(b),n)
    f=R%('M',k);os.remove(f);open(f,'wb').write(b+bytes(n-len(b)))
