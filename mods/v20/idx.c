/* monsters in the compact form, see idx.S: which strips and which poses; and the rare cases (lamps, mirror surface) */
typedef unsigned char u8;typedef unsigned short u16;typedef unsigned u32;typedef int s32;typedef short s16;typedef float f32;
typedef struct{s16 x,y,z,a,b,c;}pt;
typedef struct{f32 x,y,z;u8 c[4];}vtx;
typedef struct{f32 inv,rad;u32 flags;s32 nsub;u32 s0[2];void*subs;u32*data;}rom;
typedef struct{u32*d;u32 i,end;s32 k;rom*r;f32 w;u8*pos,*nrm,*uv;u32 cnt,fmt,st,cf,cs;}src;
typedef struct{u8 slots[6000];src v[3];u32*data;s32 nv,k;f32 w;}state;
#define G (*(state*)0x80326F60)
#define ACT (*(s32*)0x80002FA4)                         /* poses that are mixed in */
#define OUT ((vtx*)(0x802C5430+0x1A8))                  /* the game's own list, 207 x 36 bytes */
#define LAMPS (*(u32*)0x80345044)
#define NLAMP (*(s32*)0x80345048)
#define MIRROR (*(u8*)0x80345041)
#define CULL (*(s32*)0x8034503C)
#define CULLT ((s32*)0x801283B0)
extern void i_pts(vtx*,u32,const pt*,s32,s32,s32,void*,s32),i_strips(const u16*,const vtx*,u32),GXSetCullMode(s32),GXBegin(s32,s32,s32);
typedef struct{f32 w[4];const pt*p[4];}mixed;
static u8*kind(u32*d){return(u8*)d+(((s32)d[3]>>8)<<4);}
static void point(const mixed*m,s32 n,s32 i,f32*o){
    s32 j,k;for(k=0;k<6;k++)o[k]=0;
    for(j=0;j<=n;j++){const s16*q=&m->p[j][i].x;f32 w=m->w[j]*(1/128.0f);for(k=0;k<6;k++)o[k]+=w*q[k];}
}
static void lamps(const mixed*m,s32 n,u32 np){
    u32 i;s32 l,k;f32 o[6];vtx*v=OUT;
    for(i=0;i<np;i++,v++){
        const f32*L=(const f32*)LAMPS;f32 s[3]={0,0,0};
        point(m,n,i,o);
        for(l=0;l<NLAMP;l++,L+=8){
            f32 x=L[0]-o[0],y=L[1]-o[1],z=L[2]-o[2],d=x*o[3]+y*o[4]+z*o[5],q=x*x+y*y+z*z,a=1-L[3]*q;
            if(d>0&&a>0){a=d*L[7]*a/q;if(a>1)a=1;for(k=0;k<3;k++)s[k]+=a*L[4+k];}
        }
        for(k=0;k<3;k++){s32 c=v->c[k]+(s32)s[k];v->c[k]=c>255?255:c;}
    }
}
static void mirror(const mixed*m,s32 n,const u16*s,u32 big){       /* the texture follows the direction of the surface */
    const f32*A=(const f32*)(0x802C5430+0xF8),*S=(const f32*)0x80128380;u32 c;
    while((c=*s++)){
        GXBegin(0x98,0,c);
        do{
            f32 o[6],u,v;const u32*q=(const u32*)&OUT[*s];volatile u32*p;volatile f32*f;
            point(m,n,*s,o);s+=big?3:2;
            u=A[0]*o[3]+A[1]*o[4]+A[2]*o[5];v=A[4]*o[3]+A[5]*o[4]+A[6]*o[5];
            if(*(u32*)0x80345050&0x40){f32 a=*(f32*)0x80348F64,b=*(f32*)0x80348F68;u=a*u+b*u*u*u;v=a*v+b*v*v*v;}
            __asm__ volatile("lis %0,0xCC01":"=b"(p));p-=0x2000;f=(volatile f32*)p;
            *p=q[0];*p=q[1];*p=q[2];*p=q[3];*f=u*S[0]+S[4];*f=v*S[1]+S[5];
        }while(--c);
    }
}
void i_draw(u32*d){
    u8*b=kind(d);u32 k=d[3]&0xFF,np=*(u16*)b,at=((u32*)(b+4))[k];static mixed m;static s32 n;
    if(k==0){
        s32 j;n=ACT;m.p[0]=(pt*)(d+4);m.w[0]=n?G.w:1;
        for(j=0;j<3;j++){if(j<n){m.w[j+1]=G.v[j].w;m.p[j+1]=(pt*)(G.v[j].r->data+4);}else{m.w[j+1]=0;m.p[j+1]=m.p[0];}}
        i_pts(OUT,np,m.p[0],0,0,0,&m,n);
        if(LAMPS)lamps(&m,n,np);
    }
    if(CULL!=1){CULL=1;GXSetCullMode(CULLT[1]);}
    if(MIRROR)mirror(&m,n,(u16*)(b+(at&~1)),at&1);else i_strips((u16*)(b+(at&~1)),OUT,at&1);
}
/* the same kind of model, and would it keep its size half way between the two? */
s32 i_same(u32*a,u32*b){
    const pt*p=(pt*)(a+4),*q=(pt*)(b+4);u32 i,n;f32 e=0,w=0;s32 j;
    if(kind(a)!=kind(b))return 0;
    for(i=1,n=*(u16*)kind(a);i<n;i++)for(j=0;j<3;j++){f32 u=(&p[i].x)[j]-(&p[i-1].x)[j],v=(&q[i].x)[j]-(&q[i-1].x)[j];w+=u*u+v*v;u-=v;e+=u*u;}
    return e<=w*0.8f;
}
