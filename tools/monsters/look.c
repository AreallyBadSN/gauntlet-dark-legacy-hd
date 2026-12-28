#include <math.h>
#include <string.h>
/* picture with soft light: q = n x 3 corners x (x,y,z, nx,ny,nz); z towards the viewer */
void look(int S,int n,const float*q,float*z,float*out){
    int i,x,y;for(i=0;i<S*S;i++){z[i]=-1e9f;out[i]=-1;}
    for(i=0;i<n;i++,q+=18){
        const float*a=q,*b=q+6,*c=q+12;float d=(b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]);if(fabsf(d)<1e-9f)continue;
        int x0=fmaxf(0,floorf(fminf(a[0],fminf(b[0],c[0])))),x1=fminf(S-1,ceilf(fmaxf(a[0],fmaxf(b[0],c[0])))),y0=fmaxf(0,floorf(fminf(a[1],fminf(b[1],c[1])))),y1=fminf(S-1,ceilf(fmaxf(a[1],fmaxf(b[1],c[1]))));
        /* outer side: the stored normals look away from the body; back faces are left out by winding */
        if(d<0)continue;
        for(y=y0;y<=y1;y++)for(x=x0;x<=x1;x++){
            float px=x+.5f,py=y+.5f,u=((px-a[0])*(c[1]-a[1])-(py-a[1])*(c[0]-a[0]))/d,v=((b[0]-a[0])*(py-a[1])-(b[1]-a[1])*(px-a[0]))/d,w=1-u-v,k,nx,ny,nz,l;
            if(u<0||v<0||w<0)continue;k=w*a[2]+u*b[2]+v*c[2];if(k<=z[y*S+x])continue;z[y*S+x]=k;
            nx=w*a[3]+u*b[3]+v*c[3];ny=w*a[4]+u*b[4]+v*c[4];nz=w*a[5]+u*b[5]+v*c[5];l=sqrtf(nx*nx+ny*ny+nz*nz);if(l<1e-6f)l=1;
            l=(nx*.45f+ny*.65f+nz*.61f)/l;out[y*S+x]=.28f+.72f*(l>0?l:l*-.12f);
        }
    }
}
