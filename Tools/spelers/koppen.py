"""The faces on the cards of "Wie speelt er?": his own head, his clothes to the shoulders and his hat, in layers that take his colours in the game.
MEE="Tools/hero Tools/spelers" HAAL="uit" ../beest.sh <workshop> blender -b --factory-startup --python Tools/spelers/koppen.py -- <folder with the built parts> uit [a few names]
One sheet of 13 x 13 pictures. heads (bare, under a hat, in a helmet) x 9: as it is, skin, hair. clothes x 9: as it is, main colour, second colour, skin.
hats x 10: as it is, main colour, second colour. The game lays them over each other (IslandSpelersKop.cpp)."""
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), "hero"))
import bpy
import numpy as np

import hats
import heads
import hero
import outfits
import proof
import studio

FROM, TO, *ONLY = sys.argv[sys.argv.index("--") + 1:]
TO = os.path.abspath(TO)
os.makedirs(TO, exist_ok=True)
SIDE, PX, MID, WIDE = 13, 315, 1.150, 0.66        # pictures along the sheet, points of each, the height of the middle and how much of the world it shows
HAT = list(hats.HATS)
rig, _ = hero.rig()
J, M = proof.rows_of(FROM, "hero")
POSE = M[{c["name"]: c["first"] for c in J["clips"]}["idle"] + 8]
WHITE = [(1.0, 1.0, 1.0)] * 4
YAW = -24


def soft_light():
    """White has to stay just under white, or the colours wash out."""
    sc = bpy.context.scene
    sc.world.node_tree.nodes["Background"].inputs[1].default_value = 0.52


def glow(name, strand):
    """What of it takes which colour: main, second and the fourth one (skin) as red, green and blue light."""
    key = "_mask_" + ("strand" if strand else name)
    m = bpy.data.materials.get(key)
    if m:
        return m
    if strand:
        m = proof.hairmat(FROM, (0.5, 0.5, 0.5)).copy()
        m.name = key
        b = m.node_tree.nodes["Principled BSDF"]
        for l in list(b.inputs["Base Color"].links):
            m.node_tree.links.remove(l)
        b.inputs["Base Color"].default_value = (0, 0, 0, 1)
        b.inputs["Specular IOR Level"].default_value = 0
        b.inputs["Emission Color"].default_value = (0, 1, 0, 1)
        b.inputs["Emission Strength"].default_value = 1
        return m
    mask = proof.load_img(os.path.join(FROM, name) + "_mask.png", 4)
    im = bpy.data.images.new(key, mask.shape[1], mask.shape[0], alpha=False, float_buffer=True)
    im.colorspace_settings.name = "Non-Color"          # before the points go in: afterwards it throws them away
    px = np.ones(mask.shape[:2] + (4,), np.float32)
    px[..., :3] = mask[..., [0, 1, 3]][::-1]
    im.pixels.foreach_set(px.ravel())
    im.pack()
    m = bpy.data.materials.new(key)
    m.use_nodes = True
    nt = m.node_tree
    nt.nodes.clear()
    o, e, t, u = (nt.nodes.new(k) for k in ("ShaderNodeOutputMaterial", "ShaderNodeEmission", "ShaderNodeTexImage", "ShaderNodeUVMap"))
    t.image = im
    u.uv_map = "uv"
    nt.links.new(u.outputs[0], t.inputs[0])
    nt.links.new(t.outputs[0], e.inputs[0])
    nt.links.new(e.outputs[0], o.inputs[0])
    return m


def render(samples, denoise):
    sc = bpy.context.scene
    sc.render.film_transparent = True
    path = os.path.join(TO, "_een.exr")
    studio.shoot(path.replace(".exr", ".png"), (0, 0, MID), 30, az=0, el=2, res=(8, 8), samples=1, ortho=WIDE, ground=False, sun=2.1)      # the camera and the lamps
    soft_light()
    sc.render.resolution_x = sc.render.resolution_y = PX
    sc.cycles.samples = samples
    sc.cycles.use_denoising = denoise
    sc.render.image_settings.file_format = "OPEN_EXR"
    sc.render.image_settings.color_mode = "RGBA"
    sc.render.filepath = path
    bpy.ops.render.render(write_still=True)
    im = bpy.data.images.load(path, check_existing=False)
    a = np.empty(PX * PX * 4, np.float32)
    im.pixels.foreach_get(a)
    bpy.data.images.remove(im)
    a = a.reshape(PX, PX, 4)[::-1].copy()
    k = np.maximum(a[..., 3:4], 1e-4)
    a[..., :3] = np.where(a[..., 3:4] > 1e-3, a[..., :3] / k, 0)
    return a


def grown(rgb, alpha):
    """The colour of the edge goes on for a while where there is nothing, so that no dark line comes along it."""
    has = (alpha > 0.02).astype(np.float32)[..., None]
    c = rgb * has
    for _ in range(10):
        n, w = np.zeros_like(c), np.zeros_like(has)
        for dy, dx in ((0, 1), (0, -1), (1, 0), (-1, 0), (1, 1), (-1, -1), (1, -1), (-1, 1)):
            n += np.roll(c, (dy, dx), (0, 1))
            w += np.roll(has, (dy, dx), (0, 1))
        new = (has < 0.5) & (w > 0)
        c = np.where(new, n / np.maximum(w, 1e-4), c)
        has = np.where(new, 1.0, has)
    return c


