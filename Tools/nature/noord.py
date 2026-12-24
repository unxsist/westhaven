"""What grows in the cold half: giant trees, crooked trees at the tree line, larches, blossom, heath, tundra, kelp and everything small under them.
blender -b --factory-startup --python noord.py -- [names...]      (metres, z up, the foot at zero)
Writes Art/Land/SM_<name>[_wood|_foliage|_blossom].fbx, stamps in Art/Land/stamps-noord.json, and Art/Land/T_Paints.png with the paints of north and south.
Uses the class Plant of grow.py and leaves grow.py and build.py as they are."""
import sys,os,time,json,hashlib,inspect,importlib.util
from pathlib import Path
import numpy as np
HERE=Path(__file__).resolve().parent; sys.path.insert(0,str(HERE))
import grow
for part in ("verf_noord","verf_zuid"):
    if importlib.util.find_spec(part):
        v=__import__(part)
        for i,(n,a,b) in enumerate(v.PAINTS): grow.PAINTS[n]=(a,b); grow.COLUMN[n]=v.FIRST+i
from grow import Plant,unit,frame,ball,bezier,UP,export
from oerwoud import feather
ART=HERE.parents[1]/"Art"/"Land"
MADE={}
def model(*names):
    def take(f):
        for i,n in enumerate(names): MADE[n]=(f,i)
        return f
    return take
def smooth(a,b,x): t=np.clip((x-a)/(b-a),0,1); return t*t*(3-2*t)
def way(rng,n): a=rng.uniform(0,6.28,n); return np.stack([np.cos(a),np.sin(a),0*a],1)
def along(c,t):
    """Points and directions on the line c at the parts t."""
    s=np.linspace(0,1,len(c)); q=np.stack([np.interp(t,s,c[:,j]) for j in range(3)],1); g=np.gradient(c,axis=0); return q,unit(np.stack([np.interp(t,s,g[:,j]) for j in range(3)],1))


# ------------------------------------------------------------------ wood
def bole(p,path,rad,slot,sides=72,shape=None,tile=(2.4,4.8),ao=None,warp=None,inside=False):
    """A trunk with a real surface: `shape(z,angle)` multiplies the radius, the light follows what comes out of it. Bark in tiles of so many metres;
    where the trunk has become half as thick the bark goes round half as often, so it never gets squeezed."""
    path=np.asarray(path,float); rad=np.asarray(rad,float); n=len(path); ang=np.linspace(0,2*np.pi,sides+1); d=unit(np.gradient(path,axis=0))
    ref=np.array([1.,0,0]) if abs(d[0,0])<.8 else np.array([0,0,1.]); a=[unit(ref-d[0]*(d[0]@ref))]
    for k in range(1,n): a.append(unit(a[-1]-d[k]*(d[k]@a[-1])))          # the frame goes along with the bends and never flips
    a=np.array(a); b=np.cross(d,a)
    r=rad[:,None]*(np.ones((n,sides+1)) if shape is None else shape(path[:,2][:,None],ang[None,:]))
    V=path[:,None]+(np.cos(ang)[None,:,None]*a[:,None]+np.sin(ang)[None,:,None]*b[:,None])*r[...,None]
    if warp is not None: V=warp(V,ang)
    da=np.empty_like(V); da[:,1:-1]=V[:,2:]-V[:,:-2]; da[:,0]=da[:,-1]=V[:,1]-V[:,-2]; dz=np.gradient(V,axis=0); N=unit(np.cross(da,dz)); 
    if inside: N=-N
    run=np.concatenate([[0],np.cumsum(np.linalg.norm(np.diff(path,axis=0),axis=1))]); shade=np.ones((n,sides+1)) if ao is None else np.broadcast_to(ao(path[:,2][:,None],ang[None,:]),(n,sides+1))
    # Hollows in the bark are darker: what lies deeper than its neighbours.
    mean=np.stack([np.roll(r[:,:-1],k,1) for k in (-6,-3,3,6)],0).mean(0); deep=np.concatenate([r[:,:-1]/mean,(r[:,:1]/mean[:,:1])],1); shade=np.clip(shade*np.clip(1+(deep-1)*5.,.35,1.08),0,1)
    i0=0
    while i0<n-1:
        R=rad[i0]; i1=i0+1
        while i1<n-1 and rad[i1]>R*.55: i1+=1
        m=i1-i0+1; round_=max(1,round(2*np.pi*max(R*.78,.02)/tile[0])); i,j=np.meshgrid(np.arange(m-1),np.arange(sides),indexing="ij"); w=sides+1; q=(i*w+j).ravel()
        T=np.concatenate([np.stack([q,q+1,q+w+1],1),np.stack([q,q+w+1,q+w],1)]); uv=np.stack([np.tile(ang/(2*np.pi)*round_,m),np.repeat(run[i0:i1+1]/tile[1],w)],1)
        p.add(slot,V[i0:i1+1].reshape(-1,3),T,N[i0:i1+1].reshape(-1,3),uv,None,np.stack([shade[i0:i1+1].ravel(),np.ones(m*w)],1)); i0=i1
    return V
def ribs(rng,k,deep):
    """Bark of an old conifer: long ribs that wander, split and close again."""
    ph=rng.uniform(0,6.28,8)
    return lambda z,a: 1+deep*(np.abs(np.sin(a*k*.5+.5*np.sin(z*.55+ph[0])+.30*np.sin(z*1.7+a*3+ph[1])))**.7-.55)+deep*.45*np.sin(a*k*.5*2.37+ph[2]+.8*np.sin(z*.8+ph[3]))
def roots(rng,n,big,z0):
    """The foot runs out into n buttresses, no two the same."""
    at=np.arange(n)*2*np.pi/n+rng.uniform(-.22,.22,n)*6.28/n*1.6; w=rng.uniform(.17,.30,n); h=rng.uniform(.55,1.25,n)
    def f(z,a):
        out=0.
        for t,ww,hh in zip(at,w,h): d=np.angle(np.exp(1j*(a-t))); out=out+hh*np.exp(-(d/ww)**2)*np.exp(-np.clip(z/(z0*hh),-.9,99))
        return 1+big*out+.28*np.exp(-np.clip(z/(z0*1.8),-.9,99))
    return f,at,h
def stub(p,c,d,L,r0,slot="bark_dood"):
    """A dead branch: bare, broken off."""
    r=p.rng; e=c+unit(d)*L; m=(c+e)/2+r.normal(0,.06*L,3); q=bezier(c,m,e,6); p.tube(q,np.linspace(r0,r0*.32,6),6,slot)
    for k in range(2 if L>1.4 else 0): a=q[2+k]; p.tube(bezier(a,a+unit(d+r.normal(0,.6,3))*L*.25,a+unit(d+r.normal(0,.8,3)-UP*.2)*L*.45,4),np.linspace(r0*.4,.012,4),4,slot)


# ------------------------------------------------------------------ needles
def combs(p,B,D,L,W,ao,soft,names,hang=.25,lo=.12,hi=.85,teeth=6,slot="foliage",flutter=.45,fat=1.):
    """Twigs with needles: a feather of narrow teeth on both sides that folds a little and hangs at its end. Fuller than `spray`: the teeth overlap, so a branch closes."""
    r=p.rng; n=len(B); D=unit(D); S=unit(np.cross(D,UP)+1e-6); U=np.cross(S,D); col,shade=p.paint(names,n,.30,.70); V=[];N=[];Y=[];F=[];A=[];k=0
    f=lambda t,s,up: B+D*(L*t)[:,None]-UP*(hang*L*t*t)[:,None]+S*s[:,None]+U*up[:,None]
    for side in (-1,1):
        for j in range(teeth):
            t0=j/teeth*.92+(.30/teeth if side>0 else 0.); t1=t0+1.55*fat/teeth; tm=t0+2.4/teeth; w=W*r.uniform(.70,1.12,n)*np.sin(np.clip(.30+.66*j/teeth,0,1)*np.pi)**.8*(1. if j%2 else .82)
            V+=[f(t0,0*w,0*w),f(min(t1,1.),.10*w*side,.05*w),f(min(tm,1.12),w*side,-.10*w)]; g=unit(U-S*side*.40); N+=[g]*3; Y+=[lo+.06,lo+.22,hi]; A+=[0.,0.,.12]; F.append([k,k+1,k+2]); k+=3
    V=np.stack(V,1).reshape(-1,3); N=np.stack(N,1).reshape(-1,3); N=unit(N*.40+np.repeat(unit(soft),k,0)*.60)
    uv0=np.stack([np.repeat(col,k),np.clip(np.tile(Y,n)+np.repeat(shade,k)-.5,.01,.99)],1)
    p.add(slot,V,(np.array(F)[None]+np.arange(n)[:,None,None]*k).reshape(-1,3),N,uv0,None,np.stack([np.clip(np.repeat(ao,k)+np.tile(A,n),0,1),np.full(len(V),1-flutter)],1))
def naaldtak(p,B,D,L,W,ao,soft,names,hang=.25):
    """The same twig for whoever stands with his nose in it: side twigs with short needles on a stem, instead of one comb of teeth as long as his arm (from two metres that was a saw)."""
    r=np.random.default_rng(int(p.rng.integers(1<<31))); n=len(B); D=unit(D); S=unit(np.cross(D,UP)+1e-6); soft=unit(np.asarray(soft,float)*np.ones((n,3))); ao=np.ones(n)*ao; P=[B];G=[D];Z=[L*1.02];A=[ao];O=[soft]; J=5
    for j in range(J):
        for side in (-1,1):
            t=(j+.42+r.uniform(-.22,.22,n)+(.25 if side>0 else 0.))/J; t=np.clip(t,.06,.96); P.append(B+D*(L*t)[:,None]-UP*(hang*L*t*t)[:,None]); G.append(unit(D*r.uniform(.55,.95,n)[:,None]+S*side*.80-UP*r.uniform(.05,.40,n)[:,None])); Z.append(np.clip(W*1.55*np.sin(np.clip(.42+.62*t,0,1)*np.pi)**.7*r.uniform(.72,1.15,n),.12,1.)); A.append(np.clip(ao+.10*t,0,1)); O.append(soft)
    P,G,Z,A,O=map(np.concatenate,(P,G,Z,A,O)); spray(p,P,unit(G),Z,np.clip(.055+.05*Z,.06,.10),A,O,names,"foliage",.22,.12,.86,fine=True)
def beard(p,q,L,names="baard",m=5,w=.05,slot="foliage"):
    """Old man's beard: threads of lichen that hang from a branch."""
    r=p.rng; Q=np.repeat(q,m,0); n=len(Q); Q=Q+r.normal(0,.07,(n,3))*[1,1,.3]; p.leaves(Q,-UP+r.normal(0,.10,(n,3))*[1,1,0],way(r,n),np.repeat(L,m)*r.uniform(.5,1.15,n),w*r.uniform(.7,1.3,n),names,r.uniform(.55,.95,n),way(r,n)+UP*.3,.6,.05,0.,.2,.75,wide=.25,slot=slot,flutter=1.6)
def giantcrown(p,at,H,first,R,count,names,longest=1.,seed_up=.0,dens=1.,trunk=lambda h:.5,slot="bark_reus",moss=True,top=1.):
    """The crown of an old conifer: heavy arms at every height, each with its own fate, hanging plates of twigs on them, gaps where a storm took one."""
    r=p.rng; B=[];D=[];L=[];W=[];A=[];S=[];beards=[];blen=[]
    for i in range(count):
        u=((i+.5)/count)**1.12; h=H*(first+(.985*top-first)*u); wide=R*(1-u)**.72*(.55+.45*smooth(0,.16,u))+.35; luck=r.random()
        Lb=wide*(r.uniform(.42,.7) if luck<.28 else r.uniform(.82,1.16))*longest; a=i*2.39996+r.uniform(-.5,.5); o=np.array([np.cos(a),np.sin(a),0]); s=at(h); rise=(.34*u-.20+seed_up)+r.uniform(-.08,.08)
        mid=s+o*Lb*.50+UP*Lb*(rise+.10); e=s+o*Lb*r.uniform(.95,1.05)+UP*Lb*(rise-.10-.10*(1-u)); x=np.cross(UP,o); e=e+x*r.normal(0,.10)*Lb; c=bezier(s,mid,e,9); r0=min(trunk(h)*.55,.035+.026*Lb); p.tube(c,np.linspace(r0,.018,9)**1.0,6 if Lb>3 else 4,slot)
        m=max(7,int(Lb*7.4*dens)); t=np.sort(r.uniform(.16,1.,m))**.85; q,g=along(c,t); side=np.where(np.arange(m)%2==0,1.,-1.)[:,None]; off=Lb*.30*np.sin(np.clip(t*.9+.08,0,1)*np.pi)*r.uniform(0,1.,m)
        q=q+x*side*off[:,None]-UP*(off*.22)[:,None]+UP*r.normal(0,.05*Lb**.5,(m,1)); d=unit(g*.75+x*side*(.75-.35*t)[:,None]+UP*r.normal(-.10,.10,(m,1))); l=r.uniform(.85,1.45,m)*(.62+.15*min(Lb,8.))*(1-.25*t)
        B.append(q);D.append(d);L.append(l);W.append(.20+.21*l);A.append(np.clip(.22+.60*t+.18*u+.06*side[:,0]*0,0,1));S.append(unit(np.tile(o*.45+UP*.85,(m,1))+x*side*.25))
        # side twigs carry the plates
        for k in range(int(Lb*.9)): f=r.uniform(.25,.95); qq,gg=along(c,np.array([f])); sd=1 if k%2 else -1; p.tube(np.stack([qq[0],qq[0]+x*sd*Lb*.13+gg[0]*Lb*.10-UP*.02*Lb,qq[0]+x*sd*Lb*.24+gg[0]*Lb*.18-UP*.08*Lb]),[r0*.35,r0*.22,.008],3,slot)
        if moss and u<.55 and Lb>2.5:
            bq,_=along(c,r.uniform(.15,.8,int(Lb*1.5))); beards.append(bq-UP*.03); blen.append(r.uniform(.35,1.25,len(bq)))
    B,D,L,W,A,S=map(np.concatenate,(B,D,L,W,A,S)); near=(B[:,2]<9.)&(H<45)      # what he can touch, and what hangs over his car
    if near.any(): naaldtak(p,B[near],D[near],L[near],W[near],A[near],S[near],names,hang=.34)
    if (~near).any(): combs(p,B[~near],D[~near],L[~near],W[~near],A[~near],S[~near],names,hang=.34,teeth=17 if H<45 else 11)
    # The top: a narrow dense cone from 80% up, two layers: broad plates that hide the stem, and steep ones at the very end. (Seventy thin combs were not enough: from 300 m the needles vanished and every giant showed a bare red spike, build 8.)
    big=min(1.,.35+H/75.)
    for n,wide,long,z0 in ((int(60+H*1.5),1.55,1.,.80),(int(40+H*.9),1.15,.62,.84)):
        q=((np.arange(n)+.5)/n)**.92; a=np.arange(n)*2.39996+r.uniform(-.4,.4,n); hh=H*top*(z0+(.992-z0)*q); o=np.stack([np.cos(a),np.sin(a),0*a],1)
        combs(p,np.stack([at(h) for h in hh]),o*(1-.50*q)[:,None]+UP*(-.02+.95*q**2.2)[:,None],(2.9-2.15*q)*long*big*r.uniform(.8,1.18,n),(.62-.36*q)*wide*big,.45+.5*q,unit(o*.7+UP*.7),names,hang=.26,teeth=15 if H<45 else 11)
    if beards: beard(p,np.concatenate(beards),np.concatenate(blen))
