"""blender -b X.blend --python new/view.py -- enemy.json out.png [clip frame,frame,... [azimuth,azimuth]] : contact sheet.
Without a clip: the reference pose with colliders (red) and weak spots (yellow) over the grey model."""
import bpy,sys,os,math,tempfile,numpy as np
from mathutils import Vector
sys.dont_write_bytecode=True; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from enemy import *
a=args(); J=load(a[0]); out=os.path.abspath(a[1]); A=armature(J); show_all(); P={o for L in parts(J).values() for o in L}; S=bpy.context.scene; clip=a[2] if len(a)>2 else None; Z=440
for o in bpy.data.objects: o.hide_render=o not in P
def mat(n,c,alpha=1):
    m=bpy.data.materials.new(n); m.use_nodes=True; b=m.node_tree.nodes['Principled BSDF']; b.inputs['Base Color'].default_value=(*c,1); b.inputs['Alpha'].default_value=alpha; b.inputs['Emission Color'].default_value=(*c,1); b.inputs['Emission Strength'].default_value=.35 if alpha<1 else 0
    if alpha<1: m.surface_render_method='BLENDED'
    return m
def ball(p,r,m): bpy.ops.mesh.primitive_uv_sphere_add(segments=20,ring_count=10,radius=r,location=p); bpy.context.object.data.materials.append(m)
rest(A)
if clip: play(A,clips(J)[clip]); frames=[int(x) for x in a[3].split(',')]
else:
    frames=[0]; g=mat('grey',(.35,.35,.37)); red=mat('col',(1,.05,.05),.35); yel=mat('weak',(1,.9,0),.55); cap=J.get('half_height',88)
    for o in P: [o.data.materials.__setitem__(i,g) for i in range(len(o.data.materials))]
    for L in mirrored(J['colliders']).values():
        for p,q,r in L:
            p,q=Vector(p),Vector(q); ball(p,r,red)
            if (q-p).length>.1: ball(q,r,red); bpy.ops.mesh.primitive_cylinder_add(vertices=20,radius=r,depth=(q-p).length,location=(p+q)/2,rotation=(q-p).to_track_quat('Z','Y').to_euler()); bpy.context.object.data.materials.append(red)
    for w in J.get('weak_spots',[]): x,y,z=w['location']; ball((y,-x,z+cap),w['radius'],yel)   # Unreal X forward -> Blender -Y
az=[float(x) for x in (a[4] if len(a)>4 else('-35' if clip else '0,-90,-35,180')).split(',')]
W=bpy.data.worlds.new('W'); S.world=W; W.use_nodes=True; W.node_tree.nodes['Background'].inputs[0].default_value=(.1,.1,.12,1); S.render.engine='BLENDER_EEVEE'; S.view_settings.view_transform='Standard'
for d,e in(((.5,.8,-.8),3),((-1,.3,-.1),1.3),((.3,-1,-.2),1.5)): l=bpy.data.lights.new('L','SUN'); l.energy=e; o=bpy.data.objects.new('L',l); S.collection.objects.link(o); o.rotation_euler=Vector(d).to_track_quat('-Z','Y').to_euler()
co=np.array([o.matrix_world@Vector(c) for o in P for c in o.bound_box]); mid=Vector(((co.min(0)+co.max(0))/2).tolist()); size=float(np.ptp(co,0).max())*(1.5 if clip else 1.15)
c=bpy.data.objects.new('C',bpy.data.cameras.new('C')); S.collection.objects.link(c); S.camera=c; c.data.type='ORTHO'; c.data.clip_end=size*20; c.data.ortho_scale=size; S.render.resolution_x=S.render.resolution_y=Z; S.render.resolution_percentage=100; S.render.image_settings.file_format='PNG'; t=os.path.join(tempfile.mkdtemp(),'f.png'); rows=[]
for z in az:
    row=[]
    for f in frames:
        S.frame_set(f); r=math.radians(z); d=Vector((math.sin(r),-math.cos(r),.12)).normalized(); c.location=mid+d*size*5; c.rotation_euler=(-d).to_track_quat('-Z','Y').to_euler(); S.render.filepath=t; bpy.ops.render.render(write_still=True)
        i=bpy.data.images.load(t); q=np.empty(Z*Z*4,np.float32); i.pixels.foreach_get(q); bpy.data.images.remove(i); row.append(q.reshape(Z,Z,4))
    rows.insert(0,np.hstack(row))
G=np.vstack(rows) if clip else np.hstack([r for r in rows[::-1]]); i=bpy.data.images.new('o',G.shape[1],G.shape[0]); i.pixels.foreach_set(G.astype(np.float32).ravel()); i.filepath_raw=out; i.file_format='PNG'; i.save(); print('## SHEET',out)
