"""South garden: the tree house with its stairs and slide, the trampoline, a football pitch, stepping stones."""
import math
import numpy as np
from kit import lin, mix, shade, put, circle, rounded, minus, spline
from plan import *
import furniture as F
import toys as T
import green
import ballen
import drijf
import tuimel
import droom
import pannen
import padden

PI = math.pi
N_, S_, W_, E_ = -PI / 2, PI / 2, PI, 0.
G = -.08                                                       # the lawn
D = (4.4, 10.8, 39.6, 45.4)                                    # deck of the tree house
H = 3.2
ZIP = (11.75, 40.7, 121.)                                       # the zip line: x of its start, y, x where he lets go (over the sea)


def build(P):
    treehouse(P); trampoline(P); pitch(P); ballen.build(P); drijf.build(P); tuimel.build(P); droom.build(P); pannen.build(P); padden.build(P)
    k = P.mesh("Garden"); g = np.random.default_rng(2)
    for a, b in (((15.6, 30.7), (8.4, 33.0)), ((20., 30.7), (21.8, 34.6)), ((6.2, 33.0), (-9.0, 37.5))):
        a, b = np.array(a), np.array(b); n = max(2, int(np.linalg.norm(b - a) / .82))
        for i in range(n + 1):
            p = a + (b - a) * i / n + g.normal(0, .07, 2); r = g.uniform(.3, .38); k.prism([(p[0] + r * u * math.cos(t), p[1] + r * u * math.sin(t)) for t, u in zip(np.linspace(0, math.tau, 13)[:-1], g.uniform(.86, 1.1, 12))], G - .1, G + .045, "Stone", shade("#b9b1a3", g.uniform(.85, 1.1)), b=.02, bottom=False)


def prune(k, box):
    """Saw off the branches of the tree put last that would grow through the hut."""
    for mat, d in k.parts.items():
        if mat.startswith("P_jacaranda") and d["t"]:
            V = np.concatenate(d["P"]); t = d["t"][-1]; c = V[t].mean(1); d["t"][-1] = t[~((c[:, 0] > box[0]) & (c[:, 0] < box[1]) & (c[:, 1] > box[2]) & (c[:, 1] < box[3]) & (c[:, 2] > box[4]) & (c[:, 2] < box[5]))]


def zipfeet(n=24):
    """Where his feet go: from the plank beside the tree house, sagging a little, over the beach and out over the sea."""
    out = []
    for i in range(n + 1):
        t = i / n; t = t if i > 1 else t * .55
        x = ZIP[0] + (ZIP[2] - ZIP[0]) * t; z = H + .12 + (-3.9 - H - .12) * t - 1.6 * t * (1 - t)      # his toes stay half a metre above the sand (Terrain), and a metre and a half above the sea at the end
        out.append((x, ZIP[1] - .7 * t, z))
    return out


