"""The hall of the terminal where a voyage begins: the belt of the suitcases that he rides himself. Past the scanner that shows him as a skeleton, under the stamp, up
round the mountain of suitcases and through a tube of glass over the quay to the door of the ship. The line he rides and all that is solid stand in layout.py (hal())."""
import math
import numpy as np
import layout as L
import mural
from mural import FOAM
from kit import *
import atlas
from props import bench, palm, tub, floor_arrow, garland, curve

Z, TAU = L.ZQ, 2 * math.pi
X0, X1, Y0, Y1, TOP = L.HAL
W = "#f4f7f8"
RAIN = ["#e2262c", "#f58a1f", "#fdd02a", "#3bb54a", "#2a86d8", "#7a3fb4"]
CASES = [("#e2262c", "#ffd24a"), ("#2f8df0", "#ffffff"), ("#ffc928", "#2b3138"), ("#35b36a", "#ffe08a"), ("#ee4f9c", "#ffffff"), ("#7a4fd0", "#7fe9ff")]


def frames(line, step=.35):
    """More points on the line of the ride, flat across: the belt does not lean."""
    q = np.asarray(line, float)
    q = curve(q, max(len(q) * 3, int(np.linalg.norm(np.diff(q, axis=0), axis=1).sum() / step)))
    t = unit(np.gradient(q, axis=0))
    r = unit(np.cross([0, 0, 1.], t))
    return q, t, r, np.cross(t, r)


def ride():
    return np.array(next(g for g in L.GLIDES if g["id"] == "koffers")["line"])


