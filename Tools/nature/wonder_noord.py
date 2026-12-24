"""The small wonders of the north: rocks that balance, a table of stones to crawl under, a whale's bones, ice. Read by noord.py (same names in scope, same book of stamps).
Slots of their own (LandNoord.py): kei = stone laid from three sides, bot = old bone, ijs = blue ice with snow where it lies flat."""

# ------------------------------------------------------------------ clay
def _hash(I,s): h=np.sin(I@np.array([127.1,311.7,74.7])+s*17.13)*43758.5453; return h-np.floor(h)
def noise3(P,s=0):
    """Soft noise -1..1 in space."""
    I=np.floor(P); F=P-I; F=F*F*(3-2*F); out=0.
    for k in range(8): c=np.array([k&1,k>>1&1,k>>2&1],float); w=np.prod(np.where(c>0,F,1-F),1); out=out+w*_hash(I+c,s)
    return out*2-1
def fbm(P,s=0,n=4): return sum(noise3(P*2.03**k+k*7.7,s+k)*.5**k for k in range(n))
_ICO={}
def bol(sub):
    """An even ball: 20*4^sub triangles."""
    if sub in _ICO: return _ICO[sub]
    t=(1+5**.5)/2; V=unit(np.array([[-1,t,0],[1,t,0],[-1,-t,0],[1,-t,0],[0,-1,t],[0,1,t],[0,-1,-t],[0,1,-t],[t,0,-1],[t,0,1],[-t,0,-1],[-t,0,1]],float))
    F=np.array([[0,11,5],[0,5,1],[0,1,7],[0,7,10],[0,10,11],[1,5,9],[5,11,4],[11,10,2],[10,7,6],[7,1,8],[3,9,4],[3,4,2],[3,2,6],[3,6,8],[3,8,9],[4,9,5],[2,4,11],[6,2,10],[8,6,7],[9,8,1]])
    for _ in range(sub):
        E=np.sort(np.concatenate([F[:,[0,1]],F[:,[1,2]],F[:,[2,0]]]),1); U,inv=np.unique(E,axis=0,return_inverse=True); inv=inv.ravel(); m=len(V)+inv; n=len(F); V=np.concatenate([V,unit(V[U[:,0]]+V[U[:,1]])]); a,b,c=m[:n],m[n:2*n],m[2*n:]
        F=np.concatenate([np.stack([F[:,0],a,c],1),np.stack([F[:,1],b,a],1),np.stack([F[:,2],c,b],1),np.stack([a,b,c],1)])
    _ICO[sub]=(V,F); return V,F
def normals(V,F):
    n=np.cross(V[F[:,1]]-V[F[:,0]],V[F[:,2]]-V[F[:,0]]); N=np.zeros_like(V); [np.add.at(N,F[:,k],n) for k in range(3)]; return unit(N+1e-12)
def lay(p,slot,V,F,N=None,ao=1.,flutter=0.):
    N=normals(V,F) if N is None else N; n=len(V); p.add(slot,V,F,N,np.stack([V[:,0]*.4,V[:,2]*.4],1),None,np.stack([np.ones(n)*ao,np.full(n,1.-flutter)],1))
def kei(p,at,size,seed=0,slot="kei",cuts=14,rough=.10,sub=5,tilt=(0,0,0),near=(.70,.98),ground=None,soft=26.,block=.80,planes=()):
    """A boulder: a ball with flat sides struck off it, their edges worn round, then the skin of weather. size: half its length, width, height; block: how far out its six sides lie (1.2 = no sides)."""
    r=np.random.default_rng(seed); D,F=bol(sub); n=unit(r.normal(0,1,(cuts,3))); o=r.uniform(*near,cuts)
    six=unit(np.concatenate([np.eye(3),-np.eye(3)])+r.normal(0,.13,(6,3))); n=np.concatenate([n,six]+[unit(np.array([q[0]],float)) for q in planes]); o=np.concatenate([o,block*r.uniform(.93,1.08,6)]+[[q[1]] for q in planes])
    d=np.clip(D@n.T,.02,None); R=np.concatenate([o/d,np.full((len(D),1),1.15)],1); R=-np.log(np.exp(-soft*R).sum(1))/soft
    S=np.asarray(size,float)*np.ones(3); V=D*R[:,None]; q=V*S; f=1/max(.35,S.min()); ledge=fbm(q*f*[.7,.7,2.2]+seed,seed+5,3); V=q+D*((fbm(q*f*.9+seed,seed,5)*.9+np.abs(fbm(q*f*3.1+seed,seed+9,3))*-.7+np.clip(ledge*3,-1,1)*.35)*rough*S.min())[:,None]
    a,b,c=tilt; M=np.array([[np.cos(c),-np.sin(c),0],[np.sin(c),np.cos(c),0],[0,0,1]])@np.array([[np.cos(b),0,np.sin(b)],[0,1,0],[-np.sin(b),0,np.cos(b)]])@np.array([[1,0,0],[0,np.cos(a),-np.sin(a)],[0,np.sin(a),np.cos(a)]]); V=V@M.T; N=normals(V,F)
    ao=np.clip(.62+.38*smooth(-S[2]*.7,S[2]*.3,V[:,2])+fbm(q*f*1.4+seed,seed+3,3)*.16,.2,1); V=V+np.asarray(at,float)
    if ground is not None: ao*=.45+.55*smooth(ground-.05,ground+.55*min(1.,S[2]),V[:,2])
    lay(p,slot,V,F,N,ao); return V
def grid(p,slot,P,ao=1.,flip=False,closed=False):
    """A cloth of points [rows,columns,3] as a surface."""
    a,b=P.shape[:2]; i,j=np.meshgrid(np.arange(a-1),np.arange(b-1),indexing="ij"); q=(i*b+j).ravel(); F=np.concatenate([np.stack([q,q+1,q+b+1],1),np.stack([q,q+b+1,q+b],1)]); F=F[:,::-1] if flip else F; V=P.reshape(-1,3); N=normals(V,F)
    if closed: G=N.reshape(a,b,3); m=unit(G[:,0]+G[:,-1]); G[:,0]=m; G[:,-1]=m; N=G.reshape(-1,3)
    lay(p,slot,V,F,N,np.broadcast_to(ao,P.shape[:2]).ravel())

# ------------------------------------------------------------------ stone
@model("stone_wiebel_voet")
def wiebelvoet(p,i):
    """The foot under the rocking stone: worn hollow, with a point in the middle."""
    kei(p,(0,0,.30),(2.0,1.7,.95),11,cuts=9,ground=0.); kei(p,(-1.7,1.2,.15),(.6,.5,.4),12,sub=4,ground=0.); kei(p,(1.9,-.9,.1),(.45,.5,.35),13,sub=4,ground=0.); kei(p,(.05,.0,1.24),(.42,.38,.24),14,sub=4)
@model("stone_wiebel_kop")
def wiebelkop(p,i):
    """The stone that rocks: its own zero is the point it stands on."""
    kei(p,(.15,.05,1.32),(2.15,1.45,1.36),21,cuts=11,rough=.08)
@model("stone_hunebed")
def hunebed(p,i):
    """A table for giants: eight standing stones in two rows, three great slabs on top. He walks through it upright."""
    for k,(x,y,h) in enumerate(((-2.6,-1.35,1.),(-.9,-1.45,1.05),(.9,-1.4,.98),(2.6,-1.35,1.),(-2.5,1.4,1.02),(-.8,1.45,1.),(.95,1.4,1.04),(2.65,1.35,.97))): kei(p,(x,y,.72*h),(.56,.42,1.28*h),30+k,cuts=10,sub=4,tilt=(-.10*np.sign(y),0,k*.7),ground=0.)
    for k,(x,s,a) in enumerate(((-1.95,1.12,.05),(.15,1.02,-.08),(2.15,1.08,.12))): kei(p,(x,.02,2.32),(s,2.05,.50),40+k,cuts=9,sub=5,tilt=(.03,.03*(k-1),a),near=(.72,.95))
    for k,(x,y) in enumerate(((-4.3,.3),(4.4,-.5),(-3.9,-2.3),(3.8,2.2))): kei(p,(x,y,.12),(.62,.5,.42),50+k,cuts=9,sub=4,ground=0.)
