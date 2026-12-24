"""The base of the models of the long adventure: Part of the ship's kit for what is made, clay (Tools/hero/geo.py, fields of distance)
for what grew. Everything in the game's axes: x east, y south, z up, metres; what belongs to the volcano stands round the middle of the crater.
Output: Art/Tocht/SM_Tocht<Name>.fbx and stats/<Name>.json; Tools/TochtArt.py brings them into /Game/Island/Tocht.
The fourth number of a colour: how much it glows (1: not at all, as everywhere in this kit: 1-glow)."""
import hashlib, json, math, sys
from pathlib import Path
import numpy as np
HIER = Path(__file__).resolve().parent
ROOT = HIER.parents[1]
sys.path[:0] = [str(HIER), str(ROOT / "Tools/ship"), str(ROOT / "Tools/hero")]
import kit
from kit import Part, rgb, unit, rotx, roty, rotz, along, to_blender, F
import geo
sys.path[:] = [str(HIER)] + [q for q in sys.path if q != str(HIER)]
PI = math.pi
UIT = ROOT / "Art" / "Tocht"
MAAT = json.loads((HIER / "maat.json").read_text())
KLAD = False                       # a quick draft: coarser clay


def sm(x):
    x = np.clip(x, 0., 1.)
    return x * x * (3 - 2 * x)


def ramp(x, a, b):
    return sm((np.asarray(x, float) - a) / (b - a))


def meng(a, b, t):
    t = np.asarray(t, np.float32)[..., None]
    return np.asarray(a, np.float32) * (1 - t) + np.asarray(b, np.float32) * t


def kleur(c):
    return rgb(c)[:3] if isinstance(c, str) else np.asarray(c, np.float32)[:3]


class Ruis:
    """Quick soft noise at loose points: n(P, size) from -1 to 1, a few octaves."""
    def __init__(s, seed):
        s.n = geo.Noise(seed)

    def __call__(s, P, maat, o=1):
        q = np.asarray(P, np.float32) / maat + 100.
        return s.n(q) if o == 1 else s.n.fbm(q, o)


