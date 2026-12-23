"""Blender side: meshes, test materials, test renders and the FBX export."""
import bpy, math, json, sys, time
from pathlib import Path
import numpy as np
from mathutils import Vector, Matrix
import mats
from kit import Mesh, lin

ROOT = Path(__file__).resolve().parents[2]
TEX = ROOT / "Art" / "House" / "Textures"
DARK = 0.


def image(name, data=False):
    for ext in ("jpg", "png"):
        p = TEX / (name + "." + ext)
        if p.exists():
            im = bpy.data.images.load(str(p), check_existing=True)
            if data:
                im.colorspace_settings.name = "Non-Color"
            return im
    return None


def material(name, spec):
    m = bpy.data.materials.get(name)
    if m:
        return m
    m = bpy.data.materials.new(name); m.use_nodes = True
    t = m.node_tree; t.nodes.clear(); L = t.links.new

    def n(kind, **k):
        x = t.nodes.new(kind)
        for a, b in k.items():
            setattr(x, a, b)
        return x
    out = n("ShaderNodeOutputMaterial"); kind = spec["kind"]
    col = n("ShaderNodeVertexColor", layer_name="Col"); uv = n("ShaderNodeUVMap", uv_map="UVMap")

    def tex(im, size=1.):
        x = n("ShaderNodeTexImage", image=im)
        if size != 1.:
            s = n("ShaderNodeVectorMath", operation="SCALE"); s.inputs[3].default_value = 1. / size
            L(uv.outputs[0], s.inputs[0]); L(s.outputs[0], x.inputs[0])
        else:
            L(uv.outputs[0], x.inputs[0])
        return x

    def mul(a, b, f=1.):
        x = n("ShaderNodeMix", data_type="RGBA", blend_type="MULTIPLY", clamp_result=False); x.inputs[0].default_value = 1.
        L(a, x.inputs[6])
        if b is None:
            x.inputs[7].default_value = (f, f, f, 1)
        else:
            L(b, x.inputs[7])
        return x.outputs[2]

    def normal(b, tx, strength):
        nm = n("ShaderNodeNormalMap"); nm.inputs[0].default_value = strength
        sp = n("ShaderNodeSeparateColor"); cb = n("ShaderNodeCombineColor"); inv = n("ShaderNodeMath", operation="SUBTRACT"); inv.inputs[0].default_value = 1.
        L(tx.outputs[0], sp.inputs[0]); L(sp.outputs[0], cb.inputs[0]); L(sp.outputs[1], inv.inputs[1]); L(inv.outputs[0], cb.inputs[1]); L(sp.outputs[2], cb.inputs[2])
        L(cb.outputs[0], nm.inputs[1]); L(nm.outputs[0], b.inputs["Normal"])
    if kind in ("glass", "water"):
        tr = n("ShaderNodeBsdfTransparent"); gl = n("ShaderNodeBsdfGlossy"); gl.inputs["Roughness"].default_value = .02 if kind == "glass" else .06
        di = n("ShaderNodeBsdfDiffuse"); fr = n("ShaderNodeFresnel"); fr.inputs[0].default_value = 1.45
        a = n("ShaderNodeMixShader"); b = n("ShaderNodeMixShader")
        tint = spec.get("tint", [.02, .12, .14]); di.inputs[0].default_value = (*tint, 1); a.inputs[0].default_value = spec.get("opacity", .75) * (.35 if spec.get("opacity", 1) < .2 else 1.)
        L(tr.outputs[0], a.inputs[1]); L(di.outputs[0], a.inputs[2]); L(fr.outputs[0], b.inputs[0]); L(a.outputs[0], b.inputs[1]); L(gl.outputs[0], b.inputs[2]); L(b.outputs[0], out.inputs[0])
        return m
    if kind == "glow":
        e = n("ShaderNodeEmission"); L(col.outputs[0], e.inputs[0]); e.inputs[1].default_value = spec["day"] + (spec["dark"] - spec["day"]) * DARK
        L(e.outputs[0], out.inputs[0]); return m
    b = n("ShaderNodeBsdfPrincipled"); L(b.outputs[0], out.inputs[0])
    b.inputs["Roughness"].default_value = spec.get("rough", .5) if not isinstance(spec.get("rough"), list) else .5
    b.inputs["Metallic"].default_value = spec.get("metal", 0.)
    if kind == "pbr":
        c = image("T_%s_C" % spec["tex"])
        L(mul(mul(tex(c, spec["size"]).outputs[0], None, 2.), col.outputs[0]), b.inputs["Base Color"])
        sp = n("ShaderNodeSeparateColor"); L(tex(image("T_%s_ORM" % spec["tex"], True), spec["size"]).outputs[0], sp.inputs[0])
        ma = n("ShaderNodeMath", operation="MULTIPLY_ADD", use_clamp=True); L(sp.outputs[1], ma.inputs[0]); ma.inputs[1].default_value, ma.inputs[2].default_value = spec["rough"]
        L(ma.outputs[0], b.inputs["Roughness"]); normal(b, tex(image("T_%s_N" % spec["tex"], True), spec["size"]), spec["normal"])
    elif kind in ("pic", "aquarium"):
        im = image("T_" + spec["tex"])
        if im:
            x = tex(im); x.extension = "EXTEND" if spec["tex"] not in ("Pics",) else "REPEAT"
            c = mul(x.outputs[0], col.outputs[0]); L(c, b.inputs["Base Color"])
            s = spec["day"] + (spec["dark"] - spec["day"]) * DARK
            if s:
                L(c, b.inputs["Emission Color"]); b.inputs["Emission Strength"].default_value = s
    elif kind == "prop":
        c = image(spec["c"]); x = tex(c); L(mul(x.outputs[0], col.outputs[0]), b.inputs["Base Color"])
        if spec.get("alpha"):
            L(x.outputs[1], b.inputs["Alpha"]) if not spec.get("a") else L(tex(image(spec["a"], True)).outputs[0], b.inputs["Alpha"])
        if spec.get("orm"):
            sp = n("ShaderNodeSeparateColor"); L(tex(image(spec["orm"], True)).outputs[0], sp.inputs[0]); L(sp.outputs[1], b.inputs["Roughness"]); L(sp.outputs[2], b.inputs["Metallic"])
        if spec.get("n"):
            normal(b, tex(image(spec["n"], True)), 1.)
    else:
        L(col.outputs[0], b.inputs["Base Color"])
        if spec.get("coat"):
            b.inputs["Coat Weight"].default_value = 1.
        if kind == "leaf":
            b.inputs["Subsurface Weight"].default_value = 0.
            tl = n("ShaderNodeBsdfTranslucent"); ad = n("ShaderNodeMixShader"); ad.inputs[0].default_value = .35
            L(mul(col.outputs[0], None, 1.6), tl.inputs[0]); L(b.outputs[0], ad.inputs[1]); L(tl.outputs[0], ad.inputs[2]); L(ad.outputs[0], out.inputs[0])
    return m


