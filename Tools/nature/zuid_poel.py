"""What the tide leaves behind in the pools of the rock shelves: anemones, urchins, weed, sea lettuce, barnacles. Three times life size, because he must see it from where he stands."""
import numpy as np
from zuid import *
from grow import unit,bezier,UP,ball
from zuid_blad import *
@model("poel_anemoon_a","poel_anemoon_b")
def poelanemoon(p,i):
    """Beadlets with a crown of soft fingers, a few together, one of them shut like a drop of jam."""
    r=p.rng; paint=(("vuurkoraal","roze_koraal"),("hel","anemoon"))[i]
    for k,(x,y,R) in enumerate(((0,0,.115),(.21,.07,.085),(-.10,.19,.075),(.08,-.19,.060))):
        at=np.array([x,y,0.]); body=[(R*.95,-.03,.25),(R*.86,.02,.35),(R*.72,R*.55,.5),(R*.80,R*.80,.6),(0,R*.70,.7)] if k<3 else [(R*.95,-.03,.3),(R,.03,.45),(R*.8,R*.9,.7),(R*.3,R*1.3,.9),(0,R*1.35,.9)]
        p.lathe(body,paint[0],at,20,slot="koraal")
        if k==3: continue
        for ring_,(q,n,L,up) in enumerate(((.78,26,1.05,.35),(.60,20,.85,.75),(.38,13,.65,1.3))):
            for j in range(n):
                a=6.2832*(j+.5*(ring_%2))/n+r.normal(0,.05); o=ring(a); s=at+o*R*q+UP*R*.78; d=unit(o+UP*up); e=s+d*R*L*r.uniform(.85,1.1)
                p.tube(np.stack([s,s+(e-s)*.55+UP*R*.06,e]),[R*.075,R*.062,R*.035],5,"foliage",paint=paint[1],lo=.45,hi=.98,sway=.35)
@model("poel_egel_a")
def poelegel(p,i):
    r=p.rng
    for x,y,R,c in ((0,0,.085,"paars_koraal"),(.24,.10,.065,"zwart"),(-.08,.23,.072,"paars_koraal")):
        at=np.array([x,y,R*.72]); z=np.linspace(0,np.pi,9); p.lathe([(max(np.sin(v)*R,.0004),-np.cos(v)*R*.82,.18) for v in z],c,at,18)
        b=ball(190,r); b=b[b[:,2]>-.45]
        for d in b: L=R*r.uniform(.75,1.15); p.tube(np.stack([at+d*R*[1,1,.82]*.95,at+d*(R*.9+L)]),[.0052,.0008],3,"grow",paint=c,lo=.25,hi=.95)
@model("poel_wier_a")
def poelwier(p,i):
    """Bladder wrack: olive straps that fork, with bubbles, lying out over the rock from one foot."""
    r=p.rng
    def strap(s,d,L,w,k):
        e=s+d*L; c=bezier(s,(s+e)/2+UP*.022,e,6); S=unit(np.cross(UP,d)); b=np.linspace(-1,1,5); V=c[:,None]+S[None,None]*(b*w*1.35)[None,:,None]+UP*(.006*(1-b*b))[None,:,None]+UP*(.008*np.sin(np.linspace(0,7,6)+s[0]*40))[:,None,None]*b[None,:,None]
        sheet(p,V,.34+.38*(1-np.abs(b))[None]*np.ones((6,1))+.12*np.linspace(0,1,6)[:,None],np.zeros((6,5,2))+[.5,1.],np.full((6,1),.9),.35,"mangrove","foliage")
        for t in (.35,.7):
            if r.random()<.55: q=s+d*L*t+UP*.016; z=np.linspace(0,np.pi,6); p.lathe([(max(np.sin(v)*w*.8,.0003),-np.cos(v)*w*.8,.75) for v in z],"goudgras",q,7)
        if k:
            for sd in (-1,1): a=np.arctan2(d[1],d[0])+sd*r.uniform(.25,.55); strap(e,unit(ring(a)+UP*r.uniform(-.10,.14)),L*r.uniform(.65,.9),w*.85,k-1)
    for j in range(11): a=j*2.39996; strap(ring(a)*.02+UP*.01,unit(ring(a)+UP*r.uniform(.05,.55)),r.uniform(.11,.17),.017,2)
@model("poel_wier_b")
def zeesla(p,i):
    """Sea lettuce: thin green frills that let the light through."""
    r=p.rng
    for j in range(13):
        a=j*2.39996; o=ring(a); S=np.cross(UP,o); n=7; m=17; q=np.linspace(0,1,n); b=np.linspace(-1,1,m); R=r.uniform(.12,.21); ph=r.uniform(0,6.28)
        V=np.zeros((n,m,3))
        for k,t in enumerate(q): V[k]=o*(R*t)+S[None]*(b[:,None]*R*.62*np.sin(np.pi*np.clip(t*.80+.10,0,1))**.7)+UP*(.02+R*.62*t*(1-.35*t)+.030*t*np.sin(b*9+ph)*np.abs(b)**.7)[:,None]+o*(.022*t*np.cos(b*8+ph))[:,None]
        sheet(p,V,.45+.5*q[:,None]*(.75+.25*np.cos(b*9+ph))[None],np.zeros((n,m,2))+[.5,1.],np.clip(.45+.6*q[:,None],0,1),.5*q[:,None],"lime" if j%3 else "oerjong","foliage")
@model("poel_pok_a")
def zeepokken(p,i):
    """Barnacles: little white volcanoes, grown against each other."""
    r=p.rng; q=r.normal(0,.10,(150,2)); keep=[]
    for x in q:
        if all(np.hypot(*(x-k[:2]))>.036 for k in keep): keep.append(np.array([x[0],x[1],r.uniform(.017,.036)]))
    for x,y,R in keep: p.lathe([(R,-.012,.45),(R*.86,R*.35,.75),(R*.52,R*1.05,.98),(R*.40,R*1.02,.55),(R*.30,R*.45,.10),(0,R*.40,.08)],"schelp",np.array([x,y,0.]),9)
