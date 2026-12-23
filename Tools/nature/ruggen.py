"""The scanned cliffs get a back. A scan is one side of a rock: seen from the land behind it, it was a hollow shell, and through it hung the few faces that happen to look his way, like torn black leaves.
  blender -b --factory-startup --python Tools/nature/ruggen.py -- <folder with SM_stone_*.fbx> <folder to write> [names]
What hangs loose goes, then the front is mirrored behind itself, flatter, along a smooth sheet that lies
behind everything and meets the rock at its outline. The mirror image keeps its own place in the picture, so there is no seam and no new texture.
A dark sheet between the two closes the small holes of the scan. The front does not change by a hair. Only numpy; Blender reads and writes the files."""
import sys
from pathlib import Path
import numpy as np
NAMES=("coast_a","crag_a","face_a","redcliff_a","redcliff_b")
def rim(F,n):
    """Which corners lie on an open edge."""
    E=np.sort(F[:,[0,1,1,2,2,0]].reshape(-1,2),1); k=E[:,0].astype(np.int64)*n+E[:,1]; u,c=np.unique(k,return_counts=True); u=u[c==1]; b=np.zeros(n,bool); b[u//n]=True; b[u%n]=True; return b
def pieces(F,n):
    """One number for every connected piece."""
    lab=np.arange(n)
    while True:
        m=lab[F].min(1); new=lab.copy(); np.minimum.at(new,F.ravel(),np.repeat(m,3)); new=new[new]
        if (new==lab).all(): return lab[F[:,0]]
        lab=new
def area(V,F): return np.linalg.norm(np.cross(V[F[:,1]]-V[F[:,0]],V[F[:,2]]-V[F[:,0]]),axis=1)/2
def clean(V,F,wide,least=.34):
    """What has little rock round it is a shred or hangs loose: count the surface in a cube of three times `wide`. The edge of a block has half of a whole wall, a strip of a hand far less."""
    a=area(V,F); many=np.maximum(1,np.ceil(a/(wide*wide)*12)).astype(int); t=np.repeat(np.arange(len(F)),many); rng=np.random.default_rng(7); u,v=rng.random(len(t)),rng.random(len(t)); s=u+v>1; u[s],v[s]=1-u[s],1-v[s]; W=V[F]
    S=W[t,0]+(W[t,1]-W[t,0])*u[:,None]+(W[t,2]-W[t,0])*v[:,None]; I=np.floor((S-V.min(0))/wide).astype(int)+2; n=I.max(0)+3; g=np.zeros(n); np.add.at(g,(I[:,0],I[:,1],I[:,2]),a[t]/many[t])
    for ax in (0,1,2): g=g+np.roll(g,1,ax)+np.roll(g,-1,ax)
    c=np.floor((W.mean(1)-V.min(0))/wide).astype(int)+2; keep=g[c[:,0],c[:,1],c[:,2]]>least*9*wide*wide
    # What is loose now and small goes as well; joined counts from a finger's width.
    near=np.unique(np.floor(V/(wide*.25)).astype(np.int64),axis=0,return_inverse=True)[1].ravel(); lab=np.full(len(F),-1); lab[keep]=pieces(near[F[keep]],near.max()+1); w=np.bincount(lab[keep],a[keep],near.max()+1); keep&=(w>w.sum()*.01)[np.maximum(lab,0)]
    return keep,round(float(a[~keep].sum()/a.sum()),3)
def soften(a,r):
    """Three running means over 2r+1 cells, both ways: nearly a bell."""
    for _ in range(3):
        for ax in (0,1):
            p=np.pad(a,[(r+1,r) if x==ax else (0,0) for x in (0,1)],mode="edge"); c=np.cumsum(p,ax); n=a.shape[ax]; a=(np.take(c,np.arange(n)+2*r+1,ax)-np.take(c,np.arange(n),ax))/(2*r+1)
    return a
def spread(a,r,f):
    for _ in range(r):
        p=np.pad(a,1,mode="edge"); a=f.reduce([p[1:-1,1:-1],p[:-2,1:-1],p[2:,1:-1],p[1:-1,:-2],p[1:-1,2:]])
    return a
def back(V,F,UV,cell,thick,flat,skin=.035):
    """Corners, faces and picture places of front, back and core together. +y is the good side."""
    lo,hi=V.min(0),V.max(0); W=V[F]; rng=np.random.default_rng(3)
    n=np.ceil((hi-lo)[[0,2]]/cell).astype(int)+7; org=lo[[0,2]]-3*cell
    many=np.maximum(1,np.ceil(area(V,F)/(cell*cell)*6)).astype(int); t=np.repeat(np.arange(len(F)),many); u,v=rng.random(len(t)),rng.random(len(t)); s=u+v>1; u[s],v[s]=1-u[s],1-v[s]
    S=np.concatenate([V,W[t,0]+(W[t,1]-W[t,0])*u[:,None]+(W[t,2]-W[t,0])*v[:,None]]); I=((S[:,[0,2]]-org)/cell).astype(int)
    low=np.full(n,np.inf); np.minimum.at(low,(I[:,0],I[:,1]),S[:,1]); high=np.full(n,-np.inf); np.maximum.at(high,(I[:,0],I[:,1]),S[:,1]); on=np.isfinite(low)
    # Small holes in the outline are closed, and what is open to the outside is found from the edge.
    r=3; shut=~spread(~spread(on,r,np.logical_or),r,np.logical_or)|on; out=np.zeros(n,bool); out[0]=out[-1]=True; out[:,0]=out[:,-1]=True
    while True:
        o=out|(spread(out,1,np.logical_or)&~shut)
        if (o==out).all(): break
        out=o
    ins=~out; L=np.where(on,low,np.inf); H=np.where(on,high,-np.inf)
    for _ in range(400):
        gap=~np.isfinite(L)
        if not gap.any(): break
        a=spread(L,1,np.minimum); b=spread(H,1,np.maximum); L[gap]=a[gap]; H[gap]=b[gap]
    far=np.zeros(n); d=ins.copy()
    for k in range(200):
        d=~spread(~d,1,np.logical_or)
        if not d.any(): break
        far[d]=(k+1)*cell
    w=max(1,int(round(.45/cell))); deep=soften(spread(L,w,np.minimum),w); mean=soften(H,2*w); e=1-np.exp(-far/(.55*thick+.2)); B=np.minimum(deep,L+.0)*e+L*(1-e)-thick*e; M=mean*e+L*(1-e)
    def at(g,P):
        p=(P[:,[0,2]]-org)/cell-.5; i=np.clip(np.floor(p).astype(int),0,n-2); f=np.clip(p-i,0,1); return (g[i[:,0],i[:,1]]*(1-f[:,0])+g[i[:,0]+1,i[:,1]]*f[:,0])*(1-f[:,1])+(g[i[:,0],i[:,1]+1]*(1-f[:,0])+g[i[:,0]+1,i[:,1]+1]*f[:,0])*f[:,1]
    b=at(B,V); m=at(M,V); N=np.zeros_like(V); f=np.cross(W[:,1]-W[:,0],W[:,2]-W[:,0]); [np.add.at(N,F[:,k],f) for k in (0,1,2)]; N/=np.maximum(np.linalg.norm(N,axis=1),1e-12)[:,None]
    R=V-N*skin; R[:,1]=np.minimum(b-flat*np.clip(V[:,1]-m,-1.2*thick-.2,1.2*thick+.4)*at(e,V),R[:,1])      # a skin apart everywhere: two faces on one spot would flicker
    # The core: one plain sheet halfway, seen only through a hole.
    g=np.arange(n[0]*n[1]).reshape(n); deepin=~spread(~ins,3,np.logical_or); q=3; i,j=np.nonzero(deepin[:-q:q,:-q:q]&deepin[q::q,:-q:q]&deepin[:-q:q,q::q]&deepin[q::q,q::q]); i,j=i*q,j*q; C=np.stack(np.broadcast_arrays((np.arange(n[0])[:,None]+.5)*cell+org[0],np.minimum(L-.02,.5*B+.5*L),(np.arange(n[1])[None]+.5)*cell+org[1]),-1).reshape(-1,3)
    a,b_,c,d_=g[i,j],g[i+q,j],g[i+q,j+q],g[i,j+q]; K=np.concatenate([np.stack([a,b_,c],1),np.stack([a,c,d_],1)]); used,K=np.unique(K,return_inverse=True); K=K.reshape(-1,3); C=C[used]
    dark=UV.reshape(-1,2)[np.argmin(((UV.reshape(-1,2)-UV.reshape(-1,2).mean(0))**2).sum(1))]
    fit=np.concatenate([F,F[:,::-1]+len(V),K+2*len(V),K[:,::-1]+2*len(V)]); uv=np.concatenate([UV,UV[:,::-1],np.broadcast_to(dark,(2*len(K),3,2))]); return np.concatenate([V,R,C]),fit,uv,dict(cells=int(ins.sum()),core=len(K))
SIZE={"coast_a":(.34,.13,.9,.30),"crag_a":(.22,.08,.55,.32),"face_a":(.12,.05,.28,.30),"redcliff_a":(.18,.06,.40,.32),"redcliff_b":(.28,.10,.60,.32)}      # narrower than this is a shred; cell; how thick; how much of the relief the back keeps
def weld(V,F,UV,near):
    """Corners on the same spot are one corner: a scan that was made smaller has seams that only look closed."""
    _,first,to=np.unique(np.round(V/near).astype(np.int64),axis=0,return_index=True,return_inverse=True); F=to.ravel()[F]; ok=(F[:,0]!=F[:,1])&(F[:,1]!=F[:,2])&(F[:,2]!=F[:,0]); return V[first],F[ok],UV[ok]
def make(name,V,F,UV):
    wide,cell,thick,flat=SIZE[name]; V,F,UV=weld(V,F,UV,.002); keep,lost=clean(V,F,wide); F,UV=F[keep],UV[keep]; used,G=np.unique(F,return_inverse=True); V=V[used]; F=G.reshape(-1,3)
    P,T,U,info=back(V,F,UV,cell,thick,flat); info.update(gone=int((~keep).sum()),lost=lost,front=len(F),all=len(T)); return P,T,U,info
def main():
    import bpy
    args=sys.argv[sys.argv.index("--")+1:]; src,out=Path(args[0]),Path(args[1]); out.mkdir(parents=True,exist_ok=True)
    for name in args[2:] or NAMES:
        bpy.ops.wm.read_factory_settings(use_empty=True); full="SM_stone_"+name; bpy.ops.import_scene.fbx(filepath=str(src/(full+".fbx"))); o=[x for x in bpy.context.scene.objects if x.type=="MESH"][0]; me=o.data; me.transform(o.matrix_world)
        V=np.empty(len(me.vertices)*3); me.vertices.foreach_get("co",V); V=V.reshape(-1,3); me.calc_loop_triangles(); t=me.loop_triangles; F=np.empty(len(t)*3,int); t.foreach_get("vertices",F); L=np.empty(len(t)*3,int); t.foreach_get("loops",L); uv=np.empty(len(me.loops)*2); me.uv_layers[0].data.foreach_get("uv",uv)
        s=-1. if np.cross(V[F.reshape(-1,3)[:,1]]-V[F.reshape(-1,3)[:,0]],V[F.reshape(-1,3)[:,2]]-V[F.reshape(-1,3)[:,0]])[:,1].sum()<0 else 1.      # Blender and the game look along y from opposite sides
        F=F.reshape(-1,3); UV=uv.reshape(-1,2)[L].reshape(-1,3,2)
        if s<0: V=V*[1,-1,1]; F=F[:,::-1]; UV=UV[:,::-1]
        P,T,U,info=make(name,V,F,UV)
        if s<0: P=P*[1,-1,1]; T=T[:,::-1]; U=U[:,::-1]
        m=bpy.data.meshes.new(full); m.from_pydata(P.tolist(),[],T.tolist()); m.uv_layers.new(name="UVMap").data.foreach_set("uv",U.reshape(-1)); m.materials.append(bpy.data.materials.get("stone_"+name) or bpy.data.materials.new("stone_"+name)); m.polygons.foreach_set("use_smooth",[True]*len(m.polygons)); m.update()
        bpy.data.objects.remove(o,do_unlink=True); b=bpy.data.objects.new(full,m); bpy.context.scene.collection.objects.link(b); b.select_set(True); bpy.context.view_layer.objects.active=b; to=out/(full+".fbx"); to.unlink(missing_ok=True)
        bpy.ops.export_scene.fbx(filepath=str(to),use_selection=True,add_leaf_bones=False,object_types={"MESH"},bake_anim=False,path_mode="STRIP",mesh_smooth_type="OFF",colors_type="NONE",use_custom_props=False); print("RUGGEN",name,info,"box",P.min(0).round(2),P.max(0).round(2),flush=True)
if __name__=="__main__": main()
