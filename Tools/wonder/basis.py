"""Shared by the scripts of the stories (Tools/wonder), inside Blender. Metres in the game's axes: x ahead, y to the right, z up; the origin is where the
script of the story puts it (IslandRegieEerst.cpp). Every part becomes Art/Wonder/SM_<Name>.fbx; Tools/WonderArt.py brings them into /Game/Wonder.
Slots: verf (satin paint), mat (cloth, felt, fur: matt), glans (sweets, eyes, rubber: shining), licht (gives light: more as the story asks for it),
straal (a beam: alpha is how thick), water (drops). The colour is in the vertices; where the alpha of the colour is 0 the story paints it (TINT).
  blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P Tools/wonder/spul.py -- [--only A,B] [--foto DIR]"""
import hashlib, json, sys, math
from pathlib import Path
HERE=Path(__file__).resolve().parent
sys.path[:0]=[str(HERE),str(HERE.parent/"ship")]
import numpy as np, bpy
from kit import Part, rgb, unit, rotx, roty, rotz, along, to_blender, F, PI
ROOT=HERE.parents[1]; ART=ROOT/(sys.argv[sys.argv.index("--uit")+1] if "--uit" in sys.argv else "Art/Wonder")
def TINT(shade=1.): return rgb((shade,shade,shade),1.)
WIT,ZWART,ROOD,GEEL,BLAUW,GROEN,ROZE,PAARS,ORANJE,GOUD="#fbfaf5","#15161a","#ee3b45","#ffc92e","#2f8fe8","#58c24a","#ff86b8","#8a5ad8","#ff8a2a","#f7b62c"

# ---------------------------------------------------------------- round forms: what is inside a formula, as seen from one point in it
def bol(P,c,r):
    r=np.broadcast_to(np.asarray(r,float),(3,)); q=(P-np.asarray(c,float))/r; k0=np.linalg.norm(q,axis=-1); k1=np.linalg.norm(q/r,axis=-1); return k0*(k0-1.)/np.maximum(k1,1e-9)
def staaf(P,a,b,ra,rb=None):
    a,b=np.asarray(a,float),np.asarray(b,float); rb=ra if rb is None else rb; d=b-a; t=np.clip(((P-a)@d)/(d@d),0,1); return np.linalg.norm(P-a-t[...,None]*d,axis=-1)-(ra+(rb-ra)*t)
def samen(k,*ds):
    out=ds[0]
    for d in ds[1:]:
        h=np.clip(.5+.5*(d-out)/k,0,1); out=d+(out-d)*h-k*h*(1-h)
    return out
def huid(part,f,midden,ver,nu=48,nv=32,mat="verf",kleur=WIT):
    """The skin of a form f(P)<0 that can be seen whole from `midden`. kleur: a colour or a function of the places."""
    c=np.asarray(midden,float); u=np.arange(nu)/nu*2*PI; v=np.linspace(-PI/2,PI/2,nv+1); V,U=np.meshgrid(v,u,indexing="ij"); D=np.stack([np.cos(V)*np.cos(U),np.cos(V)*np.sin(U),np.sin(V)],-1)
    s=np.linspace(0,ver,90); inside=np.stack([f(c+D*q)<0 for q in s],0); last=np.where(inside.any(0),len(s)-1-np.argmax(inside[::-1],0),0); lo,hi=s[last],s[np.minimum(last+1,len(s)-1)]
    for _ in range(22):
        m=(lo+hi)/2; g=f(c+D*m[...,None])<0; lo,hi=np.where(g,m,lo),np.where(g,hi,m)
    P=c+D*lo[...,None]
    if callable(kleur): Q=(P[:-1]+P[1:]+np.roll(P,-1,1)[:-1]+np.roll(P,-1,1)[1:])/4; col=kleur(Q).astype(F)
    else: col=kleur
    part.sheet(P,mat,col,None,True,False,True,flip=True); return part
def meng(keuzes):
    """Colours by place: a list of (where, colour), the last one that holds wins."""
    def k(P):
        out=np.broadcast_to(rgb(keuzes[0][1]) if not isinstance(keuzes[0][1],np.ndarray) else keuzes[0][1],P.shape[:-1]+(4,)).copy()
        for waar,c in keuzes[1:]: out[waar(P)]=rgb(c) if not isinstance(c,np.ndarray) else c
        return out
    return k
