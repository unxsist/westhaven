"""Great leaves and ropes, for the jungle, the mangroves and the beach: a leaf with a surface of its own, a torn banana leaf, a palm frond, a fan, a liana, a bromeliad."""
import numpy as np
from zuid import *
from grow import unit,bezier,UP,ball,frame


def spine(c):
    d=unit(np.gradient(c,axis=0)); x=np.cross(d,UP); bad=np.linalg.norm(x,axis=1)<.05; x[bad]=[1,0,0]; x=unit(x)
    for k in range(1,len(x)):
        if x[k]@x[k-1]<0: x[k]*=-1
    return d,x,np.cross(x,d)
def sheet(p,V,shade,uv1,ao,flut,paint,slot,flip=False):
    """A net of points as a leaf: normals from the net itself."""
    a,b=V.shape[:2]; N=unit(np.cross(np.gradient(V,axis=1),np.gradient(V,axis=0))); 
    if N[...,2].mean()<0: N=-N
    i,j=np.meshgrid(np.arange(a-1),np.arange(b-1),indexing="ij"); q=(i*b+j).ravel(); T=np.concatenate([np.stack([q,q+1,q+b+1],1),np.stack([q,q+b+1,q+b],1)]); n=np.cross(V.reshape(-1,3)[T[:,1]]-V.reshape(-1,3)[T[:,0]],V.reshape(-1,3)[T[:,2]]-V.reshape(-1,3)[T[:,0]])
    if (n*N.reshape(-1,3)[T[:,0]]).sum()<0: T=T[:,[0,2,1]]
    w=a*b; p.add(slot,V.reshape(-1,3),T,N.reshape(-1,3),np.stack([np.full(w,(grow.COLUMN[paint]+.5)/grow.WIDE),np.clip(np.broadcast_to(shade,(a,b)).ravel(),.01,.99)],1),np.broadcast_to(uv1,(a,b,2)).reshape(-1,2),np.stack([np.broadcast_to(ao,(a,b)).ravel(),1.-np.broadcast_to(flut,(a,b)).ravel()],1))
def pane(p,c,w,paint,fold=.18,curl=.30,wave=.03,veins=9.,lo=.25,hi=.85,ao=1.,flutter=.6,cross=7,slot="grow",heart=0.,rib="lime"):
    """One great whole leaf along the curve c; w: half its width along it. heart: how far the lobes at its foot reach back."""
    r=p.rng; k=len(c); d,x,u=spine(c); s=np.linspace(-1,1,cross); t=np.linspace(0,1,k); L=np.linalg.norm(np.diff(c,axis=0),axis=1).sum(); f=r.uniform(0,6.28)
    y=np.abs(s)[None]; W=np.asarray(w)[:,None]; V=c[:,None]+x[:,None]*(s[None]*W)[...,None]+u[:,None]*((fold*y-curl*y**2.2)*W+wave*np.sin(t[:,None]*17+f+s[None]*2)*y*L*.5)[...,None]-d[:,None]*(heart*L*y**1.5*(1-t[:,None])**5)[...,None]
    ph=(t[:,None]*veins-y*.9)%1.; vein=np.exp(-(np.minimum(ph,1-ph)/.10)**2); sh=lo+(hi-lo)*(.42+.30*t[:,None]*y+.28*vein+.22*np.exp(-(y/.10)**2)); sheet(p,V,sh,np.stack(np.broadcast_arrays(.5+.5*s[None],1-t[:,None]),-1),ao,flutter*t[:,None]*(.5+.5*y),paint,slot)
    if rib: p.tube(c-u*.004,np.linspace(.020,.004,k)*L**.5,4,slot,paint=rib,lo=.4,hi=.75)
def torn(p,c,w,paint,tears=13,lo=.25,hi=.85,ao=1.,slot="grow",hang=.8,edge=None):
    """A banana leaf: the wind has torn it along its veins, and every strip hangs by itself."""
    r=p.rng; k=len(c); d,x,u=spine(c); T=np.linspace(0,1,k); at=lambda A,t:np.stack([np.interp(t,T,A[:,j]) for j in range(3)],-1); e=np.concatenate([[0],np.sort(np.clip(np.linspace(0,1,tears+1)[1:-1]+r.normal(0,.22/tears,tears-1),.02,.98)),[1]]); L=np.linalg.norm(np.diff(c,axis=0),axis=1).sum()
    p.tube(c,np.linspace(.030,.006,k),5,slot,paint="lime",lo=.45,hi=.85,sway=.3)
    for sd in (-1,1):
        a0=.10
        for j in range(tears):
            t0,t1=e[j],e[j+1]; s=np.linspace(0,1,4); drop=np.clip(a0+r.normal(0,.28)*hang,-.05,1.15); a0=.7*a0+.3*(.25+.35*hang); g=np.stack([t0+(t1-t0)*(.06+.10*s*s*0),t0+(t1-t0)*(.5+0*s),t1-(t1-t0)*.06*s],0); ww=np.interp(g,T,w); an=drop*s[None]**1.2+.12
            V=at(c,g)+at(x,g)*(sd*s[None]*ww*np.cos(an))[...,None]+at(u,g)*(.22*s[None]*(1-s[None])*ww-s[None]*ww*np.sin(an)*.75)[...,None]+at(d,g)*(s[None]*ww*.35)[...,None]; V[1]+=at(u,g[1])*(.022*L*s*0+.010)[:,None]
            sheet(p,V,lo+(hi-lo)*(np.array([.35,.75,.45])[:,None]+.25*(1-s[None])*0+.15*s[None]+r.uniform(-.08,.08)),np.stack(np.broadcast_arrays(.5+.5*sd*s[None],1-g),-1),ao,.8*s[None]*(.4+.6*g),(edge if edge and r.random()<.16 else paint),slot)
