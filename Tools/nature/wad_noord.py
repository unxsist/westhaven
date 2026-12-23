"""What stands on the mud flats besides mussels and worm casts (natuur-noord). Read by noord.py, after bloem_noord.py."""
@model("wad_prik_a","wad_prik_b")
def prik(p,i):
    """A birch branch stuck in the mud beside the fairway, its brush of twigs up, as skippers on the Wadden have done for four hundred years. i=1: an older one, crooked and with weed round its foot."""
    r=p.rng; H=(4.4,3.7)[i]; lean=(.10,.34)[i]; t=np.linspace(0,1,9); c=np.stack([lean*t**1.4*H*.5,.06*np.sin(t*5+i),-.7+(H+.7)*t],1); p.tube(c,np.linspace((.050,.055)[i],.014,9),7,"bark_birch")
    n=(26,17)[i]; f=np.sort(r.uniform(.58,1.,n)); q,g=along(c,f); a=np.arange(n)*2.4+r.normal(0,.3,n)
    for b,d,w,k in zip(q,g,a,f):
        o=np.array([np.cos(w),np.sin(w),0]); L=r.uniform(.45,.95)*(1.35-.6*k); e=b+o*L*.42+UP*L*.85; m=bezier(b,b+o*L*.28+UP*L*.3,e,5); p.tube(m,np.linspace(.011,.004,5),4,"bark_birch"); u,h=along(m,np.array([.45,.65,.82]))
        for x,y in zip(u,h): z=unit(way(r,1)[0]*.6+UP); p.tube(np.stack([x,x+z*.10+[.01,0,0],x+z*r.uniform(.16,.30)]),[.0045,.0035,.002],3,"bark_birch")
    if i: m=90; q=np.stack([lean*.1+r.normal(0,.05,m),r.normal(0,.05,m),r.uniform(-.05,.42,m)],1); p.leaves(q,unit(way(r,m)-UP*.9),way(r,m)+UP*.2,r.uniform(.10,.22,m),.018,["kelp","mos"],r.uniform(.5,1.,m),way(r,m),.6,.15,.3,.2,.8,.5,flutter=.2)
@model("flowers_zeekraal_a","flowers_zeekraal_b")
def zeekraal(p,i):
    """Glasswort: little candlesticks of glass, green in summer and crimson in autumn, always the first that dares to grow on bare mud."""
    r=p.rng; n=(120,70)[i]; q=np.concatenate([litter(r,n,1.05)[:,:2],np.full((n,1),-.015)],1); H=r.uniform(.07,.17,n); names=(["salal","wijn","rood_mos","kelp"],["rood_mos","dwerg","kelp"])[i]
    # Every stem a string of beads: thick at each joint, narrow between. Side shoots stand up close along it, in pairs, each pair a quarter turn on.
    bead=np.array([1.,.62,1.,.60,.94,.52,.55,.08]); at=np.array([0,.26,.30,.52,.56,.80,.90,1.])
    for b,h in zip(q,H):
        c=names[int(r.integers(len(names)))]; lean=way(r,1)[0]*r.uniform(0,.22); top=b+UP*h+lean*h; k=r.uniform(0,3.14); p.tube(b+(top-b)*at[:,None],.0044*bead,5,"grow",paint=c,lo=.18,hi=.72,sway=.25)
        for f in (.16,.34,.52,.70):
            k+=1.57; o=np.array([np.cos(k),np.sin(k),0])
            for s in (-1,1): w=b+(top-b)*(f+r.uniform(-.03,.03)); L=h*(.60-.55*f)*r.uniform(.75,1.15); d=unit(o*s*.42+UP); e=np.array([w,w+o*s*.012+UP*L*.25,w+o*s*.012+d*L*.65,w+o*s*.012+d*L]); p.tube(e,[.0026,.0036,.0033,.0008],4,"grow",paint=c,lo=.25,hi=.85,sway=.3)
@model("flowers_lamsoor_a","flowers_lamsoor_b")
def lamsoor(p,i):
    """Sea lavender: a violet haze over the highest mud in high summer; broad leaves flat on the ground."""
    r=p.rng; n=(26,15)[i]; q=np.concatenate([litter(r,n,.95)[:,:2],np.full((n,1),-.02)],1); T=[];D=[]
    k=np.repeat(q,6,0); m=len(k); p.leaves(k,unit(way(r,m)+UP*.35),np.tile(UP,(m,1)),r.uniform(.09,.17,m),.036,["bush2","meadow","lavendel_leaf" if "lavendel_leaf" in grow.COLUMN else "bush2"],r.uniform(.6,1.,m),np.tile(UP,(m,1)),.6,.15,.3,.3,.8,.5,flutter=.2)
    for a in q:
        for s in range(3):
            h=r.uniform(.18,.34); o=way(r,1)[0]; e=a+UP*h+o*h*.45; c=bezier(a,a+UP*h*.6,e,4); p.tube(c,[.0032,.0027,.0021,.0014],3,"grow",paint="stem",lo=.35,hi=.7,sway=.7); u,g=along(c,np.linspace(.55,1.,9)); w=way(r,9)*.028; T.append(u+w+UP*r.uniform(0,.02,(9,1))); D.append(unit(w+UP*.05))
    T=np.concatenate(T);D=np.concatenate(D); T=np.repeat(T,4,0)+r.normal(0,.009,(len(T)*4,3)); D=unit(np.repeat(D,4,0)+r.normal(0,.5,(len(T),3))); p.leaves(T,D,unit(D+UP),.020,.017,["lavendel","tulip_violet","heath"],r.uniform(.7,1.,len(T)),unit(D+UP*.6),.5,.1,.1,.45,1.,.6,flutter=.7)
