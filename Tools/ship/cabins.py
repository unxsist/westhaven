"""Renders the pictures behind the windows: 32 cabins, 4 halls, 8 balcony railings and 4 shops, on one sheet
(Art/Ship/textures/T_ShipCabin_D.jpg). usage: blender -b --python cabins.py -- [samples]"""
import math
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import bpy
import numpy as np
from kit import *
import look

ROOT = Path(__file__).resolve().parents[2]
TMP = ROOT / "Art" / "Ship" / "tmp"
argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
SAMPLES = int(argv[0]) if argv else 96
rng = np.random.default_rng(21)


def pick(*c):
    return c[rng.integers(0, len(c))]


def lamp_at(p, col, power, size=.12):
    d = bpy.data.lights.new("l", "POINT")
    d.energy, d.color, d.shadow_soft_size = power, col, size
    o = bpy.data.objects.new("l", d)
    o.location = (p[0], -p[1], p[2])
    bpy.context.scene.collection.objects.link(o)


def curtain(p, x0, x1, z0, z1, y, col, mat="fabric"):
    n = max(8, int((x1 - x0) * 26))
    x = np.linspace(x0, x1, n)
    ph = rng.uniform(0, 6)
    d = .045 * np.sin((x - x0) * 2 * PI / .15 + ph) + .015 * np.sin(x * 9 + ph)
    q = np.stack([np.stack([x, y + d, np.full(n, z)], 1) for z in (z0, z1)])
    p.sheet(q, mat, col, two=True)


def shoot(name, w, h, width, height, dist=7.0, shift=0.0):
    """Looks along +y at the opening x +-width/2, z 0..height."""
    sc = bpy.context.scene
    c = bpy.data.cameras.new("c")
    c.sensor_fit = "HORIZONTAL"
    c.lens = 36.0 * dist / width
    o = bpy.data.objects.new("c", c)
    o.location = (0, dist, height / 2 + shift)
    o.rotation_euler = (PI / 2, 0, PI)
    c.shift_y = -shift / width
    sc.collection.objects.link(o)
    sc.camera = o
    c.clip_start = dist - .25
    sc.render.resolution_x, sc.render.resolution_y = w, int(round(w * height / width))
    sc.render.filepath = str(TMP / (name + ".png"))
    bpy.ops.render.render(write_still=True)


def start():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    look.gpu()
    sc.render.engine = "CYCLES"
    sc.cycles.samples = SAMPLES
    sc.cycles.use_denoising = True
    sc.cycles.max_bounces = 6
    sc.view_settings.view_transform = "Standard"
    sc.render.image_settings.file_format = "PNG"
    w = bpy.data.worlds.new("w")
    sc.world = w
    w.use_nodes = True
    w.node_tree.nodes["Background"].inputs[0].default_value = (.5, .7, 1, 1)
    w.node_tree.nodes["Background"].inputs[1].default_value = .05
    return Part()


