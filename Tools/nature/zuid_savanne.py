"""The savanna: baobabs, umbrella trees, fever trees at the water, a sausage tree, candelabra trees, thorn bushes, aloes and grass in which a lion disappears."""
import numpy as np
from zuid import *
from grow import unit,bezier,UP,ball,frame
from zuid_woestijn import twist,dome,flesh,bloom


# ------------------------------------------------------------------ trees
def fat(p,H,R,folds,belly,seed,lean=.04,sides=64,slot="bark_baobab",n=44):
    """The trunk of a baobab: a wine skin with folds, wide at the foot where the roots run out."""
    r=np.random.default_rng(seed); z=np.linspace(-.6,H,n); t=np.clip(z/H,0,1); c=np.stack([lean*H*t**1.5,.4*lean*H*np.sin(t*3),z],1); ph=r.uniform(0,6.28,6)
    rad=R*(1.02+belly*np.sin(np.clip(t*1.05+.02,0,1)*np.pi)**1.2-.42*t**2.4); foot=np.exp(-np.maximum(z,0)/(.9+.12*R))
    def shape(run,a):
        h=run-.6; f=np.exp(-np.maximum(h,0)/(.9+.12*R)); w=a+.10*np.sin(h*.55+ph[0])+.05*np.sin(h*1.7+ph[1])
        big=np.abs(np.sin(w*folds/2+ph[2]))**.55-.75; fine=np.sin(w*(folds*2+1)+ph[3]+.5*np.sin(h*.8)); ring_=np.sin(h*4.1+1.3*np.sin(a*2+ph[4])+.8*np.sin(a*5))
        return 1+(.115+.05*np.sin(h*.5+ph[5]))*big+.018*fine+.007*ring_+f*(.20+.24*np.sin(a*5+ph[2])+.14*np.sin(a*8+ph[4]))
    loft(p,c,rad,slot,sides,shape,tile=(2.4,3.2),ao=lambda run,a:np.clip(.45+.35*(run-.5),0,1)); return c,rad
@model("tree_baobab_a","tree_baobab_b","tree_baobab_c","tree_baobab_d")
def baobab(p,i):
    """Upside down, they say: its roots in the air. The elephants scratch themselves on it."""
    r=p.rng; H=(8.6,6.6,10.8,4.6)[i]; R=(1.95,2.35,1.60,.72)[i]; W=(7.6,7.2,6.4,3.2)[i]; c,rad=fat(p,H,R,(9,11,7,6)[i],(.22,.30,.12,.20)[i],11+i,(.03,.02,.06,.05)[i],(64,72,56,34)[i])
    top=c[-1]; m=(9,10,8,6)[i]; Q=[];D=[]
    def arm(a,d,L,rr,k,flat):
        e=a+d*L; g=bezier(a,a+d*L*.55+UP*L*(.10-.05*k)+r.normal(0,.06*L,3),e,9)+np.concatenate([np.zeros((1,3)),r.normal(0,.035*rr/.1*.3,(8,3))]); q=np.linspace(rr,rr*.42,9); q[0]*=1.25; loft(p,g,q,"bark_baobab",14 if k==0 else 8 if k==1 else 5,twist(4,.07,.9) if k<2 else None,tile=(1.2,1.8))
        if k>=2: Q.append(g[-1]); D.append(d); Q.append(g[6]); D.append(d)
        if k>=(3 if i!=3 else 2): return
        for j in range(3 if k<2 else 2):
            s=g[(8,5,3)[j]]; w=unit(d*(.75,.45,.35)[j]+r.normal(0,.50,3)*[1,1,.45]+UP*(.30-.06*k)); arm(s,w,L*r.uniform(.46,.66),rr*(.46,.40,.34)[j],k+1,flat)
    for j in range(m):
        a=j*2*np.pi/m+r.uniform(-.25,.25); o=ring(a); u=(j%3)/2.; s=top+o*rad[-1]*(.80-.35*u)-UP*(.45-.30*u); arm(s,unit(o*(1.-.45*u)+UP*(.50+.55*u)),W*r.uniform(.42,.55),rad[-1]*r.uniform(.24,.32),0,0)
    # The lid between the arms
    b=ball(1,r); z,mm=round_end(rad[-1]*.98,6); loft(p,np.concatenate([top[None]-UP*.05,top+UP*(z*.32)[:,None]]),np.concatenate([[rad[-1]*.98],rad[-1]*.98*mm]),"bark_baobab",28,tile=(2.,2.))
    Q=np.array(Q);D=np.array(D); per=max(5,int((15000,14000,13000,5200)[i]/len(Q))); bunches(p,Q,D,per,(.21,.10),["baobab","baobab","lime"],np.array([top[0],top[1],H+W*.30]),np.array([W,W,W*.55]),(.42,.42,.42,.3)[i],.65,.35,(.35,1.),lo=.28,hi=.88,drop=.16,flutter=1.2)
    # White flowers that open at dusk, and the velvet fruit on its string.
    for q in Q[r.permutation(len(Q))[:(16,14,16,4)[i]]]:
        L=r.uniform(.25,.6); p.tube(np.stack([q,q-UP*L]),[.008,.006],3,"foliage",paint="stem"); p.lathe([(.01,0,.3),(.07,-.05,.5),(.10,-.15,.7),(.08,-.26,.6),(.01,-.32,.4)],"thatch",q-UP*L,8,slot="foliage")
