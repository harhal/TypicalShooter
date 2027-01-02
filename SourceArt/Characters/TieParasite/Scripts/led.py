# The clips of a worker led by the collar, for the skeleton of the workers: blender -b <OfficeWorker_M2.blend> --python led.py -- <out.blend> <fbx folder>
import bpy, sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import walk as W
from mathutils import Matrix
OUT, FBX = sys.argv[sys.argv.index('--') + 1:][:2]; S = bpy.context.scene; S.render.fps = 30; A = next(o for o in bpy.data.objects if o.type == 'ARMATURE'); print('SAVED rig', A.name, A.matrix_world, S.unit_settings.scale_length, len(A.data.bones))
REST = {b.name: b.matrix_local.copy() for b in A.data.bones}; PAR = {b.name: b.parent.name if b.parent else None for b in A.data.bones}; ORDER = [b.name for b in A.data.bones]; last = {}
def key(f, world):
    for n in ORDER:
        p = PAR[n]; rl = (REST[p].inverted() @ REST[n]) if p else REST[n]; pl = (world[p].inverted() @ world[n]) if p else world[n]; l, q, _ = (rl.inverted() @ pl).decompose(); pb = A.pose.bones[n]; pb.rotation_mode = 'QUATERNION'
        if n in last and q.dot(last[n]) < 0: q.negate()
        last[n] = q.copy(); pb.location, pb.rotation_quaternion = l, q; pb.keyframe_insert('location', frame=f); pb.keyframe_insert('rotation_quaternion', frame=f)
for name, fn, n in (*((p, lambda u, p=p: W.walk(u, p), W.PACES[p][1]) for p in W.PACES), ('LedStand', W.stand, 108)):
    act = bpy.data.actions.new('A_OfficeWorker_' + name); act.use_fake_user = True; (A.animation_data or A.animation_data_create()).action = act
    for f in range(n + 1): key(f, W.build(REST, PAR, ORDER, *fn((f / n) % 1)))
    S.frame_start, S.frame_end = 0, n; S.frame_set(0); bpy.ops.object.select_all(action='DESELECT'); A.hide_set(False); A.select_set(True); bpy.context.view_layer.objects.active = A
    bpy.ops.export_scene.fbx(filepath=f'{FBX}/A_OfficeWorker_{name}.fbx', use_selection=True, object_types={'ARMATURE'}, add_leaf_bones=False, bake_anim=True, bake_anim_use_all_bones=True, bake_anim_use_nla_strips=False, bake_anim_use_all_actions=False, bake_anim_force_startend_keying=True, bake_anim_simplify_factor=0.0, armature_nodetype='NULL', path_mode='STRIP'); print('SAVED', name)
A.animation_data.action = None
for pb in A.pose.bones: pb.matrix_basis.identity()
for o in [o for o in bpy.data.objects if o is not A]: bpy.data.objects.remove(o)
bpy.ops.outliner.orphans_purge(do_recursive=True); bpy.ops.wm.save_as_mainfile(filepath=OUT, compress=True)
