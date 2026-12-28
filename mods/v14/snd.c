/* Gauntlet Dark Legacy (GUNE5D, Rev. 1): v14 sound, part 1: where each sound goes.
   The game mixes 12 effect channels and 2 music channels straight into two 16 bit outputs. Here they go to six separate buses instead
   (front left/right, behind left/right, music left/right); part 2 (dsp.c) turns those into the finished sound. */
#include "snd.h"
#include "dsp.h"
typedef struct{u8*p;u32 flags;s32 vol,auxA,auxB,volIdx,panIdx,master,volL,volR,panL,panR;u16 m[20];}SV;   /* the game's own record, 0x58 bytes */
typedef struct{s16 vol,pan;u16 duck,x;s32 prio,sample;u8*data;}CH;                                         /* 0x14 bytes */
extern SV sndVoice[];extern u8*sVoice[];extern CH ch_info[];extern u16 sndDbTable[];extern s32 sndVolCurve[],sndPanCurve[];
extern s32 lbl_8034520C,sAudioInitFlag;extern f32 gCameras[];extern void sndVoiceSetVolume(u8*,s32),DCFlushRangeNoSync(void*,u32);
#define H(p,o) (*(u16*)((u8*)(p)+(o)))
#define U(p,o) (*(u32*)((u8*)(p)+(o)))
#define STATE ((ST*)sndVoice)                       /* the first 50 of the 64 records are never used by the game: 4400 bytes */
extern void mix(s32*,s32*,s32*,s32*,s32*,s32*,ST*,s32);
static u32 db(s32 d){if(d<=-0x388)return 0;if(d>=0x3C)return 0xFF64;return sndDbTable[d+0x388];}
/* called every 5 ms in place of sndVoiceUpdateAll */
void snd_upd(void){
  s32 i,k,d=0;ST*s=STATE;
  if(s->magic==MAGIC){                                                  /* the other effects step back by up to 5 dB while a line is spoken */
    d=s->fxd;k=d;if(lbl_8034520C>0){d+=5;if(d>50)d=50;}else{d-=1;if(d<0)d=0;}
    s->fxd=d;if(d!=k)for(i=0;i<12;i++)sndVoice[U(sVoice[i],0x18)&63].flags|=0x40000000;
  }
  for(i=0;i<14;i++){
    u8*p=sVoice[i];SV*v;u32 f,c;u16*m,*o;
    if(!p)continue;
    v=&sndVoice[U(p,0x18)&63];if(v->p!=p)continue;
    f=v->flags;m=v->m;
    if(f&0x30000000){                                                  /* channel switched on or off: as in the game */
      if(f&0x20000000){m[0]=m[1];f&=~0x20000000u;}
      if(f&0x10000000){m[1]=f&4?0:db(v->vol);f=(f&~0x10000000u)|0x20000000u;}
      H(p,0x19C)=m[0];H(p,0x19E)=(m[1]-m[0])/160;U(p,0x1C)|=0x200;
    }
    if(f&0xC0000000u){
      if(f&0x80000000u){for(k=8;k<20;k+=2)m[k]=m[k+1];f&=~0x80000000u;}
      if(f&0x40000000u){
        s32 L=v->master+v->volL,R=v->master+v->volR;
        m[9]=m[11]=m[13]=m[15]=m[17]=m[19]=0;
        if(i<12){
          CH*h=&ch_info[i];s32 b=(u16)h->pan>>9,F=v->panL,B=v->panR;   /* b: how far in front (127) or behind (1), from snd_ang */
          if(b){F=sndPanCurve[b];B=sndVolCurve[b];}
          k=h->duck?45:-d;F+=k;B+=k;                                      /* spoken lines: 4.5 dB louder */
          m[9]=db(L+F);m[11]=db(R+F);m[15]=db(L+B);m[17]=db(R+B);
        }else{m[13]=db(L);m[19]=db(R);}
        f=(f&~0x40000000u)|0x80000000u;
      }
      o=&H(p,0x14A);c=i<12?3:7;
      o[0]=o[1]=o[2]=o[3]=o[14]=o[15]=0;                                  /* nothing goes straight to the output */
      for(k=0;k<6;k++){
        static const u8 q[6]={4,6,8,10,12,16},w[6]={8,10,14,16,18,12};s32 a=m[w[k]],e=(m[w[k]+1]-a)/160;
        o[q[k]]=a;o[q[k]+1]=e;if(e)c|=8;
      }
      H(p,0x144)=c;U(p,0x1C)|=0x12;
    }
    v->flags=f;
  }
}
/* the second of the two sound effect calls of the audio library; the first one only has to exist */
void snd_aux(s32**d,void*c){
  s32*b=d[0],*a=(s32*)((u8*)b-0x1680);                                    /* bus A lies right before bus B */
  mix(a,a+160,a+320,b,b+160,b+320,STATE,lbl_8034520C>0);
  DCFlushRangeNoSync(a,0x780);
}
void snd_nop(void){}
