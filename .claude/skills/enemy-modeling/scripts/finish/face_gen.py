"""MPFB face of an enemy: BLENDER_USER_RESOURCES=<mpfb profile> blender -b --python face_gen.py -- <enemy>. Writes face.npz and clay views."""
import bpy,sys,os,importlib,math,numpy as np
W=os.path.dirname(os.path.abspath(__file__)); sys.path[:0]=[W,W+'/conf']; N=sys.argv[sys.argv.index('--')+1]; C=importlib.import_module(N+'_face'); D=f'{W}/out/{N}'; os.makedirs(D,exist_ok=True)
def imp(p,k):
    for a in list(sys.modules):
        if a.endswith(p): return getattr(importlib.import_module(a),k)
HS=imp("mpfb.services.humanservice","HumanService"); TS=imp("mpfb.services.targetservice","TargetService"); LS=imp("mpfb.services.locationservice","LocationService"); HP=imp("mpfb.entities.objectproperties","HumanObjectProperties")
h=HS.create_human(); [HP.set_value(k,v,entity_reference=h) for k,v in C.MACRO.items()]; TS.reapply_macro_details(h); root=LS.get_mpfb_data('targets')
for t,w in C.TARGETS.items():
    p=os.path.join(root,t+'.target.gz')
    TS.load_target(h,p,weight=w) if os.path.exists(p) else print('Error missing target',t)
kb=h.data.shape_keys; n=len(h.data.vertices); v=np.empty(n*3); kb.key_blocks[0].data.foreach_get('co',v); v=v.copy()
for k in kb.key_blocks[1:]: a=np.empty(n*3); k.data.foreach_get('co',a); r=np.empty(n*3); k.relative_key.data.foreach_get('co',r); v+=k.value*(a-r)
v=v.reshape(-1,3); G={g.index:g.name for g in h.vertex_groups}; grp={}
for q in h.data.vertices:
    for g in q.groups: grp.setdefault(G[g.group],[]).append(q.index)
F=[tuple(p.vertices) for p in h.data.polygons]; top=v[grp['body']][:,2].max(); face=[]
B=set(grp['body']); f=[p for p in F if all(i in B for i in p) and v[list(p)][:,2].min()>top-.42]
if hasattr(C,'shape'): v=C.shape(v,grp,top)
np.savez(D+'/face.npz',v=v,f=np.array(f),lips=np.array(grp['lips']),el=np.array(grp['helper-l-eye']),er=np.array(grp['helper-r-eye']),ears=np.array(grp.get('ears',[])),top=top)
sc=bpy.context.scene; [bpy.data.objects.remove(o) for o in list(sc.objects)]
def add(name,v,f,col,sub=2):
    me=bpy.data.meshes.new(name); me.from_pydata(np.asarray(v).tolist(),[],[tuple(map(int,p)) for p in f]); [setattr(p,'use_smooth',True) for p in me.polygons]; o=bpy.data.objects.new(name,me); sc.collection.objects.link(o); m=bpy.data.materials.new(name); m.use_nodes=True; m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value=(*col,1); me.materials.append(m); s=o.modifiers.new('s','SUBSURF'); s.levels=s.render_levels=sub; return o
add('head',v,f,(.5,.42,.52)); ef=[p for p in F if all(i in set(grp['helper-l-eye']+grp['helper-r-eye']) for i in p)]; add('eyes',v,ef,(.8,.8,.75),1)
r=sc.render; r.engine='BLENDER_EEVEE'; w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(.12,.12,.13,1); sc.view_settings.view_transform='Standard'
for rot,en in(((50,0,-35),3.2),((65,0,60),1.)): l=bpy.data.lights.new('S','SUN'); l.energy=en; q=bpy.data.objects.new('S',l); q.rotation_euler=[math.radians(x) for x in rot]; sc.collection.objects.link(q)
cd=bpy.data.cameras.new('C'); c=bpy.data.objects.new('C',cd); sc.collection.objects.link(c); sc.camera=c; cd.type='ORTHO'; r.resolution_x=r.resolution_y=640; from mathutils import Vector; t=Vector((0,-.05,top-.13))
for i,(y,e) in enumerate(((0,0),(40,-10),(90,0))): a=math.radians(y); e=math.radians(e); d=Vector((math.sin(a)*math.cos(e),-math.cos(a)*math.cos(e),math.sin(e))); c.location=t+d*20; c.rotation_euler=(-d).to_track_quat('-Z','Y').to_euler(); cd.ortho_scale=.34; r.filepath=f'{D}/face_{i}.png'; bpy.ops.render.render(write_still=True)
print('FACE',N,'top',round(top,3),'verts',len(v),len(f))
