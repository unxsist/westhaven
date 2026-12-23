# The mirror in the middle for rides that have none (own design). Blender --python: writes SM_Spiegel.fbx round a glass of .22 x .066 m.
# The glass looks along +Z, X goes across, -Y down. Metres. (Drawn with Y across, turned at the end.)
import bpy, sys, math
from mathutils import Vector
bpy.ops.wm.read_factory_settings(use_empty=True)
MATS = {}; made = []
def mat(n):
    if n not in MATS: MATS[n] = bpy.data.materials.new(n)
    return MATS[n]
def slab(x, y, z0, z1, r, m, seg=8, bevel=.004, hole=None):
    """a slab with round corners, x by y (half sizes), from z0 to z1; hole: half sizes of the opening"""
    import bmesh
    bm = bmesh.new()
    def ring(hx, hy, rr, z):
        out = []
        for cx, cy, a0 in ((hx - rr, hy - rr, 0), (-hx + rr, hy - rr, 90), (-hx + rr, -hy + rr, 180), (hx - rr, -hy + rr, 270)):
            for k in range(seg + 1): a = math.radians(a0 + 90 * k / seg); out.append(bm.verts.new((cx + rr * math.cos(a), cy + rr * math.sin(a), z)))
        return out
    def wall(a, b):
        for i in range(len(a)): j = (i + 1) % len(a); bm.faces.new((a[i], a[j], b[j], b[i]))
    low = ring(x - bevel, y - bevel, max(.001, r - bevel), z0); a = ring(x, y, r, z0 + bevel); b = ring(x, y, r, z1 - bevel); top = ring(x - bevel, y - bevel, max(.001, r - bevel), z1)
    bm.faces.new(list(reversed(low))); wall(low, a); wall(a, b); wall(b, top)
    if hole: inner = ring(hole[0], hole[1], .006, z1); deep = ring(hole[0], hole[1], .006, z0 + bevel * 1.5); wall(top, inner); wall(inner, deep); bm.faces.new(deep)
    else: bm.faces.new(top)
    me = bpy.data.meshes.new('s'); bm.normal_update(); bm.to_mesh(me); bm.free(); ob = bpy.data.objects.new('s', me); bpy.context.collection.objects.link(ob)
    me.materials.append(mat(m)); made.append(ob)
    for p in me.polygons: p.use_smooth = abs(p.normal.z) < .95
    return ob
BLACK, RING = 'C_121417_spiegelhuis_r48', 'C_C9CED6_rand_r24_m100'
slab(.0375, .1145, -.030, -.0005, .0300, BLACK, seg=12, bevel=.006, hole=(.0325, .1095))
slab(.0385, .1155, -.009, -.005, .0310, RING, seg=12, bevel=.0012)
def cyl(at, r, h, m, turn=(0, 0, 0)):
    bpy.ops.mesh.primitive_cylinder_add(vertices=20, radius=r, depth=h, location=at, rotation=turn); ob = bpy.context.object; ob.data.materials.append(mat(m)); made.append(ob)
    for p in ob.data.polygons: p.use_smooth = abs(p.normal.z) < .9
bpy.ops.mesh.primitive_uv_sphere_add(segments=20, ring_count=12, radius=.0125, location=(0, 0, -.036)); ob = bpy.context.object; ob.data.materials.append(mat(BLACK)); made.append(ob)
for p in ob.data.polygons: p.use_smooth = True
UP = 1
cyl((UP * .050, 0, -.050), .0065, .105, BLACK, (0, math.radians(105), 0))      # the arm, up to the roof
cyl((UP * .103, 0, -.066), .021, .010, BLACK, (0, math.radians(90), 0))
bpy.ops.object.select_all(action='DESELECT')
for ob in made: ob.select_set(True)
bpy.context.view_layer.objects.active = made[0]
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True); bpy.ops.object.join(); ob = bpy.context.object; ob.rotation_euler = (0, 0, math.pi / 2); bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
ob.name = ob.data.name = 'SM_Spiegel'
bpy.ops.export_scene.fbx(filepath=sys.argv[-1], use_selection=True, object_types={'MESH'}, bake_anim=False, path_mode='STRIP')
print('mirror', len(ob.data.polygons), [round(v, 3) for v in ob.dimensions])