def wander(r,H,z0,n,lean,wob):
    z=np.concatenate([np.linspace(z0,3.,14)[:-1],3.+(H-3.)*np.linspace(0,1,n)**1.15]); t=np.clip(z/H,0,1); a=r.uniform(0,6.28); ph=r.uniform(0,6.28,4)
    return np.stack([lean*H*np.cos(a)*t**1.4+wob*(np.sin(t*7+ph[0])-np.sin(ph[0]))*t,lean*H*np.sin(a)*t**1.4+wob*(np.sin(t*6+ph[1])-np.sin(ph[1]))*t,z],1)
def atline(path): return lambda h:np.array([np.interp(h,path[:,2],path[:,k]) for k in range(3)])


# ------------------------------------------------------------------ the giants
GROEN=["reus","reus","spruce","reus_jong"]
def giant(p,H,R0,crownfrom,crownwide,arms,lean=.012,wob=.5,nroots=7,big=.62,z0=1.9,dead=16,top=1.,mossup=True,sides=84,rings=74,deep=.055,foot=-4.2):
    r=p.rng; path=wander(r,H*(.985 if top==1. else top),foot,rings,lean,wob); z=path[:,2]; t=np.clip(z/H,0,1); rad=R0*(.80*(1-t)**.80+.20*np.exp(-np.clip(z,0,99)/9.))+.05; rad=np.where(z<0,rad+(-z)*.10,rad)*(1-.84*np.clip((t-.70)/.30,0,1)**.9)
    foot_,at_,h_=roots(r,nroots,big,z0); rib=ribs(r,int(26+R0*3),deep); fade=lambda z:smooth(H*.75,H*.25,z)
    bole(p,path,rad,"bark_reus",sides,lambda zz,a:foot_(zz,a)*(1+(rib(zz,a)-1)*fade(zz)),ao=lambda zz,a:np.clip(.62+.05*np.clip(zz,0,8),0,1))
    at=atline(path); thick=lambda h:np.interp(h,z,rad)
    # Roots that crawl on over the ground, over each other, and go under. On a slope the lower ones find the ground later.
    for a,h in zip(at_,h_):
        for k in range(2):
            aa=a+r.uniform(-.25,.25)+(k*.35 if k else 0); o=np.array([np.cos(aa),np.sin(aa),0]); x=np.array([-o[1],o[0],0]); L=R0*r.uniform(1.6,3.1)*(1. if not k else .7); s=o*R0*1.05+UP*(.42*R0*h-.25*k); n=11; q=np.linspace(0,1,n)
            c=s+o*(L*q)[:,None]+x*(np.sin(q*r.uniform(3,6)+r.uniform(0,6))*.35*L*q*.6)[:,None]-UP*((s[2]+.05)*(1-(1-q)**2.2)+L*.20*q*q)[:,None]; bole(p,c,R0*.17*h*(1-.72*q)*(1. if not k else .7)+.03,"bark_reus",14,tile=(1.2,2.4),ao=lambda zz,a_:np.clip(.55+.2*zz,.4,1))
    giantcrown(p,at,H,crownfrom,crownwide,arms,GROEN,trunk=thick,top=top)
    for k in range(dead):
        h=H*r.uniform(.10,crownfrom+.10); a=r.uniform(0,6.28); o=np.array([np.cos(a),np.sin(a),r.uniform(-.25,.25)]); stub(p,at(h)+o*thick(h)*.8,o,r.uniform(.8,3.4),r.uniform(.05,.11))
    if mossup: cushions(p,path,rad,lambda zz,a:foot_(zz,a),int(95*R0),6.5)
    return path,rad,foot_
def cushions(p,path,rad,shape,n,up,names=("mos","mos","mos","lime"),size=.105):
    """Moss that stands off the bark in mats: thick at the foot and on the wet side, in tongues that climb the trunk, bare bark between them."""
    r=p.rng; k=n*22; z=np.abs(r.normal(0,up*.46,k))+.01; a=r.normal(1.9,1.5,k); ph=r.uniform(0,6.28,5)
    mat_=np.sin(a*3+ph[0]+.8*np.sin(z*.6+ph[1]))+.7*np.sin(a*7+ph[2]+1.1*np.sin(z*.9+ph[3]))+.5*np.sin(z*2.1+a*2+ph[4]); keep=mat_-1.5*z/up+.35*np.cos(a-1.9)+r.normal(0,.18,k)>.15; z=z[keep]; a=a[keep]; k=len(z)
    c=np.stack([np.interp(z,path[:,2],path[:,q]) for q in range(3)],1); R=np.interp(z,path[:,2],rad)*shape(z,a); o=np.stack([np.cos(a),np.sin(a),0*a],1)
    m=3; Q=np.repeat(c+o*(R*.99)[:,None],m,0); O=np.repeat(o,m,0); k=len(Q); Q=Q+np.cross(O,UP)*r.normal(0,.07,(k,1))+UP*r.normal(0,.07,(k,1)); D=unit(O*.9+UP*r.uniform(-.8,.3,(k,1))+r.normal(0,.35,(k,3))); p.leaves(Q,D,unit(O*.6+UP*.8+r.normal(0,.25,(k,3))),size*r.uniform(.5,1.35,k),size*.72*r.uniform(.7,1.3,k),list(names),r.uniform(.40,.95,k),unit(O+UP*.6),.75,.2,.3,.12,.85,slot="foliage",flutter=.12)

@model("tree_reus_a","tree_reus_b","tree_reus_c")
def reus(p,i): giant(p,(78.,68.,88.)[i],(2.7,2.35,3.05)[i],(.34,.28,.42)[i],(11.6,10.8,11.2)[i],(210,200,200)[i],lean=(.012,.03,.006)[i],wob=(.6,1.1,.4)[i],nroots=(7,6,8)[i],big=(.62,.75,.55)[i],top=(1.,.93,1.)[i])
@model("tree_reus_jong_a","tree_reus_jong_b")
def jong(p,i): giant(p,(31.,19.)[i],(.62,.34)[i],(.12,.05)[i],(4.3,3.3)[i],(150,104)[i],wob=.25,nroots=5,big=.5,z0=.6,dead=6,sides=30,rings=34,deep=.05,foot=-1.6,mossup=False)

@model("tree_reus_poort")
def poort(p,i):
    """It once grew on a fallen trunk. The trunk rotted away; now the giant stands on its toes, and one walks in under it."""
    r=p.rng; H=74.; R0=2.45; F=4.6; path=wander(r,H*.985,3.4,72,.01,.5); path=np.concatenate([np.stack([np.full(12,path[0,0]),np.full(12,path[0,1]),np.linspace(F-.6,5.8,12)],1),path[path[:,2]>6.0]]); z=path[:,2]; t=np.clip(z/H,0,1)
    n=7; at_=np.arange(n)*2*np.pi/n+np.array([0,.14,-.10,.16,-.12,.10,-.15]); fat=np.array([1.15,.8,1.,.85,1.2,.75,.95]); rad=R0*(.82*(1-t)**.8+.34*np.exp(-np.clip(z-F,0,99)/3.2))+.05; rad=rad*(1-.84*np.clip((t-.70)/.30,0,1)**.9); rib=ribs(r,34,.055)
    def near(a):
        out=0.
        for q,f in zip(at_,fat): out=out+f*np.exp(-(np.angle(np.exp(1j*(a-q)))/.30)**2)
        return np.clip(out,0,1.2)
    lobes=lambda zz,a:1+(.50*near(a)-.10)*np.exp(-np.clip(zz-F,0,99)/2.4)
    # Between two roots the edge of the trunk is drawn up into an arch.
    def arches(V,ang): k=(1-smooth(F-.6,F+3.4,V[...,2]))*np.clip(1-near(ang)*1.25,0,1)[None]; V=V.copy(); V[...,2]+=2.1*k; V[...,:2]*=(1-.12*k)[...,None]; return V
    bole(p,path,rad,"bark_reus",112,lambda zz,a:lobes(zz,a)*(1+(rib(zz,a)-1)*smooth(60,25,zz)),ao=lambda zz,a:np.clip(.45+.10*np.clip(zz-F,0,6),0,1),warp=arches)
    k=12; q=np.linspace(0,1,k); cap=np.stack([0*q+path[0,0],0*q+path[0,1],F-.6+2.6*np.sin(q*1.571)],1); bole(p,cap,rad[0]*np.cos(q*1.52)**.8+.02,"bark_reus_in",112,lambda zz,a:1+(.50*near(a)-.10)*np.clip(1-(zz-F+.6)/2.2,0,1)+.05*np.sin(a*9+zz*3),ao=lambda zz,a:0*a+.30,inside=True,warp=arches)
    legs=[]
    for j,(a,f) in enumerate(zip(at_,fat)):
        o=np.array([np.cos(a),np.sin(a),0]); x=np.array([-o[1],o[0],0]); out=r.uniform(4.2,5.4); m=26; q=np.linspace(0,1,m); s=o*R0*.98+UP*7.4; sw=r.uniform(-.9,.9)
        c=bezier(s,o*(R0*1.35)+UP*3.2+x*sw*.2,o*out-UP*.25+x*sw,m); tail=np.stack([o*(out+w*2.6)+x*(sw+np.sin(w*3+j)*.5*w)-UP*(.25+.55*w+1.0*w*w) for w in np.linspace(.12,1.,9)]); c=np.concatenate([c[:-1],tail]); s_=np.concatenate([[0],np.cumsum(np.linalg.norm(np.diff(c,axis=0),axis=1))]); u=np.linspace(0,1,40); c=np.stack([np.interp(u*s_[-1],s_,c[:,k]) for k in range(3)],1); c[1:-1]=(c[:-2]+c[1:-1]*2+c[2:])/4; c[1:-1]=(c[:-2]+c[1:-1]*2+c[2:])/4; rr=f*(.34+.40*np.sin(np.clip(u*1.9,0,1)*1.571))*(1+.22*np.exp(-((u-.68)/.12)**2))*(1-.86*smooth(.66,1.,u))
        bole(p,c,rr,"bark_reus",30,lambda zz,b,ph=j:1+.13*np.sin(b*2+zz*.7+ph)+.06*np.sin(b*7+zz*1.4)+.04*np.abs(np.sin(b*12+zz)),tile=(1.6,3.2),ao=lambda zz,b:np.clip(.55+.12*zz,.4,.95)); legs.append(c[:27])
        for g in range(3):
            f_=r.uniform(.42,.80); w,_=along(c[:27],np.array([f_])); sd=(1,-1,0)[g]; e=w[0]+o*r.uniform(-.1,1.3)+x*sd*r.uniform(.6,1.7); e[2]=-1.2; bole(p,bezier(w[0],w[0]*.45+e*.55+UP*(.25*w[0][2]+.2),e,12),np.linspace(.21,.12,12)*r.uniform(.6,1.25),"bark_reus",12,lambda zz,b:1+.12*np.sin(b*2+zz*2),tile=(1.,2.),ao=lambda zz,b:np.clip(.55+.15*zz,.4,.95))
        for g in range(3):      # and thin ones that only hang
            w,_=along(c[:27],np.array([r.uniform(.30,.6)])); e=w[0]+way(r,1)[0]*.5; e[2]=r.uniform(.6,2.); p.tube(bezier(w[0],w[0]*.5+e*.5+way(r,1)[0]*.2,e,7),np.linspace(.035,.008,7),5,"bark_reus")
    legs_=np.concatenate(legs); n=5200; k=r.integers(0,len(legs_),n); Q=legs_[k]+r.normal(0,.20,(n,3))*[1,1,.6]+UP*.42; Q=Q[(Q[:,2]>.05)&(np.sin(Q[:,0]*2.1)+np.sin(Q[:,1]*2.4+1)+np.sin(Q[:,2]*1.7)>-.5)]; n=len(Q); O=unit(r.normal(0,1,(n,3))*[1,1,.3]+UP*.7); p.leaves(Q,O,unit(O*.4+UP),.12*r.uniform(.6,1.3,n),.08,["mos","mos","mos","lime"],r.uniform(.45,1.,n),unit(O+UP),.7,.2,.3,.15,.85,slot="foliage",flutter=.15)
    at=atline(path); thick=lambda h:np.interp(h,z,rad); giantcrown(p,at,H,.34,11.2,200,GROEN,trunk=thick)
    for k in range(14): h=H*r.uniform(.16,.44); a=r.uniform(0,6.28); o=np.array([np.cos(a),np.sin(a),r.uniform(-.25,.25)]); stub(p,at(h)+o*thick(h)*.8,o,r.uniform(.8,3.),r.uniform(.05,.10))

