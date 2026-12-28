#include <math.h>
// which face is seen where, S x S dots, from one direction (z towards the viewer)
void front(int S,int n,const float*p,float*z,int*b){
 for(int i=0;i<S*S;i++){z[i]=-1e9;b[i]=-1;}
 for(int t=0;t<n;t++,p+=9){
  float x0=p[0],y0=p[1],x1=p[3],y1=p[4],x2=p[6],y2=p[7],A=(x1-x0)*(y2-y0)-(x2-x0)*(y1-y0);
  if(A>=-1e-6f)continue;
  int a=fmaxf(0,ceilf(fminf(x0,fminf(x1,x2)))),c=fminf(S-1,floorf(fmaxf(x0,fmaxf(x1,x2))));
  int d=fmaxf(0,ceilf(fminf(y0,fminf(y1,y2)))),e=fminf(S-1,floorf(fmaxf(y0,fmaxf(y1,y2))));
  for(int y=d;y<=e;y++)for(int x=a;x<=c;x++){
   float u=((x1-x)*(y2-y)-(x2-x)*(y1-y))/A,v=((x2-x)*(y0-y)-(x0-x)*(y2-y))/A,w=1-u-v;
   if(u<0||v<0||w<0)continue;float q=u*p[2]+v*p[5]+w*p[8];if(q>z[y*S+x]){z[y*S+x]=q;b[y*S+x]=t;}}}
}
