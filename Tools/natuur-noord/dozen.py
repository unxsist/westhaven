"""dozen.py: what is solid of every wonder of the north, out of its own triangles (tmp/tri): Source/Eiland/IslandNoordDozen.inl. Upright boxes in metres, in the directions of the model AS IT STANDS IN THE GAME (y turned round).
A cell is solid when a hard triangle runs through it or when the open air cannot reach it; so a cave, a hollow tree and a gate stay open. Leaves never count."""
import sys,numpy as np
from pathlib import Path
R=Path(__file__).resolve().parents[2]
# name: cell, layer, how high it matters (above that: nothing), what is hard ("all" or without leaves)
WANT=dict(tree_reus_hol=(.45,.7,9.),tree_reus_poort=(.6,.9,14.),trunk_reus=(.6,.6,11.),stump_reus=(.6,.6,9.),tree_boot=(.4,.6,3.4),trunk_burcht=(.45,.35,3.),trunk_dam=(.45,.35,3.),trunk_wrak=(.4,.45,4.),
 stone_wiebel_voet=(.35,.3,3.),stone_wiebel_kop=(.35,.4,3.),stone_hunebed=(.35,.35,4.),stone_spleet=(.5,.5,6.),stone_termiet_a=(.35,.6,4.),stone_termiet_b=(.35,.6,3.),stone_mieren=(.4,.35,2.),stone_man_a=(.35,.6,3.),stone_man_b=(.35,.6,3.),
 stone_kring_a=(.3,.7,3.),stone_kring_b=(.3,.7,3.),stone_kring_c=(.3,.7,3.),stone_lantaarn=(.3,.7,2.),bot_walvis=(.4,.5,3.),bot_gewei=(.3,.6,3.6),
 ijs_grot=(.7,.7,9.),ijs_val=(.6,.8,16.),ijs_val_rots=(.5,.6,5.),ijs_muur_a=(1.,1.4,18.),ijs_muur_b=(1.,1.4,18.),ijs_muur_c=(1.,1.4,18.),ijs_blok_a=(.4,.5,2.),ijs_blok_b=(.3,.4,2.),ijs_mammoet=(.45,.5,5.),
 ijs_schots_a=(.45,.6,1.),ijs_schots_b=(.4,.6,1.),ijs_schots_c=(.6,.6,1.),ijs_berg_a=(.9,1.,14.),ijs_berg_b=(.7,.8,8.),ijs_kloof_a=(.45,.35,3.6),ijs_kloof_b=(.45,.35,2.8),ijs_kloof_c=(.45,.35,2.),tree_nesten=(.4,.8,4.),tree_blauweregen=(.4,.8,3.2))
