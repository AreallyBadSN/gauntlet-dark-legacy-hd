# 2 teleporter pads
F,s=piece('tele',['tele.c','telestub.S'],0x8000A638,0x8000B000);SYM.update(s)
add('tele','$Teleporter Pads Always Answer (Rev. 1)',F+[hook(0x800873C4,'fn_8005B8B0',s['t_pad']),hook(0x80087414,'PointVisible',s['t_vis']),hook(0x800824E0,'DoTransporter',s['t_tele'])])
# 3 traps hurt monsters; 0x8005D570: a trap is no wall for them any more (0x80008680-0x800086E4: times)
F,s=piece('trap',['trap.c'],0x80008000,0x80008680);SYM.update(s);orig(0x8005D570,'40820044')
add('trap','$Traps Hurt Monsters (Rev. 1)',F+[hook(0x8005B9A8,'fn_800606FC',s['t_items']),(0x8005D570,0x40820038)])
# 4 Back in the menu after a level (takes the place of the menu of version 13; old save states still hold that code)
MN='$Save Menu on the Inventory Page (Rev. 1)';OM=cut(MN)
bg={m[1]:int(m[0],16) for m in re.findall(r'^(\S+) \S (\S+)',nm('@ROOT@/v8f/bg.elf'),re.M)}['bg_menu']
F,s=piece('menu17',['menu17.c'],0x8000B780,0x8000CF40,dict(bg_menu=bg));SYM.update(s)
ML=F+[hook(0x8006cc60,'MBNewTempBlit',s['t_icon']),hook(0x8006cc78,'DrawGlowText',s['t_cont']),hook(0x80098e54,'init_panel_blits',s['t_begin']),hook(0x80098e90,'init_inventory_panel',s['t_leave']),
  hook(0x80054c64,'init_player_select',s['t_sel']),hook(0x8008cb64,'do_optmenu',s['t_opt']),hook(0x8008e22c,'ShowLoading',s['t_load']),hook(0x80054c40,'do_shop',s['t_shop'])]
assert {a for a in OM if a>=0x80010000}=={a for a,_ in ML if a>=0x80010000}-{0x80054c40}
add('menu',MN,ML)
# 5 faster drawing, all strips facing the same way. The loop of version 15 stays for the other cases, only its two entrances change
def drop(a):
    """take one line of an older section out: a new one takes its place"""
    global t,used
    k=re.findall(r'^04%06X [0-9A-F]{8}\n'%(a&0xffffff),t,re.M);assert len(k)==1,hex(a);t=t.replace(k[0],'',1);used.discard(a)
if not ONLY or 'draw' in ONLY:
    F2,s2=piece('fdc',['fd.c'],0x800E22AC,0x800E2740,dict(pkt=0x800E0C9C),'-Os')
    F,s=piece('fd',['fd.S'],0x800DE928,0x800DFA98,dict(back_list=0x800C54F4,t_fast_old=0x8010D210,moving=s2['moving']));F+=F2;SYM.update(s);SYM.update(s2);s=dict(s,**s2)
    drop(0x800C4D14);drop(0x800C3F58);orig(0x800C4D14,'48000774');orig(0x800C3F58,'7C0802A6')
    add('draw','$One Side for All Strips (Rev. 1)',F+[(0x800C4D14,br(0x800C4D14,s['t_fast2'])),(0x800C3F58,br(0x800C3F58,s['draw2']))])
