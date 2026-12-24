"""The glass dome above the bow, with its deep pool, the waterfall and the palms; and the radar mast on its back."""
import math
import numpy as np
import layout as L
from kit import *
import atlas
from props import *
import deck
import sport

Z = L.Z_TOP
D = L.DOME
W = "#f4f6f7"
NE, NT, NB = 8, 26, 6            # bands, parts around the front, bays of the vault


def shell():
    """Points (around, up): along the vault on the east side, around the bow, back along the west side."""
    p = D["p"]
    e = np.linspace(0, PI / 2, NE + 1)
    h, v = np.cos(e) ** (2 / p), np.sin(e) ** (2 / p)
    h[-1] = 0
    col = []
    back = np.linspace(L.DOME_BACK - .1, D["cy"], NB + 1)
    for y in back[:-1]:
        col.append([(D["rx"] * a, y, Z + D["rz"] * b) for a, b in zip(h, v)])
    for th in np.linspace(0, PI, NT + 1):
        c, s = math.cos(th), math.sin(th)
        c, s = math.copysign(abs(c) ** (2 / p), c), abs(s) ** (2 / p)
        col.append([(D["rx"] * a * c, D["cy"] - D["ry"] * a * s, Z + D["rz"] * b) for a, b in zip(h, v)])
    for y in back[:-1][::-1]:
        col.append([(-D["rx"] * a, y, Z + D["rz"] * b) for a, b in zip(h, v)])
    return np.array(col)


def outside(parts):
    t, g = parts["Dome"], parts["DomeGlass"]
    P = shell()
    n = len(P)
    c = P.mean((0, 1)) + [0, 0, -4]
    tint = np.array([[rgb(("#d5f1fb", "#c3e9f8", "#e6f7fc")[(i * 5 + j * 3) % 3]) for j in range(NE)] for i in range(n - 1)])
    q = P[:, :, :]
    out = np.cross(q[1, 0] - q[0, 0], q[0, 1] - q[0, 0]) @ (q[0, 0] - c)
    g.sheet(P, "domeglass", tint, smooth=False, flip=out < 0)
    # the frame: meridians, rings and diagonals; light in the rings
    A, B, R = [], [], []
    for i in range(n):
        for j in range(NE):
            if j == NE - 1 and NB < i < n - 1 - NB and i % 3:
                continue
            A.append(P[i, j]); B.append(P[i, j + 1]); R.append(.11 if i % 2 == 0 else .07)
    for i in range(n - 1):
        for j in range(1, NE):
            A.append(P[i, j]); B.append(P[i + 1, j]); R.append(.10)
        for j in range(NE - 1):
            a, b = (P[i, j], P[i + 1, j + 1]) if (i + j) % 2 else (P[i + 1, j], P[i, j + 1])
            A.append(a); B.append(b); R.append(.055)
    t.cyls(A, B, np.array(R), "gloss", W, 7, caps=False)
    for i in range(n):
        for j in range(NE):
            if (i + j) % 2 == 0:
                t.ball(P[i, j], .16, "gloss", W, 8, 5)
    for j, cl in ((1, "#58d6ff"), (3, "#8fe3ff"), (5, "#58d6ff"), (7, "#b7f0ff")):
        m = c + (P[:, j] - c) * 1.006
        t.pipe(m, .045, "glow", rgb(cl), 5)
    m = c + (P[2::4, :] - c) * 1.008
    for r in m:
        t.pipe(r, .04, "glow", rgb("#7a9bff"), 5)
    # foot of the dome: a white rim with a seat of light
    base = P[:, 0]
    t.sweep(base + [0, 0, .0], rrect(-.35, .35, -.15, .75, .12, 3), "gloss", W, up=(0, 0, 1))
    t.pipe(c * [1, 1, 0] + [0, 0, Z + .72] + (base - c) * [1.012, 1.012, 0], .06, "glow", rgb("#58d6ff"), 6)
    # the deck around it and the roof of the bridge that shows
    deck_ = [(L.HB - .02, -91.75), (L.HB - .02, -128.6)]
    xs = np.linspace(30.35, -30.35, 41)
    o = [(L.HB - .02, -91.75), (L.HB - .02, -128.35), (30.35, -128.35)] + [(x, L.bridge_y(x) - .95) for x in xs] + [(-30.35, -128.35), (-L.HB + .02, -128.35), (-L.HB + .02, -91.75)]
    t.plate(np.array(o), [base[:, :2] if area(base[:, :2]) < 0 else base[::-1, :2]], Z - .06, 0, "rubber", "#dfe6e9")
    back(t, parts["DomeGlass"], P)
    mast(parts["Funnel"])


