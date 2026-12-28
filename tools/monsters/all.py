# converts every monster; OUT folder and settings from the environment (TOL, CAP, IDENT)
import sys,os,time,json,traceback;sys.path.insert(0,'@ROOT@/mon')
import idx
from multiprocessing import Pool
R='@ROOT@/run/game8/files/Gauntlet/MONSTERS/';OUT=os.environ.get('OUT','@ROOT@/mon/out/')
def one(k):
    t=time.time()
    try:x=idx.convert(R+k+'/objects.ngc',OUT+k+'/objects.ngc')
    except Exception as e:return k,dict(error=traceback.format_exc()[-400:]),time.time()-t
    return k,x,time.time()-t
if __name__=='__main__':
    K=sorted((os.path.getsize(r+'/objects.ngc'),r[len(R):]) for r,_,f in os.walk(R) if 'objects.ngc' in f);K=[k for _,k in K]
    if len(sys.argv)>2:K=sys.argv[2].split(',')
    res={}
    with Pool(int(sys.argv[1])) as p:
        for k,x,s in p.imap_unordered(one,K):res[k]=x;print(k,x,'%.0f s'%s,flush=True)
    json.dump(res,open(OUT+'../'+os.path.basename(OUT.rstrip('/'))+'.json','w'))
    ok=[x for x in res.values() if x and 'old' in x];print(len(ok),'files',sum(x['old'] for x in ok),'->',sum(x['new'] for x in ok),'errors',[k for k,x in res.items() if x and 'error' in x],'nothing to do',[k for k,x in res.items() if not x])