@model("tree_baobab_hol")
def hol(p,i):
    """The great hollow one: a gate at the foot, a room inside, light from above. Thousand years old, and it is his."""
    H=9.4;R=3.4; c,rad=fat(p,H,R,11,.16,31,.0,96,n=60); bark=p.parts["bark_baobab"]; V,T,N,A,B,C=bark[-1]; m=V[T].mean(1); a=np.arctan2(m[:,1],m[:,0]); w=.42*np.sqrt(np.clip(1-((m[:,2]-.2)/3.3)**2,0,1)); door=(np.abs(a)<w)&(m[:,2]<3.5); a2=np.abs(np.abs(a-2.5)-0); win=((a2/.13)**2+((m[:,2]-4.6)/.75)**2<1); keep=~(door|win); bark[-1]=(V,T[keep],N,A,B,C)
    # The room: the same wall from within, and the thickness of the wall round the gate.
    z=np.linspace(-.6,6.4,34); q=np.interp(z,c[:,2],rad)*np.where(z>4.4,np.sqrt(np.clip(1-((z-4.4)/2.05)**2,.0004,1)),1)*.80; loft(p,np.stack([0*z,0*z,z],1),q,"bark_dood",72,lambda run,a:1+.05*np.sin(a*9+run*.6)+.03*np.sin(a*17-run),tile=(1.6,2.8),ao=lambda run,a:np.clip(.42+.06*run,0,1)); V,T,N,A,B,C=p.parts["bark_dood"][-1]; m=V[T].mean(1); a=np.arctan2(m[:,1],m[:,0]); w=.46*np.sqrt(np.clip(1-((m[:,2]-.2)/3.3)**2,0,1)); keep=~(((np.abs(a)<w)&(m[:,2]<3.5))|(((a-2.5)/.16)**2+((m[:,2]-4.6)/.78)**2<1)); p.parts["bark_dood"][-1]=(V,T[keep],-N,A,B,C)
    s=np.linspace(0,1,30); e=np.pi*s; y=.42*np.cos(e)*np.where(np.sin(e)>0,1,1); zz=.2+3.3*np.sin(e); zz[0]=zz[-1]=-.5
    for k in range(7):
        f=.80+.245*k/6; rr=np.interp(np.maximum(zz,0),c[:,2],rad)*f*(1.02+.30*np.exp(-np.maximum(zz,0)/1.3)*(f-.8)/.245); g=np.stack([rr*np.cos(y),rr*np.sin(y),zz],1); loft(p,g,.17+.05*np.sin(s*17+k),"bark_baobab",9,tile=(.8,1.2),ao=lambda run,a:.75+0*run+0*a)
    r=p.rng; top=c[-1]; Q=[];D=[]
    def arm(a,d,L,rr,k):
        g=bezier(a,a+d*L*.55+UP*L*.10+r.normal(0,.06*L,3),a+d*L,9); q=np.linspace(rr,rr*.42,9); q[0]*=1.25; loft(p,g,q,"bark_baobab",14 if k==0 else 8 if k==1 else 5,twist(4,.07,.9) if k<2 else None,tile=(1.2,1.8))
        if k>=2: Q.extend([g[-1],g[6]]); D.extend([d,d])
        if k>=3: return
        for j in range(3 if k<2 else 2): arm(g[(8,5,3)[j]],unit(d*(.75,.45,.35)[j]+r.normal(0,.50,3)*[1,1,.45]+UP*(.30-.06*k)),L*r.uniform(.46,.66),rr*(.46,.40,.34)[j],k+1)
    for j in range(10): a=j*.6283+r.uniform(-.2,.2); o=ring(a); u=(j%3)/2.; arm(top+o*rad[-1]*(.85-.35*u)-UP*(.45-.3*u),unit(o*(1.-.45*u)+UP*(.45+.55*u)),r.uniform(3.6,4.8),rad[-1]*r.uniform(.19,.26),0)
    z,mm=round_end(rad[-1]*.98,6); loft(p,np.concatenate([top[None]-UP*.05,top+UP*(z*.25)[:,None]]),np.concatenate([[rad[-1]*.98],rad[-1]*.98*mm]),"bark_baobab",28,tile=(2.,2.)); Q=np.array(Q);D=np.array(D); bunches(p,Q,D,int(16000/len(Q))+1,(.21,.10),["baobab","baobab","lime"],np.array([0,0,H+2.4]),np.array([8.6,8.6,4.6]),.42,.65,.35,(.35,1.),lo=.28,hi=.88,drop=.16,flutter=1.2)

