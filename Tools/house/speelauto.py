"""His toy cars, made again from the real rides: the low body with its wheels under it and its rotor on top, the stripes and letters of the paint
in the corner colours (a triangle is cut smaller where the picture on it changes), and a lacquer that is seen from both sides, so that nobody looks
through a slit of the bonnet at the floor. Two sizes: toy_* for what he stands next to, mini_* for the shelves.
blender -b -t 1 --factory-startup --python Tools/house/speelauto.py -- <Art/Mods> [Raptor,Mini]     writes Art/House/Props/{toy,mini}_*.npz, props.json, minis.json"""
import bpy, json, sys
from pathlib import Path
import numpy as np
a = sys.argv[sys.argv.index("--") + 1:]; MODS = Path(a[0]).resolve(); ONLY = set(a[1].split(",")) if len(a) > 1 else None
OUT = Path(__file__).resolve().parents[2] / "Art" / "House"
SIZES = {"toy": (.0065, 30000), "mini": (.014, 17000)}                                    # smallest edge (of the length) and most triangles


def lin(h):
    h = h.lstrip("#"); c = np.array([int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)]); return np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)


def load(path, want=None):
    """[(material, P, N, UV)] of a file, corners of triangles, metres; want: at most so many triangles."""
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=str(path)); bpy.context.view_layer.update(); out = []
    obs = [o for o in bpy.context.scene.objects if o.type == "MESH"]; total = sum(len(o.data.polygons) for o in obs)
    for o in obs:
        if want and total > want * 1.2:
            m = o.modifiers.new("d", "DECIMATE"); m.ratio = want / total; m.use_collapse_triangulate = True
        me = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); me.calc_loop_triangles(); n = len(me.loop_triangles)
        if not n:
            continue
        v = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get("co", v); v = v.reshape(-1, 3); li = np.empty(n * 3, np.int32); me.loop_triangles.foreach_get("loops", li)
        vi = np.empty(len(me.loops), np.int32); me.loops.foreach_get("vertex_index", vi); mi = np.empty(n, np.int32); me.loop_triangles.foreach_get("material_index", mi)
        nn = np.empty(len(me.loops) * 3, np.float32); me.corner_normals.foreach_get("vector", nn); nn = nn.reshape(-1, 3); uv = np.zeros((len(me.loops), 2), np.float32)
        if me.uv_layers:
            q = np.empty(len(me.loops) * 2, np.float32); me.uv_layers[0].uv.foreach_get("vector", q); uv = q.reshape(-1, 2)
        M = np.array(o.matrix_world); P = v[vi[li]] @ M[:3, :3].T + M[:3, 3]; N = nn[li] @ np.linalg.inv(M[:3, :3]); N /= np.maximum(1e-9, np.linalg.norm(N, axis=1))[:, None]
        for k in np.unique(mi):
            s = np.repeat(mi == k, 3); mt = o.material_slots[k].material.name if len(o.material_slots) > k and o.material_slots[k].material else "none"; out.append((mt, P[s], N[s], uv[li][s]))
    return out


class Paint:
    """What colour a point of a material has: the picture under it, or the plain colour of its kind."""
    def __init__(self, folder, info):
        self.dir, self.info, self.pics = folder, info, {}; self.spec = {self.key(m["slot"]): m for m in info["materials"]}

    @staticmethod
    def key(n):
        return "".join(c for c in n.split(".")[0].lower() if c.isalnum())

    def picture(self, name):
        if name not in self.pics:
            p = self.dir / name; self.pics[name] = None
            if p.exists():
                im = bpy.data.images.load(str(p)); w, h = im.size; px = np.empty(w * h * 4, np.float32); im.pixels.foreach_get(px); px = px.reshape(h, w, 4)[..., :3]
                while min(px.shape[:2]) >= 1024:
                    px = px[:px.shape[0] // 2 * 2, :px.shape[1] // 2 * 2]; px = (px[::2, ::2] + px[1::2, ::2] + px[::2, 1::2] + px[1::2, 1::2]) / 4
                self.pics[name] = px
        return self.pics[name]

    def of(self, mat):
        s = self.spec.get(self.key(mat), {}); kd = s.get("kind", ""); i = self.info
        base = {"paint": lin(i.get("default_paint") or "#C0C0C0"), "paint2": lin(i.get("default_paint2") or "#303030"), "glass": lin("#10181d"), "rubber": lin("#101012"), "chrome": lin("#c9ccd0"), "rim": lin("#a4a8ae"), "trim": lin("#17181a"), "emissive": lin("#e8e6df")}.get(kd, lin(s.get("color") or "#808080"))
        pic = self.picture(s["texture"]) if s.get("texture") and kd not in ("glass", "rubber") else None; tint = base if kd in ("paint", "paint2") else np.ones(3)

        def at(uv):
            if pic is None:
                return np.broadcast_to(base, (*uv.shape[:-1], 3))
            h, w = pic.shape[:2]; c = pic[np.floor((uv[..., 1] % 1) * h).astype(int) % h, np.floor((uv[..., 0] % 1) * w).astype(int) % w].astype(float)
            return np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4) * tint
        return at, pic is not None, "Plain" if kd == "rubber" else "Lak"


