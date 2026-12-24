"""The flowers of the meadow, made again (natuur-noord, 23 December). Read by noord.py after bloem_noord.py. The old ones were one star of pointed petals in six colours, flat as paper from close by;
here every kind has its own build: round petals that lie over each other, a heart that stands up, bells that are open, clocks of dandelion. Same names and same size as before, so they come up everywhere the old ones stood."""
def bloemblad(p,P,D,U,L,W,names,lo=.4,hi=.95,cup=.0,drop=.05,across=3,round_=.55,tone=.28,ruche=0.,flutter=.5,ao=1.):
    """Petals with a round end. cup: how far the sides come up; drop: how far the end hangs; ruche: crumpled like silk. across: points side by side."""
    r=p.rng; n=len(P); one=np.ones(n); D=unit(D); S=unit(np.cross(D,U)); U=unit(np.cross(S,D)); L=one*L; W=one*W; col,shade=p.paint(names,n,lo,hi)
    st=((0.,.16),(.34,.66),(.66,1.),(.90,.74),(1.,.30)) if across>2 else ((0.,.30),(.50,1.),(.88,.80),(1.,.25)); V=[];N=[];A=[];B=[];C=[]; ph=r.uniform(0,6.28,n); m=len(st)
    for t,w in st:
        w=w if t<.9 else w*(round_/.55); c=P+D*(L*t)[:,None]-U*(drop*L*t*t)[:,None]
        for j in range(across):
            s=-1+2*j/(across-1); up=cup*W*w*s*s*.5+ruche*L*t*np.sin(ph+j*2.3+t*5.); V.append(c+S*(s*W*.5*w)[:,None]+U*up[:,None]); N.append(unit(U-S*(s*cup*.9)+D*(drop*t)-S*(ruche*2.*np.cos(ph+j*2.3+t*5.))[:,None]))
            A.append(np.stack([np.full(n,1.)*col,np.clip(shade+tone*(t-.45)+(.05 if j%2 else -.03),.01,.99)],1)); B.append(np.tile([.5+.5*s,1-t],(n,1))); C.append(np.stack([one*ao*(.70+.30*t),1.-flutter*t*one],1))
    V,N,A,B,C=(np.stack(q,1).reshape(-1,np.shape(q[0])[1]) for q in (V,N,A,B,C)); F=[]
    for k in range(m-1):
        for j in range(across-1): a=k*across+j; F+=[[a,a+across,a+1],[a+1,a+across,a+across+1]]
    p.add("grow",V,(np.array(F)[None]+np.arange(n)[:,None,None]*m*across).reshape(-1,3),N,A,B,C)
def krans(p,H,ax,petals,R,W,names,open_=.95,rise=.12,start=.12,turn=0.,**kw):
    """A ring of round petals on every flower. open_ 1 = flat, 0 = shut."""
    r=p.rng; n=len(H); ax=unit(ax); A,B=frame(ax); R=np.ones(n)*R; ph=np.zeros(n)+turn
    a=(np.arange(petals)*6.2832/petals)[None]+ph[:,None]+r.normal(0,.06,(n,petals)); d=(np.cos(a)[...,None]*A[:,None]+np.sin(a)[...,None]*B[:,None]).reshape(-1,3); X=np.repeat(ax,petals,0); L=np.repeat(R,petals)*r.uniform(.90,1.08,n*petals)
    bloemblad(p,np.repeat(H,petals,0)+d*(L*start)[:,None],unit(d*(open_+.05)+X*(1-open_+rise)),unit(X*(open_+.05)-d*(1-open_+rise)),L*(1-start),L*W,names,**kw)
