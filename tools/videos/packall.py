import os,time,sys
import enc,pack
sys.path.insert(0,'@ROOT@/vid/up')
ORDER='OPENING TITLE2 midway WAR_DWA VAL_KNI WIZ_SOR JES_ARC MovieA1 MovieA3 MovieB1 MovieB4 MovieC1 MovieC4 MovieD1 MovieD3 MovieG1 MovieG4 MovieH1 MovieI1 MovieI3 MovieJ1 MovieJ3 MovieK1 MovieK3 LANTERN JAVELIN ICEAXE FSCROLL LAMP BELLOWS GOODBOOK scimitar SOULSAVE VICTORY GARM FAIL'.split()
F='@ROOT@/vid/final/'
while 1:
    todo=[n for n in ORDER if not os.path.exists(F+n+'.hd')]
    if not todo:print('ALL PACKED',flush=True);break
    r=[n for n in todo if os.path.exists(enc.UP+n+'.mkv') and os.path.exists(enc.UP+n+'.json')]
    if not r:time.sleep(20);continue
    pack.pack(r[0],4,F+r[0]+'.tmp');os.rename(F+r[0]+'.tmp',F+r[0]+'.hd')
