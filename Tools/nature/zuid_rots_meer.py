# More solids for zuid_rots.py, which runs this text just before it starts: the rocks of the savanna, the lava, the Thousand Rocks and the jungle.
# ------------------------------------------------------------------ savanna: termite castles and heaps of round granite
def castle(F,posts,foot):
    r=F.rng; d=None
    for x,y,h,s in posts:
        k=r.uniform(0,6); a=np.maximum(post(F,(x,y),lambda z,s=s,h=h,k=k:s*(1-.72*np.clip(z/h,0,1)**1.4)*(1+.10*np.sin(z*3.1/s+k))+.02),F.Z-h); d=a if d is None else melt(d,a,.30*s+.05)
    d=melt(d,ell(F,(0,0,-.2),(foot,foot*.92,.75)),.5); an=np.arctan2(F.Y,F.X+1e-6); d=d-.05*np.sin(an*9+F.Z*1.3+2*np.sin(F.Z*.9)); return d-F.noise(.5,3)*.085-F.noise(.16,5)*.03
@rock("termiet_a",(2.2,2.2),4.1,.055,skin="klei",tris=11000,low=-.5,cell=.42,layer=.6)
def termiet_a(F): return castle(F,((0,0,3.7,.75),(.55,.25,2.5,.50),(-.55,.30,2.0,.48),(.10,-.62,1.5,.45),(-.35,-.40,2.6,.42),(.75,-.35,1.1,.38)),1.45)
@rock("termiet_b",(1.4,1.4),2.0,.045,skin="klei",tris=6500,low=-.4,cell=.4,layer=.5)
def termiet_b(F): return castle(F,((0,0,1.75,.50),(.36,.15,1.1,.34),(-.32,.22,.85,.32),(-.1,-.38,.7,.30)),.92)
@rock("termiet_c",(3.0,2.4),5.6,.065,skin="klei",tris=14000,low=-.5,cell=.45,layer=.7)
def termiet_c(F): return castle(F,((-.75,0,5.2,.85),(.95,.15,3.9,.72),(.10,.45,2.6,.55),(-1.3,.55,2.2,.50),(-1.35,-.55,3.0,.45),(1.55,-.40,1.9,.48),(.2,-.75,1.6,.5)),2.0)
def ball_(F,c,s,turn,rough=.2,seed=0):
    """A boulder as granite makes them: a block with all its corners worn off."""
    dx,dy=F.X-c[0],F.Y-c[1]; u=(dx*np.cos(turn)+dy*np.sin(turn))/s[0]; v=(dy*np.cos(turn)-dx*np.sin(turn))/s[1]; w=(F.Z-c[2])/s[2]; return ((np.abs(u)**2.7+np.abs(v)**2.7+np.abs(w)**2.7)**(1/2.7)-1)*min(s)
def heap(F,stones_,rough=.16):
    d=None
    for k,(x,y,z,a,b,c,t) in enumerate(stones_):
        q=ball_(F,(x,y,z),(a,b,c),t); d=q if d is None else np.where(np.abs(d-q)<.10*min(a,b,c),np.minimum(d,q)+.05,np.minimum(d,q))
    lay=np.sin((F.Z+.10*F.X)*1.9+2.*F.noise(6.,8))**9; return d-F.noise(3.,1)*rough*1.4-F.noise(.8,2)*rough*.35+lay*.05
