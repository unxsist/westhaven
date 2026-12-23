"""The inside of a converted vehicle, for the view from the seat. Runs inside build_vehicle.py (option cabin) and shares its names.

Writes  SM_<Id>_In.fbx    the whole body as it is modelled, without its steering wheel: whatever the driver can see at full detail, the rest thinned
        SM_<Id>_Helm.fbx  the steering wheel (or handlebars), about its hub, straight
        cabin.json        where his eye, the wheel, the dials, the mirror and the windscreen are (metres, frame of the builder: +Y is left)
        eye*.png          what he sees
"""
import bmesh

def arrays(ob):
    me = ob.data
    co = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get('co', co); co = co.reshape(-1, 3).astype(np.float64)
    idx = np.empty(len(me.polygons) * 3, np.int32); me.polygons.foreach_get('vertices', idx); idx = idx.reshape(-1, 3)
    return co, idx

def keep(ob, mask):
    bm = bmesh.new(); bm.from_mesh(ob.data); bm.faces.ensure_lookup_table()
    bmesh.ops.delete(bm, geom=[f for f, k in zip(bm.faces, mask) if not k], context='FACES')
    bm.to_mesh(ob.data); bm.free(); ob.data.update()

def shade_front(ob):
    """Shading normals to the side a face is drawn from (the same repair as fix_shading_normals, which is made later on in the builder)."""
    me = ob.data
    if not len(me.polygons): return
    co, idx = arrays(ob)
    fn = np.cross(co[idx[:, 1]] - co[idx[:, 0]], co[idx[:, 2]] - co[idx[:, 0]]); fn /= np.maximum(np.linalg.norm(fn, axis=1, keepdims=True), 1e-20)
    cn = np.empty(len(me.loops) * 3, np.float32); me.corner_normals.foreach_get('vector', cn); cn = cn.reshape(-1, 3)
    ls = np.empty(len(me.polygons), np.int32); me.polygons.foreach_get('loop_start', ls)
    face = np.empty(len(me.loops), np.int64)
    for k in range(3): face[ls + k] = np.arange(len(ls))
    wrong = (cn * fn[face]).sum(1) < -0.2
    if not wrong.any(): return
    cn[wrong] *= -1
    le = np.empty(len(me.loops), np.int32); me.loops.foreach_get('edge_index', le)
    sharp = np.zeros(len(me.edges), bool); me.edges.foreach_get('use_edge_sharp', sharp)
    sharp[le[(ls[np.unique(face[wrong])][:, None] + np.arange(3)).ravel()]] = True
    me.edges.foreach_set('use_edge_sharp', sharp)
    me.normals_split_custom_set(cn.tolist())

CAB = {'id': ID, 'class': CLS}
body = OBJ['body']
att = np.zeros(len(body.data.polygons), np.int32); body.data.attributes['door'].data.foreach_get('value', att)
SPOTS = {b['name']: bone_pos(i) - origin for i, b in enumerate(BONES)}
CAB['bones'] = {k: r for k, r in ((k, [round(float(x), 4) for x in v]) for k, v in SPOTS.items())
                if re.match(r'^(seat|steer|handle|wind|dash|dial|mirror|interior|misc_[a-z]$|wiper|stick|joystick|control|bonnet|boot|headlight|indicator|siren|turret)', k)}