def hart(p,H,ax,R,paint,high=.6,sides=7,lo=.35,hi=.7,sink=0.):
    """The heart of a flower: a dome with a crumbly edge."""
    n=len(H); ax=unit(ax); A,B=frame(ax); R=np.ones(n)*R; col,sh=p.paint(paint,n,lo,hi); V=[];N=[];U=[]
    for e,l in ((0.,-.18),(.55,.0),(1.05,.16)):
        for j in range(sides): a=j*6.2832/sides+e; o=np.cos(a)*A+np.sin(a)*B; k=1.+.10*np.sin(j*2.4+e*9); V.append(H+o*(R*np.cos(e)*k)[:,None]+ax*(R*high*(np.sin(e)-sink))[:,None]); N.append(unit(o*np.cos(e)+ax*(np.sin(e)+.15))); U.append(np.stack([col,np.clip(sh+l+.10*(j%2),.01,.99)],1))
    V.append(H+ax*(R*high*(1.02-sink))[:,None]); N.append(ax); U.append(np.stack([col,np.clip(sh+.2,.01,.99)],1)); V=np.stack(V,1).reshape(-1,3); N=np.stack(N,1).reshape(-1,3); U=np.stack(U,1).reshape(-1,2); F=[]
    for k in range(2):
        for j in range(sides): a,b=k*sides+j,k*sides+(j+1)%sides; F+=[[a,b,a+sides],[b,b+sides,a+sides]]
    F+=[[2*sides+j,2*sides+(j+1)%sides,3*sides] for j in range(sides)]; m=3*sides+1; k=len(V); p.add("grow",V,(np.array(F)[None]+np.arange(n)[:,None,None]*m).reshape(-1,3),N,U,None,np.stack([np.ones(k),np.full(k,.6)],1))
def meeldraad(p,H,ax,m,L,paint,W=.0022,out=.5,top=None):
    """Stamens: thin threads round the heart, each with a crumb on top."""
    r=p.rng; n=len(H); ax=unit(ax); A,B=frame(ax); a=r.uniform(0,6.28,(n,m)); o=(np.cos(a)[...,None]*A[:,None]+np.sin(a)[...,None]*B[:,None]).reshape(-1,3); X=np.repeat(ax,m,0); D=unit(X+o*out*r.uniform(.5,1.2,(n*m,1))); Q=np.repeat(H,m,0)+o*L*.10
    p.leaves(Q,D,o,L,W,paint,.9,X,.5,0.,0.,.3,.9,.7,flutter=.5); p.leaves(Q+D*L*.86,unit(o+X*.3),X,W*3.2,W*2.2,top or paint,1.,X,.5,0.,0.,.4,.95,.5,flutter=.5)
def stengel(p,P,H,ax,r0=.0034,paint="stem",loof=1,L=.10,W=.020,names=("stem","clover"),hang=.35):
    """Stems with a bend, and narrow leaves that really have a shape."""
    r=p.rng; n=len(P)
    for a,b,x in zip(P,H,unit(ax)): c=bezier(a,a+(b-a)*[.15,.15,.75]+r.normal(0,.010,3)*[1,1,0],b-x*.002,5); p.tube(c,np.linspace(r0,r0*.6,5),3,"grow",paint=paint,lo=.2,hi=.62,sway=.75)
    if loof: k=n*loof; t=r.uniform(.05,.62,k); Q=np.repeat(P,loof,0)+np.repeat((H-P)*[1,1,1],loof,0)*np.stack([t*.3,t*.3,t],1); o=way(r,k); blad(p,Q,unit(o+UP*r.uniform(.4,1.,(k,1))),np.tile(UP,(k,1)),L*r.uniform(.6,1.15,k)*(1.1-.6*t),W,list(names),.55+.45*t,lo=.28,hi=.75,droop=hang,fold=.12)
def tussen(p,n,half,names=("grass","meadow"),lo=.14,hi=.32):
    """Fine grass between the flowers, so that a patch is never bare stems."""
    r=p.rng; q=r.uniform(-half,half,(n,2)); q=q[(q**2).sum(1)<half*half*1.15]; m=len(q); p.blades(np.concatenate([q,np.full((m,1),-.03)],1),way(r,m),r.uniform(lo,hi,m),r.uniform(.005,.009,m),list(names),r.uniform(.3,.9,m),2)
