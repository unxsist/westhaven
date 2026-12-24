"""Pictures of what noord.py made, in clay-like colours close to the game: blender -b --factory-startup --python kijk_noord.py -- out.png [w h] names...
Every model stands on its own patch with a boy of 1.25 m beside it. A name with @ sets the camera: name@far, name@near (from the eyes of the boy), name@dicht (a flower patch from a metre)."""
import bpy,sys,math,traceback
from pathlib import Path
from mathutils import Vector
A=sys.argv[sys.argv.index("--")+1:]; out=Path(A[0]).resolve(); W,H=int(A[1]),int(A[2]); FIRST=int(A[3]); names=A[4:]; ART=Path(__file__).resolve().parents[2]/"Art"/"Land"
S=bpy.context.scene
for o in list(bpy.data.objects): bpy.data.objects.remove(o,do_unlink=True)
def clear():
    for o in bpy.data.objects: o.hide_render=True   # taking them away crashes Blender between two pictures
S.render.engine="CYCLES"; S.cycles.samples=14; S.cycles.use_denoising=True
try:
    P=bpy.context.preferences.addons["cycles"].preferences; P.compute_device_type="HIP"; P.get_devices()
    for d in P.devices: d.use=True
    S.cycles.device="GPU"
except Exception as e: print("CPU",e)
S.view_settings.view_transform="Standard"; S.view_settings.exposure=-.35; S.world=bpy.data.worlds.new("w"); S.world.use_nodes=True; b=S.world.node_tree.nodes["Background"]; b.inputs[0].default_value=(.55,.72,1.,1); b.inputs[1].default_value=.7
im=bpy.data.images.load(str(ART/"T_Paints.png"))
SKIN={"bark_reus":((.20,.105,.062),"reus"),"bark_reus_in":((.10,.055,.03),"reus"),"bark_mos":((.10,.13,.035),"oak"),"bark_dood":((.42,.38,.33),"pine"),"bark_birch":((.72,.70,.64),"smooth"),"bark_sakura":((.20,.13,.11),"sakura"),"bark_pine":((.28,.15,.08),"pine"),"bark_smooth":((.24,.22,.19),"smooth"),"bark_oak":((.15,.115,.08),"oak")}
def mat(m):
    n=m.name.split(".")[0]; m.use_nodes=True; t=m.node_tree; b=t.nodes["Principled BSDF"]; b.inputs["Roughness"].default_value=.75
    d=t.nodes.new("ShaderNodeUVMap"); d.uv_map="Data"; s=t.nodes.new("ShaderNodeSeparateXYZ"); t.links.new(d.outputs[0],s.inputs[0]); x=t.nodes.new("ShaderNodeMixRGB"); x.blend_type="MULTIPLY"; x.inputs[0].default_value=1; t.links.new(s.outputs[0],x.inputs[2]); t.links.new(x.outputs[0],b.inputs["Base Color"])
    if n.startswith("bark"):
        c,key=SKIN.get(n,SKIN["bark_oak"]); f=ART/"Bark"/("T_bark_%s_D.jpg"%key)
        if f.exists():
            i=t.nodes.new("ShaderNodeTexImage"); i.image=bpy.data.images.load(str(f),check_existing=True); u=t.nodes.new("ShaderNodeUVMap"); u.uv_map="UVMap"; t.links.new(u.outputs[0],i.inputs[0]); y=t.nodes.new("ShaderNodeMixRGB"); y.blend_type="MULTIPLY"; y.inputs[0].default_value=1; t.links.new(i.outputs[0],y.inputs[1]); k=max(c)*3.2; y.inputs[2].default_value=(c[0]/max(c)*k*1.6,c[1]/max(c)*k*1.9,c[2]/max(c)*k*2.2,1); t.links.new(y.outputs[0],x.inputs[1])
        else: x.inputs[1].default_value=(*c,1)
    elif n in ("ground","boy","shirt"): t.links.clear(); b.inputs["Base Color"].default_value={"ground":(.075,.085,.035,1),"boy":(.10,.16,.40,1),"shirt":(.75,.06,.04,1)}[n]; t.links.new(b.outputs[0],t.nodes["Material Output"].inputs[0])
    else:
        i=t.nodes.new("ShaderNodeTexImage"); i.image=im; i.interpolation="Closest"; u=t.nodes.new("ShaderNodeUVMap"); u.uv_map="UVMap"; t.links.new(u.outputs[0],i.inputs[0]); t.links.new(i.outputs[0],x.inputs[1]); 
        tr=t.nodes.new("ShaderNodeBsdfTranslucent"); t.links.new(x.outputs[0],tr.inputs[0]); mx=t.nodes.new("ShaderNodeMixShader"); mx.inputs[0].default_value=.35; t.links.new(b.outputs[0],mx.inputs[1]); t.links.new(tr.outputs[0],mx.inputs[2]); t.links.new(mx.outputs[0],t.nodes["Material Output"].inputs[0])
        if n=="gloei": b.inputs["Emission Color"].default_value=(.3,1,.9,1); b.inputs["Emission Strength"].default_value=.6
