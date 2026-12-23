"""The storey between the grass and the trees (natuur-noord): knee to head high, what makes a country out of a carpet. Read by noord.py, after ijs_noord.py. Flowers and grass 2,000 to 4,500 triangles, shrubs 6,000 to 12,000."""
shrub_=OLD["shrub"]
def scherm(p,c,ax,R,rays,per,names,dot):
    """An umbel: rays from one point, each with a little plate of flowers on it, together a flat dish."""
    r=p.rng; A,B=frame(ax[None]); A=A[0]; B=B[0]; a=np.arange(rays)*2.39996+r.uniform(0,6.28); d=R*np.sqrt((np.arange(rays)+.6)/rays); o=np.cos(a)[:,None]*A+np.sin(a)[:,None]*B; e=c+o*d[:,None]+ax*(R*.62*(1-.22*(d/R)**2))[:,None]
    p.blades_line(np.tile(c,(rays,1)),e,.0034,"stem")
    q=np.repeat(e,per,0)+r.normal(0,dot*.95,(rays*per,3))*[1,1,.35]; n=len(q); p.leaves(q,unit(np.repeat(o,per,0)*.5+way(r,n)),unit(ax+r.normal(0,.25,(n,3))),dot*1.5,dot*1.35,names,np.clip(r.uniform(.75,1.05,n),0,1),np.tile(ax,(n,1)),.6,.05,.05,.55,1.,.5,flutter=.9)
def blades_line(self,a,b,w,paint):
    """Thin straight stalks, one triangle pair each: for what is too fine to be a tube."""
    n=len(a); g=unit(b-a); s=unit(np.cross(g,[.31,.52,.79])); V=np.stack([a-s*w,a+s*w,b+s*w*.6,b-s*w*.6],1).reshape(-1,3); F=(np.array([[0,1,2],[0,2,3]])[None]+np.arange(n)[:,None,None]*4).reshape(-1,3); N=np.repeat(unit(np.cross(s,g)*.4+UP),4,0); col=(grow.COLUMN[paint]+.5)/grow.WIDE
    self.add("grow",V,F,N,np.stack([np.full(n*4,col),np.tile([.35,.35,.7,.7],n)],1),None,np.stack([np.full(n*4,.8),np.tile([.7,.7,.25,.25],n)],1))
grow.Plant.blades_line=blades_line
@model("flowers_fluit_a","flowers_fluit_b")
def fluitenkruid(p,i):
    """Cow parsley, up to his chest: the white mist along every hedge in May. b is thinner and lower, for between the others."""
    r=p.rng; n=(10,6)[i]; q=plek(r,n,.8,3,.32); H=r.uniform(.72,1.22,n)*(1.,.82)[i]; lean=way(r,n)*.10
    for a,h,l in zip(q,H,lean):
        c=bezier(a,a+UP*h*.55,a+UP*h+l,7); p.tube(c,np.linspace(.010,.005,7),4,"grow",paint="stem",lo=.3,hi=.65,sway=.6); scherm(p,c[-1],unit(UP+l*.8),r.uniform(.085,.12),10,6,["white","white","wol"],.0185)
        for t,s in ((.52,1.),(.66,-1.),(.80,.4)):
            b,g=along(c,np.array([t])); o=way(r,1)[0]; e=b[0]+o*h*.20+UP*h*(.93-t)*r.uniform(.8,1.05); w=bezier(b[0],b[0]+o*h*.14+UP*h*.10,e,5); p.tube(w,np.linspace(.006,.0035,5),3,"grow",paint="stem",lo=.4,hi=.7,sway=.7); scherm(p,e,unit(UP+o*.30),r.uniform(.06,.095),7,6,["white","white","wol"],.0170)
        for k in range(4): d=way(r,1)[0]; b=a+UP*h*r.uniform(.03,.34); L=h*r.uniform(.26,.40); feather(p,bezier(b,b+d*L*.5+UP*L*.42,b+d*L+UP*L*r.uniform(-.05,.25),7),["fern","bush2"],L*.42,.30,9,.25,.8,ao0=.45,rib=.004,paint="stem")
