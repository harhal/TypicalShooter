import bpy,math
from mathutils import Vector as V,Matrix as M
R=math.radians
def P(n): return bpy.data.objects['P_'+n]
def ang(d): return math.atan2(d[1],d[0]) # in (y,z)
def reset():
    for o in bpy.data.objects:
        if o.name.startswith('P_'):
            if 'rest' not in o: o['rest']=list(o.location)
            o.location=o['rest']; o.rotation_euler=(0,0,0)
def mouth(k): # closed | open | vacuum
    yaw,sep={'closed':(0,0),'open':(17,0),'vacuum':(25,4.2)}[k]
    for s,t in((1,'l'),(-1,'r')):
        P('cheek_'+t).rotation_euler.z=R(yaw*s); P('auger_'+t).location.x=P('auger_'+t)['rest'][0]+sep*s
def leg(names,pts,tg,t,ks=(1,1,1)):
    """tg: absolute target directions in (y,z) degrees; ks: how far each joint has gone, 0..1"""
    acc=0
    for n,d0,a,k in zip(names,pts,tg,ks):
        r=((R(a)-d0+math.pi)%(2*math.pi)-math.pi)*k
        P(n+t).rotation_euler.x=r-acc; acc=r
SH,EL,WR=(-8,52),(-15.5,34),(-34,9.5); HP,KN,AN=(33,49),(49.5,31.5),(51.5,9.5)
d=lambda a,b:(b[0]-a[0],b[1]-a[1])
FR=[ang(d(SH,EL)),ang(d(EL,WR)),0]; HR=[ang(d(HP,KN)),ang(d(KN,AN)),0]
# folded targets in body coordinates, floor = 41
F_EL,F_WR=(9.9,46.1),(-20.5,50.5); F_KN,F_AN=(12.8,61.3),(31.9,50.5)
dg=lambda a,b:math.degrees(ang(d(a,b)))
FOLD=dict(f=(dg(SH,F_EL),dg(F_EL,F_WR),0),h=(dg(HP,F_KN),dg(F_KN,F_AN),150),head=-12,hy=.8,hz=1,drop=-40.9,plate=-74)
def sm(t,a,b): x=min(1,max(0,(t-a)/(b-a))); return x*x*(3-2*x)
def fold(m='closed',t=1,drop=None,**k):
    """t: 0 stands, 1 folded. Order: plates and heels first, legs next, rear paws last."""
    c={**FOLD,**k}; reset(); mouth(m)
    a,l,f,b=sm(t,0,.35),sm(t,.4,1),sm(t,.28,.66),sm(t,.05,.65); P('body').location.z+=c['drop']*l if drop is None else drop
    P('head').rotation_euler.x=R(c['head'])*a; P('head').location.y+=c['hy']*a; P('head').location.z+=c['hz']*a
    for s,q in((1,'l'),(-1,'r')):
        P('plate_'+q).rotation_euler.x=R(c['plate'])*a
        for h in 'fb': P(f'heel_{h}_{q}').rotation_euler.x=R(-112)*a; P(f'heel_{h}_{q}').location.y-=1.6*a
        leg(['upperarm_','lowerarm_','paw_f_'],FR,c['f'],q,(l,l,1)); leg(['thigh_','calf_','paw_b_'],HR,c['h'],q,(b,b,f))
def spin(a): # degrees; both turn inwards at the front, so they pull into the throat
    for s,t in((1,'l'),(-1,'r')): P('roller_'+t).rotation_euler.z=-R(a)*s
    for s,t in((1,'up'),(-1,'low')): P('grinder_'+t).rotation_euler.x=R(a)*s