def to_object(mesh, table):
    """One Blender mesh, positions welded, normals and colours per corner."""
    P, I, NN, UV, CC, AA, MI, LS = [], [], [], [], [], [], [], []
    base = 0; slots = []
    for mat, (p, nrm, uv, c, a, q, t) in mesh.arrays().items():
        if not len(q) and not len(t):
            continue
        key = np.round(p * 20000).astype(np.int64); uniq, first, inv = np.unique(key, axis=0, return_index=True, return_inverse=True); inv = inv.reshape(-1)
        P.append(p[first])
        # corners that fell together: a quad becomes a triangle, anything less goes
        if len(q):
            w = inv[q]; same = np.stack([w[:, i] == w[:, (i + 1) % 4] for i in range(4)], 1); cross = (w[:, 0] == w[:, 2]) | (w[:, 1] == w[:, 3])
            one = (same.sum(1) == 1) & ~cross; i = same[one].argmax(1)
            keep = np.array([[1, 2, 3], [0, 2, 3], [0, 1, 3], [0, 1, 2]])
            extra = np.take_along_axis(q[one], keep[i], 1) if one.any() else np.zeros((0, 3), np.int64)
            q = q[(same.sum(1) == 0) & ~cross]; t = np.concatenate([np.asarray(t).reshape(-1, 3), extra]).astype(np.int64)
        if len(t):
            w = inv[t]; t = t[(w[:, 0] != w[:, 1]) & (w[:, 1] != w[:, 2]) & (w[:, 0] != w[:, 2])]
        for F in (q, t):
            if len(F):
                f = F.reshape(-1); I.append(inv[f] + base); NN.append(nrm[f]); UV.append(uv[f]); CC.append(c[f]); AA.append(a[f])
                MI.append(np.full(len(F), len(slots))); LS.append(np.full(len(F), F.shape[1]))
        base += len(uniq); slots.append(mat)
    if not slots:
        return None
    P, I, NN, UV, CC, AA, MI, LS = [np.concatenate(x) for x in (P, I, NN, UV, CC, AA, MI, LS)]
    me = bpy.data.meshes.new("SM_" + mesh.name)
    me.vertices.add(len(P)); me.vertices.foreach_set("co", P.astype(np.float32).ravel())
    me.loops.add(len(I)); me.loops.foreach_set("vertex_index", I.astype(np.int32))
    me.polygons.add(len(LS)); st = np.concatenate([[0], np.cumsum(LS)[:-1]]).astype(np.int32)
    me.polygons.foreach_set("loop_start", st); me.polygons.foreach_set("material_index", MI.astype(np.int32)); me.polygons.foreach_set("use_smooth", np.ones(len(LS), bool))
    for s in slots:
        me.materials.append(material(s, table[s]))
    u = me.uv_layers.new(name="UVMap"); u.data.foreach_set("uv", UV.astype(np.float32).ravel())
    if np.abs(AA).max() > 0:
        for i, nme in ((0, "UV1"), (2, "UV2")):
            u = me.uv_layers.new(name=nme); u.data.foreach_set("uv", AA[:, i:i + 2].astype(np.float32).ravel())
    ca = me.color_attributes.new("Col", "BYTE_COLOR", "CORNER"); ca.data.foreach_set("color", np.concatenate([CC, np.ones((len(CC), 1))], 1).astype(np.float32).ravel())
    me.update(calc_edges=True)
    cn = me.attributes.new("custom_normal", "FLOAT_VECTOR", "CORNER"); cn.data.foreach_set("vector", NN.astype(np.float32).ravel())
    ob = bpy.data.objects.new("SM_" + mesh.name, me); bpy.context.scene.collection.objects.link(ob)
    return ob


