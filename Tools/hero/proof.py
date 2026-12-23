"""Pictures of finished parts: puts the written meshes and textures together the way the engine does (same dyes, same bones) and renders them."""
import math
import os

import bpy
import numpy as np

import paint
import rig as R
import studio

_parts = {}


def part(folder, name):
    key = os.path.join(folder, name)
    if key not in _parts:
        z = np.load(os.path.join(folder, "work", name + "_mesh.npz"))
        _parts[key] = {k: z[k] for k in z.files}
    return _parts[key]


def strands_of(folder, name):
    """The hairs of a part (strands.py) back out of its .glb: the third slot."""
    import json
    import struct
    key = os.path.join(folder, name) + "#"
    if key in _parts:
        return _parts[key]
    _parts[key] = None
    with open(os.path.join(folder, name + ".glb"), "rb") as f:
        d = f.read()
    n = struct.unpack_from("<I", d, 12)[0]
    g = json.loads(d[20:20 + n])
    raw = d[28 + n:]
    k = next((i for i, m in enumerate(g["materials"]) if m["name"] == "strand"), None)
    if k is None:
        return None
    pr = next(p for p in g["meshes"][0]["primitives"] if p["material"] == k)

    def arr(i):
        a = g["accessors"][i]
        v = g["bufferViews"][a["bufferView"]]
        c = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}[a["type"]]
        x = np.frombuffer(raw, np.uint32 if a["componentType"] == 5125 else np.float32, a["count"] * c, v["byteOffset"])
        return x.reshape(-1, c) if c > 1 else x
    at = pr["attributes"]
    P = arr(at["POSITION"])
    pk = np.concatenate([arr(at["TEXCOORD_1"]), arr(at["TEXCOORD_2"])], 1)
    ix = np.floor(pk + 1e-4).astype(int)
    w = np.maximum(pk - ix, 0)
    W = np.zeros((len(P), R.NB), np.float32)
    for c in range(4):
        W[np.arange(len(P)), ix[:, c]] += w[:, c]
    W /= np.maximum(W.sum(1, keepdims=True), 1e-6)
    _parts[key] = dict(V=np.stack([P[:, 0], -P[:, 2], P[:, 1]], 1), UV=arr(at["TEXCOORD_0"]), W=W, tri=arr(pr["indices"]).reshape(-1, 3).astype(int), rnd=arr(at["TEXCOORD_3"])[:, 1])
    return _parts[key]


def hairmat(folder, rgb):
    """As M_HeroHair paints them: dark at the root, light at the tip."""
    key = "hair_%02x%02x%02x" % tuple(int(255 * c) for c in rgb)
    m = bpy.data.materials.get(key)
    if m:
        return m
    m = bpy.data.materials.new(key)
    m.use_nodes = True
    nt = m.node_tree
    b = nt.nodes["Principled BSDF"]
    b.inputs["Roughness"].default_value = 0.42
    uv = nt.nodes.new("ShaderNodeUVMap")
    uv.uv_map = "uv"
    t = nt.nodes.new("ShaderNodeTexImage")
    t.image = bpy.data.images.load(os.path.join(folder, "hair_strands.png"), check_existing=True)
    t.image.colorspace_settings.name = "Non-Color"
    nt.links.new(uv.outputs[0], t.inputs[0])
    sp, su, rn = nt.nodes.new("ShaderNodeSeparateColor"), nt.nodes.new("ShaderNodeSeparateXYZ"), nt.nodes.new("ShaderNodeAttribute")
    rn.attribute_name = "rnd"
    nt.links.new(t.outputs[0], sp.inputs[0])
    nt.links.new(uv.outputs[0], su.inputs[0])

    def calc(op, a, x, c=None):
        n = nt.nodes.new("ShaderNodeMath")
        n.operation = op
        for i, q in enumerate((a, x, c)):
            if q is None:
                continue
            if isinstance(q, (int, float)):
                n.inputs[i].default_value = q
            else:
                nt.links.new(q, n.inputs[i])
        return n.outputs[0]
    nt.links.new(calc("GREATER_THAN", sp.outputs[0], 0.5), b.inputs["Alpha"])
    k = calc("MULTIPLY", calc("MULTIPLY", calc("MULTIPLY_ADD", su.outputs[1], -0.72, 1.32), calc("MULTIPLY_ADD", sp.outputs[1], 0.62, 0.50)), calc("MULTIPLY_ADD", rn.outputs["Fac"], 0.34, 0.84))
    c = nt.nodes.new("ShaderNodeVectorMath")
    c.operation = "SCALE"
    c.inputs[0].default_value = tuple(float(x) for x in paint.lin(np.array(rgb, np.float32)))
    nt.links.new(k, c.inputs[3])
    nt.links.new(c.outputs[0], b.inputs["Base Color"])
    return m