# ---- the wheel
helm = None
if (att == 4).sum() > 40:
    helm = body.copy(); helm.data = body.data.copy(); SCENE.collection.objects.link(helm); helm.name = 'SM_%s_Helm' % ID; helm.data.name = helm.name
    keep(helm, att == 4)
    bone = next((SPOTS[b] for b in ('steeringwheel', 'handlebars') if b in SPOTS), None)
    co, idx = arrays(helm)
    used = np.unique(idx); co = co[used]
    # The rim is what lies furthest from the middle; the axis is the direction in which that ring is flat.
    a, b, c = arrays(helm)[0][idx[:, 0]], arrays(helm)[0][idx[:, 1]], arrays(helm)[0][idx[:, 2]]
    area = np.linalg.norm(np.cross(b - a, c - a), axis=1); cen = (a + b + c) / 3
    mid = (cen * area[:, None]).sum(0) / area.sum()
    for _ in range(4):
        d = cen - mid; far = np.linalg.norm(d, axis=1); ring = far > np.percentile(far, 55)
        q = cen[ring]; w = area[ring][:, None]; m = (q * w).sum(0) / w.sum()
        ev, evec = np.linalg.eigh(((q - m) * w).T @ (q - m)); axis = evec[:, 0]; mid = m
    if axis[0] > 0: axis = -axis                                     # out of the wheel, towards him who drives
    hub = bone if bone is not None else mid
    off = co - mid; flat = off - np.outer(off @ axis, axis); radius = float(np.percentile(np.linalg.norm(flat, axis=1), 99))
    CAB['helm'] = {'hub': [round(float(x), 4) for x in hub], 'mid': [round(float(x), 4) for x in mid], 'axis': [round(float(x), 4) for x in axis], 'radius': round(radius, 4), 'tris': int((att == 4).sum())}
    # Where his hands go when it is no round wheel: the two ends of a yoke or handlebars, or the top of a stick.
    tall = co[:, 2].max() - co[:, 2].min(); high = co if CLS == 'bike' or ID in ('Quad', 'Waverunner', 'Crossmotor') else co[co[:, 2] > co[:, 2].max() - max(.07, .22 * tall)]
    ends = [high[high[:, 1] > high[:, 1].max() - .06].mean(0), high[high[:, 1] < high[:, 1].min() + .06].mean(0)] if np.ptp(high[:, 1]) > .16 else [high.mean(0)]
    CAB['helm']['grips'] = [[round(float(x), 4) for x in e] for e in ends]
    helm.data.transform(Matrix.Translation(-Vector([float(x) for x in hub])))
    keep(body, att != 4)
log('cabin helm', CAB.get('helm'))

# ---- his eye
seat = next((SPOTS[k] for k in ('seat_dside_f', 'seat_f', 'seat_pside_f') if k in SPOTS), None)
if OPT.get('eye'): eye = np.array(OPT['eye'], float)
elif seat is not None: eye = np.array(seat) + np.array([0.06, 0, 0.60])
else: eye = np.array([0.3, 0.36, 1.1])
co, idx = arrays(body)
solid = [m for m in range(len(body.data.materials))]
bvh = BVHTree.FromPolygons(co.tolist(), idx.tolist(), all_triangles=True, epsilon=0.0)
def ray(o, d, far=60.0):
    h = bvh.ray_cast(Vector([float(x) for x in o]), Vector([float(x) for x in d]).normalized(), far)
    return h[3] if h[0] is not None else far
if not OPT.get('eye') and CLS in ('car', 'truck', 'heli', 'plane', 'boat'):
    # Up until he sees the road over his dashboard, and down again until there is air between his crown and the roof.
    for _ in range(12):
        if min(ray(eye, (math.cos(math.radians(e)), y, math.sin(math.radians(e))), 3.0) for e in (-7, -5) for y in (-0.05, 0, 0.05)) >= 3.0: break
        if ray(eye, (0, 0, 1), 2.0) < 0.17: break
        eye = eye + np.array([0, 0, 0.02])
    head = ray(eye, (0, 0, 1), 2.0)
    if head < 0.13: eye[2] -= 0.13 - head
CAB['eye'] = [round(float(x), 4) for x in eye]
CAB['room'] = {k: round(ray(eye, d, 9.0), 3) for k, d in {'up': (0, 0, 1), 'left': (0, 1, 0), 'right': (0, -1, 0), 'back': (-1, 0, 0), 'ahead': (1, 0, 0), 'down8': (1, 0, -.14), 'down20': (1, 0, -.36), 'down30': (1, 0, -.58)}.items()}
log('cabin eye', CAB['eye'], CAB['room'])

# ---- the dials: whatever the game itself draws them on
me = body.data; mi = np.empty(len(me.polygons), np.int32); me.polygons.foreach_get('material_index', mi)
names = [m.name if m else '' for m in me.materials]
a, b, c = co[idx[:, 0]], co[idx[:, 1]], co[idx[:, 2]]
nn = np.cross(b - a, c - a); ar = np.linalg.norm(nn, axis=1) / 2; nn = nn / np.maximum(2 * ar, 1e-12)[:, None]; ce = (a + b + c) / 3
CAB['slots'] = {}
for k, n in enumerate(names):
    f = mi == k
    if not f.any(): continue
    near = f & (np.linalg.norm(ce - eye, axis=1) < 1.6)
    if near.any(): CAB['slots'][n] = [int(near.sum()), round(float(ar[near].sum()), 4)]
