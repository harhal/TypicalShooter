import bpy,sys,os,math
from mathutils import Vector as V,Matrix as M
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); import pose
from pose import *
PAR={'head':'body','grinder_up':'head','grinder_low':'head'}
for t in 'lr':
    PAR.update({f'cheek_{t}':'head',f'auger_{t}':'head',f'roller_{t}':f'auger_{t}',f'plate_{t}':'body',f'upperarm_{t}':'body',f'lowerarm_{t}':f'upperarm_{t}',f'paw_f_{t}':f'lowerarm_{t}',f'heel_f_{t}':f'paw_f_{t}',f'thigh_{t}':'body',f'calf_{t}':f'thigh_{t}',f'paw_b_{t}':f'calf_{t}',f'heel_b_{t}':f'paw_b_{t}',f'ball_f_{t}':f'paw_f_{t}',f'ball_b_{t}':f'paw_b_{t}'})
def bone_of(p):
    for a,b in(('paw_f_','hand_'),('paw_b_','foot_'),('plate_','clavicle_')): p=p.replace(a,b)
    return {'body':'spine_01'}.get(p,p)
DRV={}; REST={}
def setup(A):
    sc=bpy.context.scene
    for p in ['body']+list(PAR):
        h=V((0,10,55)) if p=='body' else A.data.bones[bone_of(p)].head_local.copy()
        if p[:6] in('roller','auger_'): h.z=48
        if p[:7]=='grinder': h.x=0
        o=bpy.data.objects.new('P_'+p,None); sc.collection.objects.link(o); q=PAR.get(p)
        o.location=h-(REST[q] if q else V((0,0,0))); REST[p]=h
        if q: o.parent=bpy.data.objects['P_'+q]
    for b in A.data.bones:
        p=b
        while p and p.name not in {bone_of(x) for x in REST}: p=p.parent
        DRV[b.name]=next(x for x in REST if bone_of(x)==p.name) if p else 'body'
    DRV['root']=None
def apply(A):
    """bones take the pose of the pivots"""
    bpy.context.view_layer.update(); W={}
    for b in A.data.bones: # parents come first
        d=DRV[b.name]; W[b.name]=(P(d).matrix_world@M.Translation(-REST[d]) if d else M())@b.matrix_local
    for b in A.data.bones:
        r=b.matrix_local if not b.parent else b.parent.matrix_local.inverted()@b.matrix_local
        w=W[b.name] if not b.parent else W[b.parent.name].inverted()@W[b.name]
        pb=A.pose.bones[b.name]; pb.rotation_mode='QUATERNION'; pb.matrix_basis=r.inverted()@w
