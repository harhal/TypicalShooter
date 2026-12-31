"""greens.py <T_X_N.png>: which way the green channel points, turned to OpenGL (Blender) in place if it was DirectX (Unreal).
The finish reads OpenGL and writes DirectX. A slope field of a real surface has no curl: the wrong sign has more of it."""
import sys,numpy as np; from PIL import Image; Image.MAX_IMAGE_PIXELS=None
f=sys.argv[1]
if 'SourceArt' in f: sys.exit('Error it writes in place: give it a copy, not the file in SourceArt')
im=np.asarray(Image.open(f).convert('RGB')).copy(); a=im.astype(np.float32)/127.5-1; z=np.maximum(a[:,:,2],.3); p=-a[:,:,0]/z; r={}
for s,name in((1,'OpenGL'),(-1,'DirectX')):
    q=-s*a[:,:,1]/z; dp=-(p[1:,:-1]-p[:-1,:-1]); dq=q[:-1,1:]-q[:-1,:-1]; m=(abs(dp)<.3)&(abs(dq)<.3); r[name]=float(np.mean(abs(dp-dq)[m]))
k=min(r,key=r.get); print('GREEN',k,{x:round(v,5) for x,v in r.items()},'turned to OpenGL' if k=='DirectX' else '')
if abs(r['OpenGL']-r['DirectX'])<.03*max(r.values()): print('Warn too close to call: check a groove by eye')
if k=='DirectX': im[:,:,1]=255-im[:,:,1]; Image.fromarray(im).save(f)
