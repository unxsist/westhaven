"""The mangrove and the swamp: trees that stand on their toes in the water, cypresses with beards and knees, palms without a trunk, papyrus, and lilies a child could sit on."""
import numpy as np
from zuid import *
from grow import unit,bezier,UP,ball,frame
from zuid_woestijn import twist,dome,bloom
from zuid_blad import *
from zuid_jungle import crown,walls


def stilts(p,c,rad,n,z0,z1,reach,foot,seed,thick=.075,split=.55,slot="bark_camphor"):
    """Roots that leave the trunk between z0 and z1 and come down in arches; many fork once, a few hang and have not reached the mud yet."""
    r=np.random.default_rng(seed); E=[]
    for k in range(n):
        a=k*2.39996+r.uniform(-.25,.25); o=ring(a); u=(k+.5)/n; z=z0+(z1-z0)*u; s=np.array([np.interp(z,c[:,2],c[:,j]) for j in range(3)]); R=reach*(.45+.75*u)*r.uniform(.8,1.15); e=np.array([s[0],s[1],0.])+o*R+UP*foot; m=s+o*R*.62+UP*(z*.16+.10); g=bezier(s,m,e,12); g[1:-1]+=r.normal(0,.02*R,(10,3)); q=thick*r.uniform(.75,1.25); loft(p,g,np.linspace(q*1.15,q*.62,12),slot,8,tile=(.6,1.4),ao=lambda run,b:.75+0*run+0*b)
        if r.random()<split: i=r.integers(5,8); o2=ring(a+r.choice([-1,1])*r.uniform(.5,1.)); e2=np.array([g[i][0],g[i][1],0.])+o2*R*r.uniform(.25,.5)+UP*foot; loft(p,bezier(g[i],g[i]+o2*R*.22+UP*.05,e2,9),np.linspace(q*.75,q*.45,9),slot,6,tile=(.6,1.4),ao=lambda run,b:.75+0*run+0*b)
@model("tree_mangrove_a","tree_mangrove_b","tree_mangrove_c","tree_mangrove_d")
def mangrove(p,i):
    """It walks into the sea on its roots. Between them the little fish are safe."""
    r=p.rng; H=(8.6,6.8,10.4,4.2)[i]; W=(4.4,4.2,4.2,2.4)[i]; z0=(1.0,.7,1.3,.45)[i]; z1=(3.0,2.2,3.9,1.4)[i]; n=22; Ht=(4.2,3.1,5.6,1.9)[i]; z=np.linspace(z0*.75,Ht,n); t=(z-z[0])/(Ht-z[0]); L=((.6,.2),(-.9,.4),(.3,-.5),(.3,.1))[i]; c=np.stack([L[0]*t**1.4+.10*np.sin(t*6),L[1]*t**1.4+.08*np.sin(t*5+1),z],1); rad=(.19,.17,.22,.09)[i]*(.55+.65*np.minimum(1,t*3.2)-.25*t); loft(p,c,rad,"bark_camphor",16,twist(4,.10,1.2),tile=(.8,1.8)); stilts(p,c,rad,(19,18,24,12)[i],z0,z1,(2.6,2.7,2.9,1.3)[i],-1.4,61+i,(.070,.066,.078,.036)[i]); trunk=np.array([c[-3],c[-1],c[-1]+UP*.3])
    pl=([(0,0,.90,.52,70),(-.50,.28,.76,.46,56),(.52,.05,.78,.46,56),(.0,-.60,.72,.40,44)],[(-.1,0,.88,.52,66),(.50,.28,.76,.46,54),(-.55,-.2,.74,.46,54),(.2,-.6,.70,.36,36)],[(0,0,.92,.50,72),(-.48,-.3,.80,.46,58),(.5,.2,.78,.46,58),(-.1,.62,.72,.38,40)],[(0,0,.86,.60,50),(.45,.2,.70,.46,34),(-.45,-.2,.68,.46,34)])[i]
    P,par,R,Q=crown(p,trunk,H,W,pl,(.42,.40,.46,.26)[i],(.74,.72,.80,.46)[i],float(rad[-1])*.95,"bark_camphor",(13000,12000,14000,5000)[i],((.20,.095),(.20,.095),(.21,.10),(.15,.07))[i],["mangrove","mangrove","oerblad","oerjong"],twist(4,.06,.9),spread=(.34,.34,.36,.22)[i],out=(.55,.55,.6,.3)[i],deep=.30,flat=.35,most=1700,lo=.22,hi=.9,drop=.05)
    # The seeds hang like green candles.
    for q in Q[r.permutation(len(Q))[:(26,24,26,10)[i]]]: L=r.uniform(.16,.30); p.tube(np.stack([q,q-UP*L*.6,q-UP*L]),[.010,.014,.004],5,"foliage",paint="oerjong",lo=.3,hi=.7)
