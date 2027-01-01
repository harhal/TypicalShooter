"""hue.py '#RRGGBB' ['#RRGGBB' ...]: the first is the new accent, the rest are the accents in use and the reserved colours of
Docs/ArtDirection.md. Prints hue distances (the test wants 20 degrees between types) and the linear colour for Look.Accent."""
import sys,colorsys
rgb=lambda h:[int(h.lstrip('#')[i:i+2],16)/255 for i in(0,2,4)]
lin=lambda c:c/12.92 if c<=.04045 else((c+.055)/1.055)**2.4
L=[lin(c) for c in rgb(sys.argv[1])]; H=lambda h:colorsys.rgb_to_hsv(*[lin(c) for c in rgb(h)])[0]*360
print('linear','(R=%.6f,G=%.6f,B=%.6f,A=1.000000)'%tuple(L),'hue %.0f'%H(sys.argv[1])); bad=0
for h in sys.argv[2:]: d=abs(H(h)-H(sys.argv[1])); d=min(d,360-d); bad+=d<20; print(h,'%.0f deg'%d,'TOO CLOSE' if d<20 else 'ok')
sys.exit(bool(bad))
