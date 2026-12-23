"""Turn the CC0 models and the game's own low vehicle models into arrays the kit can place.
blender -b -P props.py -- <folder with ph_*> <Art/Mods>      writes Art/House/Props/*.npz and Art/House/props_raw.json

Every prop ends up in the kit's frame: front to +x, y to the right, z up, standing on z 0."""
import bpy, sys, json, math
from pathlib import Path
import numpy as np

a = sys.argv[sys.argv.index("--") + 1:]
DL, MODS = Path(a[0]).resolve(), Path(a[1]).resolve(); OUT = Path(__file__).resolve().parents[2] / "Art" / "House"; (OUT / "Props").mkdir(parents=True, exist_ok=True)
ONLY = a[2].split(",") if len(a) > 2 else None
# name: triangles to keep (None: all), objects that become props of their own
KEEP = {"mid_century_lounge_chair": 9000, "potted_plant_01": 40000, "potted_plant_02": 40000, "chess_set": 40000, "ship_pinnace": 90000, "jacaranda_tree": None, "treasure_chest": 40000,
        "tool_cart": 22000, "pachira_aquatica_01": None, "bananas": 8000, "carrot_cake": 8000, "strawberry_chocolate_cake": 14000, "tea_set_01": 20000, "book_encyclopedia_set_01": 20000,
        "drawer_cabinet": 12000, "Camera_01": 12000, "dirty_football": 9000, "rubber_boots": 8000}
SPLIT = {"pachira_aquatica_01", "calathea_orbifolia_01", "anthurium_botany_01", "fern_02", "shrub_04", "periwinkle_plant", "flower_gazania", "outdoor_table_chair_set_01", "vintage_suitcase", "bananas", "throw_pillows_01", "rubber_boots", "food_apple_01"}
SKIP_OBJ = ("pebbles_x",)
meta = {}


def clean():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def arrays(ob, target, total):
    """(material, P, N, UV) per corner triangle list of one object, in world space."""
    if target and total > target and len(ob.data.polygons) > 200:
        m = ob.modifiers.new("d", "DECIMATE"); m.ratio = max(.02, target / total); m.use_collapse_triangulate = True
    dg = bpy.context.evaluated_depsgraph_get(); ev = ob.evaluated_get(dg); me = ev.to_mesh(); me.calc_loop_triangles()
    nt = len(me.loop_triangles)
    if not nt:
        return []
    v = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get("co", v); v = v.reshape(-1, 3)
    li = np.empty(nt * 3, np.int32); me.loop_triangles.foreach_get("loops", li)
    vi = np.empty(len(me.loops), np.int32); me.loops.foreach_get("vertex_index", vi)
    mi = np.empty(nt, np.int32); me.loop_triangles.foreach_get("material_index", mi)
    nn = np.empty(len(me.loops) * 3, np.float32); me.corner_normals.foreach_get("vector", nn); nn = nn.reshape(-1, 3)
    uv = np.zeros((len(me.loops), 2), np.float32)
    if me.uv_layers:
        q = np.empty(len(me.loops) * 2, np.float32); me.uv_layers[0].uv.foreach_get("vector", q); uv = q.reshape(-1, 2)
    M = np.array(ob.matrix_world); P = v[vi[li]] @ M[:3, :3].T + M[:3, 3]
    N = nn[li] @ np.linalg.inv(M[:3, :3]); N /= np.maximum(1e-9, np.linalg.norm(N, axis=1))[:, None]; U = uv[li]
    if np.linalg.det(M[:3, :3]) < 0:
        N = N
    out = []
    for m in np.unique(mi):
        s = np.repeat(mi == m, 3); mt = ob.material_slots[m].material.name if len(ob.material_slots) > m and ob.material_slots[m].material else "none"
        out.append((mt, P[s], N[s], U[s]))
    ev.to_mesh_clear()
    return out


def game(P):
    """Blender (front -y) to the kit (front +x, right +y)."""
    return np.stack([-P[:, 1], -P[:, 0], P[:, 2]], 1)


