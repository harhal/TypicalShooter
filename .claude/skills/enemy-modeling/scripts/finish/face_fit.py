"""Puts the MPFB face on the enemy: old head out, new head in, unwrap repacked without turning anything, old textures carried over. -> src.blend, S_*.png, face twin"""
import bpy,bmesh,sys,os,pickle,importlib,math,json,numpy as np
from mathutils import Vector
from mathutils.kdtree import KDTree
from mathutils.bvhtree import BVHTree
W=os.path.dirname(os.path.abspath(__file__)); sys.path[:0]=[W,W+'/conf']; import pieces; N=sys.argv[sys.argv.index('--')+1]; C=importlib.import_module(N+'_face'); D=f'{W}/out/{N}'; pieces.fix_images(); SZ=4096
A=next(o for o in bpy.data.objects if o.type=='ARMATURE'); A.data.pose_position='REST'; objs=[o for o in bpy.data.objects if o.type=='MESH' and not o.name.startswith('Guide') and o.data.uv_layers]
imgs={k:pieces.find(k) for k in('BaseColor','ORM','_N')}; shared=[o for o in objs if not any('Screens' in m.name for m in o.data.materials if m)]; pieces.orient(shared); P=pieces.read(objs,pieces.pixels(imgs['BaseColor'])); host=bpy.data.objects[C.OBJ]
d=np.load(D+'/face.npz'); v0,f0,top=d['v'],d['f'],float(d['top']); ear=set(d['ears'].tolist())
def place(v):
    p=(v-np.array([0,0,top]))*C.S; p[:,0]*=C.SX; p[:,1]+=C.DY; h=p[:,2].copy(); p[:,2]+=C.TOP; K=C.NECK; zc=C.TOP-K['cut']*C.S; z=p[:,2]; low=z<K['z0']; zn=np.where(low,K['z0']-(K['z0']-z)*(K['z0']-K['z1'])/(K['z0']-zc),z); pr=np.array(K['prof']); r=np.interp(zn,pr[:,0],pr[:,1]); cy=np.interp(zn,pr[:,0],pr[:,2]); t=np.clip((K['z0']+3.2-zn)/4.,0,1); t=t*t*(3-2*t); dx=p[:,0]; dy=p[:,1]-cy; R=np.hypot(dx,dy)+1e-9
    front=np.clip((-dy/R-.2)/.5,0,1)*(z>K['z0']-1.2); t=t*(1-front) # the chin is not a neck
    k=1+(r/R-1)*t; p[:,0]=dx*k; p[:,1]=cy+dy*k; p[:,2]=zn; return p
pv=place(v0); zc=C.NECK['z1']-.01; F=[tuple(q) for q in f0 if pv[q][:,2].min()>=zc]
# human ears off, the hole closed
ex=[i for i in range(len(v0))]
if not ear: # no group: what stands out of the side of the head
    me=v0; mid=(v0[d['el']].mean(0)); pass
