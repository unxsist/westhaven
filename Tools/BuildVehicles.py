"""Original touring aircraft and runabout. Blender dimensions are in metres."""
import bpy, bmesh, math
from mathutils import Vector
from math import cos,sin,pi
from pathlib import Path
out=Path(__file__).resolve().parents[1]/"Art"/"Ready"
out.mkdir(exist_ok=True,parents=True)

def start():
    bpy.ops.wm.read_factory_settings(use_empty=True)

def style(obj,mat,bevel=0,smooth=False):
    m=bpy.data.materials.get(mat) or bpy.data.materials.new(mat)
    obj.data.materials.append(m)
    if bevel:
        b=obj.modifiers.new("Edges","BEVEL")
        b.width=bevel
        b.segments=3
    if smooth:
        for poly in obj.data.polygons: poly.use_smooth=True
    return obj

def loft(rings,mat,bevel=0,smooth=True):
    k=len(rings[0])
    faces=[]
    for j in range(len(rings)-1):
        for i in range(k):
            a=j*k+i
            b=j*k+(i+1)%k
            faces.append((a,b,b+k,a+k))
    faces.extend((tuple(range(k)),tuple(range((len(rings)-1)*k,len(rings)*k))))
    data=bpy.data.meshes.new(mat)
    data.from_pydata([v for ring in rings for v in ring],[],faces)
    data.update()
    bm=bmesh.new()
    bm.from_mesh(data)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bm.to_mesh(data)
    bm.free()
    ob=bpy.data.objects.new(mat,data)
    bpy.context.collection.objects.link(ob)
    return style(ob,mat,bevel,smooth)

def tube(a,b,r,mat):
    v=Vector(b)-Vector(a)
    bpy.ops.mesh.primitive_cylinder_add(vertices=16,radius=r,depth=v.length,location=(Vector(a)+Vector(b))*.5)
    obj=bpy.context.object
    obj.rotation_euler=v.to_track_quat('Z','Y').to_euler()
    return style(obj,mat,min(.012,r*.15),True)

def cube(pos,size,mat,bevel=.015,rotation=(0,0,0)):
    bpy.ops.mesh.primitive_cube_add(size=1,location=pos)
    obj=bpy.context.object
    obj.dimensions=size
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    obj.rotation_euler=rotation
    return style(obj,mat,bevel)

def export(name):
    bpy.ops.object.select_all(action='SELECT')
    bpy.context.view_layer.objects.active=bpy.context.selected_objects[0]
    bpy.ops.object.convert(target='MESH')
    bpy.ops.object.join()
    obj=bpy.context.object
    bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
    obj.name=name
    print("CRAFT",name,tuple(obj.dimensions),[m.name for m in obj.data.materials],flush=True)
    bpy.ops.export_scene.fbx(filepath=str(out/(name+".fbx")),use_selection=True,
        add_leaf_bones=False,object_types={'MESH'},bake_anim=False,path_mode='STRIP')

def ellipse(x,z,r,h):
    return [(x,r*cos(a*pi/16),z+h*sin(a*pi/16)) for a in range(32)]

def foil(x,y,z,c,t,fin=False):
    ring=[]
    for i in range(32):
        a=i*pi/16
        u=.5-.5*cos(a)
        h=t*sin(a)*(1.-u*.5)
        ring.append((x+c*(.5-u),h,z) if fin else (x+c*(.5-u),y,z+h))
    return ring