@model("grass_hooi_a","grass_hooi_b")
def hooi(p,i):
    """Hay that nobody mowed, up to his hips: ears that move with every breath, red sorrel (a) or purple knapweed (b) in it."""
    r=p.rng; P=patch(r,300,1.05,.5); n=len(P); c=r.uniform(-.8,.8,(5,2)); near=np.exp(-((P[:,None,:2]-c[None])**2).sum(2)/.16).max(1); keep=(near>.25)|(r.random(n)<.3); P=P[keep];near=near[keep];n=len(P); p.blades(P,way(r,n),(.40+.42*near)*r.uniform(.7,1.15,n),r.uniform(.010,.016,n),(["meadow","grass","straw"],["grass","meadow"])[i],r.uniform(.25,.75,n),3)
    k=r.permutation(n)[:74]; H=r.uniform(.78,1.10,len(k)); D=way(r,len(k)); T=P[k]+UP*H[:,None]+D*(H*.20)[:,None]; M=P[k]+UP*(H*.62)[:,None]+D*(H*.05)[:,None]; p.blades_line(P[k],M,.0030,"meadow"); p.blades_line(M,T,.0024,"straw"); m=8; t=np.tile(np.linspace(0,1,m),len(k)); g=np.repeat(unit(T-M),m,0); q=np.repeat(T,m,0)+g*(.15*t-.10)[:,None]; o=way(r,len(q)); p.leaves(q,unit(g+o*(.55-.3*t)[:,None]),o,.052*(1.2-.6*t),.013,["straw","straw","meadow"],1.,None,0,.1,0.,.45,.95,flutter=.95)
    f=(17,13)[i]; q=P[r.permutation(n)[:f]]; H=r.uniform(.58,.95,f); D=way(r,f); T=q+UP*H[:,None]+D*.07
    if i==0: p.blades_line(q,T,.0042,"wijn"); m=24; t=np.tile(np.linspace(0,1,m),f); u=np.repeat(q,m,0)+np.repeat(T-q,m,0)*(.60+.42*t)[:,None]; o=way(r,len(u)); p.leaves(u+o*.012,unit(o+UP*.8),o,.030*(1.25-.7*t),.021,["rood_mos","rood_mos","leaf_red"],1.,None,0,.1,.1,.3,.85,flutter=.9)
    else:
        steel(p,q,T,.0048); p.lathe([(.001,-.022,.2),(.013,-.014,.3),(.014,0,.35),(.008,.008,.3)],"cocoa",T[0],6); m=16; a=np.tile(np.arange(m)*6.2832/m,f); up=(np.arange(m)%2)*.55; o=np.stack([np.cos(a),np.sin(a),np.tile(.35+up,f)],1); p.leaves(np.repeat(T,m,0),unit(o),np.tile(UP,(len(o),1)),.034,.011,["heath","tulip_violet","heath"],1.,unit(o+UP),.5,.12,-.05,.45,.98,.72,flutter=.7)