def patch(rx):
    out = []
    for k, n in enumerate(names):
        if not re.search(rx, n, re.I): continue
        f = (mi == k) & (np.linalg.norm(ce - eye, axis=1) < 1.5) & (ce[:, 0] > eye[0]) & (((eye - ce) * nn).sum(1) > 0)
        if f.sum() < 2: continue
        w = ar[f]; m = (ce[f] * w[:, None]).sum(0) / w.sum(); no = (nn[f] * w[:, None]).sum(0); no /= np.linalg.norm(no)
        pts = co[np.unique(idx[f])]; right = np.cross([0, 0, 1.0], no); right /= max(1e-9, np.linalg.norm(right)); right = -right; up = np.cross(no, right) * -1
        if up[2] < 0: up = -up
        u = (pts - m) @ right; v = (pts - m) @ up
        out.append({'slot': n, 'mid': [round(float(x), 4) for x in m], 'normal': [round(float(x), 3) for x in no], 'u': [round(float(u.min()), 3), round(float(u.max()), 3)], 'v': [round(float(v.min()), 3), round(float(v.max()), 3)], 'tris': int(f.sum())})
    return out
CAB['dials'] = patch(r'dial|gauge|speedo|instr|tacho|cluster')
CAB['mirrors'] = patch(r'mirror|spiegel')
log('cabin dials', json.dumps(CAB['dials']))

# ---- where our own dials go: on whatever he looks at through the upper half of his wheel
def hit(o, d, far=3.0):
    h = bvh.ray_cast(Vector([float(x) for x in o]), Vector([float(x) for x in d]).normalized(), far)
    return None if h[0] is None else (np.array(h[0]), np.array(h[1]), h[3], int(mi[h[2]]))
def fit(points):
    m = points.mean(0); ev, evec = np.linalg.eigh((points - m).T @ (points - m)); n = evec[:, 0]
    return m, (n if n @ (eye - m) > 0 else -n)
low, high_ = (16, 34) if CLS in ('car', 'truck') else (16, 42)
got = []
for e in range(low, high_, 2):
    row = []
    for y in (-.10, -.05, 0, .05, .10):
        q = np.array([1, y, -math.tan(math.radians(e))]); q /= np.linalg.norm(q); h = hit(eye, q, 1.25)
        if h is not None and h[2] > .3 and h[1] @ q < -.55: row.append((h[2], h[0], h[1]))
    if len(row) >= 3: got.append((e, float(np.median([r[0] for r in row])), row))
if got:
    # The dials lie deepest: past the hood over them and before the column below them.
    want = max(got, key=lambda g: g[1] - .012 * g[0]); rows = [r for g in got if abs(g[0] - want[0]) <= 4 for r in g[2] if abs(r[0] - want[1]) < .06]
    P = np.array([r[1] for r in rows]); n = np.array([r[2] for r in rows]).mean(0); n /= np.linalg.norm(n)
    CAB['cluster'] = {'mid': [round(float(x), 4) for x in P.mean(0)], 'normal': [round(float(x), 3) for x in n], 'near': round(float(min(np.linalg.norm(P - eye, axis=1))), 3), 'far': round(want[1], 3), 'down': want[0], 'hits': len(P)}
if 'helm' in CAB:
    H = CAB['helm']; hc, hi = arrays(helm); ax = np.array(H['axis']); hc = hc[np.unique(hi)]; fl = hc - np.outer(hc @ ax, ax); r = np.linalg.norm(fl, axis=1)
    top = np.sort(r)[::-1]; H['rim'] = round(float(np.percentile(r, 97)), 4); H['rims'] = [round(float(np.percentile(r, q)), 3) for q in (50, 75, 90, 99)]; ring = r > np.percentile(r, 80); H['plane'] = round(float((hc[ring] @ ax).mean()), 4)
    log('cabin rim', H['rim'], H['rims'], H['plane'])
log('cabin cluster', CAB.get('cluster'))
# ---- the windscreen: a plane through what glass he sees ahead
if 'glass' in OBJ:
    gc, gi = arrays(OBJ['glass'])
    gb = BVHTree.FromPolygons(gc.tolist(), gi.tolist(), all_triangles=True, epsilon=0.0); P = []
    for yaw in range(-64, 41, 4):
        for up in range(-22, 34, 3):
            d = Vector((math.cos(math.radians(yaw)), math.sin(math.radians(yaw)), math.tan(math.radians(up)))).normalized()
            h = gb.ray_cast(Vector([float(x) for x in eye]), d, 3.5)
            if h[0] is None or h[0][0] < eye[0] + .12 or abs(h[1][0]) < .16 or abs(h[1][1]) > .62: continue
            b2 = hit(eye, d, h[3])
            if b2 is not None and b2[2] < h[3] - .02: continue
            P.append(list(h[0]))
    P = np.array(P)
    if len(P) > 20:
        m, n = fit(P); up = np.array([0, 0, 1.0]) - n * n[2]; up /= np.linalg.norm(up); right = np.cross(up, n)
        if right[1] > 0: right = -right
        v = (P - m) @ up; w = (P - m) @ right
        CAB['screen'] = {'mid': [round(float(x), 4) for x in m], 'normal': [round(float(x), 3) for x in n], 'up': [round(float(x), 3) for x in up], 'low': round(float(np.percentile(v, 2)), 3), 'high': round(float(np.percentile(v, 98)), 3), 'left': round(float(np.percentile(w, 2)), 3), 'right': round(float(np.percentile(w, 98)), 3), 'hits': len(P)}
