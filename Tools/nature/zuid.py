"""What grows in the warm half: red desert, savanna, jungle, mangrove, palm beach, lava, reef.
blender -b --factory-startup --python zuid.py -- [names...]      (metres, z up, the foot at zero)
Writes Art/Land/SM_<name>[_wood|_foliage|_blossom].fbx, stamps in Art/Land/stamps-zuid.json, and Art/Land/T_Paints.png with the paints of north and south.
Uses the class Plant of grow.py and leaves grow.py and build.py as they are. The sorts themselves stand in zuid_<land>.py, one file for each land."""
import sys,json,hashlib,inspect,importlib.util
from pathlib import Path
import numpy as np
HERE=Path(__file__).resolve().parent; sys.path.insert(0,str(HERE))
import grow
for part in ("verf_noord","verf_zuid"):
    if importlib.util.find_spec(part):
        v=__import__(part)
        for i,(n,a,b) in enumerate(v.PAINTS): grow.PAINTS[n]=(a,b); grow.COLUMN[n]=v.FIRST+i
from grow import Plant,unit,frame,ball,bezier,UP,export
ART=HERE.parents[1]/"Art"/"Land"
MADE={}
def model(*names):
    def take(f):
        for i,n in enumerate(names): MADE[n]=(f,i)
        return f
    return take
def smooth(a,b,x): t=np.clip((x-a)/(b-a),0,1); return t*t*(3-2*t)
def way(rng,n): a=rng.uniform(0,6.28,n); return np.stack([np.cos(a),np.sin(a),0*a],1)
def ring(a): return np.stack([np.cos(a),np.sin(a),0*np.asarray(a)],-1)
def along(c,t):
    """Points and directions on the line c at the parts t."""
    s=np.linspace(0,1,len(c)); q=np.stack([np.interp(t,s,c[:,j]) for j in range(3)],1); g=np.gradient(c,axis=0); return q,unit(np.stack([np.interp(t,s,g[:,j]) for j in range(3)],1))


