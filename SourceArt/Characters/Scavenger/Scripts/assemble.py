# clay.blend -> Scavenger.blend: armature, joined parts, swatch textures for the finish
import bpy,sys,os,math,numpy as np
from mathutils import Vector as V
sys.path.insert(0,os.path.dirname(__file__)); from pose import reset,mouth
out=sys.argv[sys.argv.index('--')+1]; os.makedirs(out,exist_ok=True); reset(); mouth('closed'); bpy.context.view_layer.update(); sc=bpy.context.scene
piv={o.name[2:]:o.matrix_world.translation.copy() for o in bpy.data.objects if o.name.startswith('P_')}
W_F=(0,-3.7,-5.5); W_B=W_F
# swatches: colour, glow mask, roughness, metal
hexc=lambda h:tuple(int(h[i:i+2],16)/255 for i in(0,2,4))
SW={'Plate':('D5B6A8',0,.55,0),'Dark':('252226',0,.6,0),'Mid':('3E393E',0,.5,.4),'Glow':('7A0A0A',1,.5,0),'GlowSoft':('7A0A0A',.55,.5,0),'GlowClaw':('5E0808',.13,.5,0),'Steel':('9A8C92',0,.3,1),'Screw':('443E43',0,.38,0),'ScrewEdge':('C4BCBD',0,.4,0),'Emblem':('B0142A',0,.55,0),
 'FillChrome':('B4C0CE',0,.3,0),'FillBone':('E2D3B4',0,.75,0),'FillSulfur':('B58A1E',0,.9,0),'Lamp':('FFC83D',1,.4,0)}
K=list(SW); N=512; C=128
bc=np.zeros((N,N,4),np.float32); orm=np.zeros((N,N,4),np.float32); nm=np.zeros((N,N,4),np.float32); nm[:]=(.5,.5,1,1); orm[...,3]=1
for i,k in enumerate(K):
    h,g,ro,me=SW[k]; y,x=divmod(i,4); sl=(slice(y*C,y*C+C),slice(x*C,x*C+C)); bc[sl]=(*hexc(h),g); orm[sl]=(1,ro,me,1)
im={}
for n,a,cs in(('BaseColor',bc,'sRGB'),('ORM',orm,'Non-Color'),('N',nm,'Non-Color')):
    m=bpy.data.images.new('T_Scavenger_'+n,N,N,alpha=True); m.colorspace_settings.name=cs; m.alpha_mode='CHANNEL_PACKED'; m.pixels.foreach_set(a.ravel()); m.filepath_raw=f'{out}/T_Scavenger_{n}.png'; m.file_format='PNG'; m.save(); im[n]=m
mt=bpy.data.materials.new('M_Scavenger'); mt.use_nodes=True; nt=mt.node_tree; bs=nt.nodes['Principled BSDF']
for n in im: t=nt.nodes.new('ShaderNodeTexImage'); t.image=im[n]; (n=='BaseColor') and nt.links.new(t.outputs[0],bs.inputs['Base Color'])
BN={'body':'spine_01','paw_f_l':'hand_l','paw_f_r':'hand_r','paw_b_l':'foot_l','paw_b_r':'foot_r','plate_l':'clavicle_l','plate_r':'clavicle_r','head':'head'}
dg=bpy.context.evaluated_depsgraph_get(); parts={}
for o in [o for o in bpy.data.objects if o.type=='MESH']:
    k=o.data.materials[0].name; n=o.name.rsplit('_',1)[0]; b=o['bone']; bone=BN.get(b,b)
    if n in('Toe','Knuckle','Claw','ClawTip'): bone={'paw_f':'ball_f','paw_b':'ball_b'}[b[:5]]+b[5:]
    sw={'Glow':'Glow'}.get(k,k)
    if n in('ScrewLine','ThroatBack'): sw='GlowSoft'
    if n=='ClawTip': sw='GlowClaw'
    if n=='Lamp': part='Scavenger_Lamp'; bone='lamp'; sw='Lamp'
    elif k=='Glass': part='Scavenger_Glass'; bone='tank'
    elif n=='Fill': part={'FillChrome':'Scavenger_FillChrome','FillBone':'Scavenger_FillBone','FillSulfur':'Scavenger_FillSulfur'}[k]; bone='tank'
    else: part='Scavenger_Body'
    e=o.evaluated_get(dg); me=bpy.data.meshes.new_from_object(e,preserve_all_data_layers=True,depsgraph=dg); me.transform(e.matrix_world); q=bpy.data.objects.new('x',me); sc.collection.objects.link(q); me.materials.clear()
    if k!='Glass':
        me.materials.append(mt); u=me.uv_layers.new(name='UV0'); i=K.index(sw); y,x=divmod(i,4); c=np.array(((x+.5)*C/N,(y+.5)*C/N))
        for p in me.polygons: # small, but not degenerate: the normal bake needs tangents
            a=max(range(3),key=lambda j:abs(p.normal[j])); ax=[j for j in range(3) if j!=a]
            for l in p.loop_indices: v=me.vertices[me.loops[l].vertex_index].co; u.data[l].uv=c+np.array((v[ax[0]],v[ax[1]]))*.0008
    g=q.vertex_groups.new(name=bone); g.add(range(len(me.vertices)),1,'REPLACE'); parts.setdefault(part,[]).append(q)
