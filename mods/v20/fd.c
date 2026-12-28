/* the other cases: the points are ready in a list, as in version 15; every strip shows the same side now */
typedef unsigned char u8;typedef unsigned u32;typedef int s32;typedef float f32;
typedef struct{u32 c;f32 u,v,u2,v2,x,y,z;u8 kick,cull,pad[2];}vtx;
extern void GXSetCullMode(s32),GXBegin(s32,s32,s32);
#define CULL (*(s32*)0x8034503C)
#define CULLT ((s32*)0x801283B0)
#define VF (*(s32*)0x80345038)
#define O(p,i) (((const u32*)(p))[i])
void draw2(s32 n,const vtx*v){
    s32 k;
    if(n<3)return;
    if(CULL!=1){CULL=1;GXSetCullMode(CULLT[1]);}
    k=v->cull!=0;GXBegin(0x98,0,n+k);v-=k;n+=k;
    do{
        volatile u32*p;const vtx*w=v+k;__asm__ volatile("lis %0,0xCC01":"=b"(p));p-=0x2000;k=0;
        *p=O(w,5);*p=O(w,6);*p=O(w,7);*p=O(w,0);*p=O(w,1);*p=O(w,2);if(VF==1){*p=O(w,3);*p=O(w,4);}
        v++;
    }while(--n);
}
/* a model between two of its pictures: go to the next list of points in the other pictures (as an_vtx does for its first point).
   0: they are stored in another form, nothing was changed; the old way takes over */
typedef struct{u32*d;u32 i,end;s32 k;void*r;f32 w;u8*pos,*nrm,*uv;u32 cnt,fmt,st,cf,cs;}src;
typedef struct{u8 slots[6000];src v[3];u32*data;s32 nv,k;f32 w;u32 ring;}state;
#define G (*(state*)0x80326F60)
typedef struct{unsigned short qwc,tex,lm;short lod;}sub;
typedef struct{f32 inv,rad;u32 flags;s32 nsub;sub s0;sub*subs;u32*data;}rom;
extern u32 pkt(src*);
s32 moving(u32*data,u32 pf){
    src old[3];u32*od=G.data;s32 k,j,ok=1,okk=G.k;
    for(k=0;k<G.nv;k++)for(j=0;j<14;j++)((u32*)&old[k])[j]=((u32*)&G.v[k])[j];
    if(data!=G.data){
        G.data=data;G.k++;
        for(k=0;k<G.nv;k++){
            src*s=&G.v[k];rom*r=s->r;
            if(G.k==0)s->d=r->data;else s->d+=(G.k==1?r->s0.qwc:r->subs[G.k-2].qwc)<<2;
            s->i=2;s->end=((__builtin_bswap32(*s->d)&0xFFFF)+1)*4;
        }
    }
    for(k=0;k<G.nv;k++){pkt(&G.v[k]);if(G.v[k].fmt!=pf)ok=0;}
    if(ok)return 1;
    for(k=0;k<G.nv;k++)for(j=0;j<14;j++)((u32*)&G.v[k])[j]=((u32*)&old[k])[j];
    G.data=od;G.k=okk;return 0;
}
