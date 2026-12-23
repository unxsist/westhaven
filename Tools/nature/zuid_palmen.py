"""The palm beach: palms that lean over the water and drop their nuts, screw pines on stilts, sea grape, wood that the sea has washed white, shells."""
import numpy as np
from zuid import *
from grow import unit,bezier,UP,ball,frame
from zuid_woestijn import twist,dome,bloom
from zuid_blad import *
from zuid_moeras import stilts


@model("tree_kokos_a","tree_kokos_b","tree_kokos_c","tree_kokos_d","tree_kokos_e")
def kokos(p,i):
    """The coconut palm. It leans to +x: towards the sea. The last one lies almost flat, to sit on."""
    r=p.rng; H=(11.5,9.2,13.6,6.0,2.9)[i]; out=(3.6,4.6,1.6,1.1,6.4)[i]; n=34; t=np.linspace(-.05,1,n); u=np.maximum(t,0)
    if i==4: x=out*u**.85+.0; z=np.where(t<0,t*8,.15+1.05*np.sin(u*1.4)*.55+2.1*u**4.)
    else: x=out*(u**1.7*.75+.25*np.sin(u*np.pi*.5)**2) if i!=1 else out*(1.25*u-.25*u**2.6); z=H*(t if i!=1 else np.where(t<0,t,u**1.18))
    c=np.stack([x,.16*np.sin(u*4+i)*(1+.1*H),z],1); R=(.165,.17,.165,.13,.15)[i]; rad=R*(1-.35*u)*(1+.85*np.exp(-u*H/.45)); run=np.concatenate([[0],np.cumsum(np.linalg.norm(np.diff(c,axis=0),axis=1))])
    loft(p,c,rad,"bark_rings",18,lambda q,a:1+.030*np.abs(np.sin(q*9.5+.15*np.sin(a*2)))**.6+.03*np.sin(a*3+q*.7),tile=(.7,.9),ao=lambda q,a:.85+0*q+0*a); e=c[-1]; d=unit(c[-1]-c[-3]); d=unit(d*.55+UP*.75); A,B=frame(d[None]); A,B=A[0],B[0]
    # The heart: old leaf feet and brown cloth round it.
    for k in range(9): a=k*2.39996; o=np.cos(a)*A+np.sin(a)*B; p.tube(bezier(e-d*.18+o*.09,e+d*.10+o*.17,e+d*.42+o*.24,5),[.055,.060,.048,.036,.025],6,"foliage",paint="thatch",lo=.25,hi=.6)
    m=(25,23,25,18,20)[i]; L0=(3.5,3.4,3.6,2.7,3.1)[i]
    for k in range(m):
        a=k*2.39996; w=(k+.5)/m; o=np.cos(a)*A+np.sin(a)*B; o=unit(o*[1,1,.5]); L=L0*r.uniform(.90,1.08)*(1-.22*(w<.12)); el=1.30-1.75*w; s=e+d*.12+o*.10; q=bezier(s,s+unit(o*np.cos(el)+d*np.sin(el)+UP*.12)*L*.52,s+o*L*(.62+.26*np.sin(w*2.4))+UP*L*(.62-1.25*w-.10),13); old=w>.90
        frond(p,q,["thatch","leaf_brown"] if old else (["palm2","oerjong"] if w<.2 else ["palm","palm2","palm"]),L*.29,38,.062,.22,.90,ao0=.48,droop=.30+.45*w,rib=.026,paint="thatch" if old else "palm2",first=.17,sharp=.50)
    for k in range((9,8,10,6,5)[i]): a=k*.75+r.uniform(-.2,.2); o=np.cos(a)*A+np.sin(a)*B; q=e-d*.02+o*r.uniform(.20,.30)-UP*r.uniform(.05,.28); s=r.uniform(.105,.125); p.tube(np.stack([e+d*.12+o*.1,q+UP*s]),[.018,.012],4,"foliage",paint="honey"); p.lathe([(.01,s*1.25,.35),(s*.62,s*.95,.5),(s*.98,s*.25,.75),(s*.92,-s*.45,.6),(s*.45,-s*1.05,.4),(0,-s*1.15,.3)],("oerjong","oerjong","coconut","honey")[k%4],q,10,unit(UP+o*.4),slot="foliage",wob=.05)
