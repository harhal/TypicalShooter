import bpy,sys,os,importlib
W=os.path.dirname(os.path.abspath(__file__)); sys.path[:0]=[W,W+'/conf']; import pieces; pieces.fix_images(); N=sys.argv[-1]; C=importlib.import_module(N)
P=pieces.read([o for o in bpy.data.objects if o.type=='MESH' and not o.name.startswith('Guide') and o.data.uv_layers],pieces.pixels(pieces.find('BaseColor') or pieces.find('_D')))
for q in P:
    k=C.kind(q)
    if q.bone.startswith(('head','hair','neck')) or k not in('hard',): print('##K',k,q.tris,q.bone,q.min.round(0).astype(int).tolist(),q.max.round(0).astype(int).tolist(),(q.col*255).round().astype(int).tolist())
print('##bones',[b.name for b in next(o for o in bpy.data.objects if o.type=='ARMATURE').data.bones if not b.name.startswith(('index','middle','ring','pinky','thumb','finger'))])