@rock("kopje_a",(11,9),10.5,.13,skin="kopje",tris=46000,cell=.9,layer=1.)
def kopje_a(F): return heap(F,((-4.2,-1.,1.6,4.2,3.6,3.0,.3),(3.6,-1.6,1.4,3.9,3.4,2.8,-.4),(0.,2.6,1.6,3.6,3.2,2.9,1.0),(-1.0,-.3,5.6,3.3,2.9,2.4,.7),(2.9,1.3,4.8,2.1,2.0,1.7,.1),(-3.9,1.9,4.7,1.7,1.5,1.4,.5),(-.5,-.3,8.6,1.9,1.7,1.4,.2),(7.4,1.8,.7,1.8,1.5,1.4,.8),(-7.8,2.4,.6,1.6,1.4,1.2,.2),(.8,-5.0,.8,1.9,1.6,1.5,1.2),(5.9,-4.6,.4,1.1,1.0,.9,.2),(-5.2,-5.0,.4,1.2,1.1,.9,.4)))
@rock("kopje_b",(8,6),6.,.11,skin="kopje",tris=30000,cell=.8,layer=.9)
def kopje_b(F): return heap(F,((-2.4,0,1.2,3.0,2.6,2.2,.5),(2.2,-.4,1.1,2.7,2.4,2.0,-.3),(.2,.6,3.9,2.1,1.8,1.5,.4),(5.2,1.2,.5,1.4,1.2,1.1,.3),(-5.1,1.8,.5,1.3,1.2,1.,.9),(.6,-3.2,.5,1.4,1.2,1.,.2)),.13)
@rock("kopje_c",(3.4,3.),3.4,.075,skin="kopje",tris=9000,low=-.8,cell=.55,layer=.7)
def kopje_c(F): d=heap(F,((0,0,1.2,2.4,2.0,1.9,.4),(2.2,1.2,.3,.8,.7,.6,.2)),.10); return cut(d,np.abs(F.X*.93+F.Y*.36-.25-.12*np.sin(F.Z*2))-.07,.08)
@rock("troon",(23,12),15.5,.2,skin="kopje",tris=70000,cell=1.1,layer=.8)
def throne(F):
    """The lookout of the king: a long tongue of rock over the plain, and a slope behind it that he walks up."""
    t=(F.X+20.)/34.; tongue=np.maximum(np.maximum(np.abs(F.Y+.8*np.sin(F.X*.16))-(5.2-3.2*np.clip((F.X-2.)/17.,0,1)**1.2),F.X-19.),np.abs(F.Z-(.4+9.2*np.clip(t,0,1)+.6))-(1.0-.35*np.clip((F.X-6.)/13.,0,1)))-.35; keel=np.maximum(np.maximum(np.abs(F.Y+.8*np.sin(F.X*.16))-(4.6-3.2*np.clip((F.X-2.)/16.,0,1)),F.X-15.5),np.abs(F.Z-(9.2*np.clip(t,0,1)-1.6))-(2.0-1.2*np.clip((F.X-3.)/12.,0,1)))-.6; tongue=melt(tongue,keel,.5); under=np.maximum(np.maximum(np.abs(F.Y)-5.0,F.Z-(9.2*np.clip(t,0,1))),F.X-5.+.35*F.Z); d=np.minimum(tongue,under); d=d-F.noise(5.,1)*.35-F.noise(1.2,2)*.09
    b=heap(F,((2.6,5.4,1.6,3.6,3.0,3.2,.3),(3.4,-5.2,1.5,3.3,3.0,3.0,-.5),(-3.,6.6,1.3,3.0,2.6,2.5,.6),(-4.5,-6.6,1.3,3.2,2.7,2.5,.2),(8.4,3.8,.8,2.1,1.8,1.7,.4),(8.0,-4.0,.7,1.8,1.7,1.5,.1),(1.2,6.0,6.0,2.0,1.8,1.7,.3),(1.6,-5.9,5.6,1.9,1.7,1.6,.9),(12.2,1.6,.3,1.3,1.1,1.0,.3)),.14); return melt(d,b,.35)


# ------------------------------------------------------------------ lava: columns, ropes, and the chimneys of the fire
def columns(F,size,top,slit=.10,seed=0,bend=0.):
    """Six-sided columns as basalt breaks when it cools. top(x,y): how high it is there; every column has one flat head."""
    r=np.random.default_rng(77+seed); n=64; x,y=F.X[...,0]+0*F.Y[...,0],F.Y[...,0]+0*F.X[...,0]; best=np.full(x.shape,1e9); two=best.copy(); px=best*0; py=best*0; who=np.zeros(x.shape,int); s=size; jx,jy=r.uniform(-.16,.16,(n,n)),r.uniform(-.16,.16,(n,n)); a=np.floor(x/s).astype(int); b=np.floor(y/(s*.866)).astype(int)
    for di in (-1,0,1,2):
        for dj in (-1,0,1):
            j=b+dj; i=a+di; cx=(i+.5*(j%2)+jx[i%n,j%n])*s; cy=(j+.5+jy[i%n,j%n])*s*.866; d=np.hypot(cx-x,cy-y); q=d<best; two=np.where(q,best,np.minimum(two,d)); best=np.where(q,d,best); px=np.where(q,cx,px); py=np.where(q,cy,py); who=np.where(q,(i%n)*n+j%n,who)
    step=r.uniform(-1,1,n*n)[who]; h=top(px,py,step); edge=(two-best)*.5; joint=np.abs(((F.Z+step[...,None]*3)/(size*1.1))%1.-.5)
    return np.maximum(F.Z-h[...,None]-.05*np.clip(1-best/size*2,0,1)[...,None],slit*.5-edge[...,None]+.028*size*(joint>.46))
