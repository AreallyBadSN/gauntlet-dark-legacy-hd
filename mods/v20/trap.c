/* Gauntlet Dark Legacy (GUNE5D, Rev. 1), v17: traps hurt monsters too
   The game only did this for rats and scorpions; all other monsters treated a trap like a wall. Now they walk over it, and spikes, flames,
   blades, tentacles and electric fields hurt them like the heroes: the same damage, once each time the trap comes on. Nobody gets the credit. */
#include "g.h"
extern void fn_800606FC(void);
extern f32 fn_8005F0F4(u8*item,f32*from,f32*to,f32*hit,f32 r,f32 h);
extern s32 damage_enemy(u8*e,f32 amount,s32 player,s32 type,f32*pos,f32*dir,s32 fx);
extern u8 gEnemies[];extern u8*sItems_;extern s32 sNumItems_,gBossType_;extern f32 sMusicFadeBase_;
#define NEXT ((f32*)0x80008680)                                               /* for each monster: when a trap may hurt it again */
void t_items(void){
    s32 i,k;
    fn_800606FC();
    for(i=0;i<sNumItems_;i++){
        u8*t=sItems_+i*0xF0,*n;s32 a=*(s8*)(t+0xC8),ty,fl;f32 dir[3],now=sMusicFadeBase_;
        if((a!=2&&a!=4)||*(s16*)(t+0xC4)==-1||!(*(s16*)(t+0xC4)&1)||*(s8*)(t+0xCD))continue;
        n=*(u8**)t;if(I(n,0)!=8)continue;
        for(k=0;k<25;k++){
            u8*e=gEnemies+k*0x394;f32*c=(f32*)(e+0x54),x,z,w;
            if(I(e,0xB4)!=1)continue;
            ty=I(e,0);if(ty==27||ty==30||ty==31||ty>33||ty==gBossType_)continue;
            x=c[0]-F(t,0x54);z=c[2]-F(t,0x5C);if(x*x+z*z>24.0f*24.0f)continue;
            w=NEXT[k]-now;if(w>0.0f&&w<10.0f)continue;
            if(!(fn_8005F0F4(t,c,c,0,F(e,0x238),F(e,0x23C))>=0.0f))continue;
            fl=I(n,0x3C)&0x3F;dir[0]=-F(t,0x24);dir[1]=-F(t,0x28);dir[2]=-F(t,0x2C);
            NEXT[k]=now+0.0333333f*(f32)(*(s16*)(t+0xC6)+1);
            damage_enemy(e,F(t,0xDC),-1,fl,(f32*)(e+0x44),fl&0x30?dir:0,2);
        }
    }
}
