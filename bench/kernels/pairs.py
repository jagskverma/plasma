"""Single-step scalar comparison. Round every arithmetic operation to binary32."""
import json, math, struct, sys
binary = struct.Struct('f')
def f(v):
    return binary.unpack(binary.pack(v))[0]

def pairs(a,r,w):
    b = [0.0]*len(a)
    core,center,tail,drag,gain = map(f,(.18,.59,.41,.88,.085))
    for i in range(0,len(a),4):
        x,y = a[i:i+2]
        ax=ay=0.
        for j in range(0,len(a),4):
            dx,dy=f(a[j]-x),f(a[j+1]-y)
            if dx>600: dx=f(dx-1200)
            elif dx< -600: dx=f(dx+1200)
            if dy>400: dy=f(dy-800)
            elif dy< -400: dy=f(dy+800)
            d2=f(f(dx*dx)+f(dy*dy))
            if f(1e-6)<d2<f(r*r):
                d=f(math.sqrt(d2))
                u=f(d/r)
                force=f(f(u/core)-1) if u<core else f(w[(i%3)*3+j%3]*f(1-abs(f(f(u-center)/tail))))
                scale=f(force/d)
                ax=f(ax+f(dx*scale))
                ay=f(ay+f(dy*scale))
        vx=f(f(a[i+2]*drag)+f(ax*gain))
        vy=f(f(a[i+3]*drag)+f(ay*gain))
        speed=f(math.sqrt(f(f(vx*vx)+f(vy*vy))))
        s=f(6/speed) if speed>6 else 1.
        vx,vy=f(vx*s),f(vy*s)
        def wrap(v,w):
            if v<0: v=f(v+w)
            return f(v-w) if v>=w else v
        b[i:i+4]=wrap(f(x+vx),1200),wrap(f(y+vy),800),vx,vy
    return b

p=json.load(open(sys.argv[1]))
print(json.dumps(pairs(list(map(f,p['a'])),f(p['r']),list(map(f,p['w'])))))
