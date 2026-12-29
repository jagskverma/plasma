// Standalone Rust comparison kernels. Slices borrow the harness buffers.
use std::slice::{from_raw_parts as input,from_raw_parts_mut as output};

fn cell(x:f32, width:f32, bins:usize)->usize {
    ((x*bins as f32/width) as usize)%bins
}
fn bin(p:&[f32], nx:usize, ny:usize)->usize {
    cell(p[0],1200.,nx)+nx*cell(p[1],800.,ny)
}
#[no_mangle]
pub unsafe extern "C" fn rust_grid(a:*const f32,len:usize,nx:usize,ny:usize,
    off:*mut u32,olen:usize,ids:*mut u32,ilen:usize) {
    let (a,off,ids)=(input(a,len),output(off,olen),output(ids,ilen));
    off[..=nx*ny].fill(0);
    for p in a.chunks_exact(4) {off[bin(p,nx,ny)]+=1;}
    for c in 1..=nx*ny {off[c]+=off[c-1];}
    for (i,p) in a.chunks_exact(4).enumerate().rev(){
        let c=bin(p,nx,ny);
        off[c]-=1;
        ids[off[c] as usize]=i as u32;
    }
}
fn delta(v:f32,w:f32)->f32 {
    if v>w*0.5 {v-w} else if v< -w*0.5 {v+w} else {v}
}
fn wrap(v:f32,w:f32)->f32 {
    let a=if v<0. {v+w} else {v};
    if a>=w {a-w} else {a}
}
#[no_mangle]
pub unsafe extern "C" fn rust_cpu(a:*const f32,len:usize,b:*mut f32,blen:usize,
    rules:*const f32,rlen:usize,k:usize,r:f32,nx:usize,ny:usize,
    off:*const u32,olen:usize,ids:*const u32,ilen:usize,spatial:bool){
    let (a,b,rules)=(input(a,len),output(b,blen),input(rules,rlen));
    let (off,ids)=(input(off,olen),input(ids,ilen));
    for (i,p) in b.chunks_exact_mut(4).enumerate(){
        let (x,y)=(a[4*i],a[4*i+1]);
        let (cx,cy)=(cell(x,1200.,nx),cell(y,800.,ny));
        let (mut ax,mut ay)=(0.,0.);
        for h in 0..if spatial {9} else {1}{
            let c=(cx+nx+h%3-1)%nx+nx*((cy+ny+h/3-1)%ny);
            let (lo,hi)=if spatial {(off[c] as usize,off[c+1] as usize)} else {(0,len/4)};
            for q in lo..hi {
                let j=if spatial {ids[q] as usize} else {q};
                let dx=delta(a[4*j]-x,1200.);
                let dy=delta(a[4*j+1]-y,800.);
                let d2=dx*dx+dy*dy;
                if d2>1e-6 && d2<r*r{
                    let d=d2.sqrt();
                    let u=d/r;
                    let f=if u<0.18 {u/0.18-1.} else {rules[i%k*k+j%k]*(1.-((u-0.59)/0.41).abs())};
                    ax+=dx*(f/d);
                    ay+=dy*(f/d);
                }
            }
        }
        let vx=a[4*i+2]*0.88+ax*0.085;
        let vy=a[4*i+3]*0.88+ay*0.085;
        let speed=(vx*vx+vy*vy).sqrt();
        let scale=if speed>6. {6./speed} else {1.};
        p.copy_from_slice(&[wrap(x+vx*scale,1200.),wrap(y+vy*scale,800.),vx*scale,vy*scale]);
    }
}
