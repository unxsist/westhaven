# Where his hands close round the rim of every wheel: Blender --background --python Tools/Mods/greep.py -- [Id ...]; writes Tools/Grips.json, which GenerateSeats.py reads.
# At ten to two (57 degrees from the top) it cuts the rim: how far its middle is from the hub, and how far in front of it (along the axis). The rim in
# cabin.json is the outer edge, and many a wheel is not round: his fists hung beside it.
import bpy, sys, json, math, pathlib
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
R = pathlib.Path(__file__).resolve().parents[2]; only = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
out = json.loads((R / 'Tools/Grips.json').read_text()) if (R / 'Tools/Grips.json').exists() else {}
for f in sorted((R / 'Art/Cabin').glob('*/cabin.json')):
    j = json.loads(f.read_text()); i = j['id']; h = j.get('helm'); m = f.parent / ('SM_%s_Helm.fbx' % i)
    if (only and i not in only) or not h or not m.exists() or not .1 < h.get('rim', 0) < .36: continue
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=str(m), use_anim=False); P = []; T = []
    for o in [o for o in bpy.context.scene.objects if o.type == 'MESH']:
        n = len(P); P += [tuple((v.x, -v.y, v.z)) for v in (o.matrix_world @ w.co for w in o.data.vertices)]; T += [tuple(n + k for k in p.vertices) for p in o.data.polygons]
    t = BVHTree.FromPolygons(P, T); a = Vector((h['axis'][0], -h['axis'][1], h['axis'][2])).normalized(); up = (Vector((0, 0, 1)) - a * a.z).normalized(); right = -up.cross(a)
    if right.y < 0: right = -right
    rim = h['rim']; got = []
    for side in (-1, 1):
        for turn in (50, 57, 64):
            d = right * side * math.sin(math.radians(turn)) + up * math.cos(math.radians(turn)); best = None
            for lie in np.arange(-.06, .0601, .006):            # the ring may lie before or behind the hub
                c = a * (h.get('plane', 0) + float(lie)); o = t.ray_cast(c + d * rim * 1.4, -d, rim * .9)
                if o[0] is None: continue
                far = (o[0] - c).dot(d); n = t.ray_cast(c + d * (far - .062), d, .06); near = (n[0] - c).dot(d) if n[0] is not None else None
                if best is None or far > best[0]: best = (far, near)
            if best is None: continue
            far, near = best; thick = far - near if near is not None and .016 < far - near < .05 else .032; mid = far - thick / 2
            # front and back of the rim there
            q = d * mid + a * h.get('plane', 0); f1 = t.ray_cast(q + a * .12, -a, .24); f2 = t.ray_cast(q - a * .12, a, .24)
            lies = h.get('plane', 0)
            if f1[0] is not None and f2[0] is not None: x, y = f1[0].dot(a), f2[0].dot(a); lies = (x + y) / 2 if 0 < x - y < .07 else x - .016
            got.append((mid, lies, thick))
    if not got: print('GRIP', i, 'nothing there'); continue
    g = np.median(np.array(got), 0); out[i] = {'r': round(float(g[0]), 4), 'plane': round(float(g[1]), 4), 'thick': round(float(g[2]), 4)}
    print('GRIP %-14s rim %.3f, he holds it at %.3f, %.3f before the hub (ring %.3f), %.3f thick' % (i, rim, g[0], g[1], h.get('plane', 0), g[2]), flush=True)
(R / 'Tools/Grips.json').write_text('{\n' + ',\n'.join('  "%s": %s' % (k, json.dumps(v)) for k, v in sorted(out.items())) + '\n}\n')
