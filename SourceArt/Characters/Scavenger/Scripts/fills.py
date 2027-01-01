import bpy,sys
out=sys.argv[-1]
for i,k in enumerate(('Chrome','Bone','Sulfur')):
    o=bpy.data.objects['Scavenger_Fill'+k]; me=o.data.copy(); q=bpy.data.objects.new('SM_Scavenger_Fill'+k,me); bpy.context.scene.collection.objects.link(q)
    for v in me.vertices: v.co.y-=-4+8.75*(i+.5); v.co.z-=66.5
    bpy.ops.object.select_all(action='DESELECT'); q.select_set(True); bpy.context.view_layer.objects.active=q
    bpy.ops.export_scene.fbx(filepath=f'{out}/{q.name}.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',use_tspace=True,path_mode='STRIP'); print('## FILL',q.name,[round(x,1) for x in q.dimensions])
