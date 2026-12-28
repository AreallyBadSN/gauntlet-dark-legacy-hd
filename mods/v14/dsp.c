/* Gauntlet Dark Legacy (GUNE5D, Rev. 1): v14 sound, part 2: from the six buses to the finished sound.
   1 treble: a little brighter where there is real treble, a little darker where there is only hiss
   2 music steps back while someone speaks; a little of it also plays behind
   3 what is behind the heroes is written into the stereo signal the way Dolby Pro Logic II expects it (90 degree phase shift);
     its bass stays in front, so nothing gets thin on two speakers
   4 loud moments are turned down smoothly instead of being cut off */
#include "snd.h"
#include "dsp.h"
#define G_ALL 0.90f
#define G_MUS 0.80f
#define G_DUCK 0.36f
#define G_BACK 1.00f
#define G_ROOM 0.45f
#define LIM 23500.0f
#define LEV0 (6500.0f*6500.0f)
#define T_FX 2.2f
#define T_MU 1.4f
#define T_LO 60.0f
#define T_RNG (1.0f/40.0f)
/* L,R: samples in and out, k: corner, G: most extra treble */
static __attribute__((noinline)) void tone(f32*L,f32*R,TONE*t,f32 k,f32 G){
  s32 i,j;f32 a0=t->a[0],a1=t->a[1],b0=t->a[2],b1=t->a[3],g=t->g;
  for(j=0;j<NB;j+=SUB){
    f32 e=0,q,d;
    q=(t->env-T_LO)*T_RNG;if(q<-1.0f)q=-1.0f;if(q>G)q=G;d=(q-g)*(1.0f/SUB);
    for(i=j;i<j+SUB;i++){
      f32 x=L[i],y=R[i],h,m;
      a0+=k*(x-a0);h=x-a0;a1+=k*(h-a1);h-=a1;
      b0+=k*(y-b0);m=y-b0;b1+=k*(m-b1);m-=b1;
      e+=absf(h)+absf(m);g+=d;
      L[i]=x+g*h;R[i]=y+g*m;
    }
    g=q;e*=1.0f/SUB;t->env+=(e-t->env)*(e>t->env?0.5f:0.03f);
  }
  t->a[0]=a0;t->a[1]=a1;t->a[2]=b0;t->a[3]=b1;t->g=g;
}
/* moves what is below 130 Hz from x (behind) to y (in front). y gets the same phase as the two halves of x, so with the 90 degree
   shift that follows both sides of the stereo signal stay equally loud */
