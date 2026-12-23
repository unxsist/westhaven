"""The things of the story: the six pieces of the Golden Star, treasure, rings, rocket parts,
pizza, the sign over somebody who needs him, and what grows on the bottom of the sea.
Dimensions are metres. Run headless in Blender. Material names work as in BuildToys.py:
C_rrggbb paint, G_ gloss, L_ light."""
import sys, random
from pathlib import Path
from math import sin,cos,pi,sqrt,hypot
sys.path.insert(0,str(Path(__file__).parent))
from BuildVehicles import start,style,cube,tube,loft,export
import bpy,bmesh
from mathutils import Vector,Matrix,noise

GOLD="G_ffc21a"
def mesh(name,points,faces,mat,smooth=False,bevel=0):
    data=bpy.data.meshes.new(name); data.from_pydata(points,[],faces); data.update()
    bm=bmesh.new(); bm.from_mesh(data)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces)); bm.to_mesh(data); bm.free()
    ob=bpy.data.objects.new(name,data); bpy.context.collection.objects.link(ob)
    return style(ob,mat,bevel,smooth)
def lathe(profile,mat,steps=24,smooth=True):
    return loft([[(r*cos(2*pi*i/steps),r*sin(2*pi*i/steps),z) for i in range(steps)] for r,z in profile],mat,0,smooth)
def ball(pos,size,mat,segments=14):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=segments,ring_count=segments//2+2,location=pos)
    obj=bpy.context.object; obj.dimensions=size
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    return style(obj,mat,0,True)
def stick(a,b,r0,r1,mat,k=8):
    """A tapering branch."""
    a,b=Vector(a),Vector(b); d=(b-a).normalized(); s=d.orthogonal().normalized(); t=d.cross(s)
    return loft([[tuple(p+(s*cos(2*pi*i/k)+t*sin(2*pi*i/k))*r) for i in range(k)] for p,r in ((a,r0),(a.lerp(b,.5)+s*r0*.4,(r0+r1)*.5),(b,r1))],mat,0,True)

# ---- The Golden Star: five points and a heart, each its own model, together one star of radius 1.
INNER,THICK,RIDGE=.46,.16,.34
def ring_point(r,a): return (r*cos(a),r*sin(a))
def star_part(index):
    start()
    tips=[ring_point(1.,pi/2+i*2*pi/5) for i in range(5)]
    dents=[ring_point(INNER,pi/2+(i+.5)*2*pi/5) for i in range(5)]
    def flat(outline,peaks,shrink):
        """outline: corner points; peaks: (x,y,height) for the raised middle of the front."""
        cx=sum(p[0] for p in outline)/len(outline); cy=sum(p[1] for p in outline)/len(outline)
        near=lambda p:(cx+(p[0]-cx)*shrink,cy+(p[1]-cy)*shrink)
        pts=[];faces=[];n=len(outline)
        for side in (-1,1):
            for p in outline: q=near(p); pts.append((side*THICK*.5,q[0],q[1]))
        for side in (0,1):
            q=near(peaks[:2]); pts.append(((1 if side else -1)*(peaks[2]),q[0],q[1]))
        for i in range(n):
            j=(i+1)%n
            faces+=[(i,j,n+j,n+i),(i,j,2*n),(n+j,n+i,2*n+1)]
        return pts,faces
    if index<5:
        l,r=dents[(index-1)%5],dents[index]
        m=((l[0]+r[0])/2,(l[1]+r[1])/2,RIDGE*.62)
        pts,faces=flat([l,tips[index],r],m,.965)
    else: pts,faces=flat(dents,(0.,0.,RIDGE),.965)
    mesh("Part",pts,faces,GOLD,False,.012)
    export("SM_StarPart%d"%index)

def gate():
    """A quest ring of radius 1. The game scales it: a swimmer's hoop or a gate in the sky."""
    start()
    bpy.ops.mesh.primitive_torus_add(major_radius=1.,minor_radius=.055,major_segments=56,minor_segments=10,rotation=(0,pi/2,0))
    ob=bpy.context.object; bpy.ops.object.transform_apply(location=False,rotation=True,scale=True)
    style(ob,"L_ffd21f",0,True)
    for k in range(8):
        a=2*pi*k/8
        ball((0,cos(a),sin(a)),(.2,.2,.2),"L_fff6dd",12)
    export("SM_Gate")

