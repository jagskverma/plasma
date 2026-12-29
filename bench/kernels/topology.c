#include <arm_neon.h>
#include "brain.c"

static inline void graph_bias(const float *g, const float *x, float *y) {
    float h[8] = {0};
    for (size_t r = 0; r < 8; ++r) y[r] = 0;
    for (size_t j = 0; j < (size_t)g[0]; ++j) {
        const float *p = g+1+10*j;
        float sum = 0;
        for (size_t k = 0; k < 4; ++k) {
            size_t q = (size_t)p[2*k];
            sum += (q < 24 ? x[q] : h[q-24]) * p[2*k+1];
        }
        h[j] = sum/(1.f+fabsf(sum));
        y[(size_t)p[8]] += h[j]*p[9];
    }
}

#ifdef __cplusplus
extern "C"
#endif
void fair_topology(const float *w, size_t wl, const float *x, size_t xl,
                   const float *g, size_t gl, float *y, size_t yl, size_t n, size_t mode) {
    if (mode == 0) { fair_brain(w,wl,x,xl,y,yl,n); return; }
    if (n > wl/192 || n > xl/24 || n > gl/81 || n > yl/8) return;
    for (size_t i=0; i<n; ++i, w+=192, x+=24, g+=81, y+=8) {
        if (mode == 2) {
            graph_bias(g,x,y);
            for (size_t r=0; r<8; ++r) {
                float sum = y[r];
                for (size_t j=0; j<24; ++j) sum += w[24*r+j]*x[j];
                y[r] = sum/(1.f+fabsf(sum));
            }
        } else {
            float32x4_t lo=vdupq_n_f32(0), hi=lo, one=vdupq_n_f32(1);
            if (g[0]>0) {
                graph_bias(g,x,y);
                lo=vld1q_f32(y); hi=vld1q_f32(y+4);
            }
            for (size_t j=0; j<24; ++j) {
                lo=vaddq_f32(lo,vmulq_n_f32(vld1q_f32(w+j*8),x[j]));
                hi=vaddq_f32(hi,vmulq_n_f32(vld1q_f32(w+j*8+4),x[j]));
            }
            vst1q_f32(y,vdivq_f32(lo,vaddq_f32(vabsq_f32(lo),one)));
            vst1q_f32(y+4,vdivq_f32(hi,vaddq_f32(vabsq_f32(hi),one)));
        }
    }
}
