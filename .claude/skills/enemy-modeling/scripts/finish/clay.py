import bpy,sys,os,pickle,math,numpy as np
from mathutils import Vector
W=os.path.dirname(os.path.abspath(__file__)); a=sys.argv[sys.argv.index('--')+1:]; N=a[0]; names=a[1:]
bpy.ops.wm.read_factory_settings(use_empty=True); sc=bpy.context.scene; m=bpy.data.materials.new('c'); m.use_nodes=True; b=m.node_tree.nodes['Principled BSDF']; b.inputs['Base Color'].default_value=(.55,.5,.47,1); b.inputs['Roughness'].default_value=.8
sc.render.engine='BLENDER_EEVEE'; sc.world=bpy.data.worlds.new('w'); sc.world.use_nodes=True; sc.world.node_tree.nodes['Background'].inputs[0].default_value=(.3,.32,.36,1)
for r,e in(((50,0,-40),3.5),((65,0,140),1.2)): l=bpy.data.lights.new('s','SUN'); l.energy=e; o=bpy.data.objects.new('s',l); sc.collection.objects.link(o); o.rotation_euler=[math.radians(x) for x in r]
cam=bpy.data.cameras.new('c'); co=bpy.data.objects.new('c',cam); sc.collection.objects.link(co); sc.camera=co; cam.type='ORTHO'; cam.clip_end=9999; sc.render.resolution_x=sc.render.resolution_y=800; sc.view_settings.view_transform='Standard'
for n in names:
    os_=[]
    for g in pickle.load(open(f'{W}/out/{N}_{n}.pkl','rb')):
        me=bpy.data.meshes.new(n); me.from_pydata(g['v'].tolist(),[],g['cf'].tolist()); me.polygons.foreach_set('use_smooth',[True]*len(me.polygons)); o=bpy.data.objects.new(n,me); me.materials.append(m); sc.collection.objects.link(o); os_.append(o)
    V=np.vstack([np.array([v.co for v in o.data.vertices]) for o in os_]); c=Vector((V.min(0)+V.max(0))/2); s=float(np.ptp(V,0).max())*1.1
    for k,az in(('f',-25),('b',155)):
        t=math.radians(az); d=Vector((math.sin(t),-math.cos(t),.25)).normalized(); co.location=c+d*500; co.rotation_euler=(-d).to_track_quat('-Z','Y').to_euler(); cam.ortho_scale=s; sc.render.filepath=f'{W}/out/clay_{N}_{n}_{k}.png'; bpy.ops.render.render(write_still=True)
    for o in os_: bpy.data.objects.remove(o)
