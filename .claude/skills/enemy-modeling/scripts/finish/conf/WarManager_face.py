def both(g,**k): return {f'{g}/{s}-{g[:-1] if g=="eyes" else g}-{a.replace("_","-")}':v for s in 'lr' for a,v in k.items()}
U='expression/units/caucasian/'
MACRO=dict(gender=1.0,age=.36,muscle=.55,weight=.36,height=.6,proportions=.8,african=0.0,asian=0.0,caucasian=1.0)
TARGETS={'head/head-rectangular':.25,'head/head-invertedtriangular':.35,'head/head-scale-vert-incr':.25,'head/head-scale-horiz-decr':.2,'chin/chin-width-incr':.1,'chin/chin-prominent-incr':.75,'chin/chin-bones-incr':.35,'chin/chin-height-incr':.25,'nose/nose-scale-horiz-decr':.35,'nose/nose-volume-decr':.45,'nose/nose-point-up':.45,'nose/nose-width1-decr':.2,'nose/nose-width2-decr':.25,'nose/nose-width3-decr':.45,'nose/nose-flaring-decr':.5,'nose/nose-point-width-decr':.4,
 U+'mouth-corner-puller':.42,U+'mouth-retraction':.45,'mouth/mouth-scale-horiz-incr':.8,'mouth/mouth-angles-up':.65,'mouth/mouth-upperlip-volume-decr':1.0,'mouth/mouth-lowerlip-volume-decr':.9,'mouth/mouth-upperlip-height-decr':.9,'mouth/mouth-lowerlip-height-decr':.8,'mouth/mouth-cupidsbow-decr':.9,
 **both('cheek',bones_incr=.5,volume_decr=.4),U+'eye-left-closure':.7,U+'eye-right-closure':.7,**both('eyes',bag_decr=.8),'eyebrows/eyebrows-trans-forward':.2,'eyebrows/eyebrows-trans-down':.2}
import numpy as np
OBJ='WarManager_Demon'; S=95.; TOP=142.2; DY=23.1; SX=1.18; TRIS=17000
NECK=dict(z0=120.5,z1=105.2,cut=.268,prof=[(105,5.7,24.0),(109,5.2,23.6),(114,4.7,22.3),(118,4.7,21.0),(121,5.0,20.2)])
drop=lambda q:q.tris==18000
def keep(c): return (abs(c[:,0])>7.3)&(c[:,1]>16)&(c[:,2]>125) # the elf ears stay
SKIN=(163,134,162)
def paint(F):
    F.base(SKIN)
    F.mouth((44,18,34),.17,ext=[(1.0,.55),(1.55,1.25)],w1=.05)
    F.stroke([(.5,-1.55),(0,-1.75),(-.5,-1.55)],.10,(96,70,96),rel='mouth')  # the dip under the lower lip
    for s in(1,-1):
        F.brow(s,[(1.2,3.75),(3.2,4.75),(5.0,4.85),(6.4,4.2)],[.30,.50,.38,.08],(38,24,34))

DENS={'Demon':1.0,'Jacket':.8,'Chair':.42,'Cup':.6,'Tablet':.75}
