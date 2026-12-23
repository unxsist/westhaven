"""A piece of country as the game plants it, seen from his eyes: blender -b --factory-startup --python veld_noord.py -- outfolder W H field.txt [hour]
The field comes from land/los/veld.cpp (the game's own tables and dice, without the engine). Colours come close to the game, not more; what counts here is form, height, density and mixture."""
import bpy,sys,math,random,time
from pathlib import Path
from mathutils import Vector,Matrix
ARGS=sys.argv[sys.argv.index("--")+1:]; OUT=Path(ARGS[0]).resolve(); FIELD=Path(ARGS[3]).resolve(); HOUR=float(ARGS[4]) if len(ARGS)>4 else 11.
sys.argv=[sys.argv[0],"--",ARGS[0],ARGS[1],ARGS[2],"1"]; HERE=Path(__file__).resolve(); src=(HERE.parent/"kijk_noord.py").read_text(); exec(compile(src[:src.index("for k,item in enumerate(names):")],"kijk_noord.py","exec")); began=time.time()
GR=HERE.parents[2]/"Art"/"Ground"; lines=FIELD.read_text().split("\n"); eye=None; grids=[]; soil={}; plants={}; i=0
while i<len(lines):
    w=lines[i].split(); i+=1
    if not w: continue
    if w[0]=="EYE": eye=[float(x) for x in w[1:]]
    elif w[0]=="GRID": s,n,ox,oy=float(w[1]),int(w[2]),float(w[3]),float(w[4]); m=2*n+1; grids.append((s,m,ox,oy,[tuple(float(x) for x in l.split()) for l in lines[i:i+m*m]])); i+=m*m
    elif w[0]=="SOIL": soil[int(w[1])]=[float(x) for x in w[2:]]
    elif w[0]=="P": plants.setdefault(w[1],[]).append([float(x) for x in w[2:]])
def picture(f):
    p=GR/("G%02d_A.png"%f); p=p if p.exists() else GR/"G10_A.png"; return bpy.data.images.load(str(p),check_existing=True)
def ground(name,f,g=None,share=0.,dye=(1,1,1),rock=10,size=3.):
    m=bpy.data.materials.new(name); m["done"]=1; m.use_nodes=True; t=m.node_tree; b=t.nodes["Principled BSDF"]; b.inputs["Roughness"].default_value=.9; L=t.links.new; pos=t.nodes.new("ShaderNodeNewGeometry")
    def tex(k,wide):
        s=t.nodes.new("ShaderNodeVectorMath"); s.operation="SCALE"; s.inputs[3].default_value=1/wide; L(pos.outputs["Position"],s.inputs[0]); x=t.nodes.new("ShaderNodeTexImage"); x.image=picture(int(k)); x.projection="BOX"; x.projection_blend=.3; L(s.outputs[0],x.inputs[0]); return x.outputs[0]
    def mix(a,c,fac): x=t.nodes.new("ShaderNodeMixRGB"); L(a,x.inputs[1]); L(c,x.inputs[2]); L(fac,x.inputs[0]); return x.outputs[0]
    c=tex(f,size); d=t.nodes.new("ShaderNodeMixRGB"); d.blend_type="MULTIPLY"; d.inputs[0].default_value=1; L(c,d.inputs[1]); d.inputs[2].default_value=(*dye,1); c=d.outputs[0]
    if g is not None:
        z=t.nodes.new("ShaderNodeTexNoise"); z.inputs["Scale"].default_value=.16; z.inputs["Detail"].default_value=5; L(pos.outputs["Position"],z.inputs[0]); r=t.nodes.new("ShaderNodeMapRange"); e=.5+(.5-share)*.32; r.inputs[1].default_value=e-.03; r.inputs[2].default_value=e+.03; L(z.outputs[0],r.inputs[0]); c=mix(c,tex(g,size),r.outputs[0])
    q=t.nodes.new("ShaderNodeSeparateXYZ"); L(pos.outputs["Normal"],q.inputs[0]); r=t.nodes.new("ShaderNodeMapRange"); r.inputs[1].default_value=.80; r.inputs[2].default_value=.70; L(q.outputs[2],r.inputs[0]); c=mix(c,tex(rock,6.),r.outputs[0]); L(c,b.inputs["Base Color"]); return m
