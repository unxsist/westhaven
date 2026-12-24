"""Four butterflies of the cool half (natuur-noord): brimstone, peacock, common blue, large white. Read by noord.py. Each wing hinges on x, the body is natuur-zuid's (vlinder_lijf); IslandAir.cpp flaps them."""
def vleugel(p,s,rim,coat,deep,lo,hi,spots=(),tip=None,point=0.):
    """One side: a hind wing and a fore wing over it, twelve centimetres across like the ones of the south, veins as a darker fan, a rim, spots. s: -1 or 1."""
    def plate(P,paint,y,z):
        # a fan from the root: rows of points along the edge, light in the middle, darker at the root
        P=np.asarray(P,float)*[1,s]; c=P[0]; n=len(P); V=np.concatenate([np.stack([P[:,0],P[:,1],np.full(n,z)],1),np.stack([c[0]+(P[1:,0]-c[0])*.55,c[1]+(P[1:,1]-c[1])*.55,np.full(n-1,z+.0007)],1)]); F=[]
        for k in range(1,n-1): a,b,d,e=k,k+1,n+k-1,n+k; F+=[[0,d,e],[d,a,b],[d,b,e]]
        F=np.array(F); F=F if s>0 else F[:,::-1]; Y=np.concatenate([[y[0]],np.full(n-1,y[2]),np.full(n-1,y[1])]); Y=np.clip(Y+.05*np.cos(np.arange(len(Y))*np.pi),.01,.99); uv=np.stack([np.full(len(V),(grow.COLUMN[paint]+.5)/grow.WIDE),Y],1); N=np.tile(UP,(len(V),1)); C=np.ones((len(V),2))
        p.add("grow",V,F,N,uv,np.tile([[.5,.5]],(len(V),1)),C); W=V.copy(); W[:,2]=-V[:,2]-.0004; p.add("grow",W,F[:,::-1],-N,uv,np.tile([[.5,.5]],(len(V),1)),C)
    fore=[(.006,.003),(.030,.026),(.046+point,.052),(.045+point,.066),(.030,.068),(.014,.060),(.002,.046),(-.004,.020)]; hind=[(-.002,.003),(.006,.034),(-.004,.050),(-.020,.056-point*.4),(-.038,.047),(-.046,.030),(-.040,.012),(-.022,.004)]
    klein=lambda P,k:[(P[0][0]+(x-P[0][0])*k,P[0][1]+(y-P[0][1])*k) for x,y in P]
    for P,h in ((hind,0.),(fore,.0016)): plate(P,rim,(.2,.35,.5) if rim!=coat else (lo,(lo+hi)/2,hi),h); plate(klein(P,.88),coat,(deep,(lo+hi)/2,hi),h+.0009)
    if tip: plate([(.030,.044),(.046+point,.052),(.045+point,.066),(.030,.067),(.034,.056)],tip,(.2,.3,.25),.0034)
    for x,y,R,ring,core in spots:
        for k,(paint,q,l) in enumerate(((ring,R,.85),(core,R*.62,.55),("white",R*.22,.95))): a=np.linspace(0,2*np.pi,9)[:-1]; plate([(x,y)]+[(x+np.cos(b)*q,y+np.sin(b)*q) for b in a]+[(x+q,y)],paint,(l,l,l),.0040+.0007*k)
VLINDERS={"citroen":dict(rim="yellow",coat="yellow",deep=.55,lo=.60,hi=.98,point=.005,spots=((.020,.034,.0030,"honey","leaf_orange"),(-.022,.030,.0034,"honey","leaf_orange"))),
 "pauw":dict(rim="cocoa",coat="leaf_red",deep=.10,lo=.45,hi=.80,spots=((.030,.050,.0105,"yellow","corn_blue"),(-.022,.036,.0105,"straw","corn_blue"))),
 "blauw":dict(rim="white",coat="corn_blue",deep=.25,lo=.50,hi=.95),"wit":dict(rim="puff",coat="white",deep=.35,lo=.70,hi=.99,tip="zwart",spots=((.014,.042,.0036,"zwart","zwart"),))}
@model(*["vlinder_%s_%s"%(k,e) for k in VLINDERS for e in ("links","rechts")])
def vlinders(p,i):
    """Left and right of each kind (version 1)."""
    vleugel(p,1 if i%2==0 else -1,**list(VLINDERS.values())[i//2])
