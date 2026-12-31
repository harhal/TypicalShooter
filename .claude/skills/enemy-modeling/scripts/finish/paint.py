"""Raw bakes + the old textures -> comic BaseColor (alpha: glow), ORM, N."""
import sys,os,json,importlib,numpy as np
from PIL import Image,ImageFilter
W=os.path.dirname(os.path.abspath(__file__)); sys.path[:0]=[W,W+'/conf']; N=sys.argv[1]; C=importlib.import_module(N); D=f'{W}/out/{N}'; src=json.load(open(D+'/src.json')); src=({k:f'{D}/S_{N}_{k}.png' for k in src} if os.path.exists(D+'/src.blend') else {k:f'{W}/orig/{N}/T_{N}_{k}.png' for k in src}); P=json.load(open(D+'/pieces.json')); Image.MAX_IMAGE_PIXELS=None
lin=lambda x:np.where(x<=.04045,x/12.92,((x+.055)/1.055)**2.4); srgb=lambda x:np.where(x<=.0031308,x*12.92,1.055*np.maximum(x,1e-9)**(1/2.4)-.055)
u8=lambda x:(np.clip(x,0,1)*255+.5).astype(np.uint8)
def box(a,k):
    for ax in(0,1):
        q=np.pad(a,[(k+1,k) if i==ax else (0,0) for i in(0,1)],mode='edge'); c=np.cumsum(q,axis=ax,dtype=np.float64); a=((np.take(c,range(2*k+1,c.shape[ax]),ax)-np.take(c,range(0,c.shape[ax]-2*k-1),ax))/(2*k+1)).astype(np.float32)
    return a
def blur(a,r):
    k=max(1,int(round((np.sqrt(4*r*r+1)-1)/2))); return box(box(box(a,k),k),k)
flip=lambda a:a[::-1] # npy files are bottom up
AO,INK,LIT=[flip(np.load(f'{D}/{k}.npy').astype(np.float32)) for k in('AO','Ink','Lit')]; SZ=AO.shape[0]
sz=lambda p,m:Image.open(p).convert(m).resize((SZ,SZ),Image.LANCZOS) if Image.open(p).size!=(SZ,SZ) else Image.open(p).convert(m)
pid=np.asarray(Image.open(D+'/Pid.png').convert('RGB')).astype(int); pid=pid[:,:,0]+pid[:,:,1]*256
old=sz(src['BaseColor'],'RGBA'); alpha=np.asarray(old)[:,:,3]/255.; rgb=old.convert('RGB').filter(ImageFilter.MedianFilter(getattr(C,'MEDIAN',5))); rgb=np.asarray(rgb).astype(np.float32)/255; orm=np.asarray(sz(src['ORM'],'RGB')).astype(np.float32)/255; nold=np.asarray(sz(src['N'],'RGB')).astype(np.float32)/127.5-1
flat=lin(rgb).astype(np.float32); rough=orm[:,:,1].copy(); metal=orm[:,:,2].copy(); R=np.random.default_rng(3); order=np.argsort(pid,axis=None,kind='stable'); sp=pid.ravel()[order]; kindmap=np.zeros(SZ*SZ,np.uint8); KN=['none']
F=flat.reshape(-1,3); GL=alpha.ravel()>.5
for q in P:
    a,b=np.searchsorted(sp,q['id']),np.searchsorted(sp,q['id'],side='right'); ix=order[a:b]
    if q['kind'] not in KN: KN.append(q['kind'])
    kindmap[ix]=KN.index(q['kind']); ix=ix[~GL[ix]]
    if len(ix)<4 or q['kind'] in('face','eye'): continue
    x=F[ix]; l=x.mean(1,keepdims=True)+1e-4; ch=x/l; ft=np.hstack([ch*1.0,np.log(l+.02)*.55]); s=ft[R.choice(len(ft),min(6000,len(ft)),replace=False)]; K=min(getattr(C,'COLORS',{}).get(q['kind'],4),len(s)); c=s[R.choice(len(s),1)]
    while len(c)<K: d=((s[:,None]-c[None])**2).sum(2).min(1); c=np.vstack([c,s[np.argmax(d*(d<np.quantile(d,.997)+1e-9))]])
    for _ in range(12): la=((s[:,None]-c[None])**2).sum(2).argmin(1); c=np.stack([s[la==j].mean(0) if (la==j).any() else c[j] for j in range(K)])
    TH=getattr(C,'MERGE',{}).get(q['kind'],.34); n=np.bincount(la,minlength=K).astype(float); live=list(range(K))
    while len(live)>1: # shades of one paint become that paint
        pr=[(np.linalg.norm(c[i]-c[j]),i,j) for k,i in enumerate(live) for j in live[k+1:]]; d,i,j=min(pr)
        if d>TH: break
        c[i]=(c[i]*n[i]+c[j]*n[j])/max(n[i]+n[j],1); n[i]+=n[j]; live.remove(j)
    c=c[live]; la=np.concatenate([((ft[k:k+400000,None]-c[None])**2).sum(2).argmin(1) for k in range(0,len(ft),400000)])
    for j in range(len(c)):
        m=la==j
        if not m.any(): continue
        y=x[m]; ly=y.mean(1); t=np.median(y[(ly>=np.quantile(ly,.45))&(ly<=np.quantile(ly,.9))],0) if len(y)>20 else np.median(y,0); F[ix[m]]=t
    rough.ravel()[ix]=np.clip(np.median(rough.ravel()[ix])*1.0,.2,.95); 
