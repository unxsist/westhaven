"""The red desert: saguaros, Joshua trees, twisted junipers, cottonwoods along the river, and what blooms between them."""
import numpy as np
from zuid import *
from grow import unit,bezier,UP,ball,frame


# ------------------------------------------------------------------ what flesh and thorns are made of
def spines(p,path,rad,ribs,depth,step,size,paint="doorn",each=3):
    """A pale star of thorns on the crest of every rib."""
    r=p.rng; path=np.asarray(path); run=np.concatenate([[0],np.cumsum(np.linalg.norm(np.diff(path,axis=0),axis=1))]); s=np.arange(step,run[-1]-.02,step); n=len(s)
    d=unit(np.gradient(path,axis=0)); a=np.empty_like(path); ref=np.array([1.,0,0]) if abs(d[0,0])<.8 else np.array([0,1.,0]); a[0]=unit(ref-d[0]*(d[0]@ref))
    for k in range(1,len(path)): a[k]=unit(a[k-1]-d[k]*(d[k]@a[k-1]))
    b=np.cross(d,a); f=lambda X:np.stack([np.interp(s,run,X[:,j]) for j in range(3)],1); A,B,C,D=f(a),f(b),f(path),f(d); R=np.interp(s,run,rad)
    for k in range(ribs):
        w=2*np.pi*k/ribs; o=unit(np.cos(w)*A+np.sin(w)*B); side=np.cross(D,o); q=C+o*(R*(1+depth)*.985)[:,None]+D*r.normal(0,step*.12,(n,1))
        for j in range(each): v=unit(o*.55+(D*np.cos(j*2.1+k)+side*np.sin(j*2.1+k))+r.normal(0,.2,(n,3))); p.leaves(q,v,unit(np.cross(v,side)+1e-6),size*r.uniform(.7,1.2,n),size*.14,paint,1.,o,.6,0.,0.,.45,1.,.3,0.,slot="grow")
def flesh(p,path,rad,ribs,depth=.09,paint="saguaro",sides=None,step=.11,size=.055,lo=.16,hi=.86,each=3,thorn="doorn"):
    """A cactus stem with ribs, round at the end."""
    path=np.asarray(path,float); rad=np.asarray(rad,float)*np.ones(len(path)); d=unit(path[-1]-path[-2]); z,m=round_end(rad[-1]*1.15,6); P=np.concatenate([path,path[-1]+d*z[:,None]]); R=np.concatenate([rad,rad[-1]*m]); w=ribs/1.
    crest=lambda run,a:1+depth*(2*np.abs(np.cos(a*w/2))**.75-1.)
    loft(p,P,R,"grow",sides or ribs*4,crest,paint=paint,light=lambda run,a,S:lo+(hi-lo)*np.clip((S-1+depth)/(2*depth),0,1)**.8-.06*np.sin(run*2.1+a),ao=lambda run,a:np.clip(.62+.25*run,0,1)*(.55+.45*np.abs(np.cos(a*w/2))**.6)); spines(p,P[:-3],R[:-3],ribs,depth*.95,step,size,thorn,each); return P[-1],d
def bloom(p,at,ax,R,petals,paint,heart="honey",cup=.35,rows=2):
    """A flower with several rows of petals."""
    r=p.rng; A,B=frame(np.asarray(ax,float)[None]); A,B=A[0],B[0]; ax=unit(np.asarray(ax,float)); at=np.asarray(at,float)
    for j in range(rows):
        a=np.arange(petals)*2*np.pi/petals+j*np.pi/petals; o=np.cos(a)[:,None]*A+np.sin(a)[:,None]*B; c=cup+.55*j; p.leaves(at+o*R*.10+ax*R*.10*j,unit(o+ax*c),unit(ax-o*.4),R*(1-.12*j)*r.uniform(.92,1.06,petals),R*.42,paint,.75+.25*(j==0),ax,.45,.25,-.10,.35,.95,.55,.15,slot="grow",detail=True)
    p.lathe([(R*.18,0,.4),(R*.20,R*.16,.7),(R*.08,R*.26,1.),(0,R*.27,1.)],heart,at,8,ax,slot="grow")
def bowed(a,out,up,z0,H,k=15):
    """The arm of a saguaro: out of the trunk, round the corner, and up."""
    o=ring(a); t=np.linspace(0,1,k); bend=np.minimum(t/.42,1)*np.pi/2; x=np.where(t<.42,np.sin(bend),1.)*out; z=np.where(t<.42,(1-np.cos(bend))*out*.75,out*.75+(t-.42)/.58*(up-out*.75)); return UP*(z0-.05)+o*x[:,None]+UP*z[:,None]

