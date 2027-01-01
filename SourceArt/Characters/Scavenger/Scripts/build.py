# DM-PR clay. cm, facing -Y, ground z=0. Side-view pixels -> cm measured on the sheet's ortho panel (handle top = 88).
import bpy,bmesh,math,sys
from mathutils import Vector as V, Matrix as M
R=math.radians
OUT=sys.argv[sys.argv.index('--')+1]
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene; sc.unit_settings.system='METRIC'; sc.unit_settings.scale_length=.01
def mat(n,c,r=.55,m=0,e=0,a=1):
    x=bpy.data.materials.new(n); x.use_nodes=True; b=x.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value=(*c,1); b.inputs['Roughness'].default_value=r; b.inputs['Metallic'].default_value=m
    b.inputs['Alpha'].default_value=a; x.diffuse_color=(*c,a)
    if e: b.inputs['Emission Color'].default_value=(*c,1); b.inputs['Emission Strength'].default_value=e
    if a<1: x.surface_render_method='BLENDED'
    return x
MT={'plate':mat('Plate',(.62,.6,.57)),'dark':mat('Dark',(.13,.13,.14),.5),'mid':mat('Mid',(.27,.27,.28),.5),
 'glow':mat('Glow',(.42,.07,.06),.5,0,.25),'screw':mat('Screw',(.2,.19,.2),.4),'edge':mat('ScrewEdge',(.6,.57,.57),.35),'glass':mat('Glass',(.25,.27,.3),.1,0,0,.13),
 'chrome':mat('FillChrome',(.55,.6,.68),.35,.3,.25),'bone':mat('FillBone',(.85,.78,.62),.7,0,.3),'sulfur':mat('FillSulfur',(.62,.42,.04),.9,0,.3),'lamp':mat('Lamp',(.8,.55,.12),.4)}
# pivots ----------------------------------------------------------------
PV={}
GY,GZ=-41.7,49.8 # the second pair of screws: across the mouth, behind the first
def piv(n,p,par=None):
    o=bpy.data.objects.new('P_'+n,None); o.empty_display_size=2; sc.collection.objects.link(o); PV[n]=(o,V(p))
    if par: o.parent=PV[par][0]; o.location=V(p)-PV[par][1]
    else: o.location=V(p)
    return o
SH=(11.8,-8,52);EL=(19.2,-15.5,34);WR=(19.2,-34,9.5)
HP=(12.7,33,49);KN=(20,49.5,31.5);AN=(20.4,51.5,9.5)
piv('body',(0,10,55)); piv('head',(0,-21,67),'body')
for s,t in((1,'l'),(-1,'r')):
    m=lambda p:(p[0]*s,p[1],p[2])
    piv('cheek_'+t,(12.5*s,-31,62),'head'); piv('auger_'+t,(3.3*s,-50.6,48),'head'); piv('roller_'+t,(3.3*s,-50.6,48),'auger_'+t)
    piv('grinder_'+('up' if s>0 else 'low'),(0,GY,GZ+3.3*s),'head')
    piv('plate_'+t,(19.5*s,4,62),'body')
    piv('upperarm_'+t,m(SH),'body');piv('lowerarm_'+t,m(EL),'upperarm_'+t);piv('paw_f_'+t,m(WR),'lowerarm_'+t)
    piv('heel_f_'+t,(WR[0]*s,WR[1]+2,WR[2]-4),'paw_f_'+t)
    piv('thigh_'+t,m(HP),'body');piv('calf_'+t,m(KN),'thigh_'+t);piv('paw_b_'+t,m(AN),'calf_'+t); piv('heel_b_'+t,(AN[0]*s,AN[1]+2,AN[2]-4),'paw_b_'+t)
CNT={}
def obj(bm,name,bone,mt,bev=.35,seg=2,smooth=True):
    bmesh.ops.remove_doubles(bm,verts=bm.verts,dist=1e-4); bmesh.ops.recalc_face_normals(bm,faces=bm.faces)
    me=bpy.data.meshes.new(name); bm.to_mesh(me); bm.free(); CNT[name]=CNT.get(name,0)+1
    o=bpy.data.objects.new(f'{name}_{CNT[name]:02d}',me); sc.collection.objects.link(o)
    me.materials.append(MT[mt]); o.parent=PV[bone][0]; o.matrix_parent_inverse=M.Translation(-PV[bone][1]); o['bone']=bone
    if smooth:
        for p in me.polygons:p.use_smooth=True
    if bev:
        b=o.modifiers.new('b','BEVEL');b.width=bev;b.segments=seg;b.limit_method='ANGLE';b.angle_limit=R(28);b.harden_normals=True;b.use_clamp_overlap=True
    return o
def skin(rings,cap=True):
    bm=bmesh.new(); vs=[[bm.verts.new(p) for p in r] for r in rings]; n=len(rings[0])
    for a,b in zip(vs,vs[1:]):
        for i in range(n): bm.faces.new((a[i],a[(i+1)%n],b[(i+1)%n],b[i]))
    if cap: bm.faces.new(vs[0][::-1]);bm.faces.new(vs[-1])
    return bm
def plate(name,bone,mt,poly,x0,x1,s=1,sh=None,bev=.5):
    """side-profile plate; sh(y,z) shifts x"""
    f=sh or(lambda y,z:0)
    return obj(skin([[V((s*(x+f(y,z)),y,z)) for y,z in poly] for x in(x0,x1)]),name,bone,mt,bev)
def box(name,bone,mt,c,d,rot=(0,0,0),bev=.4,taper=1):
    from mathutils import Euler
    Q=Euler([R(a) for a in rot]).to_matrix(); h=[v/2 for v in d]
    rs=[[V(c)+Q@V((x*h[0]*k,y*h[1]*k,z)) for x,y in((-1,-1),(1,-1),(1,1),(-1,1))] for z,k in((-h[2],1),(h[2],taper))]
    return obj(skin(rs),name,bone,mt,bev)
def frame(d):
    d=V(d).normalized(); u=V((1,0,0)) if abs(d.x)<.9 else V((0,0,1)); w=d.cross(u).normalized(); u=w.cross(d); return u,w,d
def lathe(name,bone,mt,c,ax,prof,n=32,bev=0):
    u,w,d=frame(ax); c=V(c)
    return obj(skin([[c+d*t+(u*math.cos(2*math.pi*i/n)+w*math.sin(2*math.pi*i/n))*r for i in range(n)] for t,r in prof]),name,bone,mt,bev)
