import sys,os,json; sys.path.insert(0,os.environ['UEH']); from enemy import *
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0'); L=u.MaterialEditingLibrary; SE=u.get_editor_subsystem(u.SkeletalMeshEditorSubsystem); AL=u.AnimationLibrary; EB='/Game/Enemies/{}/Common/Common/Common/'; sk=skeleton()
def step(f):
    try: f()
    except SystemExit: raise
    except Exception as e: log('FAIL',f.__name__,str(e)[:300])
def ui(s,anim=False):
    o=u.FbxImportUI(); T=u.FBXImportType.FBXIT_ANIMATION if anim else u.FBXImportType.FBXIT_SKELETAL_MESH
    [o.set_editor_property(k,v) for k,v in dict(automated_import_should_detect_type=False,mesh_type_to_import=T,original_import_type=T,import_mesh=not anim,import_animations=anim,import_as_skeletal=True,import_materials=False,import_textures=False,create_physics_asset=False).items()]; s and o.set_editor_property('skeleton',s)
    d=o.skeletal_mesh_import_data; [d.set_editor_property(k,v) for k,v in dict(normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,normal_generation_method=u.FBXNormalGenerationMethod.MIKK_T_SPACE,update_skeleton_reference_pose=False,use_t0_as_ref_pose=False).items()]
    if anim: d=o.anim_sequence_import_data; [d.set_editor_property(k,v) for k,v in dict(animation_length=u.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME,import_bone_tracks=True,remove_redundant_keys=False).items()]
    return o
def task(kind,name,o): t=u.AssetImportTask(); [t.set_editor_property(k,v) for k,v in dict(filename=f'{FBX}/{name}.fbx',destination_path=folder(kind),destination_name=name,automated=True,replace_existing=True,save=False,options=o).items()]; AT.import_asset_tasks([t]); return get(kind,name)
def virtual():
    a=get('Animations','A_Scavenger_Idle')
    for b in('hand_l','hand_r','foot_l','foot_r'): log('virtual',b,AL.add_virtual_bone(a,'root',b))
    save(sk)
def spare():
    p=path('Meshes','SK_Scavenger_SpareParts'); s=u.load_asset(p) if EA.does_asset_exist(p) else None; m=task('Meshes','SKM_Scavenger_SpareParts',ui(s))
    if not s: s=m.get_editor_property('skeleton'); EA.rename_loaded_asset(s,p) or fail('skeleton name')
    SE.regenerate_lod(m,3); out=u.Array(u.SkeletalMaterial); kit=u.load_asset('/Game/Scrap/Materials/Common/Common/Common/MI_ScrapKit')
    for x in m.get_editor_property('materials'): y=x.copy(); y.set_editor_property('material_interface',kit); out.append(y)
    m.set_editor_property('materials',out); save(m); save(s); a=task('Animations','A_Scavenger_SpillParts',ui(s,True)); save(a); log('spill clip',a.get_play_length())
    q=path('Animations','ABP_Scavenger_SpareParts'); EA.does_asset_exist(q) or EA.duplicate_asset(EB.format('Animations')+'ABP_Enforcer_SpareParts',q); b=u.load_asset(q); b.set_editor_property('target_skeleton',s)
    for o in u.ObjectIterator(u.AnimGraphNode_SequencePlayer):
        if o.get_path_name().startswith(b.get_path_name()+':'): n=o.get_editor_property('node'); n.set_editor_property('sequence',a); o.set_editor_property('node',n); log('spare parts clip set')
    u.BlueprintEditorLibrary.compile_blueprint(b); save(b)
def death():
    a=get('Animations','A_Scavenger_Death'); j=json.load(open(os.environ['SHOT_OUT']+'/../sp/eye.json')); have=[str(x) for x in AL.get_animation_curve_names(a,u.RawCurveTrackTypes.RCT_FLOAT)]; log('curves from FBX',have)
    if 'EyePower' not in have: AL.add_curve(a,'EyePower',u.RawCurveTrackTypes.RCT_FLOAT,False); AL.add_float_curve_keys(a,'EyePower',[f/30 for f,_ in j['eye']],[v for _,v in j['eye']])
    log('eye',len(AL.get_float_keys(a,'EyePower')[0]),AL.get_float_value_at_time(a,'EyePower',1/15) if hasattr(AL,'get_float_value_at_time') else '')
    if not AL.get_animation_notify_events(a):
        t=AL.get_animation_notify_track_names(a) ; t=t[0] if t else AL.add_animation_notify_track(a,'Sparks') or 'Sparks'
        for s in j['sparks'].split(): f,b=s.split(':'); n=AL.add_animation_notify_event(a,t,int(f)/30,u.AnimNotify_PlayNiagaraEffect); [n.set_editor_property(k,v) for k,v in dict(template=u.load_asset(EB.format('Effects')+'NS_PixelJointSparks'),scale=u.Vector(.3,.3,.3),attached=False,socket_name=b).items()]
    log('notifies',len(AL.get_animation_notify_events(a))); save(a)
    p=path('Animations','AM_Scavenger_Death')
    if not EA.does_asset_exist(p): f=u.AnimMontageFactory(); f.set_editor_property('source_animation',a); f.set_editor_property('target_skeleton',sk); AT.create_asset('AM_Scavenger_Death',folder('Animations'),u.AnimMontage,f)
    m=u.load_asset(p); m.set_editor_property('enable_auto_blend_out',False); b=m.get_editor_property('blend_in'); b.set_editor_property('blend_time',.2); m.set_editor_property('blend_in',b); save(m); log('montage',m.get_play_length())