# the room runs from y=0 (the window) to negative... in game axes the viewer stands at -y and looks along +y
def cabin(i):
    p = start()
    W, H, D = 1.5, 2.3, 4.6
    wall = pick("#efe6d6", "#e7dcc8", "#dfe6e6", "#f0eadf", "#d9d2c4")
    wood = pick("#a5744a", "#7c5334", "#c39a68", "#8a6a50")
    tone = pick("#2d6f9c", "#b3402f", "#3d8a6e", "#d08a2a", "#6a4b92", "#1f4a73", "#c2577f", "#5c8fa8")
    p.box(-W - .6, W + .6, 0, D, -.1, 0, "fabric", pick("#6c7a86", "#8c7a66", "#4d6576", "#93887a"), 0)
    p.box(-W - .6, W + .6, 0, D, H + .05, H + .2, "paint", "#f6f3ee", 0)
    p.box(-W - .7, -W - .55, 0, D, 0, H + .1, "paint", wall, 0)
    p.box(W + .55, W + .7, 0, D, 0, H + .1, "paint", wall, 0)
    p.box(-W - .6, W + .6, D, D + .1, 0, H + .1, "paint", wall, 0)
    s = pick(-1, 1)
    kind = i % 8
    bx = s * .55
    # bed with its head against the side wall or the back wall
    if kind < 5:
        p.box(bx - .85, bx + .85, D - 2.3, D - .15, .12, .42, "wood", wood, .02)
        p.box(bx - .84, bx + .84, D - 2.28, D - .2, .42, .66, "fabric", "#f7f5f0", .07)
        p.box(bx - .87, bx + .87, D - 2.1, D - 1.35, .60, .69, "fabric", tone, .03)
        for k in (-.42, .42):
            p.box(bx + k - .32, bx + k + .32, D - .62, D - .30, .66, .98, "fabric", "#fbfaf6", .09)
            p.box(bx + k - .2, bx + k + .2, D - .74, D - .58, .66, .90, "fabric", tone, .07)
        p.box(bx - 1.0, bx + 1.0, D - .12, D, .1, 1.35, "wood", wood, .02)
        for k in (-1.2, 1.2):
            if abs(bx + k) < W + .5:
                p.box(bx + k - .2, bx + k + .2, D - .5, D - .1, .0, .55, "wood", wood, .01)
                p.cyl((bx + k, D - .3, .55), (bx + k, D - .3, .82), .025, "steel", WHITE, 8)
                p.cyl((bx + k, D - .3, .80), (bx + k, D - .3, 1.06), .15, "lamp", rgb("#ffcf8f"), 16, .10)
                lamp_at((bx + k, D - .75, 1.05), (1, .72, .42), 14)
        p.box(bx - .5, bx + .5, D - .03, D + .01, 1.5, 2.05, "paint", pick("#1f4a73", "#d08a2a", "#3d8a6e", "#c2577f"), .01)
        p.box(bx - .36, bx + .36, D - .045, D + .01, 1.58, 1.97, "paint", pick("#f4d8a0", "#bfe1ef", "#f1c1b0"), .01)
    else:
        # a family cabin with bunk beds, or a sitting room
        if kind == 5:
            for z in (.35, 1.35):
                p.box(bx - .95, bx + .95, D - 1.0, D - .1, z, z + .12, "wood", wood, .02)
                p.box(bx - .92, bx + .92, D - .98, D - .12, z + .12, z + .28, "fabric", pick("#ffcf3f", "#58b6e0", "#f07a7a"), .05)
                p.box(bx - .9, bx - .45, D - .9, D - .2, z + .25, z + .42, "fabric", WHITE, .06)
            for k in np.linspace(.2, 1.9, 7):
                p.cyl((bx + .78, D - 1.04, k), (bx + .5, D - 1.04, k), .02, "steel", WHITE, 8)
        else:
            p.box(bx - 1.0, bx + 1.0, D - 1.0, D - .1, .12, .45, "fabric", tone, .06)
            p.box(bx - 1.0, bx + 1.0, D - .35, D - .08, .4, .95, "fabric", tone, .08)
            for k in (-.6, 0, .6):
                p.box(bx + k - .2, bx + k + .2, D - .52, D - .36, .45, .82, "fabric", pick("#f4d28a", "#e9eef0", "#d56a4a"), .07)
            p.cyl((bx * -.2, D - 1.7, 0), (bx * -.2, D - 1.7, .42), .34, "wood", wood, 20)
            p.box(bx - .7, bx + .7, D - .03, D + .01, 1.35, 1.95, "paint", "#17212b", .01)
            p.box(bx - .66, bx + .66, D - .04, D + .01, 1.39, 1.91, "lamp", rgb(pick("#4f8fd0", "#62b58a", "#d08a5a")), 0)
        lamp_at((0, D - 1.2, 1.9), (1, .80, .55), 26)
    # desk with a mirror on the other side, an armchair near the window
    p.box(-s * (W + .5), -s * (W + .05), 1.3, 3.2, .70, .76, "wood", wood, .01)
    p.box(-s * (W + .54), -s * (W + .50), 1.6, 2.8, 1.0, 1.9, "steel", "#dfe8ee", .01)
    if rng.random() < .7:
        ax = -s * .75
        c = pick("#3f5a6b", "#c9b79a", "#9c4a3a", "#4a7a6a")
        p.box(ax - .36, ax + .36, .75, 1.45, .12, .46, "fabric", c, .07)
        p.box(ax - .36, ax + .36, 1.3, 1.5, .4, .95, "fabric", c, .07)
        for k in (-.4, .4):
            p.box(ax + k - .07, ax + k + .07, .78, 1.45, .1, .64, "fabric", c, .05)
    p.cyl((0, 1.8, H + .03), (0, 1.8, H + .06), .18, "lamp", rgb("#ffe2b5"), 20)
    lamp_at((0, 1.8, H - .2), (1, .84, .62), pick(10, 22, 30))
    # curtains: open, half, or closed with the light shining through
    cc = pick("#e9dcc3", "#cfd9dd", "#c9a076", "#7fa5b8", "#d9b7a0", "#efe9dc")
    k = rng.random()
    if i % 8 == 7:
        curtain(p, -W - .1, W + .1, .02, H, .12, cc)
        lamp_at((0, -1.6, 1.3), (1, .80, .52), 150, .5)
    else:
        a = pick(.22, .3, .45, .7)
        b = pick(.22, .3, .6)
        curtain(p, -W - .1, -W + a, .02, H, .12, cc)
        curtain(p, W - b, W + .1, .02, H, .12, cc)
    # frame of the sliding door
    f = "#eef1f2"
    p.box(-.045, .045, -.02, .05, 0, H, "paint", f, .01)
    for x in (-W - .05, W - .02):
        p.box(x, x + .07, -.02, .05, 0, H, "paint", f, .01)
    p.box(-W, W, -.02, .05, H - .06, H + .02, "paint", f, .01)
    p.box(-W, W, -.02, .05, 0, .07, "paint", f, .01)
    p.box(.10, .125, -.06, .0, .95, 1.25, "steel", GREY, .005)
    done(p)
    shoot("cabin%02d" % i, 512, 512, 3.0, 2.3 if False else H, 7.0)


