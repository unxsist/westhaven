"""Water park: five slides, their tower, the diving tower. The slides follow the same lines the boy rides on."""
import math
import numpy as np
import layout as L
from kit import *
import atlas
from props import *

Z = L.Z_TOP
COLS = dict(yellow=("#fdc51c", "#f58a1f"), red=("#e2262c", "#f7f3ee"), tube=("#7a3fb4", "#39c6e6"), spiral=("#ec3f8f", "#ffd24a"))
RAINBOW = ["#e2262c", "#f58a1f", "#fdd02a", "#3bb54a", "#2a86d8", "#7a3fb4"]


def dense(line, step=.6):
    """More points on the same line, and how the trough leans in the curves."""
    q = np.asarray(line, float)
    q = curve(q, max(len(q) * 3, int(np.linalg.norm(np.diff(q, axis=0), axis=1).sum() / step)))
    t = unit(np.gradient(q, axis=0))
    s = np.linalg.norm(np.diff(q, axis=0), axis=1).mean()
    k = np.gradient(t, axis=0) / s
    ker = np.ones(9) / 9
    k = np.stack([np.convolve(np.pad(k[:, i], 4, "edge"), ker, "valid") for i in range(3)], 1)
    r = unit(np.cross([0, 0, 1.0], t))
    lean = np.clip((k * r).sum(1) * 2.6, -.55, .55)
    up = unit(np.cross(t, r) + r * lean[:, None])
    r = unit(np.cross(up, t))
    return q, t, r, np.cross(t, r)


def arc(r, a0, a1, n, cz):
    a = np.radians(np.linspace(a0, a1, n))
    return np.stack([r * np.cos(a), cz + r * np.sin(a)], 1)


def trough(t, line, r, c0, c1, open_=200, rim=True, light=None, glow=.45, flat=0.):
    """Round half pipe, open above. The boy slides over the bottom."""
    q, tt, R, U = dense(line)
    h = (360 - open_) / 2
    a0, a1 = 90 + (180 - h), 450 - (180 - h)
    inner = arc(r, a0, a1, 15, r)
    outer = arc(r + .07, a0, a1, 15, r)
    m = len(q)
    ci = np.array([[rgb(c1 if j in (3, 10) else c0, glow) for j in range(14)] for _ in range(m - 1)])
    # the inside, the outside, the two edges
    t.sweep(q, inner[::-1], "gloss", ci[:, ::-1], closed=False, frames=(R, U), hard=80)
    t.sweep(q, outer, "gloss", rgb(c0, glow * .8), closed=False, frames=(R, U), hard=80)
    for s in (0, -1):
        e = (inner[s] + outer[s]) / 2
        p = q + R * e[0] + U * e[1]
        t.pipe(p, .075, "gloss", rgb(c1, glow), 8)
        if light:
            o = e * [1.0, 1] + [(.085 if e[0] > 0 else -.085), .0]
            t.pipe(q + R * o[0] + U * o[1], .028, "glow", rgb(light), 5)
    for i in (0, m - 1):                                # rounded lips at both ends
        p = q[i] + R[i] * ((inner + outer) / 2)[:, :1] + U[i] * ((inner + outer) / 2)[:, 1:]
        t.pipe(p, .07, "gloss", rgb(c1, glow), 8)
    # collars where the parts are bolted together
    for i in range(4, m - 2, 9):
        seg = slice(i, i + 2)
        P = [q[i] + tt[i] * d for d in (-.07, .07)]
        fr = (np.array([R[i], R[i]]), np.array([U[i], U[i]]))
        t.sweep(P, np.vstack([arc(r + .15, a0, a1, 15, r), arc(r + .06, a0, a1, 15, r)[::-1]]), "gloss", rgb(tone(c0, .86)[:3], glow * .5), frames=fr, hard=60)
    return q, tt, R, U


