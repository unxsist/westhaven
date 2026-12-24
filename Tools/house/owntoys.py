"""The toy cars on his shelves, made from the game's own rides (Art/Wagens), for a house without imported cars. Two sizes: toy_* and mini_*.
blender -b -t 2 --factory-startup --python Tools/house/owntoys.py -- <Art/Wagens> [folder for ten pictures for the posters]
Writes Art/House/Props/{toy,mini}_*.npz, props.json and minis.json. The names are those of the places in the house, so the rooms stay as they are."""
import bpy, json, math, sys
from pathlib import Path
import numpy as np
a = sys.argv[sys.argv.index("--") + 1:]; SRC = Path(a[0]).resolve(); PICS = Path(a[1]).resolve() if len(a) > 1 else None
OUT = Path(__file__).resolve().parents[2] / "Art" / "House"; RIDES = json.loads((SRC / "parts.json").read_text())
SIZES = {"toy": 30000, "mini": 9000}
RED, BLUE, SUN, GREEN, ORANGE, SEA, WHITE, PLUM = "#d9342b", "#2667c9", "#f5bd23", "#3fa650", "#f07d25", "#27a9b5", "#f3f1ea", "#8a4fb0"
#        the place in the house: which ride, what colour, how long and how high the thing was that the place was made for
PLACES = dict(AW139=("Gyrocopter", RED, 13.5, 5.1), Ambulance=("Popcornwagen", RED, 6.0, 2.8), Aventador=("Zilverpijl", SUN, 5.1, 1.2), Boeing747=("Luchtschip", BLUE, 70.8, 26.), Brandweer=("Spuitwagen", RED, 8.8, 3.2),
              Cessna172=("Dubbeldekker", SUN, 8.3, 3.), Chiron=("Zilverpijl", BLUE, 4.6, 1.3), Ecureuil=("Drone", ORANGE, 10.9, 3.3), GKlasse=("Kampeerbus", GREEN, 5., 2.1), Gulfstream=("Stuntjet", RED, 27.3, 8.),
              Kart=("Bed", BLUE, 2.6, 1.2), Kever=("Tuktuk", SUN, 4., 2.), LaFerrari=("Zilverpijl", RED, 4.7, 1.2), McLarenP1=("Zilverpijl", ORANGE, 4.6, 1.2), Mini=("Tuktuk", SEA, 3.8, 1.7), MonsterTruck=("Mijntruck", SUN, 5.6, 4.3),
              Politie=("Zijspan", BLUE, 4.4, 1.8), Porsche911=("Zilverpijl", GREEN, 4.6, 1.3), Quad=("Ballonquad", GREEN, 1.75, 1.2), Rally=("Dragster", SEA, 4.4, 1.8), Raptor=("Pistenbully", RED, 5.6, 2.1),
              RedBullF1=("Dragster", RED, 5.6, 1.4), Scania=("Roadtrain", BLUE, 6.1, 4.1), Schoolbus=("Kampeerbus", SUN, 10., 3.6), SeaRay=("Catamaran", WHITE, 21., 9.), Tecnomar=("Vleugelboot", WHITE, 19.2, 5.1), Tractor=("Maaidorser", GREEN, 3.9, 2.8), Waverunner=("Moerasboot", ORANGE, 3.4, 1.2))
POSTERS = [("Zilverpijl", BLUE), ("Luchtschip", ORANGE), ("Spuitwagen", RED), ("Gyrocopter", RED), ("Mijntruck", SUN), ("Vikingschip", RED), ("Dragster", RED), ("Zilverpijl", RED), ("Maaidorser", GREEN), ("Dubbeldekker", SUN)]


def lin(h):
    c = np.array([int(h[i:i + 2], 16) / 255 for i in (1, 3, 5)]); return np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)