def disc(name,bone,mt,c,ax,r,h,b=.4,n=32): return lathe(name,bone,mt,c,ax,[(-h/2,r-b),(-h/2+b,r),(h/2-b,r),(h/2,r-b)],n)
def oct_(a,b,k=.38): return[(a,-b*(1-2*k)),(a,b*(1-2*k)),(a*(1-k),b),(-a*(1-k),b),(-a,b*(1-2*k)),(-a,-b*(1-2*k)),(-a*(1-k),-b),(a*(1-k),-b)]
def limb(name,bone,mt,p,q,secs,bev=.45,k=.38):
    """secs: t, half width, half depth, offset along depth"""
    p,q=V(p),V(q);u,w,d=frame(q-p);L=(q-p).length
    return obj(skin([[p+d*(t*L)+u*x+w*(y+o) for x,y in oct_(a,b,k)] for t,a,b,o in secs]),name,bone,mt,bev)
def tube(name,bone,mt,pts,rad,n=12,sq=None):
    pts=[V(p) for p in pts]; rs=[]
    rad=rad if isinstance(rad,(list,tuple)) else[rad]*len(pts)
    pu=None
    for i,p in enumerate(pts):
        d=(pts[min(i+1,len(pts)-1)]-pts[max(i-1,0)]).normalized()
        if pu is None: pu=frame(d)[0]
        u=(pu-d*pu.dot(d)).normalized(); w=d.cross(u); pu=u; r=rad[i]; kx=sq or 1
        rs.append([p+u*math.cos(2*math.pi*j/n)*r*kx+w*math.sin(2*math.pi*j/n)*r for j in range(n)])
    return obj(skin(rs),name,bone,mt,0)
def arc(a,b,c,n=6): # quadratic fillet
    a,b,c=V(a),V(b),V(c); return[a*(1-t)**2+b*2*t*(1-t)+c*t*t for t in[i/n for i in range(n+1)]]
def slot(bone,c,d,rot=(0,0,0),s=1):
    c=(c[0]*s,c[1],c[2]); rot=(rot[0],rot[1]*s,rot[2]*s)
    box('Frame',bone,'dark',c,d,rot,.35)
    k=min(d); i=list(d).index(k); g=[v-1.1 if j!=i else v+.35 for j,v in enumerate(d)]
    box('Light',bone,'glow',c,g,rot,.12)

def bolt(bone,c,ax,rad=.42,h=.28,mt='mid'):
    a=V(ax).normalized(); return lathe('Bolt',bone,mt,c,a,[(-.15,rad),(h*.6,rad),(h,rad*.72)],6)
def bolts(bone,c,ax,R0,n,rad=.3,ph=0):
    u,w,d=frame(ax)
    for i in range(n):
        q=2*math.pi*i/n+ph; bolt(bone,V(c)+u*math.cos(q)*R0+w*math.sin(q)*R0,ax,rad,.2)
def inset(P,k):
    """polygon moved inwards by k (mitred)"""
    P=[V((a,b)) for a,b in P]; ar=sum(P[i].x*P[(i+1)%len(P)].y-P[(i+1)%len(P)].x*P[i].y for i in range(len(P))); sg=1 if ar>0 else -1; o=[]
    for i,p in enumerate(P):
        a=(p-P[i-1]).normalized(); b=(P[(i+1)%len(P)]-p).normalized(); na=V((-a.y,a.x))*sg; nb=V((-b.y,b.x))*sg; m=(na+nb); o.append(p+m*(k/max(.35,(1+na.dot(nb)))))
    return[(p.x,p.y) for p in o]
def clip(P,c,n):
    """part of the polygon on the side n of the line through c"""
    c,n=V(c),V(n).normalized(); P=[V(p) for p in P]; o=[]
    for a,b in zip(P,P[1:]+P[:1]):
        da,db=(a-c).dot(n),(b-c).dot(n)
        if da>=0:o.append(a)
        if da*db<0:o.append(a+(b-a)*(da/(da-db)))
    return[(p.x,p.y) for p in o]
def panels(name,bone,mt,P,x,s,sh,cuts,k=.9,gap=.28,h=.4,bo=True):
    """raised panels on a plate, split by lines: the gaps are the panel lines"""
    parts=[P]
    for c,n in cuts:
        n=V(n).normalized(); nx=[]
        for q in parts:
            for sg in(1,-1):
                z=clip(q,(c[0]+n.x*gap*sg,c[1]+n.y*gap*sg),n*sg)
                if len(z)>2:nx.append(z)
        parts=nx
    for q in parts:
        q=inset(q,k*.5); plate(name,bone,mt,q,x-.2,x+h,s,sh,.22)
        if bo:
            g=inset(q,1.0); 
            for p in g[::2]: bolt(bone,((x+h+(sh(*p) if sh else 0))*s,p[0],p[1]),(s,0,0),.34,.22)
def rlathe(name,bone,mt,c,ax,prof,n=32,bev=0):
    u,w,d=frame(ax); c=V(c); bm=bmesh.new(); R_=[[bm.verts.new(c+d*t+(u*math.cos(2*math.pi*i/n)+w*math.sin(2*math.pi*i/n))*q) for i in range(n)] for t,q in prof]
    for a,b in zip(R_,R_[1:]+R_[:1]):
        for i in range(n): bm.faces.new((a[i],a[(i+1)%n],b[(i+1)%n],b[i]))
    return obj(bm,name,bone,mt,bev)
def vent(bone,c,d,n,axis,rot=(0,0,0),mt='dark'):
    """a row of slats along axis (1 = y, 2 = z) in a box of size d"""
    from mathutils import Euler
    Q=Euler([R(a) for a in rot]).to_matrix(); e=list(d); st=d[axis]/n; e[axis]=st*.55
    for i in range(n):
        o=V((0,0,0)); o[axis]=-d[axis]/2+st*(i+.5); box('Vent',bone,mt,V(c)+Q@o,e,rot,.1)
def piston(bone,a,b,rad=.95):
    a,b=V(a),V(b); m=a.lerp(b,.58); d=b-a
    lathe('PistonBody',bone,'dark',a,d,[(0,rad*.8),(.3,rad),((m-a).length-.3,rad),((m-a).length,rad*.8)],14); lathe('PistonRod',bone,'chromeM',m,d,[(-.3,rad*.5),((b-m).length,rad*.5)],12)
    for p in(a,b): disc('PistonEye',bone,'mid',p,(1,0,0),rad*1.15,rad*1.9,.2,16)
