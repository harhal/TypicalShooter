import bpy,sys,os,pickle,numpy as np
W=os.path.dirname(os.path.abspath(__file__)); sys.path[:0]=[W,W+'/conf']; import importlib,pieces,cloth
N=sys.argv[sys.argv.index('--')+1]; only=sys.argv[sys.argv.index('--')+2:]; C=importlib.import_module(N); pieces.fix_images(); A=next(o for o in bpy.data.objects if o.type=='ARMATURE')
objs=[o for o in bpy.data.objects if o.type=='MESH' and not o.name.startswith('Guide') and o.data.uv_layers and C.kind.__name__]; P=pieces.read(objs,pieces.pixels(pieces.find('BaseColor') or pieces.find('_D')))
for q in P: q.kind=C.kind(q)
from collections import Counter; print('KINDS',Counter(q.kind for q in P))
for a in A.data.bones: pass
A.data.pose_position='REST'
for name,s in C.CLOTH.items():
    if only and name not in only: continue
    out=[]
    for q in [q for q in P if q.kind==name]:
        me=q.o.data; me.calc_loop_triangles(); F=set(q.faces.tolist()); key,first,inv=np.unique(np.round(q.co,3),axis=0,return_index=True,return_inverse=True); inv=inv.ravel(); at=np.full(len(me.vertices),-1); at[q.verts]=inv
        f=np.array([[at[i] for i in t.vertices] for t in me.loop_triangles if t.polygon_index in F]); f=f[(f[:,0]!=f[:,1])&(f[:,1]!=f[:,2])&(f[:,0]!=f[:,2])]; v=q.co[first]; w=q.W[first]
        an=[r.co for r in P if r is not q and r.kind!='skip' and s['hold'](r)]; an=np.vstack(an) if an else np.zeros((0,3)); lo,hi=v.min(0)-6,v.max(0)+6; an=an[((an>lo)&(an<hi)).all(1)]
        cv,cf=cloth.drape(v,f,w,q.gn,A,s['chains'],an,**{k:x for k,x in s.items() if k not in('chains','hold')}); out.append(dict(obj=q.o.name,verts=q.verts,inv=inv,n=len(v),base=v,f=f,v=cv,cf=cf))
    pickle.dump(out,open(f'{W}/out/{N}_{name}.pkl','wb'))