DOOR=2.35      # how high the way into the hollow tree is, how wide: 1.7
@model("tree_reus_hol")
def hol(p,i):
    """Hollow: a fire burned its heart out hundreds of years ago. A pointed doorway, a room of four metres, and a hole high up where light falls in."""
    r=p.rng; H=70.; R0=3.35; path=wander(r,H*.985,-4.2,84,.004,.3); z=path[:,2]; t=np.clip(z/H,0,1); rad=R0*(.80*(1-t)**.80+.20*np.exp(-np.clip(z,0,99)/9.))+.05; rad=rad*(1-.84*np.clip((t-.70)/.30,0,1)**.9); foot_,at_,h_=roots(r,7,.42,1.8); rib=ribs(r,36,.05)
    form=lambda zz,a:foot_(zz,a)*(1+(rib(zz,a)-1)*smooth(55,22,zz))
    # The doorway looks to the south (angle 90 degrees). The bark is cut open there: rows of faces that lie inside the outline are left out, and a rim closes it.
    sides=132; q=Plant(5); q.rng=r; V=bole(q,path,rad,"bark_reus",sides,form,ao=lambda zz,a:np.clip(.62+.05*np.clip(zz,0,8),0,1))
    gate=lambda P: (P[:,1]>0)&(np.abs(P[:,0])<.95*np.sqrt(np.clip(1-(np.clip(P[:,2],0,9)/DOOR)**2.2,0,1)))&(P[:,2]<DOOR)&(P[:,2]>-1.4)
    high=lambda P: (P[:,1]<0)&(((P[:,0]-.2)/.62)**2+((P[:,2]-9.6)/1.5)**2<1)
    for v,tri,n,a,b,c in q.parts["bark_reus"]: m=v[tri].mean(1); keep=~(gate(m)|high(m)); p.add("bark_reus",v,tri[keep],n,a,b,c)
    # The room: charred wood with a soft shine, up to twelve metres, closed at the top.
    zi=np.concatenate([np.linspace(-1.4,3.4,30),np.linspace(3.7,12.6,34)]); ri=np.interp(zi,[-1.4,0,1.5,3.5,8,11,12.6],[2.25,2.2,2.12,1.85,1.35,.8,.05]); rin=ribs(r,22,.10); q=Plant(6); q.rng=r
    at=atline(path); ci=np.stack([np.interp(zi,z,path[:,0]),np.interp(zi,z,path[:,1]),zi],1); bole(q,ci,ri,"bark_reus_in",96,rin,tile=(1.6,3.2),ao=lambda zz,a:np.clip(.75-.03*np.clip(zz,0,12),.3,1),inside=True)
    for v,tri,n,a,b,c in q.parts["bark_reus_in"]: m=v[tri].mean(1); keep=~(gate(m)|high(m)); p.add("bark_reus_in",v,tri[keep],n,a,b,c)
    # Rims: thick rounded lips of bark that grew round both holes, as the living wood tries to close a wound.
    outer=lambda zz,a: np.interp(zz,z,rad)*form(np.array([[zz]]),np.array([[a]]))[0,0]
    def lip(pts,thick,sides_=12): pts=np.array(pts); bole(p,pts,thick,"bark_reus",sides_,lambda zz,a:1+.12*np.sin(a*3+zz*2.),tile=(1.2,2.4),ao=lambda zz,a:0*a+.8)
    for depth,th in ((-.06,.27),(.35,.27),(.75,.25),(1.1,.20)):
        arch=[]
        for w in np.linspace(-.12,np.pi+.12,41):
            x=1.0*np.cos(w); zz=DOOR*1.03*np.sin(w) if np.sin(w)>0 else 12*np.sin(w); a=np.arctan2(3.,x); y=np.sqrt(max(outer(max(zz,0),a)**2-x*x,.5)); arch.append([x*1.04+np.interp(zz,z,path[:,0]),y-.08-depth,zz])
        lip(arch,th*(1+.10*np.sin(np.arange(41)*.5+depth*5)))
    ring=[]
    for w in np.linspace(0,2*np.pi,25): x=.2+.66*np.cos(w); zz=9.6+1.56*np.sin(w); ring.append([x+np.interp(zz,z,path[:,0]),-np.interp(zz,z,rad)*.97+np.interp(zz,z,path[:,1]),zz])
    lip(ring,np.full(25,.20),10)
    thick=lambda h:np.interp(h,z,rad); giantcrown(p,at,H,.33,11.,200,GROEN,trunk=thick)
    for k in range(12): h=H*r.uniform(.2,.42); a=r.uniform(0,6.28); o=np.array([np.cos(a),np.sin(a),r.uniform(-.25,.25)]); stub(p,at(h)+o*thick(h)*.8,o,r.uniform(.8,3.),r.uniform(.05,.10))
    q=Plant(7); q.rng=r; cushions(q,path,rad,form,340,7.)
    for v,tri,n,a,b,c in q.parts["foliage"]: m=v[tri].mean(1); keep=~((m[:,1]>0)&(np.abs(m[:,0])<1.2)&(m[:,2]<DOOR+.25))&~((m[:,1]<0)&(np.abs(m[:,0]-.2)<.8)&(np.abs(m[:,2]-9.6)<1.7)); p.add("foliage",v,tri[keep],n,a,b,c)

LOG=(30.,1.95)       # the fallen giant: how long, how thick (radius at its foot)
@model("trunk_reus")
def liggend(p,i):
    """A giant that fell long ago: hollow, one walks through it or over it, and a whole garden grows on its back. It lies along x, from its root plate at -15 to where it broke at +15."""
    r=p.rng; L,R=LOG; n=56; t=np.linspace(0,1,n); x=-L/2+L*t; rad=R*(1-.24*t)*(1+.16*np.exp(-t*L/1.4)); path=np.stack([x,.35*np.sin(t*2.6),rad*.80+.02*np.sin(t*9)],1); rib=ribs(r,26,.055); lump=lambda zz,a:1+.035*np.sin(a*3+1)
    ragged=lambda u,a: 1.0
    def form(zz,a): u=np.broadcast_to(x[:,None],(n,a.shape[1])); return (1+.055*(np.abs(np.sin(a*13+.5*np.sin(u*.55)+.3*np.sin(u*1.7+a*3)))**.7-.55)+.04*np.sin(a*3+u*.35)+.03*np.sin(a*5-u*.8))
    bole(p,path,rad,"bark_reus",72,form,ao=lambda zz,a:np.broadcast_to(np.clip(.9-.0*a,0,1),(n,73)))
    bole(p,path,rad*.80,"bark_reus_in",60,lambda zz,a:1+.05*np.sin(a*4+1.3)+.03*np.sin(a*11+zz*0),tile=(1.6,3.2),ao=lambda zz,a:np.broadcast_to(np.clip(.35+1.3*np.abs(np.linspace(-1,1,n))[:,None]**3,0,.95),(n,61)),inside=True)
    # The broken ends: splinters between the bark and the hollow.
    for end,sg in ((0,-1),(n-1,1)):
        m=150; a=np.linspace(0,2*np.pi,m,endpoint=False)+r.normal(0,.02,m); k=r.uniform(.80,.985,m)*rad[end]; ref=np.array([0,0,1.]); aa=np.array([0,1.,0]); c=path[end]+np.cos(a)[:,None]*k[:,None]*ref+np.sin(a)[:,None]*k[:,None]*aa; l=r.uniform(.12,.75,m)*(1+.6*np.sin(a*2+1))
        for q,ll,w in zip(c,l,r.uniform(.05,.12,m)): p.tube(np.stack([q-[sg*.25,0,0],q+[sg*ll*.5,0,0],q+[sg*ll,0,0]+r.normal(0,.02,3)]),[w,w*.7,.006],5,"bark_reus_in")
        inner=np.linspace(0,2*np.pi,61); V=[];T=[];
        for e,f in ((.79,0.),(1.0,0.)):
            for w in inner: V.append(path[end]+(np.cos(w)*ref+np.sin(w)*aa)*rad[end]*e)
        for w in range(60): T+=[[w,w+1,w+62],[w,w+62,w+61]]
        p.add("bark_reus_in",np.array(V),T,np.tile([sg*1.,0,0],(122,1)),np.array(V)[:,1:]/1.6,None,np.tile([.7,1.],(122,1)))
    # Its root plate stands up like a hand.
    for k in range(17):
        a=k*2*np.pi/17+r.uniform(-.15,.15); o=np.array([0,np.sin(a),np.cos(a)]); ln=r.uniform(1.3,2.9)*(1. if o[2]>-.35 else .45); s=path[0]+o*rad[0]*.80+[.35,0,0]; c=bezier(s,s+o*ln*.6-[r.uniform(.3,1.),0,0],s+o*ln-[r.uniform(-.2,1.3),0,0]+r.normal(0,.3,3),11); bole(p,c,np.linspace(.34,.05,11)*r.uniform(.7,1.2),"bark_reus",12,lambda zz,b:1+.12*np.sin(b*3+1),tile=(1.2,2.4),ao=lambda zz,b:0*b+.75)
        for g in range(3): q,_=along(c,np.array([r.uniform(.35,.9)])); e=q[0]+unit(o+r.normal(0,.7,3))*r.uniform(.4,1.1); p.tube(bezier(q[0],(q[0]+e)/2+r.normal(0,.12,3),e,5),np.linspace(.07,.012,5),6,"bark_reus")
    # The garden on its back: moss, ferns, sorrel, and young trees whose roots hold it like fingers.
    top=lambda u,a: np.array([np.interp(u,x,path[:,j]) for j in range(3)])+np.array([0,np.sin(a),np.cos(a)])*np.interp(u,x,rad)*1.0
    m=16000; u=r.uniform(-L/2+.1,L/2-.1,m); a=r.normal(0,.75,m); ok=np.sin(u*1.1)+np.sin(u*2.7+a*3)+.6*np.sin(u*5.1-a*4)-1.6*np.abs(a)+r.normal(0,.3,m)>-.9; u=u[ok]; a=a[ok]; m=len(u); Q=np.array([top(uu,aa) for uu,aa in zip(u,a)]); O=np.stack([0*a,np.sin(a),np.cos(a)],1); D=unit(O*.8+way(r,m)*.9); p.leaves(Q,D,unit(O+r.normal(0,.3,(m,3))),.095*r.uniform(.6,1.4,m),.062*r.uniform(.7,1.3,m),["mos","mos","mos","lime"],r.uniform(.45,.98,m),unit(O+UP*.4),.7,.22,.3,.2,.9,slot="foliage",flutter=.12)
    for k in range(23):
        q=top(r.uniform(-L/2+.8,L/2-.8),r.normal(0,.45)); R_=r.uniform(.35,.68)
        for f in range(9): b=f*2.4+r.uniform(-.3,.3); o=np.array([np.cos(b),np.sin(b),0]); l=R_*r.uniform(.8,1.15); feather(p,bezier(q,q+o*l*.45+UP*l*.75,q+o*l+UP*l*r.uniform(-.05,.25),7),["zwaard","zwaard","fern"],l*.24,.24,13,.2,.9,ao0=.45,rib=.007)
    for (u_,h) in ((-9.2,5.4),(-3.1,3.1),(1.8,6.6),(7.7,2.3),(11.2,4.2)):
        q=top(u_,r.normal(0,.12)); young(p,q-UP*.05,h)
        for g in range(7): b=r.uniform(0,6.28); s=np.sign(np.sin(b)) or 1; c=np.array([top(u_+np.cos(b)*w*1.2,s*w*1.9)+np.array([0,s*np.sin(w*1.9),np.cos(w*1.9)])*.02 for w in np.linspace(.0,1.,9)]); p.tube(c,np.linspace(.05+.012*h,.014,9),6,"bark_reus")
def young(p,q,h):
    r=p.rng; q=np.asarray(q,float); p.tube(np.stack([q,q+UP*h*.5+r.normal(0,.02*h,3)*[1,1,0],q+UP*h]),[.016*h+.01,.011*h,.01],6,"bark_reus"); m=int(20+h*17); t=np.linspace(.10,.98,m); a=np.arange(m)*2.4; o=np.stack([np.cos(a),np.sin(a),0*a],1); l=(1-t)**.8*h*.30+.12
    naaldtak(p,q+UP*(h*t)[:,None],unit(o+UP*(.25-.5*(1-t))[:,None]),l,.10+.16*l,np.clip(.45+.5*t,0,1),unit(o+UP*.8),["reus_jong","reus_jong","reus"],hang=.35)

@model("stump_reus")
def stomp(p,i):
    """What is left where one was sawn long ago: a table for ten, with a young tree growing out of it."""
    r=p.rng; H=1.55; R=2.0; z=np.linspace(-2.4,H,24); path=np.stack([0*z,0*z,z],1); foot_,at_,h_=roots(r,7,.55,.75); rib=ribs(r,30,.05); form=lambda zz,a:foot_(zz,a)*rib(zz,a)*(1-.04*smooth(H-.25,H,zz)); V=bole(p,path,np.where(z<0,R-z*.10,R),"bark_reus",84,form,ao=lambda zz,a:np.clip(.60+.25*zz,.4,1))
    rim=V[-1]; k=len(rim)-1; ring=[rim[:-1]*[f,f,1]+UP*(.05*(1-f)+.03*np.sin(np.arange(k)*.9)*f)[:,None] for f in (1.,.8,.55,.3,.02)]; W=np.concatenate(ring); T=[]
    for e in range(4):
        for j in range(k): j2=(j+1)%k; T+=[[e*k+j,e*k+j2,(e+1)*k+j2],[e*k+j,(e+1)*k+j2,(e+1)*k+j]]
    p.add("bark_reus_in",W,T,np.tile(UP,(len(W),1)),np.stack([np.hypot(W[:,0],W[:,1])/1.6,np.arctan2(W[:,1],W[:,0])/6.28*3],1),None,np.tile([.85,1.],(len(W),1)))
    for a,h in zip(at_,h_):
        o=np.array([np.cos(a),np.sin(a),0]); x=np.array([-o[1],o[0],0]); q=np.linspace(0,1,10); ln=r.uniform(2.,3.6); c=o*R*1.05+UP*.5*h+o*(ln*q)[:,None]+x*(np.sin(q*4+a)*.4*q)[:,None]-UP*((.5*h+.1)*(1-(1-q)**2)+.8*q*q)[:,None]; bole(p,c,.32*h*(1-.75*q)+.03,"bark_reus",12,tile=(1.2,2.4),ao=lambda zz,b:np.clip(.6+.2*zz,.4,1))
    m=1500; a=r.uniform(0,6.28,m); d=R*np.sqrt(r.random(m))*.98; Q=np.stack([np.cos(a)*d,np.sin(a)*d,H+.04+0*d],1); keep=np.sin(a*2+1)+d*.6+r.normal(0,.3,m)>.6; Q=Q[keep]; m=len(Q); p.leaves(Q,unit(way(r,m)+UP*.5),np.tile(UP,(m,1)),.13,.09,["mos","mos","lime"],r.uniform(.6,1.,m),np.tile(UP,(m,1)),.7,.2,.3,.25,.9,slot="foliage",flutter=.12)
    cushions(p,path,np.full(24,R),form,420,1.6); young(p,[.4,-.3,H],7.2)
    for g in range(9): b=g*.7; c=np.array([[.4+np.cos(b)*w*2.0,-.3+np.sin(b)*w*2.0,H+.07] for w in np.linspace(0,.8,6)]); p.tube(c,np.linspace(.11,.02,6),6,"bark_reus")
    for k in range(7):
        a=r.uniform(0,6.28); q=np.array([np.cos(a)*1.5,np.sin(a)*1.5,H])
        for f in range(8): b=f*2.4; o=np.array([np.cos(b),np.sin(b),0]); l=r.uniform(.35,.55); feather(p,bezier(q,q+o*l*.45+UP*l*.75,q+o*l+UP*l*.1,7),["zwaard","fern"],l*.24,.24,12,.2,.9,ao0=.45,rib=.007)


