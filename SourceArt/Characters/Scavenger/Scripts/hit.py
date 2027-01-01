# intersections between parts of different bones, per pose
import bpy,sys,os
sys.path.insert(0,os.path.dirname(__file__)); from pose import *
from mathutils.bvhtree import BVHTree
def run(tag):
    bpy.context.view_layer.update(); dg=bpy.context.evaluated_depsgraph_get(); T=[];lo=1e9;hi=-1e9;mx=0
    for o in bpy.data.objects:
        if o.type!='MESH' or o.name.startswith('Fill'):continue
        e=o.evaluated_get(dg);me=e.to_mesh();vs=[e.matrix_world@v.co for v in me.vertices];fs=[tuple(p.vertices) for p in me.polygons];e.to_mesh_clear()
        lo=min(lo,min(v.z for v in vs));hi=max(hi,max(v.z for v in vs));mx=max(mx,max(v.x for v in vs)); T.append((o.name,o['bone'],BVHTree.FromPolygons(vs,fs),min(v.z for v in vs)))
    R={}
    for i,a in enumerate(T):
        for b in T[i+1:]:
            if a[1]!=b[1] and not(a[1].endswith('_r') or b[1].endswith('_r')) or (a[1][:-1]==b[1][:-1]=='roller_' and a[1]!=b[1]):
                k=0 if 'heel_' in a[1]+b[1] and 'paw_' in a[1]+b[1] else len(a[2].overlap(b[2]))
                if k: R[f'{a[1]}/{a[0]} x {b[1]}/{b[0]}']=k
    print('##',tag,'z',round(lo,1),round(hi,1),'halfwidth',round(mx,1),'lowest',sorted((round(t[3],1),t[0]) for t in T)[:3])
    return R
reset();mouth('closed');base=run('stand'); print('## stand:',[k for k in base if 'roller' not in k and 'Pin' not in k and 'Ankle' not in k])
for m in('open','vacuum'): reset();mouth(m);r=run(m); print('##  new:',{k:v for k,v in r.items() if k not in base})
for m,t in(('closed',1),('vacuum',1),*(('closed',i/10) for i in range(1,10))):
    fold(m,t); bpy.context.view_layer.update(); dg=bpy.context.evaluated_depsgraph_get()
    if t<1: # the lowest point stands on the floor
        lo=min((o.evaluated_get(dg).matrix_world@V(c)).z for o in bpy.data.objects if o.type=='MESH' and not o.name.startswith('Fill') for c in o.evaluated_get(dg).bound_box)
        P('body').location.z-=lo
    r=run(f'fold {m} {t}'); print('##  new:',{k:v for k,v in r.items() if k not in base})
