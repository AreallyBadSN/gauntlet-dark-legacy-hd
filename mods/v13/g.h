/* Gauntlet Dark Legacy (GUNE5D, Rev. 1): v11 additions
   1 item titles hide during lever and bullseye scenes      2 boss coins land where players can walk
   3 the same item stacks up to three                       4 button pictures in the shop */
typedef float f32;typedef double f64;typedef int s32;typedef unsigned u32;typedef short s16;typedef unsigned short u16;typedef signed char s8;typedef unsigned char u8;
#define F(p,o) (*(f32*)((u8*)(p)+(o)))
#define I(p,o) (*(s32*)((u8*)(p)+(o)))
#define U(p,o) (*(u32*)((u8*)(p)+(o)))
extern u8 gPlayers[],lbl_802757E0[],lbl_802897D0[],lbl_80122ED0[];extern s32 lbl_80122F40[];
#define PL(i) (gPlayers+(i)*0x335C)
extern s32 gTriggerCameraState_,lbl_803447B8_,gGameMode_,lbl_80344B20_,gNumSpewItems_,lbl_803448A0_,lbl_803448A4_;
extern f32 gClockFrameStep_,lbl_80344880_;extern u8*lbl_80344C14_;extern u8*lbl_80282930[];
extern s32 sprintf(char*,const char*,...);
extern s32 DrawTextKeepScale(f32,s32,s32,u32,u32,const char*);extern void DrawGlowText(f32,s32,s32,const char*);
extern s32 MBSetFont(s32);extern void MBSetFontScaleSpace(f32,f32);extern s32 MBFontStringWidth(const char*);extern void MBFontMsgSetAlpha(s32,s32);
extern void show_crystals(u8*);extern s32 AudioFindPlayerSlot(s32,s32,s32);
extern void orig_add(u8*p,s32 type,u32 fl,f32 amt,f32 sec);
extern void BossSpewCoins(f32,f32*,f32*);extern void ProcessSpewItems(void);
extern f32 FloorPos(f32,f32,f32*,s32);extern u32 FloorCollide(f32,f32,f32,f32*,f32*,s32,s32);extern u32 PlayerWallCollide(f32,f32*,f32*,f32*);
typedef struct{f32 t;s32 ty;f32 add;u32 fl;}PU;
#define SL(p) ((PU*)((p)+0x130))
extern u32 full;
#define FULL 0x46554C4C
#define MG_SHOP 0x4012

/* ---- items ---- */
static f32 uses(s32 ty,u32 fl){if(ty==5&&fl==0x10000000)return 3.0f;if((ty==5&&fl==0x100000)||(ty==9&&(fl&0x70)))return 5.0f;return 0.0f;}
#define TURBO(ty,fl) ((ty)==9&&((fl)&0x80000))
static s32 single(s32 ty,u32 fl){return ty==9&&(fl&0xF000);}             /* boss gear: as before */
static s32 cnt(PU*s){                                                            /* how many of this item are left */
    f32 u,v;s32 n;
    if(s->t==0.0f)return 0;
    if(single(s->ty,s->fl))return 1;
    if(s->ty==7||s->ty==8){u=4.0f;v=s->add;}
    else if(s->t<0.0f){u=uses(s->ty,s->fl);v=s->add;}
    else{u=s->add;v=s->t;}
    if(!(u>0.0f)||!(v>0.0f)||(s->t>0.0f&&s->ty!=7&&s->ty!=8&&u<4.4f&&!TURBO(s->ty,s->fl)))return 1;   /* items from older saves have no time per item */
    n=(s32)(v/u+0.97f);return n<1?1:n>3?3:n;
}
static PU*shopslot(s32 i,u8*it){                                              /* what this player holds of a shop entry, counted items included */
    s32*k=(s32*)(lbl_80122ED0+I(it,0x44)*8+188);PU*s=SL(PL(i));s32 j;
    if(!k[0]||!k[1])return 0;
    for(j=0;j<11;j++,s++)if(s->t!=0.0f&&s->ty==k[0]&&(s32)s->fl==k[1])return s;
    return 0;
}