def op_steel(r,q,h,lean=.30,sun=(.22,-.10)): o=way(r,len(q)); H=q+UP*h[:,None]+o*(h*.13)[:,None]; return H,unit(UP+o*lean*r.uniform(.3,1.4,(len(q),1))+np.array([*sun,0]))
# -------- the kinds; each takes feet q and makes whole plants of them
def margriet(p,q,s=1.):
    r=p.rng; n=len(q); H,ax=op_steel(r,q,r.uniform(.24,.46,n)*s,.42); stengel(p,q,H,ax,loof=2,L=.075,W=.014); R=r.uniform(.029,.039,n)
    for j in range(n): krans(p,H[j:j+1],ax[j:j+1],int(r.integers(17,22)),R[j],.24,"white",open_=r.uniform(.86,1.02),rise=.06,start=.26,turn=r.uniform(0,1),across=2,lo=.62,hi=.98,drop=.10,tone=.12,round_=.8)
    hart(p,H,ax,R*.31,"honey",.62); hart(p,H-ax*.004,-ax,R*.30,"stem",.35)
def boter(p,q,s=1.):
    r=p.rng; n=len(q); H,ax=op_steel(r,q,r.uniform(.22,.48,n)*s,.35); stengel(p,q,H,ax,.0026,loof=0); krans(p,H,ax,5,r.uniform(.017,.023,n),1.12,"yellow",open_=.62,rise=.05,start=.04,turn=r.uniform(0,6.28,n),lo=.62,hi=.99,cup=.35,drop=-.12,tone=.22); hart(p,H+ax*.003,ax,.0052,"clover",.8,6); meeldraad(p,H+ax*.002,ax,9,.0085,"honey",.0014,.9)
    k=n*3; Q=np.repeat(q,3,0)+np.repeat(H-q,3,0)*np.array([.3,.3,1.])*r.uniform(.05,.55,(k,1)); o=way(r,k)          # leaves cut in three, each part again a narrow leaf
    for b in (-.75,0.,.75): d=unit(o*np.cos(b)+np.cross(UP,o)*np.sin(b)+UP*.45); p.leaves(Q+o*.012,d,np.tile(UP,(k,1)),r.uniform(.030,.055,k),.012,["clover","stem"],.75,np.tile(UP,(k,1)),.5,.15,.2,.35,.8,.55,flutter=.5,detail=True)
def zijde(p,H,ax,R,ph,names,up=.55,wide=1.25,lo=.45,hi=.92,na=7,nr=6):
    """One petal of a poppy for every flower: a broad round bowl of silk, with slow folds that run out from the heart and an edge that is never quite even."""
    r=p.rng; n=len(H); ax=unit(ax); A,B=frame(ax); d=np.cos(ph)[:,None]*A+np.sin(ph)[:,None]*B; S=np.cross(ax,d); col,shade=p.paint(names,n,lo,hi); f1,f2,f3=r.uniform(0,6.28,(3,n)); V=[];A0=[];U=[];C=[]
    for i in range(nr):
        t=i/(nr-1)
        for j in range(na):
            s=-1+2*j/(na-1); w=np.sin(np.pi*min(1.,.12+.62*t)); edge=1-.20*abs(s)**2.4*t+.035*t*np.sin(f3+s*5.); out=R*t*edge*np.cos(s*.30); side=R*s*wide*.62*w*(.30+.70*t**.6)
            rise=R*(up*(t**1.5)*(1-.42*t)+.20*s*s*t)+R*.055*t*(np.sin(f1+s*4.6+t*1.4)+.6*np.sin(f2+s*8.3)); V.append(H+d*out[:,None]+S*(side*np.ones(n))[:,None]+ax*rise[:,None]); A0.append(np.stack([col,np.clip(shade+.30*(t-.55)+(-.30 if t<.15 else 0.)+.05*np.sin(f1+s*9.),.01,.99)],1)); U.append(np.tile([.5+.5*s,1-t],(n,1))); C.append(np.stack([np.full(n,.70+.30*t),np.full(n,1.-.55*t)],1))
    G=np.stack(V,1).reshape(n,nr,na,3); N=unit(np.cross(np.gradient(G,axis=2),np.gradient(G,axis=1))); N=N*np.sign((N*ax[:,None,None]).sum(-1,keepdims=True)+1e-6); N=unit(N+ax[:,None,None]*.35); F=[]
    for i in range(nr-1):
        for j in range(na-1): c=i*na+j; F+=[[c,c+1,c+na],[c+1,c+na+1,c+na]]
    q=lambda X:np.stack(X,1).reshape(n*nr*na,-1); p.add("grow",G.reshape(-1,3),(np.array(F)[None]+np.arange(n)[:,None,None]*nr*na).reshape(-1,3),N.reshape(-1,3),q(A0),q(U),q(C))