@model("stone_kring_a","stone_kring_b","stone_kring_c")
def kring(p,i):
    """One stone of the ring on the heath, taller than his father."""
    h,w,t=((2.7,.62,.40),(2.2,.70,.42),(3.2,.55,.42))[i]; kei(p,(0,0,h*.42),(w,t,h*.62),60+i,cuts=12,tilt=(0,(.05,-.08,.03)[i],0),ground=0.); kei(p,(w*1.2,-.4,.06),(.28,.24,.18),64+i,cuts=8,sub=3,ground=0.)
@model("stone_spleet")
def spleet(p,i):
    """A boulder as big as a house that split in two: a passage, and a little birch in the crack."""
    r=np.random.default_rng(7)
    for q in (-1,1): kei(p,(q*2.55,(.25,-.2)[q>0],1.5),(3.1,(4.4,4.0)[q>0],(3.5,3.1)[q>0]),68+q,cuts=11,sub=6,rough=.12,ground=0.,planes=[((-q,.03*q,.10),.52)],block=.86)
    for k in range(5): a=r.uniform(0,6.28); kei(p,(np.cos(a)*5.3,np.sin(a)*4.9,.2),(r.uniform(.4,.9),r.uniform(.4,.7),r.uniform(.3,.55)),70+k,sub=4,cuts=9,ground=0.)
@model("stone_man_a","stone_man_b")
def steenman(p,i):
    """A man of stones, as travellers build them: two legs, a body, arms, a head. Every stone is let down until it rests on what lies under it."""
    lies=[]
    def rest(x,y,size,seed,on,ground=None,**more):
        """on: the stones it lies on; its lowest point above them sinks two centimetres into the highest."""
        V=kei(Plant(1),(x,y,0),size,seed,sub=4,**more); low=-.10-V[:,2].min() if not on else -9.
        for W in on:
            for g in np.linspace(-.9,.9,13):
                for h in np.linspace(-.9,.9,13):
                    q=np.array([x+g*size[0],y+h*size[1]]); a=V[((V[:,:2]-q)**2).sum(1)<.0036]; b=W[((W[:,:2]-q)**2).sum(1)<.0036]
                    if len(a) and len(b): low=max(low,b[:,2].max()-a[:,2].min())
        z=low-(.02 if on else 0.); lies.append(kei(p,(x,y,z),size,seed,sub=4,ground=ground,**more)); return lies[-1]
    if i==0:
        look=dict(cuts=10,near=(.78,.98),rough=.07); a=rest(-.40,0,(.27,.25,.52),80,[],0.,**look); b=rest(.40,0,(.27,.26,.52),81,[],0.,**look); c=rest(0,0,(.82,.32,.17),82,[a,b],**look); d=rest(.02,0,(.44,.32,.30),83,[c],**look); e=rest(0,0,(1.02,.28,.14),84,[d],**look); rest(.02,.02,(.31,.27,.24),85,[e],**look)
    else:
        last=[]
        for k in range(9): h=.27*(1-k*.055); w=.74*(1-k*.085); last=[rest(np.sin(k*2.1)*.05,np.cos(k*1.7)*.05,(w,w*.86,h*.86),90+k,last,0. if k==0 else None,cuts=9,near=(.80,.98),rough=.06)]
@model("stone_termiet_a","stone_termiet_b")
def termiet(p,i):
    """A castle of termites: spires that grew together."""
    r=np.random.default_rng(5+i); H=(3.4,2.3)[i]
    for k in range((9,6)[i]):
        a=k*2.4; d=(0 if k==0 else .30+.10*k*.6)*(1.,.8)[i]; h=H*(1. if k==0 else r.uniform(.35,.78)); R=.42*(h/H)**.5*(1.15 if k==0 else 1.); n,m=46,34; z=np.linspace(-.15,1,n); A=np.linspace(0,2*np.pi,m); w=R*np.clip(1-z,0,1)**.55*(1+.55*np.exp(-np.maximum(z,0)*5)); lean=np.array([np.cos(a),np.sin(a)])*d
        P=np.stack([lean[0]*(1+.35*z[:,None])+w[:,None]*np.cos(A),lean[1]*(1+.35*z[:,None])+w[:,None]*np.sin(A),np.repeat(z[:,None]*h,m,1)],-1); q=P.reshape(-1,3); q=q+np.stack([np.cos(np.tile(A,n)),np.sin(np.tile(A,n)),0*q[:,0]],1)*((fbm(q*2.6*[1,1,.45]+k*5,k,4)*.10-np.abs(fbm(q*6*[1,1,.3]+k,k+3,2))*.05)[:,None])*np.repeat(np.clip(w/R,.2,1.4),m)[:,None]; P=q.reshape(n,m,3); P[:,-1]=P[:,0]; grid(p,"klei",P,np.clip(.45+.6*z[:,None],.35,1),closed=True)
@model("stone_mieren")
def mieren(p,i):
    """The hill of the wood ants, higher than he is, all needles and twigs."""
    n,m=40,64; t=np.linspace(0,1,n); A=np.linspace(0,2*np.pi,m); w=1.75*t**.85; h=1.75*(1-t**1.7); P=np.stack([w[:,None]*np.cos(A),w[:,None]*np.sin(A)*.92,np.repeat(h[:,None],m,1)-.1],-1); q=P.reshape(-1,3); q=q+UP*(fbm(q*1.3,3,4)*.16)[:,None]; P=q.reshape(n,m,3); P[:,-1]=P[:,0]; P[0]=P[0,0]; grid(p,"klei",P,np.clip(1.05-.5*t[:,None],0,1),flip=True,closed=True)
    r=p.rng; k=2600; u=np.sqrt(r.random(k)); a=r.uniform(0,6.28,k); x=1.72*u**.85*np.cos(a); y=1.6*u**.85*np.sin(a); z=1.75*(1-u**1.7)-.07; Q=np.stack([x,y,z],1); out=unit(np.stack([np.cos(a)*u,np.sin(a)*u,.35+0*u],1)); d=unit(np.cross(out,UP)*r.choice([-1,1],k)[:,None]*r.uniform(.2,1,k)[:,None]-UP*r.uniform(.2,1,k)[:,None]+out*.25)
    p.leaves(Q+out*.02,d,out,r.uniform(.07,.17,k),.007,["needle","leaf_brown","straw","leaf_brown"],r.uniform(.5,1,k),out,.7,.1,0.,.2,.8,.5,flutter=0.)
@model("stone_lantaarn")
def lantaarn(p,i):
    """A lantern of stone on a foot, with a light in it at night."""
    p.lathe([(.36,-.1,.4),(.36,.10,.5),(.30,.14,.5),(.16,.20,.4),(.12,.55,.5),(.13,.88,.5),(.27,.98,.5),(.30,1.06,.55),(.30,1.10,.5),(.001,1.11,.4)],"white",(0,0,0),12,slot="kei"); [p.tube(np.array([[x,y,1.08],[x,y,1.42]]),.035,5,"kei",paint="white") for x in (-.17,.17) for y in (-.17,.17)]
    p.lathe([(.001,1.40,.4),(.50,1.40,.4),(.52,1.45,.6),(.34,1.56,.6),(.13,1.68,.6),(.06,1.70,.6),(.09,1.77,.6),(.001,1.86,.7)],"white",(0,0,0),16,slot="kei"); p.lathe([(.001,1.10,.7),(.12,1.13,.9),(.13,1.28,1.),(.08,1.38,.9),(.001,1.40,.7)],"gloei2",(0,0,0),10,slot="gloei")

