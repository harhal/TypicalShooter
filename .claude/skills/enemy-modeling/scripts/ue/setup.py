"""Physics asset from colliders.json; blueprint: mesh, parts, weak spots, look. An existing blueprint is changed, a missing one is made
from "parent" (a C++ class) or "copy" (another blueprint). Graphs are left to the editor: Set Leader Pose Component for the parts."""
import sys,os; sys.dont_write_bytecode=True; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from enemy import *
sk=skeleton(); body=main_mesh(); P=u.AnimPoseExtensions; pose=P.get_reference_pose(sk); V=lambda p:u.Vector(p[0],-p[1],p[2]); dummy=path('Meshes',f'SKM_{N}_Colliders'); pap=path('Meshes','PA_'+N)
if EA.does_asset_exist(dummy):
    def capsule(b,s):
        m=ML.make_relative_transform(u.Transform(V(s['center']),ML.make_rot_from_z(V(s['axis'])),u.Vector(1,1,1)),P.get_bone_pose(pose,b,u.AnimPoseSpaces.WORLD)); e=u.KSphylElem(); [e.set_editor_property(k,v) for k,v in dict(center=m.translation,rotation=m.rotation.rotator(),radius=s['radius'],length=s['length']).items()]; return e
    shapes={b:[capsule(b,s) for s in L] for b,L in json.load(open(FBX+'/colliders.json')).items()}; src=dummy+'_PhysicsAsset'
    def bodies(pa): return {str(o.get_editor_property('bone_name')):o for o in[u.find_object(pa,'SkeletalBodySetup_%d'%i) for i in range(400)] if o}
    if EA.does_asset_exist(pap):
        REPLACE or fail(pap,'exists')
        if set(bodies(u.load_asset(pap)))!=set(shapes): fail('the bones of the colliders changed: with Unreal closed delete the file of',pap,'then import and setup again with REPLACE=1')
        EA.consolidate_assets(u.load_asset(pap),[u.load_asset(src)]); log('new shapes in the old physics asset')
    if not EA.does_asset_exist(pap): EA.rename_asset(src,pap) or fail('physics asset not renamed')
    pa=u.load_asset(pap); done=set()
    for b,o in bodies(pa).items(): g=u.KAggregateGeom(); g.set_editor_property('sphyl_elems',shapes.get(b,[])); o.set_editor_property('agg_geom',g); done.add(b)
    done==set(shapes) or fail('bodies differ: extra',done-set(shapes),'missing',set(shapes)-done)
    body.set_editor_property('physics_asset',pa); EA.consolidate_assets(body,[u.load_asset(dummy)]); save(pa); save(body); log('physics asset',len(done),'bodies')
B=J['blueprint']; bpp=path('Blueprints',B['asset'])
if not EA.does_asset_exist(bpp):
    if B.get('copy'): EA.duplicate_asset(B['copy'],bpp) or fail('blueprint not copied')
    else: f=u.BlueprintFactory(); f.set_editor_property('parent_class',u.load_class(None,B['parent']) or fail('no class',B['parent'])); AT.create_asset(B['asset'],folder('Blueprints'),None,f)
    log('new blueprint',bpp)
elif not REPLACE: fail(bpp,'exists: REPLACE=1 to change it')
bp=u.load_asset(bpp); S=u.get_engine_subsystem(u.SubobjectDataSubsystem); have=subobjects(bp)
def component(name,cls,parent):
    if name in have: return have[name][1]
    q=u.AddNewSubobjectParams(); q.parent_handle=have[parent][0]; q.new_class=cls; q.blueprint_context=bp; h,why=S.add_new_subobject(q); S.rename_subobject(h,u.Text(name)); o=u.SubobjectDataBlueprintFunctionLibrary.get_object(S.k2_find_subobject_data_from_handle(h)); o or fail(name,why); have[name]=(h,o); log('new component',name); return o
for n,m in J.get('components',{}).items(): o=component(n,u.SkeletalMeshComponent,'CharacterMesh0'); o.set_skeletal_mesh_asset(get('Meshes',m)); o.set_collision_profile_name('NoCollision')
u.BlueprintEditorLibrary.compile_blueprint(bp); c=u.get_default_object(bp.generated_class()); m=c.mesh; m.set_skeletal_mesh_asset(body); m.set_editor_property('relative_location',u.Vector(0,0,-J.get('half_height',88))); m.set_editor_property('relative_rotation',u.Rotator(roll=0,pitch=0,yaw=-90))
own=[x for x in c.get_components_by_class(u.EnemyWeakSpotComponent)]; WS=J.get('weak_spots',[])
for i,w in enumerate(WS):
    o=own[i] if i<len(own) else component(w.get('name','WeakSpot%d'%i),u.EnemyWeakSpotComponent,'CollisionCylinder')
    [o.set_editor_property(k,v) for k,v in dict(relative_location=u.Vector(*w['location']),sphere_radius=float(w['radius']),body_bone=w['bone'],crosshair_only=w.get('crosshair_only',True)).items()]
if len(own)>len(WS): log('FAIL the class has',len(own),'weak spots, the json',len(WS))
lk=c.get_component_by_class(u.EnemyLookComponent)
if B.get('look'): look=lk.get_editor_property('look'); look.import_text(B['look']); lk.set_editor_property('look',look); lk.set_editor_property('tint_body_mesh',False)
if 'death_life_span' in B: c.set_editor_property('death_life_span',float(B['death_life_span']))
a=J.get('anim_blueprint'); ap=a and path('Animations',a['asset'])
if ap and EA.does_asset_exist(ap): m.set_editor_property('animation_mode',u.AnimationMode.ANIMATION_BLUEPRINT); m.set_editor_property('anim_class',u.load_asset(ap).generated_class()); log('anim class set')
u.BlueprintEditorLibrary.compile_blueprint(bp); save(bp); log('DONE setup')