def saguaro(p,H,R,arms,flowers,hollow=1):
    r=p.rng; z=np.linspace(-.35,H-R,20); t=np.clip(z/H,0,1); w=np.stack([.10*np.sin(z*.55+r.uniform(0,6)),.10*np.sin(z*.45+r.uniform(0,6)),z],1); w[:,:2]-=w[2,:2]; rad=R*(.78+.30*np.sin(np.clip(t*1.1+.18,0,1)*np.pi)**.8)*(1-.10*t); ends=[flesh(p,w,rad,17,step=.13)]
    for z0,a,out,up,rr in arms:
        c=bowed(a,out,up,z0,H)+[np.interp(z0,z,w[:,0]),np.interp(z0,z,w[:,1]),0]; q=np.linspace(0,1,len(c)); ends.append(flesh(p,c,rr*(.72+.34*np.sin(np.clip(q*1.05+.06,0,1)*np.pi)**.6),13,step=.13))
    # A crown of white flowers, and red fruit where one was.
    for (e,d),R_ in zip(ends,[R]+[q[4] for q in arms]):
        for k in range(flowers): a=k*2.39996+r.uniform(-.2,.2); u=.35+.75*((k+.5)/max(1,flowers)); o=ring(a); ax=unit(o*u+UP); q=e-UP*R_*1.15+o*R_*np.sin(u*1.3)*1.02+UP*R_*1.15*np.cos(u*1.3); (bloom(p,q,ax,.085,9,"white","yellow") if k%4 else p.lathe([(.012,-.02,.3),(.034,.02,.5),(.036,.06,.75),(.016,.085,.95),(0,.09,1.)],"hibis",q,7,ax,slot="grow"))
    # Holes where the owls live.
    for k in range(hollow):
        h=H*(.62+.13*k); a=r.uniform(0,6.28); o=ring(a); c=np.array([np.interp(h,z,w[:,0]),np.interp(h,z,w[:,1]),h])+o*np.interp(h,z,rad)*1.0; p.lathe([(.155,-.04,.55),(.150,.060,.65),(.115,.085,.75),(.090,.060,.35),(.075,.010,.05),(0,.0,.01)],"thatch",c,16,o,slot="grow"); p.lathe([(.082,.018,.02),(0,.020,.01)],"zwart",c,14,o,slot="grow")

@model("cactus_saguaro_a","cactus_saguaro_b","cactus_saguaro_c","cactus_saguaro_d")
def saguaros(p,i):
    if i==0: saguaro(p,8.6,.34,[(2.9,.3,1.15,3.6,.235),(3.7,2.6,1.05,2.7,.22),(4.4,4.5,.95,2.3,.20)],9,2)
    elif i==1: saguaro(p,10.6,.40,[(3.2,.0,1.35,4.9,.26),(3.6,1.5,1.2,4.1,.24),(4.6,3.1,1.25,3.5,.24),(4.1,4.6,1.1,3.,.22),(6.0,2.3,.95,2.2,.19),(6.4,5.3,.9,1.7,.18)],11,2)
    elif i==2: saguaro(p,5.2,.30,[(2.2,3.4,.85,1.6,.18)],7,0)
    else: saguaro(p,3.1,.27,[],6,0)

@model("cactus_saguaro_dood")
def skelet(p,i):
    """A saguaro that fell long ago: a cage of grey ribs, half in the sand."""
    r=p.rng; L=5.6; n=13; x=np.linspace(-L/2,L/2,22); up=.13+.03*np.sin(x*2)
    for k in range(n):
        a=k*2*np.pi/n; s=slice(*sorted(r.choice(np.arange(0,22),2,replace=False)) ) if k%4==0 else slice(0,22); q=x[s]
        if len(q)<4: continue
        R=.25*(1-.25*np.abs(q/L*2)**3); c=np.stack([q,R*np.cos(a+q*.10),up[s]+R*np.sin(a+q*.10)],1)+r.normal(0,.008,(len(q),3)); loft(p,c,.020*(1+.3*np.sin(q*7+k)),"bark_dood",5,tile=(.3,.9))
    for a,l in ((.7,1.2),(2.2,.9)): c=bezier(np.array([.4,0,.2]),np.array([.4+np.cos(a)*l*.5,np.sin(a)*l*.6,.35]),np.array([.4+np.cos(a)*l*.7,np.sin(a)*l,.04]),8); loft(p,c,.03,"bark_dood",5,tile=(.3,.9)); loft(p,c+[.07,.03,.05],.02,"bark_dood",5,tile=(.3,.9))