# ------------------------------------------------------------------ skins
def loft(p,path,rad,slot,sides=24,shape=None,paint=None,light=None,tile=(1.2,2.4),ao=None,sway=0.,cap=False):
    """A tube with a real surface. shape(metres along, angle) multiplies the radius; the normals follow it. Bark gets UVs in tiles of so many metres,
    a paint gets its light from light(along, angle, shape). What lies deeper than its neighbours is darker."""
    path=np.asarray(path,float); n=len(path); rad=np.asarray(rad,float)*np.ones(n); ang=np.linspace(0,2*np.pi,sides+1); d=unit(np.gradient(path,axis=0)); run=np.concatenate([[0],np.cumsum(np.linalg.norm(np.diff(path,axis=0),axis=1))])
    # The frame goes along without twisting.
    a=np.empty((n,3)); ref=np.array([1.,0,0]) if abs(d[0,0])<.8 else np.array([0,1.,0]); a[0]=unit(ref-d[0]*(d[0]@ref))
    for k in range(1,n): a[k]=unit(a[k-1]-d[k]*(d[k]@a[k-1]))
    b=np.cross(d,a); S=np.ones((n,sides+1)) if shape is None else np.broadcast_to(shape(run[:,None],ang[None,:]),(n,sides+1)).copy(); S[:,-1]=S[:,0]; r=rad[:,None]*S
    V=path[:,None]+(np.cos(ang)[None,:,None]*a[:,None]+np.sin(ang)[None,:,None]*b[:,None])*r[...,None]
    da=np.empty_like(V); da[:,1:-1]=V[:,2:]-V[:,:-2]; da[:,0]=da[:,-1]=V[:,1]-V[:,-2]; dz=np.gradient(V,axis=0); N=np.cross(da,dz); bad=np.linalg.norm(N,axis=2)<1e-10; N[bad]=np.broadcast_to(d[:,None],N.shape)[bad]; N=unit(N)
    if cap: N[-1]=d[-1]
    A=np.ones((n,sides+1)) if ao is None else np.broadcast_to(ao(run[:,None],ang[None,:]),(n,sides+1)).copy(); fl=np.repeat(1.-sway*np.linspace(0,1,n),sides+1); w=sides+1
    i,j=np.meshgrid(np.arange(n-1),np.arange(sides),indexing="ij"); q=(i*w+j).ravel(); T=np.concatenate([np.stack([q,q+1,q+w+1],1),np.stack([q,q+w+1,q+w],1)])
    if paint:
        L=np.full((n,w),.5) if light is None else np.broadcast_to(light(run[:,None],ang[None,:],S),(n,w)); uv=np.stack([np.full(n*w,(grow.COLUMN[paint]+.5)/grow.WIDE),np.clip(L.ravel(),.01,.99)],1)
    else:
        k=max(1,sides//12); mean=(np.roll(r[:,:-1],k,1)+np.roll(r[:,:-1],-k,1))/2; deep=np.concatenate([r[:,:-1]/mean,(r[:,:1]/mean[:,:1])],1); A=np.clip(A*np.clip(1+(deep-1)*4.,.35,1.08),0,1)
        R=np.percentile(rad,60); uv=np.stack([np.tile(ang/(2*np.pi)*max(1,round(2*np.pi*R/tile[0])),n) if R*6.28>tile[0]*.6 else np.tile(ang*R/tile[0],n),np.repeat(run/tile[1],w)],1)
    p.add(slot,V.reshape(-1,3),T,N.reshape(-1,3),uv,None,np.stack([A.ravel(),fl],1)); return V
def round_end(rad,k=5):
    """Radii and steps for the round top of a stem of this thickness: (along, times the radius)."""
    q=np.linspace(0,1,k+1)[1:]*np.pi/2; return np.sin(q)*rad,np.maximum(np.cos(q),.02)


# ------------------------------------------------------------------ trees: branches that grow towards the light
def grow_to(rng,start,goals,step=.35,reach=99.,close=.9,pull=.0,gnarl=.10,most=2600,turns=220):
    """Space colonisation: `start` is the trunk (points), `goals` a cloud where leaves want to be. Every goal pulls the nearest twig towards itself
    and is gone when a twig is close. Returns points and the parent of each."""
    P=[np.asarray(q,float) for q in start]; par=[-1]+list(range(len(P)-1)); G=np.asarray(goals,float); live=np.ones(len(G),bool); A=np.array(P); D=np.linalg.norm(G[:,None]-A[None],axis=2); near=D.argmin(1); dist=D.min(1); tried={}
    for _ in range(turns):
        live&=dist>close
        if not live.any() or len(P)>most: break
        k=np.where(live&(dist<reach))[0]
        if not len(k): break
        dirs=unit(G[k]-np.array(P)[near[k]]); acc=np.zeros((len(P),3)); np.add.at(acc,near[k],dirs); tips=np.where(np.abs(acc).sum(1)>1e-9)[0]; new=[]
        for t in tips:
            d=unit(acc[t]); up=P[t]-P[par[t]] if par[t]>=0 else UP; d=unit(d+unit(up)*.35+rng.normal(0,gnarl,3)+UP*pull); q=P[t]+d*step
            key=t; last=tried.get(key)
            if last is not None and np.linalg.norm(last-q)<step*.35: live[k[near[k]==t]]=False; continue
            tried[key]=q; new.append((q,t))
        if not new: continue
        base=len(P); P+=[q for q,_ in new]; par+=[t for _,t in new]; N=np.array([q for q,_ in new]); D=np.linalg.norm(G[:,None]-N[None],axis=2); m=D.min(1); a=D.argmin(1)+base; s=m<dist; near[s]=a[s]; dist[s]=m[s]
    return np.array(P),np.array(par)
def wood(p,P,par,tip=.012,power=2.35,trunk=None,slot="bark_oak",shape=None,tile=(1.2,2.4),keep=0.,sides=16,foot=0.,ao=None,wob=0.):
    """Thickness from the number of twigs a branch carries, and a tube for every run of it. Gives the thickness back."""
    n=len(P); w=np.zeros(n); kids=[[] for _ in range(n)]
    for i in range(n-1,0,-1): kids[par[i]].append(i)
    for i in range(n-1,-1,-1): w[i]=w[i]+(tip**power if not kids[i] else 0)+sum(w[k] for k in kids[i])
    R=w**(1/power)
    if trunk: R=R*(1+(trunk/R[0]-1)*smooth(.0,1.,R/R[0])**1.)
    if wob: P=P+p.rng.normal(0,1,P.shape)*np.minimum(R*wob,.05)[:,None]
    first=[0]
    while first:
        s=first.pop(); c=[s] if par[s]<0 else [par[s],s]; i=s
        while kids[i]:
            k=sorted(kids[i],key=lambda q:-R[q]); first+=k[1:]; i=k[0]; c.append(i)
        rr=R[c].copy()
        if par[s]>=0: rr[0]=min(R[par[s]]*.92,R[s]*1.35)
        if rr[min(1,len(rr)-1)]<keep: continue
        q=P[c]; big=rr.max()
        # A smooth line: twice as many points where it is thick.
        if len(q)>2 and big>.05: t=np.linspace(0,len(q)-1,(len(q)-1)*2+1); u=np.arange(len(q)); q=np.stack([np.interp(t,u,np.convolve(np.pad(q[:,j],1,"edge"),[.22,.56,.22],"valid")) for j in range(3)],1); q[0]=P[c[0]]; q[-1]=P[c[-1]]; rr=np.interp(t,u,rr)
        sd=int(np.clip(big*46+3,3,sides)); main=par[s]<0
        loft(p,q,rr,slot,sd if not main else sides,shape if big>.06 else None,tile=tile,ao=ao)
    return R,kids
def tufts(P,par,kids,R,thin,more=0,rng=None,out=.4):
    """Where leaves sit: the thin twigs, and which way each looks; `more` extra points beside each, at most `out` metres from it."""
    k=np.array([i for i in range(1,len(P)) if R[i]<thin]); Q=P[k]; D=unit(P[k]-P[par[k]])
    if more: j=np.repeat(np.arange(len(k)),more); O=unit(D[j]*.6+rng.normal(0,.8,(len(j),3))); E=Q[j]+O*(out*rng.uniform(.5,1.,(len(j),1))); Q=np.concatenate([Q,E]); D=np.concatenate([D,O])
    return Q,D
def twigs(p,P,par,kids,R,Q,n0,slot,rad=.010):
    """A twig to every extra point, so nothing floats."""
    k=np.array([i for i in range(1,len(P)) if R[i]<1e9]); 
    for i in range(n0,len(Q)): j=((P-Q[i])**2).sum(1).argmin(); p.tube(np.stack([P[j],(P[j]+Q[i])/2+[0,0,.03],Q[i]]),[rad,rad*.7,.004],3,slot)
def bunches(p,Q,D,per,leaf,names,mid,wide,spread=.30,much=.70,flat=.35,ao=(.30,1.),slot="foliage",lo=.26,hi=.78,fold=.16,drop=.15,detail=False,flutter=1.,cup=.0):
    """`per` leaves round every point of Q; light as if the crown were one round thing round `mid`, dark inside."""
    r=p.rng; n=len(Q)*per; far=np.linalg.norm((Q-mid)/wide,axis=1); A=np.repeat(np.clip(ao[0]+(ao[1]-ao[0])*np.clip(far,0,1.05)**1.4+.10*unit(Q-mid)[:,2],.12,1),per)*r.uniform(.88,1.08,n); O=np.repeat(unit((Q-mid)/np.asarray(wide)),per,0)
    B=np.repeat(Q,per,0)+r.normal(0,spread,(n,3))*[1,1,1-flat]; d=unit(np.repeat(D,per,0)*.45+O*.35+r.normal(0,.6,(n,3))*[1,1,1-flat*.6]); U=unit(O*(.5-flat*.3)+UP*(.7+flat)+r.normal(0,.32,(n,3)))
    p.leaves(B,d,U,leaf[0]*r.uniform(.72,1.22,n),leaf[1]*r.uniform(.8,1.2,n),names,np.clip(A,0,1),unit(O*.8+UP*.35),much,fold,drop,lo,hi,slot=slot,detail=detail,flutter=flutter)
def cloud(rng,n,at,size,flat_under=1.):
    """n points in an egg; flat_under squeezes the lower half."""
    q=rng.normal(0,1,(n,3)); q=unit(q)*rng.random((n,1))**(1/2.4); q[:,2]=np.where(q[:,2]<0,q[:,2]*flat_under,q[:,2]); return np.asarray(at)+q*np.asarray(size)


SKINS={}
def dump(p,name):
    """The model as plain coloured triangles for Tools/natuur/bekijk.cpp, so that it can be looked at without a card."""
    from PIL import Image
    out=[]; lin=lambda c:(np.asarray(c,float)/255.)**2.2
    for slot,(V,T,N,A,B,C) in p.merged().items():
        if slot.startswith(("bark","stone","strata")):
            key={"bark_dood":"cedar","bark_oak":"cedar","bark_smooth":"camphor","bark_pine":"cedar","bark_baobab":"camphor"}.get(slot,slot[5:]); f=ART/"Bark"/("T_bark_%s_D.jpg"%key); f=f if f.exists() else ART/"Bark"/"T_bark_cedar_D.jpg"; tint={"bark_dood":(2.6,2.5,2.4),"bark_baobab":(.80,.71,.66)}.get(slot,(1.7,1.6,1.5))
            if slot.startswith(("stone","strata")): c=np.tile([.50,.19,.09],(len(V),1))*(1+.25*np.sin(V[:,2:]*2.1))
            else:
                im=SKINS.setdefault(key,np.asarray(Image.open(f).convert("RGB").resize((256,256)))); uv=A%1.; c=lin(im[np.clip(((1-uv[:,1])*255).astype(int),0,255),np.clip((uv[:,0]*255).astype(int),0,255)])*tint
            leaf=0.
        else:
            col=np.clip((A[:,0]*grow.WIDE).astype(int),0,grow.WIDE-1); names={i:n for n,i in grow.COLUMN.items()}; lo=np.array([lin([(grow.PAINTS.get(names.get(i),(0xff00ff,0))[0]>>s)&255 for s in (16,8,0)]) for i in range(grow.WIDE)]); hi=np.array([lin([(grow.PAINTS.get(names.get(i),(0,0xff00ff))[1]>>s)&255 for s in (16,8,0)]) for i in range(grow.WIDE)]); t=np.clip(A[:,1:],0,1); c=(lo[col]**(1/2.2)*(1-t)+hi[col]**(1/2.2)*t)**2.2; leaf=1.
        out.append(np.concatenate([V,N,c,C[:,:1],np.full((len(V),1),leaf)],1)[T.ravel()])
    d=np.concatenate(out).astype(np.float32); f=HERE.parents[1]/"tmp"/"tri"/(name+".tri"); f.parent.mkdir(parents=True,exist_ok=True)
    with open(f,"wb") as h: h.write(np.int32(len(d)//3).tobytes()); h.write(d.tobytes())
def text(f,seen=None):
    """The recipe of a model: its function and the functions of its own file that it calls."""
    seen=set() if seen is None else seen; out=inspect.getsource(f); names=set(f.__code__.co_names)
    for c in f.__code__.co_consts:
        if hasattr(c,"co_names"): names|=set(c.co_names)
    for n in sorted(names):
        g=getattr(sys.modules[f.__module__],n,None)
        if inspect.isfunction(g) and g.__module__==f.__module__ and n not in seen: seen.add(n); out+=text(g,seen)
    return out
def main():
    todo=sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else []; here=set(MADE)
    ART.mkdir(parents=True,exist_ok=True)
    try: grow.paints(ART/"T_Paints.png")
    except ImportError: print("GROWN no PIL here: the picture of the paints stays as it is")
    book=ART/"stamps-zuid.json"; stamps=json.loads(book.read_text()) if book.exists() else {}
    core="".join(inspect.getsource(x) for x in (grow.Plant,export,loft,grow_to,wood,bunches)); total=0
    for name,(f,i) in MADE.items():
        if todo and not any(name.startswith(t) for t in todo): continue
        mark=hashlib.md5((core+text(f)).encode()).hexdigest()[:12]
        if stamps.get(name)==mark and "--all" not in todo: continue
        p=Plant(100+int(hashlib.md5(name.encode()).hexdigest()[:4],16)); f(p,i); got=set(p.parts); tris=0
        try: dump(p,name)
        except ImportError: pass      # the Blender on the Windows PC has no PIL
        if name.startswith(("tree_","bush_")):
            woods=[s for s in got if s.startswith("bark")]; leaf=[s for s in got if s not in woods and s!="blossom"]
            if woods: tris+=export(p,name,ART,woods,"_wood")
            if leaf: tris+=export(p,name,ART,leaf,"_foliage")
            if "blossom" in got: tris+=export(p,name,ART,["blossom"],"_blossom")
        elif "--dry" in todo: pass
        else: tris+=export(p,name,ART)
        V=np.concatenate([v[0] for s in p.parts.values() for v in s]); stamps[name]=mark; total+=tris; print("GROWN %-24s %7d triangles  %5.2f wide %5.2f high %5.2f deep"%(name,tris,np.abs(V[:,:2]).max(),V[:,2].max(),V[:,2].min()),flush=True)
        have=json.loads(book.read_text()) if book.exists() else {}; have[name]=mark; book.write_text(json.dumps(have,indent=0,sort_keys=True))
    print("GROWN total",total)
if __name__=="__main__":
    sys.modules["zuid"]=sys.modules["__main__"]
    for land in ("klein","blad","woestijn","savanne","jungle","moeras","palmen","lava","rif","strand","vis","poel","duin"):
        if (HERE/("zuid_%s.py"%land)).exists(): __import__("zuid_"+land)
    main()
