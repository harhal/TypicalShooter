"""blender -b Scavenger.blend --python anim.py -- out.blend : authors A_Scavenger_* on the armature, 30 fps, keys on every frame."""
import bpy,sys,os,math
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); import rigpose as rp; from rigpose import *
A=bpy.data.objects['Armature']; rp.setup(A); S=bpy.context.scene; S.render.fps=30; reset(); bpy.context.view_layer.update()
pi=math.pi; sin=lambda x:math.sin(2*pi*x)
LEGS={'fl':('upperarm_','lowerarm_','paw_f_',SH,EL,WR,FR,'l'),'bl':('thigh_','calf_','paw_b_',HP,KN,AN,HR,'l')}
LEGS['fr']=LEGS['fl'][:-1]+('r',); LEGS['br']=LEGS['bl'][:-1]+('r',)
B0=dict(y=0,z=0,p=0,r=0,w=0,hp=0,hw=0,hr=0,hy=0,hz=0,cl=0,cr=0,sep=0,rol=0,pl=0,pr=0,heel=0)
for k,L in LEGS.items(): B0[k]=(L[5][0],L[5][1],0)
STR=[]
def ik(k,y,z,pw,body):
    a,b,c,s,e,w,rest_,t=LEGS[k]; x=P(c+t)
    fx=rp.REST[c+t].x; q=body.inverted()@V((fx,y,z)); q=V((fx,q.y+10,q.z+55)); dx,dz=q.y-s[0],q.z-s[1]
    l1=math.dist(s,e); l2=math.dist(e,w); D=math.hypot(dx,dz); m=min(D,(l1+l2)*.998)
    if D>m+.3: STR.append((k,D-m))
    m=max(m,abs(l1-l2)+.5); h=math.atan2(dz,dx); a1=math.acos(max(-1,min(1,(l1*l1+m*m-l2*l2)/(2*l1*m))))
    u=h+a1; j=(s[0]+l1*math.cos(u),s[1]+l1*math.sin(u)); g=(s[0]+m*math.cos(h),s[1]+m*math.sin(h)); v=math.atan2(g[1]-j[1],g[0]-j[0])
    leg([a,b,c],rest_,(math.degrees(u),math.degrees(v),pw-math.degrees(body.to_euler().x)),t)
def put(s):
    reset(); b=P('body'); b.location+=V((0,s['y'],s['z'])); b.rotation_euler=(R(s['p']),R(s['r']),R(s['w'])); bpy.context.view_layer.update(); body=b.matrix_world.copy()
    h=P('head'); h.rotation_euler=(R(s['hp']),R(s['hr']),R(s['hw'])); h.location+=V((0,s['hy'],s['hz']))
    for q,sg in(('l',1),('r',-1)):
        P('cheek_'+q).rotation_euler.z=R(s['c'+q])*sg; o=P('auger_'+q); o.location.x=o['rest'][0]+s['sep']*sg; P('roller_'+q).rotation_euler.z=-R(s['rol'])*sg; P('grinder_'+('up' if sg>0 else 'low')).rotation_euler.x=R(s['rol'])*sg; P('plate_'+q).rotation_euler.x=R(s['p'+q])
        for f in 'fb': P(f'heel_{f}_{q}').rotation_euler.x=R(s['heel']); P(f'heel_{f}_{q}').location.y+=1.9*s['heel']/112
    for k in LEGS: ik(k,*s[k],body)
def st(base=None,**k): d=dict(base or B0); d.update(k); return d
def mix(a,b,t): return {k:(tuple(x+(y-x)*t for x,y in zip(a[k],b[k])) if isinstance(a[k],tuple) else a[k]+(b[k]-a[k])*t) for k in a}
E_=dict(s=lambda t:t*t*(3-2*t),i=lambda t:t*t,o=lambda t:1-(1-t)**2,l=lambda t:t,b=lambda t:1+2.2*(t-1)**3+1.2*(t-1)**2)
def keys(f,K):
    """K: (frame,state,ease into it)"""
    for (a,x,_),(b,y,e) in zip(K,K[1:]):
        if f<=b: return mix(x,y,E_[e]((f-a)/(b-a)))
    return dict(K[-1][1])
def add(s,**k):
    for n,v in k.items(): s[n]=s[n]+v
    return s
