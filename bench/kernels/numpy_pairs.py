import json, sys
import numpy as np

def pairs(a,r,w):
    xy=a[:,:2]
    size=np.array([1200,800],dtype='f')
    v=xy[None,:,:]-xy[:,None,:]
    v=np.where(v>size/2,v-size,np.where(v< -size/2,v+size,v))
    d2=(v*v).sum(axis=2)
    mask=(d2>1e-6)&(d2<r*r)
    d=np.sqrt(np.where(mask,d2,1))
    u=d/r
    k=np.arange(len(a))%3
    force=np.where(u<.18,u/.18-1,w[k[:,None],k[None,:]]*(1-np.abs((u-.59)/.41)))
    terms=v*np.where(mask,force/d,0)[:,:,None]
    acc=np.add.accumulate(terms,axis=1)[:,-1,:]
    vel=a[:,2:]*.88+acc*.085
    speed=np.sqrt((vel*vel).sum(axis=1,keepdims=True))
    vel*=6/np.maximum(speed,6)
    x=xy+vel
    x=np.where(x<0,x+size,x)
    return np.column_stack((np.where(x>=size,x-size,x),vel))

p=json.load(open(sys.argv[1]))
print(json.dumps(pairs(np.array(p['a'],'f').reshape(-1,4),np.float32(p['r']),np.array(p['w'],'f').reshape(3,3)).ravel().tolist()))