def belt(t, g):
    q, tt, R, U = f = frames(ride())
    far = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))])
    b = .74
    # the belt itself, a hand below where he sits, and its chevrons
    t.sweep(q, np.array([(b, -.06), (-b, -.06)]), "rubber", rgb("#2b3138"), closed=False, frames=(R, U), hard=80)
    at = lambda s: [np.array([np.interp(s, far, A[:, k]) for k in range(3)]) for A in (q, tt, R, U)]
    for s in np.arange(.8, far[-1] - .8, 1.5):
        P, D, r, u = at(s)
        for k in (-1, 1):
            c = [(0, .30), (0, .06), (k * .52, -.26), (k * .52, -.02)]
            w = np.array([P + r * a + D * e - u * .052 for a, e in c])
            n = np.cross(w[1] - w[0], w[2] - w[0]) @ u
            t.add("paint", w, [(0, 1, 2), (0, 2, 3)] if n > 0 else [(0, 2, 1), (0, 3, 2)], None, None, rgb("#ffc928"))
    # the edges: a round white cheek with a stripe, a rubber foot
    for s in (-1, 1):
        prof = np.array([(s * (b + .01), -.12), (s * (b + .01), .16), (s * (b + .07), .25), (s * (b + .17), .25), (s * (b + .23), .16), (s * (b + .23), -.26), (s * (b + .12), -.34)])
        t.sweep(q, prof if area(prof) > 0 else prof[::-1], "gloss", rgb(W), frames=(R, U), hard=50)
        t.pipe(q + R * s * (b + .245) + U * .02, .035, "glow", rgb("#7fe9ff"), 6)
        t.pipe(q + R * s * (b + .245) - U * .12, .05, "gloss", rgb("#2f9fd0"), 6)
    t.sweep(q, np.array([(-b - .2, -.30), (b + .2, -.30)]), "gloss", rgb("#c9d6de"), closed=False, frames=(R, U), hard=80)
    # legs in the hall
    cx, cy = L.HELIX[:2]
    for s in np.arange(1.0, far[-1], 2.4):
        P, D, r, u = at(s)
        if P[0] < X0 + 1.0 or (abs(P[1] + 18.8) < 2.2 and P[2] > 8):
            continue
        low = P - u * .32
        for k in (-1, 1):
            a = low + r * k * .62
            if P[2] > 8.6 or (P[1] < -20.5 and math.hypot(P[0] - cx, P[1] - cy) < 5.2 and k * (r @ np.array([cx - P[0], cy - P[1], 0])) > 0):
                t.cyl(a, (cx + (a[0] - cx) * .42, cy + (a[1] - cy) * .42, a[2] - .75), .055, "gloss", W, 10)      # held by the mountain
            else:
                t.cyl((a[0], a[1], Z), a, .06, "gloss", W, 10)
                t.lathe([(.14, 0), (.14, .04), (.07, .09)], "gloss", "#2f9fd0", 12, (a[0], a[1], Z))
    # ---- the tube of glass over the quay
    i0 = int(np.argmax((q[:, 0] < X0 + 1.4) & (q[:, 1] > -20) & (q[:, 2] > 9)))
    cut = slice(i0, len(q))
    r_, h_ = 1.32, .62
    arc = np.array([(r_ * math.cos(a), h_ + r_ * 1.06 * math.sin(a)) for a in np.linspace(-.30, PI + .30, 21)])
    g.sweep(q[cut], arc, "tubeglass", "#c9efff", closed=False, frames=(R[cut], U[cut]), hard=80)
    low = np.array([(r_ * math.cos(a), h_ + r_ * 1.06 * math.sin(a)) for a in np.linspace(PI + .28, TAU - .28, 13)])
    t.sweep(q[cut], low, "gloss", rgb("#2a86d8", .3), closed=False, frames=(R[cut], U[cut]), hard=80)
    t.sweep(q[cut], (low * [.93, 1] + [0, .07])[::-1], "gloss", rgb(W), closed=False, frames=(R[cut], U[cut]), hard=80)
    ring = np.array([(r_ * 1.02 * math.cos(a), h_ + r_ * 1.08 * math.sin(a)) for a in np.arange(33) * TAU / 32])
    for n, s in enumerate(np.arange(far[i0] + .05, far[-1] - .1, 1.9)):
        P, D, r, u = at(s)
        t.pipe([P + r * a + u * e for a, e in ring[:-1]], .085, "gloss", rgb(W), 8, loop=True)
        t.pipe([P + r * a * 1.055 + u * (h_ + (e - h_) * 1.055) for a, e in ring[:-1]], .032, "glow", rgb(RAIN[n % 6]), 6, loop=True)
    for s in (far[i0] + .02, far[-1] - .06):                  # strong rings at both ends, with rubber flaps
        P, D, r, u = at(s)
        t.pipe([P + r * a * 1.03 + u * (h_ + (e - h_) * 1.03) for a, e in ring[:-1]], .16, "gloss", rgb("#ffc928"), 12, loop=True)
        flaps(t, P + D * .05, r, u, h_ + r_ * .98, .95, 7)
    for x in L.BUISPALEN:
        z = float(np.interp(-x, -q[cut][:, 0], q[cut][:, 2])) - .82
        t.lathe([(0, 0), (.50, 0), (.48, .10), (.26, .36), (.19, .9), (.18, z - Z - .5), (.55, z - Z + .1)], "gloss", W, 20, (x, L.BUIS_Y, Z), hard=60)
        for zz in np.arange(Z + 1.2, z - .7, 1.5):
            t.lathe([(.192, 0), (.192, .16)], "glowpaint", rgb("#2f9fd0", .8), 14, (x, L.BUIS_Y, zz))
    return at


def flaps(t, P, r, u, high, half, n):
    """Strips of rubber that brush over him, all colours."""
    w = 2 * half / n
    for i in range(n):
        a = -half + (i + .5) * w
        top = high * math.sqrt(max(.05, 1 - (a / (half * 1.30)) ** 2)) - .02
        d = np.cross(r, u) * (.05 * (-1) ** i)
        c = np.array([P + r * (a - w * .46) + u * top, P + r * (a + w * .46) + u * top, P + r * (a + w * .46) + u * .95 + d, P + r * (a - w * .46) + u * .95 + d])
        t.add("rubber", c, [(0, 1, 2), (0, 2, 3), (2, 1, 0), (3, 2, 0)], None, None, rgb(RAIN[i % 6]))


