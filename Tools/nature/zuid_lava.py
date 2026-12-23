"""The lava country: the first that dare. Trees with red brushes, silver swords, ferns in the cracks, dead trees white as chalk, blocks the mountain threw."""
import numpy as np
from zuid import *
from grow import unit,bezier,UP,ball,frame
from zuid_woestijn import twist,dome,bloom
from zuid_blad import *


@model("tree_ohia_a","tree_ohia_b","tree_ohia_c")
def ohia(p,i):
    """The first tree on the lava: grey and crooked, with red brushes. The honey birds know it."""
    r=p.rng; H=(6.2,4.4,2.4)[i]; W=(2.9,2.6,1.3)[i]; n=9; t=np.linspace(0,1,n); tr=np.stack([(.5,-.7,.2)[i]*t**1.3+.12*np.sin(t*7+i),.14*np.sin(t*5+i),-.3+H*(.38,.30,.30)[i]*t],1); tr[:,:2]-=tr[0,:2]; goals=np.concatenate([cloud(r,m,[W*x,W*y,H*z],(W*s,W*s,H*s*.40),.6) for x,y,z,s,m in ((0,0,.88,.50,80),(-.55,.2,.72,.42,56),(.52,-.1,.76,.44,56),(.05,.62,.66,.34,36))]); P,par=grow_to(r,tr,goals,(.34,.30,.18)[i],99,(.58,.52,.32)[i],.03,.16,most=1600); R,kids=wood(p,P,par,.011,2.2,(.17,.16,.08)[i],"bark_dood",twist(4,.09,1.2),(.8,1.6),sides=14,wob=.4); Q,D=tufts(P,par,kids,R,.030,2,r,.32)
    bunches(p,Q,unit(D*[1,1,.6]),max(4,int((12500,10500,4400)[i]/len(Q))),(.105,.064),["mangrove","mangrove","apple","holly"],np.array([0,0,H*.70]),np.array([W,W,H*.35]),(.17,.17,.11)[i],.6,.3,(.32,1.),lo=.25,hi=.88)
    for q in Q[r.permutation(len(Q))[:(110,90,34)[i]]]:
        if np.linalg.norm((q-[0,0,H*.7])/[W,W,H*.35])<.55: continue
        b=ball(26,r); b[:,2]=np.abs(b[:,2]); b=unit(b); p.leaves(q+UP*.03+b*.01,b,unit(np.cross(b,[.3,.1,1.])),.140,.014,["poppy","heliconia"],1.,b,.6,0,0,.5,1.,flutter=.3,slot="foliage")
@model("tree_lava_dood")
def wit(p,i):
    """The lava went round it: a white tree, standing in black stone."""
    r=p.rng; H=5.4; n=16; t=np.linspace(-.05,1,n); c=np.stack([.5*np.maximum(t,0)**1.4+.10*np.sin(t*7),.16*np.sin(t*5),H*t],1); loft(p,c,.19*(1-.80*np.maximum(t,0))*(1+.4*np.exp(-np.maximum(t,0)*14))+.012,"bark_dood",14,twist(4,.12,1.5),tile=(.8,1.8))
    for k in range(10):
        u=.32+.6*k/10; s=np.array([np.interp(u*H,c[:,2],c[:,j]) for j in range(3)]); o=ring(k*2.39996); L=(1.9-1.3*u)*r.uniform(.7,1.2); g=bezier(s,s+o*L*.6,s+o*L+UP*L*r.uniform(.2,.8),8); g[2:-1]+=r.normal(0,.04,(5,3)); loft(p,g,np.linspace(.075*(1.2-u),.012,8),"bark_dood",7,twist(3,.1,1.),tile=(.6,1.4))
        for j in range(2): q=g[4+j]; w=unit(o+r.normal(0,.8,3)+UP*.3); p.tube(np.stack([q,q+w*L*.18,q+w*L*.32+UP*.04]),[.018,.012,.005],4,"bark_dood")
