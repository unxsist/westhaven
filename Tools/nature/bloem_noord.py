"""Flowers that belong to one country only (natuur-noord). Read by noord.py, after meer_noord.py. Each a patch of a metre or two, 1,000 to 3,000 triangles."""
def plek(r,n,wide=.9,c=5,near=.22):
    """n feet in c loose groups."""
    m=r.uniform(-wide*.8,wide*.8,(c,2)); q=np.where(r.random((n,1))<.7,m[r.integers(0,c,n)]+r.normal(0,near,(n,2)),r.uniform(-wide,wide,(n,2))); return np.concatenate([q,np.full((n,1),-.03)],1)
def kelk(p,B,X,names,petals,L,W,open_,lo=.35,hi=.95,drop=-.1,detail=False,tone=.3,phase=0.):
    """A cup of so many petals at every point B, looking along X; open_ 0 = closed, 1 = flat."""
    r=p.rng; A,C=frame(X); ph=r.uniform(0,6.28,len(B))+phase
    for k in range(petals): a=ph+k*6.2832/petals; d=np.cos(a)[:,None]*A+np.sin(a)[:,None]*C; p.leaves(B+d*W*.18,unit(X*(1-open_)+d*(.25+open_)),unit(X*(.4+open_)-d*(1-open_)),L*r.uniform(.9,1.08,len(B)),W,names,1.,unit(X*.6+d*.5+UP*.4),.5,.16,drop,lo,hi,.55,flutter=.5,detail=detail,tone=tone)
def steel(p,q,T,r0=.004,paint="stem"):
    r=p.rng
    for a,b in zip(q,T): p.tube(np.stack([a,(a+b)/2+r.normal(0,.012,3),b]),[r0,r0*.85,r0*.7],3,"grow",paint=paint,lo=.3,hi=.6,sway=.7)
@model("flowers_vinger_a","flowers_vinger_b")
def vingerhoed(p,i):
    """Foxglove: spires as high as he is, hung with bells on one side. Where a tree fell and the light came in."""
    r=p.rng; n=(13,7)[i]; q=plek(r,n,.8,3,.25); H=r.uniform(.75,1.35,n); lean=way(r,n)*.06; B=[];X=[];S=[]
    for a,h,l in zip(q,H,lean):
        c=bezier(a,a+UP*h*.6,a+UP*h+l*2,7); p.tube(c,np.linspace(.009,.003,7),4,"grow",paint="stem",lo=.35,hi=.65,sway=.6); k=int(20*h); u,g=along(c,np.linspace(.42,.97,k)); s=np.linspace(1.,.35,k); f=r.uniform(0,6.28); w=f+r.normal(0,.75,k); o=np.stack([np.cos(w),np.sin(w),0*w],1); B.append(u+o*.012);X.append(unit(o*.8-UP*(.75*s-.1)[:,None]));S.append(s)
        m=9; w=np.arange(m)*2.4; o=np.stack([np.cos(w),np.sin(w),0*w],1); p.leaves(a+UP*.04+o*.02,unit(o+UP*.35),np.tile(UP,(m,1)),r.uniform(.16,.27,m),.085,["bush2","lime","bush"],r.uniform(.6,1.,m),np.tile(UP,(m,1)),.6,.15,.3,.3,.8,.5,flutter=.4)
    B=np.concatenate(B);X=np.concatenate(X);S=np.concatenate(S); A,C=frame(X)
    for k in range(4): a=k*1.5708; d=np.cos(a)*A+np.sin(a)*C; p.leaves(B+d*(.010*S)[:,None],unit(X+d*.16),d,.056*S,.036*S,(["heath","tulip_pink","tulip_violet"],["heath","tulip_pink","white"])[i],1.,unit(d+UP*.3),.45,.1,-.30,.35,.95,.62,flutter=.6)