for o in [o for o in bpy.data.objects if o.name!='x' and not o.name.startswith('x.')]: bpy.data.objects.remove(o)
for n,L in parts.items():
    bpy.ops.object.select_all(action='DESELECT'); [q.select_set(True) for q in L]; bpy.context.view_layer.objects.active=L[0]; bpy.ops.object.join(); o=bpy.context.object; o.name=n; o.data.name=n
# glass keeps its material
gl=bpy.data.materials.get('Glass'); bpy.data.objects['Scavenger_Glass'].data.materials.append(gl); [bpy.data.materials.remove(m) for m in list(bpy.data.materials) if m not in(gl,mt)]
# ---- armature
ad=bpy.data.armatures.new('Armature'); A=bpy.data.objects.new('Armature',ad); sc.collection.objects.link(A); bpy.context.view_layer.objects.active=A; bpy.ops.object.mode_set(mode='EDIT')
def B(n,h,t,p=None,roll=None):
    b=ad.edit_bones.new(n); b.head=V(h); b.tail=V(t); b.parent=ad.edit_bones[p] if p else None
    if roll: b.align_roll(V(roll))
    return b
X=(1,0,0)
B('root',(0,0,0),(0,0,12),None,(0,-1,0)); B('pelvis',(0,33,52),(0,20,52),'root',(0,0,1)); B('spine_01',(0,20,52),(0,-8,54),'pelvis',(0,0,1)); B('tank',(0,13.5,66),(0,13.5,80),'spine_01',(0,-1,0)); B('lamp',(0,-10.6,84.6),(0,-12.6,86.4),'spine_01',(0,0,1)); B('dock',(0,46.5,58.2),(0,54,58),'spine_01',(0,0,1))
B('head',piv['head'],(0,-45,58),'spine_01',(0,0,1))
for t in('up','low'): p=piv['grinder_'+t]; B('grinder_'+t,(-7,p.y,p.z),(7,p.y,p.z),'head',(0,0,1))
for s,t in((1,'l'),(-1,'r')):
    B('cheek_'+t,piv['cheek_'+t],(piv['cheek_'+t].x,-55,48),'head',(0,0,1)); p=piv['roller_'+t]; B('auger_'+t,(p.x,p.y,39),(p.x,p.y,45),'head',(0,-1,0)); B('roller_'+t,(p.x,p.y,39),(p.x,p.y,58),'auger_'+t,(0,-1,0))
    p=piv['plate_'+t]; B('clavicle_'+t,p,(p.x,0,45),'spine_01',(0,-1,0))
    a,b,c=[piv[k+t] for k in('upperarm_','lowerarm_','paw_f_')]; a=V((a.x,a.y,a.z)); B('upperarm_'+t,a,(a.x,b.y,b.z),'spine_01',(0,-1,0)); B('lowerarm_'+t,b,c,'upperarm_'+t,(0,-1,0)); e=c+V((0,-4.5,-5.2)); B('hand_'+t,c,e,'lowerarm_'+t,(0,-1,0)); B('ball_f_'+t,e,e+V((0,-6,-1)),'hand_'+t,(0,0,1)); h=piv['heel_f_'+t]; B('heel_f_'+t,h,h+V((0,3,-4)),'hand_'+t,(0,1,0))
    a,b,c=[piv[k+t] for k in('thigh_','calf_','paw_b_')]; B('thigh_'+t,a,(a.x,b.y,b.z),'pelvis',(0,-1,0)); B('calf_'+t,b,c,'thigh_'+t,(0,-1,0)); e=c+V((0,-4.5,-5.2)); B('foot_'+t,c,e,'calf_'+t,(0,-1,0)); B('ball_b_'+t,e,e+V((0,-6,-1)),'foot_'+t,(0,0,1)); h=piv['heel_b_'+t]; B('heel_b_'+t,h,h+V((0,3,-4)),'foot_'+t,(0,1,0))
bpy.ops.object.mode_set(mode='OBJECT')
bn={b.name for b in ad.bones}
for o in [o for o in bpy.data.objects if o.type=='MESH']:
    assert {g.name for g in o.vertex_groups}<=bn,(o.name,{g.name for g in o.vertex_groups}-bn)
    m=o.modifiers.new('Armature','ARMATURE'); m.object=A; o.parent=A
    print('##',o.name,sum(len(p.vertices)-2 for p in o.data.polygons),[round(v,1) for v in o.dimensions])
me=bpy.data.meshes.new('Guide_Capsule'); import bmesh; bm=bmesh.new(); bmesh.ops.create_cone(bm,segments=32,radius1=40,radius2=40,depth=90,cap_ends=True); bm.to_mesh(me); bm.free(); g=bpy.data.objects.new('Guide_Capsule',me); g.location.z=45; g.display_type='WIRE'; g.hide_render=True; sc.collection.objects.link(g)
sc.render.fps=30; bpy.ops.wm.save_as_mainfile(filepath=f'{out}/Scavenger.blend'); print('## bones',len(ad.bones))