def oog(part,at,r,naar=(1,0,0),iris="#3a2a1a",plat=.55,kijk=(0,0)):
    n=unit(np.asarray(naar,float)); R=along((0,0,0),n); q=Part(); q.ball((0,0,0),1.,"glans",WIT,20,12); part.put(q,[at],scale=np.array([[r,r,r*plat]]),R=R)
    a=np.asarray(at,float); x,y=R[:,0],R[:,1]; e=a+n*r*plat*.62+x*kijk[0]*r+y*kijk[1]*r
    q=Part(); q.ball((0,0,0),1.,"glans",iris,18,10); part.put(q,[e],scale=np.array([[r*.62,r*.62,r*plat*.52]]),R=R)
    q=Part(); q.ball((0,0,0),1.,"glans",ZWART,16,10); part.put(q,[e+n*r*plat*.16],scale=np.array([[r*.42,r*.42,r*plat*.44]]),R=R)
    up=np.array([0,0,1.]); up=unit(up-n*(up@n)) if abs(n[2])<.95 else x; right=np.cross(up,n)
    for k,(du,dr,s) in enumerate([(.24,.20,.15),(-.16,-.18,.08)]):
        q=Part(); q.ball((0,0,0),1.,"licht",WIT,10,6); part.put(q,[e+n*r*plat*.5+up*r*du+right*r*dr],scale=np.array([[r*s,r*s,r*s*.5]]),R=R)
def boog(part,pts,r,mat="glans",col=ZWART,seg=8):
    """A line with round ends: a smile, a seam, a garland."""
    pts=np.asarray(pts,float); part.pipe(pts,r,mat,col,seg); part.ball(pts[0],r*1.02,mat,col,seg,6); part.ball(pts[-1],r*1.02,mat,col,seg,6)
def stroken(n,a,b):
    """Colours for a lathe or a disc in n wedges."""
    return lambda P: np.where((np.floor((np.arctan2(P[...,1],P[...,0])/(2*PI)+1.)*n).astype(int)%2==0)[...,None],a,b)
