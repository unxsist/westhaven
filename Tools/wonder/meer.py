"""The things of the twenty-two later stories (IslandRegieMeer.cpp and IslandRegieNogMeer.cpp say where each has its origin). See basis.py."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from basis import *
from geheim import ruw, vlak, NAARX, bloempje, paddo, STEEN, STEEND, STEENL, MOS, HOUT, HOUTD, HOUTL, HUID
parts={}
def deel(f): parts[f.__name__]=f; return f
S,C=math.sin,math.cos
def buis(p,pad,stralen,mat,kleur,seg=12,caps=True):
    """A pipe that is not equally thick everywhere."""
    a=np.arange(seg)/seg*2*PI; return p.sweep(pad,np.stack([np.cos(a),np.sin(a)],1),mat,kleur,True,False,caps,hard=80,scale=stralen)
def ring(p,r,z,d,mat,col,n=40,at=(0,0),seg=8): a=np.linspace(0,2*PI,n+1)[:-1]; p.pipe(np.stack([at[0]+r*np.cos(a),at[1]+r*np.sin(a),0*a+z],1),d,mat,col,seg,True)
def plat(p,at,r,naar,mat,col,nu=18,nv=8):
    """A flat round spot that lies against a skin: a blush, a freckle."""
    q=Part(); q.ball((0,0,0),1.,mat,col,nu,nv); r=np.broadcast_to(np.asarray(r,float),(3,)); p.put(q,[at],scale=np.array([r]),R=along((0,0,0),unit(np.asarray(naar,float))))
REGEN=["#ff4a5a","#ff9a2e","#ffe23a","#5ad05a","#3aa8ff","#5a6af0","#b05ae8"]

# ---------------------------------------------------------------- the giant
def reuskop(P): return samen(.5,bol(P,(0,0,2.25),(2.35,2.55,2.35)),bol(P,(.35,0,1.35),(2.15,2.15,1.35)),bol(P,(1.45,.95,1.55),(.95,.85,.75)),bol(P,(1.45,-.95,1.55),(.95,.85,.75)))
@deel
def Reus():
    """The head of a giant on his pillow, his face to +x; the tip of his nose at x 3.5, z 2.0."""
    p=Part(); V="#ffc49a"; huid(p,reuskop,(.1,0,2.),6.,104,72,"mat",V)
    huid(p,lambda P: samen(.25,bol(P,(2.75,0,2.05),(.80,.62,.58)),staaf(P,(2.1,0,3.0),(2.6,0,2.3),.26,.40),bol(P,(2.45,.45,1.92),(.42,.34,.32)),bol(P,(2.45,-.45,1.92),(.42,.34,.32))),(2.5,0,2.1),2.,44,30,"mat","#ffae88")
    for s in (1,-1):
        plat(p,(2.98,.24*s,1.62),(.13,.10,.05),(.35,0,-1),"mat","#b8604a"); oog(p,(2.10,.86*s,2.92),.52,(1,.36*s,.10),"#4a8a3a",.5); plat(p,(2.18,1.42*s,1.95),(.50,.42,.10),(1,.75*s,.0),"mat","#ff9a8a",24,10)
        boog(p,[(2.42-.10*k*k,(.86+.34*k)*s,3.62-.10*k*k+.03*k) for k in np.linspace(-1.2,1.3,9)],.17,"mat","#a8602a",10); boog(p,[(2.38-.10*k*k,(.86+.34*k)*s,3.76-.10*k*k) for k in np.linspace(-1.,1.1,7)],.12,"mat","#bc7434",10)
        # Ears, and a moustache like two bushes.
        huid(p,lambda P,s=s: samen(.12,bol(P,(.1,2.62*s,2.15),(.42,.26,.62)),bol(P,(.1,2.72*s,1.72),(.26,.22,.24))),(.1,2.62*s,2.05),1.4,26,20,"mat",V); plat(p,(.34,2.72*s,2.15),(.34,.22,.10),(1,.55*s,0),"mat","#f79a7c")
        huid(p,lambda P,s=s: samen(.2,bol(P,(2.62,.55*s,1.34),(.45,.62,.30)),staaf(P,(2.5,.95*s,1.32),(2.05,1.78*s,1.62),.26,.03))+.03*np.sin(P[...,1]*13+P[...,2]*6),(2.5,.75*s,1.36),1.8,44,22,"mat","#a8602a")
    boog(p,[(2.62-.35*abs(t)**2,.72*t,.86-.16*C(t*1.5)) for t in np.linspace(-1,1,13)],.055,"glans","#8a3a30"); huid(p,lambda P: bol(P,(1.95,0,.45),(.70,.85,.42)),(1.95,0,.45),1.4,30,18,"mat","#ffb890")
    # A striped nightcap that falls over, with a tassel as large as a football; daisies grow in his hair.
    t=np.linspace(0,1,22); mid=np.stack([-.55-1.0*t**1.4,.2+2.55*t**1.7,3.15+1.95*np.sin(t*2.35)-1.05*t**3],1); rr=2.02*(1-t)**.8+.20; a=np.arange(44)/44*2*PI
    d=np.gradient(mid,axis=0); d/=np.linalg.norm(d,axis=1)[:,None]; u=np.cross(d,[0,1.,0]); u/=np.linalg.norm(u,axis=1)[:,None]; w=np.cross(d,u); P=mid[:,None]+rr[:,None,None]*(np.cos(a)[None,:,None]*u[:,None]+np.sin(a)[None,:,None]*w[:,None])
    col=np.stack([np.broadcast_to(rgb(["#3f7fe0","#fbfaf5"][(i//2)%2]),(44,4)) for i in range(21)],0).astype(F); p.sheet(P,"mat",col,None,True,False,True,two=True); p.pipe(P[1][::2],.24,"mat","#fbfaf5",10,True); p.ball(mid[-1]+np.array([-.05,.25,-.15]),.46,"mat","#ffd84a",24,14)
    r=np.random.default_rng(5)
    for s in (1,-1):
        for k in range(9): y=(2.15+.25*r.random())*s; x=-.9+.24*k; z=3.0-.16*k+.25*r.random(); boog(p,[(x,y*.92,z+.3),(x+.1,y*1.06,z),(x+.22,y*1.08,z-.42)],.13,"mat",["#a8602a","#bc7434"][k%2],8)
        for k in range(3): bloempje(p,(.35+.45*k,2.28*s,2.85-.35*k),.09,[WIT,ROZE,WIT][k])
    # The pillow he brought: leaves and moss.
    huid(p,lambda P: bol(P,(-.4,0,.28),(3.1,3.35,.55))+ruw(3,6,.10)(P),(-.4,0,.28),5.,64,20,"mat",lambda P: np.where((ruw(9,6,1.)(P*2.)>.05)[...,None],rgb("#6fae46"),rgb("#5a9a3a")))
    for k in range(34): b=k*2.4; q=2.7+.5*r.random(); p.pipe([(-.4+q*C(b),q*1.05*S(b),.2),(-.4+(q+.08)*C(b),(q+.08)*1.05*S(b),.62),(-.4+(q+.25)*C(b+.05),(q+.25)*1.05*S(b+.05),.85)],.03,"mat",["#5cae46","#7cc65a"][k%2],5)
    for k in range(9): b=k*2.4+.4; bloempje(p,(-.4+2.95*C(b),3.15*S(b),.62),.10,[WIT,ROZE,"#ffd84a",PAARS][k%4])
    return p
@deel
def Reuzenoog():
    """His eyelids when they are shut: laid over the eyes of Reus."""
    p=Part()
    for s in (1,-1):
        R=along((0,0,0),unit(np.array([1,.36*s,.10]))); q=Part(); q.ball((0,0,0),1.,"mat","#ffb488",32,18); p.put(q,[(2.12,.87*s,2.92)],scale=np.array([[.575,.575,.33]]),R=R)
        n=R[:,2]; rt=np.cross(n,[0,0,1.]); rt/=np.linalg.norm(rt); up=np.cross(rt,n); m=np.array([2.12,.87*s,2.92]); L=[m+rt*(.50*t)+up*(-.10-.16*C(t*1.4))+n*(.33*math.sqrt(max(.0,1-(t*.86)**2-.1))) for t in np.linspace(-1,1,13)]; boog(p,L,.032,"glans","#7a4028",8)
        for t in np.linspace(-.8,.8,6): i=int(round((t+1)*6)); e=np.array(L[i]); p.pipe([e,e+n*.10-up*.10+rt*.05*t,e+n*.20-up*.12+rt*.12*t],.022,"glans","#7a4028",6)
    return p
@deel
def Reuzendeken():
    """His blanket of patchwork meadows; his toes stick out at -x."""
    p=Part(); K=["#6cc05a","#ffd45a","#ff8a7a","#7ab8f0","#c89af0","#f7f0dc","#58b0a0"]
    huid(p,lambda P: samen(.6,bol(P,(.4,0,.55),(2.9,2.75,1.55)),bol(P,(-1.6,.0,.45),(1.6,2.35,1.15))),(0,0,.5),6.,92,44,"mat",lambda P: np.stack([rgb(c) for c in K])[((np.floor(P[...,0]*1.05+20).astype(int)*3+np.floor(P[...,1]*1.05+20).astype(int)*5)%7)])
    for s in (1,-1):
        huid(p,lambda P,s=s: samen(.2,bol(P,(-3.35,.95*s,.75),(.55,.62,.85)),bol(P,(-3.55,.95*s,.25),(.5,.5,.4))),(-3.35,.95*s,.6),2.,30,24,"mat","#ffc49a"); plat(p,(-3.86,.95*s,.72),(.40,.34,.08),(-1,0,0),"mat","#ffa888")
        for k in range(5): p.ball((-3.72,(.95+.62-.27*k)*s if s>0 else (.95+.62-.27*k)*s,1.42+(.10 if k==4 else .0)-.04*abs(k-2)),(.15,.17,.17,.18,.24)[k],"mat","#ffb890",16,10)
    # The hem, turned back, with big stitches.
    a=np.linspace(-1.5,1.5,19); H=np.stack([.55+2.62*np.cos(a)*.98,2.68*np.sin(a),.75+.9*np.cos(a)*.0+.5*np.cos(a*1.02)],1); p.pipe(H,.30,"mat","#f7f0dc",12); [p.ball(H[k]+np.array([.18,0,.22]),.07,"mat","#ff8a7a",8,6) for k in range(1,18,2)]
    r=np.random.default_rng(2)
    for k in range(12): b=k*2.4; q=1.6*math.sqrt((k+.5)/12); x,y=.3+q*C(b),q*S(b); z=.55+1.55*math.sqrt(max(0,1-((x-.4)/2.9)**2-(y/2.75)**2)); bloempje(p,(x,y,z+.05),.10,[WIT,ROZE,"#ffd84a",PAARS][k%4])
    return p
@deel
def Reuzenpalm():
    """An open hand to sit on: the palm at z .1, the fingers curl up at +x; a striped sleeve that goes on for twenty metres."""
    p=Part(); V="#ffc49a"; palm=lambda P: np.maximum(samen(.3,bol(P,(-.15,0,-.45),(1.55,1.45,.72)),bol(P,(-.9,0,-.7),(.95,1.0,.8))),-(np.hypot(P[...,0]-.1,P[...,1])*0+ (P[...,2]*-1)+(-.10-.35*np.clip(np.hypot(P[...,0]-.05,P[...,1])/1.4,0,1)**2)*-1)*0-9.)
    huid(p,palm,(-.2,0,-.5),4.,60,34,"mat",V); plat(p,(.0,0,.20),(1.0,.95,.06),(0,0,1),"mat","#ffb08e",30,8)
    for k in range(4):
        y=1.08-.72*k; L=(1.0,1.18,1.12,.92)[k]; boog(p,[(.95,y*.92,-.35),(1.45,y,-.12),(1.45+.42*L,y*1.03,.30),(1.40+.50*L,y*1.03,.62+.32*L)],.33,"mat",V,14); plat(p,(1.70+.50*L-.02,y*1.03,.72+.30*L),(.21,.18,.05),(1,0,.35),"glans","#ffe0cc")
    boog(p,[(-.7,1.25,-.45),(-.25,1.70,-.15),(.25,1.88,.30),(.42,1.86,.62)],.36,"mat",V,14)
    z=np.array([-.55,-1.0,-1.3,-2.2,-20.]); 
    for k in range(20): p.lathe([(1.02,-1.15-k),(1.05,-1.15-k-1.0)],"mat",["#3f7fe0","#fbfaf5"][k%2],28,(-.85,0,0))
    ring(p,1.10,-1.12,.20,"mat","#fbfaf5",36,(-.85,0),10); p.ball((.24,0,-1.35),.16,"glans",GOUD,16,10); return p
@deel
def Zet():
    p=Part(); v=[(-.36,.42),(.36,.42),(.36,.24),(-.06,-.24),(.36,-.24),(.36,-.42),(-.36,-.42),(-.36,-.24),(.06,.24),(-.36,.24)]
    q=Part(); q.plate(np.array([(-x,y) for x,y in v][::-1]),(),-.07,.14,"licht",TINT()); p.put(q,[(0,0,0)],R=NAARX)         # to be read from where it looks
    return p

# ---------------------------------------------------------------- the egg and who comes out of it
def eihuid(p,onder):
    n=60; a=np.arange(n+1)/n*2*PI; tand=.80+.085*np.where(np.arange(n+1)%6<3,(np.arange(n+1)%6)/3.,2-(np.arange(n+1)%6)/3.)*2-.085; R=lambda z: .52*np.sqrt(np.clip(1-((z-.56)/np.where(z<.56,.56,.80))**2,0,1))
    t=np.linspace(0,1,15)[:,None]; z=(t*tand[None]) if onder else (tand[None]+(1.36-tand[None])*np.sin(t*PI/2)); z=np.clip(z,.004,1.3595); r=R(z); P=np.stack([r*np.cos(a),r*np.sin(a),z],-1); p.sheet(P,"glans","#fff2d0",None,True,flip=True,two=False)
    k=.93; Q=P*np.array([k,k,1]); p.sheet(Q,"mat","#ffd9a0",None,True,flip=False)
    g=np.random.default_rng(7)
    for i in range(22):
        z1=1.30*(i+.5)/22; b=i*2.4; 
        if (z1<.70)!=onder or .68<z1<.93: continue
        rr=float(R(np.array(z1))); m=np.array([rr*C(b),rr*S(b),z1]); nn=unit(np.array([C(b),S(b),(z1-.56)/(.31 if z1<.56 else .64)*.52*.9])); plat(p,m,(.085+.03*g.random(),.075+.03*g.random(),.012),nn,"licht",["#3ec6c0","#ff8ab0","#8a7af0"][i%3],14,6)
@deel
def Ei():
    p=Part(); eihuid(p,True); r=np.random.default_rng(3)
    for k in range(46): b=k*2.4; q=.55+.28*r.random(); z=.03+.13*r.random(); d=.35; p.pipe([(q*C(b-d),q*S(b-d),z),((q+.06)*C(b),(q+.06)*S(b),z+.05),(q*C(b+d),q*S(b+d),z)],.018,"mat",["#d8a85a","#c08a40","#e8c27a"][k%3],5)
    return p
@deel
def EiDop():
    p=Part(); eihuid(p,False); return p
@deel
def Draakje():
    """0.95 high, on two feet; the wings (Vleugel) belong at x -.06, y .13, z .50."""
    p=Part(); G,B="#46c7a8","#ffe59a"; f=lambda P: samen(.10,bol(P,(0,0,.30),(.21,.22,.25)),bol(P,(.03,0,.50),(.13,.14,.14)),staaf(P,(-.10,0,.17),(-.42,0,.09),.12,.055),staaf(P,(-.42,0,.09),(-.60,.06,.20),.055,.02)); huid(p,f,(0,0,.33),1.,54,36,"glans",meng([(None,G),(lambda P:(P[...,0]>.07)&(np.abs(P[...,1])<.13)&(P[...,2]<.50),B)]))
    for k in range(4): z=.17+.085*k; boog(p,[(.205-.02*abs(k-1.2)-.05*S(abs(t))**2*2,.115*t,z) for t in np.linspace(-1,1,7)],.007,"glans","#e8b85a",5)
    f=lambda P: samen(.09,bol(P,(.05,0,.76),(.215,.225,.195)),bol(P,(.22,0,.70),(.13,.145,.10))); huid(p,f,(.08,0,.74),.7,50,34,"glans",G)
    for s in (1,-1):
        oog(p,(.175,.125*s,.84),.078,(1,.62*s,.12),"#c8482a",.55); p.ball((.345,.045*s,.745),.017,"glans","#1f7a66",8,6); plat(p,(.225,.175*s,.715),(.045,.036,.010),(1,1.2*s,.0),"mat","#ff9f9a"); boog(p,[(-.02,.12*s,.92),(-.05,.15*s,1.01),(-.02,.165*s,1.07)],.026,"glans","#ffd88a",8)
        huid(p,lambda P,s=s: samen(.04,bol(P,(.02,.17*s,.12),(.13,.085,.12)),bol(P,(.10,.18*s,.03),(.12,.075,.035))),(.03,.17*s,.10),.5,24,16,"glans",G); [p.ball((.215,(.18+.045*k)*s,.025),.022,"glans","#ffe59a",8,5) for k in (-1,0,1)]
        boog(p,[(.06,.15*s,.47),(.16,.22*s,.40),(.22,.17*s,.40)],.034,"glans",G,9); p.ball((.23,.165*s,.40),.038,"glans","#5ad8b8",10,7)
        huid(p,lambda P,s=s: samen(.03,bol(P,(-.05,.24*s,.80),(.05,.075,.045)),staaf(P,(-.05,.26*s,.80),(-.12,.36*s,.86),.035,.006)),(-.05,.24*s,.80),.4,18,12,"glans","#ff9a4a")
    boog(p,[(.338-.05*abs(t)**2,.115*t,.665-.018*C(t*1.4)) for t in np.linspace(-1,1,11)],.009,"glans","#1a5a4c",6); q=Part(); q.lathe([(.014,0),(.012,-.025),(.001,-.04)],"glans",WIT,8); p.put(q,[(.318,.06,.655),(.318,-.06,.655)])
    for k,(x,z,h) in enumerate(((-.10,.95,.07),(-.17,.84,.07),(-.15,.58,.08),(-.20,.42,.08),(-.26,.26,.07),(-.38,.17,.055))): q=Part(); q.lathe([(h*.5,-.02),(h*.36,h*.45),(.002,h)],"glans","#ff9a4a",12); p.put(q,[(x,0,z)],R=roty(-.7 if k<2 else -1.0),scale=np.array([[1,.45,1]]))
    q=Part(); q.ball((0,0,0),1.,"glans","#ff9a4a",12,8); p.put(q,[(-.63,.075,.235)],scale=np.array([[.06,.02,.05]])); return p
@deel
def Vleugel():
    """Hinge at the origin, 0.62 along +y; the same in front and behind."""
    p=Part(); n=16; t=np.linspace(0,1,n+1); up=.20*np.sin(PI*np.clip(t*.92+.06,0,1))**.7; P=[]
    for k in range(-6,7): u=k/6; edge=up*(1-.22*np.abs(np.sin(t*PI*3))*(abs(u)>.8)); P.append(np.stack([u*edge,.62*t,.05*np.sin(t*PI)*(1-u*u)],1))
    p.sheet(np.array(P),"glans","#ffb45a",None,True,two=True)
    for u in (-.86,-.3,.3,.86): boog(p,[(u*.20*math.sin(PI*min(1,q*.92+.06))**.7,.62*q,.05*S(q*PI)*(1-u*u)+.008) for q in np.linspace(0,.96,9)],.012,"glans","#46c7a8",6)
    return p

# ---------------------------------------------------------------- the little train
def wiel(p,x,y,r,col=ROOD):
    q=Part(); q.lathe([(.02,-.04),(r*.92,-.04),(r,-.03),(r,.03),(r*.92,.04),(.02,.04)],"glans","#3a3f4c",24); q.lathe([(.02,.045),(r*.70,.045),(r*.76,.03)],"glans",col,20); q.ball((0,0,.05),r*.22,"glans",GOUD,10,6); p.put(q,[(x,y,r)],R=rotx(-PI/2 if y>0 else PI/2))
@deel
def Locje():
    p=Part(); D="#3a3f4c"; p.box(-.92,.86,-.40,.40,.24,.38,"verf",D,.03); 
    q=Part(); q.lathe([(.01,0),(.27,0),(.30,.03),(.30,.86),(.27,.90),(.01,.92)],"glans",TINT(),30); p.put(q,[(-.08,0,.68)],R=roty(PI/2)); [p.put((lambda z: (lambda q:(q.lathe([(.303,-.025),(.312,0),(.303,.025)],"glans",GOUD,30),q)[1])(Part()))(0),[(x,0,.68)],R=roty(PI/2)) for x in (.10,.42,.74)]
    # The cabin, with a red roof; the funnel; a face at the front with a lamp for a nose.
    p.box(-.86,-.12,-.40,.40,.38,.62,"glans",TINT(),.03); [p.box(x0,x1,y0,y1,.62,1.16,"verf","#fff4dc",.015) for x0,x1,y0,y1 in ((-.86,-.80,-.40,-.34),(-.86,-.80,.34,.40),(-.18,-.12,-.40,-.34),(-.18,-.12,.34,.40))]; huid(p,lambda P: np.maximum(bol(P,(-.49,0,1.12),(.52,.56,.22)),1.12-P[...,2]),(-.49,0,1.18),1.,36,18,"glans",ROOD)
    p.lathe([(.085,0),(.085,.24),(.15,.36),(.16,.38),(.12,.38),(.07,.28),(.01,.27)],"glans",D,22,(.55,0,.94)); ring(p,.155,1.32,.022,"glans",GOUD,24,(.55,0)); p.lathe([(.10,0),(.10,.05),(.07,.12),(.01,.14)],"glans",GOUD,18,(.20,0,.96))
    for s in (1,-1): oog(p,(.835,.12*s,.78),.075,(1,.15*s,.05),"#3a6ad8",.5); p.cyl((.86,.24*s,.31),(.96,.24*s,.31),.05,"glans",D,12); p.ball((.98,.24*s,.31),.07,"glans",D,14,8); plat(p,(.835,.20*s,.62),(.05,.045,.012),(1,.3*s,0),"mat","#ff9f9a")
    p.ball((.87,0,.68),.06,"licht","#fff0b0",16,10); boog(p,[(.86-.03*abs(t),.13*t,.56-.045*C(t*1.4)) for t in np.linspace(-1,1,9)],.014,"glans",ZWART,6); vlak(p,[(-.36,0),(.36,0),(.30,.18),(-.30,.18)],0,.05,"glans",ROOD,NAARX,(.86,0,.10))
    for x,r in ((.55,.17),(.12,.17),(-.52,.24)): [wiel(p,x,.36*s,r) for s in (1,-1)]
    for s in (1,-1): p.box(-.50,.58,.425*s-.012,.425*s+.012,.155,.195,"glans","#c9ced8",.005)
    p.cyl((-.92,0,.30),(-1.05,0,.30),.03,"glans",D,8); return p
@deel
def Wagonnetje():
    p=Part(); D="#3a3f4c"; p.box(-.76,.76,-.46,.46,.22,.32,"verf",D,.03); p.box(-.74,.74,-.46,-.40,.32,.66,"glans",TINT(),.025); p.box(-.74,.74,.40,.46,.32,.66,"glans",TINT(),.025); p.box(-.76,-.70,-.46,.46,.32,.80,"glans",TINT(),.025); p.box(.70,.76,-.46,.46,.32,.70,"glans",TINT(),.025); p.box(-.70,.70,-.40,.40,.32,.36,"verf",HOUTL,.01)
    for x in (.12,-.56): p.box(x-.14,x+.20,-.39,.39,.36,.50,"mat",ROOD,.05); p.box(x-.20,x-.10,-.39,.39,.36,.82,"mat",ROOD,.05)
    for s in (1,-1): boog(p,[(-.73,.43*s,.68),(0,.43*s,.68),(.73,.43*s,.68)],.026,"glans",GOUD,8); [p.ball((x,.465*s,.49),.055,"licht",["#ffe27a","#ff8ab0","#7ad8ff"][k],12,7) for k,x in enumerate((-.45,0,.45))]
    for x in (.45,-.45): [wiel(p,x,.36*s,.16,GEEL) for s in (1,-1)]
    p.cyl((.76,0,.28),(.86,0,.28),.03,"glans",D,8); return p
@deel
def Rails():
    p=Part(); [p.box(x-.09,x+.09,-.56,.56,-.05,.025,"mat",[HOUT,HOUTD][k],.015) for k,x in enumerate((-.25,.25))]
    for s in (1,-1): p.box(-.50,.50,.36*s-.03,.36*s+.03,.02,.06,"glans","#aeb6c4",.008); p.box(-.50,.50,.36*s-.05,.36*s+.05,.01,.03,"glans","#8a93a4",.004)
    return p

# ---------------------------------------------------------------- the cannon
@deel
def Kanon():
    """The barrel, round its hinge: the mouth at x 2.2, wide enough for two."""
    p=Part(); q=Part(); prof=[(.01,-1.02),(.34,-.98),(.62,-.78),(.72,-.45),(.72,.0),(.68,.7),(.66,1.4),(.68,1.9),(.80,2.0),(.86,2.10),(.80,2.22),(.66,2.22),(.60,2.0),(.58,.4),(.01,.3)]
    z=[a[1] for a in prof]
    for k in range(8): z0,z1=-.45+k*.31,-.45+(k+1)*.31; rr=lambda h: np.interp(h,[-.45,0,.7,1.4,1.9,2.03],[.72,.72,.68,.66,.68,.80]); q.lathe([(rr(z0),z0),(rr((z0+z1)/2),(z0+z1)/2),(rr(z1),z1)],"glans",[ROOD,WIT][k%2],40)
    q.lathe(prof[:4],"glans","#3f7fe0",40); q.lathe([(.80,2.03),(.86,2.12),(.80,2.24),(.66,2.24),(.60,2.0),(.58,.4),(.01,.3)],"glans",GOUD,40); q.lathe([(.73,-.50),(.77,-.45),(.73,-.40)],"glans",GOUD,40); q.lathe([(.565,.45),(.57,2.0)],"mat","#5a2a3a",40); q.ball((0,0,-1.04),.14,"glans",GOUD,16,10); p.put(q,[(0,0,0)],R=roty(PI/2))
    for k in range(5): a=PI/2+.0+k*2*PI/5; vlak(p,sterrand(.16),0,.03,"licht","#ffe27a",NAARX@np.eye(3),(0,0,0)) if False else None
    for s in (1,-1): q=Part(); q.plate(sterrand(.26,.5),(),0,.04,"licht","#ffe27a"); p.put(q,[(-.05,.70*s,.0)],R=rotx(-PI/2*s)@rotz(PI if s>0 else 0)); q=Part(); q.lathe([(.12,0),(.12,.12),(.08,.14)],"glans",GOUD,18); p.put(q,[(0,.74*s if False else .72*s,-.32)],R=rotx(-PI/2*s))
    boog(p,[(-.78,0,.56),(-.88,0,.74),(-.98,.04,.86)],.028,"mat","#e8d8b8",7); return p
@deel
def KanonKar():
    """The hinge of the barrel at z 1.02."""
    p=Part()
    for s in (1,-1):
        q=Part(); q.lathe([(.60,-.05),(.70,-.06),(.74,-.03),(.74,.03),(.70,.06),(.60,.05),(.60,-.05)],"glans",GEEL,40); q.lathe([(.01,-.07),(.15,-.07),(.17,0),(.15,.08),(.01,.10)],"glans",ROOD,20); [q.cyl((.12*C(a),.12*S(a),0),(.64*C(a),.64*S(a),0),.045,"verf",[ROOD,WIT][k%2],8) for k,a in enumerate(np.arange(8)*PI/4)]; p.put(q,[(0,1.02*s,.74)],R=rotx(-PI/2*s))
        vlak(p,[(.42,.55),(.20,1.16),(-.20,1.16),(-1.5,.22),(-1.5,.06),(-.4,.48)][::-1],-.06,.06,"verf","#3f7fe0",np.array([[1.,0,0],[0,0,-1.],[0,1.,0]]),(0,.82*s,0)); p.cyl((0,.80*s,1.02),(0,.93*s,1.02),.13,"glans",GOUD,18)
    p.cyl((0,-1.0,.74),(0,1.0,.74),.07,"glans","#4a5160",12); p.box(-1.52,-1.30,-.90,.90,.04,.24,"verf","#3f7fe0",.03); p.box(-.75,-.60,-.80,.80,.42,.56,"verf","#3f7fe0",.02); return p
@deel
def Kussens():
    """A heap of cushions to fall into: 5 m wide, the top at 1.05."""
    p=Part(); r=np.random.default_rng(9); K=["#ff6a7a","#ffc93c","#6ac8f0","#8ad86a","#b48af0","#ff9ad0","#fff2dc"]
    def kus(x,y,z,yaw,kant,col,w=1.05,h=.24):
        n=22; u=np.linspace(-1,1,n); U,W=np.meshgrid(u,u,indexing="ij"); e=np.clip((1-np.abs(U)**3.2)*(1-np.abs(W)**3.2),0,1)**.55; ed=1-.07*(1-np.abs(U)**2)*0-.10*(np.abs(U)*np.abs(W))*0; bx,by=U*(1-.13*(1-W**2)*np.abs(U)),W*(1-.13*(1-U**2)*np.abs(W)); q=Part()
        for s in (1,-1): q.sheet(np.stack([bx*w/2*1.1,by*w/2*1.1,s*e*h],-1),"mat",col,None,True,flip=s<0)
        [q.ball((a*w*.53,b*w*.53,0),.045,"mat",GOUD,8,6) for a in (1,-1) for b in (1,-1)]; p.put(q,[(x,y,z)],R=rotz(yaw)@rotx(kant[0])@roty(kant[1]))
    k=0
    for ringen,(rad,z,n) in enumerate(((2.05,.24,10),(1.25,.36,7),(1.55,.62,7),(.55,.62,3),(.75,.90,5),(0,.98,1))):
        for i in range(n): a=i*2*PI/n+ringen*.4; kus(rad*C(a),rad*S(a),z,a+r.normal()*.3,(r.normal()*.10,(-.18 if rad>1 else 0)+r.normal()*.08),K[k%7],1.35,.25); k+=1
    return p

# ---------------------------------------------------------------- the little cloud
def wolk(blij):
    """1.7 by 2.4 by 1.3 metres round the origin, its face to +x: two can sit on it."""
    p=Part(); B=[((0,0,0),(.95,1.15,.62)),((.05,.95,-.12),(.62,.62,.46)),((.05,-.95,-.12),(.62,.62,.46)),((-.45,.45,.12),(.58,.62,.52)),((-.45,-.45,.12),(.58,.62,.52)),((.30,.42,.22),(.55,.55,.44)),((.30,-.42,.22),(.55,.55,.44))]; huid(p,lambda P: samen(.16,*[bol(P,c,r) for c,r in B]),(0,0,0),2.4,88,54,"mat",TINT())
    for s in (1,-1):
        oog(p,(.885,.30*s,.08 if blij else .06),.125,(1,.18*s,.06 if blij else -.10),"#3a5ab8",.45,(0,0) if blij else (.10,0)); plat(p,(.86,.60*s,-.10),(.13,.10,.03),(1,.42*s,-.05),"mat","#ff9fb8" if blij else "#8fa0c0")
        boog(p,[(.93,(.18+.20*t)*s,.27+(.06*S(t*PI) if blij else .07-.12*t)) for t in np.linspace(0,1,6)],.022,"glans","#5a6a90",6)
    if blij: boog(p,[(.985-.05*t*t,.20*t,-.10-.10*C(t*1.35)) for t in np.linspace(-1,1,13)],.022,"glans","#5a4a70"); huid(p,lambda P: bol(P,(.955,0,-.155),(.03,.10,.045)),(.955,0,-.155),.3,14,8,"glans","#ff7a90")
    else: boog(p,[(.975-.04*t*t,.13*t,-.20+.07*C(t*1.35)) for t in np.linspace(-1,1,11)],.022,"glans","#5a4a70")
    return p
@deel
def WolkSip(): return wolk(False)
@deel
def WolkBlij(): return wolk(True)
@deel
def Regenboog():
    """One metre of rainbow along x, 2.6 wide, its middle at the origin; it is drawn as long as is needed."""
    p=Part(); w=2.6/7
    for k,c in enumerate(REGEN): y=-1.3+w*k; p.box(-.5,.5,y,y+w,-.05,.05,"licht",c,0.)
    for s in (1,-1): p.box(-.5,.5,1.3*s-.05,1.3*s+.05,-.07,.16,"glans","#fffaf0",.0)
    return p
@deel
def Blaadje():
    p=Part(); n=9; u=np.linspace(-1,1,n); P=[]
    for v in np.linspace(-1,1,5): P.append(np.stack([.17*u,.085*v*np.sqrt(np.clip(1-u*u,0,1)),.03*np.abs(v)+.03*u*u],1))
    p.sheet(np.array(P),"mat",TINT(),None,True,two=True); p.pipe([(-.24,0,.03),(-.15,0,.02),(.14,0,.022)],.006,"mat",TINT(.8),5); return p
@deel
def Bloempjes():
    p=Part()
    for k,(x,y,h) in enumerate(((0,0,.42),(.13,.08,.30),(-.09,.12,.34),(.02,-.14,.27),(-.13,-.07,.24))):
        p.pipe([(x*.6,y*.6,-.05),(x*.8,y*.8,h*.5),(x,y,h)],.011,"mat",GROEN,6); [p.ball((x+.055*C(a),y+.055*S(a),h),.036,"mat",TINT(),10,6) for a in np.arange(6)*PI/3]; p.ball((x,y,h+.018),.032,"mat",GEEL if k%2 else WIT,10,6)
        q=Part(); q.ball((0,0,0),1.,"mat",GROEN,10,6); p.put(q,[(x*.7+.05,y*.7,h*.35)],scale=np.array([[.07,.028,.014]]),R=roty(-.6)@rotz(k*1.3))
    return p
@deel
def Veer():
    p=Part(); t=np.linspace(0,1,13); P=[]
    for v in (-1,-.5,0,.5,1): P.append(np.stack([.32*t-.16,.05*v*np.sin(PI*np.clip(t*.92+.05,0,1))**.6,.035*np.sin(t*PI)+.012*abs(v)],1))
    p.sheet(np.array(P),"mat",WIT,None,True,two=True); p.pipe(np.stack([.36*t-.2,0*t,.035*np.sin(t*PI)+.004],1),.004,"mat","#e8dcc0",5); return p

# ---------------------------------------------------------------- the penguins
@deel
def Pinguin():
    """0.78 high, in a scarf and with a small hat of wool."""
    p=Part(); Z,W="#2a3048","#fdfaf2"; f=lambda P: samen(.07,bol(P,(0,0,.25),(.185,.195,.245)),bol(P,(.02,0,.555),(.15,.155,.145))); huid(p,f,(0,0,.35),.7,48,38,"glans",meng([(None,Z),(lambda P:(P[...,0]>.055)&(np.abs(P[...,1])<.135-.05*np.clip((P[...,2]-.25)/.3,-1,1)**2)&(P[...,2]<.44)&(P[...,2]>.03),W),(lambda P:(P[...,0]>.075)&(np.hypot(np.abs(P[...,1])-.055,P[...,2]-.555)<.072),W)]))
    for s in (1,-1):
        oog(p,(.140,.062*s,.585),.034,(1,.42*s,.06),"#2a1a10",.5); plat(p,(.128,.105*s,.525),(.026,.022,.007),(1,.8*s,-.1),"mat","#ffb0a8"); huid(p,lambda P,s=s: samen(.03,bol(P,(0,.205*s,.27),(.06,.028,.13)),staaf(P,(0,.21*s,.34),(-.01,.27*s,.13),.032,.014)),(0,.205*s,.26),.4,20,14,"glans",Z); huid(p,lambda P,s=s: bol(P,(.07,.085*s,.022),(.115,.07,.026)),(.07,.085*s,.022),.3,18,8,"glans","#ff9a2e")
    q=Part(); q.lathe([(.042,0),(.034,.03),(.012,.075),(.001,.085)],"glans","#ff9a2e",14); p.put(q,[(.158,0,.545)],R=roty(PI/2+.12))
    ring(p,.150,.435,.036,"mat",TINT(),30,(.008,0),10); boog(p,[(.14,.07,.425),(.185,.095,.36),(.188,.10,.27)],.034,"mat",TINT(),9); [p.pipe([(.188,.10+.018*k,.25),(.192,.10+.022*k,.215)],.007,"mat",TINT(.85),5) for k in (-1,0,1)]
    p.lathe([(.142,.635),(.150,.655),(.140,.69),(.10,.735),(.05,.758),(.01,.762)],"mat",TINT(),26,(.012,0,0)); ring(p,.146,.645,.024,"mat",WIT,28,(.012,0),8); p.ball((.012,0,.785),.036,"mat",WIT,14,9); return p
@deel
def Koffer():
    p=Part(); p.box(-.17,.17,-.065,.065,.02,.25,"verf",TINT(),.02); [p.box(x-.018,x+.018,-.069,.069,.016,.254,"mat","#7a4a24",.004) for x in (-.09,.09)]; boog(p,[(-.05,0,.25),(-.045,0,.295),(.045,0,.295),(.05,0,.25)],.012,"mat","#7a4a24",7); [p.box(x-.02,x+.02,.066,.075,.17,.205,"glans",GOUD,.003) for x in (-.09,.09)]
    [p.ball((x,y,z),.024,"glans",GOUD,8,6) for x in (-.165,.165) for y in (-.06,.06) for z in (.03,.24)]; plat(p,(0,.066,.10),(.045,.045,.004),(0,1,0),"licht","#ffe27a"); plat(p,(0,-.066,.11),(.05,.035,.004),(0,-1,0),"mat",WIT); return p
@deel
def Bushalte():
    """2.5 high; a round sign with a bus on it, and a clock that has stood still for years."""
    p=Part(); p.lathe([(.30,-.02),(.31,.05),(.24,.09),(.06,.11)],"mat",STEEN,24); p.cyl((0,0,.08),(0,0,2.45),.04,"verf","#f2f4f8",14); [p.cyl((0,0,z),(0,0,z+.18),.043,"verf",BLAUW,14) for z in (.5,.95,1.4)]; q=Part(); q.lathe([(.01,-.035),(.40,-.035),(.42,0),(.40,.035),(.01,.035)],"verf",GEEL,40); q.lathe([(.36,.036),(.40,.045),(.40,.036)],"verf",ZWART,40); q.lathe([(.36,-.036),(.40,-.045),(.40,-.036)],"verf",ZWART,40); p.put(q,[(0,0,2.45)],R=roty(PI/2))
    for s in (1,-1):
        R=NAARX if s>0 else rotz(PI)@NAARX; vlak(p,[(-.25,-.12),(.25,-.12),(.25,.10),(.21,.15),(-.21,.15),(-.25,.10)],0,.02,"verf",ROOD,R,(.038*s,0,2.46)); [vlak(p,[(y-.045,.0),(y+.045,.0),(y+.045,.10),(y-.045,.10)],0,.026,"verf","#d8f0ff",R,(.038*s,0,2.46)) for y in (-.17,-.055,.06,.175)]; [p.cyl((.045*s,y,2.33),(.066*s,y,2.33),.052,"glans",ZWART,16) for y in (-.14,.14)]
    p.box(-.03,.03,.05,.42,1.72,2.0,"verf","#f2f4f8",.02); q=Part(); q.lathe([(.01,0),(.11,0),(.12,.01)],"verf",WIT,24); p.put(q,[(.031,.235,1.86)],R=roty(PI/2)); p.cyl((.045,.235,1.86),(.045,.235,1.94),.007,"mat",ZWART,6); p.cyl((.045,.235,1.86),(.045,.285,1.83),.009,"mat",ZWART,6); return p
@deel
def IJsbaan():
    """A floe of ice in the grass, 7.2 m across, 0.12 thick."""
    p=Part(); n=72; a=np.arange(n)/n*2*PI; R=3.45*(1+.030*np.sin(a*5+1)+.022*np.sin(a*9)+.015*np.sin(a*14+2)); t=np.array([1.,.86,.62,.36,.12,.002]); P=np.stack([t[:,None]*R*np.cos(a),t[:,None]*R*np.sin(a),np.broadcast_to(np.array([.115,.12,.12,.12,.12,.12])[:,None],(6,n))],-1)
    U=np.arctan2(P[:-1,:,1],P[:-1,:,0]); col=np.where((np.sin(U*7+np.arange(5)[:,None]*2.)>.25)[...,None],rgb("#cdeeff"),rgb("#b4e2fb")).astype(F); p.sheet(P,"glans",col,None,True,False,True,flip=True); E=np.stack([np.stack([R*k*np.cos(a),R*k*np.sin(a),0*a+z],-1) for k,z in ((1.,.115),(1.02,.06),(.98,-.12))]); p.sheet(E,"glans","#8fd0f4",None,True,False,True,two=True)
    r=np.random.default_rng(4)
    for k in range(40): b=k*2*PI/40+.05*r.normal(); q=3.5+.10*r.normal(); s=.20+.12*r.random(); z=Part(); z.ball((0,0,0),1.,"mat","#fbfdff",12,8); p.put(z,[(q*C(b),q*S(b),.06)],scale=np.array([[s,s*1.2,s*.62]]))
    for k in range(7): b=k*1.9+.3; q=.5+.42*k; L=[(q*C(b)+.42*i*C(b+.8),q*S(b)+.42*i*S(b+.8),.124) for i in range(4)]; p.pipe(np.array(L)+r.normal(size=(4,3))*np.array([.05,.05,0]),.011,"mat","#f6fcff",5)
    return p
@deel
def Iglo():
    p=Part(); 
    for k in range(6):
        z0,z1=[1.28*S(q*PI/12) for q in (k,k+1)]; r0,r1=[1.28*C(q*PI/12) for q in (k,k+1)]; n=max(5,15-2*k)
        for i in range(n):
            a0,a1=(i+(.5 if k%2 else 0))*2*PI/n+.012,(i+1+(.5 if k%2 else 0))*2*PI/n-.012; am=math.remainder((a0+a1)/2,2*PI)
            if abs(am)<.45 and k<3: continue
            u=np.linspace(a0,a1,7); g=.012; P=np.stack([np.stack([(r0+(r1-r0)*t+b)*np.cos(u),(r0+(r1-r0)*t+b)*np.sin(u),0*u+z0+(z1-z0)*t],1) for t,b in ((g,-.05),(.08,.015),(.5,.035),(.92,.015),(1-g,-.05))]); p.sheet(P,"mat",["#ffffff","#eef6fc","#f6fafd"][(i+k)%3],None,True,flip=True,two=True)
    huid(p,lambda P: bol(P,(0,0,0),1.17),(0,0,.01),2.,40,24,"mat","#dcecf8"); p.ball((0,0,1.27),.17,"mat",WIT,16,8)
    a=np.linspace(-.02,PI+.02,13); 
    for k in range(3): x=1.02+.24*k; [boog(p,[(x,.50*C(a[i]),.50*S(a[i])+.05),(x,.50*C(a[i+1]),.50*S(a[i+1])+.05)],.135,"mat",["#ffffff","#eef6fc"][(i+k)%2],10) for i in range(12)]
    vlak(p,[(.40*C(t),.40*S(t)+.05) for t in np.linspace(0,PI,13)],0,.02,"licht","#ffcf80",NAARX,(1.18,0,0)); q=Part(); q.plate(np.array([(0,0),(.42,.10),(0,.24)]),(),-.01,.02,"mat",ROOD); p.cyl((0,0,1.35),(0,0,2.0),.018,"verf",HOUTL,8); p.put(q,[(0,0,1.74)],R=np.array([[1.,0,0],[0,0,-1.],[0,1.,0]])); return p

# ---------------------------------------------------------------- the snails, the soap, the post
@deel
def Slak():
    """1.3 long, the top of the house at z .78."""
    p=Part(); V="#f5c79a"; f=lambda P: samen(.08,staaf(P,(-.62,0,.03),(.30,0,.07),.05,.13),staaf(P,(.30,0,.08),(.50,0,.36),.13,.115),bol(P,(.54,0,.40),(.14,.13,.12))); huid(p,f,(.2,0,.09),1.3,60,30,"glans",meng([(None,V),(lambda P:P[...,2]<.035,"#e8a878")]))
    # The house: a pipe that winds up on itself, and comes out a little on one side.
    t=np.linspace(0,1,64); w=t*2*PI*2.35; R=.335*(1-t)**.8+.0; mid=np.stack([-.10+R*np.cos(w-.9)*1.,.02+.14*t,.43+R*np.sin(w-.9)],1); rr=.175*(1-t)**.65+.028
    for s in (1,-1): q=Part(); buis(q,mid*np.array([1,s,1]),rr,"glans",TINT(),14); p.merge(q)
    huid(p,lambda P: bol(P,(-.10,0,.42),(.345,.20,.345)),(-.10,0,.42),.6,36,24,"glans",TINT(.92))
    for s in (1,-1): boog(p,(mid*np.array([1,s,1])+np.array([0,s*.0,0])+np.stack([0*t,s*rr*.98,0*t],1))[2:58:3],.015,"glans",WIT,6)
    for s in (1,-1): boog(p,[(.55,.055*s,.48),(.59,.085*s,.62),(.61,.10*s,.70)],.022,"glans",V,8); oog(p,(.625,.105*s,.74),.062,(1,.15*s,.1),"#3a6a3a",.8); boog(p,[(.64,.045*s,.39),(.70,.065*s,.36)],.016,"glans",V,7); plat(p,(.645,.075*s,.43),(.026,.022,.008),(1,.8*s,0),"mat","#ff9f8a")
    boog(p,[(.672-.02*t*t,.055*t,.385-.022*C(t*1.4)) for t in np.linspace(-1,1,9)],.008,"glans","#8a4a3a",6); return p
@deel
def Bellenblazer():
    """A kettle on three legs with a horn: its mouth at x 1.55, z 1.25; the pump behind it at x -.62."""
    p=Part(); p.lathe([(.01,.42),(.28,.44),(.46,.58),(.52,.80),(.47,1.02),(.30,1.16),(.12,1.20)],"glans","#ff9ac8",40); [p.lathe([(r+.004,z-.03),(r+.022,z),(r+.004,z+.03)],"glans",GOUD,40) for r,z in ((.515,.80),(.40,1.09),(.40,.52))]; p.lathe([(.13,1.18),(.15,1.24),(.09,1.30),(.05,1.36),(.01,1.38)],"glans",GOUD,20)
    for k in range(3): a=k*2*PI/3+.5; boog(p,[(.34*C(a),.34*S(a),.55),(.50*C(a),.50*S(a),.30),(.52*C(a),.52*S(a),.02)],.05,"glans","#8a5ad8",10); p.ball((.53*C(a),.53*S(a),.05),.075,"glans",GOUD,12,8)
    t=np.linspace(0,1,24); mid=np.stack([.34+1.21*t,0*t,.80-.26*np.sin(t*PI*.75)+.68*t**1.6],1); rr=.10+.03*t+.24*np.clip((t-.72)/.28,0,1)**2; mid[:,2]+=1.25-mid[-1,2]-(1.25-mid[-1,2])*(1-t); buis(p,mid,rr,"glans",GOUD,24,caps=False); q=Part(); q.lathe([(.345,-.03),(.385,0),(.345,.03),(.31,0),(.345,-.03)],"glans","#ff7ab8",36); p.put(q,[(1.55,0,1.25)],R=roty(PI/2)); q=Part(); q.lathe([(.32,.0),(.25,-.035),(.01,-.05)],"mat","#c07a1c",36); p.put(q,[(1.55,0,1.25)],R=roty(PI/2)); q=Part(); q.lathe([(.01,0),(.31,0)],"straal",np.array([.75,.9,1.,.35]),30); p.put(q,[(1.55,0,1.25)],R=roty(PI/2))
    p.cyl((-.62,0,.05),(-.62,0,.95),.13,"glans","#5ac8d8",22); p.lathe([(.16,0),(.18,.03),(.16,.07)],"glans",GOUD,22,(-.62,0,.90)); p.lathe([(.22,-.0),(.24,.04),(.14,.08)],"glans",GOUD,22,(-.62,0,0)); p.cyl((-.62,0,.95),(-.62,0,1.05),.035,"glans","#c9ced8",10); boog(p,[(-.55,0,.25),(-.40,.08,.18),(-.30,.0,.50)],.04,"glans","#8a5ad8",8)
    r=np.random.default_rng(3); [p.ball((.525*C(b)*math.sqrt(max(0,1-((z-.8)/.42)**2)),.525*S(b)*math.sqrt(max(0,1-((z-.8)/.42)**2)),z),.028+.02*r.random(),"licht",["#bff0ff","#fff0b0","#ffffff"][k%3],10,6) for k,(b,z) in enumerate(zip(np.arange(16)*2.4,.62+.36*r.random(16)))]; return p
@deel
def Blaasarm():
    p=Part(); p.cyl((.16,0,0),(-.80,0,0),.04,"glans","#8a5ad8",12); p.ball((0,0,0),.07,"glans",GOUD,14,9); p.cyl((-.80,-.30,0),(-.80,.30,0),.05,"verf",ROOD,14); [p.ball((-.80,.31*s,0),.062,"glans",GOUD,12,8) for s in (1,-1)]; return p
@deel
def Bel():
    """A soap bubble of radius 1: thin in the middle, thick at its rim, with a window in it."""
    p=Part(); n,m=48,28; u=np.arange(n)/n*2*PI; v=np.linspace(-PI/2,PI/2,m+1); V,U=np.meshgrid(v,u,indexing="ij"); P=np.stack([np.cos(V)*np.cos(U),np.cos(V)*np.sin(U),np.sin(V)],-1); Q=(P[:-1]+P[1:])/2; h=(np.sin(Q[...,2]*3.2+np.sin(Q[...,0]*2.4)*1.3+Q[...,1]*1.7)+1)/2
    K=np.stack([rgb(c) for c in ("#ff9ad8","#ffe68a","#8af0d0","#8ac8ff","#c89aff")]); i=np.clip((h*4).astype(int),0,3); f=(h*4-i)[...,None]; col=K[i]*(1-f)+K[i+1]*f; col[...,3]=.13+.10*np.abs(np.sin(h*9)); p.sheet(P,"straal",col.astype(F),None,True,False,True,flip=True)
    for a,b,r in ((.75,.55,.20),(.95,.32,.07),(-2.3,-.55,.12)): q=Part(); d=np.array([C(b)*C(a),C(b)*S(a),S(b)]); q.ball((0,0,0),1.,"straal",np.array([1.,1.,1.,.75]),16,8); p.put(q,[d*1.0],scale=np.array([[r,r*.6,.012]]),R=along((0,0,0),d))
    return p
@deel
def Brievenbus():
    """1.45 high, on two boots: the slot is his mouth, at z 1.0."""
    p=Part(); a=np.linspace(0,PI,17); vorm=[(.33,.26),(.33,1.18)]+[(.33*C(t),1.18+.24*S(t)) for t in a[1:-1]]+[(-.33,1.18),(-.33,.26)]; vlak(p,vorm,-.24,.24,"glans",TINT(),NAARX,(0,0,0)); D=[(.35*C(t),1.18+.26*S(t)) for t in a]; p.pipe([(.25,.35,1.18)]+[(.25,y,z) for y,z in D]+[(.25,-.35,1.18)],.028,"glans",TINT(.82),8); p.pipe([(-.25,.35,1.18)]+[(-.25,y,z) for y,z in D]+[(-.25,-.35,1.18)],.028,"glans",TINT(.82),8)
    p.box(-.27,.27,-.36,.36,.24,.33,"glans",TINT(.82),.02); vlak(p,[(-.24,-.055),(.24,-.055),(.24,.055),(-.24,.055)],0,.012,"mat","#2a1018",NAARX,(.241,0,.985)); p.box(.24,.36,-.27,.27,1.045,1.085,"glans",GOUD,.012); boog(p,[(.262-.0*t,.25*t,.91-.035*C(t*1.45)) for t in np.linspace(-1,1,13)],.026,"glans",TINT(.82),8)
    for s in (1,-1): oog(p,(.25,.125*s,1.24),.095,(1,.08*s,.04),"#3a6ad8",.45); plat(p,(.245,.255*s,.90),(.055,.05,.012),(1,0,0),"mat","#ffb0a8"); p.cyl((0,.15*s,.10),(0,.15*s,.28),.075,"mat","#3a4a78",14); huid(p,lambda P,s=s: samen(.05,bol(P,(.07,.15*s,.06),(.17,.095,.07)),bol(P,(0,.15*s,.10),(.10,.09,.09))),(.03,.15*s,.07),.4,24,14,"glans","#5a3a24"); boog(p,[(0,.33*s,.80),(.06,.46*s,.68),(.16,.47*s,.74)],.035,"mat","#3a4a78",9); p.ball((.19,.47*s,.755),.055,"mat",WIT,12,8)
    vlak(p,[(-.16,-.10),(.16,-.10),(.16,.11),(-.16,.11)],0,.012,"verf",WIT,NAARX,(.241,0,.60)); vlak(p,[(-.16,.11),(0,-.01),(.16,.11)],0,.018,"verf","#e8dcc8",NAARX,(.241,0,.60)); plat(p,(.262,0,.60),(.03,.03,.008),(1,0,0),"glans",ROOD)
    p.lathe([(.20,1.40),(.21,1.44),(.17,1.45),(.165,1.60),(.10,1.63),(.01,1.63)],"mat","#3a4a78",26); p.lathe([(.171,1.455),(.176,1.48),(.171,1.505)],"glans",GOUD,26); q=Part(); q.ball((0,0,0),1.,"glans",ZWART,16,8); p.put(q,[(.17,0,1.445)],scale=np.array([[.12,.15,.016]])); return p
@deel
def Brief():
    """An envelope, its face to +x, 0.34 by 0.24, middle at the origin."""
    p=Part(); vlak(p,[(-.17,-.12),(.17,-.12),(.17,.12),(-.17,.12)],-.010,.010,"mat","#fffaf0",NAARX,(0,0,0)); vlak(p,[(-.155,-.105),(.155,-.105),(.155,.105),(-.155,.105)],-.0135,.0135,"mat",TINT(),NAARX,(0,0,0)); vlak(p,[(-.145,-.095),(.145,-.095),(.145,.095),(-.145,.095)],-.0150,.0150,"mat","#fffaf0",NAARX,(0,0,0))
    vlak(p,[(-.165,.115),(0,-.02),(.165,.115)],.010,.019,"mat","#f2e6d0",NAARX,(0,0,0)); t=np.linspace(0,2*PI,33)[:-1]; h=[(.0021*16*S(a)**3,.0021*(13*C(a)-5*C(2*a)-2*C(3*a)-C(4*a))) for a in t][::-1]; vlak(p,h,.019,.030,"glans",ROOD,NAARX,(0,0,-.012)); vlak(p,[(.07,.02),(.135,.02),(.135,.085),(.07,.085)],-.020,-.014,"mat",TINT(),NAARX,(0,0,0)); return p
@deel
def Hart():
    p=Part(); f=lambda P: samen(.10,staaf(P,(0,0,-.20),(0,.13,.07),.05,.155),staaf(P,(0,0,-.20),(0,-.13,.07),.05,.155))+.0*P[...,0]; huid(p,lambda P: f(P*np.array([1.35,1,1])),(0,0,-.02),.7,44,34,"licht","#ff5a80"); plat(p,(.095,.12,.13),(.045,.03,.01),(1,.35,.45),"licht",WIT,12,6); return p

# ---------------------------------------------------------------- in the air
@deel
def Vis():
    p=Part(); f=lambda P: samen(.05,bol(P,(.05,0,0),(.26,.105,.165)),staaf(P,(-.12,0,0),(-.24,0,0),.07,.028)); huid(p,f,(.03,0,0),.6,52,34,"glans",meng([(None,TINT()),(lambda P:np.abs(P[...,0]-.085)<.028,WIT),(lambda P:np.abs(P[...,0]+.055)<.024,WIT),(lambda P:P[...,0]>.225,"#ffd8a0")]))
    def vin(v,col,dik=.012): vlak(p,v,-dik,dik,"glans",col,np.array([[1.,0,0],[0,0,-1.],[0,1.,0]]),(0,0,0))
    vin([(-.21,.0),(-.40,.17),(-.36,.0),(-.40,-.17)],TINT(.88)); vin([(.12,.145),(.02,.26),(-.12,.235),(-.13,.09)],TINT(.88)); vin([(.05,-.15),(-.04,-.24),(-.10,-.19),(-.07,-.10)][::-1],TINT(.88))
    for s in (1,-1): oog(p,(.205,.070*s,.045),.042,(.75,1.*s,.1),"#2a2a48",.5); q=Part(); q.ball((0,0,0),1.,"glans",TINT(.88),14,8); p.put(q,[(.03,.135*s,-.03)],scale=np.array([[.085,.012,.05]]),R=rotz(.5*s)); plat(p,(.235,.058*s,-.03),(.022,.018,.006),(1,.9*s,0),"mat","#ff9f9a")
    boog(p,[(.308-.012*t*t,.030*t,-.018-.012*C(t*1.4)) for t in np.linspace(-1,1,7)],.007,"glans","#7a3a3a",5); return p
@deel
def Gans():
    """In flight, her neck to +x; the wings (GansVleugel) belong at x .05, y .13, z .10."""
    p=Part(); W="#fdfbf4"; f=lambda P: samen(.10,bol(P,(-.05,0,0),(.36,.17,.155)),staaf(P,(-.30,0,.02),(-.50,0,.07),.09,.04),staaf(P,(.20,0,.04),(.56,0,.13),.09,.055),bol(P,(.66,0,.17),(.115,.085,.085))); huid(p,f,(.1,0,.04),1.,64,34,"mat",W)
    huid(p,lambda P: samen(.02,bol(P,(.79,0,.155),(.085,.050,.026)),bol(P,(.76,0,.165),(.05,.045,.035))),(.77,0,.158),.3,22,12,"glans","#ff9a2e"); [boog(p,[(-.18,.07*s,-.12),(-.34,.075*s,-.12),(-.44,.08*s,-.09)],.022,"glans","#ff9a2e",7) for s in (1,-1)]
    for s in (1,-1): q=Part(); q.lathe([(.034,-.01),(.046,.0),(.034,.012)],"glans","#7a4a24",18); q.lathe([(.01,.006),(.036,.004)],"glans","#bfe8ff",16); p.put(q,[(.70,.078*s,.20)],R=along((0,0,0),unit(np.array([.45,1.*s,.1])))); p.ball((.715,.082*s,.20),.014,"glans",ZWART,8,6)
    a=np.linspace(0,2*PI,25)[:-1]; p.pipe(np.stack([.655+.0*a,.092*np.cos(a),.185+.085*np.sin(a)],1),.013,"mat","#7a4a24",7,True); boog(p,[(.52+.0*k,.0,.0) for k in (0,)]*2,.001,"mat",W) if False else None
    t=np.linspace(0,2*PI,21)[:-1]; p.pipe(np.stack([.43+.02*np.cos(t),.078*np.cos(t),.105+.078*np.sin(t)],1),.030,"mat",TINT(),9,True); boog(p,[(.42,-.08,.10),(.22,-.15,.14),(.05,-.17,.10),(-.12,-.20,.15)],.030,"mat",TINT(),8); return p
@deel
def GansZit():
    """The same goose at rest in the grass: neck up, wings folded, her feet just in sight. The ground is z 0."""
    p=Part(); W="#fdfbf4"; huid(p,lambda P: samen(.10,bol(P,(-.05,0,.175),(.35,.185,.165)),bol(P,(.17,0,.205),(.15,.145,.155)),staaf(P,(-.28,0,.21),(-.52,0,.30),.085,.030)),(0,0,.19),.9,60,34,"mat",W)
    huid(p,lambda P: samen(.06,staaf(P,(.19,0,.25),(.285,0,.42),.090,.060),staaf(P,(.285,0,.42),(.30,0,.57),.060,.053),bol(P,(.335,0,.64),(.112,.085,.085))),(.293,0,.47),.5,44,40,"mat",W)
    huid(p,lambda P: samen(.02,bol(P,(.465,0,.622),(.085,.050,.026)),bol(P,(.435,0,.633),(.05,.045,.035))),(.445,0,.627),.3,22,12,"glans","#ff9a2e")
    for s in (1,-1): q=Part(); q.lathe([(.034,-.01),(.046,.0),(.034,.012)],"glans","#7a4a24",18); q.lathe([(.01,.006),(.036,.004)],"glans","#bfe8ff",16); p.put(q,[(.375,.078*s,.67)],R=along((0,0,0),unit(np.array([.45,1.*s,.1])))); p.ball((.390,.082*s,.67),.014,"glans",ZWART,8,6)
    a=np.linspace(0,2*PI,25)[:-1]; p.pipe(np.stack([.330+.0*a,.092*np.cos(a),.655+.085*np.sin(a)],1),.013,"mat","#7a4a24",7,True)
    p.pipe(np.stack([.290+.080*np.cos(a),.080*np.sin(a),.435-.022*np.cos(a)],1),.030,"mat",TINT(),9,True); boog(p,[(.355,-.045,.420),(.372,-.080,.345),(.352,-.110,.262),(.325,-.128,.205)],.029,"mat",TINT(),8)
    for s in (1,-1):
        huid(p,lambda P,s=s: samen(.04,bol(P,(-.08,.150*s,.215),(.235,.050,.118)),staaf(P,(-.22,.150*s,.235),(-.46,.075*s,.285),.060,.018)),(-.10,.150*s,.215),.6,40,20,"mat","#f3f0e8")
        [boog(p,[(-.26,(.178-.012*k)*s,.255-.040*k),(-.40,(.138-.012*k)*s,.268-.034*k),(-.535+.03*k,(.085-.006*k)*s,.290-.030*k)],.017,"mat","#5a6070",7) for k in range(3)]; huid(p,lambda P,s=s: bol(P,(.27,.080*s,.018),(.085,.050,.020)),(.27,.080*s,.018),.3,18,8,"glans","#ff9a2e")
    return p
@deel
def GansVleugel():
    """Hinge at the origin, 0.95 along +y; the same in front and behind."""
    p=Part(); t=np.linspace(0,1,19); br=.17*(1-t**2.6*.72); P=[]
    for u in np.linspace(-1,1,9): P.append(np.stack([u*br*(1-.10*np.abs(np.sin(t*PI*4.5))*(abs(u)>.7)),.95*t,.06*np.sin(t*PI*.8)*(1-.6*u*u)],1))
    p.sheet(np.array(P),"mat","#fdfbf4",None,True,two=True); tip=np.linspace(-1,1,5)
    for u in tip: boog(p,[(u*.05,.84,.03),(u*.085,1.0-.05*abs(u),.03)],.022,"mat","#5a6070",7)
    return p

# ---------------------------------------------------------------- the pot, the sheep, the cake
@deel
def Goudpot():
    p=Part(); p.lathe([(.01,.02),(.38,.03),(.58,.20),(.64,.42),(.56,.66),(.50,.74),(.58,.78),(.60,.84),(.54,.87),(.48,.80),(.44,.72),(.01,.70)],"glans","#2f3348",40); p.lathe([(.645,.36),(.655,.42),(.638,.48)],"glans",GOUD,40)
    for k in range(3): a=k*2*PI/3+.4; p.lathe([(.05,0),(.075,-.02),(.07,.10),(.04,.14)],"glans","#2f3348",12,(.36*C(a),.36*S(a),0))
    r=np.random.default_rng(6)
    for k in range(48): b=k*2.4; q=.50*math.sqrt((k+.5)/48); z=.80+.20*(1-(q/.5)**2)+.03*r.random(); c=Part(); c.lathe([(.01,-.014),(.085,-.014),(.092,0),(.085,.014),(.01,.014)],"glans",["#ffcf3a","#f7b62c","#ffe07a"][k%3],14); p.put(c,[(q*C(b),q*S(b),z)],R=rotx(r.normal()*.5)@roty(r.normal()*.5))
    for s in (1,-1): oog(p,(.60,.17*s,.50),.075,(1,.28*s,.0),"#3a2a1a",.5); a=np.linspace(-.3,PI+.3,13); p.pipe(np.stack([0*a,.62*s+.12*np.sin(a)*s,.60+.12*np.cos(a)],1),.026,"glans",GOUD,8)
    boog(p,[(.645-.02*t*t,.13*t,.36-.05*C(t*1.4)) for t in np.linspace(-1,1,9)],.014,"glans",GOUD,6); return p
@deel
def Munt():
    p=Part(); q=Part(); q.lathe([(.01,-.016),(.105,-.016),(.112,-.024),(.128,-.020),(.130,0),(.128,.020),(.112,.024),(.105,.016),(.01,.016)],"glans","#ffcf3a",26); p.put(q,[(0,0,0)],R=roty(PI/2)); [vlak(p,sterrand(.07),.0,.024 if s>0 else .024,"licht","#fff0a0",NAARX if s>0 else rotz(PI)@NAARX,(0,0,0)) for s in (1,-1)]; return p
@deel
def Schaap():
    """1.15 long, 0.95 high: a cloud on four legs."""
    p=Part(); r=np.random.default_rng(11); B=[]; n=34
    for i in range(n): z=1-2*(i+.5)/n; h=math.sqrt(1-z*z); a=i*2.4; B.append(((-.06+.36*h*C(a),.27*h*S(a),.56+.22*z),.135+.03*r.random()))
    kern=lambda P: bol(P,(-.06,0,.56),(.42,.33,.29)); huid(p,lambda P: samen(.035,kern(P),*[bol(P,c,q) for c,q in B]),(-.06,0,.56),1.1,84,58,"mat","#fdfaf4")
    Z="#4a4450"; huid(p,lambda P: samen(.06,bol(P,(.44,0,.76),(.135,.115,.135)),bol(P,(.545,0,.69),(.095,.085,.08))),(.47,0,.74),.5,38,26,"mat",Z); huid(p,lambda P: samen(.03,*[bol(P,(.39+.05*C(a),.075*S(a),.885+.02*C(a*2)),.062) for a in np.arange(6)*PI/3]),(.39,0,.885),.4,26,16,"mat","#fdfaf4")
    for s in (1,-1):
        oog(p,(.535,.064*s,.795),.040,(1,.5*s,.1),"#2a1a10",.55); huid(p,lambda P,s=s: samen(.02,bol(P,(.40,.165*s,.80),(.045,.085,.032))),(.40,.165*s,.80),.3,16,10,"mat",Z); p.ball((.632,.028*s,.70),.010,"glans","#2a2530",6,5); plat(p,(.575,.085*s,.68),(.022,.018,.006),(1,1.2*s,0),"mat","#ff9fae")
        for x in (.17,-.27): p.cyl((x,.15*s,.02),(x,.15*s,.42),.048,"mat",Z,12,.055); p.ball((x+.01,.15*s,.035),.058,"glans","#2f2a36",12,7)
    boog(p,[(.636-.012*t*t,.040*t,.655-.012*C(t*1.4)) for t in np.linspace(-1,1,7)],.007,"glans","#c8b8c0",5); p.ball((-.50,0,.62),.085,"mat","#fdfaf4",14,9); return p
@deel
def Hekje():
    """Across the way: from y -1.8 to 1.8, 1.05 high."""
    p=Part(); [p.box(-.05,.05,y-.055,y+.055,-.1,1.12,"verf",WIT,.02) for y in (-1.8,-.6,.6,1.8)]; [p.box(.05,.085,-1.92,1.92,z-.06,z+.06,"verf",WIT,.015) for z in (.32,.62,.92)]; [p.lathe([(.075,1.12),(.08,1.15),(.02,1.20),(.01,1.20)],"verf",ROOD,4,(0,y,0),turn=(PI/4,PI/4+2*PI)) for y in (-1.8,-.6,.6,1.8)]
    for k,y in enumerate((-1.62,-1.3,-.35,.2,1.05,1.5)): p.pipe([(.12,y,-.03),(.13,y,.14),(.14,y+.02,.26)],.010,"mat",GROEN,5); bloempje(p,(.14,y+.02,.27),.040,[ROZE,GEEL,PAARS][k%3])
    return p
@deel
def Taart():
    """Three layers for everybody: the first 3.4 m across and .98 high; candles belong at radius 1.42."""
    p=Part(); 
    for R,z0,z1,c,d in ((1.72,.0,.98,"#ffd9e8","#ffffff"),(1.08,.98,1.76,"#fff0c8","#ff9ac0"),(.52,1.76,2.32,"#ffd9e8","#ffffff")):
        p.lathe([(R*.98,z0),(R,z0+.05),(R,z1-.10),(R-.03,z1-.02),(R-.12,z1),(.01,z1)],"mat",c,72); p.lathe([(R+.004,z0+(z1-z0)*.40),(R+.03,z0+(z1-z0)*.46),(R+.03,z0+(z1-z0)*.52),(R+.004,z0+(z1-z0)*.58)],"mat","#e8638a",72)
        # Icing that has run down over the edge, and tufts of cream at the foot.
        n=72; a=np.arange(n)/n*2*PI; druip=.10+.075*(1+np.sin(a*round(R*9)))*(.6+.4*np.sin(a*3+1)); T=np.stack([np.stack([(R-.16)*np.cos(a),(R-.16)*np.sin(a),0*a+z1+.028],-1),np.stack([(R-.02)*np.cos(a),(R-.02)*np.sin(a),0*a+z1+.022],-1),np.stack([(R+.035)*np.cos(a),(R+.035)*np.sin(a),z1-.05+0*a],-1),np.stack([(R+.040)*np.cos(a),(R+.040)*np.sin(a),z1-druip],-1),np.stack([(R+.0)*np.cos(a),(R+.0)*np.sin(a),z1-druip-.03],-1)]); p.sheet(T,"glans",d,None,True,False,True,flip=True,two=True); p.lathe([(R-.15,z1+.026),(.01,z1+.026)],"glans",d,48)
        m=int(R*13); [p.lathe([(.10,0),(.115,.04),(.07,.10),(.075,.12),(.01,.19)],"mat","#ffffff",10,((R+.05)*C(b),(R+.05)*S(b),z0)) for b in np.arange(m)*2*PI/m]
    r=np.random.default_rng(12)
    for k in range(9): b=k*2*PI/9+.2; x,y=.80*C(b),.80*S(b); p.lathe([(.01,0),(.07,.02),(.10,.08),(.085,.15),(.03,.18),(.01,.18)],"glans","#ee2f45",16,(x,y,1.78)); [p.ball((x+.07*C(q),y+.07*S(q),1.955),.025,"mat",GROEN,6,4) for q in np.arange(4)*PI/2]
    for k in range(120):
        b=k*2.4; lag=k%3; R,z0,z1=((1.73,.12,.80),(1.09,1.10,1.60),(.53,1.86,2.16))[lag]; z=z0+(z1-z0)*r.random(); d=np.array([C(b),S(b),0]); q=Part(); q.cyl((0,-.035,0),(0,.035,0),.013,"glans",REGEN[k%7],6); p.put(q,[d*R+np.array([0,0,z])],R=rotz(b)@rotx(r.random()*3))
    p.ball((0,0,2.46),.17,"glans","#ee2f45",24,14); boog(p,[(0,0,2.60),(.03,.02,2.74),(.10,.05,2.84)],.014,"mat","#4a8a3a",6); return p
@deel
def Kaars():
    p=Part(); n=10
    for k in range(n): p.lathe([(.055,.052*k),(.058,.052*k+.026),(.055,.052*(k+1))],"glans",TINT() if k%2 else WIT,16)
    p.lathe([(.055,.52),(.03,.535),(.01,.53)],"glans",TINT(),16); p.cyl((0,0,.53),(0,0,.59),.008,"mat",ZWART,6); return p
@deel
def Vlam():
    p=Part(); huid(p,lambda P: samen(.03,bol(P,(0,0,.055),.05),staaf(P,(0,0,.08),(.01,0,.19),.032,.003)),(0,0,.06),.3,20,18,"licht","#ff9a2a"); huid(p,lambda P: samen(.02,bol(P,(.012,0,.048),(.045,.034,.034)),staaf(P,(.02,0,.06),(.015,0,.12),.02,.003)),(.012,0,.05),.2,16,14,"licht","#fff0a0"); return p

if __name__=="__main__": go(parts,dict(Zet="#bfe0ff",WolkSip="#a8b4c4",WolkBlij="#f8f4fa",Brievenbus="#ff3a3a",Locje="#4ab0f0",Wagonnetje="#ffc22e",Slak="#ff4a5a",Pinguin="#ff4a5a",Koffer="#3aa8ff",Bloempjes="#ff86c0",Vis="#ff8a2e",Gans="#e8463c",GansZit="#e8463c",Kaars="#3aa8ff",Brief="#ffc22e",Blaadje="#5ad05a"))