@rock("basalt_a",(10,9),14.5,.13,skin="zwart",tris=60000,cell=1.,layer=1.4)
def basalt_a(F):
    """An organ of basalt: tall in the middle, broken stumps all round."""
    return columns(F,1.25,lambda x,y,s:np.where(np.hypot(x/8.6,y/7.4)<1,13.*np.clip(1-np.hypot(x/8.6,y/7.4)**2.2,0,1)+s*1.3+.3,-9.))-F.noise(.7,2)*.04
@rock("basalt_b",(8,8),3.6,.10,skin="zwart",tris=36000,cell=.8,layer=.5,low=-1.)
def basalt_b(F):
    """Steps for giants: he hops from one to the next."""
    return columns(F,1.05,lambda x,y,s:np.where(np.hypot(x,y)<7.2,2.6*np.clip(1-np.hypot(x-1,y)/7.6,0,1)+.38*np.round(s*2)*.5+.32,-9.),seed=3)-F.noise(.6,2)*.03
@rock("basalt_c",(9,5),9.,.12,skin="zwart",tris=42000,cell=.9,layer=1.2)
def basalt_c(F):
    """A curtain of columns that bends over, like the pipes behind a fall."""
    k=.055; X=F.X; F2=F; lean=.10*F.Z; F3=type("G",(),{})(); d=columns(F,1.1,lambda x,y,s:np.where((np.abs(y+.10*x*x*.12)<2.6)&(np.abs(x)<8.),7.6-.05*x*x+s*.9,-9.),seed=5); return d-F.noise(.7,2)*.04
@rock("touw_a",(5.2,4.2),1.5,.055,skin="zwart",tris=26000,low=-.4,cell=.8,layer=.45)
def touw_a(F):
    """Rope lava: a tongue that stiffened while its skin was still being pushed along."""
    x,y=F.X[...,0]+0*F.Y[...,0],F.Y[...,0]+0*F.X[...,0]; top=np.zeros(x.shape)-1.
    for cx,cy,rx,ry,h,t in ((-1.4,0.,3.2,2.3,1.0,.2),(1.7,.9,2.4,1.7,.72,-.5),(1.4,-1.5,2.3,1.5,.60,.7),(-2.7,2.0,1.6,1.2,.45,1.1)):
        u=(x-cx)*np.cos(t)+(y-cy)*np.sin(t); v=(y-cy)*np.cos(t)-(x-cx)*np.sin(t); q=np.sqrt((u/rx)**2+(v/ry)**2); bow=u+.55*v*v/ry; rope=np.abs(np.sin(bow*5.2+.6*np.sin(v*3)))**.6; top=np.maximum(top,h*np.clip(1-q**2.6,0,1)**.55-.02+(.13*rope-.05)*np.clip(1.3-q,0,1)*np.clip((u/rx+.7),0,1)-.6*(q>1))
    return (F.Z-top[...,None])*.75-F.noise(.4,2)*.02
@rock("touw_b",(3.4,3.0),1.0,.05,skin="zwart",tris=14000,low=-.4,cell=.8,layer=.45)
def touw_b(F):
    x,y=F.X[...,0]+0*F.Y[...,0],F.Y[...,0]+0*F.X[...,0]; q=np.hypot(x/2.7,y/2.3); an=np.arctan2(y,x); coil=np.abs(np.sin(q*9.5-an*1.0+.4*np.sin(an*3)))**.6; top=.62*np.clip(1-q**2.4,0,1)**.55+(.15*coil-.05)*np.clip(1.25-q,0,1)-.6*(q>1); return (F.Z-top[...,None])*.75-F.noise(.4,2)*.02
