"""What the stories for a hero need (IslandRegieHeld.cpp says where each has its origin): his star on the clouds, the kitten in its basket, the tram, the
bridge, the net, the elephant full of air, the kite, the drawing and the lamp in his garden. All of it our own. See basis.py."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from basis import *
from geheim import HOUT, HOUTD, HOUTL
parts={}
def deel(f): parts[f.__name__]=f; return f
S,C=math.sin,math.cos
FACE=np.array([[0,0,1.],[1,0,0],[0,1,0]])          # a plate that lies flat stands up and looks to +x: its x goes to y, its y to z

def rond(r,k=.56,n=5,turn=PI/2,stap=7,zacht=.16):
    """A star with round points, as a child cuts it."""
    P=sterrand(r,k,n,0,turn); out=[]
    for i in range(len(P)):
        a,b,c=P[i-1],P[i],P[(i+1)%len(P)]; u=b+(a-b)*zacht*(1.6 if i%2==0 else 1.); v=b+(c-b)*zacht*(1.6 if i%2==0 else 1.)
        for t in np.linspace(0,1,stap): out.append((1-t)**2*u+2*t*(1-t)*b+t*t*v)
    return np.array(out)
def staart(q,maat,mat,kleuren,z0=0.,z1=.02):
    """The three stripes behind his star, off to one side and upward: it always comes flying."""
    way=2.62; c,sn=math.cos(way),math.sin(way)
    for k,col in enumerate(kleuren):
        w=(k-1)*.40; lang=1.15-.25*abs(k-1); t=np.linspace(0,1,17); x=.62-.10*abs(k-1)+lang*t; y=w-.26*t*t; h=.125*(1.-t)**.8+.006
        N=np.stack([np.gradient(x),np.gradient(y)],1); N/=np.linalg.norm(N,axis=1)[:,None]; N=np.stack([-N[:,1],N[:,0]],1); P=np.stack([x,y],1); R=np.concatenate([P+N*h[:,None],(P-N*h[:,None])[::-1]]); R=np.stack([R[:,0]*c-R[:,1]*sn,R[:,0]*sn+R[:,1]*c],1)*maat
        if np.sum(R[:,0]*np.roll(R[:,1],-1)-np.roll(R[:,0],-1)*R[:,1])<0: R=R[::-1]
        q.plate(R,(),z0,z1,mat,col)

# ---------------------------------------------------------------- his star on the clouds
@deel
def Wolkster():
    """About one metre round, looks along +x."""
    p=Part(); L=rgb("#fff3c4",.85); q=Part(); q.plate(rond(.78),(),0,.004,"straal",L); p.put(q,[(0,0,.22)],R=FACE); q=Part(); staart(q,.78,"straal",[rgb("#ffe08a",.55),rgb("#fff3c4",.7),rgb("#ffe08a",.55)],0.,.004); p.put(q,[(0,0,.22)],R=FACE)
    # A soft edge: a wider one behind it, hardly there.
    q=Part(); q.plate(rond(.94),(),0,.004,"straal",rgb("#ffd97a",.22)); p.put(q,[(-.03,0,.22)],R=FACE); return p

# ---------------------------------------------------------------- the kitten and its basket
@deel
def Mand():
    p=Part(); n=48; a=np.arange(n)/n*2*PI
    for k in range(9):
        z=.05+.055*k; r=.36+.14*(k/8.)**.7; w=.018*np.cos(a*12+k*PI); p.pipe(np.stack([(r+w)*np.cos(a),(r+w)*np.sin(a),0*a+z],1),.034,"mat",["#d9a860","#c8924a"][k%2],7,True)
    p.lathe([(.01,.02),(.35,.02),(.37,.06),(.01,.06)],"mat","#b98442",32); t=np.arange(40)/40*2*PI; p.pipe(np.stack([.505*np.cos(t),.505*np.sin(t),0*t+.55+.012*np.sin(t*20)],1),.05,"mat",ROOD,10,True)
    huid(p,lambda P: bol(P,(0,0,.27),(.42,.42,.13)),(0,0,.27),.6,32,14,"mat","#ffe6b8")
    for k in range(4): b=k*PI/2+.78; p.ball((.42*C(b),.42*S(b),.545),.055,"glans",GEEL,14,9)
    return p
@deel
def Poesje():
    """Sits, looks along +x, half a metre high."""
    p=Part(); V,W,D="#f39a3c","#fff4e2","#d9742a"
    strepen=lambda P:(np.sin(P[...,2]*46.+P[...,0]*8.)>.62)&(P[...,0]<.05)
    lijf=lambda P: samen(.07,bol(P,(-.02,0,.13),(.15,.135,.14)),bol(P,(.04,0,.20),(.095,.09,.12)),staaf(P,(.06,.055,.13),(.12,.055,.02),.036,.034),staaf(P,(.06,-.055,.13),(.12,-.055,.02),.036,.034))
    huid(p,lijf,(0,0,.14),.5,44,30,"mat",meng([(None,V),(strepen,D),(lambda P:(P[...,0]>.085)&(np.abs(P[...,1])<.062)&(P[...,2]>.05),W),(lambda P:(P[...,0]>.09)&(P[...,2]<.045),W)]))
    kop=lambda P: samen(.035,bol(P,(.07,0,.385),(.135,.15,.125)),bol(P,(.165,.035,.350),(.05,.048,.040)),bol(P,(.165,-.035,.350),(.05,.048,.040)))
    huid(p,kop,(.07,0,.38),.4,48,32,"mat",meng([(None,V),(lambda P:(np.abs(np.sin(P[...,1]*52.))>.80)&(P[...,2]>.44)&(np.abs(P[...,1])<.09),D),(lambda P:(P[...,0]>.15)&(P[...,2]<.385),W)]))
    for s in (1,-1):
        huid(p,lambda P: samen(.02,staaf(P,(.055,.085*s,.46),(.045,.125*s,.575),.052,.014),staaf(P,(.055,.055*s,.47),(.045,.120*s,.565),.03,.012)),(.05,.10*s,.50),.2,20,14,"mat",V); huid(p,lambda P: staaf(P,(.088,.092*s,.475),(.070,.117*s,.535),.026,.010),(.08,.10*s,.50),.12,14,10,"mat","#ffb3b8")
        oog(p,(.182,.062*s,.405),.040,(1,.35*s,.06),"#3fae62",.55); [boog(p,[(.200,.05*s,.348+.012*k),(.222,.12*s,.352+.022*k)],.0035,"glans",WIT,5) for k in (-1,0,1)]
    p.ball((.214,0,.372),.016,"glans","#ff7f96",12,8); boog(p,[(.208,.028,.345),(.215,.012,.336),(.216,0,.344),(.215,-.012,.336),(.208,-.028,.345)],.005,"glans","#7a3a20",6)
    t=np.linspace(0,1,14); p.pipe(np.stack([-.13-.13*np.sin(t*2.2),.10*t+.03*np.sin(t*5),.07+.30*t**1.3],1),.032,"mat",V,10); p.ball((-.235,.072,.37),.036,"mat",W,14,9)
    a=np.arange(28)/28*2*PI; p.pipe(np.stack([.058+.10*np.cos(a),.097*np.sin(a),.272+.018*np.cos(a)*-1.],1),.015,"glans",BLAUW,8,True); p.ball((.165,0,.248),.024,"glans",GOUD,14,10); return p

# ---------------------------------------------------------------- the tram
@deel
def Tram():
    """Open at the sides, so that he sees who sits in it. 4.4 m long, the floor at .56; the front is +x."""
    p=Part(); R,W2,D="#e2403c","#fff6e0","#3a3f4c"
    p.box(-2.1,2.1,-.72,.72,.42,.56,"verf",D,.04)
    for s in (1,-1):
        p.box(-1.72,1.72,.70*s-.03,.70*s+.03,.52,1.02,"glans",R,.03); p.box(-1.74,1.74,.705*s-.045,.705*s+.045,1.00,1.07,"glans",GOUD,.02); p.box(-1.72,1.72,.705*s-.036,.705*s+.036,.70,.80,"glans",W2,.01)
        for x in (-1.72,-.58,.58,1.72): p.cyl((x,.70*s,1.0),(x,.70*s,2.42),.035,"glans",GOUD,12)
        for x in (-1.15,1.15): q=Part(); q.lathe([(.01,-.05),(.24,-.05),(.27,-.03),(.27,.03),(.24,.05),(.01,.05)],"glans",D,28); q.lathe([(.12,.052),(.10,.07),(.01,.075)],"glans",GOUD,20); p.put(q,[(x,.50*s,.25)],R=rotx(-PI/2*s))
    u=np.linspace(-1,1,13)
    for s in (1,-1):         # round fronts with a face: two lamps, and the bumper is a smile
        a=np.linspace(-PI/2,PI/2,25); q=[np.stack([s*(1.72+.46*np.cos(a)),.72*np.sin(a),0*a+z],1) for z in (.50,.60,1.02,1.08)]; P=np.stack(q,0)
        p.sheet(P,"glans",R,None,False,False,True,flip=s<0,two=True); boog(p,[(s*(1.72+.47*C(b)),.735*S(b),1.09) for b in np.linspace(-PI/2,PI/2,17)],.045,"glans",GOUD,8); boog(p,[(s*(1.75+.50*C(b)),.70*S(b),.60-.10*C(b)**2) for b in np.linspace(-1.05,1.05,13)],.045,"glans",W2,8)
        for y in (.30,-.30): o=(s*2.12,y,.86); p.ball(o,.125,"licht","#fff2b8",18,12); q=Part(); q.lathe([(.125,0),(.15,.02),(.15,.05),(.125,.06)],"glans",GOUD,24); p.put(q,[(s*2.09,y,.86)],R=roty(PI/2*s))
        for y in (.60,-.60): p.cyl((s*1.95,y,1.05),(s*1.86,y,2.42),.035,"glans",GOUD,10)
    # The roof: two rounds above each other, lamps along the edge, a bell and his sign on top.
    def dak(z,lx,ly,h,col,mat="verf"):
        a=np.linspace(0,2*PI,65)[:-1]; e=.32; t=np.linspace(0,1,9); X=np.sign(np.cos(a))*np.abs(np.cos(a))**e*lx; Y=np.sign(np.sin(a))*np.abs(np.sin(a))**e*ly; P=np.stack([np.stack([X*np.cos(q*PI/2)**.45,Y*np.cos(q*PI/2)**.45,0*a+z+h*np.sin(q*PI/2)],1) for q in t*.985]); p.sheet(P,mat,col,None,True,False,True,flip=True,two=True)
        p.sheet(np.stack([np.stack([X,Y,0*a+z],1),np.stack([X*.02,Y*.02,0*a+z],1)]),mat,col,None,True,False,True,two=True)
    dak(2.42,2.28,.86,.22,W2); dak(2.60,1.55,.50,.17,R,"glans")
    for s in (1,-1):
        for k in range(11): p.ball((-1.95+.39*k,.86*s,2.44),.045,"licht",["#ffd45a","#ff8ab0","#7ad8ff"][k%3],12,8)
    p.lathe([(.01,.20),(.05,.19),(.09,.12),(.14,.03),(.155,.0),(.13,.0)],"glans",GOUD,24,(1.35,0,2.80)); p.ball((1.35,0,2.80),.035,"glans",D,10,7)
    q=Part(); q.plate(rond(.22),(),-.025,.025,"licht","#fff0b0"); staart(q,.22,"licht",["#ffd45a"]*3,-.018,.018); p.put(q,[(.0,0,3.02)],R=rotz(PI/2)@FACE); p.cyl((0,0,2.74),(0,0,2.88),.03,"glans",GOUD,10)
    for x in (.55,-.60): p.box(x-.20,x+.20,-.60,.60,.56,.60,"mat","#8a5a34",.02)
    return p
# ---------------------------------------------------------------- the bridge, the net
@deel
def Plank():
    p=Part(); r=np.random.default_rng(3)
    for k,x in enumerate((-.19,.19)): p.box(x-.175,x+.175,-.70+.02*r.random(),.70-.02*r.random(),-.07,0,"mat",[HOUT,HOUTL][k],.018)
    for s in (1,-1): p.box(-.40,.40,.55*s-.05,.55*s+.05,-.12,-.07,"mat",HOUTD,.012); [p.ball((x,.55*s,.004),.020,"glans","#aeb6c4",8,5) for x in (-.19,.19)]
    return p
@deel
def Vangnet():
    """One metre round, hollow in the middle; the origin at the height of its edge."""
    p=Part(); h=lambda r: -.16*(1.-r*r); a=np.arange(60)/60*2*PI
    for k in range(1,6): r=k/5.; p.pipe(np.stack([r*np.cos(a),r*np.sin(a),0*a+h(r)],1),.030 if k==5 else .011,"mat",WIT if k==5 else "#e8f4ff",6,True)
    for k in range(16): b=k*PI/8; t=np.linspace(.04,1,8); w=.05*np.sin(t*PI)*(1 if k%2 else -1); p.pipe(np.stack([t*np.cos(b+w),t*np.sin(b+w),h(t)],1),.011,"mat","#e8f4ff",5)
    for k in range(8): b=k*PI/4; p.ball((1.02*C(b),1.02*S(b),.01),.075,"glans",[ORANJE,WIT][k%2],14,9)
    return p

# ---------------------------------------------------------------- the elephant full of air
@deel
def Luchtolifant():
    """Stands on the origin, 3.7 m high, looks along +x: a toy for the water, as big as a van."""
    p=Part(); T,T2,Y,Z="#35bfb4","#2aa79d","#ffd34a","#ff8fb4"
    lijf=lambda P: samen(.34,bol(P,(-.25,0,1.62),(1.52,1.12,1.10)),*[staaf(P,(x,y,1.1),(x*1.04,y*1.05,.30),.42,.40) for x in (.62,-1.10) for y in (.58,-.58)])
    stip=lambda P: np.min(np.stack([np.linalg.norm(P-np.array(c),axis=-1)-r for c,r in [((-.9,.85,2.25),.26),((-.2,1.05,1.75),.30),((-1.35,.70,1.5),.22),((-.55,.35,2.70),.26),((.3,.75,2.35),.20),((-.9,-.85,2.25),.26),((-.2,-1.05,1.75),.30),((-1.35,-.70,1.5),.22),((-.55,-.35,2.70),.26),((.3,-.75,2.35),.20),((-1.62,0,2.05),.24)]]),0)<0
    huid(p,lijf,(-.25,0,1.5),2.6,84,60,"glans",meng([(None,T),(stip,Y),(lambda P:P[...,2]<.12,Z),(lambda P:(P[...,2]<.95)&(np.abs(P[...,1])<.42),T2)]))
    kop=lambda P: samen(.22,bol(P,(1.32,0,2.42),(.86,.82,.84)),staaf(P,(1.95,0,2.25),(2.42,0,1.86),.40,.33))
    huid(p,kop,(1.35,0,2.4),1.7,64,44,"glans",T)
    t=np.linspace(0,1,24); R=np.stack([2.30+.62*np.sin(t*2.5),0*t,1.95-.42*np.sin(t*2.2)+1.75*t**2.1],1)
    n=22; a=np.arange(n)/n*2*PI; d=np.gradient(R,axis=0); d/=np.linalg.norm(d,axis=1)[:,None]; side=np.array([0,1.,0]); up=np.cross(d,side); rr=(.34-.14*t)*(1.+.055*np.sin(t*2*PI*7)); P=R[:,None]+rr[:,None,None]*(np.cos(a)[None,:,None]*side+np.sin(a)[None,:,None]*up[:,None]); p.sheet(P,"glans",T,None,True,False,True,flip=False,two=True); p.ball(R[-1],.215,"glans",Z,18,12)
    for s in (1,-1):
        oor=lambda P: samen(.10,bol(P,(.92,1.02*s,2.52),(.26,.66,.80)),bol(P,(.86,1.25*s,2.15),(.22,.45,.50))); huid(p,oor,(.90,1.08*s,2.45),1.3,40,28,"glans",meng([(None,T2),(lambda P:(P[...,0]>1.0)&(((P[...,1]-1.14*s)/.44)**2+((P[...,2]-2.42)/.58)**2<1.),Z)]))
        oog(p,(2.03,.40*s,2.72),.185,(1,.42*s,.12),"#3a5ad8",.50); boog(p,[(1.98,.25*s,2.98),(1.96,.42*s,3.04),(1.88,.58*s,2.99)],.028,"glans",T2); p.ball((1.98,.62*s,2.34),.13,"glans",Z,14,9)
        huid(p,lambda P: samen(.05,staaf(P,(2.10,.34*s,1.92),(2.45,.40*s,1.70),.12,.09),staaf(P,(2.45,.40*s,1.70),(2.70,.38*s,1.84),.09,.055)),(2.4,.38*s,1.76),.6,20,14,"glans",WIT)
        boog(p,[(x,1.135*s*math.sqrt(max(0,1-((x+.25)/1.56)**2)),1.62) for x in np.linspace(-1.60,.62,17)],.022,"glans",T2,6)
    boog(p,[(x,0,1.62+1.115*math.sqrt(max(0,1-((x+.25)/1.535)**2))) for x in np.linspace(-1.72,.72,21)],.024,"glans",T2,6); boog(p,[(-1.72,0,1.85),(-1.98,.06,1.72),(-2.10,-.05,1.45)],.055,"glans",T); p.ball((-2.11,-.05,1.38),.11,"glans",Y,12,8)
    p.lathe([(.01,.16),(.07,.15),(.075,.05),(.11,.03),(.12,0)],"glans",WIT,18,(-.95,0,2.62)); q=Part(); staart(q,.34,"glans",[Y,Y,Y],-.01,.01); q.plate(rond(.34),(),-.012,.012,"glans",Y); return p

# ---------------------------------------------------------------- the kite, and what the child drew
@deel
def Vlieger():
    """Looks along +x (that is its face, down to the child); the middle of the cross at the origin, the tail hangs below."""
    p=Part(); K=[ROOD,GEEL,BLAUW,GROEN]; top,l,r,o=(0,1.0),(-.78,.28),(.78,.28),(0,-1.15); m=(0,.28); pt=lambda q,b=0.: (b,q[0],q[1])
    bol2=lambda y,z: .16*(1.-(abs(y)/.8)**2)*(1.-min(1.,abs(z-.1)/1.2)**2)
    for k,(a,b) in enumerate([(top,l),(top,r),(o,l),(o,r)]):
        n=9; P=np.zeros((n,n,3)); 
        for i,u in enumerate(np.linspace(0,1,n)):
            for j,v in enumerate(np.linspace(0,1,n)): q=np.array(m)*(1-u)+u*(np.array(a)*(1-v)+np.array(b)*v); P[i,j]=(-bol2(*q),q[0],q[1])
        p.sheet(P,"mat",K[k],None,two=True)
    p.pipe([(-.175,0,1.02),(-.18,0,.28),(-.10,0,-1.17)],.018,"verf",HOUTL,8); t=np.linspace(-1,1,11); p.pipe(np.stack([-.17+.16*np.abs(t)**2,.80*t,0*t+.28],1),.016,"verf",HOUTL,8)
    for s in (1,-1): oog(p,(-.10,.24*s,.42),.105,(1,0,0),"#3a2a6a",.4)
    boog(p,[(-.12+.0*abs(y),y,.02-.13*(1-(y/.26)**2)) for y in np.linspace(-.26,.26,11)],.024,"glans",ZWART,7); rand=[(top),(l),(o),(r)]; boog(p,[(-.01,q[0],q[1]) for q in (top,l,o,r,top)],.018,"mat",WIT,6)
    t=np.linspace(0,1,26); T1=np.stack([-.05-.25*t,.22*np.sin(t*9.)*t**.6,-1.15-2.1*t],1); p.pipe(T1,.012,"mat",WIT,6)
    for k in range(6):
        c=T1[3+4*k]; 
        for s in (1,-1): q=Part(); q.lathe([(.012,0),(.085,.17),(.07,.185),(.01,.17)],"mat",K[(k+1)%4],12); p.put(q,[tuple(c)],R=rotx(-PI/2*s))
    return p
@deel
def Tekening():
    """Half a metre wide, looks along +x: himself in the air, with his star above him, in crayon."""
    p=Part(); p.box(-.008,0.,-.27,.27,-.20,.20,"mat","#fffdf4",.004); K="glans"; f=lambda pts,r,c: boog(p,[(.004,y,z) for y,z in pts],r,"mat",c,5)
    f([(-.24,-.15),(-.12,-.13),(0,-.155),(.12,-.13),(.24,-.15)],.011,GROEN); q=Part(); q.plate(rond(.062),(),0,.006,"mat",GEEL); p.put(q,[(.0,.15,.115)],R=FACE)
    a=np.linspace(0,2*PI,15); f([(-.02+.045*C(b),.075+.045*S(b)) for b in a],.007,"#d9742a"); f([(-.02,.03),(-.05,-.05)],.010,BLAUW); f([(-.03,.01),(.06,.055)],.008,"#d9742a"); f([(-.03,.01),(.055,-.01)],.008,"#d9742a"); f([(-.05,-.05),(-.13,-.075)],.009,BLAUW); f([(-.05,-.05),(-.115,-.115)],.009,BLAUW)
    f([(-.04,.02),(-.13,.05),(-.19,.02),(-.12,-.02),(-.05,-.02)],.009,ROOD); f([(-.035,.085),(-.034,.086)],.006,ZWART); f([(-.005,.085),(-.004,.086)],.006,ZWART); f([(-.038,.062),(-.02,.054),(-.002,.062)],.005,ZWART); f([(.13,-.12),(.13,-.06),(.18,-.02),(.23,-.06),(.23,-.12)],.007,PAARS); return p

# ---------------------------------------------------------------- the lamp in his garden
@deel
def Sterlamp():
    """1.35 m high: a drum on a fork that looks up, its glass is his star."""
    p=Part(); D="#39465e"; p.lathe([(.01,0),(.40,0),(.42,.05),(.36,.11),(.16,.16),(.10,.26),(.085,.52)],"glans",D,40); p.lathe([(.365,.108),(.385,.09),(.375,.115)],"glans",GOUD,40)
    a=np.linspace(PI,2*PI,17); p.pipe(np.stack([0*a,.36*np.cos(a),.86+.36*np.sin(a)],1),.042,"glans",D,12); [p.ball((0,.36*s,.88),.075,"glans",GOUD,16,10) for s in (1,-1)]
    q=Part(); q.lathe([(.01,-.27),(.16,-.26),(.25,-.17),(.285,0),(.30,.22),(.325,.27),(.30,.285),(.275,.24)],"glans","#4b79d8",44); q.lathe([(.275,.22),(.01,.225)],"mat","#1c2436",40); q.lathe([(.327,.245),(.345,.262),(.327,.285)],"glans",GOUD,44)
    q.plate(rond(.215),(),.228,.250,"licht","#fff0b0")
    p.put(q,[(0,0,.90)],R=roty(.62)); return p
if __name__=="__main__": go(parts,{"Vangnet":"#ffffff"})