def klaproos(p,q,s=1.):
    r=p.rng; n=len(q); H,ax=op_steel(r,q,r.uniform(.36,.66,n)*s,.40); stengel(p,q,H,ax,.0030,"stem",3,.10,.026); R=r.uniform(.034,.044,n); f=r.uniform(0,6.28,n); up=r.uniform(.35,.85,n)
    for k,(z,w) in enumerate(((0.,1.),(3.1416,1.),(1.5708,.93),(4.7124,.93))): zijde(p,H+ax*(.0015*(k>1)),ax,R*w,f+z,"poppy",up*(1. if k<2 else 1.18))
    hart(p,H+ax*.004,ax,.0070,"clover",1.25,7,.3,.6); meeldraad(p,H+ax*.002,ax,16,.014,"cocoa",.0014,1.,"zwart" if "zwart" in grow.COLUMN else "cocoa")
def koren(p,q,s=1.):
    """Cornflower: a scaly bud, and round it trumpets that are torn into teeth."""
    r=p.rng; n=len(q); H,ax=op_steel(r,q,r.uniform(.34,.60,n)*s,.35); stengel(p,q,H-ax*.014,ax,.0028,"stem",3,.105,.010,("stem","bush2")); hart(p,H-ax*.013,ax,.0078,"stem",1.9,7,.3,.7); hart(p,H-ax*.012,-ax,.0074,"stem",.9,7,.25,.5); A,B=frame(ax); ph=r.uniform(0,6.28,n); u=np.repeat(ax,5,0); L=r.uniform(.019,.025,n)
    for k in range(8):
        a=ph+k*.7854; d=np.cos(a)[:,None]*A+np.sin(a)[:,None]*B; D=unit(d+ax*(.42+.22*(k%2))); S=np.cross(D,ax); Q=H+d*.003; p.leaves(Q,D,ax,L*.75,.006,"corn_blue",.9,ax,.5,.3,-.1,.25,.6,.7,flutter=.5); T=np.repeat(Q+D*(L*.55)[:,None],5,0); w=np.tile(np.linspace(-.95,.95,5),n)[:,None]
        p.leaves(T,unit(np.repeat(D,5,0)*np.cos(w)+np.repeat(S,5,0)*np.sin(w)),u,np.repeat(L*.62,5),.0062,"corn_blue",1.,u,.4,.15,.08,.50,.99,.45,flutter=.5)
    meeldraad(p,H,ax,12,.015,"lilac",.0022,.55,"hyacint" if "hyacint" in grow.COLUMN else "lilac")