@model("tree_mangrove_jong")
def jong(p,i):
    """Children of the mangrove, standing in the mud in a row of five."""
    r=p.rng
    for k in range(7):
        s=np.append(r.normal(0,.55,2),-1.0); h=r.uniform(1.3,2.0); e=s+UP*h+np.append(r.normal(0,.10,2),0); p.tube(bezier(s,(s+e)/2+np.append(r.normal(0,.05,2),0),e,6),np.linspace(.022,.010,6),5,"foliage",paint="cocoa",lo=.3,hi=.7,sway=.2)
        for j in range(4): zc=e-UP*.16*j; o=ring(j*1.571+k); p.leaves(np.stack([zc,zc]),np.stack([unit(o+UP*.5),unit(-o+UP*.5)]),np.tile(UP,(2,1)),.17*r.uniform(.8,1.2),.08,["oerjong","mangrove"],1.-.12*j,None,0,.2,.1,.4,.95,slot="foliage",detail=True,flutter=.8)
@model("tree_moeras_a","tree_moeras_b")
def cipres(p,i):
    """The bald cypress: a foot like a skirt in black water, and grey beards from every branch."""
    H=(17.5,13.5)[i]; Ht=(12.5,9.)[i]; r=p.rng; c,rad=walls(p,Ht,(.62,.56)[i],(9,7)[i],(1.05,1.2)[i],(3.2,2.6)[i],71+i,"bark_cedar",(88,76)[i],44,((.015,.01),(-.05,.02))[i],.42,(1.2,3.)); trunk=np.array([c[-6],c[-3],c[-1],c[-1]+UP*.6]); W=(5.2,5.6)[i]
    pl=([(0,0,.95,.34,44),(-.50,.20,.82,.36,48),(.52,.15,.86,.34,46),(.10,-.58,.78,.36,46),(-.20,.62,.72,.32,38),(.58,-.42,.68,.26,26)],[(.1,0,.93,.40,50),(-.56,.10,.82,.38,50),(.60,.30,.80,.36,46),(.05,-.65,.76,.36,44),(-.35,.62,.70,.28,28)])[i]
    P,par,R,Q=crown(p,trunk,H,W,pl,.52,.92,float(rad[-1])*.95,"bark_cedar",(17000,16000)[i],(.17,.05),["jeneverbes","fern","mangrove"],twist(5,.06,.7),spread=.32,out=.7,deep=.16,flat=.75,most=1900,lo=.25,hi=.85); 
    k=np.array([j for j in range(len(trunk),len(P)) if .018<R[j]<.16]); 
    for j in r.permutation(k)[:(120,110)[i]]:      # Spanish moss
        q=P[j]; L=r.uniform(.7,2.4); m=9; b=q+np.append(r.normal(0,.10,2),0); t=np.linspace(.0,1,m); g=b-UP*(L*t)[:,None]+np.stack([.05*np.sin(t*6+j),.05*np.cos(t*5+j),0*t],1); a=r.uniform(0,6.28,m); p.leaves(g,unit(ring(a)*.25-UP),ring(a+1.57),L*.36*(1.1-.5*t),.11*(1.15-.8*t),["salie","puff","salie"],.55+.45*t,None,0,.3,.05,.15,.72,slot="foliage",flutter=1.); p.leaves(g,unit(ring(a+2.)*.3-UP),ring(a),L*.30*(1.1-.5*t),.09*(1.15-.8*t),["salie"],.5+.45*t,None,0,.3,.05,.15,.7,slot="foliage",flutter=1.)
@model("tree_knieen_a","tree_knieen_b")
def knieen(p,i):
    """The knees of the cypress: its roots come up for air. A whole family of gnomes, says he."""
    r=p.rng
    for k in range((13,8)[i]):
        a=k*2.39996; d=(1.5,1.0)[i]*np.sqrt(k/12.); at=ring(a)*d
        for q in range(r.integers(1,4)):      # a few pointed tips out of one folded foot, each leaning its own way
            h=r.uniform(.40,1.20)*(1.-.22*d)*(1.,.62,.45)[q]; o=ring(r.uniform(0,6.28)); n=13; z=np.linspace(-.9,h,n); t=np.clip(z/h,0,1); c=at+o*(.13*q)+o*(.24*h*t**1.6)[:,None]*(q>0)+np.stack([.06*np.sin(z*7+k)*t,.05*np.cos(z*6+k)*t,z],1); w=(.27*(1-t)**1.35+.018)*(.75+.4*h); loft(p,c,w,"bark_cedar",20,twist(5+k%3,.30,1.1),tile=(.6,1.2))