def gpu():
    pr = bpy.context.preferences.addons["cycles"].preferences
    try:
        pr.compute_device_type = "HIP"; pr.get_devices(); ok = False
        for d in pr.devices:
            d.use = d.type == "HIP" and "RX" in d.name; ok |= d.use
        return ok
    except Exception as e:
        print("no gpu", e); return False


def figure(x, y, z, yaw=0.):
    """The boy, 1.25 m, for scale only."""
    k = Mesh("Boy")
    with k.at(x, y, z, yaw):
        for s in (-1, 1):
            k.tube([(0, s * .075, .03), (.0, s * .07, .55)], .055, "Plain", "#27405f", 12); k.ball(.03, s * .075, .035, .1, .045, .04, "Plain", "#f0f0f0")
            k.tube([(0, s * .16, .92), (.02, s * .2, .72), (.08, s * .2, .55)], .036, "Plain", "#c8342b", 10, smooth=4); k.ball(.09, s * .2, .52, .035, mat="Plain", col="#d9a585")
        k.ball(0, 0, .77, .085, .135, .23, "Plain", "#c8342b", e=.7); k.ball(0, 0, 1.12, .095, .09, .12, "Plain", "#d9a585")
        k.ball(-.012, 0, 1.15, .105, .1, .115, "Plain", "#5b3a22", z0=-.1)
    return k


# name: eye, target, horizontal view angle, (x,y,z,yaw) of the boy or None
VIEWS = {}


def look(cam, eye, at):
    e, a = Vector((eye[0], -eye[1], eye[2])), Vector((at[0], -at[1], at[2]))
    cam.location = e; cam.rotation_euler = (a - e).to_track_quat("-Z", "Y").to_euler()


def ground(table, plan=None):
    """Stand-in for the game's terrain, the beach and the bay."""
    def h(x, y):
        out = math.hypot(max(0., abs(x - (-17.5)) - 60.), max(0., abs(y) - 82.)); t = min(1., out / 44.); t = t * t * (3 - 2 * t)
        shore = 112 + (73 - 112) * (y + 70) / 150.
        return -.08 + (-5. * min(1.5, max(0., (x - 42) / (shore - 42))) ** 1.4) * t
    from plan import Plan
    import shell
    xs = ys = np.concatenate([np.arange(-140, -60, 4.), np.arange(-60, 60, 1.), np.arange(60, 141, 4.)])
    k = Mesh("Ground"); P = np.array([[(x, y, h(x, y)) for x in xs] for y in ys])
    N = np.broadcast_to((0, 0, 1.), P.shape); c = np.where((P[..., 2:] < -3.4), np.array(lin("#d8c39a"))[None, None], np.array(lin("#4f7a35"))[None, None])
    # the pools are cut out of the lawn
    inside = np.zeros(P.shape[:2], bool)
    for b in (plan.basins if plan else ()):
        if b[4] < 2:
            inside |= (abs(P[:, :, 0] - b[0]) < b[2] + 1.2) & (abs(P[:, :, 1] - b[1]) < b[3] + 1.2)
    P[..., 2] = np.where(inside, P[..., 2] - 3., P[..., 2])
    k.grid(P, N, P[..., :2] * 1., "Turf", c)
    k.plane(30, 600, -600, 600, -5., "Water")
    for b in (plan.basins if plan else ()):                # the game draws the water itself; here only to judge the picture
        k.plane(b[0] - b[2], b[0] + b[2], b[1] - b[3], b[1] + b[3], b[4], "PoolWater")
    k.box(260, 300, -120, 240, -5, 25, "Plain", "#dfe6ea")
    return k