def read(path, ratio):
    """[(slot, P, N, C)] of a model of our own: corners of triangles, metres, colours of the corners."""
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=str(path)); bpy.context.view_layer.update(); out = []
    for o in [o for o in bpy.context.scene.objects if o.type == "MESH"]:
        if ratio < 1:
            m = o.modifiers.new("d", "DECIMATE"); m.ratio = ratio; m.use_collapse_triangulate = True
        me = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); me.calc_loop_triangles(); n = len(me.loop_triangles)
        if not n:
            continue
        v = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get("co", v); v = v.reshape(-1, 3); li = np.empty(n * 3, np.int32); me.loop_triangles.foreach_get("loops", li)
        vi = np.empty(len(me.loops), np.int32); me.loops.foreach_get("vertex_index", vi); mi = np.empty(n, np.int32); me.loop_triangles.foreach_get("material_index", mi)
        nn = np.empty(len(me.loops) * 3, np.float32); me.corner_normals.foreach_get("vector", nn); nn = nn.reshape(-1, 3); C = np.ones((len(me.loops), 3))
        if len(me.color_attributes):
            ca = me.color_attributes[0]; q = np.empty(len(ca.data) * 4, np.float32); ca.data.foreach_get("color", q); q = q.reshape(-1, 4)[:, :3]; C = q if ca.domain == "CORNER" else q[vi]
        M = np.array(o.matrix_world); P = v[vi[li]] @ M[:3, :3].T + M[:3, 3]; N = nn[li] @ np.linalg.inv(M[:3, :3]); N /= np.maximum(1e-9, np.linalg.norm(N, axis=1))[:, None]
        for k in np.unique(mi):
            s = np.repeat(mi == k, 3); mt = o.material_slots[k].material.name.split(".")[0] if len(o.material_slots) > k and o.material_slots[k].material else "none"; out.append((mt, P[s], N[s], C[li][s]))
    return out


def ride(name, paint, most):
    parts = [p for p in RIDES[name]["parts"] if p["move"] not in ("grow", "wagon", "bellows") and not p["on"]]; stats = json.loads((SRC / "stats.json").read_text()); total = sum(stats[name + p["name"]]["tris"] for p in parts)
    by, files = {}, {}
    for p in parts:
        f = SRC / ("SM_Wagens%s%s.fbx" % (name, p["name"])); files.setdefault(p["name"], read(f, min(1., most / total)) if p["name"] not in files else None)
        for slot, P, N, C in files[p["name"]]:
            c = np.broadcast_to(lin("#1a2830"), C.shape) if p["clear"] else C * lin(paint) if p["coat"] and slot in ("gloss", "coat", "paint") else C
            by.setdefault("Plain" if "rubber" in slot else "Lak", []).append((P * (1, -1, 1) + p["at"], N * (1, -1, 1), c))
    return {s: [np.concatenate([x[i] for x in l]).astype(np.float32) for i in range(3)] for s, l in by.items()}