def plates(p,H,W,trunk,plates_,step,close,girth,slot,leaves,leaf,names,shape,gn=.13,lo=.22,hi=.88,sides=18,tile=(1.,2.),spread=.20):
    """A tree whose crown lies in flat plates: the goals of its twigs are thin discs high up."""
    r=p.rng; goals=np.concatenate([np.stack([x*W+s*W*q[:,0],y*W+s*W*q[:,1],H*z+H*.035*q[:,2]+H*.05*(1-(q[:,0]**2+q[:,1]**2))],1) for x,y,z,s,n in plates_ for q in [cloud(r,n,(0,0,0),(1,1,1))]])
    P,par=grow_to(r,trunk,goals,step,99,close,.02,gn,most=3400); R,kids=wood(p,P,par,.012,2.25,girth,slot,shape,tile,sides=sides,wob=.35)
    Q,D=tufts(P,par,kids,R,.034,3,r,.42); Q=Q[Q[:,2]>H*.5]; D=D[:len(Q)]; bunches(p,Q,unit(D*[1,1,.35]),max(3,int(leaves/len(Q))),leaf,names,np.array([0,0,H*.80]),np.array([W*1.05,W*1.05,H*.22]),spread,.80,.85,(.30,1.),lo=lo,hi=hi,fold=.2,drop=.05,flutter=.9); return P,par,R,kids,Q
@model("tree_acacia_a","tree_acacia_b","tree_acacia_c","tree_acacia_d")
def acacia(p,i):
    """The umbrella tree: flat on top, wide open under it. Everybody who has it hot stands here."""
    r=p.rng; H=(8.4,6.6,10.4,3.9)[i]; W=(7.2,6.2,6.0,2.6)[i]; t=np.linspace(0,1,9); trunk=np.stack([(.9,-.5,.35,.15)[i]*t**1.3*1.2+.16*np.sin(t*6+i),.28*np.sin(t*4+i*2),-.3+H*(.30,.22,.46,.34)[i]*t],1); trunk[:,:2]-=trunk[0,:2]
    pl=([(.05,0,.92,.72,150),(-.58,.30,.80,.44,72),(.62,-.28,.84,.42,70),(.12,.64,.78,.38,52),(-.10,-.66,.80,.40,56)],[(-.1,.05,.93,.62,120),(.50,.30,.82,.50,84),(-.60,-.25,.80,.46,74),(.10,-.62,.76,.40,56)],[(0,0,.95,.62,120),(.45,.42,.86,.46,74),(-.52,.10,.83,.46,72),(.20,-.56,.80,.42,60),(-.05,.10,.66,.34,40)],[(0,0,.92,.75,80),(.4,.3,.72,.45,34)])[i]
    plates(p,H,W,trunk,pl,(.42,.40,.46,.26)[i],(.72,.70,.78,.42)[i],(.34,.36,.40,.13)[i],"bark_oak",(21000,18000,19000,5600)[i],(.130,.052),["acacia","acacia","apple"],twist(5,.10,1.1),spread=(.22,.22,.22,.14)[i],sides=(20,20,22,12)[i])
