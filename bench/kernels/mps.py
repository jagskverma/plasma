"""Isolated float32 MPS all-pairs step. The host readback synchronizes Metal."""
import json, sys, torch

def step(a, r, rules):
    xy=a[:,:2]
    size=a.new_tensor([1200,800])
    v=xy[None,:,:]-xy[:,None,:]
    v=torch.where(v>size/2,v-size,torch.where(v< -size/2,v+size,v))
    d2=(v*v).sum(dim=2)
    mask=(d2>1e-6)&(d2<r*r)
    d=torch.sqrt(torch.where(mask,d2,1.))
    u=d/r
    k=torch.arange(len(a),device=a.device)%3
    force=torch.where(u<.18,u/.18-1,rules[k[:,None],k[None,:]]*(1-torch.abs((u-.59)/.41)))
    acc=(v*torch.where(mask,force/d,0.)[:,:,None]).sum(dim=1)
    vel=a[:,2:]*.88+acc*.085
    speed=torch.sqrt((vel*vel).sum(dim=1,keepdim=True))
    vel=vel*torch.where(speed>6,6/speed,1.)
    x=xy+vel
    x=torch.where(x<0,x+size,x)
    return torch.cat((torch.where(x>=size,x-size,x),vel),dim=1)

p=json.load(open(sys.argv[1]))
def tensor(v):
    return torch.tensor(v,dtype=torch.float32,device='mps')
print(json.dumps(step(tensor(p['a']).reshape(-1,4),tensor(p['r']),tensor(p['w']).reshape(3,3)).cpu().flatten().tolist()))