def done(p):
    to_blender(p, "room", look.material)


def chair(p, x, y, yaw, c, z=0):
    q = Part()
    q.box(-.22, .22, -.22, .22, .42, .50, "fabric", c, .03)
    q.box(-.22, .22, .18, .24, .48, .95, "fabric", c, .03)
    for a in (-.19, .19):
        for b in (-.19, .2):
            q.box(a - .02, a + .02, b - .02, b + .02, 0, .42, "wood", "#5a3d28", 0)
    p.put(q, [(x, y, z)], yaw)


def hall(i):
    p = start()
    W, H, D = 4.4, 3.4, 11.0
    base = ("#f1e3cd", "#dfe8ea", "#e9d8cc", "#e4e8dc")[i]
    acc = ("#b3402f", "#2d6f9c", "#7a4aa0", "#3d8a6e")[i]
    p.box(-W - 4, W + 4, 0, D, -.1, 0, "wood" if i != 1 else "fabric", ("#a5744a", "#4d6576", "#7c5334", "#b98a5a")[i], 0)
    p.box(-W - 4, W + 4, 0, D, H + .3, H + .4, "paint", "#f6f3ee", 0)
    p.box(-W - 4, W + 4, D, D + .1, 0, H + .4, "paint", base, 0)
    for k in range(6):
        x = -5 + k * 2.0
        p.box(x - .8, x + .8, D - .06, D, .5, 2.9, "wood", acc if k % 2 else "#c9a878", .02)
        p.box(x + .95, x + 1.05, D - .2, D - .1, 1.2, 2.2, "lamp", rgb("#ffd9a0"), .02)
    for r in range(3):
        for k in range(4):
            x, y = -4.6 + k * 3.0 + .6 * (r % 2), 1.6 + r * 3.0
            if i in (0, 2):
                p.cyl((x, y, 0), (x, y, .72), .06, "steel", WHITE, 10)
                p.cyl((x, y, .72), (x, y, .76), .55, "fabric", "#fbfaf6", 24)
                p.cyl((x, y, .76), (x, y, .92), .06, "lamp", rgb("#ffc27a"), 10)
                for a in range(4):
                    b = a * PI / 2 + .4
                    chair(p, x + .85 * math.cos(b), y + .85 * math.sin(b), b - PI / 2, acc)
            elif i == 1:
                p.box(x - .9, x + .9, y - .4, y + .4, .1, .45, "fabric", (acc, "#e0a23a")[k % 2], .08)
                p.box(x - .9, x + .9, y + .25, y + .5, .4, .95, "fabric", (acc, "#e0a23a")[k % 2], .08)
            else:
                p.box(x - .7, x + .7, y - .25, y + .25, 0, 2.1, "wood", "#8a5f3c", .02)
                for s in range(4):
                    for b in range(12):
                        p.box(x - .62 + b * .105, x - .54 + b * .105, y - .3, y - .1, .12 + s * .5, .46 + s * .5 + rng.uniform(-.08, .05), "paint",
                              pick("#b3402f", "#2d6f9c", "#e0a23a", "#3d8a6e", "#f1e3cd", "#5a3a6e"), .004)
    for k in range(5):
        x = -5 + k * 2.5
        for y in (2.5, 6.5):
            p.cyl((x, y, H - .5), (x, y, H - .2), .34, "lamp", rgb(("#ffd49a", "#ffe9c9", "#ffc6a0", "#fff0cf")[i]), 20, .30)
            p.cyl((x, y, H - .2), (x, y, H + .3), .015, "steel", GREY, 6)
            lamp_at((x, y, H - .9), (1, .80, .55), 30, .3)
    done(p)
    shoot("hall%d" % i, 1024, 512, 8.0, 3.2, 14.0)


