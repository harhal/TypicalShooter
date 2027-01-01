GLOW=(255,20,20)
def kind(q):
    n=q.o.name; u=q.size.max()
    if n=='SM_Enforcer_Head' or 'ElectricArc' in n: return 'skip'
    if n=='Enforcer_Shirt' and q.tris>9000: return 'shirt'
    if n=='Enforcer_Trousers' and q.tris>9000: return 'trousers'
    if n=='Enforcer_Vest' and q.tris>15000: return 'vest'
    return 'hard'
nm=lambda *a:(lambda q:q.o.name.split('Enforcer_')[-1] in a)
AR=lambda s:[(['upperarm_'+s,'upperarm_twist_01_'+s,'upperarm_twist_02_'+s],.075,14)]
SP=['spine_05','spine_04','spine_03','spine_02','spine_01','pelvis']
CLOTH=dict(
 shirt=dict(chains=AR('l')+AR('r')+[(SP,.05,4)],hold=lambda q:nm('Vest','Collar','Arm','Trousers')(q) or (q.o.name=='Enforcer_Shirt' and q.tris<9000),near=(.4,2.2)),
 trousers=dict(chains=[(['thigh_'+s,'thigh_twist_01_'+s,'thigh_twist_02_'+s],.055,10) for s in 'lr'],hold=lambda q:nm('Belt','ThighPlate','Knee','Vest','Shin')(q) or (q.o.name=='Enforcer_Trousers' and q.tris<9000),near=(.5,2.6),inset=.8),
 vest=dict(chains=[(SP,.022,2)],hold=lambda q:nm('Belt','Badge','Tie','Collar')(q) or (q.o.name=='Enforcer_Vest' and q.tris<9000),near=(.4,2.2),thin=True,inset=.35,bend=9.,edge=(.8,3.)))
TONES={'shirt':(.72,.60,.46)}
CALM=5

HEADPARTS=('Enforcer_Helmet','Enforcer_Horns')
def EXPORT(objs): return {'SKM_Enforcer':([o for o in objs if not o.name.startswith('SM_') and o.name not in HEADPARTS],True)}

HIDE=lambda q:q.name.startswith('SM_')
