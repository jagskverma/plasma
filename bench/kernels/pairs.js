const f=Math.fround
function pairs(a,r,w){
  const b=new Float32Array(a.length)
  function wrap(x,size){if(x<0)x=f(x+size);return x>=size?f(x-size):x}
  for(let i=0;i<a.length;i+=4){
    const x=a[i],y=a[i+1]
    let ax=0,ay=0
    for(let j=0;j<a.length;j+=4){
      let dx=f(a[j]-x),dy=f(a[j+1]-y)
      dx=dx>600?f(dx-1200):dx< -600?f(dx+1200):dx
      dy=dy>400?f(dy-800):dy< -400?f(dy+800):dy
      const d2=f(f(dx*dx)+f(dy*dy))
      if(d2>f(1e-6)&&d2<f(r*r)){
        const d=f(Math.sqrt(d2)),u=f(d/r)
        const force=u<f(.18)?f(f(u/f(.18))-1):f(w[i%3*3+j%3]*f(1-Math.abs(f(f(u-f(.59))/f(.41)))))
        ax=f(ax+f(dx*f(force/d)))
        ay=f(ay+f(dy*f(force/d)))
      }
    }
    const vx=f(f(a[i+2]*f(.88))+f(ax*f(.085))),vy=f(f(a[i+3]*f(.88))+f(ay*f(.085)))
    const speed=f(Math.sqrt(f(f(vx*vx)+f(vy*vy)))),scale=speed>6?f(6/speed):1
    b[i+2]=f(vx*scale);b[i+3]=f(vy*scale)
    b[i]=wrap(f(x+b[i+2]),1200);b[i+1]=wrap(f(y+b[i+3]),800)
  }
  return b
}
const p=JSON.parse(require('fs').readFileSync(process.argv[2],'utf8'))
console.log(JSON.stringify(Array.from(pairs(new Float32Array(p.a),f(p.r),new Float32Array(p.w)))))
