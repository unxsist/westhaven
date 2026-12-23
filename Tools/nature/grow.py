"""Leaves, stems, tubes and crowns as plain arrays, and the way out to an FBX. Used by build.py (Blender, headless).

Every plant wears one picture of paints (T_Paints): the first UV set says which paint (across) and how light (up).
The second set lies on the leaf itself (across, along), the third carries shade (deep in the crown is dark) and how
much a point flutters in the wind. So one material does for everything that grows. Bark has real UVs in metres.
"""
import numpy as np

UP=np.array([0.,0.,1.])
PAINTS={   # name: (deep, light) in sRGB; the order is the column in the picture, only ever add at the end
 "oak":(0x24400f,0x86a83a),"oak2":(0x2c4a12,0x9cb544),"beech":(0x23460f,0x7fae34),"lime":(0x2f5614,0xa4c64a),"birch":(0x3a6018,0xb9cf58),"poplar":(0x2c5018,0x8db449),
 "willow":(0x3e5f22,0xb6c868),"spruce":(0x14301a,0x54803f),"pine":(0x1d3a1c,0x6c9246),"maple":(0x7a1c08,0xe8702a),"gold":(0x8a5208,0xf2c23a),"apple":(0x2e4f16,0x8fb24a),
 "blossom":(0xd9a0b0,0xfff2f4),"cherry":(0xc05a86,0xf9b8d2),"bush":(0x203f12,0x7a9f38),"bush2":(0x2a4a1c,0x92b04c),"holly":(0x12301a,0x4c7a36),"hydra":(0x4a5fb8,0xa9bdf4),
 "rhodo":(0x9a2f78,0xf08ac8),"grass":(0x2a4412,0x9ab444),"meadow":(0x35501a,0xb8bf56),"straw":(0x5e5a22,0xd9c878),"lawn":(0x2a4a12,0x86ac3a),"clover":(0x24481a,0x72a046),
 "fern":(0x24480f,0x8cb83c),"reed":(0x3a4f1e,0xa8b45a),"cattail":(0x3c2212,0x7a4a24),"marram":(0x5a6a38,0xc6c98a),"stem":(0x2f4a18,0x86a648),"white":(0xc4c0b0,0xfdfbf4),
 "yellow":(0xc88408,0xffd838),"honey":(0x9a5a08,0xf0a820),"poppy":(0x9a1408,0xf2452a),"corn_blue":(0x2c3fa8,0x7b9cf2),"lilac":(0x5a34a0,0xb894ea),"pink":(0xb83a78,0xf6a2ca),
 "cocoa":(0x2a1408,0x6e4220),"corn":(0x2e4c14,0x8fb040),"cob":(0xb87a10,0xf6cf48),"tassel":(0x8a6a2c,0xdcc07a),"sun":(0xd88a04,0xffd21a),"toad":(0x8a0c08,0xe8301c),
 "cap":(0x6a4322,0xc49262),"gill":(0xb8a88c,0xf6ecd8),"pad":(0x1f4a20,0x6aa040),"cactus":(0x2c4a24,0x7c9a54),"spine":(0xa89a70,0xf0e6c0),"agave":(0x3f5f50,0x9cbca0),
 "leaf_red":(0x7a1606,0xd8452a),"leaf_orange":(0x8a4206,0xf08a2a),"leaf_brown":(0x4a2a10,0xa86c34),"tulip_red":(0xa01018,0xf0383a),"tulip_yellow":(0xd89a08,0xffe24a),"tulip_pink":(0xc84888,0xffa6d0),
 "tulip_violet":(0x5a2292,0xa866e0),"tulip_orange":(0xc85408,0xff9a3a),"tulip_white":(0xc8c8b8,0xffffff),"dune":(0x6a7440,0xb8bd78),"ivy":(0x17381a,0x5a8a3c),"heath":(0x6a2a6a,0xc888c8),
 "needle":(0x3a2a14,0x8a6a3a),"tulip_leaf":(0x2f5a38,0x86b078),"puff":(0xb8b8a8,0xf8f8f0),"thatch":(0x6a5222,0xd0b060),"hibis":(0xa00c10,0xff4a34),"palm":(0x2a4a14,0xa4c23e),"palm2":(0x4a5a18,0xd2cc4a),"coconut":(0x4a2c12,0x9c6a34)}
COLUMN={n:i for i,n in enumerate(PAINTS)}
WIDE=128


def paints(path):
    """The picture: a column for every paint, light at the top."""
    from PIL import Image
    im=np.zeros((64,WIDE*4,4),np.uint8); im[...,3]=255
    for n,i in COLUMN.items():
        a,b=PAINTS[n]; A=np.array([(a>>16)&255,(a>>8)&255,a&255],float); B=np.array([(b>>16)&255,(b>>8)&255,b&255],float)
        t=np.linspace(1,0,64)[:,None]; im[:,i*4:i*4+4,:3]=(A+(B-A)*t)[:,None,:]
    Image.fromarray(im,"RGBA").save(path)


