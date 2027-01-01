"""look.py -- <blend> <textures dir or -> <out prefix> view:az:el:x,y,z:size ...  (cel: the game's stepped light is left to post)"""
import bpy,sys,os,math
from mathutils import Vector
a=sys.argv[sys.argv.index('--')+1:]; bpy.ops.wm.open_mainfile(filepath=a[0]); sc=bpy.context.scene; N=a[1]; D=a[2]; out=a[3]; W=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,W); import pieces; pieces.fix_images()
if D!='-':
    m=bpy.data.materials.new('MI_'+N); m.use_nodes=True; nt=m.node_tree; b=nt.nodes['Principled BSDF']; L=nt.links.new
    def tex(t,cs): i=bpy.data.images.load(f'{D}/T_{N}_{t}.png'); i.colorspace_settings.name=cs; n=nt.nodes.new('ShaderNodeTexImage'); n.image=i; return n
    c,o,n=tex('BaseColor','sRGB'),tex('ORM','Non-Color'),tex('N','Non-Color'); c.image.alpha_mode='CHANNEL_PACKED'; s=nt.nodes.new('ShaderNodeSeparateColor'); L(o.outputs[0],s.inputs[0]); L(s.outputs[1],b.inputs['Roughness']); L(s.outputs[2],b.inputs['Metallic']); k=nt.nodes.new('ShaderNodeNormalMap'); sc_=nt.nodes.new('ShaderNodeSeparateColor'); cc_=nt.nodes.new('ShaderNodeCombineColor'); iv=nt.nodes.new('ShaderNodeMath'); iv.operation='SUBTRACT'; iv.inputs[0].default_value=1; L(n.outputs[0],sc_.inputs[0]); L(sc_.outputs[0],cc_.inputs[0]); L(sc_.outputs[1],iv.inputs[1]); L(iv.outputs[0],cc_.inputs[1]); L(sc_.outputs[2],cc_.inputs[2]); L(cc_.outputs[0],k.inputs['Color']); L(k.outputs[0],b.inputs['Normal']); L(c.outputs[0],b.inputs['Base Color']); L(c.outputs[0],b.inputs['Emission Color']); L(c.outputs[1],b.inputs['Emission Strength']); b.inputs['Specular IOR Level'].default_value=.35
    for o_ in bpy.data.objects:
        if o_.type=='MESH' and not o_.name.startswith('Guide'):
            for i,x in enumerate(o_.data.materials):
                if x is None or 'Hair' not in x.name and 'Screens' not in x.name: o_.data.materials[i]=m
for o in list(bpy.data.objects):
    if o.type in('LIGHT','CAMERA') or o.name.startswith('Guide'): bpy.data.objects.remove(o)
if os.environ.get('REST'): [setattr(o.data,'pose_position','REST') for o in bpy.data.objects if o.type=='ARMATURE']
sc.render.engine='BLENDER_EEVEE'; w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(.35,.37,.42,1); w.node_tree.nodes['Background'].inputs[1].default_value=.9
for r,e,cc in(((50,0,-35),3.2,(1,.96,.9)),((60,0,150),1.6,(.7,.8,1))): l=bpy.data.lights.new('s','SUN'); l.energy=e; l.color=cc; q=bpy.data.objects.new('s',l); sc.collection.objects.link(q); q.rotation_euler=[math.radians(x) for x in r]
cam=bpy.data.cameras.new('c'); co=bpy.data.objects.new('c',cam); sc.collection.objects.link(co); sc.camera=co; cam.type='ORTHO'; cam.clip_end=9999; sc.render.resolution_x=sc.render.resolution_y=1000; sc.view_settings.view_transform='Standard'
for v in a[4:]:
    n,az,el,c,s=v.split(':'); az,el=math.radians(float(az)),math.radians(float(el)); c=Vector([float(x) for x in c.split(',')]); d=Vector((math.sin(az)*math.cos(el),-math.cos(az)*math.cos(el),math.sin(el))); co.location=c+d*600; co.rotation_euler=(-d).to_track_quat('-Z','Y').to_euler(); cam.ortho_scale=float(s); sc.render.filepath=f'{out}_{n}.png'; bpy.ops.render.render(write_still=True)
