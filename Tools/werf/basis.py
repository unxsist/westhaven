"""Shared by the scripts of the working places (Tools/werf), inside Blender. Geometry and slots come from the kits of the ship, the towns and the
great buildings: metres in the game's axes, x east, y south, z up. Every part becomes Art/Werf/SM_Werf<Name>.fbx with stats/<Name>.json;
Tools/WerfArt.py brings them into /Game/Werf. Unchanged parts keep their file.
  blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P <file>.py -- [--only A,B] [--foto DIR]"""
import hashlib
import json
import sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent / "plek"), str(HERE.parent / "stad")]
import importlib.util                # the kit of Tools/plek, whose file is called basis.py too
_spec = importlib.util.spec_from_file_location("basis_plek", HERE.parent / "plek" / "basis.py")
basis_plek = importlib.util.module_from_spec(_spec)
sys.modules["basis_plek"] = basis_plek
_spec.loader.exec_module(basis_plek)
globals().update({k: v for k, v in vars(basis_plek).items() if not k.startswith("__") and k not in ("HERE", "ROOT", "ART", "material", "export")})
from kit import rrect, circle, rect, area, make_frames
ROOT = HERE.parents[1]
ART = ROOT / "Art" / "Werf"
INK, BLACKISH, STEEL, ALU, CONCRETE = "#1c2126", "#24282c", "#9aa3a9", "#c9ced2", "#b9b5aa"
SAFETY, HIVIS, SIGNAL = "#f3b61f", "#d7f02c", "#e4572e"
OWNPAINT = rgb("#ffffff", 1.0)       # M_WerfLak: every copy brings its own colour
basis_plek.OWN.update({k: "#8f8d86" for k in ("grondplaat", "grondbaan0", "grondbaan1", "grondtaxi", "grondkade", "grondhof", "grondpuin", "beton", "kadewand")})
basis_plek.OWN.update({k: None for k in ("lijnplaat", "lijnbaan0", "lijnbaan1", "lijntaxi", "lijnkade", "lijnhof", "lijnpuin", "lak", "laknieuw", "lakroest", "bordlicht", "lava", "knipper", "pierhout", "traanplaat")})
basis_plek.OWN.update(band="#2a2b2e", gaas="#9aa3a9", glass="#bcd6e0", helder="#dff2f8")
LOOSE = set()                        # parts, or slots of parts, that are single sheets on purpose


def loose(*names):
    LOOSE.update(names)


def paint(col, shade=1.0):
    """The tint of a copy times a shade: for parts painted OWNPAINT."""
    return np.array([shade, shade, shade, 0.0], F)


def flatten(part, outline, z, mat, col="#ffffff"):
    """A thin sheet of paint on the ground: only its upper side."""
    from mathutils.geometry import tessellate_polygon
    from mathutils import Vector
    o = np.asarray(outline, float)
    t = np.array(tessellate_polygon([[Vector((x, y, 0)) for x, y in o]]))
    q = o[t]
    s = np.cross(q[:, 1] - q[:, 0], q[:, 2] - q[:, 0])
    t[s < 0] = t[s < 0][:, ::-1]
    t = t[np.abs(s) > 1e-9]
    part.add(mat, np.column_stack([o, np.full(len(o), z)]), t, np.broadcast_to(np.array([0, 0, 1.0]), (len(t), 3, 3)), None, col)
    return part


def strook(part, x0, x1, y0, y1, z, mat, col="#ffffff"):
    return flatten(part, [(x0, y0), (x1, y0), (x1, y1), (x0, y1)], z, mat, col)


def lijn(part, path, width, z, mat, col="#ffffff", dash=None, loop=False):
    """A painted line along a path, in stretches when `dash`=(on, off)."""
    p = np.asarray(path, float)
    if loop:
        p = np.vstack([p, p[:1]])
    seg = np.linalg.norm(np.diff(p, axis=0), axis=1)
    L = np.concatenate([[0], np.cumsum(seg)])
    at = lambda s: np.column_stack([np.interp(s, L, p[:, 0]), np.interp(s, L, p[:, 1])])
    spans = [(0, L[-1])] if not dash else [(s, min(L[-1], s + dash[0])) for s in np.arange(0, L[-1] - .05, sum(dash))]
    for a, b in spans:
        s = np.unique(np.concatenate([[a], L[(L > a) & (L < b)], [b]]))
        q = at(s)
        d = unit(np.gradient(q, axis=0)) if len(q) > 2 else np.repeat(unit(q[-1:] - q[:1]), len(q), 0)
        n = np.column_stack([-d[:, 1], d[:, 0]]) * width / 2
        P = np.stack([np.column_stack([q - n, np.full(len(q), z)]), np.column_stack([q + n, np.full(len(q), z)])], 1)
        part.sheet(P, mat, col, None, False)
    return part