def zipline(P, k, g, wood):
    """A plank beside the deck, a gallows with a lantern, a steel cable to a striped mast in the sea; the grip with its wheels is a part of its own."""
    x1, (a, y, b) = D[1], ZIP; hang = 2.05
    for i in range(9):
        k.box(x1 + i * .16, x1 + .155 + i * .16, y - .62, y + .62, H - .04, H, "Wood", shade(wood, g.uniform(.85, 1.15)), .006, rnd=True)
    P.slab(x1 - .05, x1 + 1.45, y - .62, y + .62, H - .3, H, "zip plank")
    for s in (-1, 1):
        k.rod((x1 + .1, y + s * .5, H - .1), (x1 - .1, y + s * .5, H - 1.3), .05, "Wood", shade(wood, .7), 10); k.rod((x1 + 1.3, y + s * .5, H - .08), (x1 - .1, y + s * .5, H - 1.5), .045, "Wood", shade(wood, .7), 10)
        yy = y + s * .68; k.cbox(x1 + .12, yy, H + 1.3, .11, .11, 2.9, "Wood", shade(wood, .8), .012); k.cbox(x1 + 1.36, yy, H + .5, .07, .07, 1.0, "Wood", shade(wood, .8), .01)
        k.rod((x1 + .12, yy, H + .95), (x1 + 1.36, yy, H + .95), .03, "Fabric", "#d9b676", 8); k.rod((x1 + .12, yy, H + .5), (x1 + 1.36, yy, H + .5), .02, "Fabric", "#d9b676", 8); P.slab(x1 + .05, x1 + 1.4, yy - .05, yy + .05, H, H + 1.05, "rail")
    k.box(x1 + .04, x1 + .20, y - .86, y + .86, H + 2.62, H + 2.80, "Wood", shade(wood, .75), .02)
    for i in range(7):                                                              # bunting under the beam
        c = (RED, SUN, SEA, GREEN)[i % 4]; q = y - .6 + i * .2
        k.grid(np.array([[(x1 + .22, q - .08, H + 2.60), (x1 + .22, q + .08, H + 2.60)], [(x1 + .22, q - .002, H + 2.42), (x1 + .22, q + .002, H + 2.42)]]), np.broadcast_to((1., 0., 0.), (2, 2, 3)), np.zeros((2, 2, 2)), "Fabric", c)
    F.pendant(k, x1 + .12, y - .45, H + 2.4, H + 2.62, .08, "#3a2a20", "globe", (1., .78, .42))
    line = [(p[0], p[1], p[2] + hang) for p in zipfeet()]; e = line[-1]; top = (b + 5., e[1], e[2] + .10)
    k.tube([(x1 + .12, y, H + 2.62), *line, top], .013, "Metal", "#aeb6bd", 6)
    # the mast in the sea: red and white, a ball on it, two stays, a ring of floats round its foot
    mx, my = top[0], top[1]; sea = -5.
    for i in range(9):
        z = -16.4 + i * 1.75; k.cyl(mx, my, z, z + 1.65, .17, "Gloss", RED if i % 2 else "#f7f4ee", 20, b=0)
    P.slab(mx - .2, mx + .2, my - .2, my + .2, -17., top[2] + .2, "zip mast")
    k.ball(mx, my, top[2] + .62, .30, .30, .30, "Gloss", SUN, 20, 12); k.rod((mx, my, top[2] + .3), (mx, my, top[2] + 2.0), .02, "Metal", STEEL, 8)
    k.grid(np.array([[(mx + .02 + .9 * u, my + .06 * math.sin(u * 5), top[2] + 1.95 - .5 * v * (1 - .55 * u) - .2 * u) for u in np.linspace(0, 1, 9)] for v in (0., 1.)]), np.broadcast_to((0., 1., 0.), (2, 9, 3)), np.zeros((2, 9, 2)), "Fabric", SEA)
    k.grid(np.array([[(mx + .02 + .9 * u, my - .004 + .06 * math.sin(u * 5), top[2] + 1.95 - .5 * v * (1 - .55 * u) - .2 * u) for u in np.linspace(0, 1, 9)] for v in (0., 1.)]), np.broadcast_to((0., -1., 0.), (2, 9, 3)), np.zeros((2, 9, 2)), "Fabric", SEA)
    for s in (-1, 1):
        k.rod((mx, my, top[2] + .1), (mx + 5., my + s * 5., -14.5), .012, "Metal", "#aeb6bd", 6)
    for i in range(10):
        q = math.tau * i / 10; k.ball(mx + .72 * math.cos(q), my + .72 * math.sin(q), sea + .06, .23, .23, .2, "Gloss", ("#f7f4ee", ORANGE)[i % 2], 14, 9)
    # the grip: two wheels over the cable, a bar for two hands. The origin is on the cable, it hangs to z -.43
    t = P.part("KabelKar")
    for x in (-.10, .10):
        for s in (-1, 1):
            t.rod((x, s * .016, .035), (x, s * .010, .035), .045, "Metal", "#d8dde2", 16)
    t.box(-.16, .16, -.024, -.018, -.10, .06, "Gloss", RED, .002); t.box(-.16, .16, .018, .024, -.10, .06, "Gloss", RED, .002); t.rod((0, 0, -.09), (0, 0, -.41), .012, "Metal", STEEL, 8)
    t.rod((0, -.26, -.42), (0, .26, -.42), .017, "Metal", STEEL, 10); [t.rod((0, s * .12, -.42), (0, s * .27, -.42), .026, "Plain", "#1c2026", 12) for s in (-1, 1)]; t.ball(0, 0, -.085, .04, .04, .04, "Gloss", SUN, 12, 8)
    P.glide("kabelbaan", zipfeet(), 10.5, False)


