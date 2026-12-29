// Standalone C++ Metal kernel entry. Uses Apple's C runtime, no ObjC++.
// Both Metal hosts bind the exact same shader supplied by the Blood harness.
#include <initializer_list>
#include <objc/message.h>
#include <objc/runtime.h>
#include <cstdint>
#include <cstring>
#include "reference.cpp"

extern "C" id MTLCreateSystemDefaultDevice();
extern "C" void *objc_autoreleasePoolPush();
extern "C" void objc_autoreleasePoolPop(void *);
template<class T=id,class... A>
static T send(id receiver,const char *name,A... args){
    return reinterpret_cast<T(*)(id,SEL,A...)>(objc_msgSend)(receiver,sel_registerName(name),args...);
}
static id string(const char *s){return send((id)objc_getClass("NSString"),"stringWithUTF8String:",s);}
struct Dim { size_t x,y,z; };
static id pipeState,queue,buf[4];
static size_t cap;
extern "C" bool metalcpp_init(const char *src,size_t capacity) {
    auto pool=objc_autoreleasePoolPush();
    id dev=MTLCreateSystemDefaultDevice();
    id opts=send((id)objc_getClass("MTLCompileOptions"),"new");
    send<void>(opts,"setMathMode:",0ul);
    id lib=send(dev,"newLibraryWithSource:options:error:",string(src),opts,(id*)nullptr);
    id fn=send(lib,"newFunctionWithName:",string("advance"));
    pipeState=send(dev,"newComputePipelineStateWithFunction:error:",fn,(id*)nullptr);
    queue=send(dev,"newCommandQueue");
    cap=capacity;
    size_t sizes[]={16*cap,16*cap,4*(cap+3751),4*cap};
    for(int i=0;i<4;i++)buf[i]=send(dev,"newBufferWithLength:options:",sizes[i],0ul);
    for(id obj : {fn,lib,opts,dev})send<void>(obj,"release");
    objc_autoreleasePoolPop(pool);
    return pipeState&&queue&&buf[0]&&buf[1]&&buf[2]&&buf[3];
}
extern "C" void metalcpp_grid(const float *a,L len,L nx,L ny,U *off,L olen,U *ids,L ilen){
    cpp_grid(a,len,nx,ny,off,olen,ids,ilen);
}
extern "C" void metalcpp_cpu(const float *a,L len,float *b,L blen,const float *rules,L rlen,
        L k,float r,L nx,L ny,const U *off,L olen,const U *ids,L ilen,bool grid){
    size_t n=len/4;
    if(n>cap||nx*ny+1>cap+3751)__builtin_trap();
    auto pool=objc_autoreleasePoolPush();
    id cmd=send(queue,"commandBuffer"),enc=send(cmd,"computeCommandEncoder");
    send<void>(enc,"setComputePipelineState:",pipeState);
    memcpy(send<void*>(buf[0],"contents"),a,16*n);
    if(grid){
        memcpy(send<void*>(buf[2],"contents"),off,4*(nx*ny+1));
        memcpy(send<void*>(buf[3],"contents"),ids,4*n);
    }
    for(size_t i=0;i<4;i++)send<void>(enc,"setBuffer:offset:atIndex:",buf[i],0ul,i);
    struct Params { U n,k,nx,ny,grid; float r; } p{U(n),U(k),U(nx),U(ny),U(grid),r};
    send<void>(enc,"setBytes:length:atIndex:",rules,4*rlen,4ul);
    send<void>(enc,"setBytes:length:atIndex:",&p,sizeof p,5ul);
    send<void>(enc,"dispatchThreads:threadsPerThreadgroup:",Dim{n,1,1},Dim{128,1,1});
    send<void>(enc,"endEncoding");
    send<void>(cmd,"commit");
    send<void>(cmd,"waitUntilCompleted");
    if(send<size_t>(cmd,"status")!=4)__builtin_trap();
    memcpy(b,send<void*>(buf[1],"contents"),16*n);
    objc_autoreleasePoolPop(pool);
}
