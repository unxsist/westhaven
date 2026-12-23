"""What rolls and flies: the balls of zuid::Round (their middle in the origin, as large as Kinds in IslandZuidRol.cpp says) and the birds, in three parts.
A bird looks along +x; its right wing is at Blender's -y, for the way into Unreal turns y round. The wings turn about the x axis, at the shoulder."""
import numpy as np
from zuid import *
from grow import unit,bezier,UP,ball,frame


def blob(p,R,paint,shape,light=lambda run,a,S:.5,sides=20,n=14,axis=0,long=1.):
    """A ball with a surface: shape(run,a) times the radius, along an axis."""
    t=np.linspace(0,np.pi,n); A=np.eye(3)[axis]; path=-np.cos(t)[:,None]*A*R*long; rad=np.maximum(np.sin(t)*R,.002); loft(p,path,rad,"grow",sides,shape,paint=paint,light=light,ao=lambda run,a:.9+0*run+0*a)
@model("rol_tumble")
def rol_tumble(p,i):
    """A tumbleweed: hundreds of bent twigs round nothing."""
    r=p.rng; b=ball(230,r)
    for k in range(230):
        s=unit(np.cross(b[k],r.normal(0,1,3))); q=b[k]*.40; e=unit(b[k]*.45+s)*.42*r.uniform(.85,1.08); p.tube(bezier(q*r.uniform(.25,.7),q*1.06,e,5),[.0065,.005,.004,.003,.0015],3,"grow",paint="thatch",lo=.35,hi=.95)
    c=ball(420,r); p.leaves(c*.41*r.uniform(.7,1.02,(420,1)),unit(np.cross(c,r.normal(0,1,(420,3)))),c,.05,.006,["straw","thatch","stro"] if "stro" in grow.COLUMN else ["straw","thatch"],1.,None,0,0,0,.5,1.,.3,.1)
@model("rol_noot")
def rol_noot(p,i):
    """A coconut: brown fur, three dark eyes."""
    r=p.rng; f=r.uniform(0,6.28,4); blob(p,.13,"coconut",lambda run,a:1+.018*np.sin(a*3+f[0])+.012*np.sin(a*19+run*40+f[1])+.010*np.sin(run*70+a*4),lambda run,a,S:np.clip(.45+(S-1)*14,.05,.95),26,18,long=1.12)
    b=ball(240,r); p.leaves(b*.129*[1.1,1,1],unit(b*.35+np.array([1.,0,0])*.9+r.normal(0,.35,b.shape)),b,.040,.004,["coconut","thatch"],1.,b,.5,0,0,.4,1.,.3,.1)
    for k in range(3): a=k*2.094; at=np.array([.139,np.cos(a)*.034,np.sin(a)*.034]); p.lathe([(.013,-.004,.05),(.010,.001,.02),(0,.001,.0)],"cocoa",at,8,unit(at))
@model("rol_puim")
def rol_puim(p,i):
    """A lump of pumice, full of holes: it floats."""
    r=p.rng; f=r.uniform(0,6.28,8); hole=lambda run,a:np.maximum(0,np.sin(a*7+f[0]+2*np.sin(run*22))*np.sin(run*58+f[1]+np.sin(a*3)))**2
    blob(p,.16,"grijs" if "grijs" in grow.COLUMN else "puff",lambda run,a:1+.10*np.sin(a*2+f[2])+.07*np.sin(a*3+run*17+f[3])-.13*hole(run,a),lambda run,a,S:np.clip(.62-.75*hole(run,a)+(S-1)*1.2,.02,.9),44,30,long=1.08)
@model("rol_sneeuwbal")
def rol_sneeuwbal(p,i):
    r=p.rng; f=r.uniform(0,6.28,6); blob(p,.17,"tulip_white",lambda run,a:1+.035*np.sin(a*3+run*9+f[0])+.022*np.sin(a*7-run*31+f[1])+.012*np.sin(a*13+run*60),lambda run,a,S:np.clip(.86+(S-1)*3,.3,1),30,20)
@model("rol_dennenappel")
def rol_dennenappel(p,i):
    """A pine cone, open: scales in spirals."""
    r=p.rng; n=130; k=np.arange(n); a=k*2.39996; x=np.linspace(-.085,.095,n); u=(x+.085)/.18; R=.045*np.sin(np.pi*np.clip(u*.86+.08,0,1))**.7; o=np.stack([0*a,np.cos(a),np.sin(a)],1); q=o*(R*.35)[:,None]+np.stack([x,0*x,0*x],1)
    p.lathe([(.004,-.088,.2),(.018,-.06,.2),(.022,0,.2),(.012,.06,.3),(0,.09,.3)],"cocoa",(0,0,0),9,(1,0,0)); d=unit(o+np.array([.55,0,0])*(.3+u)[:,None]); p.leaves(q,d,unit(np.array([[1.,0,0]])-o*.4),R*.95+.012,.030*(.6+.7*np.sin(np.pi*u)),["cone"] if "cone" in grow.COLUMN else ["thatch","needle"],np.clip(.5+u*.3,0,1),o,.4,.25,-.15,.25,.95,.7,0.)
