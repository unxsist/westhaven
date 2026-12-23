"""Which glass in the insides is a mirror: the one in the middle, and the two on the doors as he sees them from his seat.
blender -b -P Tools/Mods/spiegels.py [-- Id ...]  -> Tools/Mirrors.json  (frame of the builder: metres, +X ahead, +Y left)"""
import bpy, json, sys, math, time
from pathlib import Path
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
R = Path(__file__).resolve().parents[2]
want = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
out = R / 'Tools/Mirrors.json'
found = json.loads(out.read_text()) if out.exists() else {}
STEP = .5
for f in sorted((R / 'Art/Cabin').glob('*/cabin.json')):
    j = json.loads(f.read_text()); i = j['id']
    if want and i not in want: continue
    if j['class'] not in ('car', 'truck', 'bike') and i not in want: continue
    t = time.time(); bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(f.parent / ('SM_%s_In.fbx' % i)), use_anim=False, use_custom_normals=False)
    ob = [o for o in bpy.context.scene.objects if o.type == 'MESH'][0]; me = ob.data; me.calc_loop_triangles()
    n = len(me.vertices); co = np.empty(n * 3); me.vertices.foreach_get('co', co); co = co.reshape(-1, 3); M = np.array(ob.matrix_world); co = co @ M[:3, :3].T + M[:3, 3]
    T = np.empty(len(me.loop_triangles) * 3, int); me.loop_triangles.foreach_get('vertices', T); T = T.reshape(-1, 3)
    mi = np.empty(len(T), int); me.loop_triangles.foreach_get('material_index', mi); names = [m.name if m else '' for m in me.materials]
    bvh = BVHTree.FromPolygons(co.tolist(), T.tolist(), all_triangles=True)
    eye = np.array(j['eye'], float); E = Vector(eye)
    ys = np.arange(-80, 88, STEP); us = np.arange(-34, 34, STEP); P = np.full((len(ys), len(us), 3), np.nan); N = P.copy(); D = np.full(P.shape[:2], np.nan); K = np.full(P.shape[:2], -1)
    for a, y in enumerate(ys):
        for b, u in enumerate(us):
            d = Vector((math.cos(math.radians(y)) * math.cos(math.radians(u)), math.sin(math.radians(y)) * math.cos(math.radians(u)), math.sin(math.radians(u))))
            h = bvh.ray_cast(E, d, 2.6)
            if h[0] is None: continue
            P[a, b] = h[0]; N[a, b] = h[1] if h[1].dot(d) < 0 else -h[1]; D[a, b] = h[3]; K[a, b] = mi[h[2]]
    used = np.zeros(D.shape, bool); got = []
    for a in range(len(ys)):
        for b in range(len(us)):
            if used[a, b] or np.isnan(D[a, b]) or N[a, b, 0] > -.5: continue
            n0, p0 = N[a, b], P[a, b]; mine = [(a, b)]; seen = {(a, b)}; q = [(a, b)]
            while q:
                c = q.pop()
                for e in ((c[0] + 1, c[1]), (c[0] - 1, c[1]), (c[0], c[1] + 1), (c[0], c[1] - 1)):
                    if e in seen or not (0 <= e[0] < len(ys) and 0 <= e[1] < len(us)) or np.isnan(D[e]): continue
                    seen.add(e)
                    if K[e] == K[a, b] and N[e] @ N[c] > .988 and N[e] @ n0 > .955 and abs((P[e] - P[c]) @ N[c]) < .006: mine.append(e); q.append(e)
            for e in mine: used[e] = True
            if len(mine) < 24: continue
            I = tuple(np.array(mine).T); pts = P[I]; m = pts.mean(0); w, V = np.linalg.eigh((pts - m).T @ (pts - m)); no = V[:, 0]; no = no if no @ (eye - m) > 0 else -no
            right = np.cross(no, [0, 0, 1.]); right /= np.linalg.norm(right); up = np.cross(right, no); U, W = (pts - m) @ right, (pts - m) @ up        # right: as he sees it
            u0, u1, v0, v1 = np.percentile(U, .5), np.percentile(U, 99.5), np.percentile(W, .5), np.percentile(W, 99.5); wide, tall = u1 - u0, v1 - v0
            if not (.07 < wide < .42 and .03 < tall < .45): continue
            G, _, _ = np.histogram2d(U, W, bins=[max(3, int(wide / .02)), max(3, int(tall / .02))]); fill = float((G > 0).mean())
            m = m + right * (u0 + u1) / 2 + up * (v0 + v1) / 2; dist = float(np.linalg.norm(m - eye)); flat = float(np.abs((pts - m) @ no).max())
            kind = None
            if abs(m[1]) < .17 and m[2] > eye[2] - .10 and .2 < m[0] - eye[0] < 1.3 and 1.5 < wide / tall < 7 and tall < .16: kind = 'in'
            elif abs(m[1]) > .55 and m[2] < eye[2] + .75 and m[2] > eye[2] - .65 and dist < 2.4 and .4 < wide / tall < 3: kind = 'left' if m[1] > 0 else 'right'
            if kind is None or fill < .55 or no[0] > -.6: continue
            got.append({'kind': kind, 'mid': [round(float(x), 4) for x in m], 'normal': [round(float(x), 4) for x in no], 'wide': round(float(wide), 4), 'tall': round(float(tall), 4), 'fill': round(fill, 2), 'flat': round(flat, 4), 'dist': round(dist, 2),
                        'yaw': round(math.degrees(math.atan2(m[1] - eye[1], m[0] - eye[0])), 1), 'up': round(math.degrees(math.asin((m[2] - eye[2]) / dist)), 1), 'slot': names[K[a, b]], 'hits': len(mine)})
    got.sort(key=lambda g: -g['wide'] * g['tall'] * g['fill'])
    found[i] = got
    print('MIRROR %-13s %4.1f s' % (i, time.time() - t), ' | '.join('%s %.2fx%.2f fill %.2f at %+.0f,%+.0f d %.2f n %s %s' % (g['kind'], g['wide'], g['tall'], g['fill'], g['yaw'], g['up'], g['dist'], g['normal'], g['slot']) for g in got[:7]), flush=True)
    out.write_text(json.dumps(found, indent=1))
