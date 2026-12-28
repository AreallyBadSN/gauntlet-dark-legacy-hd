#include "g.h"
/* 5  costume scene: every ten levels a hero gets new clothes. Back in the tower he stands on a stone in the rune ring with his old ones,
      turns once, and the new ones appear in a flash of light. The good wizard's own speech follows as always. */
extern s32 sMusicTrackHi_,sMusicTrackLo_,gScriptedCameraState_,gFrameTicks_,gGameBusy_,lbl_803447A0_;extern u8*gSceneRoot_,*lbl_80344C64_;extern f32 gIdentityMatrix[];extern s32 lbl_80120598[];
extern s32 ExpToLevel(s32);extern void load_player_geo(s32,u8*);extern void remove_player_geo(s32);extern void TowerCheckMessages(s32);extern void DoPlayerAction(u8*);
extern void TriggerCameraActivate(s32,f32*,f32*,s32,s32,s32);extern void TriggerCameraEnd(void);
extern u8*MBNewNode(u8*,f32*,s32);extern void MBNodeSetParent(u8*,u8*);extern u8*MBRemoveNode(u8*,s32);extern void MBTreeSetFlags(u8*,u32,s32);extern void MBTreeClearFlags(u8*,u32,s32);extern void MBTreeSetAmbientAdd(u8*,s32,s32);
extern u8*MBOX_NewObject(const char*,f32*,u8*,u32);extern u8*MBNewTempBlit(s32,s32,s32,s32,s32);extern void MBBlitSetAlpha(u8*,u32);
extern s32 StartLevelUpFX(f32*,s32);extern s32 StartGemFX(f32*,s32);extern s32 StartEnterFX(f32*);extern void SfxSetParent(s32,u8*);extern s32 fn_800C0ADC(f32*,f32*,f32,f32);
extern void MBWindowZoom(f32);extern u8*lbl_80344EE8_;extern f32 ffsin(f32),ffcos(f32);extern u32 lbl_80240F70[];extern s32 sndFxPlay3D(s32,s32,s32,s32);
#define SND_GROW 0x56
#define SND_LEGEND 0x64
typedef struct{u32 magic;s32 old[4];s32 ph,who,t,wait,fl;u8*stage,*ped;f32 zoom;u32 pad;s32 fin;}SC;
#define S ((SC*)0x80008700)
#define MAGIC 0x53434E31
#define CX 3.4f
#define CZ -9.9f
#define FLOOR -0.2734f
#define TOP (FLOOR+1.55f)
#define SKIP 0xA040000                                                  /* A, B, START */
#define T_TURN 24
#define T_CHARGE 160
#define T_SWAP 240
#define T_TURN2 272
#define T_POSE 404
#define T_END 535
static f32 ease(f32 x){x=x<0?0:x>1?1:x;return x*x*(3.0f-2.0f*x);}
static u8*root(u8*p){return *(u8**)U(p,0x7C);}
static s32 changes(u8*p){return I(p,0xE8)!=0&&!U(p,0xF0)&&(u32)I(p,0xC)<16&&lbl_80120598[I(p,0xC)];}    /* only the eight heroes have more than one costume */
static void hide(s32 on){s32 i;u8*w=lbl_80344C64_;                       /* the other heroes, their shadows and the waiting wizard */
    if(w){if(on)MBTreeSetFlags(w,2,0);else MBTreeClearFlags(w,2,0);}
    for(i=0;i<4;i++){u8*p=PL(i),*n=(u8*)U(p,0x74),*q=(u8*)U(p,0x6C8);if(I(p,0xE8)==0||!n)continue;
    if(on){MBTreeSetFlags(n,2,0);if(q)MBTreeSetFlags(q,2,0);}else{MBTreeClearFlags(n,2,0);if(q)MBTreeClearFlags(q,2,0);}}}