def unit(v): return v/np.maximum(np.linalg.norm(v,axis=-1,keepdims=True),1e-9)


class Plant:
    """Points and triangles, sorted by what they are made of."""
    def __init__(self,seed=1): self.parts={}; self.rng=np.random.default_rng(seed)
    def add(self,slot,P,T,N,uv0,uv1=None,uv2=None):
        n=len(P); one=np.zeros((n,2)); one[:,0]=1.
        self.parts.setdefault(slot,[]).append((np.asarray(P,float),np.asarray(T,int),unit(np.asarray(N,float)),np.asarray(uv0,float),
            one*0. if uv1 is None else np.asarray(uv1,float),one if uv2 is None else np.asarray(uv2,float)))
    def paint(self,names,n,lo=.35,hi=.75):
        """A column per leaf (one name or several) and how light it is."""
        names=[names] if isinstance(names,str) else names
        col=np.array([COLUMN[x] for x in names])[self.rng.integers(0,len(names),n)]
        return (col+.5)/WIDE,self.rng.uniform(lo,hi,n)

    def leaves(self,P,D,U,L,W,names,ao=1.,soft=None,much=.6,fold=.18,drop=.12,lo=.3,hi=.8,wide=.42,flutter=1.,slot="grow",detail=False,tone=.22):
        """n leaves from P along D, face U; a fold along the middle and a tip that hangs."""
        n=len(P); one=np.ones(n)
        D=unit(D); S=unit(np.cross(D,U)); U=unit(np.cross(S,D)); L=one*L; W=one*W; ao=one*ao; fl=one*flutter
        col,shade=self.paint(names,n,lo,hi)
        a=P; t=P+D*L[:,None]-U*(drop*L)[:,None]; m=P+D*(L*.5)[:,None]+U*(.02*L)[:,None]
        l=P+D*(L*wide)[:,None]+S*(W*.5)[:,None]+U*(fold*W)[:,None]; r=P+D*(L*wide)[:,None]-S*(W*.5)[:,None]+U*(fold*W)[:,None]
        nl=unit(U-S*.45); nr=unit(U+S*.45); nm=U
        if soft is not None:
            soft=unit(soft); nl=unit(nl*(1-much)+soft*much); nr=unit(nr*(1-much)+soft*much); nm=unit(nm*(1-much)+soft*much)
        if detail:
            l2=P+D*(L*.74)[:,None]+S*(W*.32)[:,None]+U*(fold*W*.4)[:,None]-U*(drop*L*.4)[:,None]; r2=P+D*(L*.74)[:,None]-S*(W*.32)[:,None]+U*(fold*W*.4)[:,None]-U*(drop*L*.4)[:,None]
            V=np.stack([a,l,r,m,l2,r2,t],1).reshape(-1,3); N=np.stack([nm,nl,nr,nm,nl,nr,nm],1).reshape(-1,3); k=7
            F=np.array([[0,3,1],[0,2,3],[1,3,4],[3,2,5],[4,3,6],[3,5,6]])
            uv1=np.array([[.5,1],[0,1-wide],[1,1-wide],[.5,.5],[.1,.26],[.9,.26],[.5,0]]); lift=np.array([-1.,.1,.1,-.2,.5,.5,.9]); wav=np.array([0,.5,.5,.5,.8,.8,1.])
        else:
            V=np.stack([a,l,r,t],1).reshape(-1,3); N=np.stack([nm,nl,nr,nm],1).reshape(-1,3); k=4
            F=np.array([[0,3,1],[0,2,3]]); uv1=np.array([[.5,1],[0,1-wide],[1,1-wide],[.5,0]]); lift=np.array([-1.,.1,.1,.9]); wav=np.array([0,.5,.5,1.])
        T=(F[None]+np.arange(n)[:,None,None]*k).reshape(-1,3)
        uv0=np.stack([np.repeat(col,k),np.clip(np.repeat(shade,k)+np.tile(lift,n)*tone,.01,.99)],1)
        uv2=np.stack([np.repeat(ao,k),1.-np.repeat(fl,k)*np.tile(wav,n)],1)
        self.add(slot,V,T,N,uv0,np.tile(uv1,(n,1)),uv2)

    def blades(self,P,D,H,W,names,bend=.35,segs=2,lo=.2,hi=.9,soft=.75,slot="grow",ao0=.35,spread=.2,flutter=1.):
        """Grass: a narrow strip that starts wide, bends over and ends in a point. D: which way it bends."""
        n=len(P); one=np.ones(n); H=one*H; W=one*W; D=unit(np.asarray(D,float)*[1,1,0]); S=np.stack([-D[:,1],D[:,0],0*D[:,0]],1); bend=one*bend
        col,shade=self.paint(names,n,0.,1.); shade=(shade-.5)*spread
        V=[];N=[];U0=[];U1=[];U2=[]
        for k in range(segs+1):
            t=k/segs; w=W*(1-t**1.6)*(.5 if k<segs else 0.)
            c=P+UP*(H*t*(1-.28*bend*t))[:,None]+D*(H*bend*t*t)[:,None]
            nn=unit(UP*soft+unit(UP*(bend*t*1.6)[:,None]-D)*(1-soft)); y=lo+(hi-lo)*t+shade
            for s in ((-1,1) if k<segs else (0,)):
                V.append(c+S*(w*s)[:,None]); N.append(unit(nn+S*.25*s)); U0.append(np.stack([col,np.clip(y,.01,.99)],1)); U1.append(np.tile([.5+.5*s,1-t],(n,1))); U2.append(np.stack([one*(ao0+(1-ao0)*t),1-one*flutter*t*t],1))
        k=len(V); V=np.stack(V,1).reshape(-1,3); N=np.stack(N,1).reshape(-1,3); U0=np.stack(U0,1).reshape(-1,2); U1=np.stack(U1,1).reshape(-1,2); U2=np.stack(U2,1).reshape(-1,2)
        F=[]
        for s in range(segs-1): a=s*2; F+=[[a,a+1,a+3],[a,a+3,a+2]]
        F.append([segs*2-2,segs*2-1,segs*2])
        self.add(slot,V,(np.array(F)[None]+np.arange(n)[:,None,None]*k).reshape(-1,3),N,U0,U1,U2)

    def tube(self,pts,rad,sides=6,slot="bark",paint=None,ao=1.,lo=.3,hi=.6,flat=False,tile=1.,flare=None,sway=0.):
        """A round stem along points. Bark gets UVs in metres; with a paint it wears the picture of paints."""
        pts=np.asarray(pts,float); rad=np.asarray(rad,float)*np.ones(len(pts)); n=len(pts)
        d=unit(np.gradient(pts,axis=0)); ref=np.array([1.,0,0]) if abs(d[0,0])<.8 else np.array([0,1.,0])
        a=unit(np.cross(d,ref)); b=np.cross(d,a); ang=np.linspace(0,2*np.pi,sides+1)
        run=np.concatenate([[0],np.cumsum(np.linalg.norm(np.diff(pts,axis=0),axis=1))])
        ring=np.cos(ang)[None,:,None]*a[:,None]+np.sin(ang)[None,:,None]*b[:,None]
        r=rad[:,None]*np.ones(sides+1)
        if flare is not None: r=r*flare(run[:,None],ang[None,:])
        V=(pts[:,None]+ring*r[...,None]).reshape(-1,3); N=ring.reshape(-1,3)
        i,j=np.meshgrid(np.arange(n-1),np.arange(sides),indexing="ij"); q=(i*(sides+1)+j).ravel(); w=sides+1
        T=np.concatenate([np.stack([q,q+1,q+w+1],1),np.stack([q,q+w+1,q+w],1)])
        around=max(1.,round(2*np.pi*rad.max()/tile)) if rad.max()>.12 else max(.12,2*np.pi*rad.max()/tile)
        if paint is None: uv0=np.stack([np.tile(ang/(2*np.pi)*around,n),np.repeat(run/tile,sides+1)],1)
        else: uv0=np.stack([np.full(n*(sides+1),(COLUMN[paint]+.5)/WIDE),np.repeat(np.linspace(lo,hi,n),sides+1)],1)
        self.add(slot,V,T,N,uv0,None,np.stack([np.full(len(V),ao),np.repeat(1.-sway*np.linspace(0,1,n),sides+1)],1))

    def lathe(self,profile,paint,at=(0,0,0),sides=14,axis=None,ao=1.,dots=None,slot="grow",wob=0.):
        """A round thing turned from (radius, height, light)."""
        at=np.asarray(at,float); pr=np.asarray(profile,float); n=len(pr); ang=np.linspace(0,2*np.pi,sides+1)
        ax=unit(np.asarray(axis if axis is not None else UP,float)); a=unit(np.cross(ax,[1.,.03,0]) if abs(ax[0])<.9 else np.cross(ax,[0,1.,0])); b=np.cross(ax,a)
        ring=np.cos(ang)[:,None]*a+np.sin(ang)[:,None]*b
        V=(at+ring[None]*pr[:,0,None,None]*(1+wob*np.sin(ang*3+1)[None,:,None])+ax*pr[:,1,None,None]).reshape(-1,3)
        t=np.gradient(pr[:,:2],axis=0); N=(ring[None]*t[:,1,None,None]-ax*t[:,0,None,None]).reshape(-1,3)
        if (N.reshape(n,-1,3)[:,0]@ring[0]).sum()+(N.reshape(n,-1,3)[:,0]@ax).sum()*.3<0: N=-N
        i,j=np.meshgrid(np.arange(n-1),np.arange(sides),indexing="ij"); w=sides+1; q=(i*w+j).ravel()
        T=np.concatenate([np.stack([q,q+1,q+w+1],1),np.stack([q,q+w+1,q+w],1)])
        self.add(slot,V,T,N,np.stack([np.full(len(V),(COLUMN[paint]+.5)/WIDE),np.repeat(pr[:,2],w)],1),None,np.stack([np.full(len(V),ao),np.ones(len(V))],1))

    def merged(self):
        out={}
        for slot,parts in self.parts.items():
            V=[];T=[];N=[];A=[];B=[];C=[]; k=0
            for v,t,n,a,b,c in parts:
                # The front of a triangle is the side its normals are on.
                fn=np.cross(v[t[:,1]]-v[t[:,0]],v[t[:,2]]-v[t[:,0]]); s=(fn*(n[t].sum(1))).sum(1)<0
                t=t.copy(); t[s]=t[s][:,[0,2,1]]
                V.append(v);T.append(t+k);N.append(n);A.append(a);B.append(b);C.append(c);k+=len(v)
            out[slot]=tuple(np.concatenate(x) for x in (V,T,N,A,B,C))
        return out