def exclaim():
    start()
    lathe([(0.,.5),(.1,.5),(.15,.62),(.21,1.2),(.17,1.36),(0.,1.4)],"L_ffd21f",20)
    ball((0,0,.22),(.34,.34,.34),"L_ffd21f",18)
    export("SM_Exclaim")

def arrow():
    """The big arrow that shows him the way, pointing along +X."""
    start()
    def slab(grow,z0,z1,mat,bevel):
        g=grow
        out=[(1.25+g*1.6,0),(.15-g*.3,.95+g*1.5),(.15-g*.3,.42+g),(-1.05-g,.42+g),(-1.05-g,-.42-g),(.15-g*.3,-.42-g),(.15-g*.3,-.95-g*1.5)]
        n=len(out); pts=[(x,y,z) for z in (z0,z1) for x,y in out]
        mesh("A",pts,[tuple(range(n)),tuple(range(n,2*n))]+[(i,(i+1)%n,n+(i+1)%n,n+i) for i in range(n)],mat,False,bevel)
    slab(.1,-.16,.16,"C_102246",.04)
    slab(0.,-.23,.23,"L_ffc61a",.05)
    export("SM_WayArrow")

def coin():
    start()
    loft([[(x,r*cos(2*pi*i/32),r*sin(2*pi*i/32)) for i in range(32)] for x,r in ((-.06,.43),(-.075,.5),(.075,.5),(.06,.43))],GOLD,0,False)
    for s in (-1,1):
        pts=[(s*.085,(.33 if i%2==0 else .15)*cos(pi/2+i*pi/5),(.33 if i%2==0 else .15)*sin(pi/2+i*pi/5)) for i in range(10)]+[(s*.12,0,0)]
        mesh("S",pts,[(i,(i+1)%10,10) for i in range(10)],"G_fff0a0")
    export("SM_Coin")

def chest():
    start()
    wood,dark,iron="C_9a5a26","C_6d3c17","G_ffc21a"
    cube((0,0,.36),(.9,1.5,.66),wood,.03)
    for y in (-.62,0.,.62): cube((0,y,.36),(.96,.13,.72),iron,.012)
    cube((0,0,.05),(.96,1.56,.1),dark,.02); cube((0,0,.67),(.97,1.56,.07),iron,.012)
    # The lid stands open, hinged at the back.
    hinge=Matrix.Translation((-.45,0,.7))@Matrix.Rotation(-1.9,4,'Y')
    def lid(y0,y1,r,mat):
        rings=[]
        for y in (y0,y1):
            arc=[(.45-r*cos(pi*i/10),y,r*.72*sin(pi*i/10)) for i in range(11)]
            rings.append([tuple(hinge@Vector(p)) for p in arc])
        ob=loft(rings,mat,.0,False); return ob
    lid(-.75,.75,.45,wood)
    for y in (-.62,0.,.62): lid(y-.065,y+.065,.475,iron)
    cube((.49,0,.6),(.06,.24,.26),iron,.02)
    rnd=random.Random(4)
    for i in range(46):
        a,r=rnd.uniform(0,2*pi),sqrt(rnd.random())
        x,y=.36*r*cos(a),.64*r*sin(a)
        c=lathe([(0.,-.012),(.085,-.012),(.085,.012),(0.,.012)],"L_ffcf2e" if i%3==0 else GOLD,12,False)
        c.location=(x,y,.7+.2*(1-r*r)); c.rotation_euler=(rnd.uniform(-.7,.7),rnd.uniform(-.7,.7),0)
    for p,c in (((.15,-.3,.9),"G_ff3b6b"),((-.1,.25,.93),"G_2fe0ff"),((.2,.35,.85),"G_49e07a")): ball(p,(.16,.16,.16),c,10)
    export("SM_Chest")

def part():
    """A shiny piece of a rocket engine: a gear with a glowing heart."""
    start()
    n=12; pts=[]
    for x in (-.14,.14):
        for i in range(n*4):
            a=2*pi*i/(n*4); r=.62 if i%4<2 else .49
            pts.append((x,r*cos(a),r*sin(a)))
    k=n*4
    mesh("Gear",pts,[tuple(range(k)),tuple(range(k,2*k))]+[(i,(i+1)%k,k+(i+1)%k,k+i) for i in range(k)],"G_c9d4e2",False,.012)
    for x in (-.17,.17): loft([[(x+s*.03,r*cos(2*pi*i/24),r*sin(2*pi*i/24)) for i in range(24)] for s,r in ((-1,.36),(1,.36))],"G_ff7a1a",0,False)
    loft([[(x,.2*cos(2*pi*i/20),.2*sin(2*pi*i/20)) for i in range(20)] for x in (-.24,.24)],"L_2ff2ff",0,False)
    export("SM_RocketPart")