@model("flowers_wilgenroos_a","flowers_wilgenroos_b")
def wilgenroos(p,i):
    """Fireweed: pink torches as high as he is, wherever a tree fell or snow lay long; the lowest flowers open first."""
    r=p.rng; n=(13,8)[i]; q=plek(r,n,.8,3,.27); H=r.uniform(.85,1.42,n)*(1.,.8)[i]; B=[];X=[];S=[];U=[]
    for a,h in zip(q,H):
        l=way(r,1)[0]*.08; c=bezier(a,a+UP*h*.6,a+UP*h+l,8); p.tube(c,np.linspace(.0085,.0025,8),4,"grow",paint="wijn",lo=.15,hi=.5,sway=.65); m=int(34*h); t=np.linspace(.07,.62,m); u,g=along(c,t); w=np.arange(m)*2.39996; o=np.stack([np.cos(w),np.sin(w),0*w],1); L=.145*np.sin(np.clip(.25+t*1.1,0,1)*np.pi*.80)+.03; p.leaves(u,unit(o+UP*.42),unit(UP-o*.35),L,.023,["wijn","bush2","willow"],np.clip(.45+t,0,1),unit(o*.4+UP),.6,.12,.28,.3,.85,.45,flutter=.8)
        k=int(26*h); t=np.linspace(.60,.99,k); u,g=along(c,t); w=np.arange(k)*2.39996; o=np.stack([np.cos(w),np.sin(w),0*w],1); s=np.linspace(1.,0.,k); B.append(u+o*(.022*s+.004)[:,None]);X.append(unit(o+UP*(.12+.7*(1-s))[:,None]));S.append(s)
    B=np.concatenate(B);X=np.concatenate(X);S=np.concatenate(S); o=S>.30; A,C=frame(X[o]); Q=B[o]; f=.6+.4*S[o]
    for k in range(4): a=k*1.5708+.785; d=np.cos(a)*A+np.sin(a)*C; p.leaves(Q+d*.002,unit(d+X[o]*.30),X[o],.031*f,.026*f,["tulip_pink","rhodo","rhodo"],1.,unit(X[o]+UP*.4),.5,.10,-.05,.45,.98,.62,flutter=.7)
    b=~o; m=int(b.sum()); p.leaves(B[b],unit(X[b]+UP*.5),way(r,m),.030*(.5+S[b]),.012,["hibis","rhodo"],1.,None,0,.1,.0,.2,.6,flutter=.7)
@model("grass_pol_a","grass_pol_b")
def pol(p,i):
    """The tall tussock of the steppe: a fountain higher than he is, with pale plumes that catch the light. b is an old low one."""
    r=p.rng; n=(420,260)[i]; H=(1.05,.62)[i]; o=way(r,n); d=np.sqrt(r.random(n))*(.17,.15)[i]; p.blades(o*d[:,None]-UP*.04,unit(o+way(r,n)*.35),H*r.uniform(.55,1.12,n)*(1.1-.9*d),r.uniform(.007,.011,n),(["dune","meadow","straw"],["straw","dune","thatch"])[i],r.uniform(.35,1.05,n),4,lo=.15,hi=.95)
    k=(46,15)[i]; o=way(r,k); s=o*r.uniform(0,.13,k)[:,None]; h=(1.62,.95)[i]*r.uniform(.78,1.08,k); lean=r.uniform(.10,.46,k)*(1.,.7)[i]; E=[];G=[];Z=[]
    for a,b,w,z in zip(s,o,lean,h): c=bezier(a,a+UP*z*.72+b*w*.12,a+UP*z+b*w,8); p.tube(c,np.linspace(.0042,.0016,8),3,"grow",paint="straw",lo=.35,hi=.8,sway=.85); m=20; t=np.linspace(0,1,m); u,g=along(c,.80+.20*t); E.append(u);G.append(g);Z.append(t)
    E,G,Z=map(np.concatenate,(E,G,Z)); m=len(E); o=way(r,m); p.leaves(E,unit(G+o*(.42*(1-.6*Z))[:,None]),o,.088*(1.15-.6*Z),.017,["veer","veer","straw"],1.,unit(UP+o*.4),.4,.1,.18,.45,1.,.45,flutter=1.)
