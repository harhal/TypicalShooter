"""blender -b X.blend --python new/caps.py -- enemy.json [bone,bone,...] [object,object,...] : a first capsule for each bone, fitted
to the vertices it mostly moves. A start to edit, not a result: leave cloth, horns and hair out through the object list."""
import bpy,sys,os,json,numpy as np
sys.dont_write_bytecode=True; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from enemy import *
a=args(); J=load(a[0]); A=armature(J); rest(A); want=a[1].split(',') if len(a)>1 and a[1]!='-' else [b.name for b in A.data.bones if not b.name.endswith('_r')]; only=set(a[2].split(',')) if len(a)>2 else None; pts={}
for o in {o for L in parts(J).values() for o in L}:
    if only and o.name not in only: continue
    n={g.index:g.name for g in o.vertex_groups}; M=o.matrix_world
    for v in o.data.vertices:
        if v.groups: pts.setdefault(n[max(v.groups,key=lambda g:g.weight).group],[]).append(M@v.co)
out={}
for b in want:
    q=np.array(pts.get(b,[])); 
    if len(q)<40: print('## skip',b,len(q),'vertices'); continue
    c=(np.percentile(q,3,0)+np.percentile(q,97,0))/2; d=np.linalg.svd(q[::max(1,len(q)//4000)]-q.mean(0),full_matrices=False)[2][0]; t=(q-c)@d; r=float(np.percentile(np.linalg.norm(q-c-np.outer(t,d),axis=1),75)); lo,hi=np.percentile(t,[3,97]); h=max((hi-lo)/2-r,0); m=c+d*(lo+hi)/2
    out[b]=[[(m-d*h).round(1).tolist(),(m+d*h).round(1).tolist(),round(r,1)]]
print('## "colliders": {\n'+',\n'.join(f'  "{b}": {json.dumps(L)}' for b,L in out.items())+'\n}')
