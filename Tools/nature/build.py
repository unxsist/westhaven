"""Everything that grows on Westhaven, made by script. Run: blender -b --factory-startup --python build.py -- [names...]
Writes Art/Land/SM_<name>[_wood|_foliage|_blossom].fbx and Art/Land/T_Paints.png. Metres, Z up, the foot at zero.
Only a model whose recipe changed is written again (digest in Art/Land/stamps.json)."""
import sys,json,hashlib,inspect
from pathlib import Path
import numpy as np
HERE=Path(__file__).resolve().parent; sys.path.insert(0,str(HERE))
import grow
from grow import Plant,unit,frame,ball,bezier,UP,export
ART=HERE.parents[1]/"Art"/"Land"
MADE={}
PALM=13.2
def model(*names,**kw):
    def take(f):
        for i,n in enumerate(names): MADE[n]=(f,i,kw)
        return f
    return take


# ------------------------------------------------------------------ trees with leaves
def crown(p,H,first,R,shape,blobs,size,leaf,paint,dens=1.,trunk=.35,bark="bark_oak",lean=.03,droop=0.,lift=.55,flat=.8,per=10,fold=.18,top=.0,blossom=None,twig=.03,forks=0,skirt=.35,split=.62,low=2.6):
    """A trunk, a limb to every clump of leaves, and the clumps: together they fill the outline `shape`."""
    r=p.rng
    # The trunk goes up with a few bends; it gets thin where the crown ends.
    n=14; z=np.linspace(-.25,H*(.80+top),n); t=np.clip(z/H,0,1)
    wx=np.cumsum(r.normal(0,1,n)); wy=np.cumsum(r.normal(0,1,n)); wx-=wx[0]; wy-=wy[0]
    path=np.stack([wx*lean*H*.10*t**.8,wy*lean*H*.10*t**.8,z],1)
    rad=trunk*(1-t/(.80+top)*.93)**.85
    rad=np.maximum(rad,.02)
    ph=r.uniform(0,6.28);
    p.tube(path,rad,16,bark,flare=lambda run,ang:1+.55*np.exp(-run/(.28+trunk*.7))*(1+.45*np.sin(ang*5+ph)*np.exp(-run/.7))+.05*np.sin(ang*3+run*2.1+ph))
    at=lambda h:np.array([np.interp(h,z,path[:,k]) for k in range(3)])
    thick=lambda h:np.interp(h,z,rad)
    # Clumps: evenly round, in turns of the golden angle, from the lowest to the top.
    C=[];S=[]
    for i in range(blobs):
        u=((i+.5)/blobs)**.86; h=first+(H-first)*u; wide=R*shape(u)
        a=i*2.39996+r.uniform(-.35,.35); s=size*r.uniform(.78,1.2)*(1-.22*u)
        out=max(0.,wide-s*.62)*(r.uniform(.78,1.02) if i%3 else r.uniform(.25,.6)); C.append(at(min(h,H*.8))*[1,1,0]+[np.cos(a)*out,np.sin(a)*out,max(h-s*.35,low+s*flat*.6)]); S.append(s)
    C=np.array(C); S=np.array(S)
    top_=C[:,2].max()
    for c,s in zip(C,S):
        d=np.hypot(*(c-at(min(c[2],H*.78)))[:2]); h=np.clip(c[2]-d*lift-s*.3,first*split,H*.76); a=at(h)
        mid=a*.45+c*.55; mid[2]=a[2]+(c[2]-a[2])*.40; mid[:2]+=r.normal(0,.10*d+.02,2)
        L=bezier(a,mid,c+[0,0,s*.1],8); r0=min(thick(h)*.72,.055+.028*np.linalg.norm(c-a))
        p.tube(L,np.linspace(r0,r0*.22,8),7,bark)
        for k in range(3):
            q=L[4+k]; e=c+unit(r.normal(0,1,3)*[1,1,.7])*s*.85; p.tube(bezier(q,(q+e)/2+[0,0,.12*s],e,4),np.linspace(r0*.36,.012,4),4,bark)
    # Leaves sit in bunches over the outside of every clump.
    P=[];O=[];K=[]
    for i,(c,s) in enumerate(zip(C,S)):
        n=int(dens*13*s*s*4); b=ball(n,r)@np.linalg.qr(r.normal(0,1,(3,3)))[0]; b=b+r.normal(0,.13,b.shape); f=np.array([1.,1.,flat])
        q=c+b*s*f*r.uniform(.72,1.06,(n,1))
        keep=(b[:,2]>-.75) & ((b[:,2]>-.35)|(r.random(n)<skirt))
        for j,(c2,s2) in enumerate(zip(C,S)):
            if j!=i and np.linalg.norm(c2-c)<s+s2: keep&=np.linalg.norm((q-c2)/f,axis=1)>s2*.70
        P.append(q[keep]); O.append(b[keep]); K.append(np.full(keep.sum(),i))
    P=np.concatenate(P);O=np.concatenate(O);K=np.concatenate(K)
    mid=np.array([*at(H*.5)[:2],first+(H-first)*.42]); far=np.linalg.norm((P-mid)/[R,R,(H-first)*.6],axis=1)
    ao=np.clip(.30+.62*np.clip(far,0,1.1)+.22*O[:,2],.22,1.)
    # A twig to one bunch in three, so nothing floats.
    for i in range(0,len(P),3):
        c=C[K[i]]; q=c+(P[i]-c)*.25; p.tube(np.stack([q,(q+P[i])/2+[0,0,.04],P[i]]),[twig,twig*.7,.006],3,bark)
    soft=unit(unit(O)*.75+unit(P-mid)*.45+UP*.25)
    m=per; Pp=np.repeat(P,m,0); Oo=np.repeat(unit(O),m,0); n=len(Pp); D=unit(Oo*.55+r.normal(0,.62,(n,3))+UP*(.12-droop)); U=unit(Oo*.5+UP*.75+r.normal(0,.35,(n,3)))
    Pp=Pp+r.normal(0,leaf[0]*.42,(n,3))
    p.leaves(Pp,D,U,leaf[0]*r.uniform(.75,1.2,n),leaf[1]*r.uniform(.8,1.2,n),paint,np.repeat(ao,m)*r.uniform(.88,1.06,n),np.repeat(soft,m,0),.72,fold,.15+droop*.4,.26,.74,slot="foliage")
    if blossom:
        name,share,big=blossom; pick=r.random(len(P))<share; Q=np.repeat(P[pick]+O[pick]*.10,7,0); n=len(Q); D=unit(r.normal(0,1,(n,3))+np.repeat(unit(O[pick]),7,0)*.6)
        p.leaves(Q+r.normal(0,.10,(n,3)),D,unit(np.repeat(unit(O[pick]),7,0)+r.normal(0,.3,(n,3))),big*r.uniform(.8,1.2,n),big*.9,name,np.clip(np.repeat(ao[pick],7)+.15,0,1),np.repeat(soft[pick],7,0),.7,.22,0.,.45,.95,.6,slot="blossom")
    return P


ROUND=lambda u:np.sqrt(np.clip(1-((u-.42)/.62)**2,0,1))
WIDEN=lambda u:np.clip(1-((u-.30)/.74)**2,0,1)**.42
EGG=lambda u:np.clip(u*3.2+.35,0,1)*np.sqrt(np.clip(1-u**2.4,0,1))
COLUMNAR=lambda u:np.clip(.55+u*1.6,0,1)*np.clip(1-u**3.,0,1)**.6
UMBRELLA=lambda u:np.clip(1-((u-.55)/.56)**2,0,1)**.5

@model("tree_oak_a","tree_oak_b","tree_oak_c","tree_oak_d")
def oak(p,i):
    H=(15.2,16.,17.1,13.4)[i]; crown(p,H,H*(.30,.26,.34,.28)[i],(6.6,7.2,6.4,6.9)[i],(WIDEN,ROUND,ROUND,WIDEN)[i],(26,30,30,24)[i],2.15,(.30,.17),["oak","oak","oak2"],.92,.46,"bark_oak",.10,lift=.5)
@model("tree_beech_a","tree_beech_b")
def beech(p,i):
    H=(18.6,16.5)[i]; crown(p,H,H*.24,(6.3,5.8)[i],EGG,(34,28)[i],1.95,(.27,.17),["beech","beech","lime"],.95,.40,"bark_smooth",.05)
@model("tree_lime_a","tree_lime_b")
def lime(p,i):
    H=(20.1,20.9)[i]; crown(p,H,H*.20,(5.7,6.)[i],EGG,(36,38)[i],1.95,(.28,.21),["lime","lime","oak2"],.92,.42,"bark_oak",.05)
