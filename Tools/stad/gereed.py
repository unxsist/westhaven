"""Shared by the scripts of the town kit (Tools/stad), inside Blender. The geometry comes from the kit of the cruise
ship (Tools/ship/kit.py, props.py): metres, x to the right of whoever looks at a front, y towards them, z up.
Every part becomes Art/Stad/SM_Stad<Name>.fbx; Tools/StadArt.py brings them into /Game/Island/Stad."""
import hashlib
import json
import math
import sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent / "rail"), str(HERE.parent / "ship")]
import bpy
import numpy as np
import look
from kit import *
import maker
from maker import Parts, shell_check, shoot, stage, place
import props
from props import curve, tone, greenery, parasol, chair, table, cone, bench, garland, bunting, light_plant, tub

ROOT = HERE.parents[1]
ART = ROOT / "Art" / "Stad"
FONT = str(next(p for p in (ROOT / "Art/Fonts/Barlow-ExtraBold.ttf", ROOT.parents[2] / "Art/Fonts/Barlow-ExtraBold.ttf") if p.exists()))
look.TEX = next(p for p in (ROOT / "Art/Ship/textures", ROOT.parents[2] / "Art/Ship/textures") if p.exists())
for o in list(bpy.data.objects):
    bpy.data.objects.remove(o)
UP = np.array([0, 0, 1.0])
RIGHT = np.array([1.0, 0, 0])
CREAM, GOLD, BROWN = "#fff3d8", "#f0b93a", "#6b4426"
# x to the right, y up, z towards the reader: what lies flat in the kit stands upright here
STAND = np.array([[1.0, 0, 0], [0, 0, 1.0], [0, 1.0, 0]])


def upright(part, outer, holes=(), y=0.0, thick=.05, mat="paint", col=WHITE, sidecol=None):
    """A plate that stands: outline in (x, z), its front at y."""
    q = Part()
    q.plate(np.asarray(outer, float), holes, 0, thick, mat, col, None, sidecol)
    part.put(q, [(0, y, 0)], R=STAND)
    return part


def ell(part, at, r, col, mat="gloss", seg=16, rows=10, R=None):
    """An ellipsoid."""
    q = Part().ball((0, 0, 0), 1.0, mat, col, seg, rows)
    M = np.diag(np.asarray(r, float))
    if R is not None:
        M = np.asarray(R) @ M
    n = Part()
    for m, l in q.mats.items():
        for P, T, N, U, C in l:
            P2 = P @ M.T + np.asarray(at, float)
            N2 = unit(N @ np.linalg.inv(M))
            n.add(m, P2, T, N2, U, C)
    part.merge(n)
    return part


def words(part, text, x, y, z, size, col, depth=.06, mat="glowpaint", glow=.75, wide=None, up=UP, right=RIGHT):
    """Letters on a front, their middle at x and z. `wide`: never wider than this."""
    V, T = lettering(text, size, depth, FONT, "CENTER", 1.02, 2)
    w = V[:, 0].max() - V[:, 0].min()
    s = 1.0 if wide is None or w <= wide else wide / w
    if s < 1:
        V[:, :2] *= s
    V[:, 0] -= (V[:, 0].max() + V[:, 0].min()) / 2
    V[:, 1] -= .345 * size * s
    P = np.array([x, y, z]) + V[:, :1] * right + V[:, 1:2] * up + V[:, 2:] * np.cross(up, right)
    # the sides of the letters dark: as white as their front they ran together into one white block from the pavement (24 December)
    n = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]])
    zij = np.abs(n[:, 2]) < .5 * np.linalg.norm(n, axis=1)
    kleur = np.tile(np.asarray(rgb(col, glow), float), (len(T), 1))
    kleur[zij, :3] *= (.24, .24, .28)
    kleur[zij, 3] = 1.                                         # and without light of their own
    part.add(mat, P, T[:, ::-1], None, None, kleur)
    return w * s


def bulbs(part, pts, r=.05, col="#ffe2a0", mat="lamp"):
    part.put(Part().ball((0, 0, 0), r, mat, rgb(col), 8, 5), np.asarray(pts, float))
    return part


