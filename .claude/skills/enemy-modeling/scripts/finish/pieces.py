"""Splits the objects of an enemy into welded pieces: index, geometry, colour, bones."""
import bpy,numpy as np,os
from collections import defaultdict
class Piece: pass
def fix_images():
    d=os.path.dirname(bpy.data.filepath)
    for i in bpy.data.images:
        if i.source=='FILE' and not os.path.exists(bpy.path.abspath(i.filepath)):
            q=os.path.join(d,os.path.basename(i.filepath.replace('\\','/')))
            if os.path.exists(q): i.filepath=q; i.reload()
def pixels(im): a=np.empty(im.size[0]*im.size[1]*4,np.float32); im.pixels.foreach_get(a); return a.reshape(im.size[1],im.size[0],4)
def find(kind):
    for i in bpy.data.images:
        n=i.name.split('.')[0]
        if n.endswith(kind) and i.size[0]: return i
def read(objs,px):
    P=[]
    for o in objs:
        me=o.data; n=len(me.vertices); co=np.empty(n*3); me.vertices.foreach_get('co',co); co=co.reshape(-1,3); _,first,inv=np.unique(np.round(co,3),axis=0,return_index=True,return_inverse=True); inv=inv.ravel(); m=len(first); par=np.arange(m)
        def f(i):
            while par[i]!=i: par[i]=par[par[i]]; i=par[i]
            return i
        for e in me.edges:
            a,b=f(inv[e.vertices[0]]),f(inv[e.vertices[1]])
            if a!=b: par[a]=b
        root=np.array([f(i) for i in range(m)])[inv]
        li=np.empty(len(me.loops),int); me.loops.foreach_get('vertex_index',li); uv=np.empty(len(li)*2); me.uv_layers[0].data.foreach_get('uv',uv); uv=uv.reshape(-1,2)%1; lc=px[(uv[:,1]*(px.shape[0]-1)).astype(int),(uv[:,0]*(px.shape[1]-1)).astype(int)]
        gn=[g.name for g in o.vertex_groups]; W=np.zeros((n,len(gn)),np.float32)
        for v in me.vertices:
            for g in v.groups:
                if g.group<len(gn): W[v.index,g.group]=g.weight
        fv=root[[p.vertices[0] for p in me.polygons]]; fl=defaultdict(list)
        for p in me.polygons: fl[fv[p.index]].append(p.index)
        for r,faces in fl.items():
            q=Piece(); q.o=o; q.verts=np.nonzero(root==r)[0]; q.faces=np.array(faces); q.co=co[q.verts]; q.min,q.max=q.co.min(0),q.co.max(0); q.c=(q.min+q.max)/2; q.size=q.max-q.min; q.tris=sum(len(me.polygons[i].vertices)-2 for i in faces)
            mk=root[li]==r; q.col=np.median(lc[mk],0); q.w=dict(zip(gn,W[q.verts].mean(0))); q.bone=max(q.w,key=q.w.get) if q.w else ''; q.bones=[b for b,x in sorted(q.w.items(),key=lambda t:-t[1]) if x>.05]; q.W=W[q.verts]; q.gn=gn; q.id=len(P); P.append(q)
    return P
def orient(objs):
    """Turns pieces that lie inside out: a thin wall or the body under it must be behind a face, not in front of it."""
    import bmesh; from mathutils import Vector; from mathutils.bvhtree import BVHTree
    V=[];F=[]
    for o in objs:
        k=len(V); V+=[tuple(v.co) for v in o.data.vertices]; F+=[tuple(k+i for i in p.vertices) for p in o.data.polygons]
    T=BVHTree.FromPolygons(V,F); P=read(objs,np.zeros((8,8,4),np.float32)); rng=np.random.default_rng(1); todo={}
    for q in P:
        if q.tris<200: continue
        a=b=0
        for f in rng.choice(q.faces,min(160,len(q.faces)),replace=False):
            p=q.o.data.polygons[int(f)]; n=Vector(p.normal); c=Vector(p.center); a+=T.ray_cast(c+n*.0008,n,2.)[0] is not None; b+=T.ray_cast(c-n*.0008,-n,2.)[0] is not None
        m=min(160,len(q.faces))
        me=q.o.data; ec={}
        for f in q.faces:
            for e in me.polygons[int(f)].edge_keys: ec[e]=ec.get(e,0)+1
        vol=sum(np.dot(np.array(me.vertices[v[0]].co),np.cross(np.array(me.vertices[v[i]].co),np.array(me.vertices[v[i+1]].co))) for v in (me.polygons[int(f)].vertices for f in q.faces) for i in range(1,len(v)-1))/6
        if a>b+.25*m or (vol<-50 and all(x==2 for x in ec.values()) and a>=b-.1*m): todo.setdefault(q.o,set()).update(q.faces.tolist()); print('TURNED',q.o.name,q.tris,q.bone,a,b,m)
    for o,S in todo.items():
        me=o.data; n=np.empty(len(me.loops)*3); me.corner_normals.foreach_get('vector',n); at=me.attributes.new('TN','FLOAT_VECTOR','CORNER'); at.data.foreach_set('vector',n); bm=bmesh.new(); bm.from_mesh(me); bm.faces.ensure_lookup_table(); L=bm.loops.layers.float_vector['TN']
        for i in S:
            f=bm.faces[i]; f.normal_flip()
            for l in f.loops: l[L]=-l[L]
        bm.to_mesh(me); bm.free(); me.attributes['TN'].data.foreach_get('vector',n); me.normals_split_custom_set(n.reshape(-1,3).tolist()); me.attributes.remove(me.attributes['TN'])