MT['chromeM']=mat('Steel',(.5,.5,.52),.3,.7)
# ---------------------------------------------------------------- chassis
def ring_y(y,zc,a,b,k=.36): return[V((x,y,zc+z)) for x,z in oct_(a,b,k)]
obj(skin([ring_y(*r) for r in((-17,58,7,6),(-11,55,8.3,11),(0,53,8.4,12),(13,53,8.4,12),(26,55,8.4,10.5),(39,58.5,7.6,6))]),'Chassis','body','dark',.8)
obj(skin([ring_y(*q) for q in((-9,53,8.2,9),(-17,53,7.6,8),(-21,54,5.6,5.5))]),'Chest','body','mid',.8)
for y in(-4,4,12): box('BellyRib','body','mid',(0,y,42.2),(12,5.6,2.2),bev=.5)
box('Spine','body','mid',(0,13,63.6),(16.8,50,3.6),bev=.9)
for s in(1,-1):
    box('SidePod','body','mid',(8.0*s,21,49.5),(1.0,10,7),bev=.3); box('Light','body','glow',(8.5*s,21,49.5),(.3,6,3),bev=.1)
    plate('SideRail','body','plate',[(9,65.2),(8,67.6),(11,68.8),(35,68.8),(37.5,66.8),(36,65.2)],14.6,16.6,s,None,.5)
    tube('Hose','body','dark',[(6.5*s,-9,48),(8*s,-15,49),(8*s,-20,54),(7*s,-22,61)],1.25)
    tube('Hose','body','dark',[(6*s,-10,45),(7*s,-17,46),(6.5*s,-22,52),(5*s,-23,60)],1.0)
# ---------------------------------------------------------------- tank (separate mesh in the game): 4 cells, windows on the sides, the shoulders and the top
TW,TB,TT=14.5,65.5,79.5
SEC=[(TW,TB+2),(TW,TT-5.5),(TW-5.5,TT),(-TW+5.5,TT),(-TW,TT-5.5),(-TW,TB+2),(-TW+2,TB),(TW-2,TB)]
def hoop(y0,y1,g,mt,name,bone='body',bev=.45): 
    cz=(TT+TB)/2
    return obj(skin([[V((x+g*(1 if x>0 else -1),y,z+(g if z>cz else -g*.4))) for x,z in SEC] for y in(y0,y1)]),name,bone,mt,bev)
Y0,Y1=-4.,31.; CL=(Y1-Y0)/4
hoop(-11,-8,-1.6,'dark','TankCap'); hoop(-8.3,Y0,.3,'mid','TankFrame',bev=.7); hoop(Y1,36,.3,'mid','TankFrame',bev=.7); hoop(36,41,-1.2,'dark','TankCap',bev=.9)
for i in range(1,4): # hoop ribs between the cells: an open band, the bulkhead is thin
    y=Y0+CL*i; cz=(TT+TB)/2; L=[]
    for yy,g in((y-.7,.3),(y+.7,.3),(y+.7,-1.3),(y-.7,-1.3)): L.append([V((x+g*(1 if x>0 else -1),yy,z+(g if z>cz else -g))) for x,z in SEC])
    bm=bmesh.new(); vs=[[bm.verts.new(p) for p in l] for l in L]
    for a,b in zip(vs,vs[1:]+vs[:1]):
        for k in range(8): bm.faces.new((a[k],a[(k+1)%8],b[(k+1)%8],b[k]))
    obj(bm,'TankRib','body','mid',.25); hoop(y-.1,y+.1,-1.2,'glass','TankWall',bev=0)
g=hoop(Y0-.2,Y1+.2,-.5,'glass','TankGlass',bev=0)
box('TankFloor','body','dark',(0,13.5,66.6),(25,36,1.4),bev=.2)
box('TankTopRail','body','mid',(0,13.5,79.4),(7.6,36,1.6),bev=.5)
for s in(1,-1):
    box('TankSill','body','mid',(14.3*s,13.5,66.6),(2,36,3),bev=.5)
    slot('body',(14.6,-6.1,72),(1.2,2.6,7.5),s=s); slot('body',(14.6,33.5,72),(1.2,3.2,7.5),s=s)
    # second grip: a bar on both sides at the lower rear edge, 4.2 cm of finger room
    tube('SideGrip','body','dark',arc((14*s,24,66.5),(20.2*s,24,66.5),(20.2*s,27,66.5))+arc((20.2*s,37,66.5),(20.2*s,40,66.5),(13.5*s,40,66.5)),1.35)
# contents, demo fill: chrome, bone, sulfur, empty
import random; random.seed(4)
def chunk(cell,mt,kind):
    for _ in range(34 if kind!='bone' else 20):
        y=Y0+CL*(cell+.5)+random.uniform(-2.7,2.7); x=random.uniform(-10.5,10.5); z=68.7+random.random()*(6.6 if abs(x)>7 else 8)
        q=[random.uniform(0,180) for _ in range(3)]
        if kind=='shard': box('Fill','body',mt,(x,y,z),(random.uniform(2,4.6),random.uniform(1,2),random.uniform(.6,1.2)),q,.1)
        elif kind=='bone':
            d=V((1,random.uniform(-.35,.35),random.uniform(-.5,.5))).normalized()*2.3; c=V((x*.8,y,z))
            lathe('Fill','body',mt,c,d,[(-2.9,.3),(-2.5,1.05),(-1.7,.95),(-1.1,.5),(1.1,.5),(1.7,.95),(2.5,1.05),(2.9,.3)],10)
        else:
            bm=bmesh.new(); bmesh.ops.create_icosphere(bm,subdivisions=1,radius=random.uniform(1.2,2))
            for v in bm.verts: v.co=v.co*random.uniform(.8,1.15)+V((x,y,z))
            obj(bm,'Fill','body',mt,0,smooth=False)
chunk(0,'chrome','shard');chunk(1,'bone','bone');chunk(2,'sulfur','lump')
# handle
HA=arc((0,-9.5,79),(0,-12.5,86.3),(0,-6,86.3))+arc((0,11,86.3),(0,17.5,86.3),(0,15.5,79))
tube('Handle','body','mid',HA,1.7,16,1.35)
tube('HandleGrip','body','dark',[(0,-3.5,86.3),(0,8.5,86.3)],1.95,16,1.3)
for y,a in((-10,1),(16,-1)): box('HandleFoot','body','mid',(0,y,80.4),(8.5,6,3.2),bev=.8,taper=.8)
lathe('Lamp','body','lamp',(0,-10.6,84.6),(0,-.75,.66),[(0,1.9),(1.2,1.9),(2.2,1.5),(2.7,.7)],20); lathe('LampSeat','body','dark',(0,-10.6,84.6),(0,-.75,.66),[(-1.2,2.3),(.3,2.4),(.5,2.1)],20)
# dock (rear)
box('Dock','body','mid',(0,42.5,58.5),(18,6,17),(-6,0,0),1.2); box('DockPlate','body','dark',(0,45.6,58.2),(11,2,13),(-6,0,0),.7); box('Light','body','glow',(0,46.7,58.2),(3,.6,8.5),(-6,0,0),.15)
for s in(1,-1): disc('DockPin','body','mid',(6.8*s,45.8,64.5),(0,1,0),1.4,2)
plate('RearBumper','body','plate',[(37,64.3),(45,64.3),(48,66),(47.5,62.5),(43,60.5),(37,61)],9,13,1);plate('RearBumper','body','plate',[(37,64.3),(45,64.3),(48,66),(47.5,62.5),(43,60.5),(37,61)],9,13,-1)
# ---------------------------------------------------------------- neck
lathe('NeckRing','body','mid',(0,-13,66),(0,-1,.12),[(-2,9),(-1,10),(1.5,10),(2.5,8.8)],36); lathe('NeckRing','body','dark',(0,-16.2,66.4),(0,-1,.12),[(-2,8.6),(1.5,8.6),(2.5,7.4)],36)
disc('NeckAxle','body','dark',(0,-21,67),(1,0,0),5.6,19,.8)
for s in(1,-1):
    disc('NeckDisc','head','mid',(10.6*s,-21,67),(1,0,0),5.4,2.6,.6); disc('NeckDisc','head','dark',(11.9*s,-21,67),(1,0,0),3.9,1.2,.4); lathe('Light','head','glow',(12.4*s,-21,67),(1,0,0),[(-.3,2.6),(.3,2.6),(.35,2.2)],24)
