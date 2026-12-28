/* SHA-256, written from the public description (FIPS 180-4) */
#include <stdint.h>
#include <string.h>
typedef struct{uint32_t h[8];uint64_t n;uint8_t b[64];int k;}Sha;
static const uint32_t SK[64]={0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
#define ROR(x,n)((x)>>(n)|(x)<<(32-(n)))
static void sha_block(Sha*s,const uint8_t*p){uint32_t w[64],a[8];for(int i=0;i<16;i++)w[i]=(uint32_t)p[4*i]<<24|p[4*i+1]<<16|p[4*i+2]<<8|p[4*i+3];
 for(int i=16;i<64;i++){uint32_t x=w[i-15],y=w[i-2];w[i]=w[i-16]+(ROR(x,7)^ROR(x,18)^x>>3)+w[i-7]+(ROR(y,17)^ROR(y,19)^y>>10);}
 memcpy(a,s->h,32);for(int i=0;i<64;i++){uint32_t t=a[7]+(ROR(a[4],6)^ROR(a[4],11)^ROR(a[4],25))+((a[4]&a[5])^(~a[4]&a[6]))+SK[i]+w[i],u=(ROR(a[0],2)^ROR(a[0],13)^ROR(a[0],22))+((a[0]&a[1])^(a[0]&a[2])^(a[1]&a[2]));
  memmove(a+1,a,28);a[4]+=t;a[0]=t+u;}for(int i=0;i<8;i++)s->h[i]+=a[i];}
static void sha_init(Sha*s){static const uint32_t h[8]={0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};memcpy(s->h,h,32);s->n=0;s->k=0;}
static void sha_add(Sha*s,const void*v,size_t n){const uint8_t*p=v;s->n+=n;while(n){if(!s->k&&n>=64){sha_block(s,p);p+=64;n-=64;continue;}s->b[s->k++]=*p++;n--;if(s->k==64){sha_block(s,s->b);s->k=0;}}}
static void sha_hex(Sha*s,char*o){uint64_t b=s->n*8;uint8_t x=0x80;sha_add(s,&x,1);x=0;while(s->k!=56)sha_add(s,&x,1);uint8_t l[8];for(int i=0;i<8;i++)l[i]=b>>(56-8*i);sha_add(s,l,8);for(int i=0;i<8;i++)for(int j=0;j<8;j++)o[8*i+j]="0123456789abcdef"[s->h[i]>>(28-4*j)&15];o[64]=0;}
