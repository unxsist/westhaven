"""Things to collect, knock over and fly: stars, rings, boost pads, loose toys, the
parachute, a helipad and a small helicopter. Dimensions are metres. Run headless
in Blender. A material called C_rrggbb is painted that colour by the game, G_ is
the same with a gloss, L_ glows."""
import sys
from pathlib import Path
from math import sin,cos,pi,sqrt,atan2
sys.path.insert(0,str(Path(__file__).parent))
from BuildVehicles import start,style,cube,tube,loft,export,ellipse
import bpy,bmesh
from mathutils import Vector

def mesh(name,points,faces,mat,smooth=False,bevel=0):
    data=bpy.data.meshes.new(name)
    data.from_pydata(points,[],faces)
    data.update()
    bm=bmesh.new()
    bm.from_mesh(data)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bm.to_mesh(data)
    bm.free()
    ob=bpy.data.objects.new(name,data)
    bpy.context.collection.objects.link(ob)
    return style(ob,mat,bevel,smooth)

def lathe(profile,mat,steps=24,smooth=True):
    """Turn a list of (radius, height) around the vertical axis."""
    return loft([[(r*cos(2*pi*i/steps),r*sin(2*pi*i/steps),z) for i in range(steps)] for r,z in profile],mat,0,smooth)

def ball(pos,size,mat,segments=20):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=segments,ring_count=segments//2+2,location=pos)
    obj=bpy.context.object
    obj.dimensions=size
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    return style(obj,mat,0,True)

def paint(obj,choose):
    """Give every face the material that `choose(centre, normal)` names."""
    names=[]
    for poly in obj.data.polygons:
        name=choose(poly.center,poly.normal)
        if name not in names:
            names.append(name)
            obj.data.materials.append(bpy.data.materials.get(name) or bpy.data.materials.new(name))
        poly.material_index=names.index(name)
    return obj

def star():
    start()
    pts=[]
    for z in (-.17,.17):
        for i in range(10):
            r=.95 if i%2==0 else .43
            a=pi/2+i*pi/5
            pts.append((z*.55,r*cos(a),r*sin(a)))
    # A raised centre on both faces catches the light as it turns.
    pts+=[(-.34,0.,0.),(.34,0.,0.)]
    faces=[]
    for i in range(10):
        j=(i+1)%10
        faces+=[(i,j,20),(10+j,10+i,21),(i,10+i,10+j,j)]
    mesh("Star",pts,faces,"G_ffc71f")
    export("SM_Star")

def ring():
    start()
    bpy.ops.mesh.primitive_torus_add(major_radius=6.5,minor_radius=.42,major_segments=48,minor_segments=10,
                                     rotation=(0,pi/2,0))
    obj=bpy.context.object
    bpy.ops.object.transform_apply(location=False,rotation=True,scale=True)
    for poly in obj.data.polygons: poly.use_smooth=True
    paint(obj,lambda c,n:"L_ff7a12" if int((atan2(c.z,c.y)+pi)/(2*pi)*12+.001)%2 else "L_fff6dd")
    export("SM_Ring")

def pad():
    start()
    cube((0,0,.03),(5.2,4.2,.06),"C_141b2c",.01)
    for k in range(3):
        x=-1.5+k*1.45
        for s in (-1,1):
            cube((x,s*.74,.075),(.52,1.9,.03),"L_2ff2ff",0,(0,0,s*.62))
    cube((0,0,.07),(5.2,.12,.02),"L_ffd21f",0).location.y=2.04
    cube((0,-2.04,.07),(5.2,.12,.02),"L_ffd21f",0)
    export("SM_Pad")

def cone():
    start()
    cube((0,0,.03),(.6,.6,.06),"C_e8480c",.012)
    lathe([(.24,.06),(.19,.26)],"C_ff5a14",16)
    lathe([(.19,.26),(.145,.44)],"C_f6f6f2",16)
    lathe([(.145,.44),(.1,.62)],"C_ff5a14",16)
    lathe([(.1,.62),(.055,.8),(.03,.82)],"C_f6f6f2",16)
    export("SM_Cone")

def crate():
    start()
    cube((0,0,.5),(.94,.94,.94),"C_c28d4f",.01)
    for s in (-1,1):
        for axis in range(3):
            for t in (-1,1):
                size=[.1,.1,.1]; pos=[0,0,.5]
                size[axis]=1.
                a,b=[k for k in range(3) if k!=axis]
                pos[a]+=s*.45; pos[b]+=t*.45
                cube(tuple(pos),tuple(size),"C_8f5d2c",.012)
    export("SM_Crate")

