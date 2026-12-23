# The yoke of the small Cessna, whose model has none (own design). Blender --python: writes SM_Cessna172_Helm.fbx about its hub, in the ride's own frame: +X ahead, +Z up, metres.
# His hands go to the circle of .15 m at ten to two (IslandSeatShow.cpp), so the grips stand there: .126 to the side, .02 to .12 up.
import bpy, sys, math
from mathutils import Vector
bpy.ops.wm.read_factory_settings(use_empty=True)
MATS = {}; made = []
def mat(n):
    if n not in MATS: MATS[n] = bpy.data.materials.new(n)
    return MATS[n]
BLACK, GREY, RED = 'C_15171A_juk_r52', 'C_8E949C_as_r30_m100', 'C_D8322A_knop_r35'
def tube(points, r, m, seg=14):
    c = bpy.data.curves.new('t', 'CURVE'); c.dimensions = '3D'; c.bevel_depth = r; c.bevel_resolution = 5; c.use_fill_caps = True; c.resolution_u = 8
    s = c.splines.new('NURBS'); s.points.add(len(points) - 1); s.order_u = 3; s.use_endpoint_u = True
    for p, q in zip(s.points, points): p.co = (*q, 1)
    ob = bpy.data.objects.new('t', c); bpy.context.collection.objects.link(ob); bpy.context.view_layer.objects.active = ob; ob.select_set(True); bpy.ops.object.convert(target='MESH'); ob = bpy.context.object; ob.data.materials.append(mat(m)); made.append(ob); ob.select_set(False)
    for p in ob.data.polygons: p.use_smooth = True
def ball(at, size, m):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=20, ring_count=12, radius=1, location=at, scale=size); ob = bpy.context.object; ob.data.materials.append(mat(m)); made.append(ob)
    for p in ob.data.polygons: p.use_smooth = True
# One bent tube: grip, corner, bar, corner, grip; the grips lean in a little, as on the real one.
for s in (-1, 1):
    tube([(0, 0, -.045), (0, s * .07, -.050), (0, s * .128, -.052), (0, s * .140, -.010), (0, s * .134, .045), (0, s * .122, .085)], .0115, BLACK)
    tube([(0, s * .1385, .012), (0, s * .134, .045), (0, s * .1235, .080)], .0165, BLACK)
    ball((0, s * .120, .092), (.0165, .0165, .010), BLACK)
ball((-.017, .1225, .078), (.006, .007, .007), RED)                                  # the button for the radio, on the left one's inside
bpy.ops.mesh.primitive_cube_add(size=1, location=(0, 0, -.030), scale=(.034, .085, .058)); ob = bpy.context.object; ob.data.materials.append(mat(BLACK)); made.append(ob)
b = ob.modifiers.new('b', 'BEVEL'); b.width = .010; b.segments = 3; bpy.ops.object.modifier_apply(modifier='b')
for p in ob.data.polygons: p.use_smooth = True
tube([(0, 0, -.028), (.10, 0, -.028), (.26, 0, -.028)], .012, GREY)                   # the shaft, into the dashboard
bpy.ops.object.select_all(action='DESELECT')
for ob in made: ob.select_set(True)
bpy.context.view_layer.objects.active = made[0]; bpy.ops.object.transform_apply(location=True, rotation=True, scale=True); bpy.ops.object.join(); ob = bpy.context.object
ob.name = ob.data.name = 'SM_Cessna172_Helm'
bpy.ops.export_scene.fbx(filepath=sys.argv[-1], use_selection=True, object_types={'MESH'}, bake_anim=False, path_mode='STRIP')
print('yoke', len(ob.data.polygons), [round(v, 3) for v in ob.dimensions])
