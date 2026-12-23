"""Shared by Tools/rail/build.py and Tools/space/build.py, inside Blender: kit Parts (Tools/ship/kit.py) become meshes,
FBX files for Unreal (Art/<Kind>/SM_<Kind><Name>.fbx with stats.json, imported by Tools/ImportKit.py) and photographs.
They wear the materials of the cruise ship (Tools/ship/look.py), so Unreal needs no new materials."""
import hashlib
import json
import math
import sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
SHIP = HERE.parent / "ship"
sys.path.insert(0, str(SHIP))
import bpy
import numpy as np
from mathutils import Vector
import look
from kit import *

ROOT = HERE.parents[1]


class Parts(dict):
    def __missing__(self, k):
        self[k] = Part()
        return self[k]


def shells(part):
    """Faces turned inside out. Every piece of the part that is closed (each edge walked once each way) must
    enclose a positive volume, like a plain box; a piece where two faces walk the same edge the same way has
    mixed winding. Returns [(what, triangles, volume, centre)]."""
    tris = []
    for l in part.mats.values():
        for c in l:
            tris.append(c[0][c[1]])
    if not tris:
        return []
    Q = np.concatenate(tris).astype(np.float64)                     # (m,3,3)
    key = np.round(Q.reshape(-1, 3) * 1e4).astype(np.int64)
    _, vid = np.unique(key, axis=0, return_inverse=True)
    vid = vid.reshape(-1, 3)
    m = len(vid)
    parent = np.arange(m)

    def find(a):
        while parent[a] != a:
            parent[a] = parent[parent[a]]
            a = parent[a]
        return a
    uses = {}
    for t in range(m):
        for k in range(3):
            a, b = vid[t, k], vid[t, (k + 1) % 3]
            if a != b:
                uses.setdefault((a, b) if a < b else (b, a), []).append(t)
    # only an edge between exactly two faces joins them: separate boxes that touch stay separate pieces
    for e, ts in uses.items():
        if len(ts) == 2:
            ra, rb = find(ts[0]), find(ts[1])
            if ra != rb:
                parent[ra] = rb
    roots = np.array([find(t) for t in range(m)])
    out = []
    for r in np.unique(roots):
        idx = np.nonzero(roots == r)[0]
        if len(idx) < 4:
            continue
        directed = {}
        for t in idx:
            for k in range(3):
                e = (vid[t, k], vid[t, (k + 1) % 3])
                if e[0] != e[1]:
                    directed[e] = directed.get(e, 0) + 1
        twice = sum(1 for e, n in directed.items() if n > 1 and len(uses[(min(e), max(e))]) == 2)
        closed = all(directed.get((b, a), 0) == n for (a, b), n in directed.items())
        vol = _volume(Q[idx])
        centre = Q[idx].reshape(-1, 3).mean(0)
        if twice:
            out.append(("mixed", len(idx), vol, centre))
        elif closed and vol * _BOX_SIGN < -1e-6:
            out.append(("inverted", len(idx), vol, centre))
    return out


def _volume(Q):
    return float(np.einsum("ij,ij->i", Q[:, 0], np.cross(Q[:, 1], Q[:, 2])).sum() / 6)


_BOX_SIGN = None


def shell_check(parts, allow=()):
    """Stops the build when a mesh has pieces turned inside out (see shells)."""
    global _BOX_SIGN
    if _BOX_SIGN is None:
        b = Part().box(0, 1, 0, 1, 0, 1, "paint", WHITE, 0).pack()
        _BOX_SIGN = np.sign(_volume(np.concatenate([c[0][c[1]] for l in b.mats.values() for c in l]).astype(np.float64)))
    bad = 0
    for name in sorted(parts):
        for what, n, vol, c in shells(parts[name].pack()):
            if name in allow:
                continue
            bad += 1
            print("SHELL %-16s %-8s %5d tris, volume %9.3f, near %.1f %.1f %.1f" % (name, what, n, vol, *c), flush=True)
    print("SHELLS %d bad pieces" % bad, flush=True)
    return bad


