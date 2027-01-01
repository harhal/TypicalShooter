"""Shared by the Blender steps: the enemy's json, its armature, parts and clips."""
import bpy,json,sys
def args(): return sys.argv[sys.argv.index('--')+1:]
def load(path):
    J=json.load(open(path,encoding='utf-8')); J.setdefault('clips',{}); J.setdefault('colliders',{}); return J
def armature(J):
    A=bpy.data.objects.get(J.get('armature','Armature'))
    if not A: raise SystemExit('Error no armature '+J.get('armature','Armature'))
    return A
def show_all():
    for c in bpy.context.view_layer.layer_collection.children: c.exclude=False; c.hide_viewport=False
    for o in bpy.data.objects: o.hide_set(False); o.hide_viewport=False
def parts(J):
    out={}
    for name,objs in J['parts'].items():
        miss=[o for o in objs if o not in bpy.data.objects]
        if miss: raise SystemExit(f'Error part {name}: no objects {miss}')
        out[name]=[bpy.data.objects[o] for o in objs]
    return out
def clips(J): return {c:bpy.data.actions[f"A_{J['name']}_{c}"] for c in J['clips'] if f"A_{J['name']}_{c}" in bpy.data.actions}
def play(A,act):
    A.animation_data_create(); A.animation_data.action=act
    if act and act.slots: A.animation_data.action_slot=act.slots[0]
def rest(A):
    play(A,None)
    for b in A.pose.bones: b.matrix_basis.identity()
    bpy.context.view_layer.update()
def mirrored(colliders):
    """Shapes of X_l without X_r are mirrored over x=0; a shape is [from, to, radius] in Blender cm, reference pose."""
    out=dict(colliders)
    for b,L in colliders.items():
        r=b[:-2]+'_r'
        if b.endswith('_l') and r not in out: out[r]=[[[-p[0],*p[1:]],[-q[0],*q[1:]],d] for p,q,d in L]
    return out
