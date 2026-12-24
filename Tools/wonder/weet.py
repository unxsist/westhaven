"""The things with which the island remembers him (IslandWeetSpel.cpp says where each has its origin). See basis.py."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from basis import *
from geheim import ruw, vlak, NAARX, bloempje, STEEN, STEEND, STEENL, MOS, HOUT, HOUTD, HOUTL, HUID
parts={}
def deel(f): parts[f.__name__]=f; return f
S,C=math.sin,math.cos
def ring(p,r,z,d,mat,col,n=40,at=(0,0),seg=8): a=np.linspace(0,2*PI,n+1)[:-1]; p.pipe(np.stack([at[0]+r*np.cos(a),at[1]+r*np.sin(a),0*a+z],1),d,mat,col,seg,True)

# ---------------------------------------------------------------- the wall on which he is painted
@deel
def Muur():
    """5.3 wide, front at x .17; the picture (4.4 by 3) comes before it, its middle at z 1.86."""
    p=Part(); r=np.random.default_rng(4); B=["#d9b08a","#d2a680","#e0ba96","#cc9d76","#dcb490"]
    for k in range(18):
        z=.02+k*.2; x=-2.65+(.3 if k%2 else 0.)
        y=-2.65
        while y<2.64:
            w=min(.6 if y>-2.64 or k%2==0 else .3,2.65-y); 
            if w>.06: p.box(-.15,.15+.012*r.random(),y+.008,y+w-.008,z,z+.186,"mat",B[r.integers(5)],.018)
            y+=w
    p.box(-.13,.13,-2.63,2.63,0,3.6,"mat","#a88a70",.0)
    for s in (1,-1): p.box(-.22,.24,s*2.72-.16,s*2.72+.16,0,3.72,"verf","#f7f2e6",.03); p.box(-.27,.29,s*2.72-.21,s*2.72+.21,0,.22,"verf","#e4dcc8",.03); p.box(-.27,.29,s*2.72-.21,s*2.72+.21,3.70,3.84,"verf","#e4dcc8",.03); p.ball((0,s*2.72,4.02),.2,"glans",GOUD,20,12)
    # A little roof of tiles against the rain, and a shelf below it for the pots.
    for k in range(18):
        y=-2.5+k*5.0/17
        for s in (1,-1): q=Part(); q.cyl((0,0,0),(.42,0,-.19),.155,"glans",["#e8553c","#f0684a","#dc4a34"][k%3],10,.165); p.put(q,[(0,y,3.92)],R=rotz(0 if s>0 else PI))
        p.ball((0,y,3.95),.10,"glans","#f0684a",10,6)
    p.box(-.2,.2,-2.56,2.56,3.58,3.74,"verf","#f7f2e6",.02); p.box(.15,.24,-2.32,2.32,.18,.30,"verf","#f7f2e6",.02)
    for s in (1,-1):
        p.box(.15,.21,s*2.28-.05,s*2.28+.05,.28,3.44,"verf",GOUD,.02)
    p.box(.15,.21,-2.33,2.33,3.38,3.48,"verf",GOUD,.02)
    for s in (1,-1): q=Part(); q.cyl((0,0,0),(.55,0,.18),.028,"verf","#3a3a44",8); q.lathe([(.05,.0),(.10,-.05),(.15,-.16),(.13,-.16),(.05,-.05)],"glans",ROOD,18,(.55,0,.18)); q.ball((.55,0,.05),.055,"licht","#fff0b8",12,8); p.put(q,[(.15,s*1.25,3.62)])
    for k in range(7): bloempje(p,(.32+.06*(k%2),-2.2+.2*k+(2.4 if k>3 else 0),.17),.045,["#ff7aa8","#ffd24a","#ffffff","#8ab8ff"][k%4]); p.cyl((.32+.06*(k%2),-2.2+.2*k+(2.4 if k>3 else 0),0),(.32+.06*(k%2),-2.2+.2*k+(2.4 if k>3 else 0),.17),.012,"mat",GROEN,5)
    return p
@deel
def Ladder():
    """He climbs on the side of -x and looks to +x: a pair of steps 1.9 high."""
    p=Part()
    for s in (1,-1): p.cyl((-.42,.30*s,0),(.02,.24*s,1.92),.035,"verf",GEEL,10); p.cyl((.46,.30*s,0),(.04,.24*s,1.92),.028,"verf","#e8a81e",10); [p.ball((x,.30*s,.03),.05,"glans",ZWART,10,6) for x in (-.42,.46)]
    for k in range(6): z=.26+k*.29; u=z/1.92; x=-.42+.44*u; p.box(x-.09,x+.06,-.29+.055*u,.29-.055*u,z-.02,z+.02,"verf",HOUTL,.01)
    p.box(-.14,.18,-.29,.29,1.90,1.96,"verf",ROOD,.02); p.cyl((-.2,.28,.95),(.24,.28,.95),.012,"verf","#8a8f99",6); p.cyl((-.2,-.28,.95),(.24,-.28,.95),.012,"verf","#8a8f99",6); return p
@deel
def Kwast():
    """A paint roller: the roller lies across at the origin, its handle hangs down and to -x."""
    p=Part(); p.cyl((0,-.27,0),(0,.27,0),.085,"mat",TINT(),24); p.cyl((0,-.29,0),(0,.29,0),.03,"verf","#8a8f99",10); p.pipe([(0,.29,0),(0,.35,0),(-.05,.36,-.05),(-.12,.18,-.16),(-.15,0,-.22),(-.18,0,-.30)],.017,"verf","#8a8f99",8); p.cyl((-.18,0,-.28),(-.26,0,-.62),.038,"glans",ROOD,14); p.ball((-.26,0,-.63),.045,"glans",ROOD,12,8)
    for k in range(4): p.ball((.03,-.2+.13*k,-.10-.03*(k%2)),.022,"glans",TINT(),8,6)
    return p
@deel
def Verfpot():
    p=Part(); p.lathe([(.01,0),(.155,0),(.165,.02),(.165,.30),(.175,.31),(.175,.335),(.150,.335),(.150,.27)],"glans","#e9edf2",28); p.lathe([(.150,.272),(.01,.278)],"glans",TINT(),24); p.lathe([(.1665,.07),(.1675,.07),(.1675,.22),(.1665,.22)],"glans",TINT(),28)
    b=np.linspace(0,PI,11); p.pipe(np.stack([.05*np.sin(b)-.0,.168*np.cos(b),.30+.13*np.sin(b)],1),.008,"verf","#6a707c",6)
    for a,h in ((.4,.12),(.75,.19),(2.2,.10),(3.9,.16)): p.pipe([(.172*C(a),.172*S(a),.33),(.178*C(a),.178*S(a),.33-h*.5),(.172*C(a),.172*S(a),.33-h)],.016,"glans",TINT(),6); p.ball((.174*C(a),.174*S(a),.33-h),.022,"glans",TINT(),8,6)
    return p
@deel
def Klodder():
    """Thrown paint, flat against the plane x=0, one metre across."""
    p=Part(); n=54; a=np.arange(n)/n*2*PI; R=.24+.07*np.sin(a*3+1)+.06*np.sin(a*5)+.13*np.maximum(0,np.sin(a*7+.6))**3+.05*np.sin(a*2+2.2); 
    u=np.array([.0,.35,.7,.9,1.0]); h=np.array([.030,.032,.028,.018,.0]); P=np.stack([np.broadcast_to(h[:,None],(5,n)),u[:,None]*R[None]*np.cos(a),u[:,None]*R[None]*np.sin(a)],-1); p.sheet(P,"glans",TINT(),None,True,False,True,two=True)
    for k,(t,d,q) in enumerate(((.7,.46,.035),(2.1,.42,.05),(3.5,.44,.03),(4.4,.47,.04),(5.6,.41,.028),(1.4,.48,.024))): e=Part(); e.ball((0,0,0),1.,"glans",TINT(),12,6); p.put(e,[(.004,d*C(t),d*S(t))],scale=np.array([[.018,q,q]]))
    for y,l in ((-.10,.42),(.07,.50)): p.pipe([(.02,y,-.15),(.018,y,-.3),(.012,y,-l)],.022,"glans",TINT(),7); p.ball((.014,y,-l),.032,"glans",TINT(),10,7)
    return p

# ---------------------------------------------------------------- the statue
@deel
def Laken():
    """A sheet over something 3 m high and as wide as a child with his arms out; the origin at the foot of what it covers."""
    p=Part(); n=88; a=np.arange(n)/n*2*PI; t=np.linspace(0,1,26); f=np.sin(a*9)+.5*np.sin(a*14+1.); prof=np.interp(t,[0,.06,.16,.34,.52,.72,1.],[.02,.28,.46,.56,.86,.98,1.16]); z=np.interp(t,[0,.06,.16,.34,.52,.72,1.],[3.12,3.08,2.86,2.35,1.75,1.05,.0])
    side=1.+.28*np.abs(np.sin(a))**2*np.exp(-((t[:,None]-.46)/.17)**2); R=prof[:,None]*side*(1+.055*f[None]*np.clip((t[:,None]-.2)*1.6,0,1)); P=np.stack([R*np.cos(a),R*np.sin(a),np.broadcast_to(z[:,None],R.shape)+.05*np.maximum(0,f[None])*(t[:,None]>.98)],-1); p.sheet(P,"mat",TINT(),None,True,False,True,two=True)
    q=Part(); ring(q,1.,0,.035,"mat",GOUD,56); p.put(q,[(0,0,1.55)],scale=np.array([[.90,1.06,1.]]))
    for s in (1,-1): p.pipe([(.92,0,1.55),(1.02,.20*s,1.70),(1.05,.36*s,1.60),(1.0,.22*s,1.48),(.93,0,1.55)],.045,"mat",GOUD,8); p.pipe([(.93,0,1.54),(1.0,.12*s,1.3),(1.05,.17*s,1.0)],.04,"mat",GOUD,8)
    p.ball((.95,0,1.55),.085,"mat",GOUD,14,10); return p

# ---------------------------------------------------------------- the wind-up doll of him: 0.8 high, in four parts with their own colours, all with the origin between his feet
@deel
def PopJas():
    p=Part(); f=lambda P: samen(.03,bol(P,(0,0,.30),(.105,.135,.13)),bol(P,(0,0,.23),(.115,.14,.07))); huid(p,f,(0,0,.28),.4,34,22,"glans",TINT())
    for s in (1,-1): p.cyl((0,.125*s,.36),(.045,.205*s,.24),.042,"glans",TINT(.97),14,.040); p.ball((0,.125*s,.36),.045,"glans",TINT(),12,8)
    p.lathe([(.075,.405),(.082,.42),(.06,.435)],"glans",TINT(.8),20); [p.ball((.103+.006*(1-k),0,.24+.07*k),.013,"glans",WIT,10,6) for k in range(3)]
    return p
@deel
def PopBroek():
    p=Part(); p.lathe([(.01,.13),(.108,.14),(.118,.19),(.112,.23)],"glans",TINT(),26)
    for s in (1,-1): p.cyl((0,.055*s,.05),(0,.055*s,.16),.046,"glans",TINT(.95),14); huid(p,lambda P: bol(P,(.03,.058*s,.03),(.085,.05,.035)),(.03,.058*s,.03),.2,20,10,"glans",WIT); p.box(-.05,.10,.058*s-.045,.058*s+.045,.0,.014,"glans",ROOD,.005)
    return p
@deel
def PopHoofd():
    p=Part(); huid(p,lambda P: samen(.04,bol(P,(0,0,.56),(.145,.15,.145)),bol(P,(.03,0,.52),(.12,.125,.10))),(0,0,.55),.4,36,26,"glans",TINT())
    for s in (1,-1): oog(p,(.128,.052*s,.575),.036,(1,.3*s,.05),"#3a7ad8",.5); p.ball((.118,.098*s,.525),.026,"glans","#ff8a8a",12,7); p.ball((-.005,.152*s,.555),.034,"glans",TINT(),12,8); p.ball((.055,.212*s,.225),.040,"glans",TINT(),14,9); boog(p,[(.138,.028*s,.632),(.136,.055*s,.642),(.122,.082*s,.634)],.008,"glans","#4a2e1c",6)
    p.ball((.150,0,.545),.018,"glans",TINT(.95),10,7); boog(p,[(.142-.012*abs(t),.052*t,.512-.028*(1-t*t)) for t in np.linspace(-1,1,9)],.007,"glans","#8a2a2a",6); return p
@deel
def PopMuts():
    p=Part(); f=lambda P: np.maximum(bol(P,(-.012,0,.60),(.165,.168,.165)),.615-P[...,2]); huid(p,f,(-.01,0,.66),.4,40,22,"glans",TINT())
    a=np.linspace(-1.05,1.05,17); t=np.linspace(0,1,5); P=np.stack([np.stack([(.145+.10*q*np.cos(a))*np.cos(a*.75),(.16+.02*q)*np.sin(a*.95),.618+0*a-.012*q-.02*q*np.abs(a)],-1) for q in t]); p.sheet(P,"glans",TINT(.86),None,True,False,False,two=True); p.sheet(P-np.array([0,0,.012]),"glans",TINT(.7),None,True,False,False,two=True)
    p.ball((-.012,0,.768),.022,"glans",TINT(.86),12,8); return p
@deel
def PopSleutel():
    """The key in his back: its axis is x, it sticks out to +x."""
    p=Part(); p.cyl((0,0,0),(.09,0,0),.012,"glans",GOUD,10)
    for s in (1,-1): a=np.linspace(0,2*PI,19)[:-1]; p.pipe(np.stack([.115+0*a,s*.052+.042*np.cos(a),.036*np.sin(a)],1),.012,"glans",GOUD,8,True)
    p.ball((.10,0,0),.020,"glans",GOUD,12,8); return p

# ---------------------------------------------------------------- the tree
def bladerdos(p,balls,n,seed,G,maat=.24,o=None):
    f=lambda P: samen(.35,*[bol(P,(x,y,z),q) for x,y,z,q in balls]); r=np.random.default_rng(seed)
    for x,y,z,q in balls:
        huid(p,lambda P: bol(P,(x,y,z),(q*.93,q*.93,q*.84)),(x,y,z),q*1.6,26,16,"mat",G[0]); m=int(n*q*q)
        for i in range(m):
            h=1-2*(i+.5)/m; a=i*2.39996+seed; k=math.sqrt(1-h*h); d=np.array([k*C(a),k*S(a),h]); b=np.array([x,y,z])+d*np.array([q,q,q*.9])*.95
            if min(np.linalg.norm((b-np.array([x2,y2,z2]))/q2) for x2,y2,z2,q2 in balls if (x2,y2,z2)!=(x,y,z))<.86: continue
            s=maat*(.75+.5*r.random()); nn=unit(d+r.normal(size=3)*.38+np.array([0,0,.35])); q1=Part(); q1.plate([(0,0),(.45*s,.36*s),(s*.95,.33*s),(1.55*s,0),(s*.95,-.33*s),(.45*s,-.36*s)],(),-.004,.008,"mat",G[1+i%(len(G)-1)]); p.put(q1,[b],R=along((0,0,0),nn)@rotz(r.uniform(0,6.28)))
@deel
def Wonderboom():
    """6.4 high when it is grown: a trunk with a bend and four round crowns. Room between them for the hut (Boomhut) at 4.5."""
    p=Part(); r=np.random.default_rng(12); BAST="#8a5c38"; t=np.linspace(0,1,30); mid=lambda q: np.stack([.18*np.sin(q*4.),.12*np.sin(q*5.+1)-.10,4.3*q],-1); a=np.arange(30)/30*2*PI; w=ruw(7,6,.05,(3.,6.))
    R=np.interp(t,[0,.05,.16,.5,.85,1],[.80,.56,.42,.34,.33,.24])[:,None]*(1+.10*np.sin(a*7+3*t[:,None])+.20*np.clip(1-t[:,None]*7,0,1)*np.sin(a*5)); P=mid(t)[:,None,:]+np.stack([R*np.cos(a),R*np.sin(a),0*R],-1); k=(np.sin(a*7+3*t[:-1,None])>.2); p.sheet(P,"mat",np.where(k[...,None],rgb(BAST),rgb("#74492a")).astype(F),None,True,False,True,flip=False)
    top=mid(np.array([1.]))[0]
    for e in ((1.55,1.2,4.9),(-1.6,.9,5.0),(.2,-1.7,4.8),(0,0,5.7)): m=(np.array(e)+top)/2+np.array([0,0,-.25]); p.pipe([mid(np.array([.72]))[0],m,np.array(e)],.16,"mat",BAST,10)
    G=["#3f8f35","#58b545","#6cc654","#4ba23c","#86d666"]; bladerdos(p,[(1.55,1.25,5.05,1.05),(-1.65,1.0,5.1,1.10),(.2,-1.85,4.95,1.08),(.0,.1,5.85,1.15)],170,3,G,.30)
    for k in range(5): q=k*1.35; p.pipe([(.55*C(q),.55*S(q),.10),(.85*C(q+.2),.85*S(q+.2),.05),(1.1*C(q+.3),1.1*S(q+.3),-.04)],.09,"mat",BAST,8)
    e=np.linspace(0,2*PI,30); return p
@deel
def Spruit():
    """The very young tree: 1 m, four big leaves and a face that has only just woken up."""
    p=Part(); p.pipe([(0,0,0),(.03,.02,.25),(-.02,0,.5),(0,0,.72)],.035,"mat","#7fbf4a",10)
    huid(p,lambda P: bol(P,(0,0,.80),(.17,.17,.20)),(0,0,.8),.4,30,22,"mat","#8ed65a")
    for s in (1,-1): p.ball((.155,.06*s,.83),.022,"glans",ZWART,10,8); p.ball((.145,.105*s,.785),.022,"mat","#ff9aa8",10,6)
    boog(p,[(.165-.01*abs(t),.045*t,.775-.018*(1-t*t)) for t in np.linspace(-1,1,7)],.007,"glans","#3a6a1e",6)
    def blad(at,yaw,tip,l,col):
        q=Part(); u=np.linspace(0,1,9); w=np.linspace(-1,1,7); P=np.stack([np.stack([l*q0*np.ones(7),.30*l*np.sin(PI*q0**.8)*w,.10*l*np.sin(PI*q0)-.05*l*(1-np.abs(w))*np.sin(PI*q0)],-1) for q0 in u]); q.sheet(P,"mat",col,None,True,False,False,two=True); p.put(q,[at],R=rotz(yaw)@roty(-tip))
    for k in range(4): blad((0,0,.40 if k%2 else .26),k*PI/2+.4,.55-.25*(k%2),.46-.06*(k%2),["#6cc654","#58b545"][k%2])
    for k in range(3): blad((0,0,.98),k*2*PI/3+.2,.95,.26,"#7fd25a")
    return p
@deel
def Bergje():
    p=Part(); w=ruw(9,6,.16,(4.,9.)); a=np.arange(44)/44*2*PI; t=np.linspace(0,1,9); R=1.02*t; z=.26*np.cos(t*PI/2)**1.2; P=np.stack([R[:,None]*np.cos(a),R[:,None]*np.sin(a),np.broadcast_to(z[:,None],(9,44))],-1).copy(); P[...,2]+=w(P)*(1-t[:,None])*.8; P[-1,:,2]=-.05; p.sheet(P,"mat","#8a5c38",None,True,False,True,two=True)
    for k in range(22): b=k*2.4; q=.55+.4*(k%5)/5; p.ball((q*C(b),q*S(b),.26*C(q/1.02*PI/2)**1.2),.035+.02*(k%3),"mat",["#a06c44","#74492a"][k%2],8,6)
    for k in range(26): b=k*2*PI/26; q=1.0+.05*S(k*3.); p.pipe([(q*C(b),q*S(b),-.02),(q*1.04*C(b+.03),q*1.04*S(b+.03),.09),(q*1.10*C(b+.08),q*1.10*S(b+.08),.15+.04*(k%3))],.012,"mat",[GROEN,"#4ba23c"][k%2],5)
    for k in range(9): b=k*2*PI/9+.2; bloempje(p,(1.12*C(b),1.12*S(b),.10),.035,["#ffffff","#ffd24a","#ff8ab8"][k%3])
    return p
@deel
def Schop():
    """Stuck in the ground at the origin."""
    p=Part(); p.cyl((0,0,.22),(0,0,1.02),.025,"verf",HOUTL,12); p.cyl((0,-.10,1.06),(0,.10,1.06),.026,"glans",ROOD,12); 
    for s in (1,-1): p.pipe([(0,0,.96),(0,.07*s,1.0),(0,.10*s,1.06)],.018,"glans",ROOD,8); p.ball((0,.10*s,1.06),.03,"glans",ROOD,10,7)
    q=Part(); q.plate([(-.11,.30),(-.12,.06),(-.07,-.06),(0,-.12),(.07,-.06),(.12,.06),(.11,.30)],(),-.010,.02,"glans","#4a9af0"); p.put(q,[(0,0,0)],R=NAARX); p.cyl((0,0,.18),(0,0,.36),.036,"glans","#4a9af0",12); return p
@deel
def Gieter():
    """A watering can, its spout to +x, the origin at its foot."""
    p=Part(); p.lathe([(.01,0),(.17,0),(.18,.02),(.165,.26),(.150,.28),(.10,.28)],"glans","#ffb02e",30); p.lathe([(.102,.279),(.135,.235),(.01,.23)],"mat","#6fbfe8",30); p.pipe([(.15,0,.07),(.28,0,.18),(.40,0,.34)],.03,"glans","#ffb02e",12); q=Part(); q.lathe([(.025,0),(.075,.06),(.078,.075),(.01,.085)],"glans",ROOD,22); p.put(q,[(.39,0,.33)],R=along((0,0,0),(.6,0,.8)))
    p.pipe([(-.16,0,.06),(-.29,0,.14),(-.27,0,.30),(-.10,0,.36),(.04,0,.29)],.020,"glans",ROOD,10); p.ball((.0,.172,.15),.05,"glans",WIT,12,6); p.ball((.0,-.172,.15),.05,"glans",WIT,12,6); return p
@deel
def Boomhut():
    """In the grown tree: a floor at 4.05 with a little house, a ladder at (1.7,-.2) and a slide that goes round once (the same line as tree::Sits)."""
    p=Part()
    for k in range(9): y=-1.2+k*.3; w=1.35*math.sqrt(max(.1,1-(y/1.55)**2)); p.box(-w,w+.15,y-.14,y+.14,3.97,4.05,"verf",[HOUTL,HOUT,"#c98a4a"][k%3],.015)
    for s in (1,-1): p.cyl((.9*s,.0,3.95),(.25*s,-.05,2.9),.06,"verf",HOUTD,10); p.cyl((0,.9*s,3.95),(.05,.2*s,2.9),.06,"verf",HOUTD,10)
    # The house stands at the back; the front is open, there he sits.
    for s in (1,-1): p.box(-1.15,.15,s*.95-.04,s*.95+.04,4.05,5.0,"verf","#ff9a4a" if s>0 else "#4ab8f0",.02); p.box(-.75,-.25,s*.95-.06,s*.95+.06,4.42,4.80,"licht","#ffe9a8",.02)
    p.box(-1.19,-1.11,-.95,.95,4.05,5.0,"verf","#ffd23a",.02)
    for s in (1,-1): q=Part(); q.box(-1.35,.40,-.02,1.28,-.035,.035,"verf",ROOD,.02); [q.box(-1.35,.40,.18+.26*k,.22+.26*k,.035,.05,"verf","#c82c36",.0) for k in range(4)]; p.put(q,[(0,0,5.52)],R=(rotx(-.52) if s>0 else rotz(PI)@rotx(-.52)@np.diag([1.,1.,1.]))) if s>0 else p.put(q.moved((0,0,0),PI),[(-.95,0,5.52)],R=rotx(.52))
    p.cyl((-.47,0,5.5),(-.47,0,6.0),.02,"verf",WIT,8); q=Part(); q.plate([(0,0),(.42,-.12),(0,-.26)],(),-.01,.02,"mat",GEEL); p.put(q,[(-.47,0,6.0)],R=NAARX)
    # A rail left and right, not where he sits or slides.
    for s in (1,-1): p.cyl((.2,1.28*s,4.05),(.2,1.28*s,4.62),.035,"verf",HOUTD,10); p.cyl((1.0,.95*s,4.05),(1.0,.95*s,4.62),.035,"verf",HOUTD,10); p.cyl((.2,1.28*s,4.60),(1.0,.95*s,4.60),.03,"verf",ROOD,10)
    # The ladder: foot at (1.62,-.2), top at the edge.
    for s in (1,-1): p.cyl((1.66,-.2+.24*s,0),(1.50,-.2+.24*s,4.5),.035,"verf",HOUTL,10)
    for k in range(14): z=.25+k*.28; p.cyl((1.66-.0355*z,-.44,z),(1.66-.0355*z,.04,z),.026,"verf",ROOD if k%2 else GEEL,10)
    e=np.linspace(0,1,46); b=1.1+e*4.4; f=lambda q: q*q*(3-2*q); rr=1.9+1.5*f(np.clip(e*1.2,0,1)); z=4.5*(1-e)*(1-.06*np.sin(e*9))-.42*(1-e)-.02; M=np.stack([rr*np.cos(b),rr*np.sin(b),z],1); T=np.gradient(M,axis=0); T/=np.linalg.norm(T,axis=1)[:,None]; N=np.stack([np.cos(b),np.sin(b),0*b],1)
    c=np.linspace(-1.35,1.35,11); P=np.stack([M+N*(.44*math.sin(q))+np.array([0,0,1.])*(.40*(1-math.cos(q))+.02) for q in c],1); p.sheet(P,"glans","#ffc21e",None,True,False,False,two=True); p.sheet(P-np.array([0,0,.03]),"glans","#e89a10",None,True,False,False,two=True)
    for q in (c[0],c[-1]): p.pipe(M+N*(.44*math.sin(q))+np.array([0,0,1.])*(.40*(1-math.cos(q))+.02),.035,"glans",ROOD,8)
    for i in (8,20,32): p.cyl(M[i]+np.array([0,0,0]),(M[i][0],M[i][1],0),.05,"verf","#e8edf4",10)
    return p

# ---------------------------------------------------------------- the book on its stand
@deel
def Lezenaar():
    """He reads from the side of +x."""
    p=Part(); p.lathe([(.01,0),(.27,0),(.28,.04),(.16,.09),(.06,.16),(.045,.5),(.055,.62),(.045,.74),(.07,.86)],"verf",HOUT,26); q=Part(); q.box(-.24,.24,-.36,.36,-.02,.02,"verf",HOUTL,.02); q.box(.20,.25,-.36,.36,.0,.06,"verf",HOUTD,.01)
    for s in (1,-1):
        u=np.linspace(0,1,9); P=np.stack([np.stack([x*np.ones(9),s*(.005+.31*u),.035+.055*np.sin(PI*u**.7)*(1-.35*u)],-1) for x in (-.20,.18)]); q.sheet(P,"mat","#fff6df",None,True,False,False,two=True); P2=P.copy(); P2[...,2]-=.018; P2[...,1]*=1.05; P2[...,0]*=1.06; q.sheet(P2,"verf",ROOD,None,True,False,False,two=True)
        for k,(x,y,m) in enumerate(((-.10,.10,.030),(-.08,.21,.026),(.06,.12,.032),(.07,.22,.024))): q.ball((x,s*y,.092-.05*(y-.1)),m,"mat",["#ff6a5a","#5ab8f0","#ffc83a","#6cc654"][(k+(s>0))%4],12,4)
    p.put(q,[(.02,0,.95)],R=roty(.45)); p.pipe([(.05,.02,.97),(.20,.03,.90),(.27,.02,.74)],.010,"mat",ROOD,6)
    for s in (1,-1): p.pipe([(-.18,.33*s,1.03),(-.20,.36*s,1.35),(-.10,.33*s,1.52)],.014,"glans",GOUD,8)
    p.pipe([(-.10,-.33,1.52),(-.10,0,1.58),(-.10,.33,1.52)],.014,"glans",GOUD,8); q=Part(); q.lathe([(.01,.0),(.05,.02),(.075,.09),(.05,.16),(.01,.18)],"licht","#ffe08a",18); p.put(q,[(-.10,0,1.38)]); return p

# ---------------------------------------------------------------- his flag on a top
@deel
def Topvlag():
    p=Part(); r=np.random.default_rng(3)
    for k in range(13): a=k*2.4; q=.10+.24*((k*7)%13)/13; h=.26-.55*q; e=Part(); e.ball((0,0,0),1.,"mat",[STEEN,STEENL,STEEND][k%3],10,7); p.put(e,[(q*C(a),q*S(a),h)],scale=np.array([[.13,.11,.09]]),R=rotz(r.uniform(0,6)))
    p.cyl((0,0,0),(0,0,2.75),.030,"verf",WIT,12); 
    for k in range(5): p.lathe([(.032,.35+k*.5),(.032,.6+k*.5)],"verf",ROOD,12)
    p.ball((0,0,2.80),.07,"glans",GOUD,16,10); return p
@deel
def Topdoek():
    """The cloth, blowing to +x from the pole: with a laughing sun on it."""
    p=Part(); u=np.linspace(0,1,22); v=np.linspace(0,1,9); f=lambda a,b: np.stack([.03+1.25*a,.13*np.sin(a*8.)*a**.7+0*b,2.68-.80*b-.10*a*a+.03*np.sin(a*8+1)*a],-1); U,V=np.meshgrid(u,v,indexing="ij"); p.sheet(f(U,V),"mat",TINT(),None,True,False,False,two=True)
    def plaat(n,col,lift,x=0.,y=0.):          # a flat shape on both sides of the cloth, following its waves
        n=np.asarray(n,float)+np.array([x,y])
        for s in (1,-1):
            mid=n.mean(0); P=[f(.50+(mid[0]+(n[:,0]-mid[0])*k)/1.25,.50-(mid[1]+(n[:,1]-mid[1])*k)/.80)+np.array([0,lift*s,0]) for k in (0.,.35,.7,1.)]; p.sheet(np.stack(P),"mat",col,None,False,False,True,two=True)
    ring=lambda r,n=28: np.array([(r*C(k*2*PI/n),r*S(k*2*PI/n)) for k in range(n)])
    for k in range(9):
        a=k*2*PI/9+.17; plaat([(.205*C(a-.24),.205*S(a-.24)),(.205*C(a+.24),.205*S(a+.24)),(.315*C(a),.315*S(a))],"#ff9a2a",.012)
    plaat(ring(.190),"#ffd23a",.017)
    for s in (1,-1): plaat(ring(.026,14)*np.array([.8,1.25]),"#3a2a2a",.023,s*.068,.045); plaat(ring(.030,14),"#ff9a7a",.021,s*.122,-.025)
    lach=[(.085*C(a),-.020+.080*S(a)) for a in np.linspace(PI*1.08,PI*1.92,12)]; plaat(lach,"#a83232",.023)
    return p

# ---------------------------------------------------------------- in the garden: brought home from the great deeds
@deel
def Landingsplek():
    p=Part(); p.lathe([(.01,.0),(1.75,.0),(1.80,.05),(1.72,.13),(1.60,.14),(.01,.14)],"verf","#dfe5ee",56); p.lathe([(1.25,.142),(1.25,.152),(1.45,.152),(1.45,.142)],"verf",ORANJE,56)
    q=Part(); 
    for k in range(3): b=k*2*PI/3; vlak(p,[(-.10,.35),(.10,.35),(.10,.95),(.24,.95),(0,1.18),(-.24,.95),(-.10,.95)],.142,.152,"verf",BLAUW,rotz(b),(0,0,0))
    for k in range(12): b=k*2*PI/12; p.ball((1.66*C(b),1.66*S(b),.15),.055,"licht",["#ffcf4a","#5ad0ff","#ff7ab8"][k%3],12,8)
    return p
@deel
def Zwembad():
    """A paddling pool to blow up: two rings, water at .34."""
    p=Part(); a=np.linspace(0,2*PI,61)[:-1]
    for z,c in ((.12,"#4ab8f0"),(.33,"#ffd23a"),(.50,"#ff7ab0")): p.pipe(np.stack([1.95*np.cos(a),1.95*np.sin(a),0*a+z],1),.125,"glans",c,14,True)
    w=np.linspace(0,1,8); P=np.stack([np.stack([1.9*q*np.cos(a),1.9*q*np.sin(a),.34+.014*np.sin(q*18+np.sin(a*3))],-1) for q in w]); p.sheet(P,"glans","#5ccdf4",None,True,False,True,two=True); p.lathe([(.01,.02),(1.9,.02)],"mat","#4ab8f0",40)
    for k in range(10): b=k*2*PI/10; p.ball((2.07*C(b),2.07*S(b),.33),.045,"glans",WIT,10,6)
    p.cyl((2.05,.3,.14),(2.16,.32,.14),.03,"glans",WIT,10); return p
@deel
def Schelp():
    """A shell as large as he is; the opening looks to +x."""
    p=Part(); n=26; seg=150; t=np.linspace(0,1,seg); th=t*2*PI*3.3; g=np.exp(-1.28*t*2.1); a=np.arange(n)/n*2*PI; c=np.stack([-.95*(1-g)*.2-.10+0*t,.55*g*np.sin(th),.52*g*np.cos(th)],1); r=.50*g
    ax=np.stack([-1.15*(1-g),.42*g*np.sin(th+.3),.62+.42*g*np.cos(th+.3)],1); P=np.zeros((seg,n,3)); 
    for i in range(seg):
        rad=np.array([0,S(th[i]+.3),C(th[i]+.3)]); ri=r[i]*(1+.06*np.sin(a*9)); P[i]=ax[i]+np.outer(ri*np.cos(a),rad)+np.outer(ri*1.15*np.sin(a),np.array([1.,0,0]))
    P[...,2]=np.maximum(P[...,2],.02+.02*np.sin(P[...,1]*20)); st=(np.sin(np.arange(seg-1)*.42)>.35)[:,None]&np.ones(n,bool)[None]; p.sheet(P,"glans",np.where(st[...,None],rgb("#ff9a7a"),rgb("#ffe6c8")).astype(F),None,True,False,True,two=True)
    m=ax[0]; 
    for k in range(4): q=Part(); q.lathe([(.46-.10*k,0),(.36-.10*k,-.02)],"glans",["#ffc0c8","#ffaab8","#f58aa0","#d86a86"][k],28); 
    b=np.linspace(0,2*PI,33)[:-1]; rad=np.array([0,S(.3),C(.3)]); p.pipe(np.stack([P[0][int(j*n/32)%n] for j in range(32)]),.055,"glans","#ffd6c8",8,True)
    for k in range(7): e=(k*21)%110+8; rad=np.array([0,S(th[e]+.3),C(th[e]+.3)]); o=ax[e]+rad*r[e]*1.02; 
    for s,(x,y) in enumerate(((.6,.75),(.3,-.9),(-.9,.7))): bloempje(p,(x,y,.05),.05,["#ff8ab8","#ffe08a","#9ad0ff"][s])
    return p
@deel
def Telescoop():
    """Looks to +x and up; he stands on the side of -x."""
    p=Part()
    for k in range(3): a=k*2*PI/3+PI/3; p.cyl((.62*C(a),.62*S(a),0),(.08*C(a),.08*S(a),1.18),.042,"verf",HOUTL,12,.036); p.ball((.62*C(a),.62*S(a),.03),.06,"glans",ZWART,12,8); p.cyl((.33*C(a),.33*S(a),.62),(0,0,.66),.015,"glans",GOUD,8)
    p.lathe([(.01,1.10),(.13,1.10),(.14,1.20),(.08,1.27),(.06,1.34)],"glans",GOUD,22); q=Part(); q.lathe([(.01,-.72),(.050,-.72),(.060,-.60),(.052,-.58),(.075,-.50),(.085,-.10),(.115,-.08),(.115,.0),(.105,.02),(.125,.55),(.160,.57),(.165,.80),(.150,.82),(.140,.78)],"glans","#3a5ad8",30); q.lathe([(.14,.775),(.01,.79)],"glans","#bfe6ff",26)
    for z,r in ((-.52,.082),(-.04,.122),(.56,.166),(.80,.172)): a=np.linspace(0,2*PI,29)[:-1]; q.pipe(np.stack([r*np.cos(a),r*np.sin(a),0*a+z],1),.018,"glans",GOUD,8,True)
    for k in range(9): b=k*2.4; z=.05+.055*k; q.ball((.112*C(b),.112*S(b),z),.016,"licht","#fff0a0",8,6)
    p.put(q,[(0,0,1.45)],R=along((0,0,0),(1.,0,.62))); return p

if __name__=="__main__": go(parts,dict(Kwast="#ff7ab8",Verfpot="#3aa8ff",Klodder="#ffd23a",Laken="#e8463c",PopJas="#ee3b45",PopBroek="#2f6fd8",PopHoofd="#ffc9a0",PopMuts="#2f8fe8",Topdoek="#3a9af0"))
