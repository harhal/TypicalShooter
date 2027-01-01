import bpy,sys,os,pickle,math,numpy as np
from mathutils import Vector
W=os.path.dirname(os.path.abspath(__file__)); a=sys.argv[sys.argv.index('--')+1:]
bpy.ops.wm.read_factory_settings(use_empty=True); sc=bpy.context.scene; sc.render.engine='BLENDER_EEVEE'; sc.view_settings.view_transform='Standard'; sc.world=bpy.data.worlds.new('w'); sc.world.use_nodes=True; sc.world.node_tree.nodes['Background'].inputs[0].default_value=(.5,.5,.55,1); sc.render.resolution_x=sc.render.resolution_y=700
l=bpy.data.lights.new('s','SUN'); l.energy=2.6; o=bpy.data.objects.new('s',l); sc.collection.objects.link(o); o.rotation_euler=(math.radians(50),0,math.radians(-35))
cam=bpy.data.cameras.new('c'); co=bpy.data.objects.new('c',cam); sc.collection.objects.link(co); sc.camera=co; cam.type='ORTHO'; cam.clip_end=9999
for n in a:
    T=pickle.load(open(f'{W}/out/{n}/face.pkl','rb')); O=[]
    for t in T:
        me=bpy.data.meshes.new('t'); me.from_pydata(t['v'].tolist(),[],t['cf'].tolist()); me.polygons.foreach_set('use_smooth',[True]*len(me.polygons)); at=me.attributes.new('Col','FLOAT_COLOR','POINT'); c=np.ones((len(t['v']),4)); q=t['col']; c[:,:3]=np.where(q<=.04045,q/12.92,((q+.055)/1.055)**2.4); at.data.foreach_set('color',c.ravel()); m=bpy.data.materials.new('m'); m.use_nodes=True; x=m.node_tree.nodes.new('ShaderNodeAttribute'); x.attribute_name='Col'; m.node_tree.links.new(x.outputs['Color'],m.node_tree.nodes['Principled BSDF'].inputs['Base Color']); m.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value=.7; me.materials.append(m); o=bpy.data.objects.new('t',me); sc.collection.objects.link(o); O.append(o)
    v=T[0]['v']; e=T[1]['v'].mean(0); c=Vector((0,e[1]+7,e[2]-2))
    for i,(az,el) in enumerate(((0,0),(-35,3),(90,0),(35,-12))): A_,E_=math.radians(az),math.radians(el); d=Vector((math.sin(A_)*math.cos(E_),-math.cos(A_)*math.cos(E_),math.sin(E_))); co.location=c+d*300; co.rotation_euler=(-d).to_track_quat('-Z','Y').to_euler(); cam.ortho_scale=30; sc.render.filepath=f'{W}/out/{n}/twin_{i}.png'; bpy.ops.render.render(write_still=True)
    [bpy.data.objects.remove(o) for o in O]