@rock("hornito_a",(3.6,3.6),4.4,.075,skin="zwart",tris=18000,low=-.6,cell=.6,layer=.6)
def hornito(F):
    """A chimney of blobs: it breathes steam by day and glows at night. The hole in it is real."""
    r=F.rng; d=post(F,(0,0),lambda z:.62+2.3*np.exp(-np.clip(z,0,9)/1.35)); d=np.maximum(d,F.Z-3.7)
    for k in range(34): z=3.7*(k/34.)**.8; a=k*2.4; R=.62+2.3*np.exp(-z/1.35); d=melt(d,ell(F,(np.cos(a)*R*.93,np.sin(a)*R*.93,z),(.44,.44,.34)),.16)
    return cut(d,np.maximum(np.hypot(F.X,F.Y)-.42-.06*np.sin(F.Z*4),1.2-F.Z),.15)-F.noise(.5,2)*.07
@rock("spuitgat",(7.6,7.6),2.4,.10,skin="zwart",tris=30000,low=-1.8,cell=.8,layer=.5)
def spuitgat(F):
    """A shelf of black rock at the edge of the sea: worn steps, little pools in it, and in the middle the hole that the swell blows through."""
    an=np.arctan2(F.Y,F.X+1e-6); R=np.hypot(F.X,F.Y); edge=5.3+.9*np.sin(an*3+.7)+.55*np.sin(an*7+2.)+.7*F.noise(1.7,3,1.,1)
    top=.42+.85*np.exp(-((R-1.35)/.85)**2)+.42*F.noise(2.1,5,9.,2)-.9*smooth(edge-1.9,edge+.3,R); step=.24; top=top*.35+.65*step*(np.floor(top/step)+smooth(.25,.75,top/step-np.floor(top/step)))
    d=np.maximum((F.Z-top)*.72,(R-edge)*.7); 
    for k in range(5): a=k*1.9+.6; r=3.1+.5*np.sin(k*2.3); d=cut(d,ell(F,(r*np.cos(a),r*np.sin(a),.62),(.75,.5,.34)),.12)      # little pools
    hole=np.hypot(F.X+.10*np.sin(F.Z*3.),F.Y)-(.46+.07*np.sin(an*5)+.35*np.clip(F.Z-.9,0,9)); return cut(d,hole,.12)-F.noise(.45,2)*.06

@rock("lavabuis",(13,8.5),6.8,.15,skin="zwart",tris=46000,low=-1.5,cell=1.,layer=.9)
def buis(F):
    """A pipe that the lava ran through and left empty: a tunnel, with a hole in the roof where the light falls in and ferns grow."""
    bend=1.6*np.sin(F.X*.14); out=np.hypot((F.Y-bend)/5.4,(F.Z+.6)/5.9)-1.; d=np.maximum(out*5.4-F.noise(3.,1)*.7,np.abs(F.X)-11.6-F.noise(2.,3)*.5); hole=(np.hypot((F.Y-bend)/3.1,(F.Z+.4)/4.3)-1.)*3.; d=cut(d,hole+.10*np.sin(F.Z*5.),.25); d=cut(d,ell(F,(2.2,.9,6.),(2.1,1.7,3.)),.4); rope=np.abs(np.sin(F.X*2.6+.8*np.sin(F.Y*1.4)))**.6; return d-.10*rope*(F.Z>1.)-F.noise(.6,2)*.05


# ------------------------------------------------------------------ limestone: the Thousand Rocks, and the hall of light
def karst(F,d,notch=2.2,tide=0.):
    """What rain and the sea do to limestone: flutes that run down, a bite out of its foot at the water line, a crown that is ragged."""
    an=np.arctan2(F.Y,F.X+1e-6); fl=np.abs(np.sin(F.X*.62+1.7*F.noise(9.,4,2.5,1)))*np.abs(np.sin(F.Y*.66+1.7*F.noise(9.,5,2.5,1))); d=d+notch*np.exp(-((F.Z-tide-.9)/1.7)**2)*.8; return d-F.noise(7.,1,2.,2)*1.5-F.noise(1.9,2,1.8)*.40+fl*.75-F.layers(4.6,3,(.03,.02),.25)*.45