def pizza():
    start()
    for i in range(3):
        cube((0,0,.05+i*.105),(.62,.62,.09),"C_f6efe2",.01,(0,0,.06*(i-1)))
        cube((0,0,.1+i*.105),(.5,.14,.012),"C_d8281f",0,(0,0,.06*(i-1)))
    lathe([(0.,.325),(.2,.325),(.2,.335),(0.,.335)],"C_d8281f",20,False)
    export("SM_Pizza")

def trophy():
    start()
    lathe([(0.,0.),(.3,0.),(.3,.12),(.22,.16),(0.,.16)],"C_102246",24,False)
    lathe([(0.,.16),(.16,.16),(.07,.26),(.06,.42),(.2,.52),(.36,.74),(.4,1.06),(.43,1.1),(.37,1.1),(.33,.8),(0.,.6)],GOLD,28)
    for s in (-1,1):
        arc=[Vector((0,s*(.36+.2*sin(pi*i/8)),.98-.36*i/8)) for i in range(9)]
        for a,b in zip(arc,arc[1:]): tube(a,b,.035,GOLD)
    export("SM_Trophy")

# ---- The bottom of the sea.
def coral_branch(name,mat,tip,seed):
    start()
    rnd=random.Random(seed)
    def grow(p,d,length,r,level):
        q=p+d*length
        stick(p,q,r,r*.72,mat,7)
        if level==0: ball(tuple(q),(r*2.1,)*3,tip,8); return
        for i in range(3 if level>1 else 2):
            e=(d+Vector((rnd.uniform(-.8,.8),rnd.uniform(-.8,.8),rnd.uniform(.05,.6)))).normalized()
            grow(q,e,length*rnd.uniform(.62,.86),r*.7,level-1)
    for i in range(3):
        a=2*pi*i/3+rnd.random()
        grow(Vector((.08*cos(a),.08*sin(a),-.1)),Vector((.45*cos(a),.45*sin(a),1.)).normalized(),.42,.085,3)
    export(name)

def coral_fan():
    """Two sea fans, one behind the other: a tree pressed flat, with little cross-pieces that make a net of it."""
    start()
    for layer,seed,mat,tip in ((-.12,8,"C_b457e8","C_ff5fa2"),(.1,21,"C_ff5fa2","C_b457e8")):
        rnd=random.Random(seed); high=(0.,.24,.44,.62,.78,.92,1.05,1.17); rows=[[(pi/2,0.)]]
        for level in range(1,len(high)):
            n=min(3*2**(level-1),64); lean=.12+.34*(1.-level/7.)
            rows.append([(lean+(pi-2*lean)*(k+.5+rnd.uniform(-.22,.22))/n,high[level]*(1.+.07*sin(k*9.7/n*3.+layer*20)+rnd.uniform(-.035,.035))) for k in range(n)])
        def at(p): a,r=p; return (layer*(.3+r)+.075*sin(a*3.1+r*3.4+layer*9)*r,r*cos(a),-.06+r*sin(a)*1.1)
        pts=[];faces=[];paint=[]
        def twig(a,b,r0,r1,colour):
            a,b=Vector(a),Vector(b); d=(b-a).normalized(); u=d.orthogonal().normalized(); v=d.cross(u); k=5; f=len(pts)
            for p,r in ((a,r0),(b,r1)): pts.extend(tuple(p+(u*cos(2*pi*i/k)+v*sin(2*pi*i/k))*r) for i in range(k))
            faces.extend((f+i,f+(i+1)%k,f+k+(i+1)%k,f+k+i) for i in range(k)); faces.append(tuple(f+k+i for i in range(k))); paint.extend([colour]*(k+1))
        thick=lambda level: .062*.72**level+.0065
        for level in range(1,len(rows)):
            for p in rows[level]:
                near=min(rows[level-1],key=lambda q:abs(q[0]-p[0])); last=level==len(rows)-1
                twig(at(near),at(p),thick(level-1),thick(level),1 if last else 0)
            if level>=3:
                for p,q in zip(rows[level],rows[level][1:]):
                    if rnd.random()<.62: twig(at(p),at((q[0],q[1]*.97)),thick(level)*.8,thick(level)*.8,0)
        ob=mesh("Fan",pts,faces,mat,True); ob.data.materials.append(bpy.data.materials.get(tip) or bpy.data.materials.new(tip))
        for face,colour in zip(ob.data.polygons,paint): face.material_index=colour
    stick((0,0,-.2),(0,0,.06),.13,.075,"C_7a3a9a")
    export("SM_CoralFan")

