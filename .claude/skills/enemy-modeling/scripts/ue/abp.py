"""A new animation blueprint as a copy of a working one: skeleton, clips and spring bones exchanged. Run before setup.py. What the copy
does by itself (states, length of Death in OnStateChanged) is checked in the editor afterwards."""
import sys,os; sys.dont_write_bytecode=True; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from enemy import *
a=J['anim_blueprint']; dst=path('Animations',a['asset'])
if EA.does_asset_exist(dst): fail(dst,'exists: edit it in the editor')
b=EA.duplicate_asset(a['copy'],dst) or fail('not copied',a['copy']); root=b.get_path_name(); b.set_editor_property('target_skeleton',skeleton())   # the preview mesh is not open to python
nodes=lambda c:[o for o in u.ObjectIterator(c) if o.get_path_name().startswith(root+':')]; bones={str(x) for x in u.AnimPoseExtensions.get_bone_names(u.AnimPoseExtensions.get_reference_pose(skeleton()))}; bad=0
for o in nodes(u.AnimGraphNode_ModifyBone):
    n=o.get_editor_property('node'); r=n.get_editor_property('bone_to_modify'); was=str(r.get_editor_property('bone_name')); new=a.get('bones',{}).get(was,was); r.set_editor_property('bone_name',new); n.set_editor_property('bone_to_modify',r); o.set_editor_property('node',n)
    if new not in bones: bad+=1; log('FAIL spring bone',was,'->',new,'is not in the skeleton')
for o in nodes(u.AnimGraphNode_SequencePlayer):
    n=o.get_editor_property('node'); q=n.get_editor_property('sequence')
    if not q: bad+=1; log('FAIL a player without a clip'); continue
    was=q.get_name().split('_')[-1]; c=a.get('clips',{}).get(was,was); p=path('Animations',f'A_{N}_{c}')
    if not EA.does_asset_exist(p): bad+=1; log('FAIL clip',was,'->',c,'does not exist'); continue
    n.set_editor_property('sequence',u.load_asset(p)); n.set_editor_property('loop_animation',bool(J['clips'].get(c,{}).get('loop'))); o.set_editor_property('node',n); log('clip',was,'->',c)
for g in nodes(u.EdGraph):
    if g.get_name() in a.get('clips',{}): u.BlueprintEditorLibrary.rename_graph(g,a['clips'][g.get_name()])
u.BlueprintEditorLibrary.compile_blueprint(b); save(b); log('DONE abp' if not bad else 'FAIL %d places to fix in the editor'%bad)