def foot(k,ph,duty,stride,c,lift,curl,ov=1):
    ph%=1
    if ph<duty: return (c-stride/2+stride*ph/duty,9.5,0)
    u=(ph-duty)/(1-duty); m=stride/duty*(1-duty)*ov; a,b=c+stride/2,c-stride/2
    y=(2*u**3-3*u*u+1)*a+(u**3-2*u*u+u)*m+(3*u*u-2*u**3)*b+(u**3-u*u)*m
    return (y,9.5+lift*math.sin(pi*u),curl*math.sin(pi*min(1,u*1.25)) )
C={}
def clip(n): 
    def d(fn): C[fn.__name__]=(n,fn); return fn
    return d
def up(f,a,b): x=min(1,max(0,(f-a)/(b-a))); return x*x*(3-2*x)
@clip(96)
def Idle(f):
    t=f/96; b=(1-math.cos(2*pi*t))/2
    return st(z=-1.1*b,p=.6*sin(t)*b,hp=1.5*sin(t),hw=9*(up(f,14,22)-up(f,40,47))-7*(up(f,54,61)-up(f,80,89)),hr=2*(up(f,54,61)-up(f,80,89)),pl=-1.5*b,pr=-1.5*b)
@clip(16)
def Walk(f): # 150 cm/s: 40 cm of the floor per half cycle
    t=f/16; s=st(z=-6+1.1*math.cos(4*pi*t),p=.8*math.sin(4*pi*t),r=1.6*sin(t),w=1.5*sin(t),hw=-2*sin(t),hp=2.2*math.sin(4*pi*t+1),hr=-1.2*sin(t),pl=-14+6*sin(t),pr=-14-6*sin(t),heel=-85)
    for k,o,c in(('fl',0,-22),('br',0,45),('fr',.5,-22),('bl',.5,45)): s[k]=foot(k,t+o,.5,40,c,9,26,.55)
    return s
@clip(10)
def Run(f): # 960 cm/s: 32 cm a frame, a gallop
    t=f/10; s=st(z=-6+3.2*math.cos(2*pi*(t-.3)),y=1.5*sin(t),p=5*math.sin(2*pi*(t-.05)),hp=-5*math.sin(2*pi*(t-.15))-4,pl=-40+8*sin(t),pr=-40+8*sin(t-.08),heel=-105)
    for k,o,c in(('bl',0,46),('br',.1,46),('fl',.5,-19),('fr',.6,-19)): s[k]=foot(k,t-o,.16,51.2,c,14 if k[0]=='b' else 12,44 if k[0]=='b' else 34,.1)
    return s
CROUCH=dict(heel=-55,y=7,z=-11,p=7,hp=-9,pl=-20,pr=-20,cl=17,cr=17)
FLY=dict(y=-4,z=6,p=-13,hp=3,pl=-34,pr=-34,cl=25,cr=25,sep=3,heel=-105,fl=(-49,40,14),fr=(-46,33,20),bl=(69,20,66),br=(66,16,70))
@clip(18)
def WindUp(f):
    s=keys(f,[(0,st(),''),(3,st(z=1.5,p=-3,hp=-5,hy=-.5),'s'),(11,st(**CROUCH),'s'),(18,st(**{**CROUCH,'y':9,'z':-12.5}),'l')]); j=up(f,11,14)
    return add(s,rol=18*max(0,f-5)*up(f,5,12),hw=1.2*j*sin(f/4),r=.8*j*sin(f/5))
@clip(20)
def Lunge(f):
    t=f/20; return add(st(**FLY),rol=18*f,z=.8*sin(t),hp=1.5*sin(t+.2),hw=1.5*sin(t),p=.6*sin(t+.5),pl=3*sin(t),pr=3*sin(t+.3))
@clip(36)
def Bite(f):
    land=st(z=-12,y=-4,p=6,hp=10,pl=-14,pr=-14,heel=-60); hold=st(z=-9,y=3,p=3,hp=2,pl=-10,pr=-10,heel=-45)
    s=keys(f,[(0,Lunge(0),''),(5,land,'i'),(9,hold,'s'),(19,hold,'l'),(28,st(z=.8,hp=-5,p=-1),'s'),(36,st(),'s')]); k=up(f,5,8)*(1-up(f,17,21)); q=(f-5)/7
    # the closed cheeks let the augers bite: a narrow gap beats while it worries the prey
    g=5*k*abs(math.sin(pi*(f-5)/3.5)); add(s,hw=15*k*sin(q),hr=8*k*sin(q-.15),w=-3*k*sin(q),r=2.5*k*sin(q),cl=g,cr=g)
    s['rol']=360*(1-(1-min(1,f/26))**2); return s