# ---------------------------------------------------------------- head
obj(skin([ring_y(*r) for r in((-22.5,67.5,8.6,6.5),(-29,67,9.3,8),(-36,65.2,8.6,6),(-41,63.6,7.2,4.4))]),'Skull','head','dark',.8)
def brow(rows,name,mt,bev=.6): # cross sections across x: (y,z,half width top, half width skirt, drop)
    rs=[]
    for y,z,a,b,d in rows: rs.append([V(p) for p in((a,y,z),(b,y,z-d*.55),(b*.98,y,z-d),(b-2,y,z-d),(a-1,y,z-1.9),(-a+1,y,z-1.9),(-b+2,y,z-d),(-b*.98,y,z-d),(-b,y,z-d*.55),(-a,y,z))])
    return obj(skin(rs),name,'head',mt,bev)
brow([(-25,80.3,4.5,7.6,4.5),(-29,80.6,5.5,9.3,6),(-38,76,6.3,10.3,7),(-48,69.6,6.2,10.2,6.5),(-56,63.2,5.6,9,5),(-60,59.6,5,7.6,3)],'Brow','plate',.55)
# brow slit: dark bed and light following the slope
sl=math.degrees(math.atan2(6.4,10))
box('BrowBed','head','dark',(0,-41.5,73.9),(7.2,15,1.6),(sl,0,0),.5); box('Light','head','glow',(0,-41.5,74.2),(3.2,10,1.5),(sl,0,0),.2)
box('CrestBlock','head','mid',(0,-28,80.6),(7,7,2.2),(12,0,0),.6)
box('NoseLip','head','dark',(0,-57.2,58.2),(12,4,2.2),(25,0,0),.5)
for s in(1,-1):
    box('EyePod','head','mid',(11.2*s,-30.5,74.2),(4,12.5,6.6),(27,0,-6*s),1.); slot('head',(13.0,-30.6,74.2),(1.5,9.5,4),(27,0,-6),s)
    box('Temple','head','mid',(10.2*s,-43,66.3),(4.2,8,4.6),(32,0,0),.9); slot('head',(12.2,-43,66.3),(1,5.6,2.9),(32,0,0),s)
# throat: a square frame with the second pair of screws; the light comes from slits in the wall behind them
box('ThroatWall','head','dark',(0,-36.4,GZ),(16.2,.9,17.4),bev=.2)
for z,h in((GZ,1.5),(GZ+6.9,1.3),(GZ-6.9,1.3)): box('ThroatBack','head','glow',(0,-36.95,z),(13.2,.5,h),bev=.1)
box('ThroatLip','head','mid',(0,-41.3,GZ+8.35),(16.6,8.8,1.1),bev=.35); box('ThroatLip','head','mid',(0,-41.9,GZ-8.35),(15.6,7.6,1.1),bev=.35)
for q in(1,-1):
    box('ThroatSide','head','dark',(7.85*q,-40.6,GZ),(.7,7.6,17.2),bev=.25)
    for w in(1,-1):
        box('GrinderBearing','head','dark',(7.25*q,GY,GZ+3.3*w),(1.0,5.0,5.6),bev=.4); lathe('GrinderRing','head','mid',(6.75*q,GY,GZ+3.3*w),(-q,0,0),[(-.1,2.7),(.14,2.7),(.14,1.75),(-.1,1.75)],28)
        for z in(-2.15,2.15): bolts('head',(7.25*q,GY-2.55,GZ+3.3*w+z),(0,-1,0),0,1,.3)
plate('JawFloor','head','dark',[(-35.9,57.5),(-36.2,42.6),(-35.2,44.5),(-29,53),(-28,60)],-6.5,6.5)
plate('JawBelly','head','mid',[(-46,41.2),(-46,40),(-43,39.6),(-37.6,42.6),(-38.2,43.6),(-43,41.2)],-5,5,1,None,.3)
box('Sill','head','mid',(0,-50.6,37.4),(11.4,4,1.6),bev=.4); box('SillArm','head','dark',(0,-45.2,38.2),(6,9,1.5),(14,0,0),.4)
box('TopRail','head','mid',(0,-50.6,59.9),(13.4,4,1.7),bev=.4)
# twin-screw shredder, two pairs of one kind. One thread each, mirrored, half a pitch apart: the helix of one always runs in the
# middle of the other's gap, whatever the angle, as long as both turn at the same speed in opposite directions
def screw(r,c,ax,u,w,bot,top,s):
    """along ax from bot to top; u points away from the partner, w across; s: +1 / -1, which of the two"""
    C0,ax,u,w=V(c),V(ax),V(u),V(w); pit,rc,n=5.0,2.25,40
    lathe('ScrewCore',r,'screw',C0+ax*bot,ax,[(-1.2,1.5),(-.1,1.5),(0,rc),(top-bot,rc),(top-bot+.1,1.5),(top-bot+1.2,1.5)],28)
    def helix(name,mt,prof,lo,hi,smooth=True,turn=0):
        rs=[]
        for i in range(-2*n,8*n):
            z=bot+pit*(i/n+turn)+(pit/2 if s<0 else 0)
            if z<lo or z>hi: continue
            a=2*math.pi*i/n; d=u*math.cos(a)+w*math.sin(a); rs.append([C0+d*q+ax*(z+h) for q,h in prof(i)])
        return obj(skin(rs),name,r,mt,0,2,smooth)
    helix('ScrewBlade','screw',lambda i:[(rc-.25,-1.3),(3.3,-.7),(3.3,.7),(rc-.25,1.3)],bot+1.4,top-1.4)
    tooth=lambda i:(4.15,4.12,3.95,3.5,3.5)[i%5] # eight hooked teeth a turn
    helix('ScrewEdge','edge',lambda i:[(3.2,-.92),(tooth(i),-.5),(tooth(i),.5),(3.2,.92)],bot+1.4,top-1.4,False)
    helix('ScrewLine','glow',lambda i:[(rc-.1,-.2),(rc+.06,-.2),(rc+.06,.2),(rc-.1,.2)],bot+.5,top-.5,True,.5) # light at the bottom of the gap
