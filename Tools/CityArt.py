"""Generate tileable facade finishes and a palm with tapered, split fronds in Blender."""
import bpy
import numpy as np
from pathlib import Path
from math import pi,cos,sin
import random
from mathutils import Vector

root=Path(__file__).resolve().parents[1]/"Art"/"Ready"
folder=root/"District"
folder.mkdir(parents=True,exist_ok=True)
rng=np.random.default_rng(74672)
N=1024
y,x=np.mgrid[0:N,0:N]
def save(name,data):
    pix=np.ones((N,N,4),dtype=np.float32)
    pix[:,:,:3]=np.clip(data,0.,1.)**2.2
    im=bpy.data.images.new(name,N,N,alpha=False,float_buffer=True)
    im.pixels.foreach_set(np.flipud(pix).flatten())
    im.filepath_raw=str(folder/(name+".png"))
    im.file_format='PNG'
    im.save()

for f,(wall,glass) in enumerate([
    ([.16,.22,.25],[.18,.32,.41]),([.56,.59,.56],[.20,.34,.39]),
    ([.84,.77,.67],[.13,.20,.25]),([.61,.39,.33],[.14,.20,.25]),
    ([.67,.76,.72],[.18,.30,.34]),([.24,.23,.22],[.26,.25,.23])]):
    sx,sy=(64,128) if f<2 else (128,128)
    u,v=x%sx,y%sy
    ix,iy=x//sx,y//sy
    rnd=rng.random((8,1024//sx,6))[iy,ix]
    mat=np.array(wall)*(1.+.055*rnd[:,:,0,None])
    if f==3:
        mat[(y%4==0)|((x+(y//4%2)*6)%15==0)]*=.78
    mat[(u==0)|(v==0)]*=.45
    a,b,d,e=(2,2,12,22) if f==0 else (3,3,6,9) if f==1 else (18,18,14,24)
    if f==4: a,b,d,e=4,4,8,31
    if f==5: a,b,d,e=9,9,10,19
    frame=(u>=a)&(u<sx-b)&(v>=d)&(v<sy-e)
    win=(u>=a+2)&(u<sx-b-2)&(v>=d+3)&(v<sy-e-3)
    mat[frame]=[.065,.079,.095]
    sky=np.array(glass)*(.54+rnd[:,:,1,None]*.85)*(1.08-(v[:,:,None]-d)*.002)
    mat[win]=sky[win]
    blinds=win&(v<d+5+rnd[:,:,2]**5*79)&(rnd[:,:,3]>.3)
    mat[blinds]=([.42,.42,.37]*np.ones((N,N,3))*(.6+rnd[:,:,5,None]*.57))[blinds]
    mat[blinds & (v%4==0)]*=.79
    mat[win & (v<d+8)]*=.52
    mat[win & (u<sx*.33) & (rnd[:,:,3]>.89)]*=1.33
    if f>=2: mat[win & ((abs(u-sx//2)<2)|(v==45))]=[.095,.11,.12]
    mat[(v==sy-e)&(u>=a)&(u<sx-b)]=np.array(wall)*1.3
    if f==0 or f==5: mat[(v==2)|(v==3)]=[.62,.65,.65]
    mat+=rng.standard_normal((N,N,1))*.012
    save("District"+str(f),mat)
    mask=np.full((N,N,3),.82)
    mask[win]=.23
    mask[blinds]=.42
    save("Finish"+str(f),mask)
bpy.ops.wm.read_factory_settings(use_empty=True)
random.seed(5228)
pts=[];faces=[];slots=[]
def surf(points,slot):
    j=len(pts)
    pts.extend(points);faces.append(tuple(range(j,j+len(points))));slots.append(slot)
def trunk(t,a):
    r=(.225-.077*t)*(1.+.035*cos(200*t))+.14*max(0.,1.-t*18)
    return Vector((r*cos(a)+.98*t*t,r*sin(a)+.4*sin(t*4.2),10.8*t))
for i in range(37):
    for k in range(10):
        surf([trunk((i+dt)/37,(k+da)*pi/5) for dt,da in [(0,0),(0,1),(1,1),(1,0)]],0 if i%2 else 1)
for j in range(28):
    a=j*2.399
    f=Vector((cos(a),sin(a),0))
    side=Vector((-sin(a),cos(a),0))
    origin=Vector((.98,-.34,10.7))
    span=random.uniform(3.4,5.1)
    pitch=.1+1.65*(j/28)
    def stem(t):
        return origin+span*(f*(t*.92)+Vector((0,0,pitch*t-1.11*t*t)))
    # Arch narrow, split blades away from the stem. Vary their droop and
    # taper rather than filling the canopy with repeated flat triangles.
    for k in range(29):
        t=k/29.
        p,q=stem(t),stem((k+1)/29.)
        surf([p-side*.032,p+side*.032,q+side*.029,q-side*.029],2)
        for s in (-1,1):
            t0=(k+random.uniform(.01,.38))/29.
            tip=stem(t0)
            w=(sin((t0+.012)*pi)**.62)*random.uniform(.57,.84)
            direction=side*s*w+f*(.36-t*.13)+Vector((0,0,-random.uniform(.04,.18)))
            elbow=tip+direction*.58
            end=tip+direction+Vector((0,0,-random.uniform(.18,.49)))
            edge=(q-p)*random.uniform(.22,.37)
            shade=random.choice([2,3,3,4]) if j>6 else 3
            surf([tip-edge,tip+edge,elbow+edge*.87,elbow-edge*.87],shade)
            surf([elbow-edge*.87,elbow+edge*.87,end],shade)
obj=bpy.data.meshes.new("Palm")
obj.from_pydata(pts,[],faces)
obj.update()
for name in ["Bark","Wood","Leaf","Shade","Sun"]:
    obj.materials.append(bpy.data.materials.new(name))
for face,idx in zip(obj.polygons,slots):
    face.material_index=idx
    face.use_smooth=idx<2
tree=bpy.data.objects.new("SM_Coconut",obj)
bpy.context.scene.collection.objects.link(tree)
bpy.context.view_layer.objects.active=tree
tree.select_set(True)
bpy.ops.export_scene.fbx(filepath=str(root/"SM_Coconut.fbx"),use_selection=True,bake_anim=False,path_mode='STRIP')
