"""The things of the secrets (IslandGeheimSpel.cpp says where each has its origin). See basis.py."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from basis import *
parts={}
def deel(f): parts[f.__name__]=f; return f
S,C=math.sin,math.cos
STEEN,STEEND,STEENL,MOS,HOUT,HOUTD,HOUTL,HUID="#b9b3aa","#8f8a86","#d6d0c4","#7fae4a","#b0743a","#7a4a24","#dda866","#ffc9a0"
def ruw(seed,n,amp,waves=(1.,2.3,4.1)):
    """A soft unevenness over directions or places: the same every time."""
    r=np.random.default_rng(seed); W=[(unit(r.normal(size=3))*w*r.uniform(.8,1.2),r.uniform(0,6.28),1./w) for w in waves for _ in range(n)]
    return lambda P: amp*sum(a*np.sin(P@k+f) for k,f,a in W)/n
def vlak(part,pts,z0,z1,mat,col,R,at):
    q=Part(); q.plate(np.asarray(pts,float),(),z0,z1-z0,mat,col); part.put(q,[at],R=R)
NAARX=np.array([[0,0,1.],[1,0,0],[0,1,0]])           # the plane (y,z) with its face to +x
def bloempje(p,at,r,kleur): 
    for k in range(5): a=k*2*PI/5; p.ball((at[0]+r*C(a),at[1]+r*S(a),at[2]),r*.62,"mat",kleur,8,5)
    p.ball((at[0],at[1],at[2]+r*.3),r*.5,"mat",GEEL,8,5)
def paddo(p,at,h,r,kleur=None,mat="glans"):
    x,y,z=at; kleur=TINT() if kleur is None else kleur
    p.lathe([(r*.36,0),(r*.30,h*.25),(r*.24,h*.62),(r*.28,h*.72)],"mat","#fff4dc",16,(x,y,z)); p.lathe([(r*.26,h*.60),(r*.62,h*.58),(r*.97,h*.60),(r*1.02,h*.68),(r*.90,h*.84),(r*.55,h*.97),(.01,h)],mat,kleur,24,(x,y,z)); 
    for k,(a,q) in enumerate(((.3,.30),(1.5,.62),(2.6,.40),(3.7,.70),(4.9,.45),(5.7,.72))):
        u=q; zz=h*(1.0-.42*u**2.2); n=unit(np.array([C(a)*u,S(a)*u,1.05-.7*u])); d=Part(); d.ball((0,0,0),1.,"mat",WIT,10,6); p.put(d,[(x+r*u*C(a),y+r*u*S(a),z+zz*.995)],scale=np.array([[r*(.15+.05*(k%2)),r*(.15+.05*(k%2)),r*.05]]),R=along((0,0,0),n))

# ---------------------------------------------------------------- the rock with the little door
@deel
def Rots():
    """The doorway looks along +x at x 1.72, 1.25 wide and 1.65 high; behind it a warm little hall."""
    p=Part(); w=ruw(3,7,.34); blok=lambda P: samen(.42,bol(P,(-.25,0,1.15),(1.95,2.15,2.05)),bol(P,(-.7,1.25,.7),(1.35,1.25,1.35)),bol(P,(-.55,-1.35,.55),(1.35,1.15,1.15)))+w(P)*.55
    gang=lambda P: np.maximum(np.maximum(np.abs(P[...,1])-.70,P[...,2]-1.05),-np.inf) if False else np.where(P[...,2]>1.02,np.hypot(P[...,1],P[...,2]-1.02)-.70,np.abs(P[...,1])-.70)
    hol=lambda P: np.maximum(gang(P),-(P[...,0]-.55)); front=lambda P: np.maximum(np.maximum(blok(P),-hol(P)),P[...,0]-1.62-.5*np.clip(np.hypot(P[...,1],P[...,2]-.9)-.95,0,1)*0)
    kl=lambda P: np.where((ruw(9,5,.5)(P)+(P[...,2]-1.6)*.55>.28)[...,None],rgb(MOS),np.where((ruw(12,6,.6)(P)>.12)[...,None],rgb(STEENL),rgb(STEEN)))
    # Outside, seen from the middle of the mass, and the frame round the door in one flat face.
    zacht=lambda f,w: np.clip(f/w+.5,0,1)[...,None]; mos,vlek=ruw(9,5,.5),ruw(12,6,.6)
    def vel(P): s1=zacht(vlek(P)-.10,.35); st=rgb(STEENL)*s1+rgb(STEEN)*(1-s1); m=zacht(mos(P)*.8+(P[...,2]-1.75)*.55-.22,.42); return rgb(MOS)*m+st*(1-m)
    huid(p,lambda P: np.maximum(blok(P),P[...,0]-1.60),(-.3,0,.95),3.4,112,76,"mat",vel)
    # The hall: a shallow niche of light with a small shelf, set against the flat face; round it stones with a wooden frame.
    a=np.linspace(0,PI,17); boogl=lambda r,z=1.02: [( r,0.0)]+[(r*C(t),z+r*S(t)) for t in a]+[(-r,0.0)]
    vlak(p,boogl(.66),1.605,1.615,"licht","#ffb04a",NAARX,(0,0,0)); vlak(p,boogl(.52,.98),1.616,1.622,"licht","#ffd88a",NAARX,(0,0,0))
    for k,(y,z,c) in enumerate(((-.36,.10,ROOD),(-.20,.10,BLAUW),(.30,.10,GROEN))): p.lathe([(.05,0),(.07,.10),(.05,.2),(.06,.22)],"glans",c,10,(1.66,y,z+.38))
    p.box(1.62,1.74,-.5,.5,.42,.47,"mat",HOUTD,.01); r=np.random.default_rng(4)
    for k in range(13):
        t=PI*k/12; y,z=.86*C(t),1.04+.86*S(t); s=.17+.03*r.random(); huid(p,lambda P,y=y,z=z,s=s: bol(P,(1.66,y,z),(.17,s,s))+.012*np.sin(P[...,1]*21+k)*np.sin(P[...,2]*17),(1.66,y,z),.4,16,10,"mat",[STEENL,STEEN,"#cbbfa8"][k%3])
    for s in (1,-1):
        for k in range(4): z=.14+.25*k; huid(p,lambda P,z=z: bol(P,(1.66,.86*s,z),(.17,.17,.15)),(1.66,.86*s,z),.4,16,10,"mat",[STEEN,STEENL,"#cbbfa8"][k%3])
    p.pipe([(1.70,.70,0),(1.70,.70,1.02)]+[(1.70,.70*C(t),1.02+.70*S(t)) for t in a]+[(1.70,-.70,0)],.045,"verf",HOUTD,8)
    # A step, a lantern, two windows high up where somebody lives, a chimney that leans, flowers.
    p.box(1.55,2.35,-.72,.72,-.05,.09,"mat",STEENL,.04)
    for y,z,r0 in ((.95,2.12,.20),(-.92,2.0,.17)): q=Part(); q.lathe([(r0+.05,-.05),(r0+.06,.05),(r0,.06)],"verf",HOUTD,20); q.lathe([(r0,.02),(.01,.025)],"licht","#ffcf70",20); q.cyl((-r0,0,.05),(r0,0,.05),.018,"verf",HOUTD,6); q.cyl((0,-r0,.05),(0,r0,.05),.018,"verf",HOUTD,6); p.put(q,[(1.42 if y>0 else 1.40,y,z)],R=roty(PI/2-.35)@rotz(0))
    p.lathe([(.17,-.4),(.19,.35),(.23,.38),(.23,.46),(.17,.48),(.13,.46),(.12,.2),(.01,.2)],"mat","#c8705a",16,(-.55,.35,3.05)); boog(p,[(1.72,-1.02,1.75),(1.95,-1.02,1.82),(2.02,-1.02,1.72)],.022,"verf",ZWART,6); p.lathe([(.01,0),(.07,.01),(.08,.05),(.06,.17),(.01,.20)],"licht","#ffcf70",12,(2.02,-1.02,1.49))
    for k,(x,y) in enumerate(((1.75,1.25),(1.95,1.05),(1.62,-1.45),(1.85,-1.28),(1.5,1.62))): p.cyl((x,y,-.05),(x,y,.22),.012,"mat",GROEN,5); bloempje(p,(x,y,.24),.045,[ROZE,WIT,PAARS][k%3])
    return p
@deel
def Rotsdeur():
    """Hinge at the origin, the leaf goes along +y."""
    p=Part(); B,H=1.24,1.02; a=np.linspace(0,PI,17); u=[(B/2+.62*C(t),H+.62*S(t)) for t in a]+[(0,0),(B,0)]
    vlak(p,u,-.045,.045,"verf",TINT(),NAARX,(0,0,0))
    for k in range(1,5): y=B*k/5; p.box(.046,.052,y-.008,y+.008,.03,H+math.sqrt(max(0,.62**2-(y-B/2)**2))-.03,"mat",ZWART,0)
    for z in (.35,1.05): boog(p,[(.06,.02,z),(.06,.55,z),(.06,.68,z+.09)],.028,"glans","#4a5160",8); boog(p,[(.06,.55,z),(.06,.68,z-.09)],.028,"glans","#4a5160",8); [p.ball((.085,.10+.2*k,z),.03,"glans","#6a7180",8,5) for k in range(3)]
    q=Part(); q.lathe([(.17,0),(.18,.05),(.13,.06)],"glans",GOUD,22); q.lathe([(.13,.03),(.01,.035)],"licht","#ffd88a",20); q.cyl((-.13,0,.05),(.13,0,.05),.014,"glans",GOUD,6); q.cyl((0,-.13,.05),(0,.13,.05),.014,"glans",GOUD,6); p.put(q,[(.03,B/2,1.32)],R=NAARX)
    a=np.linspace(0,2*PI,17)[:-1]; p.pipe(np.stack([.09+0*a,B/2+.075*np.cos(a),.86+.085*np.sin(a)],1),.017,"glans",GOUD,8,True); p.ball((.075,B/2,.95),.04,"glans",GOUD,12,8); p.ball((.10,B-.16,.78),.052,"glans",GOUD,14,9); return p
# ---------------------------------------------------------------- who lives there
@deel
def Kabouter():
    """0.8 high without his hat (Puntmuts belongs at 0.76)."""
    p=Part(); lijf=lambda P: samen(.07,staaf(P,(0,0,.40),(0,0,.20),.13,.20),bol(P,(.04,0,.24),(.20,.20,.15))); huid(p,lijf,(0,0,.28),.6,40,26,"mat",meng([(None,TINT()),(lambda P:np.abs(P[...,2]-.235)<.026,"#4a2c18")])); q=Part(); q.plate([(-.045,-.035),(.045,-.035),(.045,.035),(-.045,.035)],[[(-.026,-.018),(.026,-.018),(.026,.018),(-.026,.018)]],0,.02,"glans",GOUD); p.put(q,[(.232,0,.235)],R=NAARX)
    hoofd=lambda P: samen(.05,bol(P,(.01,0,.60),(.165,.17,.165)),bol(P,(.05,.10,.55),(.09,.08,.07)),bol(P,(.05,-.10,.55),(.09,.08,.07))); huid(p,hoofd,(.01,0,.6),.5,36,24,"mat",meng([(None,HUID),(lambda P:(np.abs(np.abs(P[...,1])-.115)<.045)&(np.abs(P[...,2]-.552)<.035)&(P[...,0]>.08),"#ff9a86")]))
    huid(p,lambda P: samen(.04,bol(P,(.09,0,.485),(.13,.155,.10)),staaf(P,(.13,0,.44),(.20,0,.27),.095,.012),bol(P,(.0,.13,.55),(.09,.05,.09)),bol(P,(.0,-.13,.55),(.09,.05,.09)))+.008*np.sin(P[...,1]*46+2*np.sin(P[...,2]*12)),(.08,0,.47),.5,44,28,"mat","#fbf6ea")
    p.ball((.195,0,.595),.062,"mat","#ff9f7a",16,10)
    for s in (1,-1): oog(p,(.142,.068*s,.655),.040,(1,.32*s,.05),"#3a2a1a",.5); boog(p,[(.165,.04*s,.715),(.155,.075*s,.728),(.13,.11*s,.712)],.013,"mat","#fbf6ea",6); boog(p,[(.17,.012*s,.556),(.175,.06*s,.548),(.16,.11*s,.572)],.020,"mat","#fbf6ea",8); p.ball((0,.175*s,.60),.045,"mat",HUID,10,6)
    for s in (1,-1): boog(p,[(0,.12*s,.40),(.06,.24*s,.33),(.14,.24*s,.24 if s>0 else .40)],.048,"mat",TINT(.97)); p.ball((.155,.24*s,.225 if s>0 else .42),.05,"mat",HUID,10,7); huid(p,lambda P: samen(.03,bol(P,(.06,.09*s,.045),(.14,.075,.055)),staaf(P,(.17,.09*s,.06),(.215,.09*s,.105),.03,.02)),(.06,.09*s,.05),.4,22,12,"glans","#6a3f22"); p.cyl((0,.09*s,.05),(0,.09*s,.17),.065,"mat","#4a5a8a",10)
    for k,a in enumerate((-.5,0,.5)): boog(p,[(.0,0,.76),(.0+.03*C(a*4),.05*S(a*2),.81),(.02,.085*S(a*2),.835)],.011,"mat","#fbf6ea",6)
    return p
@deel
def Puntmuts():
    p=Part(); t=np.linspace(0,1,15); mid=np.stack([-.16*t**2.2,0*t,.46*t],1); r=.178*(1-t)**.86+.012; a=np.arange(28)/28*2*PI
    P=mid[:,None,:]+r[:,None,None]*np.stack([np.cos(a),np.sin(a),0*a],1)[None]; P[...,0]+=.006*np.sin(P[...,2]*50); p.sheet(P,"mat",TINT(),None,True,False,True,two=True); b=np.linspace(0,2*PI,29)[:-1]; p.pipe(np.stack([.178*np.cos(b),.178*np.sin(b),0*b+.012],1),.026,"mat",TINT(.86),8,True); p.ball((-.165,0,.475),.036,"mat",WIT,12,8); return p
@deel
def Paddenstoel():
    p=Part(); paddo(p,(0,0,0),.60,.40); 
    for k in range(5): a=k*1.3; p.pipe([(.13*C(a),.13*S(a),-.02),(.17*C(a),.17*S(a),.06),(.22*C(a+.3),.22*S(a+.3),.11)],.008,"mat",GROEN,5)
    return p
@deel
def Dwaallicht():
    p=Part(); huid(p,lambda P: samen(.10,bol(P,(0,0,0),(.17,.17,.18)),staaf(P,(0,0,.12),(-.09,0,.38),.09,.008)),(0,0,0),.7,28,22,"licht",TINT())
    for s in (1,-1): p.ball((.150,.055*s,.03),.024,"glans",ZWART,10,8); boog(p,[(.05,.14*s,-.03),(.09,.22*s,.02+.05*s)],.022,"licht",TINT(),6)
    boog(p,[(.158,.04*S(a),-.035-.02*C(a)) for a in np.linspace(-1.1,1.1,7)],.007,"glans",ZWART,5); return p

# ---------------------------------------------------------------- animals
@deel
def Egel():
    p=Part(); f=lambda P: samen(.05,bol(P,(-.03,0,.13),(.19,.145,.135)),staaf(P,(.10,0,.12),(.215,0,.085),.09,.028)); huid(p,f,(0,0,.12),.4,32,20,"mat",meng([(None,"#8a5a34"),(lambda P:P[...,0]>.085,"#f2cf9c")])); r=np.random.default_rng(2)
    for i in range(150):
        k=(i+.5)/150; z=1-k*1.02; a=i*2.39996; h=math.sqrt(max(0,1-z*z)); n=np.array([h*C(a),h*S(a),z]); n[0]-=.12
        if n[2]<-.05 or n[0]>.48: continue
        n=unit(n); b=np.array([-.03+.185*n[0],.14*n[1],.13+.13*n[2]]); d=unit(n+np.array([-.5,0,.12])+r.normal(size=3)*.10); p.cyls([b],[b+d*.085],.015,"mat",["#6a4226","#7f5230","#5a3820"][i%3],5,.001)
    p.ball((.245,0,.09),.026,"glans",ZWART,12,8)
    for s in (1,-1): oog(p,(.165,.055*s,.135),.024,(1,.6*s,.2),"#2a1a10"); p.ball((.09,.10*s,.20),.032,"mat","#d9a878",10,6); [p.ball((x,.085*s,.022),.034,"mat","#d9a878",10,6) for x in (.10,-.12)]
    boog(p,[(.205,.03*S(a),.062-.008*C(a)) for a in np.linspace(-1.2,1.2,6)],.005,"glans","#5a2a1a",5); return p
@deel
def Kikker():
    p=Part(); G1,G2="#5cc24a","#d6f29a"; f=lambda P: samen(.07,bol(P,(-.02,0,.13),(.17,.16,.12)),bol(P,(.07,0,.22),(.13,.155,.10)),bol(P,(.06,.075,.31),.055),bol(P,(.06,-.075,.31),.055)); huid(p,f,(.02,0,.18),.5,44,30,"glans",meng([(None,G1),(lambda P:(P[...,0]>.07)&(P[...,2]<.19),G2),(lambda P:(np.hypot(P[...,0]+.09,P[...,1]-.07)<.035)|(np.hypot(P[...,0]+.12,P[...,1]+.04)<.03)|(np.hypot(P[...,0]+.02,P[...,1]+.09)<.025),"#46a03a")]))
    for s in (1,-1):
        oog(p,(.095,.078*s,.325),.046,(1,.5*s,.25),"#e8b020",.6); huid(p,lambda P: samen(.03,bol(P,(-.08,.16*s,.08),(.11,.055,.07)),staaf(P,(-.02,.18*s,.03),(.08,.20*s,.02),.03,.022)),(-.06,.165*s,.06),.4,22,12,"glans",G1); boog(p,[(.11,.09*s,.12),(.15,.11*s,.05),(.17,.11*s,.02)],.024,"glans",G1)
        for k in (-1,0,1): boog(p,[(.17,.11*s,.016),(.215,(.11+.03*k)*s,.012)],.012,"glans",G1,6); p.ball((.22,(.11+.03*k)*s,.013),.016,"glans",G2,8,5); boog(p,[(.08,.20*s,.016),(.13,(.20+.035*k)*s,.012)],.013,"glans",G1,6); p.ball((.135,(.20+.035*k)*s,.013),.018,"glans",G2,8,5)
    boog(p,[(.125+.065*C(a*1.1),.135*S(a),.205-.022*C(a*1.6)) for a in np.linspace(-1.35,1.35,13)],.0075,"glans","#2a5a1a",5); return p
@deel
def Muis():
    p=Part(); V,B="#a8a2ae","#efe6e6"; f=lambda P: samen(.06,staaf(P,(0,0,.27),(0,0,.12),.075,.125),bol(P,(.03,0,.37),(.115,.105,.10)),staaf(P,(.09,0,.355),(.165,0,.335),.06,.022)); huid(p,f,(.01,0,.30),.5,40,30,"mat",meng([(None,V),(lambda P:(P[...,0]>.045)&(P[...,2]<.25),B),(lambda P:(P[...,0]>.11)&(P[...,2]<.345),B)]))
    p.ball((.19,0,.342),.021,"glans","#ff7aa0",12,8)
    for s in (1,-1):
        q=Part(); q.lathe([(.01,.012),(.07,.012),(.088,.004),(.085,-.012),(.01,-.016)],"mat",V,22); q.lathe([(.062,.015),(.01,.017)],"mat","#ffb0c4",20); p.put(q,[(-.005,.098*s,.465)],R=roty(PI/2-.12)@rotx(-.30*s)); oog(p,(.115,.052*s,.395),.027,(1,.55*s,.15),"#2a1a10")
        boog(p,[(.03,.075*s,.25),(.10,.10*s,.22),(.135,.05*s,.24)],.022,"mat",V); p.ball((.14,.045*s,.24),.022,"mat","#ffb0c4",10,6); huid(p,lambda P: bol(P,(.06,.062*s,.018),(.085,.04,.022)),(.06,.062*s,.018),.3,16,8,"mat","#ffb0c4")
        for k in (-1,0,1): p.pipe([(.165,.02*s,.335),(.17,.09*s,.34+.018*k)],.002,"glans",WIT,4)
    boog(p,[(-.11,0,.06),(-.20,.03,.03),(-.29,-.02,.05),(-.35,.02,.13)],.011,"mat","#ffb0c4",7); p.lathe([(.082,.265),(.10,.275),(.082,.292)],"mat",ROOD,18,(.005,0,0)); return p
@deel
def Uil():
    p=Part(); V,L="#9a6a3e","#f3dcb2"; zacht=lambda f,w: np.clip(f/w+.5,0,1)[...,None]
    def dons(P): m=zacht(1.-np.hypot(P[...,1]/.135,(P[...,2]-.25)/.215),.30)*zacht(P[...,0]-.03,.05); return rgb(L)*m+rgb(V)*(1-m)
    huid(p,lambda P: samen(.08,bol(P,(0,0,.27),(.175,.185,.25)),bol(P,(.02,0,.46),(.12,.13,.10))),(0,0,.28),.6,64,48,"mat",dons)
    # Little feathers lie over each other like tiles: light brown on his belly, dark on his back.
    veer=Part(); veer.lathe([(.001,.006),(.016,.005),(.0225,.0),(.0215,-.004)],"mat","#dcb47c",10); rug=Part(); rug.lathe([(.001,.007),(.021,.005),(.030,.0),(.028,-.005)],"mat","#7f5430",10)
    for r,z in enumerate((.13,.175,.22,.265,.31,.355)):
        for k in range(-3,4):
            y=(k+.5*(r%2))*.040
            if (y/.118)**2+((z-.25)/.17)**2>1.: continue
            x=.175*math.sqrt(1-(y/.185)**2-((z-.27)/.25)**2); n=(x/.175**2,y/.185**2,(z-.27)/.25**2-1.4); p.put(veer,[(x-.001,y,z)],R=along((0,0,0),n))
    for r,z in enumerate((.14,.20,.26,.32,.38)):
        for k in range(-3,4):
            a=PI+(k+.5*(r%2))*.34; h=math.sqrt(1-((z-.27)/.25)**2); x,y=.175*h*C(a),.185*h*S(a); n=(x/.175**2,y/.185**2,(z-.27)/.25**2-1.4); p.put(rug,[(x,y,z)],R=along((0,0,0),n))
    for s in (1,-1):
        huid(p,lambda P: samen(.03,bol(P,(-.02,.178*s,.29),(.125,.042,.17)),staaf(P,(-.06,.17*s,.20),(-.13,.13*s,.03),.04,.012)),(-.02,.178*s,.27),.5,26,18,"mat",lambda P: rgb("#8a5e37")*np.clip((P[...,2]-.10)/.24,0,1)[...,None]+rgb("#5f3d20")*(1-np.clip((P[...,2]-.10)/.24,0,1)[...,None]))
        for k in (-1,0,1): boog(p,[(.05,(.075+.028*k)*s,.04),(.12,(.075+.036*k)*s,.012)],.014,"glans","#f2a83c",6)
    huid(p,lambda P: bol(P,(-.16,0,.07),(.12,.09,.035)),(-.16,0,.07),.3,18,8,"mat","#7f5430"); return p
@deel
def Uilkop():
    """The neck is at the origin."""
    p=Part(); V="#9a6a3e"; f=lambda P: samen(.05,bol(P,(.0,0,.13),(.165,.19,.15)),staaf(P,(.02,.10,.22),(.01,.17,.335),.055,.008),staaf(P,(.02,-.10,.22),(.01,-.17,.335),.055,.008)); huid(p,f,(0,0,.12),.5,44,30,"mat",lambda P: rgb("#7f5430")*np.clip((P[...,2]-.20)/.10,0,1)[...,None]+rgb(V)*(1-np.clip((P[...,2]-.20)/.10,0,1)[...,None]))
    for s in (1,-1):
        q=Part(); q.lathe([(.01,.0),(.075,.0),(.105,-.018),(.112,-.04)],"mat","#f7e6c4",26); p.put(q,[(.155,.078*s,.145)],R=along((0,0,0),(1,.34*s,.05))); oog(p,(.165,.080*s,.148),.072,(1,.34*s,.05),"#ffb41e",.42); boog(p,[(.175,.028*s,.215),(.165,.09*s,.232),(.12,.155*s,.262)],.016,"mat","#6f4826",7)
    q=Part(); q.lathe([(.034,0),(.026,.03),(.01,.07),(.002,.085)],"glans","#f2a83c",12); p.put(q,[(.165,0,.115)],R=along((0,0,0),(.55,0,-1.))); return p
@deel
def Pluis():
    """A terrible monster: 1.3 m of fluff, two little horns, enormous eyes and one tooth."""
    p=Part(); r=np.random.default_rng(8); f=lambda P: samen(.18,bol(P,(0,0,.56),(.44,.46,.50)),bol(P,(.02,0,.82),(.36,.38,.32))); huid(p,f,(0,0,.6),1.,40,28,"mat",TINT(.80)); n=620
    B,E,K=[],[],[]
    for i in range(n):
        z=1-2*(i+.5)/n; a=i*2.39996; h=math.sqrt(1-z*z); d=np.array([h*C(a),h*S(a),z]); o=np.array([0,0,.62]); lo,hi=0.,1.
        for _ in range(16): m=(lo+hi)/2; lo,hi=(m,hi) if f((o+d*m)[None])[0]<0 else (lo,m)
        b=o+d*lo; 
        if b[2]<.10 or (d[0]>.62 and abs(d[1])<.60 and .38<b[2]<1.12): continue
        t=unit(d+np.array([0,0,-.55])+r.normal(size=3)*.22); L=.13+.07*r.random(); B.append(b-d*.02); E.append(b+t*L); K.append(i%3)
    B,E,K=np.array(B),np.array(E),np.array(K)
    for k,c in enumerate((TINT(1.),TINT(.88),TINT(.95))): p.cyls(B[K==k],E[K==k],.050,"mat",c,6,.002)
    huid(p,lambda P: bol(P,(.33,0,.72),(.12,.30,.30)),(.33,0,.72),.5,32,22,"mat","#ffe6c8")
    for s in (1,-1):
        oog(p,(.42,.135*s,.86),.125,(1,.24*s,.10),"#5a3aa8",.55); boog(p,[(.05,.20*s,1.10),(.05,.27*s,1.24),(.09,.25*s,1.34)],.045,"glans","#ffd88a",10); p.ball((.09,.25*s,1.35),.03,"glans","#ffe9b8",10,6); huid(p,lambda P: samen(.04,bol(P,(.12,.20*s,.05),(.20,.13,.07)),bol(P,(.29,.13*s,.05),.05),bol(P,(.31,.21*s,.05),.05),bol(P,(.28,.29*s,.05),.05)),(.13,.20*s,.05),.5,30,14,"mat","#ffb38a")
        p.ball((.425,.245*s,.68),.055,"mat","#ff9f9a",12,7); boog(p,[(.05,.42*s,.70),(.16,.54*s,.60),(.26,.53*s,.52)],.075,"mat",TINT(.9),10); p.ball((.28,.53*s,.50),.08,"mat","#ffb38a",12,8)
    boog(p,[(.455-.03*abs(S(a)),.15*S(a),.625-.05*C(a)) for a in np.linspace(-1.25,1.25,13)],.014,"glans","#6a2a2a",7); q=Part(); q.lathe([(.03,0),(.027,-.05),(.012,-.075),(.001,-.08)],"glans",WIT,10); p.put(q,[(.455,.06,.592)]); p.ball((.47,0,.735),.036,"glans","#6a3a3a",12,8); return p
@deel
def Krab():
    p=Part(); R0,R1="#f0553a","#ffb09a"; huid(p,lambda P: samen(.05,bol(P,(0,0,.17),(.18,.26,.095)),bol(P,(.03,0,.19),(.15,.20,.09))),(0,0,.17),.5,40,22,"glans",meng([(None,R0),(lambda P:P[...,2]<.125,R1),(lambda P:(np.hypot(P[...,0]+.03,P[...,1]-.09)<.03)|(np.hypot(P[...,0]+.05,P[...,1]+.07)<.036)|(np.hypot(P[...,0]-.02,P[...,1]+.13)<.022),"#ff8a6a")]))
    for s in (1,-1):
        boog(p,[(.12,.07*s,.22),(.15,.085*s,.33)],.018,"glans",R0,7); oog(p,(.155,.085*s,.365),.052,(1,.2*s,.1),"#2a1a10",.75)
        boog(p,[(.10,.22*s,.17),(.20,.33*s,.17),(.27,.31*s,.24)],.032,"glans",R0); huid(p,lambda P: np.maximum(samen(.03,bol(P,(.33,.29*s,.30),(.10,.075,.085)),staaf(P,(.36,.29*s,.36),(.44,.25*s,.39),.045,.012)),-bol(P,(.44,.29*s,.33),(.09,.09,.022))),(.31,.29*s,.29),.4,28,18,"glans",R0)
        for k in range(3): x=.05-.10*k; boog(p,[(x,.20*s,.14),(x-.03*k,.36*s,.20),(x-.05*k,.43*s,.01)],.022,"glans",R0,7)
    boog(p,[(.185-.02*abs(S(a)),.075*S(a),.155-.022*C(a)) for a in np.linspace(-1.2,1.2,9)],.008,"glans","#7a1a10",5); return p

# ---------------------------------------------------------------- the lamp and who lives in it
@deel
def Geest():
    """3.2 m; the tip of his tail at the origin."""
    p=Part(); t=np.linspace(0,1,30); mid=np.stack([.34*np.sin(t*5.4)*(1-t)*1.1,.22*np.cos(t*4.2)*(1-t)-.22*(1-t),1.35*t],1); r=.012+.40*t**1.7; a=np.arange(32)/32*2*PI; P=mid[:,None,:]+r[:,None,None]*np.stack([np.cos(a),np.sin(a),0*a],1)[None]; p.sheet(P,"glans",TINT(.9),None,True,False,True,flip=True)
    f=lambda P: samen(.16,bol(P,(0,0,1.52),(.40,.46,.34)),bol(P,(.03,0,1.92),(.48,.62,.42)),staaf(P,(0,0,2.2),(0,0,2.4),.18,.16),bol(P,(.03,0,2.62),(.31,.30,.33)),bol(P,(.12,0,2.44),(.22,.24,.16))); huid(p,f,(.02,0,2.05),1.6,60,46,"glans",TINT())
    p.lathe([(.44,1.36),(.50,1.42),(.48,1.52),(.43,1.56)],"mat",GOUD,34); q=Part(); q.ball((0,0,0),.09,"licht","#ff7ab0",16,10); p.put(q,[(.47,0,1.46)])
    for s in (1,-1):
        boog(p,[(.02,.55*s,2.02),(.20,.86*s,1.82),(.52,.52*s,1.76),(.56,.10*s,1.80 if s>0 else 1.70)],.125,"glans",TINT(.97),12); p.lathe([(.135,-.05),(.15,0),(.135,.05)],"glans",GOUD,18,(0,0,0)) if False else None; p.ball((.60,.04*s,1.80 if s>0 else 1.70),.135,"glans",TINT(),14,9)
        oog(p,(.29,.125*s,2.70),.078,(1,.30*s,.06),"#3a2a80",.5); boog(p,[(.34,.05*s,2.82),(.31,.13*s,2.87),(.22,.21*s,2.84)],.030,"mat","#2a2230",8); p.ball((.02,.31*s,2.60),.075,"glans",TINT(),12,8); a=np.linspace(0,2*PI,17)[:-1]; p.pipe(np.stack([.02+.055*np.cos(a),0*a+.33*s,2.49+.055*np.sin(a)],1),.014,"glans",GOUD,7,True)
        boog(p,[(.35,.02*s,2.555),(.40,.10*s,2.545),(.40,.19*s,2.60)],.030,"mat","#2a2230",8)
    p.ball((.36,0,2.62),.068,"glans",TINT(.95),14,9); boog(p,[(.345-.02*abs(S(a)),.12*S(a),2.50-.05*C(a)) for a in np.linspace(-1.2,1.2,11)],.018,"glans","#7a2a4a",7); huid(p,lambda P: staaf(P,(.31,0,2.36),(.33,0,2.20),.07,.012),(.31,0,2.34),.4,16,12,"mat","#2a2230")
    # A turban with a feather, a waistcoat with a golden edge.
    huid(p,lambda P: samen(.06,bol(P,(-.01,0,2.90),(.31,.31,.17)),bol(P,(-.02,0,3.02),(.21,.21,.13)))+.018*np.sin(np.arctan2(P[...,1],P[...,0])*3+P[...,2]*22),(-.01,0,2.92),.6,44,22,"mat","#fff4dc"); p.ball((.29,0,2.94),.065,"licht","#ff5a7a",16,10); p.lathe([(.078,-.02),(.09,0),(.078,.02)],"glans",GOUD,16,(.27,0,2.94)); boog(p,[(.26,0,3.0),(.20,0,3.16),(.05,0,3.26)],.030,"mat","#ff8ac4",8); return p
@deel
def Olielamp():
    p=Part(); f=lambda P: samen(.05,bol(P,(0,0,.15),(.19,.15,.095)),staaf(P,(.12,0,.14),(.30,0,.24),.055,.030),staaf(P,(.30,0,.24),(.36,0,.26),.030,.036)); huid(p,f,(0,0,.15),.6,44,24,"glans","#f0b02c"); p.lathe([(.12,0),(.13,.02),(.07,.05),(.06,.08)],"glans",GOUD,24); p.lathe([(.10,.225),(.105,.245),(.075,.275),(.02,.30),(.014,.33),(.028,.35),(.018,.375),(.001,.385)],"glans","#ffcf5a",22)
    boog(p,[(-.16,0,.18),(-.29,0,.26),(-.31,0,.15),(-.23,0,.07),(-.15,0,.11)],.018,"glans",GOUD,8); p.ball((.365,0,.27),.035,"licht","#ffd88a",12,8)
    for k in range(9): a=k*2*PI/9; p.ball((.186*C(a),.147*S(a),.155),.016,"licht",["#ff6a8a","#7ad8ff","#a8f08a"][k%3],8,5)
    return p
@deel
def Stronk():
    """A stump, 0.6 high, with a low dark door on +x (for the mice)."""
    p=Part(); w=lambda P: .035*np.sin(np.arctan2(P[...,1],P[...,0])*9+P[...,2]*3)+.02*np.sin(np.arctan2(P[...,1],P[...,0])*17)
    a=np.arange(64)/64*2*PI; z=np.array([0,.03,.08,.16,.28,.42,.54,.60]); r=np.array([.80,.72,.64,.585,.55,.535,.54,.53]); root=np.where(z[:,None]<.2,(1-z[:,None]/.2)*.17*np.maximum(0,np.sin(a*5+.6))[None],0); R=r[:,None]*(1+.045*np.sin(a*9)[None]+.025*np.sin(a*17+1)[None])+root
    p.sheet(np.stack([R*np.cos(a),R*np.sin(a),np.broadcast_to(z[:,None],R.shape)],-1),"mat",lambda_kleur(a,z),None,True,False,True,flip=False)
    top=R[-1]; k=np.linspace(1,0.02,9); P=np.stack([k[:,None]*top*np.cos(a),k[:,None]*top*np.sin(a),.60+0*k[:,None]*a+.012*np.sin(k[:,None]*40)],-1); c=np.stack([np.broadcast_to(rgb(["#e8c08a","#d6a566"][i%2]),(64,4)) for i in range(8)],0); p.sheet(P,"mat",c.astype(F),None,True,False,True,flip=False)
    a=np.linspace(0,PI,9); u=[(.075,.0)]+[(.075*C(t),.085+.075*S(t)) for t in a]+[(-.075,.0)]; vlak(p,u,.575,.592,"mat","#2a1608",NAARX,(0,0,0)); p.pipe([(.59,.085,0),(.59,.085,.085)]+[(.59,.085*C(t),.085+.085*S(t)) for t in a]+[(.59,-.085,0)],.014,"mat",HOUTL,6)
    for x,y,h,q in ((-.36,.52,.20,.10),(-.48,.42,.14,.075),(.10,-.66,.17,.09)): paddo(p,(x,y,.0),h,q,ROOD)
    for i in range(26): b=i*2.4; p.pipe([(.70*C(b),.70*S(b),-.02),(.74*C(b),.74*S(b),.09),(.80*C(b+.05),.80*S(b+.05),.15)],.008,"mat",[GROEN,MOS][i%2],4)
    boog(p,[(-.2,-.30,.60),(-.2,-.46,.52),(-.2,-.56,.40)],.05,"mat",MOS,8); return p
def lambda_kleur(a,z):
    c=np.empty((len(z)-1,len(a),4),F)
    for i in range(len(z)-1):
        for j in range(len(a)): c[i,j]=rgb(HOUTD if math.sin(a[j]*9)<-.55 else ["#94602f","#a06a36"][(j//3+i)%2])
    return c
# ---------------------------------------------------------------- stones that sing
def steen(open_):
    p=Part(); w=ruw(21,6,.10,(2.,4.)); f=lambda P: samen(.14,bol(P,(0,0,.42),(.40,.44,.46)),bol(P,(.02,0,.80),(.32,.36,.32)))+w(P)*.55; huid(p,f,(0,0,.55),1.2,54,38,"mat",lambda P: np.where((ruw(5,5,.5)(P*2.)+(P[...,2]-.85)*.9>.22)[...,None],rgb(MOS),np.where((ruw(6,6,.5)(P*2.)>.12)[...,None],rgb(STEENL),rgb(STEEN))))
    for s in (1,-1):
        if open_: oog(p,(.335,.125*s,.84),.072,(1,.35*s,.1),"#4a5a6a",.5)
        else: boog(p,[(.345-.02*abs(t),(.125+.075*t)*s,.83-.028*(1-t*t)) for t in np.linspace(-1,1,7)],.016,"glans","#4a4440",6)
        boog(p,[(.35,.06*s,.945 if open_ else .905),(.335,.13*s,.965 if open_ else .915),(.29,.20*s,.94 if open_ else .90)],.028,"mat",STEEND,7); p.ball((.36,.20*s,.70),.045,"mat","#e8a08a",10,6)
    huid(p,lambda P: bol(P,(.36,0,.74),(.07,.055,.05)),(.36,0,.74),.2,16,10,"mat",STEENL)
    if open_: q=Part(); q.lathe([(.105,.0),(.115,.02),(.09,.035)],"mat",STEEND,24); q.lathe([(.095,.016),(.01,.012)],"mat","#5a2a2a",24); p.put(q,[(.385,0,.57)],R=along((0,0,0),(1,0,.02))); huid(p,lambda P: bol(P,(.40,0,.52),(.03,.06,.035)),(.40,0,.52),.2,14,8,"glans","#ff8a9a")
    else: boog(p,[(.405,.075*S(a),.60-.022*C(a)) for a in np.linspace(-1.2,1.2,9)],.013,"glans","#4a4440",6)
    # Signs that light up in its own colour.
    a=np.linspace(0,4.6*PI,44); r=.012+.011*a; R=along((0,0,0),(0,1,.18)); q=Part(); q.pipe(np.stack([r*np.cos(a),r*np.sin(a),0*a],1),.014,"licht",TINT(),6)
    for s in (1,-1): p.put(q,[(-.02,.455*s,.45)],R=along((0,0,0),(0,s,.10)))
    p.put(q,[(-.42,0,.45)],R=along((0,0,0),(-1,0,.12))); b=np.linspace(0,2*PI,33)[:-1]; p.pipe(np.stack([.30*np.cos(b),.335*np.sin(b),1.0+0*b],1),.013,"licht",TINT(),6,True); return p
@deel
def Steen(): return steen(False)
@deel
def SteenZingt(): return steen(True)

# ---------------------------------------------------------------- the telephone box
@deel
def Telefoonhuis():
    """1.1 square, 2.42 high, open on +x."""
    p=Part(); R0="#e23a36"; p.box(-.55,.55,-.55,.55,0,.10,"verf","#8f2220",.02)
    for x in (-.49,.49):
        for y in (-.49,.49): p.box(x-.055,x+.055,y-.055,y+.055,.08,2.10,"verf",R0,.02)
    for s in (1,-1):
        for z in (.12,.62,1.08,1.54,2.0): p.box(-.45,.45,.47*s-.02,.47*s+.02,z,z+.05,"verf",R0,.008)
        for x in (-.15,.15): p.box(x-.018,x+.018,.47*s-.016,.47*s+.016,.12,2.02,"verf",R0,.005)
        p.box(-.45,.45,.47*s-.006,.47*s+.006,.14,2.0,"water","#dff4ff",0)
    p.box(-.50,-.44,-.45,.45,.10,2.05,"verf","#c62f2c",.01); p.box(-.58,.58,-.58,.58,2.08,2.26,"verf",R0,.03); p.lathe([(.60,2.26),(.52,2.33),(.30,2.40),(.01,2.42)],"verf",R0,4*8,squash=1.)
    for k in range(4): a=k*PI/2; q=Part(); q.box(-.40,.40,.0,.02,-.055,.055,"licht","#fff2c8",.005); p.put(q,[(-.585*S(a),.585*C(a),2.17)],R=rotz(a)); h=Part(); boog(h,[(-.08,.0,.03),(-.09,.0,-.02),(-.045,0,-.012),(0,0,.018),(.045,0,-.012),(.09,0,-.02),(.08,0,.03)],.015,"glans",R0,6); p.put(h,[(-.608*S(a),.608*C(a),2.165)],R=rotz(a))
    # The telephone itself: a black box with a golden dial, a little shelf with a book.
    p.box(-.44,-.26,-.30,.14,1.05,1.60,"glans","#22242a",.03); q=Part(); q.lathe([(.12,0),(.125,.018),(.05,.028),(.01,.03)],"glans",GOUD,26); [q.lathe([(.016,.026),(.016,.031),(.001,.031)],"glans",ZWART,10,(.085*C(k*.56+.6),.085*S(k*.56+.6),0)) for k in range(10)]; p.put(q,[(-.255,-.06,1.32)],R=NAARX); p.box(-.44,-.16,-.42,.42,.92,.96,"verf",HOUTL,.01); p.box(-.40,-.20,.18,.38,.96,1.01,"mat",BLAUW,.008); p.lathe([(.01,1.98),(.07,1.99),(.09,2.03),(.01,2.06)],"licht","#fff2c8",16,(0,0,0)); boog(p,[(-.24,-.22,1.52),(-.20,-.22,1.50),(-.17,-.22,1.55)],.014,"glans",GOUD,6); return p
@deel
def Hoorn():
    p=Part(); boog(p,[(0,0,-.10),(-.045,0,-.06),(-.055,0,0),(-.045,0,.06),(0,0,.10)],.024,"glans","#22242a",10)
    for s in (1,-1): q=Part(); q.lathe([(.02,-.02),(.045,0),(.05,.03),(.04,.042),(.01,.036)],"glans","#22242a",18); q.lathe([(.047,.012),(.052,.016),(.047,.022)],"glans",GOUD,18); p.put(q,[(-.005,0,.105*s)],R=roty(PI/2))
    a=np.linspace(0,14*PI,70); t=np.linspace(0,1,70); p.pipe(np.stack([-.02-.05*t+.012*np.cos(a),.012*np.sin(a),-.12-.26*t],1),.0045,"glans",ZWART,5); return p

# ---------------------------------------------------------------- two lions
def leeuw(blij):
    p=Part(); K,M,L="#d9c6a0","#b98f56","#f0e2c4"; w=ruw(31,5,.02,(5.,9.)); lijf=lambda P: samen(.14,bol(P,(-.22,0,.42),(.42,.36,.42)),staaf(P,(-.05,0,.55),(.16,0,.95),.30,.25),staaf(P,(.26,.17,.62),(.34,.18,.10),.12,.10),staaf(P,(.26,-.17,.62),(.34,-.18,.10),.12,.10),bol(P,(.42,.18,.07),(.13,.10,.075)),bol(P,(.42,-.18,.07),(.13,.10,.075)),bol(P,(-.12,.34,.20),(.30,.13,.20)),bol(P,(-.12,-.34,.20),(.30,.13,.20)),bol(P,(.16,.36,.06),(.14,.09,.07)),bol(P,(.16,-.36,.06),(.14,.09,.07)))
    huid(p,lijf,(-.02,0,.42),1.4,72,54,"mat",K); r=np.random.default_rng(3); c=np.array([.12,0,1.28])
    # The mane: locks of stone in three rows round his face.
    for ring,(R0,x,n,L0,col) in enumerate(((.30,.12,15,.20,M),(.27,.0,14,.26,"#a97f48"),(.20,-.14,11,.26,M),(.30,.02,12,.30,"#c89c62"))):
        for k in range(n):
            a=2*PI*(k+.5*(ring%2))/n; d=np.array([0,C(a),S(a)]); b=c+np.array([x,0,0])+d*R0; e=b+(d*1.+np.array([-.45,0,-.20 if S(a)>-.2 else -.55]))*L0; boog(p,[b,(b+e)/2+d*.05,e],.085,"mat",col,8); p.ball(e,.055,"mat",col,8,6)
    kop=lambda P: samen(.07,bol(P,(.16,0,1.30),(.26,.27,.27)),bol(P,(.36,0,1.21),(.14,.16,.115)),bol(P,(.30,.19,1.20),(.10,.09,.08)),bol(P,(.30,-.19,1.20),(.10,.09,.08))); huid(p,kop,(.2,0,1.27),.8,52,36,"mat",meng([(None,K),(lambda P:(P[...,0]>.36)&(P[...,2]<1.23),L)]))
    huid(p,lambda P: samen(.02,bol(P,(.495,0,1.27),(.04,.07,.035)),bol(P,(.49,0,1.24),(.03,.03,.03))),(.49,0,1.26),.2,18,10,"glans","#7a4a3a")
    for s in (1,-1):
        p.ball((.05,.23*s,1.52),.085,"mat",K,12,8); p.ball((.09,.235*s,1.525),.05,"mat","#e0a890",10,6)
        if blij: boog(p,[(.40-.02*abs(t),(.125+.055*t)*s,1.375+.030*(1-t*t)) for t in np.linspace(-1,1,7)],.018,"glans","#5a3a20",6); boog(p,[(.475,.01*s,1.175),(.475,.07*s,1.145),(.43,.145*s,1.185),(.41,.17*s,1.22)],.016,"glans","#7a4a3a",6); p.ball((.385,.215*s,1.245),.045,"mat","#f0a890",10,6)
        else: oog(p,(.385,.115*s,1.355),.055,(1,.25*s,-.1),"#6a4a20",.45,(0,-.12)); boog(p,[(.42,.05*s,1.475),(.41,.12*s,1.445),(.36,.19*s,1.40)],.022,"mat",M,7); boog(p,[(.475,.01*s,1.165),(.47,.06*s,1.15),(.43,.12*s,1.115)],.014,"glans","#7a4a3a",6)
    if blij: huid(p,lambda P: bol(P,(.445,0,1.115),(.05,.075,.05)),(.445,0,1.115),.2,18,10,"mat","#e07a7a"); boog(p,[(-.55,.10,.20),(-.80,.18,.40),(-.78,.12,.78),(-.62,.05,.98)],.05,"mat",K,8); p.ball((-.60,.04,1.02),.10,"mat",M,12,8)
    else: boog(p,[(-.55,.10,.14),(-.62,.36,.07),(-.35,.52,.06),(-.05,.55,.07)],.05,"mat",K,8); p.ball((.02,.55,.08),.09,"mat",M,12,8)
    return p
@deel
def Leeuw(): return leeuw(False)
@deel
def LeeuwBlij(): return leeuw(True)
@deel
def Sokkel():
    """Radius 0.95, 0.5 high: a turning foot, with a little arrow of light in front."""
    p=Part(); p.lathe([(.95,0),(.95,.13),(.90,.16),(.82,.17)],"mat",STEEN,44); p.lathe([(.82,.17),(.80,.20),(.80,.36),(.86,.40),(.86,.48),(.80,.50),(.01,.50)],"mat",TINT(),44)
    for k in range(16): a=k*PI/8; p.box(-.02,.02,-.05,.05,-.055,.055,"mat",STEENL,.01,) if False else None; q=Part(); q.box(0,.05,-.045,.045,-.07,.07,"mat",STEENL,.012); p.put(q,[(.785*C(a),.785*S(a),.28)],R=rotz(a))
    q=Part(); q.plate([(.10,0),(-.05,.08),(-.05,-.08)],(),.0,.012,"licht","#ffd88a"); p.put(q,[(.70,0,.50)]); return p

# ---------------------------------------------------------------- footprints, the bush, the eyes
@deel
def Voetstap():
    p=Part(); q=Part(); a=np.linspace(0,2*PI,25)[:-1]; q.plate(np.stack([.095*np.cos(a)-.03,(.075+.018*np.cos(a))*np.sin(a)],1),(),0,.012,"licht",TINT()); 
    for k in (-1,0,1): b=np.linspace(0,2*PI,15)[:-1]; q.plate(np.stack([.036*np.cos(b)+.115-.018*abs(k),.027*np.sin(b)+.058*k],1),(),0,.012,"licht",TINT())
    p.put(q,[(0,0,0)]); return p
@deel
def Struik():
    p=Part(); r=np.random.default_rng(6); G=["#4a9a3a","#5cb046","#3f8a34","#6cc052"]
    balls=[(0,0,.62,.60)]+[(.62*C(a),.62*S(a),.45+.12*S(3*a),.42) for a in np.arange(7)*2*PI/7]+[(.3*C(a),.3*S(a),1.0,.36) for a in np.arange(4)*PI/2+.4]
    f=lambda P: samen(.16,*[bol(P,(x,y,z),q) for x,y,z,q in balls]); huid(p,f,(0,0,.6),1.6,54,34,"mat","#2f7030"); B,E=[],[]
    for i in range(720):
        z=1-1.55*(i+.5)/720; a=i*2.39996; h=math.sqrt(max(0,1-z*z)); d=np.array([h*C(a),h*S(a),z]); lo,hi=0.,1.6; o=np.array([0,0,.6])
        for _ in range(14): m=(lo+hi)/2; lo,hi=(m,hi) if f((o+d*m)[None])[0]<0 else (lo,m)
        n=unit(d+r.normal(size=3)*.45+np.array([0,0,.25])); q=Part(); s=.105+.045*r.random(); q.plate([(0,0),(.5*s,.36*s),(s*1.1,.30*s),(1.7*s,0),(s*1.1,-.30*s),(.5*s,-.36*s)],(),-.004,.008,"mat",G[i%4]); p.put(q,[o+d*(lo-.02)],R=along((0,0,0),unit(np.cross(n,[.3,.2,1.])))@rotz(r.uniform(0,6.28)))
    for i in range(16): a=i*2.4; z=.45+.75*(i%5)/5; q=.95 if z<.8 else .62; p.ball((q*C(a),q*S(a),z),.045,"glans",["#e8364a","#ff7a5a"][i%2],10,6)
    return p
@deel
def Ogen():
    p=Part()
    for s in (1,-1):
        q=Part(); a=np.linspace(0,2*PI,29)[:-1]; q.plate(np.stack([.085*np.cos(a),.11*np.sin(a)],1),(),0,.02,"licht",TINT()); b=np.linspace(0,2*PI,17)[:-1]; q.plate(np.stack([.026*np.cos(b)-.0,.066*np.sin(b)],1),(),.02,.012,"glans",ZWART); p.put(q,[(0,.13*s,0)],R=NAARX@rotz(-.20*s))
    return p

# ---------------------------------------------------------------- the room of the mice: a doll's house, seen from +x
@deel
def Muizenkamer():
    """The floor round the origin: 3.2 deep (x -1.6 to 1.6), 4 wide, 2.5 high, open on +x."""
    p=Part(); X0,X1,Y,Z=-1.6,1.75,2.0,2.5; p.box(X0,X1,-Y,Y,-.12,0,"mat","#a8743c",.01)
    for k in range(9): p.box(X0,X1,-Y+.44*k+.40,-Y+.44*k+.425,0,.004,"mat","#7f5428",0)
    n=np.linspace(-Y,Y,33); m=np.linspace(0,Z,2); c=np.stack([np.stack([rgb(["#8fd0c0","#a8dccc"][(j//2)%2])]) for j in range(32)],0).reshape(32,1,4).astype(F)
    A,B=np.meshgrid(n,m,indexing="ij"); p.sheet(np.stack([0*A+X0,A,B],-1),"mat",c,None,False,two=True)
    n=np.linspace(X0,X1,29); A,B=np.meshgrid(n,m,indexing="ij"); c=np.stack([np.stack([rgb(["#8fd0c0","#a8dccc"][(j//2)%2])]) for j in range(28)],0).reshape(28,1,4).astype(F)
    for s in (1,-1): p.sheet(np.stack([A,0*A+Y*s,B],-1),"mat",c,None,False,two=True)
    p.box(X0,X1,-Y,Y,Z,Z+.10,"mat","#f3e2c0",.01); p.box(X0,X0+.05,-Y,Y,0,.16,"verf",WIT,.01); [p.box(X0,X1,s*Y-.05*(s>0),s*Y+.05*(s<0),0,.16,"verf",WIT,.01) for s in (1,-1)]
    # A frame round what he looks through: bark, as he peeps through the hole in the stump.
    a=np.linspace(0,2*PI,41)[:-1]; ring=np.stack([0*a+X1+.10,2.02*np.cos(a)*(1+.03*np.sin(a*7)),1.22+1.32*np.sin(a)*(1+.03*np.sin(a*5))],1); p.pipe(ring,.26,"mat",HOUTD,12,True); wijd=ring.copy(); wijd[:,1]*=1.35; wijd[:,2]=1.22+(wijd[:,2]-1.22)*1.45; p.pipe(wijd,.55,"mat","#4a2c14",10,True)
    # Beds in a row at the back, a stove, a table, pictures, a lamp, a carpet, a mousetrap as a cupboard? no: a tin.
    for k in range(3): y=-1.35+.75*k-.0; p.box(-1.45,-.35,y-.28,y+.28,.10,.26,"verf",[ROZE,BLAUW,GEEL][k],.03); huid(p,lambda P,y=y: bol(P,(-.85,y,.28),(.62,.28,.11)),(-.85,y,.28),.8,24,10,"mat",["#fff4dc","#ffe0ea","#d8ecff"][k]); p.box(-1.5,-1.42,y-.30,y+.30,.05,.62,"verf",HOUTL,.03); huid(p,lambda P,y=y: bol(P,(-1.22,y,.36),(.15,.22,.08)),(-1.22,y,.36),.4,18,8,"mat",WIT)
    q=Part(); a=np.linspace(0,2*PI,33)[:-1]; q.plate(np.stack([.95*np.cos(a),1.25*np.sin(a)],1),(),0,.012,"mat",ROOD); q.plate(np.stack([.75*np.cos(a),1.02*np.sin(a)],1),(),.012,.008,"mat","#ffe0b0"); q.plate(np.stack([.45*np.cos(a),.66*np.sin(a)],1),(),.02,.008,"mat",ROOD); p.put(q,[(.55,0,0)])
    p.box(-1.5,-.95,1.05,1.75,0,.72,"glans","#3a3f4a",.05); p.box(-.96,-.93,1.18,1.62,.12,.42,"licht","#ff9a3a",.02); [p.lathe([(.12,0),(.12,.02),(.01,.025)],"glans",ZWART,18,(-1.22,1.25+.32*k,.72)) for k in range(2)]; p.cyl((-1.38,1.40,.72),(-1.38,1.40,2.5),.075,"glans","#4a5160",14); p.lathe([(.10,0),(.13,.12),(.10,.15)],"glans",ROOD,18,(-1.22,1.25,.745))
    for y,z,k in ((-1.0,1.55,0),(-.25,1.72,1),(.55,1.55,2)): p.box(X0+.01,X0+.05,y-.24,y+.24,z-.19,z+.19,"glans",GOUD,.02); p.box(X0+.05,X0+.055,y-.19,y+.19,z-.14,z+.14,"mat",["#bfe8ff","#ffe8a8","#ffd0dc"][k],0); huid(p,lambda P,y=y,z=z: bol(P,(X0+.06,y,z-.03),(.012,.08,.08)),(X0+.06,y,z-.03),.2,12,8,"mat","#a8a2ae"); [p.ball((X0+.065,y+.07*s,z+.06),.04,"mat","#a8a2ae",10,6) for s in (1,-1)]
    p.lathe([(.05,0),(.03,.06),(.03,.45),(.06,.5)],"verf",HOUTL,12,(1.05,1.45,0)); p.lathe([(.01,.5),(.38,.5),(.38,.55),(.01,.56)],"verf",HOUTL,28,(1.05,1.45,0)); q=Part(); q.lathe([(.16,0),(.16,.12),(.01,.13)],"mat","#ffd23c",20,turn=(0,1.72*PI)); p.put(q,[(1.05,1.45,.56)])
    p.cyl((0.2,0,2.5),(.2,0,2.12),.012,"glans",GOUD,6); p.lathe([(.05,2.14),(.24,1.96),(.26,1.94),(.05,2.10)],"mat",ROOD,24,(.2,0,0)); p.ball((.2,0,1.97),.085,"licht","#fff2c8",16,10)
    y=np.linspace(-1.9,1.9,25); g=[(-.2,q,2.38-.16*abs(S(q*PI/.95))) for q in y]; p.pipe(g,.010,"mat",WIT,5); [vlak(p,[(-.075,0),(.075,0),(0,-.16)],0,.01,"mat",[ROOD,GEEL,BLAUW,GROEN][k%4],NAARX,(-.2,q,2.37-.16*abs(S(q*PI/.95)))) for k,q in enumerate(y[1:-1:2])]; return p

# ---------------------------------------------------------------- the lever and what comes of it
@deel
def Hendelpaal():
    p=Part(); p.lathe([(.32,0),(.32,.07),(.26,.11)],"mat",STEEN,8*4); p.box(-.17,.17,-.15,.15,.08,.74,"verf","#4a5a78",.03); p.box(-.19,.19,-.17,.17,.70,.78,"glans",GOUD,.02); p.box(-.13,.13,-.03,.03,.77,.79,"mat",ZWART,0)
    for s in (1,-1): q=Part(); q.lathe([(.115,0),(.12,.02),(.10,.028)],"glans",GOUD,24); q.lathe([(.10,.016),(.01,.018)],"mat",WIT,24); p.put(q,[(0,.15*s,.46)],R=rotx(-PI/2*s)); a=.6*s; p.cyl((0,.172*s,.46),(.065*S(a),.172*s,.46+.065*C(a)),.010,"glans",ROOD,6); [p.ball((x,.155*s,z),.018,"glans",GOUD,8,5) for x in (-.13,.13) for z in (.14,.66)]
    p.ball((.172,0,.58),.035,"licht","#ff7a5a",12,8); p.ball((.172,0,.46),.035,"licht","#8af08a",12,8); return p
@deel
def Hendelarm():
    p=Part(); p.cyl((0,0,0),(0,0,.62),.030,"glans","#c8d0dc",14); p.lathe([(.055,0),(.06,.03),(.03,.06)],"glans",GOUD,18); p.ball((0,0,.70),.105,"glans",TINT(),24,16); p.lathe([(.05,.58),(.06,.61),(.04,.63)],"glans",GOUD,18); return p
@deel
def Reuzenhand():
    """The wrist at the origin, 3.6 high, the palm to +x."""
    p=Part(); vingers=[((.0,.62,1.95),(.02,.86,2.75),(.10,.98,3.25),.23),((.0,.24,2.10),(.0,.32,3.0),(.08,.36,3.55),.25),((.0,-.16,2.05),(.0,-.20,2.95),(.08,-.22,3.45),.24),((.0,-.52,1.85),(.02,-.68,2.55),(.10,-.76,2.95),.20)]
    f=lambda P: samen(.16,bol(P,(.0,.04,1.45),(.42,.78,.80)),staaf(P,(0,0,.9),(0,0,-.3),.46,.44),*[np.minimum(staaf(P,a,b,r,r*.95),staaf(P,b,c,r*.95,r*.85)) for a,b,c,r in vingers],np.minimum(staaf(P,(.06,.55,1.15),(.16,1.15,1.65),.27,.25),staaf(P,(.16,1.15,1.65),(.22,1.35,2.15),.25,.22)))
    # The skin from several places: every finger by itself.
    huid(p,lambda P: samen(.16,bol(P,(.0,.04,1.45),(.42,.78,.80)),staaf(P,(0,0,.9),(0,0,-.3),.46,.44)),(0,0,1.2),2.2,54,44,"mat",HUID)
    for a,b,c,r in vingers+[((.06,.50,1.12),(.16,1.15,1.65),(.22,1.35,2.15),.26)]:
        a,b,c=map(np.array,(a,b,c)); t=np.linspace(0,1,15)[:,None]; q=(1-t)**2*a+2*(1-t)*t*b+t**2*c; q=np.where(t<.5,a+(b-a)*t*2,b+(c-b)*(t*2-1)); 
        for _ in range(2): q[1:-1]=(q[:-2]+q[1:-1]*2+q[2:])/4
        p.pipe(q,r,"mat",HUID,18); p.ball(c,r*1.0,"mat",HUID,20,12); n=unit(c-b); huid(p,lambda P,c=c,r=r,n=n: bol(P,c+n*r*.35-np.array([r*.72,0,0]),(r*.32,r*.55,r*.62)),c+n*r*.35-np.array([r*.72,0,0]),r,16,10,"glans","#ffe0cc")
    for z,y0,y1 in ((1.62,-.55,.35),(1.30,-.50,.45)): boog(p,[(.40-.10*abs(t),y0+(y1-y0)*(t+1)/2,z+.10*t*t) for t in np.linspace(-1,1,9)],.018,"mat","#e89a78",6)
    p.lathe([(.50,.30),(.60,.36),(.62,.55),(.56,.66),(.50,.66)],"mat",BLAUW,30); p.lathe([(.50,-.4),(.58,-.35),(.58,.36)],"mat",ROOD,30); p.ball((.60,0,.48),.09,"glans",GOUD,14,9); return p
@deel
def Periscoop():
    p=Part(); p.lathe([(.36,-.3),(.36,.05),(.42,.08),(.42,.20),(.34,.24)],"verf",GEEL,28); p.lathe([(.25,.2),(.25,2.7)],"verf","#f2b81e",26); [p.lathe([(.27,z),(.285,z+.04),(.27,z+.08)],"glans","#4a5160",26) for z in (.9,1.7,2.5)]
    huid(p,lambda P: samen(.10,staaf(P,(0,0,2.7),(0,0,3.15),.26,.30),staaf(P,(0,0,3.20),(.42,0,3.20),.31,.33)),(.1,0,3.1),1.,40,28,"verf",GEEL); q=Part(); q.lathe([(.35,-.06),(.37,.02),(.35,.10),(.30,.10),(.30,.03)],"glans",GOUD,30); p.put(q,[(.70,0,3.20)],R=roty(PI/2)); oog(p,(.66,0,3.20),.30,(1,0,0),"#3a9ae0",.35)
    boog(p,[(.72,-.26,3.58),(.74,0,3.66),(.72,.26,3.58)],.05,"mat","#4a2c18",8); boog(p,[(-.05,0,3.48),(-.05,0,3.72)],.03,"glans","#4a5160",8); p.ball((-.05,0,3.76),.08,"licht","#ff6a5a",12,8); return p
@deel
def Duveldoos():
    p=Part(); p.box(-.70,.70,-.70,.70,.0,1.24,"verf","#7a4fd0",.04)
    for a in range(4): q=Part(); q.plate(sterrand(.34,.5),(),0,.02,"glans",GOUD); p.put(q,[(.705*C(a*PI/2),.705*S(a*PI/2),.64)],R=rotz(a*PI/2)@NAARX); [q2 for q2 in ()]; e=Part(); e.box(-.72,.72,-.03,.03,-.05,.05,"glans",GEEL,.01); [p.put(e,[(.70*C(a*PI/2),.70*S(a*PI/2),z)],R=rotz(a*PI/2+PI/2)) for z in (.08,1.18)]
    q=Part(); q.box(-1.40,0,-.70,.70,0,.07,"verf","#ff6fae",.03); p.put(q,[(-.70,0,1.24)],R=roty(1.25)); boog(p,[(.0,-.70,.7),(.0,-.92,.7),(.0,-.92,.46)],.035,"glans",GOUD,8); p.ball((0,-.92,.42),.07,"glans",ROOD,12,8); return p
@deel
def Duvelkop():
    """On his spring: 1.7 high, the foot at the origin."""
    p=Part(); a=np.linspace(0,10*PI,120); t=np.linspace(0,1,120); p.pipe(np.stack([(.30-.06*t)*np.cos(a),(.30-.06*t)*np.sin(a),.95*t],1),.030,"glans","#c8d0dc",8); huid(p,lambda P: samen(.04,bol(P,(0,0,1.30),(.40,.40,.38)),bol(P,(.06,.22,1.18),(.16,.13,.11)),bol(P,(.06,-.22,1.18),(.16,.13,.11))),(0,0,1.3),.8,40,28,"mat","#fff0dc"); p.ball((.42,0,1.28),.10,"glans",ROOD,16,10)
    p.lathe([(.24,.84),(.50,.90),(.52,.94),(.26,.99)],"mat",GEEL,12*3)
    for s in (1,-1):
        oog(p,(.33,.14*s,1.42),.085,(1,.35*s,.05),"#2f8fe8",.5); p.ball((.33,.26*s,1.22),.055,"mat","#ff9ab8",10,6); boog(p,[(.36,.08*s,1.545),(.33,.15*s,1.58),(.26,.22*s,1.54)],.022,"mat","#7a4fd0",7); f=lambda P: samen(.06,staaf(P,(-.02,.10*s,1.58),(-.04,.34*s,1.88),.17,.10),staaf(P,(-.04,.34*s,1.88),(.02,.60*s,1.70),.10,.03)); q=np.array([[-.02,.12*s,1.58],[-.03,.24*s,1.80],[-.02,.42*s,1.88],[.02,.58*s,1.74]]); [p.pipe(q[i:i+2],.13-.03*i,"mat",ROOD if s>0 else BLAUW,14) for i in range(3)]; [p.ball(q[i],.135-.03*i,"mat",ROOD if s>0 else BLAUW,14,9) for i in range(1,4)]; p.ball((.03,.62*s,1.68),.07,"glans",GOUD,12,8)
        boog(p,[(0,.24*s,1.02),(.12,.52*s,1.10),(.10,.62*s,1.32)],.05,"mat",GEEL,8); p.ball((.10,.63*s,1.38),.085,"mat",WIT,12,8)
    boog(p,[(.385-.04*abs(S(a)),.22*S(a),1.20-.10*C(a)) for a in np.linspace(-1.2,1.2,13)],.020,"glans",ROOD,7); return p

# ---------------------------------------------------------------- the well
@deel
def Put():
    p=Part(); r=np.random.default_rng(9)
    for rij in range(4):
        for k in range(12):
            a=(k+.5*(rij%2))*PI/6; q=Part(); s=r.uniform(.94,1.03); huid(q,lambda P: bol(P,(0,0,0),(.17,.27*s,.125))-.0,(0,0,0),.5,18,10,"mat",[STEEN,STEENL,"#a8a096","#c8bca6"][int(r.integers(4))]); p.put(q,[(.95*C(a),.95*S(a),.10+.215*rij)],R=rotz(a)@rotx(r.uniform(-.06,.06)))
    p.lathe([(.80,-.02),(.80,.82)],"mat","#6a645e",30); p.lathe([(1.12,.84),(1.14,.90),(1.10,.95),(.80,.95),(.77,.90),(.79,.84)],"mat",STEENL,36); p.lathe([(.80,.50),(.40,.502),(.01,.502)],"glans","#2a5a7a",30); a=np.linspace(0,2*PI,25)[:-1]; p.pipe(np.stack([.45*np.cos(a),.45*np.sin(a),.51+0*a],1),.008,"glans","#8ad0ea",5,True)
    for s in (1,-1): p.box(-.07,.07,1.0*s-.07,1.0*s+.07,.0,2.35,"mat",HOUT,.02); boog(p,[(0,1.0*s,1.75),(.0,.72*s,2.15)],.04,"mat",HOUTD,7)
    p.cyl((0,-1.06,2.22),(0,1.06,2.22),.075,"mat",HOUTL,16); a=np.linspace(0,14*PI,90); p.pipe(np.stack([.095*np.cos(a),np.linspace(-.26,.26,90),2.22+.095*np.sin(a)],1),.022,"mat","#e8c98a",6); boog(p,[(0,1.10,2.22),(0,1.18,2.22),(.18,1.18,2.10),(.18,1.30,2.10)],.025,"glans","#4a5160",7)
    for s in (1,-1):
        for i in range(4):
            for j in range(9): q=Part(); q.box(-.145,.145,-.15,.15,0,.03,"mat",["#e0584a","#d24a3e","#ec6a58"][(i*2+j*3)%3],.012); x=.10+.20*i; p.put(q,[(s*x,-1.18+.295*j+.14*(i%2)-.07,2.92-.62*x)],R=roty(s*.56))
    p.box(-.05,.05,-1.32,1.32,2.93,3.0,"mat",HOUTD,.02); [p.box(-.72,.72,.99*s-.03,.99*s+.03,2.34,2.42,"mat",HOUTD,.01) for s in (1,-1)]
    for k in range(9): a=k*.72+.2; bloempje(p,(1.22*C(a),1.22*S(a),.16),.045,[ROZE,WIT,"#8a9aff"][k%3]); p.cyl((1.22*C(a),1.22*S(a),-.03),(1.22*C(a),1.22*S(a),.16),.010,"mat",GROEN,5)
    return p
@deel
def Emmer():
    p=Part(); p.lathe([(.15,0),(.215,.30),(.225,.31),(.205,.31),(.145,.02),(.01,.02)],"mat",HOUTL,28); [p.lathe([(q,z),(q+.012,z+.02),(q+.006,z+.045)],"glans","#4a5160",28) for q,z in ((.165,.05),(.202,.22))]; p.lathe([(.198,.27),(.01,.272)],"glans","#6ac0ea",24); boog(p,[(0,.22*C(a),.29+.26*S(a)) for a in np.linspace(0,PI,13)],.012,"glans","#4a5160",6); return p

# ---------------------------------------------------------------- the hollow tree
@deel
def HolleBoom():
    """An old trunk of 5.4 m; the hole looks along +x at 2.62 high."""
    p=Part(); a=np.arange(72)/72*2*PI; z=np.concatenate([np.linspace(0,.6,7),np.linspace(.9,4.6,20)]); r=.62+.55*np.exp(-z*3.4)-.035*z+.05*np.sin(z*2.3); W=np.maximum(0,np.sin(a*5+.4))[None]*np.exp(-z*2.6)[:,None]*.55; H=np.hypot(((a+PI)%(2*PI)-PI)[None]*.62,(z[:,None]-2.62)*.9); R=r[:,None]*(1+.05*np.sin(a*9+z[:,None]*.6)+.03*np.sin(a*19-z[:,None]))+W+.10*np.exp(-((H-.44)/.12)**2)-.16*np.clip(1-H/.42,0,1)**.5
    c=np.empty((len(z)-1,72,4),F)
    for i in range(len(z)-1):
        for j in range(72): c[i,j]=rgb("#5a3a20" if math.sin(a[j]*9+z[i]*.6)<-.5 else (MOS if math.sin(a[j]*2+2.)+.4*math.sin(z[i]*3)>1.05 else ["#8a5c34","#946640"][(j//2+i)%2]))
    p.sheet(np.stack([R*np.cos(a)+.10*np.sin(z*.8)[:,None],R*np.sin(a),np.broadcast_to(z[:,None],R.shape)],-1),"mat",c,None,True,False,True,flip=False)
    q=Part(); b=np.linspace(0,2*PI,33)[:-1]; q.plate(np.stack([.34*np.cos(b),.37*np.sin(b)],1),(),0,.02,"mat","#1a0e06"); p.put(q,[(.50,0,2.62)],R=NAARX); p.pipe(np.stack([.60+0*b,.38*np.cos(b),2.62+.41*np.sin(b)],1),.065,"mat","#a87a4a",10,True)
    # Broken off at the top, with two arms and new leaves; a perch before the hole.
    p.lathe([(.50,4.55),(.52,4.75),(.40,5.0),(.30,4.8),(.01,4.6)],"mat","#c89a62",9*3,(.05,0,0)); G=["#4a9a3a","#6cc052","#5cb046"]; rr=np.random.default_rng(12)
    for pts,r0 in (([(0,.45,3.5),(-.1,1.1,4.0),(.1,1.6,4.7),(.0,1.9,5.1)],.17),([(-.1,-.45,3.9),(-.2,-1.0,4.5),(-.05,-1.25,5.2)],.15),([(-.4,0,4.2),(-1.0,.1,4.9),(-1.2,.0,5.5)],.13)):
        for i in range(len(pts)-1): p.cyl(pts[i],pts[i+1],r0*(1-.22*i),"mat","#8a5c34",12,r0*(1-.22*(i+1))); p.ball(pts[i+1],r0*(1-.22*(i+1)),"mat","#8a5c34",12,8)
        e=np.array(pts[-1]); 
        for i in range(150): d=unit(rr.normal(size=3)); o=e+d*np.array([.75,.75,.55])*rr.uniform(.55,1.); s=.15+.06*rr.random(); q=Part(); q.plate([(0,0),(.5*s,.40*s),(s*1.1,.34*s),(1.6*s,0),(s*1.1,-.34*s),(.5*s,-.40*s)],(),-.004,.008,"mat",G[i%3]); p.put(q,[o],R=along((0,0,0),unit(d+rr.normal(size=3)*.6+np.array([0,0,.4])))@rotz(rr.uniform(0,6.28)))
        huid(p,lambda P,e=e: bol(P,e,(.62,.62,.44)),e,.9,18,12,"mat","#3f8a34")
    boog(p,[(.55,-.05,2.12),(.95,.02,2.22),(1.45,.10,2.20)],.055,"mat","#8a5c34",9)
    for x,y,h,q in ((.75,-.62,.30,.16),(.95,-.42,.20,.11),(-.55,.85,.26,.14)): paddo(p,(x,y,0),h,q,ROOD)
    return p

# ---------------------------------------------------------------- under the cross of shells
def schelp(p,at,r,yaw,col,kant=False):
    q=Part(); n=9; a=np.linspace(-1.15,1.15,n*4+1); t=np.linspace(.12,1,9); T,A=np.meshgrid(t,a,indexing="ij"); R=T*(1+.05*np.cos(A*n*2.7)); Z=.34*np.sin(np.clip(T*2.5,0,PI))*.8+.05*np.cos(A*n*2.7)*T; q.sheet(np.stack([R*np.cos(A),R*np.sin(A),Z],-1)*r,"glans",col,None,True,two=True); q.ball((.10*r,0,.05*r),.13*r,"glans",col,10,6); p.put(q,[at],R=rotz(yaw)@(roty(-.2)))
@deel
def Schelpkruis():
    p=Part(); K=["#ffb8a0","#fff0dc","#ffd08a","#ffc0d4","#e8d8ff"]
    for arm in range(2):
        for k in range(-4,5):
            d=.165*k; a=PI/4+arm*PI/2; 
            if arm and k==0: continue
            schelp(p,(d*C(a),d*S(a),.0),.095+.012*((k*k+arm)%3),a+k*1.9,K[(k+arm*2)%5])
    return p
@deel
def Kuil():
    """A round hole with its sand round it, radius 1."""
    p=Part(); w=ruw(41,5,.04,(3.,6.)); a=np.arange(48)/48*2*PI; r=np.array([1.35,1.20,1.05,.90,.76,.68,.60,.01]); z=np.array([-.03,.05,.13,.16,.10,.02,.012,.012]); D=np.stack([np.cos(a),np.sin(a),0*a],1); R=r[:,None]*(1+.05*np.sin(a*5+1)+.03*np.sin(a*11))[None]; P=np.stack([R*np.cos(a),R*np.sin(a),z[:,None]+w(np.stack([R*np.cos(a),R*np.sin(a),0*R],-1))*(z[:,None]>.04)],-1)
    c=np.stack([np.broadcast_to(rgb(k),(48,4)) for k in ("#e8d2a0","#f0dcae","#f0dcae","#e2c890","#b8965c","#5a4226","#4a3418")],0).astype(F); p.sheet(P,"mat",c,None,True,False,True,flip=False); return p
@deel
def Schatkist():
    p=Part(); p.box(-.36,.36,-.52,.52,0,.60,"mat","#a8642e",.02)
    for z in (.12,.30,.48): p.box(-.363,.363,-.523,.523,z-.006,z+.006,"mat",HOUTD,0)
    for y in (-.36,.36): p.box(-.38,.38,y-.05,y+.05,-.01,.60,"glans",GOUD,.012)
    p.box(-.38,.38,-.54,.54,.56,.62,"glans",GOUD,.012); p.box(.36,.42,-.10,.10,.36,.58,"glans",GOUD,.02); p.ball((.425,0,.49),.024,"glans",ZWART,10,6); [boog(p,[(.10,.55*s,.36),(.10,.62*s,.30),(-.10,.62*s,.30),(-.10,.55*s,.36)],.022,"glans","#4a5160",7) for s in (1,-1)]
    huid(p,lambda P: bol(P,(0,0,.53),(.31,.47,.12)),(0,0,.53),.7,30,12,"glans","#ffc83c"); r=np.random.default_rng(1)
    for i in range(42): x,y=r.uniform(-.27,.27),r.uniform(-.42,.42); q=Part(); q.lathe([(.01,-.008),(.052,-.008),(.056,0),(.052,.008),(.01,.008)],"glans",["#ffd85a","#ffc02c"][i%2],14); p.put(q,[(x,y,.545+.11*math.sqrt(max(0,1-(x/.31)**2-(y/.47)**2)))],R=rotz(r.uniform(0,6))@rotx(r.uniform(-.6,.6)))
    for i,(x,y,c) in enumerate(((.12,.18,"#ff5a7a"),(-.08,-.2,"#5ad0ff"),(.05,-.02,"#8af08a"),(-.12,.28,"#c88aff"),(.15,-.30,"#ff9a4a"))): p.ball((x,y,.655),.042,"licht",c,8,5)
    return p
@deel
def Deksel():
    """The hinge at the origin; shut it lies along +x."""
    p=Part(); a=np.linspace(0,PI,15); u=[(.36+.38*C(t),.02+.25*S(t)) for t in a]; q=Part(); q.plate(u,(),-.52,1.04,"mat","#a8642e"); R=np.array([[1,0,0],[0,0,-1.],[0,1,0]]); p.put(q,[(0,0,0)],R=R)
    for y in (-.36,.36,-.52,.52): q=Part(); w=.05 if abs(y)<.5 else .025; q.plate([(.36+.40*C(t),.0+.29*S(t)) for t in a],(),-w,2*w,"glans",GOUD); p.put(q,[(0,y,0)],R=R)
    p.box(-.03,.76,-.54,.54,-.01,.035,"glans",GOUD,.01); p.box(.72,.79,-.09,.09,-.10,.08,"glans",GOUD,.02); return p
@deel
def Kroon():
    p=Part(); n=6; a=np.arange(n*8)/(n*8)*2*PI; top=.105+.075*np.abs(np.cos(a*n/2))**2.2; k=np.linspace(0,1,5); R=.165+.022*k; P=np.stack([R[:,None]*np.cos(a),R[:,None]*np.sin(a),k[:,None]*top[None]],-1); p.sheet(P,"glans",GOUD,None,True,False,True,two=True); b=np.linspace(0,2*PI,33)[:-1]; p.pipe(np.stack([.168*np.cos(b),.168*np.sin(b),0*b+.012],1),.017,"glans","#ffd85a",8,True)
    for i in range(n): t=i*2*PI/n; p.ball((.19*C(t),.19*S(t),.188),.021,"glans",WIT,12,8); t+=PI/n; p.ball((.178*C(t),.178*S(t),.055),.022,"licht",["#ff5a7a","#5ad0ff","#8af08a"][i%3],10,6)
    huid(p,lambda P: bol(P,(0,0,.05),(.155,.155,.09)),(0,0,.05),.3,24,10,"mat","#d8283c"); return p

if __name__=="__main__": go(parts,dict(Rotsdeur="#46b45a",Kabouter="#3f8fe0",Puntmuts="#e8463c",Paddenstoel="#e8463c",Dwaallicht="#a8ffd8",Pluis="#9a5ad2",Geest="#4a9af0",Steen="#5ad0ff",SteenZingt="#5ad0ff",Sokkel="#e6d8c0",Voetstap="#9a5ad2",Ogen="#ffd23c",Hendelarm="#e8463c"))
