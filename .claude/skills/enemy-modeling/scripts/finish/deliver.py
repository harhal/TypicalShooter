"""deliver.py -- <enemy>: final file for SourceArt, meshes for Unreal with card aware LODs. full.blend (or geo.blend) -> SourceArt, out/<enemy>/fbx"""
import bpy,bmesh,sys,os,shutil,json,importlib,numpy as np
W=os.path.dirname(os.path.abspath(__file__)); sys.path[:0]=[W,W+'/conf']; N=sys.argv[-1]; C=importlib.import_module(N); D=f'{W}/out/{N}'; R=os.environ['ART']+'/'+N; OUT=D+'/fbx'; shutil.rmtree(OUT,ignore_errors=True); os.makedirs(OUT)
bpy.ops.wm.open_mainfile(filepath=D+('/full.blend' if os.path.exists(D+'/full.blend') else '/geo.blend')); A=next(o for o in bpy.data.objects if o.type=='ARMATURE')
for t in('BaseColor','ORM','N'): shutil.copy(f'{D}/T_{N}_{t}.png',f'{R}/T_{N}_{t}.png')
def tex(nt,p,cs): i=bpy.data.images.load(p,check_existing=True); i.colorspace_settings.name=cs; n=nt.nodes.new('ShaderNodeTexImage'); n.image=i; return n
m=bpy.data.materials.new('tmp'); m.use_nodes=True; nt=m.node_tree; b=nt.nodes['Principled BSDF']; L=nt.links.new; c,o,n=[tex(nt,f'{R}/T_{N}_{t}.png',cs) for t,cs in(('BaseColor','sRGB'),('ORM','Non-Color'),('N','Non-Color'))]; c.image.alpha_mode='CHANNEL_PACKED'; s=nt.nodes.new('ShaderNodeSeparateColor'); L(o.outputs[0],s.inputs[0]); L(s.outputs[1],b.inputs['Roughness']); L(s.outputs[2],b.inputs['Metallic'])
k=nt.nodes.new('ShaderNodeNormalMap'); sc_=nt.nodes.new('ShaderNodeSeparateColor'); cc_=nt.nodes.new('ShaderNodeCombineColor'); iv=nt.nodes.new('ShaderNodeMath'); iv.operation='SUBTRACT'; iv.inputs[0].default_value=1; L(n.outputs[0],sc_.inputs[0]); L(sc_.outputs[0],cc_.inputs[0]); L(sc_.outputs[1],iv.inputs[1]); L(iv.outputs[0],cc_.inputs[1]); L(sc_.outputs[2],cc_.inputs[2]); L(cc_.outputs[0],k.inputs['Color']); L(k.outputs[0],b.inputs['Normal']); L(c.outputs[0],b.inputs['Base Color']); L(c.outputs[0],b.inputs['Emission Color']); L(c.outputs[1],b.inputs['Emission Strength'])
objs=[q for q in bpy.data.objects if q.type=='MESH' and not q.name.startswith('Guide') and 'Screen' not in q.name and 'ElectricArc' not in q.name]
for q in objs:
    for i,x in enumerate(q.data.materials):
        if x is None or 'Hair' not in x.name: q.data.materials[i]=m
    if not q.data.materials: q.data.materials.append(m)
    for a in('Pid','Face','KeepN','TN'):
        if a in q.data.attributes: q.data.attributes.remove(q.data.attributes[a])
for x in list(bpy.data.materials):
    if x is not m and x.users==0: bpy.data.materials.remove(x)
old=bpy.data.materials.get('M_'+N) or bpy.data.materials.get('MI_'+N)
if old and old is not m: old.name='gone'
m.name=getattr(C,'MATNAME','M_'+N)
def rest(): A.data.pose_position='REST'; bpy.context.view_layer.update()
KW=dict(use_selection=True,add_leaf_bones=False,mesh_smooth_type='FACE',use_mesh_modifiers=False,bake_anim=False,armature_nodetype='NULL',path_mode='STRIP',use_tspace=True)
def exp(q,name,arm=True):
    bpy.ops.object.select_all(action='DESELECT'); [x.hide_set(False) for x in q]; [x.select_set(True) for x in q]; arm and A.select_set(True); bpy.context.view_layer.objects.active=A if arm else q[0]; bpy.ops.export_scene.fbx(filepath=f'{OUT}/{name}.fbx',object_types={'ARMATURE','MESH'} if arm else {'MESH'},**KW)
def islands(me,sel):
    par=list(range(len(me.vertices)))
    def f(i):
        while par[i]!=i: par[i]=par[par[i]]; i=par[i]
        return i
    for p in me.polygons:
        if sel[p.index]:
            for v in p.vertices[1:]: par[f(p.vertices[0])]=f(v)
    return np.array([f(i) for i in range(len(par))])
