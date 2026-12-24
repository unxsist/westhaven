"""Rock that is not a scan: towers, arches, mushroom rocks, hoodoos, a balancing rock, an elephant. Thought of as a solid (how far is every point from the surface),
eaten away in layers and along cracks as wind and water do, then turned into a mesh. Its colliders come out of the same solid, so what he sees is what stops him.
blender -b --factory-startup --python zuid_rots.py -- [names...]
Writes Art/Land/Stone/SM_rots_<name>.fbx (slot strata_<skin>, no picture coordinates needed: M_Strata lays the pictures on from three sides) and
Source/Eiland/IslandZuidRots.inl (boxes: x y half half low top, in metres, in the model's own directions)."""
import sys,json,hashlib,inspect
from pathlib import Path
import numpy as np
from scipy import ndimage
import openvdb as vdb
HERE=Path(__file__).resolve().parent; sys.path.insert(0,str(HERE)); ROOT=HERE.parents[1]; OUT=ROOT/"Art"/"Land"/"Stone"; INL=ROOT/"Source"/"Eiland"/"IslandZuidRots.inl"; BOOK=ROOT/"Tools"/"natuur"/"zuid_rots.json"
MADE={}
def rock(name,half,high,h,skin="rood",tris=40000,low=-2.,cell=1.2,layer=2.,solid=None):
    """solid: a function that gives the boxes itself, for what was built (stairs, rooms). half: how far the box reaches (x, y); high: up to; h: the size of a grain; cell, layer: how fine the colliders are."""
    def take(f): MADE[name]=(f,dict(half=half,high=high,h=h,skin=skin,tris=tris,low=low,cell=cell,layer=layer,solid=solid)); return f
    return take