@model("tree_acacia_dood")
def gevallen(p,i):
    """An elephant pushed this one over: grey, on its side, with its plate of twigs standing up like a fan."""
    r=p.rng; t=np.linspace(0,1,10); trunk=np.stack([-2.4+3.6*t,.25*np.sin(t*4),.34+.55*t+.10*np.sin(t*7)],1); goals=np.concatenate([cloud(r,60,[3.6,.9,1.9],(1.6,1.5,1.1)),cloud(r,44,[3.2,-1.5,1.5],(1.4,1.3,.9)),cloud(r,24,[2.2,.2,2.9],(1.1,1.2,.7))]); goals[:,2]=np.maximum(goals[:,2],.10); P,par=grow_to(r,trunk,goals,.32,99,.48,.0,.26); wood(p,P,par,.012,2.15,.30,"bark_dood",twist(4,.14,1.6),(.8,1.6),sides=20,wob=.7)
    for j in range(11):
        a=j*2.39996; o=np.array([-.55*r.uniform(.4,1.2),np.cos(a),np.sin(a)]); L=r.uniform(.5,1.2)*(1. if o[2]>-.2 else .4); s=trunk[0]+np.array([0,o[1],o[2]])*.16; loft(p,bezier(s,s+unit(o)*L*.5+r.normal(0,.08,3),s+unit(o+r.normal(0,.3,3))*L,7),np.linspace(.10,.012,7),"bark_dood",7,twist(2,.12,5.),tile=(.5,1.))
@model("tree_koorts_a","tree_koorts_b","tree_koorts_c")
def koorts(p,i):
    """The fever tree: a trunk as yellow as sulphur, always with its feet near the water."""
    r=p.rng; H=(11.5,9.2,13.2)[i]; W=(4.4,4.6,4.8)[i]; k=9; t=np.linspace(0,1,k); trunk=np.stack([(.5,-.9,.2)[i]*t**1.4+.12*np.sin(t*5),.2*np.sin(t*4+i),-.3+H*(.26,.16,.32)[i]*t],1); trunk[:,:2]-=trunk[0,:2]; goals=np.concatenate([cloud(r,n,[W*x,W*y,H*z],(W*s,W*s,H*s*.24),.6) for x,y,z,s,n in ((0,0,.86,.62,110),(-.50,.25,.70,.46,66),(.55,-.2,.72,.46,66),(.1,.55,.62,.40,48),(-.1,-.58,.64,.40,48))])
    P,par=grow_to(r,trunk,goals,.50,99,.86,.05,.13); R,kids=wood(p,P,par,.014,2.2,(.30,.30,.36)[i],"bark_fever",twist(3,.05,.7),(1.1,2.2),sides=18,wob=.35); Q,D=tufts(P,par,kids,R,.040,3,r,.55); bunches(p,Q,unit(D*[1,1,.5]),int(15000/len(Q))+1,(.150,.052),["acacia","lime","acacia"],np.array([0,0,H*.70]),np.array([W*1.05,W*1.05,H*.30]),.26,.75,.55,(.32,1.),lo=.36,hi=.95,fold=.2,drop=.08,flutter=1.2)
    for q in Q[r.permutation(len(Q))[:60]]: b=ball(9,r); p.leaves(q+b*.03,b,unit(b+UP),.035,.03,["yellow","honey"],1.,b,.6,.1,0.,.5,1.,slot="foliage")