@model("rol_kiezel")
def rol_kiezel(p,i):
    r=p.rng; f=r.uniform(0,6.28,5); blob(p,.08,"puff",lambda run,a:(1+.12*np.sin(a*2+f[0])+.05*np.sin(a*3+run*20+f[1]))*np.where(np.abs(np.sin(a))>.5,.86,1.),lambda run,a,S:np.clip(.35+.12*np.sin(run*50+a*2),.05,.9),20,14,long=1.15)


@model("rol_bel")
def rol_bel(p,i):
    """A bubble of mud, half out of it: one across at size 1. It shines on top and has a thick lip where it comes up."""
    z=np.linspace(0,np.pi/2,11); p.lathe([(.70,-.06,.18),(.62,.0,.25),(.54,.035,.34)]+[(max(.5*np.cos(v),.0006),.03+.44*np.sin(v),.42+.45*np.sin(v)**2) for v in z],"zwart",(0,0,0),26)


# ------------------------------------------------------------------ birds
#        body length, girth, wing, chord, tail, neck, legs; colours: back, belly, wing at the arm, wing in the middle, wing tip, tail, bill, head
BIRDS={"ara":(.30,.075,.50,.17,.46,.05,0,"poppy","poppy","hibis","yellow","zee","poppy","puff","poppy"),
       "wever":(.085,.030,.13,.065,.055,.01,0,"yellow","yellow","honey","olijf","cocoa","olijf","cocoa","cocoa"),
       "reiger":(.40,.080,.72,.26,.16,.34,.42,"white","white","white","white","white","white","yellow","white"),
       "duif":(.18,.060,.28,.12,.14,.02,0,"klei","roze_koraal","klei","puff","cocoa","puff","cocoa","klei"),
       "stern":(.20,.045,.46,.11,.22,.02,0,"white","white","puff","puff","cocoa","white","poppy","cocoa")}
def col(n): return n if n in grow.COLUMN else {"zee":"corn_blue","olijf":"palm2","klei":"thatch","roze_koraal":"pink"}.get(n,"puff")
def feathers(p,at,d,up,L,W,paint,lo,hi,fold=.10,drop=.06,wide=.46): n=len(at); p.leaves(at,d,np.tile(up,(n,1)) if np.ndim(up)==1 else up,L,W,[col(x) for x in ([paint] if isinstance(paint,str) else paint)],1.,None,0,fold,drop,lo,hi,wide,0.,detail=True,tone=.12)
def body(p,b):
    L,g,span,chord,tail,neck,legs,back,belly,c1,c2,c3,ct,bill,head=b; r=p.rng
    t=np.linspace(0,1,15); x=L*(.5-t)[::-1]; q=(x+L*.5)/L; rad=g*np.sin(np.pi*np.clip(q*.90+.05,0,1))**.75*(1.05-.2*np.abs(q-.55)); c=np.stack([x,0*x,g*.10*np.sin(q*3.1)],1)
    loft(p,c,rad,"grow",14,paint=col(back),light=lambda run,a,S:np.clip(.70+.05*np.sin(run*160+a*3),.05,.98))
    o=unit(np.stack([r.normal(0,1,240),r.normal(0,1,240),r.normal(0,1,240)],1)); k=r.uniform(.12,.95,240); e=np.stack([L*(k-.5),0*k,0*k],1)+np.stack([0*k,o[:,1],o[:,2]],1)/np.maximum(np.hypot(o[:,1],o[:,2]),.1)[:,None]*(np.interp(k,q,rad)*.96)[:,None]; under=e[:,2]<-.2*g; n=unit(e-np.stack([e[:,0],0*k,0*k],1))
    for m,paint in ((~under,back),(under,belly)): feathers(p,e[m],unit(np.array([-1.,0,0])+n[m]*.10),n[m],L*.17,L*.075,paint,.45,.95)
    # Neck, head, bill, eyes
    s=np.array([L*.44,0,g*.20]); h=s+(np.array([neck*.30,0,neck*.55]) if neck>.2 else np.array([neck+g*.35,0,g*.45])); hr=g*(.50 if neck>.2 else .72); m=s+np.array([neck*.42,0,neck*.10]) if neck>.2 else (s+h)/2
    p.tube(bezier(s-np.array([L*.10,0,0]),m,h,8),np.linspace(g*.62,hr*.72,8) if neck<=.2 else np.linspace(g*.55,hr*.55,8),10,"grow",paint=col(head if neck<=.2 else back),lo=.6,hi=.8); z=np.linspace(0,np.pi,9); p.lathe([(max(np.sin(v)*hr,.0008),-np.cos(v)*hr*1.15,.55+.25*np.sin(v)) for v in z],col(head),h,12,unit(np.array([1.,0,-.15])))
    f=h+np.array([hr*.85,0,-hr*.05]); hook=L==.30; w=(hr*.95 if hook else hr*2.6 if neck>.2 else hr*1.1); p.tube(bezier(f,f+np.array([w*.75,0,hr*(.25 if hook else 0)]),f+np.array([w*(.85 if hook else 1.),0,-hr*(1.05 if hook else .15)]),6),np.linspace(hr*(.55 if hook else .30),hr*.04,6),8,"grow",paint=col(bill),lo=.4,hi=.8)
    for sd in (-1,1):
        if hook: p.lathe([(hr*.55,-.001,.9),(hr*.45,hr*.10,.95),(0,hr*.12,1.)],"white",h+np.array([hr*.42,sd*hr*.70,0]),9,(0.35,sd,0))
        p.lathe([(hr*.20,0,.02),(hr*.17,hr*.13,.05),(0,hr*.18,.12)],"cocoa",h+np.array([hr*.45,sd*hr*.80,hr*.15]),8,(.3,sd,.1))
    # Tail: a fan, long in the middle with the macaw, forked with the tern
    n=9; u=np.linspace(-1,1,n); y=np.array([-L*.42,0,0]); fork=span==.46; TL=tail*(1.-.55*np.abs(u) if not fork else .55+.45*np.abs(u)); d=np.stack([-np.ones(n),u*(.20 if tail>L else .42),-.04+0*u],1); feathers(p,y+np.stack([0*u,u*g*.35,.012*(1-np.abs(u))],1),unit(d),np.array([0,0,1.]),TL,g*(.55 if tail<=L else .42),ct if L!=.30 else ["poppy","zee","poppy"],.35,.9)
    for sd in ((-1,1) if legs else ()): a=np.array([-L*.36,sd*g*.3,-g*.3]); p.tube(np.stack([a,a+np.array([-legs*.6,0,-.02]),a+np.array([-legs,0,-.01])]),[.008,.006,.005],5,"grow",paint="cocoa",lo=.1,hi=.3); feathers(p,np.tile(a+np.array([-legs,0,-.01]),(3,1)),unit(np.array([[-1,.3,0],[-1,0,0],[-1,-.3,0]])),np.array([0,0,1.]),.07,.012,"cocoa",.1,.3)