def coral_brain():
    start()
    for x,y,r,c in ((0,0,.62,"C_f2b13c"),(.78,.25,.4,"C_55c98e"),(-.2,.72,.33,"C_ff7d54")):
        bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=5,radius=r,location=(x,y,r*.35))
        ob=bpy.context.object
        for v in ob.data.vertices:
            n=v.co.normalized(); w=sin(14*noise.noise(n*2.3+Vector((x,y,r)))*pi)
            v.co=n*(r*(1.+.055*w)); v.co.z*=.8
        style(ob,c,0,True)
    export("SM_CoralBrain")

def coral_tubes():
    start()
    rnd=random.Random(3)
    for i in range(9):
        a,d=rnd.uniform(0,2*pi),rnd.uniform(.05,.5); h,r=rnd.uniform(.4,1.15),rnd.uniform(.09,.16)
        ob=lathe([(r*.7,-.1),(r*.85,h*.5),(r*1.15,h),(r*.95,h+.03),(r*.72,h-.02),(r*.6,h*.5)],"C_ffb12e" if i%3 else "C_2fb8d8",14)
        ob.location=(d*cos(a),d*sin(a),0); ob.rotation_euler=(.3*sin(a)*-d*1.6,.3*cos(a)*d*1.6,0)
    export("SM_CoralTubes")

def kelp():
    """Five blades of weed, five metres tall. The game lets them sway."""
    start()
    rnd=random.Random(5)
    for k in range(5):
        a=2*pi*k/5+rnd.random(); x,y=.28*cos(a),.28*sin(a); high=rnd.uniform(3.2,5.2); pts=[]; n=14
        for j in range(n+1):
            t=j/n; z=high*t; w=.17*(sin(pi*min(1.,t*.92+.06))**.6)*(1.+.22*sin(j*2.4+k))
            turn=a+1.4*t+.3*sin(j*.9); cx,cy=x*(1.+1.2*t)+.1*sin(t*6.+k),y*(1.+1.2*t)+.1*cos(t*5.+k)
            pts+=[(cx-w*cos(turn),cy-w*sin(turn),z),(cx+w*cos(turn),cy+w*sin(turn),z)]
        mesh("Blade",pts,[(2*j,2*j+1,2*j+3,2*j+2) for j in range(n)],"C_5f9a2c" if k%2 else "C_7fb13a",True)
    export("SM_Kelp")

def shell():
    start()
    n,m=17,7; pts=[]
    for j in range(m+1):
        for i in range(n):
            a=pi*(.12+.76*i/(n-1)); r=.02+.2*j/m; bump=.018*(1 if i%2 else -1)*j/m
            pts.append((r*cos(a),r*sin(a)-.08,.075*sin(pi*j/m*.8)+bump+.01))
    ob=mesh("Shell",pts,[(j*n+i,j*n+i+1,(j+1)*n+i+1,(j+1)*n+i) for j in range(m) for i in range(n-1)],"C_ffd9c9",True)
    s=ob.modifiers.new("Skin","SOLIDIFY"); s.thickness=.015
    export("SM_Shell")
def seastar():
    start()
    for i in range(5):
        a=2*pi*i/5
        stick((0,0,.05),(.34*cos(a),.34*sin(a),.02),.095,.03,"C_ff7a3c",8)
    ball((0,0,.06),(.2,.2,.11),"C_ff9a5c",10)
    export("SM_SeaStar")

if __name__=="__main__":
    only=sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else []          # blender -b -P BuildTale.py -- coral_fan
    for name in only: globals()[name]()
    if only: print("TALE_READY",*only,flush=True); sys.exit()
    for i in range(6): star_part(i)
    for build in (gate,exclaim,arrow,coin,chest,part,pizza,trophy,coral_fan,coral_brain,coral_tubes,kelp,shell,seastar): build()
    coral_branch("SM_CoralA","C_ff5a7d","C_ffd3de",2)
    coral_branch("SM_CoralB","C_ff9a3d","C_ffe9b0",6)
    print("TALE_READY",flush=True)
