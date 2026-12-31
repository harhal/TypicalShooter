"""New unwrap: big charts instead of splinters, packed with the texels where they are seen; the old textures are carried over."""
import bpy,bmesh,math,heapq,importlib,sys,os,numpy as np,pieces
SZ=4096
def folded(u,tris,Z=220):
    """Does a chart lie on itself?"""
    lo=u[tris].reshape(-1,2).min(0); sp=np.ptp(u[tris].reshape(-1,2),axis=0).max()+1e-12; q=(u-lo)/sp*(Z-2)+1; cnt=np.zeros((Z,Z),np.int16); d=q[tris]; ar=(d[:,1,0]-d[:,0,0])*(d[:,2,1]-d[:,0,1])-(d[:,1,1]-d[:,0,1])*(d[:,2,0]-d[:,0,0]); 
    if (ar>1e-3).any() and (ar<-1e-3).any() and min((ar>1e-3).sum(),(ar<-1e-3).sum())>0: return True
    for a,b,c in d:
        x0,y0=np.floor(np.minimum(np.minimum(a,b),c)).astype(int); x1,y1=np.ceil(np.maximum(np.maximum(a,b),c)).astype(int); X,Y=np.meshgrid(np.arange(x0,x1)+.5,np.arange(y0,y1)+.5); e=lambda p,q:(q[0]-p[0])*(Y-p[1])-(q[1]-p[1])*(X-p[0]); t=np.stack([e(a,b),e(b,c),e(c,a)]); k=(t>1e-6).all(0)|(t<-1e-6).all(0); cnt[y0:y1,x0:x1]+=k
    return (cnt>1).sum()>0
def charts(bm,faces,cone=66,join=.1):
    FS=set(faces); lab={}; C=math.cos(math.radians(cone)); nid=0; N=[]; AR=[]
    for s in sorted(faces,key=lambda f:-f.calc_area()):
        if s in lab: continue
        n=s.normal*max(s.calc_area(),1e-9); h=[(0,s.index,s)]; ar=0
        while h:
            _,_,f=heapq.heappop(h)
            if f in lab: continue
            m=n.normalized() if n.length>1e-12 else f.normal
            if f is not s and f.normal.dot(m)<C: continue
            lab[f]=nid; a=max(f.calc_area(),1e-9); n=n+f.normal*a; ar+=a
            for e in f.edges:
                if len(e.link_faces)==2:
                    for g in e.link_faces:
                        if g in FS and g not in lab: heapq.heappush(h,(1-g.normal.dot(m),g.index,g))
        N.append(n); AR.append(ar); nid+=1
    tot=sum(AR); par=list(range(nid)); cnt=[0]*nid
    for f in lab: cnt[lab[f]]+=1
    def r(i):
        while par[i]!=i: par[i]=par[par[i]]; i=par[i]
        return i
    for _ in range(6): # splinters join the neighbour they share the longest edge with
        B={}
        for f,l in lab.items():
            for e in f.edges:
                if len(e.link_faces)==2 and all(g in lab for g in e.link_faces):
                    a,b=r(l),r(lab[e.link_faces[0] if e.link_faces[1] is f else e.link_faces[1]])
                    if a!=b: B[a,b]=B.get((a,b),0)+e.calc_length()
        ch=False
        for i in sorted({r(k) for k in range(nid)},key=lambda k:AR[k]):
            if r(i)!=i or not (AR[i]<.035*tot or cnt[i]<8): continue
            c=[(w,b) for (a,b),w in B.items() if a==i and r(b)!=i]
            c=[(w*(1.2+N[i].normalized().dot(N[r(b)].normalized())),r(b)) for w,b in c if N[i].length>0 and N[r(b)].length>0 and N[i].normalized().dot(N[r(b)].normalized())>join]
            if not c: continue
            j=max(c)[1]; par[i]=j; N[j]=N[j]+N[i]; AR[j]+=AR[i]; cnt[j]+=cnt[i]; ch=True
        if not ch: break
    return {f:r(l) for f,l in lab.items()}