@model("cactus_ton_a","cactus_ton_b")
def ton(p,i):
    """Barrel cactuses with golden thorns and a ring of flowers; one by itself, and a family."""
    r=p.rng
    for x,y,s in ([(0,0,1.)] if i==0 else [(0,0,.62),(.62,.22,.44),(-.34,.52,.50),(.10,-.55,.36),(-.55,-.20,.28)]):
        H=.95*s; R=.40*s; z=np.linspace(-.08,H-R*.7,9); q=np.clip((z+.08)/H,0,1); c=np.stack([0*z+x,0*z+y,z],1); e,_=flesh(p,c,R*np.interp(q,[0,.25,.6,1.],[.80,.97,1.03,.95]),21,.11,"vijgcactus" if i==0 else "saguaro",step=.055*s+.02,size=.075*s+.02,each=4,thorn="goudgras")
        for k in range(int(11*s)+3): a=k*2*np.pi/(int(11*s)+3); o=ring(a); bloom(p,e-UP*R*.16+o*R*.46,unit(o*.55+UP),.075*(.6+.4*s),9,("honey","roze_koraal","poppy")[k%3 if i==0 else 1],"yellow",.7)

def disc(p,c,up,face,w,h,t,paint,lo=.25,hi=.75):
    """The pad of a prickly pear: a thick egg-shaped leaf."""
    a=unit(up); f=unit(face-a*(face@a)); x=np.cross(a,f); nu,nv=13,16; u=np.linspace(.02,1,nu); v=np.linspace(0,2*np.pi,nv+1); W=w*.5*np.sin(np.clip(u*.93+.05,0,1)**.80*np.pi)**.62; W[-1]=.002; W[0]=w*.10; e=np.clip(W/(w*.5),0,1)**.45
    V=c+a*(h*u)[:,None,None]+x*(W[:,None]*np.cos(v))[...,None]+f*((t*.5*e)[:,None]*np.sin(v))[...,None]; N=unit(x*(np.cos(v)*t)[None,:,None]+f*(np.sin(v)*w*.9)[None,:,None]+a*(np.linspace(-.6,1.2,nu)*t*1.2)[:,None,None]); w1=nv+1; i,j=np.meshgrid(np.arange(nu-1),np.arange(nv),indexing="ij"); q=(i*w1+j).ravel(); T=np.concatenate([np.stack([q,q+1,q+w1+1],1),np.stack([q,q+w1+1,q+w1],1)])
    g=lo+(hi-lo)*(.35+.45*np.repeat(u,w1)+.2*np.abs(np.tile(np.cos(v),nu))); p.add("grow",V.reshape(-1,3),T,N.reshape(-1,3),np.stack([np.full(nu*w1,(p_col(paint)+.5)/128),np.clip(g+p.rng.uniform(-.08,.08),.02,.98)],1),None,np.stack([np.full(nu*w1,.9),np.ones(nu*w1)],1))
    return x,f,a
def p_col(n):
    import grow; return grow.COLUMN[n]
@model("cactus_vijg_a","cactus_vijg_b")
def vijg(p,i):
    """Prickly pear: pads on pads, yellow flowers along the rim, red figs."""
    r=p.rng; out=[]
    def pad(c,up,face,s,depth):
        w=.30*s*r.uniform(.9,1.15); h=.38*s*r.uniform(.9,1.1); x,f,a=disc(p,c,up,face,w,h,.055*s+.015,"vijgcactus"); m=7; u=r.uniform(.15,.92,m*2); v=r.uniform(-.8,.8,m*2); W=w*.5*np.sin(np.clip(u*.93+.05,0,1)**.8*np.pi)**.62
        for sd in (-1,1):
            q=c+a*(h*u)[:,None]+x*(W*v)[:,None]+f*sd*((.055*s+.015)*.5*np.sqrt(np.clip(1-v*v,0,1)))[:,None]
            for k in range(2): d=unit(f*sd+r.normal(0,.6,q.shape)); p.leaves(q,d,unit(np.cross(d,a)+1e-6),.045,.007,"doorn",1.,None,0,0,0,.6,1.,.3,0.,slot="grow")
        n=(3,2,2,0)[depth]
        for k in range(n):
            b=(k-(n-1)/2)*.75+r.uniform(-.25,.25); top=c+a*h*(.96-.22*abs(b))+x*w*.46*np.sin(b*1.1); d=unit(a*np.cos(b)+x*np.sin(b)*.95+f*r.uniform(-.5,.5)); d=unit(d+UP*.25)
            if depth<3 and r.random()<(1.,.85,.6)[depth]: pad(top,d,unit(f+x*r.uniform(-.9,.9)),s*r.uniform(.78,.98),depth+1)
        if depth>=2 or n==0:
            for b in np.linspace(-.8,.8,3):
                if r.random()<.42: q=c+a*h*(.99-.30*b*b)+x*w*.46*np.sin(b*1.2); d=unit(a+x*b*.8); (bloom(p,q+d*.03,d,.055,8,"yellow","honey",.7) if r.random()<.5 else p.lathe([(.010,-.01,.3),(.022,.02,.45),(.026,.05,.7),(.020,.068,.9),(0,.066,.6)],"roze_koraal",q,7,d,slot="grow"))
    for k in range((4,7)[i]): a=k*2.4; o=ring(a)*(.10+.16*k**.5); pad(o-UP*.05,unit(UP+ring(a)*.35),unit(np.cross(ring(a+r.uniform(-.7,.7)),UP)),(1.25,1.1)[i]*r.uniform(.85,1.1),0 if k<(3,5)[i] else 1)

