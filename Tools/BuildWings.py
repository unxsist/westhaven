"""What turns the sports car into the flying car: a wing with a lift fan in it, a jet engine, a float
and the glowing ring under a folded wheel. Dimensions are metres, x forwards, y outwards from the car.
Each part is made once; the game mirrors it for the other side. Run headless in Blender.
Material names work as in BuildToys.py: Auto is the colour of the car, C_ paint, G_ gloss, L_ light."""
import sys
from pathlib import Path
from math import sin,cos,pi
sys.path.insert(0,str(Path(__file__).parent))
from BuildVehicles import start,style,cube,tube,loft,export
import bpy,bmesh
from mathutils import Vector

DARK,METAL,LIT,SUN="G_1a1e26","C_8d96a3","L_5fd8ff","G_ffb21a"

def band(rings,mat,smooth=True):
    """Rings joined to each other, the last to the first when they are the same, without lids."""
    k=len(rings[0]); closed=rings[0]==rings[-1]
    if closed: rings=rings[:-1]
    n=len(rings); faces=[]
    for j in range(n if closed else n-1):
        q=(j+1)%n
        for i in range(k): faces.append((j*k+i,j*k+(i+1)%k,q*k+(i+1)%k,q*k+i))
    data=bpy.data.meshes.new(mat); data.from_pydata([v for r in rings for v in r],[],faces); data.update()
    bm=bmesh.new(); bm.from_mesh(data); bmesh.ops.remove_doubles(bm,verts=list(bm.verts),dist=1e-5)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces)); bm.to_mesh(data); bm.free()
    ob=bpy.data.objects.new(mat,data); bpy.context.collection.objects.link(ob)
    return style(ob,mat,0,smooth)
def lathe_x(profile,mat,centre=(0,0,0),steps=36,smooth=True):
    """(x, radius) turned around the axis that points forwards."""
    cx,cy,cz=centre
    return band([[(cx+x,cy+r*cos(2*pi*i/steps),cz+r*sin(2*pi*i/steps)) for i in range(steps)] for x,r in profile],mat,smooth)
def lathe_z(profile,mat,centre=(0,0,0),steps=40,smooth=True):
    cx,cy,cz=centre
    return band([[(cx+r*cos(2*pi*i/steps),cy+r*sin(2*pi*i/steps),cz+z) for i in range(steps)] for r,z in profile],mat,smooth)

def section(y,lead,chord,thick,z,n=26):
    """A wing profile across x at distance y from the car, nose rounded, tail sharp."""
    ring=[]
    for i in range(n):
        a=2*pi*i/n; u=.5-.5*cos(a)                     # 0 at the nose, 1 at the tail
        h=thick*1.9*(u**.5)*(1-u)*(1. if a<pi else -.72)
        ring.append((lead-chord*u,y,z+h))
    return ring
SPAN=2.15
def plan(t):
    """lead, chord, thickness, height along the span"""
    return .95-1.25*t,1.9-1.12*t,.15-.095*t,.02+.16*t*t
def patch(t0,t1,grow,mat,n=7):
    """A sleeve around part of the wing: a painted band or a light."""
    rings=[]
    for k in range(n):
        t=t0+(t1-t0)*k/(n-1); lead,chord,thick,z=plan(t)
        rings.append(section(t*SPAN,lead+grow*.5,chord+grow,thick+grow*1.4,z))
    return loft(rings,mat,0,True)

def cut(obj,tool):
    m=obj.modifiers.new("Hole","BOOLEAN"); m.object=tool; m.operation='DIFFERENCE'; m.solver='EXACT'
    bpy.context.view_layer.objects.active=obj
    bpy.ops.object.modifier_apply(modifier="Hole")
FAN=(.02,.62,.04); FANR=.46

