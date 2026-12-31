import numpy as np
SRC='WarManager'; GLOW=(242,255,0)
MAIN='WarManager_Demon'
def kind(q):
    n=q.o.name
    if 'Screen' in n: return 'skip'
    if n.endswith('Jacket') and q.tris>8000: return 'jacket'
    if n!=MAIN: return 'hard'
    f=q.o.data.attributes.get('Face')
    if f and f.data[int(q.verts[0])].value: return 'face' if f.data[int(q.verts[0])].value==1 else 'eye'
    if q.bone in('ear_l','ear_r'): return 'skin'
    if q.tris==12000: return 'shirt'
    if q.tris==15000: return 'trousers'
    if q.tris==9500: return 'vest'
    if q.tris==7998: return 'hair'
    if q.tris==396 and q.bone=='head': return 'brow'
    if q.tris in(18000,6300): return 'skin'
    return 'hard'
arm=lambda s:([f'upperarm_{s}',f'lowerarm_{s}'],.075,14)
leg=lambda s:([f'thigh_{s}',f'calf_{s}'],.055,12)
CLOTH=dict(
 shirt=dict(chains=[arm('l'),arm('r'),(['spine_02','spine_01','pelvis'],.05,3)],hold=lambda q:q.tris in(684,632,9500,6300) ,near=(.5,2.6)),
 trousers=dict(chains=[leg('l'),leg('r')],hold=lambda q:q.tris in(1280,516,5200,9500),near=(.6,3.),inset=.9),
 vest=dict(chains=[(['spine_02','spine_01','pelvis'],.022,2)],hold=lambda q:q.tris in(1604,1280,452,696,360),near=(.4,2.2),inset=.35,bend=9.,edge=(.8,3.)),
)
MERGE={'trousers':.12}; COLORS={'trousers':3}; MEDIAN=3
TONES={'shirt':(.72,.60,.46)}
HEAD=(0,17,134); TINT=(6.6,10.0,13.0)
def HAIR(h):
    if h['kind']=='brow': return None
    if 0: return dict(n=2,wid=2.6,cols=[7,2],roll=.15,spread=.4,root=lambda p:abs(p[0]),rows=6,back=0)
    return dict(flow=lambda p,n:(p[0]*.02,1,-.25-.05*max(p[1]-24,0)),back=.4,sink=.3,where=lambda p,n:n[2]>-.75,layers=[
        dict(n=170,gap=.9,len=5.5,wid=1.7,lift=.10,cols=[1,2],rows=5),dict(n=130,gap=1.1,len=8.5,wid=2.0,lift=.35,cols=[2,3,4,5],rows=7,wave=.18),dict(n=36,gap=1.7,len=9.,wid=1.2,lift=.6,flick=.5,cols=[3,5,6],rows=7,roll=.6,wave=.3)])

def overlay(stroke): # the laughing eyes behind the visor
    v=lambda q:q['tris']==2336; d=(.30,.22,.20)
    for s in(1,-1):
        stroke(v,[(s*1.7,130.6),(s*2.6,131.5),(s*3.9,131.75),(s*5.2,130.9),(s*5.9,130.1)],[.06,.2,.26,.2,.05],d); stroke(v,[(s*2.1,129.5),(s*3.7,129.9),(s*5.2,129.3)],[.04,.09,.04],d)
        stroke(v,[(s*7.35,134.4),(s*7.0,131),(s*6.6,128)],[.07,.07,.07],(.45,.38,.3))
CLOTH['jacket']=dict(chains=[(['jacket_01','jacket_02'],.05,4)],hold=lambda q:False,near=(.4,2.),thin=True,inset=.4)

DENS={'Chair':.45,'Cup':.6,'Tablet':.8,'Jacket':.8}

def EXPORT(objs): return {'SKM_'+o.name:([o],o.parent is not None or any(m.type=='ARMATURE' for m in o.modifiers)) for o in objs}