@model("bush_ocotillo_a","bush_ocotillo_b")
def ocotillo(p,i):
    """A bundle of tall whips with red flames at the ends."""
    r=p.rng; n=(17,11)[i]; H=(4.1,2.9)[i]
    for k in range(n):
        a=k*2.39996+r.uniform(-.2,.2); o=ring(a); u=(k+.5)/n; L=H*r.uniform(.78,1.1); out=L*(.10+.42*u); c=bezier(o*.09-UP*.15,o*out*.42+UP*L*.55,o*out+UP*L*(1-.10*u),13)+np.cumsum(r.normal(0,.012,(13,3)),0); loft(p,c,np.linspace(.030,.010,13),"foliage",6,paint="salie",light=lambda run,ang,S:.30+.16*np.sin(run*23+ang*2),sway=.35)
        m=int(L*30); t=r.uniform(.10,.94,m); q,d=along(c,t); w=unit(np.cross(d,r.normal(0,1,(m,3)))); p.leaves(q+w*.02,unit(w+d*.5),unit(d+w*.2),.055*r.uniform(.7,1.2,m),.024,["vijgcactus","lime"],np.clip(.55+.45*t,0,1),unit(w+UP*.5),.5,.15,.1,.3,.85,slot="foliage",flutter=.7)
        e,d=along(c,np.linspace(.94,1.,2)); d=unit(d[1]); z=np.linspace(0,1,24); w=unit(np.cross(np.tile(d,(24,1)),r.normal(0,1,(24,3)))); p.leaves(c[-1]+d*(z*.30)[:,None]+w*.02,unit(w*(1.1-z)[:,None]+d*.55),unit(d-w*.3),.085*(1.15-.6*z),.022,["hibis","poppy","vuurkoraal"],1.,unit(w+UP*.3),.5,.2,-.1,.4,.95,slot="foliage",flutter=.8)

def dome(p,R,H,n,per,leaf,names,twig="thatch",stems_=16,spread=.10,top=1.,slot="foliage",lo=.28,hi=.85):
    """A low round shrub on twigs that show."""
    r=p.rng; a=r.uniform(0,6.28,n); u=r.random(n)**.55; d=R*np.sqrt(r.random(n)); h=H*np.sqrt(np.clip(1-(d/R)**2,0,1))*(.55+.45*u)*(1+.18*np.sin(a*3+1.)); Q=ring(a)*d[:,None]+UP*np.maximum(h,.05)[:,None]
    for k in range(stems_): e=Q[r.integers(0,n)]; p.tube(bezier(ring(k*2.4)*.05-UP*.08,e*[.45,.45,.35],e,6),np.linspace(.018,.004,6),4,slot,paint=twig,lo=.2,hi=.6)
    bunches(p,Q,unit(Q+UP*.2),per,leaf,names,np.array([0,0,H*.25]),np.array([R,R,H*.8]),spread,.6,.2,(.32,1.),slot=slot,lo=lo,hi=hi); return Q
@model("bush_salie_a","bush_salie_b","bush_salie_c")
def salie(p,i):
    """Sagebrush: grey and silver, in flower purple, and the brittle bush with its yellow daisies on long stalks."""
    r=p.rng; Q=dome(p,(.72,.62,.58)[i],(.68,.62,.55)[i],(720,600,520)[i],10,((.066,.026),(.062,.026),(.088,.042))[i],(["salie","salie","agave"],["salie","agave"],["salie","agave"])[i])
    if i==1:
        k=np.argsort(-Q[:,2]-r.random(len(Q))*.12)[:46]
        for q in Q[k]: h=r.uniform(.14,.26); d=unit(q*[.5,.5,1]+UP*.6); m=14; t=np.linspace(0,1,m); w=way(r,m); p.leaves(q+d*(t*h)[:,None],unit(w+d*.6),unit(UP+w*.2),.026,.020,["lilac","lilac","corn_blue"],1.,unit(w+UP),.5,.1,0.,.35,.95,slot="foliage",flutter=1.)
    if i==2:
        from math import pi
        for k in range(42): a=r.uniform(0,2*pi); u=np.sqrt(r.random()); o=ring(a)*u; q=o*.50+UP*.42*np.sqrt(1-.6*u*u); e=q+unit(o*.35+UP)*r.uniform(.12,.24); p.tube(np.stack([q,e]),[.003,.002],3,"foliage",paint="stem"); bloom(p,e,unit(o*.4+UP),.045,11,"yellow","honey",.1,1)