static void mat(f32*m,f32 yaw,f32 y,f32 sc){f32 s=ffsin(yaw),c=ffcos(yaw);s32 i;for(i=0;i<16;i++)m[i]=0;m[0]=c*sc;m[2]=-s*sc;m[5]=1;m[8]=s*sc;m[10]=c*sc;m[12]=CX;m[13]=y;m[14]=CZ;m[15]=1;}
#define ZOOM 0.42f                                                       /* a long lens: only a small part of the tower has to be drawn, so the scene keeps 60 pictures */
static void cam(f32 a,f32 d,f32 h,f32 at){f32 e[3],r[3],t;t=(h-at)/d;e[0]=CX+d*ffsin(a);e[1]=TOP+h;e[2]=CZ-d*ffcos(a);r[0]=t*(1.0f-t*t*0.3333f);r[1]=3.14159265f-a;r[2]=0;TriggerCameraActivate(0,e,r,-1,0,0);}
static void put(u8*p){u8*n=(u8*)U(p,0x74),*s=S->stage;s32 i;MBNodeSetParent(root(p),s);U(s,0x60)=(U(s,0x60)&~8)|(U(n,0x60)&8);for(i=0;i<3;i++)U(s,0x40+4*i)=U(n,0x40+4*i);}
/* new presses on any pad. The game keeps the pads switched off during a camera scene and saves up what was pressed; that is cleared here,
   so nothing pressed during the scene happens after it */