def wing(p,b,sd):
    """sd +1: the left wing (Blender's +y), -1: the right one. Primaries spread like fingers, two rows of coverts over them; a hand further on that bends a little."""
    L,g,span,chord,tail,neck,legs,back,belly,c1,c2,c3,ct,bill,head=b; r=p.rng; pointed=b[3]/b[2]<.3
    arm=lambda u:np.stack([L*.16+chord*(.34*np.sin(u*2.4)-(.60 if pointed else .22)*u*u),sd*(g*.55+span*u),g*.35+span*(.10*np.sin(u*2.2))],-1)
    t=np.linspace(0,.96,9); p.tube(arm(t),np.linspace(g*.30,g*.05,9),8,"grow",paint=col(c1),lo=.6,hi=.8)
    # Flight feathers: from the shoulder straight back, at the tip along the wing
    n=22; u=(np.arange(n)+.5)/n*.98; turn=np.clip((u-.45)/.55,0,1)**1.3*(1.30 if pointed else 1.05); d=np.stack([-np.cos(turn),sd*np.sin(turn),0*u-.02],1); l=chord*(.95+.35*np.sin(u*2.6))*(1+.5*np.clip(u-.6,0,1)*(2 if pointed else 1)); paint=np.array([c2]*n,dtype=object); paint[u>.52]=c3
    for name in dict.fromkeys(paint): m=paint==name; feathers(p,arm(u[m])+np.stack([0*u[m],0*u[m],-.004*np.arange(m.sum())/n],1),unit(d[m]),np.array([0,0,1.]),l[m],chord*.26,name,.30,.92)
    for row,(f,paint,k) in enumerate(((.62,c2,20),(.36,c1,20))):
        v=(np.arange(k)+.5)/k*.95; tt=np.clip((v-.45)/.55,0,1)**1.3*(1.2 if pointed else .95); e=np.stack([-np.cos(tt),sd*np.sin(tt),0*v],1)
        for up in (1,-1): feathers(p,arm(v)+np.array([0,0,up*(.004+.003*row)]),unit(e),np.array([0,0,float(up)]),chord*f*(1.05+.2*np.sin(v*2.6)),chord*.25,paint if up>0 else c1,.45,.95)
for name in BIRDS:
    model("vogel_%s_lijf"%name)(lambda p,i,b=BIRDS[name]:body(p,b)); model("vogel_%s_links"%name)(lambda p,i,b=BIRDS[name]:wing(p,b,1)); model("vogel_%s_rechts"%name)(lambda p,i,b=BIRDS[name]:wing(p,b,-1))