def dressed(obs, name, how):
    for ob in obs:
        if ob.name.startswith(name + "_g"):            # glass takes no colour
            ob.hide_render = how != "true"
            continue
        strand = ob.name.startswith(name + "_k")
        if how == "mask":
            m = glow(name, strand)
        elif strand:
            m = proof.hairmat(FROM, (1, 1, 1) if how == "white" else proof.tints_of(FROM, name)[1])
        else:
            m = proof.material(FROM, name, WHITE if how == "white" else proof.tints_of(FROM, name))
        ob.data.materials.clear()
        ob.data.materials.append(m)


def tiles(name, layers, hide=0, behind=None, behind_hide=0):
    """The picture as it is, and one for each colour it takes: white, as thick as that colour lies there."""
    for ob in list(bpy.data.objects):
        bpy.data.objects.remove(ob, do_unlink=True)
    obs = proof.show(FROM, name, proof.tints_of(FROM, name), M=POSE, yaw=YAW, hide=hide, rig=rig)
    if behind:                                        # his head, for what it hides: it is on a picture of its own
        for ob in proof.show(FROM, behind, proof.tints_of(FROM, behind), M=POSE, yaw=YAW, hide=behind_hide, rig=rig):
            ob.is_holdout = True
    dressed(obs, name, "true")
    true = render(64, True)
    dressed(obs, name, "white")
    white = render(64, True)
    dressed(obs, name, "mask")
    mask = render(32, False)
    out = [np.concatenate([grown(true[..., :3], true[..., 3]), true[..., 3:4]], 2)]
    rgb = grown(white[..., :3], white[..., 3])
    for c in layers:
        out.append(np.concatenate([rgb, np.clip(mask[..., c:c + 1], 0, 1) * mask[..., 3:4]], 2))
    print("KOP", name, hide, round(time.process_time()), flush=True)
    return out


studio.reset()
studio.gpu()
todo = [("head_" + h, (0, 1), v, None, 0) for v in (0, 1, 2) for h in heads.HEADS]
todo += [("outfit_" + o, (0, 1, 2), 0, "head_short", 0) for o in outfits.OUTFITS]
todo += [("hat_" + k, (0, 1), 0, "head_short", hats.HATS[k]["hide"]) for k in HAT]
sheet = np.zeros((SIDE * PX, SIDE * PX, 4), np.float32)
at = 0
for name, layers, hide, behind, bh in todo:
    n = 1 + len(layers)
    if not ONLY or any(o in name for o in ONLY):
        for i, a in enumerate(tiles(name, layers, hide, behind, bh)):
            y, x = divmod(at + i, SIDE)
            sheet[y * PX:(y + 1) * PX, x * PX:(x + 1) * PX] = a
    at += n
print("KOPPEN", at, "of", SIDE * SIDE, "max", float(np.percentile(sheet[..., :3], 99.5)), flush=True)
rgb = np.clip(sheet[..., :3], 0, 1)
sheet[..., :3] = np.where(rgb <= 0.0031308, rgb * 12.92, 1.055 * np.maximum(rgb, 1e-6) ** (1 / 2.4) - 0.055)
N = 4096
page = np.zeros((N, N, 4), np.float32)
page[:SIDE * PX, :SIDE * PX] = sheet
im = bpy.data.images.new("koppen", N, N, alpha=True)
im.colorspace_settings.name = "Non-Color"
im.alpha_mode = "CHANNEL_PACKED"
im.pixels.foreach_set(page[::-1].ravel())
im.file_format = "PNG"
im.filepath_raw = os.path.join(TO, "koppen.png")
im.save()
for f in ("_een.exr", "_een.png"):
    p = os.path.join(TO, f)
    if os.path.exists(p):
        os.remove(p)


def hexed(t):
    return "0x" + "".join("%02x" % max(0, min(255, round(255 * c))) for c in t)


with open(os.path.join(TO, "Koppen.inl"), "w", newline="\n") as f:
    f.write("// Made by Tools/spelers/koppen.py: do not change it here.\n#pragma once\nnamespace koppen\n{\nconstexpr int Side=%d, Px=%d, Sheet=%d, Kinds=3, Heads=%d, Clothes=%d, Hats=%d;\n" % (SIDE, PX, N, len(heads.HEADS), len(outfits.OUTFITS), len(HAT)))
    f.write("constexpr int Shirt=Kinds*Heads*3, Hat=Shirt+Clothes*4;          // where they begin on the sheet\n")
    f.write("constexpr unsigned ShirtDye[][2]={%s};\n" % ",".join("{%s,%s}" % (hexed(outfits.OUTFITS[o][1][0]), hexed(outfits.OUTFITS[o][1][1])) for o in outfits.OUTFITS))
    f.write("constexpr unsigned HatDye[][2]={%s};\n" % ",".join("{%s,%s}" % tuple(hexed(c) for c in hats.HATS[k]["tints"][:2]) for k in HAT))
    f.write("constexpr int Hides[]={%s};\n}\n" % ",".join(str(hats.HATS[k]["hide"]) for k in HAT))
print("KOPPEN_READY", flush=True)
