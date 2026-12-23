"""Builds the ship. usage: blender -b --python build.py -- [mass] [only=Hull,Side] [fbx] [blend]
mass: boxes of the layout where there is no model yet. fbx: write Art/Ship/*.fbx. blend: write out/ship.blend for shoot.py.
mods=quay,zee: only what these scripts make; a mesh that several scripts fill comes out HALF then, so only= may name nothing else (18:40, 23 Dec: the glass of the terminal and the gang board).
known: write only what differs from stats.json, also where the other FBX files are not on this machine."""
import collections
import hashlib
import importlib
import json
import os
import sys
import time
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import bpy
import numpy as np
import layout as L
import look
from kit import *

ROOT = HERE.parents[1]
argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
only = next((a[5:].split(",") for a in argv if a.startswith("only=")), None)
OUT = ROOT / "out"
ART = Path(os.environ.get("SHIP_OUT", ROOT / "Art" / "Ship"))     # SHIP_OUT: the models and stats.json somewhere else


class Parts(dict):
    def __missing__(self, k):
        self[k] = Part()
        return self[k]


parts, origins = Parts(), {}
MODULES = ["hull", "super", "deck", "slides", "sport", "dome", "bridge", "prom", "toneel", "speel", "park", "quay", "dak", "koffer", "bak", "wereld", "zee", "small", "machine", "guests"]


def mass(parts, done):
    cols = dict(deck="#b08a5c", sun="#b08a5c", hull="#c9d3d8", cabins="#e8ebec", domeglass="#8fd3ee", funnel="#2f87c4", terminal="#cfe3ee", quay="#a9a49a", tower="#f5c04a",
                towerside="#f5c04a", dive="#f0f0f0", lounge="#ffd24a", planter="#4f9a4a", casing="#e8ebec", boats="#f07818", gangglass="#9fd0e6", bridgeglass="#26384a")
    for x0, x1, y0, y1, lo, hi, tag in L.SLABS:
        if tag in done:
            continue
        t = parts["Mass"]
        t.box(x0, x1, y0, y1, lo, hi, "paint", cols.get(tag, "#dfe3e5"), 0)


def run():
    t0 = time.time()
    done = set()
    some = next((a[5:].split(",") for a in argv if a.startswith("mods=")), MODULES)       # mods=quay,zee: only what these make (together with only=)
    for name in MODULES:
        if name not in some:
            continue
        if not (HERE / (name + ".py")).exists():
            continue
        m = importlib.import_module(name)
        t = time.time()
        m.make(parts, origins)
        done |= getattr(m, "DONE", set())
        print("BUILT %-8s %.1f s" % (name, time.time() - t), flush=True)
    if "mass" in argv:
        mass(parts, done)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    stats, total = {}, [0, 0]
    old = json.loads((ART / "stats.json").read_text()) if (ART / "stats.json").exists() else {}
    inside = {p[0][7:]: p[1] for p in L.PIECES}
    for name in sorted(parts):
        if only and not any(name.startswith(o) for o in only):
            continue
        p = parts[name].pack()
        if not p.mats:
            print("EMPTY", name)
            continue
        ob = to_blender(p, "SM_Ship" + name, look.material, origins.get(name, (0, 0, 0)))
        n = p.tris()
        P = np.concatenate([c[0][np.unique(c[1])] for l in p.mats.values() for c in l]) - np.asarray(origins.get(name, (0, 0, 0)))
        h = hashlib.sha1(repr(origins.get(name, (0, 0, 0))).encode())         # what the mesh is, without the time Blender writes into the file
        for m in sorted(p.mats):
            for c in p.mats[m]:
                h.update(m.encode())
                for a in c:
                    if a is not None:
                        h.update(np.ascontiguousarray(a).tobytes())
        stats[name] = dict(tris=n, slots=sorted(p.mats), inside=inside.get(name), box=[round(float(v), 3) for v in (*P.min(0), *P.max(0))], digest=h.hexdigest())
        total[1 if inside.get(name) else 0] += n
        same = old.get(name, {}).get("digest") == stats[name]["digest"] and ("known" in argv or (ART / ("SM_Ship%s.fbx" % name)).exists())
        if "fbx" in argv and name != "Mass" and not same:
            print("FBX", name, flush=True)
            ART.mkdir(parents=True, exist_ok=True)
            bpy.ops.object.select_all(action="DESELECT")
            ob.select_set(True)
            bpy.context.view_layer.objects.active = ob
            (ART / (ob.name + ".fbx")).unlink(missing_ok=True)       # the old one can be shared with another copy of the project
            bpy.ops.export_scene.fbx(filepath=str(ART / (ob.name + ".fbx")), use_selection=True, add_leaf_bones=False, object_types={"MESH"}, bake_anim=False,
                                     path_mode="STRIP", mesh_smooth_type="OFF", colors_type="SRGB", use_custom_props=False)
        print("PART %-16s %8d tris  %s" % (name, n, " ".join(sorted(p.mats))), flush=True)
        if n > 60000:
            print("     ", "  ".join("%s %d" % (m, sum(len(c[1]) for c in l)) for m, l in sorted(p.mats.items(), key=lambda v: -sum(len(c[1]) for c in v[1]))[:6]))
    print("TOTAL outside %d inside %d tris, %d meshes, %.0f s" % (total[0], total[1], len(stats), time.time() - t0), flush=True)
    missing = [p[0] for p in L.PIECES if p[0][7:] not in stats]
    if missing:
        print("PIECES WITHOUT A MESH", sorted(set(missing)))
    ART.mkdir(parents=True, exist_ok=True)
    (ART / "stats.json").write_text(json.dumps({**old, **stats} if only else stats, indent=1))       # with only=: the others stay as they were
    look.write()
    if "blend" in argv:
        OUT.mkdir(exist_ok=True)
        # what is placed more than once or away from the origin
        seen = set()
        for mesh, _, x, y, z, yaw in L.PIECES + [d[:1] + (False,) + d[1:5] for d in L.DOORS]:
            ob = bpy.data.objects.get(mesh)
            if not ob:
                continue
            if mesh in seen:
                ob = ob.copy()
                bpy.context.scene.collection.objects.link(ob)
            seen.add(mesh)
            ob.location = (x, -y, z)
            ob.rotation_euler = (0, 0, -yaw)
        bpy.ops.wm.save_as_mainfile(filepath=str(OUT / "ship.blend"), compress=False)


run()
