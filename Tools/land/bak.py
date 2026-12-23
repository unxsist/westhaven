"""bak.py <land> <out.inl> <IslandSites.inl>: bakes a land into the game: no file that can be missing in the package. Next to <land>.f32 (heights, float32, a sample every 10 m)
it uses what there is of .maat ("NX NY X0 Y0 step", when the size is not one of the two known ones), .open (how open the sea lies), .biome (a byte per sample), .berg (volcanoes on
their own grid of 4 m, .berg.txt says where) and .rivers (lines).
Heights in 1/32 m as 16 bits, four in a number; how open the sea lies as bytes, one for every 40 m; the biomes as half bytes, one for every 20 m."""
import sys,os,math,numpy as np
from collections import deque
name=sys.argv[1]; h=np.fromfile(name+".f32","<f4"); has=lambda e:os.path.exists(name+e)
if has(".maat"): NX,NY,GX,GY,STEP=[float(v) for v in open(name+".maat").read().split()[:5]]; NX,NY=int(NX),int(NY)
elif len(h)==881*725: NX,NY,GX,GY,STEP=881,725,-4400.,-3620.,10.
elif len(h)==1321*1001: NX,NY,GX,GY,STEP=1321,1001,-6600.,-5000.,10.
else: sys.exit("no size known for %d samples: write a .maat"%len(h))
h=h.reshape(NY,NX)
def near(mask,reach):                                                    # metres to the nearest spot of the mask, good enough (chamfer), and which one it is
    d=np.where(mask,0.,1e9); at=np.where(mask,np.arange(mask.size).reshape(mask.shape),-1)
    for _ in range(int(reach/STEP)+1):
        for dy,dx,c in ((0,1,1.),(0,-1,1.),(1,0,1.),(-1,0,1.),(1,1,1.4142),(1,-1,1.4142),(-1,1,1.4142),(-1,-1,1.4142)):
            t=np.full_like(d,1e9); a=np.full_like(at,-1); ys,yd=(slice(max(0,-dy),NY-max(0,dy)),slice(max(0,dy),NY-max(0,-dy))); xs,xd=(slice(max(0,-dx),NX-max(0,dx)),slice(max(0,dx),NX-max(0,-dx)))
            t[yd,xd]=d[ys,xs]+c*STEP; a[yd,xd]=at[ys,xs]; m=t<d; d[m]=t[m]; at[m]=a[m]
    return d,at
if has(".open"): o=np.fromfile(name+".open","<f4").reshape(NY,NX)
else:                                                                    # of 32 ways, how far one can look over the water: up to 1500 m each
    c=4; H4=h[::c,::c]; sea=H4<=0.; W=np.zeros(H4.shape)
    for k in range(32):
        an=2*math.pi*k/32; free=sea.copy(); run=np.zeros(H4.shape); ny,nx=H4.shape; Y,X=np.mgrid[0:ny,0:nx]
        for r in range(1,int(1500/(c*STEP))+1):
            yy=np.rint(Y+math.sin(an)*r).astype(int); xx=np.rint(X+math.cos(an)*r).astype(int); out=(yy<0)|(xx<0)|(yy>=ny)|(xx>=nx)
            free&=out|sea[np.clip(yy,0,ny-1),np.clip(xx,0,nx-1)]; run+=free
        W+=run*c*STEP/1500./32
    o=np.repeat(np.repeat(np.where(sea,np.clip(W*1.6,0,1),0),c,0),c,1)[:NY,:NX].copy()