static __attribute__((noinline)) void bass(f32*x,f32*y,f32*s){
  s32 i;f32 a=s[0],b=s[1],c=s[2],e=s[3];
  for(i=0;i<NB;i++){f32 v=x[i],w=y[i];a+=0.0255f*(v-a);v-=a;b+=0.0255f*(a-b);c+=0.0255f*(v-c);e+=0.0255f*(w-e);x[i]=v-c;y[i]=b+e+e-w;}
  s[0]=a;s[1]=b;s[2]=c;s[3]=e;
}
/* four all-pass sections in a row, y = c*(x + y[-2]) - x[-2]. Even and odd samples never meet, so each half keeps its five values in registers */
static __attribute__((noinline)) void phase(f32*x,f32*s,const f32*c){
  s32 q,i;f32 c0=c[0],c1=c[1],c2=c[2],c3=c[3];
  for(q=0;q<2;q++,s+=5){
    f32 a=s[0],b=s[1],d=s[2],e=s[3],f=s[4];
    for(i=q;i<NB;i+=2){f32 v=x[i],y=c0*(v+b)-a,z=c1*(y+d)-b,u=c2*(z+e)-d,w=c3*(u+f)-e;a=v;b=y;d=z;e=u;f=w;x[i]=w;}
    s[0]=a;s[1]=b;s[2]=d;s[3]=e;s[4]=f;
  }
}
static const f32 C1[4]={0.47940086f,0.87621849f,0.97659759f,0.99749926f},C2[4]={0.16175850f,0.73302893f,0.94534970f,0.99059916f};
/* in: the six buses as 32 bit whole numbers. out: bl and br hold the finished left and right side, the other four are silent */
void mix(s32*fl,s32*fr,s32*ml,s32*bl,s32*br,s32*mr,ST*s,s32 speak){
  f32*FL=(f32*)fl,*FR=(f32*)fr,*ML=(f32*)ml,*MR=(f32*)mr,*BL=(f32*)bl,*BR=(f32*)br;s32 i,j;f32 gm,d,p,g,G0,G1,u,v,r[7];
  if(s->magic!=MAGIC){u32*q=(u32*)s;for(i=0;i<(s32)(sizeof(ST)/4);i++)q[i]=0;s->G=s->r0=s->r1=s->lg=1.0f;s->gm=G_ALL*G_MUS;s->magic=MAGIC;}
  for(i=0;i<NB;i++){FL[i]=G_ALL*(f32)fl[i];FR[i]=G_ALL*(f32)fr[i];BL[i]=G_ALL*G_BACK*(f32)bl[i];BR[i]=G_ALL*G_BACK*(f32)br[i];ML[i]=(f32)ml[i];MR[i]=(f32)mr[i];}
  tone(FL,FR,&s->t[0],0.50f,T_FX);tone(BL,BR,&s->t[1],0.50f,T_FX);tone(ML,MR,&s->t[2],0.60f,T_MU);
  gm=G_ALL*G_MUS*(speak?G_DUCK:1.0f);gm=s->gm+(gm-s->gm)*(gm<s->gm?0.08f:0.012f);d=(gm-s->gm)*(1.0f/NB);g=s->gm;s->gm=gm;
  for(i=0;i<NB;i++){f32 a,b;g+=d;a=g*ML[i];b=g*MR[i];FL[i]+=a;FR[i]+=b;BL[i]+=G_ROOM*a;BR[i]+=G_ROOM*b;}
  bass(BL,FL,s->lp);bass(BR,FR,s->lp+4);
  for(i=0;i<NB;i++){f32 a=BL[i],b=BR[i];BL[i]=0.8165f*a+0.5774f*b;BR[i]=0.5774f*a+0.8165f*b;}
  phase(FL,s->ap[0],C1);phase(FR,s->ap[1],C1);phase(BL,s->ap[2],C2);phase(BR,s->ap[3],C2);
  p=0;u=s->z[0];v=s->z[1];
  for(i=0;i<NB;i++){f32 a=u-BL[i],b=v+BR[i];u=FL[i];v=FR[i];FL[i]=a;FR[i]=b;p+=a*a+b*b;}
  s->z[0]=u;s->z[1]=v;
  /* slow part: evens out long loud passages, 2:1 above the loudness LEV0 */
  p*=0.5f/NB;s->lev+=(p-s->lev)*(p>s->lev?0.20f:0.02f);g=1.0f;
  if(s->lev>LEV0){f32 q=s->lev*(1.0f/LEV0);g=rsq(rsq(q)*q);}                       /* q^-1/4 */
  /* fast part: looks 2 ms ahead, so nothing is ever cut off */
  r[0]=s->r0;r[1]=s->r1;d=(g-s->lg)*(1.0f/NB);p=s->lg;s->lg=g;
  for(j=0;j<5;j++){f32 m=LIM;for(i=j*SUB;i<(j+1)*SUB;i++){f32 a,b;p+=d;a=FL[i]*=p;b=FR[i]*=p;a=absf(a);b=absf(b);if(a>m)m=a;if(b>m)m=b;}r[j+2]=LIM/m;}
  s->r0=r[5];s->r1=r[6];G0=s->G;
  for(j=0;j<5;j++){
    f32*x=j<2?s->dl[0]+j*SUB:FL+(j-2)*SUB,*y=j<2?s->dl[1]+j*SUB:FR+(j-2)*SUB;s32*o=bl+j*SUB,*q=br+j*SUB;f32 t1=r[j]<r[j+1]?r[j]:r[j+1],t2=r[j+1]<r[j+2]?r[j+1]:r[j+2];
    G1=G0+(1.0f-G0)*0.012f;if(t2<G1){f32 h=0.5f*(G0+t2);if(h<G1)G1=h;}if(t1<G1)G1=t1;
    d=(G1-G0)*(1.0f/SUB);g=G0;
    for(i=0;i<SUB;i++){o[i]=(s32)(x[i]*g);q[i]=(s32)(y[i]*g);g+=d;}
    G0=G1;
  }
  s->G=G0;
  for(i=0;i<2*SUB;i++){s->dl[0][i]=FL[3*SUB+i];s->dl[1][i]=FR[3*SUB+i];}
  for(i=0;i<NB;i++)fl[i]=fr[i]=ml[i]=mr[i]=0;
}