# 6 matrices, no dummy points
F,s=piece('ps',['ps.S'],0x800E1C44,0x800E1E80);SYM.update(s)
JM=[('mat44Mult__FR5mat44R5mat44R5mat44','7C0802A6','t_mat44'),('vec4ApplyTransBody__FR4vec4R5mat44R4vec3','7C0802A6','t_trans'),('__GXSendFlushPrim','806D85B8','t_noflush')]
for n,h,_ in JM:orig(S[n][0],h)
add('ps','$Faster Small Routines (Rev. 1)',F+[(S[n][0],br(S[n][0],s[k])) for n,h,k in JM])
# 6b a model that takes the place of another one: the old one gives back its colour tables first (version 19)
F,s=piece('reuse',['reuse.S'],0x80007060,0x80007100,dict(back_reuse=0x800B7BD4));SYM.update(s);orig(0x800B7BC4,'3C60802A38000002579828349 01D000C'.replace(' ',''))
add('reuse','$Clean Change of Heroes and Clothes (Rev. 1)',F+[(0x800B7BD0,br(0x800B7BD0,s['t_reuse']))])
# 8 a ring in the player's colour under each hero (0x80007300-0x80007400: the four models, 0x80008318: the points)
import ring as RG
RB,RQ=RG.ring();RL=[(0x80008318+i,struct.unpack('>I',RB[i:i+4])[0]) for i in range(0,len(RB),4)];assert 0x80008318+len(RB)<=0x80008680
CC+=['-DRINGQ=%d'%RQ,'-DRINGA=%s'%os.environ.get('RINGA','40')]
F,s=piece('ring',['ring.c','ringstub.S'],0x80007078,0x80007300,dict(ring_data=0x80008318));SYM.update(s);orig(0x80079A40,'38800000')
add('ring','$Color Rings Under the Heroes (Rev. 1)',RL+F+[hook(0x8007B494,'MBNewObject',s['t_ring']),(0x80079A40,0x38800001)])
# 11 a little more room between the heroes. The camera goes back as they walk apart, up to the largest distance of the level times this number
#    (0x80343CE4, original 0.9375 = 30 of 32); there the edge of the picture stops them. Places with a distance of their own and boss fights stay as they are
ROOM=float(os.environ.get('ROOM','1.0625'));orig(0x80343CE4,'3F700000')
add('room','$A Little More Room Between the Heroes (Rev. 1)',[(0x80343CE4,struct.unpack('>I',struct.pack('>f',ROOM))[0])])
# 9 joining in the middle of a level. The diagnosis menu of the makers (0x800A573C-0x800A87C8) can't be reached in the finished game: its place is free
orig(0x80054CB4,'%08X'%bl(0x80054CB4,0x800A825C));orig(0x800680F8,'%08X'%bl(0x800680F8,0x800A8490));orig(0x800681EC,'%08X'%bl(0x800681EC,0x800A825C))
add('diag','$Leave Out the Makers\' Test Menu (Rev. 1)',[(0x80054CB4,0x38600000),(0x800680F8,0x60000000),(0x800681EC,0x38600001)])
F,s=piece('bank',['bank.c'],0x800A5740,0x800A5A00);SYM.update(s)
add('bank','$Voices of New Heroes While Music Plays (Rev. 1)',F+[hook(0x800D2880,'FileBufStart',s['b_start']),hook(0x800D2890,'FileBufReopen',s['b_reopen']),hook(0x800D2990,'FileBufClose',s['b_close']),hook(0x800D45A0,'sceRead',s['b_read'])])
if os.environ.get('MAXLV'):CC+=['-DMAXLV='+os.environ['MAXLV']]          # tests only: my copy of the disc doesn't have the clothes of every level
F,s=piece('join',['join.c'],0x800A7400,0x800A8700,dict(b_room=s['b_room']));SYM.update(s)      # version 19 had it at 0x800A5A00: save states made with it still hold that code
add('join','$Join at Any Time (Rev. 1)',F+[hook(0x8005499C,'do_players',s['t_join'])])
add('back','$Fallen Heroes Can Come Back (Rev. 1)',[(0x800A8780,1)])
# 12 rounder monsters: models in the compact form (mon/idx.py), and faster drawing of them. Models in the old form are drawn as before
F,s=piece('idx',['idx.S','idx.c'],0x800A6780,0x800A7400,dict(back_idx=0x800C496C,end_idx=0x800C5500,back_same=0x800E07E0,same_no=0x800E0BE8,same_yes=0x800E0C10),'-O2');SYM.update(s)
orig(0x800C4968,'801C0000');drop(0x800E07DC)
add('idx','$Rounder Monsters (Rev. 1)',F+[(0x800C4968,br(0x800C4968,s['t_idx'])),(0x800E07DC,br(0x800E07DC,s['t_same']))])
# 14 the two heroes of a double attack let go of each other before the model of one is taken away
F,s=piece('safe',['safe.c'],0x800A8200,0x800A8300);SYM.update(s)
add('safe','$Safe Way Out of a Double Attack (Rev. 1)',F+[hook(a,'remove_player_geo',s['t_leave']) for a in(0x80079088,0x8007942C,0x800796D0)])
# 7 lines that change the program only have to run once: every section first looks at a mark, which the last section sets.
#   The mark takes the place of a constant of the unused debugger (0x80117868). When the game loads itself again after a reset, this place is
#   read from the disc after all program parts, so the lines run again; its value depends on all lines
MARK=0x80117868
def once():
    """program lines run only while the mark is missing, all of them: after a reset the game loads itself again, and a jump into one of my
    routines must not come back before the routine itself does. Numbers in the game's data are still written in every picture; if such a
    number is the address of a routine of mine, only when the mark is there."""
    global t
    import hashlib
    a=t.index('[ActionReplay]\n')+len('[ActionReplay]\n');b=t.index('[ActionReplay_Enabled]\n');body=t[a:b];H=int(hashlib.sha1(body.encode()).hexdigest()[:8],16)|1
    neq='%08X %08X'%(0xD4000000|MARK&0x1FFFFFF,H);eq='%08X %08X'%(0xCC000000|MARK&0x1FFFFFF,H);o=[];n=[0,0];late=[]
    for s in re.split(r'(?m)^(?=\$)',body):
        L=s.rstrip('\n').split('\n')
        if not s.startswith('$') or not any(re.match(r'^04[0-9A-F]{6} ',x) and int(x[2:8],16)<0x111000 for x in L[1:]):
            assert not any(re.match(r'^04[0-9A-F]{6} ',x) and 0x80000000<=int(x[9:],16)<0x80111000 for x in L[1:]),L[0];o.append(s);n[0]+=max(0,len(L)-1);continue
        assert all(re.match(r'^04[0-9A-F]{6} [0-9A-F]{8}$',x) for x in L[1:]),L[0]
        code=[x for x in L[1:] if int(x[2:8],16)<0x111000];data=[x for x in L[1:] if x not in code];ptr=[x for x in data if 0x80000000<=int(x[9:],16)<0x80111000];data=[x for x in data if x not in ptr];late+=ptr
        o.append('\n'.join([L[0]]+data+[neq]+code)+'\n');n[0]+=len(data)+1;n[1]+=len(code)
    N1='$Pointers to the New Routines (Rev. 1)';N2='$Run the Lines Above Only Once (Rev. 1)';new=(N1+'\n'+eq+'\n'+'\n'.join(late)+'\n' if late else '')+N2+'\n04%06X %08X\n'%(MARK&0xffffff,H)
    t=t[:a]+''.join(o)+new+t[b:]
    i=t.index('[ActionReplay_Enabled]\n');j=t.find('\n[',i+5);j=len(t) if j<0 else j+1;t=t[:i]+t[i:j].rstrip('\n')+'\n'+(N1+'\n' if late else '')+N2+'\n'+t[j:]
    print('every picture',n[0]+len(late)+2,'lines, once',n[1],'pointers',late,'mark %08X'%H)
if not ONLY or 'once' in ONLY:once()
