# fdis.py <function or address> [bytes]: machine code with the names of the called functions
import sys,re;sys.path.insert(0,'@ROOT@/dol')
from gdis import S,dis
import io,contextlib,bisect
A=sorted((v[0],k) for k,v in S.items() if v[0]);K=[x[0] for x in A]
nm=lambda a:'%s+%x'%(A[bisect.bisect_right(K,a)-1][1],a-A[bisect.bisect_right(K,a)-1][0])
def show(a,n):
    f=io.StringIO()
    with contextlib.redirect_stdout(f):dis(a,n)
    for l in f.getvalue().split('\n'):
        m=re.search(r'\bbl? 0x([0-9a-f]{8})',l)
        print(l+('   ; '+nm(int(m[1],16)) if m else ''))
if __name__=='__main__':
    x=sys.argv[1];a,n=S[x] if x in S else (int(x,16),64)
    show(a,int(sys.argv[2],0) if len(sys.argv)>2 else n)
