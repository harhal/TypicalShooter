"""Textures, material instance, meshes with 4 LODs, skeleton, clips, and the dummy mesh whose physics asset setup.py fills."""
import sys,os,glob; sys.dont_write_bytecode=True; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from enemy import *
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0'); L=u.MaterialEditingLibrary; SE=u.get_editor_subsystem(u.SkeletalMeshEditorSubsystem); TC=u.TextureCompressionSettings; TG=u.TextureGroup
def task(f,kind,name,o=None):
    if not os.path.exists(f): fail('no file',f)
    t=u.AssetImportTask(); [t.set_editor_property(k,v) for k,v in dict(filename=f,destination_path=folder(kind),destination_name=name,automated=True,replace_existing=True,save=False).items()]; o and t.set_editor_property('options',o); AT.import_asset_tasks([t]); a=u.load_asset(path(kind,name)); a or fail('import made no',name); return a
def ui(sk,anim=False,pa=False):
    o=u.FbxImportUI(); T=u.FBXImportType.FBXIT_ANIMATION if anim else u.FBXImportType.FBXIT_SKELETAL_MESH
    [o.set_editor_property(k,v) for k,v in dict(automated_import_should_detect_type=False,mesh_type_to_import=T,original_import_type=T,import_mesh=not anim,import_animations=anim,import_as_skeletal=True,import_materials=False,import_textures=False,create_physics_asset=pa).items()]; sk and o.set_editor_property('skeleton',sk)
    d=o.skeletal_mesh_import_data; [d.set_editor_property(k,v) for k,v in dict(import_morph_targets=True,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,normal_generation_method=u.FBXNormalGenerationMethod.MIKK_T_SPACE,update_skeleton_reference_pose=False,use_t0_as_ref_pose=False).items()]
    if anim: d=o.anim_sequence_import_data; [d.set_editor_property(k,v) for k,v in dict(animation_length=u.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME,import_bone_tracks=True,remove_redundant_keys=False).items()]
    return o
names=[('Textures',f'T_{N}_{k}') for k in('BaseColor','ORM','Normal')]+[('Materials','MI_'+N)]+[('Meshes',p) for p in J['parts']]+[('Animations',f'A_{N}_{c}') for c in J['clips']]
if os.environ.get('ONLY')!='clips':
    [fresh(*x) for x in names]; src=J['textures']['folder']; src=src if ':' in src else PROJ+'/'+src
    def tex(k,f,comp,group):
        t=task(f'{src}/T_{N}_{f}.png','Textures',f'T_{N}_{k}'); [t.set_editor_property(a,b) for a,b in dict(srgb=k=='BaseColor',compression_settings=comp,lod_group=group).items()]
        if k=='Normal': t.set_editor_property('flip_green_channel',J['textures']['normal']=='opengl')
        save(t); return t
    T=dict(BaseColor=tex('BaseColor','BaseColor',TC.TC_DEFAULT,TG.TEXTUREGROUP_CHARACTER),ORM=tex('ORM','ORM',TC.TC_MASKS,TG.TEXTUREGROUP_CHARACTER_SPECULAR),Normal=tex('Normal','N',TC.TC_NORMALMAP,TG.TEXTUREGROUP_CHARACTER_NORMAL_MAP))
    def inst(name,parent): m=u.load_asset(path('Materials',name)) if EA.does_asset_exist(path('Materials',name)) else AT.create_asset(name,folder('Materials'),u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew()); L.set_material_instance_parent(m,u.load_asset(parent)); return m
    mi=inst('MI_'+N,J['material']['parent']); [L.set_material_instance_texture_parameter_value(mi,k,t) for k,t in T.items()]; L.set_material_instance_scalar_parameter_value(mi,'EmissiveStrength',J['material'].get('emissive',1.)); L.update_material_instance(mi); save(mi); hm=None
    if J['material'].get('hair_tint'): hm=inst(f'MI_{N}_Hair','/Game/Characters/Materials/Common/Common/Common/M_HairStrands'); L.set_material_instance_vector_parameter_value(hm,'Tint',u.LinearColor(*J['material']['hair_tint'],1)); L.update_material_instance(hm); save(hm)
    sk=u.load_asset(J['skeleton']) if J.get('skeleton') else u.load_asset(path('Meshes','SK_'+N)) if EA.does_asset_exist(path('Meshes','SK_'+N)) else None
    for p in J['parts']:
        old=None if fresh('Meshes',p) else u.load_asset(path('Meshes',p)); keep=old and {k:old.get_editor_property(k) for k in('physics_asset','post_process_anim_blueprint')}
        m=task(f'{FBX}/{p}.fbx','Meshes',p,ui(sk)); [m.set_editor_property(k,v) for k,v in(keep or {}).items()]
        if not sk: sk=m.get_editor_property('skeleton'); EA.rename_loaded_asset(sk,path('Meshes','SK_'+N)) or fail('skeleton not renamed')
        SE.regenerate_lod(m,4); lods=sorted(glob.glob(f'{FBX}/{p}_LOD[1-9].fbx')); [SE.import_lod(m,i+1,f)<0 and fail('LOD',f) for i,f in enumerate(lods)]   # own LODs only when the hair is cards
        out=u.Array(u.SkeletalMaterial)                       # after the LODs; editing the elements in place changes nothing
        for x in m.get_editor_property('materials'): y=x.copy(); y.set_editor_property('material_interface',hm if hm and 'Hair' in str(x.material_slot_name) else mi); out.append(y)
        m.set_editor_property('materials',out); save(m); k=SE.get_lod_count(m); b=m.get_bounds(); log(p,'LODs',k,[SE.get_num_verts(m,i) for i in range(k)],'centre',b.origin.to_tuple(),'half',b.box_extent.to_tuple())
    save(sk)
    if J.get('colliders') and (REPLACE or not EA.does_asset_exist(path('Meshes','PA_'+N))): save(task(f'{FBX}/SKM_{N}_Colliders.fbx','Meshes',f'SKM_{N}_Colliders',ui(sk,pa=True))); save(u.load_asset(path('Meshes',f'SKM_{N}_Colliders_PhysicsAsset'))); save(sk)
sk=skeleton()
for c in J['clips']:
    n=f'A_{N}_{c}'; fresh('Animations',n)
    if not os.path.exists(f'{FBX}/{n}.fbx'): log('FAIL no clip file',n); continue
    a=task(f'{FBX}/{n}.fbx','Animations',n,ui(sk,True)); save(a); log(n,'%.2f s'%a.get_play_length())
log('DONE import')
