"""The reef: brains, antlers, tables, fans, organ pipes, sponges, anemones that wave, giant clams with blue lips, sea grass. Many colours, close together, like a garden."""
import numpy as np
from zuid import *
from grow import unit,bezier,UP,ball,frame
from zuid_blad import *


def lump(p,at,R,flat,paint,ridge,size,depth,seed,lo=.2,hi=.9,n=22,sides=46):
    """A round coral with a surface: `ridge` 0 brain (winding valleys), 1 stars, 2 bumps. Light follows the relief, so that it reads from afar."""
    r=np.random.default_rng(seed); ph=r.uniform(0,6.28,(6,3)); dr=unit(r.normal(0,1,(6,3))); at=np.asarray(at,float); t=np.linspace(0,.5*np.pi*1.12,n); a=np.linspace(0,2*np.pi,sides+1); o=np.stack([np.sin(t)[:,None]*np.cos(a)[None],np.sin(t)[:,None]*np.sin(a)[None],np.cos(t)[:,None]*np.ones_like(a)[None]],-1); w=1+.10*np.sin(o@(dr[0]*3)+ph[0,0])+.07*np.sin(o@(dr[1]*5)+ph[1,0]); q=o*R; f=0.
    for k in range(3): f=f+np.sin((q@dr[k])*(6.28/size)*(1+.25*k)+ph[k,0]+1.7*np.sin((q@dr[k+3])*(6.28/size)*.55+ph[k,1]))
    e=np.abs(f/1.7)**.7-.5 if ridge==0 else (np.cos(np.clip(np.abs(f),0,3))*.6 if ridge==1 else f*.25); V=at+o*(R*w*(1+depth*e))[...,None]*[1,1,flat]; V[:,-1]=V[:,0]; sheet(p,V,lo+(hi-lo)*np.clip(.5+.75*e,0,1),np.zeros((n,sides+1,2))+[.5,1.],np.clip(.45+.65*np.cos(t)[:,None]+.25*e,.2,1),0.,paint,"koraal"); return V
def antler(p,s,d,L,q,k,paint,tip,spread=.65,fork=3,slot="koraal"):
    """Staghorn: arms that fork, with pale tips."""
    r=p.rng; e=s+d*L; g=bezier(s,s+d*L*.5+r.normal(0,.04*L,3),e,4); p.tube(g,np.linspace(q,q*.8,4),6 if k else 5,slot,paint=paint,lo=.30+.08*(2-k),hi=.55+.10*(2-k))
    if not k: p.tube(np.stack([e-d*q*.3,e+d*q*1.6,e+d*q*2.6]),[q*.80,q*.62,q*.15],5,slot,paint=tip,lo=.7,hi=1.); return
    for _ in range(fork): antler(p,e-d*L*r.uniform(0,.35),unit(d*.8+r.normal(0,spread,3)+UP*.35),L*r.uniform(.66,.92),q*.80,k-1,paint,tip,spread,fork if r.random()<.6 else 2,slot)
@model("koraal_hersen_a","koraal_hersen_b")
def hersen(p,i):
    if i==0: lump(p,(0,0,-.1),.85,.80,"hersenkoraal",0,.15,.050,1); lump(p,(1.0,.45,-.1),.48,.8,"oerjong",0,.11,.05,2); lump(p,(-.75,.80,-.08),.38,.8,"roze_koraal",1,.09,.05,3)
    else: lump(p,(0,0,-.1),.62,.7,"vuurkoraal",1,.10,.055,4); lump(p,(-.72,.10,-.1),.46,.85,"paars_koraal",0,.10,.05,5); lump(p,(.35,.70,-.1),.34,.85,"hel",2,.12,.07,6)
@model("koraal_gewei_a","koraal_gewei_b","koraal_gewei_c")
def gewei(p,i):
    r=p.rng; paint,tip=(("honey","white"),("strelitzia","white"),("roze_koraal","schelp"))[i]
    for k in range((15,13,17)[i]): a=k*2.39996; o=ring(a); s=o*.07*np.sqrt(k)-UP*.08; antler(p,s,unit(o*(.25+.07*k)+UP*(1.-.02*k)),(.30,.26,.22)[i]*r.uniform(.8,1.1),(.034,.030,.026)[i],2,paint,tip,(.55,.6,.7)[i])