@model("agave_yucca_a")
def yucca(p,i):
    """A ball of green daggers and a tall white candle of bells."""
    r=p.rng; n=130; a=np.arange(n)*2.39996; t=np.linspace(1,0,n); el=-.05+1.45*(1-t); d=ring(a)*np.cos(el)[:,None]+UP*np.sin(el)[:,None]; p.leaves(d*.06+UP*.16,d,unit(np.cross(np.cross(d,UP)+1e-6,d)),r.uniform(.52,.70,n),.034,["joshua","joshua","agave"],np.clip(.35+.65*(1-t)**.6,0,1),unit(d+UP*.4),.4,.35,.02,.25,.9,.25,.10,slot="grow",detail=True)
    c=np.stack([.02*np.sin(np.linspace(0,3,14)),0*np.arange(14.),np.linspace(.1,2.5,14)],1); loft(p,c,np.linspace(.030,.010,14),"grow",7,paint="lime",light=lambda run,ang,S:.35+.25*np.sin(ang),sway=.2)
    m=190; u=np.linspace(0,1,m); z=1.05+1.45*u; o=ring(np.arange(m)*2.39996); L=.24*np.sin(np.clip(u*.9+.1,0,1)*np.pi)**.7*r.uniform(.5,1.1,m)+.03; q=o*L[:,None]+UP*z[:,None]
    for k in range(m):
        if k%2==0: p.tube(np.stack([UP*(z[k]-.02),q[k]+UP*.03]),[.004,.003],3,"grow",paint="lime")
    for j in range(5): w=ring(j*1.2566+np.arange(m)); p.leaves(q+UP*.03,unit(w*.45-UP),unit(w+UP*.2),.062,.040,["white","white","blossom"],np.clip(.75+.25*u,0,1),unit(o+w*.6+UP*.1),.5,.3,.1,.45,1.,slot="grow",flutter=.4)


# ------------------------------------------------------------------ trees of the dry land
def daggers(p,c,d,n,L,paint=("joshua","joshua","vijgcactus")):
    """The head of a Joshua tree: stiff green daggers all round, dead ones hanging under them."""
    r=p.rng; A,B=frame(np.asarray(d)[None]); A,B=A[0],B[0]; a=np.arange(n)*2.39996; u=(np.arange(n)+.5)/n; el=1.45-1.75*u; w=(np.cos(a)[:,None]*A+np.sin(a)[:,None]*B)*np.cos(el)[:,None]+d*np.sin(el)[:,None]; p.leaves(c+d*(.16*(1-u))[:,None]+w*.04,unit(w),unit(np.cross(np.cross(w,d)+1e-6,w)),L*r.uniform(.85,1.12,n),.034,list(paint),np.clip(1.-.55*u,0,1),unit(w+UP*.3),.45,.35,.0,.28,.95,.22,.12,slot="foliage",detail=True)
def thatch(p,c,rad,n,L):
    """Dead leaves that lie down along a branch: that is why it looks so shaggy."""
    r=p.rng; t=r.random(n); q,d=along(np.asarray(c),t); w=unit(np.cross(d,r.normal(0,1,(n,3)))); p.leaves(q+w*(np.interp(t,np.linspace(0,1,len(c)),rad)*.92)[:,None],unit(w*.42-d),unit(w+d*.3),L*r.uniform(.7,1.2,n),.030,["thatch","thatch","leaf_brown"],r.uniform(.45,.9,n),w,.5,.3,.05,.15,.75,.35,.05,slot="foliage")
