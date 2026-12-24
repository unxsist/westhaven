"""What lies on the ice of penguin island, where no tree grows (natuur-noord). Read by noord.py, after wad_noord.py."""
def sneeuw(p,P,ao=1.,flip=False,closed=False):
    """A cloth of packed snow: the same white as the snow ghosts."""
    grid(p,"still",P,ao,flip,closed); q=p.parts["still"][-1]; a=np.broadcast_to(ao,P.shape[:2]).ravel(); p.parts["still"][-1]=(q[0],q[1],q[2],np.stack([np.full(len(q[0]),(grow.COLUMN["wol"]+.5)/grow.WIDE),np.clip(.52+.42*a,.05,.98)],1),q[4],q[5])
def schol(p,at,l,w,t,seed,lift,yaw,roll=0.):
    """A plate of sea ice, broken off and pushed up: lift is how steep it stands."""
    kei(p,at,(l/2,w/2,t/2),seed,"ijs",cuts=7,rough=.07,sub=4,tilt=(roll,-lift,yaw),near=(.80,1.02),soft=38.,block=.86)
def hoop(p,L,W,H,seed,n=54,m=22,at=(0,0,0),bend=.6):
    """A bank of snow: steep and a little hollow on the side away from the wind (+y), long and rippled on the other."""
    u=np.linspace(-1,1,n)[:,None]*np.ones(m); v=np.ones((n,1))*np.linspace(-1,1,m)[None]; q=np.stack([u*L*.9,v*W*1.3,0*u],-1).reshape(-1,3); f=fbm(q*.24+seed,seed,2).reshape(n,m); g=fbm(q*[.35,1.7,1]+seed*3,seed+3,2).reshape(n,m)
    prof=np.where(v<.42,smooth(-1.05,.42,v)**1.35,np.clip(1-(v-.42)/.40,0,1)**1.7); end=np.clip(1-np.abs(u)**2.2,0,1)**.8; h=H*prof*end*(.70+.62*f)+.06*H*g*end*np.clip((.42-v)*3,0,1); P=np.stack([at[0]+u*L/2,at[1]+v*W/2+bend*(u*u-.4)+.35*(f-.5),at[2]-.10+h*1.08],-1); sneeuw(p,P,np.clip(.62+.38*prof+.18*(g-.5),.3,1.),flip=True)
@model("ijs_rug_a","ijs_rug_b","ijs_rug_c")
def rug(p,i):
    """A pressure ridge: where two fields of ice pushed against each other until they broke. Blue plates every way, snow blown against them, holes to crawl through."""
    r=np.random.default_rng(700+i); L,H,n=((17.,3.1,34),(11.,2.3,22),(6.5,1.7,13))[i]; x=np.linspace(-L/2,L/2,n)+r.normal(0,.25,n)
    for k in range(n):
        e=np.clip(1-(2*abs(x[k])/L)**2.2,0,1); y=1.0*np.sin(x[k]*.32+i)+r.normal(0,.55); big=r.uniform(.75,1.3)*(.55+.6*e); l=1.9*big*H/2.4; lift=r.uniform(.35,1.25)*(1 if r.random()<.78 else -1); t=r.uniform(.24,.42); z=max(.12,abs(np.sin(lift))*l*.30)+(.55*H*e*r.random() if k%3==0 else 0.); schol(p,(x[k],y,z),l,1.5*big*r.uniform(.8,1.2),t,710+i*50+k,lift,r.uniform(-.6,.6)+(0 if k%2 else 3.14)+1.35,r.normal(0,.22))
    hoop(p,L*.95,4.6,H*.42,720+i,64,24,(0,-1.7,0)); hoop(p,L*.6,2.6,H*.26,730+i,40,16,(L*.08,1.9,0),-.3)
@model("ijs_schol_a","ijs_schol_b","ijs_schol_c")
def scholletjes(p,i):
    """Three or four plates that stand against each other like cards: a hiding place. c: a single one, that glows when the sun is behind it."""
    for k,(x,y,z,l,w,t,lift,yaw,roll) in enumerate((((-.75,.1,1.15,3.3,2.4,.36,1.05,.15,.05),(.85,-.05,1.05,3.0,2.2,.32,-1.0,.25,-.08),(.1,1.35,.6,1.9,1.6,.30,.75,1.7,.1),(2.1,-.9,.22,1.7,1.2,.28,.12,.6,.15)),((0,0,1.35,3.5,1.9,.34,1.25,.3,.12),(.9,.7,.6,1.8,1.5,.30,-.7,1.2,0),(-1.2,-.5,.2,1.5,1.3,.26,.1,2.,.12)),((0,0,1.0,2.7,2.1,.24,1.32,.2,.15),))[i]): schol(p,(x,y,z),l,w,t,780+i*10+k,lift,yaw,roll)
    hoop(p,(5.2,4.2,3.)[i],2.2,(.62,.5,.4)[i],790+i,36,16,(0,-1.1,0),.4)