def klaver(p,q,s=1.):
    """Red clover: a ball of small tubes, and leaves in threes with a pale mark."""
    r=p.rng; n=len(q); H,ax=op_steel(r,q,r.uniform(.14,.30,n)*s,.30); stengel(p,q,H,ax,.0028,loof=0); m=38; b=ball(m,r); b=b[b[:,2]>-.55]; m=len(b); A,B=frame(ax); O=(b[None,:,0:1]*A[:,None]+b[None,:,1:2]*B[:,None]+b[None,:,2:3]*ax[:,None]).reshape(-1,3); X=np.repeat(ax,m,0); s_=np.repeat(r.uniform(.8,1.15,n),m); p.leaves(np.repeat(H+ax*.008,m,0)+O*(.0045*s_)[:,None],unit(O+X*.55),unit(X-O*.5),.0145*s_,.0052,["pink","lilac","pink"],np.clip(.55+.45*np.tile(b[:,2],n)+.3,0,1),O,.7,.2,-.15,.30,.95,.72,flutter=.4)
    k=n*3; Q=np.repeat(q,3,0)+np.repeat(H-q,3,0)*r.uniform(.25,1.,(k,1))*np.array([.8,.8,.75])+way(r,k)*.022; o=way(r,k)
    for w in range(3): a=w*2.0944; d=o*np.cos(a)+np.cross(UP,o)*np.sin(a); bloemblad(p,Q,unit(d+UP*.12),np.tile(UP,(k,1)),r.uniform(.017,.026,k),.016,["clover","lawn"],lo=.35,hi=.8,cup=.2,drop=.12,tone=.2,ao=.85)
def grasklok(p,q,s=1.):
    """Harebells: thin as threads, two or three bells that nod."""
    r=p.rng; n=len(q); H,ax=op_steel(r,q,r.uniform(.22,.40,n)*s,.5); stengel(p,q,H,ax,.0017,loof=2,L=.06,W=.004); k=3; t=np.tile([1.,.86,.72],n)[:,None]; o=way(r,n*k); S=np.repeat(q,k,0)*(1-t)+np.repeat(H,k,0)*t; E=S+o*r.uniform(.016,.034,(n*k,1))+UP*.008
    for a,b,d in zip(S,E,o): p.tube(np.stack([a,(a+b)/2+UP*.006,b]),[.0011,.0010,.0009],3,"grow",paint="stem",lo=.4,hi=.7,sway=.7)
    klokje(p,E,unit(-UP+o*.35),r.uniform(.017,.022,n*k),.0165,["corn_blue","lilac","corn_blue"],lo=.50,hi=.92,flare=1.5)
def klokje(p,B,X,L,W,names,lo=.4,hi=.95,sides=5,flare=1.4,flutter=.6):
    """A bell in four rings with teeth that curl out: lighter than klok(), for where hundreds hang."""
    n=len(B); X=unit(X); one=np.ones(n); L=one*L; W=one*W; a,b=frame(X); col,shade=p.paint(names,n,lo,hi); V=[];N=[];A=[];U=[];C=[]; st=((0.,.22,-.16),(.30,.80,-.05),(.80,.86,.06),(1.,flare,.20))
    for t,w,l in st:
        for j in range(sides*2 if t==1. else sides*2):
            q=j*np.pi/sides; tooth=(1. if j%2==0 or sides==3 else .72) if t==1. else 1.; o=np.cos(q)*a+np.sin(q)*b; V.append(B+X*(L*(t if t<1. else (.97 if j%2==0 or sides==3 else .88)))[:,None]+o*(W*.5*w*tooth)[:,None]); N.append(unit(o+X*(.4*(w-.8)))); A.append(np.stack([col,np.clip(shade+l,.01,.99)],1)); U.append(np.tile([q/6.2832,1-t],(n,1))); C.append(np.stack([.72+.28*t+0*one,1.-flutter*one],1))
    V,N,A,U,C=(np.stack(q,1).reshape(-1,np.shape(q[0])[1]) for q in (V,N,A,U,C)); m=sides*2; F=[]
    for k in range(3):
        for j in range(m): c,d=k*m+j,k*m+(j+1)%m; F+=[[c,d,c+m],[d,d+m,c+m]]
    p.add("grow",V,(np.array(F)[None]+np.arange(n)[:,None,None]*4*m).reshape(-1,3),N,A,U,C)
