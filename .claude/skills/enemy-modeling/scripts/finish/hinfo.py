import bpy,sys,os,numpy as np
W=os.path.dirname(os.path.abspath(__file__)); sys.path[:0]=[W]; import pieces; pieces.fix_images()
objs=[o for o in bpy.data.objects if o.type=='MESH' and not o.name.startswith('Guide') and o.data.uv_layers]; P=pieces.read(objs,pieces.pixels(pieces.find('BaseColor')))
A=next(o for o in bpy.data.objects if o.type=='ARMATURE')
for b in('neck','head','ear_l'): 
    if b in A.data.bones: print('##B',b,[round(x,1) for x in A.data.bones[b].head_local],[round(x,1) for x in A.data.bones[b].tail_local])
for q in P:
    if q.bone in('head','neck','ear_l','ear_r'): print('##P',q.id+1,q.tris,q.min.round(1).tolist(),q.max.round(1).tolist(),(q.col[:3]*255).round().astype(int).tolist(),q.bones[:3])
    if q.tris==18000: # sections of the old head without the ears
        m=~((abs(q.co[:,0])>8.3)); c=q.co[m]
        for z in np.arange(q.min[2],q.max[2],2.): s=c[abs(c[:,2]-z)<.6]; len(s) and print('##S',round(z,1),'x',round(abs(s[:,0]).max(),1),'y',s[:,1].min().round(1),s[:,1].max().round(1))