@model("grass_slijk_a","grass_slijk_b")
def slijkgras(p,i):
    """Cordgrass: stiff green tussocks that catch the silt, round as a cushion, often with an open heart."""
    r=p.rng
    for x,y,R in (((-.5,-.3,.55),(.65,.35,.42),(-.1,.85,.30)) if i==0 else ((0,0,.48),)):
        n=int(560*R); a=r.uniform(0,6.28,n); d=R*np.sqrt(r.uniform(.12,1.,n)); o=np.stack([np.cos(a),np.sin(a),0*a],1); b=np.array([x,y,-.03])+o*d[:,None]; p.blades(b,unit(o*.8+way(r,n)*.6),r.uniform(.30,.62,n)*(1.1-.35*d/R),r.uniform(.009,.015,n),["bush2","meadow","lime","straw"],r.uniform(.5,1.,n),2,lo=.15,hi=.95)
def halve(p,q,up,way_,R,paint,ribs=9,deep=.42,shade=.6):
    """Half a cockle: a ribbed bowl, round at the edge, with its beak at the hinge."""
    up=unit(up); f=unit(way_-up*(way_@up)); s=np.cross(up,f); m=ribs*2+1; a=np.linspace(-1.35,1.35,m); V=[];N=[];A=[]; col,_=p.paint(paint,1,.5,.5)
    for t in (0.,.28,.58,.84,1.):
        for j,b in enumerate(a): rib=.035*(1 if j%2 else -1)*t; g=t*R*2.*(np.cos(b)*.12+.88)*(1-.05*abs(b)); V.append(q+f*(np.cos(b)*g*.50-R*.45)+s*np.sin(b)*g*.56+up*R*(deep*np.sin(np.pi*min(.94,t*.80+.10))+rib)); N.append(unit(up*(.55+.5*(1-t))+(f*np.cos(b)+s*np.sin(b))*t*.8)); A.append([col[0],np.clip(shade+.22*(1 if j%2 else -1)*t+.10*np.sin(t*14),.02,.98)])
    F=[]
    for k in range(4):
        for j in range(m-1): c=k*m+j; F+=[[c,c+m,c+1],[c+1,c+m,c+m+1]]
    p.add("grow",np.array(V),F,np.array(N),np.array(A),None,np.tile([.95,1.],(len(V),1)))
def mesheft(p,q,d,L,paint="cattail"):
    """A razor shell: long, thin, a little bent, half of it."""
    d=unit(d); s=np.cross(UP,d); t=np.linspace(0,1,7); V=[];N=[];A=[]; col,_=p.paint(paint,1,.5,.5)
    for u in t:
        for w,h in ((-1,.0),(-.55,.62),(0,.85),(.55,.62),(1,.0)): V.append(q+d*L*(u-.5)+s*(w*.0105+.05*L*np.sin(u*np.pi))+UP*h*.009); N.append(unit(UP+s*w*.9)); A.append([col[0],np.clip(.42+.25*np.sin(u*17)*.5+.3*abs(w),.02,.98)])
    F=[]
    for k in range(6):
        for j in range(4): c=k*5+j; F+=[[c,c+5,c+1],[c+1,c+5,c+6]]
    p.add("grow",np.array(V),F,np.array(N),np.array(A),None,np.tile([.95,1.],(len(V),1)))
def wier(p,q,o,L,names=("kelp","kelp","kelp","cattail")):
    """A strand of bladderwrack as the water laid it down: it forks, and has its bladders in pairs."""
    r=p.rng; c=bezier(q,q+o*L*.5+way(r,1)[0]*L*.22,q+o*L+way(r,1)[0]*L*.2,7); c[:,2]=q[2]+.012+.018*np.abs(np.sin(np.arange(7)*1.3+r.uniform(0,3))); u,g=along(c,np.linspace(.02,.95,8)); n=len(u); S=np.cross(UP,g)
    p.leaves(u,g,np.tile(UP,(n,1)),L*.17,.020,list(names),.85,np.tile(UP,(n,1)),.6,.1,.1,.2,.75,.5,flutter=0.)
    for s in (-1,1): k=u[2:]+S[2:]*s*.004; h=unit(g[2:]+S[2:]*s*.85); p.leaves(k,h,np.tile(UP,(n-2,1)),L*.20,.017,list(names),.9,np.tile(UP,(n-2,1)),.6,.1,.2,.25,.8,.6,flutter=0.)
    for k in (2,4,5):
        for s in (-1,1): p.lathe([(0,-.007,.35),(.0065,0,.5),(0,.007,.75)],"kelp",u[k]+S[k]*s*.010+UP*.006,5,g[k])
