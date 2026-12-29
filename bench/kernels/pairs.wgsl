@group(0) @binding(0) var<storage,read> state: array<vec4<f32>>;
@group(0) @binding(1) var<storage,read> params: array<f32>;
@group(0) @binding(2) var<storage,read_write> result: array<vec4<f32>>;

@compute @workgroup_size(128)
fn advance(@builtin(global_invocation_id) index:vec3<u32>){
    let i=index.x;
    let n=arrayLength(&state);
    if i>=n {return;}
    let r=params[0];
    let size=vec2<f32>(1200,800);
    let x=state[i].xy;
    var acc=vec2<f32>(0);
    for(var j=0u;j<n;j++){
        var v=state[j].xy-x;
        v=select(v,v-size,v>size*0.5);
        v=select(v,v+size,v< -size*0.5);
        let d2=dot(v,v);
        if d2>1e-6 && d2<r*r {
            let d=sqrt(d2);
            let u=d/r;
            let w=params[1u+(i%3u)*3u+j%3u];
            let force=select(w*(1-abs((u-0.59)/0.41)),u/0.18-1,u<0.18);
            acc+=v*(force/d);
        }
    }
    var vel=0.88*state[i].zw+0.085*acc;
    let speed=length(vel);
    if speed>6 {vel*=6/speed;}
    var pos=x+vel;
    pos=select(pos,pos+size,pos<vec2<f32>(0));
    pos=select(pos,pos-size,pos>=size);
    result[i]=vec4<f32>(pos,vel);
}
