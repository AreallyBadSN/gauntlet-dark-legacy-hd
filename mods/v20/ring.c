/* 1  A ring in the colour of the player on the floor under each hero. It hangs on the hero's shadow: it moves, hides and goes away with it.
      The ring itself is a model of 64 triangles (ring.py); its colour and its soft edge come from the colour spots of the game's own items. */
typedef float f32;typedef int s32;typedef unsigned u32;typedef unsigned short u16;typedef short s16;typedef unsigned char u8;
typedef struct{u16 qwc,tex,lm;s16 lod;}sub;typedef struct{f32 inv,rad;u32 flags;s32 nsub;sub s0;sub*subs;const u32*data;u32 x[6];}rom;       /* 64 bytes, as in the game's files */
typedef struct node{f32 mat[16],scale[4];u16 id;u8 type,ialpha;f32 zs;u32 alt;s16 tix;u8 ts,ex;u32 flags,color;s16 zmod,amb;u32 index;rom*data;struct node*parent,*child,*next;}node;
extern node*MBNewObject(s32,const f32*,node*,u32);extern s32 MBOX_ReallyFindObject(const char*,s32,s32,s32),MBOX_FindTexture_Sub(const char*,void**,s32,s32,s32);extern void MBTreeSetAlpha(node*,s32,s32);
extern const f32 gIdentityMatrix[16];extern const u32 ring_data[];extern s32 gGameMode;
#define ROMS ((rom*)0x80007300)                 /* four entries, one for each player */
#define COL ((const char*const*)0x80120104)     /* YEL, BLU, RED, GRE */
node*ring_new(s32 idx,const f32*m,node*par,u32 fl,u8*p){
    node*sh=MBNewObject(idx,m,par,fl),*r;s32 o,t,i=*(s32*)p;const char*c;rom*a,*b;
    if(!sh||(u32)i>3||(gGameMode&0x8000))return sh;                                /* not in the demos before the title */
    c=COL[*(s32*)(p+4)&3];
    c=c[0]=='R'?"P_RED":c[0]=='B'?"P_BLUE":c[0]=='G'?"P_GREEN":"P_YELLOW";
    o=MBOX_ReallyFindObject("GEMBLUESHADOW1",-1,-1,-1);t=MBOX_FindTexture_Sub(c,0,-1,-1,-1);
    if(o<0||t<0||(o^t)>>16)return sh;
    r=MBNewObject(o,gIdentityMatrix,sh,0x890);if(!r)return sh;                     /* 0x10: flags and pictures of the shadow don't pass to the ring */
    a=&ROMS[i];b=r->data;*a=*b;a->rad=2.2f;a->nsub=1;a->s0.qwc=RINGQ;a->s0.tex=t;a->data=ring_data;
    r->data=a;r->zmod=-0x30;MBTreeSetAlpha(r,RINGA,0);
    return sh;
}