def line_points(outline, step):
    """Points at even distances along a closed outline (n,2)."""
    o = np.asarray(outline, float)
    o = np.vstack([o, o[:1]])
    L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(o, axis=0), axis=1))])
    n = max(3, int(round(L[-1] / step)))
    s = np.arange(n) / n * L[-1]
    return np.column_stack([np.interp(s, L, o[:, 0]), np.interp(s, L, o[:, 1])])


@__import__("functools").lru_cache(None)
def bloem():
    f = Part()
    for k in range(6):
        a = k * PI / 3
        q = lambda r, v, z: (r * math.cos(a + v), r * math.sin(a + v), z)
        f.add("leaf", [q(.012, 0, 0), q(.055, -.50, .03), q(.085, 0, .045), q(.055, .50, .03)], [(0, 1, 2), (0, 2, 3)], None, None, rgb(WHITE))
    h = circle(0, 0, .024, 6)
    f.add("paint", np.r_[np.column_stack([h, np.full(6, .014)]), [(0, 0, .034)]], [(i, (i + 1) % 6, 6) for i in range(6)], None, None, rgb("#fdc92a"))
    return f


@__import__("functools").lru_cache(None)
def blaadje():
    """One leaf, 1 long along +x, folded along its middle."""
    P = [(0, 0, 0), (.45, .24, .05), (1, 0, -.10), (.45, -.24, .05), (.45, 0, 0)]
    f = Part()
    f.add("leaf", P, [(0, 4, 1), (4, 2, 1), (0, 3, 4), (4, 3, 2)], None, None, rgb(WHITE))
    return f


def groen(part, lo, hi, n, rng, size=.13, cols=("#3f7a2c", "#5c9a38", "#79b548"), droop=0.):
    """A cushion of leaves inside a box."""
    lo, hi = np.asarray(lo, float), np.asarray(hi, float)
    m, h = (lo + hi) / 2, (hi - lo) / 2
    d = unit(rng.normal(size=(n, 3)))
    d[:, 2] = np.where(d[:, 2] < -.2, -d[:, 2], d[:, 2])
    r = rng.uniform(.65, 1.0, n)[:, None]
    # a rounded box: push the sphere out to the box
    k = 1 / np.maximum(np.abs(d).max(1, keepdims=True), 1e-6)
    p = m + h * d * (1 + (k - 1) * .75) * r
    out = unit(d * [1, 1, .6] + rng.normal(size=(n, 3)) * .5 - [0, 0, droop])
    side = unit(np.cross(rng.normal(size=(n, 3)), out))
    R = np.stack([out, side, np.cross(out, side)], 2)
    flipz = R[:, 2, 2] < 0
    R[flipz, :, 1:] *= -1
    c = np.array([rgb(c)[:3] for c in cols])[rng.integers(0, len(cols), n)] * rng.uniform(.8, 1.2, (n, 1)) * (.62 + .38 * np.clip((p[:, 2:] - lo[2]) / max(.01, hi[2] - lo[2]), 0, 1))
    part.put(blaadje(), p, R=R, scale=size * rng.uniform(.75, 1.3, n), tint={"leaf": np.clip(c, 0, 1)})
    return part


def bloesem(part, lo, hi, n, rng, cols, size=1.0):
    """Flowers on top and in front of a cushion."""
    lo, hi = np.asarray(lo, float), np.asarray(hi, float)
    p = rng.uniform(lo, hi, (n, 3))
    c = np.array([rgb(c)[:3] for c in cols])[rng.integers(0, len(cols), n)]
    face = unit(np.column_stack([rng.normal(0, .35, n), rng.uniform(.1, .9, n), rng.uniform(.4, 1, n)]))
    s = unit(np.cross(np.tile([1.0, .1, 0], (n, 1)), face))
    R = np.stack([np.cross(s, face), s, face], 2)
    part.put(bloem(), p, R=R, scale=size * rng.uniform(.9, 1.5, n), tint={"leaf": c})
    return part


