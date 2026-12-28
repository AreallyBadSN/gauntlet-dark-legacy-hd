#include "g.h"
/* 6  Save, Change, Load, Quit and Done stand at the bottom of the inventory page that ends the shop after a level.
      Done goes on to the tower; the others open the game's own screen right at that step. */
extern void AudioCursorV(void);extern s32 new_ctrl(u32,s32);extern u8*MBNewTempBlit(u8*,s32,s32,s32,s32);extern s32 do_optmenu(u8*,s32);
extern void init_inventory_panel(s32),init_panel_blits(s32),init_player_select(s32);extern u8*lbl_80344E48_;extern s32 lbl_80344C0C_;extern u32 player_sumner_desc_;extern u8 lbl_80121688[];
typedef struct{u32 magic;s32 ch[4],pend[4];}MV;
#define M ((MV*)0x80008740)
#define MMAGIC 0x4D4E5531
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
    s32 r=do_optmenu(m,nav),i=(m-lbl_80121688-712)/232;
    chk();if((u32)i<4&&M->pend[i]){r=M->pend[i];M->pend[i]=0;}
    return r;
}