# ------------------------------------------------------------------ under the giants
@model("tree_wijn_a","tree_wijn_b")
def wijn(p,i):
    """Vine maple: thin crooked stems that lean and arch, in sleeves of moss, with a roof of leaves the light shines through."""
    r=p.rng; H=(6.4,4.9)[i]; P=[];
    for k in range((6,5)[i]):
        a=k*2*np.pi/(6-i)+r.uniform(-.4,.4); o=np.array([np.cos(a),np.sin(a),0]); x=np.cross(UP,o); reach=H*r.uniform(.45,.85); top=H*r.uniform(.75,1.05); c=bezier(o*.15-UP*.3,o*reach*.25+UP*top*1.05+x*r.uniform(-.8,.8),o*reach+UP*top*r.uniform(.72,.9)+x*r.uniform(-.8,.8),16); c=c+np.stack([.10*np.sin(np.linspace(0,7,16)+k),.10*np.cos(np.linspace(0,6,16)+k),0*np.linspace(0,1,16)],1)
        p.tube(c,np.linspace(.105,.022,16)*r.uniform(.8,1.15),9,"bark_mos",flare=lambda run,ang:1+.25*np.sin(ang*3+run*3)+.4*np.exp(-run/.3))
        q,_=along(c,r.uniform(.05,.75,int(26*H/6))); beard(p,q-UP*.05,r.uniform(.12,.45,len(q)),["mos","baard"],4,.05)
        for b in range(8):
            f=.30+.70*b/7; s,g=along(c,np.array([f])); d=unit(g[0]*.5+way(r,1)[0]*1.+UP*.15); l=r.uniform(.8,1.7)*(1.1-.3*f); e=s[0]+d*l; w=bezier(s[0],s[0]+d*l*.5+UP*.18*l,e-UP*.05*l,6); p.tube(w,np.linspace(.028,.006,6),4,"bark_mos"); u,_=along(w,np.linspace(.25,1.,7)); P.append(u)
    P=np.concatenate(P); m=13; Q=np.repeat(P,m,0); n=len(Q); a=r.uniform(0,6.28,n); d=r.uniform(.03,.55,n); Q=Q+np.stack([np.cos(a)*d,np.sin(a)*d,r.normal(0,.07,n)],1)
    # A leaf of seven points: seen from under it, against the light.
    lobes=5; ax=unit(UP+r.normal(0,.22,(n,3))); A,B=frame(ax); ph=r.uniform(0,6.28,n); L=r.uniform(.095,.150,n); col=p.rng.uniform(.30,.75,n)
    for k in range(lobes):
        w=ph+(k-2)*.72; D=np.cos(w)[:,None]*A+np.sin(w)[:,None]*B; p.leaves(Q,D,ax,L*(1.-.14*abs(k-2)),L*.52,["wijn","wijn","lime"],np.clip(.62+.38*(Q[:,2]-1)/H,.4,1),unit(ax+UP),.6,.10,.12,.40,.78,slot="foliage",flutter=1.,tone=.10)

@model("bush_salal_a","bush_salal_b")
def salal(p,i):
    """Glossy round leaves as high as his hip, with dark berries."""
    r=p.rng; R=(.95,1.3)[i]; H=(.80,1.0)[i]
    for k in range((30,44)[i]):
        a=k*2.39996; d=R*np.sqrt((k+.5)/(30,44)[i]); o=np.array([np.cos(a),np.sin(a),0]); s=o*d*.45-UP*.03; h=H*(1-.55*(d/R)**2)*r.uniform(.8,1.15); e=o*d+UP*h; c=bezier(s,s*.6+e*.4+UP*h*.35,e,7); p.tube(c,np.linspace(.010,.004,7),4,"grow",paint="stem",lo=.2,hi=.6,sway=.3)
        m=15; t=np.linspace(.16,1.,m); q,g=along(c,t); x=unit(np.cross(g,UP)+1e-6); sd=np.where(np.arange(m)%2==0,1.,-1.)[:,None]; D=unit(x*sd+g*.5+UP*.10+r.normal(0,.12,(m,3))); p.leaves(q,D,unit(UP+x*sd*.2+r.normal(0,.12,(m,3))),r.uniform(.105,.150,m),r.uniform(.082,.115,m),["salal","salal","holly"],np.clip(.30+.7*t*(q[:,2]/H),.2,1),unit(o*.4+UP),.45,.16,.16,.30,.85,.46,.5,detail=True)
        if k%4==0:
            m=8; t=np.linspace(.0,1.,m); b0=e-UP*.02; b=b0+o*(.10*t)[:,None]-UP*(.05*t)[:,None]; [p.lathe([(.001,-.009,.2),(.009,-.003,.45),(.009,.004,.7),(0,.010,.9)],"besjes",w,6) for w in b]
@model("bush_huckle_a")
def huckle(p,i):
    """Red huckleberry: green twigs like a fan, tiny leaves, red berries that light up."""
    r=p.rng; H=1.7; P=[];O=[]
    for k in range(9):
        a=k*2.4; o=np.array([np.cos(a),np.sin(a),0]); c=bezier(o*.05-UP*.05,o*.25+UP*H*.7,o*r.uniform(.5,.95)+UP*H*r.uniform(.7,1.05),9); p.tube(c,np.linspace(.016,.006,9),5,"grow",paint="stem",lo=.2,hi=.55,sway=.3)
        for b in range(9):
            s,g=along(c,np.array([.25+.75*b/8])); d=unit(g[0]*.6+way(r,1)[0]+UP*.1); l=r.uniform(.25,.55); w=bezier(s[0],s[0]+d*l*.5+UP*.05,s[0]+d*l,5); p.tube(w,np.linspace(.006,.002,5),3,"grow",paint="stem",sway=.5); u,gg=along(w,np.linspace(.15,1,9)); P.append(u); O.append(gg)
    P=np.concatenate(P);O=np.concatenate(O); n=len(P); x=unit(np.cross(O,UP)+1e-6)
    for sd in (-1,1): p.leaves(P,unit(x*sd+O*.5+r.normal(0,.2,(n,3))),unit(UP+r.normal(0,.25,(n,3))),r.uniform(.050,.078,n),.040,["wijn","lime","birch"],np.clip(.45+.5*P[:,2]/H,0,1),unit(UP+r.normal(0,.2,(n,3))),.6,.12,.1,.35,.85,flutter=.9)
    k=r.permutation(n)[:60]; [p.lathe([(.001,-.010,.3),(.010,-.003,.6),(.010,.005,.8),(0,.011,1.)],"poppy",P[j]-UP*.018,6) for j in k]
@model("fern_zwaard_a","fern_zwaard_b","fern_zwaard_c")
def zwaard(p,i):
    """Sword fern: up to his chest, forty stiff fronds in a fountain."""
    r=p.rng; m=(30,24,38)[i]; R=(.95,.72,1.25)[i]
    for k in range(m):
        a=k*2.39996+r.uniform(-.2,.2); o=np.array([np.cos(a),np.sin(a),0]); u=(k+.5)/m; L=R*r.uniform(.8,1.12)*(1-.12*u); c=bezier(o*.04-UP*.04,o*L*(.22+.30*u)+UP*L*(.95-.45*u),o*L*(.72+.32*u)+UP*L*(.55-.55*u),9)
        old=u>.86; feather(p,c,["thatch","leaf_brown"] if old else ["zwaard","zwaard","fern"],L*.115,.22,30,.16+.10*(1-u),.88-.16*u,slot="grow",ao0=.30,rib=.006,first=.10,sharp=.30,droop=.05,fold=.10,paint="cocoa")
@model("flowers_zuring_a","flowers_zuring_b")
def zuring(p,i):
    """Wood sorrel: a carpet of clover leaves folded down the middle, with small white flowers."""
    r=p.rng; n=(230,170)[i]; q=np.concatenate([r.uniform(-1.,1.,(n,2)),np.full((n,1),-.02)],1); q=q[np.hypot(q[:,0],q[:,1])<1.08]; n=len(q); H=q+UP*r.uniform(.07,.17,n)[:,None]+way(r,n)*.02; a=r.uniform(0,6.28,n); s=r.uniform(.042,.062,n)
    for x,y in zip(q[::2],H[::2]): p.tube(np.stack([x,y]),[.0022,.0018],3,"grow",paint="stem",lo=.3,hi=.6,sway=.6)
    for k in range(3):
        b=a+k*2.0944; d=np.stack([np.cos(b),np.sin(b),0*b-.12],1); p.leaves(H,d,np.tile(UP,(n,1)),s,s*1.22,["zuring","zuring","clover"],np.clip(.55+.45*r.random(n),0,1),np.tile(UP,(n,1)),.6,-.16,.05,.35,.8,.68,.4)
    w=H[r.permutation(n)[:(12,20)[i]]]+UP*.05
    for k in range(5): b=k*1.2566; d=np.stack([np.cos(b)+0*w[:,0],np.sin(b)+0*w[:,0],.55+0*w[:,0]],1); p.leaves(w,d,np.tile(UP,(len(w),1)),.024,.017,["white","white","pink"],1.,np.tile(UP,(len(w),1)),.6,.1,.0,.5,.98,.6,.5)
@model("flowers_kolf_a")
def kolf(p,i):
    """Yellow lanterns of the swamp: a bright hood round a club, between leaves as long as his arm."""
    r=p.rng
    for (x,y,s) in ((0,0,1.),(.42,.25,.75),(-.35,.38,.62)):
        b=np.array([x,y,-.03])
        for k in range(11):
            a=k*2.4+x; o=np.array([np.cos(a),np.sin(a),0]); l=s*r.uniform(.42,.80); d=unit(o*r.uniform(.45,.80)+UP*.85); blad(p,np.array([b+o*.05,]),d[None],unit(np.cross(np.cross(d,UP),d))[None],l,l*.50,["salal","bush2","zuring"],.85,unit(o*.4+UP)[None],.34,.78,droop=.42,wave=.05,fold=.13,fat=.60)
        for k in range(2):
            a=1.+k*2.7+x; o=np.array([np.cos(a),np.sin(a),0]); q=b+o*.10*s; h=.34*s; p.tube(np.stack([q,q+UP*h*.6,q+UP*h]),[.014*s,.017*s,.006*s],7,"grow",paint="honey",lo=.6,hi=1.)
            kap(p,q+UP*.02*s,s,a)
@model("mushroom_gloei_a","mushroom_gloei_b")
def gloei(p,i):
    """Small bells on thin legs, in families. By day pale, at night they are lamps (slot gloei, see suits-noord.json)."""
    r=p.rng; n=(15,9)[i]; tone=("gloei","gloei2")[i]
    for k in range(n):
        a=k*2.4; d=.045+(.050,.085)[i]*np.sqrt(k)*r.uniform(.8,1.3); s=r.uniform(.55,1.15)*(1.,1.5)[i]; b=np.array([np.cos(a)*d,np.sin(a)*d,-.01]); ax=unit(UP+b*[1.8,1.8,0]+r.normal(0,.10,3)*[1,1,0]); h=.115*s; c=bezier(b,b+UP*h*.6,b+ax*h,5); p.tube(c,np.linspace(.0065,.0045,5)*s,6,"gloei",paint=tone,lo=.25,hi=.55); t=c[-1]; R=.034*s
        p.lathe([(R*.12,.006*s,.55),(R*.90,-.012*s,.85)],tone,t,12,ax,slot="gloei"); p.lathe([(R*.94,-.012*s,.95),(R*1.0,-.004*s,.75),(R*.86,.012*s,.62),(R*.50,.026*s,.55),(0,.033*s,.60)],tone,t,14,ax,slot="gloei")
@model("grass_mos_a","grass_mos_b")
def mosplek(p,i):
    """Hummocks of moss, some with spore stalks: the carpet of the giant forest. Low and deep green, grown into each other, yellow only at the tips (they were bright smooth pillows)."""
    r=p.rng; m=(17,12)[i]; c=[]
    for k in range(400):
        q=way(r,1)[0]*np.sqrt(r.random())*(1.05,.85)[i]; s=r.uniform(.12,.40)*(1.-.35*np.hypot(*q[:2]))
        if len(c)<m and all(np.hypot(*(q[:2]-w[:2]))>.52*(s+w[2]) for w in c): c.append((q[0],q[1],s))
    c=np.array(c); h=c[:,2]*r.uniform(.24,.44,len(c)); ph=r.uniform(0,6.28,(len(c),2))
    lump=lambda k,a:1+.11*np.sin(a*2+ph[k,0])+.08*np.sin(a*3+ph[k,1])
    for k,((x,y,s),hh) in enumerate(zip(c,h)):
        u=np.linspace(0,1.5,8)
        p.lathe([(s*np.cos(q)*.93,hh*np.sin(q)*.86-.03,.16+.34*np.sin(q)) for q in u]+[(0,hh*.86-.03,.50)],"zwaard",(x,y,0),16,wob=.08)
    n=(8200,8800)[i]; w=c[:,2]**2; k=r.choice(len(c),n,p=w/w.sum()); a=r.uniform(0,6.28,n); el=np.arcsin(r.uniform(0,1,n)); s=c[k,2]*lump(k,a); Q=np.stack([c[k,0]+np.cos(a)*np.cos(el)*s,c[k,1]+np.sin(a)*np.cos(el)*s,h[k]*np.sin(el)-.03],1); O=unit(np.stack([np.cos(a)*np.cos(el),np.sin(a)*np.cos(el),.6+np.sin(el)],1))
    dale=np.sin(Q[:,0]*5.1+ph[0,0])+np.sin(Q[:,1]*4.3+ph[0,1]); p.leaves(Q-O*.006,unit(O*.75+r.normal(0,.75,(n,3))),O,r.uniform(.020,.036,n)*(1.,1.28)[i],r.uniform(.011,.018,n)*(1.,1.3)[i],["zwaard","zwaard","reus_jong","mos"],np.clip(.42+.36*np.sin(el)+.10*dale,.25,.92),O,.85,.1,.1,.18,.70,slot="grow",flutter=.05)
    if i==0:
        q=Q[(el>.6)][:70]; w=q+UP*r.uniform(.04,.085,len(q))[:,None]; [p.tube(np.stack([x,y]),[.0014,.0012],3,"grow",paint="leaf_brown",sway=.6) for x,y in zip(q,w)]; [p.lathe([(.001,-.004,.4),(.0035,0,.6),(.001,.009,.8)],"honey",y,5) for y in w]


# ------------------------------------------------------------------ what the old maker can do: only its functions, it starts to work by itself when it is brought in
OLD={"__name__":"old","__file__":str(HERE/"build.py")}; _t=(HERE/"build.py").read_text(); exec(compile(_t[:_t.index("\ndef main():")],"build.py","exec"),OLD)
crown,fir,shrub,spray,star,stems,patch,litter,WIDEN,UMBRELLA,ROUND=(OLD[k] for k in "crown fir shrub spray star stems patch litter WIDEN UMBRELLA ROUND".split())
exec(compile((HERE/"naald_noord.py").read_text(),str(HERE/"naald_noord.py"),"exec"),globals())   # finer needles, for the old firs too
def grow_limb(p,a,d,L,r0,depth,out,slot,kids=(4,6),up=.25,wild=.55,shrink=.58,flat=1.,sides=8,min_=.010):
    """A limb that bends, with children along its outer half; the thinnest ones land in `out` as (points, directions)."""
    r=p.rng; d=unit(np.asarray(d,float)); side=unit(np.cross(d,r.normal(0,1,3))); e=a+d*L+UP*up*L*.35; m=a+d*L*.52+side*L*r.uniform(-.16,.16)-UP*.04*L; c=bezier(a,m,e,max(5,int(5+depth*3))); r1=r0*(.50 if depth else .30)
    p.tube(c,np.linspace(r0,max(r1,min_*.5),len(c)),max(3,sides),slot,flare=(lambda run,ang:1+.10*np.sin(ang*2+run*3.)) if sides>7 else None)
    if depth==0: out.append((c,np.gradient(c,axis=0))); return
    n=r.integers(*kids); 
    for k in range(n):
        f=.38+.62*(k+r.uniform(.2,.9))/n if k<n-1 else 1.; q,g=along(c,np.array([min(f,1.)])); a2=r.uniform(0,6.28); A,B=frame(g); s=A[0]*np.cos(a2)+B[0]*np.sin(a2); t=wild*(.5 if k==n-1 else 1.)
        grow_limb(p,q[0],unit(g[0]+s*t*r.uniform(.8,1.5)*[1,1,flat]+UP*up*.35),L*shrink*r.uniform(.75,1.2),max(min_,r1*r.uniform(.62,.95)),depth-1,out,slot,kids,up,wild,shrink,flat,max(3,sides-3),min_)
