// One WebGPU dispatch. The mapped readback completes before returning JSON.
const p=JSON.parse(Deno.readTextFileSync(Deno.args[0]))
const adapter=await navigator.gpu.requestAdapter()
if(!adapter || adapter.info?.isFallbackAdapter)throw Error('No hardware WebGPU adapter')
const device=await adapter.requestDevice()
const module=device.createShaderModule({code:Deno.readTextFileSync('bench/kernels/pairs.wgsl')})
const pipeline=await device.createComputePipelineAsync({layout:'auto',compute:{module,entryPoint:'advance'}})
const U=GPUBufferUsage
function input(a){
  const b=device.createBuffer({size:a.length*4,usage:U.STORAGE|U.COPY_DST})
  device.queue.writeBuffer(b,0,new Float32Array(a))
  return b
}
const size=p.a.length*4
const output=device.createBuffer({size,usage:U.STORAGE|U.COPY_SRC})
const read=device.createBuffer({size,usage:U.MAP_READ|U.COPY_DST})
const entries=[input(p.a),input([p.r,...p.w]),output].map((buffer,binding)=>({binding,resource:{buffer}}))
const encoder=device.createCommandEncoder()
const pass=encoder.beginComputePass()
pass.setPipeline(pipeline)
pass.setBindGroup(0,device.createBindGroup({layout:pipeline.getBindGroupLayout(0),entries}))
pass.dispatchWorkgroups(Math.ceil(p.a.length/512))
pass.end()
encoder.copyBufferToBuffer(output,0,read,0,size)
device.queue.submit([encoder.finish()])
await read.mapAsync(GPUMapMode.READ)
console.log(JSON.stringify(Array.from(new Float32Array(read.getMappedRange()))))
read.unmap()
device.destroy()