@clip(24)
def Arrive(f):
    if f<=12: return ('fold',1-f/12)
    k=up(f,12,14)*(1-up(f,18,23)); s=st(z=-1.5*math.sin(pi*(f-12)/12),hp=-9*math.sin(pi*up(f,13,24))); q=(f-12)/4
    return add(s,r=3.5*k*sin(q),hr=-7*k*sin(q-.15),hw=5*k*sin(q-.1),pl=-8*k*abs(sin(q)),pr=-8*k*abs(sin(q-.2)))
HOLD=dict(heel=-50,y=6,z=-9,p=-4,hp=-7,cl=10,cr=10,pl=-14,pr=-14)
def hold(f,n): t=f/n; return add(st(**HOLD),y=1.6*sin(2*t),w=2.5*sin(t),hw=7*sin(t),hr=5*sin(2*t),hp=2*sin(2*t+.2),cl=2*sin(4*t),cr=2*sin(4*t),rol=18*f)
@clip(10)
def GrabStart(f): s=keys(f,[(0,Lunge(0),''),(4,st(**{**HOLD,'y':-2,'z':-11,'cl':3,'cr':3}),'i'),(10,hold(0,20),'s')]); s['rol']=18*f-180; return s
@clip(20)
def GrabLoop(f): return hold(f,20)
@clip(20)
def GrabEnd(f):
    s=keys(f,[(0,hold(0,20),''),(5,st(y=8,z=-7,p=-2,hp=-12,cl=20,cr=20,pl=-20,pr=-20),'o'),(12,st(z=-2,hp=3),'s'),(20,st(),'s')]); s['rol']=360*(1-(1-min(1,f/12))**2); return s
@clip(30)
def Detect(f): # nose down, sweeps the floor, lifts the head: found
    s=keys(f,[(0,st(),''),(6,st(z=-9,p=7,hp=9,heel=-50),'s'),(18,st(z=-9,p=7,hp=9,heel=-50),'l'),(23,st(z=1,p=-3,hp=-14,cl=8,cr=8,pl=-10,pr=-10),'o'),(30,st(),'s')]); k=up(f,4,8)*(1-up(f,16,20)); return add(s,hw=14*k*math.sin(2*pi*(f-4)/13))
EAT=dict(heel=-85,z=-15,y=-2,p=10,hp=8,cl=13,cr=13,pl=-8,pr=-8)
@clip(30)
def Shred(f): # grinds a corpse on the floor
    t=f/30; return add(st(**EAT),y=1.8*sin(2*t),hw=8*sin(t),hr=5*sin(2*t),hp=1.5*sin(3*t),z=.5*sin(6*t),cl=4*sin(6*t),cr=4*sin(6*t+.3),rol=24*f)
@clip(60)
def Signal(f): # stands to attention before a badge and nods with the lamp, once a second
    t=f/60; n=max(0,sin(2*t))**2; return st(z=-3,p=-5,hp=-7+8*n,hr=6*sin(t),pl=-6*n,pr=-6*n,fl=(-32,9.5,0),fr=(-32,9.5,0))
@clip(18)
def Fold(f): # the drives let go: a jolt, then the legs scissor in
    return ('fold',E_['i'](f/15) if f<15 else 1-.02*math.sin(pi*(f-15)/3))
@clip(60)
def Folded(f): # unconscious, a twitch of the jaws now and then
    k=up(f,30,32)*(1-up(f,34,38)); return ('fold',1,dict(cl=3*k,cr=1.5*k))
@clip(30)
def Unfold(f):
    if f<=20: return ('fold',1-E_['s'](f/20))
    return Arrive(12+(f-20)*1.2)
@clip(60)
def Held(f): # in the player's hands, off: hangs folded, the jaws shut
    t=f/60; return ('fold',1,dict(hp=.8*sin(t)))
@clip(20)
def Suck(f): # in the hands, on: the cheeks wide, the augers apart
    t=f/20; return ('fold',1,dict(cl=25+.8*sin(4*t),cr=25+.8*sin(4*t+.5),sep=4.2,rol=18*f,hw=.5*sin(3*t),hp=.5*sin(2*t)))
@clip(40)
def DockIn(f): # two steps back in place, then sits down on the station
    if f<=20:
        t=f/20; k=math.sin(pi*t); s=st(z=-5*k,hw=10*math.sin(pi*t),p=-2*k,heel=-90*min(1,2.5*k))
        for q,o in(('fl',0),('br',0),('fr',.5),('bl',.5)): u=min(1,max(0,(t-o)*2)); m=math.sin(pi*u); s[q]=(B0[q][0]+(-5 if o else 5)*m,9.5+8*m,14*m)
        return s
    return ('fold',E_['s']((f-20)/20))
