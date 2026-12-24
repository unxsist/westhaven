"""More of every sort (natuur-noord): the seedling, the old one, the one that fell. Read by noord.py, after wonder_noord.py."""
EGG,ROUND,UMBRELLA,crown_=(OLD[k] for k in ("EGG","ROUND","UMBRELLA","crown"))
def krimp(p,s):
    """A small tree is a big one seen small: finer twigs, more of them."""
    for slot in p.parts: p.parts[slot]=[(V*s,T,N,A,B,C) for V,T,N,A,B,C in p.parts[slot]]
def leg(p,turn,at=0.,z0=0.,soft=1.1,low=.16):
    """Lays a standing tree down along +x: turned `turn` degrees round its foot, lifted by z0; what would go into the ground is pressed flat on top of it, as branches are."""
    a=np.radians(turn); R=np.array([[np.cos(a),0,np.sin(a)],[0,1,0],[-np.sin(a),0,np.cos(a)]])
    for slot in p.parts:
        out=[]
        for V,T,N,A,B,C in p.parts[slot]:
            V=(V-[0,0,at])@R.T+[0,0,z0]; N=N@R.T; z=V[:,2]; V=V.copy(); V[:,2]=np.where(z<low,low*np.exp(np.clip((z-low)/soft,-9,0))-.03,z); out.append((V,T,N,A,B,C))
        p.parts[slot]=out
def plaat(p,C,s=1.,n=30,earth=True):
    """The plate of roots of a tree that fell along +x: it stands up on its side, with the earth that came along."""
    r=p.rng; C=np.asarray(C,float)
    for k in range(n):
        a=k*2.39996; o=np.array([0,np.cos(a),np.sin(a)]); L=r.uniform(1.0,2.0)*s*(1. if o[2]>-.2 else .55); m=8; t=np.linspace(0,1,m); c=C+o*(L*t)[:,None]+s*np.stack([-.25*t+.22*np.sin(t*5+k)*t,.18*np.sin(t*6+k*2)*t,.16*np.cos(t*5+k)*t],1); c[:,2]=np.maximum(c[:,2],-.1); p.tube(c,np.linspace(.13,.012,m)*s*r.uniform(.6,1.2),6,"bark_dood")
        j=r.integers(3,7); e=c[j]+unit(o+r.normal(0,.7,3))*r.uniform(.25,.6)*s; p.tube(np.stack([c[j],(c[j]+e)/2+r.normal(0,.05,3),e]),[.022,.014,.004],4,"bark_dood")
    if not earth: return
    m=22; n=11; u=np.linspace(0,1,n)[:,None]*np.ones(m+1); a=np.linspace(0,2*np.pi,m+1)[None]*np.ones((n,1)); w=1.28*s*(1+.12*np.sin(a*3+1)+.08*np.sin(a*7)); V=np.stack([C[0]+.05-.42*s*(1-u**2)+.07*np.sin(a*5+u*9),np.cos(a)*w*u,C[2]+np.sin(a)*w*u],2); V[...,2]=np.maximum(V[...,2],-.15)
    q=(np.arange(n-1)[:,None]*(m+1)+np.arange(m)[None]).ravel(); T=np.concatenate([np.stack([q,q+1,q+m+2],1),np.stack([q,q+m+2,q+m+1],1)]); N=unit(np.stack([-1.+0*u,np.cos(a)*u*.9,np.sin(a)*u*.9],2)); k=n*(m+1); col=np.full(k,(grow.COLUMN["cocoa"]+.5)/grow.WIDE)
    p.add("foliage",V.reshape(-1,3),T,N.reshape(-1,3),np.stack([col,np.clip(.35+.25*np.sin(a*9+u*14),.05,.9).ravel()],1),None,np.ones((k,2))); p.add("foliage",V.reshape(-1,3)+[.16,0,0],T,-N.reshape(-1,3),np.stack([col,np.full(k,.25)],1),None,np.ones((k,2)))
def mosrug(p,line,rad,n,size=.085,names=("mos","mos","lime"),wide=.75,ends=(.05,.95)):
    """Moss along the back of a trunk or a limb."""
    r=p.rng; t=r.uniform(*ends,n); q,g=along(line,t); R=np.interp(t,np.linspace(0,1,len(line)),rad); side=unit(np.cross(g,UP)+1e-6); up=np.cross(side,g); a=r.normal(0,wide,n); O=up*np.cos(a)[:,None]+side*np.sin(a)[:,None]; p.leaves(q+O*(R*.99)[:,None],unit(O*.4+r.normal(0,.6,(n,3))),O,size*r.uniform(.7,1.3,n),size*.65,list(names),r.uniform(.6,.95,n),O,.7,.2,.1,.2,.9,slot="foliage",flutter=.1)
def varens(p,q,n,big=.42,names=("fern","zwaard")):
    r=p.rng
    for k in range(n): a=k*2.4+r.uniform(-.3,.3); d=np.array([np.cos(a),np.sin(a),0]); L=big*r.uniform(.8,1.2); feather(p,bezier(q,q+d*L*.45+UP*L*.65,q+d*L+UP*L*.08,7),list(names),L*.22,.24,12,.25,.9,ao0=.5,rib=.004,paint="cocoa")
def zwam(p,q,o,s,tone=("cocoa","straw")):
    """A bracket fungus: a shelf on the side of a trunk."""
    o=unit(np.asarray(o,float)*[1,1,.0]+1e-9); x=np.cross(UP,o); m=9; a=np.linspace(-np.pi/2,np.pi/2,m); V=[q-o*.02+UP*.045*s,q-o*.02-UP*.035*s]; N=[UP,-UP]
    for f,h,nz in ((.62,.040,.8),(1.,.004,.3),(.94,-.016,-.5)): V+=[q+(o*np.cos(b)*1.0+x*np.sin(b))*s*.17*f*(1+.05*np.sin(b*5))+UP*h*s for b in a]; N+=[unit(o*np.cos(b)*.6+x*np.sin(b)*.6+UP*nz) for b in a]
    F=[]
    for k in range(m-1): i=2+k; F+=[[0,i,i+1],[i,i+m,i+m+1],[i,i+m+1,i+1],[i+m,i+2*m,i+2*m+1],[i+m,i+2*m+1,i+m+1],[1,i+2*m+1,i+2*m]]
    Y=[.35,.6]+[.45]*m+[.93]*m+[.75]*m; p.add("still",np.array(V),np.array(F),np.array(N),np.stack([np.full(len(V),(grow.COLUMN[tone[0]]+.5)/grow.WIDE),np.array(Y)*.95],1),None,np.ones((len(V),2)))