def run(N,shared,imgs,D,face=None,old=False):
    C=importlib.import_module(N+'_face') if face else importlib.import_module(N); K=importlib.import_module(N); sc=bpy.context.scene; redo=getattr(K,'UNWRAP',True); nis=0
    for o in shared: u0=o.data.uv_layers[0]; o['uvn']=u0.name; u0.name='Old'; a=np.empty(len(o.data.loops)*2); u0.data.foreach_get('uv',a); u1=o.data.uv_layers.new(name='New'); u1.data.foreach_set('uv',a); u1.active=True; u1.active_render=True
    fa={}
    for o in shared: x=np.zeros(len(o.data.vertices),int); a=o.data.attributes.get('Face'); a and a.data.foreach_get('value',x); fa[o]=x
    if redo:
        for o in shared:
            bm=bmesh.new(); bm.from_mesh(o.data); bm.faces.ensure_lookup_table(); seen=set()
            for f in bm.faces: f.select_set(False)
            for f0 in bm.faces:
                if f0 in seen: continue
                st=[f0]; seen.add(f0); c=[]
                while st:
                    f=st.pop(); c.append(f)
                    for e in f.edges:
                        for g in e.link_faces:
                            if g not in seen: seen.add(g); st.append(g)
                if fa[o][c[0].verts[0].index]==1: continue # the new face brings its own
                L=charts(bm,c); nis+=len(set(L.values()))
                for f in c:
                    f.select_set(True)
                    for e in f.edges: e.seam=len({L[g] for g in e.link_faces})>1
            bm.to_mesh(o.data); bm.free(); bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o
            for rnd,cone in enumerate((50,38,28,18,None)):
                bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_mode(type='FACE'); bpy.ops.uv.select_all(action='SELECT'); bpy.ops.uv.unwrap(method='ANGLE_BASED',fill_holes=False,margin=.001); bpy.ops.object.mode_set(mode='OBJECT')
                if cone is None: break
                bm=bmesh.new(); bm.from_mesh(o.data); bm.faces.ensure_lookup_table(); ul=bm.loops.layers.uv['New']; seen=set(); bad=[]; keep=[f.select for f in bm.faces]
                for f0 in bm.faces:
                    if f0 in seen or not f0.select: continue
                    st=[f0]; seen.add(f0); c=[]
                    while st:
                        f=st.pop(); c.append(f)
                        for e in f.edges:
                            if e.seam: continue
                            for g in e.link_faces:
                                if g not in seen: seen.add(g); st.append(g)
                    U=[]; T=[]
                    for f in c:
                        k=len(U); U+=[l[ul].uv[:] for l in f.loops]; T+=[(k,k+i,k+i+1) for i in range(1,len(f.loops)-1)]
                    if len(c)>1 and folded(np.array(U),np.array(T)): bad.append(c)
                if not bad: bm.free(); break
                for f in bm.faces: f.select_set(False)
                for c in bad:
                    L=charts(bm,c,cone,.75); f_=set(c)
                    for f in c:
                        f.select_set(True)
                        for e in f.edges:
                            if len(e.link_faces)==2 and all(g in f_ for g in e.link_faces): e.seam=L[e.link_faces[0]]!=L[e.link_faces[1]]
                bm.to_mesh(o.data); bm.free(); print('RECUT',o.name,rnd,len(bad))
        print('CHARTS',nis)
    # every piece gets its texel density from what it is
    P=pieces.read(shared,np.zeros((8,8,4),np.float32)); DN=getattr(K,'DENS',{}); FD={'face':1.6,'eye':2.4,'skin':1.25}; FD.update(getattr(K,'KDENS',{})); base=None
    for o in shared:
        me=o.data; me.calc_loop_triangles(); u=np.empty(len(me.loops)*2); me.uv_layers['New'].data.foreach_get('uv',u); u=u.reshape(-1,2); T=np.array([t.loops[:] for t in me.loop_triangles]); tp=np.array([t.polygon_index for t in me.loop_triangles]); vi=np.empty(len(me.loops),int); me.loops.foreach_get('vertex_index',vi); co=np.empty(len(me.vertices)*3); me.vertices.foreach_get('co',co); co=co.reshape(-1,3); a,b,c=[co[vi[T[:,j]]] for j in range(3)]; A3=np.linalg.norm(np.cross(b-a,c-a),axis=1)/2; a,b,c=[u[T[:,j]] for j in range(3)]; d,e=b-a,c-a; A2=abs(d[:,0]*e[:,1]-d[:,1]*e[:,0])/2
        # islands of the new unwrap
        key=np.round(np.hstack([co[vi],u]),5); _,k=np.unique(key,axis=0,return_inverse=True); k=k.ravel(); par=np.arange(k.max()+1)
        def r(i):
            while par[i]!=i: par[i]=par[par[i]]; i=par[i]
            return i
        for t in T: par[r(k[t[0]])]=r(k[t[1]]); par[r(k[t[1]])]=r(k[t[2]])
        isl=np.array([r(x) for x in k]); ids,inv=np.unique(isl,return_inverse=True); a3=np.bincount(inv[T[:,0]],A3,minlength=len(ids)); a2=np.bincount(inv[T[:,0]],A2,minlength=len(ids)); q=next((x for n_,x in DN.items() if n_ in o.name),1.); dv=np.full(len(me.vertices),q)
        for p_ in P:
            if p_.o is o: f_=fa[o][p_.verts[0]]; dv[p_.verts]*=FD.get('face' if f_==1 else 'eye' if f_ else K.kind(p_),1.)
        first=np.array([np.nonzero(inv==i)[0][0] for i in range(len(ids))]) if len(ids)<4000 else np.unique(inv,return_index=True)[1]; s=np.sqrt(np.maximum(a3,1e-9)/np.maximum(a2,1e-14))*dv[vi[first]]*.002; u=u*s[inv][:,None]; me.uv_layers['New'].data.foreach_set('uv',u.ravel())
    bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in shared]; bpy.context.view_layer.objects.active=shared[0]; bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.select_all(action='SELECT'); bpy.ops.uv.pack_islands(margin=.001,rotate=True,shape_method='CONCAVE'); bpy.ops.object.mode_set(mode='OBJECT')
    sc.render.engine='CYCLES'; sc.cycles.samples=1; sc.cycles.use_denoising=False; m=bpy.data.materials.new('Carry'); m.use_nodes=True; nt=m.node_tree; nt.nodes.clear(); uvm=nt.nodes.new('ShaderNodeUVMap'); uvm.uv_map='Old'; ti=nt.nodes.new('ShaderNodeTexImage'); nt.links.new(uvm.outputs[0],ti.inputs[0]); e=nt.nodes.new('ShaderNodeEmission'); out=nt.nodes.new('ShaderNodeOutputMaterial'); nt.links.new(e.outputs[0],out.inputs[0]); tg=nt.nodes.new('ShaderNodeTexImage'); nt.nodes.active=tg; sl={}; vis={x:x.hide_render for x in bpy.data.objects}
    for o in shared: sl[o]=[x for x in o.data.materials]; o.data.materials.clear(); o.data.materials.append(m); o.data.polygons.foreach_set('material_index',[0]*len(o.data.polygons)); [setattr(q,'show_render',False) for q in o.modifiers]; o.hide_render=False
    def bake(t):
        for o in shared: bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o; bpy.ops.object.bake(type=t,margin=6,use_clear=False)
    def carry(src,sock,cs):
        im=bpy.data.images.new('tmp',SZ,SZ,alpha=False); im.colorspace_settings.name=cs; im.generated_color=(0,0,0,1); ti.image=src; tg.image=im; [nt.links.remove(l) for l in list(e.inputs[0].links)]; nt.links.new(ti.outputs[sock],e.inputs[0]); bake('EMIT'); return im
    bc=imgs['BaseColor']; bc.alpha_mode='CHANNEL_PACKED'; c=carry(bc,0,'sRGB'); al=carry(bc,1,'Non-Color'); ca=pieces.pixels(c); ca[:,:,3]=pieces.pixels(al)[:,:,0]; fin=bpy.data.images.new('fin',SZ,SZ,alpha=True); fin.alpha_mode='CHANNEL_PACKED'; fin.pixels.foreach_set(ca.ravel()); res={'BaseColor':fin,'ORM':carry(imgs['ORM'],0,'Non-Color')}
    nm=nt.nodes.new('ShaderNodeNormalMap'); nm.uv_map='Old'; bs=nt.nodes.new('ShaderNodeBsdfDiffuse'); nt.links.new(ti.outputs[0],nm.inputs['Color']); nt.links.new(nm.outputs[0],bs.inputs['Normal']); [nt.links.remove(l) for l in list(out.inputs[0].links)]; nt.links.new(bs.outputs[0],out.inputs[0]); im=bpy.data.images.new('nrm',SZ,SZ,alpha=False); im.colorspace_settings.name='Non-Color'; im.generated_color=(.5,.5,1,1); ti.image=imgs['_N']; tg.image=im; sc.cycles.samples=4; bake('NORMAL'); res['N']=im
    for i in imgs.values(): bpy.data.images.remove(i)
    for k,i in res.items(): i.use_fake_user=True; i.update(); i.name=f'S_{N}_{k}'; i.filepath_raw=f'{D}/S_{N}_{k}.png'; i.file_format='PNG'; i.save()
    for i in (c,al): bpy.data.images.remove(i)
    for o in shared: o.data.materials.clear(); [o.data.materials.append(x) for x in sl[o]]; [setattr(q,'show_render',True) for q in o.modifiers]; o.data.uv_layers.remove(o.data.uv_layers['Old']); o.data.uv_layers['New'].name=o['uvn']; del o['uvn']
    for x,h in vis.items(): x.hide_render=h