def load_img(path, n=3):
    im = bpy.data.images.load(path, check_existing=False)
    im.colorspace_settings.name = "Non-Color"
    w, h = im.size
    a = np.empty(w * h * im.channels, np.float32)
    im.pixels.foreach_get(a)
    a = a.reshape(h, w, im.channels)[::-1]
    bpy.data.images.remove(im)
    return a[..., :n]


def material(folder, name, tints, sss=0.0):
    tints = tints or []
    tints = [tuple(t) for t in tints] + [(0.6, 0.6, 0.6)] * (4 - len(tints))
    key = f"{name}_{hash(tuple(tuple(t) for t in tints)) & 0xffffff:x}"
    m = bpy.data.materials.get(key)
    if m:
        return m
    f = os.path.join(folder, name)
    col = paint.lin(load_img(f + "_col.jpg"))
    mask = load_img(f + "_mask.png", 4)
    s = col.shape[0] // mask.shape[0]
    mask = np.repeat(np.repeat(mask, s, 0), s, 1)
    c = paint.srgb(paint.compose(col, mask, tints))
    im = bpy.data.images.new(key, c.shape[1], c.shape[0], alpha=False)
    px = np.ones(c.shape[:2] + (4,), np.float32)
    px[..., :3] = c[::-1]
    im.pixels.foreach_set(px.ravel())
    im.pack()
    m = bpy.data.materials.new(key)
    m.use_nodes = True
    nt = m.node_tree
    b = nt.nodes["Principled BSDF"]

    def tex(i, cs):
        t = nt.nodes.new("ShaderNodeTexImage")
        t.image = i
        t.image.colorspace_settings.name = cs
        u = nt.nodes.new("ShaderNodeUVMap")
        u.uv_map = "uv"
        nt.links.new(u.outputs[0], t.inputs[0])
        return t
    nt.links.new(tex(im, "sRGB").outputs[0], b.inputs["Base Color"])
    orm = tex(bpy.data.images.load(f + "_orm.jpg", check_existing=True), "Non-Color")
    sp = nt.nodes.new("ShaderNodeSeparateColor")
    nt.links.new(orm.outputs[0], sp.inputs[0])
    nt.links.new(sp.outputs[1], b.inputs["Roughness"])
    nt.links.new(sp.outputs[2], b.inputs["Metallic"])
    nm = nt.nodes.new("ShaderNodeNormalMap")
    nm.uv_map = "uv"
    nt.links.new(tex(bpy.data.images.load(f + "_nrm.png", check_existing=True), "Non-Color").outputs[0], nm.inputs["Color"])
    nt.links.new(nm.outputs[0], b.inputs["Normal"])
    if sss:
        b.inputs["Subsurface Weight"].default_value = sss
        b.inputs["Subsurface Radius"].default_value = (0.012, 0.005, 0.003)
    return m


def glassmat():
    m = bpy.data.materials.get("_glass")
    if not m:
        m = studio.clay((0.75, 0.85, 0.92), 0.04, name="_glass")
        m.node_tree.nodes["Principled BSDF"].inputs["Alpha"].default_value = 0.28
    return m


