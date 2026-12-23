# The little dinosaur that dangles from the mirror (own design). Blender --python: writes SM_Poppetje.fbx. Origin at the knot of the cord, metres.
import bpy, math, sys
from mathutils import Vector
bpy.ops.wm.read_factory_settings(use_empty=True)
MATS = {}
def mat(name):
    if name not in MATS: MATS[name] = bpy.data.materials.new(name)
    return MATS[name]
made = []
def put(ob, m, smooth=True):
    ob.data.materials.clear(); ob.data.materials.append(mat(m))
    for p in ob.data.polygons: p.use_smooth = smooth
    made.append(ob); return ob
def ball(at, size, m, turn=(0, 0, 0), seg=28):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=seg, ring_count=seg // 2, location=at, rotation=turn); ob = bpy.context.object; ob.scale = size; return put(ob, m)
def rod(a, b, r, m, r2=None):
    a, b = Vector(a), Vector(b); d = b - a
    bpy.ops.mesh.primitive_cone_add(vertices=20, radius1=r, radius2=r if r2 is None else r2, depth=d.length, location=(a + b) / 2, rotation=d.to_track_quat('Z', 'Y').to_euler()); return put(bpy.context.object, m)
G, L, D, W, K, R, C = 'C_3FBF5A_groen', 'C_D9F2A0_buik', 'C_1F8A3E_stekels', 'C_FFFFFF_wit', 'C_101014_zwart', 'C_FF7A3C_wang', 'C_E8D9B0_touw'
# It looks at him: his side is -X.
rod((0, 0, 0), (0, 0, -.060), .0011, C)
bpy.ops.mesh.primitive_torus_add(major_radius=.0055, minor_radius=.0012, location=(0, 0, -.064), rotation=(math.pi / 2, 0, 0)); put(bpy.context.object, K)
ball((-.002, 0, -.088), (.024, .023, .021), G)                         # head
ball((-.021, 0, -.093), (.015, .017, .011), G)                         # snout
ball((-.028, 0, -.0955), (.0095, .0125, .0062), L)
for s in (-1, 1):
    ball((-.0165, s * .0125, -.0795), (.0070, .0070, .0082), W); ball((-.0222, s * .0125, -.0790), (.0030, .0044, .0054), K); ball((-.0245, s * .0112, -.0770), (.0011, .0014, .0016), W, seg=12)
    ball((-.0345, s * .0048, -.0895), (.0012, .0014, .0014), K, seg=12)
    ball((-.0205, s * .0165, -.0935), (.0030, .0030, .0028), R, seg=16)
    ball((-.014, s * .021, -.121), (.0085, .0058, .0062), G, (0, .5, 0)) # arms
    ball((-.010, s * .0125, -.150), (.0125, .0090, .0075), G)            # feet
    for t in (-1, 0, 1): ball((-.0215, s * .0125 + t * .0045, -.152), (.0025, .0020, .0022), W, seg=12)
ball((.002, 0, -.126), (.0215, .0225, .0265), G)                       # belly
ball((-.0075, 0, -.127), (.0160, .0165, .0210), L)
rod((.012, 0, -.138), (.046, 0, -.146), .0135, G, .0018)                # tail
for i, (x, z) in enumerate(((-.004, -.0665), (.012, -.0735), (.0215, -.087), (.0225, -.104), (.0245, -.120), (.027, -.133), (.0345, -.139))):
    a = math.radians((8, 40, 78, 86, 78, 52, 30)[i]); r = .0062 if i < 5 else .0045
    rod((x - math.sin(a) * .002, 0, z - math.cos(a) * .002), (x + math.sin(a) * .0085, 0, z + math.cos(a) * .0085), r, D, .0004)
bpy.ops.object.select_all(action='DESELECT')
for ob in made: ob.select_set(True)
bpy.context.view_layer.objects.active = made[0]
bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
bpy.ops.object.join(); ob = bpy.context.object
bpy.context.scene.cursor.location = (0, 0, 0); bpy.ops.object.origin_set(type='ORIGIN_CURSOR')
ob.name = ob.data.name = 'SM_Poppetje'
bpy.ops.export_scene.fbx(filepath=sys.argv[-1], use_selection=True, object_types={'MESH'}, bake_anim=False, path_mode='STRIP')
print('doll', len(ob.data.polygons))