flat=lin(np.asarray(Image.fromarray(u8(srgb(flat))).filter(ImageFilter.MedianFilter(3))).astype(np.float32)/255); kindmap=kindmap.reshape(SZ,SZ)
FM=np.isin(kindmap,[KN.index(k_) for k_ in('face','eye') if k_ in KN])
if FM.any(): cl_=np.asarray(Image.open(D+'/Col.png').convert('RGB')).astype(np.float32)/255; flat[FM]=lin(cl_[FM]); rough[FM]=np.where(kindmap[FM]==(KN.index('eye') if 'eye' in KN else 99),.18,.62); metal[FM]=0; alpha=np.where(FM,0,alpha)
recol=getattr(C,'recolor',None)
if recol: flat=recol(flat,kindmap,KN,pid,P)
sat=getattr(C,'SAT',1.); g=flat.mean(2,keepdims=True); flat=np.clip(g+(flat-g)*sat,0,1)
# tones
TONES={'*':(.66,.52,.36),'skin':(.70,.55,.20),'face':(.68,.44,.15),'eye':(.30,.15,.05),'shirt':(.765,.655,.50),'jacket':(.72,.60,.44),'trousers':(.69,.55,.36),'vest':(.69,.55,.36)}; TONES.update(getattr(C,'TONES',{}))
v=np.linspace(0,1,SZ,dtype=np.float32); ns=np.asarray(Image.fromarray(u8(R.random((SZ//64,SZ//64)))).resize((SZ,SZ),Image.BICUBIC)).astype(np.float32)/255-.5
s_=blur(AO*.62+LIT[:,:,2]*.38,1.8)+ns*.05; ss=lambda a,b,x:np.clip((x-a)/(b-a),0,1)[...,None]; T0,T1,T2=[np.array([TONES.get(k,TONES['*'])[i] for k in KN],np.float32)[kindmap] for i in range(3)]
CL=np.isin(kindmap,[i for i,k_ in enumerate(KN) if k_ in getattr(C,'CLOTH',{})]); EY=np.isin(kindmap,[i for i,k_ in enumerate(KN) if k_=='eye'])
s_=np.where(CL,np.maximum(s_,T2+.05),s_); s_=np.where((AO<.05)|EY,.95,s_); INK=np.where((AO<.05)|EY,1,np.where(CL,np.maximum(INK,.555),INK)) # what lies inside something else is not a shadow
mul=np.ones((SZ,SZ,3),np.float32)
for th,w,col in((T0,.025,(.60,.46,.49)),(T1,.025,(.34,.22,.26)),(T2,.03,(.09,.05,.06))): t=np.clip((s_-th)/w,0,1)[...,None]; mul=np.array(col,np.float32)*(1-t)+mul*t
soft=getattr(C,'SHADE',1.); mul=1-(1-mul)*soft; k=np.clip((blur(INK,1.0)-.52)/.10,0,1)[...,None]; mul*=k+(1-k)*np.array([.16,.09,.11],np.float32)
out=flat*mul; G=(alpha>.35)&~FM; gl=np.array(C.GLOW,np.float32)/255; m=np.clip(np.asarray(old)[:,:,:3].max(2)/247.,0,1); KG=np.isin(kindmap,[i for i,k_ in enumerate(KN) if k_ in getattr(C,'KEEPGLOW',())]); G&=~KG; out[KG]=lin(np.asarray(old)[:,:,:3].astype(np.float32)/255)[KG]; out[G]=lin(gl)*np.clip(m[G],0,1)[:,None]**1.5
if hasattr(C,'overlay'):
    POS=flip(np.load(D+'/Pos.npy')).astype(np.float32)/65535*300-100
    def stroke(sel,pts,w,mulc,axes=(0,2),n=48,soft=.05):
        m=np.isin(pid,[q['id'] for q in P if sel(q)]); q=POS[m][:,list(axes)]; pts=np.asarray(pts,float); t=np.linspace(0,len(pts)-1,n); c=np.stack([np.interp(t,range(len(pts)),pts[:,k]) for k in(0,1)],1); w=np.interp(np.linspace(0,1,n),np.linspace(0,1,len(np.atleast_1d(w))),np.atleast_1d(w)); best=np.full(len(q),9.)
        for _ in range(12): c[1:-1]=(c[:-2]+c[2:]+2*c[1:-1])/4
        for a in range(n-1): ab=c[a+1]-c[a]; u=np.clip(((q-c[a])@ab)/max(ab@ab,1e-9),0,1); best=np.minimum(best,np.linalg.norm(q-c[a]-u[:,None]*ab,axis=1)-w[a])
        k=np.clip(.5-best/soft,0,1)[:,None]; out[m]=out[m]*(1-k)+out[m]*np.array(mulc)*k
    C.overlay(stroke)
Image.fromarray(np.dstack([u8(srgb(out)),u8(alpha)]),'RGBA').save(f'{D}/T_{N}_BaseColor.png')
# normals: folds and forms of the dense twin, seams and panel lines of the old map without its grain
nn=np.asarray(Image.open(D+'/N.png').convert('RGB')).astype(np.float32)/127.5-1

dt=np.stack([blur(nold[:,:,i],1.4)-blur(nold[:,:,i],14) for i in(0,1)],2); ln=np.linalg.norm(dt,axis=2,keepdims=True); dt*=np.clip((ln-.05)/.08,0,1)*getattr(C,'DETAIL',.9)
hard=~FM&~np.isin(kindmap,[i for i,k_ in enumerate(KN) if k_ in getattr(C,'CLOTH',{}) or k_=='none']); keep=np.stack([blur(nold[:,:,i],1.0) for i in(0,1)],2); kl=np.linalg.norm(keep,axis=2,keepdims=True); keep*=np.clip((kl-.06)/.08,0,1)
xy=nn[:,:,:2]/np.maximum(nn[:,:,2:],.2); add=np.where(hard[...,None],keep,np.where(FM[...,None],0,dt)); xy=xy+add; z=np.ones((SZ,SZ,1),np.float32); n=np.concatenate([xy,z],2); n/=np.linalg.norm(n,axis=2,keepdims=True); n[:,:,1]*=-1; Image.fromarray(u8(n*.5+.5)).save(f'{D}/T_{N}_N.png')
Image.fromarray(np.dstack([u8(AO*np.clip(.4+INK*.6,0,1)),u8(rough),u8((metal>.5)*1.)])).save(f'{D}/T_{N}_ORM.png'); print('PAINTED',N,KN,'glow %.3f'%G.mean())