def treehouse(P):
    k = P.mesh("Treehouse"); h = P.mesh("Hedges"); x0, x1, y0, y1 = D; wood = "#a5794c"
    put(h, "jacaranda_a", 7.7, 48.1, G - .05, 1.9, .78); prune(h, (x0 - .4, x1 + .4, y0 - .6, y1 + .25, H - .2, H + 4.1)); P.slab(7.1, 8.3, 47.5, 48.7, -.5, 4., "trunk")
    for a in np.linspace(0, math.tau, 8)[:-1]:
        green.grass(h, 7.7 + 1.5 * math.cos(a), 48.1 + 1.5 * math.sin(a), G, .3, .5, 50, "#7c8f4a", int(a * 10) + 1)
    # deck on posts
    P.slab(x0, x1, y0, y1, H - .3, H, "tree deck"); g = np.random.default_rng(3)
    n = round((x1 - x0) / .16)
    for i in range(n):
        k.box(x0 + i * (x1 - x0) / n + .004, x0 + (i + 1) * (x1 - x0) / n - .004, y0 + g.uniform(-.04, .03), y1 + g.uniform(-.03, .06), H - .04, H, "Wood", shade(wood, g.uniform(.8, 1.18)), .006, rnd=True)
    for y in (y0 + .25, (y0 + y1) / 2, y1 - .25):
        k.cbox((x0 + x1) / 2, y, H - .14, x1 - x0, .12, .2, "Wood", shade(wood, .7), .012)
    for x in (x0 + .3, x1 - .3):
        for y in (y0 + .25, y1 - .25):
            k.cyl(x, y, G - .1, H - .04, .13, "Wood", shade(wood, .75), 16, b=.01); P.slab(x - .15, x + .15, y - .15, y + .15, G, H - .4)
            s = 1 if y < 42 else -1; k.rod((x, y, H - .9), (x, y + s * .8, H - .2), .05, "Wood", shade(wood, .75), 10)
    # stairs
    sx, sy0, hw = 7.6, 34.0, 1.2; P.stair(sx, sy0, G + .08, sx, y0, H, hw); m = 19; run, rise = (y0 - sy0) / m, H / m; f = lambda y: H * (y - sy0) / (y0 - sy0)
    for i in range(m):
        y = sy0 + i * run; z = (i + 1) * rise; k.box(sx - hw, sx + hw, y - .02, y + run, z - .05, z, "Wood", shade(wood, g.uniform(.85, 1.15)), .01, rnd=True)
    for s in (-1, 1):
        x = sx + s * (hw + .04)
        with k.at(x, 0, 0):
            k.plate([(sy0 - .25, G), (sy0 + .15, G), (y0, H - .34), (y0, H - .02), (sy0 - .25, .12)], .07, "Wood", shade(wood, .75), -.035, .008)
        for i in range(6):
            a = sy0 + (y0 - sy0) * i / 5; k.cbox(x, a, f(a) + .48, .07, .07, 1.1, "Wood", shade(wood, .8), .01)
        k.rod((x, sy0 - .1, 1.0), (x, y0, H + 1.0), .035, "Wood", shade(wood, .95), 12); k.rod((x, sy0, .52), (x, y0, H + .5), .014, "Fabric", "#d9b676", 8)
        for i in range(4):
            a, b = sy0 + (y0 - sy0) * i / 4, sy0 + (y0 - sy0) * (i + 1) / 4; P.slab(x - .05, x + .05, a, b, max(-.1, f(a) - .4), f(b) + .9, "rail")
    for a, b in ((35.9, 37.1), (37.1, 38.4)):
        P.slab(sx - hw, sx + hw, a, b, -.1, f(a) - .3, "below stairs")
    # fence of the deck, with gaps for the stairs and the slide
    sl = (41.4, 43.0)
    for ax, n_, a, b in (("x", y0 + .05, x0, sx - hw - .04), ("x", y0 + .05, sx + hw + .04, x1), ("y", x1 - .05, y0, ZIP[1] - .66), ("y", x1 - .05, ZIP[1] + .66, y1), ("x", y1 - .05, x0, x1), ("y", x0 + .05, y0, sl[0]), ("y", x0 + .05, sl[1], y1)):
        k.ax(ax, a, b, n_ - .05, n_ + .05, H + .92, H + 1.0, "Wood", shade(wood, .95), .015); k.ax(ax, a, b, n_ - .025, n_ + .025, H + .12, H + .2, "Wood", shade(wood, .85), .01); m = max(2, round((b - a) / .17))
        for i in range(m + 1):
            q = a + (b - a) * i / m; big = i in (0, m); p = (q, n_) if ax == "x" else (n_, q); w = .09 if big else .05; k.cbox(*p, H + (.54 if big else .5), w, w, 1.08 if big else .84, "Wood", shade(wood, g.uniform(.8, 1.12)), .01, roll=0 if big else g.uniform(-.03, .03))
        P.slab(*((a, b, n_ - .05, n_ + .05) if ax == "x" else (n_ - .05, n_ + .05, a, b)), H - .1, H + 1.05, "rail")
    # the hut: open to the stairs, crooked planks in three colours, a roof of shingles
    hx0, hx1, hy0, hy1, top = 4.9, 10.3, 42.2, 45.1, H + 2.75
    for x in (hx0, hx1):
        for y in (hy0, hy1):
            k.cbox(x, y, H + 1.3, .13, .13, 2.6, "Wood", shade(wood, .7), .014)
    cols = ("#a5794c", "#c08a52", "#8a6440", "#4f8fa8", "#c9a05e")
    for ax, n_, a, b, win in (("x", hy1, hx0, hx1, (6.4, 8.8)), ("y", hx0, hy0, hy1, (43.0, 44.4)), ("y", hx1, hy0, hy1, (43.0, 44.4))):
        m = round((b - a) / .2)
        for i in range(m):
            q0, q1 = a + (b - a) * i / m, a + (b - a) * (i + 1) / m; c = shade(cols[int(g.choice(5, p=[.3, .25, .2, .12, .13]))], g.uniform(.85, 1.15)); t = H + 2.5 + g.uniform(-.06, .08); parts = [(H, t)] if not (win[0] < (q0 + q1) / 2 < win[1]) else [(H, H + .95), (H + 1.95, t)]
            for lo, hi in parts:
                k.ax(ax, q0 + .004, q1 - .004, n_ - .018, n_ + .018, lo, hi, "Wood", c, .005, rnd=True)
        for z in (H + .95, H + 1.95):
            k.ax(ax, win[0] - .1, win[1] + .1, n_ - .05, n_ + .05, z - .035, z + .035, "Wood", "#f1ece0", .008)
        P.slab(*((a, b, n_ - .04, n_ + .04) if ax == "x" else (n_ - .04, n_ + .04, a, b)), H, H + 2.5, "hut wall")
    ym, rz = (hy0 + hy1) / 2, top + 1.15                        # roof: ridge along x
    for s in (-1, 1):
        e = np.array([0., s * (hy1 - hy0 + 1.1) / 2, -1.15]); L = np.linalg.norm(e); ang = math.atan2(1.15, abs(e[1])); rows = 8
        with k.at((hx0 + hx1) / 2, ym, rz, 0, roll=0):
            for j in range(rows):
                c = e * (j + .5) / rows; w = L / rows * 1.35; m = 26
                for i in range(m):
                    k.cbox(-3.1 + (i + .5 * (j % 2) + .25) * 6.2 / m, c[1], c[2] + .03, 6.2 / m - .008, w, .022, "Wood", shade("#8a5a3c", g.uniform(.7, 1.2)), .004, roll=s * (-ang + .05) if 0 else -s * ang + s * .05, rnd=True)
    k.rod(((hx0 + hx1) / 2 - 3.15, ym, rz + .05), ((hx0 + hx1) / 2 + 3.15, ym, rz + .05), .06, "Wood", "#6d4630", 10); P.slab(hx0 - .3, hx1 + .3, hy0 - .4, hy1 + .4, top, top + .2, "hut roof")
    for x in (hx0, hx1):                                                            # gables
        with k.at(x, 0, 0):
            k.plate([(hy0 - .1, top - .05), (hy1 + .1, top - .05), (ym, rz - .05)], .03, "Wood", "#c08a52", -.015, .004)
    with k.at(7.6, hy0 - .1, top - .05, N_):
        k.box(-.02, .03, -1.0, 1.0, -.42, .4, "Wood", "#6d4630", .015)
        with k.at(.034, 0, 0):
            F.pic(k, "sign_tree", 1.8, None, 0)
    # inside: cushions, a crate with comics, the map, a treasure box, lanterns
    F.carpet(k, 5.6, 9.6, 42.6, 44.8, H, "#c8553c", "#f2d9a0", "Plush", .06, .12)
    for x, y, c, a in ((5.5, 44.6, SEA, .4), (6.1, 44.75, SUN, 1.2), (9.7, 44.6, GREEN, 2.2)):
        F.pillow(k, x, y, H + .25, .5, c, N_ + a * .2, 1.15, t=.18)
    with k.at(9.75, 43.2, H, PI):
        put(k, "treasure_chest", 0, 0, 0, 0, .8)
    P.slab(9.4, 10.2, 42.8, 43.6, H, H + .5)
    with k.at(5.35, 43.6, H, 0):
        k.box(-.25, .25, -.35, .35, 0, .32, "Wood", "#c9a05e", .01); F.books(k, -.3, .3, .1, .3, .3, .02, 5)
    F.framed(k, "cavemap", 7.6, hy1 - .02, H + 2.24, N_, None, .42, fw=.02, col="#6d4630", mount=0) if 0 else None
    put(k, "binoculars", 7.2, hy1, H + .99, N_, 1.)
    for x in (hx0 + .5, hx1 - .5, 7.6):
        F.pendant(k, x, ym, top - .55 if x != 7.6 else top - .45, rz - .2 if x == 7.6 else top, .1, "#3a2a20", "globe", (1., .74, .4))
    P.lamp(7.6, ym - .4, top - .5, 8., 55.); P.nook("boomhut", 7.6, 43.2, H, -90, 2.)
    # flag, bucket on a rope, climbing net, tyre swing
    fx, fy = x1 - .05, y0 + .05; k.rod((fx, fy, H + 1.), (fx, fy, H + 3.6), .025, "Wood", "#e9dfc8", 10)
    P_ = np.array([[(fx + .05 + u * 1.0, fy + .08 * math.sin(u * 5), H + 3.5 - v * .62 - .06 * u) for u in np.linspace(0, 1, 13)] for v in (0, .33, .34, .66, .67, 1.)])
    for s in (1, -1):
        for j, c in ((0, RED), (2, "#f4f1e8"), (4, "#2f5fa8")):
            k.grid(P_[j:j + 2] + (0, s * .004, 0), np.broadcast_to((0., s, 0.), (2, 13, 3)), P_[j:j + 2][..., [0, 2]], "Fabric", c)
    for i in range(5):
        y = y0 + .4 + (i + 4) * .42; k.tube([(x1 + .02, y, H), (x1 + .5, y, H * .5), (x1 + 1.1, y, G)], .014, "Fabric", "#d9b676", 6, smooth=3)
    for j in range(8):
        t = (j + .5) / 8; x = x1 + .02 + 1.08 * t ** 1.1; k.tube([(x + .02, y0 + .4 + 4 * .42, H * (1 - t)), (x + .02, y0 + .4 + 8 * .42, H * (1 - t))], .014, "Fabric", "#d9b676", 6)
    k.cbox(x0 + 1.3, y1 + .5, H - .14, .12, 1.6, .16, "Wood", shade(wood, .7), .012); [k.rod((x0 + 1.3 + s * .0, y1 + 1.1, H - .2), (x0 + 1.3, y1 + 1.1, 1.05), .012, "Fabric", "#d9b676", 6) for s in (0,)]
    put(k, "old_tyre", x0 + 1.3, y1 + 1.1, .45, .4, 1.05)
    zipline(P, k, g, wood)
    # the slide of the tree house
    s0 = (sl[0] + sl[1]) / 2; q = np.array([(x0 + .25, s0, H + .16), (x0 - .5, s0, H + .12), (x0 - 1.6, s0 + .05, 2.75), (x0 - 2.9, s0 + .2, 1.98), (x0 - 4.1, s0 + .5, 1.62), (x0 - 5.3, s0 + .95, .98), (x0 - 6.5, s0 + 1.4, .42), (x0 - 7.6, s0 + 1.8, .3)]); p = np.array(spline(q, 8)); s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))])
    an = np.linspace(-PI * .5, PI * .5, 13); R = .52; prof = [(R * math.sin(a), -R * .62 * math.cos(a) + .16) for a in an]; out = [(R * 1.09 * math.sin(a), -R * .62 * math.cos(a) * 1.1 + .16 - .02) for a in an]
    k.sweep(prof, p, "Gloss", ORANGE) ; k.sweep(out, p, "Gloss", shade(ORANGE, .8), flip=True)
    t = np.gradient(p, axis=0); t /= np.linalg.norm(t, axis=1)[:, None]; sd = np.cross(t, (0, 0, 1.)); sd /= np.linalg.norm(sd, axis=1)[:, None]; up = np.cross(sd, t)
    for e in (-1, 1):
        k.tube(p + sd * e * R * 1.04 + up * .16, .035, "Gloss", SUN, 10)
    P.glide("glijbaan_boom", [tuple(float(v) for v in p[int(np.argmin(abs(s - u)))]) for u in np.arange(0, s[-1] - .4, 1.15)] + [tuple(float(v) for v in p[-1])], 5.5, False)
    for u in (2.9, 5.6, 8.0):
        c = p[int(np.argmin(abs(s - u)))]; k.rod((c[0], c[1], G - .1), (c[0], c[1], c[2] - .12), .05, "Wood", shade(wood, .8), 12)
    k.prism([(p[-1][0] - .6 + 1.3 * math.cos(a), p[-1][1] + .2 + 1.1 * math.sin(a)) for a in np.linspace(0, math.tau, 25)[:-1]], G - .05, G + .02, "Towel", "#e8d7a8", b=.01, bottom=False)