@model("koraal_tafel_a","koraal_tafel_b")
def tafel(p,i):
    """A table: flat as a plate on one leg, fish sleep under it."""
    r=p.rng
    for x,y,R,h in (((0,0,1.35,.95),(.75,-.8,.85,.55),(-.9,.75,.70,1.25)) if i==0 else ((0,0,.95,.60),(.55,.55,.6,.95))):
        at=np.array([x,y,0]); p.tube(np.stack([at-UP*.1,at+UP*h*.6,at+UP*h*.92]),[.13,.10,R*.42],12,"koraal",paint="cocoa",lo=.3,hi=.7); n=9; m=54; q=np.linspace(0,1,n); a=np.linspace(0,2*np.pi,m+1); w=1+.07*np.sin(a*3+x*5)+.05*np.sin(a*7+1)+.022*np.sin(a*19); V=at+np.stack([(q[:,None]*w[None])*R*np.cos(a)[None],(q[:,None]*w[None])*R*np.sin(a)[None],h+.10*R*q[:,None]**2+.012*np.sin(q[:,None]*40+a[None]*9)],-1); V[:,-1]=V[:,0]; c=("hel","paars_koraal","olijf")[r.integers(0,2)]; sh=.45+.12*np.sin(a*23)[None]*q[:,None]+.42*q[:,None]**7; sheet(p,V,sh,np.zeros((n,m+1,2))+[.5,1.],1.,0.,c,"koraal"); sheet(p,V-UP*.035,sh*.45,np.zeros((n,m+1,2))+[.5,1.],.45,0.,"cocoa","koraal")
        k=170; b=r.uniform(0,6.28,k); d=np.sqrt(r.random(k))*R*.97; s=at+ring(b)*d[:,None]+UP*(h+.10*R*(d/R)**2)[:,None]; p.leaves(s,unit(UP+ring(b)*.35+r.normal(0,.2,(k,3))),ring(b+1.57),.075*r.uniform(.6,1.2,k),.030,c,1.,UP,.3,.3,0,.5,1.,.5,0.)
@model("koraal_waaier_a","koraal_waaier_b","koraal_waaier_c")
def zeewaaier(p,i):
    """A sea fan: a net of a thousand twigs, all in one plane, that sways with the swell."""
    r=p.rng; paint=("orchidee","vuurkoraal","paars_koraal")[i]; H=(1.5,1.2,1.0)[i]; q=r.uniform(-1,1,(2600,2)); q=q[(q[:,0]**2*1.15+((q[:,1]-.05)/.95)**2)<.92]; q=q[q[:,1]>-.75]; goals=np.stack([.10*np.sin(q[:,0]*2.5)*H*.5,q[:,0]*H*.62,(q[:,1]+1)*.5*H],1); P,par=grow_to(r,np.array([[0,0,-.06],[0,0,.05],[0,.01,.14]]),goals[:1500],.036*H,9.,.042*H,.03,.05,most=2600); kids=[[] for _ in P]
    for k in range(1,len(P)): kids[par[k]].append(k)
    w=np.zeros(len(P))
    for k in range(len(P)-1,-1,-1): w[k]+=(.0045**2.4 if not kids[k] else 0); w[par[k]]+=w[k] if k else 0
    R=np.maximum(w**(1/2.4),.0048)
    for k in range(1,len(P)): z=P[k][2]/H; p.tube(np.stack([P[par[k]],P[k]]),[min(R[par[k]],R[k]*1.5),R[k]],3 if R[k]<.012 else 5,"foliage",paint=paint,lo=.35+.3*z,hi=.5+.45*z,sway=.0)
