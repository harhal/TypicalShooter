"""uvfix.py -- <enemy>: an enemy that keeps its shapes gets the new unwrap -> src.blend"""
import bpy,sys,os
W=os.path.dirname(os.path.abspath(__file__)); sys.path[:0]=[W,W+'/conf']; import pieces,uvcharts,numpy as np; N=sys.argv[-1]; D=f'{W}/out/{N}'; os.makedirs(D,exist_ok=True); pieces.fix_images(); A=next(o for o in bpy.data.objects if o.type=='ARMATURE'); A.data.pose_position='REST'
sh=[o for o in bpy.data.objects if o.type=='MESH' and not o.name.startswith('Guide') and o.data.uv_layers and not any('Screens' in m.name for m in o.data.materials if m)]; cn={}; pieces.orient(sh)
for o in sh: n=np.empty(len(o.data.loops)*3); o.data.corner_normals.foreach_get('vector',n); cn[o]=n.reshape(-1,3)
uvcharts.run(N,sh,{'BaseColor':pieces.find('BaseColor') or pieces.find('_D'),'ORM':pieces.find('ORM'),'_N':pieces.find('_N')},D)
for o in sh: o.data.normals_split_custom_set(cn[o].tolist())
A.data.pose_position='POSE'; bpy.context.preferences.filepaths.save_version=0; bpy.ops.wm.save_as_mainfile(filepath=D+'/src.blend',compress=True); print('FITTED',N)