def cellen(P, seed=0, vlak=False):
    """Worley: distance to the nearest and the second nearest seed of a unit grid, and which one it is. vlak: also a slanting face for every cell, -1 to 1, as rock breaks."""
    P = np.asarray(P, np.float32)
    B = np.floor(P).astype(np.int64)
    d1, d2, wie = np.full(len(P), 9., np.float32), np.full(len(P), 9., np.float32), np.zeros(len(P), np.int64); rel = np.zeros((len(P), 3), np.float32)
    for i in (-1, 0, 1):
        for j in (-1, 0, 1):
            for k in (-1, 0, 1):
                c = B + (i, j, k)
                h = (c[:, 0] * 73856093 ^ c[:, 1] * 19349663 ^ c[:, 2] * 83492791 ^ seed * 2654435761) & 0x7fffffff
                r = np.stack([(h % 1021) / 1021., (h // 1021 % 1031) / 1031., (h // 1052651 % 1021) / 1021.], 1).astype(np.float32)
                d = np.sqrt((((c + r) - P) ** 2).sum(1))
                b = d < d1
                d2 = np.where(b, d1, np.minimum(d2, d))
                wie = np.where(b, h, wie)
                if vlak: rel = np.where(b[:, None], P - (c + r), rel)
                d1 = np.where(b, d, d1)
    if vlak:
        n = np.stack([np.sin(wie * .7311), np.sin(wie * 1.3177 + 1.), np.sin(wie * .3713 + 2.)], 1); return d1, d2, wie, (rel * n).sum(1) / np.maximum(.3, np.linalg.norm(n, axis=1)) * 1.6
    return d1, d2, wie


def glad(V, T, keer=1):
    """Laplace: rounds off what the grid left behind."""
    n = len(V)
    E = np.concatenate([T[:, [0, 1]], T[:, [1, 2]], T[:, [2, 0]]])
    c = np.bincount(E[:, 0], minlength=n) + np.bincount(E[:, 1], minlength=n)
    for _ in range(keer):
        W = np.stack([np.bincount(E[:, 0], V[E[:, 1], k], n) + np.bincount(E[:, 1], V[E[:, 0], k], n) for k in range(3)], 1) / np.maximum(c, 1)[:, None]
        V = V + (W - V) * .5
    return V


def klei(f, voxel, driehoeken, schaal=10., los=.02, keer=1):
    """A field (geo.Field, in units of `schaal` metres) to a skin of at most so many triangles. Returns V (metres), T, N and how open each corner lies (0 deep, 1 free)."""
    v = voxel / schaal * (2.2 if KLAD else 1.)
    D, lo = f.grid(v, band=max(.05, v * 3))
    V, T = geo.to_mesh(D, lo, v)
    V, T = geo.keep_big(V, T, los)
    V = glad(V, T, keer)
    want = driehoeken // (5 if KLAD else 1)
    if len(T) > want:
        V, T = minder(V, T, want)
    open_ = np.ones(len(V), np.float32)
    n0 = np.array(D.shape)
    def lees(P):
        q = (P - lo) / v
        i = np.clip(np.floor(q).astype(int), 0, n0 - 2)
        t = np.clip(q - i, 0, 1)
        uit = 0.
        for a in (0, 1):
            for b in (0, 1):
                for c in (0, 1):
                    uit = uit + D[i[:, 0] + a, i[:, 1] + b, i[:, 2] + c] * (t[:, 0] if a else 1 - t[:, 0]) * (t[:, 1] if b else 1 - t[:, 1]) * (t[:, 2] if c else 1 - t[:, 2])
        return uit
    band = float(D.max())
    N = geo.vertex_normals(V, T)
    if (lees(V + N * v) - lees(V - N * v)).mean() < 0:                     # the corners run the other way round than in this kit: faces look along cross(b-a, c-a), outwards
        T, N = T[:, ::-1], -N
    for h in (.35 * band, .9 * band):
        open_ = np.minimum(open_, np.clip(lees(V + N * h) / h, 0, 1))
    return V * schaal, T, N, open_


def minder(V, T, want):
    import bpy
    me = bpy.data.meshes.new("m")
    me.vertices.add(len(V)); me.vertices.foreach_set("co", np.asarray(V, np.float32).ravel())
    me.loops.add(3 * len(T)); me.loops.foreach_set("vertex_index", np.asarray(T, np.int32).ravel())
    me.polygons.add(len(T)); me.polygons.foreach_set("loop_start", np.arange(0, 3 * len(T), 3, dtype=np.int32))
    me.update(calc_edges=True)
    ob = bpy.data.objects.new("m", me); bpy.context.scene.collection.objects.link(ob)
    m = ob.modifiers.new("d", "DECIMATE"); m.ratio = want / len(T); m.use_collapse_triangulate = True
    e = ob.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()
    e.calc_loop_triangles()
    P = np.empty(3 * len(e.vertices), np.float32); e.vertices.foreach_get("co", P)
    Q = np.empty(3 * len(e.loop_triangles), np.int32); e.loop_triangles.foreach_get("vertices", Q)
    P, Q = P.reshape(-1, 3).astype(np.float64), Q.reshape(-1, 3)
    bpy.data.objects.remove(ob, do_unlink=True); bpy.data.meshes.remove(me)
    return P, Q


def huid(p, mat, V, T, N, C, om=False, uv=None):
    """A skin with a colour (and glow) at every corner into a part. om: turn the faces round (after a map that mirrors)."""
    V, T, N, C = np.asarray(V, float), np.asarray(T), np.asarray(N, float), np.asarray(C, np.float32)
    if om:
        T = T[:, ::-1]
    p.add(mat, V, T, N[T], None if uv is None else np.asarray(uv, np.float32)[T], C[T])
    return p


def kristal(p, at, op, h, r, col, mat="kristal", kant=6, seed=0, gloed=.6, punt=.36):
    """One crystal: a prism of `kant` sides with a slanting point; op: the way it grows."""
    g = np.random.default_rng(seed)
    a = np.arange(kant) / kant * 2 * PI + g.uniform(0, 1) + g.uniform(-.12, .12, kant)
    k = r * g.uniform(.86, 1.1, kant)
    ring = lambda s, z: np.column_stack([np.cos(a) * k * s, np.sin(a) * k * s, np.broadcast_to(z, (kant,))])
    top = h * (1 - punt) + g.uniform(-.06, .06, kant) * h
    P = np.concatenate([ring(.80, -.18 * h), ring(1., .22 * h), ring(.94, top), [[g.uniform(-.2, .2) * r, g.uniform(-.2, .2) * r, h]]])
    T = []
    for i in range(kant):
        j = (i + 1) % kant
        for l in (0, 1):
            b = l * kant
            T += [[b + i, b + j, b + kant + j], [b + i, b + kant + j, b + kant + i]]
        T.append([2 * kant + i, 2 * kant + j, 3 * kant])
    R = along((0, 0, 0), op)
    P = P @ R.T + np.asarray(at, float)
    c = kleur(col)
    C = np.zeros((3 * kant + 1, 4), np.float32)
    for l, s in enumerate((.55, .92, 1.12)):
        C[l * kant:(l + 1) * kant, :3] = np.clip(c * s, 0, 1)
    C[-1, :3] = np.clip(c * 1.35 + .12, 0, 1)
    C[:, 3] = 1 - gloed
    T = np.array(T)
    p.add(mat, P, T, None, None, C[T])
    return p


def tros(p, at, op, h, n, col, seed=0, wijd=.55, mat="kristal", gloed=.6, dik=.16):
    """A bunch of them round one place."""
    g = np.random.default_rng(seed)
    op = unit(np.asarray(op, float))
    x = unit(np.cross(op, (0, 0, 1.) if abs(op[2]) < .9 else (1., 0, 0)))
    y = np.cross(op, x)
    cols = col if isinstance(col, (list, tuple)) else [col]
    for i in range(n):
        a, d = g.uniform(0, 2 * PI), (0 if i == 0 else g.uniform(.25, 1.) * wijd)
        s = h * (1. if i == 0 else g.uniform(.35, .78) * (1 - .25 * d))
        w = np.cos(a) * x + np.sin(a) * y
        kristal(p, np.asarray(at, float) + w * d * h * .42, op + w * d * .95, s, s * dik * g.uniform(.85, 1.25), cols[g.integers(0, len(cols))], mat, 6 if g.random() < .8 else 5, int(g.integers(1 << 30)), gloed)
    return p


def pool(r, graden, z=0.):
    a = np.radians(graden)
    return np.stack(np.broadcast_arrays(r * np.cos(a), r * np.sin(a), z), -1)


def tabel(naam, graden):
    t = np.asarray(MAAT[naam])
    g = np.asarray(graden, float) % 360.
    i = np.floor(g).astype(int)
    return t[i % 360] + (t[(i + 1) % 360] - t[i % 360]) * (g - i)


TEGEL = 4.                         # metres: what a repeating picture spans when a model says nothing about it


def schrijf(parts, fbx=True, map_=None):
    """Writes what changed. Returns {name: object}."""
    import bpy
    A = Path(map_) if map_ else UIT
    (A / "stats").mkdir(parents=True, exist_ok=True)
    kleuren = {}
    def mat(slot):
        if slot not in kleuren:
            m = bpy.data.materials.new(slot); m.use_nodes = True
            nt = m.node_tree; b = nt.nodes["Principled BSDF"]
            v = nt.nodes.new("ShaderNodeVertexColor"); v.layer_name = "col"
            nt.links.new(v.outputs["Color"], b.inputs["Base Color"])
            b.inputs["Roughness"].default_value = dict(kristal=.12, lava=.6, oog=.05, metaal=.35).get(slot, .82)
            mul = nt.nodes.new("ShaderNodeMath"); mul.operation = "MULTIPLY_ADD"; mul.inputs[1].default_value = -dict(kristal=2.2, lava=9., rots=7., huid=3.).get(slot, 4.); mul.inputs[2].default_value = -mul.inputs[1].default_value
            nt.links.new(v.outputs["Alpha"], mul.inputs[0])
            nt.links.new(v.outputs["Color"], b.inputs["Emission Color"]); nt.links.new(mul.outputs[0], b.inputs["Emission Strength"])
            kleuren[slot] = m
        return kleuren[slot]
    obs = {}
    for naam in sorted(parts):
        p = parts[naam].pack()
        h = hashlib.sha1()
        for m in sorted(p.mats):
            for c in p.mats[m]:
                h.update(m.encode())
                for a in c:
                    if a is not None:
                        h.update(np.ascontiguousarray(a).tobytes())
        file = A / "stats" / (naam + ".json")
        P = np.concatenate([c[0][np.unique(c[1])] for l in p.mats.values() for c in l])
        if not np.isfinite(P).all():
            print("BAD", naam, "numbers"); continue
        new = dict(tris=p.tris(), slots=sorted(p.mats), box=[round(float(v), 3) for v in (*P.min(0), *P.max(0))], digest=h.hexdigest())
        old = json.loads(file.read_text()) if file.exists() else {}
        path = A / ("SM_Tocht%s.fbx" % naam)
        print("PART %-14s %8d tris %s %s" % (naam, p.tris(), new["box"], " ".join(new["slots"])), flush=True)
        if fbx and old.get("digest") == new["digest"] and path.exists():
            continue
        ob = to_blender(p, "SM_Tocht" + naam, mat)
        obs[naam] = ob
        if fbx:
            bpy.ops.object.select_all(action="DESELECT"); ob.select_set(True); bpy.context.view_layer.objects.active = ob
            path.unlink(missing_ok=True); file.unlink(missing_ok=True)      # hard links: never write into somebody else's copy
            bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, add_leaf_bones=False, object_types={"MESH"}, bake_anim=False, path_mode="STRIP", mesh_smooth_type="OFF", colors_type="SRGB", use_custom_props=False)
            file.write_text(json.dumps(new, indent=1))
    return obs
