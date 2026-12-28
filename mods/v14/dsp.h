/* one block = 160 samples = 5 ms at 32 kHz. All numbers are in 16 bit sample units. */
#define NB 160
#define SUB 32
#define MAGIC 0x534E4432
typedef struct{f32 a[4],env,g;}TONE;                      /* two filter stages for left and right, loudness of the treble, gain in use */
typedef struct{
  u32 magic;s32 fxd;                                       /* fxd: how far the other effects step back right now, in 0.1 dB */
  f32 gm,lev,lg,G,r0,r1;                                   /* music gain, loudness follower and its gain, limiter gain, limits of the two waiting pieces */
  TONE t[3];                                               /* effects in front, effects behind, music */
  f32 lp[8],z[2];                                          /* bass of what is behind; one sample delay of the front pair */
  f32 ap[4][10];                                           /* phase filters: front left, front right, behind left, behind right */
  f32 dl[2][2*SUB];                                        /* 2 ms of finished sound that waits for the limiter */
}ST;
static inline f32 absf(f32 x){return x<0?-x:x;}
#ifdef __powerpc__
static inline f32 rsq(f32 x){f32 y=(f32)__builtin_ppc_frsqrte(x);y=y*(1.5f-0.5f*x*y*y);return y*(1.5f-0.5f*x*y*y);}
#else
#include <math.h>
static inline f32 rsq(f32 x){return 1.0f/sqrtf(x);}
#endif