b=np.fromfile(name+".berg","<f4").reshape(-1,2,361,361) if has(".berg") else np.zeros((0,2,361,361))
where=[[float(v) for v in l.split()[:2]] for l in open(name+".berg.txt")] if has(".berg.txt") else [[40.,1410.]][:len(b)]
if has(".biome"): bio=np.fromfile(name+".biome","<u1").reshape(NY,NX)
else:                                                                    # a land without biomes: by height and place, only so that everything has something to look at
    Y,X=np.mgrid[0:NY,0:NX]; X=GX+X*STEP; Y=GY+Y*STEP; bio=np.where(h>0,1,0); bio[(h>0)&(h>150)]=3; bio[(h>0)&(np.hypot(X+500,Y+2000)<1100)]=4; bio[(h>0)&(np.hypot(X-1900,Y+1500)<900)]=5; bio[(h>0)&(np.hypot(X-2900,Y-1000)<700)]=7
    bio[(h>0)&(np.hypot(X-760,Y-2130)<700)]=8; bio[(h>0)&(X<-2400)&(Y<0)&(h<150)]=2; bio[(h>0)&(np.hypot(X+3650,Y-2305)<600)]=6; bio[(h>0)&(X<-1500)&(Y>1200)&(h<150)]=9
def words(f,title,a):
    a=a.ravel().view("<u1"); a=np.concatenate([a,np.zeros(-len(a)%8,"<u1")]); u=a.view("<u8"); f.write(f"const unsigned long long {title}[]={{\n")
    for i in range(0,len(u),12): f.write(",".join("0x%xULL"%v for v in u[i:i+12])+",\n")
    f.write("};\n")