def plane():
    start()
    stations=[(-4.46,1.43,.04,.08),(-4.04,1.44,.15,.23),(-3.2,1.42,.25,.32),
        (-1.9,1.47,.47,.49),(-.98,1.5,.65,.59),(.16,1.48,.78,.62),
        (1.22,1.51,.71,.61),(1.88,1.55,.63,.55),(2.58,1.52,.55,.49),(2.73,1.51,.49,.43)]
    loft([ellipse(*s) for s in stations],"Pearl")
    # Two narrow stripes following the fuselage contour.
    for side in (-1,1):
        for k,paint in [(0,"Navy"),(1,"Vermilion")]:
            rings=[]
            for x,z,w,h in stations:
                a=.14+k*.19
                b=a+(.17 if not k else .075)
                rings.append([(x,side*(w*cos(ang)+d),z+h*sin(ang)) for ang,d in [(a,.015),(b,.015),(b,0),(a,0)]])
            loft(rings,paint,0,False)
        loft([foil(x,side*y,z,c,t) for x,y,z,c,t in [
            (.44,.46,1.04,2.1,.18),(.37,2.,1.16,1.92,.17),(.20,5.35,1.45,1.21,.082),
            (.16,5.97,1.52,1.08,.055)]],"Pearl")
        loft([foil(.16,side*y,z,c,t) for y,z,c,t in [(5.9,1.52,1.12,.071),(6.1,1.54,1.,.04),(6.26,1.71,.42,.028)]],"Vermilion")
        tube((-.31,side*1.72,1.26),(-.34,side*5.87,1.55),.012,"Navy")
        for y in (4.38,4.58):
            loft([foil(.25,side*j,1.16+(j-2.)*.09,1.59,.138) for j in (y,y+.11)],"Navy")
        loft([foil(x,side*y,z,c,t) for x,y,z,c,t in [(-3.43,.04,1.52,1.51,.09),(-3.87,2.14,1.64,.72,.035),(-3.98,2.26,1.65,.53,.024)]],"Navy")
        tube((.11,side*.48,1.14),(-.17,side*1.26,.34),.062,"Alloy")
        tube((.91,side*.56,1.07),(-.17,side*1.26,.34),.037,"Alloy")
        tube((-.17,side*1.15,.34),(-.17,side*1.38,.34),.295,"Tire")
        tube((-.17,side*1.12,.34),(-.17,side*1.405,.34),.142,"Alloy")
        tube((1.91,side*.41,1.22),(1.42,side*.49,1.03),.06,"Tire")
    canopy=[(-1.64,1.87,.19,.06),(-.91,1.92,.53,.54),(-.45,1.94,.595,.69),
            (.82,1.94,.68,.69),(1.15,1.95,.62,.56),(1.8,1.94,.37,.09)]
    loft([ellipse(*s) for s in canopy],"Glass")
    for x,z,w,h in canopy[1:-1]:
        loft([ellipse(x+offset,z,w+.014,h+.013) for offset in (-.023,.023)],"Pearl")
    cube((.12,0,2.633),(1.45,.38,.034),"Pearl")
    loft([foil(x,0,z,c,t,True) for x,z,c,t in [(-3.26,1.48,2.11,.12),(-3.65,2.04,1.48,.095),(-4.14,3.54,.73,.041)]],"Pearl")
    for z,col in [(2.93,"Navy"),(3.21,"Vermilion")]:
        loft([foil(-3.65-(i-2.04)*.33,0,i,1.54-(i-2.04)*.5,.095,True) for i in (z,z+.17)],col)
    tube((2.29,0,1.21),(2.31,0,.26),.061,"Alloy")
    tube((2.31,-.1,.26),(2.31,.1,.26),.234,"Tire")
    tube((2.71,0,1.52),(2.86,0,1.52),.38,"Navy")
    loft([ellipse(x,1.52,r,r) for x,r in [(2.85,.25),(3.04,.18),(3.23,.024)]],"Alloy")
    export("SM_Meridian")

def boat():
    start()
    def ring(x,w,b,top):
        return [(x,0,b),(x,-w*.9,b+.36),(x,-w,top),(x,-w*.87,top+.035),
                (x,w*.87,top+.035),(x,w,top),(x,w*.9,b+.36)]
    hull=[(-3.35,1.23,-.53,.81),(-2.51,1.41,-.59,.85),(.6,1.42,-.49,.95),(1.94,1.19,-.24,1.06),(3.15,.71,.32,1.2),(3.96,.03,.87,1.28)]
    loft([ring(*st) for st in hull],"Navy",.045,False)
    for side in (-1,1):
        for i,(x,w,b,h) in enumerate(hull[:-1]):
            u,v,_,z=hull[i+1]
            tube((x,side*w,h),(u,side*v,z),.069,"Pearl")
            tube((x,side*w,h-.125),(u,side*v,z-.125),.042,"Alloy")
            if i>=1:
                tube((x,side*w,h),(x,side*w,h+.29),.014,"Alloy")
                tube((x,side*w,h+.29),(u,side*v,z+.29),.02,"Alloy")
        cube((-.58,side*.59,1.23),(.86,.64,.27),"Saddle",.095)
        cube((-.9,side*.59,1.48),(.25,.65,.78),"Saddle",.09,(0,-.17,0))
        cube((-.98,side*.59,1.5),(.22,.69,.64),"Pearl",.067,(0,-.17,0))
        tube((.59,side*1.2,1.),(.27,side*1.2,1.83),.034,"Alloy")
        tube((.26,side*1.2,1.83),(-.87,side*1.2,1.25),.036,"Alloy")
        cube((-3.55,side*.48,.67),(.85,.58,1.22),"Tire",.15,(0,-.08,0))
        cube((-3.55,side*.48,1.26),(.84,.59,.22),"Alloy",.075)
        cube((-3.979,side*.48,1.04),(.044,.54,.092),"Vermilion")
    cube((-2.39,0,.952),(1.72,2.25,.25),"Pearl",.086)
    for j in range(22): cube((-3.11+j*.066,0,1.081),(.059,2.05,.026),"Saddle")
    cube((.43,0,1.38),(.086,2.39,.88),"Glass",.025,(0,-.36,0))
    tube((.27,-1.2,1.83),(.27,1.2,1.83),.032,"Alloy")
    cube((.86,0,1.08),(.81,2.39,.21),"Pearl",.07)
    export("SM_Marlin")

if __name__ == "__main__":
    plane()
    boat()
