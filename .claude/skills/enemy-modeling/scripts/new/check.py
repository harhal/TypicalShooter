"""blender -b X.blend --python new/check.py -- enemy.json : the rules the game and the import rely on. Exit 1 on a FAIL."""
import bpy,sys,os,numpy as np
sys.dont_write_bytecode=True; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from enemy import *
J=load(args()[0]); A=armature(J); show_all(); rest(A); P=parts(J); bones={b.name for b in A.data.bones}; bad=0
def say(ok,t): global bad; bad+=not ok; print('##','ok  ' if ok else 'FAIL',t)
S=bpy.context.scene; say(abs(S.unit_settings.scale_length-.01)<1e-6,'unit scale 0.01 (1 unit = 1 cm)'); say(S.render.fps==30,f'{S.render.fps} fps, 30 wanted')
say(all(abs(s-1)<1e-4 for s in A.scale) and A.location.length<1e-4,'armature at the origin, scale 1')
lo=np.full(3,1e9); hi=-lo; tris=0
for name,objs in P.items():
    for o in objs:
        me=o.data; tris+=sum(len(p.vertices)-2 for p in me.polygons); co=np.empty(len(me.vertices)*3); me.vertices.foreach_get('co',co); co=(np.array(o.matrix_world)@np.c_[co.reshape(-1,3),np.ones(len(me.vertices))].T).T[:,:3]; lo=np.minimum(lo,co.min(0)); hi=np.maximum(hi,co.max(0))
        gi={g.index for g in o.vertex_groups if g.name in bones}; n=[sum(1 for g in v.groups if g.group in gi and g.weight>1e-4) for v in me.vertices]
        say(o.name not in bones,f'{o.name}: not named like a bone (FBX would rename the bone)'); say(min(n)>0,f'{o.name}: every vertex has a bone ({sum(x==0 for x in n)} without)'); say(max(n)<=4,f'{o.name}: up to 4 bones a vertex (max {max(n)})')
        say(any(m.type=='ARMATURE' and m.object is A for m in o.modifiers),f'{o.name}: armature modifier'); say(not [m for m in o.modifiers if m.type!='ARMATURE'],f'{o.name}: other modifiers applied (the export ignores them)'); say(bool(me.uv_layers),f'{o.name}: UV'); say(max(abs(s-1) for s in o.scale)<1e-4,f'{o.name}: scale applied')
print('## size',(hi-lo).round(1),'from',lo.round(1),'to',hi.round(1),'tris',tris); say(tris<=J.get('budget',175000),f"{tris} tris, budget {J.get('budget',175000)}")
have=clips(J); say(len(have)==len(J['clips']),'clips missing: '+(', '.join(sorted(set(J['clips'])-set(have))) or 'none'))
extra=[a.name for a in bpy.data.actions if a.name.startswith(f"A_{J['name']}_") and a not in have.values()]; print('## actions not in the json:',extra or 'none')
C=mirrored(J['colliders']); say(len(C)>=5,f'{len(C)} collider bones, 5 or more wanted'); say(set(C)<=bones,f'collider bones exist {sorted(set(C)-bones)}')
size=float((hi-lo).max())/2
for b,L in C.items():
    for p,q,r in L: e=(np.abs(np.subtract(q,p))/2+r).max(); e<.75*size or say(False,f'{b}: a shape as big as the body')
for w in J.get('weak_spots',[]): say(w['bone'] in bones,f"weak spot bone {w['bone']}")
sys.exit(bool(bad))