def scanner(t, at):
    """Three gates over the belt, a screen beside it for who stands outside and one ahead for him."""
    x, y0 = L.SCAN
    for k, y in enumerate((y0 + 1.7, y0, y0 - 1.7)):
        p = [(x - 1.25, y, Z), (x - 1.25, y, Z + 2.7), (x - .85, y, Z + 3.2), (x + .85, y, Z + 3.2), (x + 1.25, y, Z + 2.7), (x + 1.25, y, Z)]
        t.pipe(curve(p, 26), .17, "gloss", rgb(W), 14)
        t.pipe([(a + (.10 if a < x else -.10) * (abs(a - x) > .9), b, c - (.14 if c > Z + 2.8 else 0)) for a, b, c in curve(p, 26)], .06, "lamp", rgb(("#6dff9a", "#7fe9ff", "#6dff9a")[k]), 8)
        for s in (-1, 1):
            t.lathe([(.32, 0), (.32, .10), (.20, .22)], "gloss", "#2f9fd0", 18, (x + s * 1.25, y, Z))
    for s in (-1, 1):                                       # low walls between the gates with little lamps
        t.box(x + s * 1.25 - .09, x + s * 1.25 + .09, y0 - 1.7, y0 + 1.7, Z + .15, Z + 1.35, "gloss", "#2f9fd0", .05)
        for i in range(9):
            t.ball((x + s * 1.36, y0 - 1.45 + i * .36, Z + 1.05), .045, "lamp", rgb(("#6dff9a", "#ffd24a", "#ff5f90")[i % 3]), 8, 5)
    # the housings of the screens; the pictures themselves are loose parts
    (sx, sy, sz), (gx, gy, gz) = L.SCHERMEN
    w, h = L.SCHERM
    t.box(sx + .05, sx + .35, sy - w / 2 - .16, sy + w / 2 + .16, sz - h / 2 - .16, sz + h / 2 + .16, "gloss", "#14305c", .08)
    for s in (-1, 1):
        t.cyl((sx + .22, sy + s * 1.2, Z), (sx + .22, sy + s * 1.2, sz - h / 2), .09, "gloss", W, 14)
    t.box(gx - w / 2 - .16, gx + w / 2 + .16, gy - .35, gy - .05, gz - h / 2 - .16, gz + h / 2 + .16, "gloss", "#14305c", .08)
    for s in (-1, 1):
        t.cyl((gx + s * 2.35, gy - .2, Z), (gx + s * 2.35, gy - .2, gz + h / 2 + .1), .11, "gloss", W, 14)
        t.box(min(gx + s * 2.35, gx + s * (w / 2)), max(gx + s * 2.35, gx + s * (w / 2)), gy - .26, gy - .14, gz + .6, gz + .8, "gloss", W, .02)


def stamp(parts):
    """The stamp hangs from its gate; its head comes down on every suitcase, and just above his head."""
    t = parts["TerminalHal"]
    x, y, zt = L.STEMPEL
    for s in (-1, 1):
        t.cyl((x + s * 1.5, y, Z), (x + s * 1.5, y, zt + .3), .13, "gloss", "#ffc928", 16)
        t.lathe([(.34, 0), (.34, .10), (.18, .24)], "gloss", "#2b3138", 18, (x + s * 1.5, y, Z))
    t.box(x - 1.75, x + 1.75, y - .28, y + .28, zt + .05, zt + .65, "gloss", "#ffc928", .08)
    for i in range(7):                                      # hazard stripes
        a = x - 1.5 + i * .5
        t.add("paint", [(a, y + .284, zt + .10), (a + .22, y + .284, zt + .10), (a + .42, y + .284, zt + .60), (a + .20, y + .284, zt + .60)], [(0, 2, 1), (0, 3, 2), (0, 1, 2), (0, 2, 3)], None, None, rgb("#2b3138"))
    p = parts["Stempel"]
    p.cyl((0, 0, .55), (0, 0, 4.6), .10, "steel", WHITE, 16)
    p.lathe([(.60, .0), (.62, .05), (.62, .20), (.40, .34), (.22, .60), (.10, .66)], "gloss", "#e2262c", 32, hard=50)
    p.plate(circle(0, 0, .59, 32), (), .03, .04, "rubber", "#7a1218")


