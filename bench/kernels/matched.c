// Compiled as C17 and C++20. Only the language mode and compiler driver differ.
#include <arm_neon.h>
#include <math.h>
#include <string.h>
#ifdef __cplusplus
#define restrict __restrict
extern "C" {
#endif
#define c_grid fair_bin
#include "reference.c"

void fair_pack(const float *restrict a,L len,const U *ids,L ilen,
               const float *rules,L rlen,L k,float *restrict buf,L blen) {
    const L n=len/4, stride=n+4;
    for (L q=0;q<n;q++) {
        L j=ids[q];
        buf[q]=a[4*j];
        buf[stride+q]=a[4*j+1];
        for (L row=0;row<k;row++)
            buf[(row+2)*stride+q]=rules[row*k+j%k];
    }
}

typedef float32x4_t V;
static inline V splat(float x){return vdupq_n_f32(x);}
static inline V periodic(V v,float half){
    V size=splat(half*2);
    return vbslq_f32(vcgtq_f32(v,splat(half)),v-size,
                     vbslq_f32(vcltq_f32(v,splat(-half)),v+size,v));
}

void fair_solve(const float *restrict a,L len,float *restrict out,L outlen,L first,
                const float *rules,L rlen,L k,float r,L nx,L ny,
                const U *off,L olen,const U *ids,L ilen,const float *buf,L blen,L stage) {
    if(stage<2){
        c_cpu(a,len,out,outlen,rules,rlen,k,r,nx,ny,off,olen,ids,ilen,stage==1);
        return;
    }
    const L stride=len/4+4;
    for(L t=0;t<outlen/4;t++){
        const L i=first+t;
        float x=a[4*i],y=a[4*i+1],ax=0,ay=0;
        L cx=cell(x,1200,nx),cy=cell(y,800,ny);
        bool seam=cx==0||cx+1==nx;
        L row=(i%k+2)*stride;
        for(L h=0;h<(seam?9:3);h++){
            L u=seam?h%3:0,v=seam?h/3:h;
            L c=(cx+nx+u-1)%nx+nx*((cy+ny+v-1)%ny);
            L q=off[c],hi=off[c+(seam?1:3)];
            float shiftX=cx==0&&u==0?-1200.f:cx+1==nx&&u==2?1200.f:0.f;
            float shiftY=cy==0&&v==0?-800.f:cy+1==ny&&v==2?800.f:0.f;
            if(stage==4){
                for(;q+4<=hi;q+=4){
                    V dx=periodic(vld1q_f32(buf+q)-splat(x),600);
                    V dy=periodic(vld1q_f32(buf+stride+q)-splat(y),400);
                    V d2=dx*dx+dy*dy;
                    V d=vsqrtq_f32(vmaxq_f32(d2,splat(1e-6f))),z=d/splat(r);
                    V w=vld1q_f32(buf+row+q);
                    V force=vbslq_f32(vcltq_f32(z,splat(.18f)),z/splat(.18f)-splat(1),
                             w*(splat(1)-vabsq_f32((z-splat(.59f))/splat(.41f))));
                    V scale=vbslq_f32(vandq_u32(vcltq_f32(d2,splat(r*r)),
                                      vcgtq_f32(d2,splat(1e-6f))),force/d,splat(0));
                    V fx=dx*scale,fy=dy*scale;
                    for(int lane=0;lane<4;lane++){ax+=fx[lane];ay+=fy[lane];}
                }
            }
            for(;q<hi;q++){
                L j=stage==2?ids[q]:q;
                float dx=stage==2?a[4*j]-x+shiftX:delta(buf[q]-x,1200);
                float dy=stage==2?a[4*j+1]-y+shiftY:delta(buf[stride+q]-y,800);
                float d2=dx*dx+dy*dy;
                if(d2>1e-6f && d2<r*r){
                    float d=sqrtf(d2),z=d/r;
                    float w=stage==2?rules[i%k*k+j%k]:buf[row+q];
                    float f=z<.18f?z/.18f-1:w*(1-fabsf((z-.59f)/.41f));
                    ax+=dx*(f/d);
                    ay+=dy*(f/d);
                }
            }
        }
        float vx=a[4*i+2]*.88f+ax*.085f,vy=a[4*i+3]*.88f+ay*.085f;
        float speed=sqrtf(vx*vx+vy*vy),scale=speed>6?6/speed:1;
        out[4*t]=wrap(x+vx*scale,1200);
        out[4*t+1]=wrap(y+vy*scale,800);
        out[4*t+2]=vx*scale;
        out[4*t+3]=vy*scale;
    }
}
#ifdef __cplusplus
}
#endif
