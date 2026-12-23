"""Needles (natuur-noord). Read by noord.py right after the old maker: every fir, pine and larch goes through `spray`, so finer twigs here are finer twigs everywhere.
The old twig was a comb with five broad teeth a side, on a twig of a metre: from ten metres that was a maple leaf. Now the teeth stand as close as the shoots on a real twig (7 to 9 cm),
each its own length, slope and shade, and a larch gets tufts along thin hanging twigs instead of a comb."""
def spray(p,B,D,L,W,ao,soft,names,slot="foliage",hang=.25,lo=.2,hi=.8,fine=False):
    """A twig with needles: shoots on both sides of a thin stem, close together, no two the same. B foot, D direction, L length, W width of half a twig."""
    B=np.asarray(B,float); n=len(B); one=np.ones(n); D=unit(np.asarray(D,float)); L=one*L; W=one*W; ao=one*ao; hang=one*hang; soft=unit(np.asarray(soft,float)*np.ones((n,3)))
    if not fine and any("lariks" in x for x in ([names] if isinstance(names,str) else names)): return kwasten(p,B,D,L,W,ao,soft,names,slot,hang,lo,hi)
    q=np.random.default_rng(int(p.rng.integers(1<<31)))
    if not fine:          # Twigs that hang below the branch close the crown: with flat branches alone a spruce was a fishbone against the sky.
        k=np.nonzero((L>.30)&(q.random(n)<np.where(L<.62,.90,.62)))[0]; m=len(k)
        if m: t=q.uniform(.12,.80,m); h=B[k]+D[k]*(L[k]*t)[:,None]-UP*(hang[k]*L[k]*t*t)[:,None]; spray(p,h,unit(D[k]*[1,1,.3]*.55-UP*q.uniform(.55,1.1,m)[:,None]+q.normal(0,.22,(m,3))),np.clip(L[k]*q.uniform(.50,.80,m),.30,.75),W[k]*np.where(L[k]<.62,1.1,.85),np.clip(ao[k]-.10,0,1),soft[k],names,slot,.05,lo,hi,fine=True)
    col,shade=p.paint(names,n,.35,.65); S=unit(np.cross(D,UP)+1e-6); U=np.cross(S,D); roll=q.normal(0,.42,n)[:,None]; S,U=S*np.cos(roll)+U*np.sin(roll),U*np.cos(roll)-S*np.sin(roll); count=np.clip(np.round(L/.082),4,13).astype(int)
    for J in np.unique(count):
        k=np.nonzero(count==J)[0]; m=len(k); b,d,s,u,l,w,h=B[k],D[k],S[k],U[k],L[k],W[k],hang[k]; on=lambda t:b+d*(l*t)[:,None]-UP*(h*l*t*t)[:,None]
        V=[];N=[];Y=[];F=[]; c=0
        for j in range(J):
            for side in (-1,1):
                t0=(j+q.uniform(-.18,.18,m)+(.25 if side>0 else 0.))/J; t0=np.clip(t0,0,.97); t1=np.minimum(t0+q.uniform(.80,1.05,m)/J,1.); long=w*1.22*(1-.66*t0**1.4)*q.uniform(.72,1.16,m); go=q.uniform(.62,.95,m); up=q.uniform(-.10,.42,m)
                a=on(t0); e=on(t1); tip=on((t0+t1)*.5)+d*(long*go)[:,None]+s*(long*side*.92)[:,None]+u*(long*up)[:,None]-UP*(.12*long)[:,None]; g=unit(u-s*side*.30+d*.1*up[:,None])
                y=q.uniform(-.09,.09,m); V+=[a,e,tip]; N+=[g,g,g]; Y+=[lo+.06+y,lo+.18+y,hi+y]; F.append([c,c+1,c+2]); c+=3
        a=on(np.full(m,.86)); tip=on(np.full(m,1.))+d*(w*.75)[:,None]-UP*(h*w*.5)[:,None]; r=.30*w[:,None]; V+=[a-s*r*.5,a+s*r*.5,tip]; N+=[u]*3; Y+=[np.full(m,lo+.25)]*2+[np.full(m,hi+.05)]; F.append([c,c+1,c+2]); c+=3
        kam(p,slot,V,N,Y,F,c,m,col[k],shade[k],ao[k],soft[k],.45)
def kam(p,slot,V,N,Y,F,c,m,col,shade,ao,soft,own):
    V=np.stack(V,1).reshape(-1,3); N=np.stack(N,1).reshape(-1,3); N=unit(N*own+np.repeat(soft,c,0)*(1-own)); uv0=np.stack([np.repeat(col,c),np.clip(np.stack(Y,1).ravel()+np.repeat(shade,c)-.5,.01,.99)],1)
    p.add(slot,V,(np.array(F)[None]+np.arange(m)[:,None,None]*c).reshape(-1,3),N,uv0,np.tile([[.5,.5]],(len(V),1)),np.stack([np.repeat(ao,c),np.full(len(V),.55)],1))
def kwasten(p,B,D,L,W,ao,soft,names,slot,hang,lo,hi):
    """A larch twig: a thin stem with side twigs that hang, with short soft needles close round every one of them."""
    q=np.random.default_rng(int(p.rng.integers(1<<31))); n=len(B); S=unit(np.cross(D,UP)+1e-6); P=[B];G=[D];Z=[L];H=[hang];A=[ao];O=[soft]; J=2
    for j in range(J):
        for side in (-1,1):
            t=np.clip((j+.5+q.uniform(-.3,.3,n))/J,.08,.95); P.append(B+D*(L*t)[:,None]-UP*(hang*L*t*t)[:,None]); G.append(unit(D*.62+S*(side*q.uniform(.5,.95,n))[:,None]-UP*q.uniform(.05,.55,n)[:,None])); Z.append(L*(.62-.30*t)*q.uniform(.75,1.2,n)); H.append(np.full(n,.45)); A.append(np.clip(ao+.06,0,1)); O.append(soft)
    P,G,Z,H,A,O=map(np.concatenate,(P,G,Z,H,A,O)); w=np.clip(.050+.045*np.interp(np.tile(W,2*J+1),[.08,.30],[0,1]),.045,.095)
    spray(p,P,unit(G),Z,w*q.uniform(.8,1.2,len(P)),A,O,names,slot,H,lo+.02,hi+.06,fine=True)          # soft needles close round every hanging twig: a thin feather, not a star