def hoops(t, fr, r, col, every=4, start=3, end=3, size=.05, mat="glow", half_=True):
    q, tt, R, U = fr
    for i in range(start, len(q) - end, every):
        a = np.radians(np.linspace(-8 if half_ else 0, 188 if half_ else 360, 15))
        p = q[i] + R[i] * ((r + .06) * np.cos(a))[:, None] + U[i] * (r + (r + .06) * np.sin(a))[:, None]
        t.pipe(p, size, mat, rgb(col if isinstance(col, str) else col[(i // every) % len(col)]), 6)


def poles(t, fr, r, base, others, every=11, skip=()):
    """Posts under a slide, not through another one and not in the way."""
    q, tt, R, U = fr
    allq = np.vstack([o for o in others]) if others else np.zeros((0, 3))
    last = None
    for i in range(5, len(q) - 6):
        p = q[i]
        if last is not None and np.linalg.norm(p - last) < 5.0:
            continue
        b = base(p)
        if b is None or p[2] - b < 1.3:
            continue
        if len(allq):
            d = np.hypot(allq[:, 0] - p[0], allq[:, 1] - p[1])
            low = (d < 1.5) & (allq[:, 2] < p[2] - .8)
            if low.any():
                continue
        own = (np.hypot(q[:, 0] - p[0], q[:, 1] - p[1]) < 1.5) & (q[:, 2] < p[2] - 1.0)
        if own.any():
            continue
        last = p
        top = p[2] - .16
        t.cyl((p[0], p[1], b), (p[0], p[1], top), .13, "paint", "#f2f5f6", 14)
        t.lathe([(0, 0), (.30, 0), (.30, .05), (.14, .12)], "paint", "#dfe6ea", 14, (p[0], p[1], b))
        t.cyl((p[0], p[1], top - .5), (p[0], p[1], top - .35), .17, "paint", "#35b6d4", 14)


def deckbase(p):
    if abs(p[0]) > 23.6:
        return None
    for b in L.BASINS:
        if b["x0"] - .4 < p[0] < b["x1"] + .4 and b["y0"] - .4 < p[1] < b["y1"] + .4:
            return None
    if abs(p[0]) < 6.4 and 60 < p[1] < 79.5:
        return None
    return Z


def slides(parts):
    t, g = parts["Slides"], parts["SlideGlass"]
    G = {x["id"]: x for x in L.GLIDES}
    ln = {k: np.array(G["glijbaan_%d" % k]["line"]) for k in range(1, 6)}
    d = {k: dense(v)[0] for k, v in ln.items()}
    # 1 yellow and open
    c = COLS["yellow"]
    f = trough(t, ln[1], .95, *c, open_=190, light="#ffe45c")
    poles(t, f, .95, deckbase, [d[k] for k in (2, 3, 4)])
    mast(t, f, 12.3, 78.6, Z, 56.8, "#f58a1f", .95)
    # 2 red, nearly straight down
    c = COLS["red"]
    f = trough(t, ln[2], .80, *c, open_=170, light="#ff5a4a")
    q = f[0]
    for i in (14, 22):
        p = q[min(i, len(q) - 1)]
        for s in (-1, 1):
            t.cyl((s * 1.35, p[1] + 1.2, Z), (s * .55, p[1], p[2] - .12), .10, "paint", "#f2f5f6", 12)
    # 3 all colours of the rainbow
    rainbow(t, ln[3])
    # 4 the tube: opaque below, clear above, so that he sees the sea and we see him
    r = 1.12
    q, tt, R, U = f = dense(ln[4])
    m = len(q)
    low = arc(r, 180, 360, 13, r)
    col = np.array([[rgb(COLS["tube"][1 if (i // 6) % 4 == 3 else 0], .45) for j in range(12)] for i in range(m - 1)])
    t.sweep(q, low[::-1], "gloss", col, closed=False, frames=(R, U), hard=80)
    t.sweep(q, arc(r + .08, 180, 360, 13, r), "gloss", col, closed=False, frames=(R, U), hard=80)
    for i in (0, m - 1):
        a = arc(r + .04, 180, 360, 13, r)
        t.pipe(q[i] + R[i] * a[:, :1] + U[i] * a[:, 1:], .08, "gloss", rgb(COLS["tube"][1], .5), 8)
    for s in (-1, 1):
        t.pipe(q + R * s * (r + .04) + U * r, .085, "gloss", rgb(COLS["tube"][1], .5), 8)
        t.pipe(q + R * s * (r + .13) + U * r, .028, "glow", rgb("#b48cff"), 5)
    hoops(t, f, r, ["#b48cff", "#5fe0ff"], 5, 4, 6, .045)
    cut = slice(5, m - 9)
    g.sweep(q[cut], arc(r + .03, 0, 180, 13, r), "tubeglass", "#c9b6f2", closed=False, frames=(R[cut], U[cut]), hard=80)
    poles(t, f, r, deckbase, [d[k] for k in (1, 2, 3)])
    for i in range(8, m - 8, 12):                       # struts from the side of the ship
        p = q[i]
        if p[0] < -25.3:
            foot = np.array([-24.2, p[1], 39.0])
            t.cyl(foot, p - U[i] * .12, .16, "paint", "#f2f5f6", 14)
            t.cyl(foot + [0, 0, 3.6], p - U[i] * .12, .09, "paint", "#f2f5f6", 10)
            t.cyl(foot + [.25, 0, -.4], foot + [.25, 0, 4.0], .28, "paint", "#35b6d4", 14)
    # 5 the dry spiral to the boulevard
    f = trough(t, ln[5], 1.05, *COLS["spiral"], open_=170, light="#ff9ed0")
    hoops(t, f, 1.05, ["#ff8ac4", "#ffd24a", "#7fe3ff"], 6, 4, 4, .04)
    mast(t, f, -5.0, 145.0, L.Z_PARK, 42.6, "#f4f6f7", 1.05)
    # where a ride begins: an arch of light in the colour of the slide, with its picture
    for (x, y, yaw, c) in ((6.0, 66.0, 0, "#fdc51c"), (0, 60.5, -PI / 2, "#e2262c"), (-6.0, 66.0, PI, "#7a3fb4")):
        arch(parts["SlideTower"], x, y, 56.0, yaw, c)
    arch(parts["SlideTower"], 0, 78.6, 52.75, PI / 2, "#3bb54a", 4.3)
    arch(parts["Slides"], -6.5, L.EDGE_S, Z, PI / 2, "#ec3f8f", 2.6)


def arch(t, x, y, z, yaw, col, w=2.1, h=2.6):
    p = Part()
    q = [(0, -w / 2, 0)] + [(0, -w / 2 + .0 + (w / 2) * (1 - math.cos(a)), h - w / 4 + (w / 4) * math.sin(a)) for a in np.linspace(0, PI, 13)] + [(0, w / 2, 0)]
    p.pipe(q, .085, "gloss", rgb(col, .7), 10)
    p.pipe([(a + .0, b * .93, c - .06 if c > .5 else c) for a, b, c in q], .03, "glow", rgb(tone(col, 1.6)[:3]), 6)
    t.put(p, [(x, y, z)], yaw)


def mast(t, fr, x, y, z0, z1, col, r):
    """Column in the middle of a spiral with an arm to every half turn."""
    t.lathe([(0, 0), (.6, 0), (.6, .08), (.34, .3), (.30, .6), (.30, z1 - z0 - .2), (.2, z1 - z0), (0, z1 - z0 + .02)], "paint", "#f4f6f7", 18, (x, y, z0))
    for k, zz in enumerate(np.arange(z0 + 1.2, z1 - 1, 1.6)):
        t.lathe([(.305, 0), (.305, .16)], "glowpaint", rgb(col, .8), 18, (x, y, zz))
    q, tt, R, U = fr
    h = np.hypot(q[:, 0] - x, q[:, 1] - y)
    last = -99
    for i in range(len(q)):
        if h[i] < 7 and i - last > 11 and z0 + 1 < q[i][2] < z1 - .4:
            last = i
            p = q[i] - [0, 0, .12]
            d = unit(np.array([x, y, 0]) - [p[0], p[1], 0])
            a = np.array([x, y, p[2] - .9]) - d * .28
            t.cyl(a, p, .10, "paint", "#f4f6f7", 12)
            t.cyl([a[0], a[1], p[2] - .05], p, .06, "paint", "#f4f6f7", 10)
    t.ball((x, y, z1 + .25), .34, "glow", rgb("#fff0b0"), 16, 10)


def rainbow(t, line):
    """The wide slide: six lanes next to each other."""
    q, tt, R, U = dense(line)
    U = np.broadcast_to(np.array([0, 0, 1.0]), q.shape).copy()
    R = unit(np.cross(U, tt))
    U = np.cross(tt, R)
    W = 1.95
    m = len(q)
    xs = np.linspace(-W, W, 7)
    for k in range(6):
        a, b = xs[k], xs[k + 1]
        w = (b - a)
        pr = np.array([(a, .07), (a + .05, .02), (a + w * .3, 0), (b - w * .3, 0), (b - .05, .02), (b, .07)])
        t.sweep(q, pr[::-1], "gloss", rgb(RAINBOW[k], .45), closed=False, frames=(R, U), hard=85)
    t.sweep(q, np.array([(-W - .12, -.1), (W + .12, -.1)]), "gloss", rgb("#f2f5f6"), closed=False, frames=(R, U))
    for s in (-1, 1):
        pr = np.array([(s * W, .0), (s * (W + .02), .45), (s * (W + .06), .52), (s * (W + .12), .45), (s * (W + .12), -.1)])
        t.sweep(q, pr[::-1] if s > 0 else pr, "gloss", rgb("#f7f8f8", .2), frames=(R, U), hard=85)
        t.pipe(q + R * s * (W + .06) + U * .55, .05, "glow", rgb("#fff3c0"), 6)
    for i in range(10, m - 12, 12):
        p = q[i]
        if p[2] - Z < 1.0:
            continue
        for s in (-1.5, 1.5):
            t.cyl((p[0] + s, p[1], Z), (p[0] + s, p[1], p[2] - .12), .12, "paint", "#f2f5f6", 12)
        t.box(p[0] - 2.0, p[0] + 2.0, p[1] - .1, p[1] + .1, p[2] - .34, p[2] - .12, "paint", "#f2f5f6", .04)


def platform(t, x0, x1, y0, y1, z, col, th=.32, mat="rubber", edge="#f4f6f7", light="#ffd27a"):
    t.plate(rrect(x0, x1, y0, y1, .12, 3), (), z, th, mat, col, "paint", edge)
    t.wall(rrect(x0 - .012, x1 + .012, y0 - .012, y1 + .012, .13, 3), z - th + .06, z - th + .13, "glow", rgb(light))
    for x in np.arange(x0 + 1, x1 - .5, 1.6):
        t.box(x - .06, x + .06, y0 + .15, y1 - .15, z - th - .14, z - th, "paint", "#dfe6ea", .01)


def tower(parts):
    t = parts["SlideTower"]
    A, B = L.TOWER_A, L.TOWER_B
    w = 2.8
    c = "#f2a52e"
    platform(t, -w, w, *A, 49.5, "#3d9fc9")
    platform(t, -w, w, *B, 46.25, "#f4703c")
    platform(t, -w, w, *B, 52.75, "#57b947")
    platform(t, -6, 6, L.TOP_Y0, A[1], 56.0, "#3d9fc9", .35)
    # main columns
    for x in (-5.7, 5.7):
        for y in (L.TOP_Y0 + .3, A[1] - .3):
            t.lathe([(0, 0), (.36, 0), (.36, .1), (.2, .25), (.2, 12.6)], "paint", "#f4f6f7", 16, (x, y, Z))
            for k in range(4):
                t.lathe([(.206, 0), (.206, .5)], "glowpaint", rgb(RAINBOW[k + (1 if x > 0 else 0)], .7), 16, (x, y, Z + 1.2 + k * 2.6))
    for x in (-2.7, 2.7):
        for y in (A[0] + .1, B[1] - .1):
            t.box(x - .11, x + .11, y - .11, y + .11, Z, 55.7 if y < 70 else 53.8, "paint", "#f4f6f7", .03)
        for y in (A[1], B[0]):
            t.box(x - .09, x + .09, y - .09, y + .09, Z, 57.1, "paint", "#f4f6f7", .03)
    # braces between the columns
    for x in (-5.7, 5.7):
        for z0 in (43.6, 49.4):
            t.cyl((x, L.TOP_Y0 + .3, z0), (x, A[1] - .3, z0 + 5.4), .045, "steel", WHITE, 8)
            t.cyl((x, A[1] - .3, z0), (x, L.TOP_Y0 + .3, z0 + 5.4), .045, "steel", WHITE, 8)
    flights = [s for s in L.STAIRS if s[8 - 1] == "steel" and abs(s[0]) < 2 and s[1] in (A[1], B[0])]
    for s in flights:
        steps(t, s)
        steprail(t, s, (-1, 1), .95)
    # the sides: coloured slats with light between them, so that it does not look like a box
    ys = np.arange(A[1] + .14, B[0] - .05, .27)
    for x in (-2.75, 2.75):
        for k, y in enumerate(ys):
            h0, h1 = 43.15, 57.0
            t.box(x - .035, x + .035, y - .055, y + .055, h0, h1, "gloss", rgb(RAINBOW[k * 6 // len(ys)], .35), .015)
        for z in (46.3, 50.0, 53.6, 57.0):
            t.box(x - .05, x + .05, A[1], B[0], z - .05, z + .05, "steel", WHITE, .01)
    t.boxes([[-.02, .02, y - .04, y + .04, 43.1, 57.0] for y in np.arange(A[1] + .2, B[0] - .1, .34)], "paint", "#eaf0f2", 0)
    # sail above the top
    z = 59.9
    n = 24
    P = []
    for u in np.linspace(0, 1, 13):
        row = []
        for v in np.linspace(0, 1, 13):
            x, y = -6.6 + 13.2 * u, 60.0 + 9.2 * v
            zz = z + 1.5 * (1 - (2 * u - 1) ** 2) * (1 - (2 * v - 1) ** 2) + .9 * ((2 * u - 1) * (2 * v - 1)) ** 2 - .4 * abs(2 * u - 1) ** 2
            row.append((x, y, zz))
        P.append(row)
    cols = np.array([[rgb("#f7f5ee" if (i // 2 + 0) % 2 else "#35b6d4", .35) for j in range(12)] for i in range(12)])
    t.sheet(P, "glowpaint", cols, two=True)
    for x in (-5.8, 5.8):
        for y in (60.8, 68.3):
            t.cyl((x, y, 56.0), (x * 1.12, 60.0 if y < 64 else 69.2, 60.45), .07, "steel", WHITE, 10)
    for s in (-1, 1):
        garland(t, (s * 6.5, 60.1, 60.3), (s * 6.5, 69.1, 60.3), .3, .5, ("#ffdca0", "#ff9ed0", "#9fe9ff", "#fff0a0"), .07)
        garland(t, (-6.5, 64.6 + s * 4.5, 60.3), (6.5, 64.6 + s * 4.5, 60.3), .3, .5, ("#ffdca0", "#ff9ed0", "#9fe9ff", "#fff0a0"), .07)
    # pictures: what one does here, large on two sides; and the lift
    atlas.panel(t, "p_glijbaan", (0, B[1] + .09, 49.6), (1, 0, 0), h=2.0)
    for s in (-1, 1):
        atlas.panel(t, "p_glijbaan", (s * 6.06, 64.5, 54.4), (0, -s, 0), h=1.5) if s < 0 else None
    x, y = 4.0, 62.6
    for a in (-1.12, 1.12):
        for b in (-1.12, 1.12):
            t.box(x + a - .06, x + a + .06, y + b - .06, y + b + .06, Z, 58.9, "steel", "#f2f5f6", .02)
    for z in (46, 49, 52, 55.6, 58.9):
        t.boxes([[x - 1.12, x + 1.12, y + b - .04, y + b + .04, z - .05, z + .05] for b in (-1.12, 1.12)] + [[x + a - .04, x + a + .04, y - 1.12, y + 1.12, z - .05, z + .05] for a in (-1.12, 1.12)], "steel", WHITE, .01)
    atlas.panel(t, "p_lift", (x, y + 1.24, Z + 2.9), (1, 0, 0), h=.8)
    # arrows on the floors, from flight to flight
    for x, y, z, yaw in ((-1.4, 68.3, Z, PI / 2), (0, 77.6, 46.25, 0), (1.4, 74.6, 46.25, -PI / 2), (0, 65.2, 49.5, PI), (-1.4, 68.0, 49.5, PI / 2), (0, 76.6, 52.75, PI / 2), (1.4, 74.6, 52.75, -PI / 2),
                         (0, 62.2, 56, -PI / 2), (-4.6, 66, 56, PI), (4.6, 66, 56, 0)):
        floor_arrow(t, x, y, z, yaw, 1.2)


def diving(parts):
    t = parts["SlideTower"]
    W = "#f5f7f8"
    for k, sg, c in (("p3", "n_3", "#57b947"), ("p6", "n_6", "#f58a1f"), ("p10", "n_10", "#e2262c")):
        x0, x1, y0, y1, z = L.DIVE[k]
        t.plate(rrect(x0, x1, y0, y1, .1, 3), (), z, .3, "rubber", "#2f86bd", "paint", W)
        t.plate(rect(x0 + .12, x1 - .12, y0 + .1, y0 + .55), (), z + .012, 0, "rubber", "#fbc41a")
        t.boxes([[x0 + .1, x1 - .1, y0, y0 + .10, z - .35, z + .0]], "glowpaint", rgb(c, .8), .03)
        for x in np.linspace(x0 + .5, x1 - .5, 4):      # ribs below the slab
            t.box(x - .07, x + .07, y0 + .3, y1 - .1, z - .55, z - .28, "paint", "#e2e9ec", .02)
        # the number on the front, for who swims below
        xm = (x0 + x1) / 2
        t.box(xm - .75, xm + .75, y0 - .05, y0 + .02, z - 1.75, z - .33, "paint", WHITE, .02)
        atlas.sign(t, sg, (xm, y0 - .058, z - 1.04), (-1, 0, 0), h=1.36)
        floor_sign(t, sg, xm, y0 + 2.6, z, -PI / 2, 1.3)
    # columns, up to what they carry
    for x, y, z1, r in ((12.5, 57.2, 48.7, .24), (19.0, 57.4, 48.7, .28), (4.8, 57.4, 52.7, .30), (8.6, 57.4, 52.7, .24)):
        t.lathe([(0, 0), (r + .2, 0), (r + .2, .08), (r, .3), (r, z1 - Z)], "paint", W, 18, (x, y, Z))
        for z in np.arange(Z + 1, z1 - 1, 2.4):
            t.lathe([(r + .006, 0), (r + .006, .3)], "glowpaint", rgb("#35b6d4", .8), 18, (x, y, z))
    for x0, y0, z0, x1, y1, z1 in ((5.0, 57.2, 46, 5.0, 50.6, 52.6), (8.6, 57.2, 46.3, 8.6, 50.6, 52.6), (19.0, 57.2, 45.0, 19.0, 52.0, 48.6), (15.2, 57.4, 45, 15.2, 52, 48.6)):
        t.cyl((x0, y0, z0), (x1, y1, z1), .10, "paint", W, 12)
    t.box(14.9, 15.3, 57.1, 57.6, Z, 48.7, "paint", W, .05)
    for s in L.STAIRS:
        if s[7] == "steel" and (abs(s[0] - 7.6) < .1 or s[1] in (56.7, 53.9)):
            steps(t, s)
            steprail(t, s, (-1, 1), 1.0)
    # closed panels beside the flights between the platforms
    for (x0, x1, y, z0, z1, h) in ((10.2, 14.8, 58.0, 46.0, 49.0, 1.2), (10.2, 14.8, 55.33, 46.0, 49, 1.2), (9.0, 14.8, 52.62, 53.0, 49.0, 1.2), (9.0, 14.8, 55.33, 53.0, 49.0, 1.2)):
        for x in np.arange(x0 + .12, x1, .2):
            z = z0 + (z1 - z0) * (x - x0) / (x1 - x0)
            t.cyl((x, y, z - .1), (x, y, z + h), .014, "steel", WHITE, 5, caps=False)
        t.cyl((x0, y, z0 + h), (x1, y, z1 + h), .035, "steel", WHITE, 8)
    atlas.panel(t, "p_duiken", (7.6, 63.3, Z + 3.2), (1, 0, 0), h=.01) if False else None
    for k, (x, y, z, yaw) in enumerate(((7.6, 63.6, Z, -PI / 2), (9.0, 56.7, 46, 0), (15.8, 55.2, 49, -PI / 2), (15.6, 53.9, 49, PI), (6.7, 52.9, 53, -PI / 2), (7.9, 54.8, 46, -PI / 2), (17.1, 54.4, 49, -PI / 2))):
        floor_arrow(t, x, y, z, yaw, 1.1)


DONE = {"tower", "towerside", "dive", "stairside", "column", "gate"}


def make(parts, origins):
    slides(parts)
    tower(parts)
    diving(parts)