SOILS={k:ground("land%d"%k,s[0],s[1],s[2],(s[6],s[7],s[8]) if s[0]<=2 else (1.9,1.95,2.05) if s[0]==12 else (1,1,1),s[5]) for k,s in soil.items()}; SNOW=ground("land_snow",12,dye=(1.9,1.95,2.05))
random.seed(4)
for s,m,ox,oy,P in grids:
    keys=sorted({int(p[1]) for p in P}|{int(p[2]) for p in P}); mats=[SOILS[k] for k in keys]+[SNOW]; me=bpy.data.meshes.new("land"); low=-.0 if s<5 else -.6
    V=[(ox+(k%m)*s,-(oy+(k//m)*s),p[0]+low) for k,p in enumerate(P)]; F=[]; M=[]; inner=grids[0]
    for j in range(m-1):
        for q in range(m-1):
            k=j*m+q; x,y=ox+q*s,oy+j*s
            if s>5 and inner[2]<=x and x+s<=inner[2]+(inner[1]-1)*inner[0] and inner[3]<=y and y+s<=inner[3]+(inner[1]-1)*inner[0]: continue
            F.append((k,k+m,k+m+1,k+1)); p=P[k]; M.append(len(mats)-1 if p[0]>p[4]+random.uniform(-12,12) else keys.index(int(p[2] if random.random()<p[3] else p[1])))
    me.from_pydata(V,[],F); me.update(); [me.materials.append(x) for x in mats]; me.polygons.foreach_set("material_index",M); me.polygons.foreach_set("use_smooth",[True]*len(F)); S.collection.objects.link(bpy.data.objects.new("land",me))
sea=bpy.data.materials.new("sea"); sea["done"]=1; sea.use_nodes=True; b=sea.node_tree.nodes["Principled BSDF"]; b.inputs["Base Color"].default_value=(.02,.12,.17,1); b.inputs["Roughness"].default_value=.08; bpy.ops.mesh.primitive_plane_add(size=9000,location=(eye[0],-eye[1],0)); bpy.context.object.data.materials.append(sea)
count=0; tris=0
for name,where in sorted(plants.items()):
    base=[]
    for e in ("","_wood","_foliage","_blossom"):
        f=ART/("SM_%s%s.fbx"%(name,e))
        if f.exists(): bpy.ops.object.select_all(action="DESELECT"); bpy.ops.import_scene.fbx(filepath=str(f)); base+=[(o.data,o.matrix_world.copy(),o) for o in bpy.context.selected_objects if o.type=="MESH"]
    if not base: print("NO MODEL",name,len(where)); continue
    for x,y,z,yaw,size,sx,sy in where:
        up=Vector((sx,-sy,1)).normalized(); R=Vector((0,0,1)).rotation_difference(up).to_matrix().to_4x4()@Matrix.Rotation(-math.radians(yaw),4,"Z"); T=Matrix.Translation((x,-y,z))@R@Matrix.Scale(size,4)
        for me,mw,_ in base: o=bpy.data.objects.new(name,me); S.collection.objects.link(o); o.matrix_world=T@mw; count+=1; tris+=len(me.polygons)
    for _,_,o in base: o.hide_render=True; o.hide_viewport=True
PLAIN={"kei":(.30,.29,.27),"klei":(.26,.21,.16),"bot":(.75,.72,.65),"ijs":(.55,.78,.88)}      # what wears a picture by its place in the world: one quiet colour here
for m in bpy.data.materials:
    if m.get("done"): continue
    m["done"]=1; k=m.name.split(".")[0]
    if k in PLAIN: m.use_nodes=True; b=m.node_tree.nodes["Principled BSDF"]; b.inputs["Base Color"].default_value=(*PLAIN[k],1); b.inputs["Roughness"].default_value=.75
    else: mat(m)
boyat=(eye[0]+math.cos(eye[3])*5.2-math.sin(eye[3])*1.1,-(eye[1]+math.sin(eye[3])*5.2+math.cos(eye[3])*1.1)); s,m,ox,oy,P=grids[0]; h=P[int(round((-boyat[1]-oy)/s))*m+int(round((boyat[0]-ox)/s))][0]
for nm,z,r,hh in (("boy",.32,.13,.64),("shirt",.80,.16,.40),("boy",1.12,.13,.26)): bpy.ops.mesh.primitive_cylinder_add(radius=r,depth=hh,location=(*boyat,h+z)); k=bpy.data.materials.get(nm) or bpy.data.materials.new(nm); bpy.context.object.data.materials.append(k); mat(k) if not k.get("done") else None; k["done"]=1
sun=bpy.data.objects.new("s",bpy.data.lights.new("s","SUN")); high=max(.06,math.sin((HOUR-6)/12*math.pi)*.95); sun.data.energy=4.8*min(1,high*2.2); sun.data.color=(1,.93,.82) if high>.4 else (1,.72,.45); sun.data.angle=.012; way=eye[3]+math.radians(-55); d=Vector((math.cos(way),-math.sin(way),0))*math.sqrt(1-high*high)+Vector((0,0,high)); sun.rotation_euler=d.to_track_quat("Z","Y").to_euler(); S.collection.objects.link(sun)
c=bpy.data.objects.new("c",bpy.data.cameras.new("c")); S.collection.objects.link(c); S.camera=c; c.data.lens=23.4; c.data.clip_end=6000; c.location=(eye[0],-eye[1],eye[2]); c.rotation_euler=Vector((math.cos(eye[3]),-math.sin(eye[3]),-.03)).to_track_quat("-Z","Y").to_euler()
S.cycles.samples=24; S.render.resolution_x=W; S.render.resolution_y=H; S.render.filepath=str(OUT/("veld_%s.png"%FIELD.stem)); print("KIJK field %s: %d things, %.1f million triangles drawn, %.0f s to build"%(FIELD.stem,count,tris/1e6,time.time()-began),flush=True); bpy.ops.render.render(write_still=True); print("KIJK",FIELD.stem,"done in %.0f s"%(time.time()-began),flush=True)
