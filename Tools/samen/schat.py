"""The chest for two (IslandSamenSchat.h): a shut chest, its lid that turns about the hinge, and a lock. Metres, front is +X.
  blender -b --factory-startup -t 2 --python Tools/samen/schat.py        writes Art/Samen/SM_*.fbx
The name of a material says what it wears in the game (IslandSamenSchatShow.cpp): C_ matt paint, G_ shining metal, L_ light, P_ the colour of whoever opened it."""
import sys
from pathlib import Path
from math import sin,cos,pi
here=Path(__file__).resolve(); sys.path.insert(0,str(here.parents[1]))
import BuildVehicles as V
from BuildVehicles import start,style,cube,loft
import bpy,bmesh
from mathutils import Matrix,Vector
V.out=here.parents[2]/"Art"/"Samen"; V.out.mkdir(parents=True,exist_ok=True)
WOOD=["C_a8652c","C_9a5a26","C_b57134"]; DARK="C_5a3114"; GOLD="G_ffc21a"

def rod(points,r,mat,k=10):
    rings=[]; n=len(points)
    for i,p in enumerate(points):
        p=Vector(p); d=(Vector(points[min(n-1,i+1)])-Vector(points[max(0,i-1)])).normalized(); s=Vector((1,0,0)); s=(s-d*s.dot(d)).normalized() if abs(d.x)<.95 else Vector((0,0,1)); t=d.cross(s)
        rings.append([tuple(p+(s*cos(2*pi*a/k)+t*sin(2*pi*a/k))*r) for a in range(k)])
    return loft(rings,mat,0,True)
def knob(p,r,mat=GOLD):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=12,ring_count=8,location=p); o=bpy.context.object; o.dimensions=(r*2,r*2,r*2); bpy.ops.object.transform_apply(location=False,rotation=False,scale=True); return style(o,mat,0,True)

DEEP,WIDE,TALL=.98,1.62,.74
def heap():
    """Gold up to the brim and over it: coins as they fell, big enough to see from where he stands, and gems between them."""
    import random; r=random.Random(7)
    def high(x,y): return TALL+.01+.20*max(0.,1-(x/(DEEP*.5))**2)*max(0.,1-(y/(WIDE*.5))**2)
    n,m=9,13; W1,D1=WIDE*.5-.07,DEEP*.5-.07                      # the heap under the coins, that shines
    pts=[(-D1+2*D1*i/(n-1),-W1+2*W1*j/(m-1)) for i in range(n) for j in range(m)]
    d=bpy.data.meshes.new("H"); d.from_pydata([(x,y,high(x,y)-.035) for x,y in pts],[],[(i*m+j,(i+1)*m+j,(i+1)*m+j+1,i*m+j+1) for i in range(n-1) for j in range(m-1)]); d.update()
    o=bpy.data.objects.new("H",d); bpy.context.collection.objects.link(o); style(o,"L_ffb21a")
    for i in range(120):
        x,y=r.uniform(-D1+.05,D1-.05),r.uniform(-W1+.05,W1-.05); tilt=r.uniform(.05,.75) if i%6 else 1.35
        bpy.ops.mesh.primitive_cylinder_add(vertices=14,radius=.066,depth=.020,location=(x,y,high(x,y)+.004+.012*(i%3)),rotation=(tilt*cos(i*2.4),tilt*sin(i*2.4),0)); style(bpy.context.object,GOLD if i%3 else "G_ffd95a")
    for i,c in enumerate(["G_ff3355","G_2f8bff","G_33d65a","G_b04cff","G_ff3355","G_2f8bff","G_ffffff"]):
        x,y=r.uniform(-.28,.30),-.56+i*.19+r.uniform(-.03,.03)
        bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=1,radius=.075,location=(x,y,high(x,y)+.045),rotation=(r.random()*3,r.random()*3,0)); style(bpy.context.object,c)
def body():
    start()
    cube((0,0,TALL*.5),(DEEP-.07,WIDE-.07,TALL-.06),DARK,.02)
    for k in range(4):                                            # planks round it, each its own brown
        z=.10+k*(TALL-.12)/4+.07
        cube((0,0,z),(DEEP,WIDE,(TALL-.12)/4-.012),WOOD[k%3],.018)
    cube((0,0,.05),(DEEP+.05,WIDE+.05,.10),GOLD,.02); cube((0,0,TALL-.02),(DEEP+.05,WIDE+.05,.07),GOLD,.02)
    for y in (-WIDE*.5+.09,0,WIDE*.5-.09): cube((0,y,TALL*.5),(DEEP+.045,.13,TALL-.02),GOLD,.018)
    for y in (-WIDE*.5+.09,0,WIDE*.5-.09):
        for z in (.2,.38,.56): knob((DEEP*.5+.022,y,z),.026,"G_ffe08a"); knob((-DEEP*.5-.022,y,z),.026,"G_ffe08a")
    for x in (-1,1):
        for y in (-1,1): knob((x*(DEEP*.5-.02),y*(WIDE*.5-.02),.0),.09)
    for s in (-1,1):                                              # rope handles
        rod([(-.2*cos(pi*i/10),s*(WIDE*.5+.03+.10*sin(pi*i/10)),.44-.08*sin(pi*i/10)) for i in range(11)],.026,"C_e9d9b0")
    for y in (-.4,.4): cube((DEEP*.5+.03,y,TALL-.12),(.05,.17,.20),GOLD,.02)     # where the locks hang
    # What shines when it is open.
    heap()
    V.export("SM_SchatKist")