def save(name, parts, ground=True, centre=True, colours=None):
    parts = [(m, game(P), game(N), U) for m, P, N, U in parts]
    A = np.concatenate([p[1] for p in parts]); lo, hi = A.min(0), A.max(0)
    off = np.array([(lo[0] + hi[0]) / 2 if centre else 0, (lo[1] + hi[1]) / 2 if centre else 0, lo[2] if ground else 0])
    d = {}; mats = []
    for i, (m, P, N, U) in enumerate(parts):
        d["P%d" % i] = (P - off).astype(np.float32); d["N%d" % i] = N.astype(np.float32); d["U%d" % i] = U.astype(np.float32); mats.append(m)
        if colours:
            d["C%d" % i] = colours[i].astype(np.float32)
    np.savez_compressed(OUT / "Props" / (name + ".npz"), **d)
    meta[name] = dict(mats=mats, size=[round(float(v), 3) for v in (hi - lo)], tris=int(len(A) // 3))
    print("PROP", name, meta[name]["size"], meta[name]["tris"], mats, flush=True)


def thin(parts):
    """A tree of four million triangles: simpler branches, one leaf card in five but twice as big."""
    out = []
    for m, P, N, U in parts:
        if "leaves" in m:
            q = len(P) // 6; P, N, U = [x[:q * 6].reshape(q, 6, -1) for x in (P, N, U)]
            s = np.random.default_rng(4).random(q) < .2; P, N, U = P[s], N[s], U[s]; c = P.mean(1, keepdims=True)
            out.append((m, ((P - c) * 2.05 + c).reshape(-1, 3), N.reshape(-1, 3), U.reshape(-1, 2)))
        else:
            me = bpy.data.meshes.new("b"); key = np.round(P * 5000).astype(np.int64); _, f, inv = np.unique(key, axis=0, return_index=True, return_inverse=True); inv = inv.reshape(-1, 3)
            inv = inv[(inv[:, 0] != inv[:, 1]) & (inv[:, 1] != inv[:, 2]) & (inv[:, 0] != inv[:, 2])]
            me.from_pydata(P[f].tolist(), [], inv.tolist()); ly = me.uv_layers.new(); ly.uv.foreach_set("vector", U[f][inv.reshape(-1)].astype(np.float32).ravel())
            me.polygons.foreach_set("use_smooth", np.ones(len(me.polygons), bool)); me.validate(); me.materials.append(bpy.data.materials.new(m + "_")); o = bpy.data.objects.new("b", me); bpy.context.scene.collection.objects.link(o)
            g = o.modifiers.new("d", "DECIMATE"); g.ratio = .5 if "trunk" in m else .12; g.use_collapse_triangulate = True; bpy.context.view_layer.update()
            for _, a2, b2, c2 in arrays(o, None, 0):
                out.append((m, a2, b2, c2))
    return out


for d in sorted(DL.glob("ph_*")):
    n = d.name[3:]
    if ONLY and n not in ONLY:
        continue
    if not (d / (n + ".gltf")).exists():
        continue
    clean(); bpy.ops.import_scene.gltf(filepath=str(d / (n + ".gltf"))); bpy.context.view_layer.update()
    obs = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    total = sum(len(o.data.polygons) for o in obs); t = KEEP.get(n)
    groups = {}
    for o in obs:
        key = n
        if n in SPLIT:
            import re
            base = re.sub(r"\.\d+$", "", o.name); tail = re.sub(r"_LOD0$", "", base).split("_")[-1]
            key = n + "_" + tail if len(tail) <= 2 or n in ("outdoor_table_chair_set_01",) else n + "_" + tail
        groups.setdefault(key, []).extend(arrays(o, t, total))
    for k, parts in groups.items():
        if n == "jacaranda_tree":
            parts = thin(parts)
        # one entry per material
        by = {}
        for m, P, N, U in parts:
            by.setdefault(m, []).append((P, N, U))
        save(k, [(m, *[np.concatenate([x[i] for x in l]) for i in range(3)]) for m, l in by.items()])

# the vehicles of the game as toys: one mesh, its paint and stripes baked into the corner colours
for d in sorted(MODS.glob("*/manifest.json")):
    v = d.parent.name; f = d.parent / ("SM_%s_Low.fbx" % v)
    if not f.exists() or (ONLY and "toy_" + v not in ONLY) or v == "F16":
        continue
    info = json.loads(d.read_text(encoding="utf8")); spec = {"".join(c for c in m["slot"].lower() if c.isalnum()): m for m in info["materials"]}
    clean(); bpy.ops.import_scene.fbx(filepath=str(f)); bpy.context.view_layer.update()
    parts, cols = [], []

    def lin(h):
        h = h.lstrip("#"); c = [int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)]
        return np.array([x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4 for x in c])
    cache = {}

    def sample(img, uv):
        p = d.parent / img
        if img not in cache:
            if not p.exists():
                return None
            im = bpy.data.images.load(str(p)); w, h = im.size; px = np.empty(w * h * 4, np.float32); im.pixels.foreach_get(px); cache[img] = px.reshape(h, w, 4)
        px = cache[img]; h, w = px.shape[:2]
        x = np.floor((uv[:, 0] % 1) * w).astype(int) % w; y = np.floor((uv[:, 1] % 1) * h).astype(int) % h
        c = px[y, x, :3].astype(float)
        return np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)
    for o in [o for o in bpy.context.scene.objects if o.type == "MESH"]:
        for m, P, N, U in arrays(o, None, 0):
            s = spec.get("".join(c for c in m.split(".")[0].lower() if c.isalnum()), {}); kd = s.get("kind", "")
            base = {"paint": lin(info.get("default_paint") or "#C0C0C0"), "paint2": lin(info.get("default_paint2") or "#303030"), "glass": lin("#10181d"), "rubber": lin("#0f0f10"), "chrome": lin("#c9ccd0"), "rim": lin("#8a8d92"), "trim": lin("#17181a"), "emissive": lin("#e8e6df")}.get(kd, lin(s.get("color") or "#808080"))
            c = np.repeat(base[None], len(P), 0)
            if s.get("texture") and kd != "glass":
                t = sample(s["texture"], U)
                if t is not None:
                    c = t * (base if kd in ("paint", "paint2") else 1.)
            parts.append(("Gloss" if kd != "rubber" else "Plain", P, N, U * 0)); cols.append(np.clip(c, 0, 1))
    if parts:
        # the vehicles face +x in Blender: turn them so that game() puts the nose on +x
        parts = [(m, np.stack([P[:, 1], -P[:, 0], P[:, 2]], 1), np.stack([N[:, 1], -N[:, 0], N[:, 2]], 1), U) for m, P, N, U in parts]
        save("toy_" + v, parts, colours=cols)

old = json.loads((OUT / "props_raw.json").read_text()) if ONLY and (OUT / "props_raw.json").exists() else {}
old.update(meta); (OUT / "props_raw.json").write_text(json.dumps(old, indent=1, sort_keys=True), encoding="ascii")