# ------------------------------------------------------------------ bone
@model("bot_walvis")
def walvis(p,i):
    """A whale that lay down on the shore long ago: twenty-one metres, ribs like a hall to walk through. Its head looks along +x."""
    r=p.rng; X=np.linspace(6.4,-11.5,34); line=lambda x:np.array([x,.35*np.sin(x*.16),1.05+.55*np.sin(np.clip((x+11.5)/18,0,1)*np.pi)])
    for k,x in enumerate(X):
        c=line(x); s=.34*(1-.62*np.clip((-x+1.5)/13,0,1))*(1 if x<5 else .85); kei(p,c,(.21*s/.34,s,s*.92),200+k,"bot",sub=3,cuts=4,near=(.86,1.),rough=.10); p.tube(np.stack([c+UP*s*.7,c+[-.12,0,s*1.9+.12]]),[s*.24,s*.10],6,"bot",paint=None)
        if x<1.5: [p.tube(np.stack([c,c+[-.05,q*s*2.1,-.02]]),[s*.20,s*.09],6,"bot") for q in (-1,1)]
    for k,x in enumerate(np.linspace(5.6,-2.2,12)):
        c=line(x); u=np.sin(np.clip((k+1.6)/13.5,0,1)*np.pi)**.6; W=2.25*u; L=2.75*u
        for q in (-1,1):
            if (k,q) in ((7,1),(10,-1)): continue
            t=np.linspace(0,1,15); y=q*(.22+W*np.sin(t*np.pi*.62)); z=c[2]+.12*np.sin(t*3)-(c[2]+.35)*t**1.55+.72*u*np.sin(t*np.pi*.9); p.tube(np.stack([x-.55*t-.12*np.sin(t*4+k),c[1]+y,z],1),.105*(1-.35*t)*(.7+.3*u),8,"bot",ao=.95)
    kei(p,(4.4,2.6,.05),(1.05,.09,.09),260,"bot",sub=3,cuts=3,tilt=(0,.1,.6)); kei(p,(-3.9,-2.0,.05),(.95,.09,.08),261,"bot",sub=3,cuts=3,tilt=(0,-.1,-.4))
    # The head: a long bowed beam on each side, and the bowl of the skull behind them.
    c=line(6.4); kei(p,(7.35,c[1],1.18),(1.05,1.12,.80),262,"bot",sub=4,cuts=7,near=(.8,1.),rough=.12)
    t=np.linspace(0,1,22); top=np.stack([7.6+3.9*t,0*t+c[1],1.55+.55*np.sin(t*2.2)-1.35*t**2.2],1); p.tube(top,.46*(1-.80*t)+.02,10,"bot",flat=False)
    for q in (-1,1): p.tube(np.stack([7.2+4.3*t,c[1]+q*(.95+.85*np.sin(t*np.pi*.92)-.75*t**3),.52+.34*np.sin(t*2.6)-.45*t],1),.20*(1-.45*t),9,"bot"); p.tube(np.stack([7.5+3.6*t,c[1]+q*(.55+.42*np.sin(t*np.pi))*(1-.6*t),1.42+.42*np.sin(t*2.2)-1.2*t**2.1],1),.15*(1-.5*t),8,"bot")
@model("bot_gewei")
def gewei(p,i):
    """An arch of shed antlers, as hunters of old piled them; one walks under it."""
    r=p.rng; n=150
    for k in range(n):
        a=np.pi*(k+.5)/n; c=np.array([r.normal(0,.22),-np.cos(a)*1.75,np.sin(a)*2.55-.05]); out=unit(np.array([r.normal(0,.7),-np.cos(a)*.35+np.sin(a)*r.normal(0,1.),np.sin(a)*.35+np.cos(a)*r.normal(0,1.)])); L=r.uniform(.7,1.15); side=unit(np.cross(out,[1,0,0])+r.normal(0,.3,3)); t=np.linspace(0,1,9)
        beam=c+out[None]*(L*t[:,None])+side[None]*(.35*L*np.sin(t*2.6))[:,None]; p.tube(beam,.032*(1-.6*t),6,"bot")
        for j in (3,5,7): b=beam[j]; d=unit(out*.6+side*r.uniform(.4,1.2)*(-1)**j+UP*.3); p.tube(np.stack([b,b+d*.16*L,b+d*.27*L+UP*.05]),[.018,.013,.004],5,"bot")

# ------------------------------------------------------------------ ice
def ijsveld(P,s): return fbm(P*.9+s,s,4)
@model("ijs_schots_a","ijs_schots_b","ijs_schots_c")
def schots(p,i):
    """A floe: flat, with the rim that comes from bumping into the others, blue under its edge. Zero is the waterline."""
    r=np.random.default_rng(300+i); R,T,cor=((3.3,.62,6),(2.2,.55,5),(4.9,.75,7))[i]; m=144; A=np.linspace(0,2*np.pi,m)
    # Broken, not cut: sides of every length, some long and straight, some a small corner that went off, a bite out of one of them. A neat polygon with equal sides was the first thing one saw from the air.
    side=np.linspace(0,2*np.pi,cor,endpoint=False)+r.uniform(-.42,.42,cor); far=r.uniform(.80,1.0,cor); chip=r.uniform(0,2*np.pi,3); w=np.min([d/np.clip(np.cos(A-x),.05,None) for x,d in zip(side,far)]+[1.06/np.clip(np.cos(A-x),.05,None) for x in chip]+[np.full(m,1.17)],0)
    bite=r.uniform(0,2*np.pi,2); gone=lambda x,b,k:k*np.exp(-((np.angle(np.exp(1j*(A-x))))/b)**2); w=w*(1-gone(bite[0],.16,.13)-gone(bite[1],.09,.09)); q=np.stack([np.cos(A)*2.2,np.sin(A)*2.2,0*A+i*7.],1); w=np.maximum(.76,w*(1+.05*fbm(q,40+i,3))); w[-1]=w[0]
    prof=[(0.,.0),(.35,.0),(.68,.01),(.84,.03),(.90,.12),(.945,.17),(.98,.13),(1.,.02),(1.01,-.12),(.985,-.34),(1.0,-.55),(.93,-.80),(.75,-.95),(0.,-1.0)]; top=.34
    P=np.zeros((len(prof),m,3))
    for k,(q,h) in enumerate(prof): b=np.stack([np.cos(A)*w*R*q,np.sin(A)*w*R*q,np.full(m,top+(h if h>0 else h*(T+top)))],1); f=fbm(b*1.1+i*9,i,3); b[:,2]+=f*(.05 if k<8 else .03)*(1 if q>0 else 0); b[:,:2]*=(1+.035*f*(q>.8))[:,None]; b[-1]=b[0]; P[k]=b
    P[0]=P[0].mean(0); grid(p,"ijs",P,np.array([1.]*8+[.9,.75,.6,.5,.4,.3])[:,None],flip=True,closed=True)
@model("ijs_blok_a","ijs_blok_b","ijs_blok_c")
def blok(p,i):
    """What breaks off a glacier: a block of blue glass, round its own middle."""
    s=((1.5,1.1,1.2),(.9,.8,1.15),(.5,.42,.40))[i]; kei(p,(0,0,0),s,310+i,"ijs",cuts=9,rough=.05,sub=5 if i<2 else 4,near=(.62,.92),soft=34.)