def trampoline(P):
    k = P.mesh("Garden"); x, y, z = 22., 38., .32; P.slab(x - 2.35, x + 2.35, y - 2.35, y + 2.35, -.5, z, "trampoline"); P.soft(x - 1.95, x + 1.95, y - 1.95, y + 1.95, z, "trampoline"); n = 72
    k.lathe([(2.95, G - .05), (2.95, z - .06), (2.9, z)], "Wood", TEAK, n, x=x, y=y); k.lathe([(2.92, z - .02), (2.9, z + .015), (2.6, z + .05), (2.3, z + .03), (2.25, z - .01)], "Leather", "#2276c4", n, x=x, y=y)
    for i in range(12):
        a = math.tau * i / 12; k.tube([(x + r * math.cos(a), y + r * math.sin(a), h) for r, h in ((2.91, z + .017), (2.6, z + .053), (2.29, z + .033))], .012, "Leather", SUN, 6)
    k.lathe([(2.27, z - .004), (0, z - .004)], "Fabric", "#23272c", n, x=x, y=y); k.lathe([(.42, z - .002), (.36, z - .002)], "Plain", "#f4f4f2", 48, x=x, y=y); k.lathe([(2.2, z - .002), (2.16, z - .002)], "Plain", SUN, n, x=x, y=y)
    with k.at(x, y, z - .0015):
        F.upright(k, 0, [(0, 0), (0, .01), (.01, 0)], .001, "Plain", "#f4f4f2", 0) if 0 else k.prism([((.26 if i % 2 == 0 else .11) * math.cos(math.tau * i / 10 + N_), (.26 if i % 2 == 0 else .11) * math.sin(math.tau * i / 10 + N_)) for i in range(10)], -.002, .001, "Plain", SUN, bottom=False)
    for i in range(16):
        a = math.tau * i / 16; k.ball(x + 3.0 * math.cos(a), y + 3.0 * math.sin(a), G + .12, .035, mat="Lamp", col=(.5, .8, 1.), n=10, m=6)
    P.nook("trampoline", x, y, z, 0, 2.2)