@model("tree_joshua_a","tree_joshua_b","tree_joshua_c")
def joshua(p,i):
    """It throws up its arms like a man who calls for rain. Every fork is where it once bloomed."""
    r=p.rng; H=(1.9,1.35,2.0)[i]; depth=(4,3,1)[i]; first=(.21,.18,.16)[i]
    def arm(a,d,L,rad,k):
        e=a+d*L; c=bezier(a,(a+e)/2+r.normal(0,.07*L,3),e,8); rr=np.linspace(rad,rad*.86,8)*(1+(.75*np.exp(-np.linspace(0,L,8)/.28) if k==0 else 0)); loft(p,c,rr,"bark_cedar",12 if k==0 else 9,lambda run,ang:1+.10*np.sin(ang*5+run*9)*np.sin(run*13),tile=(.6,1.2)); 
        if k: thatch(p,c,rr*1.15,int(130*L*(.6+.2*k)),.26)
        if k>=depth: daggers(p,e,unit(d+UP*.25),84,.33); return e if r.random()<.5 else None
        n=2 if r.random()<.62 or k==0 and i!=0 else 3; ph=r.uniform(0,6.28); A,B=frame(d[None]); A,B=A[0],B[0]
        for j in range(n):
            w=ph+j*2*np.pi/n+r.uniform(-.35,.35); q=arm(e-d*rad*.5,unit(d*.62+(np.cos(w)*A+np.sin(w)*B)*.80+UP*.42),L*r.uniform(.52,.74) if k else r.uniform(.75,1.15),rad*.80,k+1)
            if q is not None and k+1>=depth and r.random()<.7: panicle(p,q+UP*.10)
    def panicle(p,q):
        m=60; u=np.linspace(0,1,m); o=ring(np.arange(m)*2.4); p.leaves(q+UP*(u*.36)[:,None]+o*(.09*np.sin(u*2.8+.3))[:,None],unit(o+UP*.5),unit(UP-o*.4),.085,.055,["white","blossom","lime"],1.,unit(o+UP*.5),.6,.3,0.,.45,1.,slot="foliage",flutter=.4)
    arm(np.array([0,0,-.2]),unit(np.array([.06,.03,1.])),H,first,0)

def twist(k,much,turn): return lambda run,ang:1+much*np.sin(ang*k+run*turn)+much*.5*np.sin(ang*(k*2+1)-run*turn*1.7)
@model("tree_jeneverbes_a","tree_jeneverbes_b","tree_jeneverbes_c")
def jeneverbes(p,i):
    """A juniper of a thousand years: a trunk like a wrung-out cloth, half dead and silver, half green."""
    r=p.rng; H=(5.2,4.2,6.4)[i]; lean=(.55,.95,.25)[i]; k=9; t=np.linspace(0,1,k); trunk=np.stack([lean*t**1.4*1.3+.12*np.sin(t*7),.22*np.sin(t*5+i),-.25+H*.36*t],1); top=trunk[-1]
    lobes=[(.2,.1,.72,1.35),(-.9,.8,.55,1.05),(1.25,-.5,.60,1.1),(.5,1.2,.50,.95),(-.3,-1.2,.52,1.)][:5]; goals=np.concatenate([cloud(r,95,top+[x*(1.,1.15,.9)[i],y*(1.,1.1,.9)[i],H*z*(1.,.85,1.1)[i]*.62],np.array([s,s,s*.72])*(1.,.95,1.1)[i],.6) for x,y,z,s in lobes])
    P,par=grow_to(r,trunk,goals,.24,99,.34,.02,.22); R,kids=wood(p,P,par,.011,2.2,(.30,.27,.34)[i],"bark_cedar",twist(3,.14,2.6),(.9,1.8),sides=26,wob=.5)
    Q,D=tufts(P,par,kids,R,.030,2,r,.34); Q[:,2]-=.05; bunches(p,Q,D,int(11500/len(Q))+4,(.135,.058),["jeneverbes","jeneverbes","holly"],top+[.1,.1,H*.30],np.array([2.0,2.0,1.6]),.13,.72,.25,(.20,1.),lo=.20,hi=.88,fold=.3,detail=False)
    k=r.permutation(len(Q))[:130]; b=Q[k]+r.normal(0,.10,(len(k),3))
    for q in b: p.lathe([(.0,-.018,.35),(.017,-.006,.55),(.015,.010,.8),(0,.018,.95)],"besjes" if "besjes" in GROWN else "corn_blue",q,5,slot="foliage")
    # Dead arms, silver.
    for j in range((5,7,4)[i]):
        a=r.uniform(0,6.28); s=trunk[r.integers(4,9)]; o=ring(a); L=r.uniform(.9,1.9); c=bezier(s,s+o*L*.5+UP*L*.18,s+o*L+UP*L*r.uniform(.25,.8),9)+np.cumsum(r.normal(0,.03,(9,3)),0); loft(p,c,np.linspace(.075,.010,9),"bark_dood",8,twist(3,.12,5.),tile=(.5,1.))
        for q in c[4:8]: e=q+unit(r.normal(0,1,3)+UP*.4)*r.uniform(.2,.5); loft(p,bezier(q,(q+e)/2+r.normal(0,.05,3),e,5),np.linspace(.022,.004,5),"bark_dood",4,tile=(.3,.8))
    for j in range(6): a=j*1.05+r.uniform(-.3,.3); o=ring(a); loft(p,bezier(o*.12+UP*.30,o*.42+UP*.10,o*r.uniform(.7,1.1)-UP*.22,7),np.linspace(.13,.05,7),"bark_cedar",8,twist(2,.12,4.),tile=(.6,1.2))