def twigpoints(out,step):
    P=[];G=[];T=[]
    for c,g in out: l=np.linalg.norm(np.diff(c,axis=0),axis=1).sum(); m=max(2,int(l/step)); t=np.linspace(.12,1.,m); q,d=along(c,t); P.append(q);G.append(d);T.append(t)
    return np.concatenate(P),np.concatenate(G),np.concatenate(T)
def shade_in(P,floor=.30):
    """Dark in the heart of a crown, light on its outside and top."""
    mid=np.array([*np.median(P[:,:2],0),np.percentile(P[:,2],35)]); w=np.maximum(np.percentile(np.abs(P-mid),96,axis=0),.3); far=np.linalg.norm((P-mid)/w,axis=1); o=unit((P-mid)/w); return np.clip(floor+(1-floor)*np.clip(far*.75,0,1)**1.3+.12*o[:,2],.18,1),unit(o+UP*.35)

# ------------------------------------------------------------------ blossom
def cloudbloom(p,P,G,per,big,names,spread=.13,slot="blossom",true=0):
    """Blossom in bunches round every twig; the outermost ones are real flowers with five petals."""
    r=p.rng; ao,soft=shade_in(P,.45); per=int(round(per*1.7)); n=len(P)*per; Q=np.repeat(P,per,0)+r.normal(0,spread,(n,3)); S=np.repeat(soft,per,0); sterren(p,Q,S*.55+r.normal(0,.55,(n,3)),big*.36*r.uniform(.8,1.2,n),names,np.clip(np.repeat(ao,per)*r.uniform(.92,1.08,n),0,1),S,slot,.35,.97,.30,.9)
    if true:
        k=np.argsort(-(P@[0,0,-1.]+r.normal(0,1.,len(P))))[:true]; H=P[k]+r.normal(0,spread*.9,(len(k),3))-UP*.03; ax=unit(H-np.append(np.median(P[:,:2],0),P[:,2].mean()+1.)-UP*.25+r.normal(0,.3,(len(k),3)))
        a=np.arange(5)*1.2566; A,B=frame(ax); d=(np.cos(a)[None,:,None]*A[:,None]+np.sin(a)[None,:,None]*B[:,None]).reshape(-1,3); X=np.repeat(ax,5,0); p.leaves(np.repeat(H,5,0)+d*.008,unit(d+X*.35),X,.055,.056,["blossom","blossom","cherry"],1.,X,.5,.12,-.05,.45,1.,.66,slot=slot,flutter=.8)