def burning():
    n='MI_Scavenger_Burning'; p=path('Materials',n); m=u.load_asset(p) if EA.does_asset_exist(p) else AT.create_asset(n,folder('Materials'),u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew()); L.set_material_instance_parent(m,get('Materials','MI_Scavenger')); src=u.load_asset(EB.format('Materials')+'MI_Enforcer_Burning')
    m.set_editor_property('base_property_overrides',src.get_editor_property('base_property_overrides').copy()); log('Burns',L.set_material_instance_static_switch_parameter_value(m,'Burns',True))
    for k in('BurnUpwards','BurnRim','BurnGlow','BurnChar'): L.set_material_instance_scalar_parameter_value(m,k,L.get_material_instance_scalar_parameter_value(src,k))
    for k in('BurnRimColor','BurnGlowColor'): L.set_material_instance_vector_parameter_value(m,k,L.get_material_instance_vector_parameter_value(src,k))
    L.set_material_instance_scalar_parameter_value(m,'BurnReach',50.); L.update_material_instance(m); save(m)
def body():
    bp=get('Blueprints','BP_Enemy_Scavenger'); h=subobjects(bp)
    if 'Spill' not in h: q=u.AddNewSubobjectParams(); q.parent_handle=h['Default__BP_Enemy_Scavenger_C'][0]; q.new_class=u.load_asset(EB.format('Blueprints')+'BP_RobotSpillsParts').generated_class(); q.blueprint_context=bp; S=u.get_engine_subsystem(u.SubobjectDataSubsystem); k,why=S.add_new_subobject(q); S.rename_subobject(k,u.Text('Spill')); log('spill',str(why)); h=subobjects(bp)
    s=h['Spill'][1]; P=dict(SpareParts=get('Meshes','SKM_Scavenger_SpareParts'),FallClip=get('Animations','A_Scavenger_SpillParts'),FallAnim=get('Animations','ABP_Scavenger_SpareParts').generated_class(),Plating=get('Materials','MI_Scavenger_Burning'),BodyFall=get('Animations','AM_Scavenger_Death'),PartsBounds=1.3,BurnDelay=0.,BurnTime=2.,BurnReach=50.,FallReach=95.,FallTime=1.,SparkSize=12.,SinkShare=0.,FlamesPerBone=0,EmberEvery=.07,SparkSpread=5.,Sparks=u.load_asset(EB.format('Effects')+'NS_PixelEmbers'))
    for k,v in P.items(): s.set_editor_property(k,v)
    src=subobjects(u.load_asset(EB.format('Blueprints')+'BP_Enemy_Enforcer'))['Spill'][1]; s.set_editor_property('SparkColor',src.get_editor_property('SparkColor'))
    d=h['Death'][1]; d.set_editor_property('scrap',.5); h['Death Ragdoll'][1].set_editor_property('ragdoll_on_death',False)
    lk=h['Look'][1]; k=lk.get_editor_property('look'); k.import_text('(Body=(R=0.160000,G=0.050000,B=0.080000,A=1.000000),Accent=(R=1.000000,G=0.007000,B=0.007000,A=1.000000),Parts=((Location=(X=41.500000,Y=0.000000,Z=29.300000),Size=(X=10.000000,Y=3.200000,Z=1.700000),Rotation=(Pitch=-32.600000,Yaw=0.000000,Roll=0.000000),bAccent=True,Glow=2.200000,Group="Core",Bone="head")))'); lk.set_editor_property('look',k)
    u.BlueprintEditorLibrary.compile_blueprint(bp); c=u.get_default_object(bp.generated_class()); c.set_editor_property('death_life_span',2.2); lamp=[x for x in subobjects(bp).items() if x[0]=='Lamp'][0][1][1]; save(bp)
for f in(virtual,spare,death,burning,body): step(f)
log('DONE fall')
