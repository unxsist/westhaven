"""tri.py names...: my models as plain coloured triangles for the viewer (obj/bekijk), without Blender. Lands in tmp/tri/. Prints triangles and size."""
import sys,time,runpy,hashlib
from pathlib import Path
import numpy as np
from PIL import Image
R=Path(__file__).resolve().parents[2]; sys.path.insert(0,str(R/"Tools"/"nature")); m=runpy.run_path(str(R/"Tools"/"nature"/"noord.py"),run_name="x"); grow=m["grow"]; ART=R/"Art"/"Land"; lin=lambda c:(np.asarray(c,float)/255.)**2.2
KEY=dict(bark_reus="reus",bark_reus_in="reus",bark_sakura="sakura",bark_oud="oud",bark_dood="oud",bark_mos="oud",bark_pine="oud",bark_smooth="sakura",bark_oak="oud"); TINT=dict(bark_dood=(2.6,2.7,2.8),bark_pine=(1.5,1.2,1.),bark_smooth=(2.2,2.2,2.),bark_mos=(.8,1.2,.4),bark_reus=(2.,1.6,1.4)); SKIN={}
names={i:n for n,i in grow.COLUMN.items()}; end=lambda k:np.array([lin([(grow.PAINTS.get(names.get(i),(0xff00ff,0xff00ff))[k]>>s)&255 for s in (16,8,0)]) for i in range(grow.WIDE)])**(1/2.2); LO,HI=end(0),end(1); (R/"tmp"/"tri").mkdir(exist_ok=True)
def steen(p,i):
    """Stand-in for the scanned stones: only here in the viewer."""
    r=p.rng; k=26; a,b=np.meshgrid(np.linspace(0,2*np.pi,2*k),np.linspace(0,np.pi,k)); d=np.stack([np.cos(a)*np.sin(b),np.sin(a)*np.sin(b),np.cos(b)],-1); h=1+sum(np.sin((d@r.normal(0,1.6+j,3))*1.6+r.uniform(0,6))*.13/(1+j*.6) for j in range(5)); V=(d*h[...,None]*[.85,.7,.55]+[0,0,.2]).reshape(-1,3); g=np.arange((k-1)*2*k).reshape(k-1,2*k)[:,:-1].ravel(); T=np.concatenate([np.stack([g,g+2*k,g+1],1),np.stack([g+1,g+2*k,g+2*k+1],1)]); N=V-[0,0,.2]; N/=np.linalg.norm(N,axis=1)[:,None]+1e-9
    p.add("grow",V,T,N,np.stack([np.full(len(V),(grow.COLUMN["krijt" if "krijt" in grow.COLUMN else "mos"]+.5)/grow.WIDE),.35+.2*N[:,2]],1),np.zeros((len(V),2)),np.ones((len(V),2)))
ALL={**{n:(lambda p,i,f=v[0],kw=v[2]:f(p,i,**kw),v[1]) for n,v in m["OLD"]["MADE"].items()},**m["MADE"],"stone_moss_a2":(steen,0),"stone_moss_b5":(steen,1)}
for n,(f,i) in ALL.items():
    if n not in sys.argv[1:] and not any(n.startswith(a) and a not in ALL for a in sys.argv[1:]): continue
    t=time.time(); p=m["Plant"](100+int(hashlib.md5(n.encode()).hexdigest()[:4],16)); f(p,i); out=[]; tris={}
    for slot,(V,T,N,A,B,C) in p.merged().items():
        if not np.isfinite(V).all(): print("NOT A NUMBER",n,slot)
        tris[slot]=len(T)
        if slot.startswith("bark"): key=KEY.get(slot,"oud"); im=SKIN.setdefault(key,np.asarray(Image.open(ART/"Bark"/("T_bark_%s_D.jpg"%key)).convert("RGB").resize((256,256)))); u=A%1.; c=lin(im[np.clip(((1-u[:,1])*255).astype(int),0,255),np.clip((u[:,0]*255).astype(int),0,255)])*TINT.get(slot,(1.4,1.3,1.2)); leaf=0.
        elif slot in ("kei","ijs","bot","klei"): c=np.tile(np.array(dict(kei=(.30,.29,.27),ijs=(.42,.70,.90),bot=(.74,.70,.60),klei=(.42,.22,.11))[slot]),(len(V),1))*(.8+.35*C[:,:1]); leaf=0.; c=np.where((N[:,2:3]>.62)&(slot=="ijs"),[.86,.90,.95],c)
        else: k=np.clip((A[:,0]*grow.WIDE).astype(int),0,grow.WIDE-1); w=np.clip(A[:,1:],0,1); c=(LO[k]*(1-w)+HI[k]*w)**2.2; leaf=1.
        out.append(np.concatenate([V,N,c,C[:,:1],np.full((len(V),1),leaf)],1)[T.ravel()])
    d=np.concatenate(out).astype(np.float32); 
    with open(R/"tmp"/"tri"/(n+".tri"),"wb") as h: h.write(np.int32(len(d)//3).tobytes()); h.write(d.tobytes())
    print("%-20s %6d tris %s  %.1f s, %.1f wide %.1f high"%(n,sum(tris.values()),tris,time.time()-t,np.abs(d[:,:2]).max(),d[:,2].max()),flush=True)
