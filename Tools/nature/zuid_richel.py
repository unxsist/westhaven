"""Where on the great rocks something can hold on: the spots for `Ledges()` in IslandZuidHart.cpp, with the height of the REAL rock.

  zuid_richel.py <folder with .tri> [second folder: only spots on which both shapes agree]   ->  Source/Eiland/IslandZuidRichel.inl

The boxes of IslandZuidRots.inl are blocks of three by three by five metres: good for bumping into, but a plant on top of a box hung metres above the rock, or was sunk into it.
So: the boxes say where it is open to the sky, the shape itself says how high it is. Every spot has three places close together, so that two copies of one rock do not wear the same plants."""
import re,sys
from collections import defaultdict
from pathlib import Path
import numpy as np
H=Path(__file__).resolve().parents[2]; dirs=[Path(a) for a in sys.argv[1:]]
s=(H/"Source/Eiland/IslandZuidRots.inl").read_text()
box={m.group(1):np.array([[float(x.rstrip("f")) for x in b.split(",")] for b in re.findall(r"\{([^{}]+)\}",m.group(2))]) for m in re.finditer(r"RockBox Rock_(\w+)\[\]\s*=\s*\{(.*?)\};",s,re.S)}
kinds=[k for k in re.findall(r'\{"(\w+)",Rock_(\w+),\d+,',s) if k[0].startswith(("karst","wand")) or k[0]=="zaal"]

class Shape:
    def __init__(o,f):
        d=np.fromfile(f,np.float32,offset=4).reshape(-1,3,11)[:,:,:3].astype(float); d[...,1]*=-1; o.t=d; o.cell=defaultdict(list)      # the way into the engine turns y round
        a=np.floor(d[...,:2].min(1)).astype(int); b=np.floor(d[...,:2].max(1)).astype(int)
        for i,(p,q) in enumerate(zip(a.tolist(),b.tolist())):
            for x in range(p[0],q[0]+1):
                for y in range(p[1],q[1]+1): o.cell[x,y].append(i)
    def under(o,x,y,top):      # the rock that lies open to the sky at (x,y), not above `top`; None: no rock, or rock over it
        i=o.cell.get((int(np.floor(x)),int(np.floor(y))));
        if not i: return None
        t=o.t[i]; a,b,c=t[:,0],t[:,1],t[:,2]; q=(b[:,0]-a[:,0])*(c[:,1]-a[:,1])-(b[:,1]-a[:,1])*(c[:,0]-a[:,0]); q=np.where(abs(q)<1e-9,np.nan,q)
        u=((x-a[:,0])*(c[:,1]-a[:,1])-(y-a[:,1])*(c[:,0]-a[:,0]))/q; v=((b[:,0]-a[:,0])*(y-a[:,1])-(b[:,1]-a[:,1])*(x-a[:,0]))/q; on=(u>=-1e-6)&(v>=-1e-6)&(u+v<=1+1e-6); z=a[:,2]+u*(b[:,2]-a[:,2])+v*(c[:,2]-a[:,2]); z=np.sort(z[on])[::-1]
        low=z[z<=top]
        return None if not len(low) or ((z>low[0]+.3)&(z<low[0]+3.4)).any() else float(low[0])

out=["// Made by Tools/nature/zuid_richel.py: spots on the great rocks where something can grow, on the real rock. Three places each (x y z in centimetres), how wide it is there, whether it is the crown.",
     "namespace zuid { struct RockSpot { short at[3][3]; unsigned char room,crown; };"]; names=[]
for n,(name,arr) in enumerate(kinds):
    files=[f for f in (d/("stone_rots_%s.tri"%name) for d in dirs) if f.exists()]; S=[Shape(f) for f in files]; B=box[arr]; high=B[:,5].max(); dice=np.random.default_rng(100+n); rows=[]; all_=0; gone=0; gap=[]
    covered=lambda x,y,z: bool(((B[:,5]>z+.5)&(B[:,4]<z+3.2)&(abs(x-B[:,0])<B[:,2]+.25)&(abs(y-B[:,1])<B[:,3]+.25)).any())
    for b in B:
        nx,ny=max(1,int(b[2])),max(1,int(b[3]))
        for u in range(nx):
            for v in range(ny):
                x=b[0]-b[2]+b[2]*(2*u+1)/nx; y=b[1]-b[3]+b[3]*(2*v+1)/ny
                if covered(x,y,b[5]): continue
                room=0
                for r in range(1,5):
                    if any(covered(x+r*np.cos(k*.7854),y+r*np.sin(k*.7854),b[5]) for k in range(8)): break
                    room=r
                all_+=1; good=[]
                for _ in range(9):
                    p,q=x+(dice.random()-.5)*1.5,y+(dice.random()-.5)*1.5; z=[o.under(p,q,b[5]+1.6) for o in S]
                    if any(w is None for w in z) or max(z)-min(z)>.5 or min(z)<b[5]-6.: continue
                    good.append((p,q,min(z)))
                    if len(good)==3: break
                if not good: gone+=1; continue
                gap+=[b[5]-g[2] for g in good]; good=(good*3)[:3]; rows.append("{{%s},%d,%d}"%(",".join("{%d,%d,%d}"%tuple(round(c*100) for c in g) for g in good),room,b[5]>high*.72))
    out.append("inline constexpr RockSpot Spots_%s[]={%s};"%(name,",".join(rows))); names.append('{"%s",Spots_%s,%d}'%(name,name,len(rows)))
    print("%-10s %d shapes, %4d spots, %3d without rock; box above the rock: middle %.1f, more than 2 m %d%%"%(name,len(S),all_,gone,np.median(gap),100*(np.array(gap)>2).mean()),flush=True)
out.append("struct RockSpots { const char* name; const RockSpot* at; int n; }; inline constexpr RockSpots Spots[]={%s}; }"%",".join(names)); (H/"Source/Eiland/IslandZuidRichel.inl").write_text("\n".join(out)+"\n"); print((H/"Source/Eiland/IslandZuidRichel.inl").stat().st_size,"bytes")