def export(kind, parts, origins, fbx=True, inside=()):
    """Every part becomes SM_<kind><name>. Returns the Blender objects by name. Refuses to write FBX files
    while any part has faces turned inside out."""
    art = ROOT / "Art" / kind
    if shell_check(parts) and fbx:
        raise SystemExit("SHELLS: faces turned inside out, no FBX written")
    stats, obs = {}, {}
    for name in sorted(parts):
        p = parts[name].pack()
        if not p.mats:
            continue
        for m in p.mats:
            assert m in look.TABLE, "%s uses %s, which the ship does not have" % (name, m)
        origin = origins.get(name, (0, 0, 0))
        ob = to_blender(p, "SM_%s%s" % (kind, name), look.material, origin)
        obs[name] = ob
        P = np.concatenate([c[0][np.unique(c[1])] for l in p.mats.values() for c in l]) - np.asarray(origin)
        h = hashlib.sha1(repr(origin).encode())
        for m in sorted(p.mats):
            for c in p.mats[m]:
                h.update(m.encode())
                for a in c:
                    if a is not None:
                        h.update(np.ascontiguousarray(a).tobytes())
        stats[name] = dict(tris=p.tris(), slots=sorted(p.mats), inside=name in inside,
                           box=[round(float(v), 3) for v in (*P.min(0), *P.max(0))], digest=h.hexdigest())
        print("PART %-18s %8d tris  %s" % (name, p.tris(), " ".join(sorted(p.mats))), flush=True)
        if fbx:
            art.mkdir(parents=True, exist_ok=True)
            bpy.ops.object.select_all(action="DESELECT")
            ob.select_set(True)
            bpy.context.view_layer.objects.active = ob
            bpy.ops.export_scene.fbx(filepath=str(art / (ob.name + ".fbx")), use_selection=True, add_leaf_bones=False, object_types={"MESH"},
                                     bake_anim=False, path_mode="STRIP", mesh_smooth_type="OFF", colors_type="SRGB", use_custom_props=False)
    if fbx:
        (art / "stats.json").write_text(json.dumps(stats, indent=1))
    print("TOTAL %s %d tris, %d meshes" % (kind, sum(s["tris"] for s in stats.values()), len(stats)), flush=True)
    return obs


def place(ob, x, y, z, yaw=0.0, copy=False):
    """Put an object in the game's axes (y south), copying it when it stands somewhere already."""
    if copy:
        ob = ob.copy()
        bpy.context.scene.collection.objects.link(ob)
    ob.location = (x, -y, z)
    ob.rotation_euler = (0, 0, -yaw)
    return ob


def stage(ground=0.0, size=4000.0, night=False, water=False):
    """Sun, sky and the ground (or the sea) around what was built."""
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    sc.view_settings.view_transform = "AgX" if "AgX" in [v.identifier for v in sc.view_settings.bl_rna.properties["view_transform"].enum_items] else "Filmic"
    world = bpy.data.worlds.new("sky")
    sc.world = world
    world.use_nodes = True
    nt = world.node_tree
    sky = nt.nodes.new("ShaderNodeTexSky")
    for k, v in (("sky_type", "NISHITA"), ("sun_elevation", math.radians(4 if night else 38)), ("sun_rotation", math.radians(200))):
        try:
            setattr(sky, k, v)
        except Exception:
            pass
    bg = nt.nodes["Background"]
    bg.inputs[1].default_value = .02 if night else 1.0
    nt.links.new(sky.outputs[0], bg.inputs[0])
    sun = bpy.data.objects.new("sun", bpy.data.lights.new("sun", "SUN"))
    sun.data.energy = .05 if night else 2.6
    sc.view_settings.exposure = -.6
    sun.rotation_euler = (math.radians(52), 0, math.radians(200))
    sc.collection.objects.link(sun)
    g = Part()
    g.box(-size, size, -size, size, ground - 1, ground, "wet" if water else "turf", "#2d6f8f" if water else "#6f9a4a", 0)
    to_blender(g, "ground", look.material)


def shoot(path, at, to, lens=35, size=(960, 540), samples=24):
    """One photograph, at and to in the game's axes."""
    sc = bpy.context.scene
    cam = bpy.data.objects.get("camera") or bpy.data.objects.new("camera", bpy.data.cameras.new("camera"))
    if cam.name not in sc.collection.objects:
        sc.collection.objects.link(cam)
    cam.data.lens = lens
    cam.data.clip_end = 20000
    a, b = Vector((at[0], -at[1], at[2])), Vector((to[0], -to[1], to[2]))
    cam.location = a
    cam.rotation_euler = (b - a).to_track_quat("-Z", "Y").to_euler()
    sc.camera = cam
    sc.render.resolution_x, sc.render.resolution_y = size
    sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    sc.render.filepath = str(path)
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.render.render(write_still=True)
    print("SHOT", path, flush=True)