@rock("karst_a",(20,18),52,.36,skin="kalk",tris=60000,low=-9.,cell=2.4,layer=4.)
def karst_a(F): d=post(F,(0,0),lambda z:13.8-.10*np.clip(z,0,99)-3.*smooth(30,50,z)+1.1*np.sin(z*.16),.86); d=np.maximum(d,F.Z-(46+F.noise(9.,7,1.,1)*3.5)); return karst(F,d)
@rock("karst_b",(25,15),34,.34,skin="kalk",tris=60000,low=-9.,cell=2.2,layer=3.4)
def karst_b(F): a=np.maximum(post(F,(-8.5,1),lambda z:9.2-.08*np.clip(z,0,99)+.8*np.sin(z*.2),.9),F.Z-29.-F.noise(6.,7,1.,1)*2.5); b=np.maximum(post(F,(10,-1.5),lambda z:8.2-.12*np.clip(z,0,99)+.8*np.sin(z*.24),.8),F.Z-19.-F.noise(6.,8,1.,1)*2.5); return karst(F,melt(a,b,2.4))
@rock("karst_c",(10,10),17,.2,skin="kalk",tris=26000,low=-7.,cell=1.4,layer=2.4)
def karst_c(F): return karst(F,np.maximum(post(F,(0,0),lambda z:4.4+.18*np.clip(z,0,12)+.5*np.sin(z*.5)),F.Z-13.5-F.noise(4.,7,1.,1)*1.6),2.6)
@rock("karst_boog",(48,14),44,.38,skin="kalk",tris=90000,low=-10.,cell=2.4,layer=3.)
def karst_boog(F):
    """A gate in the sea: a boat sails through it, and who dares flies through it."""
    c=curve([(-36,0,-10),(-34,1,8),(-29,1,22),(-14,0,32),(4,-1,34),(20,0,30),(31,1,18),(35,0,4),(36,0,-10)],26); r=np.interp(np.linspace(0,1,26),[0,.2,.45,.6,.8,1],[10.,8.,5.4,5.2,7.4,10.]); return karst(F,line(F,c,r),2.0)
TOWERS=((.55,27.,12.5,47.),(1.42,29.,10.5,34.),(2.25,26.,13.,53.),(3.2,29.,11.5,38.),(4.05,28.,11.,29.),(4.8,27.,12.,44.),(5.72,30.,9.5,25.))
@rock("zaal",(56,54),64,.44,skin="kalk",tris=150000,low=-8.,cell=2.4,layer=2.8)
def zaal(F):
    """The hall of light: a ring of towers grown together round a hollow. In by boat through a low gate; inside a round lake, a beach, and the sun that falls through the roof in one beam."""
    an=np.arctan2(F.Y,F.X+1e-6); R=np.hypot(F.X*.95,F.Y); d=np.maximum(R-(33.+2.4*np.sin(an*3+1)+1.4*np.sin(an*7))+.22*np.clip(F.Z,0,99),F.Z-(26.5+F.noise(12.,7,1.,1)*3.))
    for k,(a,r,w,h) in enumerate(TOWERS):      # each its own thickness, height and lean; their tops round, with a tuft of rock on them
        x,y=r*np.cos(a),r*np.sin(a); lean=.05*np.clip(F.Z,0,99); q=np.hypot(F.X-x+lean*np.cos(a+k),F.Y-y+lean*np.sin(a+k)); top=np.clip((F.Z-h*.62)/(h*.38),0,1.4); d=melt(d,np.maximum(q-(w-.07*np.clip(F.Z,0,99)+1.1*np.sin(F.Z*.17+k*1.9))*np.sqrt(np.clip(1.02-top**2.6,.0004,2.)),F.Z-h-F.noise(5.,20+k,1.,1)*1.5),2.2)
    d=karst(F,d,2.6)
    dome=(np.sqrt((F.X/23.)**2+(F.Y/22.)**2+((F.Z-0.)/22.5)**2)-1.)*21.-F.noise(6.,11)*1.4; drip=F.noise(2.2,12,6.,1)*1.1*(F.Z>9); sky=np.maximum(np.hypot(F.X+3.,F.Y-2.)-(6.4+1.1*np.sin(an*3)),14.-F.Z); gate=np.maximum(np.hypot((F.Y-1.5)/7.,(F.Z-.2)/8.6)-1.,-F.X)*6.; back=np.maximum(np.hypot((F.Y+3.)/3.4,(F.Z-1.)/4.4)-1.,F.X)*3.
    return cut(cut(cut(cut(d,dome+drip,1.),sky,1.2),gate,1.),back,.8)

