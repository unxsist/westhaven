"""Run with Blender 5 on the Windows PC to make low-cost roadside scenery."""
from pathlib import Path
import math
import bpy
from mathutils import Vector

root=Path(__file__).resolve().parents[1]/"Art"
raw=root/"Raw"
out=root/"Ready"
out.mkdir(exist_ok=True,parents=True)

def load(name):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(raw/name/(name+".gltf")),import_shading="NORMALS")
    meshes=[o for o in bpy.context.scene.objects if o.type=="MESH"]
    for obj in meshes:
        obj.location=Vector((0,0,0))
    return meshes

def low_mesh(name,limit):
    if (out/(name+".fbx")).exists(): return
    objects=load(name)
    obj=max(objects,key=lambda ob:len(ob.data.polygons))
    for ob in objects: ob.select_set(ob==obj)
    bpy.context.view_layer.objects.active=obj
    if len(obj.data.polygons)>limit:
        m=obj.modifiers.new("Reduce","DECIMATE")
        m.ratio=limit/len(obj.data.polygons)
        bpy.ops.object.modifier_apply(modifier=m.name)
    bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
    obj.name=name
    print("MESH",name,tuple(obj.dimensions),len(obj.data.polygons),flush=True)
    bpy.ops.export_scene.fbx(filepath=str(out/(name+".fbx")),use_selection=True,
        add_leaf_bones=False,object_types={'MESH'},bake_anim=False,path_mode='STRIP')

def render_tree(name,short):
    if (out/(short+"1.png")).exists(): return
    obj=load(name)[0]
    scene=bpy.context.scene
    bpy.context.view_layer.update()
    corners=[obj.matrix_world@Vector(p) for p in obj.bound_box]
    bottom=min(p.z for p in corners)
    top=max(p.z for p in corners)
    span=max(obj.dimensions)*1.12
    scene.render.engine='CYCLES'
    prefs=bpy.context.preferences.addons['cycles'].preferences
    prefs.compute_device_type='HIP'
    prefs.get_devices()
    for dev in prefs.devices: dev.use="9070 XT" in dev.name
    scene.cycles.device='GPU'
    scene.cycles.samples=6
    scene.cycles.max_bounces=2
    scene.cycles.transparent_max_bounces=12
    scene.cycles.use_denoising=True
    scene.render.resolution_x=scene.render.resolution_y=1280
    scene.render.resolution_percentage=100
    scene.render.film_transparent=True
    scene.render.image_settings.file_format='PNG'
    scene.render.image_settings.color_mode='RGBA'
    scene.world=bpy.data.worlds.new("Sky")
    scene.world.color=(.74,.81,.94)
    scene.view_settings.view_transform='Standard'
    for m in obj.data.materials:
        if 'leaves' not in m.name: continue
        tree=m.node_tree
        bs=next(n for n in tree.nodes if n.type=='BSDF_PRINCIPLED')
        alpha=tree.nodes.new('ShaderNodeTexImage')
        alpha.image=bpy.data.images.load(str(raw/(name+"_alpha.jpg")))
        alpha.image.colorspace_settings.name="Non-Color"
        tree.links.new(alpha.outputs['Color'],bs.inputs['Alpha'])
    bpy.ops.object.light_add(type='SUN',rotation=(.41,-.5,-.4))
    bpy.context.object.data.energy=2.1
    bpy.context.object.data.angle=.13
    bpy.ops.object.camera_add(location=(0,-12,(top+bottom)*.5),rotation=(math.pi/2,0,0))
    scene.camera=bpy.context.object
    scene.camera.data.type='ORTHO'
    scene.camera.data.ortho_scale=span
    print('FOLIAGE',name,tuple(obj.dimensions),span,bottom,top,flush=True)
    for i in range(2):
        obj.rotation_euler.z=i*math.pi/2
        scene.render.filepath=str(out/(short+str(i)+".png"))
        bpy.ops.render.render(write_still=True)

for asset,triangles in [('concrete_road_barrier',2200),('street_lamp_02',3800),
                         ('shrub_02',1900),('grass_medium_01',450),('coast_rocks_03',5200),('rock_09',3200)]:
    low_mesh(asset,triangles)
render_tree("island_tree_01","Oak")
render_tree("tree_small_02","Alder")