def cut(P, N, U, at, least, room):
    """Triangles are cut in four where the picture changes more than their corners tell."""
    P, N, U = (x.reshape(-1, 3, x.shape[-1]).astype(float) for x in (P, N, U)); done = []; left = room
    for turn in range(8):
        c = at(U) ** .45; m = [(U[:, i] + U[:, (i + 1) % 3]) / 2 for i in range(3)] + [U.mean(1)]
        off = np.max([np.abs(at(m[i]) ** .45 - ((c[:, i] + c[:, (i + 1) % 3]) / 2 if i < 3 else c.mean(1))).max(1) for i in range(4)], 0)
        edge = np.max([np.linalg.norm(P[:, i] - P[:, (i + 1) % 3], axis=1) for i in range(3)], 0); go = (off > .10) & (edge > least)
        if turn == 7 or go.sum() * 3 > left:                                                # the greatest first
            order = np.argsort(-(edge * go)); go2 = np.zeros(len(go), bool); go2[order[:max(0, left // 3) if turn < 7 else 0]] = True; go &= go2
        done.append((P[~go], N[~go], U[~go])); left -= int(go.sum()) * 3
        if not go.any():
            break
        four = []
        for x in (P[go], N[go], U[go]):
            q = [(x[:, i] + x[:, (i + 1) % 3]) / 2 for i in range(3)]; four.append(np.concatenate([np.stack(t, 1) for t in ((x[:, 0], q[0], q[2]), (q[0], x[:, 1], q[1]), (q[2], q[1], x[:, 2]), (q[0], q[1], q[2]))]))
        P, N, U = four
    P, N, U = (np.concatenate([d[i] for d in done]) for i in range(3)); inner = U + (U.mean(1, keepdims=True) - U) * .12
    return P.reshape(-1, 3), N.reshape(-1, 3), at(inner).reshape(-1, 3)


table = json.loads((OUT / "props.json").read_text()); minis = json.loads((OUT / "minis.json").read_text())
for name in sorted(n for n in table["props"] if n.startswith("toy_")):
    v = name[4:]; d = MODS / v
    if ONLY and v not in ONLY or not (d / "manifest.json").exists():
        continue
    info = json.loads((d / "manifest.json").read_text(encoding="utf8")); paint = Paint(d, info); parts = load(d / ("SM_%s_Low.fbx" % v)); f = info["files"]
    def place(some, at, yaw=0., wide=1., big=1.):
        c, s = np.cos(yaw), np.sin(yaw); R = np.array([[c, -s, 0], [s, c, 0], [0, 0, 1.]]); return [(m, (P * (big, wide, big)) @ R.T + at, N @ R.T, U) for m, P, N, U in some]
    if info.get("wheels") and "wheel_low" in f:
        w = load(d / f["wheel_low"]); r = info["wheel_radius"]; back = info.get("wheel_radius_rear") or r; width = (info.get("wheel_width_rear") or info["wheel_width"]) / info["wheel_width"]
        for (x, y, z), n in zip(info["wheels"], info["wheel_names"]):
            rear = "f" not in n; parts += place(w, (x, y, z), 0. if y > 0 else np.pi, width if rear else 1., back / r if rear else 1.)
    for k in ("rotor", "tail_rotor"):
        g = f.get(k.replace("_", ""), f.get(k))
        if info.get(k) and g:
            parts += place(load(d / g, 1800), info[k]["hub"])
    P = np.concatenate([p[1] for p in parts]); lo, hi = P.min(0), P.max(0); L = info["length"]; mid = np.array([(info["bounds_min"][0] + info["bounds_max"][0]) / 2, 0., lo[2]]); size = [L, info["width"], float(hi[2] - lo[2])]
    raw = sum(len(p[1]) // 3 for p in parts); textured = sum(len(p[1]) // 3 for p in parts if paint.of(p[0])[1])
    for kind, (least, cap) in SIZES.items():
        by = {}
        for m, P, N, U in parts:
            at, pic, slot = paint.of(m)
            if pic and textured:
                P, N, C = cut(P, N, U, at, least * L, int((cap - raw) * (len(P) / 3) / textured) if cap > raw else 0)
            else:
                C = np.array(at(U))
            by.setdefault(slot, []).append((P, N, C))
        keep = {}; slots = sorted(by)
        for i, s in enumerate(slots):
            P, N, C = (np.concatenate([x[j] for x in by[s]]) for j in range(3)); keep["P%d" % i] = ((P - mid) * (1, -1, 1)).astype(np.float32); keep["N%d" % i] = (N * (1, -1, 1)).astype(np.float32)
            keep["U%d" % i] = np.zeros((len(P), 2), np.float32); keep["C%d" % i] = np.clip(C, 0, 1).astype(np.float32)
        n = "%s_%s" % (kind, v); p = OUT / "Props" / (n + ".npz"); p.unlink(missing_ok=True); np.savez_compressed(p, **keep); spec = dict(size=[round(float(x), 3) for x in size], slots=slots)
        (table["props"] if kind == "toy" else minis)[n] = spec; print("AUTO %s raw %d -> %d" % (n, raw, sum(len(keep[q]) // 3 for q in keep if q[0] == "P")), flush=True)
for p, t in (("props.json", table), ("minis.json", minis)):
    (OUT / p).unlink(missing_ok=True); (OUT / p).write_text(json.dumps(t, indent=1, sort_keys=True), encoding="ascii")