@model("ijs_berg_a","ijs_berg_b")
def berg(p,i):
    """An iceberg; the first one is a gate to sail through. Zero is the waterline."""
    if i==0:
        n,m=120,88; u=np.linspace(0,1,n); A=np.linspace(0,2*np.pi,m); c=np.stack([-9.6*np.cos(u*np.pi),.9*np.sin(u*5),-5.+14.2*np.sin(u*np.pi)**.8],1); d=unit(np.gradient(c,axis=0)); b1=np.array([0,1.,0]); b2=unit(np.cross(d,b1)); W=5.2-1.6*np.sin(u*np.pi)+1.2*np.sin(u*9)*.5; sq=lambda x:np.sign(x)*np.abs(x)**.72
        P=c[:,None]+b1*(W[:,None]*.95*sq(np.sin(A)))[...,None]+b2[:,None]*(W[:,None]*.80*sq(np.cos(A)))[...,None]; q=P.reshape(-1,3); o=unit(q-np.repeat(c,m,0)); q=q+o*(fbm(q*.16+4,8,5)*2.1-.9*np.exp(-np.abs(noise3(q*[.30,.30,.09]+2,5))*13)+np.clip(fbm(q*[.12,.12,.5],3,3)*3,-1,1)*.35)[:,None]; P=q.reshape(n,m,3); P[:,-1]=P[:,0]; V=P.reshape(-1,3); grid(p,"ijs",P,np.clip(.55+.45*smooth(-2,5,P[...,2]),0,1),flip=True,closed=True)
        kei(p,(-15.5,1.5,.5),(6.5,5.5,5.8),320,"ijs",cuts=10,rough=.12,sub=6,near=(.6,.95)); kei(p,(14.8,-1.,1.8),(5.6,5.2,8.2),321,"ijs",cuts=11,rough=.12,sub=6,near=(.6,.95)); kei(p,(8.8,1.4,9.3),(2.4,2.6,4.2),324,"ijs",cuts=9,rough=.12,near=(.6,.95))
    else: kei(p,(0,0,2.),(8.,6.2,6.4),322,"ijs",cuts=11,rough=.12,sub=6,near=(.6,.95)); kei(p,(5.4,2.6,.6),(3.4,2.6,3.1),323,"ijs",cuts=9,rough=.10,near=(.6,.95))
def zuil(p,x,y,z0,z1,r0,seed,tip=False,bulge=None):
    """A pillar of frozen water: swollen where it froze twice, thin at its end when it hangs."""
    n=max(8,int(abs(z1-z0)*2.6)); t=np.linspace(0,1,n); m=9; A=np.linspace(0,2*np.pi,m+1); z=z1+(z0-z1)*t; q=np.stack([np.full(n,x*1.7),np.full(n,y*1.7),z*.8],1); w=r0*(1+.38*fbm(q+seed,seed,3)); w=w*(np.clip(1-t,0,1)**.62+.03 if tip else 1+.55*np.clip(t-.86,0,1)*7*.5); wob=.22*r0*np.stack([noise3(q*.9+3,seed),noise3(q*.9+8,seed+1)],1)
    if bulge is not None: x=x+bulge(np.full(n,y),z)[:,None]
    P=np.stack([x+wob[:,:1]+w[:,None]*np.cos(A),y+wob[:,1:]+w[:,None]*np.sin(A),np.repeat(z[:,None],m+1,1)],-1); grid(p,"ijs",P,np.clip(.95-.25*t[:,None],0,1),flip=True,closed=True)
@model("ijs_val")
def val_ijs(p,i):
    """A frozen waterfall of thirteen metres in front of a hollow. The rock is behind it at x=-3; one looks at it from +x. In the middle, at the foot, hangs a door of icicles."""
    r=np.random.default_rng(330); H=13.
    def dik(yy,zz):
        q=np.stack([yy*.42,0*yy,zz*.42],1); a=fbm(q,77,3); step=np.clip(a*3.4,-1,1)*.75+noise3(q*2.7,78)*.25; return (1.15*step+.55*np.clip(1-zz/4.2,0,1)**2*2.2)*np.clip((H+.6-zz)/2.2,0,1)
    for k in range(230):
        a=r.uniform(-1.,1.); lay_=r.integers(0,3); y=6.3*a; x=2.6*np.sqrt(max(0.,1-a*a*.92))-.45*lay_+r.normal(0,.14); top=H-1.1*a*a+r.uniform(-.25,.3); R=r.uniform(.20,.46)*(1. if lay_ else .85); door=abs(y)<1.25
        zuil(p,x,y,(2.75+.5*abs(y)+r.uniform(0,.55)) if door else -.35,top,R*(1.05-.35*door),400+k,tip=door,bulge=dik)
    # the lip it falls over, and steps where it freezes into mushrooms of ice
    kei(p,(-.55,0,H+.1),(3.6,7.2,1.25),340,"ijs",cuts=9,rough=.22,sub=6,near=(.75,.98),block=.86)
    for k in range(330):      # icicles under every swelling
        y=r.uniform(-6.2,6.2); z=r.uniform(3.4,12.2); d=dik(np.full(2,y),np.array([z,z-.7])); 
        if d[0]-d[1]>.18: a=y/6.3; zuil(p,2.6*np.sqrt(max(0.,1-a*a*.92))+d[0]+r.uniform(-.15,.30),y,z-r.uniform(.5,1.6),z+.15,r.uniform(.05,.13),1000+k*3,tip=True)
    for k in range(16):
        a=(-1)**k*r.uniform(.26,1.); y=6.6*a; x=2.9*np.sqrt(max(0,1-a*a*.9))+r.uniform(.0,.9); s=r.uniform(.5,1.15); kei(p,(x,y,.05),(s,s*1.1,s*.55),380+k,"ijs",cuts=5,rough=.14,sub=3,near=(.75,1.))
@model("ijs_val_rots")
def val_rots(p,i):
    """The hollow behind the frozen waterfall: a shell of dark rock, open to +x, with crystals of frost in its roof."""
    n,m=54,72; u=np.linspace(0,1,n); A=np.linspace(-np.pi/2,np.pi/2,m)          # from the foot up over the roof
    th=u*np.pi*.5; Rw=4.9; P=np.zeros((n,m,3)); P[...,0]=-(3.6*np.cos(A)[None]*np.cos(th*.86)[:,None]**.45)+.6; P[...,1]=np.sin(A)[None]*Rw*(np.cos(th)[:,None]**.35); P[...,2]=np.sin(th)[:,None]*4.7-.3; q=P.reshape(-1,3); d=unit(q-[0,0,1.6]); q=q+d*(fbm(q*.55,17,5)*.45)[:,None]; grid(p,"kei",q.reshape(n,m,3),np.clip(.30+.35*np.cos(A)[None]*0+.35*(1-u[:,None]),.2,1),flip=False)
    b=P.reshape(-1,3); d=unit(b-[.4,0,1.2]); b=b+d*(.55+fbm(b*.4+3,19,5)*1.1)[:,None]; B=b.reshape(n,m,3); grid(p,"kei",B,.85,flip=True)          # and a back of its own: whoever climbs behind it sees rock
    for e in (0,-1): grid(p,"kei",np.stack([q.reshape(n,m,3)[:,e]*(1-w)+B[:,e]*w for w in (0,.5,1)]),.7,flip=e!=0)
    r=p.rng
    for k in range(46): a=r.uniform(-1.2,1.2); t=r.uniform(.55,1.35); x=-(3.2*np.cos(a)*np.cos(t*.86)**.45)+.6; y=np.sin(a)*4.5*np.cos(min(t,1.5))**.35; z=np.sin(t)*4.5-.35; zuil(p,x,y,z-r.uniform(.3,1.1),z+.2,r.uniform(.03,.08),700+k,tip=True)
