"""blender -b X.blend --python new/clips.py -- enemy.json : what is wrong with the clips, measured on the skinned mesh.
Per clip: lowest point, half width, biggest jump of a vertex in a frame, gap of a loop, distance of the ends from Idle."""
import bpy,sys,os,numpy as np
sys.dont_write_bytecode=True; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from enemy import *
J=load(args()[0]); A=armature(J); show_all(); O=[o for L in parts(J).values() for o in L]; S=bpy.context.scene; have=clips(J); bad=0; r=A.data.bones[0].name
def verts(f):
    S.frame_set(f); dg=bpy.context.evaluated_depsgraph_get(); q=[]
    for o in O: m=o.evaluated_get(dg).data; a=np.empty(len(m.vertices)*3,np.float32); m.vertices.foreach_get('co',a); q.append(a.reshape(-1,3)[::3])
    return np.vstack(q)
play(A,have['Idle']) if 'Idle' in have else rest(A); idle=verts(0); far=lambda a,b:float(np.linalg.norm(a-b,axis=1).max())
for c,act in have.items():
    k=J['clips'][c]; play(A,act); a,b=[int(round(x)) for x in act.frame_range]; q=verts(a); first=q; lo=q[:,2].min(); w=0; j=[]; root=[]
    for f in range(a,b+1):
        v=verts(f); lo=min(lo,v[:,2].min()); w=max(w,abs(v[:,0]).max()); j.append(far(v,q)); q=v; root.append(A.pose.bones[r].matrix.translation.copy())
    P=[]
    if a!=0: P.append(f'starts at {a}, not 0')
    if 'frames' in k and b!=k['frames']: P.append(f"{b} frames, {k['frames']} wanted by the ability")
    if k.get('loop') and far(first,q)>.3: P.append(f'loop gap {far(first,q):.1f} cm')
    if k.get('from_idle') and far(first,idle)>1: P.append(f'starts {far(first,idle):.1f} cm from Idle')
    if k.get('to_idle') and far(q,idle)>1: P.append(f'ends {far(q,idle):.1f} cm from Idle')
    if max((x-root[0]).length for x in root)>.5: P.append('root moves')
    if lo<k.get('floor',-1.5): P.append(f'{lo:.1f} cm under the floor')
    if max(j)>k.get('jump',35): P.append(f'jump {max(j):.0f} cm at frame {a+int(np.argmax(j))}')
    bad+=bool(P); print('##','FAIL' if P else 'ok  ',c,f'{b-a} frames, low {lo:.1f}, half width {w:.0f}, jump {max(j):.1f}','; '.join(P))
sys.exit(bool(bad))
