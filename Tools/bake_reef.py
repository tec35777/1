"""Bake Nagi reef. Run from project root with numpy, scipy and scikit-image."""
import numpy as np, struct
from scipy.ndimage import gaussian_filter, zoom, label, map_coordinates
from skimage.measure import marching_cubes
rng=np.random.default_rng(202606)
shape=(481,301,53)
def noise(scale):
 a=rng.standard_normal(tuple(int(i/scale)+2 for i in shape),dtype=np.float32)
 return zoom(a,np.array(shape)/a.shape,order=1)
macro,mid,fine=noise(19),noise(6),noise(2.4)
x,y,z=[a.astype('f') for a in np.ogrid[-3840:3841:16,-2400:2401:16,-64:769:16]]
def ch(x):return 82*np.sin(x*.0026)+37*np.sin(x*.0051)
u=y-ch(x)
d=np.abs(u)
# Folded limestone beds. Alternate recessed strata with undercut shelves.
height=110+.32*(d-200)+80*np.sin(x*.004+u*.006)+68*np.cos(u*.009-x*.003)
height=np.clip(height+macro*112+mid*41,48,627)
layers=z+29*np.sin(x*.006+y*.003)+15*mid
ledge=39*np.sin(layers*.052)+19*np.cos(layers*.107)
rock=np.minimum(height-z,d-258+ledge+66*macro+24*mid)
rock=np.maximum(rock,np.minimum(abs(x)-3210+67*macro,436+130*macro-z))
# Secondary pinnacles and overhanging lips along the path.
for cx,side in [(-1610,-1),(-640,1),(1940,-1),(2410,1)]:
 col=((x-cx)/300)**2+((u-side*467)/241)**2
 rock=np.maximum(rock,np.minimum((1-col)*98,467-z+mid*32))
 rock=np.maximum(rock,np.minimum((1-col*.56)*126,73-abs(z-353)+mid*19))
# Natural bridge and transverse cavern at x=-780, positive Y.
rock=np.maximum(rock,np.minimum(313-abs(x-930),np.minimum(527-z, z-337+u*u*.0017)))
rock=np.maximum(rock,np.minimum(520-abs(x+780),np.minimum(507-z,u-255)))
rock+=mid*22+fine*16
rock=np.minimum(rock,np.maximum(d-163,z-307))
# Cut a horseshoe-shaped gallery with two mouths and a skylight.
def segment(ax,ay,bx,by):
 t=np.clip(((x-ax)*(bx-ax)+(y-ay)*(by-ay))/((bx-ax)**2+(by-ay)**2),0,1)
 return np.hypot(x-ax-t*(bx-ax),y-ay-t*(by-ay))
path=np.minimum.reduce([segment(-1110,0,-1110,899),segment(-1110,899,-430,899),segment(-430,899,-430,0)])
rock=np.minimum(rock,np.maximum(path-174,abs(z-121)-194+path*.24)+fine*8)
rock=np.minimum(rock,np.hypot(x+780,y-899)-126+mid*13)
# Secondary sea windows in high ridges.
for cx,cz in [(-2500,295),(150,282),(1860,254),(2610,322)]:
 rock=np.minimum(rock,np.maximum(abs(y)-1490,np.hypot((x-cx)*.67,z-cz)-87)+fine*9)
rock=np.minimum(rock, np.minimum(3820-abs(x),2382-abs(y)))
rock=np.minimum(rock,z+50)
rock=gaussian_filter(rock,.57)
lab,num=label(rock>0)
bad=np.bincount(lab.ravel())<90
bad[np.setdiff1d(np.arange(1,num+1),lab[:,:,2])]=True
rock[bad[lab]]=-18
rock=np.clip(rock,-126,126).astype('f')
# Quantize away exact zeros to avoid degenerate faces.
field=np.floor(rock).astype('i1')
v,f,n,_=marching_cubes(field,-.5,allow_degenerate=False)
v=v*16+[-3840,-2400,-64]
cross=np.cross(v[f[:,1]]-v[f[:,0]],v[f[:,2]]-v[f[:,0]])
if np.mean((cross*n[f[:,0]]).sum(1))>0:f=f[:,::-1]
# Split into patches for culling and choose the least stretched UV plane per triangle.
cent=v[f].mean(1)
region=(cent[:,0]//960+4)*6+(cent[:,1]//800+3)
axis=np.abs(cross).argmax(1)
print(len(v),len(f),len(np.unique(region)))
with open('SourceArt/Atoll06.bin','wb') as file:
 file.write(b'NAG6')
 file.write(field.tobytes())
 file.write(struct.pack('<i',len(np.unique(region))))
 for r in np.unique(region):
  sel=region==r
  key,idx=np.unique((f[sel]*3+axis[sel,None]).ravel(),return_inverse=True)
  data=np.column_stack([v[key//3],n[key//3],key%3])
  file.write(struct.pack('<ii',len(key),len(idx)))
  file.write(data.astype('<f4').tobytes())
  file.write(idx.astype('<i4').tobytes())
for line in [np.array([(t,ch(t),155) for t in range(-2900,2901,5)]),
 np.array([(t,899,155) for t in range(-1110,-429)]+[(ax,t,155) for ax in (-1110,-430) for t in range(900)]+[(-780,899,t) for t in range(155,728)])]:
 for shift in np.vstack([np.eye(3)*40,-np.eye(3)*40]):
  assert map_coordinates(field,((line+shift+[3840,2400,64])/16).T,order=1).max()<0
print('paths clear')
