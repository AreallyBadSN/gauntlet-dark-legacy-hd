#include "g.h"
/* 6  Save, Change, Load, Quit and Done stand at the bottom of the inventory page that ends the shop after a level.
      Done goes on to the tower; the others open the game's own screen right at that step. */
extern void AudioCursorV(void);extern s32 new_ctrl(u32,s32);extern u8*MBNewTempBlit(u8*,s32,s32,s32,s32);extern s32 do_optmenu(u8*,s32);
extern void init_inventory_panel(s32),init_panel_blits(s32),init_player_select(s32);extern u8*lbl_80344E48_;extern s32 lbl_80344C0C_;extern u32 player_sumner_desc_;extern u8 lbl_80121688[];
typedef struct{u32 magic;s32 ch[4],pend[4];u32 frame,qf;s16 q[4];u8 asked,done,pad[2];}MV;   /* 56 bytes, up to 0x80008778; first part as in v12, so that older save states fit */
#define M ((MV*)0x80008740)
#define YSAVE 0xCA
#define MMAGIC 0x4D4E5531
#define W(a) (*(volatile s32*)(a))
#define LASTBOSS (W(0x803448AC)==8&&W(0x803448A8)==3)                        /* Garm was the last level: credits follow, no tower */
extern s32 bg_menu(s32 i,s32 slot),ShowLoading(void);                        /* background save: -1 writing, 1 done, 0 failed */
static s32 unsaved(s32 i){                                                    /* auto-save is on, progress not written yet, same name in the save slot */
    u8*p=PL(i);s32 c=I(p,0x3358);
    return W(0x80002F3C)==1&&!p[0xA8B]&&(u32)c<8&&I(p,0xA80)==W(0x80274580+c*16)&&I(p,0xA84)==W(0x80274584+c*16);
}
static s32 page(s32 i){return gGameMode_==MG_SHOP&&lbl_80344C0C_==0&&(u32)i<4&&I(PL(i),0xA64)==10;}      /* the inventory page after a level, not the one from the tower menu */
static void chk(void){MV*v=M;s32 i;if(v->magic!=MMAGIC){v->magic=MMAGIC;for(i=0;i<4;i++){v->ch[i]=4;v->pend[i]=0;}}}
static const s16 X[5]={19,66,19,66,50},Y[5]={263,263,276,276,289};
static const char T[5][8]={"Save","Change","Load","Quit","Done"};
static const s8 N[3][5]={{4,4,0,1,2},{2,3,4,4,0},{1,0,3,2,4}};             /* up, down, left or right */
static const s16 C[5]={1002,1003,1001,1004,1005};
void t_cont(f32 sc,s32 x,s32 y,const char*t){
    s32 i=x>>7,c,n,k;u32 h;MV*v=M;
    if(!page(i)){DrawGlowText(sc,x,y,t);return;}
    chk();c=n=v->ch[i];h=U(PL(i),0xF0);
    if(new_ctrl(0x40000030,i))n=N[0][c];else if(new_ctrl(0x800000C0,i))n=N[1][c];else if(new_ctrl(0x30000000|0xF,i))n=N[2][c];
    if(n==1&&h&&h!=player_sumner_desc_)n=c==3?4:c;                            /* special looks can't be changed, as in the game's own menu */
    if(n!=c){v->ch[i]=c=n;AudioCursorV();}
    x&=~127;
    for(k=0;k<5;k++){
        if(k==c){MBNewTempBlit(lbl_80344E48_,x+X[k]-14,Y[k]-1,13,13);DrawGlowText(0.45f,x+X[k],Y[k],T[k]);}
        else DrawTextKeepScale(0.45f,x+X[k],Y[k],6,0xC04000,T[k]);
    }
}
void t_icon(u8*tx,s32 x,s32 y,s32 w,s32 h){if(!page(x>>7))MBNewTempBlit(tx,x,y,w,h);}
void t_begin(s32 i){chk();M->ch[i]=4;M->pend[i]=0;init_panel_blits(i);}
void t_leave(s32 i){chk();M->pend[i]=lbl_80344C0C_==0?C[M->ch[i]]:0;init_inventory_panel(i);}
void t_sel(s32 mode){s32 i;chk();init_player_select(mode);for(i=0;i<4;i++)if(I(PL(i),0xE8)!=2||I(PL(i),0x3338)!=1)M->pend[i]=0;}
s32 t_opt(u8*m,s32 nav){
    s32 r=do_optmenu(m,nav),i=(m-lbl_80121688-712)/232,k;MV*v=M;
    chk();if((u32)i>3)return r;
    if((u32)W(0x80344580)-v->qf>5)for(k=0;k<4;k++)v->q[k]=0;                /* left over from a reset */
    v->qf=W(0x80344580);
    if(v->pend[i]){r=v->pend[i];v->pend[i]=0;v->q[i]=0;}
    if(!v->q[i]&&(r==1004||r==1001)&&unsaved(i))v->q[i]=r;                  /* Quit and Load: save first */
    if(v->q[i]){
        k=bg_menu(i,I(PL(i),0x3358));
        if(k<0){DrawGlowText(0.7f,-(I(lbl_80121688,4*i)+64),YSAVE,"Saving...");return 0;}
        PL(i)[0xA8B]=k;r=v->q[i];v->q[i]=0;                                      /* not possible: the game asks "Quit anyway?" */
    }
    return r;
}
s32 t_load(void){                                                             /* after the last boss: save before the credits */
    s32 r=ShowLoading(),i,b,w=0;u32 now=W(0x80344580);MV*v=M;
    if(!r||!LASTBOSS)return r;
    chk();if(now-v->frame>5)v->asked=v->done=0;
    v->frame=now;
    for(i=0;i<4;i++)if(I(PL(i),0xE8)==2)return r;
    for(i=0;i<4;i++){
        b=1<<i;if(I(PL(i),0xE8)!=3||(v->done&b))continue;
        if(!(v->asked&b)){if(!unsaved(i)){v->done|=b;continue;}v->asked|=b;}
        if(bg_menu(i,I(PL(i),0x3358))<0)w=1;else v->done|=b;
    }
    if(v->asked&&W(0x80002F40))w=1;                                          /* and until the card is put away again */
    return w?0:r;
}