@model("bush_alsem_a","bush_alsem_b")
def alsem(p,i):
    """Sagebrush: a grey twisted foot and a cloud of silver, with the stalks of last year above it."""
    r=p.rng; H,R=((.88,.62),(.55,.50))[i]; out=[]
    for k in range((9,7)[i]): a=k*2.4; o=np.array([np.cos(a),np.sin(a),0]); grow_limb(p,o*.05-UP*.06,o*(.9,1.2)[i]+UP*.95,H*.72*r.uniform(.8,1.15),.024,2,out,"bark_dood",(4,6),.30,.65,.55,.8,5,.004)
    P,G,_=twigpoints(out,.036); n=len(P)*4; Q=np.repeat(P,4,0)+r.normal(0,.026,(n,3)); ao,soft=shade_in(Q,.42); p.leaves(Q,unit(np.repeat(G,4,0)*.7+way(r,n)*.8+UP*.35),unit(UP+r.normal(0,.4,(n,3))),r.uniform(.040,.066,n),.017,["willow","baard","wol","baard"],ao,soft,.6,.12,.06,.10,.72,slot="foliage",flutter=.8)
    k=r.permutation(len(out))[:(30,16)[i]]; a=np.array([out[j][0][-1] for j in k]); b=a+UP*r.uniform(.16,.34,len(k))[:,None]+way(r,len(k))*.05; m=9; t=np.tile(np.linspace(0,1,m),len(k)); u=np.repeat(a,m,0)+np.repeat(b-a,m,0)*t[:,None]; o=way(r,len(u)); p.leaves(u,unit(o+UP*1.1),o,.034*(1.2-.5*t),.012,["straw","dune","willow"],1.,None,0,.1,.0,.4,.95,slot="foliage",flutter=.9)
@model("bush_roos_a","bush_roos_b")
def hondsroos(p,i):
    """Dog rose: canes that arch over each other to the ground, pale pink flowers all along them. A hedge when a few stand together."""
    r=p.rng; H,R,n=((1.75,1.30,34),(1.15,.95,22))[i]; P=[];G=[];F=[]
    for k in range(n):
        a=k*2.39996+r.uniform(-.3,.3); o=np.array([np.cos(a),np.sin(a),0]); low=k%5>2; s=o*r.uniform(.02,.52)*R-UP*.05; h=H*(r.uniform(.22,.48) if low else r.uniform(.62,1.05)); L=R*(r.uniform(.8,1.15) if low else r.uniform(.60,1.10)); e=o*L+UP*h*r.uniform(.05,.62); c=bezier(s,s*.4+o*L*.38+UP*h*1.75,e,12); p.tube(c,np.linspace(.013,.004,12),4,"bark_oak",sway=.3); u,g=along(c,np.linspace(.05,1.,22)); P.append(u);G.append(g)
        for b in range(8): v=.08+.90*(b+.5)/8; w,gg=along(c,np.array([v])); d=unit(gg[0]*.35+way(r,1)[0]+UP*r.uniform(-.1,.6)); l=r.uniform(.18,.40); x=bezier(w[0],w[0]+d*l*.5+UP*.04,w[0]+d*l-UP*.03,5); p.tube(x,np.linspace(.005,.002,5),3,"bark_oak",sway=.5); u,g=along(x,np.linspace(.2,1.,6)); P.append(u);G.append(g); F.append(x[-1])
    P=np.concatenate(P);G=np.concatenate(G); P[:,2]=np.maximum(P[:,2],.03); m=5; n=len(P)*m; Q=np.repeat(P,m,0)+r.normal(0,.048,(n,3)); ao,soft=shade_in(Q,.34); p.leaves(Q,unit(np.repeat(G,m,0)*.4+way(r,n)+UP*.15),unit(UP+soft*.6+r.normal(0,.35,(n,3))),r.uniform(.046,.070,n),.036,["bush","oak","bush2"],ao,soft,.65,.16,.12,.28,.82,slot="foliage",flutter=.7)
    F=np.array(F); mid=np.array([0,0,H*.35]); O=unit(F-mid+UP*.2); k=np.where(F[:,2]>H*.18)[0]; k=k[r.random(len(k))<.80]; q=np.repeat(F[k],1,0)+O[k]*.05; X=unit(O[k]+UP*.35+r.normal(0,.2,(len(k),3))); A,B=frame(X); ph=r.uniform(0,6.28,len(k))
    for j in range(5): a=ph+j*1.2566; d=np.cos(a)[:,None]*A+np.sin(a)[:,None]*B; p.leaves(q+d*.006,unit(d+X*.28),X,.048,.050,["blossom","blossom","pink","white"],1.,unit(X+UP*.3),.5,.10,-.05,.45,1.,.68,slot="foliage",flutter=.5,detail=True)
    p.leaves(q+X*.010,X,way(r,len(k)),.020,.022,"yellow",1.,X,.5,slot="foliage",flutter=.3)