@model("sneeuw_duin_a","sneeuw_duin_b","sneeuw_duin_c")
def duin(p,i):
    """What the wind makes of snow: long banks with a sharp edge, all the same way, like a sea that stood still."""
    L,W,H=((11.,4.2,.95),(7.,3.,.62),(4.2,1.9,.36))[i]; hoop(p,L,W,H,800+i,(72,54,36)[i],(30,24,16)[i],bend=(1.5,.9,.5)[i])
    if i<2: hoop(p,L*.6,W*.6,H*.55,806+i,40,16,(L*.32,W*.62,0),.6)
@model("ijs_glij")
def glij(p,i):
    """Two and a half metres of slide: a trough of polished blue ice between two banks of snow. One behind the other they make the whole slide; x is the way down."""
    n,m=9,15; x=np.linspace(-1.36,1.36,n)[:,None]*np.ones(m); a=np.linspace(-1,1,m)[None]*np.ones((n,1)); P=np.stack([x,a*.82,.03+.36*np.abs(a)**2.6],-1); grid(p,"ijs",P,np.clip(.95-.25*np.abs(a),.4,1.),flip=True)
    for s in (-1,1):
        m=12; x=np.linspace(-1.40,1.40,n)[:,None]*np.ones(m); t=np.linspace(0,1,m)[None]*np.ones((n,1)); wob=.05*np.sin(x*2.31*2+s); y=.76+t*1.15; z=np.where(t<.34,.36+.20*np.sin(t/.34*1.5708),.56-1.25*((t-.34)/.66)**1.7)+wob*np.sin(t*3.14159); sneeuw(p,np.stack([x,s*y,z],-1),np.clip(.80+.2*np.sin(t*3.),.4,1.),flip=s>0)
def zaagblok(p,at,h,seed,yaw=0.,tilt=0.,e=.20):
    """A block of ice as it comes from the saw: flat faces, edges that melted a little."""
    n,m=57,29; u=np.linspace(-np.pi,np.pi,n)[:,None]*np.ones(m); v=np.linspace(-np.pi/2,np.pi/2,m)[None]*np.ones((n,1)); f=lambda w:np.sign(w)*np.abs(w)**e; q=np.stack([f(np.cos(v))*f(np.cos(u)),f(np.cos(v))*f(np.sin(u)),f(np.sin(v))],-1)*np.array(h); g=fbm(q.reshape(-1,3)*2.1+seed,seed,3).reshape(n,m)-.5; q=q*(1+.06*g[...,None]); q[-1]=q[0]
    c,s=np.cos(yaw),np.sin(yaw); d,k=np.cos(tilt),np.sin(tilt); x,y,z=q[...,0],q[...,1]*d-q[...,2]*k,q[...,1]*k+q[...,2]*d; grid(p,"ijs",np.stack([x*c-y*s+at[0],x*s+y*c+at[1],z+at[2]],-1),np.clip(.72+.5*g+.18*v,.35,1.),flip=True,closed=True)
@model("ijs_poort")
def poort_ijs(p,i):
    """The gate where a slide begins: two stacks of sawn ice blocks and a beam across, with snow on top and icicles under it. He walks through it upright. x is the way down."""
    r=np.random.default_rng(880)
    for s in (-1,1):
        z=-.45
        for k,(w,h) in enumerate(((1.0,.86),(.88,.72),(.80,.70),(.74,.62))): zaagblok(p,(r.normal(0,.03),s*(1.46+.02*k),z+h/2),(w/2,w/2*.94,h/2),882+k+(s>0)*7,r.normal(0,.10)); z+=h*.985
    zaagblok(p,(0,.03,2.62),(.46,2.12,.20),899,0.,0.,.16)
    n,m=22,56; u=np.linspace(-1,1,n)[:,None]*np.ones(m); v=np.linspace(-1,1,m)[None]*np.ones((n,1)); q=np.stack([u*.5,v*2.1,0*u],-1).reshape(-1,3); f=fbm(q*1.1+4,881,3).reshape(n,m); e=np.clip(1-np.abs(u)**3.5,0,1)**.6*np.clip(1-np.abs(v)**9,0,1)**.6; sneeuw(p,np.stack([u*(.53+.05*f),v*2.20,2.80+(.12+.22*f)*e-.13*(1-e)],-1),np.clip(.72+.3*(f-.4),.4,1.),flip=True)
    for k in range(15): y=-1.0+2.0*(k+.5)/15+r.uniform(-.05,.05); L=r.uniform(.12,.42)*(1.25-.5*abs(y)); a=np.linspace(0,2*np.pi,9)[None]*np.ones((7,1)); w=np.linspace(0,1,7)[:,None]*np.ones(9); R=.038*(1-w)**.8*(1+.15*np.sin(w*19)); grid(p,"ijs",np.stack([.12*np.sin(k*2.4)+R*np.cos(a),y+R*np.sin(a),2.45-L*w],-1),.95,closed=True)
    for s in (-1,1): hoop(p,2.3,1.3,.36,903+s,24,14,(.1,s*1.75,-.05),.15)