def boy(x,y):
    for nm,z,r,h in (("boy",.32,.13,.64),("shirt",.80,.16,.40),("boy",1.12,.13,.26)):
        bpy.ops.mesh.primitive_cylinder_add(radius=r,depth=h,location=(x,y,z)); bpy.context.object.data.materials.append(bpy.data.materials.get(nm) or bpy.data.materials.new(nm))
for k,item in enumerate(names):
    clear(); name,_,look=item.partition("@"); obs=[]
    for f in sorted(ART.glob("SM_"+name+"*.fbx")):
        if f.stem[3:] not in (name,name+"_wood",name+"_foliage",name+"_blossom"): continue
        bpy.ops.import_scene.fbx(filepath=str(f)); obs+=[o for o in bpy.context.selected_objects if o.type=="MESH"]
    if not obs: print("NO MODEL",name); continue
    bpy.context.view_layer.update(); pts=[o.matrix_world@Vector(c) for o in obs for c in o.bound_box]; top=max(p.z for p in pts); wide=max(max(abs(p.x),abs(p.y)) for p in pts); print('MAAT %.1f %.1f'%(top,wide)); g=bpy.data.materials.get("ground") or bpy.data.materials.new("ground")
    bpy.ops.mesh.primitive_plane_add(size=600,location=(0,0,0)); bpy.context.object.data.materials.append(g)
    sun=bpy.data.objects.new("s",bpy.data.lights.new("s","SUN")); sun.data.energy=4.5; sun.data.angle=.02; sun.rotation_euler=(-.85,.25,.5); S.collection.objects.link(sun)
    boy(wide*.75+.4 if not look else 1.9,wide*.55+.3 if not look else 5.2)
    for m in bpy.data.materials:
        if not m.get("done"): mat(m); m["done"]=1
    c=bpy.data.objects.new("c",bpy.data.cameras.new("c")); S.collection.objects.link(c); S.camera=c; c.data.lens=28
    size=max(top,wide*1.5); big=size>2.6
    if look=="near": eye=Vector((2.5,max(wide*.55,9.) if name.startswith(("tree_reus","trunk","stump")) else wide*1.2+2,1.9)); aim=Vector((0,0,min(top*.5,5.))); c.data.lens=20
    elif look=="dicht": eye=Vector((.42,.98,.66)); aim=Vector((0,0,top*.62)); c.data.lens=34
    elif look=="up": eye=Vector((1.,9.,1.4)); aim=Vector((0,0,26.)); c.data.lens=16
    else: d=size*(1.35 if W>H else 1.15)+.6; eye=Vector((d*.35,d*.94,size*.42+.25)); aim=Vector((0,0,size*.46))
    c.location=eye; c.rotation_euler=(aim-eye).to_track_quat("-Z","Y").to_euler()
    S.render.resolution_x=W; S.render.resolution_y=H; S.render.filepath=str(out/("%02d_%s.png"%(FIRST+k,item.replace("@","-")))); bpy.ops.render.render(write_still=True); print("KIJK",item,"%.1f high"%top,flush=True)