@model("wad_schelp_a","wad_schelp_b")
def schelpen(p,i):
    """What lies about on bare mud: cockles on their backs and on their bellies, razor shells, a strand of weed."""
    r=p.rng
    for q in litter(r,(17,11)[i],1.05): belly=r.random()<.62; halve(p,q+UP*(.002 if belly else .010),unit((UP if belly else -UP)+way(r,1)[0]*.22),way(r,1)[0],r.uniform(.017,.030),["white","straw","puff","korst"][int(r.integers(4))],shade=.62)
    for q in litter(r,(5,8)[i],1.): mesheft(p,q+UP*.002,way(r,1)[0],r.uniform(.09,.15),["cattail","straw","cocoa"][int(r.integers(3))])
    for q in litter(r,(2,4)[i],.9): wier(p,q,way(r,1)[0],r.uniform(.16,.30))
    if i:       # the empty coat of a shore crab
        q=np.array([.25,-.2,.012]); p.lathe([(.034,-.004,.3),(.031,.010,.5),(.018,.019,.65),(0,.021,.7)],"kelp",q,10,unit(UP+[.1,.1,0]))
        for s in (-1,1):
            for k in range(4): d=np.array([s*np.cos(k*.42-.6),np.sin(k*.42-.6),0]); p.tube(np.stack([q+d*.028,q+d*.052+UP*.014,q+d*.078-UP*.010]),[.0032,.0027,.0012],4,"grow",paint="kelp",lo=.3,hi=.6)
            d=unit(np.array([s*.55,.9,0])); p.tube(np.stack([q+d*.026,q+d*.050+UP*.006,q+d*.066,q+d*.082-np.array([s*.012,0,0])]),[.004,.005,.008,.002],5,"grow",paint="kelp",lo=.35,hi=.7)
@model("wad_vloed_a","wad_vloed_b")
def vloedlijn(p,i):
    """The line where the last tide turned: weed in a long low heap, straw, shells, a feather, a bit of wood washed smooth. Two metres and a half along x."""
    r=p.rng; n=(46,30)[i]; x=r.uniform(-1.3,1.3,n); y=.12*np.sin(x*2.1+i)+r.normal(0,.085,n); q=np.stack([x,y,r.uniform(0,.030,n)*np.exp(-(r.normal(0,1,n))**2)],1)
    for k in range(n): wier(p,q[k],unit(way(r,1)[0]*[1.,.55,0]),r.uniform(.16,.34))
    m=(70,120)[i]; x=r.uniform(-1.3,1.3,m); o=way(r,m)*[1.,.5,0]; p.leaves(np.stack([x,.12*np.sin(x*2.1+i)+r.normal(0,.10,m),r.uniform(.006,.035,m)],1),unit(o),np.tile(UP,(m,1)),r.uniform(.07,.20,m),.0055,["straw","thatch","reed"],.9,np.tile(UP,(m,1)),.6,.1,.05,.3,.85,.5,flutter=0.)
    for k in range((9,14)[i]): x=r.uniform(-1.25,1.25); halve(p,np.array([x,.12*np.sin(x*2.1+i)+r.normal(0,.13),.010]),unit(UP*(1 if r.random()<.5 else -1)+way(r,1)[0]*.3),way(r,1)[0],r.uniform(.016,.028),["white","straw","puff"][int(r.integers(3))])
    if not i:       # a branch that was at sea for a year: bent, thicker at its knots, without bark
        c=bezier(np.array([-.55,-.07,.024]),np.array([-.05,.16,.055]),np.array([.36,-.03,.026]),14); c[:,1]+=.012*np.sin(np.arange(14)*1.7); w=np.linspace(.021,.010,14)*(1+.28*np.exp(-((np.arange(14)-4)/.8)**2)+.24*np.exp(-((np.arange(14)-9)/.8)**2)); p.tube(c,w,9,"grow",paint="cattail",lo=.62,hi=.98,flare=lambda run,ang:1+.07*np.sin(ang*3+run*9)); e=bezier(c[4],c[4]+[.05,.09,.03],c[4]+[.06,.19,.02],6); p.tube(e,np.linspace(.011,.003,6),6,"grow",paint="cattail",lo=.6,hi=.95)
    else: c=bezier(np.array([.1,-.08,.02]),np.array([.2,-.03,.04]),np.array([.32,-.06,.025]),7); feather(p,c,["white","puff","korst"],.028,.35,16,.45,.95,ao0=.8,rib=.0016,paint="straw",slot="grow")