def duizendblad(p,q,s=1.):
    """Yarrow: flat plates of tiny white flowers on stiff stems with feathery leaves."""
    r=p.rng; n=len(q); H,ax=op_steel(r,q,r.uniform(.30,.52,n)*s,.12); 
    for a,h,x in zip(q,H,ax):
        f=h-UP*.05; p.tube(np.stack([a,(a+f)/2,f]),[.0034,.003,.0026],3,"grow",paint="stem",lo=.3,hi=.6,sway=.6); m=9; w=np.arange(m)*2.39996; d=np.sqrt((np.arange(m)+.4)/m)*.042; T=h+np.stack([np.cos(w)*d,np.sin(w)*d,-.012*(d/.04)**2],1)
        for t in T: p.tube(np.stack([f,(f+t)/2-UP*.004,t]),[.0016,.0013,.0011],3,"grow",paint="stem",lo=.35,hi=.65,sway=.6)
        k=9; Q=np.repeat(T,k,0)+np.concatenate([r.normal(0,.0062,(m*k,2)),r.uniform(0,.004,(m*k,1))],1); g=way(r,m*k); p.leaves(Q-g*.003,g,np.tile(UP,(m*k,1)),.0070,.0068,["white","white","puff"],1.,np.tile(UP,(m*k,1)),.5,.1,0.,.55,.98,.5,flutter=.4)
        k=26; t=r.uniform(.05,.7,k); o=way(r,k); p.leaves(a+(f-a)*t[:,None],unit(o+UP*.6),np.tile(UP,(k,1)),r.uniform(.03,.06,k)*(1.2-t),.007,["stem","mos"] if "mos" in grow.COLUMN else ["stem"],.8,np.tile(UP,(k,1)),.6,.1,.2,.3,.8,.5,flutter=.4)
def rozet(p,q,m=9):
    """The toothed leaves of a dandelion, flat on the ground."""
    r=p.rng; n=len(q); k=n*m; w=np.tile(np.arange(m)*6.2832/m,n)+r.normal(0,.2,k); o=np.stack([np.cos(w),np.sin(w),0*w],1); Q=np.repeat(q,m,0)+UP*.035; L=r.uniform(.10,.17,k); blad(p,Q,unit(o+UP*r.uniform(.15,.6,(k,1))),np.tile(UP,(k,1)),L,.022,["clover","bush2","stem"],.8,lo=.3,hi=.75,droop=.5,fat=.7); S=np.cross(UP,o)
    for t in (.30,.48,.66):
        for s in (-1,1): p.leaves(Q+unit(o+UP*.3)*(L*t)[:,None],unit(S*s-o*.35+UP*.1),np.tile(UP,(k,1)),.020*(.7+t),.013,["clover","bush2","stem"],.75,np.tile(UP,(k,1)),.6,.1,.15,.3,.75,.35,flutter=.3)
def paardenbloem(p,q,s=1.):
    r=p.rng; n=len(q); H,ax=op_steel(r,q,r.uniform(.10,.24,n)*s,.25); stengel(p,q,H,ax,.0040,"stem",0); rozet(p,q); hart(p,H-ax*.002,-ax,.0085,"stem",1.2,7,.3,.6)
    for m,R,o in ((18,.022,.97),(15,.0185,.72),(11,.0145,.44)): krans(p,H+ax*(.004*(1-o)),ax,m,R,.24,["yellow","yellow","sun"] if "sun" in grow.COLUMN else "yellow",open_=o,rise=.02,start=.06,turn=o*7+np.arange(n)*2.1,across=2,lo=.55,hi=.98,drop=.05,tone=.25,round_=1.)
    hart(p,H+ax*.004,ax,.0058,"honey",.8,6)