@model("agave_zilver_a","agave_zilver_b")
def zilver(p,i):
    """The silver sword: a ball of silver blades; once in its life it lights a candle of flowers as tall as his father."""
    r=p.rng
    for x,y,s in (((0,0,1.),(.95,.40,.62)) if i==0 else ((0,0,.85),(-.80,.45,.6),(.35,-.80,.5))):
        at=np.array([x,y,.02]); n=150; b=ball(n,r); b[:,2]=np.abs(b[:,2])*.95-.05; b=unit(b); p.leaves(at+b*.05*s+UP*.10*s,b,unit(UP-b*(b@UP)[:,None]*.8+.01),.42*s*r.uniform(.85,1.1,n),.034*s,["puff","agave","salie"],.55+.45*np.abs(b[:,2]),b,.35,.45,-.18,.35,1.,.30,detail=True,flutter=.1)
        if i==0 and s==1.:
            c=np.stack([0*np.arange(9.),0*np.arange(9.),.2+np.linspace(0,1.55,9)],1); p.tube(c,np.linspace(.055,.02,9),8,"grow",paint="salie",lo=.4,hi=.8,sway=.15)
            for k in range(130): u=k/130; o=ring(k*2.39996); q=np.array([0,0,.42+1.30*u]); L=.20*(1-.7*u)+.03; p.tube(np.stack([q,q+unit(o+UP*.35)*L]),[.007,.005],3,"grow",paint="salie"); bloom(p,q+unit(o+UP*.35)*L,unit(o+UP*.25),.042,7,("orchidee","heliconia","lilac")[k%3],"yellow",.35,1)
@model("fern_lava_a","fern_lava_b")
def spleet(p,i):
    """Bright ferns out of a crack in black stone."""
    r=p.rng; m=(11,8)[i]
    for j in range(m): x=(j/(m-1)-.5)*(1.1,.5)[i]; s=np.array([x,.06*np.sin(x*7),-.06]); o=ring(r.uniform(0,6.28)); L=(.52,.36)[i]*r.uniform(.7,1.1); c=bezier(s,s+o*L*.25+UP*L*.75,s+o*L*.75+UP*L*.45,7); frond(p,c,["oerjong","lime","fern"],L*.22,13,.30,.3,.95,slot="grow",ao0=.4,droop=.05,rib=.006,paint="leaf_red",first=.12,sharp=.35)
@model("grass_lava_a")
def pol(p,i):
    r=p.rng; n=70; q=np.concatenate([r.normal(0,.13,(n,2)),np.full((n,1),-.05)],1); a=np.arctan2(q[:,1],q[:,0])+r.normal(0,.4,n); p.blades(q,ring(a),.42*r.uniform(.5,1.1,n),r.uniform(.005,.009,n),["goudgras","straw"],r.uniform(.6,1.4,n),3,lo=.25,hi=.95)
@model("bush_lava_a")
def bes(p,i):
    """A low bush with berries red as coals: the geese come for it."""
    r=p.rng; Q=dome(p,.75,.60,60,11,(.075,.045),["oerjong","lime","leaf_red"],"cocoa",12,.07,slot="foliage",lo=.3,hi=.95); [p.lathe([(.008,-.014,.5),(.018,0,.8),(.006,.015,1.)],"poppy",q*1.04,6,slot="foliage") for q in Q[r.permutation(len(Q))[:34]]]
@model("flowers_lava")
def eerste(p,i):
    """Fireweed: pink where everything was black a year ago."""
    r=p.rng
    for k in range(9):
        s=np.append(r.normal(0,.28,2),-.04); h=r.uniform(.45,.85); e=s+UP*h+np.append(r.normal(0,.05,2),0); c=bezier(s,s+UP*h*.6,e,7); p.tube(c,np.linspace(.008,.003,7),4,"grow",paint="heliconia",lo=.2,hi=.5,sway=.5); m=16; u=np.linspace(.08,.55,m); a=np.arange(m)*2.4; q=s+(e-s)*u[:,None]; p.leaves(q,unit(ring(a)+UP*.35),np.tile(UP,(m,1)),.10*(1.1-u),.016,["mangrove","oerjong"],.6+.4*u,None,0,.2,.2,.3,.85,flutter=.7)
        for j in range(13): v=.58+.42*j/13; b=ring(j*2.4); q1=s+(e-s)*v; z=.034*(1.15-.8*(j/13.)); p.leaves(np.tile(q1+b*.012,(3,1)),unit(b+ring(j*2.4+np.array([-.8,0,.8]))*.7),np.tile(unit(UP+b*.4),(3,1)),z*1.3,z,"orchidee",1.,None,0,.2,-.1,.4,1.,.5,flutter=.6)