def rail(i):
    """The lower part of a balcony through its blue glass: the feet of the door, a chair, a table."""
    p = start()
    p.box(-2, 2, 1.65, 1.75, 0, 2.4, "paint", "#eef1f2", 0)
    p.box(-1.3, 1.3, 1.62, 1.66, .1, 2.3, "paint", pick("#4f6b7a", "#8a7660", "#5c7f93"), 0)
    p.box(-.05, .05, 1.58, 1.66, 0, 2.3, "paint", "#dfe5e8", 0)
    p.box(-2, 2, 0, 1.7, -.1, 0, "teak", WHITE, 0)
    for k, x in enumerate((-.75, .7)):
        if i % 4 != 3:
            chair(p, x, 1.0, pick(.3, -.4, PI + .3, 1.2), pick("#e8ecee", "#2d6f9c", "#e0a23a", "#6f4a2e"))
    if i % 3:
        p.cyl((0, 1.0, 0), (0, 1.0, .5), .03, "steel", WHITE, 8)
        p.cyl((0, 1.0, .5), (0, 1.0, .53), .28, "wood", "#a5744a", 20)
    if i % 4 == 1:
        p.box(-1.1, -.6, .12, .16, .2, 1.0, "fabric", pick("#f07a3a", "#3fb4d8", "#ffd24a"), .01)
    lamp_at((0, .9, 2.1), (1, .85, .65), 30)
    done(p)
    shoot("rail%d" % i, 512, 256, 2.9, 1.1, 6.0)


def shop(i):
    p = start()
    W, H, D = 3.0, 3.6, 5.5
    base = ("#e9dfc9", "#f2f2f0", "#f3dfc4", "#e6edf0")[i]
    p.box(-W - 1, W + 1, 0, D, -.1, 0, "wood" if i != 3 else "stone", "#c9a878" if i != 3 else WHITE, 0)
    p.box(-W - 1, W + 1, 0, D, H + .1, H + .2, "paint", "#faf8f4", 0)
    p.box(-W - .5, W + .5, D, D + .1, 0, H + .1, "paint", base, 0)
    for s in (-1, 1):
        p.box(s * (W + .3), s * (W + .45), 0, D, 0, H + .1, "paint", base, 0)
    cols = ("#b3402f", "#2d6f9c", "#e0a23a", "#3d8a6e", "#7a4aa0", "#f1e3cd", "#d8577f", "#22303c")
    if i == 0:                                         # books
        for x in (-2.2, 0, 2.2):
            p.box(x - 1.0, x + 1.0, D - .4, D - .05, 0, 2.9, "wood", "#7c5334", .02)
            for r in range(6):
                q = x - .92
                while q < x + .85:
                    w = rng.uniform(.03, .09)
                    p.box(q, q + w, D - .5, D - .15, .12 + r * .46, .12 + r * .46 + rng.uniform(.24, .38), "paint", cols[rng.integers(0, 8)], .004)
                    q += w + .006
        for x in (-1.5, 1.4):
            p.box(x - .7, x + .7, 1.5, 2.4, 0, .8, "wood", "#a5744a", .02)
            for k in range(14):
                a, b = x + rng.uniform(-.6, .5), rng.uniform(1.55, 2.1)
                p.box(a, a + .16, b, b + .22, .8, .8 + rng.uniform(.04, .22), "paint", cols[rng.integers(0, 8)], .005)
    elif i == 1:                                       # clothes
        for r, (y, z) in enumerate(((D - .5, 1.75), (2.6, 1.35), (1.2, 1.3))):
            p.cyl((-2.6, y, z), (2.6, y, z), .02, "steel", WHITE, 8)
            for k in range(26):
                x = -2.5 + k * .2 + rng.uniform(-.03, .03)
                if r and abs(x) < .5:
                    continue
                p.box(x - .03, x + .03, y - .24, y + .24, z - rng.uniform(.6, .9), z - .06, "fabric", cols[rng.integers(0, 8)], .02)
        p.box(-.7, .7, D - .06, D, 2.1, 3.1, "lamp", rgb("#ffd9b0"), .02)
    elif i == 2:                                       # bakery and pizza
        p.box(-2.6, 2.6, 1.6, 2.4, 0, 1.0, "wood", "#8a5f3c", .03)
        p.box(-2.6, 2.6, 1.55, 1.6, .25, .85, "paint", "#b3402f", .01)
        for k in range(22):
            x = -2.4 + k * .225
            p.ball((x, 1.85 + .2 * (k % 2), 1.08), .10, "paint", pick("#c98a3c", "#e0a860", "#9c5f2a"), 12, 6)
        for r in range(3):
            p.box(-2.6, 2.6, D - .45, D - .05, 1.3 + r * .55, 1.34 + r * .55, "wood", "#a5744a", .01)
            for k in range(18):
                x = -2.4 + k * .28
                p.ball((x, D - .25, 1.45 + r * .55), .12, "paint", pick("#c98a3c", "#e0a860", "#9c5f2a", "#efd29a"), 12, 6)
    else:                                              # the hall of the terminal
        for x in (-2.0, 0, 2.0):
            p.box(x - .8, x + .8, 3.2, 3.8, 0, 1.1, "paint", "#0f3f78", .03)
            p.box(x - .85, x + .85, 3.1, 3.9, 1.1, 1.16, "wood", "#c9a878", .02)
            p.box(x - .7, x + .7, D - .05, D, 2.2, 2.9, "lamp", rgb(("#5fc0ff", "#ffd24a", "#6ee0a0")[int(x / 2) + 1]), .02)
            for k in range(3):
                p.cyl((x - .6 + k * .6, 1.4, 0), (x - .6 + k * .6, 1.4, 1.0), .03, "steel", WHITE, 10)
    for x in (-1.8, 0, 1.8):
        for y in (1.2, 3.6):
            p.cyl((x, y, H + .05), (x, y, H + .09), .16, "lamp", rgb("#fff0d2"), 18)
            lamp_at((x, y, H - .3), (1, .88, .70), 38, .15)
    done(p)
    shoot("shop%d" % i, 1024, 1024, 5.6, 3.4, 9.0)


