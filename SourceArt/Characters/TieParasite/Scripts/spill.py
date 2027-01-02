"""blender -b TieParasite.blend --python spill.py -- <SourceArt/Scrap> <DA_ScrapPileShape.t3d> <out folder> : the spare parts under the plating.
10 pieces of the common kit, each on a bone of its own; they are bigger than the body, so they grow while they drop out. A_TieParasite_SpillParts carries them with the body of A_TieParasite_Death until the
fire has opened their place, then they drop and slide to the places of the first 10 pieces of the common pile."""
import bpy,sys,os,re,math,random
from mathutils import Vector as V,Matrix as M,Quaternion as Q
KIT,T3D,OUT=sys.argv[sys.argv.index('--')+1:][:3]; S=bpy.context.scene; S.render.fps=30; random.seed(11); N=10; END=48; SMALL=.3
A=bpy.data.objects['Armature']; act=bpy.data.actions['A_TieParasite_Death']; A.animation_data_create(); [t.__setattr__('mute',True) for t in A.animation_data.nla_tracks]; A.animation_data.action=act; A.animation_data.action_slot=act.slots[0]
# ---- where the pieces end: the pile's frame is the enemy's, the mesh is turned by -90 in it; Unreal's Y is Blender's -Y
P=[]; num=r'(-?[\d.]+)'
for m in re.finditer(r'Pieces\((\d+)\)=\(Mesh="[^"]*SM_ScrapPiece_(\w+)\.[^"]*",Lies=\((?:Rotation=\(X='+num+',Y='+num+',Z='+num+',W='+num+r'\),)?Translation=\(X='+num+',Y='+num+',Z='+num,open(T3D,errors='ignore').read()):
    k,n=int(m[1]),m[2]; x,y,z,w,a,b,c=[float(v) for v in m.groups()[2:]]; q=Q((0,0,1),math.pi/2)@Q((w,x,y,z)); t=Q((0,0,1),math.pi/2)@V((a,b,c)); P.append((k,n,Q((q.w,-q.x,q.y,-q.z)),V((t.x,-t.y,t.z))))
P=sorted(P,key=lambda p:p[0])[:N]; assert len(P)==N,len(P)
kit={}
for n in {p[1] for p in P}:
    old=set(bpy.data.objects); bpy.ops.import_scene.fbx(filepath=f'{KIT}/SM_ScrapPiece_{n}.fbx'); new=[o for o in bpy.data.objects if o not in old]; o=[o for o in new if o.type=='MESH'][0]
    me=o.data.copy(); me.transform(o.matrix_world); kit[n]=me; [bpy.data.objects.remove(q) for q in new]; c=[v.co for v in me.vertices]; print('## kit',n,[round(max(v[i] for v in c)-min(v[i] for v in c),1) for i in range(3)],len(me.vertices))
if '--check' in sys.argv: sys.exit()
# ---- places in the body: bone, middle, half room for the middles; long pieces to the trunk, small ones to the legs
ROOM=[('module',(0,0,16.5),(2.5,3,.6)),('leg_fl_3',(13.5,-10,13),(.5,.5,.5)),('leg_fr_3',(-13.5,-10,13),(.5,.5,.5)),('leg_bl_3',(13.5,10,13),(.5,.5,.5)),('leg_br_3',(-13.5,10,13),(.5,.5,.5))]
size={n:max(v.co.length for v in me.vertices) for n,me in kit.items()}; order=sorted(range(N),key=lambda i:P[i][3].z) # what lies lowest drops first, from the legs
small=ROOM[1:]; put={}
for j,i in enumerate(order): put[i]=small[j] if j<len(small) else ROOM[0]
rest={}
for i in range(N):
    b,c,h=put[i]; p=V(c)+V([random.uniform(-x,x) for x in h]); n=P[i][1]; co=[v.co for v in kit[n].vertices]; e=[max(v[k] for v in co)-min(v[k] for v in co) for k in range(3)]; long=max(range(3),key=lambda k:e[k])
    ax=V((0,1,0)) if b=='module' else (A.data.bones[b].tail_local-A.data.bones[b].head_local).normalized()
    u=V([float(k==long) for k in range(3)]); rest[i]=(b,p,Q(ax,random.uniform(0,6.28))@u.rotation_difference(ax))
# ---- bones and mesh
bpy.ops.object.select_all(action='DESELECT'); bpy.context.view_layer.objects.active=A; A.select_set(True); bpy.ops.object.mode_set(mode='EDIT')
for i,(b,p,q) in rest.items(): e=A.data.edit_bones.new('piece_%02d'%i); e.head=p; e.tail=p+V((0,0,4)); e.parent=A.data.edit_bones[b]
bpy.ops.object.mode_set(mode='OBJECT'); L=[]; mat=bpy.data.materials.new('ScrapKit')
for i,(b,p,q) in rest.items():
    me=kit[P[i][1]].copy(); me.transform(M.Translation(p)@q.to_matrix().to_4x4()); me.materials.clear(); me.materials.append(mat); o=bpy.data.objects.new('p%d'%i,me); S.collection.objects.link(o); o.vertex_groups.new(name='piece_%02d'%i).add(range(len(me.vertices)),1,'REPLACE'); L.append(o)
bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in L]; bpy.context.view_layer.objects.active=L[0]; bpy.ops.object.join(); o=bpy.context.object; o.name=o.data.name='SKM_TieParasite_SpareParts'; o.parent=A; o.modifiers.new('Armature','ARMATURE').object=A
for x in [x for x in bpy.data.objects if x.type=='MESH' and x is not o]: bpy.data.objects.remove(x)
# ---- motion
pose={}
for f in range(END+1):
    S.frame_set(f); bpy.context.view_layer.update(); pose[f]={b.name:b.matrix.copy() for b in A.pose.bones}
RB={b.name:b.matrix_local.copy() for b in A.data.bones}
def withbody(i,f): b,p,q=rest[i]; d=pose[f][b]@RB[b].inverted(); return d@M.Translation(p)@q.to_matrix().to_4x4()
new=act.copy(); new.name='A_TieParasite_SpillParts'; A.animation_data.action=new; A.animation_data.action_slot=new.slots[0]
go=order; G=980/900. # cm a frame squared
track={}; Matrix_=lambda k:M.Diagonal((k,k,k,1))
for r,i in enumerate(go):
    f0=6+round(24*(r/(N-1))**1.1); m0=withbody(i,f0); m1=withbody(i,f0-2); p0=m0.translation; v=(m0.translation-m1.translation)/2; q0=m0.to_quaternion(); _,_,q1,p1=P[i]
    if q0.dot(q1)<0: q1=-q1
    T=max(4,math.sqrt(max(0,2*(p0.z-p1.z)/G))); hop=1.5; B=2*math.sqrt(2*hop/G); E=min(END-4-f0,T+B+4); sp=V((random.uniform(-1,1),random.uniform(-1,1),random.uniform(-1,1))).normalized()
    for f in range(END+1):
        t=f-f0
        size_=Matrix_(SMALL+(1-SMALL)*max(0,min(1,(t+2)/6)))
        if t<=0: track[i,f]=withbody(i,f)@size_; continue
        z=p0.z-(p0.z-p1.z)*min(1,t/T)**2
        if T<t<T+B and T+B<=END-4-f0+4: s=(t-T)/B; z=p1.z+4*hop*s*(1-s)
        k=min(1,t/E); k=1-(1-k)**2; x=p0.lerp(p1,k); wob=math.sin(math.pi*k)*1.4; track[i,f]=M.Translation((x.x,x.y,max(z,min(p1.z,p0.z)) if t<T+B else p1.z))@(Q(sp,wob)@q0.slerp(q1,k)).to_matrix().to_4x4()@size_
for (i,f),m in sorted(track.items(),key=lambda x:x[0][1]):
    pb=A.pose.bones['piece_%02d'%i]; b,p,q=rest[i]; par=pose[f][b]; w=m@(M.Translation(p)@q.to_matrix().to_4x4()).inverted()@RB[pb.name]
    pb.rotation_mode='QUATERNION'; pb.matrix_basis=(RB[b].inverted()@RB[pb.name]).inverted()@par.inverted()@w; pb.keyframe_insert('location',frame=f); pb.keyframe_insert('rotation_quaternion',frame=f); pb.keyframe_insert('scale',frame=f)
for x in list(bpy.data.actions):
    if x is not new: bpy.data.actions.remove(x)
S.frame_start,S.frame_end=0,END; S.frame_set(END); bpy.context.view_layer.update(); print('TRIS at 18',[round(track[i,18].translation.z,1) for i in range(N)],'final',[round(p[3].z,1) for p in P],'module',round(pose[18]['module'].translation.z,1)); print('TRIS ends',max((A.pose.bones['piece_%02d'%i].head-P[i][3]).length for i in range(N)),'lie at 18:',sum(track[i,18].translation.z<3 for i in range(N)),'top at 40',round(max(track[i,40].translation.z for i in range(N))))
bpy.ops.wm.save_as_mainfile(filepath=OUT+'/TieParasite_SpareParts.blend',compress=True)
def export(name,objs,anim): # as new/export.py
    bpy.ops.object.select_all(action='DESELECT'); [x.select_set(True) for x in [A,*objs]]; bpy.context.view_layer.objects.active=A
    bpy.ops.export_scene.fbx(filepath=f'{OUT}/{name}.fbx',use_selection=True,object_types={'ARMATURE','MESH'},add_leaf_bones=False,mesh_smooth_type='FACE',use_tspace=not anim,use_mesh_modifiers=False,bake_anim=anim,bake_anim_use_all_bones=True,bake_anim_use_nla_strips=False,bake_anim_use_all_actions=False,bake_anim_force_startend_keying=True,bake_anim_simplify_factor=0.0,armature_nodetype='NULL',path_mode='STRIP')
S.frame_set(0); act0=A.animation_data.action; A.animation_data.action=None; [setattr(b,'matrix_basis',M()) for b in A.pose.bones]; export(o.name,[o],False); A.animation_data.action=act0; A.animation_data.action_slot=act0.slots[0]; export('A_TieParasite_SpillParts',[],True); print('SAVED',len(o.data.vertices))