def suitcase(p, kind, k=1.):
    """About 1.1 m long, lies flat along x with its handle in front; centre of its foot at 0."""
    c, d = CASES[kind]
    l, w, h = ((.55, .36, .30), (.48, .34, .36), (.52, .38, .26), (.42, .34, .44), (.50, .33, .34), (.46, .36, .30))[kind]
    l, w, h = l * k, w * k, h * k
    p.box(-l, l, -w, w, .03 * k, 2 * h * .5 + .03 * k, "gloss", rgb(c), .09 * k)
    p.box(-l - .006, l + .006, -w - .006, w + .006, h * .47, h * .56, "gloss", rgb(tint(c)), .02 * k)
    for x in (-l * .55, l * .55):                           # straps
        p.box(x - .045 * k, x + .045 * k, -w - .010 * k, w + .010 * k, .02 * k, h + .042 * k, "fabric", rgb(d), .012 * k)
    p.pipe([(l, -.12 * k, h * .55), (l + .10 * k, -.11 * k, h * .55), (l + .10 * k, .11 * k, h * .55), (l, .12 * k, h * .55)], .024 * k, "rubber", rgb("#2b3138"), 8)
    for x in (-1, 1):
        for y in (-1, 1):
            p.lathe([(.05 * k, 0), (.05 * k, .05 * k)], "rubber", "#2b3138", 10, (x * l * .8, y * w * .8, 0), hard=40)
    # what sticks on it or out of it
    z = h + .036 * k
    if kind == 0:                                           # a star
        p.plate([((.20 if i % 2 == 0 else .09) * k * math.cos(i * PI / 5), (.20 if i % 2 == 0 else .09) * k * math.sin(i * PI / 5)) for i in range(10)], (), z, 0, "paint", "#ffffff")
    elif kind == 1:                                         # a whale's eye, a smile: a suitcase that looks back
        for s in (-1, 1):
            p.ball((-l * .1, s * .15 * k, z), .085 * k, "gloss", "#ffffff", 14, 8); p.ball((-l * .1 - .045 * k, s * .15 * k, z + .035 * k), .045 * k, "gloss", "#12284a", 10, 7)
    elif kind == 2:                                         # a duck that rides on top
        p.ball((-.05 * k, 0, z + .13 * k), .17 * k, "gloss", "#ffd23c", 16, 10); p.ball((-.17 * k, 0, z + .32 * k), .11 * k, "gloss", "#ffd23c", 14, 9)
        p.lathe([(.05 * k, 0), (.001, .10 * k)], "gloss", "#f58a1f", 10) if False else p.cyl((-.26 * k, 0, z + .31 * k), (-.36 * k, 0, z + .29 * k), .045 * k, "gloss", "#f58a1f", 10, r2=.012 * k)
        for s in (-1, 1):
            p.ball((-.245 * k, s * .055 * k, z + .36 * k), .020 * k, "gloss", "#12284a", 8, 6)
    elif kind == 3:                                         # the tail of a dinosaur between the lid
        p.sweep([(-l * .9, .05, h * .5), (-l - .16 * k, .06, h * .55), (-l - .36 * k, -.02, h * .9), (-l - .46 * k, -.10, h * 1.5)], [(.10 * k * math.cos(a), .10 * k * math.sin(a)) for a in np.arange(12) * TAU / 12], "gloss", rgb("#8fd64a"), hard=80, scale=[1., .85, .55, .12])
    elif kind == 4:                                         # hearts
        for x, y in ((-.15, .1), (.12, -.08)):
            p.plate([((x + .09 * 16 * math.sin(a) ** 3 / 16) * k, (y + .09 * (13 * math.cos(a) - 5 * math.cos(2 * a) - 2 * math.cos(3 * a) - math.cos(4 * a)) / 16) * k) for a in -np.arange(24) * TAU / 24][::-1], (), z, 0, "paint", d)
    else:                                                   # an arm of the octopus waves out of it
        p.sweep([(.1, w * .8, h * .5), (.1, w + .10 * k, h * .6), (.06, w + .20 * k, h * 1.1), (.16, w + .18 * k, h * 1.7), (.26, w + .10 * k, h * 1.9)], [(.07 * k * math.cos(a), .07 * k * math.sin(a)) for a in np.arange(10) * TAU / 10], "gloss", rgb("#ff8a3c"), hard=80, scale=[1., 1., .8, .6, .25])
    return p


