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
