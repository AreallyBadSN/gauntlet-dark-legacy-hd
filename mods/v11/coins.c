#include "g.h"
/* ---- boss coins ---- */
typedef struct{u8*o;f32 v[3];}SP;extern SP gSpewItems[32];
extern void UpdateObjWorldMat(u8*);
#define N 96
#define CS 2.0f
typedef struct{f32 x0,z0,y0,lo;s32 n;s8 h[N*N];}MAP;
static s32 alive(u8*p){return I(p,0xE8)==1&&F(p,0x1EB4)>0.0f;}
static s32 go(f32 x,f32 y,f32 z,f32 nx,f32 nz,f32*ny){                    /* the game's own wall and floor checks for one step of a player */
    f32 a[3],b[3],r[18],d;
    a[0]=x;a[1]=y+3.5f;a[2]=z;b[0]=nx;b[1]=a[1];b[2]=nz;
    if(PlayerWallCollide(1.5f,a,b,0))return 0;
    b[1]=y+2.5f;
    if(!FloorCollide(1.5f,0.0f,-5.5f,b,r,1,1))return 0;
    d=(r[12]-nx)*(r[12]-nx)+(r[14]-nz)*(r[14]-nz);if(d>0.5f)return 0;
    d=r[13]-y;*ny=r[13];return d<3.0f&&d>-3.0f;
}
static s32 cell(MAP*m,f32 x,f32 z){
    s32 a=(s32)((x-m->x0)/CS+0.5f),b=(s32)((z-m->z0)/CS+0.5f);
    return x<m->x0||z<m->z0||a>=N||b>=N?-1:b*N+a;
}
static s32 put(MAP*m,s32 c,f32 y){f32 q=(y-m->y0)*2.0f;if(c<0||m->h[c]!=-128||q>126.0f||q<-126.0f)return 0;m->h[c]=(s8)(s32)q;m->n++;if(m->y0-y+4.0f>m->lo)m->lo=m->y0-y+4.0f;return 1;}
static void survey(MAP*m){                                                /* every spot the living players can walk to */
    u16 q[1024];u32 hd=0,tl=0;s32 i,k,c,d;f32 x,y,z,ny;u8*p;
    m->n=0;m->lo=4.0f;for(i=0;i<N*N;i++)m->h[i]=-128;
    for(i=0;i<4;i++){
        p=PL(i);if(!alive(p))continue;
        x=F(p,0x44);y=F(p,0x8B4);z=F(p,0x4C);
        if(!m->n){m->x0=x-(N/2)*CS;m->z0=z-(N/2)*CS;m->y0=y;}
        c=cell(m,x,z);if(put(m,c,y))q[tl++&1023]=c;
    }
    while(hd!=tl){
        c=q[hd++&1023];x=m->x0+(c%N)*CS;z=m->z0+(c/N)*CS;y=m->y0+m->h[c]*0.5f;
        for(k=0;k<4;k++){
            if(k==0){if(c%N==N-1)continue;d=c+1;}else if(k==1){if(c%N==0)continue;d=c-1;}else if(k==2)d=c+N;else d=c-N;
            if(d<0||d>=N*N||m->h[d]!=-128)continue;
            if(tl-hd<1000&&go(x,y,z,m->x0+(d%N)*CS,m->z0+(d/N)*CS,&ny)&&put(m,d,ny))q[tl++&1023]=d;
        }
    }
}
static s32 good(MAP*m,f32 x,f32 y,f32 z){s32 c=cell(m,x,z);f32 d;if(c<0||m->h[c]==-128)return 0;d=m->y0+m->h[c]*0.5f-y;return d<2.5f&&d>-2.5f;}
static f32 drag(f32 v,f32 l){return v>l||v<-l?v-l*v:0.0f;}
/* same steps as the game: does this throw end on such a spot?  quick = 1 uses the survey as the floor, 0 asks the real floor */
static s32 lands(MAP*m,f32*from,f32*v0,s32 quick){
    f32 p[3],vx=v0[0],vy=v0[1],vz=v0[2],dt=gClockFrameStep_,h,l,g;s32 n,c;
    p[0]=from[0];p[1]=from[1];p[2]=from[2];
    for(n=0;n<420;n++){
        p[0]+=dt*vx;p[1]+=dt*vy;p[2]+=dt*vz;h=10.0f;l=0.5f*dt;
        if(vy<=0.0f){
            if(quick){c=cell(m,p[0],p[2]);g=c<0||m->h[c]==-128?-10000.0f:m->y0+m->h[c]*0.5f;if(p[1]<g-4.0f)g=-10000.0f;}
            else g=FloorPos(-10000.0f,1.0f,p,0);
            h=p[1]-(1.0f+g);
            if(g<-9999.0f&&p[1]<m->y0-(quick?m->lo:90.0f))return 0;
            if(h<0.1f){
                if(!quick&&!good(m,p[0],g,p[2]))return 0;
                vy*=-0.4f;if(vy<0.1f)vy=0.0f;p[1]=1.0f+g;l=4.0f*dt;
                if(vx==0.0f&&vz==0.0f)return 1;
            }
        }
        if(h>=0.1f)vy-=32.0f*dt;
        vx=drag(vx,l);vz=drag(vz,l);
    }
    return 0;
}
static u8*nearest(f32*c){u8*r=0;f32 b=0,d,x,z;s32 i;for(i=0;i<4;i++){u8*p=PL(i);if(!alive(p))continue;x=F(p,0x44)-c[0];z=F(p,0x4C)-c[2];d=x*x+z*z;if(!r||d<b){b=d;r=p;}}return r;}
static const f32 dir[16]={1,0, .707f,.707f, .707f,-.707f, 0,1, 0,-1, -.707f,.707f, -.707f,-.707f, -1,0};
static void bring(SP*s,s32 k){                                            /* let it drop right next to the nearest player */
    f32*c=(f32*)(s->o+0x34);u8*p=nearest(c);if(!p)return;
    c[0]=F(p,0x44)+dir[(k&7)*2]*2.0f;c[1]=F(p,0x8B4)+9.0f;c[2]=F(p,0x4C)+dir[(k&7)*2+1]*2.0f;s->v[0]=s->v[1]=s->v[2]=0.0f;UpdateObjWorldMat(s->o+4);
}
static f32 root(f32 x){f64 r;f32 e;if(x<=0.0f)return 0.0f;__asm__("frsqrte %0,%1":"=d"(r):"d"((f64)x));e=(f32)r;e*=1.5f-0.5f*x*e*e;e*=1.5f-0.5f*x*e*e;return x*e;}
static void aim(f32*c,u8*p,s32 k,f32 up,f32*v){                            /* a throw that comes down around the nearest player */
    f32 x=F(p,0x44)+dir[k*2]*(3.0f+(k&1)*3.0f)-c[0],z=F(p,0x4C)+dir[k*2+1]*(3.0f+(k&1)*3.0f)-c[2],y=F(p,0x8B4)+1.0f-c[1],t,q;
    if(y>-4.0f){q=root(64.0f*(y+8.0f));if(up<q)up=q;}
    t=(up+root(up*up-64.0f*y))*0.03125f;                                   /* time in the air; then it slows down by a half every second and rolls on a little */
    q=1.0f-0.42f*t+0.08f*t*t;if(q<0.25f)q=0.25f;q=1.0f/(t*(1.0f+q)*0.5f+q*0.9f);
    v[0]=x*q;v[1]=up;v[2]=z*q;
}
void t_spew(f32 ang,f32*pos,f32*to){
    s32 a=gNumSpewItems_,i,k;MAP m;f32 v[3];u8*p;
    BossSpewCoins(ang,pos,to);
    if(gNumSpewItems_<=a||!(p=nearest(pos)))return;
    survey(&m);
    for(i=a;i<gNumSpewItems_;i++){
        SP*s=&gSpewItems[i];f32*c;if(!s->o)continue;c=(f32*)(s->o+0x34);
        for(k=0;k<40;k++){                                                 /* as thrown; then shorter; then turned step by step; then towards a player */
            f32 q=1.0f-0.25f*(k&3),x=dir[(k>>2)*2],z=dir[(k>>2)*2+1];
            if(k<32){v[0]=q*(s->v[0]*x-s->v[2]*z);v[1]=s->v[1];v[2]=q*(s->v[0]*z+s->v[2]*x);}
            else aim(c,p,(k+i)&7,s->v[1],v);
            if(lands(&m,c,v,1)&&lands(&m,c,v,0))break;
        }
        if(k<40){s->v[0]=v[0];s->v[1]=v[1];s->v[2]=v[2];}else bring(s,i);
    }
}
void t_proc(void){                                                        /* safety net: whatever still drops off the stage comes back to a player */
    s32 i,j;ProcessSpewItems();
    for(i=0;i<gNumSpewItems_;i++){
        SP*s=&gSpewItems[i];f32 lo=0;u8*r=0;
        if(!s->o)continue;
        for(j=0;j<4;j++){u8*p=PL(j);if(alive(p)&&(!r||F(p,0x8B4)<lo)){lo=F(p,0x8B4);r=p;}}
        if(r&&s->v[1]<=0.0f&&F(s->o,0x38)<lo-9.0f)bring(s,i);
    }
}