@model("ijs_kloof_a","ijs_kloof_b","ijs_kloof_c")
def kloof(p,i):
    """A crevice of the glacier: a swell of old snow, and through it a crack with walls of blue ice, wide enough for him and for the camera behind him, open to the sky. It runs along x, bends like lightning, and at both ends one walks in level."""
    L,H,W,k=((17.,3.3,4.6,0.),(12.5,2.5,3.7,2.1),(8.5,1.7,2.9,4.4))[i]; n=int(L*9); x=np.linspace(-L/2,L/2,n); e=np.clip(1-np.abs(2*x/L)**2.4,0,1); rise=H*e**.72*(.86+.14*np.sin(x*.9+k)); mid=.95*np.sin(x*.62+k)+.34*np.sin(x*1.55+k*2)
    for s in (-1,1):
        # the wall: scales one over the other, bulging where harder ice lies, darker blue the deeper it goes
        m=26; v=np.linspace(0,1,m)[None]*np.ones((n,1)); X=x[:,None]*np.ones(m); q=np.stack([X,0*X+s*9,v*rise[:,None]],-1).reshape(-1,3); f=fbm(q*[.7,1,.9]+k,840+i*4+(s>0),4).reshape(n,m); g=np.abs(noise3(q*[.55,1,2.6]+k,841+i*4+(s>0))).reshape(n,m); gap=1.12+.16*np.sin(x*1.1+s+k)
        wall=gap[:,None]*(1+.24*v**1.5)+.26*(f-.5)*np.minimum(1,v*4)-.12*g*np.minimum(1,v*3)+(1-e[:,None])**2*.9; Y=mid[:,None]+s*np.maximum(wall,.92); Z=-.30+v*(rise[:,None]+.34); P=np.stack([X+.12*(f-.5),Y,Z],-1); grid(p,"ijs",P,np.clip(.42+.55*v**1.4,.3,1.),flip=s>0)
        # the snow: a soft lip that hangs over a little, then down to the ground, and under it, for the ground is not level
        m=22; v=np.linspace(0,1,m)[None]*np.ones((n,1)); X=x[:,None]*np.ones(m); lip=P[:,-1]; d=v**1.15*W; h=np.where(v<.10,rise[:,None]+.04+.14*np.sin(v/.10*1.5708),(rise[:,None]+.18)*np.maximum(0,np.cos(np.clip((v-.10)/.90,0,1)*1.5708))**1.25); q=np.stack([X,d*s,0*X],-1).reshape(-1,3); r=fbm(q*[.45,.6,1]+k+s,850+i*4+(s>0),4).reshape(n,m); z=h+.30*(r-.5)*np.minimum(1,v*5)*np.minimum(1,rise[:,None])-1.0*np.clip((v-.80)/.20,0,1)**1.5
        Yo=lip[:,1][:,None]-s*.10*np.cos(np.minimum(v/.10,1)*1.5708)+s*d*(.35+.65*e[:,None]**.5); sneeuw(p,np.stack([lip[:,0][:,None]*(1-v)+X*v,Yo,z],-1),np.clip(.72+.24*np.cos(v*3)+.2*(r-.5),.35,1.),flip=s>0)
    # what lies on the floor of it: trodden snow, and lumps that fell in
    m=9; v=np.linspace(-1,1,m)[None]*np.ones((n,1)); X=x[:,None]*np.ones(m); q=np.stack([X,v,0*X],-1).reshape(-1,3); r=fbm(q*.9+k,860+i,3).reshape(n,m); sneeuw(p,np.stack([X,mid[:,None]+v*1.40,.03+.10*v**2+.06*(r-.5)-.12*(1-np.minimum(1,e[:,None]*6))],-1),np.clip(.5+.2*v**2,.3,1.),flip=True)
    b=np.random.default_rng(870+i)
    for j in range((7,5,3)[i]): a=b.uniform(-.40,.40)*L; s=b.choice([-1,1]); y=.95*np.sin(a*.62+k)+.34*np.sin(a*1.55+k*2); z=b.uniform(.10,.20); kei(p,(a,y+s*.98,z*.6),(z*1.3,z,z*.9),872+i*9+j,"ijs",cuts=5,rough=.06,sub=3,tilt=(b.uniform(-.4,.4),b.uniform(-.4,.4),b.uniform(0,3)),near=(.80,1.02),soft=30.,block=.8)