def show(folder, name, tints, M=None, at=(0, 0, 0), yaw=0.0, hide=0.0, rig=None, scale=1.0):
    p = part(folder, name)
    V, N = p["V"].astype(float), p["N"].astype(float)
    W = p["W"].astype(float)
    if hide and p["flag"].max() > 0.2:
        import hats
        V, w = hats.tuck(V, p["flag"], rig, hide)
        W = W * (1 - w[:, None])                     # what is under the hat stays with the head
        W[:, R.BI["head"]] += w
    g = p.get("gV")
    if M is not None:
        V = R.skin(V, W, M)
        Z = M.copy()
        Z[:, :, 3] = 0
        N = R.skin(N, W, Z)
        if g is not None:
            g = R.skin(g.astype(float), p["gW"].astype(float), M)
    from geo import rz
    Rz = rz(yaw)
    at = np.asarray(at, float)
    V = V * scale @ Rz.T + at
    N = N @ Rz.T
    ob = studio.mesh(name, V, p["tri"], uv=p["UV"].reshape(-1, 2), mats=[material(folder, name, tints)])
    n = N / np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-9)
    ob.data.normals_split_custom_set_from_vertices([tuple(x) for x in n.tolist()])
    out = [ob]
    if g is not None:
        out.append(studio.mesh(name + "_g", g * scale @ Rz.T + at, p["gtri"], mats=[glassmat()]))
    k = strands_of(folder, name) if os.path.exists(os.path.join(folder, "hair_strands.png")) and os.path.exists(os.path.join(folder, name + ".glb")) else None
    if k is not None:
        import json
        with open(os.path.join(folder, name + ".json")) as f:
            own = json.load(f)
        rgb = own.get("hairtint") or (tints or own["tints"])[1]
        KV, KW, tri = k["V"].astype(float), k["W"].astype(float), k["tri"]
        if hide:
            import hats
            KV, w = hats.tuck(KV, np.ones(len(KV)), rig, hide)
            tri = tri[w[tri].max(1) < 0.35]
            KW = KW * (1 - w[:, None])
            KW[:, R.BI["head"]] += w
        if not len(tri):                             # a hat that covers it all
            return out
        if M is not None:
            KV = R.skin(KV, KW, M)
        o = studio.mesh(name + "_k", KV * scale @ Rz.T + at, tri, uv=(k["UV"] * [1, -1] + [0, 1])[tri].reshape(-1, 2), mats=[hairmat(folder, rgb)])
        a = o.data.attributes.new("rnd", "FLOAT", "POINT")
        a.data.foreach_set("value", k["rnd"].astype(np.float32))
        out.append(o)
    return out


# ---------------------------------------------------------------- pictures
def tints_of(folder, name):
    import json
    with open(os.path.join(folder, name + ".json")) as f:
        return json.load(f).get("tints")


