# menus.py [look]: letters, digits, names and signs of the menus and the bar at the bottom
import sys,json,os,re;sys.path.insert(0,'@ROOT@/tx')
from make import *
OUT='@ROOT@/tx/out/menus';os.makedirs(OUT,exist_ok=True);C=json.load(open('@ROOT@/tx/cat.json'))
FONT=re.compile(r'^(FONT32|FONT32_PARCH|FONT32_GLOW|FONT32GAR\d|INITIALS|NAMEFONT|8HIFONTS|CREDITS)$');TINY=re.compile(r'^(SCORE|SCORATT|SCORATT8|SHOPATT\d|[A-Z]{3}_NAME)$')
SIGN=re.compile(r'^(BADFRUIT|BADMEAT|COINHUD|FRUIT|GOLD|GOLDNICON|JUNK|KEY|KEY_RING|LEGEND|MAGIC|MEAT|SPECIALS|IT|TRBO_FULL\w*|TURBO_\w+|THERM\w+|SLIDER|MARKER_\w+|SELSCRN_\w+|CONTROLER_\d|SCROLL_A|TRANSITION_SCREEN|LOGO_B|EMPTY_BAR|PINK_BAR|S3|ATT_GLOW)$')
def letters(a,f,s=.7,glow=False):
    """letters keep every part, only the outline gets smooth"""
    A=a[...,3].astype(np.float32)/255;b=icon(np.dstack([fill(a[...,:3],a[...,3]),np.full(A.shape,255,np.uint8)]),f,s=(.4,.55)) if a[...,:3][a[...,3]>0].std()>2 else np.dstack([cv2.resize(fill(a[...,:3],a[...,3]),None,fx=f,fy=f,interpolation=cv2.INTER_LINEAR),np.zeros((A.shape[0]*f,A.shape[1]*f),np.uint8)])
    part=((a[...,3]>16)&(a[...,3]<239)).mean()/max((a[...,3]>16).mean(),.001)
    al=np.clip(cv2.resize(A,None,fx=f,fy=f,interpolation=cv2.INTER_CUBIC),0,1) if part>.75 or glow else edge(A,f,s)
    b[...,3]=(al*255+.5).astype(np.uint8);return b
T=[]
for n in C:
    nm=[y for x in C[n]['use'] if x[0] in('STATIC','SELECT','CREDITS','TITLE') for y in (x[2] or [])]
    if os.path.exists('@ROOT@/tx/out/shop/'+n+'.dds'):continue
    k='font' if any(FONT.match(y) for y in nm) else 'tiny' if any(TINY.match(y) for y in nm) else 'sign' if any(SIGN.match(y) for y in nm) else ''
    if k:T.append((k,nm[0],n))
T.sort()
if __name__=='__main__':
    LOOK=len(sys.argv)>1;ims=[]
    for k,nm,n in T:
        p=OUT+'/'+n+'.dds'
        if os.path.exists(p) and not LOOK:continue
        a=by_name(C,n);b=letters(a,8,glow='GLOW' in nm) if k=='font' else letters(a,16,.6) if k=='tiny' else icon(a,8 if max(a.shape[:2])>16 else 16,s=(.4,.55));dds(b,p);print(k,nm,n,a.shape,b.shape,flush=True)
