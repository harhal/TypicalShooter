"""Strand cards on the form of the old hair. hair.py -- <enemy>: geo.blend -> full.blend"""
import bpy,sys,os,pickle,math,importlib,numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from mathutils.kdtree import KDTree
W=os.path.dirname(os.path.abspath(__file__)); sys.path[:0]=[W,W+'/conf']; N=sys.argv[sys.argv.index('--')+1]; C=importlib.import_module(N); D=f'{W}/out/{N}'; bpy.ops.wm.open_mainfile(filepath=D+'/geo.blend')
AT=os.environ['ATLAS']; R=np.random.default_rng(11); nz=lambda a:a/(np.linalg.norm(a)+1e-9)
HP=pickle.load(open(D+'/hair.pkl','rb')); A=next(o for o in bpy.data.objects if o.type=='ARMATURE')
class Buf:
    def __init__(s): s.V,s.F,s.U,s.N,s.X,s.S=[],[],[],[],[],[] # S: which old piece the weights come from
B={}
def buf(o): return B.setdefault(o,Buf())
def resample(P,n):
    P=np.asarray(P,float); l=np.concatenate([[0],np.cumsum(np.linalg.norm(np.diff(P,axis=0),axis=1))]); t=np.linspace(0,l[-1],n); return np.stack([np.interp(t,l,P[:,k]) for k in range(3)],1)
def card(b,P,O,wid,roll,col,src,rows=7,bend=.16,taper=None):
    """A bent ribbon along P; O: outward direction at every point of P."""
    P=np.asarray(P,float); O=np.asarray(O,float); O=np.stack([np.interp(np.linspace(0,1,rows),np.linspace(0,1,len(O)),O[:,k]) for k in range(3)],1); P=resample(P,rows); T=np.gradient(P,axis=0); k0=len(b.V)
    for i in range(rows):
        u=i/(rows-1); o=nz(O[i]); t=nz(T[i]); s=nz(np.cross(t,o)); n=nz(np.cross(s,t)); n=n if n@o>0 else -n; a=roll*(.4+.6*u); s2=s*math.cos(a)+n*math.sin(a); n2=nz(np.cross(s2,t)); n2=n2 if n2@o>0 else -n2; w=wid*(.80+.35*math.sin(u*2.6))/2*(taper(u) if taper else 1)
        for x in(-1,0,1): b.V.append(P[i]+s2*w*x+n2*(bend*wid*(1-abs(x))-.05)); b.U.append(((col+.5+x*.485)/8,1-(.004+.992*u))); b.N.append(nz(o*.62+n2*.38+s2*x*.30)); b.X.append(P[i]); b.S.append(src)
    for i in range(rows-1):
        for j in range(2): a=k0+i*3+j; b.F.append((a,a+1,a+4,a+3))
def tube(h):
    """Centre line and radius of a lock, from its root to its tip."""
    v,f=h['v'],h['f']; nb=[set() for _ in v]
    for a,b_,c in f: nb[a]|={b_,c}; nb[b_]|={a,c}; nb[c]|={a,b_}
    import heapq
    def far(s):
        d=np.full(len(v),1e9); d[s]=0; q=[(0.,s)]
        while q:
            x,i=heapq.heappop(q)
            if x>d[i]: continue
            for j in nb[i]:
                y=x+np.linalg.norm(v[i]-v[j])
                if y<d[j]: d[j]=y; heapq.heappush(q,(y,j))
        d[d>1e8]=0; return d
    a=int(np.argmax(far(0))); d=far(a); L=d.max(); n=int(np.clip(L/1.0,6,22)); P=[];r=[]
    for k in range(n):
        m=(d>=L*k/n)&(d<=L*(k+1)/n)
        if m.any(): c=v[m].mean(0); P.append(c); r.append(np.linalg.norm(v[m]-c,axis=1).mean())
    return np.array(P),np.array(r)