def look(folder, name, samples=40):
    """One part from four sides."""
    studio.reset()
    studio.gpu()
    kind = name.split("_")[0]
    p = part(folder, name)
    lo, hi = p["V"].min(0), p["V"].max(0)
    c, s = (lo + hi) / 2, float((hi - lo).max())
    w = {"head": 0.45, "hat": 0.46, "outfit": 0.92, "char": s * 0.78}.get(kind, s * 1.1)
    tints = tints_of(folder, name)
    os.makedirs(os.path.join(folder, "look"), exist_ok=True)
    for i, y in enumerate((0, -40, -90, 180)):
        show(folder, name, tints, at=((i - 1.5) * w, 0, 0), yaw=y)
        if kind == "hat":                          # on four different heads
            import hats
            import hero
            r, _ = hero.rig()
            hd = "head_" + ("short", "ponytail", "afro", "wavy")[i]
            show(folder, hd, tints_of(folder, hd), at=((i - 1.5) * w, 0, 0), yaw=y, hide=hats.HATS[name[4:]]["hide"], rig=r)
            lo[2], hi[2] = min(lo[2], r.H0[2] - 0.03), max(hi[2], r.H0[2] + 0.40)
            c = (lo + hi) / 2
    h = float(hi[2] - lo[2]) * 1.08
    studio.shoot(os.path.join(folder, "look", name + ".png"), (0, 0, float(c[2])), 8 * w, az=0, el=5, res=(1600, int(1600 * h / (4.05 * w)) // 2 * 2), samples=samples, lens=36 * 8 * w / (4.05 * w), ground=False)
    if kind in ("town", "char"):                  # and the face, from in front and aside
        for t, az in (("voor", 0), ("zij", 38)):
            studio.shoot(os.path.join(folder, "look", name + "_" + t + ".png"), (-1.5 * w, 0, float(hi[2]) - 0.17), 3.0, az=az, el=2, res=(560, 560), samples=samples, lens=36 * 3.0 / 0.44)


def match(folder, dress):
    """Arms and legs get the colour of the face: the fourth tint of an outfit is skin."""
    dress = [(n, [list(c) for c in (t or tints_of(folder, n))]) for n, t in dress]
    skin_ = next((t[0] for n, t in dress if n.startswith("head_")), None)
    for n, t in dress:
        if n.startswith("outfit_") and skin_ is not None:
            t[3] = skin_
    return dress


def strip(folder, clip, dress, path, frames=7, az=-35, at=None, cell=0.95, res_h=420, tall=1.5, z=None, samples=24, rig=None, hide=0, ground=True, bones="hero"):
    """A clip as a row of figures. dress: [(part, tints), ...]."""
    import json
    with open(os.path.join(folder, bones + "_clips.json")) as f:
        J = json.load(f)
    M = np.load(os.path.join(folder, "work", bones + "_bones.npy")).astype(float)
    c = next(x for x in J["clips"] if x["name"] == clip)
    studio.reset()
    studio.gpu()
    n = c["frames"]
    dress = match(folder, dress)
    ts = [round(i * (n if c["loop"] else n - 1) / (frames if c["loop"] else frames - 1)) for i in range(frames)]
    if at:
        ts, frames = at, len(at)
    for i, t in enumerate(ts):
        for name, tints in dress:
            show(folder, name, tints or tints_of(folder, name), M=M[c["first"] + t], at=((i - (frames - 1) / 2) * cell, 0, 0), yaw=az, hide=hide, rig=rig)
    w = cell * frames
    studio.shoot(path, (0, 0, tall / 2 - 0.08 if z is None else z), 10 * w / 3, az=0, el=6, res=(int(res_h * w / tall) // 2 * 2, res_h), samples=samples, lens=36 * (10 / 3), ground=ground)


# ---------------------------------------------------------------- the sheets
MIXES = [      # head, outfit, hat, clip, frame, colours (skin, hair, eyes), outfit (main, second, shoes), hat (main, second)
    ("afro", "astronaut", None, "wave", 20, ((.62, .40, .27), (.10, .07, .055), (.22, .12, .07)), ((.90, .92, .95), (.14, .40, .78), (.55, .57, .60)), None),
    ("wavy", "football", "crown", "cheer", 10, ((.97, .83, .74), (.95, .84, .56), (.20, .46, .70)), ((.46, .26, .68), (.97, .78, .12), (.95, .95, .93)), ((.14, .40, .78), (.86, .14, .12))),
    ("spiky", "racing", None, "point", 30, ((.80, .58, .43), (.16, .45, .85), (.36, .24, .12)), ((.10, .50, .34), (.97, .78, .12), (.10, .10, .12)), None),
    ("plaits", "firefighter", "fire", "idle", 40, ((.70, .48, .33), (.07, .055, .06), (.22, .12, .07)), ((.42, .26, .16), (.97, .78, .12), (.10, .10, .12)), ((.97, .78, .12), (.86, .14, .12))),
    ("buzz", "superhero", None, "dance", 30, ((.33, .20, .13), (.07, .055, .06), (.22, .12, .07)), ((.86, .14, .12), (.14, .40, .78), (.97, .78, .12)), None),
    ("ponytail", "swim", "snorkel", "idle", 100, ((.89, .68, .55), (.52, .25, .10), (.22, .46, .28)), ((.94, .46, .66), (.95, .95, .93), (.10, .60, .70)), ((.94, .46, .66), (.16, .20, .46))),
    ("curly", "hoodie", "beanie", "walk", 6, ((.45, .27, .17), (.20, .12, .075), (.36, .24, .12)), ((.40, .70, .20), (.10, .10, .12), (.95, .95, .93)), ((.95, .45, .08), (.95, .95, .93))),
    ("bob", "pilot", "pilot", "talk", 40, ((.93, .74, .62), (.36, .20, .11), (.42, .46, .50)), ((.16, .20, .46), (.55, .57, .60), (.42, .26, .16)), ((.16, .20, .46), (.10, .10, .12))),
    ("short", "tee", "pirate", "run", 4, ((.97, .83, .74), (.75, .30, .10), (.22, .46, .28)), ((.95, .95, .93), (.86, .14, .12), (.16, .20, .46)), ((.46, .26, .68), (.97, .78, .12))),
    ("wavy", "hoodie", "cap", "ride", 20, ((.62, .40, .27), (.20, .12, .075), (.22, .12, .07)), ((.97, .78, .12), (.14, .40, .78), (.86, .14, .12)), ((.10, .60, .70), (.97, .78, .12))),
]
GREY = (.5, .5, .5)


def label(text, at, size=0.05):
    c = bpy.data.curves.new("_t", "FONT")
    c.body, c.size, c.align_x = text, size, "CENTER"
    o = bpy.data.objects.new("_t", c)
    o.location, o.rotation_euler = at, (math.pi / 2, 0, 0)
    m = bpy.data.materials.get("_ink") or studio.clay((0.03, 0.04, 0.06), 0.9, name="_ink")
    c.materials.append(m)
    bpy.context.scene.collection.objects.link(o)


def rows_of(folder, name):
    import json
    with open(os.path.join(folder, name + "_clips.json")) as f:
        J = json.load(f)
    return J, np.load(os.path.join(folder, "work", name + "_bones.npy")).astype(float)


def sheet(path, w, top, bot, res=2400, samples=32, ground=False, el=0.0):
    """Straight on, without perspective: w metres wide, from top to bottom."""
    studio.shoot(path, (0, 0, (top + bot) / 2), 30, az=0, el=el, res=(res, int(res * (top - bot) / w) // 2 * 2), samples=samples, ortho=max(w, top - bot), ground=ground)


def hero_row(folder, dress, M, at, yaw, hide, rig):
    for name, t in match(folder, dress):
        show(folder, name, t, M=M, at=at, yaw=yaw, hide=hide if name.startswith("head_") else 0, rig=rig)


def main(out, root):
    import hats
    import heads
    import hero
    import outfits
    import people
    import sea
    import table
    P = os.path.join(root, "work", "hero", "proof")
    if not os.path.isdir(os.path.join(root, "work")):
        P = os.path.join(out, "proof")
    os.makedirs(P, exist_ok=True)
    f = lambda n: os.path.join(P, n + ".jpg")  # noqa: E731
    rig, _ = hero.rig()
    J, M = rows_of(out, "hero")
    clip = {c["name"]: c for c in J["clips"]}
    idle = M[clip["idle"]["first"] + 8]

    def fresh():
        _parts.clear()
        studio.reset()
        studio.gpu()
    # the heads, from three sides
    fresh()
    n = len(heads.HEADS)
    for i, h in enumerate(heads.HEADS):
        x = (i - (n - 1) / 2) * 0.42
        for j, y in enumerate((-28, -90, 165)):
            show(out, "head_" + h, tints_of(out, "head_" + h), at=(x, 0, -0.46 * j), yaw=y)
        label(table.HEADS[h], (x, 0, 1.335), 0.040)
    sheet(f("heads"), 0.42 * n, 1.39, 0.86 - 0.92, res=3200)
    # the outfits, front and back
    fresh()
    n = len(outfits.OUTFITS)
    for i, (o, h) in enumerate(zip(outfits.OUTFITS, ("short", "wavy", "curly", "bob", "ponytail", "afro", "plaits", "buzz", "spiky"))):
        x = (i - (n - 1) / 2) * 0.80
        for j, y in enumerate((-28, 155)):
            hero_row(out, [("head_" + h, None), ("outfit_" + o, None)], idle, (x, 0, -1.50 * j), y, 0, rig)
        label(table.OUTFITS[o], (x, 0, 1.40), 0.050)
    sheet(f("outfits"), 0.80 * n, 1.50, -1.56, res=3600)
    # the hats, front and back
    fresh()
    n = len(hats.HATS)
    for i, (k, h) in enumerate(zip(hats.HATS, ("short", "ponytail", "curly", "plaits", "wavy", "afro", "bob", "spiky", "buzz"))):
        x = (i - (n - 1) / 2) * 0.50
        for j, y in enumerate((-28, 150)):
            show(out, "head_" + h, tints_of(out, "head_" + h), at=(x, 0, -0.56 * j), yaw=y, hide=hats.HATS[k]["hide"], rig=rig)
            show(out, "hat_" + k, tints_of(out, "hat_" + k), at=(x, 0, -0.56 * j), yaw=y)
        label(table.HATS[k], (x, 0, 1.46), 0.040)
    sheet(f("hats"), 0.50 * n, 1.52, 0.36, res=3200)
    # mixed, in other colours
    fresh()
    n = len(MIXES)
    for i, (h, o, k, c, t, ch, co, ck) in enumerate(MIXES):
        x = (i % 5 - 2) * 1.05
        z = -1.70 * (i // 5)
        d = [("head_" + h, [*ch, tints_of(out, "head_" + h)[3]]), ("outfit_" + o, [*co, GREY])]
        if k:
            d.append(("hat_" + k, [*ck, GREY, GREY]))
        hero_row(out, d, M[clip[c]["first"] + t], (x, 0, z), -24, hats.HATS[k]["hide"] if k else 0, rig)
    sheet(f("mix"), 5.25, 1.62, -1.78, res=3200, samples=48)
    # the clips of the hero: strips of eight
    looks = [("short", "hoodie"), ("ponytail", "tee"), ("curly", "football"), ("plaits", "racing"), ("spiky", "pilot"), ("wavy", "superhero")]
    wet = {"tread", "crawl", "dive"}
    names = list(clip)
    for s in range(0, len(names), 5):
        fresh()
        z = 0.0
        for r, c in enumerate(names[s:s + 5]):
            J_ = clip[c]
            h, o = ("ponytail", "swim") if c in wet else looks[(s + r) % len(looks)]
            z -= 1.62
            for i in range(8):
                t = round(i * J_["frames"] / 8) if J_["loop"] else round(i * (J_["frames"] - 1) / 7)
                hero_row(out, [("head_" + h, None), ("outfit_" + o, None)], M[J_["first"] + t], ((i - 3.5) * 1.20, 0, z), -90 if c in ("walk", "run", "sprint", "jump", "land", "crawl", "dive", "drive") else -35, 0, rig)
            label(f"{c}  (rij {J_['first']}, {J_['frames']} beelden)", (-3.9, 0, z + 1.50), 0.075)
            if c in ("tread", "crawl"):
                m = studio.mesh("_w", np.array([(-4.8, 0.6, z + J["water"]), (4.8, 0.6, z + J["water"]), (4.8, 0.6, z + J["water"] - 0.008), (-4.8, 0.6, z + J["water"] - 0.008)]), np.array([(0, 1, 2, 3)]), mats=[studio.clay((0.05, 0.35, 0.65), 0.5, name="_water")])
                del m
        sheet(f(f"clips_{s // 5 + 1}"), 9.6, 0.02, z - 0.12, res=2800, samples=20)
    # the people
    fresh()
    n = len(people.PEOPLE)
    for i, c in enumerate(people.PEOPLE):
        x = (i - (n - 1) / 2) * 0.98
        Jc, Mc = rows_of(out, "char_" + c)
        a = next(q for q in Jc["clips"] if q["name"] == "idle")["first"] + 8
        for j, y in enumerate((-28, 155)):
            show(out, "char_" + c, None, M=Mc[a], at=(x, 0, -2.06 * j), yaw=y)
        label(people.PEOPLE[c]["name"], (x, 0, 1.95), 0.065)
    sheet(f("people"), 0.98 * n, 2.06, -2.14, res=3600, samples=40)
    for q, part_ in enumerate((list(people.PEOPLE)[:4], list(people.PEOPLE)[4:])):
        fresh()
        z = 0.0
        for c in part_:
            Jc, Mc = rows_of(out, "char_" + c)
            z -= 2.05
            k = 0
            for name in ("talk", "wave", "cheer", "walk", "point"):
                J_ = next(x for x in Jc["clips"] if x["name"] == name)
                for u in (0.28, 0.62) if name != "walk" else (0.05, 0.30):
                    show(out, "char_" + c, None, M=Mc[J_["first"] + int(u * J_["frames"])], at=((k - 4.5) * 1.12, 0, z), yaw=-32 if name != "walk" else -80)
                    k += 1
        sheet(f(f"people_clips_{q + 1}"), 11.2, -0.05, z - 0.08, res=3000, samples=20)
    # the animals, each in its own measure
    fresh()
    z = 0.0
    S = list(sea.SEA)
    for r in range(0, len(S), 3):
        z -= 1.25
        for i, a in enumerate(S[r:r + 3]):
            Ja, Ma = rows_of(out, "sea_" + a)
            L = float(np.ptp(part(out, "sea_" + a)["V"], axis=0).max())
            k = 1.9 / L
            for j, y in enumerate((-38, 150)):
                c = Ja["clips"][0 if a != "seal" else j]
                show(out, "sea_" + a, tints_of(out, "sea_" + a), M=tilt(Ma[c["first"] + c["frames"] // 5]), at=((i - 1) * 4.4 + (j - 0.5) * 2.05, 0, z + 0.55), yaw=y, scale=k)
            label(f"{table.SEA[a]}, {Ja['length']:.2f} m", ((i - 1) * 4.4, 0, z + 1.12), 0.10)
    sheet(f("sea"), 13.2, 0.12, z - 0.15, res=3400, samples=40)
    for a in S:
        fresh()
        Ja, Ma = rows_of(out, "sea_" + a)
        V = part(out, "sea_" + a)["V"]
        L = float(np.ptp(V, axis=0).max())
        k, z = 1.0 / L, 0.0
        for c in Ja["clips"]:
            z -= 0.80
            for i in range(8):
                t = round(i * c["frames"] / 8) if c["loop"] else round(i * (c["frames"] - 1) / 7)
                show(out, "sea_" + a, tints_of(out, "sea_" + a), M=Ma[c["first"] + t], at=((i - 3.5) * 1.05, 0, z + 0.4), yaw=-62, scale=k)
            label(c["name"], (-3.9, 0, z + 0.72), 0.06)
        sheet(f("sea_" + a), 8.4, 0.02, z - 0.10, res=2600, samples=20)
    print(f"HERO proof: pictures in {P}", flush=True)


def tilt(M, a=14):
    """Seen a little from above."""
    from geo import rx
    Q = np.asarray(rx(a))
    Z = M.copy()
    Z[:, :, :3] = np.einsum("ij,bjk->bik", Q, M[:, :, :3])
    Z[:, :, 3] = M[:, :, 3] @ Q.T
    return Z