@model("flowers_tulp_a","flowers_tulp_b")
def tulp(p,i):
    """Wild tulips: small, bright, wide open to the sun, for two weeks in the grass of the steppe."""
    r=p.rng; n=(34,20)[i]; q=plek(r,n,1.,4,.24); H=r.uniform(.15,.27,n); T=q+UP*H[:,None]+way(r,n)*.02; steel(p,q,T,.0045); X=unit(UP+way(r,n)*.22); kelk(p,T,X,(["tulip_red","tulip_red","tulip_orange"],["tulip_yellow","tulip_red","tulip_yellow"])[i],6,.066,.046,.34)
    k=np.repeat(q,3,0); m=len(k); p.leaves(k,unit(way(r,m)+UP*.45),np.tile(UP,(m,1)),r.uniform(.13,.21,m),.026,"tulip_leaf",r.uniform(.6,1.,m),np.tile(UP,(m,1)),.6,.22,.45,.35,.85,.45,flutter=.4)
@model("flowers_poolpapaver_a","flowers_poolpapaver_b")
def poolpapaver(p,i):
    """Arctic poppies: yellow cups on stems like threads, that turn with the sun."""
    r=p.rng; n=(30,18)[i]; q=plek(r,n,.9,4,.2); H=r.uniform(.14,.25,n); T=q+UP*H[:,None]+way(r,n)*.03; steel(p,q,T,.0028,"toendra"); X=unit(UP+np.array([.35,.25,0])+r.normal(0,.12,(n,3))); kelk(p,T,X,["yellow","tulip_yellow","yellow","white"],4,.044,.052,.62)
    m=150; b=q[r.integers(0,n,m)]+r.normal(0,.035,(m,3))*[1,1,0]; p.leaves(b,unit(way(r,m)+UP*.6),np.tile(UP,(m,1)),r.uniform(.04,.07,m),.018,["toendra","mos","rood_mos"],r.uniform(.5,1.,m),np.tile(UP,(m,1)),.7,.1,.2,.3,.85,.6,flutter=.3)
@model("flowers_steenbreek_a","flowers_steenbreek_b")
def steenbreek(p,i):
    """Cushions of saxifrage, pressed against the stones: more flower than leaf."""
    r=p.rng
    for x,y,s in (((-.45,-.3,.40),(.5,.1,.32),(-.05,.55,.27),(.2,-.65,.2)) if i==0 else ((0,0,.36),(.6,-.35,.24))):
        p.lathe([(s*1.02,-.03,.25),(s*.97,s*.06,.3),(s*.72,s*.22,.4),(s*.38,s*.31,.5),(0,s*.335,.55)],"mos",(x,y,-.03),14,unit(UP+r.normal(0,.05,3)),wob=.06)
        n=int(900*s*s*3.4); u=np.sqrt(r.random(n)); a=r.uniform(0,6.28,n); O=unit(np.stack([np.cos(a)*u,np.sin(a)*u,.75+0*u],1)); Q=np.array([x,y,-.02])+np.stack([np.cos(a)*u*s,np.sin(a)*u*s,s*.36*(1-u**2)**.6],1); p.leaves(Q,unit(O*.8+r.normal(0,.5,(n,3))),O,.030,.018,["mos","bush2","mos"],.7,O,.8,.1,.1,.2,.8,.5,flutter=.03)
        k=r.permutation(n)[:int(n*.34)]; kelk(p,Q[k]+O[k]*.010,unit(O[k]+r.normal(0,.2,(len(k),3))),["heath","tulip_pink","tulip_violet"],5,.017,.013,.8,.45,1.)
