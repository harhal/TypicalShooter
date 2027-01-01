"""Reads everything back from disk and compares it with the json. Changes nothing."""
import sys,os; sys.dont_write_bytecode=True; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from enemy import *
SE=u.get_editor_subsystem(u.SkeletalMeshEditorSubsystem); bad=0
def say(ok,*t): global bad; bad+=not ok; log('ok  ' if ok else 'FAIL',*t)
sk=skeleton(); names=[str(x) for x in u.AnimPoseExtensions.get_bone_names(u.AnimPoseExtensions.get_reference_pose(sk))]
for p in J['parts']: m=get('Meshes',p); say(SE.get_lod_count(m)==4,p,'LODs',SE.get_lod_count(m)); say(m.get_editor_property('skeleton')==sk,p,'skeleton'); say(all(x.material_interface and x.material_interface.get_name().startswith('MI_'+N) for x in m.materials),p,'materials')
APX=u.AnimPoseExtensions
def bones_at(a,f): q=APX.get_anim_pose_at_frame(a,f,u.AnimPoseEvaluationOptions(evaluation_type=u.AnimDataEvalType.RAW)); return [APX.get_bone_pose(q,b,u.AnimPoseSpaces.WORLD).translation for b in names]
def spread(a):                                                # how far the bones get from the first frame: 0 = an empty clip
    n=u.AnimationLibrary.get_num_frames(a); p=bones_at(a,0); return max((x-y).length() for f in range(max(1,n//8),n+1,max(1,n//8)) for x,y in zip(p,bones_at(a,f)))
for c in J['clips']: a=get('Animations',f'A_{N}_{c}'); d=spread(a); say(a.get_editor_property('skeleton')==sk and d>.2,a.get_name(),'%.2f s, bones move up to %.1f cm'%(a.get_play_length(),d))
body=main_mesh(); pa=body.get_editor_property('physics_asset'); say(bool(pa),'physics asset',pa and pa.get_name()); n=0
if pa and J.get('colliders'):
    want={b for b in J['colliders']}|{b[:-2]+'_r' for b in J['colliders'] if b.endswith('_l')}; got={str(o.get_editor_property('bone_name')) for o in[u.find_object(pa,'SkeletalBodySetup_%d'%i) for i in range(400)] if o and len(o.get_editor_property('agg_geom').get_editor_property('sphyl_elems'))}; say(want==got,'bodies',len(got),'extra',got-want,'missing',want-got)
say(not EA.does_asset_exist(path('Meshes',f'SKM_{N}_Colliders')),'collider dummy removed')
bp=get('Blueprints',J['blueprint']['asset']); c=u.get_default_object(bp.generated_class()); m=c.mesh; say(m.skeletal_mesh_asset==body,'blueprint mesh'); say(abs(m.relative_location.z+J.get('half_height',88))<.1 and abs(m.relative_rotation.yaw+90)<.1,'mesh offset',m.relative_location.z,m.relative_rotation.yaw); say(abs(c.capsule_component.get_unscaled_capsule_half_height()-J.get('half_height',88))<.1,'capsule half height',c.capsule_component.get_unscaled_capsule_half_height())
W=c.get_components_by_class(u.EnemyWeakSpotComponent); [say(any(str(x.get_editor_property('body_bone'))==w['bone'] and (x.relative_location-u.Vector(*w['location'])).length()<.1 for x in W),'weak spot',w['bone']) for w in J.get('weak_spots',[])]
subs=subobjects(bp); [say(n in subs and subs[n][1].skeletal_mesh_asset==get('Meshes',p),'part',n) for n,p in J.get('components',{}).items()]
look=c.get_component_by_class(u.EnemyLookComponent).get_editor_property('look'); say(any(p.accent and p.glow>0 for p in look.parts),'glowing accent part'); say(look.body.get_luminance()<.5*look.accent.get_luminance(),'body darker than accent')
a=J.get('anim_blueprint'); a and say(str(m.get_editor_property('anim_class') and m.get_editor_property('anim_class').get_name())==a['asset']+'_C','anim class',m.get_editor_property('anim_class')); say(bool(c.get_editor_property('behavior')),'Behavior tree set (by hand, references/unreal.md)')
log('DONE check,',bad,'failed')