log('cabin screen', CAB.get('screen'))
# ---- where something can dangle: from the mirror in the middle, or from the edge of the roof over the windscreen
best = None
for x in np.arange(.2, .75, .03):
    for y in (0., .04, -.04, eye[1] * .35):
        o = np.array([eye[0] + x, y, eye[2] - .06]); h = hit(o, (0, 0, 1), .5)
        if h is None or h[2] < .05: continue
        if hit(o, (0, 0, -1), .10) is not None or hit(o, (1, 0, 0), .06) is not None: continue
        score = h[2] + abs(x - .42) * .4 + abs(y) * .5
        if best is None or score < best[0]: best = (score, h[0])
if best is not None: CAB['hang'] = [round(float(x), 4) for x in best[1]]
log('cabin hang', CAB.get('hang'))
if OPT.get('probe'):
    CAB['parts'] = {}
    json.dump(CAB, open(os.path.join(OUT, 'probe.json'), 'w', encoding='utf-8'), indent=1)
    log('done cabin', ID); sys.stdout.flush(); os._exit(0)

# ---- what he can see: from his eye and from where he may lean to
t = time.time()
eyes = [eye + np.array(o) for o in ((0, 0, 0), (0.06, 0, 0.05), (0.05, 0.08, -0.05), (0.05, -0.08, 0), (-0.05, 0, 0.05))]
seen = np.zeros(len(idx), bool); cast = bvh.ray_cast
half = np.minimum(np.linalg.norm(b - a, axis=1), 1.0)
for e in eyes:
    ev = Vector([float(x) for x in e]); d = ce - e; dist = np.linalg.norm(d, axis=1)
    facing = ((-d) * nn).sum(1) > 0
    for i in np.nonzero(~seen & facing)[0]:
        # three points of the face: one that is free is enough. Backs do not hide, the game does not draw them.
        for p in (ce[i], a[i] * .8 + ce[i] * .2, b[i] * .8 + ce[i] * .2, c[i] * .8 + ce[i] * .2):
            v = Vector([float(x) for x in p]) - ev; far = v.length; v.normalize(); o = ev.copy(); left = far - 0.0015; ok = True
            for _ in range(8):
                h = cast(o, v, left)
                if h[0] is None: break
                if h[2] == i: break
                if h[1].dot(v) < 0: ok = False; break
                o = h[0] + v * 0.0003; left -= h[3] + 0.0003
                if left <= 0: break
            if ok: seen[i] = True; break
log('cabin sees %d of %d faces, %.1fs' % (seen.sum(), len(seen), time.time() - t))
# whatever touches what he sees stays whole too, or the seam would show
vs = np.zeros(len(co), bool); vs[np.unique(idx[seen])] = True
key = np.round(co, 4); _, inv = np.unique(key, axis=0, return_inverse=True); inv = inv.ravel(); grp = np.zeros(inv.max() + 1, bool); np.logical_or.at(grp, inv, vs); vs = grp[inv]
near = seen | vs[idx].any(1)
other = body.copy(); other.data = body.data.copy(); SCENE.collection.objects.link(other); other.name = 'other'
keep(other, ~near); keep(body, near)
CAB['tris'] = {'seen': int(near.sum()), 'rest': int((~near).sum())}
target = int(OPT.get('rest_tris', 45000))
shade_front(body); shade_front(other)
if len(other.data.polygons) > target:
    activate(other); mod = other.modifiers.new('d', 'DECIMATE'); mod.ratio = target / len(other.data.polygons); mod.use_collapse_triangulate = True
    bpy.ops.object.modifier_apply(modifier=mod.name)
if len(body.data.polygons) > int(OPT.get('seen_tris', 420000)):
    activate(body); mod = body.modifiers.new('d', 'DECIMATE'); mod.ratio = int(OPT.get('seen_tris', 420000)) / len(body.data.polygons); mod.use_collapse_triangulate = True
    bpy.ops.object.modifier_apply(modifier=mod.name)
