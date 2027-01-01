"""Trial: what the skill's scripts do not do. Materials of lamp, glass and contents; contents as static meshes; animation blueprint."""
import sys,os; sys.path.insert(0,os.environ['UEH']); from enemy import *
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0'); L=u.MaterialEditingLibrary; base=u.load_asset(J['material']['parent'])
log('params',[str(x) for x in L.get_scalar_parameter_names(base)],[str(x) for x in L.get_vector_parameter_names(base)],[str(x) for x in L.get_static_switch_parameter_names(base)])
def asset(name,kind,cls,f): p=path(kind,name); return u.load_asset(p) if EA.does_asset_exist(p) else AT.create_asset(name,folder(kind),cls,f)
def mi(name,glow):
    m=asset(name,'Materials',u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew()); L.set_material_instance_parent(m,get('Materials','MI_'+N)); L.set_material_instance_scalar_parameter_value(m,'EmissiveStrength',glow); L.update_material_instance(m); save(m); return m
lamp=mi('MI_Scavenger_Lamp',0.); fill=mi('MI_Scavenger_Fill',0.)
gm=asset('M_Scavenger_Glass','Materials',u.Material,u.MaterialFactoryNew())
if L.get_num_material_expressions(gm)==0:
    gm.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT); gm.set_editor_property('translucency_lighting_mode',u.TranslucencyLightingMode.TLM_SURFACE); gm.set_editor_property('used_with_skeletal_mesh',True)
    def par(n,v,prop,vec=False):
        e=L.create_material_expression(gm,u.MaterialExpressionVectorParameter if vec else u.MaterialExpressionScalarParameter,-400,0); e.set_editor_property('parameter_name',n); e.set_editor_property('default_value',v); L.connect_material_property(e,'',prop)
    par('GlassColor',u.LinearColor(.03,.03,.035,1),u.MaterialProperty.MP_BASE_COLOR,True); par('Opacity',.22,u.MaterialProperty.MP_OPACITY); par('Roughness',.12,u.MaterialProperty.MP_ROUGHNESS); L.recompile_material(gm); save(gm)
def slot(name,m):
    k=get('Meshes',name); out=u.Array(u.SkeletalMaterial)
    for x in k.get_editor_property('materials'): y=x.copy(); y.set_editor_property('material_interface',m); out.append(y)
    k.set_editor_property('materials',out); save(k)
slot('SKM_Scavenger_Lamp',lamp); slot('SKM_Scavenger_Glass',gm)
for n in('Chrome','Bone','Sulfur'):
    n='SM_Scavenger_Fill'+n
    o=u.FbxImportUI(); T=u.FBXImportType.FBXIT_STATIC_MESH; [o.set_editor_property(k,v) for k,v in dict(automated_import_should_detect_type=False,mesh_type_to_import=T,original_import_type=T,import_mesh=True,import_as_skeletal=False,import_materials=False,import_textures=False).items()]
    d=o.static_mesh_import_data; d.set_editor_property('combine_meshes',True); d.set_editor_property('auto_generate_collision',False); d.set_editor_property('normal_import_method',u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    t=u.AssetImportTask(); [t.set_editor_property(k,v) for k,v in dict(filename=f'{FBX}/{n}.fbx',destination_path=folder('Meshes'),destination_name=n,automated=True,replace_existing=True,save=False,options=o).items()]; AT.import_asset_tasks([t]); m=get('Meshes',n); m.set_material(0,fill); save(m); b=m.get_bounds(); log(n,b.origin.to_tuple(),b.box_extent.to_tuple())
# animation blueprint and blend space: copies of the hound's
H='/Game/Enemies/Animations/Common/Common/Common/'; sk=skeleton()
try:
    p=path('Animations','BS_Scavenger_Locomotion'); bs=u.load_asset(p) if EA.does_asset_exist(p) else EA.duplicate_asset(H+'BS_RoboHound_Locomotion',p); sd=bs.get_editor_property('sample_data'); out=u.Array(u.BlendSample)
    for x in sd: y=x.copy(); a=y.get_editor_property('animation'); c=a.get_name().split('_')[-1]; y.set_editor_property('animation',get('Animations',f'A_{N}_{c}')); out.append(y); log('sample',c,y.get_editor_property('sample_value').to_tuple())
    bs.set_editor_property('sample_data',out); log('blend space samples set')
except Exception as e: log('blend space:',str(e)[:300])
try:
    for s in('ABP_RoboHound','ABP_RoboHound_HitRocking'):
        root=u.load_asset(H+s).get_path_name()
        for o in u.ObjectIterator(u.EdGraphNode):
            if o.get_path_name().startswith(root+':') and 'AnimGraphNode' in o.get_class().get_name(): log(s,o.get_class().get_name(),o.get_name())
        log(s,'variables',[str(x) for x in u.BlueprintEditorLibrary.list_member_variable_names(u.load_asset(H+s))] if hasattr(u.BlueprintEditorLibrary,'list_member_variable_names') else '')
except Exception as e: log('abp:',str(e)[:300])
log('DONE extra')
