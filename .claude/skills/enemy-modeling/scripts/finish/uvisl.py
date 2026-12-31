import bpy,sys,numpy as np
for o in bpy.data.objects:
    if o.type!='MESH' or o.name.startswith('Guide') or not o.data.uv_layers or 'Screen' in o.name: continue
    me=o.data; u=np.empty(len(me.loops)*2); me.uv_layers[0].data.foreach_get('uv',u); u=np.round(u.reshape(-1,2),5); li=np.empty(len(me.loops),int); me.loops.foreach_get('vertex_index',li); co=np.empty(len(me.vertices)*3); me.vertices.foreach_get('co',co); co=np.round(co.reshape(-1,3),3)[li]
    _,k=np.unique(np.hstack([co,u]),axis=0,return_inverse=True); k=k.ravel(); par=np.arange(k.max()+1)
    def f(i):
        while par[i]!=i: par[i]=par[par[i]]; i=par[i]
        return i
    ar=np.zeros(len(me.polygons)); fr=[]
    for p in me.polygons:
        l=list(p.loop_indices); 
        for a in l[1:]: x,y=f(k[l[0]]),f(k[a]); par[x]=y
        fr.append(l[0]); q=u[l]; ar[p.index]=abs(sum(q[i][0]*q[(i+1)%len(l)][1]-q[(i+1)%len(l)][0]*q[i][1] for i in range(len(l))))/2
    r=np.array([f(k[i]) for i in fr]); ids,inv=np.unique(r,return_inverse=True); A=np.bincount(inv,ar); n=np.bincount(inv); print('##ISL',o.name,'islands',len(ids),'single',(n<=2).sum(),'area',A.sum().round(3),'top',np.sort(A)[::-1][:4].round(4))