def pluis(p,q,s=1.):
    """The clock: a ball of parachutes with air in between, the seeds dark inside."""
    r=p.rng; n=len(q); H,ax=op_steel(r,q,r.uniform(.16,.32,n)*s,.12); stengel(p,q,H,ax,.0036,"stem",0); hart(p,H-ax*.002,ax,.0062,"straw",.8,6)
    b=ball(58,r); m=len(b); O=np.tile(b,(n,1)); C=np.repeat(H+ax*.004,m,0); A,B=frame(O); k=n*m; p.leaves(C+O*.005,O,A,.022,.0011,"straw",.8,O,.8,0.,0.,.3,.8,.5,flutter=.4)
    for j in range(5): a=j*1.2566+r.uniform(0,1,k); d=np.cos(a)[:,None]*A+np.sin(a)[:,None]*B; p.leaves(C+O*.026,unit(d+O*.42),O,.0105,.0021,"puff",1.,O,.8,0.,0.,.6,1.,.5,flutter=.5)
@model("flowers_daisy")
def weide_margriet(p,i): margriet(p,plek(p.rng,40,.85,4,.24)); tussen(p,170,.95)
@model("flowers_butter")
def weide_boter(p,i): boter(p,plek(p.rng,54,.9,4,.27)); tussen(p,170,.95)
@model("flowers_poppy")
def weide_klaproos(p,i): klaproos(p,plek(p.rng,24,.85,3,.28)); tussen(p,130,.95,("straw","meadow","grass"),.18,.42)
@model("flowers_corn")
def weide_koren(p,i): koren(p,plek(p.rng,32,.85,4,.25)); tussen(p,130,.95,("straw","meadow","grass"),.18,.42)
@model("flowers_mix")
def weide_bont(p,i):
    """What a meadow in June is: seven kinds through each other, none of them alone."""
    r=p.rng; klaver(p,plek(r,9,.95,2,.24)); margriet(p,plek(r,8,.95,2,.22)); boter(p,plek(r,11,.95,3,.26)); koren(p,plek(r,5,.9,2,.24)); grasklok(p,plek(r,6,.9,2,.22)); duizendblad(p,plek(r,5,.9,2,.26)); tussen(p,220,1.05)
@model("flowers_puff")
def weide_pluis(p,i): r=p.rng; paardenbloem(p,plek(r,9,.85,3,.26)); pluis(p,plek(r,9,.8,3,.26)); tussen(p,130,.9,("grass","lawn"),.08,.2)
@model("flowers_hyacint_a","flowers_hyacint_b")
def hyacint(p,i):
    """Bluebells: stems that bow, and on one side five or six real bells with curled lips."""
    r=p.rng; n=(50,30)[i]; q=plek(r,n,1.05,6,.20); o=way(r,n); H=r.uniform(.22,.37,n); m=170; b=q[r.integers(0,n,m)]+r.normal(0,.035,(m,3))*[1,1,0]; p.blades(b,way(r,m),r.uniform(.15,.27,m),r.uniform(.009,.013,m),["stem","grass","tulip_leaf"],r.uniform(.4,1.,m),3); B=[];X=[];S=[]
    for a,d,h in zip(q,o,H):
        c=bezier(a,a+UP*h*1.10,a+UP*h*.93+d*h*.42,8); p.tube(c,np.linspace(.0040,.0014,8),3,"grow",paint="stem",lo=.3,hi=.6,sway=.7); k=int(r.integers(4,7)); u,g=along(c,np.linspace(.58,.985,k)); side=np.cross(UP,d)*np.where(np.arange(k)%2,1.,-1.)[:,None]*.30; e=u+unit(d*.8+side)*.011-UP*.004; B.append(e); X.append(unit(d*.30+side*.6-UP)); S.append(np.linspace(1.08,.66,k))
        for v,w in zip(u,e): p.tube(np.stack([v,(v+w)/2+UP*.003,w]),[.0010,.0009,.0009],3,"grow",paint="hyacint",lo=.2,hi=.4,sway=.7)
    B=np.concatenate(B);X=np.concatenate(X);S=np.concatenate(S); klokje(p,B,X,.0215*S,.0135*S,["hyacint","hyacint","lilac"],lo=.34,hi=.82,flare=1.8,sides=3)