import grow as _g
GROWN=_g.COLUMN
@model("tree_jeneverbes_dood")
def snag(p,i):
    """Bare and silver, wrung by the wind: it stands on the rim of the canyon."""
    r=p.rng; t=np.linspace(0,1,12); trunk=np.stack([.9*t**1.5+.16*np.sin(t*8),.25*np.sin(t*5),-.25+3.1*t],1); goals=np.concatenate([cloud(r,34,[1.4,.3,3.9],(1.5,1.1,.9)),cloud(r,14,[-.5,.4,2.8],(.8,.7,.5)),cloud(r,12,[1.7,-1.1,2.7],(.7,.6,.4))]); P,par=grow_to(r,trunk,goals,.26,99,.40,.0,.30); wood(p,P,par,.013,2.1,.33,"bark_dood",twist(3,.20,3.4),(.8,1.6),sides=28,wob=.8)
    for j in range(6): a=j*1.05+r.uniform(-.3,.3); o=ring(a); loft(p,bezier(o*.12+UP*.34,o*.5+UP*.16,o*r.uniform(.8,1.5)-UP*.2,8),np.linspace(.15,.03,8),"bark_dood",9,twist(2,.15,5.),tile=(.6,1.2))
@model("tree_cottonwood_a","tree_cottonwood_b","tree_cottonwood_c")
def cottonwood(p,i):
    """The tree of the river: a broad crown that glitters, with a grey furrowed trunk that forks low. The third is gold."""
    r=p.rng; H=(15.5,12.,14.)[i]; W=(6.2,5.4,5.6)[i]; k=10; t=np.linspace(0,1,k); trunk=np.stack([.35*np.sin(t*2.2+i),.25*np.sin(t*3+i*2),-.3+H*.17*t],1); trunk[:,:2]-=trunk[0,:2]
    goals=np.concatenate([cloud(r,150,[W*x,W*y,H*z],(W*s,W*s,H*s*.40),.7) for x,y,z,s in ((.05,0,.72,.62),(-.48,.28,.55,.50),(.55,-.25,.52,.48),(.10,.60,.50,.46),(-.18,-.60,.56,.46),(.35,.35,.40,.34),(-.45,-.30,.38,.34))]); P,par=grow_to(r,trunk,goals,.62,99,1.05,.03,.16); wood_=wood(p,P,par,.020,2.3,(.66,.52,.58)[i],"bark_oak",twist(7,.05,.5),(1.4,2.8),sides=24,wob=.4)
    R,kids=wood_; Q,D=tufts(P,par,kids,R,.055,3,r,.75); bunches(p,Q,D,int(17000/len(Q))+1,(.27,.22),(["populier","populier","lime"],["populier","birch"],["gold","gold","populier"])[i],np.array([0,0,H*.60]),np.array([W*1.02,W*1.02,H*.40]),.30,.78,.15,(.28,1.),lo=.28,hi=.84,drop=.10,flutter=1.6)
@model("tree_cottonwood_dood")
def liggend(p,i):
    """A big one that lies: silver, hollow at the end, roots in the air. He walks over it."""
    r=p.rng; k=22; x=np.linspace(-4.6,4.4,k); c=np.stack([x,.35*np.sin(x*.35),.50+.05*np.sin(x*1.3)-.018*(x+4.6)],1); R=.56*(1-.055*(x+4.6)); gn=twist(6,.06,.7); loft(p,c,R,"bark_dood",36,gn,tile=(1.4,2.8)); loft(p,c[[-1,-3,-6]],R[[-1,-3,-6]]*[.99,.72,.5],"bark_dood",24,ao=lambda run,a:np.clip(.6-run*.4,.1,1),tile=(1.,2.))
    for j in range(13):
        a=j*.483*2; o=np.array([-.55*r.uniform(.3,1.),np.cos(a),np.sin(a)]); s=c[0]+np.array([0,np.cos(a),np.sin(a)])*.38; L=r.uniform(.8,1.7)*(1. if np.sin(a)>-.3 else .45); q=bezier(s,s+unit(o)*L*.55+r.normal(0,.12,3),s+unit(o+r.normal(0,.35,3))*L,9); loft(p,q,np.linspace(.20,.025,9),"bark_dood",9,twist(2,.12,5.),tile=(.6,1.2))
        for w in (4,6): e=q[w]+unit(r.normal(0,1,3))*r.uniform(.2,.5); loft(p,bezier(q[w],(q[w]+e)/2+r.normal(0,.06,3),e,5),np.linspace(.04,.008,5),"bark_dood",5,tile=(.4,.8))
    for x0,a,L in ((1.2,1.0,2.4),(2.6,2.3,1.9),(3.6,.5,1.6),(.2,2.7,1.1)): s=np.array([x0,.2*np.sin(x0),.62]); d=unit(np.array([.55,np.cos(a),np.sin(a)])); q=bezier(s,s+d*L*.5+[.1,0,.05],s+d*L+r.normal(0,.2,3),9); loft(p,q,np.linspace(.19,.05,9),"bark_dood",10,gn,tile=(.7,1.4))