@model("sneeuw_bult_a","sneeuw_bult_b")
def bult(p,i):
    """Where something lies under the snow it swells: soft cushions no higher than his shin, a few together. In low sun every one of them throws its own small blue shadow."""
    r=np.random.default_rng(1700+i)
    for x,y,R in (((-.25,-.15,.82),(.72,.42,.46),(-.62,.70,.34),(.40,-.78,.30)),((.05,.10,.56),(-.68,-.38,.38),(.62,-.45,.27)))[i]:
        m=22; rings=9; a=np.linspace(0,2*np.pi,m+1); w=1+.15*np.sin(a*2+r.uniform(0,6.28))+.08*np.sin(a*3+r.uniform(0,6.28)); w[-1]=w[0]; u=np.linspace(0,1,rings)[:,None]; h=R*r.uniform(.17,.25); lean=r.uniform(-.18,.18,2)
        z=h*np.cos(u*np.pi/2)**1.7*(1+.10*np.sin(a*2+u*3)); z[0]=z[0].mean(); G=np.stack([x+np.cos(a)*w*R*1.15*u+lean[0]*z,y+np.sin(a)*w*R*u+lean[1]*z,z-.035-.05*u**4],-1); G[0]=G[0,0]; G[:,-1]=G[:,0]; sneeuw(p,G,np.clip(.80+.2*z/h,.5,1.),closed=True)
@model("grass_rijp_a","grass_rijp_b")
def rijp(p,i):
    """What stood here in summer, frozen stiff: straw and dry umbels with rime along one side, a cushion of snow round the foot."""
    r=p.rng
    for x,y,s in (((-.35,-.25,1.),(.55,.30,.75),(-.15,.75,.6)) if i==0 else ((0,0,.9),(.62,-.40,.55))):
        n=int(46*s); o=way(r,n); d=np.sqrt(r.random(n))*.13*s; b=np.array([x,y,-.04])+o*d[:,None]; H=r.uniform(.22,.58,n)*s; p.blades(b,unit(o+way(r,n)*.5),H,r.uniform(.006,.010,n),["straw","veer","thatch"],r.uniform(.5,1.,n),3,lo=.25,hi=.95); p.blades(b+[.004,.002,.0],unit(o+way(r,n)*.5),H*.92,r.uniform(.005,.008,n),"wol",r.uniform(.8,1.,n),3,lo=.6,hi=.99)
        for k in range(int(5*s)+1):
            a=way(r,1)[0]; q=np.array([x,y,-.03])+a*r.uniform(0,.12); h=r.uniform(.45,.72)*s; e=q+UP*h+a*h*.12; p.tube(np.stack([q,(q+e)/2+a*.01,e]),[.0032,.0027,.0022],4,"grow",paint="cocoa",lo=.35,hi=.75,sway=.25); m=9; w=np.arange(m)*2.4; f=np.stack([np.cos(w),np.sin(w),0*w],1); R=np.sqrt((np.arange(m)+.5)/m)*.075*s; T=e+f*R[:,None]+UP*(.055-.25*R)[:,None]
            for t in T: p.tube(np.stack([e,e+(t-e)*.55+UP*.006,t]),[.0013,.0011,.0009],3,"grow",paint="cocoa",lo=.35,hi=.7,sway=.3); p.lathe([(.001,-.004,.7),(.013,0,.8),(.010,.009,.95),(.001,.014,1.)],"wol",t,6)
        m=16; rings=6; a=np.linspace(0,2*np.pi,m+1); u=np.linspace(0,1,rings)[:,None]; z=.075*s*np.cos(u*np.pi/2)**1.5*np.ones(m+1); w=1+.14*np.sin(a*2+x*9); G=np.stack([x+np.cos(a)*w*.30*s*u,y+np.sin(a)*w*.27*s*u,z-.03-.03*u**3],-1); G[0]=G[0,0]; G[:,-1]=G[:,0]; sneeuw(p,G,np.clip(.82+.18*z/.075,.5,1.),closed=True)