def goal(P, k, x, y, d):
    """Goal of 3 x 2 m; d: +1 opens to the south."""
    W, Hh, D_ = 1.6, 2.0, 1.0; c = "#f6f6f2"
    k.tube([(x - W, y, G), (x - W, y, Hh), (x + W, y, Hh), (x + W, y, G)], .05, "Satin", c, 14)
    for s in (-1, 1):
        k.tube([(x + s * W, y, Hh), (x + s * W, y - d * .35, Hh - .05), (x + s * W, y - d * D_, .0), (x + s * W, y, G + .04)], .022, "Satin", c, 8); P.slab(x + s * W - .06, x + s * W + .06, *sorted((y, y - d * D_)), G, 1.9)
    k.rod((x - W, y - d * D_, .02), (x + W, y - d * D_, .02), .022, "Satin", c, 8); P.slab(x - W, x + W, *sorted((y - d * (D_ - .15), y - d * D_)), G, 1.9); net = "#e9ebec"
    back = lambda t: (y - d * (.35 + (D_ - .35) * t), Hh - .05 - (Hh - .05) * t)
    for i in range(17):
        a = x - W + 2 * W * i / 16; k.tube([(a, y, Hh), (a, *back(0)), (a, *back(1))], .005, "Fabric", net, 4)
    for j in range(12):
        yy, zz = back(j / 11); k.rod((x - W, yy, zz), (x + W, yy, zz), .005, "Fabric", net, 4)
        for s in (-1, 1):
            k.rod((x + s * W, y, zz), (x + s * W, yy, zz), .005, "Fabric", net, 4)


