"""parts of different bones that pass through each other in a clip and do not in the standing pose"""
import bpy,sys,os,numpy as np
from mathutils.bvhtree import BVHTree
from mathutils import Vector
A=bpy.data.objects['Armature']; o=bpy.data.objects['Scavenger_Body']; me=o.data; S=bpy.context.scene
nm={g.index:g.name for g in o.vertex_groups}; vb=[nm[v.groups[0].group] for v in me.vertices]; F={}
for p in me.polygons: F.setdefault(vb[p.vertices[0]],[]).append(list(p.vertices))
T={}
for b,f in F.items(): ids=sorted({i for q in f for i in q}); r={i:k for k,i in enumerate(ids)}; T[b]=(np.array([[*me.vertices[i].co,1] for i in ids]),[[r[i] for i in q] for q in f])
own=lambda a,b: ('heel_' in a+b and a[-1]==b[-1] and any(x in a+b for x in('ball_'+(a+b).split('heel_')[1][0],'hand_' if 'heel_f' in a+b else 'foot_')))
def pairs():
    bpy.context.view_layer.update(); t={}; box={}
    for b,(c,f) in T.items(): m=np.array(A.pose.bones[b].matrix@A.data.bones[b].matrix_local.inverted()); v=(c@m.T)[:,:3]; t[b]=BVHTree.FromPolygons(v.tolist(),f); box[b]=(v.min(0),v.max(0))
    out={}; B=sorted(t)
    for i,a in enumerate(B):
        for b in B[i+1:]:
            if (box[a][0]<=box[b][1]).all() and (box[b][0]<=box[a][1]).all():
                n=len(t[a].overlap(t[b]))
                if n and not own(a,b): out[a,b]=n
    return out
A.animation_data_clear()
for b in A.pose.bones: b.matrix_basis.identity()
base=pairs(); near=lambda a,b: A.data.bones[a].parent and A.data.bones[a].parent.name==b or A.data.bones[b].parent and A.data.bones[b].parent.name==a
A.animation_data_create()
for ac in sorted(bpy.data.actions,key=lambda a:a.name):
    if not ac.name.startswith('A_Scav'): continue
    A.animation_data.action=ac; A.animation_data.action_slot=ac.slots[0]; W={}; N=int(ac.frame_range[1])
    for f in range(0,N+1,max(1,N//15)):
        S.frame_set(f)
        for k,n in pairs().items():
            if k not in base and n>W.get(k,(0,))[0]: W[k]=(n,f)
            elif near(*k) and n>3*base.get(k,0)+60 and n>W.get(k,(0,))[0]: W[k]=(n,f)
    print('##',ac.name[12:],' '.join(f'{a}x{b}:{n}@{f}' for (a,b),(n,f) in sorted(W.items(),key=lambda x:-x[1][0])[:7]) or 'clean')
