"""An inside whose windscreen was modelled as a closed black sheet: finds that sheet from his seat and takes it out.
blender -b -P Tools/Mods/voorruit.py -- <Id> [cut]   without cut it only says what it sees"""
import bpy, json, sys, math
from pathlib import Path
import numpy as np
from collections import Counter
from mathutils import Vector
from mathutils.bvhtree import BVHTree
R = Path(__file__).resolve().parents[2]; a = sys.argv[sys.argv.index('--') + 1:]; i = a[0]
D = R / 'Art/Cabin' / i; j = json.loads((D / 'cabin.json').read_text()); f = D / ('SM_%s_In.fbx' % i)
bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=str(f), use_anim=False)
ob = [o for o in bpy.context.scene.objects if o.type == 'MESH'][0]; me = ob.data; M = np.array(ob.matrix_world)
n = len(me.vertices); co = np.empty(n * 3); me.vertices.foreach_get('co', co); co = co.reshape(-1, 3) @ M[:3, :3].T + M[:3, 3]
P = [tuple(p.vertices) for p in me.polygons]; mi = np.array([p.material_index for p in me.polygons]); names = [m.name for m in me.materials]
# loose parts, corners on the same spot count as one
key = {}; same = np.array([key.setdefault(tuple(np.round(c, 4)), len(key)) for c in co]); up = list(range(len(key)))
def root(x):
    while up[x] != x: up[x] = up[up[x]]; x = up[x]
    return x
for k, p in enumerate(P):
    r = root(same[p[0]])
    for v in p[1:]: up[root(same[v])] = r
part = np.array([root(same[p[0]]) for p in P]); eye = Vector(j['eye']); gone = set()
print('object', ob.name, [round(x, 3) for x in ob.matrix_world.to_euler()], ob.scale[:], len(P), 'faces', len(set(part)), 'parts')
# The sheet: from the faces he looks at through the windscreen on over every edge that hardly bends.
edges = {}
for k, p in enumerate(P):
    for x, y in zip(p, p[1:] + p[:1]): edges.setdefault((min(same[x], same[y]), max(same[x], same[y])), []).append(k)
N = np.array([p.normal for p in me.polygons]) @ M[:3, :3].T
bvh = BVHTree.FromPolygons(co.tolist(), P); seeds = Counter()
for yaw in range(-46, 38, 2):
    for u in range(0, 12):
        h = bvh.ray_cast(eye, Vector((math.cos(math.radians(yaw)), math.sin(math.radians(yaw)), math.tan(math.radians(u)))).normalized(), 6)
        if h[0] is not None: seeds[h[2]] += 1
main = Counter(part[k] for k in seeds for _ in range(seeds[k])).most_common(1)[0][0]
line = [k for k in seeds if part[k] == main and mi[k] == Counter(mi[q] for q in seeds if part[q] == main).most_common(1)[0][0]]; gone = set(line)
while line:
    k = line.pop(); p = P[k]
    for x, y in zip(p, p[1:] + p[:1]):
        for q in edges[(min(same[x], same[y]), max(same[x], same[y]))]:
            if q not in gone and mi[q] == mi[k] and N[q] @ N[k] > .985 and co[list(P[q])].mean(0)[0] > eye[0] - .1: gone.add(q); line.append(q)
V = co[sorted({v for k in gone for v in P[k]})]; print('sheet', len(gone), 'faces of', names[mi[next(iter(gone))]], np.round(V.min(0), 2), np.round(V.max(0), 2))
bvh = BVHTree.FromPolygons(co.tolist(), [P[k] for k in range(len(P)) if k not in gone]); left = [k for k in range(len(P)) if k not in gone]
for u in range(22, -26, -2):
    t = ''
    for yaw in range(56, -76, -2):
        h = bvh.ray_cast(eye, Vector((math.cos(math.radians(yaw)), math.sin(math.radians(yaw)), math.tan(math.radians(u)))).normalized(), 6); t += '.' if h[0] is None else names[mi[left[h[2]]]][0 if not names[mi[left[h[2]]]].startswith('Tex') else -1]
    print('%+3d %s' % (u, t))
if 'cut' in a and gone:
    import bmesh
    bm = bmesh.new(); bm.from_mesh(me); bm.faces.ensure_lookup_table(); bmesh.ops.delete(bm, geom=[bm.faces[k] for k in range(len(P)) if k in gone], context='FACES'); bm.to_mesh(me); bm.free()
    bpy.ops.object.select_all(action='DESELECT'); ob.select_set(True); bpy.context.view_layer.objects.active = ob
    f.unlink()                           # models are hard links shared with zes/ and the others: never write into one, always make a new file
    bpy.ops.export_scene.fbx(filepath=str(f), use_selection=True, object_types={'MESH'}, bake_anim=False, path_mode='STRIP'); print('cut', len(gone), 'faces,', len(me.polygons), 'faces left')