def frond(p,c,names,wide,m=30,leaf=.10,lo=.2,hi=.85,slot="foliage",ao0=.45,droop=.35,rib=.022,paint="palm2",first=.16,sharp=.55,flutter=.9,both=False):
    """A palm frond along c: a rib with long narrow leaflets that hang down more towards the tip."""
    r=p.rng; k=len(c); p.tube(c,np.linspace(rib,rib*.2,k),4,slot,paint=paint,lo=.35,hi=.75); t=np.linspace(first,1.,m); s=np.linspace(0,1,k); q=np.stack([np.interp(t,s,c[:,j]) for j in range(3)],1); d,x,u=spine(c); D=unit(np.stack([np.interp(t,s,d[:,j]) for j in range(3)],1)); X=unit(np.stack([np.interp(t,s,x[:,j]) for j in range(3)],1)); U=np.cross(X,D)
    w=wide*(np.sin(np.clip(t*.80+.17,0,1)*np.pi)**.6)+.04
    for sd in (-1,1): p.leaves(q,unit(X*sd+D*(sharp+.5*t[:,None])-UP*(droop*(.6+.6*r.random((m,1))))+U*.10+r.normal(0,.05,(m,3))),unit(U+X*sd*.35+r.normal(0,.12,(m,3))),w*r.uniform(.9,1.08,m),w*leaf+.012,names,np.clip(ao0+(1-ao0)*t,0,1),unit(U+UP*.5),.35,.22,.26,lo,hi,wide=.36,slot=slot,flutter=flutter,detail=False)
def fan(p,at,d,R,paint,n=26,arc=5.0,lo=.25,hi=.9,slot="foliage",cone=.25,ao=1.):
    """The leaf of a fan palm: rays from one point."""
    r=p.rng; d=unit(np.asarray(d,float)); x=np.cross(d,UP); x=unit(x) if np.linalg.norm(x)>.05 else np.array([1.,0,0]); u=np.cross(x,d); a=np.linspace(-arc/2,arc/2,n); e=np.cos(a)[:,None]*d+np.sin(a)[:,None]*x; e=unit(e+u*cone); p.leaves(np.tile(at,(n,1)),e,np.tile(unit(u-d*cone*.5),(n,1)),R*(1-.18*np.abs(a)/(arc/2))*r.uniform(.95,1.04,n),R*arc/n*1.05,paint,ao,u,.4,.22,.16,lo,hi,wide=.60,slot=slot,flutter=.7,detail=True)
def rope(p,pts,rad,slot="foliage",paint="liaan",leaves=0,names=("oerjong","oerblad"),size=.11,twine=True,lo=.15,hi=.6,sway=0.):
    """A liana along points: two strands round each other, with a few leaves."""
    r=p.rng; pts=np.asarray(pts,float); n=len(pts); d=unit(np.gradient(pts,axis=0)); A,B=frame(d); run=np.concatenate([[0],np.cumsum(np.linalg.norm(np.diff(pts,axis=0),axis=1))]); ref=np.array([1.,.2,0.]); A=unit(ref-d*(d@ref)[:,None]); B=np.cross(d,A)
    for k in range(2 if twine else 1): a=run*3.1/max(.4,rad*14)*.35+k*np.pi+r.uniform(0,1); p.tube(pts+(np.cos(a)[:,None]*A+np.sin(a)[:,None]*B)*(rad*.62 if twine else 0),rad*(1. if k==0 else .72),5 if rad<.05 else 7,slot,paint=paint,lo=lo,hi=hi,sway=sway)
    if leaves: t=r.uniform(.02,1,leaves)*(n-1); q=np.stack([np.interp(t,np.arange(n),pts[:,j]) for j in range(3)],1); o=unit(r.normal(0,1,(leaves,3))-UP*.5); p.leaves(q,o,unit(np.cross(o,r.normal(0,1,(leaves,3)))+UP*.6),size*r.uniform(.7,1.3,leaves),size*.62,list(names),r.uniform(.6,1.,leaves),None,0,.18,.2,.3,.85,slot=slot,flutter=1.)
def hang(a,b,sag,n=14): t=np.linspace(0,1,n)[:,None]; return a+(b-a)*t-UP*(4*sag*t*(1-t))
def bromelia(p,at,s,paint="heliconia",slot="foliage"):
    """A rosette in a fork, with a red heart that holds water."""
    r=p.rng; n=15; k=np.arange(n); a=k*2.39996; u=k/n; o=ring(a); d=unit(o*(.25+.95*u)[:,None]+UP*(1.15-.85*u)[:,None]); p.leaves(np.tile(at,(n,1))+o*.02*s,d,unit(UP*.6-o*.7+d*0),s*(.24+.22*u),s*.055,["oerjong","agave"],.45+.55*u,None,0,.3,.28,.3,.9,slot=slot,detail=True,flutter=.3,wide=.3); m=7; o=ring(np.arange(m)*.9); p.leaves(np.tile(at+UP*.05*s,(m,1)),unit(o*.35+UP),unit(UP*.3-o),s*.22,s*.05,paint,1.,None,0,.25,.1,.4,1.,slot=slot,detail=True,flutter=.2,wide=.35)
