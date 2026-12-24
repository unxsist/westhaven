"""The things of the first six stories of the hidden director (IslandRegieEerst.cpp says where each has its origin). See basis.py."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from basis import *
parts={}
def deel(f): parts[f.__name__]=f; return f
S,C=math.sin,math.cos

# ---------------------------------------------------------------- the little ship
@deel
def Schotel():
    p=Part()
    # A belly like a sweet, a rim with lamps, and a cockpit without a roof: the pilot stands in it.
    p.lathe([(.01,.12),(.7,.13),(1.3,.28),(1.95,.62),(2.42,.92)],"verf","#e8eef6",56); p.lathe([(2.42,.92),(2.62,1.02),(2.68,1.14),(2.6,1.26),(2.4,1.33)],"verf","#ff6fae",56); p.lathe([(2.4,1.33),(1.9,1.47),(1.45,1.55),(1.2,1.62)],"verf","#e8eef6",56)
    p.lathe([(1.2,1.62),(1.24,1.74),(1.14,1.82),(1.02,1.76),(.98,1.6)],"mat","#7a4fd0",40); p.lathe([(.98,1.6),(.94,1.05),(.01,1.02)],"mat","#5a3aa8",32)
    for k in range(16):
        a=k*PI/8+PI/16; p.ball((2.58*C(a),2.58*S(a),1.15),.125,"licht",["#fff2a8","#a8f0ff"][k%2],12,8)
    for k in range(3):
        a=PI/2+k*2*PI/3; q=(1.35*C(a),1.35*S(a)); p.cyl((q[0],q[1],.42),(q[0]*1.28,q[1]*1.28,.05),.075,"verf","#9aa6b8",10); p.ball((q[0]*1.28,q[1]*1.28,.06),.17,"glans","#ffb02e",14,8)
    for x,y in ((.15,1.62),(.15,-1.62),(-.9,1.45),(-.9,-1.45)): p.lathe([(.01,0),(.36,.01),(.42,.07),(.36,.15),(.01,.17)],"mat",ROOD if x>0 else BLAUW,22,(x,y,1.44))
    for x,y,z in ((-2.1,0,1.22),(1.5,0,1.5),(-.3,-2.05,1.06)): p.lathe([(.22,0),(.22,.07),(.15,.08),(.14,.02),(.01,.01)],"glans","#4a5160",18,(x,y,z))
    p.lathe([(.62,.10),(.8,.04),(.98,.12)],"licht","#9ff2ff",32); return p
@deel
def Vin():
    p=Part(); u=np.array([(-.02,0),(.30,.02),(.28,.35),(.02,.86),(-.22,1.06),(-.42,1.0),(-.34,.62),(-.30,.20)])[::-1]
    for i,(a,w) in enumerate(((1.,.10),)):
        q=Part(); q.plate(u,(),w/2,w,"verf",TINT()); p.put(q,[(0,0,0)],R=rotx(PI/2))
    boog(p,[(x,0,z) for x,z in [(.29,.04),(.27,.35),(.02,.86),(-.22,1.06),(-.42,1.)]],.055,"glans",WIT); boog(p,[(-.42,0,1.),(-.34,0,.62),(-.30,0,.2),(-.04,0,0.)],.055,"glans",WIT)
    for s in (1,-1): p.lathe([(.01,0),(.16,.0),(.16,.03),(.01,.04)],"licht","#fff2a8",20); 
    q=Part(); q.plate(sterrand(.17,.5),(),0,.02,"glans",GEEL); p.put(q,[(-.08,.062,.52)],R=rotx(-PI/2)); p.put(q,[(-.08,-.062,.52)],R=rotx(PI/2)); return p
@deel
def Zwaailamp():
    p=Part(); p.lathe([(.01,0),(.26,.0),(.28,.05),(.24,.12),(.13,.15),(.11,.34)],"glans","#5a6374",24); p.lathe([(.11,.34),(.24,.38),(.27,.46),(.22,.5)],"glans",GOUD,24)
    huid(p,lambda P: bol(P,(0,0,.74),(.27,.27,.31)),(0,0,.74),.5,24,14,"licht",TINT()); p.lathe([(.20,.98),(.12,1.04),(.05,1.10),(.01,1.16)],"glans",GOUD,20)
    for k in range(4): a=k*PI/2; boog(p,[(.27*C(a)*S(t),.27*S(a)*S(t),.74-.31*C(t)) for t in np.linspace(.35,2.7,9)],.018,"glans",GOUD,6)
    return p
@deel
def Tandwiel():
    p=Part(); a=np.arange(48)/48*2*PI; r=np.where((np.arange(48)//2)%4<2,.46,.36); q=Part(); q.plate(np.stack([r*np.cos(a),r*np.sin(a)],1),[np.stack([.15*np.cos(a[::3]),.15*np.sin(a[::3])],1)],.11,.22,"verf",TINT())
    q.lathe([(.15,-.12),(.22,-.15),(.25,-.11)],"glans",GOUD,24); q.lathe([(.25,.11),(.22,.15),(.15,.12)],"glans",GOUD,24)
    for k in range(6): b=k*PI/3; q.lathe([(.05,.11),(.05,.135),(.01,.14)],"glans",WIT,12,(.31*C(b),.31*S(b),0))
    q.ball((0,0,0),.13,"licht","#d8fbff",16,10); p.put(q,[(0,0,.46)],R=rotx(PI/2)); return p
@deel
def Piloot():
    p=Part(); GRN,LICHT="#7fdc5a","#c8f79a"
    f=lambda P: samen(.10,bol(P,(0,0,.88),(.33,.36,.34)),staaf(P,(0,0,.62),(0,0,.42),.13,.2)); buik=lambda P: samen(.05,staaf(P,(0,0,.52),(0,0,.25),.19,.24),staaf(P,(0,.13,.2),(.02,.15,.04),.10,.10),staaf(P,(0,-.13,.2),(.02,-.15,.04),.10,.10))
    huid(p,f,(0,0,.85),.8,36,26,"glans",meng([(None,GRN),(lambda P:(P[...,0]>.16)&(P[...,2]<.80)&(P[...,2]>.6),LICHT)])); huid(p,buik,(0,0,.3),.7,36,24,"mat",meng([(None,"#ff8a2a"),(lambda P:P[...,2]<.12,"#7a4fd0"),(lambda P:np.abs(P[...,2]-.36)<.035,"#7a4fd0")]))
    for s in (1,-1):
        oog(p,(.24,.145*s,.95),.135,(1,.28*s,.12),"#7a4fd0"); boog(p,[(.02,.10*s,1.18),(.03,.15*s,1.30),(.05,.21*s,1.38)],.018,"glans",GRN); p.ball((.055,.225*s,1.41),.058,"licht","#fff2a8",14,8)
        boog(p,[(0,.18*s,.50),(.05,.33*s,.52 if s<0 else .62),(.10,.37*s,.44 if s<0 else .84)],.055,"mat","#ff8a2a"); p.ball((.11,.375*s,.40 if s<0 else .9),.075,"glans",GRN,12,8); p.ball((.27,.25*s,.80),.05,"mat","#ff9ab8",10,6)
    boog(p,[(.325*C(a)+.0,.26*S(a),.80-.055*C(a*2.6)) for a in np.linspace(-.42,.42,9)],.018,"glans","#2a5a1a"); q=Part(); q.plate(sterrand(.075,.5),(),0,.02,"glans",GEEL); p.put(q,[(.225,0,.46)],R=roty(PI/2)); return p
@deel
def Maan():
    """Radius 1; she looks along +x."""
    p=Part(); r=np.random.default_rng(5); G=unit(r.normal(size=(46,3))); G=G[(G[:,0]<.55)]; R0=r.uniform(.07,.24,len(G))
    def hoog(D):
        h=np.zeros(D.shape[:-1])
        for g,q in zip(G,R0): d=np.arccos(np.clip(D@g,-1,1))/q; h+=np.where(d<1.25,(-.05*np.clip(1-d**4,0,1)+.022*np.exp(-((d-1.02)/.14)**2))*q*3.2,0)
        return h
    n,m=112,72; u=np.arange(n)/n*2*PI; v=np.linspace(-PI/2,PI/2,m+1); V,U=np.meshgrid(v,u,indexing="ij"); D=np.stack([np.cos(V)*np.cos(U),np.cos(V)*np.sin(U),np.sin(V)],-1); h=hoog(D); P=D*(1+h)[...,None]
    e=h[:-1]; k=np.clip((e+.02)/.05,0,1)[...,None]; col=(np.array([.93,.83,.55,1])*(1-k)+np.array([1.,.96,.80,1])*k).astype(F); p.sheet(P,"licht",col,None,True,False,True,flip=True)
    for s in (1,-1):
        oog(p,unit(np.array([1,.30*s,.20]))*.965,.155,(1,.26*s,.16),"#4a78c8",.5); q=unit(np.array([1,.52*s,-.10])); z=Part(); z.ball((0,0,0),1.,"mat","#ff9fb4",18,8); p.put(z,[q*.985],scale=np.array([[.125,.10,.03]]),R=along((0,0,0),q))
        boog(p,[unit(np.array([1,(.30+t)*s,.44-.5*t*t]))*1.0 for t in np.linspace(-.12,.12,7)],.018,"glans","#b98a3a")
    boog(p,[unit(np.array([1,t,-.20-.13*C(t*4.6)]))*1.004 for t in np.linspace(-.33,.33,15)],.020,"glans","#8a4a3a"); huid(p,lambda P: bol(P,unit(np.array([1,0,.03]))*.99,(.10,.075,.07)),unit(np.array([1,0,.03]))*.99,.2,16,10,"licht","#ffeeb8"); return p
@deel
def Straal():
    p=Part(); n=20
    for r0,r1,al in ((.55,1.05,.30),(.22,.42,.55)):
        z=np.array([0,.5,2,5,9,14.]); A=np.array([1,1,.8,.45,.18,0])*al; a=np.arange(n)/n*2*PI; rr=r0+(r1-r0)*z/14.; P=np.stack([rr[:,None]*np.cos(a),rr[:,None]*np.sin(a),np.broadcast_to(z[:,None],(6,n))],-1)
        col=np.ones((5,n,4),F); col[...,3]=((A[:-1]+A[1:])/2)[:,None]; p.sheet(P,"straal",col,None,True,False,True,flip=True)
    return p
@deel
def Wolkje():
    p=Part(); B=[((0,0,0),.34),((.24,.08,.06),.24),((-.22,.12,.02),.25),((.02,-.24,.04),.25),((.04,.1,.24),.25),((-.1,-.1,-.18),.24)]; huid(p,lambda P: samen(.10,*[bol(P,c,r) for c,r in B]),(0,0,0),.8,26,16,"mat",TINT()); return p

# ---------------------------------------------------------------- the ducks
def eendvorm(P): return samen(1.5,bol(P,(-.9,0,2.3),(4.4,3.4,2.75)),staaf(P,(-3.9,0,3.3),(-5.5,0,5.0),1.5,.35),staaf(P,(1.7,0,3.6),(2.4,0,6.6),1.75,1.5),bol(P,(2.6,0,7.1),(2.15,2.05,2.05)))
@deel
def Eend():
    p=Part(); GL,DR="#ffd21f","#ffb800"
    huid(p,eendvorm,(1.0,0,4.3),12.,128,92,"glans",GL)
    for s in (1,-1):
        # A wing that lies against her side, three feathers at its end.
        f=lambda P: samen(.5,bol(P,(-1.3,3.12*s,3.0),(2.1,.62,1.25)),staaf(P,(-2.6,3.12*s,3.3),(-4.25,2.95*s,4.2),.55,.18),staaf(P,(-2.6,3.12*s,2.9),(-4.4,2.95*s,3.4),.5,.18),staaf(P,(-2.4,3.1*s,2.5),(-4.1,2.85*s,2.6),.45,.16)); huid(p,f,(-1.6,3.1*s,3.0),4.5,56,30,"glans",DR)
        oog(p,(4.05,1.25*s,7.75),.62,(1,.72*s,.12),"#3a2a1a",.5); q=unit(np.array([1.,1.05*s,-.22])); z=Part(); z.ball((0,0,0),1.,"mat","#ff9a6a",18,8); p.put(z,[(2.6+q[0]*1.94,q[1]*1.9,7.1+q[2]*1.95)],scale=np.array([[.42,.42,.10]]),R=along((0,0,0),q))
        boog(p,[(4.05+.12*C(t),(1.2+.55*S(t))*s,8.62+.10*C(t*2)) for t in np.linspace(-.8,.8,7)],.055,"glans","#7a4a10")
    boven=lambda P: samen(.3,bol(P,(4.9,0,7.02),(1.35,1.15,.30)),bol(P,(4.55,0,7.25),(.8,.72,.42))); onder=lambda P: bol(P,(4.75,0,6.62),(1.05,.88,.26))
    huid(p,boven,(4.8,0,7.05),2.2,44,22,"glans","#ff8420"); huid(p,onder,(4.7,0,6.62),2.,36,16,"glans","#f06a10"); 
    for s in (1,-1): p.ball((5.35,.28*s,7.30),.075,"mat","#7a3408",8,6)
    # A red collar with a golden bell, and a ring at the front for the rope.
    a=np.linspace(0,2*PI,49)[:-1]; p.pipe(np.stack([2.05+1.86*np.cos(a)*.96,1.80*np.sin(a),5.05+.42*np.cos(a)],1),.21,"mat",ROOD,12,True); p.ball((4.05,0,4.95),.42,"glans",GOUD,24,14); boog(p,[(4.42,-.2,4.86),(4.47,0,4.84),(4.42,.2,4.86)],.035,"glans","#6a4408")
    b=np.linspace(0,2*PI,25)[:-1]; p.pipe(np.stack([3.72+.36*np.cos(b),0*b,2.35+.36*np.sin(b)],1),.075,"glans","#c9ced8",8,True); return p
@deel
def Kuiken():
    p=Part(); f=lambda P: samen(.14,bol(P,(-.04,0,.30),(.36,.30,.27)),bol(P,(.14,0,.70),(.245,.25,.235)),staaf(P,(-.3,0,.38),(-.46,0,.55),.12,.04)); huid(p,f,(.05,0,.45),1.,44,30,"mat","#ffdf4a")
    for s in (1,-1):
        huid(p,lambda P: samen(.06,bol(P,(-.06,.27*s,.34),(.19,.07,.12)),staaf(P,(-.18,.27*s,.36),(-.33,.25*s,.45),.05,.02)),(-.08,.27*s,.34),.5,24,12,"mat","#ffc92e"); oog(p,(.315,.13*s,.76),.066,(1,.6*s,.1),"#2a1a10",.5); z=Part(); z.ball((0,0,0),1.,"mat","#ffab7a",10,6); q=unit(np.array([1.,.95*s,-.3])); p.put(z,[(.14+q[0]*.235,q[1]*.24,.70+q[2]*.225)],scale=np.array([[.05,.05,.015]]),R=along((0,0,0),q))
        f2=lambda P: bol(P,(.06,.12*s,.03),(.14,.09,.03)); huid(p,f2,(.06,.12*s,.03),.3,16,8,"glans","#ff8420")
    huid(p,lambda P: bol(P,(.42,0,.70),(.13,.115,.035)),(.42,0,.70),.3,20,10,"glans","#ff8420"); huid(p,lambda P: bol(P,(.40,0,.66),(.10,.085,.028)),(.40,0,.66),.3,18,8,"glans","#f06a10")
    for k,(x,y) in enumerate(((.0,.0),(.03,.05),(-.04,-.04))): boog(p,[(.10+x,y,.92),(.05+x*1.5,y*1.7,1.0),(-.02+x*2,y*2.4,1.03)],.014,"mat","#ffc92e",6)
    return p
@deel
def Touw():
    p=Part(); t=np.linspace(0,1,13); 
    for k in range(3): a=k*2*PI/3+t*2*PI*2; p.pipe(np.stack([t,.035*np.cos(a),.035*np.sin(a)],1),.042,"mat",["#e8c98a","#d9b46a","#f2dcaa"][k],8,False,False)
    return p
@deel
def Greep():
    p=Part(); p.lathe([(.01,-.56),(.075,-.55),(.085,-.42),(.062,-.18),(.075,0),(.062,.18),(.085,.42),(.075,.55),(.01,.56)],"verf",ROOD,18); q=p.moved((0,0,0),0.,1.,rotx(PI/2)); a=np.linspace(0,2*PI,17)[:-1]
    q.pipe(np.stack([.0+.085*np.cos(a),0*a,.085*np.sin(a)],1),.035,"mat","#e8c98a",8,True); return q
@deel
def Druppel():
    p=Part(); huid(p,lambda P: samen(.10,bol(P,(0,0,-.05),.17),staaf(P,(0,0,.02),(0,0,.26),.10,.01)),(0,0,-.04),.6,18,14,"water",TINT()); return p

# ---------------------------------------------------------------- the market by night
@deel
def Kraam():
    p=Part(); HOUT,DONK="#c98a4a","#9a6230"
    for k in range(5): p.box(.72,1.12,-1.32,1.32,.06+k*.185,.06+k*.185+.17,"verf",[HOUT,"#d49a5a",HOUT,"#bd7f40",HOUT][k],.02)
    p.box(.60,1.28,-1.42,1.42,.99,1.06,"verf","#e8b878",.025)
    for y in (-1.3,1.3):
        for x,h in ((.95,2.28),(-1.0,2.62)): p.cyl((x,y,0),(x,y,h),.055,"verf",DONK,12); p.ball((x,y,h+.03),.085,"glans",GOUD,12,8)
    p.box(-1.08,-1.0,-1.3,1.3,.1,2.3,"mat","#f5e2c0",.01); p.box(-1.0,.7,-1.34,-1.28,.1,.95,"mat","#f5e2c0",.01); p.box(-1.0,.7,1.28,1.34,.1,.95,"mat","#f5e2c0",.01)
    # The awning: nine lanes, a wave in it, and a scalloped edge.
    n=9
    for k in range(n):
        y0,y1=-1.62+3.24*k/n,-1.62+3.24*(k+1)/n; col=TINT() if k%2==0 else rgb("#fff6e6"); u=np.linspace(0,1,9); w=np.linspace(0,1,5); U,W=np.meshgrid(u,w,indexing="ij"); P=np.stack([-1.22+2.75*U,y0+(y1-y0)*W,2.78-.52*U-.10*np.sin(PI*U)+.035*np.sin(PI*W)],-1); p.sheet(P,"mat",col,None,True,flip=False,two=True)
        a=np.linspace(0,PI,9); ym=(y0+y1)/2; rr=(y1-y0)/2; R=np.concatenate([[(y0,.0),(y1,.0)],np.stack([ym+rr*np.cos(a),-.15-rr*.8*np.sin(a)],1)[:]]); q=Part(); q.plate(R,(),0,.012,"mat",col); p.put(q,[(1.53,0,2.26)],R=np.array([[0,0,1.],[1,0,0],[0,1,0]]))
    for y in np.linspace(-1.2,1.2,7): p.ball((1.5,y,2.02),.05,"licht",["#ffe08a","#ff9ac0","#a0e8ff"][int((y+1.2)/.4)%3],10,6)
    q=Part(); q.plate(sterrand(.24,.5),(),.02,.04,"glans",GOUD); p.put(q,[(1.14,0,.52)],R=np.array([[0,0,1.],[1,0,0],[0,1,0]])); return p
@deel
def Lampion():
    p=Part(); z=np.linspace(0,1,23); r=np.sin(PI*(.10+.80*z))*.36+.022*np.cos(z*22*PI); p.lathe(np.stack([r,.10+.58*z],1),"licht",TINT(),32); p.lathe([(.12,.03),(.14,.03),(.14,.11),(.10,.115)],"glans",GOUD,20); p.lathe([(.10,.665),(.14,.67),(.14,.75),(.12,.75),(.01,.755)],"glans",GOUD,20)
    b=np.linspace(0,PI,9); p.pipe(np.stack([.09*np.cos(b),0*b,.75+.11*np.sin(b)],1),.012,"glans",GOUD,6); 
    for k in range(6): a=k*PI/3; p.cyl((.05*C(a),.05*S(a),.04),(.07*C(a),.07*S(a),-.17),.012,"mat",ROOD,6)
    return p
@deel
def Paal():
    p=Part(); n=16; t=np.linspace(0,1,27); a=np.arange(n)/n*2*PI; P=np.stack([np.stack([.075*np.cos(a),.075*np.sin(a),np.full(n,3.75*q)],-1) for q in t]); k=((np.arange(26)[:,None]+np.arange(n)[None]*8/n/2).astype(int)//2)%2==0; col=np.where(k[...,None],rgb(ROOD),rgb(WIT)).astype(F); p.sheet(P,"verf",col,None,True,False,True,flip=True)
    p.lathe([(.01,0),(.22,.0),(.22,.07),(.12,.12),(.09,.16)],"glans",GOUD,20); p.ball((0,0,3.85),.14,"glans",GOUD,18,12); return p
@deel
def Trom():
    p=Part(); p.lathe([(.58,.0),(.70,.25),(.75,.7),(.70,1.12),(.60,1.34)],"verf",ROOD,40); 
    for z in (.06,1.29): a=np.linspace(0,2*PI,41)[:-1]; p.pipe(np.stack([.64*np.cos(a),.64*np.sin(a),0*a+z],1),.055,"glans",GOUD,8,True)
    p.lathe([(.61,1.335),(.4,1.37),(.01,1.385)],"mat","#fbf1d8",40); n=12
    for k in range(n): a0,a1=k*2*PI/n,(k+.5)*2*PI/n; a2=(k+1)*2*PI/n; boog(p,[(.66*C(a0),.66*S(a0),.12),(.785*C((a0+a1)/2),.785*S((a0+a1)/2),.68),(.67*C(a1),.67*S(a1),1.24)],.018,"mat",WIT,6); boog(p,[(.67*C(a1),.67*S(a1),1.24),(.785*C((a2+a1)/2),.785*S((a2+a1)/2),.68),(.66*C(a2),.66*S(a2),.12)],.018,"mat",WIT,6)
    q=Part(); q.plate(sterrand(.3,.5),(),0,.02,"glans",GEEL); p.put(q,[(0,0,1.40)]); return p
@deel
def Ketel():
    p=Part(); p.box(-.3,.3,-.42,.42,0,.09,"verf",ROOD,.02); p.box(-.3,.3,-.42,.42,.72,.80,"verf",ROOD,.02); r=np.random.default_rng(3)
    for x in (-.27,.27):
        for y in (-.39,.39): p.cyl((x,y,.08),(x,y,.73),.022,"glans",GOUD,8)
    for k in range(90): y,x=r.uniform(-.36,.36),r.uniform(-.24,.24); p.ball((x,y,.12+.20*r.random()*(1-abs(y)*1.6)),r.uniform(.035,.055),"mat",["#fff6dc","#ffeaa8","#fffdf4"][k%3],7,5)
    p.lathe([(.14,.44),(.17,.50),(.15,.58),(.03,.62)],"glans","#c9ced8",20); p.cyl((0,0,.6),(0,0,.72),.02,"glans","#c9ced8",8); schijf(p,.80,.50,1.06,.04,8,"mat",rgb(ROOD),rgb(WIT),3); p.ball((0,0,1.09),.06,"glans",GOUD,12,8); return p
@deel
def Pop():
    p=Part(); r=np.random.default_rng(1); B=[(r.normal(size=3)*.03,r.uniform(.026,.042)) for _ in range(7)]+[(np.zeros(3),.045)]; huid(p,lambda P: samen(.012,*[bol(P,c,q) for c,q in B]),(0,0,0),.16,14,10,"mat",meng([(None,"#fff8e4"),(lambda P:np.linalg.norm(P,axis=-1)<.034,"#ffcf5a")])); return p
@deel
def Molen():
    p=Part(); schijf(p,.0,2.75,.22,2.72,16,"verf",TINT(),rgb("#fff3dc"),3,rijen=1); p.lathe([(2.72,.22),(2.0,.23),(.01,.24)],"verf","#e8b878",48); p.lathe([(2.70,.02),(2.80,.10),(2.76,.22),(2.66,.25)],"glans",GOUD,56)
    p.lathe([(.30,.24),(.34,.4),(.24,.6),(.22,2.6),(.34,2.9)],"verf","#ff8ac4",28); 
    for k in range(8): a=k*PI/4; q=Part(); q.plate([( -.10,0),(.10,0),(.10,.9),(-.10,.9)],(),0,.01,"glans","#d8f4ff"); p.put(q,[(.25*C(a),.25*S(a),1.1)],R=rotz(a)@np.array([[0,0,1.],[1,0,0],[0,1,0]]))
    schijf(p,2.85,2.85,3.75,.10,16,"mat",TINT(),rgb("#fff3dc"),3,bol_=.16); p.lathe([(2.80,2.72),(2.90,2.76),(2.90,2.92),(2.80,2.96)],"glans",GOUD,56); p.ball((0,0,3.86),.17,"licht","#ffe08a",18,12)
    for k in range(20): a=k*PI/10; p.ball((2.93*C(a),2.93*S(a),2.84),.06,"licht",["#ffe08a","#ff9ac0","#a0e8ff"][k%3],10,6)
    for k in range(4): a=k*PI/2; p.cyl((2.05*C(a),2.05*S(a),.24),(2.05*C(a),2.05*S(a),2.86),.032,"glans",GOUD,10)
    return p
@deel
def Paard():
    p=Part(); f=lambda P: samen(.10,bol(P,(-.05,0,.62),(.42,.20,.21)),staaf(P,(.24,0,.72),(.42,0,1.10),.14,.10),bol(P,(.52,0,1.14),(.20,.10,.115)),staaf(P,(-.38,0,.70),(-.42,0,.6),.12,.1)); huid(p,f,(.12,0,.78),1.1,44,30,"glans",TINT())
    for x,y,b in ((.24,.12,.22),(.24,-.12,-.05),(-.30,.12,-.20),(-.30,-.12,.10)): boog(p,[(x,y,.55),(x+b*.6,y,.33),(x+b*.2,y,.12)],.062,"glans",TINT(.96)); p.lathe([(.075,0),(.08,.05),(.06,.09)],"glans",GOUD,12,(x+b*.2,y,.03))
    for s in (1,-1): oog(p,(.58,.085*s,1.19),.036,(.4,s,.1),"#3a2a1a"); boog(p,[(.40,.05*s,1.23),(.38,.075*s,1.34)],.026,"glans",TINT(.96),6)
    boog(p,[(.40,0,1.25),(.28,0,1.12),(.20,0,.96),(.12,0,.86)],.052,"mat",WIT); boog(p,[(-.44,0,.72),(-.60,0,.66),(-.62,0,.44)],.055,"mat",WIT); huid(p,lambda P: bol(P,(-.05,0,.80),(.22,.21,.07)),(-.05,0,.80),.4,20,10,"mat",ROOD); p.box(-.12,.02,-.215,.215,.50,.80,"mat",GEEL,.02); return p
@deel
def Kist():
    p=Part(); p.box(-.55,.55,-.55,.55,.04,1.08,"verf","#c98a4a",.02)
    for z in (.08,1.02): p.box(-.6,.6,-.6,.6,z-.07,z+.07,"verf","#e0a868",.02)
    for x in (-.55,.55):
        for y in (-.55,.55): p.box(x-.08,x+.08,y-.08,y+.08,.02,1.1,"verf","#e0a868",.02)
    q=Part(); q.plate(sterrand(.32,.5),(),.02,.04,"glans",GOUD)
    for k in range(4): p.put(q,[(.56*C(k*PI/2),.56*S(k*PI/2),.55)],R=rotz(k*PI/2)@np.array([[0,0,1.],[1,0,0],[0,1,0]]))
    return p
@deel
def Vuurpijl():
    p=Part(); p.cyl((0,0,-.28),(0,0,.1),.012,"verf","#c98a4a",6); p.lathe([(.05,.0),(.06,.02),(.06,.30),(.075,.31),(.01,.46)],"verf",TINT(),18); p.lathe([(.062,.10),(.066,.105),(.066,.15),(.062,.155)],"glans",GOUD,18); p.lathe([(.062,.20),(.066,.205),(.066,.25),(.062,.255)],"glans",WIT,18); return p
@deel
def Opwind():
    p=Part(); f=lambda P: samen(.05,bol(P,(-.02,0,.10),(.17,.105,.10)),bol(P,(.13,0,.09),(.08,.06,.055))); huid(p,f,(.02,0,.09),.4,28,18,"glans",TINT())
    for s in (1,-1): oog(p,(.135,.045*s,.135),.024,(1,.7*s,.4),"#2a1a10"); q=Part(); q.lathe([(.01,0),(.05,.004),(.055,.012),(.045,.016),(.01,.012)],"glans","#ff9ab8",16); p.put(q,[(.05,.075*s,.185)],R=roty(PI/2-.3)@rotz(0)); a=np.linspace(0,2*PI,13)[:-1]; p.lathe([(.01,-.012),(.038,-.012),(.038,.012),(.01,.012)],"glans",ZWART,14) if False else None
    p.ball((.21,0,.095),.018,"glans",ZWART,10,6); boog(p,[(-.17,0,.08),(-.25,.03,.10),(-.30,-.02,.16)],.010,"glans","#ff9ab8",6); p.cyl((-.03,0,.19),(-.03,0,.25),.010,"glans",GOUD,8)
    for s in (1,-1): a=np.linspace(0,2*PI,13)[:-1]; p.pipe(np.stack([-.03+0*a,.034*s+.030*np.cos(a),.272+.026*np.sin(a)],1),.008,"glans",GOUD,6,True)
    return p
@deel
def Pannenkoek():
    p=Part(); p.lathe([(.01,-.02),(.19,-.02),(.225,-.008),(.225,.008),(.19,.02)],"mat","#f0b050",28); p.lathe([(.19,.02),(.16,.022),(.01,.024)],"mat","#d98a30",28); p.box(-.045,.045,-.045,.045,.022,.052,"glans","#ffe98a",.01); return p

# ---------------------------------------------------------------- the whales
def walvis(L,kalf=False):
    p=Part(); k=L/16.; RUG,BUIK=("#4f86b8","#eef4f6") if not kalf else ("#7fb4dc","#f8fbfb"); dik=1. if not kalf else 1.5
    f=lambda P: samen(1.1*k*dik,bol(P,(2.2*k,0,-.1*k),(4.6*k,2.35*k*dik,2.15*k*dik)),bol(P,(5.0*k,0,.1*k),(2.7*k,2.05*k*dik,1.75*k*dik)),staaf(P,(-1.*k,0,0),(-6.4*k,0,.55*k),1.75*k*dik,.42*k*dik)); buikz=lambda P: -.55*k*dik+.085*np.clip(P[...,0],-8*k,3*k)*-.35
    kl=meng([(None,RUG),(lambda P:P[...,2]<buikz(P),BUIK)]); huid(p,f,(1.2*k,0,0),11*k,96,72,"glans",kl)
    # The fluke, the flippers, the fin.
    vin=lambda a,b,c,ra,rb,rc: (lambda P: samen(.25*k*dik,staaf(P,a,b,ra,rb),staaf(P,b,c,rb,rc)))
    def plat(form,mid,ver,z,kleur,t=.34):
        g=lambda P: form(np.stack([P[...,0],P[...,1],(P[...,2]-z)/t+z],-1)); huid(p,g,mid,ver,44,22,"glans",kleur)
    for s in (1,-1):
        plat(vin((-6.2*k,0,.6*k),(-7.1*k,1.25*k*s*dik,.75*k),(-8.3*k,2.3*k*s*dik,.95*k),.62*k*dik,.52*k*dik,.16*k*dik),(-6.8*k,.8*k*s*dik,.7*k),4*k,.7*k,RUG)
        fl=vin((2.9*k,1.9*k*s*dik,-1.0*k),(1.9*k,3.3*k*s*dik,-1.6*k),(.6*k,4.3*k*s*dik,-1.9*k),.62*k*dik,.55*k*dik,.2*k*dik); huid(p,lambda P: fl(P),(2.1*k,2.9*k*s*dik,-1.4*k),4*k,40,22,"glans",RUG)
        e=(5.35*k,1.98*k*s*dik,.12*k); oog(p,e,(.30 if not kalf else .62)*k*dik,(.55,s,.12),"#2a4a78" if not kalf else "#3a2a1a",.5); 
        q=unit(np.array([.75,.95*s,-.30])); z=Part(); z.ball((0,0,0),1.,"mat","#ff9fb4",16,8); p.put(z,[(5.4*k+q[0]*1.5*k,q[1]*1.72*k*dik,-.55*k*dik)],scale=np.array([[.30*k*dik,.30*k*dik,.09*k]]),R=along((0,0,0),q))
        pts=[(7.62*k-2.7*k*t**1.2,(.12+1.93*t**.62)*k*s*dik,(-.42-.35*S(PI*t)+.45*t**3)*k*dik) for t in np.linspace(0,1,12)]; boog(p,pts,.055*k*dik,"glans","#2a4a68")
    huid(p,lambda P: samen(.25*k,staaf(P,(-2.6*k,0,1.45*k*dik),(-3.5*k,0,2.25*k*dik),.42*k,.10*k)),(-2.8*k,0,1.6*k*dik),2*k,20,14,"glans",RUG)
    for i in range(-3,4):
        y=i*.42*k*dik; boog(p,[(x*k,y*(1-.035*abs(x-3)),-math.sqrt(max(.02,1-((x-2.6)/4.6)**2-(y/(2.4*k*dik))**2))*2.13*k*dik-.06*k) for x in np.linspace(.2,5.6,9)],.035*k*dik,"glans","#c4d8e2",6)
    p.lathe([(.34*k*dik,-.05*k),(.30*k*dik,.06*k),(.18*k*dik,.05*k),(.14*k*dik,-.08*k),(.01,-.1*k)],"glans","#33597e",20,(3.4*k,0,(2.03 if not kalf else 3.06)*k)); return p
@deel
def Walvis(): return walvis(16.)
@deel
def Kalf():
    q=walvis(3.6,True); p=q.moved((0,0,.62)); 
    return p
@deel
def Staart():
    p=Part(); 
    f=lambda P: samen(.5,staaf(P,(0,0,-2.5),(0,0,1.7),.85,.42),*[samen(.3,staaf(P,(0,0,1.9),(0,1.6*s,2.9),.5,.46),staaf(P,(0,1.6*s,2.9),(-.1,3.1*s,3.0),.46,.14)) for s in (1,-1)]); g=lambda P: f(np.stack([P[...,0]/np.where(P[...,2]>1.7,.42,1.),P[...,1],P[...,2]],-1)); huid(p,g,(0,0,1.9),5.5,72,48,"glans",meng([(None,"#4f86b8"),(lambda P:(P[...,0]>.02)&(P[...,2]>1.8),"#dfeaf0")])); return p
@deel
def Kring():
    p=Part(); n=72; a=np.arange(n)/n*2*PI
    for r,w,k in ((1.,.030,9),(1.22,.018,13),(.86,.014,11)): q=r*(1+.03*np.sin(a*k)+.02*np.sin(a*5+1)); p.pipe(np.stack([q*np.cos(a),q*np.sin(a),0*a],1),w,"mat","#ffffff",6,True)
    for l in p.mats.values():
        for c in l: c[0][:,2]*=.25
    return p

# ---------------------------------------------------------------- the star, the parade
@deel
def Ster():
    """She looks along +x; 1 m from point to point."""
    p=Part(); 
    def f(P):
        y,z=P[...,1],P[...,2]; r=np.hypot(y,z); a=np.arctan2(y,z); m=(a+PI/5)%(2*PI/5)-PI/5; q=np.stack([r*np.cos(m),r*np.abs(np.sin(m))],-1); arm=np.stack([np.zeros_like(r),q[...,0],q[...,1]],-1); d=staaf(np.stack([P[...,0]*1.05,q[...,0],q[...,1]],-1),(0,0,0),(0,.40,0),.215,.085); return samen(.10,d,bol(P,(0,0,0),(.19,.27,.27)))
    huid(p,f,(0,0,0),.7,90,44,"licht",TINT())
    for s in (1,-1): oog(p,(.185,.085*s,.05),.062,(1,.1*s,.05),"#6a3a10"); z=Part(); z.ball((0,0,0),1.,"mat","#ff8a5a",12,6); p.put(z,[(.187,.165*s,-.03)],scale=np.array([[.034,.034,.012]]),R=along((0,0,0),(1,.4*s,0)))
    boog(p,[(.207-.03*abs(t),.075*t,-.045-.028*C(t*1.45)) for t in np.linspace(-1,1,9)],.010,"glans","#7a3408",6); return p
@deel
def Bloem():
    p=Part(); boog(p,[(0,0,0),(.03,.01,.2),(0,0,.44)],.018,"mat","#4faf4a",6)
    for s in (1,-1): huid(p,lambda P: bol(P,(.02,.10*s,.13),(.045,.10,.018)),(.02,.10*s,.13),.2,12,8,"mat","#5cc254")
    for k in range(6): a=k*PI/3; q=Part(); q.ball((0,0,0),1.,"licht",TINT(),12,8); p.put(q,[(.135*C(a),.135*S(a),.50)],scale=np.array([[.105,.078,.034]]),R=rotz(a)@roty(-.35))
    p.ball((0,0,.51),.066,"licht","#fff2a8",14,8); return p
@deel
def Vonk():
    p=Part(); q=sterrand(.16,.22,4)
    for R in (np.eye(3),rotx(PI/2),roty(PI/2)): z=Part(); z.plate(q,(),.012,.024,"licht",TINT()); p.put(z,[(0,0,0)],R=R)
    p.ball((0,0,0),.05,"licht",TINT(),10,6); return p
@deel
def Lijn():
    p=Part(); p.cyl((0,0,0),(1,0,0),1.,"licht",TINT(),10); return p
@deel
def Boog():
    p=Part(); n=30; t=np.linspace(0,1,n+1); H=5.0; a=np.linspace(0,PI,17); pts=[(0,-3.6,z) for z in np.linspace(.35,H-.01,9)]+[(0,-3.6*C(x),H+3.35*S(x)) for x in a[1:-1]]+[(0,3.6,z) for z in np.linspace(H-.01,.35,9)]; pts=np.array(pts); m=len(pts); g=14; b=np.arange(g)/g*2*PI
    from kit import make_frames
    R,U=make_frames(pts,False,(1,0,0)); sc=.56*(1+.045*np.cos(np.arange(m)*PI)); P=pts[:,None]+(R[:,None]*np.cos(b)[None,:,None]+U[:,None]*np.sin(b)[None,:,None])*sc[:,None,None]; k=(np.arange(m-1)//2)%2==0; col=np.broadcast_to(np.where(k[:,None],TINT(),rgb("#fff6e6"))[:,None],(m-1,g,4)).astype(F).copy(); p.sheet(P,"glans",col,None,True,False,True,flip=True)
    for y in (-3.6,3.6): p.lathe([(.01,0),(.86,.0),(.94,.12),(.9,.34),(.6,.46)],"glans",GOUD,28,(0,y,0))
    q=Part(); q.plate(sterrand(1.05,.5),(),.12,.24,"glans",GEEL); X=np.array([[0,0,1.],[1,0,0],[0,1,0]]); p.put(q,[(.0,0,8.75)],R=X)
    for k in range(13): x=(k+.5)*PI/13; p.ball((.56,-3.6*C(x),H+3.35*S(x)),.10,"licht",["#ffe08a","#ff9ac0","#a0e8ff"][k%3],10,6); p.ball((-.56,-3.6*C(x),H+3.35*S(x)),.10,"licht",["#ffe08a","#ff9ac0","#a0e8ff"][k%3],10,6)
    return p
@deel
def Doek():
    p=Part(); y=np.linspace(-1.5,1.5,49); z=np.linspace(.04,8.0,9); Y,Z=np.meshgrid(y,z,indexing="ij"); P=np.stack([.11*np.sin(Y*11.)*(1-.35*Z/8.)+.03*np.sin(Y*23.),Y,Z],-1); p.sheet(P,"mat",TINT(),None,True,two=True)
    a=[(.11*S(q*11.)+.03*S(q*23.),q,.10) for q in y]; p.pipe(a,.05,"glans",GOUD,8); 
    for q in y[::2]: p.lathe([(.01,-.09),(.045,-.03),(.03,.03),(.01,.05)],"glans",GOUD,8,(.11*S(q*11.)+.03*S(q*23.),q,.04))
    return p
@deel
def Wagen():
    """The float: 5.8 m long; he stands or sits on the deck at 1.26."""
    p=Part(); r=np.random.default_rng(2); L,W=2.9,1.2
    out=[]
    for cx,cy,a0 in ((L-.6,W-.6,0),(-L+.6,W-.6,PI/2),(-L+.6,-W+.6,PI),(L-.6,-W+.6,3*PI/2)): out+=[(cx+.6*C(a0+t),cy+.6*S(a0+t)) for t in np.linspace(0,PI/2,7)]
    out=np.array(out); p.plate(out,(),1.26,.12,"verf","#fff0d8"); p.wall(out*1.0,.16,1.16,"mat",TINT())
    d=np.concatenate([out,out[:1]]); s=np.concatenate([[0],np.cumsum(np.linalg.norm(np.diff(d,axis=0),axis=1))]); T=np.linspace(0,s[-1],240)[:-1]; ring=np.stack([np.interp(T,s,d[:,0]),np.interp(T,s,d[:,1])],1)
    C5=["#ff5a7a","#ffc92e","#ff8ac4","#fbfaf5","#7ad0ff"]; 
    for k,(x,y) in enumerate(ring[::2]): p.ball((x*1.015,y*1.03,1.19+.03*S(k*1.7)),.095,"mat",C5[k%5],9,6); p.ball((x*1.01,y*1.02,.24+.03*S(k*2.1)),.085,"mat",C5[(k+2)%5],9,6)
    # Swags of green with a bow, and hearts between.
    for sd in (1,-1):
        for k in range(4): x0,x1=-2.3+1.15*k,-2.3+1.15*(k+1); boog(p,[(x0+(x1-x0)*t,sd*(W+.035),1.02-.34*S(PI*t)) for t in np.linspace(0,1,11)],.055,"mat","#58b04a"); [p.ball((x0+(x1-x0)*t,sd*(W+.09),1.02-.34*S(PI*t)),.052,"mat",C5[int(t*10)%5],8,5) for t in np.linspace(.1,.9,7)]
        for k in range(5): q=Part(); a=np.linspace(0,2*PI,33)[:-1]; q.plate(np.stack([.011*16*np.sin(a)**3,.011*(13*np.cos(a)-5*np.cos(2*a)-2*np.cos(3*a)-np.cos(4*a))],1),(),.02,.04,"glans",GOUD); p.put(q,[(-2.3+1.15*k,sd*(W+.03),.55)],R=np.array([[1,0,0],[0,0,sd],[0,1,0.]]) if sd>0 else np.array([[-1,0,0],[0,0,-1],[0,1,0.]]))
    # Four round seats, a railing at the front, wheels that just show.
    for x,y in ((2.35,.7),(2.35,-.7),(-2.5,.8),(-2.5,-.8)): p.lathe([(.01,0),(.30,.0),(.33,.08),(.33,.36),(.36,.40),(.33,.46),(.01,.48)],"mat",ROOD if y>0 else BLAUW,20,(x,y,1.26))
    for x in (-1.75,1.75):
        for sd in (1,-1): q=Part(); q.lathe([(.01,-.09),(.30,-.09),(.34,-.05),(.34,.05),(.30,.09),(.01,.09)],"glans","#3a3f4a",24); q.lathe([(.01,.095),(.17,.095),(.17,.11),(.01,.12)],"glans",GOUD,16); p.put(q,[(x,sd*1.02,.34)],R=rotx(-PI/2*sd))
    p.lathe([(.01,0),(1.05,.0),(1.05,.10),(.95,.14),(.01,.15)],"glans",GOUD,40,(-.3,0,1.26)); return p
@deel
def Ballon():
    p=Part(); huid(p,lambda P: samen(.10,bol(P,(0,0,.05),(.27,.27,.31)),staaf(P,(0,0,-.1),(0,0,-.27),.13,.03)),(0,0,0),.6,24,18,"glans",TINT()); p.lathe([(.01,-.34),(.045,-.33),(.02,-.29)],"glans",TINT(.9),10); t=np.linspace(0,1,9); p.pipe(np.stack([.03*np.sin(t*7),.02*np.cos(t*5)*t,-.33-1.5*t],1),.006,"mat",WIT,5); return p
@deel
def Vlag():
    p=Part(); p.cyl((0,0,-.7),(0,0,.95),.018,"verf","#e0a868",8); p.ball((0,0,.98),.045,"glans",GOUD,12,8); u=np.linspace(0,1,13); w=np.linspace(0,1,5); U,W=np.meshgrid(u,w,indexing="ij"); p.sheet(np.stack([-.78*U,.07*np.sin(U*7.)*U**.5,.40+.50*W-.04*U],-1),"mat",TINT(),None,True,two=True); return p
@deel
def Trompet():
    p=Part(); p.cyl((-.1,0,0),(.34,0,0),.016,"glans",GOUD,10); q=Part(); q.lathe([(.016,0),(.022,.08),(.05,.15),(.105,.20),(.098,.20),(.045,.145),(.012,.06)],"glans",GOUD,22); p.put(q,[(.34,0,0)],R=roty(PI/2)); a=np.linspace(PI/2,3*PI/2,9); p.pipe(np.concatenate([[(.30,0,.0)],np.stack([.0+.055*np.cos(a),0*a,-.055+.055*np.sin(a)],1)[::1],[(.26,0,-.11)]]),.014,"glans",GOUD,8)
    for k in range(3): p.cyl((.10+.05*k,0,-.10),(.10+.05*k,0,.07),.015,"glans","#ffe08a",8); p.ball((.10+.05*k,0,.085),.018,"glans",TINT(),8,6)
    return p
@deel
def Trommel():
    p=Part(); p.lathe([(.22,-.14),(.22,.14)],"verf",TINT(),28); p.lathe([(.225,.14),(.12,.155),(.01,.157)],"mat","#fbf1d8",28); p.lathe([(.01,-.15),(.225,-.14)],"mat","#fbf1d8",28)
    for z in (-.13,.13): a=np.linspace(0,2*PI,29)[:-1]; p.pipe(np.stack([.228*np.cos(a),.228*np.sin(a),0*a+z],1),.018,"glans",GOUD,6,True)
    for s in (1,-1): p.cyl((.02,.10*s,.18),(-.22,.20*s,.30),.010,"verf","#c98a4a",6); p.ball((.02,.10*s,.18),.02,"verf","#c98a4a",8,6)
    return p
@deel
def Loper():
    p=Part(); p.box(0,4.02,-.95,.95,-.03,.0,"mat","#d8283c",0); [p.box(0,4.02,s*.80-.05,s*.80+.05,-.001,.006,"mat",GOUD,0) for s in (1,-1)]; return p

go(parts,dict(Vin="#ff5a4a",Zwaailamp="#ffd23c",Tandwiel="#46c8ff",Wolkje="#dfe6ee",Druppel="#bfeaff",Ster="#ffe06a",Straal="#ffd23c",Vonk="#ffe27a",Lijn="#9fd8ff"))