# ------------------------------------------------------------------ the giant forest: what stands between them
@model("tree_hemlock_a","tree_hemlock_b","tree_hemlock_c")
def hemlock(p,i):
    """Hemlock: fine and drooping, its top always bends over. It grows in the shade of the giants; the small ones stand on dead trunks."""
    H,R0,R,first,n=((30.,.40,4.3,.16,118),(13.5,.17,2.7,.06,74),(9.6,.12,2.7,.05,62))[i]; r=p.rng; path=wander(r,H,-.8,26,.012,.25); z=path[:,2]; t=np.clip(z/H,0,1); path[:,0]+=.055*H*np.clip((t-.86)/.14,0,1)**2; path[:,2]-=.020*H*np.clip((t-.92)/.08,0,1)**2
    f,_,_=roots(r,6,.45,.6); bole(p,path,R0*(1-.965*t**1.05)+.006,"bark_reus",24 if i==0 else 12,lambda zz,a:f(zz,a) if i<2 else 1+0*zz*a,ao=lambda zz,a:np.clip(.6+.1*zz,.5,1)); at=atline(path); giantcrown(p,at,H,first,R,n,["reus_jong","reus","pine"],trunk=lambda h:np.interp(h,z,R0*(1-.96*t)),seed_up=-.10,dens=(1.25,1.45,1.9)[i],moss=i==0,top=.985)
    if i==2: krimp(p,.44)
@model("tree_mosdoorn_a","tree_mosdoorn_b")
def mosdoorn(p,i):
    """A big old maple of the rain forest: every limb wears a sleeve of moss with beards hanging from it, and ferns ride along."""
    r=p.rng; H,R0=((17.,.52),(11.5,.34))[i]; z=np.linspace(-.9,H*.30,22); w=np.stack([.35*np.sin(z*.55),.30*np.cos(z*.45)-.30,z],1); t=np.clip(z/(H*.3),0,1); f,_,_=roots(r,7,.55,.8); form=lambda zz,a:f(zz,a)*(1+.07*np.sin(a*3+zz*1.3)+.04*np.sin(a*7-zz*2.)); rad=R0*(1.05-.16*t); bole(p,w,rad,"bark_mos",36,form,tile=(1.6,1.6)); cushions(p,w,rad,form,int(260*R0),5.); top=w[-1]; ends=[]
    for k in range((9,7)[i]):
        a=k*2.4+r.uniform(-.3,.3); steil=(.25,.62,1.25)[k%3]; o=np.array([np.cos(a),np.sin(a),0]); x=np.cross(UP,o); L=H*r.uniform(.42,.56)*(1.08-.22*steil); up=steil*r.uniform(.85,1.15); c=bezier(top-UP*r.uniform(0,.9),top+o*L*.45+UP*L*up*.42+x*r.uniform(-1,1),top+o*L*.82+UP*L*up+x*r.uniform(-1.3,1.3),18); c=c+np.stack([.16*np.sin(np.linspace(0,8,18)+k),.16*np.cos(np.linspace(0,7,18)+k*2),0*np.linspace(0,1,18)],1); rr=np.linspace(R0*.50,.045,18); bole(p,c,rr,"bark_mos",12,lambda zz,b:1+.08*np.sin(b*3+zz*2),tile=(1.2,1.2)); mosrug(p,c,rr*1.05,int(260*L/8),.10,wide=1.1,ends=(.02,.85)); q,_=along(c,r.uniform(.08,.85,int(L*9))); beard(p,q-UP*.10,r.uniform(.25,1.05,len(q))*(1. if i==0 else .7),["mos","baard","baard"],5,.06)
        for v in (.18,.34,.5): u,_=along(c,np.array([v])); varens(p,u[0]+UP*.12,5,.40)
        for b in range(9):
            v=.30+.70*(b+.5)/9; s,g=along(c,np.array([v])); d=unit(g[0]*.6+way(r,1)[0]*.9+UP*.25); l=L*r.uniform(.16,.34)*(1.15-.35*v); e=s[0]+d*l; u=bezier(s[0],s[0]+d*l*.5+UP*.10*l,e,7); p.tube(u,np.linspace(.040,.010,7),5,"bark_mos"); ends.append(along(u,np.linspace(.35,1.,5))[0])
            for h in range(3): w,g2=along(u,np.array([.35+.3*h])); d2=unit(g2[0]*.5+way(r,1)[0]+UP*r.uniform(-.1,.5)); l2=l*r.uniform(.35,.6); v2=bezier(w[0],w[0]+d2*l2*.5+UP*.06*l2,w[0]+d2*l2,5); p.tube(v2,np.linspace(.016,.006,5),3,"bark_mos"); ends.append(along(v2,np.linspace(.3,1.,4))[0])
            q,_=along(u,r.uniform(.1,.8,4)); beard(p,q,r.uniform(.15,.55,4),["baard","mos"],4,.05)
    P=np.concatenate(ends); m=(7,8)[i]; Q=np.repeat(P,m,0); n=len(Q); a=r.uniform(0,6.28,n); d=r.uniform(.05,.75,n); Q=Q+np.stack([np.cos(a)*d,np.sin(a)*d,r.normal(.05,.20,n)],1); ax=unit(UP+r.normal(0,.30,(n,3))); ao,soft=shade_in(Q,.42); D=unit(way(r,n)+UP*-.15); L=r.uniform(.26,.40,n); X=np.cross(ax,D)
    for k in (-1,0,1): p.leaves(Q,unit(D+X*k*.85),ax,L*(1.-.18*abs(k)),L*.54,["lime","oak2","lime","gold"],ao,soft,.6,.10,.12,.40,.78,slot="foliage",flutter=1.,tone=.10)