def tint(c, k=.78):
    a = rgb(c)
    return np.array([a[0] * k, a[1] * k, a[2] * k, a[3]], F)


def mountain(t):
    """The heap of giant suitcases that the belt winds round."""
    cx, cy = L.HELIX[:2]
    rng = np.random.default_rng(3)
    z = Z
    for i, (kind, k, yaw) in enumerate(((1, 4.0, .3), (0, 3.6, -.5), (3, 2.9, .9), (4, 2.7, .1), (2, 2.3, -.7), (5, 2.0, .5), (0, 1.5, 1.4))):
        p = suitcase(Part(), kind, k)
        t.put(p, [(cx + rng.uniform(-.12, .12), cy + rng.uniform(-.12, .12), z)], yaw)
        z += ((.30, .36, .26, .44, .34, .30)[kind] + .03) * k
    return z


def walls(t):
    """The sea all along the back, twenty times as long as he is tall; floor, ceiling, the inside of the front."""
    from hull import cut_out
    h = TOP
    u0, u1 = Y0, Y1
    out = [(rect(u0, u1, Z, h), "#bfe9f7", None)]
    out.append((mural.disc(15.5, 9.8, 1.75, n=40), "#ffd83c", None)); out.append((mural.disc(15.5, 9.8, 1.35, n=36), "#ffe883", None))
    for u, v, s in ((-23, 10.6, 1.0), (-10, 11.2, .8), (4, 10.7, 1.1), (21, 11.3, .7)):
        for du, dv, r in ((-1.1, 0, .55), (-.3, .28, .75), (.6, .1, .62), (1.3, -.05, .42)):
            out.append((mural.disc(u + du * s, v + dv * s, r * s, r * s * .72, 24), "#ffffff", None))
    ys = np.linspace(u0, u1, 130)
    for v, amp, l, o, c in ((8.55, .55, 9., 0., FOAM), (8.30, .55, 9., 0., "#5fcfe6"), (7.05, .45, 7., 2., "#2fb0dc"), (5.75, .40, 6., 4., "#1c86cc"), (4.45, .35, 5., 1., "#15609f")):
        top = v + amp * (np.abs(np.sin(PI * (ys + o) / l)) ** .8) * -1 + amp
        out.append((np.concatenate([[(u1, Z), (u0, Z)], np.stack([ys, np.minimum(top, h)], 1)]), c, None))

    def add(some):
        n = len(out)
        for p, c, w in some:
            p = np.clip(np.asarray(p, float), [u0 + .01, Z + .01], [u1 - .01, h - .01])
            out.append((p, c, None if w is None else w + n))
    add(mural.place(mural.whale(), -5.0, 6.3, 1.25, .06))
    add(mural.place(mural.turtle(), 17.6, 6.0, .62, .12, True))
    add(mural.place(mural.octopus(), 9.0, 5.6, .62))
    add(mural.place(mural.bend(mural.dolphin(), 9.), -18.5, 9.4, .62, -.1))
    add(mural.place(mural.jelly(), -25.0, 6.9, .52)); add(mural.place(mural.jelly("#7a5fe0", "#d6c8ff"), 22.0, 6.6, .42))
    for i, (u, v, s, f) in enumerate(((-15, 5.2, .42, 0), (-12.6, 4.3, .36, 0), (3.2, 4.4, .40, 1), (13.0, 4.2, .36, 1), (-21.6, 4.6, .40, 0), (14.2, 7.0, .30, 1), (1.4, 7.4, .34, 0))):
        import zee
        add(mural.place(mural.fish(*zee.KINDS[i % 5]), u, v, s, 0, bool(f)))
    faces = [p if area(p) > 0 else p[::-1] for p, _, _ in out]
    V, T, on = cut_out(faces, [], [c for _, c, _ in out], [w for _, _, w in out])
    P = np.column_stack([np.full(len(V), X1 - .02), V[:, 0], V[:, 1]])
    n = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]])[:, 0]
    T = np.where((n > 0)[:, None], T[:, ::-1], T)
    good = np.abs(n) > 1e-7
    table = np.array([rgb(c) for _, c, _ in out])
    t.add("paint", P, T[good], np.broadcast_to(np.array([-1., 0, 0]), (int(good.sum()), 3, 3)), None, table[on[good]])
    # the two ends: tiles in the colours of the water, with a wave
    for y, s in ((Y0, 1), (Y1, -1)):
        for i, (a, b, c) in enumerate(((Z, 5.2, "#1c86cc"), (5.2, 7.2, "#2fb0dc"), (7.2, 8.7, "#5fcfe6"), (8.7, TOP, "#bfe9f7"))):
            t.wall(np.array([(X1, y), (X0, y)])[::s], a, b, "paint", c, closed=False, flip=False)
    # floor: warm stone with a blue current that brings him from the door to the belt
    t.plate(rect(X0 + 5, X1, Y0, Y1), (), Z + .01, 0, "stone", "#f7efe0")
    way = curve([(51.6, 14.0, 0), (54.2, 13.9, 0), (55.7, 12.4, 0), (56.0, 9.9, 0)], 24)[:, :2]
    d = unit(np.gradient(way, axis=0))
    q = np.stack([-d[:, 1], d[:, 0]], 1)
    for w, c, z in ((1.05, "#2f9fd0", .016), (.82, "#7fdcf0", .022)):
        t.plate(np.concatenate([way + q * w, (way - q * w)[::-1]]), (), Z + z, 0, "rubber", c)
    for i in (6, 12, 18, 23):
        a = math.atan2(d[i][1], d[i][0])
        floor_arrow(t, way[i][0], way[i][1], Z + .018, a, .95, "#ffffff")
    way = np.array([(56.6, 14.0), (60.0, 14.0)])
    t.plate(rect(56.9, 60.2, 13.1, 14.9), (), Z + .018, 0, "rubber", "#ffc928")
    # ceiling with ribs of wood and rings of light
    t.plate(rect(X0, X1, Y0, Y1), (), TOP + .3, .3, "paint", "#eef6f8")
    for y in np.arange(Y0 + 1.2, Y1, 2.4):
        t.box(X0 + .2, X1 - .05, y - .07, y + .07, TOP - .30, TOP, "wood", "#e8bb80", .02)
    a = np.arange(32) * TAU / 32
    for k, y in enumerate(np.arange(Y0 + 6, Y1 - 3, 8.6)):
        for r, dz, c in ((1.5, 1.6, "#fff0d0"), (.95, 2.0, ("#ffd9a0", "#bff0ff")[k % 2])):
            if abs(y + 18.8) < 2.6:
                continue
            t.pipe([(61.0 + r * math.cos(v), y + r * math.sin(v), TOP - dz) for v in a], .06, "lamp", rgb(c), 8, loop=True)
        t.cyl((61.0, y, TOP - 1.0), (61.0, y, TOP), .03, "steel", WHITE, 8)
    # the inside of the front: over the glass a white band with the hole of the tube
    p = Part()
    y, z = L.BUIS_Y, L.BUIS_Z
    p.plate(rect(Y0, Y1, 8.95, TOP), [circle(y, z, 1.62, 36)], 0, 0, "paint", "#f7f9fa", under=False)
    t.put(p, [(X0 + .10, 0, 0)], R=np.array([[0, 0, 1.], [1., 0, 0], [0, 1., 0]]))