def run(P, args, opt):
    global DARK
    table = dict(mats.MATS)
    pj = ROOT / "Art" / "House" / "props.json"
    if pj.exists():
        table.update(json.loads(pj.read_text())["materials"])
    mats.write({k: v for k, v in table.items() if k not in mats.MATS})
    table["PoolWater"] = dict(kind="water", tint=[.02, .3, .36], opacity=.28)
    shots = []
    if "--shots" in args:
        i = args.index("--shots") + 1
        while i < len(args) and not args[i].startswith("--"):
            mode, names = args[i].split(":"); shots.append((mode, names.split(","))); i += 1
    bpy.ops.wm.read_factory_settings(use_empty=True)
    if "--fbx" in args:
        export(P, table, args)
    out = Path(opt("--out", str(ROOT / "work" / "house" / "renders"))); out.mkdir(parents=True, exist_ok=True)
    import views
    for mode, names in shots:
        DARK = {"day": 0., "dusk": .75, "night": 1.}[mode]
        bpy.ops.wm.read_factory_settings(use_empty=True)
        sc = bpy.context.scene; obs = {}
        for n, m in P.meshes.items():
            ob = to_object(m, table)
            if ob:
                obs[n] = ob
        placed = set(p[0] for p in P.pieces)
        used = set()
        for d in P.doors:
            n = d[0]
            if n not in obs:
                continue
            ob = obs[n] if n not in used else bpy.data.objects.new(n, obs[n].data)
            if n in used:
                sc.collection.objects.link(ob)
            used.add(n); ob.location = (d[1], -d[2], d[3]); ob.rotation_euler = (0, 0, -d[4])
            if d[6] == 2 and d[1] < -12 and mode != "night" and abs(d[2] + 15.2) < .5:
                ob.location.z += 3.1
        if "--noground" not in args:
            to_object(ground(table, P), table)
        sc.render.engine = "CYCLES"; ok = gpu(); sc.cycles.device = "GPU" if ok else "CPU"
        sc.cycles.samples = int(opt("--samples", "64")); sc.cycles.use_denoising = True; sc.cycles.max_bounces = 8; sc.cycles.transparent_max_bounces = 24; sc.cycles.sample_clamp_indirect = 4.
        try:
            sc.cycles.denoiser = "OPENIMAGEDENOISE"
        except Exception:
            pass
        w, h = [int(v) for v in opt("--size", "1600x900").split("x")]
        sc.render.resolution_x, sc.render.resolution_y = w, h; sc.render.image_settings.file_format = "JPEG"; sc.render.image_settings.quality = 90
        wd = bpy.data.worlds.new("W"); sc.world = wd; wd.use_nodes = True; nt = wd.node_tree; bg = nt.nodes.get("Background") or nt.nodes.new("ShaderNodeBackground")
        if not nt.links:
            o = nt.nodes.get("World Output") or nt.nodes.new("ShaderNodeOutputWorld"); nt.links.new(bg.outputs[0], o.inputs[0])
        sc.view_settings.view_transform = "AgX"
        if mode == "day":
            sky = nt.nodes.new("ShaderNodeTexSky")
            for kd in ("MULTIPLE_SCATTERING", "NISHITA", "HOSEK_WILKIE"):
                try:
                    sky.sky_type = kd; break
                except Exception:
                    continue
            el, az = float(opt("--sun", "38")), float(opt("--azimuth", "215"))     # azimuth: compass degrees from north over east, where the sun stands
            for a, v in (("sun_elevation", math.radians(el)), ("sun_rotation", math.radians(az)), ("sun_disc", False)):
                try:
                    setattr(sky, a, v)
                except Exception:
                    pass
            nt.links.new(sky.outputs[0], bg.inputs[0]); bg.inputs[1].default_value = .22
            sd = bpy.data.lights.new("Sun", "SUN"); sd.energy = 4.2; sd.angle = .01; sd.color = (1., .95, .86); so = bpy.data.objects.new("Sun", sd); sc.collection.objects.link(so)
            d = Vector((math.sin(math.radians(az)) * math.cos(math.radians(el)), math.cos(math.radians(az)) * math.cos(math.radians(el)), math.sin(math.radians(el))))
            so.rotation_euler = d.to_track_quat("Z", "Y").to_euler()
        else:
            bg.inputs[0].default_value = (.035, .06, .13, 1) if mode == "night" else (.2, .24, .42, 1); bg.inputs[1].default_value = .5 if mode == "night" else 1.
            sd = bpy.data.lights.new("Moon", "SUN"); sd.energy = .07; sd.color = (.6, .75, 1.); so = bpy.data.objects.new("Moon", sd); sc.collection.objects.link(so); so.rotation_euler = (.6, .3, 0)
        lampf = {"day": .45, "dusk": 1., "night": 1.}[mode]
        for l in P.lamps:
            ld = bpy.data.lights.new("L", "POINT"); ld.energy = l[7] * 1.6 * lampf; ld.color = l[4:7]; ld.shadow_soft_size = .12; lo = bpy.data.objects.new("L", ld); lo.location = (l[0], -l[1], l[2]); sc.collection.objects.link(lo)
        cam = bpy.data.objects.new("Cam", bpy.data.cameras.new("Cam")); sc.collection.objects.link(cam); sc.camera = cam; cam.data.clip_end = 2000; cam.data.clip_start = .05
        boy = None
        if names == ["all"]:
            names = list(views.VIEWS)
        for name in names:
            if name not in views.VIEWS:
                print("no view", name); continue
            eye, at, fov, who = views.VIEWS[name]
            look(cam, eye, at); cam.data.angle = math.radians(fov)
            if boy:
                bpy.data.objects.remove(boy, do_unlink=True); boy = None
            if who:
                boy = to_object(figure(*who), table)
            indoors = -13 < eye[0] < 15 and -23 < eye[1] < 23 and eye[2] < 9.3 or 0
            sc.view_settings.exposure = {"day": 1.3 if indoors else 0., "dusk": .4, "night": .6}[mode] + float(opt("--ev", "0"))
            sc.render.filepath = str(out / ("%s_%s.jpg" % (name, mode))); t = time.time(); bpy.ops.render.render(write_still=True); print("SHOT %s %s %.1fs gpu=%s" % (name, mode, time.time() - t, ok), flush=True)