@model("tree_sakura_a","tree_sakura_b","tree_sakura_c")
def sakura(p,i):
    """Yoshino cherry: a short black trunk, limbs that go out wide and nearly flat, and a roof of blossom he walks under. b weeps to the ground."""
    r=p.rng; H,R,T,r0=((7.6,5.6,1.9,.34),(6.9,4.3,2.9,.36),(4.6,2.8,1.3,.17))[i]; z=np.linspace(-.5,T,14); q=np.clip(z/T,0,1); lean=r.uniform(0,6.28); o=np.array([np.cos(lean),np.sin(lean),0]); x=np.cross(UP,o); w=o*(T*(.20*q**1.6+.05*np.sin(q*5.)))[:,None]+x*(T*.07*np.sin(q*4.2+1.))[:,None]; w-=w[4]; path=w*[1,1,0]+np.stack([0*z,0*z,z],1)
    f,_,_=roots(r,6,.42,.45); bole(p,path,r0*(1.08-.30*q**1.5),"bark_sakura",30,lambda zz,a:f(zz,a)*(1+.07*np.sin(a*3+zz*2.6)+.04*np.sin(a*5-zz*4.)),tile=(1.0,1.0),ao=lambda zz,a:np.clip(.7+.2*zz,.5,1)); top=path[-1]; at=atline(path); out=[]; lead=(3,3,2)[i]; n=lead+(3,4,3)[i]
    for k in range(n):
        main=k<lead; a=lean+(k*6.2832/lead+r.uniform(-.35,.35) if main else 2.1+k*2.39996+r.uniform(-.4,.4)); o=np.array([np.cos(a),np.sin(a),0]); low=(k-lead+.5)/max(1,n-lead); up=((.62,1.15,.80)[i] if main else (.30,.75,.45)[i])*r.uniform(.8,1.25)          # it forks into two or three stems; thinner limbs leave the trunk below the fork, each at its own height
        s=top-UP*.10*T if main else at(T*(.52+.40*low))+o*r0*.55; grow_limb(p,s,o+UP*up,R*(.40,.50,.42)[i]*(r.uniform(1.0,1.2) if main else r.uniform(.72,1.0)),r0*(r.uniform(.58,.70) if main else r.uniform(.26,.36)),(3,2,3)[i],out,"bark_sakura",((3,5),(4,6),(3,4))[i],(.24,-.10,.26)[i],.66,.66,.60,11 if main else 8)
    P,G,_=twigpoints(out,(.155,.30,.150)[i])
    if i==1:
        # Curtains: thin strings from the ends of the limbs nearly to the ground, thick with small flowers.
        E=np.array([c[-1] for c,_ in out]); m=250; j=r.integers(0,len(E),m); Q=[];K=[]
        for q in E[j]+r.normal(0,.35,(m,3))*[1,1,.3]:
            o=unit(q*[1,1,0]); L=min(q[2]-r.uniform(.35,2.2),r.uniform(1.6,4.6)); L=max(L,.5); c=bezier(q,q+o*.55+UP*.12,q+o*.75-UP*L,8); p.tube(c,np.linspace(.010,.004,8),3,"bark_sakura"); g=max(5,int(L*7)); u,d=along(c,np.linspace(.08,1,g)); Q.append(u);K.append(d)
        Q=np.concatenate(Q);K=np.concatenate(K); cloudbloom(p,Q,K,6,.070,["cherry","cherry","blossom","pink"],.055,true=500); cloudbloom(p,P,G,4,.10,["cherry","blossom"],.13)
    else: k=r.permutation(len(P))[:(3700,0,1300)[i]]; cloudbloom(p,P[k],G[k],10,(.118,0,.105)[i],["blossom","blossom","blossom","cherry"],(.16,0,.13)[i],true=(700,0,300)[i])
    k=r.permutation(len(P))[:len(P)//6]; m=len(k); p.leaves(P[k],unit(G[k]+r.normal(0,.6,(m,3))),unit(UP+r.normal(0,.3,(m,3))),.075,.032,["leaf_brown","apple"],.8,unit(UP+r.normal(0,.2,(m,3))),.6,.1,.1,.4,.9,slot="foliage")
@model("tree_magnolia_a")
def magnolia(p,i):
    """Bare grey branches full of cups as big as his hands."""
    r=p.rng; out=[]
    for k in range(5): a=k*1.2566+r.uniform(-.3,.3); o=np.array([np.cos(a),np.sin(a),0]); grow_limb(p,o*.06-UP*.25,o*.55+UP*1.1,1.9*r.uniform(.8,1.15),.085,2,out,"bark_smooth",(5,8),.42,.85,.62,.9,8)
    E=[];X=[]
    for c,g in out: E+= [c[-1]]+([c[len(c)//2]] if r.random()<.70 else []); X+=[unit(g[-1])]+([unit(g[len(c)//2]+UP)] if len(E)>len(X)+1 else [])
    E=np.array(E); X=unit(np.array(X[:len(E)])*.45+UP); A,B=frame(X); ph=r.uniform(0,6.28,len(E))
    for ring,(m,lean,L,W) in enumerate(((6,.42,.150,.085),(5,1.05,.165,.085))):
        a=np.arange(m)*6.2832/m+ring*.5; d=(np.cos(a[None]+ph[:,None])[...,None]*A[:,None]+np.sin(a[None]+ph[:,None])[...,None]*B[:,None]).reshape(-1,3); Y=np.repeat(X,m,0); n=len(Y); D=unit(Y+d*lean); p.leaves(np.repeat(E,m,0)+d*.012,D,unit(Y*lean-d),L*r.uniform(.85,1.1,n),W,["magnolia","magnolia","blossom"],np.clip(.75+.25*r.random(n),0,1),unit(d*.6+Y),.45,.22,-.12*ring,.05,.98,.55,slot="blossom",flutter=.5,detail=True,tone=.42)
@model("tree_meidoorn_a")
def meidoorn(p,i): crown(p,5.4,1.5,3.1,WIDEN,18,1.15,(.075,.055),["apple","oak2"],1.15,.19,"bark_oak",.16,per=6,blossom=("white",.85,.075),low=1.2,twig=.016)
@model("leaves_petals_a","leaves_petals_b")
def petals(p,i):
    """What fell: a drift of petals, thick in the middle and thin at the edges."""
    r=p.rng; n=(420,190)[i]; c=r.uniform(-.8,.8,(4,2)); q=c[r.integers(0,4,n)]+r.normal(0,.42,(n,2)); P=np.concatenate([q,r.uniform(.008,.03,(n,1))],1); p.leaves(P,way(r,n),unit(UP+r.normal(0,.35,(n,3))),r.uniform(.026,.040,n),r.uniform(.024,.034,n),["blossom","blossom","cherry"],1.,np.tile(UP,(n,1)),.6,.25,-.2,.35,1.,.6,flutter=0.)
@model("flowers_lavendel_a")
def lavendel(p,i):
    r=p.rng
    for x,y,s in ((-.62,-.45,.9),(.10,-.62,.75),(.70,-.20,1.),(-.30,.25,1.05),(.45,.60,.85),(-.80,.70,.7)):
        n=42; o=way(r,n); d=np.sqrt(r.random(n)); b=np.array([x,y,-.03]); L=.46*s*r.uniform(.8,1.12,n)*(1-.18*d); D=unit(o*d[:,None]*.62+UP); T=b+o*(d*.10*s)[:,None]+D*L[:,None]
        for q,e in zip(b+o*(d*.08*s)[:,None],T): p.tube(np.stack([q,e]),[.0035,.002],3,"grow",paint="stem",lo=.3,hi=.8,sway=.6)
        m=7; t=np.tile(np.linspace(0,1,m),n); Q=np.repeat(T,m,0)-np.repeat(D,m,0)*(.10*s*(1-t))[:,None]; k=len(Q); p.leaves(Q,unit(np.repeat(D,m,0)*.8+way(r,k)),way(r,k)+UP*.4,.034,.022,["lavendel","lavendel","lilac"],np.clip(.7+.3*t,0,1),unit(np.repeat(D,m,0)+way(r,k)*.6),.6,.1,0.,.3,.95,.5,flutter=.8)
        n=70; p.blades(np.tile(b,(n,1))+way(r,n)*.07*s,way(r,n),.24*s*r.uniform(.6,1.1,n),.009,["marram","dune"],r.uniform(.3,.9,n),2)

# ------------------------------------------------------------------ heath
@model("flowers_hei_a","flowers_hei_b")
def heide(p,i):
    """Heather in bloom: low cushions against each other, purple tips on brown twigs, bare paths between them."""
    r=p.rng; c=[]
    for k in range(90):
        q=r.uniform(-1.1,1.1,2); s=r.uniform(.20,.42)
        if len(c)<(13,8)[i] and all(np.hypot(*(q-w[:2]))>.66*(s+w[2]) for w in c): c.append((*q,s))
    for x,y,s in c:
        n=int(56*(s/.3)**2); a=np.arange(n)*2.39996+r.uniform(-.2,.2,n); d=np.sqrt((np.arange(n)+.5)/n); o=np.stack([np.cos(a),np.sin(a),0*a],1); h=s*.92*r.uniform(.70,1.2,n)*(1-.42*d**2); b=np.array([x,y,-.02]); D=unit(o*(d*.75)[:,None]+UP+r.normal(0,.10,(n,3))); T=b+o*(d*s*.70)[:,None]+D*h[:,None]; B=b+o*(d*s*.45)[:,None]
        # A spike of bells of two to three centimetres, close round every twig, green needles below them.
        p.blades(B,o,h*.92,.009,["cocoa","needle","leaf_brown"],d*.75,1,ao0=.3); m=8; t=np.tile(np.linspace(.0,1.,m),n); D_=np.repeat(D,m,0); Q=np.repeat(T,m,0)-D_*(h.repeat(m)*.60*(1-t))[:,None]; k=len(Q); W=np.cross(D_,way(r,k)); W=unit(W+1e-6); Q=Q+W*.006; green=r.random(k)<np.clip(.62-1.1*t,0,1)
        for g,names,L_,W_ in ((green,["krom","spruce"],.042,.013),(~green,["hei","hei","hei","heath"],.034,.027)):
            if g.any(): p.leaves(Q[g],unit(D_[g]*.55+W[g]),unit(W[g]*.3+UP*.8),L_*r.uniform(.8,1.25,g.sum())*(1.15-.4*t[g]),W_*r.uniform(.85,1.2,g.sum())*(1.15-.4*t[g]),names,np.clip(.40+.60*t[g],0,1),unit(np.repeat(o*.5,m,0)[g]+UP),.7,.1,0.,.25,.95,.5,flutter=.35)
@model("grass_pijp_a","grass_pijp_b")
def pijp(p,i):
    """Purple moor grass: golden tussocks with thin dark ears that wave."""
    r=p.rng
    for x,y,s in (((-.55,-.4,1.),(.50,-.55,.8),(.15,.45,1.15),(-.75,.65,.7)) if i==0 else ((-.3,-.2,1.2),(.7,.5,.75))):
        n=120; o=way(r,n); d=np.sqrt(r.random(n))*.17*s; b=np.array([x,y,-.03]); p.blades(b+o*d[:,None],o,.52*s*r.uniform(.6,1.15,n),r.uniform(.008,.013,n),["straw","gold","meadow"],r.uniform(.45,1.1,n),3,lo=.15,hi=.95)
        n=16; o=way(r,n); H=r.uniform(.75,1.0,n)*s
        for q,h in zip(o,H): e=b+q*.30*h+UP*h; p.tube(bezier(b+q*.05,b+q*.08*h+UP*h*.65,e,4),[.0030,.0026,.002,.0015],3,"grow",paint="straw",sway=.9); m=8; t=np.linspace(0,1,m); p.leaves(e-UP*(.20*s*(1-t))[:,None]+q*.02,unit(way(r,m)*.35+UP),way(r,m),.050,.010,["cattail","heath"],1.,None,0,.1,0.,.3,.9,flutter=1.)
@model("bush_brem_a")
def brem(p,i): shrub(p,1.15,1.65,["krom","bush"],(.135,.045),11,.30,"brem",.95,.105,per=6,droop=-.15)
@model("bush_jenever_a","bush_jenever_b")
def jenever(p,i):
    """Juniper: dark flames of three metres, close and prickly, old ones fallen open."""
    r=p.rng; B=[];D=[];A=[];S=[];L=[]
    for x,y,H,R,lean in (((0,0,3.1,.62,.02),(.55,.25,1.9,.42,.12)) if i==0 else ((0,0,1.9,.75,.05),(-.7,.2,1.5,.55,-.28),(.65,-.3,1.35,.5,.30),(.1,.75,1.1,.45,.1))):
        p.tube(np.array([[x*.3,y*.3,-.2],[x*.8,y*.8,H*.4],[x+lean*H,y,H*.92]]),[.09,.06,.012],7,"bark_pine"); n=int(300*H*R); u=r.random(n)**.85; a=r.uniform(0,6.28,n); w=R*np.sin(np.clip(u*.86+.12,0,1)*np.pi)**.55*(1+.16*np.sin(a*3+u*9)); o=np.stack([np.cos(a),np.sin(a),0*a],1); k=r.uniform(.55,1.,n)
        B.append(np.array([x,y,0])+o*(w*k)[:,None]+np.stack([lean*u*H,0*u,.03+u*H*.97],1)); D.append(unit(o*.42+UP*1.+r.normal(0,.16,(n,3)))); A.append(np.clip(.25+.75*k**2,0,1)); S.append(unit(o+UP*.35)); L.append(r.uniform(.30,.50,n))
    B,D,A,S,L=map(np.concatenate,(B,D,A,S,L)); spray(p,B,D,L,L*.32,A,S,["krom","krom","spruce"],hang=-.05)

# ------------------------------------------------------------------ the tree line and the windy coast. The wind comes from -x: these must not be turned (spin 0)
@model("tree_krom_a","tree_krom_b")
def krom(p,i):
    """A pine the sea wind has combed all its life: the trunk lies over, all branches stream away from the wind, flat as a table on top."""
    r=p.rng; H,R=((5.6,.30),(3.4,.22))[i]; n=22; t=np.linspace(-.12,1,n); q=np.maximum(t,0); path=np.stack([H*(.95*q**1.7),.35*np.sin(q*5.)*q,H*np.where(t<0,t,1.16*q-.26*q*q*1.1)],1); rad=R*(1-.72*q)+.01; f,_,_=roots(r,5,.5,.4); bole(p,path,rad,"bark_pine",18,lambda z,a:f(z,a)*(1+.10*np.sin(a*2+z*2.2)),tile=(1.2,1.2))
    C=[];S=[]
    for k in range((17,12)[i]):
        f=.42+.58*(k+.5)/(17,12)[i]; s,g=along(path,np.array([f])); a=r.normal(0,.95); o=np.array([np.cos(a),np.sin(a)*.95,0]); L=H*r.uniform(.22,.52)*(1.15-.35*f); e=s[0]+o*L+UP*L*r.uniform(.06,.24); c=bezier(s[0],s[0]+o*L*.35+UP*L*.28,e,8); p.tube(c,np.linspace(R*.34*(1.2-f),.014,8),6,"bark_pine")
        for w in (.45,.72,1.): u,_=along(c,np.array([w])); C.append(u[0]+UP*.10+r.normal(0,.10,3)); S.append(H*.115*r.uniform(.8,1.3))
    for k in range(5): f=r.uniform(.25,.75); s,_=along(path,np.array([f])); stub(p,s[0],np.array([-.25,r.choice([-1,1]),.35]),r.uniform(.4,1.),.035)
    B=[];D=[];A=[];So=[]
    for c,s in zip(C,S):
        m=int(88*s/.5); b=ball(m,r)+r.normal(0,.14,(m,3)); b=b[b[:,2]>-.35]; m=len(b); B.append(c+b*[s*1.7,s*1.15,s*.42]*r.uniform(.5,1.,(m,1))); D.append(unit(b*[.6,.8,.4]+[1.0,0,.28]+r.normal(0,.22,(m,3)))); A.append(np.clip(.48+.5*b[:,2],.22,1)); So.append(unit(b*[.5,.8,.5]+UP*.8))
    B,D,A,So=map(np.concatenate,(B,D,A,So)); L=r.uniform(.24,.42,len(B)); spray(p,B,D,L,L*.40,A,So,["krom","krom","pine"],hang=.04)
@model("tree_grens_a","tree_grens_b")
def grens(p,i):
    """The last tree: a skirt of branches that lies in the shelter of the snow, and one or two bare flags above it that the wind has shaved on one side."""
    r=p.rng; B=[];D=[];L=[];A=[];S=[]
    for x,y,H in (((0,0,3.3),(.9,.4,2.2)) if i==0 else ((0,0,2.1),(.8,-.5,1.5),(1.3,.4,1.1))):
        z=np.linspace(-.2,H,8); path=np.stack([x+.10*H*np.clip(z/H,0,1)**2,y+0*z,z],1); p.tube(path,.075*(1-.85*np.clip(z/H,0,1))*H/2.6+.01,7,"bark_dood")
        for k in range(int(26*H)):
            u=r.random(); low=u<.62; h=H*(r.uniform(.03,.30) if low else r.uniform(.38,.98)); a=r.uniform(0,6.28) if low else r.normal(0,.55); o=np.array([np.cos(a),np.sin(a),0]); l=(r.uniform(.55,1.15) if low else (1.05-h/H*.75)*r.uniform(.5,.9))*H/2.8; s=np.array([np.interp(h,z,path[:,0]),y,h]); c=bezier(s,s+o*l*.5-UP*.05*l,s+o*l+UP*(.10*l if low else -.03),5); p.tube(c,np.linspace(.016,.005,5),3,"bark_dood"); m=max(5,int(l*11)); t=np.linspace(.15,1,m); q,g=along(c,t); x_=np.cross(UP,o); sd=np.where(np.arange(m)%2==0,1.,-1.)[:,None]; B.append(q);D.append(unit(g+x_*sd*.8+UP*.12));L.append(r.uniform(.20,.34,m));A.append(np.clip(.30+.6*t+.2*h/H,0,1));S.append(unit(np.tile(o*.4+UP,(m,1))))
    B,D,L,A,S=map(np.concatenate,(B,D,L,A,S)); spray(p,B,D,L,L*.36,A,S,["krom","spruce"],hang=.08)
@model("tree_sneeuw_a","tree_sneeuw_b")
def sneeuwspar(p,i,maat=None):
    """A spruce that carries its snow: narrow, every branch bent down under a white cushion."""
    r=p.rng; H,R,rows,tr=maat or ((15.5,2.3,27,.26),(7.2,1.65,16,.14))[i]; z=np.linspace(-.3,H,9); p.tube(np.stack([z*0,z*0,z],1),np.maximum(tr*(1-np.clip(z/H,0,1)*.97),.015),10,"bark_pine",flare=lambda run,ang:1+.5*np.exp(-run/.35)); B=[];D=[];L=[];A=[];S=[];Q=[];O=[];W=[]
    for j in range(rows):
        u=(j+r.uniform(0,.4))/rows; h=H*(.05+.93*u); wide=R*(1-u)**.9+.14; n=max(4,int(7-2.5*u))
        for k in range(n):
            a=j*1.1+k*6.2832/n+r.uniform(-.25,.25); o=np.array([np.cos(a),np.sin(a),0]); l=wide*r.uniform(.8,1.1); s=np.array([0,0,h]); e=s+o*l*.92-UP*l*(.55-.25*u); c=bezier(s,s+o*l*.55-UP*l*.12,e,6); p.tube(c,np.linspace(.014*l+.012,.006,6),4,"bark_pine"); m=max(5,int(l*7)); t=np.linspace(.18,1.,m); q,g=along(c,t); x=np.cross(UP,o); sd=np.where(np.arange(m)%2==0,1.,-1.)[:,None]
            B.append(q);D.append(unit(g+x*sd*(1.-.5*t)[:,None]-UP*.1));L.append(np.minimum((.28+.34*l*(1-t*.7))*r.uniform(.85,1.15,m),1.));A.append(np.clip(.25+.6*t+.1*u,0,1));S.append(unit(np.tile(o*.55+UP*.8,(m,1))))
            if r.random()<.88: g=max(2,int(l*3.6)); t=np.linspace(.34,.97,g)+r.uniform(-.05,.03,g); q,d=along(c,t); Q.append(q+UP*.035);O.append(d);W.append(.50*l**.5*(1.08-.45*t)*r.uniform(.62,1.2,g))
    n=11; a=np.arange(n)*2.4; B.append(np.tile([0,0,H*.945],(n,1))+np.arange(n)[:,None]*[0,0,H*.0055]);D.append(np.stack([np.cos(a)*.7,np.sin(a)*.7,a*0+.45],1));L.append(np.linspace(.50,.26,n)*(1. if i==0 else .7));A.append(np.ones(n));S.append(np.stack([np.cos(a),np.sin(a),a*0+1],1)); Q.append(np.array([[0,0,H*.988],[.05,0,H*.955]]));O.append(np.array([[1.,0,.1],[0,1.,.1]]));W.append(np.array([.24,.34])*(1. if i==0 else .75))
    B,D,L,A,S=map(np.concatenate,(B,D,L,A,S)); spray(p,B,D,L,.09+.11*L,A,S,["spruce","spruce","krom"],hang=.35); Q,O,W=map(np.concatenate,(Q,O,W)); n=len(Q)
    # The cushions: thick in the middle, rounded over the branch, thinner at the edge.
    X=unit(np.cross(O,UP)); U=np.cross(X,O); ring=np.linspace(0,2*np.pi,8)[:-1]; V=[Q+U*(W*.19)[:,None]]; N=[U]; ph=r.uniform(0,6.28,n)
    for rr,h in ((.34,.15),(.55,-.03)): 
        for a in ring: v=O*np.cos(a)*1.62+X*np.sin(a)*(.66+.10*np.sin(a*2+ph))[:,None]; V.append(Q+v*(W*rr)[:,None]+U*(W*h)[:,None]); N.append(unit(v*(.7 if rr<.4 else 1.3)+U))
    V=np.stack(V,1).reshape(-1,3); N=np.stack(N,1).reshape(-1,3); F=[[0,1+k,1+(k+1)%7] for k in range(7)]+[[1+k,8+k,8+(k+1)%7] for k in range(7)]+[[1+k,8+(k+1)%7,1+(k+1)%7] for k in range(7)]; col,sh=p.paint("wol",n,.72,.95); Y=np.array([.05]+[0.]*7+[-.30]*7)
    p.add("sneeuwlast",V,(np.array(F)[None]+np.arange(n)[:,None,None]*15).reshape(-1,3),N,np.stack([np.repeat(col,15),np.clip(np.repeat(sh,15)+np.tile(Y,n),.01,.99)],1),None,np.stack([np.tile([1.]*8+[.62]*7,n),np.full(15*n,.8)],1))

# ------------------------------------------------------------------ the pine wood
@model("tree_lariks_a","tree_lariks_b")
def lariks(p,i): H=(22.,13.)[i]; fir(p,H,(3.7,2.9)[i],(38,28)[i],(.31,.19)[i],(["lariks","lariks","gold"],["lariks","lariks2","lariks2"])[i],(.16,.08)[i],(.20,.12)[i],.92,.74)
@model("tree_dor_a")
def dor(p,i):
    """A dead tree of silver: the top broken off in splinters, holes of the woodpecker, stumps of branches."""
    r=p.rng; H=13.5; path=wander(r,H,-.8,40,.02,.25); z=path[:,2]; rad=.36*(1-.52*np.clip(z/H,0,1))+.02; f,_,_=roots(r,6,.55,.6); rib=ribs(r,9,.05); bole(p,path,rad,"bark_dood",30,lambda zz,a:f(zz,a)*rib(zz,a),tile=(1.3,2.6)); top=path[-1]; at=atline(path)
    for k in range(9): a=k*.698; o=np.array([np.cos(a),np.sin(a),0]); q=top+o*rad[-1]*.80-UP*.35; p.tube(np.stack([q,q+UP*r.uniform(.5,1.5)-o*.05]),[.075,.004],5,"bark_dood")
    for k in range(26): h=H*r.uniform(.22,.95); a=r.uniform(0,6.28); o=np.array([np.cos(a),np.sin(a),r.uniform(-.3,.25)]); stub(p,at(h)+o*.12,o,r.uniform(.5,2.4)*(1.2-h/H*.6),r.uniform(.03,.065))
    for h,a in ((5.6,.4),(7.1,-.5),(8.0,.7)): o=np.array([np.cos(a),np.sin(a),0]); c=at(h)+o*np.interp(h,z,rad)*1.0; p.lathe([(.001,-.02,0),(.05,.0,.05),(.075,.012,.35)],"cocoa",c,10,o)
@model("trunk_wortel")
def wortel(p,i):
    """A spruce the storm laid down: the plate of roots stands up twice as high as he is, with a hollow behind it."""
    r=p.rng; n=30; x=np.linspace(-.3,17.,n); path=np.stack([x,.15*np.sin(x*.4),.62-.012*x+.02*np.sin(x)],1); bole(p,path,.36*(1-.62*np.clip(x/17,0,1)),"bark_pine",22,tile=(1.2,1.2)); C=np.array([-.15,0,.75])
    for k in range(34):
        a=k*2.39996; o=np.array([0,np.cos(a),np.sin(a)]); L=r.uniform(1.0,2.0)*(1. if o[2]>-.2 else .55); m=8; t=np.linspace(0,1,m); c=C+o*(L*t)[:,None]+np.stack([-.25*t+.22*np.sin(t*5+k)*t,.18*np.sin(t*6+k*2)*t,.16*np.cos(t*5+k)*t],1); c[:,2]=np.maximum(c[:,2],-.1); p.tube(c,np.linspace(.13,.012,m)*r.uniform(.6,1.2),6,"bark_dood")
        for g in range(2): j=r.integers(3,7); e=c[j]+unit(o+r.normal(0,.7,3))*r.uniform(.25,.6); p.tube(np.stack([c[j],(c[j]+e)/2+r.normal(0,.05,3),e]),[.022,.014,.004],4,"bark_dood")
    # Earth that came along, and moss and ferns that found it.
    m=22; n=13; u=np.linspace(0,1,n)[:,None]*np.ones(m+1); a=np.linspace(0,2*np.pi,m+1)[None]*np.ones((n,1)); w=1.28*(1+.12*np.sin(a*3+1)+.08*np.sin(a*7)); V=np.stack([-.10-.42*(1-u**2)+.07*np.sin(a*5+u*9),np.cos(a)*w*u,.78+np.sin(a)*w*u],2); V[...,2]=np.maximum(V[...,2],-.15); q=(np.arange(n-1)[:,None]*(m+1)+np.arange(m)[None]).ravel(); T=np.concatenate([np.stack([q,q+1,q+m+2],1),np.stack([q,q+m+2,q+m+1],1)]); N=unit(np.stack([-1.+0*u,np.cos(a)*u*.9,np.sin(a)*u*.9],2)); k=n*(m+1); p.add("foliage",V.reshape(-1,3),T,N.reshape(-1,3),np.stack([np.full(k,(grow.COLUMN["cocoa"]+.5)/grow.WIDE),np.clip(.35+.25*np.sin(a*9+u*14),.05,.9).ravel()],1),None,np.ones((k,2))); p.add("foliage",V.reshape(-1,3)+[.16,0,0],T,-N.reshape(-1,3),np.stack([np.full(k,(grow.COLUMN["cocoa"]+.5)/grow.WIDE),np.full(k,.25)],1),None,np.ones((k,2)))
    n=520; f=r.uniform(.4,15.,n); a=r.normal(np.pi/2,.75,n); R=.36*(1-.62*f/17); Q=np.stack([f,.15*np.sin(f*.4)+np.cos(a)*R,.62-.012*f+.02*np.sin(f)+np.sin(a)*R],1); O=np.stack([0*a,np.cos(a),np.sin(a)],1); p.leaves(Q,unit(O*.4+r.normal(0,.6,(n,3))),O,.085,.055,["mos","mos","lime"],.85,O,.7,.2,.1,.2,.9,slot="foliage",flutter=.1)
    for k in range(9): f=1.+k*1.6; stub(p,np.array([f,.15*np.sin(f*.4),.62]),np.array([.35,r.normal(0,1),abs(r.normal(.6,.6))]),r.uniform(.4,1.3),.03)
@model("bush_bosbes_a","bush_bosbes_b")
def bosbes(p,i):
    """Blueberries knee high: small leaves, green on their way to red, and berries to pick."""
    r=p.rng; n=(150,120)[i]; q=np.concatenate([r.uniform(-1.05,1.05,(n,2)),np.full((n,1),-.03)],1); o=way(r,n); h=r.uniform(.20,.40,n); E=q+UP*h[:,None]+o*(h*.4)[:,None]
    for a,b in zip(q,E): p.tube(np.stack([a,(a+b)/2+r.normal(0,.02,3),b]),[.004,.003,.002],3,"grow",paint="stem",lo=.2,hi=.6,sway=.4)
    m=15; t=np.tile(np.linspace(.3,1.05,m),n); Q=np.repeat(q,m,0)+np.repeat(E-q,m,0)*t[:,None]; k=len(Q); Q=Q+r.normal(0,.035,(k,3))*[1,1,.3]; p.leaves(Q,unit(way(r,k)+UP*.35),unit(UP+r.normal(0,.35,(k,3))),r.uniform(.040,.060,k),.034,(["bush","lime","bush","leaf_red"],["leaf_red","leaf_orange","bush"])[i],np.clip(.35+.6*t,0,1),unit(UP+r.normal(0,.2,(k,3))),.7,.16,.1,.3,.9,flutter=.6)
    [p.lathe([(.001,-.010,.25),(.011,-.002,.55),(.009,.006,.8),(0,.009,.6)],"besjes",E[j]-UP*.03+r.normal(0,.03,3)*[1,1,.2],6) for j in r.permutation(n)[:34]]

# ------------------------------------------------------------------ old wood and meadow
@model("tree_eik_oud_a")
def eikoud(p,i):
    """The oldest oak: a trunk five boys cannot reach round, limbs as thick as trees that nearly touch the ground, and moss and ferns on all of it."""
    r=p.rng; crown(p,13.6,3.6,9.6,WIDEN,40,2.3,(.27,.185),["oak","oak","oak2"],.60,.62,"bark_oud",.05,lift=.34,low=2.4,split=.5,per=11,twig=.022); z=np.linspace(-1.2,5.2,34); path=np.stack([.10*np.sin(z*.7),.12*np.cos(z*.6)-.12,z],1); rad=1.12*(1-.10*np.clip(z,0,9))+.02; f,at_,h_=roots(r,8,.55,.85); kn=r.uniform(0,6.28,6)
    shape=lambda zz,a:f(zz,a)*(1+.09*np.sin(a*3+zz*1.1+kn[0])+.06*np.sin(a*5-zz*2.3+kn[1])+.05*np.sin(a*9+zz*3.1+kn[2])); bole(p,path,rad,"bark_oud",56,shape,tile=(1.7,1.7),ao=lambda zz,a:np.clip(.6+.12*zz,.5,1)); cushions(p,path,rad,shape,130,4.5)
    for k in range(5):
        a=k*1.2566+.4; o=np.array([np.cos(a),np.sin(a),0]); x=np.cross(UP,o); s=o*.5+UP*r.uniform(2.6,3.8); e=o*r.uniform(6.2,8.2)+x*r.uniform(-1.5,1.5)+UP*r.uniform(1.7,3.4); c=bezier(s,o*3.6+UP*r.uniform(3.4,4.6)+x*r.uniform(-1.2,1.2),e,16); bole(p,c,np.linspace(.42,.09,16),"bark_oud",14,lambda zz,a_:1+.10*np.sin(a_*2+3.*zz),tile=(1.3,1.3)); m=130; u,g=along(c,r.uniform(.02,.8,m)); R_=np.interp(np.linspace(0,1,m),[0,1],[.36,.16]); O=unit(UP+r.normal(0,.5,(m,3))); p.leaves(u+O*.24,unit(r.normal(0,1,(m,3))),O,.10,.07,["mos","mos","lime"],.8,O,.7,.2,.1,.2,.9,slot="foliage",flutter=.1)
        for q in range(4): u,_=along(c,np.array([.12+.15*q])); b=u[0]+UP*.30
        for h in range(5): a2=h*1.3+k; d=np.array([np.cos(a2),np.sin(a2),0]); cc=bezier(b,b+d*.22+UP*.30,b+d*.50+UP*.04,7); feather(p,cc,["fern","zwaard"],.10,.24,14,.25,.9,ao0=.5,rib=.004,paint="cocoa")
@model("tree_knotwilg_a")
def knotwilg(p,i):
    """A pollard willow by the ditch: a fat knotty head and a broom of straight shoots."""
    r=p.rng; z=np.linspace(-.5,2.45,18); path=np.stack([.10*np.sin(z*1.3),.06*np.cos(z),z],1); t=np.clip(z/2.4,0,1); rad=.36+.05*np.exp(-t*6)+.16*np.exp(-((z-2.15)/.30)**2)-.10*np.clip((z-2.2)/.25,0,1); k=r.uniform(0,6.28,4); bole(p,path,rad,"bark_oud",28,lambda zz,a:1+.08*np.sin(a*4+zz*2+k[0])+.06*np.sin(a*7-zz*3+k[1])+.12*np.exp(-((zz-2.15)/.35)**2)*np.sin(a*6+k[2])*np.sin(zz*7+a*2),tile=(1.3,1.3)); p.lathe([(.50,0,.3),(.34,.13,.4),(0,.20,.4)],"cocoa",(0,0,2.38),14,slot="foliage"); Q=[];D=[]
    for j in range(64):
        a=j*2.39996; e=np.sqrt((j+.5)/64); o=np.array([np.cos(a),np.sin(a),0]); s=o*.42*e+UP*(2.42-.22*e*e); d=unit(o*e*.95+UP); L=r.uniform(2.1,3.4)*(1-.15*e); c=bezier(s,s+d*L*.5+o*.05,s+d*L+o*.25*e-UP*.12*L*e,8); p.tube(c,np.linspace(.024,.006,8),4,"bark_smooth"); m=int(L*13); u,g=along(c,np.linspace(.10,1,m)); Q.append(np.repeat(u,4,0));D.append(np.repeat(g,4,0))
    Q=np.concatenate(Q);D=np.concatenate(D); n=len(Q); ao,soft=shade_in(Q,.38); W=way(r,n); p.leaves(Q,unit(D*.8+W+UP*-.05),unit(W*.2+UP+r.normal(0,.3,(n,3))),r.uniform(.15,.24,n),.042,["willow","willow","marram"],ao,soft,.6,.1,.15,.3,.92,slot="foliage",flutter=1.2)
# ------------------------------------------------------------------ tundra and steppe
@model("flowers_wol_a","flowers_wol_b")
def wol(p,i):
    """Cotton grass: white tufts on thin stems, all blown the same way."""
    r=p.rng; n=(38,20)[i]; c=r.uniform(-.7,.7,(3,2)); q=np.concatenate([c[r.integers(0,3,n)]+r.normal(0,.30,(n,2)),np.full((n,1),-.03)],1); H=r.uniform(.24,.42,n); T=q+UP*H[:,None]+way(r,n)*.04
    for a,b in zip(q,T): p.tube(np.stack([a,(a+b)/2+r.normal(0,.01,3),b]),[.0026,.0022,.0018],3,"grow",paint="toendra",sway=.8)
    m=20; b=ball(m,r); k=len(T)*m; O=np.tile(b,(len(T),1)); Q=np.repeat(T,m,0)+O*[.012,.012,.016]+[.006,0,0]; p.leaves(Q,unit(O*.8+[.35,.05,-.30]+r.normal(0,.35,(k,3))),unit(O+r.normal(0,.3,(k,3))),r.uniform(.026,.040,k),.026,"wol",np.clip(.8+.2*O[:,2],0,1),unit(O+UP*.5),.8,.1,.2,.6,1.,.55,flutter=.9)
    m=260; p.blades(patch(r,m,.9)[:m],way(r,m),r.uniform(.12,.27,m),.009,["toendra","leaf_brown","dwerg"],r.uniform(.3,1.,m),2)
@model("grass_rood_a","grass_rood_b")
def rood(p,i):
    """Tundra in autumn: a low carpet of red, ochre and pale green that rolls a little, lichen like small corals, leaves of dwarf birch no higher than his ankle."""
    r=p.rng; n=(1500,1050)[i]; q=patch(r,n,1.05,.25)[:n]; n=len(q); w=r.uniform(-1.1,1.1,(9,2)); k=np.argmin(((q[:,None,:2]-w[None])**2).sum(2)+r.normal(0,.03,(n,9)),1); lump=np.exp(-((q[:,:2]-w[k])**2).sum(1)/.10); q[:,2]=-.01+.085*lump*r.uniform(.5,1.1,n); O=unit(np.concatenate([(q[:,:2]-w[k])*1.6,np.full((n,1),.55)],1))
    for c,names in enumerate((["rood_mos","rood_mos","dwerg"],["toendra","mos","straw"],["rood_mos","leaf_red","heath"])):
        g=k%3==c
        if g.any(): p.leaves(q[g],unit(O[g]*.8+r.normal(0,.55,(g.sum(),3))),unit(np.cross(O[g],r.normal(0,1,(g.sum(),3)))),r.uniform(.040,.070,g.sum()),r.uniform(.024,.038,g.sum()),names,np.clip(.35+.65*lump[g],0,1),O[g],.75,.1,.1,.15,.85,flutter=.06)
    n=(240,300)[i]; q=np.concatenate([r.uniform(-1.1,1.1,(n,2)),r.uniform(.04,.15,(n,1))],1); p.leaves(q,way(r,n)+UP*.3,unit(UP+r.normal(0,.3,(n,3))),r.uniform(.034,.050,n),.040,["dwerg","leaf_red","gold","leaf_orange"],np.clip(.5+q[:,2]*4,0,1),np.tile(UP,(n,1)),.6,.15,.1,.3,.95,flutter=.3)
    n=230; w=r.uniform(-1.,1.,(6,2)); q=np.concatenate([w[r.integers(0,6,n)]+r.normal(0,.10,(n,2)),np.full((n,1),.0)],1); p.leaves(q,unit(UP+way(r,n)*.8),way(r,n),r.uniform(.050,.085,n),.022,"korst",.9,unit(UP+way(r,n)*.5),.6,0.,.3,.2,.85,flutter=.02)
@model("grass_toendra_a")
def toendra(p,i):
    r=p.rng
    for x,y,s in ((-.6,-.5,1.),(.45,-.35,.8),(-.1,.55,1.1),(.8,.6,.7)): n=95; o=way(r,n); d=np.sqrt(r.random(n))*.14*s; p.blades(np.array([x,y,-.03])+o*d[:,None],o,.32*s*r.uniform(.6,1.15,n),r.uniform(.007,.011,n),["toendra","straw","toendra","leaf_brown"],r.uniform(.4,1.2,n),2,lo=.15,hi=.95)
@model("bush_dwerg_a")
def dwerg(p,i): shrub(p,.95,.55,["dwerg","dwerg","leaf_red","leaf_orange","gold"],(.075,.062),11,.55,per=7,droop=-.1)
@model("grass_veer_a","grass_veer_b")
def veer(p,i):
    """Feather grass: silver plumes as long as his arm that the wind lays down in waves."""
    r=p.rng
    for x,y,s in (((-.5,-.45,1.),(.55,-.3,.85),(0,.55,1.1)) if i==0 else ((-.2,.1,1.15),(.75,-.6,.7))):
        b=np.array([x,y,-.03]); n=100; o=way(r,n); p.blades(b+o*(np.sqrt(r.random(n))*.12*s)[:,None],o,.42*s*r.uniform(.6,1.15,n),r.uniform(.0045,.008,n),["straw","thatch","straw","veer"],r.uniform(.3,.8,n),2,lo=.10,hi=.72,slot="steppe"); n=34; o=unit(way(r,n)*.7+[.55,.15,0]); H=r.uniform(.62,.90,n)*s
        # stem, then the plume: three silver hairs that part a little and bow over together; one broad strip each looked like a garden lily
        for q,h in zip(o,H): p.tube(np.stack([b+q*.04,b+q*.10*h+UP*h*.62]),[.0024,.0016],3,"steppe",paint="straw",sway=.7)
        S=b+o*(.10*H)[:,None]+UP*(H*.62)[:,None]; e=r.uniform(.8,1.2,n)
        for q,(l,w,up,lo) in enumerate(((.76,.0100,-.02,.25),(.66,.0085,.02,.45),(.58,.0085,.05,.55))): p.blades(S+UP*(H*up)[:,None],unit(o+way(r,n)*(.10,.34,.40)[q]),H*l*r.uniform(.88,1.1,n),w*r.uniform(.8,1.2,n),["veer","veer","wol"],e*r.uniform(.85,1.2,n),(4,3,3)[q],lo=lo,hi=.92,ao0=.85,flutter=1.4,slot="steppe")
@model("grass_steppe_a","grass_steppe_b")
def steppegras(p,i):
    """Dry grass of the steppe, straw and not lawn: a tufts, thick at the foot; b thin and low between them, so that the ground shows through."""
    r=p.rng
    for x,y,s in (((-.55,-.4,1.),(.5,-.5,.8),(.1,.5,1.1),(.8,.45,.65)) if i==0 else ()):
        n=84; o=way(r,n); p.blades(np.array([x,y,-.03])+o*(np.sqrt(r.random(n))*.10*s)[:,None],o,.46*s*r.uniform(.5,1.1,n),r.uniform(.006,.010,n),["straw","straw","thatch","veer"],r.uniform(.4,1.1,n),2,lo=.12,hi=.90,slot="steppe")
        n=9; o=way(r,n); H=.62*s*r.uniform(.8,1.1,n)
        for q,h in zip(o,H): b=np.array([x,y,-.02])+q*.04; e=b+q*.16*h+UP*h; p.tube(np.stack([b,(b+e)/2-q*.02,e]),[.0020,.0017,.0013],3,"steppe",paint="straw",sway=.8); m=7; w=way(r,m); p.leaves(e-(e-b)*np.linspace(0,.26,m)[:,None],unit(w*.45+UP),w,.036,.009,["veer","thatch"],1.,None,0,.1,.1,.4,.95,flutter=.9,slot="steppe")
    if i==1: n=250; q=np.concatenate([r.uniform(-1.,1.,(n,2)),np.full((n,1),-.02)],1); near=np.clip(.5+.5*np.sin(q[:,0]*4.1+1.)*np.sin(q[:,1]*3.7),0,1); q=q[near>.22]; n=len(q); p.blades(q,way(r,n),r.uniform(.12,.34,n),r.uniform(.006,.010,n),["straw","thatch","veer","toendra"],r.uniform(.4,1.2,n),2,lo=.15,hi=.88,slot="steppe")

# ------------------------------------------------------------------ the cold sea
@model("kelp_a","kelp_b")
def kelp(p,i):
    """A wood under water: stems of ten metres that stand up on their floats, with blades like flags in the current."""
    r=p.rng
    for x,y,H in (((0,0,10.5),(.7,.5,8.),(-.6,.6,9.2)) if i==0 else ((0,0,6.2),(.5,-.4,5.))):
        n=int(H*3.2); t=np.linspace(0,1,n); ph=r.uniform(0,6.28,2); c=np.stack([x+.35*np.sin(t*5+ph[0])*t+.9*t**2,y+.30*np.sin(t*4+ph[1])*t,H*t-.1],1); p.tube(c,np.linspace(.030,.012,n),6,"kelp",paint="kelp",lo=.2,hi=.6,sway=1.); m=int(H*7.5); f=np.linspace(.08,1.,m); q,g=along(c,f); a=np.arange(m)*2.4; o=unit(np.stack([np.cos(a)+.8,np.sin(a),0*a+.25],1))
        [p.lathe([(.001,-.05,.3),(.030,-.015,.6),(.034,.015,.8),(.001,.055,.9)],"kelp",w+d*.05,7,unit(d+UP*.5),slot="kelp") for w,d in zip(q,o)]
        L=r.uniform(.7,1.15,m)*(1.1-.2*f); B=q+o*.10; S=unit(np.cross(o,UP)); V=[];N=[];Y=[];Z=[];k=6
        for j in range(k):
            u=j/(k-1); w=(.125*np.sin(np.clip(u*.88+.10,0,1)*np.pi)**.7)*(1+.0*u); mid=B+o*(L*u)[:,None]-UP*(L*.28*u*u)[:,None]+S*(.05*np.sin(u*7+a))[:,None]
            for s in (-1,1): V.append(mid+S*(w*s)+UP*(.02*np.sin(u*14+a*s))[:,None]); N.append(unit(UP+S*.3*s+o*.2)); Y.append(np.clip(.35+.5*u+.12*np.sin(u*20),0,1)+0*f); Z.append(1-.9*u+0*f)
        V=np.stack(V,1).reshape(-1,3); N=np.stack(N,1).reshape(-1,3); F=[]; [F.extend([[2*j,2*j+1,2*j+3],[2*j,2*j+3,2*j+2]]) for j in range(k-1)]; p.add("kelp",V,(np.array(F)[None]+np.arange(m)[:,None,None]*2*k).reshape(-1,3),N,np.stack([np.full(len(V),(grow.COLUMN["kelp"]+.5)/grow.WIDE),np.stack(Y,1).ravel()],1),None,np.stack([np.repeat(np.clip(.45+.55*f,0,1),2*k),np.stack(Z,1).ravel()],1))
@model("mossel_a")
def mossel(p,i):
    """A bank of mussels: blue-black shells on edge, close together, with a few white ones of barnacles."""
    r=p.rng; n=210; q=litter(r,n,.80)
    for k in range(n):
        h=.05*np.exp(-(np.hypot(*q[k,:2])/.55)**2)+.012; ax=unit(way(r,1)[0]*.8+UP*r.uniform(.4,1.)); s=r.uniform(.7,1.25); p.lathe([(.001,-.050*s,.0),(.020*s,-.020*s,.05),(.025*s,.012*s,.18),(.001,.050*s,.55)],"besjes" if k%9 else "korst",q[k]+UP*h,6,ax,slot="grow")
@model("wad_hoop_a")
def hoop(p,i):
    """What the lugworm leaves: a low heap of thin strings of mud, dropped over each other, each with its small pit beside it. The colour is the floor's own (suit wad)."""
    r=p.rng
    for k in range(9):
        x,y=r.uniform(-1.,1.,2); big=r.uniform(.75,1.2); f=r.uniform(0,6.28,4); m=86; t=np.linspace(0,1,m); a=t*2*np.pi*r.uniform(5.5,8.)+f[0]; R=(.034-.020*t+.011*np.sin(a*.37+f[1])+.007*np.sin(a*1.31+f[2]))*big
        c=np.stack([x+np.cos(a)*R+.012*big*np.sin(t*7.+f[3]),y+np.sin(a)*R*.85+.010*big*np.cos(t*9.+f[1]),(.002+.019*np.sin(np.clip(t*1.25,0,1)*1.5708)*(1-(R/(.055*big))**2*.6)+.0022*np.sin(a*2.7+f[2]))*big],1); p.tube(c,np.where(np.arange(m)>m-4,.0015,.0034)*big,5,"wad",ao=.92)
        n=12; g=np.linspace(0,2*np.pi,n+1)[:-1]; p.lathe([(.040*big,.000,.8),(.026*big,.0035,.8),(.015*big,.001,.55),(0,-.006,.35)],"cocoa",(x+.11*np.cos(f[0]),y+.11*np.sin(f[0]),.001),n,slot="wad")


# ------------------------------------------------------------------ what floats in the air (IslandDriftNoord.inl): one piece each, round its own middle, a little bigger than life so that he sees it
@model("leaves_val_bloesem","leaves_val_blad")
def val(p,i):
    """A petal; a leaf of autumn."""
    L,W=((.052,.046),(.115,.085))[i]; p.leaves(np.array([[-L*.5,0,0]]),np.array([[1.,0,0]]),np.array([[0,0,1.]]),L,W,(["blossom"],["gold"])[i],1.,UP[None],.4,(.30,.14)[i],-.25,(.75,.45)[i],1.,(.6,.45)[i],flutter=0.,detail=True)
@model("leaves_val_lariks")
def valnaald(p,i):
    """A tuft of golden needles."""
    r=p.rng; n=7; p.leaves(np.zeros((n,3)),unit(way(r,n)+np.stack([0*r.random(n),0*r.random(n),r.uniform(-.3,.5,n)],1)),way(r,n)+UP,r.uniform(.035,.055,n),.0065,["gold","lariks2"],1.,np.tile(UP,(n,1)),.7,.1,0.,.6,1.,.5,flutter=0.)
@model("leaves_val_zaad")
def valzaad(p,i):
    """A seed under its parachute."""
    n=13; a=np.arange(n)*2.4; o=np.stack([np.cos(a),np.sin(a),0*a],1); p.leaves(np.tile([0,0,.0],(n,1)),unit(o+UP*.55),unit(UP-o*.4),.034,.0085,["wol"],1.,np.tile(UP,(n,1)),.8,.1,.1,.8,1.,.75,flutter=0.)
    p.tube(np.array([[0,0,.002],[0,0,-.034]]),[.0016,.0012],3,"grow",paint="wol",lo=.6,hi=.7); p.lathe([(.001,-.046,.2),(.0042,-.040,.3),(.001,-.032,.4)],"straw",(0,0,0),5)
@model("leaves_val_sneeuw")
def valsneeuw(p,i):
    """A handful of loose snow grains that travel together over the ground."""
    r=p.rng; n=16; q=np.stack([r.normal(0,.22,n),r.normal(0,.10,n),r.uniform(0,.12,n)],1)
    for k in range(n): h=r.uniform(.006,.014); p.lathe([(.0005,-h,.8),(h,0,1.),(.0005,h,1.)],"white",q[k],4,unit(way(r,1)[0]+UP))
@model("mushroom_vuurvlieg")
def vuurvlieg(p,i): p.lathe([(.001,-.020,.6),(.013,-.010,.9),(.016,.004,1.),(.010,.016,.9),(.001,.022,.6)],"gloei",(0,0,0),8,np.array([1.,0,0]),slot="gloei")


# ------------------------------------------------------------------ the small wonders
exec(compile((HERE/"wonder_noord.py").read_text(),str(HERE/"wonder_noord.py"),"exec"),globals())
exec(compile((HERE/"meer_noord.py").read_text(),str(HERE/"meer_noord.py"),"exec"),globals())     # young ones, old ones, fallen ones
exec(compile((HERE/"bloem_noord.py").read_text(),str(HERE/"bloem_noord.py"),"exec"),globals())   # flowers of one country only
exec(compile((HERE/"weide_noord.py").read_text(),str(HERE/"weide_noord.py"),"exec"),globals())   # the flowers of the meadow, each kind with its own build
exec(compile((HERE/"wad_noord.py").read_text(),str(HERE/"wad_noord.py"),"exec"),globals())   # flowers of one country only
exec(compile((HERE/"ijs_noord.py").read_text(),str(HERE/"ijs_noord.py"),"exec"),globals())   # what lies on the ice
exec(compile((HERE/"vlinder_noord.py").read_text(),str(HERE/"vlinder_noord.py"),"exec"),globals())   # four butterflies of the cool half
exec(compile((HERE/"midden_noord.py").read_text(),str(HERE/"midden_noord.py"),"exec"),globals())   # the storey between the grass and the trees

# ------------------------------------------------------------------ out
def eigen(p):
    """Stone, clay, bone and ice wear pictures in their own space: where a corner lies, in metres, takes the place of the UVs."""
    for slot in ("kei","klei","bot","ijs"):
        if slot in p.parts: p.parts[slot]=[(V,T,N,V[:,:2].copy(),np.stack([V[:,2],0*V[:,2]],1),C) for V,T,N,A,B,C in p.parts[slot]]
NIEUW,OUD=(ART.parents[1]/"tmp"/k for k in ("nieuw","oud"))          # both inside this work folder
def ruil(name):
    """The new files of a model take the place of the old ones. The files of older rounds are write-protected and held by every copy (hard links): never write into one, never lift the protection, only move our own name for it aside."""
    OUD.mkdir(parents=True,exist_ok=True); stamp=time.strftime("%d%H%M%S")
    for e in ("","_wood","_foliage","_blossom"):
        f="SM_%s%s.fbx"%(name,e)
        if (ART/f).exists(): os.rename(ART/f,OUD/("%s-%s"%(stamp,f)))
        if (NIEUW/f).exists(): os.rename(NIEUW/f,ART/f)
def main():
    todo=[a for a in (sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else [])]; ART.mkdir(parents=True,exist_ok=True); NIEUW.mkdir(parents=True,exist_ok=True); part,parts=0,1
    if todo and "/" in todo[0]: part,parts=(int(x) for x in todo.pop(0).split("/"))          # 0/3 names...: three programs side by side, each its share
    try: grow.paints(ART/"T_Paints.png")
    except ImportError: print("NOORD no PIL here: the picture of the paints stays as it is")
    stamps={}; [stamps.update(json.loads(f.read_text())) for f in sorted(ART.glob("stamps-noord*.json"),key=lambda f:f.stat().st_mtime)]; book=ART/("stamps-noord%s.json"%("" if parts==1 else part)); mine=json.loads(book.read_text()) if book.exists() else {}; total=0; turn=-1
    NAALD=(HERE/"naald_noord.py").read_text(); core=inspect.getsource(grow.Plant)+inspect.getsource(export)
    helpers=[f for n,f in sorted(globals().items()) if inspect.isfunction(f) and f.__module__=="__main__" and f not in [m[0] for m in MADE.values()] and n not in ("main","model")]
    def uses(src,seen):
        for h in helpers:
            if h not in seen and h.__name__+"(" in src: seen.append(h); uses(inspect.getsource(h),seen)
        return seen
    for name,(f,i) in MADE.items():
        if todo and not any(name.startswith(t) for t in todo): continue
        src=name+VERS+NAALD if name in OPNIEUW else inspect.getsource(f)+(NAALD if any(w in inspect.getsource(f) for w in ("fir(","crown(","spray(")) else ""); mark=hashlib.md5((core+src+"".join(inspect.getsource(h) for h in uses(src,[]))+str(GROEN)).encode()).hexdigest()[:12]
        turn+=1
        if turn%parts!=part or stamps.get(name)==mark: continue          # who makes what hangs on the list alone, never on what a neighbour has just finished
        p=Plant(100+int(hashlib.md5(name.encode()).hexdigest()[:4],16)); f(p,i); eigen(p); got=set(p.parts); tris={}
        woods=sorted(s for s in got if s.startswith("bark")); blossom=[s for s in got if s=="blossom"]; rest=sorted(got-set(woods)-set(blossom))
        if name.startswith("tree_") or (name.startswith("bush_") and woods) or (woods and rest):
            for ending,slots in (("_wood",woods),("_foliage",rest),("_blossom",blossom)):
                if slots: tris[ending]=export(p,name,NIEUW,slots,ending)
        elif name.startswith("bush_"): tris["_foliage"]=export(p,name,NIEUW,None,"_foliage")
        else: tris[""]=export(p,name,NIEUW)
        ruil(name)
        total+=sum(tris.values()); mine[name]=mark; book.write_text(json.dumps(mine,indent=0)); print("NOORD %-20s %s"%(name,"  ".join("%s %d"%(k or "all",v) for k,v in tris.items())),flush=True)
    print("NOORD total",total)
if __name__=="__main__": main()
