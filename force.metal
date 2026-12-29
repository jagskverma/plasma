#include <metal_stdlib>
using namespace metal;
struct Params { uint n,k,nx,ny,grid; float r; };
kernel void advance(device const float4 *a [[buffer(0)]],
                    device float4 *b [[buffer(1)]],
                    device const uint *offsets [[buffer(2)]],
                    device const uint *ids [[buffer(3)]],
                    constant float *rules [[buffer(4)]],
                    constant Params &p [[buffer(5)]],
                    uint i [[thread_position_in_grid]]) {
    if(i>=p.n) return;
    const float2 size(1200,800);
    float2 pos=a[i].xy, acc=0;
    uint nx=p.nx, ny=p.ny;
    uint2 cell=uint2(pos*float2(nx,ny)/size);
    for(uint h=0;h<(p.grid?9u:1u);++h){
        uint c=(cell.x+nx+h%3-1)%nx+nx*((cell.y+ny+h/3-1)%ny);
        uint lo=p.grid?offsets[c]:0, hi=p.grid?offsets[c+1]:p.n;
        for(uint q=lo;q<hi;++q){
            uint j=p.grid?ids[q]:q;
            float2 v=a[j].xy-pos;
            v=select(v,v-size,v>size*.5f);
            v=select(v,v+size,v< -size*.5f);
            float d2=dot(v,v);
            if(d2>1e-6f && d2<p.r*p.r){
                float d=sqrt(d2), u=d/p.r;
                float f=u<.18f?u/.18f-1:rules[(i%p.k)*p.k+j%p.k]*(1-abs((u-.59f)/.41f));
                acc+=v*(f/d);
            }
        }
    }
    float2 vel=a[i].zw*.88f+acc*.085f;
    float speed=length(vel);
    if(speed>6) vel*=6/speed;
    pos+=vel;
    pos=select(pos,pos+size,pos<0);
    pos=select(pos,pos-size,pos>=size);
    b[i]=float4(pos,vel);
}