def frame(D):
    """Two directions square to every D."""
    D=unit(D); r=np.where(np.abs(D[:,2:3])<.9,np.array([[0,0,1.]]),np.array([[1.,0,0]])); A=unit(np.cross(r,D)); return A,np.cross(D,A)


def ball(n,rng):
    k=np.arange(n)+.5; z=1-2*k/n; a=np.pi*(1+5**.5)*k; r=np.sqrt(1-z*z); return np.stack([r*np.cos(a),r*np.sin(a),z],1)


def bezier(a,b,c,n):
    t=np.linspace(0,1,n)[:,None]; return a*(1-t)**2+b*2*t*(1-t)+c*t*t


# ------------------------------------------------------------------ out to Unreal
def export(plant,name,folder,only=None,suffix=""):
    import bpy
    got=plant.merged()
    if only: got={k:v for k,v in got.items() if k in only}
    if not got: return 0
    for ob in list(bpy.data.objects): bpy.data.objects.remove(ob,do_unlink=True)
    for me in list(bpy.data.meshes): bpy.data.meshes.remove(me)
    slots=sorted(got); V=[];T=[];N=[];A=[];B=[];C=[];M=[];k=0
    for i,s in enumerate(slots):
        v,t,n,a,b,c=got[s]; V.append(v);T.append(t+k);N.append(n);A.append(a);B.append(b);C.append(c);M.append(np.full(len(t),i));k+=len(v)
    V,T,N,A,B,C,M=(np.concatenate(x) for x in (V,T,N,A,B,C,M))
    me=bpy.data.meshes.new("SM_"+name+suffix); me.vertices.add(len(V)); me.vertices.foreach_set("co",V.astype(np.float32).ravel())
    me.loops.add(len(T)*3); me.loops.foreach_set("vertex_index",T.astype(np.int32).ravel())
    me.polygons.add(len(T)); me.polygons.foreach_set("loop_start",(np.arange(len(T))*3).astype(np.int32)); me.polygons.foreach_set("loop_total",np.full(len(T),3,np.int32)); me.polygons.foreach_set("material_index",M.astype(np.int32))
    me.polygons.foreach_set("use_smooth",np.ones(len(T),bool))
    for s in slots: me.materials.append(bpy.data.materials.get(s) or bpy.data.materials.new(s))
    for n,d in (("UVMap",A),("Leaf",B),("Data",C)):
        lay=me.uv_layers.new(name=n); lay.data.foreach_set("uv",d[T.ravel()].astype(np.float32).ravel())
    me.update(); me.normals_split_custom_set(N[T.ravel()].astype(np.float32))
    ob=bpy.data.objects.new("SM_"+name+suffix,me); bpy.context.scene.collection.objects.link(ob); ob.select_set(True); bpy.context.view_layer.objects.active=ob
    bpy.ops.export_scene.fbx(filepath=str(folder/("SM_"+name+suffix+".fbx")),use_selection=True,add_leaf_bones=False,object_types={"MESH"},bake_anim=False,path_mode="STRIP",mesh_smooth_type="OFF",colors_type="NONE",use_custom_props=False,use_tspace=False)
    return len(T)