s16=lambda z:np.clip(np.round(z*32.),-32767,32767).astype("<i2")
# How open the sea lies counts for the land and the water beside it: spread it out a little, then one sample in every 40 m.
o=np.where(o>0,o,np.nan); g=np.zeros((NY//4+1,NX//4+1),"<u1")
for j in range(g.shape[0]):
    for i in range(g.shape[1]):
        w=o[max(0,j*4-4):j*4+5,max(0,i*4-4):i*4+5]; g[j,i]=0 if np.isnan(w).all() else int(np.nanmean(w)*255)
# The rivers: smooth lines, a point every ten metres or so; the water never climbs. Wide enough to see: 2 to 7 m to each side.
H=lambda x,y:float(h[min(NY-1,max(0,int(round((y-GY)/STEP)))),min(NX-1,max(0,int(round((x-GX)/STEP))))])
skip=[tuple(float(v) for v in l.split()[:2]) for l in open(name+".droog")] if has(".droog") else []       # mouths of rivers that are left out
rivers=[]
import re                                                              # no river through a place with its old ground: it ends beside it
boxes=[[float(q) for q in m.group(1).split(',')[:7]] for m in (re.match(r'\{"\w+",(.*)\},',l.strip()) for l in open(sys.argv[3])) if m]
inside=lambda x,y,more:any(math.hypot(max(0,abs(x-b[5])-b[2]+b[4]),max(0,abs(y-b[6])-b[3]+b[4]))-b[4]<more for b in boxes)
for l in open(name+".rivers") if has(".rivers") else []:
    a=l.split(); v=list(map(float,a[2:])); p=[v[i:i+4] for i in range(0,len(v),4)]
    if a[0]=="mouth" and any(abs(p[0][0]-x)+abs(p[0][1]-y)<60 for x,y in skip): continue
    # a mouth runs on into the open water
    if a[0]=="mouth": q=p[min(3,len(p)-1)]; e=p[0]; d=math.hypot(e[0]-q[0],e[1]-q[1]) or 1; p=[[e[0]+(e[0]-q[0])/d*k,e[1]+(e[1]-q[1])/d*k,-3,p[1][3]] for k in (34,17)]+p
    cut=[inside(r[0],r[1],45) for r in p]
    if a[0]=="side" and any(cut): continue
    if True in cut[4:]: p=p[:4+cut[4:].index(True)]
    if len(p)<16: continue
    area=[max(r[3],p[min(i+2,len(p)-1)][3]) if r[3]==0 else r[3] for i,r in enumerate(p)]
    if a[0]=="mouth": area[:6]=[max(area[:9])]*min(6,len(area))
    for _ in range(6): p=[p[0]]+[[.25*p[i-1][0]+.5*p[i][0]+.25*p[i+1][0],.25*p[i-1][1]+.5*p[i][1]+.25*p[i+1][1],p[i][2],0] for i in range(1,len(p)-1)]+[p[-1]]
    z=[]; low=0.
    for i,r in enumerate(p): low=max(low,min(H(r[0],r[1]),r[2])-.55); z.append(low if a[0]=="side" or i>2 else 0.)      # from the sea up: never lower than below
    # going up it may rise only as fast as the land does behind it: no bed above the ground
    for i in range(len(p)-2,-1,-1): z[i]=min(z[i],z[i+1])
    rivers.append([(r[0],r[1],zz,1.5+4.4*math.sqrt(ar)) for r,zz,ar in zip(p,z,area)])
with open(sys.argv[2],"w") as f:
    f.write("// The land as rivers left it: baked by Tools/land/bak.py out of an erosion simulation (Tools/land/land.cpp, the design is westhaven.txt). Included by IslandShape.cpp.\n")
    f.write(f"constexpr int GridW={NX},GridH={NY}; constexpr double GridX={GX},GridY={GY},GridStep={STEP};\n"); words(f,"Grid",s16(h))
    f.write(f"constexpr int OpenW={g.shape[1]},OpenH={g.shape[0]}; constexpr double OpenStep=40.;\n"); words(f,"OpenGrid",g)
    # The biomes run on under the water beside them, so that a beach and the bottom of a bay know where they belong.
    _,at=near(bio>0,500.); full=np.where(at>=0,bio.ravel()[np.maximum(at,0)],0)[::2,::2]; f.write(f"constexpr int BiomeW={full.shape[1]},BiomeH={full.shape[0]}; constexpr double BiomeStep={2*STEP};\n")
    q=full.ravel().astype("<u1"); q=np.concatenate([q,np.zeros(-len(q)%2,"<u1")]); words(f,"BiomeGrid",(q[::2]|(q[1::2]<<4)).astype("<u1"))
    # What the sea bed is made of: 1 coral reef, 2 white sand, 3 kelp, 4 pack ice above it, 5 mud flat (the generator's 16..20).
    zee=np.fromfile(name+".zee","<u1").reshape(NY,NX)[::2,::2] if has(".zee") else np.zeros(full.shape,"<u1"); zee=np.where((zee>=16)&(zee<=20),zee-15,0).astype("<u1")
    q=zee.ravel(); q=np.concatenate([q,np.zeros(-len(q)%2,"<u1")]); words(f,"BedGrid",(q[::2]|(q[1::2]<<4)).astype("<u1"))
    f.write(f"constexpr int Bergs={len(b)},BergN=361; constexpr double BergStep=4.; constexpr double BergAt[][2]={{"+",".join("{%g,%g}"%tuple(w) for w in where)+("{0,0}" if len(b)==0 else "")+"};\n")
    words(f,"BergGrid",s16(b[:,0]) if len(b) else np.zeros(4,"<i2")); words(f,"BergLava",np.clip(b[:,1]*255,0,255).astype("<u1") if len(b) else np.zeros(8,"<u1"))
    f.write("struct Bed_ { float x,y,z,half; int river; };      // from the mouth up: where, how high the water, half its width\nconst Bed_ RiverBeds[]={\n")
    for n,r in enumerate(rivers):
        f.write(" ".join("{%.1ff,%.1ff,%.2ff,%.2ff,%d},"%(*q,n) for q in r)+"\n")
    f.write("};\n")
print(len(rivers),"rivers",sum(len(r) for r in rivers),"points; top",h.max())
for r in rivers: print(" ",[int(v) for v in r[0][:2]],"to",[int(v) for v in r[-1][:2]],"steepest",round(max((r[i+1][2]-r[i][2])/max(1,math.hypot(r[i+1][0]-r[i][0],r[i+1][1]-r[i][1])) for i in range(len(r)-1)),2),"wide",round(2*r[2][3],1))
