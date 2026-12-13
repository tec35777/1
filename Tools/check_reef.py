from pathlib import Path
from struct import unpack
import numpy as np
from PIL import Image
folder=Path("SourceArt")
for p in folder.glob("T_Lagoon*.png"):
 im=Image.open(p)
 assert im.size==(4096,4096)
 im.verify()
with (folder/"Atoll06.bin").open("rb") as data:
 assert data.read(4)==b'NAG6'
 grid=np.fromfile(data,'i1',481*301*53).reshape((481,301,53))
 assert unpack('<i',data.read(4))==(48,)
 total=0
 for i in range(48):
  nv,ni=unpack('<ii',data.read(8))
  assert nv<200000 and ni<600000
  v=np.fromfile(data,'<f4',nv*7).reshape(-1,7)
  f=np.fromfile(data,'<i4',ni).reshape(-1,3)
  assert f.min()>=0 and f.max()<nv and np.isfinite(v).all()
  assert np.all(v[f[:,0],6]==v[f[:,1],6])
  total+=len(f)
  assert np.mean((np.cross(v[f[:,1],:3]-v[f[:,0],:3],v[f[:,2],:3]-v[f[:,0],:3])*v[f[:,0],3:6]).sum(1))<0
 assert not data.read()
print(total,'triangles')
def ground(x,y):return 155+16*np.sin(x*.004+y*.002)+10*np.cos(y*.006-x*.002)+4*np.sin(x*.011+y*.015)
x=np.arange(-2900,2901)
y=82*np.sin(x*.0026)+37*np.sin(x*.0051)
paths=[np.stack([x,y,ground(x,y)],1)]
for x in [-1110,-430]:
 paths.append(np.array([(x,y,ground(x,y)) for y in range(-100,901)]))
paths.append(np.array([(x,899,ground(x,899)) for x in range(-1110,-429)]))
paths.append(np.array([(-780,899,z) for z in range(144,776)]))
for shift in np.vstack([np.eye(3)*31,-np.eye(3)*31,np.zeros(3)]):
 samples=np.rint((np.vstack(paths)+shift+[3840,2400,64])/16).astype(int)
 samples=samples[samples[:,2]<53]
 assert (grid[tuple(samples.T)]<0).all()
print('clear samples:',sum(map(len,paths)))