def pitch(P):
    k = P.mesh("Garden"); x0, x1, y0, y1 = -26., -11., 33.5, 57.5; x = (x0 + x1) / 2; n = 8
    for i in range(n):
        k.box(x0 - .6, x1 + .6, y0 - .8 + (y1 - y0 + 1.6) * i / n, y0 - .8 + (y1 - y0 + 1.6) * (i + 1) / n, G - .12, G + .03, "Turf", "#4f8a36" if i % 2 else "#5d9c40", 0)
    li = "#f2f4ee"; t = G + .036; w = .05
    for r in ((x0, x1, y0 - w, y0 + w), (x0, x1, y1 - w, y1 + w), (x0 - w, x0 + w, y0, y1), (x1 - w, x1 + w, y0, y1), (x0, x1, (y0 + y1) / 2 - w, (y0 + y1) / 2 + w), (x - 3.2, x + 3.2, y0 + 3.2 - w, y0 + 3.2 + w), (x - 3.2 - w, x - 3.2 + w, y0, y0 + 3.2), (x + 3.2 - w, x + 3.2 + w, y0, y0 + 3.2), (x - 3.2, x + 3.2, y1 - 3.2 - w, y1 - 3.2 + w), (x - 3.2 - w, x - 3.2 + w, y1 - 3.2, y1), (x + 3.2 - w, x + 3.2 + w, y1 - 3.2, y1)):
        k.box(*r, G + .02, t, "Plain", li, 0)
    k.lathe([(2.05, t), (1.95, t)], "Plain", li, 64, x=x, y=(y0 + y1) / 2); k.lathe([(.12, t), (0, t)], "Plain", li, 20, x=x, y=(y0 + y1) / 2)
    goal(P, k, x, y0, 1); goal(P, k, x, y1, -1); put(k, "dirty_football", x + .3, y1 - 6.5, t, 0, 1.); put(k, "dirty_football", x - 4.6, y0 + 7., t, 1., 1.); P.nook("voetbal", x, y1 - 6., G + .03, 90, 2.5)