@clip(60)
def Docked(f): return ('fold',1,{})
@clip(30)
def DockOut(f): return Unfold(f)
@clip(66)
def Death(f): # the drives fail one by one: a rear leg gives, catches, gives; then the front, the belly, the head. Down by frame 32
    far=dict(fl=(-57.5,9.5,0),fr=(-21,9.5,0),bl=(69,9.5,0),br=(62,9.5,0)); lie=dict(y=-1,pl=-42,pr=-31,heel=-100,**far)
    K=[(0,st(),''),
     (2,st(z=.6,p=-1,hp=-14,hw=9,cl=12,cr=5,rol=40),'o'),                                                      # a jolt
     (6,st(z=-9,p=-8,r=-5,hp=-8,hw=-4,hr=4,cl=5,cr=12,rol=130,pr=-12,heel=-40),'i'),                           # the right rear leg gives
     (9,st(z=-7.5,p=-6.5,r=-3.5,hp=-12,hw=-9,hr=6,cl=7,cr=9,rol=160,pr=-9,heel=-40),'o'),                      # it catches
     (14,st(z=-19,p=-14,r=-8,hp=0,hw=-6,hr=3,cl=3,cr=13,rol=210,pl=-16,pr=-22,heel=-80,br=(58,9.5,0)),'i'),    # and gives again
     (17,st(z=-17,p=-10,r=-4,hp=-9,hw=5,hr=-4,cl=6,cr=8,rol=215,pl=-20,pr=-18,heel=-90,br=(59,9.5,0),fl=(-38,9.5,0)),'o'), # the front holds for a moment
     (24,st(z=-30,p=4,r=4,hp=-12,hw=3,hr=-5,cl=9,cr=4,rol=262,**{**lie,'pr':-60,'fl':(-52,9.5,0),'fr':(-27,9.5,0),'bl':(57,9.5,0),'br':(61,9.5,0)}),'i'), # the front legs slide out
     (29,st(z=-38,p=2,r=2,hp=-11,hw=-2,hr=-2,cl=1,cr=3.2,rol=276,**{**lie,'pr':-66}),'i'),                                        # the belly lands
     (32,st(z=-37.4,p=.5,r=-1,hp=-9.5,hw=-4,hr=3,cl=1,cr=6.4,rol=284,**{**lie,'pr':-66}),'o'),
     (36,st(z=-38.6,p=1,r=1,hp=-5,hw=-4,hr=3,cl=1,cr=3.2,rol=296,**{**lie,'pr':-66}),'i'),                                         # the head drops: its chin on the floor, the belly stays down
     (39,st(z=-38.6,p=1,r=1,hp=-6.6,hw=-4,hr=3.4,cl=1,cr=4.8,rol=304,**{**lie,'pr':-66}),'o'),
     (43,st(z=-38.6,p=1,r=1,hp=-5,hw=-4,hr=3.4,cl=1,cr=4.0,rol=312,**{**lie,'pr':-66}),'i'),
     (52,st(z=-38.6,p=1,r=1,hp=-5,hw=-4,hr=3.4,cl=1,cr=4.8,rol=324,**{**lie,'pr':-66}),'s'),                                       # the jaws let go
     (66,st(z=-38.6,p=1,r=1,hp=-5,hw=-4,hr=3.4,cl=1,cr=5.6,rol=330,**{**lie,'pr':-66}),'s')]
    s=keys(f,K); j=max(0,1-f/40)*(f>2); return add(s,hr=2.2*j*math.sin(f*2.3),hw=2.2*j*math.sin(f*1.7),pl=3*j*math.sin(f*1.9))
# the glow flickers and dies with the drives; frames and joints of the sparks (for the import)
EYES=[(0,1),(2,.2),(3,1),(6,.5),(7,.1),(9,.9),(14,.25),(15,.7),(17,.8),(20,.15),(22,.5),(29,.05),(31,.3),(34,0),(66,0)]
SPARKS=[(2,'head'),(6,'calf_r'),(14,'thigh_r'),(17,'upperarm_l'),(21,'lowerarm_l'),(24,'lowerarm_r'),(29,'spine_01'),(36,'cheek_l')]
import numpy as np
def groups():
    G={}
    for n in('Scavenger_Body',):
        o=bpy.data.objects[n]; nm={g.index:g.name for g in o.vertex_groups}; co=np.empty(len(o.data.vertices)*3); o.data.vertices.foreach_get('co',co); co=co.reshape(-1,3); ix={}
        for v in o.data.vertices: ix.setdefault(nm[v.groups[0].group],[]).append(v.index)
        for b,i in ix.items(): G[b]=np.c_[co[i],np.ones(len(i))]
    return G