def lod(q,ratio,step):
    """Body by decimation, hair by leaving out cards and widening the rest."""
    d=q.copy(); d.data=q.data.copy(); q.users_collection[0].objects.link(d); me=d.data; hi=next((i for i,x in enumerate(me.materials) if x and 'Hair' in x.name),None); bpy.ops.object.select_all(action='DESELECT'); d.select_set(True); bpy.context.view_layer.objects.active=d; d.modifiers.clear(); parts=[d]
    if hi is not None:
        sel=np.array([p.material_index==hi for p in me.polygons]); isl=islands(me,sel); hv=np.zeros(len(me.vertices),bool); 
        for p in me.polygons:
            if sel[p.index]: hv[list(p.vertices)]=True
        ids,cnt=np.unique(isl[hv],return_counts=True); cards=[i for i,c_ in zip(ids,cnt) if c_<=60]; hv0=hv.copy(); hv=hv&np.isin(isl,cards); keep=set(cards[::step]); ax=np.empty(len(me.vertices)*3); me.attributes['CardAxis'].data.foreach_get('vector',ax); ax=ax.reshape(-1,3); co=np.empty(len(me.vertices)*3); me.vertices.foreach_get('co',co); co=co.reshape(-1,3); w=np.isin(isl,cards)&hv; co[w]=ax[w]+(co[w]-ax[w])*(1+.5*(step-1)); nn=np.empty(len(me.loops)*3); me.corner_normals.foreach_get('vector',nn); me.vertices.foreach_set('co',co.ravel()); me.normals_split_custom_set(nn.reshape(-1,3).tolist())
        kill=hv&~np.isin(isl,list(keep)); g=d.vertex_groups.new(name='_hair'); g.add([int(i) for i in np.nonzero(hv)[0]],1,'REPLACE'); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='DESELECT'); bpy.ops.object.mode_set(mode='OBJECT'); [setattr(me.vertices[int(i)],'select',True) for i in np.nonzero(kill)[0]]; bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.delete(type='VERT'); bpy.ops.object.mode_set(mode='OBJECT')
    t=d.modifiers.new('d','DECIMATE'); t.ratio=ratio
    if hi is not None: t.vertex_group='_hair'; t.invert_vertex_group=True
    t.use_collapse_triangulate=True; bpy.ops.object.modifier_apply(modifier='d')
    if '_hair' in d.vertex_groups: d.vertex_groups.remove(d.vertex_groups['_hair'])
    x=d.modifiers.new('Armature','ARMATURE'); x.object=A; return d
rest(); info={}
tris=lambda q:sum(len(p.vertices)-2 for p in q.data.polygons)
JOB=C.EXPORT(objs)
for name,(qs,arm) in JOB.items():
    keep=[(q,q.name) for q in qs]
    if name!='SKM_Enforcer' and len(qs)==1: q=qs[0]; exp([q],name,arm); info[name]=[tris(q)]
    else: exp(qs,name,arm); info[name]=[sum(tris(q) for q in qs)]
    if arm and any(x and 'Hair' in x.name for q in qs for x in q.data.materials):
        for i,(r,st) in enumerate(((.35,2),(.12,3),(.05,5)),1):
            nm=[q.name for q in qs]; d=[lod(q,r,st) for q in qs]
            for q,x in zip(qs,d): q.name='src_'+x.name[:20]; 
            for x,n_ in zip(d,nm): x.name=n_; 
            exp(d,f'{name}_LOD{i}'); info[name].append(sum(tris(x) for x in d)); [bpy.data.meshes.remove(x.data) for x in d]
            for q,n_ in zip(qs,nm): q.name=n_
print('DELIVER',json.dumps(info),'total',sum(v[0] for v in info.values())); mx=0
for q in objs:
    g={v.index:sum(1 for x in v.groups if x.weight>.001) for v in q.data.vertices}; mx=max(mx,max(g.values(),default=0)); z=sum(1 for x in g.values() if x==0); 
    if z and q.parent: print('UNWEIGHTED',q.name,z)
print('MAXBONES',mx); A.data.pose_position='POSE'
for q in bpy.data.objects: q.select_set(False)
if getattr(C,'HIDE',None): [setattr(q,'hide_render',True) for q in objs if C.HIDE(q)]
for i in bpy.data.images:
    if 'OfficeWorker_Hair' in i.filepath: i.filepath=os.environ['ART']+'/OfficeWorkers/'+os.path.basename(i.filepath.replace(chr(92),'/'))
for i in list(bpy.data.images):
    if i.users==0 or i.name.startswith('S_') : bpy.data.images.remove(i)
bpy.ops.outliner.orphans_purge(do_recursive=True); bpy.context.preferences.filepaths.save_version=0; F=f'{R}/{N}.blend'; bpy.ops.wm.save_as_mainfile(filepath=F,compress=True); bpy.ops.file.make_paths_relative(); bpy.ops.wm.save_mainfile(compress=True); print('IMAGES',[i.filepath for i in bpy.data.images])