@model("tree_pandan_a","tree_pandan_b")
def pandan(p,i):
    """The screw pine: a tent of stilts, arms with swords in a spiral, a fruit like an orange football."""
    r=p.rng; H=(5.2,3.6)[i]; z0=(.8,.5)[i]; n=12; z=np.linspace(z0*.8,H*.52,n); t=np.linspace(0,1,n); c=np.stack([.5*t**1.5,.12*np.sin(t*4),z],1); loft(p,c,np.full(n,(.115,.095)[i]),"bark_rings",12,tile=(.6,.8)); stilts(p,c,None,(16,12)[i],z0*.8,(2.0,1.3)[i],(1.15,.85)[i],-.25,81+i,(.040,.034)[i],.15,"bark_rings"); E=[]
    def arm(s,d,L,q,k):
        g=bezier(s,s+d*L*.55,s+d*L*.8+UP*L*.45,9); loft(p,g,np.linspace(q,q*.8,9),"bark_rings",9,tile=(.6,.8)); e=g[-1]; w=unit(g[-1]-g[-2])
        if k==0 or L<.5: E.append((e,w)); return
        for j in (-1,1): arm(e,unit(w+np.cross(w,UP)*j*.75+r.normal(0,.15,3)),L*.68,q*.8,k-1)
    for j in range(3): a=j*2.1+.4; arm(c[-1]-UP*.1*j,unit(ring(a)*.75+UP*.65),H*.24,.075*(1,.85)[i],(2,1)[i])
    for e,w in E:
        A,B=frame(w[None]); A,B=A[0],B[0]; m=34; k=np.arange(m); a=k*2.39996; u=k/m; o=np.cos(a)[:,None]*A+np.sin(a)[:,None]*B; L=(.95,.75)[i]*r.uniform(.85,1.1,m)
        for j in range(m): f=bezier(e+o[j]*.04-w*.10*u[j],e+unit(o[j]*(.5+.9*u[j])+w*(1.1-1.0*u[j]))*L[j]*.6,e+o[j]*L[j]*(.6+.3*u[j])+w*L[j]*(.55-.7*u[j])-UP*L[j]*(.15+.35*u[j]),5); d=unit(np.diff(f,axis=0)); p.leaves(f[[0,2]],np.stack([unit(f[2]-f[0]),unit(f[4]-f[2])]),np.tile(unit(w+UP*.4),(2,1)),np.array([np.linalg.norm(f[2]-f[0])*1.15,np.linalg.norm(f[4]-f[2])]),np.array([.075,.05]),["palm","agave","palm2"],.45+.55*(1-u[j]),None,0,.45,.05,.25,.9,wide=.5,slot="foliage",flutter=.5)
    for e,w in E[:2]:
        q=e-UP*.45+ring(1.)*.12; p.tube(np.stack([e,q+UP*.16]),[.02,.015],5,"foliage",paint="palm2"); b=ball(90,r); p.leaves(q+b*[.12,.12,.15],b,unit(np.cross(b,[.3,.2,1.])),.045,.045,["honey","vuurkoraal"],1.,b,.7,.0,-.3,.4,1.,.5,slot="foliage",flutter=0.); p.lathe([(.02,-.14,.3),(.10,-.09,.4),(.115,0,.5),(.10,.09,.5),(.02,.14,.4)],"vuurkoraal",q,12,slot="foliage")
@model("bush_zeedruif_a","bush_zeedruif_b")
def druif(p,i):
    """Sea grape: round leaves as big as plates with red veins, and blue grapes."""
    r=p.rng; Q=dome(p,(1.7,1.2)[i],(1.7,1.0)[i],(95,70)[i],(10,9)[i],((.19,.20),(.17,.18))[i],["oerjong","mangrove","baobab","leaf_red"][:3+i],"cocoa",16,.13,slot="foliage",lo=.25,hi=.9)
    for q in Q[r.permutation(len(Q))[:(16,10)[i]]]: [p.lathe([(.006,.016,.5),(.017,0,.7),(.006,-.016,.4)],"tulip_violet",q+np.append(r.normal(0,.025,2),-r.uniform(.02,.24)),6,slot="foliage") for _ in range(9)]
@model("bush_naupaka_a")
def naupaka(p,i):
    r=p.rng; Q=dome(p,1.15,.85,90,12,(.15,.065),["oerjong","lime","mangrove"],"thatch",16,.10,slot="foliage",lo=.3,hi=.92); [bloom(p,q*1.04,unit(q*[1,1,.4]+UP*.5),.045,5,"white","lelie",.4,1) for q in Q[r.permutation(len(Q))[:26]]]

@model("grass_strand_a","grass_strand_b")
def helm(p,i):
    r=p.rng; n=(120,80)[i]; H=(.72,.42)[i]; q=np.concatenate([r.normal(0,(.30,.40)[i],(n,2)),np.full((n,1),-.03)],1); p.blades(q,way(r,n),H*r.uniform(.6,1.1,n),r.uniform(.006,.011,n),["marram","dune","palm2"],r.uniform(.5,1.3,n),3,lo=.2,hi=.9); [p.tube(np.stack([q[k],q[k]+UP*H*.8,q[k]+UP*H*1.25+np.append(r.normal(0,.08,2),0)]),[.004,.003,.005],3,"grow",paint="straw",lo=.4,hi=.95,sway=.6) for k in range((10,6)[i])]
