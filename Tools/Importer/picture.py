"""Blender, after build_vehicle.py: what the importer shows of a ride that was just made.

    blender -b --factory-startup --python picture.py -- <folder with manifest.json and SM_*.fbx>

card.png    the ride cut out with a white rim, a sticker. The wall shows it, and so does the garage in the game (Content/Rides).
turn.bin    the whole ride with its colours, to turn round in the page: see write_turn()."""
import bpy, json, math, os, struct, sys
import numpy as np
from mathutils import Matrix, Vector

folder = sys.argv[sys.argv.index("--") + 1]
man = json.load(open(os.path.join(folder, "manifest.json"), encoding="utf-8"))
mats = {m["slot"]: m for m in man["materials"]}
CARD = (972, 632)                 # twice as large as it is kept: the edge of the sticker gets smooth that way
RIM = 9


def linear(c):
    return [x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4 for x in c]


def unhex(s):
    s = (s or "#808080").lstrip("#")
    return [int(s[i:i + 2], 16) / 255 for i in (0, 2, 4)]


FLAT = {"glass": [.09, .12, .15], "chrome": [.78, .79, .81], "rubber": [.07, .07, .075], "rim": [.62, .63, .66], "trim": [.10, .10, .11]}


def flat_colour(entry):
    kind = entry.get("kind")
    if kind == "paint": return unhex(man.get("default_paint"))
    if kind == "paint2": return unhex(man.get("default_paint2"))
    return FLAT.get(kind) or unhex(entry.get("color"))


images = {}


def picture(name):
    """A texture as numbers (height, width, rgba), at most 512 wide: enough for a colour per corner."""
    if name not in images:
        path = os.path.join(folder, os.path.basename(name))
        images[name] = None
        if os.path.exists(path):
            im = bpy.data.images.load(path)
            w, h = im.size
            if w and h:
                px = np.empty(w * h * 4, np.float32)
                im.pixels.foreach_get(px)
                step = max(1, max(w, h) // 512)
                images[name] = px.reshape(h, w, 4)[::step, ::step]
    return images[name]


def bring(key):
    file = man["files"].get(key)
    if not file or not os.path.exists(os.path.join(folder, file)): return None
    old = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=os.path.join(folder, file))
    new = [o for o in bpy.data.objects if o not in old and o.type == "MESH"]
    return new[0] if new else None


def paint(ob):
    for slot in ob.material_slots:
        name = slot.material.name.split(".")[0] if slot.material else ""
        have = bpy.data.materials.get("w_" + name)
        if have is None:
            entry = mats.get(name, {})
            kind = entry.get("kind", "textured")
            have = bpy.data.materials.new("w_" + name)
            have.use_nodes = True
            nodes, links = have.node_tree.nodes, have.node_tree.links
            shade = next(n for n in nodes if n.type == "BSDF_PRINCIPLED")
            shade.inputs["Base Color"].default_value = (*linear(flat_colour(entry)), 1)
            shade.inputs["Roughness"].default_value = {"paint": .28, "paint2": .3, "chrome": .16, "rim": .3, "glass": .05, "rubber": .85}.get(kind, .5)
            shade.inputs["Metallic"].default_value = {"paint": .3, "paint2": .3, "chrome": 1., "rim": .85}.get(kind, 0.)
            if kind in ("paint", "paint2"): shade.inputs["Coat Weight"].default_value = 1.
            if kind == "glass": shade.inputs["Alpha"].default_value = .55
            if entry.get("texture") and os.path.exists(os.path.join(folder, entry["texture"])):
                im = nodes.new("ShaderNodeTexImage")
                im.image = bpy.data.images.load(os.path.join(folder, entry["texture"]), check_existing=True)
                links.new(im.outputs["Color"], shade.inputs["Base Color"])
                if kind == "masked": links.new(im.outputs["Alpha"], shade.inputs["Alpha"])
                if kind == "emissive":
                    links.new(im.outputs["Color"], shade.inputs["Emission Color"])
                    shade.inputs["Emission Strength"].default_value = .8
        slot.material = have