use=sorted({i for q in F for i in q}); mp={a:b for b,a in enumerate(use)}; bm=bmesh.new(); VS=[bm.verts.new(pv[i]) for i in use]; [bm.faces.new([VS[mp[i]] for i in q]) for q in F]; bm.verts.ensure_lookup_table()
el=pv[d['el']].mean(0); er=pv[d['er']].mean(0); rad=np.ptp(pv[d['el']][:,2])/2
cy=el[1]+9.2*C.S/100; cz=el[2]-1.6*C.S/100
ek=[x for x in bm.verts if (((x.co.y-cy)/3.1)**2+((x.co.z-cz)/4.3)**2<1 and abs(x.co.x)>5.0)]
print('EAR verts',len(ek)); bmesh.ops.delete(bm,geom=ek,context='VERTS')
for sd in(1,-1):
    b=[e for e in bm.edges if e.is_boundary and min(x.co.z for x in e.verts)>C.NECK['z0']-1 and e.verts[0].co.x*sd>3 and e.verts[0].co.y>el[1]+3]
    if not b: continue
    st=b[0].verts[0]; loop=[st]; pe=None; cur=st # walk round the hole
    while True:
        ne=[e for e in cur.link_edges if e.is_boundary and e is not pe]
        if not ne: break
        pe=ne[0]; cur=pe.other_vert(cur)
        if cur is st: break
        loop.append(cur)
    ring=loop; c0=sum((x.co for x in ring),Vector())/len(ring); print('EAR ring',sd,len(ring))
    for k_ in(.72,.45,.2): # rings inwards, then a cap
        nr=[bm.verts.new(c0+(x.co-c0)*k_/(1 if ring is loop else pk)) for x in ring]; [bm.faces.new((ring[i],ring[(i+1)%len(ring)],nr[(i+1)%len(ring)],nr[i])) for i in range(len(ring))]; ring=nr; pk=k_
    m_=bm.verts.new(c0); [bm.faces.new((ring[i],ring[(i+1)%len(ring)],m_)) for i in range(len(ring))]
patch={x for f in bm.faces for x in f.verts if ((x.co.y-cy)/4.2)**2+((x.co.z-cz)/5.4)**2<1 and abs(x.co.x)>4}; [bmesh.ops.smooth_vert(bm,verts=list(patch),factor=.5,use_axis_x=True,use_axis_y=True,use_axis_z=True) for _ in range(60)]
bmesh.ops.recalc_face_normals(bm,faces=bm.faces); hm=bpy.data.meshes.new('Head'); bm.to_mesh(hm); bm.free(); ho=bpy.data.objects.new('NewHead',hm); bpy.context.scene.collection.objects.link(ho)
def level(o,lv,ratio=None):
    s=o.modifiers.new('s','SUBSURF'); s.levels=s.render_levels=lv
    if ratio: t=o.modifiers.new('d','DECIMATE'); t.ratio=ratio
    e=o.evaluated_get(bpy.context.evaluated_depsgraph_get()); m=bpy.data.meshes.new_from_object(e); o.modifiers.clear(); return m