@model("ijs_grot")
def grot(p,i):
    """A tunnel through the tongue of the glacier, twenty-six metres of blue scales. It runs along x and bends a little; the floor is level."""
    n,m=150,96; t=np.linspace(0,1,n); A=np.linspace(0,2*np.pi,m); X=-13+26*t; mid=1.5*np.sin(t*np.pi*2)*.8; R=2.55+.55*np.sin(t*np.pi*3)**2+.9*np.exp(-t*14)+.9*np.exp(-(1-t)*14)
    P=np.zeros((n,m,3)); P[...,0]=X[:,None]; P[...,1]=mid[:,None]+R[:,None]*np.cos(A)*1.12; P[...,2]=1.35+R[:,None]*np.sin(A)
    # Scales: hollows that the warm wind of summer melted, each with a sharp edge.
    q=np.stack([np.repeat(X[:,None],m,1),R[:,None]*np.cos(A)*1.0,R[:,None]*np.sin(A)],-1).reshape(-1,3); r=np.random.default_rng(9); C=np.stack([r.uniform(-13,13,900),*(np.stack([np.cos(b:=r.uniform(0,6.28,900)),np.sin(b)])*2.8)],1); best=np.full(len(q),9.)
    for k in range(0,900,60): best=np.minimum(best,np.sqrt(((q[:,None]-C[None,k:k+60])**2*[.8,1,1]).sum(-1)).min(1))
    scale=np.clip(best/.62,0,1)**2*.30; dirs=np.stack([0*q[:,0],np.tile(np.cos(A),n),np.tile(np.sin(A),n)],1); V=P.reshape(-1,3)-dirs*(scale-.12)[:,None]; P=V.reshape(n,m,3); P[...,2]=np.maximum(P[...,2],.02+.05*fbm(P.reshape(-1,3)*.8,4,2).reshape(n,m)); P[:,-1]=P[:,0]; grid(p,"ijs",P,np.clip(.55+.4*np.abs(t[:,None]-.5)*2,0,1),flip=True,closed=True)
    # outside: the back of the glacier, with its cracks
    W=R+1.1+2.6*np.sin(t*np.pi)**.6; O=np.zeros((n,m,3)); O[...,0]=X[:,None]*1.0; O[...,1]=mid[:,None]+W[:,None]*np.cos(A)*1.35; O[...,2]=1.1+W[:,None]*np.sin(A)*.98; q=O.reshape(-1,3); crack=np.abs(noise3(q*[.55,.16,.2]+5,6)); q=q+np.stack([0*q[:,0],np.tile(np.cos(A),n),np.tile(np.sin(A),n)],1)*(fbm(q*.4,12,5)*.55-.75*np.exp(-crack*16))[:,None]; O=q.reshape(n,m,3); O[...,2]=np.maximum(O[...,2],-1.2); O[:,-1]=O[:,0]; grid(p,"ijs",O,np.clip(.7+.3*np.sin(A)[None],0,1),closed=True)
    for e in (0,-1): S=np.stack([P[e]*(1-u)+O[e]*u+np.array([(-1 if e==0 else 1)*.55*np.sin(u*np.pi),0,0]) for u in np.linspace(0,1,7)]); grid(p,"ijs",S,.9,flip=e!=0)
@model("ijs_muur_a","ijs_muur_b","ijs_muur_c")
def muur(p,i):
    """A piece of the front of a glacier, twenty metres wide: towers of ice with deep blue cracks between them. It looks along +x and goes back to x=-9."""
    r=np.random.default_rng(500+i); e=[-11.2]
    while e[-1]<11: e.append(e[-1]+r.uniform(1.1,3.2))
    e=np.array(e); k=len(e)-1; H=r.uniform(9.5,15.5,k)*(1.,.88,1.1)[i]; H*=1-.10*np.abs((e[:-1]+e[1:])/22)**3; O=r.uniform(-1.9,1.5,k); lean=r.normal(0,.10,k); y=np.unique(np.concatenate([np.linspace(-11,11,150)]+[q+np.array([-.30,-.12,-.03,.03,.12,.30]) for q in e[1:-1]])); y=y[(y>=-11)&(y<=11)]; m=len(y); c=np.clip(np.searchsorted(e,y)-1,0,k-1); gap=np.min(np.abs(y[:,None]-e[None,1:-1]),1); crack=np.exp(-(gap/.20)**2)
    up,back=92,34; h=H[c]*(1-.34*crack)+.35*noise3(np.stack([y*1.3,0*y,0*y],1),i); P=np.zeros((up+back,m,3)); depth=r.uniform(2.2,5.2,k)[c]
    t=np.linspace(0,1,up)[:,None]; P[:up,:,1]=y+lean[c]*(t-.4)*3*(1-crack); P[:up,:,2]=-3.+(h+3.)*t; P[:up,:,0]=O[c]-crack*depth*(.35+.65*t)-1.3*t**3+.5*(1-t)
    t=np.linspace(0,1,back+1)[1:,None]; P[up:,:,1]=y; P[up:,:,2]=h+(1.4*t-2.2*crack*(1-t)*.6)+.5*np.sin(t*9+c*2)*(1-t); P[up:,:,0]=P[up-1,:,0]*(1-t)-9.*t
    q=P.reshape(-1,3); face=np.concatenate([np.ones(up),np.linspace(1,.2,back)]).repeat(m); n1=np.clip(fbm(q*[.5,.5,.20]+i*7,31+i,4)*2.4,-1,1); n2=np.abs(noise3(q*[.6,1.6,.16]+3,33+i)); q=q+np.array([1.,0,.15])*(face*(n1*.55+fbm(q*1.7,35,3)*.16-.65*np.exp(-n2*15)))[:,None]; P=q.reshape(-1,m,3); grid(p,"ijs",P,np.clip(1.-.75*crack[None]*np.concatenate([np.ones(up),np.linspace(1,0,back)])[:,None],.1,1)*np.concatenate([np.linspace(.6,1,up),np.ones(back)])[:,None])
    w=np.linspace(0,1,24)[:,None]; B=np.zeros((24,m,3)); B[...,0]=P[-1,:,0]*(1-w)-(11.5+.6*noise3(np.stack([y*.5,0*y,0*y],1),i+9))*w-.9*np.sin(w*np.pi*3+c*1.3)*w*(1-w); B[...,1]=y; B[...,2]=P[-1,:,2]*(1-w)-3.*w; grid(p,"ijs",B,np.linspace(.95,.7,24)[:,None])          # a back, for he climbs on it
    for e in (0,-1): S=np.concatenate([P[:,e],B[1:,e]]); F=S.copy(); F[:,2]=-3.; Z=np.stack([S*(1-w)+F*w for w in np.linspace(0,1,30)]); q=Z.reshape(-1,3); Z[...,1]+=(1 if e else -1)*(np.sin(np.linspace(0,1,30)*np.pi)[:,None]**.5*(1.7*fbm(q*[.33,1,.17]+i*5+e,61+i,4)+.5*np.clip(noise3(q*[1.1,1,.25],62+i)*3,-1,1)*.5-.35).reshape(30,-1)); grid(p,"ijs",Z,.8,flip=e!=0)
    for j in range(9): z=r.uniform(.5,1.7); kei(p,(r.uniform(2.2,5.),r.uniform(-10,10),-.1),(z,z*r.uniform(.6,1.),z*r.uniform(.5,.9)),700+i*40+j,"ijs",cuts=8,rough=.06,sub=4,near=(.62,.95),soft=34.,tilt=(r.normal(0,.3),r.normal(0,.3),r.uniform(0,3)))
