"""What setup.py leaves: the hound's module goes, glow defaults, cells of the tank, locomotion blend space on the own skeleton, animation blueprints."""
import sys,os; sys.path.insert(0,os.environ['UEH']); from enemy import *
S=u.get_engine_subsystem(u.SubobjectDataSubsystem); SL=u.SubobjectDataBlueprintFunctionLibrary; bp=get('Blueprints','BP_Enemy_Scavenger'); have=subobjects(bp); log('components',sorted(have))
sk=skeleton(); AN='/Game/Enemies/Animations/Common/Common/Common/'
if 'Module' in have: log('module removed',S.delete_subobject(have['CharacterMesh0'][0],have['Module'][0],bp))
for i in range(4):
    n='TankCell%d'%(i+1); have=subobjects(bp)
    if n in have: o=have[n][1]
    else:
        q=u.AddNewSubobjectParams(); q.parent_handle=have['CharacterMesh0'][0]; q.new_class=u.StaticMeshComponent; q.blueprint_context=bp; h,why=S.add_new_subobject(q); S.rename_subobject(h,u.Text(n)); o=SL.get_object(S.k2_find_subobject_data_from_handle(h))
    o.set_editor_property('attach_socket_name','tank') if False else None
    ref=u.AnimPoseExtensions.get_bone_pose(u.AnimPoseExtensions.get_reference_pose(sk),'tank',u.AnimPoseSpaces.WORLD); rel=u.MathLibrary.make_relative_transform(u.Transform(u.Vector(0,-(-4+8.75*(i+.5)),66.5),u.Rotator(0,0,0),u.Vector(1,1,1)),ref)
    o.set_editor_property('relative_location',rel.translation); o.set_editor_property('relative_rotation',rel.rotation.rotator()); o.set_collision_profile_name('NoCollision')
p=path('Animations','BS_Scavenger_Locomotion')
if not EA.does_asset_exist(p):
    f=u.BlendSpaceFactory1D(); f.set_editor_property('target_skeleton',sk); bs=AT.create_asset('BS_Scavenger_Locomotion',folder('Animations'),u.BlendSpace1D,f); src=u.load_asset(AN+'BS_RoboHound_Locomotion')
    try: bs.set_editor_property('blend_parameters',src.get_editor_property('blend_parameters'))
    except Exception as e: log('blend parameters',str(e)[:200])
    log('bs',bs.get_class().get_name(),src.get_class().get_name())
    try:
        out=u.Array(u.BlendSample)
        for x in src.get_editor_property('sample_data'): y=x.copy(); y.set_editor_property('animation',get('Animations','A_Scavenger_'+y.get_editor_property('animation').get_name().split('_')[-1])); out.append(y)
        bs.set_editor_property('sample_data',out)
    except Exception as e: log('samples',str(e)[:200])
    log('samples',len(bs.get_editor_property('sample_data'))); save(bs)
for a,b in(('ABP_RoboHound','ABP_Scavenger'),('ABP_RoboHound_HitRocking','ABP_Scavenger_HitRocking')):
    if not EA.does_asset_exist(path('Animations',b)): q=EA.duplicate_asset(AN+a,path('Animations',b)); q.set_editor_property('target_skeleton',sk); save(q)
save(sk); u.BlueprintEditorLibrary.compile_blueprint(bp); save(bp)
def dump(name):
    a=u.load_asset(name); t=u.AssetExportTask(); f=os.environ['SHOT_OUT']+'/'+a.get_name()+'.t3d'; [t.set_editor_property(k,v) for k,v in dict(object=a,filename=f,automated=True,prompt=False,replace_identical=True,exporter=u.ObjectExporterT3D()).items()]; log('dump',a.get_name(),u.Exporter.run_asset_export_task(t))
for n in(AN+'ABP_RoboHound',AN+'ABP_RoboHound_HitRocking',AN+'ABP_Enforcer_SpareParts',AN+'AM_Enforcer_DeathFall','/Game/Enemies/Blueprints/Common/Common/Common/BP_Enemy_Enforcer','/Game/Enemies/Blueprints/Common/Common/Common/BP_Enemy_CyberDog','/Game/Enemies/Blueprints/Common/Common/Common/BP_RobotSpillsParts','/Game/Scrap/Data/Common/Common/Common/DA_ScrapPileShape'): dump(n)
log('DONE body')