def smooth(a,b,x): t=np.clip((x-a)/(b-a),0,1); return t*t*(3-2*t)
class Field:
    def __init__(self,name,half,high,h,low,**k):
        self.rng=np.random.default_rng(int(hashlib.md5(name.encode()).hexdigest()[:6],16)); self.h=h; hx,hy=half if isinstance(half,tuple) else (half,half)
        self.x=np.arange(-hx,hx+h,h,dtype=np.float32); self.y=np.arange(-hy,hy+h,h,dtype=np.float32); self.z=np.arange(low,high+h,h,dtype=np.float32); self.X,self.Y,self.Z=np.meshgrid(self.x,self.y,self.z,indexing="ij",sparse=True); self.shape=(len(self.x),len(self.y),len(self.z))
    def noise(self,size,seed=0,flat=1.,octaves=2):
        """Soft noise, -1..1, `size` metres broad; flat: how much lower than broad."""
        out=0.; amp=1.; tot=0.
        for o in range(octaves):
            s=size/2**o; dims=[max(4,int(n*self.h/q)+4) for n,q in zip(self.shape,(s,s,s*flat))]; g=np.random.default_rng(int(self.rng.integers(1<<30))+seed).uniform(-1,1,dims).astype(np.float32); at=[np.arange(n)*self.h/q+1. for n,q in zip(self.shape,(s,s,s*flat))]
            # Along one direction after the other: that is quick.
            for ax in range(3):
                t=at[ax]; i=np.floor(t).astype(int); f=(t-i).astype(np.float32); f=f*f*(3-2*f); shp=[1,1,1]; shp[ax]=-1; f=f.reshape(shp); g=np.take(g,i,ax)*(1-f)+np.take(g,i+1,ax)*f
            out=out+g*amp; tot+=amp; amp*=.5
        return out/tot*1.6
    def layers(self,thick,seed=0,dip=(0.,0.),edge=.10,number=False):
        """How far each bed of rock sticks out, -1..1: hard ones stand out with a sharp edge, soft ones are eaten away. dip: how it slopes."""
        r=np.random.default_rng(1000+seed); edges=[self.z[0]-20.]
        while edges[-1]<self.z[-1]+20.: edges.append(edges[-1]+thick*r.uniform(.35,1.7))
        edges=np.array(edges); v=r.uniform(-1,1,len(edges)); v[1::2]=np.abs(v[1::2]); v[::2]=-np.abs(v[::2])
        z=self.Z+dip[0]*self.X+dip[1]*self.Y+self.noise(thick*9,seed,1.,1)*thick*.35; k=np.clip(np.searchsorted(edges,z.ravel()).reshape(z.shape),1,len(edges)-1); f=(z-edges[k-1])/(edges[k]-edges[k-1]); w=smooth(.0,edge,f); v=(v[k-1]*(1-w)+v[k]*w).astype(np.float32)
        return (v,k) if number else v
    def cells(self,size,seed=0,bend=.35):
        """Upright columns: distance to the middle of the own column, to that of the next one, and the number of the column."""
        r=np.random.default_rng(77+seed); w=self.noise(size*2.2,seed+31,1.,1)[...,0]*size*bend; v=self.noise(size*2.2,seed+32,1.,1)[...,0]*size*bend; x=self.X[...,0]+w; y=self.Y[...,0]+v; n=64; px,py=r.uniform(.12,.88,(n,n)),r.uniform(.12,.88,(n,n)); i,j=np.floor(x/size).astype(int),np.floor(y/size).astype(int); a=np.full(x.shape,1e9); b=a.copy(); who=np.zeros(x.shape,int)
        for di in (-1,0,1):
            for dj in (-1,0,1):
                p,q=(i+di)%n,(j+dj)%n; d=np.hypot((i+di+px[p,q])*size-x,(j+dj+py[p,q])*size-y); s=d<a; b=np.where(s,a,np.minimum(b,d)); a=np.where(s,d,a); who=np.where(s,p*n+q,who)
        return a,b,who
    def blocks(self,size,seed,bed,joint=.3):
        """Rock breaks along joints into blocks: every column stands out by its own measure, another one per bed; a narrow slit between them. In parts of 1, inward is positive."""
        a,b,who=self.cells(size,seed); r=np.random.default_rng(5+seed); t=r.uniform(0,1,(4096,8)).astype(np.float32)**1.5; big=r.uniform(0,1,4096).astype(np.float32); slit=smooth(.13*size,0.,b-a)[...,None].astype(np.float32); 
        # Only as many beds as there are: per bed one flat picture of the columns, laid out along the height.
        k=((bed//2)%8).astype(np.int8); out=np.empty(k.shape,np.float32)
        for q in range(8): np.copyto(out,(.45*t[:,q])[who][...,None],where=k==q)
        out+=(.55*big)[who][...,None]+slit*joint; return out
# solids: negative inside, in metres
def ell(F,c,s): q=np.sqrt(((F.X-c[0])/s[0])**2+((F.Y-c[1])/s[1])**2+((F.Z-c[2])/s[2])**2); return (q-1)*min(s)
def post(F,c,r,round_=1.): 
    """An upright post with radius r(z) (function of height); round_ < 1 makes it broader along x."""
    return np.hypot((F.X-c[0])*round_,F.Y-c[1])-r(F.Z)
def slab(F,c,hx,hy,turn=0.):
    dx,dy=F.X-c[0],F.Y-c[1]; u=dx*np.cos(turn)+dy*np.sin(turn); v=dy*np.cos(turn)-dx*np.sin(turn); a,b=np.abs(u)-hx,np.abs(v)-hy; return np.hypot(np.maximum(a,0),np.maximum(b,0))+np.minimum(np.maximum(a,b),0)
def line(F,pts,rad):
    """A thick line through points, with a thickness at each."""
    out=None
    for (a,b,ra,rb) in zip(pts[:-1],pts[1:],rad[:-1],rad[1:]):
        a,b=np.asarray(a,np.float32),np.asarray(b,np.float32); d=b-a; t=np.clip(((F.X-a[0])*d[0]+(F.Y-a[1])*d[1]+(F.Z-a[2])*d[2])/(d@d),0,1); q=np.sqrt((F.X-a[0]-t*d[0])**2+(F.Y-a[1]-t*d[1])**2+(F.Z-a[2]-t*d[2])**2)-(ra+(rb-ra)*t); out=q if out is None else melt(out,q,min(ra,rb)*.5)
    return out
def melt(a,b,k): h=np.clip(.5+.5*(b-a)/k,0,1); return b*(1-h)+a*h-k*h*(1-h)
def cut(a,b,k=.5): return -melt(-a,b,k)
def curve(pts,n):
    p=np.asarray(pts,float); t=np.linspace(0,len(p)-1,n); i=np.clip(t.astype(int),0,len(p)-2); f=(t-i)[:,None]; g=lambda k:p[np.clip(k,0,len(p)-1)]
    return .5*((2*g(i))+(-g(i-1)+g(i+1))*f+(2*g(i-1)-5*g(i)+4*g(i+1)-g(i+2))*f**2+(-g(i-1)+3*g(i)-3*g(i+1)+g(i+2))*f**3)

def weather(F,d,bed=1.,thick=2.2,joint=0.,column=5.,rough=.25,size=2.,dip=(0,0),seed=0,low=None):
    """What wind and water do: beds that stand out, blocks that have fallen from between the joints, and a rough skin."""
    amp=1. if low is None else smooth(low[0],low[1],F.Z); L,k=F.layers(thick,seed,dip,number=True); d=d-L*bed*.5*amp-F.layers(thick*.28,seed+5,dip,.2)*bed*.13*amp
    if joint: d=d+(F.blocks(column,seed,k)-.35)*joint*amp+(F.blocks(column*.37,seed+3,k,.2)-.35)*joint*.30*amp
    return d-F.noise(size,seed)*rough*.7-F.noise(size*.3,seed+9)*rough*.3
def scree(F,c,r0,z0,r1,rough=.8,seed=3,stone=2.6):
    """The skirt of fallen stone round a tower: gullies downhill, and blocks that lie on it."""
    x,y=F.X[...,0]-c[0],F.Y[...,0]-c[1]; d=np.hypot(x,y); an=np.arctan2(y,x); top=np.clip((r1-d)/(r1-r0),0,1)**1.3*z0; top=top*(1-.10*np.abs(np.sin(an*7+2*np.sin(an*3)))); return stones(F,top,rough,seed,stone)
def stones(F,top,rough,seed,stone):
    for k,(q,share) in enumerate(((stone,.45),(stone*.5,.55),(stone*.24,.6))):
        a,b,who=F.cells(q,seed+k*7,.1); r=np.random.default_rng(seed+k); on=(r.uniform(0,1,4096)<share)*r.uniform(.5,1.,4096); top=top+np.sqrt(np.clip(1-(a/(.52*q))**2,0,1))*on[who]*q*.34*(top>.15)
    return (F.Z-top[...,None])*.7-F.noise(5.,seed)*rough*.5


# ------------------------------------------------------------------ the red country
@rock("toren_a",(46,38),76,.42,tris=95000,cell=2.6,layer=5.)
def mitten(F):
    """A mitten of rock: a broad hand and a thumb that stands apart, on a skirt of fallen stone."""
    w=F.noise(16,1)*2.6; hand=slab(F,(5,0),15+w*.8,7.5+w*.5,.12)-3.2+smooth(56,70,F.Z)*2.2; hand=np.maximum(hand,F.Z-(68+F.noise(9,2,1.,1)*2.2)); thumb=post(F,(-20.5,2.5),lambda z:6.4-.036*z+.6*np.sin(z*.13)); thumb=np.maximum(thumb,F.Z-(57+F.noise(5,4)*1.)); d=np.minimum(hand,thumb); d=weather(F,d,1.3,6.5,2.6,7.,.45,3.2,low=(8,18)); return melt(d,scree(F,(0,0),20,21,43,stone=3.4),.8)
@rock("toren_b",(17,17),58,.30,tris=52000,cell=1.7,layer=4.)
def spire(F):
    """A totem: thin, tall, on its own."""
    d=post(F,(0,0),lambda z:4.9-.036*z+.45*np.sin(z*.21)+.25*np.sin(z*.47)); two=post(F,(6.4,1.6),lambda z:3.3-.030*z+.3*np.sin(z*.3)); d=np.minimum(np.maximum(d,F.Z-54),np.maximum(two,F.Z-36)); d=weather(F,d,1.15,4.2,1.5,3.6,.30,2.2,low=(4,9)); return melt(d,scree(F,(1,0),6,10.5,16,.5,stone=1.9),.6)
@rock("toren_c",(52,24),58,.42,tris=90000,cell=2.4,layer=5.)
def sisters(F):
    """Three sisters on one foot, each a head shorter than the next."""
    d=None
    for x,y,r,h in ((-26,1,7.4,55),(-6,-2,6.0,46),(9,2,5.4,49),(26,0,8.0,39)):
        q=np.maximum(post(F,(x,y),lambda z,r=r:r-.022*z+.6*np.sin(z*.17+x)),F.Z-h-F.noise(5,int(h))*1.2); d=q if d is None else np.minimum(d,q)
    d=weather(F,d,1.2,5.4,2.0,5.4,.40,2.8,low=(7,15)); return melt(d,stones(F,16*np.clip(1-slab(F,(0,0),30,3)[...,0]/18.,0,1)**1.25,.8,3,3.),.8)
@rock("boog_a",(15,8),17.5,.16,tris=60000,cell=.9,layer=1.1)
def delicate(F):
    """A free arch on a dome of bare rock, high enough for a lorry."""
    c=curve([(-7.2,0,-1),(-6.9,.2,4.),(-6.1,.1,9.),(-3.4,-.1,13.6),(.6,0,15.1),(4.6,.2,13.2),(6.9,.1,8.6),(7.0,-.2,4.6),(7.6,0,-1)],22); r=np.interp(np.linspace(0,1,22),[0,.10,.2,.42,.55,.70,.82,.92,1],[2.7,1.9,1.35,1.5,1.65,1.35,1.0,1.5,2.4]); d=line(F,c,r); return weather(F,d,.46,1.7,.42,2.3,.16,1.3)
@rock("boog_b",(52,17),58,.42,tris=100000,cell=2.4,layer=3.4)
def rainbow(F):
    """The rainbow bridge: a span one flies through."""
    c=curve([(-40,0,-3),(-38,.5,12),(-32,1,28),(-18,0,43),(0,-.5,48.5),(18,0,45),(33,.8,31),(39,.5,13),(41,0,-3)],30); r=np.interp(np.linspace(0,1,30),[0,.12,.28,.45,.55,.72,.88,1],[11,7.6,5.8,4.6,4.4,5.6,8.,11.5]); d=line(F,c,r); return weather(F,d,1.2,5.2,1.9,6.0,.42,3.2)
@rock("boog_c",(27,9),24,.24,tris=70000,cell=1.4,layer=2.)
def windows(F):
    """A fin of rock with two windows; one is his size and one lets a car through."""
    d=np.maximum(slab(F,(0,0),20,1.4,.0)-1.9-F.noise(9,2)*1.1+F.Z*.045,F.Z-(19.5+F.noise(8,5,1.,1)*2.6-np.abs(F.X)*.12)); hole=np.maximum(ell(F,(-8.5,0,4.6),(5.4,30,6.6)),-F.Z-3); two=ell(F,(8.6,0,7.4),(3.9,30,4.6)); three=ell(F,(15.6,0,.6),(1.7,30,2.6)); d=cut(cut(cut(d,hole,.6),two,.6),three,.4); return weather(F,d,.75,2.6,.85,3.4,.24,1.8)
@rock("paddestoel_a",(5.5,5.5),8.2,.11,tris=26000,cell=.7,layer=.9)
def mushroom(F):
    """A mushroom of rock: soft foot, hard hat. Shade for two."""
    foot=post(F,(0,0),lambda z:1.15+.9*np.exp(-np.clip(z,0,9)/.9)+.22*np.sin(z*1.7)); hat=ell(F,(.35,.1,5.9),(4.1,3.6,1.75)); d=melt(np.maximum(foot,F.Z-6),hat,.7); return weather(F,d,.36,.95,.20,1.5,.12,1.1)
@rock("paddestoel_b",(8,5),6.6,.11,tris=30000,cell=.7,layer=.9)
def family(F):
    """Three of them in a row, father, mother and child."""
    d=None
    for x,y,s in ((-4.2,0,1.),(0.6,.6,.78),(4.4,-.3,.52)):
        q=melt(np.maximum(post(F,(x,y),lambda z,s=s:.62*s+.55*s*np.exp(-np.clip(z,0,9)/(.7*s))+.12*np.sin(z*2.2/s)),F.Z-4.6*s),ell(F,(x+.15,y,4.7*s),(2.35*s,2.1*s,1.15*s)),.45*s); d=q if d is None else np.minimum(d,q)
    return weather(F,d,.32,.7,.08,1.3,.09,.9)
@rock("balans",(7.5,7),15.5,.15,tris=42000,cell=.9,layer=1.2)
def balance(F):
    """A house of a stone on a neck no thicker than a door."""
    foot=post(F,(0,0),lambda z:1.05+.14*(6.4-np.clip(z,0,6.4))+2.4*np.exp(-np.clip(z,0,20)/1.2)); foot=np.maximum(foot,F.Z-7.0); d=np.minimum(foot,9.); head=ell(F,(.5,.2,10.5),(5.3,3.9,4.2))-F.noise(4,2)*.35; d=weather(F,d,.42,1.2,.2,1.8,.14,1.3); return melt(d,weather(F,head,.5,1.9,.65,2.8,.16,1.6,seed=4),.35)
@rock("hoodoo_a",(9,7),13.5,.14,tris=70000,cell=.8,layer=1.4)
def hoodoos(F):
    """Goblins: a crowd of thin pillars, each with a hat."""
    r=F.rng; d=None
    for x,y,h,s in ((-5.8,1,8.5,1.),(-2.9,-1.6,11.8,1.15),(-.6,1.9,7.2,.9),(1.4,-.9,9.6,1.05),(3.9,1.4,12.4,1.2),(6.2,-1.2,6.4,.85),(-6.6,-2.8,4.2,.7),(4.6,-3.4,4.6,.75)):
        k=r.uniform(0,6); a=np.maximum(post(F,(x,y),lambda z:s*(.62+.17*np.sin(z*1.35+k)+.12*np.sin(z*2.9+k*2)+.55*np.exp(-np.clip(z,0,20)/1.1))),F.Z-h); a=melt(a,ell(F,(x+.1,y,h+.15),(1.18*s,1.05*s,.68*s)),.25); d=a if d is None else melt(d,a,.35)
    return weather(F,melt(d,scree(F,(0,-.5),5.5,1.3,8.8,.18),.6),.34,.62,.06,1.2,.09,.8)
@rock("olifant",(13,6.5),12.5,.14,tris=70000,cell=.8,layer=1.)
def elephant(F):
    """From one side it is only a rock with a hole. From the other side it is an elephant that drinks."""
    d=ell(F,(3.0,0,6.7),(5.6,3.0,3.7)); 
    for x,y in ((6.2,1.2),(6.3,-1.3),(.4,1.3),(.3,-1.2)): d=melt(d,post(F,(x,y),lambda z:1.12+.22*np.exp(-np.clip(z,0,9)/.7)),.9) if False else melt(d,np.maximum(post(F,(x,y),lambda z:1.12+.25*np.exp(-np.clip(z,0,9)/.7)),F.Z-6.),.9)
    d=melt(d,ell(F,(-3.7,0,8.7),(2.5,2.0,2.4)),1.1); trunk=curve([(-5.2,0,8.6),(-7.3,0,7.6),(-8.6,0,5.2),(-9.0,0,2.6),(-9.5,0,-.6)],10); d=melt(d,line(F,trunk,np.linspace(1.35,.72,10)),.7)
    for s in (-1,1): d=melt(d,ell(F,(-2.2,s*2.35,8.5),(1.75,.42,2.1)),.35); d=melt(d,line(F,curve([(-5.3,s*1.1,7.4),(-6.6,s*1.45,6.1),(-7.7,s*1.35,6.0)],5),np.linspace(.42,.16,5)),.2)
    d=weather(F,d,.34,1.25,.22,2.2,.10,1.1,dip=(.05,0)); return melt(d,line(F,[(8.0,0,8.2),(9.0,.1,6.4),(9.1,.1,3.8)],[.5,.34,.42]),.35)
@rock("plaat_a",(3.6,2.6),1.9,.075,tris=9000,low=-.6,cell=.5,layer=.6)
def slabs(F): d=np.maximum(slab(F,(0,0),2.3,1.3,.2)-.35-F.noise(2.,1)*.3,np.abs(F.Z-.35)-.75); d=np.minimum(d,np.maximum(slab(F,(-.6,.2),1.3,.8,.7)-.25-F.noise(1.4,2)*.2,np.abs(F.Z-1.2)-.28)); return weather(F,d,.13,.5,.20,1.1,.05,.7)
@rock("plaat_b",(2.6,2.4),2.5,.07,tris=8000,low=-.6,cell=.5,layer=.6)
def lump(F): d=np.maximum(slab(F,(0,0),.9,.7,.5)-.75-F.noise(1.7,3)*.35+.12*F.Z,F.Z-1.75-F.noise(1.2,4)*.2); return weather(F,d,.2,.6,.26,.9,.06,.7)


# Pieces of cliff that lie against the steps of the canyon: the front looks along +x, the land behind it rises 2.5 to 1 through the origin at half height; both ends and the back lie in the land.
def cliff(F,high,lean,bump,own,**k):
    w=F.noise(15,own,1.,1)*bump+F.noise(6,own+1,1.,1)*bump*.35; under=np.maximum(0,-F.Z-.6*w); front=high*lean*.5+1.6-lean*np.maximum(F.Z,0)+w-10.*smooth(14.,21.,np.abs(F.Y+2.*w))-1.15*under-.09*under**2;      # below its foot it runs back into the wall: a piece high on a steep slope has no flat underside
    d=np.maximum((F.X-front)*.92,F.Z-(high+1.+F.noise(11,own+2,1.,1)*1.6-.12*np.maximum(0,F.X+8))); return weather(F,d,**k)
@rock("wand_a",(17,23),39,.34,tris=52000,low=-7.,cell=3.,layer=5.)
def cliff_a(F):
    """Three thick beds, broken into blocks, with ledges between them."""
    return cliff(F,34,.40,1.8,11,bed=2.5,thick=6.2,joint=2.7,column=6.4,rough=.45,size=3.,seed=21)
@rock("wand_b",(17,23),39,.34,tris=52000,low=-7.,cell=3.,layer=5.)
def cliff_b(F):
    """The same with a deep hollow in the middle: old cliff dwellings would fit in it."""
    d=cliff(F,34,.40,2.6,12,bed=2.1,thick=4.4,joint=2.2,column=5.2,rough=.45,size=3.,seed=22); return cut(d,ell(F,(6.4,1.5,11.5),(8.5,8.6,5.2)),1.)
@rock("wand_c",(17,23),39,.34,tris=52000,low=-7.,cell=3.,layer=5.)
def cliff_c(F):
    """Organ pipes: tall pillars that stand loose from the wall."""
    d=cliff(F,34,.40,1.2,13,bed=1.3,thick=8.5,joint=3.6,column=4.4,rough=.4,size=2.6,seed=23); p=post(F,(9.4,-7.),lambda z:2.7-.030*z+.3*np.sin(z*.4)); q=post(F,(8.2,6.5),lambda z:2.2-.028*z+.3*np.sin(z*.5+1)); two=np.maximum(np.minimum(np.maximum(p,F.Z-25),np.maximum(q,F.Z-19)),-F.Z-2.2); return np.minimum(d,weather(F,two,1.0,2.8,.8,2.4,.25,2.,seed=24))
@rock("wand_d",(14,20),18,.24,tris=36000,low=-5.,cell=2.4,layer=3.)
def cliff_d(F):
    """A low step: two beds and what fell from them."""
    d=cliff(F,13,.62,1.4,14,bed=1.7,thick=3.4,joint=1.8,column=4.2,rough=.32,size=2.2,seed=25)
    for x,y,q in ((8.6,-6,1.5),(9.6,1.5,1.1),(8.2,8.,1.8),(10.4,-1.5,.7)): d=np.minimum(d,weather(F,slab(F,(x,y),q*.55,q*.4,x)-.4*q+np.maximum(0,F.Z-q*.7)*1.0,.25,.8,.3,1.5,.1,1.))
    return d


# The last piece of a wall: its front bends back on both sides until it is gone into the slope. No end that looks sawn off; a wall stops as a bastion, and a piece that stands alone is a bulge of rock.
def bastion(F,high,lean,bump,own,**k):
    w=F.noise(15,own,1.,1)*bump+F.noise(6,own+1,1.,1)*bump*.35; under=np.maximum(0,-F.Z-.6*w); t=np.clip((np.abs(F.Y+1.4*w)-(3.5 if high>20 else 3.))/(17.5 if high>20 else 15.5),0,1); back=1-np.sqrt(np.maximum(0,1-t*t))
    front=high*lean*.5+1.6-lean*np.maximum(F.Z,0)+w-(high*lean*.5+(21. if high>20 else 18.))*back-1.15*under-.09*under**2
    d=np.maximum((F.X-front)*(.92-.25*t),F.Z-(high+1.+F.noise(11,own+2,1.,1)*1.6-.12*np.maximum(0,F.X+8)-high*.24*t*t)); return weather(F,d,**k)
@rock("wand_e",(17,23),39,.34,tris=52000,low=-7.,cell=3.,layer=5.)
def cliff_e(F):
    """The high wall ends in a bastion."""
    return bastion(F,34,.40,1.9,15,bed=2.2,thick=6.,joint=2.9,column=5.6,rough=.45,size=3.,seed=31)
@rock("wand_f",(14,20),18,.24,tris=36000,low=-5.,cell=2.4,layer=3.)
def cliff_f(F):
    """And the low step."""
    d=bastion(F,13,.62,1.3,16,bed=1.5,thick=3.2,joint=1.8,column=4.,rough=.32,size=2.2,seed=28)
    for x,y,q in ((8.9,-3.5,1.3),(9.4,2.2,.9),(6.6,7.6,1.5)): d=np.minimum(d,weather(F,slab(F,(x,y),q*.55,q*.4,x)-.4*q+np.maximum(0,F.Z-q*.7)*1.0,.25,.8,.3,1.5,.1,1.))
    return d


# The back of a piece of cliff. It was the flat wall of the box the piece is thought in; most lie deep in the land, but on a thin ridge 725 of the 5413 stick out behind, and there stood great cubes against
# the sky. Now it is rock like the front: hollow and swelling, in beds and blocks, round at both ends and at the head, and drawn in below its foot. The front and the boxes that stop him stay what they were.
BACK=dict(a=dict(bed=2.2,thick=6.2,joint=2.5,column=6.4),b=dict(bed=2.,thick=4.4,joint=2.2,column=5.2),c=dict(bed=1.5,thick=8.5,joint=3.2,column=4.4),d=dict(bed=1.4,thick=3.4,joint=1.7,column=4.2),e=dict(bed=2.1,thick=6.,joint=2.7,column=5.6),f=dict(bed=1.4,thick=3.2,joint=1.7,column=4.))
def behind(F,d,which):
    hx,hy,top=-float(F.x[0]),-float(F.y[0]),34. if which in "abce" else 13.; m=hx/17.; w=(F.noise(15,71,1.,1)*1.9+F.noise(6,72,1.,1)*.8)*m; a=np.abs(F.Y+1.5*w)/hy
    front=np.where(d<0,np.broadcast_to(F.X,F.shape),-99.).max(0); front=ndimage.gaussian_filter(np.maximum(front,-hx-6.),2.2/F.h)[None]      # where the front lies, so that it is never cut
    x=-hx+4.2*m+w+m*(8.*smooth(.40,1.,a)+5.5*smooth(.30*top,1.08*top,F.Z)+.95*np.maximum(0.,2.5-F.Z)); x=np.minimum(x,np.maximum(front-4.2+3.*smooth(.84,1.,np.abs(F.Y)/hy),-hx+2.6*m))
    return np.maximum(d,weather(F,(x-F.X)*.9,rough=.45,size=3.,seed=60+ord(which),**BACK[which]))


exec(compile((HERE/"zuid_rots_meer.py").read_text(),"zuid_rots_meer.py","exec"))


# ------------------------------------------------------------------ out
def boxes(F,d,cell,layer):
    """The solid as upright boxes: per layer the full cells, joined into rectangles, and equal rectangles of layers above each other into one."""
    h=F.h; sx,sy,sz=max(1,round(cell/h)),max(1,round(cell/h)),max(1,round(layer/h)); z0=int(np.searchsorted(F.z,-.5*layer)); live={}; done=[]
    full=(d<0)
    for k in range(z0,F.shape[2]-1,sz):
        s=full[:,:,k:k+sz].mean(2); nx,ny=s.shape[0]//sx,s.shape[1]//sy; g=s[:nx*sx,:ny*sy].reshape(nx,sx,ny,sy).mean((1,3))>.46; lo,hi=F.z[k],F.z[min(k+sz,F.shape[2]-1)]; now={}
        used=np.zeros_like(g)
        for i in range(nx):
            for j in range(ny):
                if not g[i,j] or used[i,j]: continue
                j1=j
                while j1+1<ny and g[i,j1+1] and not used[i,j1+1]: j1+=1
                i1=i
                while i1+1<nx and g[i1+1,j:j1+1].all() and not used[i1+1,j:j1+1].any(): i1+=1
                used[i:i1+1,j:j1+1]=True; now[(i,i1,j,j1)]=1
        for r in list(live):
            if r not in now: done.append((r,*live.pop(r)))
        for r in now: live[r]=(live[r][0],hi) if r in live else (lo,hi)
    done+=[(r,*v) for r,v in live.items()]; out=[]
    for (i,i1,j,j1),lo,hi in done: x0,x1=F.x[0]+i*sx*h,F.x[0]+(i1+1)*sx*h; y0,y1=F.y[0]+j*sy*h,F.y[0]+(j1+1)*sy*h; out.append([(x0+x1)/2,(y0+y1)/2,(x1-x0)/2,(y1-y0)/2,-20. if lo<=.6*layer else lo,hi])
    return [[round(float(v),2) for v in b] for b in out]
def mesh(F,d,want):
    d=d.astype(np.float32); d[:,:,0]=np.maximum(d[:,:,0],F.h)      # closed below
    for s in ((0,),(-1,)): d[s[0],:,:]=np.maximum(d[s[0],:,:],F.h); d[:,s[0],:]=np.maximum(d[:,s[0],:],F.h)
    d[:,:,-1]=np.maximum(d[:,:,-1],F.h); lab,n=ndimage.label(d<0)
    if n>1: size=ndimage.sum(np.ones_like(d),lab,range(1,n+1)); keep=np.argsort(size)[::-1]; bad=[i+1 for i in keep if size[i]<size.max()*.02]; d[np.isin(lab,bad)]=F.h
    g=vdb.FloatGrid(9.); g.copyFromArray(np.clip(d,-6*F.h,6*F.h).astype(np.float64)); p,t,q=g.convertToPolygons(0.,0.); p=np.asarray(p,float)*F.h+[F.x[0],F.y[0],F.z[0]]; tri=np.concatenate([np.asarray(t).reshape(-1,3),np.asarray(q)[:,[0,1,2]],np.asarray(q)[:,[0,2,3]]]) if len(q) else np.asarray(t)
    import bpy
    for o in list(bpy.data.objects): bpy.data.objects.remove(o,do_unlink=True)
    me=bpy.data.meshes.new("m"); me.vertices.add(len(p)); me.vertices.foreach_set("co",p.astype(np.float32).ravel()); me.loops.add(len(tri)*3); me.loops.foreach_set("vertex_index",tri.astype(np.int32).ravel()); me.polygons.add(len(tri)); me.polygons.foreach_set("loop_start",(np.arange(len(tri))*3).astype(np.int32)); me.polygons.foreach_set("loop_total",np.full(len(tri),3,np.int32)); me.update()
    ob=bpy.data.objects.new("m",me); bpy.context.scene.collection.objects.link(ob); bpy.context.view_layer.objects.active=ob; ob.select_set(True)
    if len(tri)>want: m=ob.modifiers.new("d","DECIMATE"); m.ratio=want/len(tri); bpy.ops.object.modifier_apply(modifier="d")
    me=ob.data; me.calc_loop_triangles(); V=np.empty(len(me.vertices)*3,np.float32); me.vertices.foreach_get("co",V); V=V.reshape(-1,3); T=np.empty(len(me.loop_triangles)*3,np.int32); me.loop_triangles.foreach_get("vertices",T); T=T.reshape(-1,3)
    # Normals from the solid itself: finer than the triangles are.
    at=((V-[F.x[0],F.y[0],F.z[0]])/F.h).T; G=[ndimage.map_coordinates(np.gradient(d,axis=a),at,order=1,mode="nearest") for a in range(3)]; N=np.stack(G,1); N/=np.maximum(np.linalg.norm(N,axis=1,keepdims=True),1e-6)
    fn=np.cross(V[T[:,1]]-V[T[:,0]],V[T[:,2]]-V[T[:,0]]); s=(fn*N[T].sum(1)).sum(1)<0; T[s]=T[s][:,[0,2,1]]
    # Shade: how much rock stands round a point.
    near=ndimage.uniform_filter((d<0).astype(np.float32),int(max(3,round(1.4/F.h)))|1); wide=ndimage.uniform_filter((d<0).astype(np.float32),int(max(5,round(5./F.h)))|1); ao=np.clip(1.55-1.05*ndimage.map_coordinates(near,at,order=1,mode="nearest")-.55*ndimage.map_coordinates(wide,at,order=1,mode="nearest"),.12,1.)
    return V.astype(float),T,N,ao
def write():
    """The boxes of all rocks as a table for the game. Written from the book, so that making one rock keeps the others."""
    # The way into Unreal turns y round (right hand to left hand): in the game the model stands mirrored, so its boxes do too.
    b=json.loads(BOOK.read_text()); L=["// Made by Tools/nature/zuid_rots.py: what is solid of every rock, in metres and in its own directions: x, y, half, half, from, to.","namespace zuid { struct RockBox { float x,y,hx,hy,low,top; };"]
    for n in sorted(b): L.append("inline constexpr RockBox Rock_%s[]={%s};"%(n,",".join("{%s}"%",".join("%gf"%v if v!=int(v) else "%d.f"%v for v in (q[0],-q[1] or 0.,*q[2:])) for q in b[n]["boxes"])))
    L.append("struct RockSort { const char* name; const RockBox* box; int n; float wide,high; };\ninline constexpr RockSort RockKinds[]={"+",".join('{"%s",Rock_%s,%d,%.1ff,%.1ff}'%(n,n,len(b[n]["boxes"]),b[n]["wide"],b[n]["high"]) for n in sorted(b))+"};\n}"); INL.write_text("\n".join(L)+"\n")
def main():
    import grow; todo=[a for a in (sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else [])]; OUT.mkdir(parents=True,exist_ok=True); BOOK.parent.mkdir(parents=True,exist_ok=True)
    for name,(f,k) in MADE.items():
        if todo and not any(name.startswith(t) for t in todo): continue
        import time; t0=time.time(); F=Field(name,**k); d=np.broadcast_to(f(F),F.shape).copy(); t1=time.time(); V,T,N,ao=mesh(F,behind(F,d,name[5:]) if name.startswith("wand_") else d,int(k["tris"]*(1.35 if name.startswith("wand_") else 1))); t2=time.time(); B=[[round(float(v),2) for v in b] for b in k["solid"]()] if k["solid"] else boxes(F,d,k["cell"],k["layer"]); p=grow.Plant(1); uv=np.stack([V[:,0]*.1,V[:,2]*.1],1); p.add("strata_"+k["skin"],V,T,N,uv,None,np.stack([ao,np.ones(len(V))],1)); n=grow.export(p,"stone_rots_"+name,OUT)
        import fcntl
        with open(str(BOOK)+".lock","w") as lk: fcntl.flock(lk,fcntl.LOCK_EX); b=json.loads(BOOK.read_text()) if BOOK.exists() else {}; b[name]=dict(boxes=B,wide=round(float(np.abs(V[:,:2]).max()),1),high=round(float(V[:,2].max()),1)); BOOK.write_text(json.dumps(b)); write()
        c=np.clip(.75+.35*np.sin(V[:,2]*1.1+1.7*np.sin(V[:,2]*.37)),.5,1.2)[:,None]*np.array([dict(rood=(.52,.19,.085),klei=(.42,.17,.08),kopje=(.42,.33,.25),zwart=(.045,.043,.048),kalk=(.50,.48,.42)).get(k["skin"],(.4,.38,.35))]); o=np.concatenate([V,N,c,ao[:,None],np.zeros((len(V),1))],1)[T.ravel()].astype(np.float32); t=ROOT/"tmp"/"tri"/("stone_rots_"+name+".tri"); t.parent.mkdir(parents=True,exist_ok=True); h=open(t,"wb"); h.write(np.int32(len(T)).tobytes()); h.write(o.tobytes()); h.close()
        print("ROCK %-14s %6d triangles %4d boxes  grid %s  %.0f wide %.0f high  %.0f+%.0f+%.0f s"%(name,n,len(B),F.shape,np.abs(V[:,:2]).max(),V[:,2].max(),t1-t0,t2-t1,time.time()-t2),flush=True)
main()
