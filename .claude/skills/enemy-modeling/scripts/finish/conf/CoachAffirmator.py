import numpy as np
SRC='CoachAffirmator'; GLOW=(77,255,0); HEAD=(0,0,146); TINT=(1.0,.88,1.7)
def kind(q):
    if not q.o.name.endswith('Demon'): return 'hard'
    t=q.tris
    if t==21994: return 'robe'
    if t==8188: return 'sleeves'
    if t in(16108,8268,1036): return 'skin'
    if t in(2932,1212) and q.bone=='head': return 'hair'
    if t==800 and q.bone=='head': return 'lock'
    if q.bone in('head','hair_l','hair_r') and t<800 and q.col[:3].mean()<.35 and q.col[3]<.5 and q.col[2]>=q.col[1]: return 'lock'
    return 'hard'

REMOVE=('hair','lock')
CLOTH=dict(
 sleeves=dict(chains=[(['upperarm_'+s,'lowerarm_'+s,'sleeve_01_'+s,'sleeve_02_'+s],.032,3) for s in 'lr'],hold=lambda q:q.tris in(2296,936),near=(.5,2.6),thin=True,inset=.6,bend=6.,limit=1.3),
 robe=dict(chains=[(['spine_02','spine_01','pelvis'],.04,3)]+[(['thigh_'+s],.05,6) for s in 'lr'],hold=lambda q:q.tris in(2080,2296,1316,1312,768,896),near=(.5,2.6),inset=.7))
MERGE={'robe':.12}; MEDIAN=3
TONES={'sleeves':(.70,.12,.02)}
TOP=np.array([0,-.5,154.5]); BUN=np.array([0,-1.,160.])
def HAIR(h):
    if h['kind']=='hair':
        if h['tris']==1212: return dict(flow=lambda p,n:np.cross(np.array([.3,.2,.9]),p-BUN),back=.5,sink=.3,layers=[dict(n=60,gap=1.,len=7,wid=2.0,lift=.2,cols=[1,2,3],rows=7)])
        return dict(flow=lambda p,n:p-TOP-np.array([0,0,3]),back=.4,sink=.3,where=lambda p,n:n[2]>-.8,layers=[dict(n=150,gap=.8,len=7,wid=1.6,lift=.12,cols=[1,2,3],rows=6)])
    t=h['tris']
    return dict(n=3 if t==800 else 2,wid=2.4 if t==800 else 2.5,spread=.8,cols=[2,3,4,5] if t==800 else [1,2,3,4],rows=14 if t==800 else 10,root=(lambda p:-p[2]) if t in(800,468) else None)

DENS={'Platform':.7,'Halo':.6}

MERGE={'robe':.12,'hard':.22}

def EXPORT(objs): return {'SKM_'+o.name:([o],o.parent is not None or any(m.type=='ARMATURE' for m in o.modifiers)) for o in objs}