# ------------------------------------------------------------------ the pine wood
@model("tree_spruce_e","tree_spruce_f")
def sparmeer(p,i):
    """e: the seedling, as high as a door. f: the old one of the wood, thirty metres, bare below, with beards of lichen."""
    if i==0: fir(p,7.4,2.35,20,.10,["spruce","krom","spruce"],.03,.16,1.1); krimp(p,.38); return
    fir(p,31.,4.9,44,.50,["spruce","spruce","pine"],.20,.44,1.0); r=p.rng; q=[]
    for k in range(30): h=r.uniform(1.6,8.5); a=r.uniform(0,6.28); o=np.array([np.cos(a),np.sin(a),-.18]); L=r.uniform(.8,2.8); stub(p,o*.35+UP*h,o,L,r.uniform(.022,.045)); q.append(o*(.35+L*r.uniform(.3,.9))+UP*(h-.05))
    beard(p,np.repeat(np.array(q),3,0)+r.normal(0,.15,(90,3)),r.uniform(.25,.8,90),["baard"],4,.04)
@model("trunk_val_den")
def valden(p,i):
    """A spruce that fell last winter: its needles have gone red, its root plate stands up, a young one already grows in the light it left."""
    fir(p,17.,2.9,26,.30,["pine","gold","cocoa","pine"],.16,.20,.72); leg(p,88.,0,.62); plaat(p,(-.12,0,.72),.95,26); r=p.rng; k=np.linspace(.6,9.,20); mosrug(p,np.stack([k,0*k,.62+.02*k],1),.30-.016*k,240)
@model("tree_lariks_c","tree_lariks_d")
def lariksmeer(p,i):
    """c: the old larch that lost its top and made two new ones. d: a small one of gold."""
    if i==1: fir(p,7.8,2.2,20,.10,["lariks2","lariks","lariks2"],.05,.05,1.); krimp(p,.44); return
    r=p.rng; H=15.; path=wander(r,H,-.7,26,.02,.35); z=path[:,2]; t=np.clip(z/H,0,1); f,_,_=roots(r,7,.6,.8); rib=ribs(r,13,.07); bole(p,path,.62*(1-.55*t),"bark_pine",30,lambda zz,a:f(zz,a)*rib(zz,a),tile=(1.4,1.4)); at=atline(path); tops=[]
    for q in (-1,1): c=bezier(at(12.2),at(13.)+np.array([q*2.1,.3*q,.2]),at(14.)+np.array([q*1.9,.5*q,(9.6,7.6)[q>0]]),14); p.tube(c,np.linspace(.27,.03,14),9,"bark_pine"); tops.append(c)
    for k in range(7): a=k*.9; o=np.array([np.cos(a),np.sin(a),0]); s=path[-1]+o*.2-UP*.5; p.tube(np.stack([s,s+UP*r.uniform(.6,1.5)-o*.05]),[.09,.004],5,"bark_dood")
    B=[];D=[];L=[];A=[];S=[]
    for k in range(120):
        u=(k+.5)/120; a=k*2.39996+r.uniform(-.4,.4); o=np.array([np.cos(a),np.sin(a),0]); x=np.cross(UP,o)
        if u<.52: h=3.6+u/.52*10.; s=at(h); l=(4.6-1.7*u/.52)*r.uniform(.5,1.1)
        else: v=(u-.52)/.48; s=along(tops[k%2],np.array([.16+.82*v]))[0][0]; l=(2.5*(1-v)+.35)*r.uniform(.7,1.1)
        c=bezier(s,s+o*l*.55+UP*l*.02,s+o*l+x*r.normal(0,.12)*l-UP*l*r.uniform(-.05,.22),7); p.tube(c,np.linspace(.018+.014*l,.007,7),5,"bark_pine"); m=max(6,int(l*7.5)); t=np.sort(r.uniform(.12,1.,m)); q,g=along(c,t); sd=np.where(np.arange(m)%2==0,1.,-1.)[:,None]; B.append(q-UP*.02);D.append(unit(g*.7+x*sd*.8-UP*r.uniform(0,.5,(m,1))));L.append(r.uniform(.34,.72,m));A.append(np.clip(.4+.5*t+.1*u,0,1));S.append(unit(np.tile(o*.5+UP*.8,(m,1))))
    B,D,L,A,S=map(np.concatenate,(B,D,L,A,S)); spray(p,B,D,L,.10+.13*L,A,S,["lariks","gold","lariks2"],hang=.30)
@model("tree_dor_b")
def dorb(p,i):
    """A dead one that leans, with the hollow of an owl in it and brackets up its side."""
    r=p.rng; H=9.5; path=wander(r,H,-.8,34,.02,.2); t=np.clip(path[:,2]/H,0,1); path[:,0]+=2.3*t**1.3; rad=.40*(1-.46*t)+.02; f,_,_=roots(r,6,.6,.7); rib=ribs(r,10,.06); bole(p,path,rad,"bark_dood",30,lambda zz,a:f(zz,a)*rib(zz,a),tile=(1.3,2.6)); at=atline(path); top=path[-1]
    for k in range(9): a=k*.698; o=np.array([np.cos(a),np.sin(a),0]); q=top+o*rad[-1]*.8-UP*.35; p.tube(np.stack([q,q+UP*r.uniform(.3,1.7)-o*.05]),[.085,.004],5,"bark_dood")
    for k in range(13): h=H*r.uniform(.25,.95); a=r.uniform(0,6.28); o=np.array([np.cos(a),np.sin(a),r.uniform(-.1,.4)]); stub(p,at(h)+o*.15,o,r.uniform(.4,2.6)*(1.2-h/H*.6),r.uniform(.035,.075))
    for h,a,s in ((5.4,.2,2.6),(3.0,2.2,1.)): o=np.array([np.cos(a),np.sin(a),0]); c=at(h)+o*np.interp(h,path[:,2],rad)*1.02; p.lathe([(.001,-.03,0),(.05*s,.0,.04),(.075*s,.012,.35),(.09*s,-.01,.5)],"cocoa",c,14,o)
    for k in range(11): h=.8+k*.42+r.uniform(-.1,.1); a=1.4+r.normal(0,.35); o=np.array([np.cos(a),np.sin(a),0]); zwam(p,at(h)+o*np.interp(h,path[:,2],rad)*.98,o,r.uniform(.9,2.1),("straw",))