def wing():
    start()
    rings=[]
    for k in range(17):
        t=k/16; lead,chord,thick,z=plan(t); rings.append(section(t*SPAN,lead,chord,thick,z))
    skin=loft(rings,"Auto",0,True)
    bpy.ops.mesh.primitive_cylinder_add(vertices=48,radius=FANR,depth=1.,location=(FAN[0],FAN[1],0))
    tool=bpy.context.object
    style(tool,DARK); cut(skin,tool); bpy.data.objects.remove(tool)
    # The duct with its lip, and the struts that hold the fan.
    lathe_z([(FANR-.012,-.12),(FANR+.03,-.10),(FANR+.055,.0),(FANR+.045,.1),(FANR+.005,.135),(FANR-.028,.1),(FANR-.03,-.1),(FANR-.012,-.12)],DARK,FAN)
    lathe_z([(FANR+.047,.076),(FANR+.063,.09),(FANR+.05,.108),(FANR+.034,.1),(FANR+.047,.076)],LIT,FAN)
    for k in range(3):
        a=2*pi*k/3+.3
        tube((FAN[0]+.06*cos(a),FAN[1]+.06*sin(a),-.07),(FAN[0]+(FANR-.02)*cos(a),FAN[1]+(FANR-.02)*sin(a),-.07),.018,METAL)
    # Two bright bands, the light along the nose and a flap at the back.
    patch(.62,.70,.012,SUN); patch(.735,.76,.012,"G_f4f6f8")
    for t0,t1 in ((.46,.98),):
        rings=[]
        for k in range(12):
            t=t0+(t1-t0)*k/11; lead,chord,thick,z=plan(t)
            rings.append([(lead+.012+.022*cos(a),t*SPAN,z+.022*sin(a)) for a in (i*pi/4 for i in range(8))])
        loft(rings,LIT,0,True)
    for k in range(2):
        t0=.40+k*.3; t1=t0+.27
        a,b=plan(t0),plan(t1)
        x0,x1=a[0]-a[1]*.93,b[0]-b[1]*.93
        obj=loft([[(x0+.17,t0*SPAN,a[3]+.028),(x0-.1,t0*SPAN,a[3]+.004),(x0-.1,t0*SPAN,a[3]-.008),(x0+.17,t0*SPAN,a[3]-.026)],
                  [(x1+.15,t1*SPAN,b[3]+.024),(x1-.09,t1*SPAN,b[3]+.004),(x1-.09,t1*SPAN,b[3]-.008),(x1+.15,t1*SPAN,b[3]-.022)]],DARK,.004,False)
    # The winglet, standing up at the tip, with a lamp on top.
    lead,chord,thick,z=plan(1.)
    rings=[]
    for k in range(9):
        s=k/8; y=SPAN+.02+.17*sin(min(1.,s*1.25)*pi/2); h=z+.62*s*s+.06*s
        c=chord*(1.-.42*s); l=lead-.34*s
        tilt=min(1.,s*2.2)
        ring=[]
        for i in range(26):
            a=2*pi*i/26; u=.5-.5*cos(a); w=(.045-.018*s)*1.9*(u**.5)*(1-u)*(1. if a<pi else -.72)
            ring.append((l-c*u,y-w*tilt,h+w*(1-tilt)))
        rings.append(ring)
    loft(rings,"Auto",0,True)
    bpy.ops.mesh.primitive_uv_sphere_add(segments=12,ring_count=8,radius=.045,location=(lead-.5,SPAN+.19,z+.69)); style(bpy.context.object,"L_ff5b2e",0,True)
    # The hinge.
    tube((.62,-.02,.0),(-.62,-.02,.0),.055,METAL)
    export("SM_FlyWing")

def fan():
    start()
    lathe_z([(.0,.05),(.05,.045),(.085,.01),(.085,-.05),(.0,-.055)],METAL)
    for k in range(7):
        a=2*pi*k/7
        rings=[]
        for j in range(5):
            r=.07+(.415-.07)*j/4; w=.075+.05*j/4; pitch=.75-.42*j/4
            c=Vector((r*cos(a),r*sin(a),0)); t=Vector((-sin(a),cos(a),0))
            rings.append([tuple(c+t*(w*cos(b)*cos(pitch))+Vector((0,0,w*cos(b)*sin(pitch)+.008*sin(b)))) for b in (i*pi/4 for i in range(8))])
        loft(rings,DARK if k else SUN,0,True)
    export("SM_FlyFan")