def mass(h,s,src):
    """Layers of cards over a volume; s: flow(p,n)->direction, n, len, wid, lift, cols, rows."""
    b=buf(h['obj']); v,f=h['v'],h['f']; T=BVHTree.FromPolygons(v.tolist(),f.tolist()); a,bb,c=v[f[:,0]],v[f[:,1]],v[f[:,2]]; fn=np.cross(bb-a,c-a); ar=np.linalg.norm(fn,axis=1); fn=fn/(ar[:,None]+1e-9); vol=(a*np.cross(bb,c)).sum(); fn=fn*(1 if vol>0 else -1); ok=s.get('where',lambda p,n:True); cen=(a+bb+c)/3
    al=np.array([bool(ok(cen[i],fn[i])) for i in range(len(f))]); pr=ar*al; pr=pr/pr.sum()
    tm=bpy.data.meshes.new('u'); tm.from_pydata(v.tolist(),[],f.tolist()); to=bpy.data.objects.new('u',tm); bpy.context.scene.collection.objects.link(to); dm=to.modifiers.new('d','DECIMATE'); dm.ratio=s.get('under',.3); e_=to.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); v=np.array([x.co[:] for x in e_.vertices]); f=np.array([[*p_.vertices] for p_ in e_.polygons if len(p_.vertices)==3]); bpy.data.objects.remove(to); a_,b_,c_=v[f[:,0]],v[f[:,1]],v[f[:,2]]; fu=np.cross(b_-a_,c_-a_)*(1 if vol>0 else -1); ar=np.linalg.norm(fu,axis=1); fu=fu/(ar[:,None]+1e-9)
    base=len(b.V); vn=np.zeros_like(v); [np.add.at(vn,f[:,j],fu*ar[:,None]) for j in range(3)]; vn/=np.linalg.norm(vn,axis=1)[:,None]+1e-9; ce=v.mean(0); q=v-vn*s.get('sink',.35)
    for i in range(len(v)): d=nz(v[i]-ce); b.V.append(q[i]); b.N.append(vn[i]); b.X.append(q[i]); b.S.append(src); b.U.append(((.5+.42*math.sin(math.atan2(d[0],d[1])*4))/8,.5-.42*d[2]))
    for t in f: b.F.append(tuple(int(base+i) for i in t))
    f=h['f']
    for ly in s['layers']:
        P=[]; tr=0
        while len(P)<ly['n'] and tr<ly['n']*60:
            tr+=1; i=R.choice(len(f),p=pr); x,y=R.random(2); x,y=(x,y) if x+y<1 else (1-x,1-y); p=a[i]+x*(bb[i]-a[i])+y*(c[i]-a[i])
            if all(np.linalg.norm(p-z)>ly.get('gap',.6) for z,_ in P): P.append((p,fn[i]))
        for p,n in P:
            L=ly['len']*R.uniform(.7,1.2); m=9; st=L/(m-1); G=[p]; O=[n]; x=p-0; nn=n; ph=R.uniform(0,6.3); back=s.get('back',.5)
            for sg in(-1,1): # half of the card lies before the seed, half after it
                x,nn=p,n; seg=[]
                for k in range(int((m-1)*(back if sg<0 else 1-back))+1):
                    d=np.asarray(s['flow'](x,nn),float)*sg; d=nz(d-nn*(d@nn)); d=nz(d+nz(np.cross(nn,d))*ly.get('wave',.15)*math.cos(k*.9+ph)); y=x+d*st; loc=T.find_nearest(Vector(y)); 
                    if loc[0] is None: break
                    y=np.array(loc[0]); n2=nz(y-0) if False else np.array(loc[1]); n2=n2 if n2@nn>-.2 else -n2
                    if n2@nn<.15 or np.linalg.norm(y-x)<st*.25: break
                    x,nn=y,nz(n2*.6+nn*.4); seg.append((x,nn))
                if sg<0: G=[z[0] for z in seg][::-1]+G; O=[z[1] for z in seg][::-1]+O
                else: G+= [z[0] for z in seg]; O+=[z[1] for z in seg]
            if len(G)<4: continue
            G,O=np.array(G),np.array(O); u=np.linspace(0,1,len(G))[:,None]; G=G+O*(ly.get('lift',.2)*np.sin(np.minimum(u*1.5,1)*1.57)*R.uniform(.5,1.4)+ly.get('flick',0)*np.maximum(u-.6,0)**1.5*3)
            card(b,G,O,ly['wid']*R.uniform(.8,1.2),R.uniform(-1,1)*ly.get('roll',.25),int(R.choice(ly['cols'])),src,ly.get('rows',6))
def lock(h,s,src,away):
    b=buf(h['obj']); P,r=tube(h)
    if len(P)<3: return
    rt=s.get('root'); a,z=P[0],P[-1]
    if (rt(a)>rt(z)) if rt else (a[2]<z[2]): P,r=P[::-1],r[::-1]
    for _ in range(3): P[1:-1]=(P[:-2]+P[2:]+2*P[1:-1])/4
    w=max(float(np.median(r)),.12); k=s.get('n',3); O=np.stack([nz(p-away) for p in P]); T=np.gradient(P,axis=0); sd=np.stack([nz(np.cross(nz(t),o)) for t,o in zip(T,O)]); u=np.linspace(0,1,len(P))[:,None]
    P=np.vstack([P,P[-1]+nz(T[-1])*w*.8]); O=np.vstack([O,O[-1]]); sd=np.vstack([sd,sd[-1]]); u=np.linspace(0,1,len(P))[:,None]
    for i in range(k):
        x=(i-(k-1)/2)/max(k-1,1)*2; g=P+sd*x*w*s.get('spread',.55)+O*w*(.55*(1-x*x)-.15+R.uniform(-.2,.2)); cut=max(4,int(len(g)*R.uniform(s.get('mn',.86),1.))); card(b,g[:cut],O[:cut],w*s.get('wid',2.3)*R.uniform(.85,1.15),R.uniform(-1,1)*s.get('roll',.3)+x*.35,int(R.choice(s.get('cols',[1,2,3,4]))),src,int(np.clip(len(P),4,s.get('rows',12))),taper=s.get('taper',lambda u:1-.75*max(u-.45,0)/.55))
    if s.get('back',1): card(b,P,-O,w*s.get('wid',2.3),0,1,src,int(np.clip(len(P),4,s.get('rows',12))),taper=lambda u:1-.85*max(u-.4,0)/.6)