def export(P, table, args):
    out = ROOT / "Art" / "House"; out.mkdir(parents=True, exist_ok=True); rows = {}
    pick = args[args.index("--meshes") + 1].split(",") if "--meshes" in args else None
    for n, m in P.meshes.items():
        if not m.parts or (pick and n not in pick):
            continue
        ob = to_object(m, table)
        bpy.ops.object.select_all(action="DESELECT"); ob.select_set(True); bpy.context.view_layer.objects.active = ob
        f = out / (ob.name + ".fbx")
        f.unlink(missing_ok=True)                                # the old one can be shared with another copy of the project
        bpy.ops.export_scene.fbx(filepath=str(f), use_selection=True, add_leaf_bones=False, object_types={"MESH"}, bake_anim=False, path_mode="STRIP", use_custom_props=False,
                                 mesh_smooth_type="OFF", use_tspace=False, colors_type="SRGB", use_mesh_modifiers=False)
        V = np.concatenate([v for d in m.parts.values() for v in d["P"]])
        rows[ob.name] = dict(tris=m.tris(), box=[round(float(v), 3) for v in (*V.min(0), *V.max(0))], slots=[s.name for s in ob.data.materials], inside=P.inside.get(n), size=[round(v, 2) for v in ob.dimensions], glass=all(table[s.name]["kind"] in ("glass", "water", "fish") for s in ob.data.materials))
        print("FBX %s %d tris %.1f MB" % (ob.name, m.tris(), f.stat().st_size / 1e6), flush=True)
        bpy.data.objects.remove(ob, do_unlink=True)
    man = out / "manifest.json"; old = json.loads(man.read_text()) if man.exists() and pick else {}
    old.update(rows); man.unlink(missing_ok=True); man.write_text(json.dumps(old, indent=1, sort_keys=True), encoding="ascii")