def corners(ob, names):
    """Every triangle on its own: places, directions, colours and whether it is glass."""
    me = ob.data
    me.calc_loop_triangles()
    tri = np.empty(len(me.loop_triangles) * 3, np.int32)
    me.loop_triangles.foreach_get("loops", tri)
    vert = np.empty(len(me.loops), np.int32)
    me.loops.foreach_get("vertex_index", vert)
    co = np.empty(len(me.vertices) * 3, np.float32)
    me.vertices.foreach_get("co", co)
    m = np.array(ob.matrix_world, np.float32)
    pos = (co.reshape(-1, 3) @ m[:3, :3].T + m[:3, 3])[vert[tri]]
    nor = np.empty(len(me.loops) * 3, np.float32)
    me.corner_normals.foreach_get("vector", nor)
    nor = nor.reshape(-1, 3)[tri] @ np.linalg.inv(m[:3, :3])
    nor /= np.maximum(np.linalg.norm(nor, axis=1, keepdims=True), 1e-6)
    which = np.empty(len(me.loop_triangles), np.int32)
    me.loop_triangles.foreach_get("material_index", which)
    uv = np.zeros(len(me.loops) * 2, np.float32)
    if me.uv_layers: me.uv_layers[0].data.foreach_get("uv", uv)
    uv = uv.reshape(-1, 2)[tri]
    col = np.zeros((len(tri), 4), np.uint8)
    keep = np.ones(len(which), bool)
    for i, name in enumerate(names):
        mine = which == i
        if not mine.any(): continue
        rows = np.repeat(mine, 3)
        entry = mats.get(name, {})
        c = np.tile(np.array([*flat_colour(entry), .5 if entry.get("kind") == "glass" else 1.], np.float32), (int(rows.sum()), 1))
        px = picture(entry["texture"]) if entry.get("texture") else None
        if px is not None:
            h, w = px.shape[:2]
            at = uv[rows]
            got = px[np.floor((at[:, 1] % 1.) * h).astype(int) % h, np.floor((at[:, 0] % 1.) * w).astype(int) % w]
            c[:, :3] = got[:, :3]
            if entry.get("kind") == "masked":              # what is see-through in the picture isn't there
                keep[np.nonzero(mine)[0][got[:, 3].reshape(-1, 3).max(1) < .4]] = False
        col[rows] = np.clip(c * 255 + .5, 0, 255)
    k = np.repeat(keep, 3)
    return pos[k], nor[k], col[k]


def write_turn(parts, places):
    """A line of JSON, then for each part its corners: 3 x float32 place, 4 x uint8 colour, 4 x int8 direction. 20 bytes a corner."""
    head = {"id": man["id"], "size": [man["length"], man["width"], man["height"]], "low": man["bounds_min"], "high": man["bounds_max"], "class": man["class"], "parts": [], "at": places}
    blocks = []
    for name, (pos, nor, col) in parts.items():
        row = np.zeros(len(pos), np.dtype([("p", "<f4", 3), ("c", "u1", 4), ("n", "i1", 4)]))
        row["p"], row["c"] = pos, col
        row["n"][:, :3] = np.round(nor * 127)
        head["parts"].append({"name": name, "corners": len(pos)})
        blocks.append(row.tobytes())
    text = json.dumps(head).encode()
    text += b" " * (-(len(text) + 4) % 4)
    with open(os.path.join(folder, "turn.bin"), "wb") as f:
        f.write(struct.pack("<I", len(text)) + text)
        for b in blocks: f.write(b)


bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
parts, places, shown = {}, [], []


def put(ob, name, spots):
    """The same part once in the file, and at every place where it belongs."""
    names = [s.material.name.split(".")[0] if s.material else "" for s in ob.material_slots]
    parts[name] = corners(ob, names)
    paint(ob)
    base = ob.matrix_world.copy()
    for i, (at, turned) in enumerate(spots):
        each = ob if i == 0 else bpy.data.objects.new(name + str(i), ob.data)
        if i: scene.collection.objects.link(each)
        each.matrix_world = Matrix.Translation(Vector(at)) @ Matrix.Rotation(math.pi if turned else 0., 4, "Z") @ base
        places.append({"part": name, "at": list(at), "turned": bool(turned)})
        shown.append(each)


for key in ("body", "glass"):
    ob = bring(key)
    if ob: put(ob, key, [((0., 0., 0.), False)])
wheels = man.get("wheels") or []
mesh = man.get("wheel_mesh") or ["front"] * len(wheels)
names = man.get("wheel_names") or []
for key, sort in (("wheel", "front"), ("wheel_rear", "rear")):
    spots = [(tuple(w), len(n) > 1 and n[0] == "r") for w, s, n in zip(wheels, mesh, names or ["lf", "rf", "lr", "rr", "lm", "rm"]) if s == sort]
    ob = bring(key) if spots else None
    if ob: put(ob, key, spots)
for key, at in (("rotor", "rotor"), ("tailrotor", "tail_rotor"), ("prop", "prop")):
    hub = man.get(at) or {}
    spots = [(tuple(h), False) for h in (hub.get("hubs") or ([hub["hub"]] if hub.get("hub") else []))]
    ob = bring(key) if spots else None
    if ob: put(ob, key, spots)
write_turn(parts, places)

