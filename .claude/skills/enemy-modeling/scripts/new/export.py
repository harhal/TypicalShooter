"""blender -b X.blend --python new/export.py -- enemy.json outdir : a mesh per part, a file per clip, colliders.json and a dummy mesh
with one box a collider bone, from which Unreal makes a physics asset with exactly these bodies. The .blend is not saved."""
import bpy,sys,os,json,numpy as np
sys.dont_write_bytecode=True; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from enemy import *
a=args(); J=load(a[0]); OUT=os.path.abspath(a[1]); os.makedirs(OUT,exist_ok=True); A=armature(J); S=bpy.context.scene; show_all(); rest(A); P=parts(J)
def export(name,objs,anim=False):
    bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in [A,*objs]]; bpy.context.view_layer.objects.active=A
    bpy.ops.export_scene.fbx(filepath=f'{OUT}/{name}.fbx',use_selection=True,object_types={'ARMATURE','MESH'},add_leaf_bones=False,mesh_smooth_type='FACE',use_tspace=not anim,use_mesh_modifiers=False,bake_anim=anim,bake_anim_use_all_bones=True,bake_anim_use_nla_strips=False,bake_anim_use_all_actions=False,bake_anim_force_startend_keying=True,bake_anim_simplify_factor=0.0,armature_nodetype='NULL',path_mode='STRIP')
    print('## FBX',name)
if '--clips-only' not in a:
    for n,objs in P.items(): export(n,objs)
    C=mirrored(J['colliders']); shapes={}
    for b,L in C.items():
        for p,q,r in L: d=np.subtract(q,p).astype(float); l=float(np.linalg.norm(d)); shapes.setdefault(b,[]).append(dict(center=(np.add(p,q)/2).tolist(),axis=(d/l).tolist() if l>1e-6 else [0,0,1],radius=r,length=l))
    json.dump(shapes,open(OUT+'/colliders.json','w'),indent=1)
    if C:
        vs=[];fs=[];R=15.
        for b in C:
            c=(A.data.bones[b].head_local+A.data.bones[b].tail_local)/2; k=len(vs); vs+=[(c.x+x*R,c.y+y*R,c.z+z*R) for x in(-1,1) for y in(-1,1) for z in(-1,1)]; fs+=[[k+i for i in f] for f in((0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3))]
        me=bpy.data.meshes.new('Colliders'); me.from_pydata(vs,[],fs); me.uv_layers.new(name='UVMap'); o=bpy.data.objects.new(J['name']+'_Colliders',me); S.collection.objects.link(o); o.parent=A
        for i,b in enumerate(C): o.vertex_groups.new(name=b).add(list(range(i*8,i*8+8)),1.,'REPLACE')
        o.modifiers.new('Armature','ARMATURE').object=A; export(f"SKM_{J['name']}_Colliders",[o])
for c,act in clips(J).items(): play(A,act); S.frame_start,S.frame_end=[int(round(x)) for x in act.frame_range]; S.frame_set(S.frame_start); export(act.name,[],True)
