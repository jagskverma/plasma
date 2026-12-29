#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <math.h>
#include <string.h>
typedef uint32_t U;
typedef uint64_t L;
static inline L cell(float x,float width,L bins){return (L)(x*(float)bins/width)%bins;}
static inline L indexOf(const float *p,L nx,L ny){
    return cell(p[0],1200,nx)+nx*cell(p[1],800,ny);
}
void c_grid(const float *restrict a,L len,L nx,L ny,U *restrict off,L olen,U *restrict ids,L ilen){
    memset(off,0,(nx*ny+1)*sizeof(U));
    for(L i=0;i<len/4;i++)off[indexOf(a+4*i,nx,ny)]++;
    for(L c=1;c<=nx*ny;c++)off[c]+=off[c-1];
    for(L i=len/4;i-->0;)ids[--off[indexOf(a+4*i,nx,ny)]]=i;
}
static inline float delta(float v,float width){
    return v>width*.5f?v-width:v< -width*.5f?v+width:v;
}
static inline float wrap(float v,float width){
    if(v<0)v+=width;
    return v>=width?v-width:v;
}
void c_cpu(const float *restrict a,L len,float *restrict out,L outlen,const float *restrict rules,L rlen,L k,float r,L nx,L ny,const U *restrict off,L olen,const U *restrict ids,L ilen,bool spatial){
    for(L i=0;i<len/4;i++){
        float x=a[4*i],y=a[4*i+1],ax=0,ay=0;
        L cx=cell(x,1200,nx),cy=cell(y,800,ny);
        for(L h=0;h<(spatial?9:1);h++){
            L bin=(cx+nx+h%3-1)%nx+nx*((cy+ny+h/3-1)%ny);
            L end=spatial?off[bin+1]:len/4;
            for(L q=spatial?off[bin]:0;q<end;q++){
                L j=spatial?ids[q]:q;
                float dx=delta(a[4*j]-x,1200),dy=delta(a[4*j+1]-y,800);
                float d2=dx*dx+dy*dy;
                if(d2>1e-6f && d2<r*r){
                    float d=sqrtf(d2),u=d/r;
                    float f=u<.18f?u/.18f-1:rules[(i%k)*k+j%k]*(1-fabsf((u-.59f)/.41f));
                    ax+=dx*(f/d);ay+=dy*(f/d);
                }
            }
        }
        float vx=a[4*i+2]*.88f+ax*.085f,vy=a[4*i+3]*.88f+ay*.085f;
        float speed=sqrtf(vx*vx+vy*vy),s=speed>6?6/speed:1;
        out[4*i]=wrap(x+vx*s,1200);out[4*i+1]=wrap(y+vy*s,800);
        out[4*i+2]=vx*s;out[4*i+3]=vy*s;
    }
}