@model("tree_pine_c")
def dennetje(p,i): fir(p,8.2,2.7,15,.12,["pine","krom","pine"],.08,-.18,1.15,.85); krimp(p,.50)

# ------------------------------------------------------------------ the white land
@model("tree_sneeuw_c","tree_sneeuw_d")
def sneeuwmeer(p,i): sneeuwspar(p,1 if i else 0,((23.,3.0,38,.36),(2.7,1.0,9,.06))[i])
@model("tree_spook_a","tree_spook_b","tree_spook_c")
def spook(p,i):
    """High up the wind packs a tree into its own snow until only a white giant is left, that bows. He makes of them what he wants: a bear, a monk, a rabbit."""
    r=p.rng; H,R=((6.6,1.35),(4.3,1.25),(8.2,1.5))[i]; n,m=74,44; u=np.linspace(0,1,n)[:,None]*np.ones(m); a=np.linspace(0,2*np.pi,m)[None]*np.ones((n,1)); lean=(.95,.55,1.6)[i]*u**3.2; X=np.stack([np.cos(a),np.sin(a),u*H*.42],-1).reshape(-1,3); lump=fbm(X*1.15+i*9.1,40+i,4).reshape(n,m); rows=(9,6,11)[i]; ph=(fbm(np.stack([np.cos(a),np.sin(a),0*a],-1).reshape(-1,3)*.9,50+i,3).reshape(n,m))*1.6
    s=(u*rows+ph)%1.; shelf=(1-s)**.75*(1-.75*u)*.30; body=(1-u**1.7)**.62*(.74+.26*np.sin(np.clip(u*3.1,0,np.pi)))*R; rad=body*(1+.55*(lump-.42))+shelf*(body>.03)*R*.75; rad[-1]=0; rad=np.maximum(rad,0)
    V=np.stack([np.cos(a)*rad+lean,np.sin(a)*rad+.25*np.sin(u*3+i)*u,u*H-.45*lean*u-.18+0*a],-1); V[:,-1]=V[:,0]; grid(p,"still",V,np.clip(.50+.55*(1-s)+.25*(lump-.4),.35,1.)); P=p.parts["still"][-1]; col=np.full(len(P[0]),(grow.COLUMN["wol"]+.5)/grow.WIDE); p.parts["still"][-1]=(P[0],P[1],P[2],np.stack([col,np.clip(.62+.30*(1-s)+.10*u,.05,.98).ravel()],1),P[4],P[5])
    # Here and there a branch still sticks out.
    B=[];D=[]
    for k in range((46,34,60)[i]): j=r.integers(6,n-10); q=r.integers(0,m); B.append(V[j,q]); D.append(unit(np.array([np.cos(a[j,q]),np.sin(a[j,q]),-.45])))
    B=np.array(B);D=np.array(D); L=r.uniform(.22,.55,len(B)); spray(p,B-D*.08,D,L,.08+.12*L,np.full(len(B),.75),unit(D+UP),["spruce","krom"],hang=.3)