def cijfers(part, text, x, y, z, size, mat, col="#ffffff", turn=0.0, stretch=1.0, bold=.14):
    """Letters painted on the ground, read by whoever looks along `turn` (0: towards the north, -y)."""
    V, T = lettering(text, 1.0, 0.0, FONT, "CENTER", 1.05, 2)
    top = V[:, 2] > -1e-6
    V = V.copy()
    V[:, 0] -= (V[:, 0].max() + V[:, 0].min()) / 2
    V[:, 1] -= (V[:, 1].max() + V[:, 1].min()) / 2
    c, s = math.cos(turn), math.sin(turn)
    a, b = V[:, 0] * size, -V[:, 1] * size * stretch
    P = np.column_stack([x + a * c - b * s, y + a * s + b * c, np.full(len(V), z)])
    n = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]])[:, 2]
    T = np.where((n < 0)[:, None], T[:, ::-1], T)[np.abs(n) > 1e-9]
    _, keep = np.unique(np.sort(np.round(P[T].mean(1), 4), axis=1), axis=0, return_index=True)
    T = T[keep]
    part.add(mat, P, T, np.broadcast_to(np.array([0, 0, 1.0]), (len(T), 3, 3)), None, col)
    return part


def wiel(part, x, y, r, w, col="#d7dbde", mat="paint", dual=False):
    """A wheel with its axle along y."""
    for k in ((-1, 1) if dual else (0,)):
        yy = y + k * (w * .56)
        q = Part().lathe([(r * .56, -w / 2), (r * .93, -w / 2), (r, -w * .36), (r, w * .36), (r * .93, w / 2), (r * .56, w / 2)], "rubber", "#17181a", 28)
        q.lathe([(.001, -w * .30), (r * .22, -w * .30), (r * .30, -w * .40), (r * .57, -w * .47), (r * .57, w * .47), (r * .30, w * .40), (r * .22, w * .30), (.001, w * .30)], mat, col, 20)
        part.put(q, [(x, yy, r)], R=rotx(PI / 2))
    return part


def reling(part, path, h=1.1, post=1.5, mat="lak", col=SAFETY, r=.024, kick=True, mid=True, loop=False):
    """A railing along a path at floor height: posts, a top rail, a middle rail, a kick plate."""
    p = np.asarray(path, float)
    if loop:
        p = np.vstack([p, p[:1]])
    up = np.array([0, 0, 1.0])
    a, b = p[:-1], p[1:]
    part.cyls(a + up * h, b + up * h, r, mat, col, 8)
    if mid:
        part.cyls(a + up * h * .52, b + up * h * .52, r * .75, mat, col, 8)
    q = []
    for u, v in zip(a, b):
        n = max(1, int(round(np.linalg.norm(v - u) / post)))
        q += [u + (v - u) * k / n for k in range(n + 1)]
    q = np.unique(np.round(q, 3), axis=0)
    part.cyls(q, q + up * h, r, mat, col, 8)
    if kick:
        for u, v in zip(a, b):
            d = unit(v - u)
            L = np.linalg.norm(v - u)
            R = np.stack([d, np.cross(up, d), up], 1) if abs(d[2]) < .05 else None
            if R is not None and L > .1:
                m = (u + v) / 2 + up * .07
                part.boxes([[m[0] - L / 2, m[0] + L / 2, m[1] - .006, m[1] + .006, m[2] - .07, m[2] + .07]], mat, col, 0, R)
    return part


def ladder(part, x, y, z0, z1, face=0.0, wide=.42, mat="lak", col=SAFETY, cage=False):
    """An upright ladder; whoever climbs looks along `face`."""
    q = Part()
    q.cyls([(0, -wide / 2, z0), (0, wide / 2, z0)], [(0, -wide / 2, z1), (0, wide / 2, z1)], .022, mat, col, 8)
    z = np.arange(z0 + .2, z1 - .05, .3)
    q.cyls(np.column_stack([z * 0, z * 0 - wide / 2, z]), np.column_stack([z * 0, z * 0 + wide / 2, z]), .013, mat, col, 6)
    if cage and z1 - z0 > 4:
        a = np.linspace(-PI * .5, PI * .5, 9)
        for zz in np.arange(z0 + 2.4, z1, .9):
            q.pipe(np.column_stack([-.70 * np.cos(a), .36 * np.sin(a), a * 0 + zz]), .013, mat, col, 5)
        for k in (1, 3, 5, 7):
            q.cyl((-.70 * math.cos(a[k]), .36 * math.sin(a[k]), z0 + 2.4), (-.70 * math.cos(a[k]), .36 * math.sin(a[k]), z1), .01, mat, col, 5)
    part.put(q, [(x, y, 0)], face)
    return part