@model("flowers_iris_a","flowers_iris_b")
def iris(p,i):
    """Yellow and blue irises with their feet in the water, among leaves like swords."""
    r=p.rng; n=(15,9)[i]; q=plek(r,n,.7,3,.2); m=n*9; b=np.repeat(q,9,0)+r.normal(0,.03,(m,3))*[1,1,0]; p.blades(b,way(r,m),r.uniform(.45,.85,m),r.uniform(.018,.028,m),["bush2","tulip_leaf","reed"],r.uniform(.15,.5,m),3,lo=.25,hi=.8); H=r.uniform(.62,.92,n); T=q+UP*H[:,None]+way(r,n)*.05; steel(p,q,T,.006); tone=(["yellow","sun","yellow"],["hyacint","lilac","hyacint"])[i]; X=np.tile(UP,(n,1)); ph=r.uniform(0,6.28,n)
    for k in range(3):
        a=ph+k*2.0944; d=np.stack([np.cos(a),np.sin(a),0*a],1); p.leaves(T,unit(d+UP*.35),np.tile(UP,(n,1)),.105,.062,tone,1.,unit(d*.4+UP),.5,-.12,.75,.45,.95,.68,flutter=.7,detail=True); a=a+1.047; d=np.stack([np.cos(a),np.sin(a),0*a],1); p.leaves(T,unit(UP+d*.22),d,.080,.034,tone,1.,unit(d+UP*.6),.5,.12,-.15,.5,1.,.6,flutter=.7)
@model("flowers_drieblad_a","flowers_drieblad_b")
def drieblad(p,i):
    """Trillium: three leaves, three white petals, everywhere the same number, under the giants."""
    r=p.rng; n=(26,15)[i]; q=plek(r,n,.95,4,.26); H=r.uniform(.17,.27,n); T=q+UP*H[:,None]; steel(p,q,T,.005); ph=r.uniform(0,6.28,n); up=np.tile(UP,(n,1))
    for k in range(3):
        a=ph+k*2.0944; d=np.stack([np.cos(a),np.sin(a),0*a],1); p.leaves(T,unit(d+UP*.12),up,r.uniform(.115,.15,n),.105,["salal","bush2","lime"],r.uniform(.7,1.,n),up,.5,.10,.18,.3,.8,.45,flutter=.4,detail=True); a=a+1.047; d=np.stack([np.cos(a),np.sin(a),0*a],1); p.leaves(T+UP*.035,unit(d+UP*.45),up,.074,.052,["white","white","white","pink"],1.,unit(up+d*.3),.4,.14,.10,.55,1.,.5,flutter=.4,detail=True)
    p.leaves(T+UP*.04,up,way(r,n),.022,.018,"yellow",1.,up,.5)
@model("grass_paardestaart_a","grass_paardestaart_b")
def paardestaart(p,i):
    """Horsetail: green plumes in storeys, older than the dinosaurs, in the wet ground along the streams."""
    r=p.rng; n=(20,12)[i]; q=plek(r,n,.95,4,.28); H=r.uniform(.42,.80,n)
    for a,h in zip(q,H):
        t=a+UP*h+way(r,1)[0]*.05; p.tube(np.stack([a,(a+t)/2,t]),[.006,.005,.002],4,"grow",paint="stem",lo=.45,hi=.8,sway=.6); k=int(h*15); z=np.linspace(.20,.96,k); m=9; w=np.tile(np.arange(m)*6.2832/m,k)+np.repeat(r.uniform(0,.7,k),m); o=np.stack([np.cos(w),np.sin(w),0*w],1); s=np.repeat(np.sin(np.clip(1.12-z,0,1)*np.pi*.62)*.15*h/.6,m); p.blades(np.repeat(a+(t-a)*z[:,None],m,0),o,s*1.15,.0065,["reus_jong","lime","reus_jong"],1.6,2,lo=.35,hi=.9,flutter=.7)
@model("flowers_krokus_a","flowers_krokus_b")
def krokus(p,i):
    """Crocuses that come up through the snow."""
    r=p.rng; n=(32,18)[i]; q=plek(r,n,.8,4,.17); H=r.uniform(.07,.12,n); T=q+UP*(H+.01)[:,None]; steel(p,q,T,.005,"white"); X=unit(UP+way(r,n)*.15); kelk(p,T-UP*.01,X,(["lilac","hyacint","lilac"],["lilac","white","tulip_yellow"])[i],6,.070,.034,.16,.4,1.); p.leaves(T,X,way(r,n),.045,.012,"tulip_orange",1.,X,.4); k=np.repeat(q,4,0); m=len(k); p.blades(k+r.normal(0,.01,(m,3))*[1,1,0],way(r,m),r.uniform(.07,.12,m),.006,"tulip_leaf",.6,2)