def picture(by, file):
    """A studio picture without a background, for a poster."""
    bpy.ops.wm.read_factory_settings(use_empty=True); s = bpy.context.scene; s.render.engine = "CYCLES"; s.cycles.samples = 32; s.cycles.use_denoising = False; s.render.film_transparent = True; s.render.resolution_x, s.render.resolution_y = 960, 800; s.view_settings.view_transform = "Standard"
    allp = np.concatenate([v[0] for v in by.values()]) * (1, -1, 1); lo, hi = allp.min(0), allp.max(0); mid = (lo + hi) / 2; big = np.linalg.norm(hi - lo)
    for slot, (P, N, C) in by.items():
        me = bpy.data.meshes.new(slot); n = len(P) // 3; me.from_pydata((P * (1, -1, 1)).tolist(), [], np.arange(n * 3).reshape(-1, 3).tolist()); ca = me.color_attributes.new("C", "FLOAT_COLOR", "CORNER"); ca.data.foreach_set("color", np.concatenate([np.clip(C, 0, 1), np.ones((len(C), 1))], 1).astype(np.float32).ravel())
        me.polygons.foreach_set("use_smooth", [True] * n); me.normals_split_custom_set((N * (1, -1, 1)).tolist()); mt = bpy.data.materials.new(slot); mt.use_nodes = True; b = mt.node_tree.nodes["Principled BSDF"]; at = mt.node_tree.nodes.new("ShaderNodeVertexColor"); at.layer_name = "C"
        mt.node_tree.links.new(at.outputs["Color"], b.inputs["Base Color"]); b.inputs["Roughness"].default_value = .28 if slot == "Lak" else .7; me.materials.append(mt); o = bpy.data.objects.new(slot, me); s.collection.objects.link(o)
    w = bpy.data.worlds.new("w"); s.world = w; w.use_nodes = True; w.node_tree.nodes["Background"].inputs[0].default_value = (.85, .9, 1, 1); w.node_tree.nodes["Background"].inputs[1].default_value = .7
    for d, e, size in (((1, -1, 1.6), 5., 1.), ((.3, 1, 1.), 1.6, 1.5)):
        l = bpy.data.lights.new("l", "SUN"); l.energy = e * .8; l.angle = .2; o = bpy.data.objects.new("l", l); s.collection.objects.link(o); from mathutils import Vector; o.rotation_euler = Vector(d).to_track_quat("Z", "Y").to_euler()
    from mathutils import Vector
    cam = bpy.data.objects.new("c", bpy.data.cameras.new("c")); s.collection.objects.link(cam); s.camera = cam; cam.data.lens = 60; d = Vector((1., -.85, .42)).normalized(); cam.rotation_euler = d.to_track_quat("Z", "Y").to_euler(); cam.location = Vector(mid) + d * big * 2
    bpy.context.view_layer.update(); box = [c for o in s.collection.objects if o.type == "MESH" for v in o.bound_box for c in o.matrix_world @ Vector(v)]; loc, _ = cam.camera_fit_coords(bpy.context.evaluated_depsgraph_get(), box); cam.location = loc + d * big * .06
    s.render.filepath = str(file); s.render.image_settings.file_format = "PNG"; s.render.image_settings.color_mode = "RGBA"; bpy.ops.render.render(write_still=True)


if __name__ == "__main__":
    (OUT / "Props").mkdir(parents=True, exist_ok=True)
    table = json.loads((OUT / "props.json").read_text()); minis = {k: v for k, v in json.loads((OUT / "minis.json").read_text()).items() if not k.startswith("mini_")}; table["props"] = {k: v for k, v in table["props"].items() if not k.startswith("toy_")}
    for place, (name, paint, long, high) in PLACES.items():
        for kind, most in SIZES.items():
            by = ride(name, paint, most); P = np.concatenate([v[0] for v in by.values()]); lo, hi = P.min(0), P.max(0); L, H = hi[0] - lo[0], hi[2] - lo[2]; mid = np.array([(lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, lo[2]]); slots = sorted(by); keep = {}
            for i, s in enumerate(slots):
                P, N, C = by[s]; keep["P%d" % i], keep["N%d" % i], keep["U%d" % i], keep["C%d" % i] = (P - mid).astype(np.float32), N, np.zeros((len(P), 2), np.float32), np.clip(C, 0, 1).astype(np.float32)
            n = "%s_%s" % (kind, place); np.savez_compressed(OUT / "Props" / (n + ".npz"), **keep)
            # The size is what the rooms divide by: a ride that is taller than the thing the place was made for becomes smaller, so that it fits under the shelf above.
            fit = max(1., (H / L) / (high / long * 1.15)); (table["props"] if kind == "toy" else minis)[n] = dict(size=[round(float(x), 3) for x in (L * fit, hi[1] - lo[1], H)], slots=slots); print("OWNTOY %s = %s, %d triangles, fit %.2f" % (n, name, sum(len(v[0]) // 3 for v in by.values()), fit), flush=True)
    for p, t in (("props.json", table), ("minis.json", minis)):
        (OUT / p).write_text(json.dumps(t, indent=1, sort_keys=True), encoding="ascii")
    for i, (name, paint) in enumerate(POSTERS if PICS else ()):
        PICS.mkdir(parents=True, exist_ok=True); picture(ride(name, paint, 60000), PICS / ("poster%d.png" % i)); print("POSTER", i, name, flush=True)