def back(t, g, P):
    """The wall on the side of the pools: an arch with a fan of glass."""
    y0, y1 = L.DOME_BACK - .22, L.DOME_BACK + .22
    prof = np.array([(a[0], a[2]) for a in P[0]] + [(a[0], a[2]) for a in P[-1][::-1]][1:])      # east foot, over the top, west foot
    arch_ = prof.copy()
    cx = np.array([0, Z])
    big = cx + (arch_ - cx) * [1.022, 1.03]
    # thick white arch
    path = np.array([(x, L.DOME_BACK, z) for x, z in big])
    t.sweep(curve(path, 48), rrect(-.55, .55, -.35, .35, .12, 3), "gloss", W, up=(0, 1, 0))
    t.pipe(curve(np.array([(x, y1 + .42, z) for x, z in big]), 48), .07, "glow", rgb("#58d6ff"), 6)
    # below: wooden wall with the doorway, above it glass between rays
    H = 47.2
    w0 = np.interp(H, prof[:NE + 1, 1], prof[:NE + 1, 0])
    for s in (-1, 1):
        t.box(s * 2.5, s * 23.2, y0, y1, Z - .1, H, "paint", W, .03)
        for x in np.arange(3.7, 22.6, .30):
            t.box(s * x, s * (x + .17), y1, y1 + .07, Z + .16, H - .35, "wood", "#f0c890", .012)
            t.box(s * x, s * (x + .17), y0 - .07, y0, Z + .16, H - .35, "wood", "#f0c890", .012)
        t.box(s * 3.5, s * 22.9, y1, y1 + .05, H - .30, H - .18, "glow", rgb("#ffd89a"), 0)
        t.box(s * 3.5, s * 22.9, y0 - .05, y0, H - .30, H - .18, "glow", rgb("#ffd89a"), 0)
        # frame of the doorway
        t.box(s * 2.5, s * 3.3, y0 - .14, y1 + .14, Z - .1, 47.0, "gloss", "#14457f", .06)
        t.box(s * 2.56, s * 2.62, y0 - .16, y1 + .16, Z, 46.6, "glow", rgb("#7fe3ff"), 0)
    t.box(-3.3, 3.3, y0 - .14, y1 + .14, 46.6, 47.4, "gloss", "#14457f", .06)
    t.box(-w0, w0, y0 - .1, y1 + .1, H - .15, H + .2, "gloss", W, .05)
    # rays
    o = np.array([0, H + .2])
    rays = []
    for k, i in enumerate(range(2, len(big) - 2)):
        q = big[i] * .985 + cx * .015
        if q[1] < H + .6:
            continue
        rays.append(q)
    rays = np.array(rays)
    inner = o + (rays - o) * .24
    for a, b in zip(inner, rays):
        t.cyl((a[0], L.DOME_BACK, a[1]), (b[0], L.DOME_BACK, b[1]), .10, "gloss", W, 8)
    for f in (.24, .6):
        q = o + (rays - o) * f
        t.pipe([(x, L.DOME_BACK, z) for x, z in q], .09, "gloss", W, 8)
    w = [(w0 - .1, H + .2)] + [tuple(v) for v in rays] + [(-w0 + .1, H + .2)]
    w = np.array(w)
    m = len(w)
    c = np.array([0, H + .2])
    Pq = np.array([(c[0], L.DOME_BACK, c[1])] + [(x, L.DOME_BACK, z) for x, z in w])
    T = np.array([(0, 1 + i, 2 + i) for i in range(m - 1)])
    f = np.cross(Pq[1] - Pq[0], Pq[2] - Pq[0])
    g.add("domeglass", Pq, T if f[1] > 0 else T[:, ::-1], None, None, rgb("#bfe6f6"))
    # half a sun above the door, the name of the hall
    for k, (r, cl) in enumerate(((2.9, "#14457f"), (2.6, "#1c86b8"), (2.2, "#35b6d4"))):
        a = np.linspace(0, PI, 25)
        q = np.array([(r * math.cos(v), r * math.sin(v)) for v in a])
        for s in (-1, 1):
            p = np.vstack([[(0, L.DOME_BACK + s * (.16 + .03 * k), H + .2)], np.column_stack([q[:, 0], np.full(25, L.DOME_BACK + s * (.16 + .03 * k)), H + .2 + q[:, 1]])])
            T = np.array([(0, 1 + i, 2 + i) for i in range(24)])
            T = T[:, ::-1] if s > 0 else T
            f = np.cross(p[T[0, 1]] - p[0], p[T[0, 2]] - p[0])
            t.add("glowpaint", p, T if f[1] * s > 0 else T[:, ::-1], None, None, rgb(cl, .4))
            if k == 0:                                      # and its back: from below one looks through the glass behind it
                t.add("paint", p - [0, s * .02, 0], T[:, ::-1] if f[1] * s > 0 else T, None, None, rgb(cl))
    atlas.sign(t, "p_welp", (0, L.DOME_BACK + .26, H + 1.35), (1, 0, 0), h=1.5)
    atlas.panel(t, "s_koepel", (0, y1 + .42, 47.0), (1, 0, 0), w=6.4)
    atlas.panel(t, "p_zwemmen", (0, y0 - .25, 47.0), (-1, 0, 0), h=.8)