activate(body); other.select_set(True); bpy.ops.object.join(); body = bpy.context.view_layer.objects.active
CAB['tris']['out'] = len(body.data.polygons)
if helm is not None: shade_front(helm)
def write(ob, suffix):
    ob.name = 'SM_%s%s' % (ID, suffix); ob.data.name = ob.name
    clean_slots(ob); activate(ob)
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, ob.name + '.fbx'), use_selection=True, object_types={'MESH'}, bake_anim=False, path_mode='STRIP')
write(body, '_In')
if helm is not None: write(helm, '_Helm')
CAB['parts'] = {s: {'kind': SLOTS[s]['kind'], 'tex': SLOTS[s]['tex'].name if SLOTS[s].get('tex') is not None else None, 'color': SLOTS[s].get('color')} for ob in (body, helm) if ob is not None for s in [m.name for m in ob.data.materials if m]}
json.dump(CAB, open(os.path.join(OUT, 'cabin.json'), 'w', encoding='utf-8'), indent=1)

# ---- pictures of it
if not OPT.get('no_preview'):
    OBJ['body'] = body
    if helm is not None: helm.location = Vector(CAB['helm']['hub'])
    for ob in list(SCENE.objects):
        if ob.name.startswith('SM_%s_Glass' % ID): ob.hide_render = True
        elif ob not in (body, helm) and ob.type == 'MESH': ob.hide_render = True
    src = open(os.path.abspath(__file__), encoding='utf-8').read()
    exec(compile(src[src.index('def preview_material(slot):'):src.index('def instance(key, name, loc')], 'preview', 'exec'), globals())
    MANIFEST_MATS = []
    for s, info in SLOTS.items():
        if s not in CAB['parts']: continue
        e = {'slot': s, 'texture': None}; tex = info.get('tex')
        if tex is not None:
            f = 'pv_' + safe(tex.name) + '.png'; write_px = shrink(tex.px, 1024); png_write(os.path.join(OUT, f), write_px if info['kind'] == 'masked' else np.ascontiguousarray(write_px[..., :3])); e['texture'] = f
        MANIFEST_MATS.append(e)
    for s in CAB['parts']:
        try: preview_material(s)
        except Exception as e: log('preview material failed', s, e)
    SCENE.render.engine = 'CYCLES'; cy = SCENE.cycles; cy.samples = 20; cy.use_denoising = True; cy.device = 'CPU'; cy.transparent_max_bounces = 32
    SCENE.view_settings.view_transform = 'Standard'
    world = bpy.data.worlds.new('w'); SCENE.world = world; world.use_nodes = True
    bg = next(n for n in world.node_tree.nodes if n.type == 'BACKGROUND'); bg.inputs[0].default_value = (.55, .72, 1., 1); bg.inputs[1].default_value = 1.1
    bpy.ops.object.light_add(type='SUN', rotation=(math.radians(38), math.radians(-30), 0)); bpy.context.object.data.energy = 3.2
    bpy.ops.mesh.primitive_plane_add(size=900, location=(0, 0, -0.01)); fl = bpy.context.object; fm = bpy.data.materials.new('fl'); fm.use_nodes = True; fl.data.materials.append(fm)
    next(n for n in fm.node_tree.nodes if n.type == 'BSDF_PRINCIPLED').inputs['Base Color'].default_value = (.16, .19, .14, 1)
    cd = bpy.data.cameras.new('c'); cam = bpy.data.objects.new('c', cd); SCENE.collection.objects.link(cam); SCENE.camera = cam
    cd.sensor_fit = 'HORIZONTAL'; cd.clip_start = 0.02; cd.angle = math.radians(92)           # 21:9 of a lens that is 76 degrees at 16:9
    SCENE.render.resolution_x = 1290; SCENE.render.resolution_y = 540; SCENE.render.resolution_percentage = 100
    for n, (yaw, pitch) in enumerate(((0, -6), (-62, -14))):
        cam.location = Vector([float(x) for x in eye])
        d = Vector((math.cos(math.radians(yaw)) * math.cos(math.radians(pitch)), math.sin(math.radians(yaw)) * math.cos(math.radians(pitch)), math.sin(math.radians(pitch))))
        cam.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()
        SCENE.render.filepath = os.path.join(OUT, 'eye%d.png' % n); SCENE.render.image_settings.file_format = 'PNG'
        bpy.ops.render.render(write_still=True)
    for f in os.listdir(OUT):
        if f.startswith('pv_'): os.remove(os.path.join(OUT, f))
log('done cabin', ID, CAB['tris'])