@model("trunk_val_sneeuw")
def valsneeuwboom(p,i):
    """A trunk under a long white pillow: a bench, a bridge, a balance beam."""
    r=p.rng; n=30; x=np.linspace(-.4,9.5,n); path=np.stack([x,.22*np.sin(x*.5),.42+.05*np.sin(x*.9)-.012*x],1); rad=.40*(1-.5*np.clip(x/9.5,0,1)); bole(p,path,rad,"bark_pine",18,tile=(1.2,1.2)); plaat(p,(-.2,0,.55),.75,22); m=13; b=np.linspace(-1.,1.,m); t=np.linspace(0,1,n); keep=.75+.25*np.sin(x*1.3+1)+.12*np.sin(x*3.1); G=np.stack([np.repeat(x[:,None],m,1),path[:,1][:,None]+np.sin(b*1.25)[None]*rad[:,None]*1.10,path[:,2][:,None]+np.cos(b*1.25)[None]*rad[:,None]*.96+(.22*keep*np.clip(np.sin(np.clip(t*1.04-.02,0,1)*np.pi)*3,0,1))[:,None]*np.clip(1-b[None]**2,0,1)**.45+.015],-1); grid(p,"still",G,.95); P=p.parts["still"][-1]; k=len(P[0]); p.parts["still"][-1]=(P[0],P[1],P[2] if P[2][k//2][2]>0 else -P[2],np.stack([np.full(k,(grow.COLUMN["wol"]+.5)/grow.WIDE),np.full(k,.88)],1),P[4],P[5])
    for k in range(9): f=1.+k*.9; stub(p,np.array([f,.2*np.sin(f*.5),.5]),np.array([.35,r.normal(0,1),abs(r.normal(.7,.5))]),r.uniform(.35,1.2),.03)

# ------------------------------------------------------------------ heath, meadow, steppe, tundra
def dennentafel(p,path,rad,C,S,names=("krom","krom","pine")):
    """Plates of needles at the points C as big as S, all combed the same way."""
    r=p.rng; B=[];D=[];A=[];So=[]
    for c,s in zip(C,S): m=int(88*s/.5); b=ball(m,r)+r.normal(0,.14,(m,3)); b=b[b[:,2]>-.35]; m=len(b); B.append(c+b*[s*1.7,s*1.15,s*.42]*r.uniform(.5,1.,(m,1))); D.append(unit(b*[.6,.8,.4]+[1.0,0,.28]+r.normal(0,.22,(m,3)))); A.append(np.clip(.48+.5*b[:,2],.22,1)); So.append(unit(b*[.5,.8,.5]+UP*.8))
    B,D,A,So=map(np.concatenate,(B,D,A,So)); L=r.uniform(.24,.42,len(B)); spray(p,B,D,L,L*.40,A,So,list(names),hang=.04)
@model("tree_krom_c","tree_krom_d","tree_krom_e")
def krommeer(p,i):
    """c: one that fell, crept on over the sand and stood up again: he can walk up it. d: two trunks out of one foot, wide as a house. e: a small one."""
    r=p.rng; C=[];S=[]
    def arm(path,rad,f,L,h,s0):
        s,_=along(path,np.array([f])); a=r.normal(0,1.); o=np.array([np.cos(a),np.sin(a)*.95,0]); e=s[0]+o*L+UP*L*h; c=bezier(s[0],s[0]+o*L*.35+UP*L*.30,e,8); p.tube(c,np.linspace(rad*.5,.014,8),6,"bark_pine")
        for w in (.45,.72,1.): u,_=along(c,np.array([w])); C.append(u[0]+UP*.10+r.normal(0,.10,3)); S.append(s0*r.uniform(.8,1.3))
    if i==0:
        t=np.linspace(0,1,34); path=np.stack([7.6*t-1.6*np.clip(t-.6,0,1)*2,.55*np.sin(t*6.),.34+.10*np.sin(t*9)+4.4*np.clip((t-.52)/.48,0,1)**1.7],1); rad=.34*(1-.62*t); bole(p,path,rad,"bark_pine",18,lambda z,a:1+.09*np.sin(a*2+z*2.),tile=(1.2,1.2)); plaat(p,(-.05,0,.42),.62,20)
        for k in range(13): f=.62+.38*(k+.5)/13; arm(path,.34*(1-.62*f),f,r.uniform(1.1,2.3)*(1.2-.4*f),r.uniform(.05,.24),.52)
        for k in range(4): f=.2+.09*k; q,_=along(path,np.array([f])); stub(p,q[0],np.array([.2,(-1)**k,.7]),r.uniform(.4,1.1),.04)
    else:
        H,R,m=((6.8,.34,12),(1.7,.07,7))[i-1]; f_,_,_=roots(r,6,.5,.45)
        for q in ((-1,1) if i==1 else (0,)): n=22; t=np.linspace(-.10,1,n); k=np.maximum(t,0); path=np.stack([H*(.70*k**1.6+.10*q*k),q*H*.34*k**.8+.3*np.sin(k*5+q)*k*H/6.8,H*np.where(t<0,t,(1.10-.06*q)*k-.22*k*k)],1); rad=R*(1-.72*k)+.008; bole(p,path,rad,"bark_pine",16,lambda z,a:f_(z,a)*(1+.10*np.sin(a*2+z*2.2)),tile=(1.2,1.2)); [arm(path,rad[int(f*20)],f,H*r.uniform(.20,.44)*(1.15-.35*f),r.uniform(.06,.24),H*.10) for f in .42+.58*(np.arange(m)+.5)/m]
    dennentafel(p,None,None,C,S)
@model("tree_berk_groep","trunk_val_berk")
def berkmeer(p,i):
    """Three young birches out of one foot; and the old one that lies in the moss, white, with brackets on it."""
    r=p.rng
    if i==0:
        out=[]
        for k in range(4): a=k*1.57+r.uniform(-.3,.3); o=np.array([np.cos(a),np.sin(a),0]); H=r.uniform(5.2,8.2); c=bezier(o*.12-UP*.2,o*.5+UP*H*.5,o*r.uniform(1.0,1.9)+UP*H,16); p.tube(c,np.linspace(.062,.010,16),9,"bark_birch"); [grow_limb(p,along(c,np.array([f]))[0][0],way(r,1)[0]+UP*.7,H*.20*(1.35-f),.016,1,out,"bark_birch",(3,5),.05,.6,.6,.9,5,.004) for f in np.linspace(.28,.99,17)]
        P,G,_=twigpoints(out,.12); Q=np.repeat(P,7,0)+r.normal(0,.12,(len(P)*7,3)); n=len(Q); ao,soft=shade_in(Q,.45); p.leaves(Q,unit(way(r,n)*.8-UP*.5),unit(UP*.5+way(r,n)),r.uniform(.075,.115,n),.062,["birch","gold","birch","lime"],ao,soft,.6,.12,.1,.35,.95,slot="foliage",flutter=1.4); return
    n=30; x=np.linspace(0,8.6,n); path=np.stack([x,.16*np.sin(x*.7),.24-.004*x+.03*np.sin(x*1.3)],1); rad=.25*(1-.45*x/8.6); bole(p,path,rad,"bark_birch",18,tile=(1.,1.)); mosrug(p,path,rad,420,.07,ends=(.02,.6)); q=path[0]; p.lathe([(.25,0,.55),(.12,.03,.7),(0,.04,.4)],"straw",q-[.0,0,0],16,np.array([-1.,0,0]),slot="still")
    for k in range(17): t=r.uniform(.04,.92); c,_=along(path,np.array([t])); R=np.interp(t,[0,1],[.25,.14]); s=1 if k%3 else -1; o=np.array([0,s*1.,0]); zwam(p,c[0]+o*R*.95+UP*R*r.uniform(-.1,.6)*.6,o,r.uniform(.8,1.7),("straw" if k%2 else "cocoa",))
    for k in range(7): f=1.4+k; stub(p,np.array([f,.16*np.sin(f*.7),.26]),np.array([.5,r.normal(0,1),abs(r.normal(.4,.5))]),r.uniform(.3,1.5),.025,"bark_birch")
@model("trunk_val_eik")
def valeik(p,i):
    """An oak that lies there since before the road: he walks over it from one side of the hollow to the other. Moss, ferns, brackets, and a young oak on its back."""
    r=p.rng; n=44; t=np.linspace(0,1,n); path=np.stack([13.5*t-.3,.7*np.sin(t*3.2),.66+.10*np.sin(t*7)-.14*t],1); rad=.78*(1-.42*t); k=r.uniform(0,6.28,4); bole(p,path,rad,"bark_oud",40,lambda z,a:1+.07*np.sin(a*3+k[0])+.05*np.sin(a*8+k[1]),tile=(1.7,1.7)); plaat(p,(-.3,0,.8),1.35,34); mosrug(p,path,rad*1.02,2600,.10,wide=.8)
    for f,a,L in ((.55,.7,4.2),(.68,2.5,3.6),(.80,1.2,4.6),(.93,.3,4.4),(.97,2.6,3.8)):
        s,g=along(path,np.array([f])); o=np.array([.55,np.cos(a),np.sin(a)*.8]); c=bezier(s[0],s[0]+o*L*.55,s[0]+o*L+UP*(-.25*L+.4),14); c[:,2]=np.maximum(c[:,2],.05); bole(p,c,np.linspace(.36*(1.2-f*.6),.05,14),"bark_oud",12,lambda z,b:1+.08*np.sin(b*2+z*3),tile=(1.3,1.3)); mosrug(p,c,np.linspace(.36*(1.2-f*.6),.05,14),260,.09)
    for f in (.06,.17,.31,.40,.58,.74): s,_=along(path,np.array([f])); varens(p,s[0]+UP*np.interp(f,t,rad)*.93+[0,r.uniform(-.2,.2),0],7,.52)
    for j in range(14): f=r.uniform(.05,.8); s,_=along(path,np.array([f])); q=1 if j%4 else -1; R=np.interp(f,t,rad); zwam(p,s[0]+np.array([0,q*R*.97,R*r.uniform(-.2,.35)]),np.array([0,q,0]),r.uniform(1.3,3.0),("straw" if j%3 else "gold",))
    s,_=along(path,np.array([.24])); q=s[0]+UP*.62; c=np.stack([q,q+[.05,.05,.7],q+[.02,.12,1.5]]); p.tube(c,[.022,.015,.006],6,"bark_oak"); m=150; Q=np.stack([np.interp(r.uniform(.3,1,m),[0,.5,1],c[:,j]) for j in range(3)],1)+r.normal(0,.20,(m,3)); p.leaves(Q,unit(way(r,m)+UP*.3),unit(UP+r.normal(0,.4,(m,3))),.13,.075,["oak","lime"],.95,np.tile(UP,(m,1)),.7,.15,.1,.3,.95,slot="foliage")
@model("tree_beuk_jong","tree_eik_jong")
def loofjong(p,i):
    """Young ones, with leaves down to the ground: he can hide in them."""
    if i==0: crown_(p,5.8,.5,1.9,EGG,20,.95,(.125,.082),["beech","lime","beech"],2.3,.075,"bark_smooth",.10,per=8,low=.7,twig=.010)
    else: crown_(p,4.1,1.0,1.75,ROUND,13,.88,(.15,.09),["oak","oak2","lime"],2.0,.08,"bark_oak",.16,per=8,low=.9,twig=.010)
@model("tree_knotwilg_b")
def wilgsplijt(p,i):
    """An old pollard that split in two and grew on, each half its own way."""
    r=p.rng; Q=[];D=[]
    for q in (-1,1):
        z=np.linspace(-.5,2.0,16); k=np.clip(z,0,9); path=np.stack([q*(.18+.42*(k/2)**1.5),.10*np.sin(z*1.5+q),z],1); rad=.25+.05*np.exp(-k*3)+.13*np.exp(-((z-1.75)/.28)**2); ph=r.uniform(0,6.28,3); bole(p,path,rad,"bark_oud",22,lambda zz,a:1+.12*np.sin(a*3+zz*2+ph[0])+.07*np.sin(a*7-zz*3+ph[1]),tile=(1.3,1.3)); top=path[-1]; p.lathe([(.34,0,.3),(.22,.10,.4),(0,.15,.4)],"cocoa",top-UP*.05,12,slot="foliage")
        for j in range(38):
            a=j*2.39996; e=np.sqrt((j+.5)/38); o=np.array([np.cos(a),np.sin(a),0]); s=top+o*.30*e; d=unit(o*e*.95+UP*1.1+[q*.35,0,0]); L=r.uniform(1.7,3.1); c=bezier(s,s+d*L*.5,s+d*L+o*.3*e-UP*.10*L*e,8); p.tube(c,np.linspace(.020,.005,8),4,"bark_smooth"); m=int(L*14); u,g=along(c,np.linspace(.10,1,m)); Q.append(np.repeat(u,4,0));D.append(np.repeat(g,4,0))
    Q=np.concatenate(Q);D=np.concatenate(D); n=len(Q); ao,soft=shade_in(Q,.38); W=way(r,n); p.leaves(Q,unit(D*.8+W-UP*.05),unit(W*.2+UP+r.normal(0,.3,(n,3))),r.uniform(.15,.24,n),.042,["willow","willow","marram"],ao,soft,.6,.1,.15,.3,.92,slot="foliage",flutter=1.2)
@model("tree_meidoorn_b")
def meidoornb(p,i):
    """A hawthorn the wind leaned on, red with berries."""
    crown_(p,4.4,1.3,2.7,WIDEN,16,1.05,(.075,.055),["apple","oak2","oak"],2.3,.17,"bark_oak",.20,per=6,blossom=("berry" if "berry" in grow.COLUMN else "leaf_red",.55,.055),low=1.1,twig=.014)
    for slot in p.parts: p.parts[slot]=[(V+np.stack([.075*np.clip(V[:,2],0,9)**2,0*V[:,0],-.03*np.clip(V[:,2],0,9)**1.5],1),T,N,A,B,C) for V,T,N,A,B,C in p.parts[slot]]
@model("tree_iep_a","tree_iep_b")
def iep(p,i):
    """The elm of the steppe: alone, wide, its underside cut off flat as high as a horse can reach. b is one the wind has half undone."""
    crown_(p,(9.4,6.2)[i],(3.1,2.3)[i],(6.4,3.9)[i],UMBRELLA,(30,18)[i],(1.75,1.25)[i],(.115,.07),["oak2","lime","apple"],(.95,1.5)[i],(.46,.28)[i],"bark_oud",.16,lift=.42,flat=.62,per=9,low=(2.7,2.1)[i],twig=.018)
@model("bush_wolwilg_a","bush_wolwilg_b")
def wolwilg(p,i):
    """Woolly willow, knee high: silver leaves, and catkins like small candles that glow when the sun is low."""
    r=p.rng; out=[]
    for k in range((11,8)[i]): a=k*2.4; o=np.array([np.cos(a),np.sin(a),0]); grow_limb(p,o*.10-UP*.05,o*1.1+UP*(.55,.85)[i],(.62,.44)[i]*r.uniform(.8,1.2),.016,1,out,"bark_smooth",(6,9),.30,.6,.62,.7,5,.004)
    P,G,_=twigpoints(out,.045); n=len(P)*3; Q=np.repeat(P,3,0)+r.normal(0,.03,(n,3)); ao,soft=shade_in(Q,.45); p.leaves(Q,unit(np.repeat(G,3,0)*.5+way(r,n)+UP*.3),unit(UP+r.normal(0,.35,(n,3))),r.uniform(.055,.085,n),.034,["marram","willow","marram"],ao,soft,.6,.12,.05,.5,.95,slot="foliage",flutter=.7)
    for c,g in out[::2]: q=c[-1]; ax=unit(UP+.4*unit(g[-1])); p.lathe([(.001,-.005,.4),(.013,.006,.7),(.015,.026,.9),(.011,.050,1.),(0,.062,1.)],"gold" if r.random()<.6 else "wol",q,7,ax,slot="grow")

# ------------------------------------------------------------------ blossom
@model("tree_sakura_d","tree_sakura_val")
def sakurameer(p,i):
    """d: a young cherry, hardly thicker than his arm, already full. val: the oldest of the valley fell over, and flowers on where it lies."""
    r=p.rng; out=[]
    if i==0:
        z=np.linspace(-.3,1.35,8); path=np.stack([.05*np.sin(z*2),.04*np.cos(z*2)-.04,z],1); p.tube(path,.055*(1.1-.25*np.clip(z,0,2)),9,"bark_sakura"); [grow_limb(p,path[-1]-UP*.12*k,np.array([np.cos(k*1.3),np.sin(k*1.3),0])+UP*1.05,.95*r.uniform(.8,1.1),.026,2,out,"bark_sakura",(3,5),.32,.55,.62,.85,6,.005) for k in range(5)]
        P,G,_=twigpoints(out,.11); k=r.permutation(len(P))[:620]; cloudbloom(p,P[k],G[k],9,.080,["blossom","blossom","cherry"],.09,true=220); return
    t=np.linspace(0,1,30); path=np.stack([6.4*t-.2,.35*np.sin(t*4.5),.36+.16*np.sin(t*5)+.75*t**2.2],1); rad=.40*(1-.50*t); k=r.uniform(0,6.28,3); bole(p,path,rad,"bark_sakura",26,lambda z,a:1+.07*np.sin(a*3+k[0])+.05*np.sin(a*7+k[1]),tile=(1.,1.)); plaat(p,(-.1,0,.50),.85,24); mosrug(p,path,rad*1.02,520,.08,ends=(.02,.6))
    for f in (.34,.46,.58,.68,.78,.88,1.): s,g=along(path,np.array([f])); a=r.uniform(-1.1,1.1); grow_limb(p,s[0],np.array([.35,np.sin(a)*.9,1.05]),2.5*r.uniform(.8,1.2)*(1.1-.2*f),.17*(1.25-.6*f),3 if f>.5 else 2,out,"bark_sakura",(3,5),.30,.62,.66,.7,9)
    P,G,_=twigpoints(out,.15); q=r.permutation(len(P))[:1900]; cloudbloom(p,P[q],G[q],10,.112,["blossom","blossom","blossom","cherry"],.17,true=500); varens(p,path[4]+[0,.3,.2],6,.45)
@model("tree_kers_roze_a","tree_kers_roze_b")
def kersroze(p,i):
    """The other cherry: it stands up like a vase, and its flowers are double and deep pink, in balls."""
    r=p.rng; H,T,r0=((6.6,1.7,.25),(4.0,1.2,.13))[i]; z=np.linspace(-.5,T,12); path=np.stack([.07*np.sin(z*1.7),.06*np.cos(z*1.3)-.06,z],1); f,_,_=roots(r,5,.3,.3); bole(p,path,r0*(1.05-.14*np.clip(z/T,0,1)),"bark_sakura",20,lambda zz,a:f(zz,a)*(1+.05*np.sin(a*3+zz*4)),tile=(1.,1.)); out=[]
    for k in range((8,6)[i]): a=k*2.4; o=np.array([np.cos(a),np.sin(a),0]); grow_limb(p,path[-1]-UP*r.uniform(0,.25)*T*.4+o*r0*.3,o*r.uniform(.45,.95)+UP*1.35,H*.36*r.uniform(.85,1.12),r0*.46,3 if i==0 else 2,out,"bark_sakura",(3,5) if i==0 else (4,6),.45,.52,.62,.9,9)
    P,G,_=twigpoints(out,(.20,.15)[i]); n=min(len(P),(780,420)[i]); P=P[r.permutation(len(P))[:n]]+r.normal(0,.05,(n,3)); ao,soft=shade_in(P,.48); m=22; b=np.concatenate([ball(m,r) for _ in range(n)]); Q=np.repeat(P,m,0)+b*r.uniform(.085,.135,(len(b),1)); p.leaves(Q,unit(np.cross(b,r.normal(0,1,b.shape))+b*.5),b,r.uniform(.075,.10,len(b)),.080,["pink","pink","cherry","magenta" if "magenta" in grow.COLUMN else "pink"],np.repeat(ao,m)*r.uniform(.9,1.06,len(b)),unit(np.repeat(soft,m,0)+b*.8),.6,.25,-.1,.35,.97,.62,slot="blossom",flutter=.9)
    k=n//2; p.leaves(P[:k],unit(way(r,k)+UP*.2),unit(UP+r.normal(0,.3,(k,3))),.11,.05,["leaf_brown","apple"],.8,np.tile(UP,(k,1)),.6,.1,.1,.4,.9,slot="foliage")
@model("tree_magnolia_b")
def magnoliab(p,i):
    """A great magnolia, purple outside and white within, over two storeys."""
    r=p.rng; out=[]; z=np.linspace(-.4,1.5,10); path=np.stack([.06*np.sin(z*2),0*z,z],1); bole(p,path,.20*(1.1-.2*np.clip(z,0,2)),"bark_smooth",16,lambda zz,a:1+.06*np.sin(a*3+zz*2)+.4*np.exp(-np.clip(zz+.1,0,9)*4)); [grow_limb(p,path[-1]-UP*.08*k,np.array([np.cos(k*1.257),np.sin(k*1.257),0])*.75+UP*1.1,2.5*r.uniform(.85,1.12),.10,3,out,"bark_smooth",(3,5),.42,.62,.64,.9,8) for k in range(6)]
    E=np.array([c[j] for c,_ in out for j in (-1,len(c)//2)]); X=unit(np.array([unit(g[j]) for _,g in out for j in (-1,len(g)//2)])*.45+UP); A,B=frame(X); ph=r.uniform(0,6.28,len(E))
    for ring,(m,lean,L,W,tone) in enumerate(((5,.32,.235,.120,["magnolia","magnolia","pink"]),(5,.95,.255,.125,["pink","magnolia","pink"]))):
        a=np.arange(m)*6.2832/m+ring*.6; d=(np.cos(a[None]+ph[:,None])[...,None]*A[:,None]+np.sin(a[None]+ph[:,None])[...,None]*B[:,None]).reshape(-1,3); Y=np.repeat(X,m,0); n=len(Y); p.leaves(np.repeat(E,m,0)+d*.012,unit(Y+d*lean),unit(Y*lean-d),L*r.uniform(.85,1.1,n),W,tone,np.clip(.75+.25*r.random(n),0,1),unit(d*.6+Y),.45,.22,-.12*ring,.05,.98,.55,slot="blossom",flutter=.5,tone=.35)

# ------------------------------------------------------------------ stones: what the ice left behind, what the frost sorted
@model("stone_zwerf_a","stone_zwerf_b","stone_zwerf_c")
def zwerfkei(p,i):
    """Boulders the ice carried here and put down: round, alone, one of them on three small ones as if somebody did it."""
    r=np.random.default_rng(900+i)
    if i==0: kei(p,(0,0,.62),(1.45,1.15,1.0),901,cuts=6,rough=.075,sub=4,block=1.15)
    elif i==1:
        kei(p,(0,0,.98),(1.05,.90,.66),902,cuts=5,rough=.07,sub=4,block=1.15)
        for k in range(3): a=k*2.094+.4; kei(p,(np.cos(a)*.52,np.sin(a)*.46,.16),(.34,.30,.26),903+k,cuts=5,rough=.08,sub=3,block=1.1)
    else:
        for k,(x,y,s) in enumerate(((0,0,.62),(.85,.25,.40),(-.35,.78,.30),(.42,-.72,.24),(-.80,-.20,.22))): kei(p,(x,y,s*.40),(s,s*.82,s*.66),910+k,cuts=6,rough=.08,sub=4 if k<1 else 3,tilt=(r.normal(0,.12),r.normal(0,.12),r.uniform(0,6.28)),block=1.1)
@model("stone_plaat_a","stone_plaat_b")
def leisteen(p,i):
    """Slate that stands on its edge and splits: slabs like the pages of a book."""
    r=np.random.default_rng(930+i)
    for k in range((9,5)[i]):
        s=r.uniform(.55,1.)*(1.25,.75)[i]; kei(p,((k-(4,2)[i])*.27*(1.,.8)[i]+r.normal(0,.03),r.normal(0,.16),s*.42),(.115*(1.2,.9)[i],s*.86,s),931+k+20*i,cuts=16,rough=.05,sub=3,tilt=(r.normal(0,.06),.32+r.normal(0,.06),r.normal(0,.08)),block=.72)
@model("stone_vorst_a","stone_vorst_b")
def vorstring(p,i):
    """A ring of stones that nobody laid: the frost pushes them out of the middle, winter after winter."""
    r=np.random.default_rng(960+i); R=(1.9,1.35)[i]
    for k in range((64,44)[i]):
        a=r.uniform(0,6.2832); d=R*(1+.09*np.sin(a*3+i)+.06*np.sin(a*5))*(1+r.normal(0,.085)); s=r.uniform(.07,.21)*(1.25-.8*abs(d/R-1)); kei(p,(np.cos(a)*d,np.sin(a)*d,s*.25),(s,s*r.uniform(.7,1.),s*r.uniform(.5,.8)),961+k+70*i,cuts=5,rough=.07,sub=2,tilt=(0,0,r.uniform(0,6.28)),block=1.1)
@model("stone_kei_a","stone_kei_b")
def veldkei(p,i):
    """A field stone the ice let go of, half in the ground, with a few chips that frost struck off it. b: a handful of small ones."""
    r=np.random.default_rng(1500+i)
    for k,(x,y,s) in enumerate((((0,0,1.),(1.05,.45,.24),(.80,-.62,.16),(-.98,.52,.19)),((0,0,.44),(.62,.22,.27),(-.38,.48,.21),(.12,-.60,.15),(-.70,-.22,.12)))[i]):
        kei(p,(x,y,s*.30),(s*r.uniform(.92,1.08),s*r.uniform(.72,.88),s*r.uniform(.56,.70)),1500+k+10*i,cuts=12,rough=.09,sub=5 if k<1 and i==0 else 4 if k<1 else 3,tilt=(r.normal(0,.14),r.normal(0,.14),r.uniform(0,6.28)),ground=0.,block=.88)
