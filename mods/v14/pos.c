/* Gauntlet Dark Legacy (GUNE5D, Rev. 1): v14 sound, part 3: where a sound is, seen from the heroes. */
#include "snd.h"
#include "dsp.h"
typedef struct{u8*p;u32 flags;s32 vol,auxA,auxB,volIdx,panIdx,master,volL,volR,panL,panR;u16 m[20];}SV;   /* the game's own record, 0x58 bytes */
typedef struct{s16 vol,pan;u16 duck,x;s32 prio,sample;u8*data;}CH;                                         /* 0x14 bytes */
extern SV sndVoice[];extern u8*sVoice[];extern CH ch_info[];extern u16 sndDbTable[];extern s32 sndVolCurve[],sndPanCurve[];
extern s32 lbl_8034520C,sAudioInitFlag;extern f32 gCameras[];extern void sndVoiceSetVolume(u8*,s32),DCFlushRangeNoSync(void*,u32);
/* in place of AudioAng: where a sound is, seen from the heroes. Low 9 bits: left (0) to right (255); the 7 bits above: behind (1) to front (127) */
s32 snd_ang(f32*p){
  f32 x,z,d,q,r,l,f;s32 a,b;
  if(sAudioInitFlag||!p)return 127;
  x=p[0]-gCameras[75];z=p[2]-gCameras[77];d=x*x+z*z+0.01f;
  q=rsq(d);r=d*q*(1.0f/15.0f);if(r>1.0f)r=1.0f;q*=r;
  l=(x*gCameras[1]+z*gCameras[3])*q;f=(z*gCameras[1]-x*gCameras[3])*q;
  a=(s32)(120.0f*l+127.5f);b=(s32)(127.0f-127.0f*(0.1f*(1.0f-r)+0.5f*(r-f)));
  if(b<1)b=1;if(b>127)b=127;
  return a|b<<9;
}
/* in place of dcsChannelSetVolPan: a sound that moves follows in small steps */
s32 snd_pan(u32 ch,s32 pan){
  s32 c,n=pan&0x1FF,m=(u32)(pan&0xFFFF)>>9;if(!m)m=127;
  for(c=0;c<12;c++)if(ch>>c&1){
    CH*h=&ch_info[c];s32 o=h->pan&0x1FF,b=(u32)(u16)h->pan>>9,d,e;if(!b)b=127;
    d=n-o;if(d>8)d=8;if(d<-8)d=-8;e=m-b;if(e>4)e=4;if(e<-4)e=-4;
    if(d|e){o+=d;h->pan=o|(b+e)<<9;sndVoiceSetVolume(sVoice[c],o>>1);}
  }
  return 0;
}
