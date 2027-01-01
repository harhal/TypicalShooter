"""Raw bakes of an enemy in its own unwrap: normals of the dense twin, occlusion, creases, light, piece ids. paint.py turns them into textures."""
import bpy,sys,os,pickle,time,json,numpy as np
W=os.path.dirname(os.path.abspath(__file__)); sys.path[:0]=[W,W+'/conf']; import importlib,pieces,cloth
a=sys.argv[sys.argv.index('--')+1:]; N=a[0]; SZ=int(a[1]) if len(a)>1 else 4096; C=importlib.import_module(N); D=f'{W}/out/{N}'; os.makedirs(D,exist_ok=True); T0=time.time(); pieces.fix_images(); sc=bpy.context.scene; r=sc.render; r.engine='CYCLES'
pr=bpy.context.preferences.addons['cycles'].preferences; dev='CPU'
for t in('OPTIX','CUDA','HIP','ONEAPI'):
    try:
        pr.compute_device_type=t; pr.get_devices()
        if any(d.type==t for d in pr.devices):
            for d in pr.devices: d.use=d.type==t
            dev=t; break
    except TypeError: pass
sc.cycles.device='GPU' if dev!='CPU' else 'CPU'; print('DEV',dev)
A=next(o for o in bpy.data.objects if o.type=='ARMATURE'); A.data.pose_position='REST'
objs=[o for o in bpy.data.objects if o.type=='MESH' and not o.name.startswith('Guide') and o.data.uv_layers]; P=pieces.read(objs,pieces.pixels(pieces.find('BaseColor') or pieces.find('_D')))
for q in P: q.kind=C.kind(q)
objs=[o for o in objs if any(q.o is o and q.kind!='skip' for q in P)]
for o in bpy.data.objects:
    if o.type=='MESH' and o not in objs: o.hide_render=True
for o in objs: o.hide_set(False); o.hide_viewport=False
# --- the garments take their simulated shape; the game mesh gets the big folds, the dense twin all of them
dense={}; moved={o:None for o in objs}; X={}
for o in objs: c=np.empty(len(o.data.vertices)*3); o.data.vertices.foreach_get('co',c); X[o]=c.reshape(-1,3).copy()
for g in getattr(C,'CLOTH',{}):
    f_=f'{W}/out/{N}_{g}.pkl'
    if not os.path.exists(f_): print('Warn no cloth',g); continue
    for s in pickle.load(open(f_,'rb')):
        o=bpy.data.objects[s['obj']]; from mathutils.kdtree import KDTree; kb=KDTree(s['n']); [kb.insert(p_,i_) for i_,p_ in enumerate(s['base'])]; kb.balance(); qs=[q for q in P if q.o is o and q.kind==g and kb.find(q.co[0])[2]<.01]
        if not qs: print('Warn garment not found',g); continue
        s['verts']=qs[0].verts; s['inv']=np.array([kb.find(p_)[1] for p_ in qs[0].co]); v=cloth.smooth(cloth.smooth(s['v'],s['cf'],getattr(C,'CALM',4),.5,0),s['cf'],3); X[o][s['verts']]=v[:s['n']][s['inv']]; dense.setdefault(o,[]).append((v,s['cf'],s['verts']))
FT=pickle.load(open(D+'/face.pkl','rb')) if os.path.exists(D+'/face.pkl') else []
for s in FT: dense.setdefault(bpy.data.objects[s['obj']],[]).append((s['v'],s['cf'],s['verts'],s['col']))
def customs(o):
    n=np.empty(len(o.data.loops)*3); o.data.corner_normals.foreach_get('vector',n); return n.reshape(-1,3)
for o in objs: # normals: garments are smooth again, everything else keeps its own
    me=o.data; me.calc_loop_triangles(); n=customs(o); li=np.empty(len(me.loops),int); me.loops.foreach_get('vertex_index',li); me.vertices.foreach_set('co',X[o].ravel()); me.update()
    cl=np.zeros(len(me.vertices),bool); [cl.__setitem__(q.verts,True) for q in P if q.o is o and q.kind in getattr(C,'CLOTH',{})]
    if cl.any():
        k=cl[li]; new=n.copy()
        for q in [q for q in P if q.o is o and q.kind in C.CLOTH]:
            _,first,inv=np.unique(np.round(q.co,3),axis=0,return_index=True,return_inverse=True); at=np.full(len(me.vertices),-1); at[q.verts]=inv.ravel(); F=set(q.faces.tolist()); f=np.array([[at[i] for i in t.vertices] for t in me.loop_triangles if t.polygon_index in F]); v=X[o][q.verts][first]; fn=np.cross(v[f[:,1]]-v[f[:,0]],v[f[:,2]]-v[f[:,0]]); vn=np.zeros_like(v); [np.add.at(vn,f[:,j],fn) for j in range(3)]; vn/=np.linalg.norm(vn,axis=1)[:,None]+1e-9; m=np.isin(li,q.verts); new[m]=vn[at[li[m]]]
        n=new
    me.normals_split_custom_set(n.tolist())