# ------------------------------------------------------------------ the temple in the jungle
TERRACE=((11.,0.,2.6),(8.6,2.6,5.2),(6.3,5.2,7.8),(4.2,7.8,10.2)); STEP=.34; FRONT=4.2
def temple_boxes():
    """Terraces with a passage from side to side and a room in the middle, thirty steps, a shrine with a door on both sides."""
    B=[]; add=lambda x0,x1,y0,y1,lo,hi:B.append([(x0+x1)/2,(y0+y1)/2,(x1-x0)/2,(y1-y0)/2,lo,hi]); w,l=1.35,3.6
    for h,z0,z1,tunnel in ((11.,-20.,2.6,True),(8.6,2.6,5.2,False)):
        add(-h,-l,-h,h,z0,z1); add(l,h,-h,h,z0,z1)
        for s in (-1,1):
            a,b=sorted((s*2.8,s*h))
            if tunnel: add(-l,-w,a,b,z0,z1); add(w,l,a,b,z0,z1); add(-w,w,*sorted((s*8.6,s*h)),2.35,z1)
            else: add(-l,l,a,b,z0,z1)
        if not tunnel: add(-l,l,-2.8,2.8,4.5,z1)
    for h,z0,z1 in TERRACE[2:]: add(-h,h,-h,h,z0,z1)
    for k in range(29): add(FRONT+STEP*k,FRONT+STEP*(k+1),-2.3,2.3,-20.,10.2-STEP*(k+1))
    for s in (-1,1):
        a,b=sorted((s*.85,s*3.2)); add(2.4,3.2,a,b,10.2,12.8); add(-3.2,-2.4,a,b,10.2,12.8); add(-3.2,3.2,*sorted((s*2.4,s*3.2)),10.2,12.8)
    add(-3.2,3.2,-3.2,3.2,12.8,13.9); return B
@rock("tempel",(15.6,12.6),17.4,.12,skin="mos",tris=90000,low=-1.2,solid=temple_boxes)
def tempel(F):
    """Somebody built it long ago, and the forest took it back: four terraces, thirty steps to a shrine, and a passage under it all to a room where it is cool."""
    X,Y,Z=F.X,F.Y,F.Z; hall=lambda hx,hy,z0,z1,cx=0.,cy=0.:np.maximum(np.maximum(np.abs(X-cx)-hx,np.abs(Y-cy)-hy),np.maximum(z0-Z,Z-z1)); d=None
    for h,z0,z1 in TERRACE:
        b=np.maximum(np.maximum(np.abs(X),np.abs(Y))-(h-.10*(Z-z0)+.24*smooth(z1-.55,z1-.42,Z)),np.maximum(z0-1.5-Z,Z-z1)); d=b if d is None else np.minimum(d,b)
    k=np.floor((X-FRONT)/STEP); d=np.minimum(d,np.maximum(np.maximum(np.abs(Y)-2.3,Z-(10.2-STEP*(k+1))),np.maximum(FRONT-.3-X,X-(FRONT+STEP*29.)))); d=np.minimum(d,np.maximum(np.maximum(np.abs(np.abs(Y)-2.65)-.38,Z-(10.65-(X-FRONT))),np.maximum(FRONT-X,X-(FRONT+10.6))))
    # Two round heads guard the foot of the stairs; they smile.
    for s in (-1,1): d=np.minimum(d,ell(F,(14.4,s*2.65,.75),(1.0,.85,.85))); d=np.minimum(d,ell(F,(14.9,s*2.65+.42,1.15),(.30,.26,.30))); d=np.minimum(d,ell(F,(14.9,s*2.65-.42,1.15),(.30,.26,.30))); d=cut(d,np.maximum(np.abs(np.hypot(Y-s*2.65,Z-.95)-.62)-.07,np.maximum(Z-.72,14.9-X)),.05)
    shrine=np.maximum(np.maximum(np.abs(X),np.abs(Y))-(3.2+.22*smooth(12.7,12.85,Z)),np.maximum(9.-Z,Z-13.9)); comb=np.maximum(np.maximum(np.abs(X)-.45,np.abs(Y)-(2.7-.35*np.clip(Z-13.9,0,9))),np.maximum(13.-Z,Z-16.6-.3*np.cos(Y*3.))); comb=np.maximum(comb,.34-np.hypot((Y+.9)%1.8-.9,(Z-15.1)*1.1)); d=np.minimum(d,np.minimum(shrine,comb))
    # Built of blocks: every one a little out of line, a dark joint between them, moss will do the rest.
    course=np.floor(Z/.8667); r=np.random.default_rng(5); out=r.uniform(-.085,.085,(64,64,64)).astype(np.float32); u=X/1.7+.5*(course%2); v=Y/1.7+.5*(course%2); block=out[(course.astype(int))%64,np.floor(u).astype(int)%64,np.floor(v).astype(int)%64]; stairs=(np.abs(Y)<3.1)&(X>FRONT-.2)&(Z<10.3); j=lambda q,w:np.exp(-((np.minimum(q%1.,1-q%1.)*w)/.075)**2)
    d=d+np.where(stairs,0.,block+.085*np.maximum(j(Z/.8667,.8667),np.maximum(j(u,1.7),j(v,1.7))))
    d=d-F.noise(2.6,3)*.11-F.noise(.6,4)*.05+np.clip(F.noise(4.2,6)-.55,0,9)*1.5*(~stairs)
    d=cut(d,np.maximum(np.maximum(np.abs(X)-1.35,Z-2.35+.35*np.clip(np.abs(X)/1.35,0,1)**3),-.4-Z),.08); d=cut(d,np.maximum(np.maximum(np.abs(X)-3.6,np.abs(Y)-2.8),np.maximum(-.4-Z,Z-4.5+.9*np.clip(np.maximum(np.abs(X)/3.6,np.abs(Y)/2.8),0,1)**4)),.15); d=cut(d,np.maximum(np.maximum(np.abs(Y)-.75,np.abs(Z-3.6)-.55),X+3.),.08)
    d=cut(d,np.maximum(np.maximum(np.abs(X),np.abs(Y))-2.4,np.maximum(10.2-Z,Z-12.8)),.05); return cut(d,np.maximum(np.maximum(np.abs(Y)-.85,-np.abs(X)+1.),np.maximum(10.2-Z,Z-12.35)),.05)
