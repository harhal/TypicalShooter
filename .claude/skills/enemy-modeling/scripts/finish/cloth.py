"""Folds of a finished garment: it starts with some spare length along the limbs, its anchored edges return and gather it."""
import bpy,bmesh,math,time,numpy as np
from mathutils.kdtree import KDTree
K=.01
sm=lambda x,a,b:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
def mesh(name,v,f):
    me=bpy.data.meshes.new(name); me.from_pydata((np.asarray(v)*K).tolist(),[],[tuple(map(int,q)) for q in f]); o=bpy.data.objects.new(name,me); bpy.context.scene.collection.objects.link(o); return o
def nrm(v,f):
    me=bpy.data.meshes.new('n'); me.from_pydata(np.asarray(v).tolist(),[],[tuple(map(int,q)) for q in f]); n=np.empty(len(v)*3); me.vertex_normals.foreach_get('vector',n); bpy.data.meshes.remove(me); return n.reshape(-1,3)
def sub(v,f,lv):
    """Simple subdivision of triangles; the first len(v) vertices stay what they were."""
    v=np.asarray(v,float); f=np.asarray(f)
    for _ in range(lv):
        E=np.sort(np.vstack([f[:,[0,1]],f[:,[1,2]],f[:,[2,0]]]),1); U,inv=np.unique(E,axis=0,return_inverse=True); inv=inv.ravel(); n=len(v); k=len(f); a,b,c=inv[:k]+n,inv[k:2*k]+n,inv[2*k:]+n; v=np.vstack([v,(v[U[:,0]]+v[U[:,1]])/2]); f=np.vstack([np.stack(x,1) for x in((f[:,0],a,c),(a,f[:,1],b),(c,b,f[:,2]),(a,b,c))])
    return v,f
def interp(a,f,lv):
    return sub(a,f,lv)[0]
def smooth(v,f,it,lam=.5,mu=-.52):
    E=np.vstack([f[:,[0,1]],f[:,[1,2]],f[:,[2,0]]]); E=np.vstack([E,E[:,::-1]]); d=np.maximum(np.bincount(E[:,0],minlength=len(v)),1)[:,None]
    for i in range(it):
        for a in((lam,mu) if mu else (lam,)): m=np.zeros_like(v); np.add.at(m,E[:,0],v[E[:,1]]); v=v+a*(m/d-v)
    return v
def nearest(v,anchors):
    if not len(anchors): return np.full(len(v),1e9)
    k=KDTree(len(anchors)); [k.insert(p,i) for i,p in enumerate(anchors)]; k.balance(); return np.array([k.find(p)[2] for p in v])
def sharp(v,f,deg=42):
    """Vertices on hard edges: hems, lapels, pocket lips and end caps keep their shape."""
    a,b,c=v[f[:,0]],v[f[:,1]],v[f[:,2]]; n=np.cross(b-a,c-a); n/=np.linalg.norm(n,axis=1)[:,None]+1e-12; E=np.sort(np.vstack([f[:,[0,1]],f[:,[1,2]],f[:,[2,0]]]),1); t=np.tile(np.arange(len(f)),3); o=np.lexsort((E[:,1],E[:,0])); E,t=E[o],t[o]; k=np.nonzero((E[1:]==E[:-1]).all(1))[0]; h=(n[t[k]]*n[t[k+1]]).sum(1)<math.cos(math.radians(deg)); return np.unique(E[k][h])
def outer(v,f,W,gn,A,chains):
    """Vertices of the outer wall of a double walled garment: their normals look away from the bones."""
    n=nrm(v,f); c=np.zeros_like(v); t=np.zeros(len(v))+1e-6
    for bones,_,_ in chains:
        for b in bones:
            if b in gn: B=A.data.bones[b]; a=np.array(B.head_local); x=np.array(B.tail_local)-a; l=np.linalg.norm(x)+1e-9; x/=l; g=W[:,gn.index(b)]; c+=g[:,None]*(a+((v-a)@x).clip(0,l)[:,None]*x); t+=g
    return (n*(v-c/t[:,None])).sum(1)>0
def drape(v,f,W,gn,A,chains,anchors,thin=False,**k):
    a,b,c=v[f[:,0]],v[f[:,1]],v[f[:,2]]
    if (a*np.cross(b,c)).sum()<0: f=f[:,::-1]
    if not thin: return drape_(v,f,W,gn,A,chains,anchors,**k)
    o=outer(v,f,W,gn,A,chains); s=f[o[f].all(1)]; u=np.unique(s); m=np.full(len(v),-1); m[u]=np.arange(len(u)); E=np.sort(np.vstack([s[:,[0,1]],s[:,[1,2]],s[:,[2,0]]]),1); U,ct=np.unique(E,axis=0,return_counts=True); rim=v[np.unique(U[ct==1])]; print('SHEET',len(u),'of',len(v))
    cv,cf=drape_(v[u],m[s],W[u],gn,A,chains,np.vstack([anchors,rim]) if len(anchors) else rim,**k); lv=k.get('lv',1); base,_=sub(v[u],m[s],lv); d=cv-base; K_=KDTree(len(base)); [K_.insert(p,i) for i,p in enumerate(base)]; K_.balance(); V,F=sub(v,f,lv); D=np.zeros_like(V)
    for i,p in enumerate(V):
        q=K_.find_n(p,4); w=np.array([1/(x[2]+.02) for x in q]); D[i]=(d[[x[1] for x in q]]*w[:,None]).sum(0)/w.sum()*np.clip(1-(q[0][2]-1.2)/1.5,0,1)
    return V+D,F