def things(t):
    # the desk: a boat of blue and wood, two screens, the big board over it
    x, y = L.BALIE
    o = [(x + .55, y - 3.2), (x - .25, y - 2.9), (x - .62, y - 1.6), (x - .70, y), (x - .62, y + 1.6), (x - .25, y + 2.9), (x + .55, y + 3.2)]
    o = np.array(o)
    t.wall(o if area(o) > 0 else o[::-1], Z, Z + .92, "gloss", "#2f9fd0", closed=False, hard=60)
    q = o * [1, 1] - [.02, 0]
    t.wall(q if area(o) > 0 else q[::-1], Z + .10, Z + .16, "glow", rgb("#7fe9ff"), closed=False, hard=60)
    t.plate(np.concatenate([o + [-.12, 0], [(x + .62, y + 3.2), (x + .62, y - 3.2)]]), (), Z + 1.0, .09, "wood", "#e9bd86")
    for s in (-1, 1):
        t.box(x + .05, x + .12, y + s * 1.6 - .36, y + s * 1.6 + .36, Z + 1.08, Z + 1.50, "gloss", "#14305c", .03)
        t.cyl((x + .10, y + s * 1.6, Z + 1.0), (x + .10, y + s * 1.6, Z + 1.1), .10, "gloss", W, 14)
        t.lathe([(.10, 0), (.10, .02), (.07, .07), (.02, .09), (.02, .11), (1e-3, .115)], "steel", "#ffd24a", 16, (x - .35, y + s * .6, Z + 1.0))
        t.box(x - 1.45, x - .85, y + s * 2.0 - .5, y + s * 2.0 + .5, Z, Z + .18, "gloss", "#ffc928", .05)            # a step for who is small
    atlas.panel(t, "v_vertrek", (x + 1.6, y, Z + 4.4), (0, 1, 0), w=5.0, mat="screen", depth=.2)
    for s in (-1, 1):
        t.cyl((x + 1.75, y + s * 2.0, Z), (x + 1.75, y + s * 2.0, Z + 5.4), .08, "gloss", W, 12)
    # benches at the glass, palms, suitcases that wait
    for (bx, by, yaw) in L.HALBANKEN:
        t.put(bench(2.2), [(bx, by, Z + .01)], yaw)
    for i, (bx, by) in enumerate(L.HALPALMEN):
        t.put(tub(1.2, .7, True), [(bx, by, Z + .01)])
        t.put(palm(3.6, i % 3, 13, False, 1.6), [(bx, by, Z + .6)], i)
    for i, (bx, by, yaw, kind) in enumerate(L.HALKOFFERS):
        t.put(suitcase(Part(), kind, 1.0), [(bx, by, Z + .01)], yaw)
        if i % 2 == 0:
            t.put(suitcase(Part(), (kind + 2) % 6, .8), [(bx + .05, by - .04, Z + .01 + ((.30, .36, .26, .44, .34, .30)[kind] + .035))], yaw + .5)
    # the start of the belt: an arch in all colours, a mat with two feet
    q = ride()[0]
    for i, c in enumerate(RAIN):
        r = 1.35 + i * .115
        t.pipe([(q[0] + r * math.cos(a), q[1] - .5, Z + .2 + r * 1.75 * math.sin(a)) for a in np.linspace(-.08, PI + .08, 25)], .062, "gloss", rgb(c, .55), 8)
    t.plate(rrect(q[0] - .8, q[0] + .8, q[1] - .1, q[1] + 1.1, .2, 5), (), Z + .040, 0, "rubber", "#ffc928")
    t.box(q[0] - .74, q[0] + .74, q[1] - .3, q[1] + .10, Z, Z + .30, "gloss", W, .05)
    # little flags from the front to the mountain
    for y, b in ((20.0, -4.), (5.0, 14.0)):
        garland(t, (X0 + .4, y, 8.7), (X1 - .4, y + b, 9.6), 1.2, .55, ("#ffdca0", "#ff9ed0", "#9fe9ff", "#fff0a0"), .07)


def make(parts, origins):
    t, g = parts["TerminalHal"], parts["TerminalGlass"]
    walls(t)
    at = belt(t, g)
    scanner(t, at)
    stamp(parts)
    mountain(t)
    things(t)
    for k in range(6):
        suitcase(parts["Koffer%d" % k], k)
    w, h = L.SCHERM
    for k in range(7):                                      # stands upright, seen by who looks along +x
        atlas.sign(parts["Rontgen%d" % k], "v_rontgen%d" % k, (0, 0, 0), (0, 1, 0), w=w, mat="screen")


DONE = {"terminal", "hal", "halglas", "balie", "band", "poort", "berg", "halbank", "halpalm", "buispaal"}