for i,h in enumerate(HP):
    s=C.HAIR(h)
    if s is None: continue
    mass(h,s,i) if 'layers' in s else lock(h,s,i,np.array(s.get('away',C.HEAD)))
mt=bpy.data.materials.new(f'MI_{N}_Hair'); mt.use_nodes=True; nt=mt.node_tree; b=nt.nodes['Principled BSDF']; L=nt.links.new
def tex(t,cs): i=bpy.data.images.load(f'{AT}/T_OfficeWorker_Hair_{t}.png',check_existing=True); i.colorspace_settings.name=cs; n=nt.nodes.new('ShaderNodeTexImage'); n.image=i; return n
c=tex('BaseColor','sRGB'); o=tex('ORM','Non-Color'); nn=tex('N','Non-Color'); mx=nt.nodes.new('ShaderNodeVectorMath'); mx.operation='MULTIPLY'; mx.name='Tint'; mx.inputs[1].default_value=C.TINT; L(c.outputs[0],mx.inputs[0]); L(mx.outputs[0],b.inputs['Base Color']); g=nt.nodes.new('ShaderNodeMath'); g.operation='GREATER_THAN'; g.inputs[1].default_value=.40; L(c.outputs[1],g.inputs[0]); L(g.outputs[0],b.inputs['Alpha'])
sp=nt.nodes.new('ShaderNodeSeparateColor'); L(o.outputs[0],sp.inputs[0]); L(sp.outputs[1],b.inputs['Roughness']); k=nt.nodes.new('ShaderNodeNormalMap'); L(nn.outputs[0],k.inputs['Color']); ge=nt.nodes.new('ShaderNodeNewGeometry'); sg=nt.nodes.new('ShaderNodeMath'); sg.operation='MULTIPLY_ADD'; L(ge.outputs['Backfacing'],sg.inputs[0]); sg.inputs[1].default_value=-2; sg.inputs[2].default_value=1; vm=nt.nodes.new('ShaderNodeVectorMath'); vm.operation='SCALE'; L(k.outputs[0],vm.inputs[0]); L(sg.outputs[0],vm.inputs['Scale']); L(vm.outputs[0],b.inputs['Normal']); b.inputs['Specular IOR Level'].default_value=.3
import bmesh
for on,b in B.items():
    host=bpy.data.objects[on]; m=bpy.data.meshes.new('HairTmp'); m.from_pydata([tuple(map(float,x)) for x in b.V],[],b.F); uvn=host.data.uv_layers[0].name; uv=m.uv_layers.new(name=uvn); vi=np.empty(len(m.loops),int); m.loops.foreach_get('vertex_index',vi); uv.data.foreach_set('uv',np.array(b.U)[vi].ravel()); m.polygons.foreach_set('use_smooth',[True]*len(m.polygons)); m.update(); NN=np.array(b.N)
    bm=bmesh.new(); bm.from_mesh(m); bm.faces.ensure_lookup_table(); fl=[f for f in bm.faces if np.array(f.normal)@NN[[v.index for v in f.verts]].mean(0)<0]; bmesh.ops.reverse_faces(bm,faces=fl); bmesh.ops.triangulate(bm,faces=bm.faces); bm.to_mesh(m); bm.free(); m.normals_split_custom_set_from_vertices([tuple(map(float,x)) for x in NN]); m.materials.append(mt); at=m.attributes.new('CardAxis','FLOAT_VECTOR','POINT'); at.data.foreach_set('vector',np.array(b.X,float).ravel())
    h=bpy.data.objects.new('HairTmp',m); host.users_collection[0].objects.link(h); h.parent=host.parent; h.matrix_world=host.matrix_world.copy(); S=np.array(b.S); X=np.array(b.X)
    for i in np.unique(S): # every card moves with the old hair under it
        H=HP[i]; kd=KDTree(len(H['v'])); [kd.insert(p,j) for j,p in enumerate(H['v'])]; kd.balance()
        for vi_ in np.nonzero(S==i)[0]:
            w=H['W'][kd.find(X[vi_])[1]]
            for g_ in np.nonzero(w>.004)[0]: n_=H['gn'][g_]; (h.vertex_groups.get(n_) or h.vertex_groups.new(name=n_)).add([int(vi_)],float(w[g_]),'REPLACE')
    print('CARDS',on,'tris',len(m.polygons)); bpy.ops.object.select_all(action='DESELECT'); h.select_set(True); host.select_set(True); bpy.context.view_layer.objects.active=host; bpy.ops.object.join(); print('HOST',on,len(host.data.polygons),[x.name for x in host.data.materials])
bpy.context.preferences.filepaths.save_version=0; bpy.ops.wm.save_as_mainfile(filepath=D+'/full.blend',compress=True)
