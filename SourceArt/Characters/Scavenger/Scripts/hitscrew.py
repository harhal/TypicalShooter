# the screws through a full turn in each mouth position: against each other, the head and the cheeks
import bpy,sys,os
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from pose import *
from mathutils.bvhtree import BVHTree
def tree(o,dg): e=o.evaluated_get(dg); me=e.to_mesh(); t=BVHTree.FromPolygons([e.matrix_world@v.co for v in me.vertices],[tuple(p.vertices) for p in me.polygons]); e.to_mesh_clear(); return t
M_=[o for o in bpy.data.objects if o.type=='MESH']; n2=lambda o:o['bone']+'/'+o.name
for m in('closed','open','vacuum'):
    bad={}
    for k in range(24):
        reset(); mouth(m); spin(k*15); bpy.context.view_layer.update(); dg=bpy.context.evaluated_depsgraph_get()
        S_=[(o,tree(o,dg)) for o in M_ if o['bone'][:6] in('roller','auger_','grinde')]; H=[(o,tree(o,dg)) for o in M_ if o['bone']=='head' or o['bone'].startswith('cheek')]
        for i,(a,t) in enumerate(S_):
            for b,u in S_[i+1:]+H:
                if a['bone'][-2:]==b['bone'][-2:] and b['bone'][:6] in('roller','auger_') or 'SlideRod' in a.name+b.name or 'ScrewCore' in a.name+b.name and 'Grinder' in a.name+b.name: continue
                c=len(t.overlap(u)); 
                if c: bad.setdefault(n2(a)+' x '+n2(b),[]).append(k*15)
    print('##',m,'24 steps:',{k:(len(v),v[0]) for k,v in bad.items()} or 'clean')
