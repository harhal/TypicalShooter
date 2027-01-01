import bpy,sys
for c in [c for c in bpy.data.collections if c.name.startswith('Worker_')]:
    for o in list(c.objects): bpy.data.objects.remove(o)
    bpy.data.collections.remove(c)
bpy.ops.outliner.orphans_purge(do_recursive=True); [i.pack() for i in bpy.data.images if i.filepath]; bpy.ops.wm.save_as_mainfile(filepath=sys.argv[-1],compress=True); print('SAVED')