@rock("hoofd",(2.9,2.7),4.4,.07,skin="mos",tris=30000,low=-.8,cell=.8,layer=.8)
def hoofd(F):
    """A great stone head that laughs, half sunk in the leaves."""
    X,Y,Z=F.X,F.Y,F.Z; d=ell(F,(0,0,1.55),(1.95,1.85,2.25)); d=melt(d,np.maximum(np.hypot(X,Y)-(2.02+.10*np.sin(np.arctan2(Y,X+1e-6)*16)),np.maximum(2.75-Z,Z-3.25)),.12); y=np.abs(Y)
    for c,s_ in (((1.80,.0,1.55),(.42,.42,.36)),): d=melt(d,ell(F,c,s_),.25)
    d=melt(d,np.sqrt((X-1.45)**2*1.2+(y-1.05)**2+(Z-1.35)**2)-.58,.35); d=melt(d,np.maximum(np.sqrt(((X-1.66)/1.3)**2+(Z-(2.60-.75*(y-.74)**2))**2)-.115,np.abs(y-.74)-.52),.10); d=cut(d,np.sqrt((X-2.0)**2+((y-.72)/1.35)**2+((Z-2.02)/.80)**2)-.32,.10); d=melt(d,np.sqrt(((X-1.62)/.75)**2+((y-.74)/1.1)**2+(Z-2.05)**2)-.36,.05); d=cut(d,np.maximum(np.sqrt((X-2.0)**2*.5+(Z-(2.16-1.5*(y-.74)**2))**2)-.050,np.abs(y-.74)-.36),.03)
    mouth=Z-(.72+.34*(y/1.0)**2); d=cut(d,np.maximum(np.abs(mouth)-.085,np.maximum(y-1.05,1.0-X)),.08); d=melt(d,np.maximum(np.maximum(np.abs(mouth+.20)-.09,y-.75),np.abs(X-1.70)-.18),.18); d=melt(d,np.sqrt(((y-1.92)/.30)**2+((X-.1)/.45)**2+((Z-1.7)/.62)**2)*.35-.35,.15)
    return d-F.noise(1.1,3)*.05-F.noise(.3,4)*.022

