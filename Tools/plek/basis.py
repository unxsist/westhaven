"""Shared by the scripts of the great buildings (Tools/plek), inside Blender. Geometry and slots come from the town kit
(Tools/stad/gereed.py) and the cruise ship (Tools/ship/kit.py): metres in the game's axes, x east, y south, z up.
Every part becomes Art/Plek/SM_Plek<Name>.fbx with stats.json; Tools/PlekArt.py brings them into /Game/Plek."""
import hashlib
import json
import sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent / "stad")]
from gereed import *
import gereed

ROOT = HERE.parents[1]
ART = ROOT / "Art" / "Plek"
BLACK, SNOWY = "#17191c", "#f3f4f2"
# slots that Tools/PlekArt.py makes, with the colour they have in the renders
OWN = dict(brugbol=None, staal=None, steen="#b9ab93", steenrond="#b9ab93", banier=None, vlagdoek=None, zeil=None, plek=None, rook="#ffffff", steenblok="#a99a84", kei="#8d857a", leien="#53627c", dak="#b5452f", plank="#8a5f3a", plankdonker="#5b3d26", doek=None, roest=None,
           schipachter=None, schipdek=None, schipdetail=None, schipromp=None, schipbinnen=None, schiptuig=None, schipzeil=None,
           golf="#d8dde0", beeld="#1d7fd0", fan=None, net="#ffffff", touw="#c9b48a", goud="#f0b93a", water="#3f8fb0", vlam="#ff9a30", schub=None)


def material(slot):
    m = bpy.data.materials.get(slot)
    if m:
        return m
    if slot not in OWN:
        return gereed.material(slot)
    m = bpy.data.materials.new(slot)
    m.use_nodes = True
    nt = m.node_tree
    b = nt.nodes["Principled BSDF"]
    v = nt.nodes.new("ShaderNodeVertexColor")
    v.layer_name = "col"
    if OWN[slot] is None:
        nt.links.new(v.outputs[0], b.inputs["Base Color"])
    else:
        c = nt.nodes.new("ShaderNodeRGB")
        c.outputs[0].default_value = (*[x ** 2.2 for x in rgb(OWN[slot])[:3]], 1)
        x = nt.nodes.new("ShaderNodeMix")
        x.data_type, x.blend_type = "RGBA", "MULTIPLY"
        x.inputs[0].default_value = 1
        nt.links.new(c.outputs[0], x.inputs[6])
        nt.links.new(v.outputs[0], x.inputs[7])
        nt.links.new(x.outputs[2], b.inputs["Base Color"])
    b.inputs["Roughness"].default_value = .8
    return m


def export(parts, fbx=True, loose=()):
    """Unchanged parts keep their file. `loose`: parts that are single sheets on purpose."""
    if shell_check(parts, loose) and fbx:
        raise SystemExit("SHELLS: faces turned inside out, no FBX written")
    file = ART / "stats.json"
    stats = json.loads(file.read_text()) if file.exists() else {}
    obs = {}
    for name in sorted(parts):
        p = parts[name].pack()
        if not p.mats:
            continue
        ob = to_blender(p, "SM_Plek" + name, material)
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
        print("PART %-18s %8d tris  %s  %s" % (name, p.tris(), " ".join(sorted(p.mats)), stats[name]["box"]), flush=True)
        path = ART / ("SM_Plek%s.fbx" % name)
        if fbx and (old != stats[name]["digest"] or not path.exists()):
            ART.mkdir(parents=True, exist_ok=True)
            bpy.ops.object.select_all(action="DESELECT")
            ob.select_set(True)
            bpy.context.view_layer.objects.active = ob
            bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, add_leaf_bones=False, object_types={"MESH"},
                                     bake_anim=False, path_mode="STRIP", mesh_smooth_type="OFF", colors_type="SRGB", use_custom_props=False)
    if fbx:
        file.write_text(json.dumps(stats, indent=1))
    return obs


def truss(part, A, B, up, h, n, r=.09, mat="paint", col=SNOWY, side=None):
    """A ladder of tubes from A to B: two chords `h` apart along `up`, zigzag between."""
    A, B, up = np.asarray(A, float), np.asarray(B, float), np.asarray(up, float)
    t = np.linspace(0, 1, n + 1)[:, None]
    lo, hi = A + (B - A) * t, A + (B - A) * t + up * h
    part.cyls([A, A + up * h], [B, B + up * h], r * 1.4, mat, col, 10)
    part.cyls(np.r_[lo[:-1:2], hi[1:-1:2]] if n % 2 == 0 else lo[:-1], np.r_[hi[1::2], lo[2::2]] if n % 2 == 0 else hi[1:], r, mat, col, 8)
    part.cyls(lo, hi, r * .8, mat, col, 8)
    return part


def bol_kleur(P, T):
    """Black where one of the twelve corners of an icosahedron is near: a football."""
    g = (1 + 5 ** .5) / 2
    V = unit(np.array([(0, a, b * g) for a in (-1, 1) for b in (-1, 1)] + [(a, b * g, 0) for a in (-1, 1) for b in (-1, 1)] + [(b * g, 0, a) for a in (-1, 1) for b in (-1, 1)]))
    d = (unit(P[T].mean(1)) @ V.T).max(1)
    return np.where((d > math.cos(math.radians(21.5)))[:, None], rgb(BLACK)[None], rgb("#ffffff")[None])


def voetbal(part, at, r, seg=48, rows=24, mat="gloss"):
    q = Part().ball((0, 0, 0), 1.0, mat, WHITE, seg, rows)
    for l in q.mats.values():
        for c in l:
            c[4] = bol_kleur(c[0], c[1]).astype(F)
    part.put(q, [at], scale=r)
    return part


def ster(r, k=.45, n=5, turn=PI / 2):
    a = turn + np.arange(2 * n) * PI / n
    q = np.where(np.arange(2 * n) % 2 == 0, r, r * k)
    return np.stack([q * np.cos(a), q * np.sin(a)], 1)


def gordijn(part, x0, x1, z0, z1, y, mat, nx, nz, col=WHITE, sag=0., wave=0.):
    """A sheet of cloth in the plane x-z, one sheet (its material shows both sides). UV: along, down from the top."""
    u, v = np.linspace(0, 1, nx + 1), np.linspace(0, 1, nz + 1)
    U, V = np.meshgrid(u, v, indexing="ij")
    P = np.stack([x0 + (x1 - x0) * U, np.full_like(U, y) + wave * np.sin(U * 9.) * V, z1 + (z0 - z1) * V - sag * np.sin(PI * U) * V], 2)
    part.sheet(P, mat, col, np.stack([U, V], 2), True)
    return part