@model("tree_birch_a","tree_birch_b","tree_birch_c")
def birch(p,i):
    H=(16.9,17.3,12.5)[i]; crown(p,H,H*.26,(3.6,3.9,3.1)[i],EGG,(34,36,24)[i],1.35,(.21,.15),(["birch","birch","lime"],["gold","birch","gold"],["birch","lime"])[i],1.45,.20,"bark_birch",.09,droop=.45,lift=.75,flat=1.1,per=10,top=.12,twig=.02)
@model("tree_poplar_a","tree_poplar_b")
def poplar(p,i):
    H=(21.3,21.6)[i]; crown(p,H,H*.11,(2.0,2.2)[i],COLUMNAR,(44,46)[i],1.2,(.23,.19),"poplar",1.4,.30,"bark_oak",.02,lift=1.6,flat=1.5,top=.14,split=.7,low=1.2)
@model("tree_apple_a","tree_apple_b")
def apple(p,i):
    H=(5.4,5.9)[i]; crown(p,H,H*.36,(2.7,3.0)[i],WIDEN,(13,15)[i],.98,(.15,.10),["apple","apple","oak2"],1.9,.17,"bark_oak",.20,blossom=(("blossom",.62,.11),("cherry",.80,.12))[i],low=1.5,twig=.014)
@model("tree_cherry_a")
def cherry(p,i): crown(p,8.2,2.7,4.5,WIDEN,24,1.35,(.17,.11),["apple","oak2"],1.35,.24,"bark_smooth",.16,per=5,blossom=("cherry",1.,.15),low=2.2,twig=.018)
@model("tree_maple_a","tree_maple_b")
def maple(p,i): H=(13.6,12.2)[i]; crown(p,H,H*.26,(5.6,5.0)[i],ROUND,(28,24)[i],1.8,(.28,.23),(["maple","maple","gold"],["gold","gold","maple"])[i],.95,.33,"bark_smooth",.07)
@model("tree_plane_a")
def plane(p,i): crown(p,14.,4.4,7.4,UMBRELLA,30,2.0,(.30,.24),["lime","oak2","oak2"],.9,.44,"bark_smooth",.10,lift=.42)

@model("tree_willow_a","tree_willow_b")
def willow(p,i):
    """A short trunk, a dome, and curtains of thin twigs that hang to the ground."""
    r=p.rng; H=(11.1,12.1)[i]; R=(5.0,5.6)[i]
    crown(p,H,H*.42,R*.86,WIDEN,20,1.7,(.24,.07),"willow",.75,.44,"bark_oak",.10,droop=.6,low=3.2)
    n=230; a=r.uniform(0,6.28,n); d=R*np.sqrt(r.uniform(.25,1.05,n)); top=H*.60+(H*.34)*np.sqrt(np.clip(1-(d/(R*1.08))**2,0,1));
    P=[];D=[];A=[];S=[]
    for k in range(n):
        o=np.array([np.cos(a[k]),np.sin(a[k]),0]); s=o*d[k]+[0,0,top[k]]; L=min(top[k]-r.uniform(.9,2.8),r.uniform(2.8,6.2)); e=s+o*.7-[0,0,L]
        c=bezier(s,s+o*1.0+[0,0,.1],e,6); p.tube(c,np.linspace(.018,.005,6),3,"foliage",paint="willow",lo=.2,hi=.5)
        m=int(L*11); t=np.sort(r.random(m)); q=np.stack([np.interp(t,np.linspace(0,1,6),c[:,j]) for j in range(3)],1); P.append(q); w=unit(r.normal(0,1,(m,3))*[1,1,.2]); D.append(unit(w*.5-UP*.9+o*.1)); A.append(np.clip(.45+.5*d[k]/R-.10*t,0,1)); S.append(unit(o+w*.4+UP*.2))
    P,D,A,S=map(np.concatenate,(P,D,A,S)); n=len(P); U=unit(np.cross(D,r.normal(0,1,(n,3)))); p.leaves(P,D,U,r.uniform(.20,.34,n),.055,"willow",A,S,.7,.1,.05,.3,.85,slot="foliage",flutter=1.3)


# ------------------------------------------------------------------ trees with needles
def spray(p,B,D,L,W,ao,soft,names,slot="foliage",hang=.25,lo=.2,hi=.8):
    """A twig with needles: a flat comb with teeth on both sides, a little folded and hanging at the end."""
    r=p.rng; n=len(B); teeth=5; D=unit(D); S=unit(np.cross(D,UP)+1e-6); U=np.cross(S,D); col,shade=p.paint(names,n,.35,.65)
    V=[];Nn=[];Y=[];F=[]; k=0
    for side in (-1,1):
        for j in range(teeth):
            t0=j/teeth; t1=(j+1.15)/teeth; tm=(j+1.55)/teeth; w=W*(1-.72*t0)
            f=lambda t,s,up: B+D*(L*t)[:,None]-UP*(hang*L*t*t)[:,None]+S*(s*side)[:,None]+U*(up)[:,None]
            V+= [f(t0,0*w,0*w),f(min(t1,1),0*w,0*w),f(min(tm,1.08),w,.16*w)]; g=unit(U-S*side*.35); Nn+=[g]*3; Y+=[lo+.1,lo+.25,hi]; F.append([k,k+1,k+2]); k+=3
    V=np.stack(V,1).reshape(-1,3); N=np.stack(Nn,1).reshape(-1,3); N=unit(N*.45+np.repeat(unit(soft),k,0)*.55)
    uv0=np.stack([np.repeat(col,k),np.clip(np.tile(Y,n)+np.repeat(shade,k)-.5,.01,.99)],1)
    p.add(slot,V,(np.array(F)[None]+np.arange(n)[:,None,None]*k).reshape(-1,3),N,uv0,np.tile([[.5,.5]],(len(V),1)),np.stack([np.repeat(ao,k),np.full(len(V),.55)],1))

def fir(p,H,R,rows,trunk,names,first=.06,droop=.30,dens=1.,curve=1.05,bark="bark_pine"):
    r=p.rng; z=np.linspace(-.2,H,9); p.tube(np.stack([z*0,z*0,z],1)+np.array([[0,0,0]]),np.maximum(trunk*(1-np.clip(z/H,0,1)*.97),.015),11,bark,flare=lambda run,ang:1+.5*np.exp(-run/.35)*(1+.3*np.sin(ang*5)))
    B=[];D=[];L=[];W=[];A=[];S=[]
    for i in range(rows):
        u=(i+r.uniform(0,.5))/rows; h=H*(first+(.985-first)*u); wide=R*(1-u)**curve+.12; n=max(4,int(round((7.5-2.5*u)*dens)))
        for k in range(n):
            a=i*1.1+k*2*np.pi/n+r.uniform(-.25,.25); o=np.array([np.cos(a),np.sin(a),0]); Lb=wide*r.uniform(.80,1.10); dr=droop*(1.15-u*1.5)
            s=np.array([0,0,h]); e=s+o*Lb+UP*(-dr*Lb); mid=s+o*Lb*.5+UP*(-dr*Lb*.75); e=e+UP*(.10*Lb)
            c=bezier(s,mid,e,6); p.tube(c,np.linspace(max(.012,.017*Lb+.012),.006,6),4,bark)
            m=max(5,int(Lb*7.2*dens)); t=np.linspace(.16 if Lb>1 else .05,1.,m); q=np.stack([np.interp(t,np.linspace(0,1,6),c[:,j]) for j in range(3)],1); side=np.where(np.arange(m)%2==0,1.,-1.)[:,None]; x=np.cross(UP,o)
            ang=.95-.55*t[:,None]; d=unit(o*np.cos(ang)+x*side*np.sin(ang)+UP*r.normal(-.06,.10,(m,1))); d[-1]=o
            l=(.30+.36*Lb*(1-t*.72))*r.uniform(.85,1.15,m); l=np.minimum(l,1.25)
            B.append(q);D.append(d);L.append(l);W.append(.10+.10*l);A.append(np.clip(.28+.62*t+.10*u,0,1));S.append(unit(np.tile(o*.55+UP*.8,(m,1))+x*side*.2))
    B,D,L,W,A,S=map(np.concatenate,(B,D,L,W,A,S)); spray(p,B,D,L,W,A,S,names)
    # The tip.
    n=9; a=np.arange(n)*2.4; spray(p,np.tile([0,0,H*.97],(n,1))+np.arange(n)[:,None]*[0,0,.05],np.stack([np.cos(a)*.6,np.sin(a)*.6,a*0+.75],1),np.full(n,.38),np.full(n,.09),np.ones(n),np.stack([np.cos(a),np.sin(a),a*0+1],1),names,hang=0.)