@model("flowers_strandwinde")
def winde(p,i):
    """Beach morning glory: long runners over the sand with purple trumpets."""
    r=p.rng
    for k in range(7):
        a=k*.9+r.uniform(-.2,.2); L=r.uniform(.9,1.6); t=np.linspace(0,1,12); g=ring(a)*(L*t)[:,None]+ring(a+1.57)*(.12*np.sin(t*7+k))[:,None]+UP*(.02+.012*np.sin(t*20))[:,None]; p.tube(g,np.linspace(.008,.003,12),3,"grow",paint="heliconia",lo=.2,hi=.5); m=16; s=np.linspace(.08,1,m); q=np.stack([np.interp(s,t,g[:,j]) for j in range(3)],1); o=ring(a+np.where(np.arange(m)%2==0,1.2,-1.2)); p.leaves(q,unit(o+UP*.45),unit(UP-o*.4),.12*r.uniform(.8,1.2,m),.10,["mangrove","oerjong","palm"],1.,None,0,.25,.05,.35,.9,.55,.2,detail=True)
        for j in range(2): h=q[r.integers(2,m)]+UP*.10; w=ring(np.arange(7)*.8976); p.lathe([(.006,-.07,.7),(.012,-.03,.8),(.038,.0,.55),(.046,.004,.45)],"orchidee",h,10,unit(UP+ring(r.uniform(0,6))*.5)); p.tube(np.stack([h-UP*.12,h-UP*.06]),[.005,.006],3,"grow",paint="oerjong")
@model("drijfhout_a","drijfhout_b","drijfhout_c")
def hout(p,i):
    """What the sea brings: a whole tree with its roots, bone white, or two crossed branches."""
    r=p.rng; L=(6.2,3.4,2.2)[i]; n=22; t=np.linspace(0,1,n); c=np.stack([-L/2+L*t,.22*np.sin(t*3.6+i),(.30,.17,.10)[i]*(1-.35*t)+.18*t**2*(1,0,.6)[i]-.05],1); q=(.31,.17,.10)[i]*(1-.55*t); zz,mm=round_end(q[-1],4); loft(p,np.concatenate([c,c[-1]+np.array([1.,0,.1])*zz[:,None]]),np.concatenate([q,q[-1]*mm]),"bark_dood",20,twist(4,.12,.8),tile=(1.,2.2))
    for k in range((11,6,0)[i]): a=k*.571; o=np.array([-.5*r.uniform(.4,1.3),np.cos(a),np.sin(a)]); s=c[0]+np.array([0,o[1],o[2]])*q[0]*.6; l=(1.1,.6,0)[i]*r.uniform(.6,1.2)*(1 if o[2]>-.1 else .35); g=bezier(s,s+unit(o)*l*.5+r.normal(0,.08,3),s+unit(o+r.normal(0,.5,3))*l,8); g[:,2]=np.maximum(g[:,2],-.05); loft(p,g,np.linspace(.12,.035,8)*(1,.6,1)[i],"bark_dood",7,twist(3,.1,1.),tile=(.6,1.4))
    for k in range((3,4,4)[i]): u=.35+.16*k; s=np.array([np.interp(u,t,c[:,j]) for j in range(3)]); a=(1 if k%2 else -1)*r.uniform(.6,1.1); o=unit(np.array([np.cos(a),np.sin(a),r.uniform(.05,.55)])); l=(1.5,.9,.7)[i]*r.uniform(.6,1.1); g=bezier(s,s+o*l*.5,s+o*l+r.normal(0,.12,3),7); g[:,2]=np.maximum(g[:,2],-.03); loft(p,g,np.linspace(.09,.035,7)*(1,.7,.6)[i],"bark_dood",7,twist(3,.1,1.),tile=(.6,1.4))

