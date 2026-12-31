from WarManager_face import both,U
MACRO=dict(gender=0.05,age=.34,muscle=.45,weight=.36,height=.6,proportions=.9,african=0.0,asian=0.0,caucasian=1.0)
TARGETS={'head/head-diamond':.35,'head/head-invertedtriangular':.55,'chin/chin-width-decr':.5,'chin/chin-prominent-incr':.65,'chin/chin-height-incr':.25,'chin/chin-triangle':.45,'nose/nose-scale-horiz-decr':.35,'nose/nose-volume-decr':.45,'nose/nose-point-up':.5,'nose/nose-width1-decr':.2,'nose/nose-width2-decr':.3,'nose/nose-width3-decr':.45,'nose/nose-flaring-decr':.5,'nose/nose-point-width-decr':.45,'nose/nose-curve-concave':.25,
 U+'mouth-corner-puller':.42,U+'mouth-retraction':.25,'mouth/mouth-scale-horiz-incr':.6,'mouth/mouth-angles-up':.6,'mouth/mouth-upperlip-volume-incr':.4,'mouth/mouth-lowerlip-volume-incr':.4,'mouth/mouth-cupidsbow-incr':.7,'mouth/mouth-lowerlip-height-incr':.25,'mouth/mouth-upperlip-height-incr':.4,
 **both('cheek',bones_incr=.8,volume_decr=.6,inner_decr=.15),**both('eyes',scale_incr=.8,bag_decr=.8,corner2_up=1.0,corner1_down=.3),U+'eye-left-closure':.42,U+'eye-right-closure':.42,'eyebrows/eyebrows-angle-up':.6,'eyebrows/eyebrows-trans-up':.5}
OBJ='HumanResources_Demon'; S=100.; TOP=178.6; DY=3.4; SX=1.10; TRIS=17000
NECK=dict(z0=157.5,z1=149.,cut=.262,prof=[(148,5.2,1.6),(152,4.6,1.4),(156,4.3,1.0),(159,4.5,.6)])
drop=lambda q:q.tris==18000 or (q.bone in('neck','head') and q.tris==960) or (q.bone=='head' and q.tris in(804,808,360))
def keep(c): return np.zeros(len(c),bool)
import numpy as np
SKIN=(168,140,168)
def paint(F):
    F.base(SKIN)
    F.lips((58,14,36)); F.mouth((24,6,16),.13,ext=[(.45,.28),(.85,.75)],w1=.05)
    F.eyes_white=(240,232,226); F.iris((235,20,150),.60)
    for s in(1,-1):
        F.lid(s,(120,78,116),.62); F.liner(s,(20,8,16),.17,wing=(1.35,.85))
        F.brow(s,[(1.0,1.75),(2.9,2.95),(4.7,3.1),(6.0,2.3)],[.22,.30,.20,.05],(34,16,30))

DENS={'Demon':1.0,'Coat':.85,'Megaphone':.7}

def move(q):
    if q.bone=='head' and q.tris in(1296,556,272): return lambda p:(0,-.35,-1.75)
    if q.bone=='head' and q.tris==400: return lambda p:(0,-.35*np.clip((3-p[1])/10,0,1),-1.75*np.clip((3-p[1])/10,0,1))