@model("ijs_pegel_a","ijs_pegel_b")
def pegel(p,i):
    """A row of icicles for the edge of a rock."""
    r=np.random.default_rng(560+i); [zuil(p,r.normal(0,.10),y+r.normal(0,.05),-r.uniform(.25,1.5)*(1-.5*abs(y)/1.7),.08,r.uniform(.03,.085),570+i*50+k,tip=True) for k,y in enumerate(np.linspace(-1.6,1.6,(24,15)[i]))]

# ------------------------------------------------------------------ things that grew, or that somebody left
def balk(p,pts,rad,sides,slot):
    """A beam with closed ends: broken off slanting, not a pipe one looks into."""
    pts=np.asarray(pts,float); r=float(rad); a,b=unit(pts[0]-pts[1]),unit(pts[-1]-pts[-2]); s=np.array([.3,.2,.5])*r; p.tube(np.concatenate([[pts[0]+a*r*1.1+s*.6],pts,[pts[-1]+b*r*1.1-s*.6]]),[r*.04]+[r]*len(pts)+[r*.04],sides,slot)
def romp(p,L,W,H,slot="bark_dood",frames=False,skin=True,gone=None):
    """The hull of a wooden boat, its keel along x, its bow at +x. frames: only the ribs."""
    n,m=40,22; u=np.linspace(0,1,n); half=W*np.clip(np.sin(np.clip(u*.94+.06,0,1)*np.pi),0,1)**.55*(1-.25*u); keel=H*.55*np.abs(2*u-.9)**3; rim=H*(1+.35*(2*u-1)**2)
    def at(k,v,inn=0.): s=np.sin(v*np.pi/2); return np.array([L*(u[k]-.5)+(.35*L*.12*(v**2) if u[k]>.9 else 0),(half[k]-inn)*np.sign(v)*np.abs(s)**.75,keel[k]+inn+(rim[k]-keel[k]-inn)*np.abs(v)**2.1])
    V=np.linspace(-1,1,m)
    if skin:
        for inn,fl in ((0.,True),(.055,False)): grid(p,slot,np.array([[at(k,v,inn) for v in V] for k in range(n)]),.9 if not inn else .6,flip=fl)
        for q in (-1,1): p.tube(np.array([at(k,q)+UP*.01 for k in range(n)]),.045,6,slot)
        for k in range(3,n-3,5): p.tube(np.array([at(k,v,.07) for v in V]),.028,5,slot)
    if frames:
        r=p.rng
        for k in range(1,n-1,2):
            a=r.uniform(-1.,-.72) if gone is None else -r.uniform(*gone); b=r.uniform(.72,1.) if gone is None else r.uniform(*gone); balk(p,np.array([at(k,v) for v in np.linspace(a,b,16)]),.085*(L/9)**.5,6,slot)
        balk(p,np.array([at(k,0)-UP*.06 for k in range(n)]),.15*(L/9)**.5,7,slot); balk(p,np.array([at(n-1,v) for v in np.linspace(0,.96,8)])+[.1,0,0],.13,6,slot)
        for q in (-.55,.62): balk(p,np.array([at(k,q)*[1,1.03,1] for k in range(5,n-6)]),.05,5,slot)
@model("tree_boot")
def boomboot(p,i):
    """Somebody left a boat in the wood, and an oak went to sea in it: roots over the edge, moss on the benches."""
    crown(p,9.2,2.9,3.9,ROUND,26,1.35,(.165,.115),["oak","oak2","oak"],2.3,.30,"bark_oak",.10,per=9,low=2.4); romp(p,4.6,.92,.80); r=p.rng
    for x in (-1.2,1.15): p.tube(np.array([[x,-.74,.56],[x,.74,.56]]),[.10,.10],4,"bark_dood")
    for k in range(7):
        a=k*.8976+.3; o=np.array([np.cos(a)*1.25,np.sin(a),0]); t=np.linspace(0,1,12); far=(1.35,1.9)[k%2]; c=np.stack([o[0]*far*t*1.1,o[1]*far*t,.42+.62*np.sin(np.minimum(t*1.7,1.)*np.pi*.5)-1.30*np.clip(t-.45,0,1)**1.1*2.0+.06*np.sin(t*9+k)],1); p.tube(c,.13*(1-t)**.7+.025,8,"bark_oak")
    P=np.concatenate([np.stack([r.uniform(-1.9,1.9,700),r.uniform(-.7,.7,700),r.uniform(.12,.34,700)],1)]); p.leaves(P,unit(way(r,700)+UP*.6),way(r,700)+UP,.05,.034,["mos","mos","lime"],.8,np.tile(UP,(700,1)),.8,.1,0.,.4,1.,.5,slot="foliage",flutter=.2)
@model("trunk_wrak")
def wrak(p,i): romp(p,15.,2.7,2.7,frames=True,skin=False,gone=(.45,.98))
def takken(p,P,D,L,r0,slots=("bark_oud","bark_dood")):
    for q,d,l,w,k in zip(P,D,L,r0,range(len(P))): b=unit(np.cross(d,UP)+[.01,0,0])*l*.08*np.sin(k*2.1); p.tube(np.stack([q-d*(l*.5+w*1.5),q-d*l*.5,q+b,q+d*l*.5,q+d*(l*.5+w)]),[w*.05,w,w*.85,w*.5,w*.03],5,slots[k%len(slots)])      # pointed: gnawed off
@model("trunk_burcht")
def burcht(p,i):
    """The lodge of the beavers: a hill of branches in the water, smoke of their breath in winter."""
    r=p.rng; n=980; a=r.uniform(0,6.28,n); u=np.sqrt(r.random(n)); z=1.85*(1-u**1.9)+.02; P=np.stack([np.cos(a)*u*3.0,np.sin(a)*u*2.8,z],1); T=unit(np.stack([-np.sin(a),np.cos(a),0*a],1)*r.uniform(-1,1,n)[:,None]+np.stack([np.cos(a),np.sin(a),-1.1*u],1)*r.uniform(.2,1,n)[:,None]); takken(p,P,T,r.uniform(.8,2.3,n),r.uniform(.022,.060,n)); kei(p,(0,0,.0),(2.35,2.15,1.38),800,"klei",sub=4,cuts=3,rough=.05,block=1.2)
@model("trunk_dam")
def dam(p,i):
    """Their dam: fourteen metres of branches and mud across the stream, bowed against the water (which comes from +x)."""
    r=p.rng; n=760; v=r.uniform(-1,1,n); y=v*7.; bow=1.2*(1-v*v); h=r.random(n)**.8*1.15; x=bow+(1.15-h)*r.uniform(-1.15,.55,n); P=np.stack([x,y,h-.15],1); D=unit(np.stack([r.normal(-.55,.5,n),r.normal(0,1.1,n),r.normal(.12,.28,n)],1)); takken(p,P,D,r.uniform(.7,2.1,n),r.uniform(.018,.055,n))
    t=np.linspace(-1,1,40); A=np.linspace(0,np.pi,14); G=np.stack([1.2*(1-t[:,None]**2)+.95*np.cos(A),np.repeat(t[:,None]*7.2,14,1),-.3+1.12*np.sin(A)*(1-.35*t[:,None]**6)],-1); q=G.reshape(-1,3); q=q+UP*(fbm(q*1.1,6,3)*.12)[:,None]; grid(p,"klei",q.reshape(G.shape),.7,flip=True)