def sheet():
    S = 4096
    A = np.zeros((S, S, 3), np.float32)

    def put(name, x, y, w, h):
        im = bpy.data.images.load(str(TMP / (name + ".png")))
        im.colorspace_settings.name = "Non-Color"
        a = np.empty(im.size[0] * im.size[1] * im.channels, np.float32)
        im.pixels.foreach_get(a)
        a = a.reshape(im.size[1], im.size[0], im.channels)[::-1, :, :3]
        # only the opening was rendered: stretch it to the place on the sheet
        t = (np.arange(h) + .5) / h * a.shape[0] - .5
        i0 = np.clip(np.floor(t).astype(int), 0, a.shape[0] - 1)
        i1 = np.minimum(i0 + 1, a.shape[0] - 1)
        f = np.clip(t - i0, 0, 1)[:, None, None]
        A[y:y + h, x:x + w] = (a[i0] * (1 - f) + a[i1] * f)[:, :w]
    for i in range(32):
        put("cabin%02d" % i, i % 8 * 512, i // 8 * 512, 512, 512)
    for i in range(4):
        put("hall%d" % i, i * 1024, 2048, 1024, 512)
    for i in range(8):
        put("rail%d" % i, i * 512, 2560, 512, 256)
    for i in range(4):
        put("shop%d" % i, i * 1024, 3072, 1024, 1024)
    im = bpy.data.images.new("sheet", S, S, alpha=False)
    px = np.ones((S, S, 4), np.float32)
    px[..., :3] = A[::-1]
    im.colorspace_settings.name = "Non-Color"
    im.pixels.foreach_set(px.ravel())
    sc = bpy.context.scene
    im.filepath_raw = str(ROOT / "Art" / "Ship" / "textures" / "T_ShipCabin_D.png")
    im.file_format = "PNG"
    im.save()


TMP.mkdir(parents=True, exist_ok=True)
only = argv[1:] if len(argv) > 1 else None
for f, n, k in ((cabin, 32, "cabin"), (hall, 4, "hall"), (rail, 8, "rail"), (shop, 4, "shop")):
    for i in range(n):
        if only and k not in only and "%s%d" % (k, i) not in only:
            continue
        rng = np.random.default_rng(100 + i * 7 + len(k))
        f(i)
sheet()
print("CABINS_READY", flush=True)