def mast(t):
    """Radar mast, 68 m above the sea, on the arch of the dome."""
    y, z0 = -91.0, 60.2
    t.sweep([(0, y - .6, z0 - .6), (0, y - .2, z0 + 3), (0, y + .2, 66.4)], rrect(-.75, .75, -.55, .55, .25, 5), "gloss", W, up=(0, 1, 0), scale=[1.25, .9, .55])
    t.cyl((0, y + .2, 66.2), (0, y + .2, 68.6), .06, "steel", WHITE, 8)
    t.ball((0, y + .2, 68.7), .16, "lamp", rgb("#ff3b30"), 10, 6)
    for z, w in ((62.2, 3.4), (64.3, 2.6)):
        t.box(-w, w, y - .4, y + .4, z, z + .16, "gloss", W, .05)
        for s in (-1, 1):
            t.cyl((s * w * .95, y, z - .9), (0, y, z), .06, "gloss", W, 8)
            for e in (-.35, .35):
                t.cyls([(s * w * k, y + e, z + .16) for k in (.35, .66, .98)], [(s * w * k, y + e, z + .95) for k in (.35, .66, .98)], .018, "steel", WHITE, 5)
                t.cyl((s * w * .3, y + e, z + .95), (s * w, y + e, z + .95), .018, "steel", WHITE, 5)
    # the turning bars of the radar, two sizes
    for x, z, l, a in ((-2.5, 62.36, 3.6, .5), (2.4, 62.36, 2.6, 1.9), (0, 66.5, 3.0, 1.1)):
        b = Part()
        b.cyl((0, 0, 0), (0, 0, .55), .14, "paint", W, 12)
        b.box(-.2, .2, -l / 2, l / 2, .55, .85, "gloss", W, .08)
        b.box(.2, .215, -l / 2 + .1, l / 2 - .1, .6, .8, "gloss", "#2f87c4", .003)
        t.put(b, [(x, y, z)], a)
    # domes for the satellites
    for x, zz, r in ((-12.6, 58.7, 1.25), (12.6, 58.7, 1.25), (-8.6, 59.9, .9), (8.6, 59.9, .9)):
        t.lathe([(r * .55, -.9), (r * .6, -.2), (r * .98, .1), (r, .5), (r * .92, .5 + r * .42), (r * .70, .5 + r * .74), (r * .38, .5 + r * .94), (0, .5 + r)], "gloss", W, 22, (x, y - .2, zz))
        t.lathe([(r * 1.01, .42), (r * 1.01, .5)], "paint", "#2f87c4", 22, (x, y - .2, zz))
    for s in (-1, 1):
        t.ball((s * 3.3, y, 62.0), .12, "lamp", rgb("#ff3b30" if s < 0 else "#35e06a"), 8, 6)


