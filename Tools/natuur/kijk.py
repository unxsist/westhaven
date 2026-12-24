"""A sheet of models in daylight, every one beside a boy of 1.25 m: blender -b --factory-startup --python kijk.py -- <Art/Land> <out.png> names...
Names that begin with @ set something: @el=20 (camera height in degrees), @w=430 (dots a cell), @cols=4, @ground=red|green|sand|black|white."""
import bpy,sys,math,os
from pathlib import Path
from mathutils import Vector
A=sys.argv[sys.argv.index("--")+1:]; ART=Path(A[0]).resolve(); out=os.path.abspath(A[1]); opt=dict(a[1:].split("=") for a in A[2:] if a[0]=="@"); names=[a for a in A[2:] if a[0]!="@"]
S=bpy.context.scene
for o in list(bpy.data.objects): bpy.data.objects.remove(o)
S.render.engine="CYCLES"; S.cycles.samples=28; S.cycles.use_denoising=True; S.cycles.max_bounces=4; S.cycles.device="CPU"; S.view_settings.view_transform="AgX" if "agx" in opt else "Standard"
S.world=bpy.data.worlds.new("w"); S.world.use_nodes=True; b=S.world.node_tree.nodes["Background"]; b.inputs[0].default_value=(.50,.68,1.,1); b.inputs[1].default_value=.70
sun=bpy.data.objects.new("s",bpy.data.lights.new("s","SUN")); sun.data.energy=3.6; sun.data.color=(1,.93,.80); sun.data.angle=.015; sun.rotation_euler=(.85,.15,.65); S.collection.objects.link(sun)
im=bpy.data.images.load(str(ART/"T_Paints.png"))
TINT=dict(bark_dood=(1.9,1.85,1.8),bark_palm=(1.,.98,.95),bark_camphor=(1.15,1.05,1.0))
SKIN=dict(bark_dood="cedar",bark_oak="cedar",bark_smooth="fever",bark_pine="cedar",bark_birch="palm")
def mat(m):
    m.use_nodes=True; t=m.node_tree; b=t.nodes["Principled BSDF"]; b.inputs["Roughness"].default_value=.65; n=m.name.split(".")[0]
    data=t.nodes.new("ShaderNodeUVMap"); data.uv_map="Data"; s=t.nodes.new("ShaderNodeSeparateXYZ"); t.links.new(data.outputs[0],s.inputs[0]); x=t.nodes.new("ShaderNodeMixRGB"); x.blend_type="MULTIPLY"; x.inputs[0].default_value=.85; t.links.new(s.outputs[0],x.inputs[2]); t.links.new(x.outputs[0],b.inputs["Base Color"])
    i=t.nodes.new("ShaderNodeTexImage"); u=t.nodes.new("ShaderNodeUVMap"); u.uv_map="UVMap"; t.links.new(u.outputs[0],i.inputs[0])
    if n.startswith("bark"):
        f=ART/"Bark"/("T_bark_%s_D.jpg"%SKIN.get(n,n[5:])); f=f if f.exists() else ART/"Bark"/"T_bark_cedar_D.jpg"; i.image=bpy.data.images.load(str(f),check_existing=True); c=TINT.get(n,(1.35,1.25,1.15)); y=t.nodes.new("ShaderNodeMixRGB"); y.blend_type="MULTIPLY"; y.inputs[0].default_value=1; y.inputs[2].default_value=(*c,1); t.links.new(i.outputs[0],y.inputs[1]); t.links.new(y.outputs[0],x.inputs[1])
    elif n.startswith(("strata","stone")): b.inputs["Base Color"].default_value=(.45,.17,.08,1); return
    else:
        i.image=im; i.interpolation="Closest"; t.links.new(i.outputs[0],x.inputs[1])
        tr=t.nodes.new("ShaderNodeBsdfTranslucent"); t.links.new(x.outputs[0],tr.inputs[0]); mx=t.nodes.new("ShaderNodeMixShader"); mx.inputs[0].default_value=.22; t.links.new(b.outputs[0],mx.inputs[1]); t.links.new(tr.outputs[0],mx.inputs[2]); t.links.new(mx.outputs[0],t.nodes["Material Output"].inputs[0])
def plain(n,c):
    m=bpy.data.materials.new(n); m.use_nodes=True; m.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value=(*c,1); m.node_tree.nodes["Principled BSDF"].inputs["Roughness"].default_value=.9; return m
G=plain("ground",dict(red=(.42,.17,.075),green=(.12,.17,.05),sand=(.62,.50,.32),black=(.03,.03,.032),white=(.75,.70,.58))[opt.get("ground","red")]); RED=plain("boyred",(.6,.02,.02)); BLUE=plain("boyblue",(.05,.12,.35)); SKINC=plain("boyskin",(.55,.32,.2))
cell=100.; cams=[]
for k,n in enumerate(names):
    obs=[]
    for f in sorted(ART.rglob("SM_"+n+"*.fbx")):
        if f.stem[3:] not in (n,n+"_wood",n+"_foliage",n+"_blossom"): continue
        bpy.ops.import_scene.fbx(filepath=str(f)); obs+=[o for o in bpy.context.selected_objects if o.type=="MESH"]
    if not obs: print("MISSING",n); continue
    X=k*cell; pts=[]; 
    for o in obs: o.location.x+=X
    bpy.context.view_layer.update()
    for o in obs: pts+=[o.matrix_world@Vector(c) for c in o.bound_box]
    w=max(max(abs(p.x-X),abs(p.y)) for p in pts); h=max(p.z for p in pts); w=max(w,.3); bx=X-w-.45-.05*w
    bpy.ops.mesh.primitive_plane_add(size=cell*.98,location=(X,0,0)); bpy.context.object.data.materials.append(G)
    for z,r,d,m in ((.32,.15,.64,BLUE),(.80,.19,.42,RED)): bpy.ops.mesh.primitive_cylinder_add(radius=r,depth=d,location=(bx,0,z)); bpy.context.object.data.materials.append(m)
    bpy.ops.mesh.primitive_uv_sphere_add(radius=.15,location=(bx,0,1.13)); bpy.context.object.data.materials.append(SKINC)
    c=bpy.data.objects.new("c",bpy.data.cameras.new("c")); S.collection.objects.link(c); c.data.angle=math.radians(34); e=math.radians(float(opt.get("el",9))); half=max((w*2+1.0)/2,h/2+.15,.75); d=half*1.06/math.tan(math.radians(17)); mid=Vector((X-.25,0,h*.48)); c.location=mid+Vector((0,-d*math.cos(e),d*math.sin(e)))
    if c.location.z<.25: c.location.z=.25
    c.rotation_euler=(mid-c.location).to_track_quat("-Z","Y").to_euler(); cams.append((n,c))
for m in bpy.data.materials:
    if m.name not in ("ground","boyred","boyblue","boyskin"): mat(m)
W=int(opt.get("w",430)); S.render.resolution_x=W; S.render.resolution_y=W; tmp=Path(out).with_suffix(""); os.makedirs(tmp,exist_ok=True)
for f in tmp.glob("*.png"): f.unlink()
for k,(n,c) in enumerate(cams): S.camera=c; S.render.filepath=str(tmp/("%02d_%s.png"%(k,n))); bpy.ops.render.render(write_still=True)
print("KIJK klaar",len(cams))