def lid():
    """The hinge is the origin: at the back, on top of the chest. Shut it lies forward, over +X."""
    start(); r=DEEP*.5; high=.80
    def arc(y,q): return [(r-q*cos(pi*i/14)*r/r if False else r-q*cos(pi*i/14),y,q*high*sin(pi*i/14)) for i in range(15)]
    n=7
    for k in range(n):                                            # planks over the round
        a0,a1=pi*k/n+.012,pi*(k+1)/n-.012; pts=[]
        for y in (-WIDE*.5,WIDE*.5):
            for a,q in ((a0,r),(.5*(a0+a1),r*1.012),(a1,r),(a1,r-.05),(a0,r-.05)): pts.append((r-q*cos(a),y,q*high*sin(a)+.015))
        d=bpy.data.meshes.new("P"); d.from_pydata(pts,[],[(0,1,6,5),(1,2,7,6),(2,3,8,7),(3,4,9,8),(4,0,5,9),(0,4,3,2,1),(5,6,7,8,9)]); d.update()
        b=bmesh.new(); b.from_mesh(d); bmesh.ops.recalc_face_normals(b,faces=list(b.faces)); b.to_mesh(d); b.free()
        o=bpy.data.objects.new("P",d); bpy.context.collection.objects.link(o); style(o,WOOD[k%3],.008)
    for y in (-WIDE*.5+.02,WIDE*.5-.02):                          # the ends
        loft([[(r-q*cos(pi*i/14),y+e,q*high*sin(pi*i/14)+.015) for i in range(15)] for e,q in ((-.02,r-.03),(.02,r-.03))],WOOD[1],0,False)
    for y in (-WIDE*.5+.09,0,WIDE*.5-.09):
        rings=[[(r-q*cos(pi*i/14),y+e,q*high*sin(pi*i/14)+.015) for i in range(15)] for e,q in ((-.065,r-.02),(-.065,r+.028),(.065,r+.028),(.065,r-.02))]; loft(rings,GOLD,0,False)
        for a in (.35,.5,.65): knob((r-(r+.03)*cos(pi*a),y,(r+.03)*high*sin(pi*a)+.015),.026,"G_ffe08a")
    cube((r,0,.03),(DEEP+.05,WIDE+.05,.06),GOLD,.02)
    for y in (-.4,.4): cube((DEEP+.03,y,.0),(.045,.15,.24),GOLD,.02)
    cube((r,0,-.006),(DEEP-.12,WIDE-.12,.012),DARK,0)
    # A star on top of the front.
    a=pi*.80; c=Vector((r-(r+.03)*cos(a),0,(r+.03)*high*sin(a)+.02)); f=Vector((-cos(a),0,sin(a)/high)).normalized(); up=Vector((-f.z,0,f.x)); side=Vector((0,1,0))
    if up.z<0: up=-up
    pts=[]
    for e in (.0,.035):
        for i in range(10): q=.17 if i%2==0 else .08; w=pi/2+i*pi/5; pts.append(tuple(c+side*(q*cos(w))+up*(q*sin(w))+f*e))
    pts+=[tuple(c+f*.075)]
    d=bpy.data.meshes.new("S"); d.from_pydata(pts,[],[(i,(i+1)%10,10+(i+1)%10,10+i) for i in range(10)]+[(10+i,10+(i+1)%10,20) for i in range(10)]+[tuple(range(9,-1,-1))]); d.update()
    b=bmesh.new(); b.from_mesh(d); bmesh.ops.recalc_face_normals(b,faces=list(b.faces)); b.to_mesh(d); b.free()
    o=bpy.data.objects.new("S",d); bpy.context.collection.objects.link(o); style(o,"L_ffd21f")
    V.export("SM_SchatDeksel")

def lock():
    """Hangs from the origin, which is the top of its bow; .42 high, big enough to see from across the meadow."""
    start(); r=.085
    rod([(0,-r,-.20),(0,-r,-.10)]+[(0,-r*cos(pi*i/10),-.10+r*sin(pi*i/10)) for i in range(1,10)]+[(0,r,-.10),(0,r,-.20)],.026,"G_dfe6f0")
    o=cube((0,0,-.285),(.13,.29,.24),"P_lock",.045)
    cube((0,0,-.185),(.10,.24,.03),"G_ffc21a",.012)
    o=bpy.ops.mesh.primitive_cylinder_add(vertices=20,radius=.036,depth=.02,location=(.066,0,-.262),rotation=(0,pi/2,0)); style(bpy.context.object,"C_14213f")
    cube((.066,0,-.315),(.02,.030,.09),"C_14213f",.004)
    V.export("SM_SchatSlot")
body(); lid(); lock()