# cheeks
CP=[(-29,67.5),(-33.5,69.5),(-46,62.8),(-56.8,58),(-58,53.5),(-55.6,46.5),(-57.2,41),(-54,36.6),(-50,45),(-47,53.5),(-31,60)]
LP=[(-30,64),(-46,60.5),(-55.5,56),(-56,53),(-53.8,46.5),(-54.6,41),(-53.4,39),(-47,42),(-38,50),(-30,58)]
hx=lambda y,z:(z-37)*.2
for s,t in((1,'l'),(-1,'r')):
    c='cheek_'+t
    plate('Cheek',c,'plate',CP,8.0,10.8,s,hx,.7); plate('CheekLiner',c,'dark',LP,6.6,8.3,s,hx,.4)
    plate('CheekJaw',c,'mid',[(-31,59),(-45,52.5),(-49,44),(-46,43),(-38,49),(-30.5,56)],8.3,10.2,s,hx,.6)
    box('Frame',c,'dark',(12.9*s,-39.5,53.4),(1.3,8.5,3.4),(-36,8*s,0),.4); box('Light',c,'glow',(13.1*s,-39.5,53.4),(1.5,6.5,1.6),(-36,8*s,0),.15)
    lz=[(56.2,-57.3),(53.5,-58.1),(46.5,-55.7),(41,-57.3),(37.6,-55.0)]
    obj(skin([[V(p) for p in((s*(9.4+hx(0,z)),y+.1,z),(s*(5.2+.1*(z-46)),y-.35,z),(s*(5.0+.1*(z-46)),y+.9,z),(s*(8.6+hx(0,z)),y+1.5,z))] for z,y in lz]),'CheekLip',c,'plate',.25)
    jz=[(55.6,2.6),(53.2,1.5),(51.0,2.9),(48.6,1.4),(46.2,2.8),(43.8,1.4),(41.4,2.7),(39.3,1.5),(38.1,2.6)] # jaw blade: saw edge over the augers
    fy=lambda z:next(y0+(y1-y0)*(z0-z)/(z0-z1) for (z0,y0),(z1,y1) in zip(lz,lz[1:]) if z1<=z<=z0)
    obj(skin([[V(p) for p in((s*(5.9+.1*(z-46)),fy(z)+.25,z),(s*xi,fy(z)+.35,z),(s*xi,fy(z)+.75,z),(s*(5.9+.1*(z-46)),fy(z)+1.25,z))] for z,xi in jz]),'JawBlade',c,'mid',.12)
    up=[p for p in CP[:3]]+[(-50,61),(-47,55.2),(-31,60)]; lo=[(-50.5,60.5),(-56.8,58),(-58,53.5),(-55.6,46.5),(-57.2,41),(-54,36.6),(-50,45),(-47.3,54)]
    panels('CheekPanel',c,'plate',up,10.8,s,hx,[((-38,60),(1,.35))]); panels('CheekPanel',c,'plate',lo,10.8,s,hx,[((-53,50),(.15,1))],1.1)
    vent(c,(11.0*s,-40.5,49.6),(1.2,6,2.2),5,1,(-38,8*s,0))
    disc('CheekHinge',c,'mid',(12.5*s,-31,62),(0,0,1),2.3,9,.5)
    r='roller_'+t; g='auger_'+t; X,Y=3.3*s,-50.6; screw(r,(X,Y,0),(0,0,1),(s,0,0),(0,1,0),40.2,57.0,s)
    screw('grinder_'+('up' if s>0 else 'low'),(0,GY,GZ+3.3*s),(1,0,0),(0,0,s),(0,1,0),-6.5,6.5,s)
    for z,zr,q in((39.2,37.4,-1),(58.0,59.9,1)): # bearings: a housing that slides along the rail
        box('Bearing',g,'dark',(X,Y,z),(5.6,5.4,1.8),bev=.5); lathe('BearingRing',g,'mid',(X,Y,z-q*.9),(0,0,-q),[(-.1,2.75),(.16,2.75),(.16,1.75),(-.1,1.75)],28)
        for a in(-2.25,2.25): bolts(g,(X+a,Y-2.75,z),(0,-1,0),0,1,.32)
        box('SlideRodFoot',g,'dark',(X,Y,(z+zr)/2),(2.2,2.6,abs(z-zr)+.9),bev=.2); box('SlideRod',g,'edge',(X-2.1*s,Y+.9*s,zr),(7,.8,.8),bev=.2)
# ---------------------------------------------------------------- legs
def mir(p,s): return(p[0]*s,p[1],p[2])
def paw(bone,a,s):
    a=V(mir(a,s)); disc('Ankle',bone,'dark',a,(1,0,0),2.9,6.4,.5); 
    q=s; disc('AnkleCap',bone,'mid',a+V((3.3*q,0,0)),(1,0,0),2.1,.9,.3); lathe('Light',bone,'glow',a+V((3.7*q,0,0)),(q,0,0),[(0,1.15),(.2,1.15)],16)
    limb('PawPalm',bone,'dark',a+V((0,-.9,-1.9)),a+V((0,-5.4,-4.7)),[(0,2.6,1.9,0),(.5,3.7,2.5,0),(1,3.7,2.0,0)],.5)
    for ang,l in((-27,.95),(0,1.08),(27,.95)):
        q=M.Rotation(R(ang),3,'Z'); b=a+V((0,-2.8,-4))
        P=[b+q@V(v)*l for v in((0,-.5,0),(0,-3.6,1.5),(0,-6.2,.9))]; P=[V(v) for v in P]
        limb('Toe',bone,'mid',P[0],P[1],[(0,1.6,1.7,0),(1,1.6,1.75,0)],.35); disc('Knuckle',bone,'dark',P[1],q@V((1,0,0)),1.9,2.9,.3,20)
        e=b+q@V((0,-8.6*l,0)); e.z=.05
        C=[P[1],None,P[2]+V((0,0,-1.6))+q@V((0,-1.2,0)),e]
        limb('Claw',bone,'plate',C[0],C[2],[(0,1.6,1.55,0),(.5,1.65,1.75,0),(1,1.25,1.3,0)],.35)
        u=C[2]; lathe('ClawTip',bone,'glow',u,e-u,[(-.3,1.3),((e-u).length*.5,.95),((e-u).length,.1)],10)
    h=a+V((0,1.6,-3.2)); bone=bone.replace('paw','heel'); tube('HeelClaw',bone,'mid',[h,h+V((0,2.2,-1)),h+V((0,3.4,-3.6)),h+V((0,3.2,-5.9))],[1.5,1.4,.9,.1],10)