@model("tree_spruce_a","tree_spruce_b","tree_spruce_c","tree_spruce_d")
def spruce(p,i): H=(22.4,22.9,18.5,11.)[i]; fir(p,H,(3.9,4.3,3.7,2.9)[i],(38,40,33,24)[i],(.34,.36,.29,.17)[i],["spruce","spruce","pine"] if i!=1 else "spruce",(.09,.07,.06,.03)[i],(.34,.42,.28,.22)[i])
@model("tree_pine_a","tree_pine_b")
def pine(p,i):
    """A bare red trunk with plates of needles at the top."""
    r=p.rng; H=(19.2,16.4)[i]; n=12; z=np.linspace(-.25,H*.97,n); t=np.clip(z/H,0,1); w=np.cumsum(r.normal(0,1,(n,2)),0)*.10*t[:,None]; w-=w[0]; path=np.stack([w[:,0],w[:,1],z],1); rad=.31*(1-t*.9)
    p.tube(path,rad,13,"bark_pine",flare=lambda run,ang:1+.4*np.exp(-run/.35)*(1+.3*np.sin(ang*5)))
    at=lambda h:np.array([np.interp(h,z,path[:,k]) for k in range(3)]); C=[];S=[]
    for k in range(26+2*i):
        u=(k+.5)/(26+2*i); h=H*(.47+.50*u); a=k*2.4+r.uniform(-.3,.3); d=(4.0*(1-u)**.65+.30)*r.uniform(.60,1.05); C.append(at(h)+[np.cos(a)*d,np.sin(a)*d,d*.22]); S.append(r.uniform(1.15,1.6)*(1-.25*u))
        p.tube(bezier(at(h-d*.10),at(h)*.5+C[-1]*.5-[0,0,.2],C[-1],6),np.linspace(.035+.016*d,.012,6),5,"bark_pine")
    B=[];D=[];A=[];So=[]
    for c,s in zip(C,S):
        m=int(92*s*s); b=ball(m,r)+r.normal(0,.12,(m,3)); b=b[b[:,2]>-.45]; m=len(b); q=c+b*[s,s,s*.46]*r.uniform(.55,1.,(m,1)); B.append(q);D.append(unit(b*[1,1,.6]+UP*.45+r.normal(0,.25,(m,3))));A.append(np.clip(.5+.45*b[:,2],.25,1));So.append(unit(b*[1,1,.8]+UP*.5))
    B,D,A,So=map(np.concatenate,(B,D,A,So)); L=r.uniform(.45,.74,len(B)); spray(p,B,D,L,L*.42,A,So,["pine","pine","spruce"],hang=.05)
@model("tree_bare_a")
def bare(p,i):
    """A dead tree in the dry country."""
    r=p.rng
    def limb(a,d,L,rad,depth):
        d=unit(d); e=a+d*L; m=(a+e)/2+r.normal(0,.10*L,3); c=bezier(a,m,e,6); p.tube(c,np.linspace(rad,rad*.50,6),9 if depth==0 else 6 if depth==1 else 4,"bark_oak")
        if depth<4:
            for k in range(2 if depth<1 else 3 if depth<3 else 2):
                q=c[2+k] if depth else c[3+k]; limb(q,unit(d*.6+r.normal(0,.62,3)+UP*.22),L*r.uniform(.52,.74),rad*.50,depth+1)
    limb(np.array([0,0,-.2]),np.array([.08,.05,1.]),2.3,.17,0)


# ------------------------------------------------------------------ bushes
def shrub(p,R,H,names,leaf,clumps,dens=1.,extra=None,share=0.,big=.1,per=8,droop=.1,stiff=.5,slot="foliage"):
    """Clumps that lie on the ground: no gap below, no ball in the air."""
    r=p.rng; C=[];S=[]
    for k in range(clumps):
        a=k*2.4+r.uniform(-.3,.3); d=R*.66*np.sqrt((k+.2)/clumps); s=R*r.uniform(.42,.60)*(1.15-.35*d/R); h=max(s*.42,(H-s*.85)*(1-(d/R)**2*.8)*r.uniform(.75,1.)); C.append([np.cos(a)*d,np.sin(a)*d,h]); S.append(s)
    C=np.array(C);S=np.array(S); P=[];O=[]
    for i,(c,s) in enumerate(zip(C,S)):
        p.tube(np.stack([[c[0]*.25,c[1]*.25,-.1],[c[0]*.6,c[1]*.6,c[2]*.4],c]),[.022,.017,.008],4,"bark_oak" if slot=="foliage" else slot,paint=None if slot=="foliage" else "stem")
        n=int(dens*62*s*s*4); b=ball(n,r)+r.normal(0,.12,(n,3)); q=c+b*s*r.uniform(.78,1.05,(n,1)); keep=q[:,2]>.02
        for j,(c2,s2) in enumerate(zip(C,S)):
            if j!=i: keep&=np.linalg.norm(q-c2,axis=1)>s2*.74
        P.append(q[keep]);O.append(unit(b[keep]))
    P=np.concatenate(P);O=np.concatenate(O); ao=np.clip(.30+.62*np.clip(P[:,2]/H,0,1)**.7+.12*O[:,2],.18,1); soft=unit(O*.7+unit(P-[0,0,H*.3])*.5+UP*.35)
    m=per; Q=np.repeat(P,m,0); Oo=np.repeat(O,m,0); n=len(Q); Q=Q+r.normal(0,leaf[0]*.4,(n,3)); Q[:,2]=np.maximum(Q[:,2],.02)
    p.leaves(Q,unit(Oo*.6+r.normal(0,.55,(n,3))+UP*(.25-droop)),unit(Oo*.5+UP*.8+r.normal(0,.3,(n,3))),leaf[0]*r.uniform(.75,1.2,n),leaf[1]*r.uniform(.8,1.2,n),names,np.repeat(ao,m),np.repeat(soft,m,0),.7,.18,.12,.28,.78,slot=slot,detail=True)
    n=int(150*clumps*R*R); j=r.integers(0,len(C),n); b=unit(r.normal(0,1,(n,3))); q=C[j]+b*(S[j]*r.uniform(.25,.70,n))[:,None]; q[:,2]=np.maximum(q[:,2],.03)
    p.leaves(q,unit(b+r.normal(0,.6,(n,3))),unit(b+UP*.4),leaf[0]*1.9,leaf[1]*2.1,names,.30,unit(b*.6+UP*.6),.7,.15,.1,.2,.5,slot=slot)
    if extra:
        k=np.where((r.random(len(P))<share)&(P[:,2]>H*.22))[0]; f=7; Q=np.repeat(P[k]+O[k]*.05,f,0); n=len(Q); D=unit(np.repeat(O[k],f,0)*.5+r.normal(0,.7,(n,3)))
        p.leaves(Q+r.normal(0,big*.55,(n,3)),D,unit(np.repeat(O[k],f,0)+r.normal(0,.25,(n,3))),big*r.uniform(.8,1.2,n),big*.85,extra,np.repeat(np.clip(ao[k]+.2,0,1),f),np.repeat(soft[k],f,0),.6,.2,0.,.35,.95,.6,slot=slot)
    return P,O
@model("bush_a","bush_b")
def bush(p,i): shrub(p,(1.05,1.35)[i],(1.15,1.5)[i],(["bush","bush","bush2"],["bush2","lime"])[i],(.105,.066),(11,14)[i],1.25)
@model("bush_c")
def bushc(p,i): shrub(p,1.15,1.2,["bush","bush2"],(.12,.07),12,1.1,"blossom",.50,.075)
@model("bush_rhodo")
def rhodo(p,i): shrub(p,1.35,1.45,["holly","bush"],(.17,.065),13,.62,"rhodo",.36,.10,per=9)
@model("bush_hydra")
def hydra(p,i):
    P,O=shrub(p,.95,1.0,["bush2","lime"],(.15,.11),10,.75); r=p.rng
    k=[];
    for j in r.permutation(np.where((O[:,2]>-.05)&(P[:,2]>.35))[0]):
        if all(np.linalg.norm(P[j]-P[m])>.27 for m in k): k.append(j)
    for j in k[:26]:
        b=ball(46,r); n=len(b); c=P[j]+O[j]*.03; p.leaves(c+b*.105,unit(np.cross(b,r.normal(0,1,(n,3)))),b,.062,.058,"hydra",np.clip(.55+.5*b[:,2],.35,1),b,.5,.05,0.,.35,.98,.5,.4,slot="foliage")