def shell(p,at,s,sort,turn):
    """0 a scallop, 1 a spiral, 2 a star, 3 a sand dollar."""
    r=p.rng; at=np.asarray(at,float); o=ring(turn)
    if sort==0:
        a=np.linspace(-1.15,1.15,17); q=np.linspace(0,1,6); x=np.cross(UP,o); V=at+(np.cos(a)[None,:,None]*o+np.sin(a)[None,:,None]*x)*(q[:,None,None]*s*(1-.08*np.abs(np.sin(a*7))[None,:,None]))+UP*(s*(.38*np.sin(q*2.6)[:,None]+.030*np.cos(a*14)[None]*q[:,None]))[...,None]; sheet(p,V,.35+.40*np.abs(np.cos(a*7))[None]*.6+.25*np.sin(q*14)[:,None]*.4+.2,np.zeros((6,17,2))+[.5,1.],1.,0.,("schelp","roze_koraal","schelp","vuurkoraal")[r.integers(0,4)],"grow")
    elif sort==1:
        t=np.linspace(0,1,40); w=t*4.2*2*np.pi; R=s*.34*(1-t)**1.1; p.tube(at+UP*s*.20+o*(s*(-.55+1.15*t))[:,None]+np.cross(o,UP)*(R*np.cos(w))[:,None]+UP*(R*np.sin(w))[:,None],np.maximum(s*.30*(1-t)**1.05,.002),7,"grow",paint="schelp" if r.random()<.6 else "thatch",lo=.35,hi=.95)
    elif sort==2:
        for k in range(5): a=turn+k*1.2566; d=ring(a); p.tube(np.stack([at+UP*s*.10,at+d*s*.45+UP*s*.09,at+d*s*.95+UP*s*.02]),[s*.24,s*.15,s*.04],7,"grow",paint=("vuurkoraal","heliconia")[int(s*1000)%2],lo=.45,hi=.9)
    else: p.lathe([(s*.98,-.002,.4),(s,.006,.7),(s*.6,s*.14,.85),(0,s*.18,.95)],"schelp",at,18)
@model("schelpen_a","schelpen_b")
def schelpen(p,i):
    r=p.rng
    for k in range((13,9)[i]): d=.62*np.sqrt(r.random()); a=r.uniform(0,6.28); shell(p,(np.cos(a)*d,np.sin(a)*d,-.002),r.uniform(.035,.085),((0,0,1,2,3,0,1),(0,1,2,2,1,3,0))[i][k%7],r.uniform(0,6.28))
    for k in range(26): q=np.append(r.normal(0,.36,2),.002); p.leaves(q[None],ring(r.uniform(0,6.28))[None],UP[None],r.uniform(.012,.03),.016,["schelp","white","puff"],1.,None,0,.2,-.3,.4,1.,.5,flutter=0.)
@model("noten_a")
def noten(p,i):
    """Nuts in the sand: one still green, one that has sprouted into a little palm."""
    r=p.rng
    # Round as a nut is: narrow at the stalk, full in the middle, with three soft ribs; a five-cornered one lay there like a cut stone.
    for m,(x,y,s,c) in enumerate(((0,0,.12,"coconut"),(.34,.16,.13,"thatch"),(-.22,.30,.12,"coconut"),(.12,-.36,.13,"oerjong"))):
        ax=unit(np.array([x+.2,y,.6])); t=np.linspace(.04,np.pi-.04,15); rad=s*np.sin(t)**.86*(1-.10*np.cos(t)); up=s*1.18*np.cos(t)+s*.14*np.maximum(np.cos(t),0)**6; path=np.array([x,y,s*.72])+up[:,None]*ax
        loft(p,path[::-1],rad[::-1],"grow",22,lambda q,a,m=m:1+.030*np.cos(a*3+m)+.008*np.sin(a*17+q*60),paint=c,light=lambda q,a,S:np.clip(.55+(S-1)*6+.10*np.sin(a*23+q*40),.15,.95),ao=lambda q,a:.9+0*q+0*a)
        A,B=frame(ax[None]); p.lathe([(s*.24,s*1.20,.25),(s*.20,s*1.30,.4),(0,s*1.33,.5)],"cocoa",(x,y,s*.72),10,ax)
    for k in range(4): o=ring(k*1.6); c=bezier(np.array([.34,.16,.18]),np.array([.34,.16,.50])+o*.06,np.array([.34,.16,.62])+o*.30,7); pane(p,c,.055*np.sin(np.linspace(.15,1,7)*np.pi*.95)**.7+.004,"oerjong",fold=.4,curl=.1,veins=3.,cross=3)
@model("leaves_wier")
def wier(p,i):
    """The line the tide draws: brown weed, bits of stick."""
    r=p.rng; n=70; x=r.normal(0,.60,n); q=np.stack([x,.10*np.sin(x*4)+r.normal(0,.07,n),r.uniform(.004,.04,n)],1); a=ring(r.normal(0,.8,n)+np.pi*(r.random(n)<.5)); p.leaves(q,a,unit(UP+r.normal(0,.5,(n,3))),r.uniform(.10,.26,n),r.uniform(.015,.035,n),["cocoa","leaf_brown","leaf_brown","thatch"],1.,None,0,.3,.1,.05,.6,flutter=0.)
