/* 9  Join at any time, as in the arcade: START on a free controller opens a small choice in that player's box while the others play on.
      Left/right: the heroes of the memory card that nobody plays right now, then a new hero of each class. A or START: play, B: back.
      A fallen hero can come back with START after ten seconds, as he was at the start of the level.
      Takes the place of the call of do_players while a level runs (not in the tower and not in the secret stages). */
#include "g.h"
#define W(a) (*(volatile s32*)(a))
typedef struct{u32 magic,frame;u8 on[4],pick[4];s16 t[4],dead[4],hint,pad;}JV;
#define V ((JV*)0x800A8740)
#define BACKON W(0x800A8780)                    /* switch of the cheat list: 1 = fallen heroes can come back */
#define JMAGIC 0x4A4F494E
#ifndef MAXLV
#define MAXLV 99
#endif
#define FRAME ((u32)W(0x80344580))
#define TICKS W(0x8034457C)
#define MASK W(0x80344824)
#define REC ((u8*)W(0x80343C74))                /* the game's own copy of the save file: 8 heroes of 5172 bytes from 40, list from 41416 */
#define STATE(p) I(p,0xE8)
#define MOT(p) I(p,0x3338)
#define SLOT(p) I(p,0x3358)
#define ICON_A ((u8*)W(0x80344E48))
#define ICON_B ((u8*)W(0x80344E44))
#define BANK(c) ((const char*)0x801200B0+4*(c))     /* "WAR", "VAL", ... */
static const char CN[16][10]={"Warrior","Valkyrie","Wizard","Archer","Dwarf","Knight","Sorceress","Jester","Minotaur","Falconess","Jackal","Tigress","Ogre","Unicorn","Medusa","Hyena"};
#define PADOF ((s32*)0x8011A258)                /* player -> controller, controller -> player; -1: none */
#define PLOF ((s32*)0x8011A268)
#define LEVELS ((u32*)0x802407B8)
extern s32 do_players(void),new_start(s32),new_ctrl(u32,s32),LevelToExp(s32),AudioBankLoadName(const char*,const char*,s32);
extern void abort_player(s32),clear_player(s32,s32),player_get_from_save(u8*,s32),player_store_in_save(u8*),change_player(s32,s32),PlayerUpdateAtts(u8*,s32,void*),PlayerRestoreState(s32),setup_player_display(s32);
extern void mbInitBlitEntry(void*,u32,s32);extern u32 MBOX_FindTexture_Err(const char*,void*,s32);extern void AudioCursorV(void),AudioCursorSelect(void);extern f32 MBSetFontZ(f32);extern u8*MBNewTempBlit(u8*,s32,s32,s32,s32);extern void*memcpy(void*,const void*,u32);extern s32 b_room(void);
static s32 leaving(void){return W(0x803447B4)||W(0x8034481C)||W(0x80344AF0)||W(0x803447D0)>=10;}      /* somebody is in the exit, the level is over */
static s32 running(void){                       /* nothing stops the game: no pause, no menu, no camera scene, no message, no save on its way */
    s32 w=W(0x803448D0);
    return w!=13&&w!=12&&!(W(0x80344568)|W(0x80344770)|W(0x803443B4)|W(0x803447BC)|W(0x803447B8)|W(0x80344A98)|W(0x80344CC4)|W(0x80344A30)|W(0x80002F40))&&!leaving();
}
static s32 can(s32 i,s32 k){                    /* choice k for player i: 0-7 a hero of the card, 8-15 a new one */
    u8*r=REC,*n;s32 j;
    if(k>7)return 1;
    if(!r||W(r+4)!=0x4F4B4159||W(r+41416+16*k)<0)return 0;
    n=r+40+k*5172;if(n[0]<=' '||(n[0]=='E'&&n[1]=='m'&&n[2]=='p'&&n[3]=='t'&&n[4]=='y'))return 0;
    for(j=0;j<4;j++)if(j!=i&&(STATE(PL(j))||V->on[j])&&SLOT(PL(j))==k&&!I(PL(j),0x334C)&&!I(PL(j),0x3350))return 0;
    return 1;
}
static void image(u8*p){memcpy(p+0x1ECC,p+0xA80,5172);}
static void show(s32 i){                        /* put the chosen hero into the player's place and his name, level, gold and health into the box */
    u8*p=PL(i);s32 k=V->pick[i],c,j,used,l;
    clear_player(i,1);
    if(k<8){
        memcpy(p+0xA80,REC+40+k*5172,5172);player_get_from_save(p,-1);p[0xA8B]=1;image(p);
        for(j=0;j<256;j++)p[0x1DB4+j]&=0xF0;
        SLOT(p)=k;
    }else{
        *(u32*)(p+0xA80)=0x47554553;*(u32*)(p+0xA84)=0x54000000;                 /* GUEST */
        change_player(i,k-8);
        for(used=j=0;j<4;j++)if(j!=i&&(STATE(PL(j))||V->on[j]))used|=1<<I(PL(j),4);
        for(c=i;used>>(c&3)&1;c++);
        I(p,4)=c&3;
        l=(s32)F(W(0x8034483C),0x9C);if(l<1)l=1;if(l>MAXLV)l=MAXLV;                                  /* as strong as this level asks for, like the heroes of the demo */
        I(p,0x3324)=l;I(p,0x1EC0)=LevelToExp(l);PlayerUpdateAtts(p,k-8,0);F(p,0x1EB4)=100.0f*(l-1)+500.0f;
        player_store_in_save(p);p[0xA8B]=0;image(p);SLOT(p)=-1;
    }
    *(s16*)(p+0x1F4)=0;
    STATE(p)=2;MOT(p)=10;setup_player_display(i);STATE(p)=0;MOT(p)=0;
    mbInitBlitEntry(*(void**)(0x80275A84+24*i),MBOX_FindTexture_Err("S4",0,1),0);     /* the background with his class comes with his model, which isn't here yet */
}
static void pick(s32 i,s32 d){JV*v=V;s32 k=v->pick[i];do k=(k+d)&15;while(!can(i,k));v->pick[i]=k;show(i);}
static void voice(s32 i){                       /* his voice. The game would stop the music for that: only when there is no memory for a second file */
    char b[12];s32 s=W(0x803442A4);
    sprintf(b,"PLAYER%d",i+1);W(0x803442A4)=s||b_room();AudioBankLoadName(b,BANK(I(PL(i),8)),2);W(0x803442A4)=s;
}
static void menu(s32 i){
    JV*v=V;u8*p=PL(i);
    if(v->on[i]==2){v->on[i]=0;STATE(p)=3;return;}
    v->t[i]+=TICKS;
    if(new_ctrl(0x2040000,i)&&v->t[i]>8){AudioCursorSelect();voice(i);v->on[i]=2;return;}
    if(new_ctrl(0x8000000,i)||v->t[i]>1200){v->on[i]=0;abort_player(i);return;}
    if(new_ctrl(0x10000003,i)){pick(i,-1);AudioCursorV();v->t[i]=9;}
    else if(new_ctrl(0x2000000C,i)){pick(i,1);AudioCursorV();v->t[i]=9;}
}
static void say(s32 i,s32 y,const char*t){DrawTextKeepScale(1.2f,-(128*i+64),y,1,0xFFFFFF,t);}
s32 t_join(void){
    JV*v=V;s32 i,j,r,m,ok;f32 z;char b[16];u8*p,*pad;u32 now=FRAME;
    if(v->magic!=JMAGIC)for(i=0;i<sizeof(JV)/4;i++)((u32*)v)[i]=0;
    if(v->magic!=JMAGIC||now-v->frame>30){for(i=0;i<4;i++){v->on[i]=0;v->t[i]=0;}v->magic=JMAGIC;v->hint=600;}      /* a new level, or after a pause: the time of the fallen goes on */
    v->frame=now;ok=running();
    if(ok){
        new_start(-1);
        for(i=0;i<4;i++){
            p=PL(i);
            if(v->on[i])menu(i);
            else if(STATE(p)==0&&MASK>>i&1){v->on[i]=1;v->t[i]=0;v->pick[i]=15;pick(i,1);}
            if(STATE(p)!=0xB)v->dead[i]=0;
            else if(BACKON==1&&(v->dead[i]+=TICKS)>600){
                v->dead[i]=601;
                if(new_ctrl(0x40000,i)&&W(0x80344760)>0){PlayerRestoreState(i);MOT(p)=0;STATE(p)=3;v->dead[i]=0;}
            }
        }
    }
    r=do_players();
    if(r||leaving())for(i=0;i<4;i++)if(v->on[i]){v->on[i]=0;abort_player(i);}
    if(!ok||!running())return r;
    z=MBSetFontZ(63990.0f);
    for(i=0;i<4;i++){
        s32 x=128*i;p=PL(i);
        if(v->on[i]){
            say(i,0x11C,CN[I(p,0xC)&15]);
            MBNewTempBlit(ICON_A,x+22,0x127,13,13);DrawTextKeepScale(1.2f,x+37,0x12A,1,0xFFFFFF,"Play");
            MBNewTempBlit(ICON_B,x+70,0x127,13,13);DrawTextKeepScale(1.2f,x+85,0x12A,1,0xFFFFFF,"Back");
            if(now&16){DrawTextKeepScale(1.6f,-(x+11),0x155,1,0xFFFFFF,"<");DrawTextKeepScale(1.6f,-(x+117),0x155,1,0xFFFFFF,">");}
        }else if(STATE(p)==0xB&&BACKON==1&&W(0x80344760)>0){
            j=v->dead[i];
            if(j<=600){sprintf(b,"Back in %d",(659-j)/60);say(i,0x12A,b);}
            else if(now&32)say(i,0x12A,"Press START");
        }
    }
    pad=(u8*)W(0x80344040);
    for(m=i=0;i<4&&pad;i++,pad+=12){            /* a free controller: in which box would its hero appear? */
        s8 e=(s8)pad[10];
        if(PLOF[i]>=0||(e!=0&&e!=-3))continue;
        if(LEVELS[i])v->hint=600;
        for(j=i;j<i+5;j++)if(PADOF[j&3]<0&&!(m>>(j&3)&1))break;
        if(j==i+5)continue;
        j&=3;m|=1<<j;
        if(STATE(PL(j))==0&&v->hint>0&&now&32)say(j,0x154,"Press START");
    }
    if(v->hint>0)v->hint-=TICKS;
    MBSetFontZ(z);
    return r;
}