@model("bush_heath")
def heath(p,i):
    r=p.rng; n=230; a=r.uniform(0,6.28,n); d=np.sqrt(r.random(n)); o=np.stack([np.cos(a)*d,np.sin(a)*d,0*d],1); D=unit(o*.7+UP+r.normal(0,.12,(n,3))); L=r.uniform(.22,.36,n)*(1.15-.4*d)
    for k in range(n): p.tube(np.stack([o[k]*.30,o[k]*.30+D[k]*L[k]]),[.006,.003],3,"grow",paint="stem")
    m=13; t=np.tile(np.linspace(.35,1.,m),n); Q=np.repeat(o*.30,m,0)+np.repeat(D,m,0)*(np.repeat(L,m)*t)[:,None]; q=len(Q); p.leaves(Q,unit(r.normal(0,1,(q,3))+np.repeat(D,m,0)*.9),unit(np.repeat(o,m,0)+UP),.034,.022,["heath","heath","pink"],np.clip(.35+.6*t,0,1),unit(np.repeat(o,m,0)+UP),.7,.1,0.,.3,.95,.5,.4,slot="grow")


@model("bush_hibis")
def hibis(p,i):
    """Big red flowers like those by the harbour."""
    P,O=shrub(p,1.05,1.25,["bush2","lime","bush"],(.16,.085),11,.8); r=p.rng; k=[]
    for j in r.permutation(np.where((O[:,2]>-.15)&(P[:,2]>.35))[0]):
        if all(np.linalg.norm(P[j]-P[m])>.34 for m in k): k.append(j)
    k=k[:20]; H=P[k]+O[k]*.10; ax=unit(O[k]+UP*.25+np.array([0,-.35,0])); star(p,H,ax,.15,5,"hibis","poppy",.38,1.02,.35,.95,.16)
    for h,a in zip(H,ax): p.tube(np.stack([h,h+a*.10+UP*.012]),[.007,.005],4,"grow",paint="yellow",lo=.5,hi=.9)


# ------------------------------------------------------------------ palms
@model("Coconut","Coconut_b")
def palm(p,i):
    """A coconut palm: a grey trunk with rings that leans a little, and long feathers that hang."""
    r=p.rng; H=(PALM,PALM*.8)[i]; n=26; t=np.linspace(-.02,1,n); lean=(.13,.24)[i]; path=np.stack([H*lean*np.maximum(t,0)**1.7,H*.03*np.sin(t*4.),H*t],1); rad=.16+.12*np.exp(-np.maximum(t,0)*9.)-.045*t
    p.tube(path,rad,13,"bark_palm",flare=lambda run,ang:1+.045*np.abs(((run*4.2)%1.)-.5)*2)
    top=path[-1]; m=26
    for k in range(m):
        a=k*2.39996; o=np.array([np.cos(a),np.sin(a),0]); u=(k+.5)/m; el=1.25-2.0*u; L=(2.9+.9*np.sin(u*np.pi))*r.uniform(.92,1.08)*(H/9.)**.5; d0=unit(o*np.cos(el)+UP*np.sin(el)); g=.32+.30*u
        q=[top+UP*.05]; d=d0
        for s in range(13): d=unit(d-UP*g*.17*(1+s*.05)); q.append(q[-1]+d*L/13)
        q=np.array(q); p.tube(q,np.linspace(.030,.006,14),4,"foliage",paint="palm",lo=.55,hi=.8)
        c=46; tt=np.linspace(.13,1.,c); P=np.stack([np.interp(tt,np.linspace(0,1,14),q[:,j]) for j in range(3)],1); D=unit(np.stack([np.interp(tt,np.linspace(0,1,14),np.gradient(q[:,j])) for j in range(3)],1)); X=unit(np.cross(D,UP)); U=np.cross(X,D); w=.78*np.sin(np.clip(tt*.80+.17,0,1)*np.pi)**.75+.10
        for sd in (-1,1): p.leaves(P,unit(X*sd+D*.75-UP*(.30+.45*u)+r.normal(0,.05,(c,3))),unit(U+X*sd*.35),w*r.uniform(.9,1.08,c),.058,["palm","palm","palm2"],np.clip(.45+.55*tt,0,1)*(1.-.25*(u>.85)),unit(U*.8+UP*.4),.5,.22,.16,.30,.88,slot="foliage",flutter=1.2)
    for k in range(7):
        a=k*.9+.3; c=top+np.array([np.cos(a)*.20,np.sin(a)*.20,-.16-.05*(k%2)]); p.lathe([(.02,-.13,.3),(.085,-.09,.45),(.115,.0,.6),(.085,.09,.7),(0,.125,.8)],"coconut",c,9,slot="foliage")