def trap(part, x0, z0, z1, wide, going=.27, mat="lak", col=STEEL, rail=SAFETY, at=(0, 0, 0), yaw=0.0):
    """A steel flight of steps that rises along +x from x0, middle at y 0. Returns its length."""
    n = max(2, int(math.ceil((z1 - z0) / .185)))
    rise = (z1 - z0) / n
    q = Part()
    i = np.arange(n)
    q.boxes(np.column_stack([x0 + i * going, x0 + i * going + going + .02, i * 0 - wide / 2, i * 0 + wide / 2, z0 + (i + 1) * rise - .035, z0 + (i + 1) * rise]), "traanplaat", "#c9ced2", 0)
    L = n * going
    for s in (-1, 1):
        a, b = np.array([x0, s * (wide / 2 + .02), z0]), np.array([x0 + L, s * (wide / 2 + .02), z1])
        d = b - a
        ang = math.atan2(d[2], d[0])
        m = (a + b) / 2
        ln = np.linalg.norm(d)
        q.boxes([[m[0] - ln / 2, m[0] + ln / 2, m[1] - .02, m[1] + .02, m[2] - .13, m[2] + .10]], mat, col, 0, roty(-ang))
        up = np.array([0, 0, 1.0])
        q.cyl(a + up * 1.0, b + up * 1.0, .022, mat, rail, 8)
        q.cyl(a + up * .55, b + up * .55, .016, mat, rail, 8)
        k = np.linspace(0, 1, max(2, int(ln / 1.3) + 1))[:, None]
        q.cyls(a + d * k, a + d * k + up * 1.0, .02, mat, rail, 8)
    part.put(q, [at], yaw)
    return L


def rooster(part, x0, x1, y0, y1, z, mat="lak", col="#6d757b", step=.12):
    """A floor of grating: bearing bars and an edge; light falls through."""
    y = np.arange(y0 + step / 2, y1, step)
    part.boxes(np.column_stack([y * 0 + x0, y * 0 + x1, y - .005, y + .005, y * 0 + z - .035, y * 0 + z]), mat, col, 0)
    x = np.arange(x0 + .25, x1, .5)
    part.boxes(np.column_stack([x - .004, x + .004, x * 0 + y0, x * 0 + y1, x * 0 + z - .02, x * 0 + z - .004]), mat, col, 0)
    for a, b, c, d in ((x0, x1, y0 - .03, y0 + .03), (x0, x1, y1 - .03, y1 + .03), (x0 - .03, x0 + .03, y0, y1), (x1 - .03, x1 + .03, y0, y1)):
        part.box(a, b, c, d, z - .10, z + .01, mat, col, 0)
    return part


