"""Blender 5.2 --background --factory-startup --disable-autoexec --python Tools/PrepareRio.py
OceanRAZR's 2017 Rio K2 OBJ, untextured exterior only. See README for the source.
"""
import bpy
import math
from pathlib import Path
from mathutils import Vector, Matrix

root = Path(__file__).resolve().parents[1] / 'Art'
source = root / 'Raw' / 'Rio' / 'Rio.obj'
bpy.ops.wm.read_factory_settings(use_empty=True)
# Strip the reference to the unused texture library. OBJ material group names survive.
temp = root / 'Raw' / 'Rio' / 'Exterior.obj'
with source.open('rb') as src, temp.open('wb') as out:
    out.writelines(line for line in src if not line.startswith(b'mtllib '))
try:
    bpy.ops.wm.obj_import(filepath=str(temp), use_split_objects=False, use_split_groups=True)
finally:
    temp.unlink()

palette = {}
def finish(key):
    if key not in palette:
        palette[key] = bpy.data.materials.new(key)
    return palette[key]

types = {'carpaint': 'Enamel', 'black': 'Trim', 'tire': 'Rubber', 'brakedisk': 'Trim',
         'chrome': 'Alloy', 'rim': 'Alloy', 'rim_second': 'Trim', 'mirror': 'Alloy',
         'windowglass': 'Glass', 'darkglass': 'Glass', 'orangeglass': 'Amber',
         'redglass': 'Rear', 'clearglass': 'Lens', 'vehicle_genericmud_car': 'Plate'}

body = []
for item in list(bpy.context.scene.objects):
    if item.name.startswith(('suspension', '3d_', 'hub_', 'boot_inside', 'steeringwheel', 'interior',
                             'headlights', 'taillights', 'headlight_glass_in', 'brakelights')):
        bpy.data.objects.remove(item, do_unlink=True)
        continue
    for slot in item.material_slots:
        slot.material = finish(types.get(slot.material.name, 'Trim'))
    # OBJ was authored with the nose along -Y. Match the other cars' +X nose.
    item.matrix_world = (Matrix.Rotation(math.pi/2,4,'Z') @ Matrix.Scale(0.028,4)) @ item.matrix_world
    if item.name == '_wheel_lf_':
        wheel = item
    else:
        body.append(item)
bpy.context.view_layer.update()
for name, objects, ratio in [('SM_Rio',body,.18),('SM_RioWheel',[wheel],.16)]:
    bpy.ops.object.select_all(action='DESELECT')
    for item in objects:
        item.select_set(True)
    bpy.context.view_layer.objects.active = objects[0]
    bpy.ops.object.join()
    item = bpy.context.object
    bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
    if name.endswith('Wheel'):
        center = (Vector(item.bound_box[0]) + Vector(item.bound_box[6])) * .5
        print('HUB',tuple(center))
        item.data.transform(Matrix.Translation(-center))
    # Preserve separate material boundaries and trim whilst simplifying curved panels.
    bpy.ops.object.material_slot_remove_unused()
    mod = item.modifiers.new('Traffic', 'DECIMATE')
    mod.ratio = ratio
    mod.use_collapse_triangulate = True
    bpy.ops.object.modifier_apply(modifier=mod.name)
    item.name = name
    print(name,len(item.data.polygons),tuple(item.dimensions),[m.name for m in item.data.materials])
    bpy.ops.export_scene.fbx(filepath=str(root/'Ready'/(name+'.fbx')), use_selection=True,
                             object_types={'MESH'}, bake_anim=False, path_mode='STRIP')