def drape_(v,f,W,gn,A,chains,anchors,lv=1,inset=1.0,near=(.6,3.0),bend=3.,grav=.35,frames=100,push=60,fric=6,limit=2.0,held=None,seed=1,edge=(.5,2.4)):
    """v,f: welded triangles in cm; W: weights per vertex; chains: [(bones from the root to the tip, spare, twist)]; anchors: points of what holds the cloth."""
    t0=time.time(); sc=bpy.context.scene; cv,cf=sub(v,f,lv); w=interp(W,f,lv); n=nrm(v,f); hd=lambda b:np.array(A.data.bones[b].head_local); tl=lambda b:np.array(A.data.bones[b].tail_local)
    d=np.zeros_like(cv); r=cv.copy(); tot=np.zeros(len(cv))
    for bones,spare,tw in chains:
        L=0
        for i,b in enumerate(bones):
            if b not in gn: continue
            a=hd(b); e=hd(bones[i+1]) if i+1<len(bones) else tl(b); x=e-a; l=np.linalg.norm(x); x=x/max(l,1e-6); t=((cv-a)@x).clip(0,l*1.3); g=w[:,gn.index(b)]; d+=(g*spare*(L+t))[:,None]*x; tot+=g
            th=math.radians(tw)*np.minimum((L+t)/40,1)*g; q=cv-a; q=q-(q@x)[:,None]*x; r+=np.cross(x,q)*np.sin(th)[:,None]+q*(np.cos(th)-1)[:,None]; L+=l
    r=r+d; dist=nearest(cv,anchors); pin=1-sm(dist,*near)
    sh=sharp(v,f); pin=np.maximum(pin,1-sm(nearest(cv,v[sh]),*edge))
    if held is not None: pin=np.maximum(pin,held(cv))
    pin=np.maximum(pin,1-sm(tot,.0,.35)); free=1-pin; ins=interp((np.minimum(1,1-.0*n[:,2])*inset)[:,None],f,lv)[:,0]
    bi=(inset*sm(nearest(v,anchors),near[0],near[1]*1.6)+.12); body=mesh('SimBody',v-n*bi[:,None],f); body.modifiers.new('c','COLLISION'); body.collision.thickness_outer=.002; body.collision.cloth_friction=fric; body.collision.use_culling=False
    o=mesh('SimCloth',r+nrm(cv,cf)*(np.random.default_rng(seed).random(len(cv))*.06)[:,None],cf); G=o.vertex_groups.new(name='pin')
    for i in np.nonzero(pin>.01)[0]: G.add([int(i)],float(pin[i]),'REPLACE')
    o.shape_key_add(name='Basis'); k=o.shape_key_add(name='Worn'); k.data.foreach_set('co',(cv*K).ravel()); k.value=0; k.keyframe_insert('value',frame=1); k.value=1; k.keyframe_insert('value',frame=push)
    m=o.modifiers.new('Cloth','CLOTH'); s=m.settings; s.quality=12; s.mass=.25; s.air_damping=1.5; s.tension_stiffness=60; s.compression_stiffness=60; s.shear_stiffness=6; s.bending_stiffness=bend; s.tension_damping=6; s.compression_damping=6; s.shear_damping=6; s.bending_damping=.6; s.vertex_group_mass='pin'; s.pin_stiffness=1; s.use_dynamic_mesh=False
    c=m.collision_settings; c.use_collision=True; c.collision_quality=4; c.distance_min=.002; c.use_self_collision=True; c.self_distance_min=.002; c.self_friction=5
    sc.frame_start=1; sc.frame_end=frames; m.point_cache.frame_start=1; m.point_cache.frame_end=frames; sc.use_gravity=True; sc.gravity=(0,0,-9.81*grav); us=sc.unit_settings.scale_length; sc.unit_settings.scale_length=1
    for i in range(1,frames+1): sc.frame_set(i)
    e=o.evaluated_get(bpy.context.evaluated_depsgraph_get()).data; out=np.empty(len(e.vertices)*3); e.vertices.foreach_get('co',out); out=out.reshape(-1,3)/K; sc.unit_settings.scale_length=us; bpy.data.objects.remove(o); bpy.data.objects.remove(body)
    out=smooth(out,cf,2); d=out-cv; l=np.linalg.norm(d,axis=1); out=cv+d*(np.minimum(l,limit)/np.maximum(l,1e-9))[:,None]*sm(free,0,.25)[:,None]; l=np.linalg.norm(out-cv,axis=1); print('DRAPED',len(cv),'pinned %.2f'%(pin>.5).mean(),'moved mean %.2f max %.2f'%(l.mean(),l.max()),'finite',np.isfinite(out).all(),'%.0fs'%(time.time()-t0),flush=True); return out,cf