def ibeam(part, a, b, h=.4, w=.25, t=.03, mat="lak", col=STEEL, up=(0, 0, 1)):
    """An I-beam from a to b."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    prof = [(-w / 2, -h / 2), (w / 2, -h / 2), (w / 2, -h / 2 + t), (t / 2, -h / 2 + t), (t / 2, h / 2 - t), (w / 2, h / 2 - t), (w / 2, h / 2), (-w / 2, h / 2), (-w / 2, h / 2 - t), (-t / 2, h / 2 - t), (-t / 2, -h / 2 + t), (-w / 2, -h / 2 + t)]
    part.sweep([a, b], prof, mat, col, up=np.asarray(up, float))
    return part


def profielplaat(part, line, z0, z1, mat, col, pitch=.30, deep=.045, flip=False):
    """Profiled steel cladding along a line on the ground (n,2): the ribs stand up."""
    p = np.asarray(line, float)
    out = []
    for a, b in zip(p[:-1], p[1:]):
        L = np.linalg.norm(b - a)
        n = max(1, int(round(L / pitch)))
        d = (b - a) / L
        o = np.array([d[1], -d[0]])
        s = L / n
        for i in range(n):
            for u, v in ((0, 0), (.28, 0), (.40, deep), (.88, deep)):
                out.append(a + d * (i + u) * s + o * v)
    out.append(p[-1])
    return part.wall(np.array(out), z0, z1, mat, col, False, 20., flip)


def material(slot):
    return basis_plek.material(slot)


def export(parts, fbx=True):
    parts = {k: (v() if callable(v) else v) for k, v in parts.items()}
    solid = {}
    for name, p in parts.items():
        if name in LOOSE:
            continue
        q = Part()
        q.mats = {m: l for m, l in p.mats.items() if m not in LOOSE and not m.startswith("lijn")}
        solid[name] = q
    if basis_plek.shell_check(solid, ()) and fbx:
        raise SystemExit("SHELLS: faces turned inside out, no FBX written")
    (ART / "stats").mkdir(parents=True, exist_ok=True)
    obs = {}
    for name in sorted(parts):
        p = parts[name].pack()
        if not p.mats:
            continue
        if "--zonderkant" not in sys.argv:
            from kant import kant
            kant(p, name)
        ob = to_blender(p, "SM_Werf" + name, material)
        obs[name] = ob
        P = np.concatenate([c[0][np.unique(c[1])] for l in p.mats.values() for c in l])
        h = hashlib.sha1()
        for m in sorted(p.mats):
            for c in p.mats[m]:
                h.update(m.encode())
                for a in c:
                    if a is not None:
                        h.update(np.ascontiguousarray(a).tobytes())
        file, path = ART / "stats" / (name + ".json"), ART / ("SM_Werf%s.fbx" % name)
        old = json.loads(file.read_text()).get("digest") if file.exists() else None
        plan = dict(tris=p.tris(), slots=sorted(p.mats), box=[round(float(v), 3) for v in (*P.min(0), *P.max(0))], digest=h.hexdigest())
        print("PART %-18s %8d tris  %s  %s" % (name, p.tris(), " ".join(sorted(p.mats)), plan["box"]), flush=True)
        if fbx and (old != plan["digest"] or not path.exists()):
            bpy.ops.object.select_all(action="DESELECT")
            ob.select_set(True)
            bpy.context.view_layer.objects.active = ob
            bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, add_leaf_bones=False, object_types={"MESH"},
                                     bake_anim=False, path_mode="STRIP", mesh_smooth_type="OFF", colors_type="SRGB", use_custom_props=False)
            file.write_text(json.dumps(plan, indent=1))
    return obs


def kaart():
    """Cycles on the graphics card where there is one, or else on the processor."""
    pr = bpy.context.preferences.addons["cycles"].preferences
    try:
        pr.compute_device_type = "HIP"
        pr.get_devices()
        for d in pr.devices:
            d.use = d.type == "HIP" and "RX" in d.name
        if any(d.use for d in pr.devices):
            bpy.context.scene.cycles.device = "GPU"
            return True
    except TypeError:
        pass
    return False


def beeld(path, at, to, lens=30, size=(1100, 700), samples=40):
    """shoot(), but only the pictures asked for with --shot, small and coarse when there is no card."""
    argv = sys.argv
    if "--shot" in argv and Path(path).stem not in argv[argv.index("--shot") + 1].split(","):
        return
    fast = kaart()
    if "--keer" in argv:
        keerkant()
    shoot(path, at, to, lens, size if fast else (size[0] // 2, size[1] // 2), samples if fast else 4)


def keerkant():
    """--keer: whoever looks at the back of a face sees bright pink; in the game he looks through it."""
    for m in bpy.data.materials:
        if not m.use_nodes or m.name.split(".")[0] in ("glass", "helder", "gaas", "doek", "leaf", "vlies", "druppel", "vlam", "water", "cloth"):
            continue
        nt = m.node_tree
        out = next((n for n in nt.nodes if n.type == "OUTPUT_MATERIAL"), None)
        if out is None or not out.inputs[0].links or nt.nodes.get("keer"):
            continue
        mix, geo, em = nt.nodes.new("ShaderNodeMixShader"), nt.nodes.new("ShaderNodeNewGeometry"), nt.nodes.new("ShaderNodeEmission")
        mix.name = "keer"
        em.inputs[0].default_value = (1, 0, .6, 1)
        em.inputs[1].default_value = 3
        src = out.inputs[0].links[0].from_socket
        nt.links.new(geo.outputs["Backfacing"], mix.inputs[0])
        nt.links.new(src, mix.inputs[1])
        nt.links.new(em.outputs[0], mix.inputs[2])
        nt.links.new(mix.outputs[0], out.inputs[0])


def go(parts, foto=None):
    """Runs a script: writes the parts, or photographs them (foto(obs, out, put) builds the picture)."""
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv
    if "--only" in argv:
        want = argv[argv.index("--only") + 1].split(",")
        parts = {k: v for k, v in parts.items() if k in want}
    if "--foto" in argv:
        from mathutils import Matrix
        out = Path(argv[argv.index("--foto") + 1])
        out.mkdir(parents=True, exist_ok=True)
        obs = export(parts, False)

        def put(name, x, y, z=0., yaw=0., copy=True):
            ob = obs[name]
            if copy and ob.get("placed"):
                ob = ob.copy()
                bpy.context.scene.collection.objects.link(ob)
            ob["placed"] = 1
            ob.matrix_world = Matrix.Translation((x, -y, z)) @ Matrix.Rotation(-yaw, 4, "Z")
            return ob
        foto(obs, out, put)
    else:
        export(parts, True)
