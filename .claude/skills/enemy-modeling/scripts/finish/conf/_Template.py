"""How the finish treats the pieces of one enemy. A piece is one welded shell; `run.sh <Enemy> kinds` lists them.
Name the objects of a new enemy by part (X_Shirt, X_Hair...) and sort by q.o.name; triangle counts (q.tris), as in the older
confs, stop matching after every change of the mesh."""
GLOW=(255,20,20)                       # the glow of the type, sRGB 0-255 (hue.py)
def kind(q):                           # q: o object, bone, bones, tris, min, max, col (median RGBA of the old texture, 0-1)
    n=q.o.name
    if n.endswith('Shirt') and q.tris>9000: return 'shirt'
    if n.endswith('Hair'): return 'hair'
    return 'hard'                      # known to paint.py: skin face eye shirt jacket trousers vest; 'skip' is left alone
REMOVE=('hair','brow')                 # volumes that strand cards replace
# CLOTH=dict(shirt=dict(chains=[(['upperarm_l','lowerarm_l'],.075,14)],   # bones root to tip, spare length, twist in degrees
#     hold=lambda q:q.o.name.endswith(('Vest','Belt')),                    # neighbours that pin the cloth
#     near=(.5,2.5),thin=True,inset=.9))                                   # pinned / free distance in cm; thin: two walls
# TINT=(1,1,1); HEAD=(0,0,168)         # hair: multiplier of the dark strand atlas (grey hair 5-13); centre of the head
# def HAIR(h): return dict(n=3,wid=2.6,spread=.8,cols=[2,3,4,5],rows=12)   # a lock; a volume needs flow and layers: HumanResources.py
def EXPORT(objs): return {'SKM_'+o.name:([o],any(m.type=='ARMATURE' for m in o.modifiers)) for o in objs}