def along(p,q,t): return V(p).lerp(V(q),t)
def strip(bone,p,q,s,x,L,w=3.2):
    """long light on the outer side of a segment"""
    u=(V(p)-V(q)); th=math.degrees(math.atan2(-u.y,u.z)); c=(V(p)+V(q))/2; c.x=x*s
    box('Frame',bone,'mid',c,(.8 if x<15 else 1.2,w,L),(th,0,0),.25); box('Light',bone,'glow',c+V(((.15 if x<15 else .35)*s,0,0)),(.6 if x<15 else .9,w-1.7,L-2.2),(th,0,0),.12)
def flat(p,x): return V((x,p[1],p[2]))
for s,t in((1,'l'),(-1,'r')):
    X=lambda p,x:V((x*s,p[1],p[2]))
    UA,LA,TH,CA=11.8,19.1,12.3,20.3
    # shoulder plate: own pivot, swings forward and up when the robot folds
    SP=[(-5.5,64),(-1,65.8),(8.5,65),(10.5,61),(3.5,42.6),(-1.5,41.5),(-5,47.5),(-12.5,52.5),(-12,56)]
    b='plate_'+t; sf=lambda y,z:-abs(z-56)*.05
    plate('ShoulderPlate',b,'plate',SP,20.3,23.2,s,sf,.9); plate('ShoulderBack',b,'dark',[(y*.86-.2,(z-54)*.86+54) for y,z in SP],19.5,20.6,s,sf,.3)
    u=((-5.,47.5),(-12.5,52.5)); slot(b,(23.0,-6.8,53.6),(1.0,2.6,6.5),(24,0,0),s)
    disc('PlateAxle','body','mid',(14*s,4,62),(1,0,0),2.2,11.5,.4)
    disc('Shoulder','body','mid',X(SH,8.1),(1,0,0),4.8,1.5,.4)
    b='upperarm_'+t; disc('ArmHead',b,'dark',X(SH,UA),(1,0,0),4.5,5.6,.7); disc('ArmHeadCap',b,'mid',X(SH,14.45),(1,0,0),3.2,.5,.2)
    limb('UpperArm',b,'mid',X(SH,UA),X(EL,UA),[(.05,2.7,4.4,0),(.45,2.8,4.9,0),(.95,2.6,3.5,0)],.7); strip(b,along(X(SH,UA),X(EL,UA),.28),along(X(SH,UA),X(EL,UA),.76),s,14.5,8.5,3.0)
    disc('ElbowInner',b,'dark',X(EL,UA),(1,0,0),3.6,5.6,.5); disc('ElbowPin',b,'mid',X(EL,15.2),(1,0,0),2.0,2.2,.2)
    b='lowerarm_'+t; disc('Elbow',b,'dark',X(EL,LA),(1,0,0),3.9,7.2,.6)
    disc('ElbowCap',b,'mid',X(EL,22.5),(1,0,0),2.7,.9,.3); lathe('Light',b,'glow',X(EL,22.9),(s,0,0),[(0,1.6),(.2,1.6)],18)
    limb('LowerArm',b,'dark',X(EL,LA),X(WR,LA),[(.04,3.3,3.4,0),(.25,3.95,5.6,-.7),(.55,3.8,5.2,-.5),(.97,2.9,3.0,0)],.7)
    limb('ForearmGuard',b,'mid',along(X(EL,LA),X(WR,LA),.16)+V((0,-3.4,2.6)),along(X(EL,LA),X(WR,LA),.56)+V((0,-2.5,1.9)),[(0,2.2,2.2,0),(.3,2.9,2.9,0),(1,2.5,2.1,0)],.6)
    strip(b,along(X(EL,LA),X(WR,LA),.15),along(X(EL,LA),X(WR,LA),.55),s,23.0,11)
    limb('Bracer',b,'plate',along(X(EL,LA),X(WR,LA),.60),along(X(EL,LA),X(WR,LA),.91),[(0,3.8,4.2,0),(.25,4.2,5.1,0),(1,3.7,4.1,0)],.6)
    paw('paw_f_'+t,WR,s)
    b='thigh_'+t; disc('HipMount','body','mid',X(HP,8.1),(1,0,0),5.0,1.4,.4)
    disc('Hip',b,'dark',X(HP,11.9),(1,0,0),4.9,6.2,.7); disc('HipCap',b,'mid',X(HP,15.2),(1,0,0),3.5,.7,.25); lathe('Light',b,'glow',X(HP,15.5),(s,0,0),[(0,1.7),(.2,1.7)],18)
    limb('Thigh',b,'dark',X(HP,TH),X(KN,TH),[(.05,3.2,4.0,0),(.35,3.4,5.8,0),(.7,3.2,5.2,0),(.96,2.9,3.1,0)],.8)
    d=(X(KN,TH)-X(HP,TH)).normalized(); w=V((0,-d.z,d.y)); w=w if w.z>0 else -w
    limb('ThighPlate',b,'plate',along(X(HP,TH),X(KN,TH),.20)+w*2.9,along(X(HP,TH),X(KN,TH),.9)+w*2.2,[(0,3.0,2.6,0),(.2,3.5,4.4,0),(.6,3.5,4.1,0),(1,2.9,2.5,0)],.7)
    disc('KneeInner',b,'dark',X(KN,TH),(1,0,0),3.5,6.6,.5); disc('KneePin',b,'mid',X(KN,16.6),(1,0,0),2.0,2.2,.2)
    b='calf_'+t; disc('Knee',b,'dark',X(KN,CA),(1,0,0),3.5,6.0,.6); disc('KneeCap',b,'mid',X(KN,23.2),(1,0,0),2.5,.9,.3); lathe('Light',b,'glow',X(KN,23.6),(s,0,0),[(0,1.5),(.2,1.5)],18)
    limb('Calf',b,'dark',X(KN,CA),X(AN,CA),[(.05,3.0,3.2,0),(.3,3.4,5.0,0),(.96,2.8,3.4,0)],.7)
    strip(b,along(X(KN,CA),X(AN,CA),.16),along(X(KN,CA),X(AN,CA),.40),s,23.6,5.6,2.9)
    limb('Greave',b,'plate',along(X(KN,CA),X(AN,CA),.42),along(X(KN,CA),X(AN,CA),.86),[(0,3.5,4.1,0),(.25,3.8,5.0,0),(1,3.4,4.1,0)],.6)
    paw('paw_b_'+t,AN,s)

# ================================================================ hard-surface detail
# neck bellows
for i in range(4): rlathe('Bellows','body','dark' if i%2 else 'mid',(0,-10.6-i*1.35,65.6+.12*i),(0,-1,.12),[(0,7),(0,10.3-i*.25),(.9,10.3-i*.25),(.9,7)],36,.2)
# handle: ribs on the grip, feet
for i in range(7): rlathe('GripRib','body','mid',(0,-2.6+i*1.7,86.3),(0,1,0),[(-.25,1.7),(-.25,2.2),(.25,2.2),(.25,1.7)],20)
for y in(-10,16):
    for x in(-3.1,3.1): bolt('body',(x,y-1.9,81.7),(0,0,1),.4); bolt('body',(x,y+1.9,81.7),(0,0,1),.4)