def bloembak(part, x0, x1, y0, y1, z, h, rng, col="#7a4a2a", cols=("#ff5f8f", "#ffd23f", "#ffffff", "#e8362f"), full=1.0, mat="paint"):
    """A trough of flowers. y1 is the side the street sees."""
    part.box(x0, x1, y0, y1, z, z + h, mat, col, .015)
    a = (x1 - x0) * max(.2, y1 - y0)
    groen(part, (x0, y0 - .02, z + h - .08), (x1, y1 + .06, z + h + .20), int(150 * a * full + 14), rng, .13)
    bloesem(part, (x0 + .03, (y0 + y1) / 2 - .05, z + h + .05), (x1 - .03, y1 + .08, z + h + .26), int(46 * a * full + 8), rng, cols)
    return part


def plaatje(name):
    """The picture a slot shows in the renders."""
    kind, nr = name[:4], name[4:]
    folder = ROOT.parent / "beelden"
    f = dict(ruit="w", post="p", muur="m").get(kind)
    return folder / ("%s%s.png" % (f, nr)) if f and nr.isdigit() else None


def material(slot):
    m = bpy.data.materials.get(slot)
    if m:
        return m
    pic = plaatje(slot)
    if pic is None and slot in look.TABLE:
        return look.material(slot)
    m = bpy.data.materials.new(slot)
    m.use_nodes = True
    nt = m.node_tree
    b = nt.nodes["Principled BSDF"]
    if pic is not None and pic.exists():
        t = nt.nodes.new("ShaderNodeTexImage")
        t.image = bpy.data.images.load(str(pic), check_existing=True)
        nt.links.new(t.outputs[0], b.inputs["Base Color"])
        nt.links.new(t.outputs[0], b.inputs["Emission Color"])
        b.inputs["Emission Strength"].default_value = .5
        b.inputs["Roughness"].default_value = .1
    elif slot == "kamer":
        b.inputs["Base Color"].default_value = (.05, .07, .09, 1)
        b.inputs["Roughness"].default_value = .05
    else:
        v = nt.nodes.new("ShaderNodeVertexColor")
        v.layer_name = "col"
        nt.links.new(v.outputs[0], b.inputs["Base Color"])
        b.inputs["Roughness"].default_value = .8
    return m


def export(parts, fbx=True, only=None):
    """Every part becomes SM_Stad<name>. Unchanged parts keep their file."""
    if shell_check(parts) and fbx:
        raise SystemExit("SHELLS: faces turned inside out, no FBX written")
    file = ART / "stats.json"
    stats = json.loads(file.read_text()) if file.exists() else {}
    obs = {}
    for name in sorted(parts):
        p = parts[name].pack()
        if not p.mats:
            continue
        ob = to_blender(p, "SM_Stad" + name, material)
        obs[name] = ob
        P = np.concatenate([c[0][np.unique(c[1])] for l in p.mats.values() for c in l])
        h = hashlib.sha1()
        for m in sorted(p.mats):
            for c in p.mats[m]:
                h.update(m.encode())
                for a in c:
                    if a is not None:
                        h.update(np.ascontiguousarray(a).tobytes())
        old = stats.get(name, {}).get("digest")
        stats[name] = dict(tris=p.tris(), slots=sorted(p.mats), box=[round(float(v), 3) for v in (*P.min(0), *P.max(0))], digest=h.hexdigest())
        print("PART %-18s %8d tris  %s" % (name, p.tris(), " ".join(sorted(p.mats))), flush=True)
        path = ART / ("SM_Stad%s.fbx" % name)
        if fbx and (old != stats[name]["digest"] or not path.exists()):
            ART.mkdir(parents=True, exist_ok=True)
            path.unlink(missing_ok=True)      # on the Windows PC a file may be shared with other copies: a new one, never written into the old
            bpy.ops.object.select_all(action="DESELECT")
            ob.select_set(True)
            bpy.context.view_layer.objects.active = ob
            bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, add_leaf_bones=False, object_types={"MESH"},
                                     bake_anim=False, path_mode="STRIP", mesh_smooth_type="OFF", colors_type="SRGB", use_custom_props=False)
    if fbx:
        file.unlink(missing_ok=True)
        file.write_text(json.dumps(stats, indent=1))
    print("TOTAL %d tris, %d meshes" % (sum(s["tris"] for s in stats.values()), len(stats)), flush=True)
    return obs
