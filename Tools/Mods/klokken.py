"""Does the glass with our dials lie in the dashboard, or does it stick out? Seen from his eye: X covered by the model, . nothing within 12 cm behind it.
blender -b -P Tools/Mods/klokken.py -- <part> <parts> [Id ...]   reads IslandCabins.inl (frame of the game) and Art/Cabin/<Id>/SM_<Id>_In.fbx; writes werk/klokken-<part>.json: how much smaller and lower it has to be"""
import bpy, json, re, sys, math
from pathlib import Path
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
R = Path(__file__).resolve().parents[2]; part, parts = [int(x) for x in sys.argv[sys.argv.index('--') + 1:][:2]]
scales = json.loads((R / 'Tools/ModScales.json').read_text()); out = {}; n = -1
for l in open(R / 'Source/Eiland/IslandCabins.inl'):
    m = re.match(r'\s*\{"([^"]+)",Room::(Car|Truck|Plane|Heli|Boat),\{([^}]*)\},\{[^}]*\},\{[^}]*\},[-\d.]+,[-\d.]+,\{\{([^}]*)\},\{([^}]*)\},([\d.]+),([\d.]+)\}', l)
    if not m or float(m[6]) < .02: continue
    n += 1
    if n % parts != part: continue
    if len(sys.argv[sys.argv.index('--') + 1:]) > 2 and m[1] not in sys.argv: continue
    i = m[1]; f = R / 'Art/Cabin' / i / ('SM_%s_In.fbx' % i)
    if not f.exists(): continue
    k = float(scales.get(i, 1.)); eye, mid, no = [np.array([float(x) for x in m[q].split(',')]) for q in (3, 4, 5)]; wide = float(m[6])
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=str(f), use_anim=False, use_custom_normals=False)
    ob = [o for o in bpy.context.scene.objects if o.type == 'MESH'][0]; me = ob.data; c = len(me.vertices); co = np.empty(c * 3); me.vertices.foreach_get('co', co); M = np.array(ob.matrix_world); co = (co.reshape(-1, 3) @ M[:3, :3].T + M[:3, 3]) * k; co[:, 1] *= -1
    bvh = BVHTree.FromPolygons(co.tolist(), [tuple(p.vertices) for p in me.polygons]); no = no / np.linalg.norm(no); r = np.array([0, 1., 0]) - no * no[1]; r /= np.linalg.norm(r); up = np.cross(r, no) * -1; up = up if up[2] > 0 else -up
    # The wheel, straight: what lies behind its rim he does not see either.
    hm = f.parent / ('SM_%s_Helm.fbx' % i); hq = re.match(r'\s*\{"[^"]+",Room::\w+,\{[^}]*\},\{([^}]*)\}', l); rimmed = None
    if hm.exists():
        bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=str(hm), use_anim=False, use_custom_normals=False); V = []; F = []; hub = np.array([float(x) for x in hq[1].split(',')])
        for o in [o for o in bpy.context.scene.objects if o.type == 'MESH']:
            n0 = len(V); W = np.array(o.matrix_world); q = np.array([v.co for v in o.data.vertices]); q = (q @ W[:3, :3].T + W[:3, 3]) * k; q[:, 1] *= -1; V += (q + hub).tolist(); F += [tuple(n0 + e for e in p.vertices) for p in o.data.polygons]
        rimmed = BVHTree.FromPolygons(V, F)
    def rim(size, drop):
        if rimmed is None: return 0.
        c = 0
        for v in np.linspace(.2, -.2, 5):
            for u in np.linspace(-.48, .48, 9):
                d = mid + no * .012 + r * u * wide * size + up * (v * wide * size - drop) - eye; far = np.linalg.norm(d); h = rimmed.ray_cast(Vector(eye), Vector(d / far), 4); c += h[0] is not None and h[3] < far
        return c / 45
    def look(size, drop):
        t = []
        for v in np.linspace(.21, -.21, 7):
            row = ''
            for u in np.linspace(-.5, .5, 13):
                p = mid + no * .012 + r * u * wide * size + up * (v * wide * size - drop); d = p - eye; far = np.linalg.norm(d); h = bvh.ray_cast(Vector(eye), Vector(d / far), 4)
                row += '.' if h[0] is None or h[3] > far + .12 else 'X' if h[3] < far - .004 else 'o'
            t.append(row)
        s = ''.join(t); return t, s.count('.') / len(s), s.count('X') / len(s)
    t, free, hid = look(1., 0.); best = (1., 0.)
    behind = rim(1., 0.)
    if free > .03 or hid > .2 or behind > .25:
        rank = []
        for size in (1., .92, .84, .76, .68):
            for drop in (-.03, -.015, 0., .015, .03, .045, .06):
                _, a, b = look(size, drop); rank.append((a * 3 + b + rim(size, drop) * .8 + (1. - size) * .8 + abs(drop) * .5, size, drop, a, b))
        best = min(rank)[1:3]; a, b = min(rank)[3:]
    else: a, b = free, hid
    out[i] = {'size': best[0], 'drop': best[1]}
    if b > .35 or rim(*best) > .55:      # behind the rim whatever we do: then a housing of its own on top of the dashboard: he sees all of it, it stands on something, and never higher than 7 degrees under his eye
        rank = []; home = mid; flat = np.array([eye[0] - mid[0], eye[1] - mid[1], 0.]); flat /= np.linalg.norm(flat)
        for near, aside in [(n, a) for a in (0., .12, .2, .28) for n in np.arange(0., .25, .04)]:
            for lift in np.arange(-.02, .16, .01):
                mid = home + flat * near + np.array([0, -math.copysign(aside, eye[1]) if abs(eye[1]) > .05 else aside, 0.]); top = mid + up * (lift + .17 * wide); far = top - eye; low = mid + up * (lift - .17 * wide) - eye
                if math.degrees(math.atan2(-far[2], math.hypot(far[0], far[1]))) < 7: break
                if math.degrees(math.atan2(-low[2], abs(low[0]))) > 30: continue      # below the picture
                t2, a2, b2 = look(.8, -lift); foot = mid + up * (lift - .17 * wide) - no * .03; h = bvh.ray_cast(Vector(foot + np.array([0, 0, .05])), Vector((0, 0, -1)), 1.); gap = max(0., h[3] - .05) if h[0] is not None else .4
                rank.append((b2 * 2 + rim(.8, -lift) * 2 + gap * 3 + near * .5 + aside * .6 + max(0., lift) * .5, [float(x) for x in (mid - home)[:2]], float(lift), a2, b2, gap, t2, rim(.8, -lift)))
        mid = home; _, near, lift, a2, b2, gap, t2, r2 = min(rank, key=lambda q: q[0]); print('   own housing: near %s lift %.2f gap %.3f' % (near, lift, gap))
        if b2 + r2 < b + rim(*best) - .15: best, a, b, t = (.8, -round(lift, 3)), a2, b2, t2; out[i] = {'size': .8, 'drop': best[1], 'near': [round(x, 4) for x in near], 'pod': 1}
    print('DIALS %-13s behind the rim %.2f, now %.2f  wide %.2f  free %.2f hidden %.2f  -> size %.2f drop %+.3f free %.2f hidden %.2f   %s' % (i, behind, rim(*best), wide, free, hid, *best, a, b, ' '.join(t)), flush=True)
    (R / ('werk/klokken-%d.json' % part)).write_text(json.dumps(out, indent=1))