OLD["spray"]=spray

# ------------------------------------------------------------------ leaves
# The crowns of the last round wear leaves of 20 to 30 cm, two triangles each, and blossom of single petals of 12 cm: from his car (three to six metres) those are pieces of paper.
# The same trees, the same clumps and limbs; only what grows on them is finer: more and smaller leaves with a real outline where they are close to the ground, and blossom of five petals.
def sterren(p,H,X,wide,names,ao=1.,soft=None,slot="blossom",lo=.42,hi=.98,cup=.28,flutter=.8):
    """Flowers with five petals, five triangles each: hearts H, looking along X, `wide` from heart to rim."""
    q=np.random.default_rng(int(p.rng.integers(1<<31))); n=len(H); one=np.ones(n); X=unit(np.asarray(X,float)); wide=one*wide; ao=one*ao; soft=X if soft is None else unit(np.asarray(soft,float)*np.ones((n,3))); A,B=frame(X); ph=q.uniform(0,1.2566,n); col,shade=p.paint(names,n,lo,hi); V=[H]; Y=[np.full(n,-.20)]; W=[np.zeros(n)]
    for k in range(5):
        for e in (-.50,.50): a=ph+k*1.2566+e*q.uniform(.92,1.08,n); r=wide*q.uniform(.9,1.1,n); V.append(H+(A*np.cos(a)[:,None]+B*np.sin(a)[:,None])*r[:,None]+X*(cup*r)[:,None]); Y.append(q.uniform(.0,.10,n)); W.append(np.ones(n))
    V=np.stack(V,1).reshape(-1,3); N=np.repeat(unit(X*.45+soft*.55),11,0); F=np.array([[0,1+2*k,2+2*k] for k in range(5)])
    p.add(slot,V,(F[None]+np.arange(n)[:,None,None]*11).reshape(-1,3),N,np.stack([np.repeat(col,11),np.clip(np.repeat(shade,11)+np.stack(Y,1).ravel(),.01,.99)],1),np.tile([[.5,.5]],(len(V),1)),np.stack([np.repeat(ao,11),1.-flutter*np.stack(W,1).ravel()],1))
def bloesem(p,P,O,ao,soft,name,big,flowers=7):
    """A bunch of real flowers at every point P that looks along O."""
    q=np.random.default_rng(int(p.rng.integers(1<<31))); n=len(P)*flowers; X=np.repeat(O,flowers,0); sterren(p,np.repeat(P,flowers,0)+q.normal(0,.075,(n,3)),X+q.normal(0,.45,(n,3)),big*q.uniform(.85,1.2,n),name,np.clip(np.repeat(ao,flowers)*q.uniform(.9,1.1,n)+.15,0,1),np.repeat(soft,flowers,0))
def fijner(text):
    """The old crown with finer leaves: 2.4 times as many, each 0.64 of its size."""
    def ruil(t,a,b): assert a in t,a; return t.replace(a,b)
    t=ruil(text,"    m=per; Pp=","    m=max(per+4,int(per*2.4)); leaf=(leaf[0]*.64,leaf[1]*.64); Pp=")
    t=ruil(t,"Pp=Pp+r.normal(0,leaf[0]*.42,(n,3))","Pp=Pp+r.normal(0,leaf[0]*.72,(n,3))")
    t=ruil(t,"np.linspace(r0*.36,.012,4),4,bark)","np.linspace(r0*.36,.012,4),4,fijn)"); t=ruil(t,"[twig,twig*.7,.006],3,bark)","[twig*.8,twig*.5,.005],3,fijn)"); t=ruil(t,"    r=p.rng\n","    r=p.rng; fijn='bark_pine' if bark=='bark_birch' else bark      # the thin twigs of a birch are dark: only its trunk is white\n")
    a=t.index("        name,share,big=blossom;"); b=t.index("    return P",a); return t[:a]+"        name,share,big=blossom; pick=r.random(len(P))<share; bloesem(p,P[pick]+O[pick]*.12,unit(O[pick]),ao[pick],soft[pick],name,.034)\n"+t[b:]
_a=_t.index("def crown("); OLD["bloesem"]=bloesem; exec(compile(fijner(_t[_a:_t.index("\n\n\n",_a)]),"crown.py","exec"),OLD); crown=OLD["crown"]
# What my countries grow of the old maker's trees is made again with these leaves and needles, under its own name: the same trunk, the same height, the same place.
OPNIEUW="tree_oak_a tree_oak_b tree_oak_c tree_oak_d tree_beech_a tree_beech_b tree_lime_a tree_lime_b tree_birch_a tree_birch_b tree_birch_c tree_apple_a tree_apple_b tree_maple_a tree_maple_b tree_poplar_a tree_poplar_b tree_spruce_a tree_spruce_b tree_spruce_c tree_spruce_d tree_pine_a tree_pine_b".split()
VERS="4"      # raise this when needles or leaves change: the stamps of the trees made again hang on it
for _n in OPNIEUW: MADE[_n]=OLD["MADE"][_n][:2]