@model("tree_moeras_dood")
def kaal(p,i):
    """A dead giant in the water, white as bone, with the herons' nest in its fork."""
    r=p.rng; H=11.; c,rad=walls(p,H,.50,7,.8,2.2,75,"bark_dood",60,36,(.03,-.02),.62,(1.,2.4)); trunk=c[-1]
    for k in range(9):
        u=.45+.52*(k/9.); s=np.array([np.interp(u*H,c[:,2],c[:,j]) for j in range(3)]); a=k*2.39996; o=ring(a); L=(3.4-2.3*u)*r.uniform(.8,1.2); e=s+o*L+UP*L*r.uniform(.25,.7); g=bezier(s,s+o*L*.6+UP*L*.05,e,9); g[2:-1]+=r.normal(0,.05,(6,3)); loft(p,g,np.linspace(.17-.10*u,.02,9),"bark_dood",8,twist(3,.08,1.),tile=(.7,1.6))
        for j in range(3): q=g[4+j]; w=unit(o+r.normal(0,.7,3)+UP*.3); p.tube(bezier(q,q+w*L*.18,q+w*L*.34+UP*.1,5),np.linspace(.035,.008,5),5,"bark_dood")
    s=trunk+UP*.12
    for k in range(120): a=r.uniform(0,6.28); q=s+ring(a)*r.uniform(.28,.62)+UP*r.uniform(-.10,.24); d=unit(np.cross(ring(a),UP)+r.normal(0,.35,3)*[1,1,.4]); p.tube(np.stack([q-d*.38,q,q+d*.38])+np.array([[0,0,-.02],[0,0,.03],[0,0,-.02]]),[.011,.013,.007],3,"foliage",paint="thatch",lo=.1,hi=.5)
@model("bush_nipa_a","bush_nipa_b")
def nipa(p,i):
    """The palm without a trunk: feathers that come straight out of the mud."""
    r=p.rng; m=(15,10)[i]; H=(5.2,3.4)[i]
    for j in range(m): u=(j+.5)/m; o=ring(j*2.39996); L=H*r.uniform(.8,1.08); s=o*.28*np.sqrt(u)-UP*.9; c=bezier(s,s+o*L*(.06+.20*u)+UP*L*(.85-.1*u),s+o*L*(.35+.35*u)+UP*L*(.92-.42*u),13); frond(p,c,["mangrove","palm","oerjong"],L*.19,30,.075,.22,.86,ao0=.40,droop=.10,rib=.030,first=.22,sharp=.55)
@model("bush_papyrus_a","bush_papyrus_b")
def papyrus(p,i):
    """Green fireworks on stalks."""
    r=p.rng; n=(30,18)[i]; H=(2.7,1.7)[i]
    for j in range(n):
        a=j*2.39996; q=ring(a)*(.09*np.sqrt(j)*(1.1,1.)[i]); s=q-UP*.8; h=H*r.uniform(.72,1.08); e=q+unit(q+[1e-3,0,0])*h*.16*r.uniform(.3,1.4)+UP*h; p.tube(bezier(s,q*1.1+UP*h*.55,e,6),np.linspace(.017,.009,6),4,"foliage",paint="oerjong",lo=.15,hi=.7,sway=.35); b=ball(34,r); b[:,2]=np.abs(b[:,2])*.8-.12; b=unit(b); L=r.uniform(.26,.38)*(1.,.8)[i]; p.leaves(np.tile(e,(34,1)),b,unit(np.cross(b,r.normal(0,1,(34,3)))),L,.010,["oerjong","populier"],1.,b,.5,0,.35,.45,1.,.45,.9,slot="foliage")

# ------------------------------------------------------------------ on the water and in the mud
def pad(p,at,R,paint,rim=.0,ao=1.,rings=4,n=26,red=False):
    """A lily pad with its cut and its veins; rim: how high its edge stands up."""
    r=p.rng; g=r.uniform(0,6.28); cut=.14 if rim<=0 else .035; b=np.linspace(cut,2*np.pi-cut,n)+g; q=np.concatenate([np.linspace(.04,1,rings+1)]+([np.array([1.012,1.03])] if rim else [])); z=np.concatenate([0*np.linspace(0,1,rings+1)]+([np.array([rim*.55,rim])] if rim else [])); wob=1+.025*np.sin(b*7)+.015*np.sin(b*13); V=np.asarray(at)+(np.stack([np.cos(b),np.sin(b),0*b],1)[None]*(q[:,None]*wob[None])[...,None]*R)+UP*(z[:,None]+.006*np.sin(b*4)[None]*q[:,None])[...,None]; vein=np.abs(np.sin((b-g)*8)); sh=.38+.30*q[:,None]*0+.20*(1-vein[None])**3+.10*np.sin(b*3)[None]
    if rim: sh=sh+np.concatenate([np.zeros(rings+1),[-.05,-.25]])[:,None]
    sheet(p,V,sh,np.stack(np.broadcast_arrays(.5+.5*np.cos(b)[None]*0+.0*q[:,None],1-q[:,None]*0),-1),ao,.10,paint,"grow")