# ------------------------------------------------------------------ what travels with him
@model("grass_goud_a","grass_goud_b")
def goud(p,i):
    """Golden bunch grass with plumes that catch the low sun."""
    r=p.rng
    for k in range((4,2)[i]):
        c=np.append(r.uniform(-.7,.7,2),-.03); n=(74,120)[i]; o=way(r,n); d=np.sqrt(r.random(n))*(.09,.13)[i]; p.blades(c+o*d[:,None],o,r.uniform(.30,.62,n)*(1.,1.35)[i],r.uniform(.006,.010,n),["goudgras","goudgras","straw"],r.uniform(.4,1.1,n),3,lo=.18,hi=.95)
        for j in range((7,15)[i]): b=way(r,1)[0]; h=r.uniform(.6,.9)*(1.,1.3)[i]; e=c+b*h*.34+UP*h; q=bezier(c,c+b*.04+UP*h*.6,e,6); p.tube(q,np.linspace(.0035,.0018,6),3,"grow",paint="straw",lo=.3,hi=.8,sway=.7); m=11; t=np.linspace(.70,1.03,m); f,g=along(q,np.clip(t,0,1)); w=way(r,m); p.leaves(f,unit(w*.45+g),unit(w+UP*.2),.085,.013,["doorn","goudgras"],1.,None,0,.1,.1,.55,1.,flutter=.9)
@model("flowers_woestijn_goud","flowers_woestijn_paars","flowers_woestijn_roze")
def superbloei(p,i):
    """After the rain the desert flowers: golden poppies, blue lupins and pink sand verbena."""
    r=p.rng; n=(74,34,70)[i]; q=np.concatenate([r.normal(0,.60,(n,2)),np.zeros((n,1))],1); m=(230,190,260)[i]; g=np.concatenate([r.normal(0,.55,(m,2)),np.zeros((m,1))],1); p.blades(g-UP*.02,way(r,m),r.uniform(.05,.14,m),r.uniform(.008,.016,m),["salie","vijgcactus","clover"],r.uniform(.5,1.2,m),2,lo=.3,hi=.8)
    if i==0:
        for c in q: h=r.uniform(.14,.27); d=unit(UP+r.normal(0,.22,3)); e=c+d*h; p.tube(np.stack([c,c+UP*h*.5,e]),[.003,.0028,.002],3,"grow",paint="stem",sway=.8); p.leaves(np.tile(e,(4,1)),unit(ring(np.arange(4)*1.571+r.uniform(0,6))*.9+d*.75),np.tile(d,(4,1)),.052,.062,["vuurkoraal","honey","honey"],1.,np.tile(d,(4,1)),.5,-.25,-.12,.4,.98,.6,.5,slot="grow",detail=True)
    elif i==1:
        for c in q: h=r.uniform(.22,.38); d=unit(UP+r.normal(0,.12,3)); p.tube(np.stack([c,c+d*h]),[.005,.003],4,"grow",paint="stem",sway=.8); m=40; t=np.linspace(.35,1.,m); o=ring(np.arange(m)*2.4); p.leaves(c+d*(h*t)[:,None]+o*.006,unit(o+d*.35),unit(d-o*.2),.030*(1.35-.8*(t-.35)/.65),.022,["lilac","corn_blue","lilac"],1.,unit(o+UP*.4),.5,.2,0.,.3,.98,.4,.5,slot="grow")
    else:
        for c in q: e=c+UP*r.uniform(.05,.12); k=12; b=ball(k*2,r)[:k]; p.leaves(e+b*.022,unit(b+UP*.1),unit(b+UP),.024,.020,["pink","roze_koraal","pink"],1.,unit(b),.5,.1,0.,.45,1.,.5,.4,slot="grow"); p.tube(np.stack([c,e]),[.003,.002],3,"grow",paint="stem")
@model("cactus_egel_a")
def egel(p,i):
    """Hedgehog cactuses: little barrels in a huddle, with flowers bigger than their heads."""
    r=p.rng
    for x,y,s in ((0,0,1.),(.20,.06,.85),(-.14,.15,.9),(.05,-.19,.75),(-.18,-.10,.65),(.24,-.13,.6)):
        z=np.linspace(-.04,.22*s,6); e,_=flesh(p,np.stack([0*z+x,0*z+y,z],1),.085*s*np.array([.8,.95,1,1,.95,.85]),11,.12,"saguaro",33,.035,.034,each=2)
        if s>.7: bloom(p,e-UP*.012,unit(np.array([x,y,.6])),.085,11,"orchidee","yellow",.45)
