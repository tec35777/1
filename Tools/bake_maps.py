import numpy as np
from scipy.ndimage import map_coordinates,gaussian_filter
from PIL import Image
rng=np.random.default_rng(718)
n=4096
y,x=np.indices((n,n),dtype=np.float32)/n
def noise(k,dx=0,dy=0):
 return map_coordinates(rng.standard_normal((k,k),dtype=np.float32),[(y+dy)*k,(x+dx)*k],order=1,mode='grid-wrap')
def clip(a):return np.clip(a,0,1)
a=noise(6)*.027+noise(24)*.006
b=noise(8)*.026+noise(25)*.005
def fb(k):
 return sum(noise(k*2**i,a,b)*.72**i for i in range(6))
cloud=fb(5)
detail=fb(27)
fine=noise(2300)
band=np.sin((y*15+x*3+4*a+b*8+detail*.024)*np.pi*2)
pores=gaussian_filter(clip((-noise(685)-1.02)*2),.89,mode='wrap')
holes=clip((noise(73,a,b)+detail*.22-1.08)*1.8)
algae=clip((cloud*.74+detail*.27-.54)*1.6)
lime=clip((-cloud*.5+detail*.33-.66)*2)
rims=gaussian_filter(holes,4,mode="wrap")-holes
height=(rims*1.9+cloud*.48+detail*.27+band*.19+fine*.07-holes*1.8-pores*1.12)
height=gaussian_filter(height,.68,mode='wrap')
shade=clip(.82+rims*.26+height*.12+fine*.045+detail*.037-.18*pores-.23*holes)
rgb=np.stack([shade*(v+(g-v)*algae+(l-v)*lime) for v,g,l in zip([187,174,149],[73,128,95],[255,235,195])],2)
def save(name,data):
 Image.fromarray(np.uint8(np.clip(data,0,255))).save('SourceArt/T_Lagoon'+name+'.png')
save('Color',rgb)
gx,gy=[(np.roll(height,1,i)-np.roll(height,-1,i))*1.7 for i in (1,0)]
norm=np.stack([gx,gy,np.ones_like(gx)],2)
save('Normal',127.5+127.5*norm/np.linalg.norm(norm,axis=2,keepdims=True))
save('Rough',np.repeat((216+22*holes-18*algae+detail*6+fine*3)[:,:,None],3,axis=2))
