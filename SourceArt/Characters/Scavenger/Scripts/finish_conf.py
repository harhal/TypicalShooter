GLOW=(255,20,20)
def kind(q): return 'screw' if q.bone.startswith(('roller_','grinder_')) else 'lamp' if q.o.name.endswith('_Lamp') else 'fill' if '_Fill' in q.o.name else 'hard'
KEEPGLOW=('lamp',)
MEDIAN=1
COLORS={'screw':1,'hard':1,'fill':1,'lamp':1}
KDENS={'screw':1.3,'fill':.5,'lamp':.6}
def EXPORT(objs): return {}
# the screws turn: shadows painted in the closed mouth would turn with them, so their paint is flat
TONES={'screw':(-1,-1,-1)}
import sys
if sys.argv[0].endswith('paint.py'): CLOTH={'screw':1}