def lily(p,at,s,paint):
    r=p.rng
    for k in range(4): m=(9,9,8,6)[k]; o=ring(np.arange(m)*2*np.pi/m+k*.35); p.leaves(np.tile(at,(m,1))+o*.02*s,unit(o*(1.1-.28*k)+UP*(.18+.42*k)),unit(UP-o*.6),s*(.26-.035*k),s*.085,paint,.8+.2*(k<2),None,0,.35,-.18,(.30,.45,.6,.7)[k],1.,.42,.05,detail=True)
    p.lathe([(.035*s,.01,.5),(.045*s,.05*s,.8),(.02*s,.08*s,1.),(0,.085*s,1.)],"sun",at,9)
@model("lelie_reus_a")
def reus(p,i):
    """The giant lily: leaves like round trays with a raised rim. A child could sit on one."""
    r=p.rng
    for x,y,R in ((0,0,.95),(1.75,.35,.80),(.55,1.70,.86),(-1.55,.85,.72),(-.95,-1.45,.90),(1.05,-1.35,.62),(-2.45,-.55,.55)): pad(p,(x,y,.012+r.uniform(0,.006)),R,("mangrove","oerjong","baobab")[r.integers(0,3)],.085,rings=5,n=34)
    lily(p,np.array([.95,.85,.04]),1.5,"lelie"); lily(p,np.array([-.75,-.25,.04])+np.array([-.2,.35,0]),1.25,"white")
@model("lelie_a","lelie_b")
def lelie(p,i):
    r=p.rng; n=(26,17)[i]
    for k in range(n): a=k*2.39996; d=(.33,.36)[i]*np.sqrt(k); pad(p,(np.cos(a)*d*1.3,np.sin(a)*d,.008+.003*(k%4)),r.uniform(.14,.27),("mangrove","oerblad","oerjong","leaf_red")[r.choice(4,p=[.4,.25,.3,.05])],rings=2,n=13)
    for k in range((4,2)[i]): a=k*1.9+.6; d=r.uniform(.5,1.2); lily(p,np.array([np.cos(a)*d*1.3,np.sin(a)*d,.05]),r.uniform(.6,.9),("lelie","white","lelie","sun")[k])
@model("grass_ademwortel")
def adem(p,i):
    """Breathing roots: a bed of pencils in the mud."""
    r=p.rng; n=70; q=np.concatenate([r.normal(0,.60,(n,2)),np.full((n,1),-.25)],1)
    for k in range(n): h=.25+r.uniform(.06,.24); p.tube(np.stack([q[k],q[k]+UP*h*.6,q[k]+UP*h+np.append(r.normal(0,.015,2),0)]),[.012,.010,.004],4,"grow",paint="cocoa",lo=.15,hi=.75)
@model("grass_moeras_a","grass_moeras_b")
def zegge(p,i):
    """Sedge: dark tussocks with wet feet, with brown spikes."""
    r=p.rng; n=(150,110)[i]; H=(1.05,.62)[i]; q=np.concatenate([r.normal(0,(.26,.34)[i],(n,2)),np.full((n,1),-.10)],1); a=np.arctan2(q[:,1],q[:,0])+r.normal(0,.5,n); p.blades(q,ring(a),H*r.uniform(.6,1.1,n),r.uniform(.010,.018,n),["mangrove","reed","oerjong"],r.uniform(.4,1.1,n),3,lo=.15,hi=.85)
    for k in range((9,5)[i]): s=np.append(r.normal(0,.2,2),0.); h=H*r.uniform(.9,1.2); p.tube(np.stack([s,s+UP*h*.6,s+UP*h+np.append(r.normal(0,.06,2),0)]),[.006,.005,.003],3,"grow",paint="reed",sway=.5); p.lathe([(.004,-.10,.4),(.013,-.06,.5),(.011,.04,.6),(0,.08,.7)],"cattail",s+UP*h*.95,5)
@model("flowers_moeras")
def moerasbloem(p,i):
    r=p.rng
    for k in range(9):
        s=np.append(r.normal(0,.36,2),-.05); m=8; o=ring(np.arange(m)*.785+k); p.leaves(np.tile(s,(m,1)),unit(o*.55+UP),unit(UP*.4-o),r.uniform(.30,.55,m),.045,["mangrove","oerjong"],.75,None,0,.25,.3,.25,.8,slot="grow",detail=True,flutter=.6); h=r.uniform(.45,.75); e=s+UP*h+np.append(r.normal(0,.06,2),0); p.tube(np.stack([s,s+UP*h*.6,e]),[.010,.008,.006],5,"grow",paint="oerjong",lo=.4,hi=.7,sway=.4); bloom(p,e,unit(UP+ring(k*1.3)*.5),.10,6,("white","lelie","white")[k%3],"yellow",.55,2)