# head
brow([(-49.6,69.0,5.2,6.6,1.6),(-55.8,63.75,4.6,5.8,1.5),(-58.9,60.9,4.2,5.0,1.4)],'BrowPanel','plate',.2)
for s in(1,-1):
    for y,z in((-27.5,80.9),(-34.5,78.2)): bolt('head',(5.0*s,y,z-.05),(0,-.4,1),.4)
    bolt('head',(4.3*s,-51.6,67.6),(0,-.64,.77),.4); bolt('head',(3.6*s,-57.4,62.5),(0,-.64,.77),.4)
    box('BrowSeam','head','dark',(6.1*s,-41.5,73.25),(.35,13,.7),(32,0,0),.08)
    vent('head',(9.0*s,-33.5,65),(1.4,6,5),5,1,(25,0,0),'mid')
    tube('HeadHose','head','dark',[(7.0*s,-27.5,61.6),(9.0*s,-30,60.2),(8.4*s,-33.5,58),(7.4*s,-35.8,56)],.75,10); tube('HeadHose','head','mid',[(6.8*s,-27.5,60.0),(8.4*s,-30,58.2),(7.8*s,-33,55.6),(7.2*s,-35.6,53.4)],.55,10)
    bolts('head',(12.5*s,-21,67),(s,0,0),3.25,8,.28)
    box('EyeBrow','head','plate',(12.4*s,-31.2,77.6),(3.4,11.5,1.0),(27,0,-6*s),.3)
box('Sensor','head','dark',(0,-28,81.9),(4.2,4.4,.8),(12,0,0),.25); 
for x in(-1.2,0,1.2): lathe('SensorEye','head','glow',(x,-29.0,82.0),(0,-.2,1),[(0,.42),(.45,.42)],12)
# tank
for s in(1,-1):
    for y in(-7.3,32.1,34.9):
        for z in(67.6,73.0): bolt('body',(14.85*s,y,z+.0),(s,0,0),.36)
    for y in(-6.2,33.5): bolt('body',(7.6*s,y,79.9),(0,0,1),.42)
    for i in range(5): bolt('body',(15.35*s,Y0-.2+CL*i*.98,66.6),(s,0,0),.32)
    vent('body',(13.0*s,-9.6,71.5),(1.0,2.2,7),6,2,mt='mid'); vent('body',(13.5*s,38.6,71.5),(1.0,3.6,7),6,2,mt='mid')
    for i in range(4): box('TopClamp','body','dark',(4.1*s,Y0+CL*(i+.5),80.2),(1.1,3.4,.7),bev=.2)
    for y in(24,40): rlathe('GripCollar','body','mid',(17.2*s,y,66.5),(1,0,0),[(-.7,1.2),(-.7,1.9),(.7,1.9),(.7,1.2)],16,.1)
    for i in range(5): rlathe('GripRib','body','mid',(20.2*s,28.6+i*1.7,66.5),(0,1,0),[(-.22,1.2),(-.22,1.62),(.22,1.62),(.22,1.2)],14)
# body between the tank and the legs, and the flanks under the plates
for s in(1,-1):
    box('ServiceBox','body','mid',(10.6*s,-5.2,62.6),(4.4,6,3.4),bev=.5); vent('body',(12.9*s,-5.2,62.6),(.5,4.6,2.4),5,1)
    for z,q in((64.2,.55),(62.9,.45),(61.8,.45)): tube('Cable','body','dark',[(7.8*s,8,z),(8.15*s,18,z+.2),(8.15*s,28,z),(7.2*s,38,z-1.2)],q,8)
    for y in(14,22.5,31): box('CableClip','body','mid',(8.05*s,y,63.1),(1.3,1.1,4.0),bev=.2)
    FL=[(-9.5,46.5),(-9.5,60),(37,60.8),(37,56.5),(27,47.5),(14,43.3),(-3,43.3)]
    panels('FlankPanel','body','mid',FL,8.35,s,None,[((1.5,50),(1,0)),((13.5,50),(1,.1)),((28.5,50),(1,0)),((0,56.2),(0,1))],.7,.2,.25)
    lathe('Accumulator','body','mid',(7.0*s,14.8,45.0),(0,1,0),[(0,1.0),(.5,1.55),(9.3,1.55),(9.9,1.0)],20); 
    for y in(17,22.5): rlathe('AccuBand','body','dark',(7.0*s,y,45.0),(0,1,0),[(-.4,1.4),(-.4,1.7),(.4,1.7),(.4,1.4)],20,.08)
    tube('Hose','body','dark',[(7.0*s,24.6,45.0),(7.4*s,27,45.6),(7.2*s,28.6,47.6)],.5,8)
    box('ChestClamp','body','dark',(6.6*s,-15.5,58.5),(3.4,5,3),bev=.5)
# belly
for y in(-7.6,15.8): box('BellyPan','body','dark',(0,y,42.9 if y<0 else 43.2),(11,3.4,1.6),bev=.4)
for y in(-4,4,12):
    for x in(-4.9,4.9): bolt('body',(x,y,41.15),(0,0,-1),.45,.1)
    vent('body',(0,y,41.3),(7,3.4,.35),5,0)
box('ChestVentFrame','body','dark',(0,-18.6,50.3),(8,1.4,5),(25,0,0),.4); vent('body',(0,-19.4,50.0),(6.4,.8,3.8),4,2,(25,0,0),'mid')
# rear wall: dock socket
DY=46.7
rlathe('DockRing','body','mid',(0,45.9,58.2),(0,1,-.1),[(0,4.7),(.9,4.7),(1.2,4.2),(.9,3.7),(0,3.7)],32)
for s in(1,-1):
    box('DockClaw','body','plate',(7.4*s,45.6,58.2),(2.2,2.6,9.5),(-6,0,0),.6)
    for z in(54.6,61.8): bolt('body',(7.4*s,46.9-(z-58)*-.1,z),(0,1,-.1),.5)
    for z in(52.9,54.4): lathe('DockContact','body','chromeM',(3.2*s,46.9,z),(0,1,-.1),[(-.4,.5),(.4,.5),(.6,.3)],12)
    vent('body',(5.6*s,45.9,64.2),(3.6,.9,2.4),4,0)
    tube('RearHose','body','dark',[(5.5*s,40.5,70.2),(6.2*s,44.0,69.9),(6.4*s,45.0,67.8),(6.2*s,43.5,65.8)],.95,12); rlathe('HoseCollar','body','mid',(5.5*s,41.1,70.2),(0,1,0),[(-.5,.8),(-.5,1.5),(.5,1.5),(.5,.8)],16,.1)
    for z in(69.5,76.5): bolt('body',(10.2*s,40.95,z),(0,1,0),.45)