static u32 press(void){u32 v=0,n;s32 i;for(i=0;i<4;i++){v|=lbl_80240F70[i];lbl_80240F70[i]=0;}n=v&~S->pad;S->pad=v;return n;}
static void begin(s32 i){
    SC*s=S;u8*p=PL(i);f32 m[16];
    if(!s->stage){mat(m,0,TOP,1.0f);s->stage=MBNewNode(gSceneRoot_,m,1);mat(m,0,TOP-1.97f,1.35f);s->ped=MBOX_NewObject("L1SMALLTOWNC#4",m,0,0x800);s->zoom=F(lbl_80344EE8_,0x1C);MBWindowZoom(s->zoom*ZOOM);}
    s->who=i;s->t=0;s->fl=0;s->ph=1;s->pad=~0u;s->fin=0;put(p);
}
static void end(void){
    SC*s=S;hide(0);MBRemoveNode(s->ped,0);MBRemoveNode(s->stage,1);s->ped=s->stage=0;s->ph=0;MBWindowZoom(s->zoom);TriggerCameraEnd();
}
static void step(void){
    SC*s=S;s32 i=s->who,t,k;u8*p=PL(i);f32 m[16],y,l[3],c[3],g=0,b;
    s->t+=gFrameTicks_;t=s->t;
    if((press()&SKIP)&&t>20){if(t<T_SWAP-10)t=s->t=T_SWAP-10;else if(t>T_SWAP+40)s->fin=1;}
    /* light on the stage, brighter while the magic gathers */
    if(t>T_CHARGE)g=t<T_SWAP?(f32)(t-T_CHARGE)/(T_SWAP-T_CHARGE):1.0f-(f32)(t-T_SWAP)/60.0f;
    if(g<0)g=0;
    l[0]=CX;l[1]=TOP+7.0f;l[2]=CZ-6.0f;b=t<T_SWAP?1.7f:2.1f;c[0]=b+2.0f*g;c[1]=b*0.97f+2.0f*g;c[2]=b*0.9f+2.4f*g;fn_800C0ADC(l,c,26.0f,1.0f);
    if(t>=T_CHARGE&&t<T_SWAP&&(t-T_CHARGE)/9>=s->fl){                    /* sparks rise around him, faster and faster */
        k=s->fl++;l[0]=CX+1.5f*ffsin(k*2.4f);l[1]=TOP+0.3f+0.55f*k;l[2]=CZ+1.5f*ffcos(k*2.4f);StartGemFX(l,1+(k&3));
        if(k==0)sndFxPlay3D(SND_GROW,0,255,10);
    }
    if(t>=T_SWAP&&s->old[i]){                                             /* the new clothes, under the flash */
        for(k=0;k<16;k++)m[k]=F(U(p,0x74),4*k);                           /* he himself stays where he is in the tower */
        s->old[i]=0;remove_player_geo(i);load_player_geo(i,p);for(k=0;k<16;k++)F(U(p,0x74),4*k)=m[k];put(p);I(p,0x208)=I(p,0x20C)=0;s->fl=0;
        k=StartLevelUpFX(0,I(p,4));SfxSetParent(k,s->stage);sndFxPlay3D(SND_LEGEND,0,255,10);
    }
    if(t>=T_POSE&&s->fl==0){s->fl=1;if(I(p,0x210+8*123)>=0){I(p,0x20C)=123;DoPlayerAction(p);}}
    hide(1);
    MBTreeSetAmbientAdd(root(p),(s32)(g*g*511.0f),1);
    y=6.2831853f*(t<T_SWAP?ease((f32)(t-T_TURN)/(T_CHARGE-T_TURN-10)):ease((f32)(t-T_TURN2)/(T_POSE-T_TURN2-6)));
    mat(m,3.14159265f+y,TOP,1.0f);for(k=0;k<16;k++)F(s->stage,4*k)=m[k];
    if(t<T_SWAP)cam(0.12f-0.0006f*t,39.0f-0.018f*t,7.4f-0.010f*t,2.75f);
    else cam(-0.09f+0.00025f*(t-T_SWAP),36.5f-0.003f*(t-T_SWAP),4.5f,3.0f);
    b=t<T_SWAP?(f32)(t-(T_SWAP-12))/12.0f:1.0f-(f32)(t-T_SWAP-6)/40.0f;
    if(b>0){u8*q=MBNewTempBlit(lbl_803447A0_,0,0,512,384);if(b>1)b=1;U(q,0x1C)=0x80AB8DAB;MBBlitSetAlpha(q,(u32)(255.0f*(1.0f-b)));}
    if((t>=T_END||s->fin)&&(!(s->pad&SKIP)||t>=T_END+90)){                /* the button must be up again, or it would act in the tower */
        for(k=0;k<4;k++)if(s->old[k]&&changes(PL(k))&&I(PL(k),0xE8)==1&&U(PL(k),0x7C)){MBNodeSetParent(root(p),(u8*)U(p,0x74));MBTreeSetAmbientAdd(root(p),0,1);begin(k);return;}
        MBNodeSetParent(root(p),(u8*)U(p,0x74));MBTreeSetAmbientAdd(root(p),0,1);end();
    }
}
/* arriving in the tower: who has passed a ten since the level began? (the game itself forgets it a moment later) */
void t_enter(s32 mode){
    SC*s=S;s32 i,a,b;s->magic=MAGIC;s->ph=0;s->stage=s->ped=0;s->wait=0;
    for(i=0;i<4;i++){u8*p=PL(i);s->old[i]=0;if(!changes(p)||sMusicTrackLo_!=0)continue;a=ExpToLevel(I(p,0x1EDC+I(p,0xC)*24));b=ExpToLevel(I(p,0x1EC0));if(a>0&&a/10<b/10)s->old[i]=a;}
    TowerCheckMessages(mode);
}
/* loading a hero: with the old clothes if his scene is still to come */
void t_geo(s32 i,u8*p){
    SC*s=S;s32 l=I(p,0x3324);
    if(s->magic==MAGIC&&!s->ph&&sMusicTrackHi_==13&&s->old[i]&&changes(p))I(p,0x3324)=s->old[i];
    load_player_geo(i,p);I(p,0x3324)=l;
}
void t_tower(s32 mode){
    SC*s=S;s32 i;
    if(s->magic==MAGIC&&sMusicTrackHi_==13){
        if(s->ph){step();return;}
        for(i=0;i<4;i++)if(s->old[i]){
            if(!changes(PL(i))||I(PL(i),0xE8)!=1||!U(PL(i),0x74)||!U(PL(i),0x7C)){s->old[i]=0;continue;}
            if(gScriptedCameraState_||lbl_803447B8_||gTriggerCameraState_)break;
            if((s->wait+=gFrameTicks_)>40){begin(i);step();return;}
            return;
        }
    }
    TowerCheckMessages(mode);
}
/* the 60 FPS code counts one tick per picture. Where the big view of the tower only allows 30 pictures (arrival, the wizard's speech)
   that means half speed, so camera scenes in the tower count the real time instead, as the untouched game does. In: r0 now, r4 last picture, r3 ticks */
asm(".text\n.globl t_tick\nt_tick:\n lis 5,0x8034\n lwz 6,0x43b4(5)\n lwz 7,0x47bc(5)\n or 6,6,7\n lwz 7,0x47b8(5)\n or. 6,6,7\n beq 1f\n lwz 6,0x48d8(5)\n cmpwi 6,13\n bne 1f\n"
    " subf 6,4,0\n cmplwi 6,2\n blt 1f\n mr 3,6\n cmplwi 6,4\n ble 1f\n li 3,4\n1: stw 3,0x457c(5)\n blr\n");
