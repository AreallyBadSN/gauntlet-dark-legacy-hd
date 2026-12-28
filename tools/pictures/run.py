# run.py <group> <part> <parts>: makes all pictures of a group; what is there already is skipped
import sys,json,os,re,time;sys.path.insert(0,'@ROOT@/tx')
from make import *
G,K,KN=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]);OUT='@ROOT@/tx/out/'+G;os.makedirs(OUT,exist_ok=True)
C=json.load(open('@ROOT@/tx/cat.json'));R=json.load(open('@ROOT@/tx/plan.json'))
SOFT=re.compile('SKY|CLOUD|WATER|RAPID|RIVER|MYST|MIST|FOG|HAZE|SMOKE|GLOW|LIGHTRAY|LITERAY|BEAM|FLAME|FIRE|LAVA|LYTE|AURORA|SHADOW|THUNDER|HORIZ|SPLASH|FOAM|FALLS|STREAM|OCEAN|SEA')
if G=='levels':T=[(n,R[n]['f']) for n in R if R[n]['f']>4]
elif G=='rest':T=[(n,4) for n in R if R[n]['f']==4 and R[n]['pack'] is not True]
else:
    T=[];keep=re.compile('^(S1_|S2_|SHP_|SHOP_TOP|SHOP_SCROLL|MORE_|WINDOW_EMPTY|BUTTON_|COIN$|HEART$|KEY_ICON|POTION_ICON|S4_FRAME|BILLOWS|BOOK|CLAW|FANGS|FEATHER|FIRE_SCROLL|ICE_AX|JAVILIN|LAMP|LANTERN|SCIMITAR|SOUL_SAV|SM_|RUNE|BK_RUNE|CHECK_MARK|MENU_MARKER|ARROWS$|CRYSTAL$|[A-Z]+_PIECE|[A-Z]+_CRYSTLE)')
    for n in C:
        nm=[y for x in C[n]['use'] if x[0] in('SELECT','INVENTORY','STATIC') for y in x[2]]
        if any(keep.match(y) for y in nm):T.append((n,8 if max(C[n]['w'],C[n]['h'])>16 else 16))
T.sort(key=lambda t:(C[t[0]]['w']*C[t[0]]['h'],C[t[0]]['w'],t[1],t[0]));T=T[K::KN];t0=time.time();done=0
print(G,len(T),flush=True)
for k,(n,f) in enumerate(T):
    p=OUT+'/'+n+'.dds'
    if os.path.exists(p):continue
    a=by_name(C,n)
    if G=='shop':
        nm=' '.join(y for x in C[n]['use'] for y in x[2])
        if re.search('S1_PLYR|S2_PLYR',nm):b=up(a,f)
        elif re.search('SHOP_SCROLL',nm):
            b=up(a,f);b[...,3]=(edge(a[...,3].astype(np.float32)/255,f,.6)*255+.5).astype(np.uint8)
        else:b=icon(a,f,s=(.5,.7) if max(a.shape[:2])<=32 else (.35,.5))
    else:
        r=R[n];part=((a[...,3]>16)&(a[...,3]<239)).mean();soft=r['d']<1.5 or r['ani'] or part>.35 or bool(SOFT.search(r['name']))
        if 'A5' in r['lv'] and r['w']==256 and r['d']<1.5:b=up_soft(a,f)
        elif soft and r['d']<1.5:b=((up(a,f).astype(np.uint16)+up_soft(a,f)+1)//2).astype(np.uint8)
        elif soft:b=up_soft(a,f,(.7,.45))
        else:b=up(a,f)
    dds(b,p);done+=1
    if done%20==0:print(k+1,'of',len(T),round((time.time()-t0)/done,2),'s each',time.strftime('%H:%M:%S'),flush=True)
print('ALL DONE',done,time.strftime('%H:%M:%S'),flush=True)
