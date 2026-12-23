"""Sixteen little pictures for the buttons in his house and on his ship (cake, pancakes, popcorn, a suitcase ...), in the manner of the other symbols:
shiny toys with a dark blue line round them and a white rim. He cannot read: the picture has to say it.
1. blender -b --factory-startup --python Tools/house/plaatjes.py -- <folder>     renders <folder>/<Name>.png, with nothing behind them
2. python Tools/house/plaatjes.py <folder>                                       (Pillow) puts them on Art/House/Textures/T_House_Plaatjes.png, 4 x 4 of 256
The order of Names is the order in the code: island Plaatje in IslandPaint.h.
"""
import sys, math, random
Names='Taart Pannenkoek Popcorn IJsje Koekje Oliebol Choco Friet Sap Koffer Boek Kussen Kijker Worst Trommel Eend'.split()

def sheet(folder):
    from pathlib import Path
    from PIL import Image, ImageFilter
    out=Image.new('RGBA',(1024,1024),(16,34,70,0)); cell=256; edge=6
    for i,name in enumerate(Names):
        im=Image.open(Path(folder)/(name+'.png')).convert('RGBA'); im=im.crop(im.getchannel('A').point(lambda a:255*(a>20)).getbbox())
        im.thumbnail((cell-34,cell-34),Image.Resampling.LANCZOS)
        full=Image.new('RGBA',(cell,cell),(0,0,0,0)); full.paste(im,((cell-im.width)//2,(cell-im.height)//2))
        a=full.getchannel('A')
        def ring(n,colour):
            m=a.filter(ImageFilter.MaxFilter(2*n+1)).filter(ImageFilter.GaussianBlur(1.1)); r=Image.new('RGBA',full.size,colour); r.putalpha(m); return r
        done=Image.alpha_composite(Image.alpha_composite(ring(5+edge,'#ffffff'),ring(5,'#0b1a45')),full)
        out.paste(done,(i%4*cell,i//4*cell))
    to=Path(__file__).resolve().parents[2]/'Art/House/Textures/T_House_Plaatjes.png'
    if to.exists(): to.unlink()
    out.save(to); print('PLAATJES',to)

if 'bpy' not in sys.modules and not any('blender' in a.lower() for a in sys.argv[:1]):
    sheet(sys.argv[1]); sys.exit()

import bpy
from mathutils import Vector
folder=sys.argv[sys.argv.index('--')+1]; only=sys.argv[sys.argv.index('--')+2:]
random.seed(6)
bpy.ops.wm.read_factory_settings(use_empty=True); S=bpy.context.scene
S.render.engine='CYCLES'; S.cycles.samples=48; S.cycles.use_denoising=True; S.render.film_transparent=True
S.render.resolution_x=S.render.resolution_y=640; S.view_settings.view_transform='Standard'
W=bpy.data.worlds.new('w'); S.world=W; W.use_nodes=True; W.node_tree.nodes['Background'].inputs[0].default_value=(.80,.88,1.,1); W.node_tree.nodes['Background'].inputs[1].default_value=.62
def lamp(at,power,size,colour=(1,1,1)):
    L=bpy.data.lights.new('l','AREA'); L.energy=power; L.size=size; L.color=colour; o=bpy.data.objects.new('l',L); o.location=at; o.rotation_euler=(-Vector(at)).to_track_quat('-Z','Y').to_euler(); S.collection.objects.link(o)
lamp((-3.4,-4.2,6.),520,2.6,(1,.97,.9)); lamp((4.8,-3.,2.),90,3.,(.8,.9,1)); lamp((1.5,4.5,4.),260,2.)
C=bpy.data.cameras.new('c'); C.type='ORTHO'; C.ortho_scale=3.9; cam=bpy.data.objects.new('c',C); S.collection.objects.link(cam); S.camera=cam
def look(up=24.,at=(0,0,0)):
    u=math.radians(up); cam.location=Vector(at)+Vector((0,-10*math.cos(u),10*math.sin(u))); cam.rotation_euler=(Vector(at)-cam.location).to_track_quat('-Z','Y').to_euler()

def lin(c): return tuple(((v/255/12.92) if v/255<=.04045 else ((v/255+.055)/1.055)**2.4) for v in ((c>>16)&255,(c>>8)&255,c&255))+(1,)
mats={}
def mat(c,rough=.28):
    if (c,rough) in mats: return mats[c,rough]
    m=bpy.data.materials.new('m'); m.use_nodes=True; b=m.node_tree.nodes['Principled BSDF']; b.inputs['Base Color'].default_value=lin(c); b.inputs['Roughness'].default_value=rough
    if 'Coat Weight' in b.inputs: b.inputs['Coat Weight'].default_value=.35 if rough<.5 else 0.
    mats[c,rough]=m; return m
made=[]
def keep(c,rough=.28,bevel=0.,smooth=True):
    o=bpy.context.object; o.data.materials.append(mat(c,rough)); made.append(o)
    if bevel: m=o.modifiers.new('b','BEVEL'); m.width=bevel; m.segments=4; m.limit_method='ANGLE'
    if smooth: bpy.ops.object.shade_smooth()
    if bevel: o.modifiers.new('n','WEIGHTED_NORMAL')
    return o
def ball(c,at,r,rough=.28,turn=(0,0,0)):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=40,ring_count=20,location=at,rotation=[math.radians(t) for t in turn]); bpy.context.object.scale=r if isinstance(r,tuple) else (r,r,r); return keep(c,rough)
def tube(c,at,r,h,top=None,turn=(0,0,0),bevel=.05,rough=.28,n=64):
    bpy.ops.mesh.primitive_cone_add(vertices=n,radius1=r,radius2=r if top is None else top,depth=h,location=at,rotation=[math.radians(t) for t in turn]); return keep(c,rough,bevel)
def box(c,at,size,turn=(0,0,0),bevel=.05,rough=.28):
    bpy.ops.mesh.primitive_cube_add(size=1,location=at,rotation=[math.radians(t) for t in turn]); bpy.context.object.scale=size; bpy.ops.object.transform_apply(location=False,rotation=False,scale=True); return keep(c,rough,bevel)
def ring(c,at,r,thick,turn=(0,0,0)):
    bpy.ops.mesh.primitive_torus_add(major_segments=64,minor_segments=16,major_radius=r,minor_radius=thick,location=at,rotation=[math.radians(t) for t in turn]); return keep(c)
def bar(c,a,b,r,rough=.28):
    a,b=Vector(a),Vector(b); d=b-a; bpy.ops.mesh.primitive_cylinder_add(vertices=32,radius=r,depth=d.length,location=(a+b)/2,rotation=d.to_track_quat('Z','Y').to_euler()); keep(c,rough); ball(c,a,r,rough); return ball(c,b,r,rough)
def star(c,at,r,thick,turn=(0,0,0)):
    v=[]; 
    for z in(-1,1):
        for k in range(10): q=math.pi/2+k*math.pi/5; R=r if k%2==0 else r*.48; v.append((R*math.cos(q),R*math.sin(q),z*thick))
    f=[tuple(range(9,-1,-1)),tuple(range(10,20))]+[(k,(k+1)%10,(k+1)%10+10,k+10) for k in range(10)]
    me=bpy.data.meshes.new('s'); me.from_pydata(v,[],f); o=bpy.data.objects.new('s',me); o.location=at; o.rotation_euler=[math.radians(t) for t in turn]; S.collection.objects.link(o); bpy.context.view_layer.objects.active=o; o.select_set(True); return keep(c,.28,.03,False)
def tilt(x,y,z):
    e=bpy.data.objects.new('e',None); S.collection.objects.link(e)
    for o in made:
        if o.parent is None: o.parent=e
    e.rotation_euler=[math.radians(t) for t in(x,y,z)]; made.append(e)

def Taart():
    look(26); tube(0xffffff,(0,0,-.92),1.42,.10); tube(0x54b7ff,(0,0,-.98),1.0,.10)
    tube(0xd98a3c,(0,0,-.55),1.12,.62); tube(0xfff0d0,(0,0,-.52),1.14,.13); tube(0xff7fb0,(0,0,-.12),1.17,.34,bevel=.13)
    for k in range(18): q=k*math.tau/18; L=[.16,.30,.10,.24,.34,.14][k%6]; bar(0xff7fb0,(1.11*math.cos(q),1.11*math.sin(q),-.2),(1.11*math.cos(q),1.11*math.sin(q),-.26-L),.13)
    for k in range(8): q=k*math.tau/8+.2; ball(0xffffff,(.86*math.cos(q),.86*math.sin(q),.10),(.19,.19,.14)); ball(0xf02430,(.86*math.cos(q),.86*math.sin(q),.30),(.155,.155,.19))
    tube(0x3fa0ff,(0,0,.42),.10,.78,bevel=.02)
    for k in range(3): ring(0xffffff,(0,0,.18+k*.22),.10,.028,(16,0,0))
    ball(0xff9a1a,(0,-.02,1.02),(.13,.13,.24)); ball(0xfff27a,(0,-.12,.97),(.07,.06,.13))
def Pannenkoek():
    look(30); tube(0xffffff,(0,0,-.72),1.52,.10); ring(0x3f8cff,(0,0,-.66),1.40,.045)
    for k in range(5): x,y=.07*math.sin(k*2.4),.06*math.cos(k*3.1); tube(0xf0b04a,(x,y,-.54+k*.21),1.16-.02*k,.19,bevel=.085); tube(0xb86a22,(x,y,-.445+k*.21),1.05-.02*k,.03,bevel=.01)
    ball(0x9a4a10,(0,-.05,.42),(.86,.80,.06),.12)
    for x,y,l in((-.72,-.78,.5),(-.18,-1.09,.86),(.44,-1.0,.56),(.94,-.55,.34)): bar(0x9a4a10,(x*.88,y*.86,.40),(x*1.05,y*1.05,.34),.12,.12); bar(0x9a4a10,(x*1.06,y*1.06,.34),(x*1.07,y*1.07,.34-l),.115,.12)
    box(0xffe35a,(.05,-.1,.56),(.50,.50,.22),(0,0,28),.06)
def Popcorn():
    look(18); n=24
    bpy.ops.mesh.primitive_cone_add(vertices=n*4,radius1=.72,radius2=1.02,depth=1.7,location=(0,0,-.55)); o=keep(0xf02a34); o.data.materials.append(mat(0xffffff))
    for f in o.data.polygons:
        if abs(f.normal.z)<.7: f.material_index=int((math.atan2(f.center.y,f.center.x)/math.tau+1.02)*14)%2
    ring(0xffffff,(0,0,.30),1.03,.06)
    for k in range(120):
        q=random.random()*math.tau; r=math.sqrt(random.random())*1.02; z=.42+.86*(1-(r/1.05)**2)*random.uniform(.55,1.)
        x,y=r*math.cos(q),r*math.sin(q)
        for j in range(3): ball(random.choice((0xfff4d0,0xffffff,0xffe48a)),(x+random.uniform(-.1,.1),y+random.uniform(-.1,.1),z+random.uniform(-.08,.1)),random.uniform(.11,.17),.5)
def IJsje():
    look(10); tube(0xe8a04a,(0,0,-.92),.06,1.75,.62,bevel=0.)
    for s in(-1,1):
        for k in range(9):
            pts=[]
            for j in range(9): t=j/8; z=-1.7+1.6*t; R=.075+.55*(z+1.79)/1.75; q=k*math.tau/9+s*t*1.5; pts.append((R*math.cos(q),R*math.sin(q),z))
            for a,b in zip(pts,pts[1:]): bar(0xb8702a,a,b,.022)
    ring(0xe8a04a,(0,0,-.05),.62,.08)
    ball(0xff7fb0,(-.30,-.10,.28),.56); ball(0x7fe3b0,(.36,.0,.30),.54); ball(0xfff4dc,(.02,-.05,.92),.55)
    for q in range(12): a=q*math.tau/12; ball(0xff7fb0 if math.cos(a)<0 else 0x7fe3b0,(.58*math.cos(a)*1.12,.48*math.sin(a),.02),.16)
    ball(0xe01828,(.05,-.10,1.55),.20); bar(0x3a8a30,(.05,-.10,1.72),(.18,-.1,1.98),.026)
    for k in range(16): q=random.random()*math.tau; u=random.uniform(.1,.9); c=random.choice((0x3f8cff,0xffd12e,0xf02a34,0x36c060)); r=.56; p=(.02+r*math.cos(q)*math.cos(u),-.05-abs(r*math.sin(q)*math.cos(u)),.92+r*math.sin(u)); bar(c,p,(p[0]+random.uniform(-.09,.09),p[1],p[2]+random.uniform(-.06,.06)),.026)
def Koekje():
    look(62); o=ball(0xd99545,(0,0,0),(1.4,1.4,.26),.5); tube(0xc47c30,(0,0,-.12),1.40,.20,bevel=.09,rough=.5)
    for x,y,r in((-.6,.55,.23),(.2,.75,.19),(.78,.30,.22),(-.95,-.10,.17),(-.25,-.05,.24),(.45,-.35,.21),(-.55,-.70,.22),(.12,-.92,.18),(.95,-.42,.15),(-.15,1.12,.13)): z=.26*math.sqrt(max(.05,1-(x*x+y*y)/1.96)); ball(0x4a2210,(x,y,z),(r,r*.9,.13),.25)
def Oliebol():
    look(22); tube(0xffffff,(0,0,-.86),1.42,.10); ring(0xf02a34,(0,0,-.80),1.31,.04)
    for x,y,z,r in((-.62,0,-.25,.60),(.62,.05,-.25,.60),(0,-.42,-.27,.58),(.02,.10,.50,.62)):
        b=ball(0xb9691f,(x,y,z),r,.45); m=b.modifiers.new('s','SUBSURF'); m.levels=m.render_levels=1; t=bpy.data.textures.new('t','CLOUDS'); t.noise_scale=.38; d=b.modifiers.new('d','DISPLACE'); d.texture=t; d.strength=.17
        for k in range(5): q=random.uniform(3.4,6.1); u=random.uniform(-.4,.35); ball(0x3a1c10,(x+r*.98*math.cos(q)*math.cos(u),y+r*.98*math.sin(q)*math.cos(u),z+r*math.sin(u)),.065)
        s=ball(0xffffff,(x,y,z+r*.42),(r*.80,r*.80,r*.66),.7); d=s.modifiers.new('d','DISPLACE'); d.texture=t; d.strength=.22
def Choco():
    look(24); tube(0xf02a34,(-.12,0,-.32),.86,1.5,.92,bevel=.10); ring(0xf02a34,(.94,0,-.30),.44,.13,(90,0,0)); ring(0xff5a5a,(-.12,0,.42),.89,.055)
    tube(0x5a2c12,(-.12,0,.41),.84,.06,bevel=.01); star(0xffd12e,(-.12,-.90,-.32),.36,.05,(90,0,0))
    for x,y,z,r in((-.45,-.1,.52,.30),(.18,-.15,.52,.32),(-.15,.25,.55,.34),(-.14,-.05,.80,.34),(-.12,-.05,1.05,.22),(-.10,-.05,1.24,.11)): ball(0xffffff,(x,y,z),(r,r,r*.8),.4)
    for x,y,c in((.42,-.45,0xffb6d2),(-.60,-.45,0xffffff)): tube(c,(x,y,.54),.15,.2,bevel=.05,turn=(20,10,0))
def Friet():
    look(16)
    for k in range(34):
        x=random.uniform(-.74,.74); y=random.uniform(-.24,.30); h=random.uniform(1.3,1.95)-abs(x)*.35; box(random.choice((0xffd23e,0xffc62a,0xffdf66)),(x*1.10,y,-.30+h/2),(.17,.17,h),(random.uniform(-6,6),x*14+random.uniform(-7,7),random.uniform(-20,20)),.03)
    v=[(-.72,-.34,-1.25),(.72,-.34,-1.25),(.98,-.46,.18),(.5,-.47,-.02),(0,-.48,-.10),(-.5,-.47,-.02),(-.98,-.46,.18),(-.72,.34,-1.25),(.72,.34,-1.25),(.98,.44,.30),(-.98,.44,.30)]
    me=bpy.data.meshes.new('f'); me.from_pydata(v,[],[(0,1,2,3,4,5,6),(1,8,9,2),(8,7,10,9),(7,0,6,10),(0,7,8,1)]); o=bpy.data.objects.new('f',me); S.collection.objects.link(o); bpy.context.view_layer.objects.active=o; m=o.modifiers.new('s','SOLIDIFY'); m.thickness=.07; keep(0xf02a34,.28,.03,False); star(0xffd12e,(0,-.45,-.66),.36,.05,(94,0,0))
def Sap():
    look(16); tube(0xff9a1a,(0,0,-.35),.66,1.85,.86,bevel=.09,rough=.12); tube(0xffd9a0,(0,0,.60),.885,.10,.89,bevel=.03); tube(0xffb84a,(0,0,.64),.80,.06,bevel=.01)
    bar(0xffffff,(-.12,.1,.4),(.30,.25,1.62),.085); bar(0xffffff,(.30,.25,1.62),(.78,.22,1.82),.085)
    for k in range(6): t=.16+k*.16; p=Vector((-.12,.1,.4)).lerp(Vector((.30,.25,1.62)),t); ring(0xf02a34,p,.075,.036,(0,19,0))
    tube(0xff8a10,(-.80,-.30,.72),.50,.14,turn=(90,0,0),bevel=.03); tube(0xfff0c8,(-.80,-.385,.72),.43,.02,turn=(90,0,0),bevel=0); 
    for k in range(8): q=k*math.tau/8; ball(0xffab35,(-.80+.25*math.cos(q),-.395,.72+.25*math.sin(q)),(.155,.03,.075),turn=(0,-math.degrees(q),0))
    for x,z,r in((-.3,-.2,.07),(.25,-.6,.09),(.1,.1,.06),(-.2,-.85,.08),(.4,-.1,.05)): ball(0xffd08a,(x,-.76,z),r)
def Koffer():
    look(18); box(0x2f86ff,(0,0,-.25),(2.3,.84,1.62),bevel=.20)
    for x in(-.62,.62): box(0xffc42e,(x,0,-.25),(.20,.90,1.68),bevel=.06)
    for x in(-.62,.62): box(0xffffff,(x,-.47,.18),(.32,.08,.22),bevel=.04)
    for a,b in(((-.42,0,.55),(-.34,0,.92)),((-.34,0,.92),(.34,0,.92)),((.34,0,.92),(.42,0,.55))): bar(0x18306a,a,b,.10)
    star(0xf02a34,(0,-.44,-.28),.40,.05,(90,0,12)); tube(0xffffff,(1.0,-.44,-.75),.15,.05,turn=(90,0,0),bevel=.02); tube(0x36c060,(-.98,-.44,.22),.14,.05,turn=(90,0,0),bevel=.02)
    for x in(-.8,.8): tube(0x24303c,(x,-.1,-1.12),.17,.18,turn=(0,90,0),bevel=.05)
    tilt(0,0,-16)
def Boek():
    look(20); box(0xfff6e0,(.05,0,0),(1.62,.42,2.06),bevel=.03,rough=.6)
    for k in range(5): box(0xe2d2ae,(.07,-.16+k*.08,0),(1.63,.012,2.065),bevel=0.,rough=.6)
    for y in(-.26,.26): box(0x1fae62,(0,y,0),(1.86,.11,2.30),bevel=.05)
    box(0x178a4d,(-.90,0,0),(.13,.60,2.30),bevel=.06); star(0xffd12e,(.06,-.34,.18),.56,.05,(90,0,0)); box(0xffd12e,(.06,-.33,-.78),(1.1,.06,.13),bevel=.03); box(0xf02a34,(.45,.0,-1.2),(.17,.05,.5),bevel=.01)
    tilt(0,-8,22)
def Kussen():
    look(30); bpy.ops.mesh.primitive_grid_add(x_subdivisions=40,y_subdivisions=40,size=2); g=bpy.context.object
    top=[(v.co.x,v.co.y) for v in g.data.vertices]; n=len(top); vs=[]
    for s in(1,-1):
        for x,y in top: h=((1-x**4)*(1-y**4))**.42*.62; pull=1-.10*(1-min(abs(x),abs(y)))**1.5*max(abs(x),abs(y))**6; vs.append((x*1.42*pull,y*1.08*pull,s*h))
    fs=[tuple(p.vertices) for p in g.data.polygons]; fs=fs+[tuple(n+i for i in reversed(f)) for f in fs]; bpy.data.objects.remove(g)
    me=bpy.data.meshes.new('k'); me.from_pydata(vs,[],fs); o=bpy.data.objects.new('k',me); S.collection.objects.link(o); bpy.context.view_layer.objects.active=o; o.select_set(True); keep(0x6fc3ff,.6); o.data.materials.append(mat(0xffffff,.6))
    for f in o.data.polygons: f.material_index=int((f.center.x+1.6)/.36)%2; f.use_smooth=True
    for x,y,t in((1.25,1.1,30),(-1.30,1.02,-50),(.1,1.42,80)): ball(0xffffff,(x,y,.75),(.27,.10,.035),.5,(20,30,t)); bar(0xffc42e,(x-.05,y,.74),(x+.12,y-.2,.68),.014)
    tilt(22,-6,10)
def Kijker():
    look(10); a,b=Vector((-1.15,0,-.10)),Vector((1.25,0,.95)); d=(b-a)
    for f0,f1,r,c in((0,.30,.21,0xffc42e),(.27,.62,.29,0x2f86ff),(.58,1.,.38,0xf02a34)):
        p,q=a+d*f0,a+d*f1; bpy.ops.mesh.primitive_cylinder_add(vertices=48,radius=r,depth=(q-p).length,location=(p+q)/2,rotation=(q-p).to_track_quat('Z','Y').to_euler()); keep(c,.25,.04)
    e=d.normalized().to_track_quat('Z','Y').to_euler(); t=[math.degrees(v) for v in e]
    ring(0xffc42e,b,.38,.06,t); ring(0xffffff,a+d*.60,.36,.045,t); ball(0xa8e4ff,b,(.34,.34,.10),.1,t); ring(0x18306a,a,.20,.045,t)
    for x,y in((-.72,-.35),(.72,-.35),(0,.6)): bar(0x9a5a2a,(.02,0,.36),(x,y,-1.45),.075); 
    ball(0x18306a,(.02,-.02,.38),.17)
    star(0xffd12e,(-1.0,.1,1.20),.30,.05,(80,0,10)); star(0xffffff,(-.35,.1,1.42),.15,.03,(80,0,-10))
def Worst():
    look(42); 
    for y in(-.42,.42): b=bar(0xe8a850,(-1.05,y,-.05),(1.05,y,-.05),.42,.45)
    box(0xe8a850,(0,0,-.30),(2.1,.8,.34),bevel=.15,rough=.45); bar(0xc8401e,(-1.42,0,.22),(1.42,0,.22),.31,.18)
    p=[(-1.2+k*.2,(.17 if k%2 else -.17),.52) for k in range(13)]
    for a,b in zip(p,p[1:]): bar(0xffd12e,a,b,.065)
    tilt(0,0,24)
def Trommel():
    look(28); tube(0xf02a34,(0,0,-.35),1.12,1.1,bevel=.02); tube(0xfff8ea,(0,0,.24),1.10,.08,bevel=.03,rough=.5)
    for z in(-.88,.20): ring(0xffc42e,(0,0,z),1.13,.085)
    for k in range(12): q=k*math.tau/12; r=1.15; q2=q+math.tau/24; bar(0xffffff,(r*math.cos(q),r*math.sin(q),-.82),(r*math.cos(q2),r*math.sin(q2),.12),.03); q3=q+math.tau/12; bar(0xffffff,(r*math.cos(q2),r*math.sin(q2),.12),(r*math.cos(q3),r*math.sin(q3),-.82),.03)
    for a,b in(((.15,-.30,.42),(1.45,.10,1.30)),((-.20,-.25,.42),(-1.40,.10,1.35))): bar(0xe8a850,a,b,.065); ball(0xc98436,a,.13)
def Eend():
    look(12); b=ball(0xffd12e,(.10,0,-.50),(1.10,.80,.68)); ball(0xffd12e,(-.52,0,.52),.62); ball(0xffd12e,(1.02,0,-.12),(.42,.34,.24),turn=(0,-42,0)); ball(0xffc112,(.28,-.68,-.42),(.52,.18,.36),turn=(0,-14,0))
    ball(0xff7a1a,(-1.12,-.02,.44),(.32,.27,.085)); ball(0xff8f2e,(-1.08,-.02,.53),(.27,.23,.085))
    for y in(-1,1): ball(0xffffff,(-.80,y*.42,.72),(.13,.10,.17)); ball(0x101826,(-.85,y*.475,.72),(.075,.07,.105)); ball(0xffffff,(-.885,y*.52,.77),.03)
    for r,x in((1.32,.05),): ring(0x54b7ff,(x,0,-.94),r,.10); ring(0xa8e4ff,(x,0,-.98),r+.22,.055)

for name in Names:
    if only and name not in only: continue
    made.clear(); bpy.ops.object.select_all(action='DESELECT'); globals()[name]()
    S.render.filepath=folder+'/'+name+'.png'; bpy.ops.render.render(write_still=True)
    for o in made: bpy.data.objects.remove(o,do_unlink=True)
    print('PLAATJE',name,flush=True)