@model("tree_worst_a")
def worst(p,i):
    """The sausage tree. Nobody believes it until he has stood under it."""
    r=p.rng; H=10.2; W=5.4; k=9; t=np.linspace(0,1,k); trunk=np.stack([.25*np.sin(t*4),.2*np.sin(t*3),-.3+H*.24*t],1); goals=np.concatenate([cloud(r,n,[W*x,W*y,H*z],(W*s,W*s,H*s*.42),.8) for x,y,z,s,n in ((0,0,.74,.60,120),(-.46,.30,.60,.48,80),(.50,-.25,.60,.48,80),(.15,.55,.54,.42,60),(-.15,-.55,.56,.42,60))]); P,par=grow_to(r,trunk,goals,.52,99,.88,.02,.14); R,kids=wood(p,P,par,.016,2.3,.46,"bark_camphor",twist(5,.05,.6),(1.2,2.4),sides=20,wob=.35)
    Q,D=tufts(P,par,kids,R,.045,3,r,.6); bunches(p,Q,D,int(12500/len(Q))+1,(.27,.12),["oerblad","baobab","oak"],np.array([0,0,H*.62]),np.array([W*1.02,W*1.02,H*.36]),.30,.75,.3,(.26,1.),lo=.28,hi=.86,drop=.14)
    low=Q[Q[:,2]<H*.62]; low=low[r.permutation(len(low))[:22]]
    for q in low: L=r.uniform(.8,1.9); s=r.uniform(.8,1.25); e=q-UP*L; p.tube(bezier(q,q-UP*L*.5+r.normal(0,.04,3),e,5),[.014]*5,4,"foliage",paint="liaan"); p.lathe([(.015,.02,.3),(.075*s,-.05,.45),(.105*s,-.20*s,.6),(.115*s,-.42*s,.62),(.095*s,-.60*s,.55),(.02,-.70*s,.4)],"thatch",e,11,slot="foliage",wob=.05)
    for q in Q[r.permutation(len(Q))[:26]]:
        if q[2]<H*.75: bloom_(p,q-UP*.35,.10)
def bloom_(p,at,s): p.lathe([(.01,.06,.4),(s*.5,.02,.5),(s*.75,-s*.6,.75),(s*1.15,-s*1.2,.95),(s*.6,-s*1.0,.3),(0,-s*.6,.1)],"poppy",at,9,slot="foliage",wob=.1)
@model("tree_kandelaar_a","tree_kandelaar_b")
def kandelaar(p,i):
    """A candelabra: a trunk of wood and forty green candles on it."""
    r=p.rng; H=(5.8,4.3)[i]; zt=(1.9,1.2)[i]; z=np.linspace(-.3,zt+.5,12); loft(p,np.stack([.06*np.sin(z*2),0*z,z],1),np.linspace(.27,.17,12)*(1+.5*np.exp(-np.maximum(z,0)/.25)),"bark_camphor",16,twist(5,.09,.8),tile=(.8,1.6)); m=(34,24)[i]
    for k in range(m):
        a=k*2.39996; u=(k+.5)/m; out=(2.0,1.6)[i]*u**.55; o=ring(a); s=UP*(zt*(1.0-.25*u)); L=H*(1.-.16*u*u)*r.uniform(.92,1.04); c=bezier(s,s+o*out*1.05+UP*.10,o*out+UP*(zt+.55+.35*(1-u)),8); d=np.linspace(0,1,8)[1:,None]; c=np.concatenate([c,c[-1]+(UP*(L-c[-1][2])+o*.10)*d])
        n=len(c); run=np.concatenate([[0],np.cumsum(np.linalg.norm(np.diff(c,axis=0),axis=1))]); rr=.080*(1+.16*np.sin(run*5.2+k)); rr[-1]*=.6; ze,me=round_end(.05,4); g=np.concatenate([c,c[-1]+UP*ze[:,None]]); R=np.concatenate([rr,rr[-1]*me]); loft(p,g,R,"grow",12,lambda run,a:1+.32*(np.abs(np.cos(a*2))-.5),paint="joshua",light=lambda run,a,S:.20+.55*np.clip((S-.84)/.3,0,1)+.05*np.sin(run*5.),ao=lambda run,a:np.clip(.35+.30*run,0,1),sway=.12)
        if k%3==0: b=ball(16,r); b=b[b[:,2]>-.1]; p.leaves(c[-1]+b*.05,b,unit(b+UP),.045,.035,["yellow","honey","roze_koraal"],1.,b,.5,.1,0.,.5,1.,slot="grow",flutter=.2)