disc('FillerCap','body','mid',(0,41.5,73.2),(0,1,0),3.6,1.6,.4); rlathe('FillerRing','body','dark',(0,42.2,73.2),(0,1,0),[(0,2.9),(.5,2.9),(.5,2.2),(0,2.2)],28); box('FillerLever','body','mid',(0,42.7,73.2),(5.0,.8,1.1),(0,35,0),.25); bolts('body',(0,42.25,73.2),(0,1,0),3.25,8,.25)
# legs
for s,t in((1,'l'),(-1,'r')):
    X=lambda p,x:V((x*s,p[1],p[2]))
    b='plate_'+t; sf=lambda y,z:-abs(z-56)*.05
    panels('ShoulderPanel',b,'plate',[(-5.5,64),(-1,65.8),(8.5,65),(10.5,61),(3.5,42.6),(-1.5,41.5),(-5,47.5),(-12.5,52.5),(-12,56)],23.2,s,sf,[((0,61.2),(.12,1)),((-5.2,55),(1,-.55))],1.0)
    b='upperarm_'+t
    limb('ArmGuard',b,'plate',along(X(SH,UA),X(EL,UA),.34)+V((0,-4.6,1.7)),along(X(SH,UA),X(EL,UA),.78)+V((0,-3.7,1.4)),[(0,1.9,1.5,0),(.3,2.3,2.0,0),(1,1.9,1.4,0)],.4)
    bolts(b,X(SH,14.75),(s,0,0),2.3,6,.28)
    b='lowerarm_'+t; d=(X(WR,LA)-X(EL,LA)).normalized(); w=V((0,-d.z,d.y)); w=w if w.y<0 else -w # towards the front
    bolts(b,X(EL,22.95),(s,0,0),2.05,6,.24)
    piston(b,along(X(EL,LA),X(WR,LA),.16)-w*3.4+V((1.9*s,0,0)),along(X(EL,LA),X(WR,LA),.62)-w*3.6+V((1.9*s,0,0)),.8)
    limb('BracerPanel',b,'plate',along(X(EL,LA),X(WR,LA),.66)+w*1.0,along(X(EL,LA),X(WR,LA),.875)+w*.7,[(0,2.9,4.1,0),(.2,3.3,4.5,0),(1,2.7,3.9,0)],.25)
    for f in(.69,.85): bolt(b,along(X(EL,LA),X(WR,LA),f)+V((4.0*s if f<.8 else 3.75*s,0,0)),(s,0,0),.4)
    limb('WristRing',b,'mid',along(X(EL,LA),X(WR,LA),.905),along(X(EL,LA),X(WR,LA),.945),[(0,3.2,3.4,0),(1,3.2,3.4,0)],.25)
    b='thigh_'+t; bolts(b,X(HP,15.5),(s,0,0),2.6,8,.26); d=(X(KN,TH)-X(HP,TH)).normalized(); w=V((0,-d.z,d.y)); w=w if w.z>0 else -w
    strip(b,along(X(HP,TH),X(KN,TH),.3)-w*2.4,along(X(HP,TH),X(KN,TH),.75)-w*2.2,s,15.0,11,2.9)
    limb('ThighPanel',b,'plate',along(X(HP,TH),X(KN,TH),.33)+w*3.6,along(X(HP,TH),X(KN,TH),.76)+w*3.0,[(0,2.4,3.4,0),(.2,2.8,3.7,0),(1,2.5,3.0,0)],.25)
    for f in(.38,.7): bolt(b,along(X(HP,TH),X(KN,TH),f)+w*3.2+V((3.45*s,0,0)),(s,0,0),.36)
    b='calf_'+t; bolts(b,X(KN,23.6),(s,0,0),1.95,6,.24)
    for x in(-1.5,1.5): piston(b,along(X(KN,CA),X(AN,CA),.12)+V((x,3.1,0)),along(X(KN,CA),X(AN,CA),.47)+V((x,3.9,0)),.65)
    limb('GreavePanel',b,'plate',along(X(KN,CA),X(AN,CA),.48),along(X(KN,CA),X(AN,CA),.8),[(0,2.9,5.1,0),(.25,3.1,5.35,0),(1,2.7,4.7,0)],.25)
    for f in(.53,.76): bolt(b,along(X(KN,CA),X(AN,CA),f)+V((3.7*s if f<.6 else 3.5*s,0,0)),(s,0,0),.38)
    limb('AnkleRing',b,'mid',along(X(KN,CA),X(AN,CA),.85),along(X(KN,CA),X(AN,CA),.9),[(0,3.1,3.7,0),(1,3.1,3.7,0)],.25)

MT['emblem']=mat('Emblem',(.45,.03,.05),.6)
def trident(bone,o,u,w,n,h):
    """flat emblem: o centre, u right, w up, n out of the surface, h height"""
    o,u,w,n=V(o),V(u).normalized(),V(w).normalized(),V(n).normalized(); k=h/10
    def bar(P,wd):
        rs=[]
        for i,(x,y) in enumerate(P):
            a=V((*P[max(i-1,0)],0)); b=V((*P[min(i+1,len(P)-1)],0)); d=(b-a).normalized(); q=V((-d.y,d.x)); t=wd[i]/2
            rs.append([o+u*((x+q.x*t*e)*k)+w*((y+q.y*t*e)*k)+n*z for e,z in((-1,-.12),(1,-.12),(1,.09),(-1,.09))])
        obj(skin(rs),'Emblem',bone,'emblem',0,smooth=False)
    bar([(0,-5),(0,-3.8),(0,2.2),(0,3.2),(0,5)],[.1,.8,.7,1.5,.05])
    for e in(1,-1): bar([(0,-.6),(1.2*e,-.5),(2.2*e,.3),(2.5*e,1.7),(2.5*e,2.6),(2.7*e,4.2)],[.7,.7,.8,.7,1.4,.05])
for s,t in((1,'l'),(-1,'r')): trident('plate_'+t,((23.62)*s,1.5,53.2),(0,-s,0),(0,0,1),(s,0,0),11)
e=V((0,-.64,.77)); trident('head',(0,-54.6,65.15),(1,0,0),(0,.77,.64),e,4.2)
bpy.ops.wm.save_as_mainfile(filepath=OUT)
dg=bpy.context.evaluated_depsgraph_get(); tr=0;lo=V((1e9,)*3);hi=-lo
for o in bpy.data.objects:
    if o.type!='MESH':continue
    e=o.evaluated_get(dg); me=e.to_mesh(); tr+=sum(len(p.vertices)-2 for p in me.polygons)
    if not o.name.startswith('Fill'):
        for v in me.vertices:
            p=e.matrix_world@v.co; lo=V(map(min,lo,p)); hi=V(map(max,hi,p))
    e.to_mesh_clear()
print('## tris',tr,'size',[round(v,1) for v in hi-lo],'min',[round(v,1) for v in lo],'max',[round(v,1) for v in hi])