def barrel():
    start()
    lathe([(.0,0.),(.29,0.),(.31,.04),(.31,.86),(.29,.9),(0.,.9)],"G_1c6fd6",20)
    for z in (.2,.7):
        lathe([(.31,z-.035),(.335,z-.02),(.335,z+.02),(.31,z+.035)],"G_f4c21c",20)
    lathe([(.1,.9),(.1,.93),(0.,.93)],"C_22262c",12)
    export("SM_Barrel")

def pin():
    start()
    lathe([(0.,0.),(.2,0.),(.27,.12),(.3,.34),(.25,.6),(.14,.84),(.12,.96),(.165,1.1),(.17,1.2),
           (.12,1.31),(0.,1.35)],"G_f6f5ef",20)
    for z in (.84,.93):
        r=.142 if z<.9 else .125
        lathe([(r,z-.025),(r+.012,z),(r,z+.025)],"C_d81e1e",20)
    export("SM_Pin")

def bale():
    start()
    cube((0,0,.42),(1.35,.9,.84),"C_d8b24a",.06)
    for x in (-.36,.36):
        cube((x,0,.42),(.05,.93,.87),"C_86662a",.01)
    export("SM_Bale")

def bin():
    start()
    loft([[(-.27,-.3,.08),(.27,-.3,.08),(.27,.3,.08),(-.27,.3,.08)],
          [(-.31,-.35,1.),(.31,-.35,1.),(.31,.35,1.),(-.31,.35,1.)]],"C_2c7c46",.02,False)
    cube((0,.02,1.03),(.68,.78,.07),"C_22633a",.02)
    cube((0,-.39,.98),(.5,.05,.05),"C_1c1f22",.01)
    for s in (-1,1):
        tube((s*.3,-.3,.1),(s*.36,-.3,.1),.1,"C_17181b")
    export("SM_Bin")

def tyre():
    start()
    bpy.ops.mesh.primitive_torus_add(major_radius=.3,minor_radius=.13,major_segments=28,minor_segments=10,location=(0,0,.13))
    obj=bpy.context.object
    for poly in obj.data.polygons: poly.use_smooth=True
    style(obj,"C_17181b")
    export("SM_Tyre")

def football():
    start()
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=5,radius=1.,location=(0,0,1.))
    obj=bpy.context.object
    for poly in obj.data.polygons: poly.use_smooth=True
    phi=(1+sqrt(5))/2
    corners=[Vector(v).normalized() for v in
             [(0,s,t*phi) for s in (-1,1) for t in (-1,1)]+[(s,t*phi,0) for s in (-1,1) for t in (-1,1)]+
             [(t*phi,0,s) for s in (-1,1) for t in (-1,1)]]
    def patch(c,n):
        d=(c-Vector((0,0,1.))).normalized()
        return "G_14161a" if max(d.dot(k) for k in corners)>.951 else "G_f3f3ee"
    paint(obj,patch)
    export("SM_Football")

def beachball():
    start()
    ball((0,0,.6),(1.2,1.2,1.2),"unused",24)
    obj=bpy.context.object
    obj.data.materials.clear()
    tints=["G_ff3b30","G_ffffff","G_1e88ff","G_ffd21f","G_ffffff","G_21c063"]
    paint(obj,lambda c,n:"G_ffffff" if abs(c.z-.6)>.55 else tints[int((atan2(c.y,c.x)+pi)/(2*pi)*6-.0001)%6])
    export("SM_BeachBall")

def duck():
    start()
    ball((0,0,.52),(1.9,1.3,1.05),"G_ffd21f")
    ball((-.78,0,.82),(.6,.62,.5),"G_ffd21f")
    ball((.62,0,1.3),(.86,.84,.82),"G_ffd21f")
    for s in (-1,1):
        ball((.02,s*.6,.6),(1.,.2,.56),"G_f5bd0c")
        ball((.93,s*.21,1.45),(.13,.13,.15),"G_101114")
    ball((1.08,0,1.2),(.46,.44,.16),"G_ff7a12")
    export("SM_Duck")