@model("mushroom_kring")
def heksenkring(p,i):
    """A ring of bells that glow at night, wide enough to dance in."""
    r=p.rng
    for k in range(58):
        a=k*6.2832/58+r.normal(0,.05); R=3.1+r.normal(0,.20); s=r.uniform(1.6,5.6)*r.uniform(.6,1.); b=np.array([np.cos(a)*R,np.sin(a)*R,-.02]); ax=unit(UP+r.normal(0,.10,3)*[1,1,0]); h=.115*s; tone=("gloei","gloei","gloei2")[k%3]
        c=bezier(b,b+UP*h*.6,b+ax*h,6); p.tube(c,np.linspace(.0075,.005,6)*s,7,"gloei",paint=tone,lo=.25,hi=.55); t=c[-1]; Q=.040*s; p.lathe([(Q*.12,.006*s,.55),(Q*.90,-.012*s,.85)],tone,t,14,ax,slot="gloei"); p.lathe([(Q*.94,-.012*s,.95),(Q*1.0,-.004*s,.75),(Q*.86,.012*s,.62),(Q*.50,.026*s,.55),(0,.033*s,.60)],tone,t,16,ax,slot="gloei")
@model("mushroom_reus_a","mushroom_reus_b")
def reuspad(p,i):
    """Toadstools as high as his knee, to stand round a clearing or on their own."""
    r=p.rng; s=(1.,.62)[i]*3.4; c=np.array([0,0,-.02]); ax=unit(UP+r.normal(0,.05,3)); h=.17*s; p.lathe([(.034*s,-.02,.4),(.030*s,h*.15,.7),(.021*s,h*.45,.85),(.019*s,h,.7)],"white",c,18,ax); t=c+ax*h; p.lathe([(.020*s,h*.80,.5),(.040*s,h*.68,.75),(.038*s,h*.665,.6),(.021*s,h*.76,.9)],"white",c,20,ax); R=.088*s
    p.lathe([(R*.15,-.006*s,.3),(R*.98,-.010*s,.55)],"gill",t,28,ax); prof=[(R*.98,-.010*s,.5),(R*1.03,.003*s,.42),(R*.97,.022*s,.55),(R*.80,.045*s,.70),(R*.52,.061*s,.82),(R*.22,.069*s,.88),(0,.070*s,.9)]; p.lathe(prof,"toad",t,34,ax); A,B=frame(ax[None])
    for k in range(26):
        q=np.sqrt((k+.4)/26)*.93; a=k*2.4; hh=np.interp(q,[0,.22,.52,.80,.97,1.03],[.070,.069,.061,.045,.022,.003])*s; o=A[0]*np.cos(a)+B[0]*np.sin(a); n=unit(o*q**2*1.4+ax*.8); w=.0125*s*r.uniform(.6,1.25)*(1.2-.5*q); p.lathe([(w,-.002*s,.8),(w*.8,.0035*s,.95),(0,.0055*s,1.)],"white",t+o*R*q+ax*hh,9,n)
@model("tree_blauweregen")
def blauweregen(p,i):
    """An old wisteria that became a roof: he walks under it between curtains of lilac."""
    r=p.rng; z=np.linspace(-.4,3.0,16); out=[]
    for k in range(3): a=k*2.094; p.tube(np.stack([.26*np.cos(z*1.9+a)*(1-.12*z),.26*np.sin(z*1.9+a)*(1-.12*z),z],1),.20*(1-.12*z),12,"bark_oud")
    for k in range(9): a=k*.698+r.uniform(-.15,.15); o=np.array([np.cos(a),np.sin(a),0]); grow_limb(p,np.array([0,0,2.7])+o*.2,o+UP*.24,4.1*r.uniform(.85,1.1),.15,2,out,"bark_oud",(3,5),.05,.75,.62,.18,8)
    P,G,_=twigpoints(out,.17); P[:,2]=np.clip(P[:,2],2.9,3.9); n=len(P)
    # leaves above, bunches below
    m=n*5; Q=np.repeat(P,5,0)+r.normal(0,.22,(m,3))*[1,1,.5]+UP*.12; p.leaves(Q,unit(way(r,m)+UP*r.uniform(-.2,.6,m)[:,None]),UP+r.normal(0,.35,(m,3)),r.uniform(.17,.27,m),.085,["lime","ash" if "ash" in grow.COLUMN else "lime","mos"],r.uniform(.6,1,m),np.tile(UP,(m,1)),.7,.15,.1,.4,.95,.5,slot="foliage",flutter=1.)
    pick=P[r.random(n)<.60]; L=r.uniform(.55,1.25,len(pick)); per=26; t=np.tile(np.linspace(.04,1,per),len(pick)); B=np.repeat(pick,per,0); a=np.arange(len(B))*2.4; w=.105*np.sin(np.clip(1.12-t,0,1)*np.pi*.62); o=np.stack([np.cos(a),np.sin(a),0*a],1); Q=B-UP*(t*np.repeat(L,per))[:,None]+o*w[:,None]; k=len(Q)
    p.leaves(Q,unit(o+UP*r.uniform(-.7,.2,k)[:,None]),unit(UP+o*.4),r.uniform(.070,.105,k),.072,["lilac","hyacint","lavendel"],np.clip(1.-.25*t,0,1),unit(o+UP*.2),.6,.2,0.,np.clip(.35,0,1),1.,.6,slot="blossom",flutter=1.1)
@model("tree_nesten")
def nesten(p,i):
    """A thorn tree alone on the plain, hung full with the nests of weaver birds."""
    crown(p,6.6,2.6,4.6,UMBRELLA,24,1.25,(.085,.058),["oak2","oak2","lime"],2.6,.30,"bark_oud",.16,per=10,low=2.4,twig=.018); r=p.rng
    for k in range(38):
        a=k*2.4; d=np.sqrt((k+.5)/38)*3.9; b=np.array([np.cos(a)*d,np.sin(a)*d,4.25-.055*d*d+r.uniform(-.1,.25)]); L=r.uniform(.35,.95); p.tube(np.stack([b+UP*.7,b-UP*L]),.007,4,"grow",paint="straw"); s=r.uniform(.8,1.2); p.lathe([(.001,.17*s,.5),(.07*s,.12*s,.6),(.125*s,.0,.7),(.115*s,-.08*s,.6),(.05*s,-.13*s,.4),(.045*s,-.20*s,.35),(.001,-.19*s,.1)],"straw",b-UP*(L+.10),12,unit(UP+r.normal(0,.12,3)),slot="grow",wob=.10)
@model("leaves_petals_hoop")
def bloesemhoop(p,i):
    """What the wind swept together under the cherries: a heap to jump in."""
    r=p.rng; n=5200; u=np.sqrt(r.random(n)); a=r.uniform(0,6.28,n); h=.62*(1-u**2.2)**1.1; P=np.stack([np.cos(a)*u*1.45,np.sin(a)*u*1.35,h*r.uniform(.80,1.03,n)+.015],1); N=unit(np.stack([np.cos(a)*u,np.sin(a)*u,.8+0*u],1)+r.normal(0,.35,(n,3))); p.leaves(P,unit(np.cross(N,way(r,n))),N,r.uniform(.036,.060,n),r.uniform(.034,.052,n),["blossom","blossom","cherry"],np.clip(.5+.6*P[:,2],0,1),N,.5,.25,-.2,.45,1.,.6,flutter=.05)
    t=np.linspace(0,1,14); A=np.linspace(0,2*np.pi,32); G=np.stack([t[:,None]*1.36*np.cos(A),t[:,None]*1.27*np.sin(A),np.repeat((.56*(1-t**2.2)**1.1)[:,None],32,1)],-1); q=G.reshape(-1,3); p.add("grow",q,(lambda i,j:np.concatenate([np.stack([i*32+j,i*32+j+1,(i+1)*32+j+1],1),np.stack([i*32+j,(i+1)*32+j+1,(i+1)*32+j],1)]))(*[v.ravel() for v in np.meshgrid(np.arange(13),np.arange(31),indexing="ij")]),unit(q*[1,1,2]+UP*.4),np.stack([np.full(len(q),(grow.COLUMN["blossom"]+.5)/grow.WIDE),np.full(len(q),.30)],1),None,np.stack([np.full(len(q),.55),np.ones(len(q))],1))