# ------------------------------------------------------------------ lower down
@model("bush_doorn_a","bush_doorn_b")
def doorn(p,i):
    """A thorn bush, grey and airy, with long white thorns: only the giraffe dares."""
    r=p.rng; H=(1.9,1.2)[i]; W=(1.5,1.3)[i]; goals=np.concatenate([cloud(r,(190,130)[i],[0,0,H*.62],(W,W,H*.36),.6),cloud(r,30,[W*.5,.2*W,H*.5],(W*.6,W*.6,H*.25)),cloud(r,24,[-W*.5,-.3*W,H*.5],(W*.6,W*.6,H*.22))]); start=np.stack([0*np.arange(4.),0*np.arange(4.),np.linspace(-.1,.25,4)],1); P,par=grow_to(r,start,goals,.12,99,.17,.0,.24); kids=[[] for _ in P]
    for k in range(1,len(P)): kids[par[k]].append(k)
    w=np.zeros(len(P))
    for k in range(len(P)-1,-1,-1): w[k]+=(.0055**2.2 if not kids[k] else 0); w[par[k]]+=w[k] if k else 0
    R=np.maximum(w**(1/2.2),.004)
    for k in range(1,len(P)): p.tube(np.stack([P[par[k]],P[k]]),[R[par[k]] if par[k] and R[par[k]]<R[k]*1.6 else R[k]*1.15,R[k]],4 if R[k]<.02 else 6,"foliage",paint="thatch",lo=.25,hi=.55)
    k=r.integers(1,len(P),260); d=unit(r.normal(0,1,(260,3))+P[k]*[.5,.5,.2]); p.leaves(P[k],d,unit(np.cross(d,r.normal(0,1,(260,3)))),.085*r.uniform(.6,1.2,260),.007,"white",1.,None,0,0,0,.6,1.,.2,.3,slot="foliage")
    Q=P[R<.012]; bunches(p,Q,unit(Q+UP*.2),(11,10)[i],(.055,.026),["acacia","salie","joshua"],np.array([0,0,H*.5]),np.array([W*1.2,W*1.2,H*.5]),.055,.6,.3,(.35,1.),lo=.35,hi=.9)
@model("aloe_a","aloe_b")
def aloe(p,i):
    """A star of thick blue leaves and red-hot pokers: the sunbirds hang on them."""
    r=p.rng
    for x,y,s in ([(0,0,1.)] if i==0 else [(0,0,.75),(.55,.25,.6),(-.30,.55,.55)]):
        at=np.array([x,y,0.]); n=26
        for k in range(n):
            a=k*2.39996; u=(k+.5)/n; el=1.35-1.25*u; o=ring(a); L=.62*s*r.uniform(.88,1.1); t=np.linspace(0,1,8); d=o*np.cos(el)+UP*np.sin(el); c=at+o*.04*s+UP*.03+d*(L*t)[:,None]-UP*(.22*L*t*t*np.cos(el))[:,None]+o*0; w=.058*s*(1-t**1.7)+.002; loft(p,c,w,"grow",8,lambda run,aa:1+.0*aa,paint="agave",light=lambda run,aa,S:.35+.35*np.clip(run/L,0,1)+.12*np.sin(aa),ao=lambda run,aa:np.clip(.35+.75*run/L,0,1)); 
            for sd in (-1,1): q=c[1:-1]+np.cross(d,UP)*sd*(w[1:-1])[:,None]; p.leaves(q,unit(np.cross(d,UP)*sd+d*.4)[None]*np.ones((6,1)),np.tile(UP,(6,1)),.028*s,.014*s,"doorn",1.,None,0,0,0,.7,1.,flutter=0.)
        for j in range((3,2)[i]):
            a=j*2.1+r.uniform(-.3,.3); o=ring(a); h=r.uniform(1.0,1.35)*s; e=at+o*.16*s+UP*h; c=bezier(at+UP*.1,at+UP*h*.5+o*.03,e,8); p.tube(c,np.linspace(.018,.010,8)*s,7,"grow",paint="cocoa",lo=.4,hi=.7,sway=.25); m=130; u=np.linspace(0,1,m); q,g=along(c,.62+.38*u); w=ring(np.arange(m)*2.39996); p.leaves(q+w*.012,unit(w*(.55+.5*u)[:,None]+UP*(-1.1+1.9*u)[:,None]),unit(w+UP*.4),.095*s*(1.1-.65*u),.018*s,["vuurkoraal","poppy","vuurkoraal"] if j%2==0 else ["honey","vuurkoraal"],1.,unit(w+UP*.3),.5,.3,.0,.4,1.,slot="grow",flutter=.2)