@model("bush_azalea_a","bush_azalea_b","bush_azalea_c")
def azalea(p,i):
    """Azaleas: cushions that are more flower than leaf, pink, white and deep red, round as if somebody had clipped them; nobody did."""
    tone=(["cherry","pink","cherry"],["blossom","white","blossom"],["rhodo","hibis","rhodo"])[i]; shrub_(p,(1.05,.85,.70)[i],(1.05,.85,.66)[i],["holly","bush","bush2"],(.060,.030),(11,9,8)[i],1.05,extra=tone,share=.82,big=.056,per=7)
@model("bush_kerrie_a","bush_kerrie_b")
def kerrie(p,i):
    """Forsythia: a fountain of yellow on bare green canes, the first to flower."""
    r=p.rng; H,R,n=((1.9,1.35,34),(1.2,.9,22))[i]; P=[];G=[]
    for k in range(n):
        a=k*2.39996+r.uniform(-.3,.3); o=np.array([np.cos(a),np.sin(a),0]); low=k%4==3; s=o*r.uniform(.02,.46)*R-UP*.05; h=H*(r.uniform(.25,.50) if low else r.uniform(.62,1.06)); L=R*(r.uniform(.85,1.15) if low else r.uniform(.40,1.08)); c=bezier(s,s*.7+o*L*r.uniform(.15,.42)+UP*h*1.55,o*L+way(r,1)[0]*.16*R+UP*h*r.uniform(.16,.80),14); p.tube(c,np.linspace(.011,.003,14),4,"bark_smooth",sway=.45); u,g=along(c,np.linspace(.10,1.,32)); P.append(u);G.append(g)
        for v in (.32,.52,.70): w,gg=along(c,np.array([v])); d=unit(gg[0]*.8+way(r,1)[0]*.8+UP*.15); l=r.uniform(.18,.38)*R; x=bezier(w[0],w[0]+d*l*.5+UP*.05,w[0]+d*l-UP*.05,6); p.tube(x,np.linspace(.004,.002,6),3,"bark_smooth",sway=.6); u,g=along(x,np.linspace(.15,1.,9)); P.append(u);G.append(g)
    P=np.concatenate(P);G=np.concatenate(G); m=len(P); ao,soft=shade_in(P,.55); X=unit(way(r,m)+UP*.15-G*.1); A,B=frame(X); q=P+X*.012
    for j in range(4): a=j*1.5708; d=np.cos(a)*A+np.sin(a)*B; p.leaves(q,unit(d+X*.55),X,.044,.020,["yellow","sun","tulip_yellow"],np.clip(ao+.15,0,1),unit(soft+X*.5),.5,.12,.05,.5,1.,.5,slot="foliage",flutter=.5)
    k=r.permutation(m)[:m//3]; p.leaves(P[k],unit(G[k]*.7+way(r,len(k))),soft[k],.060,.024,["lime","birch"],ao[k],soft[k],.6,.12,.1,.4,.9,slot="foliage",flutter=.7)
@model("bush_sneeuw_a","bush_sneeuw_b")
def sneeuwstruik(p,i):
    """A willow the snow half buried: red twigs, and a white cushion that bent them down."""
    r=p.rng; out=[]; H=(1.05,.70)[i]
    for k in range((15,10)[i]): a=k*2.4+r.uniform(-.3,.3); o=np.array([np.cos(a),np.sin(a),0]); grow_limb(p,o*r.uniform(.05,.30)-UP*.08,o*r.uniform(.75,1.7)+UP*.95,H*r.uniform(.7,1.1),.012,2,out,"bark_sakura",(3,5),-.28,.5,.55,.9,5,.0035)
    R=(1.05,.78)[i]; m=26; rings=9; a=np.linspace(0,2*np.pi,m+1); G=np.zeros((rings,m+1,3)); h0=r.uniform(0,6.28,3)
    for j in range(rings): u=j/(rings-1); w=R*u*(1+.16*np.sin(a*2+h0[0])+.09*np.sin(a*3+h0[1])+.05*np.sin(a*5+h0[2])); G[j]=np.stack([np.cos(a)*w*1.25,np.sin(a)*w,(.27,.20)[i]*np.cos(u*np.pi/2)**1.4*(1+.12*np.sin(a*3+u*4))-.10*u**3],1)
    sneeuw(p,G,1.,closed=True)
    for c,g in out:      # a long white cushion on the upper side of every branch that is not too steep
        lie=1-abs(unit(c[-1]-c[0])[2])
        if lie<.30 or r.random()<.25: continue
        f=r.uniform(.05,.20); q,gg=along(c,np.linspace(f,min(1.,f+r.uniform(.6,.9)),9)); w=r.uniform(.010,.019)*np.sin(np.linspace(.12,np.pi-.10,9))**.45*r.uniform(.75,1.2,9)+.001; p.tube(q+UP*w[:,None]*.85,w,6,"grow",paint="wol",lo=.82,hi=.97)
@model("stone_sneeuw_a","stone_sneeuw_b","stone_sneeuw_c")
def sneeuwkei(p,i):
    """Boulders with a cap of snow, as thick as a cushion and leaning to the side where the wind does not come."""
    r=np.random.default_rng(1300+i)
    for k,(x,y,s) in enumerate((((0,0,1.15),),((0,0,.72),(1.05,.35,.46),(-.50,.90,.34)),((0,0,.42),(.62,.20,.27),(-.30,.52,.22),(.20,-.58,.19)))[i]):
        V=kei(p,(x,y,s*.46),(s,s*.84,s*.70),1310+k+10*i,cuts=6,rough=.07,sub=4 if k<1 else 3,tilt=(r.normal(0,.10),r.normal(0,.10),r.uniform(0,6.28)),block=1.1); D=V-[x,y,0]; m=30; rings=9; a=np.linspace(0,2*np.pi,m+1); G=np.zeros((rings,m+1,3))
        ang=np.arctan2(D[:,1],D[:,0]); rad=np.hypot(D[:,0],D[:,1]); rim=np.array([rad[np.abs((ang-b+np.pi)%(2*np.pi)-np.pi)<.22].max() for b in a]); rim=(rim+np.roll(rim[:-1],1)[np.r_[0:m,0]]+np.roll(rim[:-1],-1)[np.r_[0:m,0]])/3; edge=.80+.09*np.sin(a*2+k)+.05*np.sin(a*5+i)
        for j in range(rings):
            u=j/(rings-1); R=rim*edge*np.sin(u*np.pi/2)**.8; X=np.cos(a)*R; Y=np.sin(a)*R; top=np.array([np.percentile(z,82) if len(z:=D[((D[:,0]-g)**2+(D[:,1]-h)**2<(.15*s)**2)&(D[:,2]>0),2]) else 0. for g,h in zip(X,Y)]); G[j]=np.stack([x+X,y+Y,top+s*(.19*(1-u**2.6)**.62-.075*u**6)],1)
        for t in range(2): G[1:-1,:,2]=(G[1:-1,:,2]*2+G[:-2,:,2]+G[2:,:,2])/4; G[1:,:-1,2]=(G[1:,:-1,2]*2+np.roll(G[1:,:-1,2],1,1)+np.roll(G[1:,:-1,2],-1,1))/4; G[:,-1]=G[:,0]
        G[0,:,2]=G[0,:-1,2].mean(); sneeuw(p,G,1.,closed=True)
