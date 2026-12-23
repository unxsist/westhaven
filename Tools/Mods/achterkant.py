"""Insides whose frames and panels were made with one side only: from his seat he looks at the back of them, and the game does not draw that (the edge of the
Jesko's roof was torn, the window frames of the Boeing were not there). Every such face he can see from a seat gets a second side; nothing else changes.
blender -b -t 2 --factory-startup -P Tools/Mods/achterkant.py -- <Id>... [cut]   without cut it only counts. The eyes come from Source/Eiland/IslandCabins.inl"""
import bpy, json, os, re, struct, subprocess, sys, tempfile, time
import numpy as np
from pathlib import Path
R = Path(__file__).resolve().parents[2]; a = sys.argv[sys.argv.index('--') + 1:]; cut = 'cut' in a
K = json.loads((R / 'Tools/ModScales.json').read_text()); table = (R / 'Source/Eiland/IslandCabins.inl').read_text()
CLEAR = re.compile(r'glass|pane|window|vetro|windscreen')
HELP = Path(tempfile.gettempdir()) / ('achterkant-%d' % os.getpid()); subprocess.run(['c++', '-O2', '-std=c++20', '-o', str(HELP), str(Path(__file__).with_suffix('.cpp'))], check=True)
for i in [x for x in a if x != 'cut']:
    t0 = time.time(); f = R / 'Art/Cabin' / i / ('SM_%s_In.fbx' % i); k = float(K.get(i, 1.))
    e = [float(x) / k for x in re.search(r'\{"%s",Room::\w+,\{([^}]*)\}' % i, table)[1].split(',')]; e[1] = -e[1]      # the table has +Y to the right
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=str(f), use_anim=False)
    obs = [o for o in bpy.context.scene.objects if o.type == 'MESH']; assert len(obs) == 1, obs
    ob = obs[0]; me = ob.data; n = len(me.polygons); M = np.array(ob.matrix_world); me.calc_loop_triangles(); assert len(me.loop_triangles) == n
    local = np.empty(len(me.vertices) * 3); me.vertices.foreach_get('co', local); local = local.reshape(-1, 3); W = local @ M[:3, :3].T + M[:3, 3]
    T = np.empty(n * 3, np.int64); me.loops.foreach_get('vertex_index', T); T = T.reshape(-1, 3); mi = np.empty(n, np.int32); me.polygons.foreach_get('material_index', mi)
    names = [m.name for m in me.materials]; solid = np.array([not CLEAR.search(names[q].split(':')[-1].lower()) for q in mi]); who = np.flatnonzero(solid)
    p = W[T]; N = np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0]); L = np.linalg.norm(N, axis=1); N /= np.maximum(L, 1e-12)[:, None]
    _, same = np.unique(np.round(W * 1e4).astype(np.int64) @ np.array([1, 1 << 20, 1 << 40]), return_inverse=True); g = np.sort(same[T], axis=1); big = len(W) + 1
    _, trio, many = np.unique(g[:, 0] * big * big + g[:, 1] * big + g[:, 2], return_inverse=True, return_counts=True); twin = np.zeros(n, bool); more = np.flatnonzero(many[trio] > 1); sheets = {}
    for q in more: sheets.setdefault(trio[q], []).append(q)
    for x in sheets.values():
        for q in x: twin[q] = any(N[q] @ N[z] < -.9 for z in x if z != q)
    s = .06 / k; eyes = [(e[0], e[1], e[2]), (e[0] - s, e[1] - s, e[2] + s), (e[0] + s, e[1] + s, e[2] - s)]
    if abs(e[1]) * k > .12: eyes += [(x, -y, z) for x, y, z in eyes[:2]]                                                       # whoever sits beside him
    send = struct.pack('i', len(who)) + p[who].astype(np.float32).tobytes() + struct.pack('i', len(eyes)) + np.array(eyes, np.float32).tobytes()
    pick = np.zeros(n, bool); pick[who] = np.frombuffer(subprocess.run([str(HELP)], input=send, capture_output=True, check=True).stdout, np.uint8) > 0
    pick &= ~twin & (L > 1e-10); seen = int(pick.sum())
    # small faces between the picture's points: whatever hangs on them in the same material and turns its back to him as well
    sides = np.stack([np.minimum(same[T], same[np.roll(T, -1, 1)]) * big + np.maximum(same[T], same[np.roll(T, -1, 1)])], 0)[0] * 64 + (mi % 64)[:, None]
    back = ((p.mean(1) - np.array(e)) * N).sum(1) > 0
    for _ in range(3): pick |= np.isin(sides, sides[pick]).any(1) & back & ~twin & solid & (L > 1e-10)
    P = np.flatnonzero(pick); by = {}
    for q in P: by[names[mi[q]]] = by.get(names[mi[q]], 0) + 1
    print('ACHTERKANT %s %.1f s' % (i, time.time() - t0), 'eye', [round(x, 2) for x in e], n, 'faces, seen from behind', seen, 'second side for', len(P), sorted(by.items(), key=lambda x: -x[1])[:5], 'layers', [u.name for u in me.uv_layers], [c.name for c in me.color_attributes], flush=True)
    if not cut or not len(P): continue
    cn = np.empty(n * 9, np.float32); me.corner_normals.foreach_get('vector', cn); cn = cn.reshape(n, 3, 3)
    T2 = np.concatenate([T, np.arange(len(P) * 3).reshape(-1, 3) + len(local)]); V2 = np.concatenate([local, local[T[P][:, ::-1]].reshape(-1, 3)])
    new = bpy.data.meshes.new(me.name); new.from_pydata(V2.tolist(), [], T2.tolist())
    for m in me.materials: new.materials.append(m)
    new.polygons.foreach_set('material_index', np.concatenate([mi, mi[P]])); new.polygons.foreach_set('use_smooth', np.ones(len(T2), bool))
    for u in me.uv_layers:
        c = np.empty(n * 6, np.float32); u.data.foreach_get('uv', c); c = c.reshape(n, 3, 2); new.uv_layers.new(name=u.name).data.foreach_set('uv', np.concatenate([c, c[P][:, ::-1]]).ravel())
    for u in me.color_attributes:
        if u.domain != 'CORNER': continue
        c = np.empty(n * 12, np.float32); u.data.foreach_get('color', c); c = c.reshape(n, 3, 4); new.color_attributes.new(u.name, u.data_type, 'CORNER').data.foreach_set('color', np.concatenate([c, c[P][:, ::-1]]).ravel())
    new.validate(); assert len(new.polygons) == len(T2), (len(new.polygons), len(T2)); new.normals_split_custom_set(np.concatenate([cn, -cn[P][:, ::-1]]).reshape(-1, 3).tolist())
    ob.data = new; bpy.ops.object.select_all(action='DESELECT'); ob.select_set(True); bpy.context.view_layer.objects.active = ob
    out = f.with_suffix('.nieuw.fbx'); bpy.ops.export_scene.fbx(filepath=str(out), use_selection=True, object_types={'MESH'}, bake_anim=False, path_mode='STRIP')
    out.replace(f)                               # models are hard links shared with zes/ and the others: a new file takes the place, the old one stays theirs
    print('ACHTERKANT', i, 'written', len(T2), 'faces', flush=True)
HELP.unlink()