def inside(parts):
    """Floor, pool, rocks, waterfall, planting, lamps that hang like jellyfish."""
    f, t = parts["Dome"], parts["DomeInside"]
    P = shell()[:, 0, :2]
    b = deck.B("koepel")
    o = P if area(P) > 0 else P[::-1]
    y0, y1 = -124.2, -114.3
    well = [rect(s * 15 - 1.6, s * 15 + 1.6, y0, y1)[::-1] for s in (-1, 1)]
    c = np.array([0, D["cy"]])
    f.plate(c + (o - c) * .992, [deck.hole(b)[::-1]] + well, Z, 0, "stone", "#f2e6cf")
    # a path of blue waves around the pool
    for k, (e, cl) in enumerate(((2.6, "#35b6d4"), (2.2, "#f5fafb"), (1.8, "#2f87c4"), (1.4, "#f2e6cf"))):
        r = rrect(b["x0"] - e, b["x1"] + e, b["y0"] - 1.2, b["y1"] + e, 1.8, 6)
        f.plate(r, [deck.hole(b, .4)], Z + .006 + .003 * k, 0, "mosaic", cl)
    rng = np.random.default_rng(77)
    deck.pool(f, b, rng, "#2fa3cf", "#1f86bd")
    floor_sign(f, "p_brug", 11.0, -119.5, Z, -PI / 2, 1.4)
    floor_sign(f, "p_brug", -11.0, -119.5, Z, -PI / 2, 1.4)
    for s in (-1, 1):
        floor_arrow(f, s * 15, -112.9, Z, -PI / 2, 1.5)
        floor_arrow(f, s * 12.8, -118.6, Z, PI / 4 if s > 0 else PI * .75, 1.1)
    floor_sign(f, "p_zwemmen", 0, -95.6, Z, -PI / 2, 1.5)
    floor_arrow(f, 0, -97.2, Z, -PI / 2, 1.3)
    # the stairwells to the bridge
    for st in L.STAIRS:
        if abs(abs(st[0]) - 15) < .1 and st[2] == L.Z_BRIDGE:
            steps(f, st)
            steprail(f, st)
    for w in well:
        a, b = w[:, 0].min(), w[:, 0].max()                     # open at the foot, where he walks onto the bridge: there it only closes the edge of the floor
        f.wall(np.array([(a, y0), (a, y1), (b, y1), (b, y0)]), L.Z_BRIDGE, Z, "paint", W, closed=False)
        f.wall(np.array([(b, y0), (a, y0)]), 42.22, Z, "paint", W, closed=False)
    for x0, ya, x1, yb, z, style, h in L.RAILS:
        if Z - .1 < z < Z + .1 and max(ya, yb) < -100:
            rail(f, parts["DomeGlass"], x0, ya, x1, yb, z, style, h)
    for s in (-1, 1):
        for x in (s * 13.4, s * 16.6):
            f.box(x - .08, x + .08, y0, y1, Z - .5, Z + .03, "gloss", W, .03)
            f.box(x - .09, x + .09, y0 + .1, y1 - .1, Z - .32, Z - .26, "glow", rgb("#7fe3ff"), 0)
    rocks(t, parts["DomeGlass"])
    # planting
    for i, (x, y, r) in enumerate(L.DOME_BEDS):
        w = r * 2
        t.put(tub(w, .80), [(x, y, Z)])
        big = y < -118 or abs(x) > 15
        t.put(palm(6.6 if big else 5.2, i % 3, 20, True, 3.2 if big else 2.6), [(x, y, Z + .7)], i * 1.3, rng.uniform(.92, 1.1))
        a = np.arange(5) / 5 * 2 * PI + i
        greenery(t, np.column_stack([x + r * .60 * np.cos(a), y + r * .60 * np.sin(a), np.full(5, Z + .70)]), rng, ("calathea", "fern"), 1.7, .22, want=420)
    for x, y, z in ((-8.3, -115.0, 46.2), (8.2, -115.2, 46.2), (-3.0, -115.3, 50.5), (3.1, -115.4, 50.5), (-4.6, -117.0, 46.6), (4.4, -117.3, 45.2), (0.5, -117.6, 47.6), (-9.0, -113.6, 43.3), (9.0, -113.7, 43.3)):
        greenery(t, [(x, y, z), (x + .7, y - .4, z - .1), (x - .6, y + .2, z - .2)], rng, ("fern", "pachira", "calathea"), 2.0, .3, want=420)
    # jellyfish
    cols = ("#7fe3ff", "#ff9fd4", "#b79bff", "#ffd98a", "#8ff0c8")
    for k, (x, y, z, s) in enumerate(((-9.5, -103.5, 53.0, 1.3), (9.0, -105.5, 54.0, 1.5), (0.0, -99.6, 55.6, 1.1), (-4.2, -122.5, 55.8, 1.4), (6.4, -121.0, 53.8, 1.0), (-14, -113, 52.0, .9), (14.2, -115, 52.2, .9))):
        t.put(jelly(cols[k % 5]), [(x, y, z)], k, s)
        top = Z + D["rz"] * max(.05, 1 - (abs(x) / D["rx"]) ** D["p"] - (max(0, D["cy"] - y) / D["ry"]) ** D["p"]) ** (1 / D["p"])
        t.cyl((x, y, z + .6 * s), (x, y, top - .05), .012, "steel", WHITE, 4, caps=False)
    for x in (-5.9, 5.9):
        for y in (-100.2, -111.8):
            t.lathe([(.0, 0), (.16, 0), (.12, .1), (.06, .2), (.05, .95)], "steel", WHITE, 10, (x * 1.35, y, Z)) if y > -105 else None


