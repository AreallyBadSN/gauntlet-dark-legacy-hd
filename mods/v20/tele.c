/* Gauntlet Dark Legacy (GUNE5D, Rev. 1), v17: teleporter pads that always answer
   The game refused a jump, without a word, when the other pad was not completely on the screen, and it cancelled the jump and left the pad
   dead when another hero stood on the other pad. */
#include "g.h"
extern s32 DoTransporter(u8*,f32*,f32*,f32),PointVisible(f32,f32*);
extern u8 gFloorCollisionResult[];extern u8*sItems_;extern s32 sNumItems_;
#define DPOS 0x888
#define FLOOR F(gFloorCollisionResult,0x34)
static s32 in(u8*q){return (I(q,0xE8)==1||I(q,0xE8)==4)&&!(*(s16*)(q+0x964)&0x20);}
static const f32 dir[16]={1,0, -1,0, 0,1, 0,-1, .707f,.707f, -.707f,-.707f, .707f,-.707f, -.707f,.707f};
/* the pad that belongs to the one this hero stands on: as in the game, but it need not be on the screen */
u8*t_pad(u8*p){
    u8*it=(u8*)U(p,0x8AC),*l;
    if(!it||I(*(u8**)it,0)!=0xB)return 0;
    l=*(u8**)(it+0xE4);return *(s16*)(l+0xC4)==-1||*(s8*)(l+0xCD)?0:l;
}
/* may he go there? yes if it is on the screen, or if everybody else is near enough for the camera to follow */
s32 f_vis(f32 r,f32*c,u8*p){
    s32 i;
    if(PointVisible(r,c))return 1;
    for(i=0;i<4;i++){
        u8*q=PL(i);f32 x,z;if(q==p||!in(q))continue;
        x=F(q,0x44)-c[0];z=F(q,0x4C)-c[2];if(x*x+z*z>28.0f*28.0f)return 0;
    }
    return 1;
}
static s32 taken(u8*p,f32 x,f32 y,f32 z,f32 r,s32 things){
    s32 i;f32 a,b,d;
    for(i=0;i<4;i++){
        u8*q=PL(i);if(q==p||!in(q))continue;
        a=F(q,0x44)-x;b=F(q,0x4C)-z;d=F(q,0x48)-y;if(d>8.0f||d<-8.0f)continue;
        d=1.1f*r+F(q,0x850)+0.2f;if(a*a+b*b<d*d)return 1;
    }
    if(things)for(i=0;i<sNumItems_;i++){                                     /* not into a barrel, a chest or a gate */
        u8*q=sItems_+i*0xF0;if(*(s16*)(q+0xC4)==-1||*(s8*)(q+0xCD))continue;
        a=F(q,0x34)-x;b=F(q,0x3C)-z;d=F(q,0x38)-y;if(d>5.0f||d<-5.0f)continue;
        if(a*a+b*b<2.4f*2.4f)return 1;
    }
    return 0;
}
static s32 walk(f32 x,f32 y,f32 z,f32 nx,f32 nz){                            /* from the pad to there: no wall, same floor */
    f32 a[3],b[3],r[18],d;
    a[0]=x;a[1]=y+3.5f;a[2]=z;b[0]=nx;b[1]=a[1];b[2]=nz;if(PlayerWallCollide(1.5f,a,b,0))return 0;
    b[1]=y+2.5f;if(!FloorCollide(1.5f,0.0f,-5.5f,b,r,1,1))return 0;
    d=r[13]-y;return d<1.5f&&d>-1.5f;
}
/* a hero stands on the other pad: arrive right beside it */
s32 t_tele(u8*p,f32*pos,f32*out,f32 r){
    s32 k,n=DoTransporter(p,pos,out,r);f32 x,y,z,c[3];
    if(n!=2)return n;
    x=pos[0]+out[0];z=pos[2]+out[2];y=FLOOR;
    if(!taken(p,x,y,z,r,0))return 2;
    for(k=0;k<48;k++){                                                       /* first the side he is walking to, so that he does not walk back onto the pad */
        f32 dx=dir[(k&7)*2],dz=dir[(k&7)*2+1],q=3.4f+(f32)((k>>3)%3)*1.2f,nx=x+dx*q,nz=z+dz*q;
        if(k<24&&dx*F(p,DPOS)+dz*F(p,DPOS+8)<0.0f)continue;
        if(taken(p,nx,y,nz,r,1)||!walk(x,y,z,nx,nz))continue;
        c[0]=nx;c[1]=y+1.0f;c[2]=nz;if(!FloorCollide(r,4.0f,-10.0f,c,0,0,1))continue;
        out[0]=c[0]-pos[0];out[2]=c[2]-pos[2];out[1]=FLOOR-F(p,0x48);I(p,0x93C)=12;return 2;
    }
    c[0]=x;c[1]=y+1.0f;c[2]=z;FloorCollide(r,4.0f,-10.0f,c,0,0,1);return 2;     /* no room at all: the game cancels the jump as before */
}
