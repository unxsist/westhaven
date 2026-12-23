"""A contact sheet of what build.py made: blender -b --factory-startup --python look.py -- out.png names..."""
import bpy,sys,math
from pathlib import Path
A=sys.argv[sys.argv.index("--")+1:]; out=A[0]; names=A[1:]; ART=Path(__file__).resolve().parents[2]/"Art"/"Land"
S=bpy.context.scene
for o in list(bpy.data.objects): bpy.data.objects.remove(o)
S.render.engine="CYCLES"; S.cycles.samples=20; S.cycles.use_denoising=False; S.cycles.device="CPU"; S.view_settings.view_transform="Standard"
S.world=bpy.data.worlds.new("w"); S.world.use_nodes=True; S.world.node_tree.nodes["Background"].inputs[0].default_value=(.55,.70,.95,1); S.world.node_tree.nodes["Background"].inputs[1].default_value=.75
sun=bpy.data.objects.new("s",bpy.data.lights.new("s","SUN")); sun.data.energy=4; sun.data.angle=.02; sun.rotation_euler=(.75,.2,.6); S.collection.objects.link(sun)
im=bpy.data.images.load(str(ART/"T_Paints.png"))
def mat(m):
    m.use_nodes=True; t=m.node_tree; b=t.nodes["Principled BSDF"]; b.inputs["Roughness"].default_value=.7
    if m.name.startswith("bark"):
        c={"bark_oak":(.12,.09,.06,1),"bark_birch":(.65,.63,.58,1),"bark_smooth":(.22,.20,.17,1),"bark_pine":(.26,.13,.07,1)}.get(m.name.split(".")[0],(.2,.1,.1,1)); b.inputs["Base Color"].default_value=c
    else:
        i=t.nodes.new("ShaderNodeTexImage"); i.image=im; i.interpolation="Closest"; u=t.nodes.new("ShaderNodeUVMap"); u.uv_map="UVMap"; t.links.new(u.outputs[0],i.inputs[0])
        d=t.nodes.new("ShaderNodeUVMap"); d.uv_map="Data"; s=t.nodes.new("ShaderNodeSeparateXYZ"); t.links.new(d.outputs[0],s.inputs[0]); x=t.nodes.new("ShaderNodeMixRGB"); x.blend_type="MULTIPLY"; x.inputs[0].default_value=1; t.links.new(i.outputs[0],x.inputs[1]); t.links.new(s.outputs[0],x.inputs[2]); t.links.new(x.outputs[0],b.inputs["Base Color"])
cols=math.ceil(math.sqrt(len(names)*1.6)); rows=math.ceil(len(names)/cols)
g=bpy.data.materials.new("ground"); g.use_nodes=True; g.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value=(.10,.14,.05,1)
for k,n in enumerate(names):
    obs=[]
    for f in sorted(ART.glob("SM_"+n+"*.fbx")):
        if f.stem[3:] not in (n,n+"_wood",n+"_foliage",n+"_blossom"): continue
        bpy.ops.import_scene.fbx(filepath=str(f)); obs+=[o for o in bpy.context.selected_objects if o.type=="MESH"]
    big=max(max(abs(c) for c in v) for o in obs for v in [(o.matrix_world@__import__("mathutils").Vector(b)) for b in o.bound_box]); s=.82/max(big,.05)
    x=(k%cols)*1.9; y=-(k//cols)*2.4
    for o in obs: o.scale=[c*s for c in o.scale]; o.location=(x,y,0)
    bpy.ops.mesh.primitive_plane_add(size=1.85,location=(x,y,0)); bpy.context.object.data.materials.append(g)
for m in bpy.data.materials:
    if m.name!="ground": mat(m)
c=bpy.data.objects.new("c",bpy.data.cameras.new("c")); S.collection.objects.link(c); S.camera=c; c.data.type="ORTHO"; e=math.radians(68 if "-top" not in out else 25); c.rotation_euler=(e,0,0)
cx=(cols-1)*.95; cy=-(rows-1)*1.2; d=30; c.location=(cx,cy-d*math.sin(e),d*math.cos(e)+.4); c.data.ortho_scale=cols*1.9; S.render.resolution_x=cols*330; S.render.resolution_y=int(cols*330/(cols*1.9)*(rows*2.4*math.cos(e)+1.0)); S.render.filepath=out; S.render.threads_mode="FIXED"; S.render.threads=5
bpy.ops.render.render(write_still=True)
