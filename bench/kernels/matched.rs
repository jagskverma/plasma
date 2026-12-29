// AArch64 Advanced SIMD, with the same lane ordering as packed.blood.
include!("reference.rs");
use std::arch::aarch64::*;

#[no_mangle]
pub unsafe extern "C" fn fair_bin(a:*const f32,len:usize,nx:usize,ny:usize,
                                  off:*mut u32,olen:usize,ids:*mut u32,ilen:usize){
    rust_grid(a,len,nx,ny,off,olen,ids,ilen)
}

#[no_mangle]
pub unsafe extern "C" fn fair_pack(a:*const f32,len:usize,ids:*const u32,ilen:usize,
    rules:*const f32,rlen:usize,k:usize,buf:*mut f32,blen:usize){
    let (a,ids,rules,buf)=(input(a,len),input(ids,ilen),input(rules,rlen),output(buf,blen));
    let stride=len/4+4;
    for q in 0..len/4 {
        let j=ids[q] as usize;
        buf[q]=a[4*j];
        buf[q+stride]=a[4*j+1];
        for row in 0..k {buf[(row+2)*stride+q]=rules[row*k+j%k];}
    }
}

type V=float32x4_t;
#[inline(always)]
unsafe fn splat(v:f32)->V{vdupq_n_f32(v)}
#[inline(always)]
unsafe fn periodic(v:V,half:f32)->V {
    let size=splat(2.*half);
    vbslq_f32(vcgtq_f32(v,splat(half)),vsubq_f32(v,size),
        vbslq_f32(vcltq_f32(v,splat(-half)),vaddq_f32(v,size),v))
}

#[no_mangle]
pub unsafe extern "C" fn fair_solve(a:*const f32,len:usize,out:*mut f32,olen:usize,first:usize,
    rules:*const f32,rlen:usize,k:usize,r:f32,nx:usize,ny:usize,
    off:*const u32,offsets:usize,ids:*const u32,ilen:usize,buf:*const f32,blen:usize,stage:usize){
    if stage<2 {
        return rust_cpu(a,len,out,olen,rules,rlen,k,r,nx,ny,off,offsets,ids,ilen,stage==1);
    }
    let (a,out,rules)=(input(a,len),output(out,olen),input(rules,rlen));
    let (off,ids,buf)=(input(off,offsets),input(ids,ilen),input(buf,blen));
    let stride=len/4+4;
    for (t,p) in out.chunks_exact_mut(4).enumerate(){
        let i=first+t;
        let (x,y)=(a[4*i],a[4*i+1]);
        let (cx,cy)=(cell(x,1200.,nx),cell(y,800.,ny));
        let seam=cx==0||cx+1==nx;
        let row=(i%k+2)*stride;
        let (mut ax,mut ay)=(0.,0.);
        for h in 0..if seam {9} else {3}{
            let (u,v)=if seam {(h%3,h/3)} else {(0,h)};
            let c=(cx+nx+u-1)%nx+nx*((cy+ny+v-1)%ny);
            let mut q=off[c] as usize;
            let hi=off[c+if seam {1} else {3}] as usize;
            let sx=if cx==0&&u==0 {-1200.} else if cx+1==nx&&u==2 {1200.} else {0.};
            let sy=if cy==0&&v==0 {-800.} else if cy+1==ny&&v==2 {800.} else {0.};
            if stage==4 {
                while q+4<=hi {
                    // All three loads are within their n+4 float planes.
                    let dx=periodic(vsubq_f32(vld1q_f32(buf.as_ptr().add(q)),splat(x)),600.);
                    let dy=periodic(vsubq_f32(vld1q_f32(buf.as_ptr().add(q+stride)),splat(y)),400.);
                    let d2=vaddq_f32(vmulq_f32(dx,dx),vmulq_f32(dy,dy));
                    let d=vsqrtq_f32(vmaxq_f32(d2,splat(1e-6)));
                    let z=vdivq_f32(d,splat(r));
                    let w=vld1q_f32(buf.as_ptr().add(row+q));
                    let core=vsubq_f32(vdivq_f32(z,splat(0.18)),splat(1.));
                    let falloff=vabsq_f32(vdivq_f32(vsubq_f32(z,splat(0.59)),splat(0.41)));
                    let f=vbslq_f32(vcltq_f32(z,splat(0.18)),core,vmulq_f32(w,vsubq_f32(splat(1.),falloff)));
                    let mask=vandq_u32(vcltq_f32(d2,splat(r*r)),vcgtq_f32(d2,splat(1e-6)));
                    let scale=vbslq_f32(mask,vdivq_f32(f,d),splat(0.));
                    let fx:[f32;4]=std::mem::transmute(vmulq_f32(dx,scale));
                    let fy:[f32;4]=std::mem::transmute(vmulq_f32(dy,scale));
                    for lane in 0..4 {ax+=fx[lane]; ay+=fy[lane];}
                    q+=4;
                }
            }
            for q in q..hi {
                let j=if stage==2 {ids[q] as usize} else {q};
                let dx=if stage==2 {a[4*j]-x+sx} else {delta(buf[q]-x,1200.)};
                let dy=if stage==2 {a[4*j+1]-y+sy} else {delta(buf[stride+q]-y,800.)};
                let d2=dx*dx+dy*dy;
                if d2>1e-6 && d2<r*r{
                    let d=d2.sqrt();
                    let z=d/r;
                    let w=if stage==2 {rules[i%k*k+j%k]} else {buf[row+q]};
                    let f=if z<0.18 {z/0.18-1.} else {w*(1.-((z-0.59)/0.41).abs())};
                    ax+=dx*(f/d);
                    ay+=dy*(f/d);
                }
            }
        }
        let vx=a[4*i+2]*0.88+ax*0.085;
        let vy=a[4*i+3]*0.88+ay*0.085;
        let speed=(vx*vx+vy*vy).sqrt();
        let s=if speed>6. {6./speed} else {1.};
        p.copy_from_slice(&[wrap(x+vx*s,1200.),wrap(y+vy*s,800.),vx*s,vy*s]);
    }
}