def jet():
    start()
    # Shell, open at both ends.
    lathe_x([(.80,.205),(.83,.232),(.79,.262),(.5,.285),(.05,.285),(-.35,.262),(-.62,.22),(-.64,.2),(-.6,.185),(-.3,.21),(.1,.225),(.6,.205),(.80,.205)],"Auto")
    lathe_x([(.80,.20),(.838,.232),(.80,.268),(.74,.273),(.74,.2),(.80,.20)],METAL)
    for x in (.36,.30): lathe_x([(x+.02,.2865),(x+.018,.291),(x-.018,.291),(x-.02,.2865),(x,.27),(x+.02,.2865)],SUN if x>.33 else "G_f4f6f8")
    # The fan in front, with its spinner, and the hot end at the back.
    lathe_x([(.74,.0),(.70,.035),(.62,.07),(.55,.08),(.5,.0)],SUN)
    for k in range(16):
        a=2*pi*k/16
        cube((.585,.14*cos(a),.14*sin(a)),(.014,.135,.05),METAL,.002,(a,0,0))
    lathe_x([(.5,.0),(.5,.21),(.48,.21),(.48,.0)],"C_11141a")
    lathe_x([(-.42,.0),(-.42,.2),(-.45,.2),(-.45,.0)],"L_ffab45")
    lathe_x([(-.4,.11),(-.62,.06),(-.74,.0)],DARK)
    for k in range(14):
        a=2*pi*k/14
        cube((-.63,.198*cos(a),.198*sin(a)),(.16,.07,.012),DARK,.002,(a+pi/2,.12*cos(a)*0,0))
    # The foot that carries it.
    loft([[(.34,-.07,-.2),(.34,.0,-.2),(-.34,.0,-.2),(-.34,-.07,-.2)],[(.22,-.2,-.46),(.22,-.11,-.46),(-.42,-.11,-.46),(-.42,-.2,-.46)]],DARK,.008,False)
    export("SM_FlyJet")

def float_():
    start()
    # A slender hull: round on top, a soft keel below, nose up.
    rings=[]
    n=25
    for j in range(n):
        u=j/(n-1); x=2.25-4.5*u
        full=max(.0,(1-(2*u-1)**4))**.5 if u>.5 else max(.0,1-(1-2*u)**2.6)**.62
        w=.27*max(.03,full); h=.23*max(.05,full); lift=.26*max(0.,1-u*3.1)**2
        ring=[]
        for i in range(24):
            a=2*pi*i/24
            y=w*cos(a)*(1. if sin(a)>0 else 1.-.35*abs(sin(a))**1.5)
            z=h*sin(a)*(.8 if sin(a)>0 else 1.15)
            ring.append((x,y,z+lift))
        rings.append(ring)
    hull=loft(rings,"G_ffffff",0,True)
    # Two colours: orange below and above, white around the middle.
    for name in ("G_ff6a1a",): hull.data.materials.append(bpy.data.materials.get(name) or bpy.data.materials.new(name))
    for poly in hull.data.polygons:
        c=poly.center; poly.material_index=1 if (abs(c.z-.26*max(0.,1-(2.25-c.x)/4.5*3.1)**2)>.1 or c.x>1.55 or c.x<-1.75) else 0
    cube((0,0,.2),(2.6,.2,.03),DARK,.01)
    for x in (1.15,-1.1):
        tube((x,-.05,.18),(x,-.62,.36),.04,METAL)
    for x in (.2,-.2,-.6): cube((x,.262,.03),(.2,.02,.05),"G_1a1e26",.006)
    # A little rudder and a light at the stern.
    loft([[(-2.02,-.012,.1),(-2.02,.012,.1),(-2.34,.006,.1),(-2.34,-.006,.1)],[(-2.12,-.01,.5),(-2.12,.01,.5),(-2.36,.005,.5),(-2.36,-.005,.5)]],SUN,.003,False)
    export("SM_FlyFloat")

def glow():
    start()
    bpy.ops.mesh.primitive_torus_add(major_radius=.235,minor_radius=.028,major_segments=40,minor_segments=10); style(bpy.context.object,LIT,0,True)
    bpy.ops.mesh.primitive_torus_add(major_radius=.13,minor_radius=.02,major_segments=32,minor_segments=8); style(bpy.context.object,"L_c9f4ff",0,True)
    export("SM_FlyGlow")

if __name__=="__main__":
    for build in (wing,fan,jet,float_,glow): build()
    print("WINGS_READY",flush=True)
