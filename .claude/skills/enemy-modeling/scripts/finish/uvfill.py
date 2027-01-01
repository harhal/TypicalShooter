import bpy,sys,numpy as np
T=0; O=[]
for o in bpy.data.objects:
    if o.type!='MESH' or o.name.startswith('Guide') or not o.data.uv_layers or 'Screen' in o.name: continue
    me=o.data; me.calc_loop_triangles(); u=np.empty(len(me.loops)*2); me.uv_layers[0].data.foreach_get('uv',u); u=u.reshape(-1,2); t=np.array([q.loops[:] for q in me.loop_triangles]); a,b,c=[u[t[:,i]] for i in range(3)]; A=abs((b-a)[:,0]*(c-a)[:,1]-(b-a)[:,1]*(c-a)[:,0])/2; T+=A.sum(); O.append(f'{o.name} {A.sum():.3f} min {u.min(0).round(2)} max {u.max(0).round(2)}')
print('##FILL %.3f'%T,O)