# ---- the sticker
scene.render.engine = "CYCLES"
scene.cycles.samples = 28
scene.cycles.use_denoising = True
scene.cycles.device = "CPU"
scene.cycles.transparent_max_bounces = 24
scene.render.film_transparent = True
scene.view_settings.view_transform = "Standard"
world = bpy.data.worlds.new("w")
scene.world = world
world.use_nodes = True
back = next(n for n in world.node_tree.nodes if n.type == "BACKGROUND")
back.inputs[0].default_value = (.80, .88, 1., 1)
back.inputs[1].default_value = .95
low, high = Vector(man["bounds_min"]), Vector(man["bounds_max"])
bpy.context.view_layer.update()
points = [ob.matrix_world @ Vector(c) for ob in shown for c in ob.bound_box]
low = Vector([min(p[i] for p in points) for i in range(3)])
high = Vector([max(p[i] for p in points) for i in range(3)])
middle, size = (low + high) / 2, max(high - low)
sun = bpy.data.objects.new("sun", bpy.data.lights.new("sun", "SUN"))
sun.data.energy, sun.data.angle = 3.4, .12
sun.rotation_euler = (math.radians(42), math.radians(18), math.radians(70))
scene.collection.objects.link(sun)
eye = bpy.data.objects.new("eye", bpy.data.cameras.new("eye"))
scene.collection.objects.link(eye)
scene.camera = eye
eye.data.lens = 75
eye.data.clip_end = size * 40
a, e = math.radians(34), math.radians(11)
way = Vector((math.cos(a) * math.cos(e), math.sin(a) * math.cos(e), math.sin(e)))
side = (-way).cross(Vector((0, 0, 1))).normalized()
up = side.cross(-way)
wide = 18. / eye.data.lens * .92
tall = wide * CARD[1] / CARD[0]
cloud = []
for ob in shown:
    co = np.empty(len(ob.data.vertices) * 3, np.float32)
    ob.data.vertices.foreach_get("co", co)
    cloud += [ob.matrix_world @ Vector(v) for v in co.reshape(-1, 3)[::max(1, len(ob.data.vertices) // 900)].tolist()]
far_off = max(max((p - middle).dot(way) + abs((p - middle).dot(side)) / wide, (p - middle).dot(way) + abs((p - middle).dot(up)) / tall) for p in cloud)
eye.location = middle + way * far_off
eye.rotation_euler = (-way).to_track_quat("-Z", "Y").to_euler()
scene.render.resolution_x, scene.render.resolution_y = CARD
scene.render.image_settings.file_format = "PNG"
scene.render.image_settings.color_mode = "RGBA"
raw = os.path.join(folder, "card.png")
scene.render.filepath = raw
bpy.ops.render.render(write_still=True)

im = bpy.data.images.load(raw)
w, h = im.size
px = np.empty(w * h * 4, np.float32)
im.pixels.foreach_get(px)
px = px.reshape(h, w, 4)
there = px[..., 3] > .12
ys, xs = np.nonzero(there)
if not len(xs): sys.exit("nothing to be seen")
grow = RIM * 2 + 2
box = [max(0, ys.min() - grow), min(h, ys.max() + grow + 1), max(0, xs.min() - grow), min(w, xs.max() + grow + 1)]
px = px[box[0]:box[1], box[2]:box[3]]
alpha = px[..., 3:]
rim = np.zeros(px.shape[:2], np.float32)                  # the shape, as many pixels wider all round as the rim is wide
pad = np.pad(np.where(alpha[..., 0] > .3, alpha[..., 0], 0.), RIM * 2)      # the glow round a lamp gets no rim
for dy in range(-RIM * 2, RIM * 2 + 1):
    for dx in range(-RIM * 2, RIM * 2 + 1):
        if dx * dx + dy * dy <= 4 * RIM * RIM:
            rim = np.maximum(rim, pad[RIM * 2 + dy:RIM * 2 + dy + rim.shape[0], RIM * 2 + dx:RIM * 2 + dx + rim.shape[1]])
rim = np.where(rim > .5, 1., rim)[..., None]
glass = np.array([.62, .80, .93], np.float32)             # what shines through a window is sky
solid = np.where((alpha > .12) & (alpha < 1.), 1., alpha)
colour = np.where(alpha > .12, px[..., :3] * np.maximum(alpha, .001) + glass * (1 - alpha), px[..., :3])
card = np.dstack([colour * solid + (1 - solid), rim])
card = card[:card.shape[0] // 2 * 2, :card.shape[1] // 2 * 2]
weight = card[..., 3:]
half = lambda v: v.reshape(v.shape[0] // 2, 2, v.shape[1] // 2, 2, -1).mean((1, 3))
small = half(weight)
card = np.dstack([half(card[..., :3] * weight) / np.maximum(small, 1e-4), small]).astype(np.float32)
done = bpy.data.images.new("card", card.shape[1], card.shape[0], alpha=True)
done.pixels.foreach_set(card.ravel())
done.filepath_raw = raw
done.file_format = "PNG"
done.save()
print("PICTURE", man["id"], card.shape[1], card.shape[0], sum(len(p[0]) for p in parts.values()) // 3)