GR=groups(); LO={}
def low(z=9):
    for b,c in GR.items(): m=np.array(A.pose.bones[b].matrix@A.data.bones[b].matrix_local.inverted()); z=min(z,(c@m[2]).min())
    return z
def settle(t): # a folding body rests on its two lowest points around the centre of mass, it never hangs in the air
    Q=[]
    for b,c in GR.items(): m=np.array(A.pose.bones[b].matrix@A.data.bones[b].matrix_local.inverted()); Q.append(c@m[1:3].T)
    Q=np.vstack(Q); Q=Q[np.lexsort((Q[:,1],Q[:,0]))]; H=[]
    for p in Q:
        while len(H)>1 and (H[-1][0]-H[-2][0])*(p[1]-H[-2][1])-(H[-1][1]-H[-2][1])*(p[0]-H[-2][0])<=0: H.pop()
        H.append(p)
    com=P('body').matrix_world.translation.y
    for a,b in zip(H,H[1:]):
        if a[0]<=com<b[0]: break
    k=up(t,0,.12)*(1-up(t,.8,1)); P('body').rotation_euler.x-=max(-.5,min(.5,math.atan2(b[1]-a[1],b[0]-a[0])))*k
def extra(d):
    P('head').rotation_euler.x+=R(d.get('hp',0)); P('head').rotation_euler.z+=R(d.get('hw',0))
    for q,sg in(('l',1),('r',-1)): P('cheek_'+q).rotation_euler.z+=R(d.get('c'+q,0))*sg; o=P('auger_'+q); o.location.x+=d.get('sep',0)*sg; P('roller_'+q).rotation_euler.z=-R(d.get('rol',0))*sg; P('grinder_'+('up' if sg>0 else 'low')).rotation_euler.x=R(d.get('rol',0))*sg; P('plate_'+q).rotation_euler.x+=R(d.get('p'+q,0))
def bake(only=None):
    A.animation_data_create(); out=[]
    for n,(N,fn) in C.items():
        if only and n not in only: continue
        nm='A_Scavenger_'+n; old=bpy.data.actions.get(nm)
        if old: bpy.data.actions.remove(old)
        ac=bpy.data.actions.new(nm); ac.use_fake_user=True; A.animation_data.action=ac; STR.clear(); prev={}
        for f in range(N+1):
            s=fn(f)
            if isinstance(s,tuple): fold('closed',s[1]); extra(s[2] if len(s)>2 else {})
            else: put(s)
            rp.apply(A); bpy.context.view_layer.update(); hang=isinstance(s,tuple) and 0<s[1]<1
            if hang: settle(s[1]); rp.apply(A); bpy.context.view_layer.update()
            z=low(99)
            if z<-.1 or hang: P('body').location.z-=z; rp.apply(A); LO[n]=round(min(LO.get(n,0),z),1)
            for pb in A.pose.bones:
                q=pb.rotation_quaternion.copy()
                if pb.name in prev and prev[pb.name].dot(q)<0: q.negate(); pb.rotation_quaternion=q
                prev[pb.name]=q; pb.keyframe_insert('rotation_quaternion',frame=f,group=pb.name); pb.keyframe_insert('location',frame=f,group=pb.name)
        if n=='Death':
            for f,v in EYES: A['EyePower']=float(v); A.keyframe_insert('["EyePower"]',frame=f)
            ac['sparks']=' '.join(f'{f}:{b}' for f,b in SPARKS)
        ac.use_frame_range=True; ac.frame_start,ac.frame_end=0,N
        m={}; [m.__setitem__(k,max(m.get(k,0),round(d,1))) for k,d in STR]; print('##',n,N,'reach short by',m,'lifted by',LO.get(n,0))
gl=bpy.data.objects['Scavenger_Glass'].data
if not gl.uv_layers: gl.uv_layers.new(name='UV0')
if __name__=='__main__':
    a=sys.argv[sys.argv.index('--')+1:]; bake(a[1:] or None); bpy.ops.wm.save_as_mainfile(filepath=os.path.abspath(a[0]),copy=True)