def jelly(col):
    p = Part()
    p.lathe([(.02, .62), (.35, .55), (.62, .36), (.74, .08), (.70, -.04), (.60, .02)][::-1], "glow", rgb(col), 18)
    p.lathe([(.0, .30), (.3, .24), (.5, .04)][::-1], "glow", rgb("#fff4e0"), 12)
    for k in range(9):
        a = k * 2 * PI / 9
        q = [(.55 * math.cos(a) + .07 * math.sin(i * 1.1 + k), .55 * math.sin(a) + .07 * math.cos(i * 1.3 + k), -.02 - i * .30) for i in range(7)]
        p.pipe(q, .022, "glow", rgb(tone(col, .85)[:3]), 4)
    return p


def rocks(t, wet):
    """The cliff: many boulders against each other, water over the front (in wet: Nanite cannot draw it, the rocks keep Nanite)."""
    rng = np.random.default_rng(55)
    q = []
    for z, w, d, r in ((Z + .4, 6.0, 1.7, 1.5), (Z + 1.9, 5.7, 1.5, 1.45), (Z + 3.4, 5.2, 1.3, 1.35), (Z + 4.9, 4.6, 1.1, 1.25), (Z + 6.2, 4.0, .9, 1.1), (Z + 7.0, 3.2, .6, .8)):
        for x in np.arange(-w, w + .1, r * .95):
            for y in np.arange(-115.0 - d, -115.0 + d + .1, r * 1.1):
                q.append((x + rng.uniform(-.25, .25), y + rng.uniform(-.2, .2), z + rng.uniform(-.25, .25), r * rng.uniform(.85, 1.15)))
    for s in (-1, 1):
        for z, r in ((Z + .3, 1.2), (Z + 1.4, 1.15), (Z + 2.5, .95)):
            for x in (7.2, 8.4):
                for y in (-115.9, -114.2):
                    q.append((s * x + rng.uniform(-.2, .2), y + rng.uniform(-.2, .2), z, r * rng.uniform(.85, 1.1)))
    for x, y, z, r in q:
        k = int(rng.integers(0, 3))
        c = rng.uniform(.85, 1.1)
        t.put(boulder(k), [(x, y, z)], rng.uniform(0, 6), np.array([[r * 1.1, r, r * .85]]), tint={"rock": [[c, c * .98, c * .93]]})
    # water: from the top into the pool, in three sheets, and two small ones beside it
    level = deck.B("koepel")["level"]
    for x0, x1, top, y, n in ((-2.4, 2.4, 50.5, -112.15, 26), (-4.9, -3.3, 47.6, -112.0, 16), (3.4, 5.0, 46.6, -112.0, 16)):
        path = curve([(0, y - 1.5, top + .05), (0, y - .3, top), (0, y + .55, top - .9), (0, y + .9, (top + level) / 2), (0, -110.75, level - .15)], n)
        xs = np.linspace(x0, x1, 13)
        lam = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(path, axis=0), axis=1))])
        for off, sc in ((0, 1.0), (.14, .8)):
            G = np.array([[(x + .05 * math.sin(i * .7 + x * 3), p[1] + off + .10 * math.sin(x * 2.3 + i * .2), p[2]) for x in xs] for i, p in enumerate(path)])
            U = np.array([[((x - x0) / 2.2 * sc + off * 3, 1 - l / 5 * sc) for x in xs] for l in lam])
            wet.sheet(G, "fall", "#ffffff", U, flip=True, two=False)
    for x in np.linspace(-2.2, 2.2, 8):
        t.ball((x, -112.9, Z + 1.0 + .5 * math.sin(x * 5)), .10, "lamp", rgb("#8fe6ff"), 8, 6)
    foam = Part()
    foam.ball((0, 0, 0), 1, "fabric", "#ffffff", 9, 6)
    for k in range(90):
        x = rng.uniform(-2.6, 2.6)
        t.put(foam, [(x, -110.7 + rng.uniform(-.35, .5), level + rng.uniform(-.04, .02))], rng.uniform(0, 6), np.array([[rng.uniform(.08, .2), rng.uniform(.08, .2), rng.uniform(.03, .07)]]))


_b = {}


def boulder(k):
    if k in _b:
        return _b[k]
    rng = np.random.default_rng(90 + k)
    p = Part()
    n, m = 9, 14
    t = np.linspace(-PI / 2, PI / 2, n)
    R = 1 + rng.uniform(-.16, .16, (n, m))
    R = (R + np.roll(R, 1, 1)) / 2 * 1.02
    P = [[(R[i, j] * math.cos(t[i]) * math.cos(j / m * 2 * PI), R[i, j] * math.cos(t[i]) * math.sin(j / m * 2 * PI), R[i, j if 0 < i < n - 1 else 0] * math.sin(t[i])) for j in range(m)] for i in range(n)]
    p.sheet(P, "rock", "#f3ead8", closed_v=True, smooth=True, flip=True)
    _b[k] = p
    return p


DONE = {"domeglass", "domeback", "rock", "bed"}


def make(parts, origins):
    outside(parts)
    inside(parts)