# drop what cards will replace
rem=getattr(C,'REMOVE',('hair','brow')); import bmesh
A.data.pose_position='REST'; HP=[]
for q in P: # the old hair is the form the cards are laid on
    if q.kind in rem:
        F=set(q.faces.tolist()); _,first,inv=np.unique(np.round(q.co,3),axis=0,return_index=True,return_inverse=True); at=np.full(len(q.o.data.vertices),-1); at[q.verts]=inv.ravel(); f=np.array([[at[i] for i in t.vertices] for t in q.o.data.loop_triangles if t.polygon_index in F]); HP.append(dict(kind=q.kind,obj=q.o.name,bone=q.bone,tris=q.tris,v=q.co[first],f=f,W=q.W[first],gn=q.gn,id=q.id+1,col=q.col))
pickle.dump(HP,open(D+'/hair.pkl','wb'))
kept={}
ids={}
for o in objs:
    me=o.data; at=me.attributes.new('Pid','FLOAT_COLOR','POINT'); c=np.zeros((len(me.vertices),4),np.float32); dl=np.zeros(len(me.vertices),bool)
    for q in P:
        if q.o is o: c[q.verts]=(((q.id+1)%256)/255,((q.id+1)//256)/255,0,1); dl[q.verts]=q.kind in rem
    at.data.foreach_set('color',c.ravel())
    if dl.any(): bpy.context.view_layer.objects.active=o; bm=bmesh.new(); bm.from_mesh(me); bm.verts.ensure_lookup_table(); bmesh.ops.delete(bm,geom=[bm.verts[i] for i in np.nonzero(dl)[0]],context='VERTS'); bm.to_mesh(me); bm.free()
json.dump([dict(id=q.id+1,kind=q.kind,obj=q.o.name,tris=q.tris,bone=q.bone,min=q.min.tolist(),max=q.max.tolist(),col=[float(x) for x in q.col]) for q in P],open(D+'/pieces.json','w'))
objs.sort(key=lambda o:not o.name.startswith('SM_Enforcer_HeadShard'))
hi=[]
for o,L in dense.items(): # garment twins; the rest is baked on itself
    for v,f,vs,*cl in L:
        me=bpy.data.meshes.new('Hi'); me.from_pydata(v.tolist(),[],f.tolist()); me.polygons.foreach_set('use_smooth',[True]*len(me.polygons)); h=bpy.data.objects.new('Hi_'+o.name,me); sc.collection.objects.link(h); a=me.attributes.new('Col','FLOAT_COLOR','POINT'); q=np.ones((len(v),4),np.float32); q[:,:3]=cl[0] if cl else 0; q[:,3]=1; a.data.foreach_set('color',q.ravel())
        if not cl: s=h.modifiers.new('s','SUBSURF'); s.levels=s.render_levels=1
        hi.append((o,h,set(vs.tolist())))
# --- bake
def mat(build):
    m=bpy.data.materials.new('B'); m.use_nodes=True; nt=m.node_tree; nt.nodes.clear(); out=nt.nodes.new('ShaderNodeOutputMaterial'); e=nt.nodes.new('ShaderNodeEmission'); build(nt,e,out); t=nt.nodes.new('ShaderNodeTexImage'); nt.nodes.active=t; return m,t
def ao(dist,both=False):
    def b(nt,e,out): x=nt.nodes.new('ShaderNodeAmbientOcclusion'); x.samples=16; x.inputs['Distance'].default_value=dist; nt.links.new(x.outputs['AO'],e.inputs[0]); nt.links.new(e.outputs[0],out.inputs[0])
    return b
def lit(nt,e,out): g=nt.nodes.new('ShaderNodeNewGeometry'); v=nt.nodes.new('ShaderNodeVectorMath'); v.operation='MULTIPLY_ADD'; v.inputs[1].default_value=(.5,.5,.5); v.inputs[2].default_value=(.5,.5,.5); nt.links.new(g.outputs['Normal'],v.inputs[0]); nt.links.new(v.outputs[0],e.inputs[0]); nt.links.new(e.outputs[0],out.inputs[0])
def pid(nt,e,out): x=nt.nodes.new('ShaderNodeAttribute'); x.attribute_name='Pid'; nt.links.new(x.outputs['Color'],e.inputs[0]); nt.links.new(e.outputs[0],out.inputs[0])
def colr(nt,e,out): x=nt.nodes.new('ShaderNodeAttribute'); x.attribute_name='Col'; nt.links.new(x.outputs['Color'],e.inputs[0]); nt.links.new(e.outputs[0],out.inputs[0])
def posn(nt,e,out): g=nt.nodes.new('ShaderNodeNewGeometry'); v=nt.nodes.new('ShaderNodeVectorMath'); v.operation='MULTIPLY_ADD'; v.inputs[1].default_value=(1/300,)*3; v.inputs[2].default_value=(1/3,)*3; nt.links.new(g.outputs['Position'],v.inputs[0]); nt.links.new(v.outputs[0],e.inputs[0]); nt.links.new(e.outputs[0],out.inputs[0])
def nor(nt,e,out): b=nt.nodes.new('ShaderNodeBsdfPrincipled'); nt.links.new(b.outputs[0],out.inputs[0])
S=dict(AO=(ao(getattr(C,'AO',6.)),24),Ink=(ao(getattr(C,'INK',.9)),24),Lit=(lit,4),Pid=(pid,1),Pos=(posn,1),N=(nor,8)); 
if FT: S['Col']=(colr,4)
cov=lambda o:[q for q in P if q.o is o]
def one(o,m): o.data.materials.clear(); o.data.materials.append(m); o.data.polygons.foreach_set('material_index',[0]*len(o.data.polygons)); o.data.update()
sc.cycles.use_denoising=False
for o in objs:
    for m in o.modifiers: m.show_render=m.show_viewport=False
    o.hide_render=False
twin={}
for o,h,vs in hi: twin.setdefault(o,[]).append((h,vs))
for name,(b,smp) in S.items():
    im=bpy.data.images.new(name,SZ,SZ,alpha=False,float_buffer=name in('AO','Ink','Lit','Pos')); im.colorspace_settings.name='Non-Color'; im.generated_color={'N':(.5,.5,1,1),'Pid':(0,0,0,1),'Col':(0,0,0,1)}.get(name,(1,1,1,1)); m,t=mat(b); t.image=im; sc.cycles.samples=smp; sc.render.bake.margin=6 if name!='Pid' else 6
    for o in objs:
        for _,h,_v in hi: h.hide_render=True
        one(o,m); bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o; bpy.ops.object.bake(type='NORMAL' if name=='N' else 'EMIT',margin=4,use_clear=False)
        if name in('Pid','Pos'): continue
        for h,vs in twin.get(o,[]): # only the garment's faces receive its twin
            one(h,m); h.hide_render=False; tmp=o.copy(); tmp.data=o.data.copy(); sc.collection.objects.link(tmp); pq=tmp.data.attributes['Pid']; bm=bmesh.new(); bm.from_mesh(tmp.data); L=bm.verts.layers.float_color['Pid']; ident=next(q for q in P if q.o is o and set(q.verts[:3].tolist())<=vs); key=((ident.id+1)%256)/255,((ident.id+1)//256)/255
            bmesh.ops.delete(bm,geom=[v for v in bm.verts if abs(v[L][0]-key[0])>1e-3 or abs(v[L][1]-key[1])>1e-3],context='VERTS'); bm.to_mesh(tmp.data); bm.free(); o.hide_render=False
            others=[x for x in objs]; saved=o.data; # hide the coarse garment, so that it does not shade its twin
            bmo=bmesh.new(); bmo.from_mesh(o.data); L=bmo.verts.layers.float_color['Pid']; bmesh.ops.delete(bmo,geom=[v for v in bmo.verts if abs(v[L][0]-key[0])<1e-3 and abs(v[L][1]-key[1])<1e-3],context='VERTS'); rest=o.data.copy(); bmo.to_mesh(rest); bmo.free(); o.data=rest
            one(tmp,m); bpy.ops.object.select_all(action='DESELECT'); h.select_set(True); tmp.select_set(True); bpy.context.view_layer.objects.active=tmp; bpy.ops.object.bake(type='NORMAL' if name=='N' else 'EMIT',margin=4,use_clear=False,use_selected_to_active=True,cage_extrusion=.5,max_ray_distance=1.4); o.data=saved; bpy.data.objects.remove(tmp); h.hide_render=True
    if name=='Pos': np.save(D+'/Pos.npy',(pieces.pixels(im)[:,:,:3].clip(0,1)*65535).astype(np.uint16))
    elif name in('AO','Ink','Lit'):
        x=pieces.pixels(im); np.save(f'{D}/{name}.npy',(x[:,:,:3] if name=='Lit' else x[:,:,0]).astype(np.float16))
    else: im.filepath_raw=f'{D}/{name}.png'; im.file_format='PNG'; im.save()
    print('BAKED',name,'%.0fs'%(time.time()-T0),flush=True)
for o,h,_ in hi: bpy.data.objects.remove(h)
SF=os.path.dirname(os.path.abspath(bpy.data.filepath)); src={k:pieces.find(x) or pieces.find(y) for k,x,y in(('BaseColor','BaseColor','_D'),('ORM','ORM','_ORM'),('N','_N','_N'))}
json.dump({k:(f'{SF}/T_{N}_{k}.png' if os.path.exists(f'{SF}/T_{N}_{k}.png') else bpy.path.abspath(i.filepath)) for k,i in src.items()},open(D+'/src.json','w'))
for o in objs:
    for m in o.modifiers: m.show_render=m.show_viewport=True
for o in bpy.data.objects: o.hide_render=o.name.startswith('Guide')
A.data.pose_position='POSE'; bpy.context.preferences.filepaths.save_version=0; bpy.ops.wm.save_as_mainfile(filepath=D+'/geo.blend',compress=True); print('SAVED %.0fs'%(time.time()-T0))
