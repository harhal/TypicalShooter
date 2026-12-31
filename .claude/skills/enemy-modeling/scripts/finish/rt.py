import bpy,sys,glob,os,numpy as np
D,N=sys.argv[-2:]
for f in sorted(glob.glob(f'{D}/{N}/fbx/*.fbx')):
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=f); m=[o for o in bpy.data.objects if o.type=='MESH']; a=[o for o in bpy.data.objects if o.type=='ARMATURE']; c=np.vstack([np.array([o.matrix_world@v.co for v in o.data.vertices]) for o in m]); z=sum(1 for o in m for v in o.data.vertices if a and not any(g.weight>0 for g in v.groups)); print('##',os.path.basename(f),'tris',sum(len(p.vertices)-2 for o in m for p in o.data.polygons),'bones',len(a[0].data.bones) if a else 0,'size',np.ptp(c,0).round(2),'uv',all(o.data.uv_layers for o in m),'nan',int((~np.isfinite(c)).sum()),'unweighted',z)
