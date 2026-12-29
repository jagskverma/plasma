include!("brain.rs");
use std::arch::aarch64::*;

#[inline(always)]
fn graph_bias(g: &[f32], x: &[f32], y: &mut [f32]) {
    let mut h = [0f32; 8];
    y.fill(0.);
    for j in 0..g[0] as usize {
        let p = 1+10*j;
        let mut sum = 0f32;
        for k in 0..4 {
            let q = g[p+2*k] as usize;
            sum += (if q<24 { x[q] } else { h[q-24] }) * g[p+2*k+1];
        }
        h[j] = sum/(1.+sum.abs());
        y[g[p+8] as usize] += h[j]*g[p+9];
    }
}

#[no_mangle]
pub unsafe extern "C" fn fair_topology(w:*const f32, wl:usize, x:*const f32, xl:usize,
    g:*const f32, gl:usize, y:*mut f32, yl:usize, n:usize, mode:usize) {
    if mode==0 { fair_brain(w,wl,x,xl,y,yl,n); return; }
    if n>wl/192 || n>xl/24 || n>gl/81 || n>yl/8 { return; }
    for i in 0..n {
        let w=std::slice::from_raw_parts(w.add(i*192),192);
        let x=std::slice::from_raw_parts(x.add(i*24),24);
        let g=std::slice::from_raw_parts(g.add(i*81),81);
        let y=std::slice::from_raw_parts_mut(y.add(i*8),8);
        if mode==2 {
            graph_bias(g,x,y);
            for r in 0..8 {
                let mut sum=y[r];
                for j in 0..24 { sum+=w[24*r+j]*x[j]; }
                y[r]=sum/(1.+sum.abs());
            }
        } else {
            let mut lo=vdupq_n_f32(0.);
            let mut hi=lo;
            if g[0]>0. {
                graph_bias(g,x,y);
                lo=vld1q_f32(y.as_ptr());
                hi=vld1q_f32(y.as_ptr().add(4));
            }
            for j in 0..24 {
                lo=vaddq_f32(lo,vmulq_n_f32(vld1q_f32(w.as_ptr().add(j*8)),x[j]));
                hi=vaddq_f32(hi,vmulq_n_f32(vld1q_f32(w.as_ptr().add(j*8+4)),x[j]));
            }
            let one=vdupq_n_f32(1.);
            vst1q_f32(y.as_mut_ptr(),vdivq_f32(lo,vaddq_f32(vabsq_f32(lo),one)));
            vst1q_f32(y.as_mut_ptr().add(4),vdivq_f32(hi,vaddq_f32(vabsq_f32(hi),one)));
        }
    }
}
