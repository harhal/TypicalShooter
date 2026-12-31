import bpy,sys,numpy as np
Z=4096; cnt=np.zeros((Z,Z),np.uint8)
for o in bpy.data.objects:
    if o.type!='MESH' or o.name.startswith('Guide') or not o.data.uv_layers or 'Screen' in o.name: continue
    me=o.data; me.calc_loop_triangles(); u=np.empty(len(me.loops)*2); me.uv_layers[0].data.foreach_get('uv',u); u=u.reshape(-1,2)*Z
    for t in me.loop_triangles:
        m=me.materials[t.material_index] if me.materials else None
        if m and 'Hair' in m.name: continue
        a,b,c=u[list(t.loops)]; x0,y0=np.floor(np.minimum(np.minimum(a,b),c)).astype(int).clip(0); x1,y1=np.ceil(np.maximum(np.maximum(a,b),c)).astype(int).clip(0,Z)
        X,Y=np.meshgrid(np.arange(x0,x1)+.5,np.arange(y0,y1)+.5); e=lambda p,q:(q[0]-p[0])*(Y-p[1])-(q[1]-p[1])*(X-p[0]); s=np.stack([e(a,b),e(b,c),e(c,a)]); k=(s>1e-6).all(0)|(s<-1e-6).all(0); yy,xx=np.nonzero(k); cnt[yy+y0,xx+x0]+=1
print('##RASTER fill %.3f twice %d'%((cnt>0).mean(),(cnt>1).sum()))