@model("stone_mol")
def mol(p,i):
    """A molehill, fresh. It comes up while he looks."""
    kei(p,(0,0,.04),(.36,.34,.24),810,"klei",sub=4,cuts=4,rough=.22,block=1.2); r=p.rng
    for k in range(26): a=r.uniform(0,6.28); d=r.uniform(.2,.5); kei(p,(np.cos(a)*d,np.sin(a)*d,.20*max(0,1-(d/.42)**2)+.01),r.uniform(.018,.05),820+k,"klei",sub=1,cuts=3)
@model("ijs_mammoet")
def mammoet(p,i):
    """Half out of the ice, asleep since a very long time: the head, the shoulders and one foot of a mammoth, its eyes shut. It looks along +x."""
    kei(p,(-2.4,0,1.9),(2.9,2.75,2.9),830,"ijs",cuts=12,rough=.07,sub=6,near=(.70,.97),soft=30.); kei(p,(-.2,2.2,.4),(1.3,1.0,1.1),831,"ijs",cuts=8,sub=4,near=(.62,.95),soft=34.); kei(p,(.2,-2.1,.2),(1.0,.8,.7),832,"ijs",cuts=8,sub=4,near=(.62,.95),soft=34.); r=p.rng
    def bolk(c,s,seed): D,F=bol(4); V=D*np.asarray(s,float); V=V+D*(fbm(V*1.2+seed,seed,3)*.07)[:,None]+np.asarray(c,float); N=normals(V,F); q=len(V); p.add("grow",V,F,N,np.stack([np.full(q,(grow.COLUMN["leaf_brown"]+.5)/grow.WIDE),np.full(q,.10)],1),None,np.stack([np.full(q,.6),np.ones(q)],1)); return V,N
    parts=[bolk((.15,0,2.55),(1.25,1.22,1.25),1),bolk((1.15,0,3.05),(.86,.80,1.02),2),bolk((1.0,0,3.85),(.55,.52,.50),3),bolk((.55,.95,1.0),(.42,.40,1.1),4)]
    for (V,N),many in zip(parts,(5200,3400,1500,1900)):
        k=r.integers(0,len(V),many); keep=(V[k][:,0]>.05)&~((V[k][:,0]>1.62)&(V[k][:,2]>2.5)&(V[k][:,2]<3.35)&(np.abs(V[k][:,1])<.5)&(r.random(many)<.75)); q=V[k][keep]; g=N[k][keep]; m=len(q); d=unit(-UP*1.0+g*.30+r.normal(0,.16,(m,3))); p.leaves(q+g*.015,d,g,r.uniform(.26,.52,m),.040,["leaf_brown","needle","leaf_brown"],r.uniform(.6,1,m),unit(g+UP*.3),.6,.1,.2,.08,.62,.4,flutter=.15)
    t=np.linspace(0,1,26); p.tube(np.stack([1.85+.55*np.sin(t*2.6)-.1*t,.10*np.sin(t*3),2.85-2.55*t+.35*np.clip(t-.8,0,1)*5*.6],1),.30*(1-.62*t),14,"grow",paint="leaf_brown",lo=.16,hi=.30)
    for q in (-1,1):
        p.tube(np.stack([1.65+1.75*np.sin(t*2.35),q*(.42+.62*np.sin(t*2.7)),2.55-1.75*np.sin(t*1.75)+1.55*t**2.2],1),.135*(1-t)**.6+.012,12,"bot")
        kei(p,(.92,q*.82,3.2),(.30,.10,.36),840+q,"grow",sub=3,cuts=2,block=1.2,tilt=(q*.35,0,q*.5)); a=np.linspace(-1,1,9); p.tube(np.stack([1.80-.10*a*a+.02,q*(.47+.10*a),3.12-.05*(1-a*a)],1),.018,5,"grow",paint="needle",lo=.0,hi=.02)
    [p.lathe([(.001,.10,.4),(.09,.07,.6),(.10,-.02,.6),(.001,-.05,.4)],"straw",(.98,.95+q*.17,.10),8,[1,0,.2]) for q in (-1,0,1)]
    p.parts["still"]=p.parts.pop("grow")      # its fur does not wave like grass
@model("dier_mol")
def mol(p,i):
    """A mole that looks out of its heap: black velvet, a pink nose, two shovels of hands on the edge. Zero is the top of the heap, it looks along +x."""
    r=p.rng; kw=dict(slot="still"); p.lathe([(.075,-.30,.02),(.098,-.12,.03),(.100,.02,.05),(.090,.11,.07),(.066,.175,.08),(.030,.205,.09),(.001,.212,.09)],"needle",(0,0,0),22,[.10,0,1],**kw)
    p.lathe([(.062,-.02,.06),(.050,.035,.07),(.031,.075,.09),(.017,.100,.12),(.001,.104,.12)],"needle",(.045,0,.115),16,[1,0,.16],**kw); p.lathe([(.001,.016,.55),(.015,.010,.6),(.017,.0,.55),(.010,-.012,.5)],"cherry",(.152,0,.136),12,[1,0,.16],**kw)
    for q in (-1,1):
        p.lathe([(.001,.008,1.),(.0075,.0,1.),(.001,-.006,1.)],"white",(.092,q*.036,.166),8,[1,q*.6,.7],**kw); p.lathe([(.001,.0045,.0),(.0045,.0,.0),(.001,-.004,.0)],"needle",(.0985,q*.0385,.169),8,[1,q*.5,.6],**kw)
        p.lathe([(.001,.022,.6),(.024,.014,.62),(.034,.0,.58),(.026,-.014,.52),(.001,-.018,.5)],"cherry",(.105,q*.078,.012),12,[.55,q*.15,1],**kw)
        for k in range(5): a=(k-2)*.30; p.tube(np.array([[.118,q*.078+np.sin(a)*.018,.016],[.142+.006*np.cos(a*2),q*.078+np.sin(a)*.036,.010],[.158,q*.078+np.sin(a)*.044,-.008]]),[.0075,.006,.002],6,"still",paint="white",lo=.7,hi=.9)
        for k in range(3): p.tube(np.array([[.135,q*.014,.132],[.150,q*(.045+.01*k),.128+.014*(k-1)],[.146,q*(.082+.008*k),.116+.026*(k-1)]]),[.0012,.0010,.0005],4,"still",paint="white",lo=.8,hi=1.)
    # velvet: short hair all over
    n=2600; a=r.uniform(0,6.28,n); z=r.uniform(-.16,.20,n); R=np.interp(z,[-.30,-.12,.02,.11,.175,.205],[.075,.098,.100,.090,.066,.030]); q=np.stack([np.cos(a)*R+z*.10,np.sin(a)*R,z],1); g=unit(np.stack([np.cos(a),np.sin(a),.35+0*a],1)); keep=~((np.cos(a)>.55)&(z>.06)); q=q[keep]; g=g[keep]; m=len(q)
    p.leaves(q-g*.004,unit(g*.55+UP*.8+r.normal(0,.2,(m,3))),g,r.uniform(.014,.024,m),.0045,["needle"],r.uniform(.0,.16,m),g,.7,.1,.2,.05,.7,.3,slot="still",flutter=.0)