@model("grass_savanne_a","grass_savanne_b","grass_savanne_c")
def savannegras(p,i):
    """Grass in which a lion disappears: red oat, long and gold, with heads that hang over."""
    r=p.rng; n=(230,180,130)[i]; H=(1.25,.90,.58)[i]; q=np.concatenate([r.normal(0,(.52,.55,.6)[i],(n,2)),np.full((n,1),-.03)],1); p.blades(q,way(r,n),H*r.uniform(.55,1.05,n),r.uniform(.008,.015,n),(["goudgras","goudgras","straw"],["goudgras","straw","meadow"],["straw","acacia","goudgras"])[i],r.uniform(.3,.9,n),3,lo=.16,hi=.95,ao0=.25)
    for j in range((26,18,8)[i]):
        c=q[r.integers(0,n)]; b=way(r,1)[0]; h=H*r.uniform(1.,1.35); e=c+b*h*.30+UP*h; k=bezier(c,c+UP*h*.7,e,5); p.tube(k,np.linspace(.0035,.0015,5),3,"grow",paint="straw",lo=.3,hi=.8,sway=.8); m=9; f,g=along(k,np.linspace(.74,1.,m)); w=way(r,m); p.leaves(f,unit(w*.35-UP*.5+b*.3),unit(w+UP*.2),.075,.016,["cocoa","goudgras","thatch"],1.,None,0,.1,.1,.45,1.,flutter=.95)
@model("flowers_savanne_rood","flowers_savanne_wit","flowers_savanne_geel")
def bloemen(p,i):
    """After the first rain: balls of red fire on a bare stalk, white stars, and yellow everlastings."""
    r=p.rng; m=130; g=np.concatenate([r.normal(0,.5,(m,2)),np.full((m,1),-.02)],1); p.blades(g,way(r,m),r.uniform(.10,.30,m),r.uniform(.006,.012,m),["straw","acacia"],r.uniform(.5,1.1,m),2,lo=.25,hi=.85); n=(9,26,44)[i]
    for k in range(n):
        c=np.append(r.normal(0,.48,2),0.); h=(r.uniform(.24,.38),r.uniform(.16,.28),r.uniform(.14,.30))[i]; d=unit(UP+r.normal(0,.12,3)); e=c+d*h; p.tube(np.stack([c,c+UP*h*.5,e]),[(.009,.004,.004)[i]]*3,5 if i==0 else 3,"grow",paint="stem",sway=.7)
        if i==0: b=ball(78,r); p.leaves(e+b*.018,b,unit(np.cross(b,r.normal(0,1,b.shape))),.085*r.uniform(.8,1.1,len(b)),.007,["poppy","vuurkoraal","hibis"],1.,b,.6,0,0,.4,1.,flutter=.25); p.leaves(e+b*.085,b,unit(np.cross(b,UP)+1e-6),.020,.014,"yellow",1.,b,.6,0,0,.6,1.,flutter=.25)
        elif i==1: bloom(p,e,unit(d+r.normal(0,.2,3)),.055,6,"white","yellow",.35,1)
        else: bloom(p,e,unit(d+r.normal(0,.2,3)),.034,8,"yellow","honey",.45,1)