@model("koraal_buis_a","koraal_buis_b")
def buis(p,i):
    """Sponges like chimneys, and organ pipes."""
    r=p.rng
    if i==0:
        for k in range(9): a=k*2.39996; o=ring(a); s=o*.13*np.sqrt(k); h=r.uniform(.45,1.25)*(1.1-.06*k); q=r.uniform(.075,.12); d=unit(UP+o*.25*r.uniform(.3,1.2)); c=np.stack([s+d*h*t for t in np.linspace(-.08,1,9)]); w=q*(1+.10*np.sin(np.linspace(0,9,9)+k)); p.tube(c,w,12,"koraal",paint=("strelitzia","paars_koraal","sun")[k%3],lo=.30,hi=.88); ax=c[-1]; p.lathe([(q*1.0,0,.9),(q*.78,.012,1.),(q*.70,-.02,.4),(q*.55,-.12,.10),(0,-.16,.02)],("strelitzia","paars_koraal","sun")[k%3],ax,12,d)
    else:
        for k in range(34): a=k*2.39996; o=ring(a); s=o*.060*np.sqrt(k); h=.42*(1-.012*k)*r.uniform(.8,1.1); p.tube(np.stack([s-UP*.05,s+o*.03+UP*h]),[.026,.030],7,"koraal",paint="heliconia",lo=.3,hi=.75); b=ring(np.arange(8)*.785); p.leaves(np.tile(s+o*.03+UP*h,(8,1)),unit(b*.8+UP*.8),np.tile(UP,(8,1)),.055,.018,"anemoon",1.,None,0,.1,.2,.5,1.,.5,.8)
@model("koraal_anemoon_a")
def anemoon(p,i):
    """An anemone: a cushion of soft fingers. The orange fish live in it."""
    r=p.rng
    for x,y,R,c in ((0,0,.42,"anemoon"),(.55,.42,.28,"roze_koraal"),(-.42,.52,.24,"anemoon")):
        at=np.array([x,y,.0]); p.lathe([(R*.75,-.05,.3),(R*.85,.10,.4),(R*.70,.20,.5),(0,.24,.5)],"paars_koraal",at,16,slot="koraal"); n=int(300*R/.42*.9)
        k=np.arange(n)+.5; d=np.sqrt(k/n); a=k*2.39996
        for j in range(n): o=ring(a[j]); s=at+o*R*.80*d[j]+UP*(.23-.12*d[j]**2); L=R*r.uniform(.55,.8); e=s+unit(o*(.15+1.1*d[j])+UP+r.normal(0,.18,3))*L; p.tube(np.stack([s,(s+e)/2+o*.02,e]),[.016,.014,.018],4,"foliage",paint=c,lo=.25,hi=1.,sway=.9)
@model("koraal_blad_a")
def bladkoraal(p,i):
    """Leaf coral: thin shelves, one above the other like a rose."""
    r=p.rng; p.lathe([(.24,-.10,.2),(.20,.05,.3),(.12,.22,.4),(.0,.32,.4)],"roze_koraal",(0,0,0),14,slot="koraal")
    for k in range(16):
        a=k*2.39996; o=ring(a); u=(k+.5)/16; s=o*(.03+.10*u)+UP*(.30-.34*u); n=7; m=15; q=np.linspace(0,1,n); b=np.linspace(-1.15,1.15,m); R=.40*(.75+.75*u); c=np.cos(b)[:,None]*o+np.sin(b)[:,None]*np.cross(UP,o); V=s+c[None]*(q[:,None,None]*R*(1+.10*np.sin(b*6+k)[None,:,None]))+UP*(R*(.62*q[:,None]**1.4*(1-.35*u)+.07*np.sin(b[None]*5+k)*q[:,None]))[...,None]; sheet(p,V,.30+.35*q[:,None]+.32*q[:,None]**8+.05*np.sin(q[:,None]*30),np.zeros((n,m,2))+[.5,1.],.45+.55*q[:,None],0.,("roze_koraal","vuurkoraal","roze_koraal")[k%3],"koraal")
