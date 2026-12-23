"""The jungle: giants on roots like walls, a fig that ate its tree, trees full of ropes and red rosettes, hand leaves, bananas, umbrella leaves he can stand under."""
import numpy as np
from zuid import *
from grow import unit,bezier,UP,ball,frame
from zuid_woestijn import twist,dome,bloom
from zuid_blad import *


def walls(p,H,R,n,reach,up,seed,slot,sides=128,rings=56,lean=(0,0),taper=.34,tile=(1.8,3.)):
    """A trunk that stands on roots like the walls of a church: n of them, `reach` metres out at the ground, `up` metres high."""
    r=np.random.default_rng(seed); z=np.concatenate([np.linspace(-1.2,up*1.25,rings*2//3),np.linspace(up*1.25,H,rings-rings*2//3+1)[1:]]); t=np.clip(z/H,0,1); c=np.stack([lean[0]*t**1.6*H+.10*np.sin(t*7),lean[1]*t**1.6*H+.10*np.sin(t*5+1),z],1); rad=R*(1-taper*t); a0=np.arange(n)*2*np.pi/n+r.uniform(-.28,.28,n); l=r.uniform(.70,1.12,n); w=r.uniform(.055,.075,n); bend=r.uniform(-.16,.16,n); ph=r.uniform(0,6.28,6)
    def shape(run,a):
        h=run-1.2; f=np.clip(1-h/up,0,1); out=0.
        for k in range(n):
            q=(a-a0[k]-bend[k]*f**2*1.5+np.pi)%(2*np.pi)-np.pi; rr=reach*l[k]*(f**1.9)*np.where(h<0,1.,1.)/R; ww=w[k]*(1.+3.2*(1-f)**1.2)*(1+.35/(1+rr)); out=np.maximum(out,rr*np.exp(-(np.abs(q)/ww)**1.55))
        return 1+out+.05*np.sin(a*n+h*.10+ph[0])*np.exp(-np.maximum(h-up,0)*.1)+.022*np.sin(a*9+h*.5+ph[1])+.012*np.sin(a*23+h*1.1+ph[2])
    loft(p,c,rad,slot,sides,shape,tile=tile,ao=lambda run,a:np.clip(.50+.10*(run-1.2),0,1)); return c,rad
def crown(p,trunk,H,W,plates_,step,close,girth,slot,leaves,leaf,names,shape=None,gn=.12,spread=.40,tile=(1.4,2.6),sides=22,much=.80,flat=.7,thin=.040,more=3,out=.8,deep=.24,lo=.22,hi=.86,most=3000,drop=.12):
    """Branches from the top of this trunk to thin clouds of leaves: x, y, z in parts of W and H, how wide, how many."""
    r=p.rng; goals=np.concatenate([cloud(r,n,[x*W,y*W,H*z],(s*W,s*W,H*s*deep),.55) for x,y,z,s,n in plates_]); P,par=grow_to(r,trunk,goals,step,99,close,.02,gn,most=most); R,kids=wood(p,P,par,.016,2.3,girth,slot,shape,tile,sides=sides,wob=.35); Q,D=tufts(P,par,kids,R,thin,more,r,out); k=Q[:,2]>trunk[-1][2]-.5; Q=Q[k]; D=D[k]
    lo_=min(z for _,_,z,_,_ in plates_); bunches(p,Q,unit(D*[1,1,.45]),max(3,int(leaves/max(1,len(Q)))),leaf,names,np.array([trunk[-1][0],trunk[-1][1],H*(lo_*.55+.40)]),np.array([W*1.05,W*1.05,H*.30]),spread,much,flat,(.26,1.),lo=lo,hi=hi,fold=.2,drop=drop,flutter=.9); return P,par,R,Q
def dress(p,P,par,R,trunk,ropes,rosettes,low,longest,s=.9):
    """What lives on it: lianas that hang from the branches, some down to the ground, and red rosettes in the forks."""
    r=p.rng; k=np.array([i for i in range(len(trunk),len(P)) if .045<R[i]<.30]); 
    if not len(k): return
    for i in r.permutation(k)[:ropes]:
        q=P[i]; L=min(q[2]-low,r.uniform(.45,1.)*longest); e=q-UP*L+np.append(r.normal(0,.5,2),0.); c=bezier(q,q-UP*L*.5+np.append(r.normal(0,.7,2),0.),e,12); rope(p,c,r.uniform(.018,.045),leaves=int(L*r.uniform(1.5,4.)),twine=r.random()<.6,sway=.35)
    for i in r.permutation(k)[:rosettes]: bromelia(p,P[i]+UP*R[i]*.8,s*r.uniform(.8,1.3),["heliconia","orchidee","strelitzia"][r.integers(0,3)] if r.random()<.6 else "heliconia")
@model("tree_kapok_a","tree_kapok_b")
def kapok(p,i):
    """The giant of the forest: stands far above everything else, on walls of root between which one can hide."""
    H=(41.,35.)[i]; Ht=(27.,21.)[i]; c,rad=walls(p,Ht,(1.20,1.35)[i],(7,6)[i],(3.9,4.6)[i],(8.,6.4)[i],41+i,"bark_camphor",(140,132)[i],58,((.012,0),(-.02,.01))[i]); trunk=np.concatenate([c[-1:]-UP*1.2,c[-1:],c[-1:]+UP*.9]); W=(15.,16.5)[i]
    pl=([(0,0,.96,.42,46),(-.62,.18,.86,.36,40),(.56,.36,.89,.36,40),(.40,-.58,.85,.34,36),(-.28,-.68,.88,.32,32),(-.10,.72,.84,.30,30),(.82,-.10,.80,.24,22)],[(0,.1,.95,.40,44),(-.60,-.30,.88,.38,42),(.62,.24,.86,.38,42),(.10,-.72,.82,.32,34),(-.30,.70,.84,.34,36),(.74,-.42,.78,.24,20)])[i]
    P,par,R,Q=crown(p,trunk,H,W,pl,.95,1.75,float(rad[-1])*.92,"bark_camphor",(26000,25000)[i],(.44,.19),["oerblad","baobab","oerblad","oerjong"],twist(6,.05,.4),spread=.62,thin=.055,out=1.3,deep=.20,flat=.8,most=1700); dress(p,P,par,R,trunk,(16,18)[i],(12,14)[i],(6.,3.)[i],(24.,20.)[i],1.3)
@model("tree_wurg_a")
def wurg(p,i):
    """The strangler fig. The tree in its middle is long gone: a tower of roots with a room inside, and he can climb in."""
    r=p.rng; H=21.; Ht=9.5; n=15; z=np.linspace(-.8,Ht,30); t=np.clip(z/Ht,0,1); rr=1.75*(1+1.15*np.exp(-np.maximum(z,0)/1.0))-.75*t
    for sgn,m in ((1,n),(-1,n-4)):
        for k in range(m):
            a0=k*2*np.pi/m+r.uniform(-.12,.12); a=a0+sgn*(.55+.4*r.random())*t**1.1*1.6+.10*np.sin(z*1.3+k)
            # The gate towards +x: the roots bow aside for it.
            q=(a+np.pi)%(2*np.pi)-np.pi; gap=.50*np.sqrt(np.clip(1-((z-.6)/2.2)**2,0,1)); a=np.where(np.abs(q)<gap+.14,np.where(q>=0,1,-1)*(gap+.14)+0*q,a); g=np.stack([rr*np.cos(a),rr*np.sin(a),z],1); g[:,:2]*=(1+.05*np.sin(z*2.1+k*1.7))[:,None]; loft(p,g,(.21 if sgn>0 else .15)*r.uniform(.75,1.3)*(1+.45*np.exp(-np.maximum(z,0)/.6))*(1+.12*np.sin(z*3+k)),"bark_camphor",9,twist(3,.12,1.4),tile=(1.,2.),ao=lambda run,b:np.clip(.55+.08*run,0,1))
    for k in range(26):       # what grew together between them
        a=r.uniform(.75,5.5); h=r.uniform(.6,Ht-.5); b=a+r.choice([-1,1])*r.uniform(.5,1.); h2=h+r.uniform(-.7,1.2); m=np.linspace(0,1,9); aa=a+(b-a)*m; zz=h+(h2-h)*m; q=np.interp(zz,z,rr); loft(p,np.stack([q*np.cos(aa),q*np.sin(aa),zz],1),r.uniform(.07,.13)*np.ones(9),"bark_camphor",7,tile=(1.,2.),ao=lambda run,b_:.7+0*run+0*b_)
    top=np.array([0,0,Ht]); z2,m2=round_end(1.05,6); loft(p,np.concatenate([(top-UP*1.4)[None],(top-UP*.3)[None],top+UP*(z2*.8)[:,None]]),np.concatenate([[.95],[1.08],1.05*m2]),"bark_camphor",26,twist(9,.10,1.2),tile=(1.6,2.6)); W=9.2; trunk=np.array([top-UP*.6,top,top+UP*.6])
    pl=[(0,0,.93,.46,80),(-.55,.25,.80,.42,74),(.52,.35,.82,.42,74),(.25,-.60,.78,.40,66),(-.42,-.50,.84,.36,54),(.80,-.10,.70,.26,30),(-.10,.82,.70,.26,30)]
    P,par,R,Q=crown(p,trunk,H,W,pl,.62,1.02,.95,"bark_camphor",27000,(.25,.12),["oerblad","oak","oerblad","baobab"],twist(5,.08,.8),spread=.42,thin=.044,out=.8,deep=.24,flat=.4,most=2300); dress(p,P,par,R,trunk,20,8,.0,12.,.8)
    k=np.array([j for j in range(len(trunk),len(P)) if .05<R[j]<.22 and np.hypot(P[j][0],P[j][1])>2.6])
    for j in r.permutation(k)[:22]:      # pillars that came down from the branches and took root
        s=P[j]; foot=np.array([s[0]*r.uniform(.86,1.05),s[1]*r.uniform(.86,1.05),-.4])+np.append(r.normal(0,.25,2),0.); n=16; g=bezier(s,(s+foot)/2+np.append(r.normal(0,.45,2),0.),foot,n); g[1:-1]+=np.stack([.05*np.sin(np.arange(n-2)*.9+j),.05*np.cos(np.arange(n-2)*.7+j),0*np.arange(n-2)],1); q=r.uniform(.03,.085); w=np.linspace(.6,1.,n); w[-3:]*=[1.1,1.35,1.8]; loft(p,g,q*w,"bark_camphor",7,tile=(1.,2.))
        if q>.055: loft(p,g+np.stack([.09*np.cos(np.arange(n)*.8+j),.09*np.sin(np.arange(n)*.8+j),0*np.arange(n)],1),q*.5*w,"bark_camphor",5,tile=(1.,2.))
@model("tree_woud_a","tree_woud_b","tree_woud_c")
def woud(p,i):
    """The trees under the giants: a bare trunk, a dark round crown, ropes from it to the ground."""
    H=(24.,18.5,14.)[i]; Ht=(13.5,9.6,6.2)[i]; c,rad=walls(p,Ht,(.44,.36,.30)[i],(5,4,5)[i],(1.15,.8,.6)[i],(2.4,1.7,1.2)[i],51+i,("bark_camphor","bark_oak","bark_camphor")[i],(64,52,48)[i],38,((.03,.01),(-.05,.03),(.06,-.03))[i],.25,(1.1,2.2)); trunk=np.array([c[-3],c[-1],c[-1]+UP*.5]); W=(6.6,6.2,5.2)[i]
    pl=([(0,0,.90,.50,90),(-.50,.25,.76,.44,72),(.52,.10,.78,.44,72),(.05,-.60,.74,.40,60),(-.15,.62,.70,.34,40)],[(0,0,.90,.46,76),(.55,.30,.80,.42,66),(-.55,-.10,.78,.44,70),(.20,-.62,.72,.36,50)],[(0,0,.90,.56,96),(-.50,-.30,.74,.44,66),(.50,.20,.72,.46,70),(-.10,.60,.68,.34,40)])[i]
    P,par,R,Q=crown(p,trunk,H,W,pl,(.56,.50,.42)[i],(.95,.86,.74)[i],float(rad[-1])*.95,("bark_camphor","bark_oak","bark_camphor")[i],(18000,15000,15000)[i],((.36,.155),(.34,.15),(.30,.14))[i],(["oerblad","oerblad","oerjong"],["oerblad","baobab"],["oerblad","apple","oerjong"])[i],twist(5,.06,.8),spread=.40,out=.7,deep=.30,flat=.4,most=2200); dress(p,P,par,R,trunk,(12,9,7)[i],(7,6,4)[i],.4,(17.,12.,9.)[i])
@model("tree_hand_a","tree_hand_b")
def hand(p,i):
    """The hand tree: candle arms with leaves like great green hands. It grows wherever there is light."""
    r=p.rng; H=(12.5,8.4)[i]; n=22; t=np.linspace(-.03,1,n); tr=np.stack([(.7,-.6)[i]*t**2+.10*np.sin(t*6),.12*np.sin(t*5+1),H*.74*t],1); loft(p,tr,(.17,.13)[i]*(1-.45*np.maximum(t,0))*(1+.5*np.exp(-np.maximum(t,0)*18)),"bark_rings",14,tile=(.9,1.2)); E=[(tr[-1],unit(UP+[.05,0,0]))]
    for k in range((8,6)[i]):
        a=k*2.39996; u=(k+.5)/(8,6)[i]; s=tr[int(n*(.52+.45*u))]; o=ring(a); L=(3.4,2.5)[i]*(1.05-.45*u); g=bezier(s,s+o*L*.85+UP*L*.05,s+o*L+UP*L*(.55+.2*u),10); loft(p,g,np.linspace(.075,.045,10),"bark_rings",9,tile=(.7,1.)); E.append((g[-1],unit(g[-1]-g[-2])))
        if u<.75: g2=bezier(g[5],g[5]+unit(np.cross(o,UP))*L*.35+o*L*.2,g[5]+unit(np.cross(o,UP))*L*.42+o*L*.25+UP*L*.40,8); loft(p,g2,np.linspace(.055,.038,8),"bark_rings",8,tile=(.7,1.)); E.append((g2[-1],unit(g2[-1]-g2[-2])))
    for e,d in E:
        m=13; k=np.arange(m); a=k*2.39996; u=k/m
        for j in range(m): o=ring(a[j]); v=unit(o*(.35+1.1*u[j])+UP*(1.-.95*u[j])+d*.3); q=e+v*r.uniform(.5,.8); p.tube(np.stack([e,(e+q)/2+UP*.05,q]),[.012,.010,.007],4,"foliage",paint="oerjong",lo=.4,hi=.8); fan(p,q,unit(v*[1,1,.15]+UP*-.10),r.uniform(.40,.56),["oerblad","populier"] if j%3 else "oerjong",11,5.6,.25,.85,cone=.10-.35*u[j],ao=.6+.4*(1-u[j]))
@model("tree_woud_dood")
def dood(p,i):
    """A giant that fell long ago. Moss, ferns and young trees grow out of its back; he can run over it from end to end."""
    r=p.rng; L=15.; n=30; t=np.linspace(0,1,n); c=np.stack([-L/2+L*t,.25*np.sin(t*4),.62-.10*t+.10*np.sin(t*7)],1); rad=.92-.34*t; loft(p,c,rad,"bark_mos",30,twist(7,.09,.35),tile=(1.6,2.6)); zz,mm=round_end(.58,4); loft(p,np.concatenate([c[-1:],c[-1]+np.array([1.,0,0])*zz[:,None]*.3]),np.concatenate([[.58],.58*mm]),"bark_dood",24,tile=(1.,1.))
    for k in range(26):
        a=k*.2417+r.uniform(-.1,.1); o=np.array([-.32*r.uniform(.3,1.3),np.cos(a),np.sin(a)]); l=r.uniform(1.5,3.1)*(1. if o[2]>-.15 else .4); s=c[0]+np.array([0,o[1],o[2]])*.62; loft(p,bezier(s,s+unit(o)*l*.5+r.normal(0,.14,3),s+unit(o+r.normal(0,.35,3))*l,9),np.linspace(.26,.03,9),"bark_mos",8,tile=(.8,1.6))
    for k in range(3): s=c[int(n*(.5+.16*k))]; a=r.uniform(-.9,.9)+(np.pi if k%2 else 0); o=np.array([.35,np.cos(a)*.9,abs(np.sin(a))+.4]); loft(p,bezier(s,s+unit(o)*1.1,s+unit(o+[.3,0,.1])*r.uniform(1.4,2.6),8),np.linspace(.20,.05,8),"bark_dood",9,tile=(.8,1.6))
    for k in range(26):
        u=r.uniform(.04,.97); s=np.array([np.interp(u,t,c[:,j]) for j in range(3)])+UP*np.interp(u,t,rad)*.94+np.array([0,r.normal(0,.22),0]); s[2]-=.12*abs(s[1]); m=10; z=r.uniform(.55,1.25)
        for j in range(m): o=ring(j*2.39996+k); e=bezier(s,s+o*z*.5+UP*z*.75,s+o*z*1.05+UP*z*.10,6); frond(p,e,["fern","oerjong","oerblad"],z*.26,13,.30,.25,.85,ao0=.5,droop=.15,rib=.006,paint="fern",first=.12,sharp=.3)
    k=r.uniform(.02,.98,520); a=r.normal(np.pi/2,.62,520); q=np.stack([np.interp(k,t,c[:,j]) for j in range(3)],1); q+=np.stack([0*k,np.cos(a),np.sin(a)],1)*np.interp(k,t,rad)[:,None]*1.03; nn=np.stack([0*k,np.cos(a),np.sin(a)],1); p.leaves(q,unit(nn*.3+r.normal(0,1,(520,3))),nn,.10*r.uniform(.6,1.3,520),.05,["oerjong","clover","ivy"],1.,nn,.5,.1,.1,.3,.9,slot="foliage",flutter=.3)
    for k in range(3): u=(.2,.52,.83)[k]; s=np.array([np.interp(u,t,c[:,j]) for j in range(3)])+UP*np.interp(u,t,rad)*.9; bromelia(p,s,1.2)

@model("tree_tempel_a")
def tempelboom(p,i):
    """The fig on the temple: it holds the stones, or they hold it. Its roots run down over the terraces. Stands in the same place as stone_rots_tempel."""
    r=p.rng; high=lambda q:np.interp(q,[0,3.2,3.21,4.2,4.21,6.3,6.31,8.6,8.61,11.,11.01,20],[13.9,13.9,10.2,10.2,7.8,7.8,5.2,5.2,2.6,2.6,-.1,-.6]); base=np.array([-1.6,.9,13.7]); H=30.; n=14; t=np.linspace(0,1,n); tr=base+np.stack([.7*np.sin(t*2.4),-.6*t,8.2*t],1); loft(p,tr,.82*(1-.35*t)*(1+.7*np.exp(-t*9)),"bark_camphor",40,lambda run,a:1+.12*np.sin(a*7+run*.7)*np.exp(-run*.25)+.05*np.sin(a*4+run),tile=(1.6,2.6))
    def drape(xy,o,lift):      # over the terraces: along the top, down the face, along the next
        q=np.maximum(np.abs(xy[:,0]),np.abs(xy[:,1])); z=high(q); P=[]
        for j in range(len(xy)):
            if j and abs(z[j]-z[j-1])>1.: P+=[np.append(xy[j]+(xy[j]-xy[j-1])*.3*np.sin(f*3.1)+o*.06+r.normal(0,.035,2),z[j-1]*(1-f)+z[j]*f) for f in np.linspace(.1,.9,6)]
            P.append(np.append(xy[j],z[j]+lift))
        P=np.array(P); return P[np.r_[True,np.linalg.norm(np.diff(P,axis=0),axis=1)>.04]]
    def root(P,w0,w1,k): loft(p,P,np.linspace(w0,w1,len(P))*(1+.20*np.sin(np.arange(len(P))*.9+k)),"bark_camphor",9 if w0>.12 else 6,lambda run,a,k=k:1+.22*np.sin(a*2+run*1.1+k)+.12*np.sin(a*3-run*2.3+k*2),tile=(.6,1.3),ao=lambda run,b:.62+.25*np.sin(b)+0*run)
    for k in range(31):
        a=k*2.39996+r.uniform(-.2,.2); o=ring(a)[:2]; far=r.uniform(6.5,15.) if abs(np.cos(a))<.9 or np.cos(a)<0 else r.uniform(4.,6.); m=int(far*5); s=np.linspace(.3,far,m); wob=np.cumsum(r.normal(0,.13,m))+.45*np.sin(s*r.uniform(.6,1.3)+k); xy=base[None,:2]*np.clip(1-s/4.,0,1)[:,None]+o[None]*s[:,None]+np.array([-o[1],o[0]])[None]*(wob*np.clip(s/4.,0,1))[:,None]; w=r.uniform(.13,.27)*(1. if k%3 else .75)
        root(drape(xy,o,w*.25),w*1.25,.035,k)
        for c in range(3 if w>.17 else 2):      # it splits, and splits again: fingers that hold the stones
            j0=int(m*r.uniform(.16,.62)); b=a+r.choice([-1,1])*r.uniform(.35,1.05); d=ring(b)[:2]; n2=int(r.uniform(9,24)); s2=np.arange(n2)*.2; side=np.cumsum(r.normal(0,.07,n2))*np.clip(s2,0,1); xy2=xy[j0]+(o+(d-o)*np.clip(s2/1.2,0,1)[:,None])*s2[:,None]+np.array([-d[1],d[0]])[None]*side[:,None]; w2=w*r.uniform(.38,.62); root(drape(xy2,d,w2*.2),w2,.018,k*3+c)
            if n2>14: j3=int(n2*.5); b3=b-np.sign(b-a)*r.uniform(.4,1.); d3=ring(b3)[:2]; s3=np.arange(8)*.2; root(drape(xy2[j3]+d3*s3[:,None]+r.normal(0,.02,(8,2)),d3,.01),w2*.55,.012,k*5+c)
    W=9.5; trunk=np.array([tr[-3],tr[-1],tr[-1]+UP*.5]); pl=[(0,0,.93,.48,84),(-.55,.25,.84,.42,74),(.52,.35,.86,.42,74),(.25,-.60,.82,.40,66),(-.42,-.50,.87,.36,54),(.85,-.10,.78,.28,34),(-.10,.85,.78,.28,34)]; P,par,R,Q=crown(p,trunk,H,W,pl,.64,1.05,.55,"bark_camphor",25000,(.30,.14),["oerblad","oak","oerblad","baobab"],twist(5,.08,.8),spread=.44,thin=.044,out=.8,deep=.17,flat=.4,most=2100); dress(p,P,par,R,trunk,18,7,12.,11.,.9)

# ------------------------------------------------------------------ lower down
@model("tree_palm_woud_a","tree_palm_woud_b")
def palmwoud(p,i):
    """Slender palms in a family: three or four stems out of one foot, with feathers that hang."""
    r=p.rng
    for k,(h,a,out) in enumerate((((11.5,.4,1.6),(9.2,2.6,2.1),(7.,4.5,1.8),(4.6,5.6,1.1)),((7.6,1.,1.2),(5.2,3.3,1.5),(3.4,5.,1.)))[i]):
        n=18; t=np.linspace(-.04,1,n); o=ring(a); s=o*.25; c=s+o*out*(np.maximum(t,0)**1.7)[:,None]+np.stack([0*t,0*t,h*t],1); loft(p,c,.085*(1-.25*np.maximum(t,0))*(1+.7*np.exp(-np.maximum(t,0)*22)),"bark_rings",11,tile=(.5,.7)); e=c[-1]; d=unit(c[-1]-c[-2]); p.tube(np.stack([e-d*.05,e+d*.35,e+d*.75]),[.085,.075,.045],9,"foliage",paint="oerjong",lo=.45,hi=.8); e=e+d*.7; m=(12,10)[i]
        for j in range(m): b=j*2.39996+k; u=(j+.5)/m; q=ring(b); L=(2.5,2.0)[i]*r.uniform(.9,1.08); f=bezier(e,e+q*L*(.25+.20*u)+UP*L*(.72-.55*u),e+q*L*(.80+.1*u)-UP*L*(-.05+.75*u),10); frond(p,f,["oerblad","palm","oerblad"],L*.30,24,.085,.25,.85,ao0=.5,droop=.55,rib=.016)
        if h>5: 
            for j in range(3): q=ring(j*2.1+k); s2=e-d*.75; z=bezier(s2,s2+q*.35-UP*.05,s2+q*.45-UP*.6,6); p.tube(z,np.linspace(.012,.006,6),4,"foliage",paint="honey",lo=.4,hi=.8); b_=ball(20,r); w=z[-1]+r.normal(0,1,(26,3))*[.07,.07,.16]; [p.lathe([(.018,-.018,.5),(.026,0,.7),(.012,.02,.8)],"poppy" if j%2 else "zwart",g,6,slot="foliage") for g in w[:18]]
@model("tree_waaier_a")
def waaier(p,i):
    """A fan palm: whole round leaves, folded like paper."""
    r=p.rng; H=3.1; n=12; t=np.linspace(-.05,1,n); c=np.stack([.35*np.maximum(t,0)**1.6,0*t,H*t],1); p_=.055; loft(p,c,p_*(1+.6*np.exp(-np.maximum(t,0)*12)),"bark_palm",10,tile=(.5,.6)); e=c[-1]
    for j in range(15): u=(j+.5)/15; o=ring(j*2.39996); L=r.uniform(.9,1.25); q=e+unit(o*(.35+1.0*u)+UP*(1.05-1.15*u))*L; p.tube(bezier(e,(e+q)/2+UP*.12,q,6),np.linspace(.014,.009,6),4,"foliage",paint="oerjong",lo=.35,hi=.75); fan(p,q-unit(o)*.05,unit(o*1.+UP*(.35-.9*u)),r.uniform(.62,.78),["oerblad","palm"],30,5.7,.25,.9,cone=.12,ao=.6+.4*(1-u))
@model("bush_banaan_a","bush_banaan_b")
def banaan(p,i):
    """A banana plant: torn sails of leaves, a bunch with a purple heart under it."""
    r=p.rng
    for k,(x,y,h) in enumerate((((0,0,2.7),(.75,.35,1.6),(-.45,.70,1.1)),((0,0,1.9),(-.6,.3,1.2)))[i]):
        at=np.array([x,y,-.1]); top=at+UP*h+np.append(r.normal(0,.08,2),0); p.tube(bezier(at,at+UP*h*.5,top,8),np.linspace(.15,.065,8)*(.6+.4*h/2.7),11,"grow",paint="lime",lo=.35,hi=.62,sway=.1); m=(9,7,6)[k]
        for j in range(m):
            a=j*2.39996+k; u=(j+.5)/m; o=ring(a); L=h*(.86-.10*u)*r.uniform(.92,1.08); c=bezier(top,top+o*L*(.16+.26*u)+UP*L*(.80-.42*u),top+o*L*(.62+.26*u)+UP*L*(.42-.95*u*u),12); t=np.linspace(0,1,12); torn(p,c[1:],(.155*L+.05)*np.sin(np.clip(t[1:]*.88+.09,0,1)*np.pi)**.55,"oerjong" if u<.45 else ("baobab","oerblad")[j%2],r.integers(9,15),.30,.88,ao=.65+.35*(1-u),hang=.5+.8*u,edge="thatch" if u>.6 else None)
        if k==0:
            o=ring(1.1); q=bezier(top,top+o*.5+UP*.25,top+o*.62-UP*.75,10); p.tube(q,np.linspace(.040,.022,10),7,"grow",paint="lime",lo=.35,hi=.6)
            for z in range(5):
                s=q[5]+(q[8]-q[5])*z/4
                for b in np.arange(9)*.698+z*.3: w=ring(b); f=bezier(s+w*.03,s+w*.13-UP*.01,s+w*.15+UP*.13,5); p.tube(f,np.array([.016,.024,.025,.020,.006])*(1-.08*z),5,"grow",paint="sun" if i==0 else "oerjong",lo=.5,hi=.95)
            p.lathe([(.01,.02,.3),(.075,-.05,.35),(.085,-.13,.4),(.05,-.24,.5),(.0,-.30,.3)],"tulip_violet",q[-1],9)
@model("bush_paraplu_a","bush_paraplu_b")
def paraplu(p,i):
    """Elephant's ears: leaves as wide as he is tall. When it rains he can stand under them."""
    r=p.rng; m=(9,7)[i]; H=(2.3,1.5)[i]
    for j in range(m):
        u=(j+.5)/m; a=j*2.39996; o=ring(a); h=H*(1.05-.55*u)*r.uniform(.94,1.06); e=o*h*(.22+.48*u)+UP*h*(1.-.18*u); s=bezier(np.array([0,0,-.06])+o*.06,o*h*.10+UP*h*.65,e,9); p.tube(s,np.linspace(.040,.018,9)*H/2,7,"grow",paint="oerjong",lo=.25,hi=.7,sway=.2); L=h*r.uniform(.50,.58); d=unit(o*.80-UP*(.50+.25*u)); c=np.stack([e-d*L*.30+d*L*1.25*q-UP*L*.22*q*q for q in np.linspace(0,1,13)]); t=np.linspace(0,1,13); w=L*.56*np.clip(t*7+.35,0,1)**.5*np.clip(1-t**2.3,0,1)**.75; pane(p,c,w,("oerblad","oerjong","oerblad","baobab")[j%4],fold=.10,curl=.24,wave=.016,veins=6.,lo=.20,hi=.92,ao=.62+.38*(1-u),cross=11,heart=.26)
@model("bush_heliconia_a")
def heliconia(p,i):
    """Lobster claws, red and yellow, hang between the paddles: the hummingbirds' table."""
    r=p.rng
    for j in range(15):
        a=j*2.39996; u=(j+.5)/15; o=ring(a); s=o*.30*np.sqrt(u)*r.uniform(.6,1.3)-UP*.05; h=r.uniform(1.0,1.7)*(1.05-.3*u); e=s+o*h*(.10+.25*u)+UP*h*.62; p.tube(bezier(s,s+UP*h*.3,e,6),np.linspace(.020,.010,6),5,"grow",paint="oerjong",lo=.3,hi=.7,sway=.2); c=bezier(e,e+o*h*.12+UP*h*.32,e+o*h*(.38+.15*u)+UP*h*(.36-.35*u),10); t=np.linspace(0,1,10); pane(p,c,.13*h*np.sin(np.clip(t*.9+.07,0,1)*np.pi)**.6,("oerblad","oerjong")[j%2],fold=.35,curl=.2,veins=12.,cross=5,lo=.25,hi=.85,ao=.6+.4*(1-u))
    for j in range(5):
        a=j*1.257+.6; o=ring(a); q=bezier(o*.12,o*.18+UP*1.25,o*.46+UP*.80,12); p.tube(q,np.linspace(.016,.008,12),5,"grow",paint="poppy",lo=.4,hi=.8)
        for z in range(8): s=q[4+z] if 4+z<12 else q[-1]; d=unit(q[min(11,5+z)]-q[3+z] if z<8 else o); w=unit(np.cross(d,UP))*(1 if z%2 else -1); L=.20*(1-.07*z); p.leaves(np.stack([s,s]),np.stack([unit(w+d*.35+UP*.1)]*2),np.stack([UP,-UP]),L,.055,["heliconia"],1.,None,0,.55,-.12,.35,.95,.35,.1,detail=True); p.leaves(s[None]+w*L*.62,unit(w+d*.2)[None],UP[None],L*.42,.028,["sun"],1.,None,0,.4,0,.6,1.,.4,.1)
@model("bush_woud_a","bush_woud_b")
def struik(p,i):
    """Dark shrubs with shining leaves, orange berries in the one, white stars in the other."""
    r=p.rng; Q=dome(p,(1.25,1.0)[i],(1.7,1.2)[i],(110,90)[i],(13,12)[i],((.19,.085),(.15,.07))[i],(["oerblad","oerblad","oerjong"],["oerblad","apple"])[i],"cocoa",18,.12,slot="foliage",lo=.18,hi=.85); k=r.permutation(len(Q))[:(30,34)[i]]
    for q in Q[k]:
        q=q*1.05
        if i==0: [p.lathe([(.012,-.012,.5),(.02,0,.8),(.008,.018,.95)],"vuurkoraal",q+r.normal(0,.03,3),6,slot="foliage") for _ in range(4)]
        else: bloom(p,q,unit(q*[1,1,.5]+UP*.4),.075,5,"white","yellow",.35,1)

# ------------------------------------------------------------------ on the floor
@model("fern_woud_a","fern_woud_b")
def varen(p,i):
    r=p.rng; m=(17,13)[i]; z=(.85,.55)[i]
    for j in range(m): u=(j+.5)/m; o=ring(j*2.39996); L=z*r.uniform(.85,1.1); c=bezier(o*.03,o*L*(.25+.2*u)+UP*L*(.85-.4*u),o*L*(.95+.05*u)+UP*L*(.25-.25*u),8); frond(p,c,["fern","oerjong","oerblad"],L*.24,(18,15)[i],.28,.2,.85,slot="grow",ao0=.4,droop=.12,rib=.007,paint="fern",first=.12,sharp=.3)
@model("fern_calathea_a")
def calathea(p,i):
    """Painted leaves: every one looks as if somebody drew on it."""
    r=p.rng
    for j in range(16): u=(j+.5)/16; o=ring(j*2.39996); h=.55*r.uniform(.8,1.1); s=o*.05; e=s+o*h*(.15+.45*u)+UP*h*(.75-.35*u); p.tube(np.stack([s,(s+e)/2+UP*.04,e]),[.008,.007,.005],4,"grow",paint="heliconia",lo=.2,hi=.5); c=bezier(e,e+o*.14+UP*.10,e+o*.34+UP*(.06-.14*u),9); t=np.linspace(0,1,9); pane(p,c,.085*np.sin(np.clip(t*.92+.05,0,1)*np.pi)**.65,("agave","oerjong","agave")[j%3],fold=.25,curl=.25,veins=7.,cross=7,lo=.08,hi=.98,ao=.55+.45*(1-u))
@model("flowers_orchidee")
def orchidee(p,i):
    r=p.rng
    for j in range(5):
        s=np.append(r.normal(0,.36,2),-.02); a=r.uniform(0,6.28); o=ring(a); p.leaves(np.tile(s,(5,1)),unit(ring(np.arange(5)*1.257+a)+UP*.5),np.tile(UP,(5,1)),r.uniform(.16,.24),.05,["oerblad","oerjong"],.8,None,0,.25,.25,.3,.8,slot="grow",detail=True,flutter=.3); h=r.uniform(.30,.52); c=bezier(s,s+UP*h,s+o*h*.6+UP*h*.80,9); p.tube(c,np.linspace(.006,.003,9),4,"grow",paint="oerjong",lo=.3,hi=.6,sway=.4)
        for z in range(5): q=c[3+z]; bloom(p,q-UP*.01,unit(o*.7+unit(np.cross(o,UP))*(.8 if z%2 else -.8)+UP*.2),.052*(1-.05*z),5,("orchidee","orchidee","lelie")[j%3],"yellow",.15,1)
@model("leaves_woud")
def strooisel(p,i):
    """What lies on the floor of the jungle: great brown and yellow leaves."""
    r=p.rng; n=34; q=np.concatenate([r.normal(0,.62,(n,2)),r.uniform(.004,.03,(n,1))],1); a=ring(r.uniform(0,6.28,n)); p.leaves(q,a,unit(UP+r.normal(0,.22,(n,3))),r.uniform(.16,.34,n),r.uniform(.07,.14,n),["leaf_brown","thatch","leaf_orange","leaf_brown"],1.,None,0,.14,-.10,.15,.75,detail=True,flutter=0.)
@model("tree_liaan_a")
def liaanboom(p,i):
    """The tree he swings from: it holds one great arm out over the water, 11.4 metres up, and at 7.5 metres the liana hangs from it (that one moves: rol_liaan)."""
    r=p.rng; H=22.; Ht=14.; c,rad=walls(p,Ht,.86,6,2.5,5.2,77,"bark_camphor",96,48,(-.045,.02),.30,(1.5,2.6)); trunk=np.array([c[-3],c[-1],c[-1]+UP*.6]); W=8.6
    P,par,R,Q=crown(p,trunk,H,W,[(-.05,0,.92,.52,80),(-.62,.22,.82,.44,66),(.40,.42,.84,.40,56),(.02,-.64,.80,.40,56),(-.30,.66,.77,.34,40)],.62,1.05,float(rad[-1])*.95,"bark_camphor",(17000),(.38,.165),["oerblad","oerblad","oerjong"],twist(5,.06,.8),spread=.42,out=.8,deep=.28,flat=.45,most=2000); dress(p,P,par,R,trunk,8,9,3.,10.)
    k=int(np.argmin(np.abs(c[:,2]-9.2))); s0=c[k]; a=bezier(s0-np.array([.05,0,.55]),s0+np.array([2.2,.1,.6]),np.array([5.,.25,11.35]),9); b=bezier(a[-1],np.array([7.5,.05,11.62]),np.array([11.4,-.5,12.9]),10); arm=np.concatenate([a,b[1:]]); m=len(arm); t=np.linspace(0,1,m); loft(p,arm,(.42*(1-.80*t**1.15)+.10*np.exp(-t*9))*np.interp(t,[0,.05,.10],[.35,.85,1.]),"bark_camphor",22,twist(5,.07,.7),tile=(1.2,2.2))
    E=[]
    for j in range(20):
        u=.50+.50*(j+.5)/20 if j<15 else .22+.05*(j-15); e=np.array([np.interp(u,t,arm[:,q]) for q in range(3)]); o=unit(ring(j*2.39996)*[.55,1.,1.]+UP*r.uniform(.25,.9)+np.array([.35,0,0])); L=r.uniform(1.0,2.1)*(1.15-.35*u); g=bezier(e,e+o*L*.6,e+o*L+UP*.25*L,6); p.tube(g,np.linspace(.055,.014,6),6,"bark_camphor"); E+= [g[3],g[4],g[5],g[5]+o*.2]
    E=np.array(E); bunches(p,E,unit(E-np.array([7.5,0,10.8])),26,(.38,.165),["oerblad","oerblad","oerjong"],np.array([8.,0,12.2]),np.array([4.6,3.,2.2]),.42,.7,.45,(.34,1.),lo=.24,hi=.86,flutter=.9)
    for j in range(7): q=np.array([np.interp((.28,.36,.50,.74,.82,.90,.97)[j],t,arm[:,k2]) for k2 in range(3)]); L=(5.5,2.2,3.1,4.6,2.4,5.2,1.9)[j]; rope(p,bezier(q,q-UP*L*.5+np.append(r.normal(0,.25,2),0),q-UP*L+np.append(r.normal(0,.3,2),0),10),r.uniform(.016,.032),leaves=int(L*3),twine=j%2==0,sway=.4)
    for j in range(9): u=.12+.75*j/9; q=np.array([np.interp(u,t,arm[:,k2]) for k2 in range(3)]); bromelia(p,q+UP*(.40*(1-.80*u)*.85)+np.array([0,r.normal(0,.08),0]),r.uniform(.8,1.4))
    x=np.linspace(0,2*np.pi*2.6,40); rr=.21; p.tube(np.stack([7.5+.022*x-.16,.05+np.cos(x)*rr,11.53+np.sin(x)*rr],1),.050,7,"foliage",paint="liaan",lo=.2,hi=.7)
@model("rol_liaan")
def rol_liaan(p,i):
    """The liana itself, ten metres, hanging from nought: thick as his arm, with leaves above and a knot under his feet."""
    r=p.rng; n=30; z=np.linspace(.15,-9.75,n); c=np.stack([.030*np.sin(z*1.3),.030*np.sin(z*1.7+1),z],1); run=-z*2.6
    for k,w in ((0,.036),(1,.028)): p.tube(c+np.stack([np.cos(run+k*np.pi),np.sin(run+k*np.pi),0*z],1)*.030*(1+.25*np.sin(z*2.3+k))[:,None],w*(1+.18*np.sin(z*5.1+k*2)),7,"bark_camphor")      # two stems of wood that have grown round each other
    fine=np.linspace(.1,-9.6,64); p.tube(np.stack([.030*np.sin(fine*1.3)+np.cos(fine*1.9)*.068,.030*np.sin(fine*1.7+1)+np.sin(fine*1.9)*.068,fine],1),.010,5,"foliage",paint="liaan",lo=.2,hi=.7)
    u=r.uniform(0,.62,46); q=np.stack([0*u,0*u,-.2-9.4*u],1); o=unit(np.stack([r.normal(0,1,46),r.normal(0,1,46),-.35+0*u],1)); p.leaves(q+o*.05,o,unit(UP-o*.3),.20*r.uniform(.7,1.2,46),.085,["oerjong","oerblad"],r.uniform(.7,1.,46),None,0,.2,.25,.3,.9,slot="foliage",flutter=1.)
    a=np.linspace(0,2*np.pi*2.2,34); p.tube(np.stack([.095*np.cos(a),.095*np.sin(a),-9.62-.17*a/a[-1]],1),.055,7,"foliage",paint="liaan",lo=.25,hi=.8)
    for k in range(3): o=ring(k*2.1); p.tube(np.stack([o*.04+UP*-9.75,o*.10+UP*-9.95,o*.07+UP*-10.15,o*.13+UP*-10.3]),[.03,.024,.016,.006],5,"foliage",paint="liaan",lo=.2,hi=.7)