def chute():
    start()
    gores=10
    rows=7
    pts=[]
    faces=[]
    def at(i,j):
        a=2*pi*i/gores
        t=j/rows*pi*.5
        # Scalloped panels billow between the lines.
        r=3.4*sin(t) if j else 0.
        return (r*cos(a),r*sin(a),5.+2.15*cos(t))
    for g in range(gores):
        for half in range(2):
            name="C_ff3b30" if g%2 else "C_ffffff"
            a0=g+half*.5; a1=g+half*.5+.5
            base=len(pts)
            for j in range(rows+1):
                pts.append(at(a0,j)); pts.append(at(a1,j))
            for j in range(rows):
                faces.append((base+2*j,base+2*j+1,base+2*j+3,base+2*j+2,name))
    by={}
    for f in faces: by.setdefault(f[4],[]).append(f[:4])
    for name,quads in by.items():
        ob=mesh("Canopy",pts,quads,name,True)
        solid=ob.modifiers.new("Skin","SOLIDIFY")
        solid.thickness=.04
    for g in range(gores):
        a=2*pi*g/gores
        s=cos(a)*.24,sin(a)*.5
        tube((3.4*cos(a),3.4*sin(a),5.),(s[0]*.3,(1 if sin(a)>0 else -1)*.2+s[1]*.1,1.45),.012,"C_e9e9e4")
    export("SM_Chute")

def helipad():
    start()
    lathe([(0.,0.),(7.2,0.),(7.2,.08),(0.,.08)],"C_30353b",40,False)
    n=48
    pts=[(r*cos(2*pi*i/n),r*sin(2*pi*i/n),.1) for i in range(n) for r in (5.6,6.3)]
    mesh("Circle",pts,[(2*i,2*i+1,(2*i+3)%(2*n),(2*i+2)%(2*n)) for i in range(n)],"C_f6c61c")
    for s in (-1,1):
        cube((0,s*1.6,.1),(4.6,.7,.03),"C_f4f4f0",0)
    cube((0,0,.1),(.7,3.2,.03),"C_f4f4f0",0)
    export("SM_Helipad")

def marker():
    start()
    lathe([(0.,0.),(.62,.95),(.62,1.05),(0.,1.5)],"L_2ff2ff",4,False)
    export("SM_Marker")

def campfire():
    start()
    for i in range(7):
        a=2*pi*i/7
        ball((.75*cos(a),.75*sin(a),.12),(.38,.34,.26),"C_70747a",8)
    for i in range(4):
        a=pi*i/4
        tube((-.62*cos(a),-.62*sin(a),.1),(.62*cos(a),.62*sin(a),.34),.09,"C_5a3a22")
    export("SM_Campfire")

def chopper():
    """A small friendly helicopter, nose along +X, skids on the ground."""
    start()
    def hull(x):
        # Radius and centre height of the cabin, tapering into the boom.
        t=(x+1.7)/4.
        r=.2+.74*max(0.,sin(pi*min(1.,max(0.,t))**.72))
        return r,1.42-.1*t
    loft([ellipse(x,hull(x)[1],hull(x)[0],hull(x)[0]*1.08) for x in [-1.7+.2*i for i in range(21)]],"Auto",0,True)
    loft([ellipse(x,1.62+(.05*(x+1.6)),.21+(x+5.6)*.018,.23+(x+5.6)*.02) for x in (-5.6,-4.5,-3.2,-1.6)],"Auto",0,True)
    # Bubble canopy over the front half.
    ball((1.18,0,1.5),(1.75,1.5,1.22),"Glass")
    cube((-5.45,0,2.05),(.7,.09,1.15),"Accent",.02,(0,-.38,0))
    cube((-5.3,0,1.58),(.5,1.25,.07),"Accent",.02)
    for s in (-1,1):
        tube((-1.,s*.86,.08),(1.75,s*.86,.08),.055,"Alloy")
        tube((1.75,s*.86,.08),(2.05,s*.86,.22),.055,"Alloy")
        for x in (-.55,1.05):
            tube((x,s*.5,.86),(x,s*.86,.1),.04,"Alloy")
        cube((.15,s*.79,1.32),(1.5,.04,.1),"Accent",.01)
    tube((0,0,2.1),(0,0,2.62),.09,"Alloy")
    ball((-.25,0,2.18),(1.5,.85,.5),"Auto")
    export("SM_Chopper")
    start()
    tube((0,0,-.02),(0,0,.1),.16,"Alloy")
    for k in range(3):
        a=2*pi*k/3
        blade=cube((2.25*cos(a),2.25*sin(a),.06),(4.3,.24,.035),"Rubber",.008,(0,0,a))
        cube((4.25*cos(a),4.25*sin(a),.06),(.3,.245,.04),"Amber",.004,(0,0,a))
    export("SM_ChopperRotor")
    start()
    tube((0,-.05,0),(0,.07,0),.07,"Alloy")
    for k in range(2):
        cube((0,.02,0),(.11,.03,1.5),"Rubber",.006,(0,k*pi/2,0))
    export("SM_ChopperTail")

for build in (star,ring,pad,cone,crate,barrel,pin,bale,bin,tyre,football,beachball,duck,chute,helipad,marker,campfire,chopper):
    build()
print("TOYS_READY",flush=True)