@model("koraal_paddestoel_a")
def rots_(p,i):
    """A coral head: a whole garden on one block, the kind fish gather round."""
    r=p.rng; skin=lump(p,(0,0,-.35),1.55,1.05,"paars_koraal",2,.42,.10,11,.05,.62,44,96)
    for k in range(34):
        a=k*2.39996; u=np.sqrt((k+.5)/34)*1.35; o=np.append(np.sin(u)*ring(a)[:2],np.cos(u)); q=skin.reshape(-1,3); s=q[(unit(q-[0,0,-.35])@o).argmax()]; sort=k%4      # on the skin itself: beside it they were buried, or hung in the water
        if sort==0: lump(p,s-o*.12,r.uniform(.22,.38),.9,("roze_koraal","oerjong","paars_koraal")[r.integers(0,3)],r.integers(0,3),.09,.06,20+k,n=11,sides=24)
        elif sort==1: [antler(p,s-o*.10,unit(o+r.normal(0,.5,3)),.17,.024,1,("honey","strelitzia","roze_koraal")[k%3],"white",.6) for _ in range(6)]
        elif sort==2: [p.tube(np.stack([s-o*.18,s+unit(o+r.normal(0,.3,3))*r.uniform(.18,.42)]),[.035,.045],8,"koraal",paint=("sun","heliconia")[k%2],lo=.3,hi=.9) for _ in range(5)]
        else: b=ball(70,r); b=b[(b@o)>.1]; p.leaves(s-o*.07+b*.03,b,unit(np.cross(b,o)+.01),.20,.022,("anemoon","orchidee")[k%2],1.,b,.5,.1,.2,.3,1.,flutter=.9,slot="foliage")
@model("schelp_reus_a","schelp_links","schelp_rechts")
def reuzenschelp(p,i):
    """A giant clam: a wavy mouth with lips of blue velvet. The second and third are its two halves: in the game they shut softly long before he is there (nothing in this world bites)."""
    r=p.rng; n=9; m=61; b=np.linspace(0,np.pi,m); q=np.linspace(0,1,n)
    for sd in ((-1,1),(-1,),(1,))[i]:
        wav=.11*np.abs(np.sin(b*3.5))**1.2; out=np.stack([-.62*np.cos(b),sd*(.02+0*b),0*b],1); V=np.zeros((n,m,3)); 
        for k,t in enumerate(q): V[k]=np.stack([-.62*np.cos(b)*(1-.12*t),sd*(.05+.34*np.sin(t*np.pi*.62)*np.sin(b)**.6+wav*t),.50*np.sin(b)**.55*(1-(1-t)**1.8)-.06+.10*t*np.abs(np.sin(b*3.5))],1)
        sheet(p,V,.30+.45*np.abs(np.sin(b*3.5))[None]*.8+.12*np.sin(q[:,None]*26),np.zeros((n,m,2))+[.5,1.],.55+.45*q[:,None],0.,"schelp","grow")
        lip=V[-1]; W=np.stack([lip,lip+np.stack([0*b,-sd*.05*np.sin(b),.035+0*b],1),lip+np.stack([0*b,-sd*.13*np.sin(b)-sd*.03,.012+0*b],1),np.stack([lip[:,0]*.9,lip[:,1]*.25,lip[:,2]-.10],1)]); sheet(p,W,np.stack([.35+.1*np.sin(b*22),.95+.05*np.sin(b*30),.55+.35*np.sin(b*37),.08+0*b]),np.zeros((4,m,2))+[.5,1.],1.,0.,"strelitzia","grow")
@model("grass_zee_a","grass_zee_b")
def zeegras(p,i):
    r=p.rng; n=(110,80)[i]; H=(.70,.38)[i]; q=np.concatenate([r.normal(0,.42,(n,2)),np.full((n,1),-.03)],1); p.blades(q,way(r,n),H*r.uniform(.5,1.1,n),r.uniform(.012,.02,n),["zeegras","zeegras","oerjong"],r.uniform(.2,.8,n),3,lo=.2,hi=.95,flutter=1.)
@model("schelp_ster_a")
def sterren(p,i):
    """Blue and orange stars, and a sea cucumber."""
    r=p.rng
    for x,y,s,c in ((0,0,.17,"strelitzia"),(.55,.25,.12,"vuurkoraal"),(-.35,.48,.13,"heliconia")):
        t=r.uniform(0,6)
        for k in range(5): d=ring(t+k*1.2566); at=np.array([x,y,0.]); p.tube(np.stack([at+UP*s*.14,at+d*s*.5+UP*s*.16,at+d*s*1.05+UP*s*.04]),[s*.26,s*.20,s*.08],8,"grow",paint=c,lo=.45,hi=.9)
    t=np.linspace(0,1,9); p.tube(np.stack([.25+.42*t,-.38+.06*np.sin(t*5),.05+0*t],1),.055*np.sin(np.clip(t*.94+.03,0,1)*np.pi)**.4,9,"grow",paint="cocoa",lo=.35,hi=.8)