def schijf(part,z0,r0,z1,r1,n,mat,a,b,seg=8,at=(0,0,0),rijen=6,bol_=0.):
    """A roof or a tent: n wedges in two colours between two circles, a little round."""
    u=np.arange(n*seg+1)/(n*seg)*2*PI; t=np.linspace(0,1,rijen+1); rr=(r0+(r1-r0)*t)[:,None]; zz=(z0+(z1-z0)*t+bol_*np.sin(PI*t))[:,None]
    P=np.stack([rr*np.cos(u)+at[0],rr*np.sin(u)+at[1],np.broadcast_to(zz,(rijen+1,len(u)))+at[2]],-1); k=(np.arange(n*seg)//seg)%2==0
    col=np.broadcast_to(np.where(k[:,None],a,b)[None],(rijen,n*seg,4)).astype(F).copy(); part.sheet(P,mat,col,None,True,flip=True,two=True); return part
def sterrand(r,k=.5,n=5,rond=0,turn=PI/2):
    a=turn+np.arange(2*n)*PI/n; q=np.where(np.arange(2*n)%2==0,r,r*k); return np.stack([q*np.cos(a),q*np.sin(a)],1)

# ---------------------------------------------------------------- out of here
def material(slot):
    m=bpy.data.materials.get(slot)
    if m: return m
    m=bpy.data.materials.new(slot); m.use_nodes=True; nt=m.node_tree; b=nt.nodes["Principled BSDF"]; v=nt.nodes.new("ShaderNodeVertexColor"); v.layer_name="col"
    nt.links.new(v.outputs[0],b.inputs["Base Color"]); b.inputs["Roughness"].default_value=dict(verf=.42,mat=.85,glans=.12,licht=.5,straal=.5,water=.08).get(slot,.5)
    if slot=="licht": nt.links.new(v.outputs[0],b.inputs["Emission Color"]); b.inputs["Emission Strength"].default_value=1.2
    if slot=="straal": nt.links.new(v.outputs[0],b.inputs["Emission Color"]); b.inputs["Emission Strength"].default_value=.6; b.inputs["Alpha"].default_value=.25
    if slot=="water": b.inputs["Transmission Weight"].default_value=.6
    return m
def export(parts,fbx=True):
    (ART/"stats").mkdir(parents=True,exist_ok=True); obs={}
    for name in parts:
        p=parts[name]; p=(p() if callable(p) else p).pack()
        if "--zonderkant" not in sys.argv: from kant import kant; kant(p,name)      # what he would only see from behind is turned round (notes/kant.md)
        ob=to_blender(p,"SM_"+name,material); obs[name]=ob
        P=np.concatenate([c[0][np.unique(c[1])] for l in p.mats.values() for c in l]); h=hashlib.sha1()
        for m in sorted(p.mats):
            for c in p.mats[m]:
                h.update(m.encode()); [h.update(np.ascontiguousarray(a).tobytes()) for a in c if a is not None]
        file,path=ART/"stats"/(name+".json"),ART/("SM_%s.fbx"%name); old=json.loads(file.read_text()).get("digest") if file.exists() else None
        plan=dict(tris=p.tris(),slots=sorted(p.mats),box=[round(float(v),3) for v in (*P.min(0),*P.max(0))],digest=h.hexdigest()); print("PART %-12s %7d tris  %-28s %s"%(name,p.tris(),",".join(sorted(p.mats)),plan["box"]),flush=True)
        if fbx and (old!=plan["digest"] or not path.exists()):
            for f in (path,file): f.unlink(missing_ok=True)            # never through a link that somebody else shares
            bpy.ops.object.select_all(action="DESELECT"); ob.select_set(True); bpy.context.view_layer.objects.active=ob
            bpy.ops.export_scene.fbx(filepath=str(path),use_selection=True,add_leaf_bones=False,object_types={"MESH"},bake_anim=False,path_mode="STRIP",mesh_smooth_type="OFF",colors_type="SRGB",use_custom_props=False); file.write_text(json.dumps(plan,indent=1))
    return obs
def go(parts,tint={}):
    argv=sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else []
    for o in list(bpy.data.objects): bpy.data.objects.remove(o)
    if "--only" in argv: want=argv[argv.index("--only")+1].split(","); parts={k:v for k,v in parts.items() if k in want}
    if "--foto" not in argv: export(parts); return
    # Everything on one table, each as large as the others: what is painted by the story wears an example.
    out=Path(argv[argv.index("--foto")+1]); out.mkdir(parents=True,exist_ok=True); made={}
    for n,p in parts.items():
        p=(p() if callable(p) else p).pack()
        for l in p.mats.values():
            for c in l:
                C=np.array(c[4]); k=C[...,3]<.01; t=rgb(tint.get(n,"#ff5a7a"))[:3]; C[...,:3]=np.where(k[...,None],C[...,:3]*t,C[...,:3]); C[...,3]=1; c[4]=C
        made[n]=p
    obs=export(made,False); from mathutils import Matrix,Vector
    cols=int(argv[argv.index("--cols")+1]) if "--cols" in argv else 7; rows=math.ceil(len(obs)/cols)
    for i,(n,ob) in enumerate(obs.items()):
        lo=np.array(ob.bound_box).min(0); hi=np.array(ob.bound_box).max(0); s=1.7/max(hi-lo); m=(lo+hi)/2; turn=float(argv[argv.index("--draai")+1]) if "--draai" in argv else -35.
        ob.matrix_world=Matrix.Translation(((i%cols)*2.1,0,-(i//cols)*2.1))@Matrix.Rotation(math.radians(18),4,"X")@Matrix.Rotation(math.radians(-90-turn*-1),4,"Z")@Matrix.Scale(s,4)@Matrix.Translation(-Vector(m))
    sc=bpy.context.scene; sc.render.engine="CYCLES"; sc.cycles.samples=20; sc.cycles.use_denoising=True; sc.cycles.max_bounces=3; sc.view_settings.view_transform="Standard"; w=bpy.data.worlds.new("w"); sc.world=w; w.use_nodes=True; w.node_tree.nodes["Background"].inputs[0].default_value=(.55,.68,.85,1); w.node_tree.nodes["Background"].inputs[1].default_value=.8
    l=bpy.data.lights.new("zon","SUN"); l.energy=3.2; l.angle=.1; lo=bpy.data.objects.new("zon",l); lo.rotation_euler=(.7,.35,.2); sc.collection.objects.link(lo)
    c=bpy.data.cameras.new("c"); c.type="ORTHO"; c.ortho_scale=max(cols*2.1,rows*2.1*1.); o=bpy.data.objects.new("c",c); o.location=((cols-1)*1.05,-20,-(rows-1)*1.05); o.rotation_euler=(PI/2,0,0); sc.collection.objects.link(o); sc.camera=o
    sc.render.resolution_x=int(230*cols); sc.render.resolution_y=int(230*rows); c.sensor_fit="HORIZONTAL"; c.ortho_scale=cols*2.1; sc.render.image_settings.file_format="JPEG"; sc.render.filepath=str(out/"blad.jpg"); bpy.ops.render.render(write_still=True); print("SHEET "," ".join(obs))