hi=level(ho,3); m1=level(ho,1); n1=sum(len(p.vertices)-2 for p in m1.polygons); lo=level(ho,1,min(1,C.TRIS/n1)); print('HEAD low',sum(len(p.vertices)-2 for p in lo.polygons),'dense',len(hi.vertices))
# --- paint on the dense head
hv=np.empty(len(hi.vertices)*3); hi.vertices.foreach_get('co',hv); hv=hv.reshape(-1,3); hn=np.empty(len(hv)*3); hi.vertex_normals.foreach_get('vector',hn); hn=hn.reshape(-1,3); L=pv[d['lips']]; T=BVHTree.FromPolygons(hv.tolist(),[tuple(p.vertices) for p in hi.polygons])
class Face:
    def __init__(s): s.c=np.ones((len(hv),3)); s.front=(hn[:,1]<.25)&(hv[:,1]<el[1]+7)
    def base(s,c): s.c[:]=np.array(c)/255
    def mix(s,m,c): m=np.clip(m,0,1)[:,None]; s.c=s.c*(1-m)+np.array(c)/255*m
    def line(s,pts,w,n=60):
        pts=np.asarray(pts,float); t=np.linspace(0,len(pts)-1,n); from_=np.stack([np.interp(t,range(len(pts)),pts[:,k]) for k in(0,1)],1)
        for _ in range(3*n//len(pts)//2): from_[1:-1]=(from_[:-2]+from_[2:]+2*from_[1:-1])/4 # rounds the corners
        w=np.interp(np.linspace(0,1,n),np.linspace(0,1,len(np.atleast_1d(w))),np.atleast_1d(w)); q=hv[:,[0,2]]; lo_,hi_=from_.min(0)-1.5,from_.max(0)+1.5; k=np.nonzero(s.front&((q>lo_)&(q<hi_)).all(1))[0]; best=np.full(len(hv),9.); 
        for a in range(n-1):
            ab=from_[a+1]-from_[a]; u=np.clip(((q[k]-from_[a])@ab)/max(ab@ab,1e-9),0,1); r=np.linalg.norm(q[k]-from_[a]-u[:,None]*ab,axis=1)-(w[a]+(w[a+1]-w[a])*u); best[k]=np.minimum(best[k],r)
        return best
    def org(s,rel): return np.array([0,MZ]) if rel=='mouth' else np.array([0,el[2]])
    def stroke(s,pts,w,c,rel='mouth',lift=0): p=np.array(pts)+s.org(rel)+np.array([0,lift]); s.mix(.5-s.line(p,[w*.3,w,w,w*.3])/.06,c)
    def brow(s,sd,pts,w,c): p=np.array([(sd*x,el[2]+z) for x,z in pts]); s.mix(.5-s.line(p,w)/.07,c)
    def shade(s,pts,w,k):
        for sd in(1,-1): b=s.line(np.array([(sd*x,MZ+4.6+z) for x,z in pts]),[w*.4,w,w*.5]); s.c*=(1-(1-k)*np.clip(.5-b/.12,0,1))[:,None]
    def lips(s,c):
        kd=KDTree(len(pv)); B=set(np.unique(f0).tolist()); ls=set(d['lips'].tolist()); [kd.insert(pv[i],i) for i in B]; kd.balance(); k=np.nonzero((abs(hv[:,0])<6)&(abs(hv[:,2]-MZ)<4)&(hv[:,1]<el[1]+3))[0]; m=np.zeros(len(hv))
        for i in k:
            a=b=0
            for _,j,q in kd.find_n(hv[i],8): w=1/(q*q+.05); a+=w; b+=w*(j in ls)
            m[i]=b/a
        s.mix((m-.56)/.10,c)
    def mouth(s,c,w,ext,w1):
        q=SEAM; r=q[-1]; l=q[0]; p=[(l[0]-x,l[1]+z) for x,z in ext[::-1]]+[tuple(x) for x in q]+[(r[0]+x,r[1]+z) for x,z in ext]; n=len(p); ww=[w1]+[w*.8]*(len(ext)-1)+[w]*len(q)+[w*.8]*(len(ext)-1)+[w1]; s.mix(.5-s.line(p,ww,120)/.05,c)
    def rim(s,sd,up=True):
        """Edge of the lids: where the skin meets the eyeball, by angle round the eye."""
        c=el if sd>0 else er; q=hv-c; r=np.linalg.norm(q,axis=1); k=(r<rad*1.10)&(q[:,1]<0); x=hv[k]; out=[]
        for a in np.linspace(c[0]-rad*1.05,c[0]+rad*1.05,15):
            y=x[abs(x[:,0]-a)<.10]
            if len(y)<2: continue
            z=np.sort(y[:,2]); g=np.diff(z); j=int(np.argmax(g)); 
            if g[j]>.12: out.append((a,z[j+1] if up else z[j]))
        return np.array(out)
    def liner(s,sd,c,w,wing):
        p=s.rim(sd)
        if len(p)<4: print('Warn rim',sd,len(p)); return
        p=p[np.argsort(p[:,0]*sd)][2:]; p[1:-1,1]=(p[:-2,1]+p[2:,1]+p[1:-1,1])/3; o=p[-1]; p=np.vstack([p,[o[0]+sd*wing[0],o[1]+wing[1]]]); s.mix(.5-s.line(p,[w*.4,w*.8,w,w*1.25,w*.15])/.05,c); print('RIM',sd,p.round(1).tolist())
    def lid(s,sd,c,h):
        p=s.rim(sd)
        if len(p)>3: p=p[np.argsort(p[:,0])]+np.array([0,h*.8]); s.mix((.5-s.line(p,[h*.3,h,h*.4])/.10)*.75,c)
    def iris(s,c,r): s.ir=(c,r)
k=(L[:,1]<L[:,1].min()+3.5); 
xs=np.linspace(L[:,0].min()*.97,L[:,0].max()*.97,13); SEAM=[]
for a in xs: # the seam: the deepest visible point between the lips
    b_=None
    for z in np.arange(L[:,2].min(),L[:,2].max(),.04):
        h=T.ray_cast(Vector((a,-60,z)),Vector((0,1,0)))
        if h[0] is not None and (b_ is None or h[0].y>b_[0]): b_=(h[0].y,z)
    SEAM.append((a,b_[1]))
SEAM=np.array(SEAM); 
for _ in range(3): SEAM[1:-1,1]=(SEAM[:-2,1]+SEAM[2:,1]+2*SEAM[1:-1,1])/4
MZ=float(SEAM[6,1]); CX=L[np.argmax(L[:,0])]; SEAM=np.array([(a,MZ+(CX[2]-MZ)*abs(a/CX[0])**1.8) for a in np.linspace(-CX[0],CX[0],13)]); print('SEAM',SEAM.round(2).tolist()); X=Face(); C.paint(X)
# --- eyes: plain balls behind the lids
def ball(c,r,n=22):
    m=bpy.data.meshes.new('Eye'); b=bmesh.new(); bmesh.ops.create_uvsphere(b,u_segments=n,v_segments=n//2+3,radius=r); b.to_mesh(m); b.free(); w=np.empty(len(m.vertices)*3); m.vertices.foreach_get('co',w); w=w.reshape(-1,3); w=np.stack([w[:,0],-w[:,2],w[:,1]],1)+c; m.vertices.foreach_set('co',w.ravel()); m.update(); return m
def eyecol(m,c):
    w=np.empty(len(m.vertices)*3); m.vertices.foreach_get('co',w); w=w.reshape(-1,3); col=np.tile(np.array(getattr(X,'eyes_white',(230,225,220)))/255,(len(w),1)); q=(w-c)/rad; r=np.hypot(q[:,0],q[:,2]+.10); fr=q[:,1]<0; cc,rr=getattr(X,'ir',((40,20,40),.55)); col[fr&(r<rr)]=np.array(cc)/255; col[fr&(r<rr*.42)]=(.03,.01,.03); return col
parts=[(lo,hi,X.c,'face')]
for c in(el,er): c=c+np.array([0,.12,0]); H=ball(c,rad*.985,120); parts.append((ball(c,rad*.985),H,eyecol(H,c),'eye'))
def tri(m): m.calc_loop_triangles(); a=np.empty(len(m.loop_triangles)*3,int); m.loop_triangles.foreach_get('vertices',a); w=np.empty(len(m.vertices)*3); m.vertices.foreach_get('co',w); return w.reshape(-1,3),a.reshape(-1,3)
# --- out with the old pieces
old=[q for q in P if q.o is host and C.drop(q)]; skinold=max(old,key=lambda q:q.tris); print('DROP',[(q.id+1,q.tris) for q in old]); kd=KDTree(len(skinold.verts)+sum(len(q.verts) for q in old if q.bone=='neck')); SW=[]
for q in [skinold]+[q for q in old if q.bone=='neck']:
    for p,w in zip(q.co,q.W): kd.insert(p,len(SW)); SW.append(w)
kd.balance(); gn=skinold.gn; hb=gn.index('head'); eb=[i for i,g in enumerate(gn) if g.startswith('ear')]
for q in P: # the glasses slide down the nose
    mv=getattr(C,'move',lambda q:None)(q) if q.o is host else None
    if mv is not None:
        for i in q.verts: host.data.vertices[int(i)].co+=Vector(mv(q.co[np.searchsorted(q.verts,i)]))
gone=set()
for q in old: k=C.keep(q.co) if q is skinold else np.zeros(len(q.co),bool); gone|=set(q.verts[~k].tolist())
cn=np.empty(len(host.data.loops)*3); host.data.corner_normals.foreach_get('vector',cn); at=host.data.attributes.new('KeepN','FLOAT_VECTOR','CORNER'); at.data.foreach_set('vector',cn); tg=host.data.attributes.new('Face','INT','POINT')
bm=bmesh.new(); bm.from_mesh(host.data); bm.verts.ensure_lookup_table(); bmesh.ops.delete(bm,geom=[bm.verts[i] for i in gone],context='VERTS'); bm.to_mesh(host.data); bm.free()
uvn=host.data.uv_layers[0].name; tw=[]; new=[]; bpy.ops.object.select_all(action='DESELECT')
for i,(l,h,c,kind) in enumerate(parts):
    t=bmesh.new(); t.from_mesh(l); bmesh.ops.triangulate(t,faces=t.faces); t.to_mesh(l); t.free(); o=bpy.data.objects.new('P',l); host.users_collection[0].objects.link(o); [setattr(p,'use_smooth',True) for p in l.polygons]; a=l.attributes.new('Face','INT','POINT'); a.data.foreach_set('value',[i+1]*len(l.vertices)); w=np.empty(len(l.vertices)*3); l.vertices.foreach_get('co',w); w=w.reshape(-1,3); G=[o.vertex_groups.new(name=g) for g in gn]
    for j,p in enumerate(w):
        s=SW[kd.find(p)[1]].copy() if kind=='face' else np.eye(len(gn))[hb]; s[hb]+=s[eb].sum(); s[eb]=0
        for g in np.nonzero(s>.004)[0]: G[g].add([j],float(s[g]/s.sum()),'REPLACE')
    cn=np.empty(len(l.loops)*3); l.corner_normals.foreach_get('vector',cn); l.attributes.new('KeepN','FLOAT_VECTOR','CORNER').data.foreach_set('vector',cn); l.uv_layers.new(name=uvn); l.materials.append(host.data.materials[0]); o.matrix_world=host.matrix_world.copy()
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o; bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT')
    if kind=='face': # one seam down the back and across the crown
        b=bmesh.from_edit_mesh(l)
        for e in b.edges:
            m=(e.verts[0].co+e.verts[1].co)/2; f=e.link_faces
            if len(f)==2: s0,s1=[x.calc_center_median() for x in f]; e.seam=bool((s0.x>0)!=(s1.x>0) and m.y>el[1]+7)
        bmesh.update_edit_mesh(l); bpy.ops.uv.unwrap(method='ANGLE_BASED',margin=.003); bpy.ops.uv.minimize_stretch(iterations=60)
    else: bpy.ops.uv.smart_project(island_margin=.01)
    bpy.ops.object.mode_set(mode='OBJECT'); V_,F_=tri(h); tw.append((V_,F_,c)); new.append(o)
bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in new]; host.select_set(True); bpy.context.view_layer.objects.active=host; bpy.ops.object.join()
import uvcharts; SRCI=uvcharts.run(N,shared,imgs,D,face=host)
k=np.empty(len(host.data.loops)*3); host.data.attributes['KeepN'].data.foreach_get('vector',k); host.data.normals_split_custom_set(k.reshape(-1,3).tolist()); host.data.attributes.remove(host.data.attributes['KeepN'])
bpy.data.objects.remove(ho); fa=np.empty(len(host.data.vertices),int); host.data.attributes['Face'].data.foreach_get('value',fa)
pickle.dump([dict(obj=host.name,verts=np.nonzero(fa==i+1)[0],v=V_,cf=F_,col=c) for i,(V_,F_,c) in enumerate(tw)],open(D+'/face.pkl','wb')); A.data.pose_position='POSE'; bpy.context.preferences.filepaths.save_version=0; bpy.ops.wm.save_as_mainfile(filepath=D+'/src.blend',compress=True); print('FITTED',N,'tris',sum(len(p.vertices)-2 for o in objs for p in o.data.polygons))
