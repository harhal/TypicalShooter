import numpy as np
SRC='HumanResources'; GLOW=(255,0,180); HEAD=(0,0,168); TINT=(5.4,7.6,9.6)
B=lambda q:q.bone
def kind(q):
    n=q.o.name; a=q.o.data.attributes.get('Face'); f=a.data[int(q.verts[0])].value if a else 0
    if f: return 'face' if f==1 else 'eye'
    if n.endswith('Coat'): return 'coat' if q.tris==19388 else 'sleeves' if q.tris==5184 else 'hard'
    if n.endswith('Megaphone'): return 'hard'
    if q.tris==14000: return 'pants'
    if q.tris==10000: return 'top'
    if q.tris in(7798,1056): return 'skin'
    if q.bone=='head' and q.tris in(12900,): return 'hair'
    if q.bone=='head' and q.tris==9024: return 'bun'
    if q.bone=='head' and q.tris in(500,660,304): return 'lock'
    return 'hard'
REMOVE=('hair','bun','lock')
arm=lambda s:([f'upperarm_{s}',f'lowerarm_{s}'],.075,14)
CLOTH=dict(
 sleeves=dict(chains=[arm('l'),arm('r')],hold=lambda q:q.tris==19388,near=(.5,2.4),thin=True,inset=.9),
 coat=dict(chains=[(['spine_02','spine_01','pelvis'],.045,4)]+[([f'coat_{s}_{k}_01',f'coat_{s}_{k}_02'],.05,6) for s in 'lr' for k in 'fsb'],hold=lambda q:q.tris in(2596,1704,416,356,5184),near=(.5,2.6),thin=True,inset=.7),
 top=dict(chains=[(['spine_02','spine_01','pelvis'],.045,3)],hold=lambda q:q.tris in(14000,896) or (q.tris==960 and q.bone=='spine_01'),near=(.5,2.6),inset=.5),
 pants=dict(chains=[([f'thigh_{s}',f'calf_{s}'],.028,6) for s in 'lr'],hold=lambda q:q.tris in(2880,876) or (q.tris==960 and q.bone=='spine_01'),near=(.5,2.6),inset=.4,bend=5.))
TONES={'coat':(.70,.58,.42),'sleeves':(.70,.58,.42)}
BUN=np.array([0,13.2,168.2])
def HAIR(h):
    if h['kind']=='hair': return dict(flow=lambda p,n:BUN+np.array([0,-3,0])-p,back=.45,sink=.4,layers=[dict(n=150,gap=.9,len=6.5,wid=1.9,lift=.08,cols=[1,2],rows=6,wave=.02,roll=.1),dict(n=90,gap=1.3,len=10,wid=2.4,lift=.35,cols=[1,2,3],rows=8,wave=.04,roll=.2)])
    if h['kind']=='bun': return dict(flow=lambda p,n:np.cross(np.array([.25,.85,.45]),p-BUN),back=.5,sink=.4,layers=[dict(n=70,gap=1.1,len=8,wid=2.3,lift=.12,cols=[1,2],rows=8,wave=.03,roll=.1),dict(n=46,gap=1.7,len=13,wid=2.7,lift=.55,cols=[1,2,3],rows=11,wave=.08,roll=.3)])
    return dict(n=3,wid=2.8,spread=.7,rows=16 if h['tris']!=304 else 12,cols=[2,3,4,5])
def overlay(stroke): # lashes and pupils behind the lenses
    v=lambda q:q['tris'] in(1296,556) and q['bone']=='head'; d=(.22,.12,.18)
    for s in(1,-1):
        stroke(v,[(s*1.6,167.95),(s*2.7,168.1),(s*3.9,168.0),(s*5.4,168.9)],[.05,.16,.2,.04],d); stroke(v,[(s*3.0,167.6),(s*3.0,167.3)],[.42,.40],(.35,.2,.3)); stroke(v,[(s*2.0,166.75),(s*3.1,166.6),(s*4.2,167.0)],[.03,.07,.03],d)

MEDIAN=3
MERGE={'coat':.15,'sleeves':.15,'pants':.12}

def EXPORT(objs): return {'SKM_'+o.name:([o],o.parent is not None or any(m.type=='ARMATURE' for m in o.modifiers)) for o in objs}

del overlay # the eyes look over the glasses