# ------------------------------------------------------------------ grass
def patch(rng,n,half,ragged=.35):
    """Feet of n blades in a square that has no visible edge."""
    q=np.concatenate([rng.uniform(-half,half,(n,2)),rng.normal(0,half*.75,(n//5,2))]); q=q[np.abs(q).max(1)<half*(1+ragged)]; return np.concatenate([q,np.zeros((len(q),1))-.03],1)
def way(rng,n): a=rng.uniform(0,6.28,n); return np.stack([np.cos(a),np.sin(a),0*a],1)
@model("grass_lush_a","grass_lush_b","grass_lush_c")
def lush(p,i):
    r=p.rng; P=patch(r,(960,900,800)[i],1.15); n=len(P); c=r.uniform(-1.1,1.1,(7,2)); near=np.exp(-((P[:,None,:2]-c[None])**2).sum(2)/.16).max(1)
    p.blades(P,way(r,n),(.19+.17*near)*r.uniform(.7,1.25,n),r.uniform(.011,.018,n),(["grass","grass","lawn"],["grass","meadow"],["grass","lawn","clover"])[i],r.uniform(.25,.75,n),2)
@model("tuft_a","tuft_b")
def tuft(p,i):
    """One tuft of half a metre, for where the land is planted by hand."""
    r=p.rng; n=130; o=way(r,n); d=np.sqrt(r.random(n))*.42; p.blades(o*d[:,None]-UP*.03,way(r,n),r.uniform(.22,.50,n)*(1.15-.6*d),r.uniform(.010,.017,n),["grass","meadow"] if i else ["grass","lawn"],r.uniform(.25,.8,n),2)
@model("grass_tall_a","grass_tall_b")
def tall(p,i):
    r=p.rng; P=patch(r,360,1.0,.5); n=len(P); c=r.uniform(-.9,.9,(5,2)); near=np.exp(-((P[:,None,:2]-c[None])**2).sum(2)/.12).max(1); keep=(near>.18)|(r.random(n)<.35); P=P[keep];near=near[keep];n=len(P)
    p.blades(P,way(r,n),(.30+.42*near)*r.uniform(.7,1.2,n),r.uniform(.013,.021,n),(["grass","meadow"],["meadow","straw"])[i],r.uniform(.3,.8,n),3)
    # Some carry an ear.
    k=r.permutation(n)[:42]; H=r.uniform(.62,.88,len(k)); D=way(r,len(k))
    for q,h,d in zip(P[k],H,D):
        e=q+UP*h+d*.12; p.tube(np.stack([q,q+UP*h*.6+d*.03,e]),[.0032,.0028,.002],3,"grow",paint="meadow",lo=.2,hi=.7,sway=.8); m=9; t=np.linspace(0,1,m)
        p.leaves(e+(UP*.13+d*.05)*t[:,None]-UP*.02,unit(way(r,m)*.5+UP),way(r,m),.05,.014,["straw","meadow"],1.,None,0,.1,0.,.4,.9,flutter=.9)
@model("grass_short_a","grass_short_b")
def short(p,i):
    r=p.rng; P=patch(r,1500,1.15); n=len(P); p.blades(P,way(r,n),r.uniform(.07,.16,n),r.uniform(.010,.016,n),["lawn","lawn","grass","clover"],r.uniform(.2,.7,n),1,lo=.25)
    if i:
        q=patch(r,46,1.1); n=len(q); star(p,q+UP*r.uniform(.07,.12,n)[:,None],unit(UP+r.normal(0,.2,(n,3))),.026,8,"white","honey")
@model("grass_far_a")
def far(p,i):
    """For out there: few blades, broad ones, so that nothing glitters."""
    r=p.rng; P=patch(r,150,1.8); n=len(P); p.blades(P,way(r,n),r.uniform(.20,.42,n),r.uniform(.045,.075,n),["grass","lawn","meadow"],r.uniform(.3,.7,n),1,lo=.3,hi=.85,ao0=.5)
@model("grass_dune_a","grass_dune_b")
def dune(p,i):
    r=p.rng;
    for k in range((5,3)[i]):
        c=np.append(r.uniform(-.55,.55,2),-.04); n=(120,150)[i]; o=way(r,n); d=np.sqrt(r.random(n))*.11; p.blades(c+o*d[:,None],o,r.uniform(.45,.95,n),r.uniform(.007,.011,n),["marram","dune","dune"],r.uniform(.35,1.05,n),3,lo=.2,hi=.95)
@model("grass_dry_a")
def dry(p,i):
    r=p.rng
    for k in range(4):
        c=np.append(r.uniform(-.7,.7,2),-.03); n=80; o=way(r,n); d=np.sqrt(r.random(n))*.09; p.blades(c+o*d[:,None],o,r.uniform(.22,.55,n),r.uniform(.007,.012,n),["straw","straw","thatch"],r.uniform(.4,1.1,n),2)
@model("reeds_a")
def reeds(p,i):
    r=p.rng; n=130; o=way(r,n); P=o*(np.sqrt(r.random(n))*.95)[:,None]-UP*.25; p.blades(P,way(r,n),r.uniform(1.1,2.1,n),r.uniform(.018,.030,n),["reed","reed","meadow"],r.uniform(.12,.45,n),3,soft=.4)
    for k in range(17):
        q=np.append(r.uniform(-.75,.75,2),-.25); h=r.uniform(1.5,2.1); d=way(r,1)[0]*.12; e=q+UP*h+d; p.tube(np.stack([q,q+UP*h*.6+d*.3,e]),[.008,.007,.005],4,"grow",paint="reed",sway=.8)
        p.tube(np.stack([e-UP*.02,e+UP*.02,e+UP*.17,e+UP*.19]),[.006,.023,.023,.006],7,"grow",paint="cattail",sway=.05); p.tube(np.stack([e+UP*.19,e+UP*.30]),[.004,.002],3,"grow",paint="straw")
@model("fern_a","fern_b")
def fern(p,i):
    r=p.rng; n=(13,10)[i]; R=(.62,.85)[i]
    for k in range(n):
        a=k*2.4+r.uniform(-.2,.2); o=np.array([np.cos(a),np.sin(a),0]); L=R*r.uniform(.75,1.1); x=np.cross(UP,o); c=bezier(o*.03,o*L*.45+UP*L*.85,o*L+UP*L*r.uniform(.12,.42),9); p.tube(c,np.linspace(.007,.002,9),3,"grow",paint="fern",lo=.15,hi=.45)
        m=17; t=np.linspace(.12,1.,m); q=np.stack([np.interp(t,np.linspace(0,1,9),c[:,j]) for j in range(3)],1); d=unit(np.stack([np.interp(t,np.linspace(0,1,9),np.gradient(c[:,j])) for j in range(3)],1)); up=unit(np.cross(d,x)*-1); up=up*np.sign(up[:,2:3]+1e-6); w=L*.34*np.sin(np.clip(t*.86+.10,0,1)*np.pi)**.8+.012
        for s in (-1,1): p.leaves(q,unit(x*s+d*.42-UP*.10),up,w,w*.30+.006,"fern",np.clip(.35+.6*t,0,1),unit(up+o*.3),.4,.08,.25,.25,.85,detail=False,flutter=.8)


# ------------------------------------------------------------------ flowers
def star(p,H,ax,R,petals,paint,heart,cup=.12,w=None,lo=.45,hi=.95,hr=.30):
    """n flowers with a ring of petals; H: where, ax: which way they look."""
    r=p.rng; n=len(H); A,B=frame(ax); R=np.ones(n)*R; w=w or 3.4/petals; a=np.arange(petals)*2*np.pi/petals
    ph=r.uniform(0,6.28,n); d=np.cos(a[None]+ph[:,None])[...,None]*A[:,None]+np.sin(a[None]+ph[:,None])[...,None]*B[:,None]; d=d.reshape(-1,3); X=np.repeat(unit(ax),petals,0); L=np.repeat(R,petals)
    p.leaves(np.repeat(H,petals,0)+d*(L*.16)[:,None],unit(d+X*cup),X,L*.92,L*w,paint,1.,X,.45,.10,.05,lo,hi,.62,.35)
    c=6; V=[H+unit(ax)*(R*.16)[:,None]];
    for j in range(c): V.append(H+(np.cos(j*np.pi/3)*A+np.sin(j*np.pi/3)*B)*(R*hr)[:,None]+unit(ax)*(R*.03)[:,None])
    V=np.stack(V,1).reshape(-1,3); F=np.array([[0,1+j,1+(j+1)%c] for j in range(c)]); T=(F[None]+np.arange(n)[:,None,None]*(c+1)).reshape(-1,3); col,sh=p.paint(heart,n,.5,.8); lift=np.array([.2]+[-.2]*c)
    p.add("grow",V,T,np.repeat(unit(ax),c+1,0)+unit(V-np.repeat(H,c+1,0))*.5,np.stack([np.repeat(col,c+1),np.clip(np.repeat(sh,c+1)+np.tile(lift,n),0.01,.99)],1),None,np.stack([np.ones(len(V)),np.full(len(V),.75)],1))
def stems(p,P,H,ax,rad=.004,paint="stem",leaf=.13,k=2,leafpaint=None):
    r=p.rng; n=len(P)
    for a,b,x in zip(P,H,ax): p.tube(np.stack([a,(a+b)/2+r.normal(0,.012,3),b-x*.004]),[rad,rad*.85,rad*.65],3,"grow",paint=paint,lo=.15,hi=.6,sway=.75)
    if k:
        Q=np.repeat(P,k,0)+np.repeat(H-P,k,0)*r.uniform(.10,.55,(n*k,1)); D=unit(way(r,n*k)+UP*.8); p.leaves(Q,D,unit(np.cross(np.cross(D,UP),D)),leaf*r.uniform(.7,1.2,n*k),leaf*.26,leafpaint or ["stem","clover"],.7,UP[None]*np.ones((n*k,1)),.5,.2,.3,.3,.8,flutter=.6)
def drift(p,n,R,lo,hi,paint,heart,size,petals,cup=.12,w=None,lean=.35,clump=.55,grass=90,rad=.004,leaf=.13,k=2):
    r=p.rng; c=r.uniform(-R*.6,R*.6,(4,2)); j=r.integers(0,4,n); q=c[j]+r.normal(0,R*clump*.6,(n,2)); P=np.concatenate([q,np.zeros((n,1))-.03],1); o=way(r,n); h=r.uniform(lo,hi,n)
    ax=unit(UP+o*lean+np.array([.25,-.1,0])); H=P+UP*h[:,None]+o*(h*.14)[:,None]; stems(p,P,H,ax,rad,leaf=leaf,k=k)
    if isinstance(paint,list):
        g=r.integers(0,len(paint),n)
        for i,name in enumerate(paint):
            if (g==i).any(): star(p,H[g==i],ax[g==i],size*r.uniform(.85,1.15,(g==i).sum()),petals,name,heart,cup,w)
    else: star(p,H,ax,size*r.uniform(.85,1.15,n),petals,paint,heart,cup,w)
    if grass: P=patch(r,grass,R*.8,.5); m=len(P); p.blades(P,way(r,m),r.uniform(.16,.34,m),r.uniform(.011,.018,m),["grass","meadow"],r.uniform(.3,.7,m),2)
@model("flowers_daisy")
def daisy(p,i): drift(p,40,.8,.20,.42,"white","honey",.040,12)
@model("flowers_butter")
def butter(p,i): drift(p,46,.8,.22,.50,"yellow","honey",.030,5,.55,.95,leaf=.10)
@model("flowers_poppy")
def poppy(p,i): drift(p,24,.8,.38,.66,"poppy","cocoa",.060,5,.75,1.05,lean=.25,rad=.0035,leaf=.17)
@model("flowers_corn")
def cornflower(p,i): drift(p,34,.8,.36,.62,"corn_blue","lilac",.040,9,.35,.42)
@model("flowers_mix")
def mix(p,i): drift(p,34,.9,.24,.56,["white","pink","yellow","lilac","corn_blue"],"honey",.044,9,.2)
@model("flowers_lupin")
def lupin(p,i):
    r=p.rng; n=15; P=np.concatenate([r.normal(0,.42,(n,2)),np.zeros((n,1))-.03],1); H=r.uniform(.65,1.05,n); o=way(r,n)
    for k in range(n):
        e=P[k]+UP*H[k]+o[k]*.05; p.tube(np.stack([P[k],(P[k]+e)/2,e]),[.007,.006,.003],4,"grow",paint="stem",sway=.8); m=64; t=np.linspace(0,1,m); a=np.arange(m)*2.4; d=np.stack([np.cos(a),np.sin(a),0*a+.35],1); q=P[k]+(e-P[k])*(.48+.52*t)[:,None]
        p.leaves(q,d,unit(UP*.4+d),.050*(1.15-t*.85),.036*(1.1-t*.7),["lilac","pink","corn_blue"][k%3],np.clip(.6+.4*t,0,1),d,.6,.35,-.2,.35,.9,.6,.5)
        f=5
        for g in range(f):
            b=P[k]+UP*H[k]*r.uniform(.08,.42); a0=r.uniform(0,6.28); s=np.array([np.cos(a0),np.sin(a0),.55])*.15; c=b+s; a=np.arange(8)*np.pi/4; d=np.stack([np.cos(a),np.sin(a),0*a+.22],1); p.leaves(np.tile(c,(8,1)),d,UP[None]*np.ones((8,1)),.085,.022,["clover","bush2"],.75,UP[None]*np.ones((8,1)),.6,.15,.2,.35,.8,flutter=.6); p.tube(np.stack([b,c]),[.003,.002],3,"grow",paint="stem")
@model("flowers_puff")
def puff(p,i):
    r=p.rng; n=16; P=np.concatenate([r.normal(0,.45,(n,2)),np.zeros((n,1))-.03],1); H=P+UP*r.uniform(.2,.36,n)[:,None]; stems(p,P,H,np.tile(UP,(n,1)),.0035,leaf=.16,k=3)
    for h in H:
        b=ball(52,r); m=len(b); A,B=frame(b); p.leaves(h+b*.008,b,A,.044,.012,"puff",1.,b,.8,0.,0.,.5,1.,.85,.5); p.leaves(h+b*.008,b,B,.044,.012,"puff",1.,b,.8,0.,0.,.5,1.,.85,.5)
    P=patch(r,70,.7,.5); m=len(P); p.blades(P,way(r,m),r.uniform(.14,.28,m),r.uniform(.011,.017,m),["grass","lawn"],r.uniform(.3,.7,m),2)
@model("clover_a")
def clover(p,i):
    r=p.rng; P=patch(r,330,.95,.5); n=len(P); H=P+UP*r.uniform(.07,.16,n)[:,None]; a=r.uniform(0,6.28,n)
    for k in range(3):
        b=a+k*2*np.pi/3; d=np.stack([np.cos(b),np.sin(b),0*b+.12],1); p.leaves(H,d,np.tile(UP,(n,1)),.042,.044,["clover","clover","bush2"],np.clip(.6+.4*r.random(n),0,1),np.tile(UP,(n,1)),.6,.18,.1,.35,.8,.6,.4)
    q=P[r.permutation(n)[:16]]
    for c in q: b=ball(26,r); p.leaves(c+UP*.17+b*.012,b,unit(np.cross(b,[0,.1,1.])),.020,.012,["white","pink"],1.,b,.7,.1,0.,.5,.95,.5,.4)
@model("tulips_red","tulips_yellow","tulips_pink","tulips_violet","tulips_orange","tulips_white")
def tulips(p,i):
    """Four metres of a tulip row, as wide as a bed."""
    r=p.rng; paint=("tulip_red","tulip_yellow","tulip_pink","tulip_violet","tulip_orange","tulip_white")[i]; gx,gy=np.meshgrid(np.arange(-1.92,2,.165),np.arange(-.72,.8,.18)); n=gx.size; P=np.stack([gx.ravel(),gy.ravel(),np.full(n,-.03)],1); P[:,:2]+=r.normal(0,.030,(n,2)); h=r.uniform(.36,.48,n); o=way(r,n); H=P+UP*h[:,None]+o*.02
    for a,b in zip(P,H): p.tube(np.stack([a,b]),[.006,.005],3,"grow",paint="stem",sway=.8)
    D=unit(way(r,n*2)+UP*1.6); p.leaves(np.repeat(P,2,0),D,unit(np.cross(np.cross(D,UP),D)),r.uniform(.22,.34,n*2),.055,"tulip_leaf",.6,None,0,.25,.35,.25,.8,flutter=.5)
    for ring,(m,tw) in enumerate(((3,0.),(3,1.05))):
        for k in range(m):
            a=k*2*np.pi/3+tw; d=np.stack([np.cos(a)*np.ones(n),np.sin(a)*np.ones(n),0*o[:,0]],1); base=H; w=.052; q=[base,base+d*.030+UP*.028,base+d*.030+UP*.062,base+d*.012+UP*.092]; s=np.cross(UP,d); V=np.stack([q[0],q[1]+s*w*.5,q[1]-s*w*.5,q[2]+s*w*.42,q[2]-s*w*.42,q[3]],1).reshape(-1,3); N=np.stack([d-UP*.6,d+s*.5,d-s*.5,d+s*.5+UP*.2,d-s*.5+UP*.2,d+UP*.6],1).reshape(-1,3)
            F=np.array([[0,1,2],[1,3,4],[1,4,2],[3,5,4]]); T=(F[None]+np.arange(n)[:,None,None]*6).reshape(-1,3); col,sh=p.paint(paint,n,.55,.8); lift=np.array([-.45,-.15,-.15,.05,.05,.25]); p.add("grow",V,T,N,np.stack([np.repeat(col,6),np.clip(np.repeat(sh,6)+np.tile(lift,n),.01,.99)],1),None,np.stack([np.ones(n*6),np.full(n*6,.6)],1))


# ------------------------------------------------------------------ fields
@model("corn_a","corn_b","corn_c")
def corn(p,i):
    """A metre and a half of a corn row: five plants higher than he is."""
    r=p.rng
    for k in range(5):
        q=np.array([(k-2)*.30+r.uniform(-.04,.04),r.uniform(-.06,.06),-.05]); h=r.uniform(1.95,2.45); o=way(r,1)[0]*.05; e=q+UP*h+o; mid=(q+e)/2+way(r,1)[0]*.02; p.tube(np.stack([q,mid,e]),[.017,.014,.007],5,"grow",paint="corn",lo=.35,hi=.75,sway=.35)
        n=11; a0=r.uniform(0,3.14)
        for j in range(n):
            t=.10+.80*j/(n-1); a=a0+j*np.pi+r.uniform(-.45,.45); d=np.array([np.cos(a),np.sin(a),0]); L=r.uniform(.55,.85)*(1-.35*abs(t-.5)*1.6); s=np.cross(UP,d); b=q+(e-q)*t; c=bezier(b,b+d*L*.42+UP*L*.62,b+d*L*.98-UP*L*r.uniform(-.05,.30),6); w=np.array([.022,.040,.045,.038,.022,0.]); y=np.array([.30,.45,.60,.70,.80,.92])+r.uniform(-.1,.06)
            V=[];N=[];U0=[];U2=[];U1=[]; tg=unit(np.gradient(c,axis=0)); nn=unit(np.cross(tg,np.tile(s,(6,1)))); nn*=np.sign(nn[:,2:3]+1e-6)
            for m in range(6):
                for g in (-1,0,1): V.append(c[m]+s*g*w[m]+nn[m]*abs(g)*w[m]*.35); N.append(unit(nn[m]*.7+UP*.3-s*g*.35)); U0.append([(grow.COLUMN["corn"]+.5)/grow.WIDE,np.clip(y[m]+(.16 if g==0 else 0),.01,.99)]); U1.append([.5+.5*g,1-m/5]); U2.append([.45+.55*t,1-(m/5)*.9])
            F=[]
            for m in range(5):
                for g in range(2): x=m*3+g; F+=[[x,x+1,x+4],[x,x+4,x+3]]
            p.add("grow",V,F,N,U0,U1,U2)
        for j in range(r.integers(1,3)):
            b=q+(e-q)*r.uniform(.38,.55); a=a0+j*np.pi+.3; d=unit(np.array([np.cos(a),np.sin(a),1.5])); c0=b+d*.03; p.tube(np.stack([c0,c0+d*.04,c0+d*.13,c0+d*.19,c0+d*.22]),[.012,.028,.028,.018,.004],7,"grow",paint="cob",lo=.45,hi=.9)
            m=5; A,B=frame(d[None]); an=np.arange(m)*2*np.pi/m; x=np.cos(an)[:,None]*A+np.sin(an)[:,None]*B; p.leaves(c0+x*.016,unit(d+x*.28),unit(x),.22,.070,"corn",.9,None,0,.3,-.1,.45,.85,flutter=.2)
        m=8; d=unit(way(r,m)*.42+UP); p.leaves(np.tile(e-UP*.03,(m,1)),d,unit(np.cross(d,way(r,m))),r.uniform(.14,.24,m),.010,"tassel",1.,None,0,.05,.25,.45,.95,flutter=1.)
@model("sunflower_a","sunflower_b","sunflower_c")
def sunflower(p,i):
    """Two sunflowers with their faces to the south."""
    r=p.rng
    for k in range(2):
        q=np.array([(k-.5)*.62+r.uniform(-.06,.06),r.uniform(-.10,.10),-.05]); h=r.uniform(1.45,2.05); face=unit(np.array([r.uniform(-.25,.25),-1.,r.uniform(.05,.35)])); e=q+UP*h+np.array([r.uniform(-.05,.05),.05,0]); c=np.stack([q,q+UP*h*.5+[.02,.03,0],e,e+face*.07+UP*.045]); p.tube(c,[.020,.018,.013,.012],6,"grow",paint="stem",lo=.3,hi=.7,sway=.4)
        n=9; t=np.linspace(.18,.86,n); a=np.arange(n)*2.4+r.uniform(0,6); d=np.stack([np.cos(a),np.sin(a),0*a+.35],1); L=.30*(1.1-.55*t)*r.uniform(.9,1.15,n); b=q+(e-q)*t[:,None]
        for x,y,l in zip(b,d,L): p.tube(np.stack([x,x+unit(y)*l*.5]),[.005,.004],3,"grow",paint="stem",lo=.4,hi=.6)
        p.leaves(b+unit(d)*(L*.45)[:,None],unit(d*[1,1,.0]-UP*.25),np.tile(UP,(n,1)),L*1.0,L*.86,["bush2","corn"],np.clip(.45+.5*t,0,1),unit(d*.4+UP),.4,.14,.28,.35,.8,.36,.7,detail=True)
        H=e+face*.09+UP*.045; R=r.uniform(.105,.135); A,B=frame(face[None]); A=A[0];B=B[0]
        p.lathe([(0,.022,.55),(R*.35,.026,.35),(R*.62,.024,.25),(R*.90,.014,.45),(R*1.02,0,.3),(R*.9,-.02,.2)],"cocoa",H,18,face); m=40; aa=np.arange(m)*2.4; rr=R*.86*np.sqrt((np.arange(m)+.5)/m); s=H+(np.cos(aa)*rr)[:,None]*A+(np.sin(aa)*rr)[:,None]*B+face*.022; dd=unit((np.cos(aa))[:,None]*A+(np.sin(aa))[:,None]*B+face*1.6); p.leaves(s,dd,unit(np.cross(dd,A)),.020,.014,"honey",1.,face[None]*np.ones((m,1)),.6,0,0,.3,.8,flutter=0.)
        for ring,(m,cu,l) in enumerate(((17,.10,1.05),(17,.34,.92))):
            aa=np.arange(m)*2*np.pi/m+ring*.18+r.normal(0,.04,m); dd=np.cos(aa)[:,None]*A+np.sin(aa)[:,None]*B; p.leaves(H+dd*R*.88,unit(dd+face*cu),np.tile(face,(m,1)),R*l*r.uniform(.9,1.12,m),R*.36,"sun",1.,np.tile(face,(m,1)),.45,.12,.05,.35,.95,.45,.35,detail=True)
        m=12; aa=np.arange(m)*2*np.pi/m; dd=np.cos(aa)[:,None]*A+np.sin(aa)[:,None]*B; p.leaves(H-face*.02+dd*R*.5,unit(dd-face*.15),np.tile(-face,(m,1)),R*.95,R*.5,"stem",.8,None,0,.1,0,.4,.8,flutter=.2)


# ------------------------------------------------------------------ small things in the wood
@model("mushroom_red")
def toad(p,i):
    r=p.rng
    for (x,y,s) in ((0,0,1.),(.17,.07,.66),(-.10,.15,.45),(-.15,-.10,.78),(.08,-.17,.38)):
        c=np.array([x,y,-.01]); ax=unit(UP+np.array([x,y,0])*.8); h=.17*s; p.lathe([(.030*s,-.02,.4),(.026*s,h*.25,.7),(.020*s,h*.7,.85),(.019*s,h,.7)],"gill",c,10,ax); t=c+ax*h
        p.lathe([(.020*s,h*.62,.5),(.040*s,h*.56,.7),(.021*s,h*.66,.9)],"white",c,12,ax)
        R=.088*s; pr=[(R*.15,-.004*s,.3),(R*.98,-.010*s,.55),(R*1.02,.004*s,.4),(R*.93,.028*s,.55),(R*.70,.050*s,.72),(R*.38,.064*s,.85),(0,.069*s,.9)]; p.lathe(pr[:2],"gill",t,16,ax); p.lathe(pr[1:],"toad",t,18,ax)
        A,B=frame(ax[None]); b=ball(34,r); b=b[b[:,2]>.12]
        for q in b[:15]:
            rr=np.sqrt(1-q[2]**2); hh=np.interp(rr,[0,.38,.70,.93,1.02],[.069,.064,.050,.028,.004])*s; o=(A[0]*q[0]+B[0]*q[1]); n=unit(o*rr*1.1+ax*.75); p.lathe([(.0125*s*r.uniform(.6,1.2),-.001,.8),(.009*s,.0035*s,.95),(0,.005*s,1.)],"white",t+o*R+ax*hh,7,n)
@model("mushroom_brown")
def brown(p,i):
    r=p.rng
    for k in range(9):
        a=k*2.4; d=.05+.055*np.sqrt(k); s=r.uniform(.45,1.); c=np.array([np.cos(a)*d*1.5,np.sin(a)*d*1.5,-.01]); ax=unit(UP+c*2.2); h=.10*s; p.lathe([(.015*s,-.02,.4),(.011*s,h*.5,.8),(.011*s,h,.7)],"gill",c,8,ax); t=c+ax*h; R=.055*s; p.lathe([(R*.2,-.003,.4),(R,-.012*s,.6)],"gill",t,12,ax); p.lathe([(R,-.012*s,.35),(R*.96,.006*s,.5),(R*.62,.022*s,.75),(0,.028*s,.9)],"cap",t,14,ax)
@model("lilypads_a")
def lily(p,i):
    r=p.rng
    for k in range(13):
        a=k*2.4; d=.38*np.sqrt(k); R=r.uniform(.17,.29); c=np.array([np.cos(a)*d*1.35,np.sin(a)*d*1.35,.015+.004*(k%3)]); n=17; b=np.linspace(.16,2*np.pi-.16,n)+r.uniform(0,6.28); V=np.concatenate([c[None],c+np.stack([np.cos(b)*R,np.sin(b)*R,0*b+.012+.008*np.sin(b*3)],1)*[1,1,1]]); T=[[0,j+1,j+2] for j in range(n-1)]; col=(grow.COLUMN["pad"]+.5)/grow.WIDE; y=np.concatenate([[.85],np.full(n,.5)])+r.uniform(-.12,.1); p.add("grow",V,T,np.tile(UP,(n+1,1)),np.stack([np.full(n+1,col),np.clip(y,0.01,.99)],1),np.concatenate([[[.5,1.]],np.stack([.5+.5*np.sin(b*4.),np.zeros(n)],1)]),None)
        if k in (2,6,9):
            q=c+[.03,.02,.03]
            for m,cu,l in ((9,.45,.135),(8,.95,.115),(6,1.9,.085)):
                aa=np.arange(m)*2*np.pi/m+cu; dd=np.stack([np.cos(aa),np.sin(aa),0*aa],1); p.leaves(q+dd*.012,unit(dd+UP*cu),unit(UP-dd*cu*.6),l,l*.42,["white","pink","white"][k%3],1.,unit(UP+dd*.4),.4,.25,-.25,.5,.98,.5,0.)
            b=ball(20,r); b=b[b[:,2]>0]; p.leaves(np.tile(q+UP*.02,(len(b),1)),unit(b+UP),b,.045,.010,"honey",1.,None,0,0,0,.5,.9,flutter=0.)
def litter(r,n,R): a=r.uniform(0,6.28,n); d=R*np.sqrt(r.random(n)); return np.stack([np.cos(a)*d,np.sin(a)*d,0*d],1)
AUTUMN=["leaf_red","leaf_orange","leaf_orange","leaf_brown","gold","gold"]
@model("leaves_flat")
def leavesflat(p,i):
    r=p.rng; n=150; P=litter(r,n,1.3)+UP*r.uniform(.008,.03,n)[:,None]; D=way(r,n); p.leaves(P,D,unit(UP+r.normal(0,.22,(n,3))),r.uniform(.055,.095,n),r.uniform(.040,.068,n),AUTUMN,1.,np.tile(UP,(n,1)),.5,.22,-.12,.30,.80,flutter=0.,detail=True)
@model("leaves_heap")
def leavesheap(p,i):
    """A heap to run through: a metre and a half across and knee high."""
    r=p.rng; n=1500; a=r.uniform(0,6.28,n); d=np.sqrt(r.random(n)); h=.50*np.clip(1-d**2.,0,1)**.8; P=np.stack([np.cos(a)*d*.95,np.sin(a)*d*.95,h*r.uniform(.82,1.04,n)+.01],1); o=unit(np.stack([np.cos(a)*d*1.0,np.sin(a)*d*1.0,.75+0*a],1)); D=unit(np.cross(o,r.normal(0,1,(n,3)))+o*r.uniform(-.05,.45,(n,1))); p.leaves(P,D,unit(o+r.normal(0,.35,(n,3))),r.uniform(.08,.13,n),r.uniform(.06,.095,n),AUTUMN,np.clip(.55+.5*r.random(n),0,1),o,.5,.24,-.12,.3,.85,flutter=0.,detail=True)
    p.lathe([(.86,-.02,.2),(.72,.18,.3),(.42,.38,.4),(0,.46,.45)],"leaf_brown",sides=18)
@model("needles_flat")
def cones(p,i):
    r=p.rng
    for k in range(5):
        c=np.append(r.uniform(-.8,.8,2),.025); ax=unit(np.append(r.normal(0,1,2),.15)); A,B=frame(ax[None]); n=46; t=np.linspace(0,1,n); a=np.arange(n)*2.4; rr=.026*np.sin(np.clip(t*.85+.12,0,1)*np.pi)**.7; o=np.cos(a)[:,None]*A+np.sin(a)[:,None]*B; p.leaves(c+ax*(t*.085)[:,None]+o*(rr*.45)[:,None],unit(o+ax*.7),unit(ax-o*.3),.026,.022,"needle",1.,None,0,.1,-.1,.3,.9,.6,0.)


# ------------------------------------------------------------------ the red country
@model("cactus_a","cactus_b","cactus_c")
def cactus(p,i):
    r=p.rng
    def rib(path,rad,sides=36):
        p.tube(path,rad,sides,"grow",paint="cactus",lo=.25,hi=.8,flare=lambda run,ang:1+.14*np.cos(ang*9)); path=np.asarray(path); rad=np.asarray(rad); d=unit(np.gradient(path,axis=0)); run=np.concatenate([[0],np.cumsum(np.linalg.norm(np.diff(path,axis=0),axis=1))])
        ref=np.array([1.,0,0]) if abs(d[0,0])<.8 else np.array([0,1.,0]); A=unit(np.cross(d,ref)); B=np.cross(d,A); s=np.arange(.08,run[-1],.13)
        for k in range(9):
            a=k*2*np.pi/9; f=lambda X:np.stack([np.interp(s,run,X[:,j]) for j in range(3)],1); o=unit(np.cos(a)*f(A)+np.sin(a)*f(B)); q=f(path)+o*(np.interp(s,run,rad)*1.13)[:,None]
            for m in range(4): b=unit(o+r.normal(0,.55,q.shape)); p.leaves(q,b,unit(np.cross(b,[.1,.2,1.])),.055,.006,"spine",1.,None,0,0,0,.5,1.,.3,0.)
    dome=lambda R:R*np.array([1.,1.,1.,1.,1.,.96,.80,.50,.05])
    def trunk(H,R): z=np.array([-.2,.4,H*.3,H*.6,H*.8,H-.28,H-.12,H-.03,H]); rib(np.stack([0*z+.03*np.sin(z),0*z,z],1),dome(R)*np.array([.86,.95,1,1.02,1,1,1,1,1]))
    def arm(z0,a,out,H,R):
        o=np.array([np.cos(a),np.sin(a),0]); b=UP*z0; c=[b+o*.10,b+o*out*.6-UP*.03,b+o*out*.95+UP*.12,b+o*out+UP*.45,b+o*out+UP*H*.6,b+o*out+UP*(H-.24),b+o*out+UP*(H-.10),b+o*out+UP*(H-.02),b+o*out+UP*H]; rib(np.array(c),dome(R))
    if i==0: trunk(5.6,.34); arm(2.2,.4,1.05,2.2,.23); arm(2.9,3.4,.95,1.6,.21)
    elif i==1: trunk(3.8,.30); arm(1.6,1.2,.85,1.5,.20)
    else:
        for (x,y,s) in ((0,0,1.),(.62,.18,.7),(-.35,.5,.55)): z=np.array([-.1,.08,.25,.45,.58,.66,.70])*s; rib(np.stack([0*z+x,0*z+y,z],1),np.array([.26,.36,.41,.36,.24,.12,.02])*s,36)
        for a in np.arange(7)*.9: q=np.array([np.cos(a)*.10,np.sin(a)*.10,.71]); star(p,q[None],unit(q*[1,1,.0]+UP)[None],.055,9,"pink","yellow",.6)
@model("agave_a")
def agave(p,i):
    r=p.rng; n=38; a=np.arange(n)*2.4; t=np.linspace(1,0,n); el=.18+1.15*(1-t); d=np.stack([np.cos(a)*np.cos(el),np.sin(a)*np.cos(el),np.sin(el)],1); p.leaves(d*.05,d,unit(np.cross(np.cross(d,UP)+1e-6,d)),r.uniform(.55,.75,n)*(.65+.35*t),.13,"agave",np.clip(.5+.5*(1-t),0,1),None,0,.32,.10,.25,.85,.30,.12,detail=True)
@model("tumble_a")
def tumble(p,i):
    r=p.rng; b=ball(260,r)
    for k in range(0,260): q=b[k]*.42+[0,0,.42]; e=unit(b[k]+r.normal(0,.9,3))*.44+[0,0,.42]; p.tube(bezier(q,[0,0,.42]+unit(q+e-[0,0,.84])*.30,e,5),[.005,.005,.004,.004,.002],3,"grow",paint="thatch",lo=.3,hi=.9)

@model("crystal_a")
def crystal(p,i):
    """A cluster of six-sided crystals, flat faces, a metre high."""
    r=p.rng
    for k in range(9):
        a=k*2.4; tilt=.0 if k==0 else r.uniform(.25,.75); H=1. if k==0 else r.uniform(.35,.8); R=(.13 if k==0 else r.uniform(.05,.10)); ax=unit(np.array([np.cos(a)*tilt,np.sin(a)*tilt,1.])); c=np.array([np.cos(a),np.sin(a),0.])*(0 if k==0 else r.uniform(.08,.20))-ax*.1; A,B=frame(ax[None]); A=A[0]; B=B[0]
        ring=lambda z,rad:np.array([c+ax*z+(np.cos(b)*A+np.sin(b)*B)*rad for b in np.arange(6)*np.pi/3+r.uniform(0,.02)])
        lo=ring(0,R*.85); mid=ring(H*r.uniform(.66,.8),R); tip=c+ax*H+(A*r.uniform(-.3,.3)+B*r.uniform(-.3,.3))*R
        for j in range(6):
            q=np.array([lo[j],lo[(j+1)%6],mid[(j+1)%6],mid[j]]); n=unit(np.cross(q[1]-q[0],q[3]-q[0])); p.add("grow",q,[[0,1,2],[0,2,3]],np.tile(n,(4,1)),np.array([[.1,.1],[.2,.1],[.2,.9],[.1,.9]]),None,None)
            q=np.array([mid[j],mid[(j+1)%6],tip]); n=unit(np.cross(q[1]-q[0],q[2]-q[0])); p.add("grow",q,[[0,1,2]],np.tile(n,(3,1)),np.array([[.1,.5],[.2,.5],[.15,.9]]),None,None)


import oerwoud  # noqa: E402
oerwoud.add(model,crown,UMBRELLA)                     # the island of the dinosaurs


def main():
    todo=[a for a in (sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else [])]
    ART.mkdir(parents=True,exist_ok=True)
    try: grow.paints(ART/"T_Paints.png")
    except ImportError: print("GROWN no PIL here: the picture of the paints stays as it is")
    book=ART/"stamps.json"; stamps=json.loads(book.read_text()) if book.exists() else {}
    core=inspect.getsource(grow.Plant)+inspect.getsource(export); total=0
    share={"tree_":inspect.getsource(crown)+inspect.getsource(spray)+inspect.getsource(fir),"bush_":inspect.getsource(shrub)}
    for n,(name,(f,i,kw)) in enumerate(MADE.items()):
        if todo and not any(name.startswith(t) for t in todo): continue
        mark=hashlib.md5((core+inspect.getsource(f)+"".join(v for k,v in share.items() if name.startswith(k))+str(sorted(grow.COLUMN.items()))+str((grow.WIDE,PALM))).encode()).hexdigest()[:12]
        if stamps.get(name)==mark: continue
        p=Plant(100+int(hashlib.md5(name.encode()).hexdigest()[:4],16)); f(p,i)
        got=set(p.parts); tris=0; split=name.startswith(("tree_","bush_")) and "foliage" in got
        if split:
            woods=[s for s in got if s.startswith("bark")]; tris+=export(p,name,ART,woods,"_wood"); tris+=export(p,name,ART,["foliage","grow"],"_foliage")
            if "blossom" in got: tris+=export(p,name,ART,["blossom"],"_blossom")
        elif name.startswith("Coconut"): tris+=export(p,name,ART)
        elif name.startswith("tree_"): tris+=export(p,name,ART,None,"_wood")
        elif name.startswith("bush_"): tris+=export(p,name,ART,None,"_foliage")
        else: tris+=export(p,name,ART)
        total+=tris; stamps[name]=mark; book.write_text(json.dumps(stamps,indent=0)); print("GROWN %-18s %7d triangles"%(name,tris),flush=True)
    print("GROWN total",total)
main()
