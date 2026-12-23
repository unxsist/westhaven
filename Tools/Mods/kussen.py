# The pillow that comes out of the steering wheel after a hard bump, with a face (own design). Blender --python: writes SM_Botskussen.fbx, 1 m in radius.
# It looks along +Z, +Y is up. IslandSeatShow.cpp makes it as big as the wheel of the ride.
import bpy, math, sys
from mathutils import Vector
bpy.ops.wm.read_factory_settings(use_empty=True)
MATS = {}; made = []
def put(ob, m, smooth=True):
    if m not in MATS: MATS[m] = bpy.data.materials.new(m)
    ob.data.materials.clear(); ob.data.materials.append(MATS[m])
    for p in ob.data.polygons: p.use_smooth = smooth
    made.append(ob); return ob
CLOTH, SEAM, INK, CHEEK, SHINE = 'C_F7D54A_doek_r88', 'C_E9A81F_naad_r80', 'C_2B1D12_inkt_r60', 'C_FF8A66_wang_r80', 'C_FFFFFF_wit_r40'
FLAT = .46
def high(x, y):                                                      # how far the cloth stands out there
    r = min(1., math.hypot(x, y)); a = math.atan2(y, x)
    return FLAT * (1 - r ** 2.6) ** .62 * (1 + .035 * math.cos(9 * a) * r ** 3)
bpy.ops.mesh.primitive_uv_sphere_add(segments=72, ring_count=36, radius=1.); ob = bpy.context.object
for v in ob.data.vertices:
    r = math.hypot(v.co.x, v.co.y); a = math.atan2(v.co.y, v.co.x); side = 1 if v.co.z >= 0 else -.42
    rr = min(1., r) * (1 + .018 * math.cos(9 * a) * r ** 6); v.co = Vector((rr * math.cos(a), rr * math.sin(a), side * high(rr * math.cos(a), rr * math.sin(a)) if r < .9999 else 0.))
put(ob, CLOTH)
bpy.ops.mesh.primitive_torus_add(major_radius=1.0, minor_radius=.022, major_segments=72, minor_segments=8); put(bpy.context.object, SEAM)
def patch(cx, cy, w, h, m, turn=0., lift=.012, bend=None):           # a piece of felt that follows the cloth
    vs, fs = [], []; N, R = 40, 8
    for j in range(R + 1):
        for i in range(N):
            t = 2 * math.pi * i / N; x, y = w * j / R * math.cos(t), h * j / R * math.sin(t)
            X = cx + x * math.cos(turn) - y * math.sin(turn); Y = cy + x * math.sin(turn) + y * math.cos(turn)
            vs.append((X, Y, high(X, Y) + lift * (1 - (j / R) ** 6)))
    for j in range(R):
        for i in range(N): k = (i + 1) % N; fs.append((j * N + i, (j + 1) * N + i, (j + 1) * N + k, j * N + k))
    me = bpy.data.meshes.new('p'); me.from_pydata(vs, [], fs); me.update(); o = bpy.data.objects.new('p', me); bpy.context.collection.objects.link(o); return put(o, m)
for s in (-1, 1):
    patch(s * .31, .24, .115, .165, INK); patch(s * .31 + .035, .30, .035, .05, SHINE, lift=.022); patch(s * .60, -.10, .13, .095, CHEEK, lift=.010)
# the mouth: a broad laugh, open
vs, fs = [], []; N = 36
for i in range(N + 1):
    x = -.40 + .80 * i / N; k = 1 - (x / .40) ** 2; top = -.16 - .10 * k; low = top - .27 * max(0., k) ** .7
    for q in range(7): y = top + (low - top) * q / 6; vs.append((x, y, high(x, y) + .013))
for i in range(N):
    for q in range(6): a = i * 7 + q; fs.append((a, a + 1, a + 8, a + 7))
me = bpy.data.meshes.new('m'); me.from_pydata(vs, [], fs); me.update(); o = bpy.data.objects.new('m', me); bpy.context.collection.objects.link(o); put(o, INK)
patch(0, -.455, .17, .055, 'C_F0564A_tong_r60', lift=.022)
bpy.ops.object.select_all(action='DESELECT')
for ob in made: ob.select_set(True)
bpy.context.view_layer.objects.active = made[0]
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True); bpy.ops.object.join(); ob = bpy.context.object
bpy.context.scene.cursor.location = (0, 0, 0); bpy.ops.object.origin_set(type='ORIGIN_CURSOR'); ob.name = ob.data.name = 'SM_Botskussen'
import bmesh
bm = bmesh.new(); bm.from_mesh(ob.data)
for f in bm.faces:                                                   # everything that is drawn on it looks at him
    if f.material_index not in (0, 1) and f.normal.z < 0: f.normal_flip()
bm.to_mesh(ob.data); bm.free()
into = sys.argv[-1]; out = into + '/SM_Botskussen.fbx' if '--foto' in sys.argv else into
bpy.ops.export_scene.fbx(filepath=out, use_selection=True, object_types={'MESH'}, bake_anim=False, path_mode='STRIP')
print('pillow', len(ob.data.polygons), [round(v, 2) for v in ob.dimensions])