def grid(name,cell,layer,high):
    a=np.fromfile(R/"tmp"/"tri"/(name+".tri"),np.float32,offset=4).reshape(-1,3,11); a=a[a[:,:,10].max(1)<.5]; P=a[:,:,:3].astype(float); P[:,:,1]*=-1
    P=P[(P[:,:,2].min(1)<high)]; lo=P.reshape(-1,3).min(0); hi=P.reshape(-1,3).max(0); lo[2]=max(lo[2],-1.2 if not name.startswith("ijs_berg") else -5.); hi[2]=min(hi[2],high)
    step=np.array([cell/2,cell/2,layer/2]); org=np.floor(lo/step)*step-step*2; n=np.ceil((hi-org)/step).astype(int)+3; n+=n%2; G=np.zeros(n,bool)
    # Points all over every triangle, close enough that none slips through a cell.
    e=np.linalg.norm(np.stack([P[:,1]-P[:,0],P[:,2]-P[:,0],P[:,2]-P[:,1]],1),axis=2).max(1); k=np.clip(np.ceil(e/(step.min()*.8)).astype(int),1,60)
    for m in np.unique(k):
        Q=P[k==m]; u,v=np.meshgrid(np.arange(m+1)/m,np.arange(m+1)/m); w=(u+v)<=1.0001; u,v=u[w],v[w]
        for c in range(0,len(Q),max(1,2000000//len(u))):
            q=Q[c:c+max(1,2000000//len(u))]; X=(q[:,None,0]*(1-u-v)[None,:,None]+q[:,None,1]*u[None,:,None]+q[:,None,2]*v[None,:,None]).reshape(-1,3); i=np.floor((X-org)/step).astype(int); ok=((i>=0)&(i<n)).all(1); i=i[ok]; G[i[:,0],i[:,1],i[:,2]]=True
    # The open air comes in from the sides and from above, never from below; whatever it does not reach is inside.
    air=np.zeros_like(G); air[:,:,-1]=~G[:,:,-1]; air[[0,-1]]=~G[[0,-1]]; air[:,[0,-1]]=~G[:,[0,-1]]
    while True:
        b=air.copy()
        for ax in range(3):
            s=[slice(None)]*3; t=[slice(None)]*3; s[ax]=slice(1,None); t[ax]=slice(None,-1); b[tuple(s)]|=air[tuple(t)]; b[tuple(t)]|=air[tuple(s)]
        b&=~G
        if (b==air).all(): break
        air=b
    return ~air,G,org,step,P
def kloof(i,cell=.42,step=.36):
    """A crevice is a crack that bends: cells of half a metre would grow into it. Its walls and the snow outside them come from the lines it was drawn with (Tools/nature/ijs_noord.py, kloof): nothing within .86 m of its middle."""
    L,H,W,k=((17.,3.3,4.6,0.),(12.5,2.5,3.7,2.1),(8.5,1.7,2.9,4.4))[i]; X=np.arange(-L/2+cell/2,L/2,cell); Y=np.arange(-W-4.,W+4.,cell); x,y=np.meshgrid(X,Y,indexing="ij"); e=np.clip(1-np.abs(2*x/L)**2.4,0,1); rise=H*e**.72*(.86+.14*np.sin(x*.9+k))
    bend=lambda u:.95*np.sin(u*.62+k)+.34*np.sin(u*1.55+k*2); off=np.min([np.abs(y-bend(x+u))-.0 for u in (-cell/2,0,cell/2)],0); s=np.sign(y-bend(x)); gap=1.12+.16*np.sin(x*1.1+s+k)+(1-e)**2*.9; d=np.maximum(0,off-gap*1.2)/(.35+.65*e**.5); v=np.clip(d/W,0,1)**(1/1.15)
    h=np.where(v<.10,rise+.04+.14*np.sin(v/.10*1.5708),(rise+.18)*np.maximum(0,np.cos(np.clip((v-.10)/.90,0,1)*1.5708))**1.25); h[off<np.maximum(.86+cell/2,gap-.02)]=0; q=np.round(h/step).astype(int); q[h<.16]=0; used=q==0; out=[]
    while (~used).any():      # the largest patch of one height first
        best=(0,)
        for z in np.unique(q[~used]):
            g=(q==z)&~used; run=np.zeros(g.shape[1],int)
            for a in range(g.shape[0]):
                run=np.where(g[a],run+1,0); st=[]
                for j in range(len(run)+1):
                    c=run[j] if j<len(run) else 0; at=j
                    while st and st[-1][1]>=c:
                        at,hh=st.pop()
                        if hh*(j-at)>best[0]: best=(hh*(j-at),a-hh+1,a,at,j-1)
                    st.append((at,c))
        n,a,b,j,m=best; used[a:b+1,j:m+1]=True
        if n<2 and h[a,j]<.8: continue
        out.append([(X[a]+X[b])/2,-(Y[j]+Y[m])/2,(X[b]-X[a]+cell)/2,(Y[m]-Y[j]+cell)/2,-20.,h[a:b+1,j:m+1].mean()])
    return [[round(float(c),2) for c in r] for r in out]
def boxes(name,cell,layer,high):
    if name.startswith("ijs_kloof"): return kloof("abc".index(name[-1]))
    full,skin,org,step,P=grid(name,cell,layer,high); up=np.cross(P[:,1]-P[:,0],P[:,2]-P[:,0]); area=np.linalg.norm(up,axis=1)+1e-12; flat=np.abs(up[:,2])/area>.6; M=P.mean(1)[flat]; Ar=area[flat]; n=np.array(full.shape); g=full[:n[0]//2*2,:n[1]//2*2,:n[2]//2*2].reshape(n[0]//2,2,n[1]//2,2,n[2]//2,2).mean((1,3,5))>=.5; live={}; done=[]; z0=org[2]
    for k in range(g.shape[2]):
        lo,hi=z0+k*layer,z0+(k+1)*layer
        if hi<=.05 and not name.startswith("ijs_berg"): continue
        s=g[:,:,k]; used=np.zeros_like(s); now={}
        # the largest rectangle first: fewer, larger boxes
        while True:
            left=s&~used
            if not left.any(): break
            best=(0,); h=np.zeros(left.shape[1],int)
            for i in range(left.shape[0]):
                h=np.where(left[i],h+1,0); st=[]
                for j in range(len(h)+1):
                    c=h[j] if j<len(h) else 0; at=j
                    while st and st[-1][1]>=c:
                        at,hh=st.pop(); ar=hh*(j-at)
                        if ar>best[0]: best=(ar,i-hh+1,i,at,j-1)
                    st.append((at,c))
            _,i,i1,j,j1=best
            used[i:i1+1,j:j1+1]=True
            if best[0]*cell*cell<.12: continue
            now[(i,i1,j,j1)]=1
        for r in list(live):
            if r not in now: done.append((r,*live.pop(r)))
        for r in now: live[r]=(live[r][0],hi) if r in live else (lo,hi)
    done+=[(r,*v) for r,v in live.items()]; out=[]
    for (i,i1,j,j1),lo,hi in done:
        x0,x1=org[0]+i*cell,org[0]+(i1+1)*cell; y0,y1=org[1]+j*cell,org[1]+(j1+1)*cell; lo2=-20. if lo<.55*layer else lo; 
        # Its top lies where the surface is, not where a cell ends: he walks on it.
        near=(M[:,0]>x0)&(M[:,0]<x1)&(M[:,1]>y0)&(M[:,1]<y1)&(M[:,2]>hi-layer)&(M[:,2]<hi+.6*layer); top=min(hi,high)
        if hi<high and near.sum()>2: k=np.argsort(M[near,2]); w=np.cumsum(Ar[near][k]); top=max(float(M[near,2][k][np.searchsorted(w,.6*w[-1])]),lo+.1)
        out.append([(x0+x1)/2,(y0+y1)/2,(x1-x0)/2,(y1-y0)/2,lo2,top])
    return [[round(float(v),2) for v in b] for b in out]
if __name__=="__main__":
    names=[n for n in WANT if n.startswith("ijs_kloof") or (R/"tmp"/"tri"/(n+".tri")).exists()]; L=["// Made by Tools/natuur-noord/dozen.py: what is solid of every wonder of the north, in metres and in its own directions: x, y, half, half, from, to.","struct Box { float x,y,hx,hy,low,top; };"]; rows=[]
    OUT=R/"Source"/"Eiland"/"IslandNoordDozen.inl"; ONLY=sys.argv[1:]; OLD=OUT.read_text() if ONLY else ""      # dozen.py ijs_kloof: only what starts with that, the others stay as they are
    for n in names:
        import re; had=re.search(r"Box_%s\[\]=(\{\{.*?\}\});"%n,OLD); b=[[float(v.replace("f","")) for v in q.split(",")] for q in had.group(1)[2:-2].split("},{")] if had and not n.startswith(tuple(ONLY)) else boxes(n,*WANT[n]); f=lambda v:"%gf"%v if v!=int(v) else "%d.f"%v; L.append("inline constexpr Box Box_%s[]={%s};"%(n,",".join("{%s}"%",".join(f(v) for v in q) for q in b))); wide=max(max(abs(q[0])+q[2],abs(q[1])+q[3]) for q in b); high=max(q[5] for q in b); rows.append('{"%s",Box_%s,%d,%.1ff,%.1ff}'%(n,n,len(b),wide,high)); print("%-20s %4d boxes, %.1f wide, %.1f high"%(n,len(b),wide,high),flush=True)
    L.append("struct Sort { const char* name; const Box* box; int n; float wide,high; };\ninline constexpr Sort Sorts[]={"+",".join(rows)+"};"); OUT.write_text("\n".join(L)+"\n")
