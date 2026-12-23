"""The quay: wall, fenders, mooring lines, boulevard, parking, bus and taxi lane, the terminal and the covered gangway."""
import math
import numpy as np
import layout as L
from kit import *
import atlas
import zee
from props import *

Z = L.ZQ
W = "#f4f6f7"
NAVYC = "#14457f"
X0, X1, Y0, Y1 = L.TERMINAL


def font():
    import hull
    return hull.FONT


# -------------------------------------------------------------- wall, paving
def ground(parts):
    t = parts["Quay"]
    q = L.QUAY
    # the wall: concrete with a dark foot, a broad cap with a yellow nose
    ys = np.linspace(-190, 190, 96)
    for a, b, c in ((-12, -1.2, "#5f6a5c"), (-1.2, .9, "#6f7a62"), (.9, 1.5, "#a39f8c"), (1.5, 2.62, "#d2cec2")):
        t.sheet([np.column_stack([np.full(96, q), ys, np.full(96, a)]), np.column_stack([np.full(96, q), ys, np.full(96, b)])], "concrete", c, flip=False)
    t.box(q - .12, q + .95, -190, 190, 2.60, Z, "concrete", "#e6e2d8", .05)
    t.box(q - .135, q - .08, -190, 190, 2.78, 2.96, "paint", "#fdc51c", 0)
    for y in np.arange(-190, 190.1, 10):                     # joints
        t.box(q - .02, q + .02, y - .03, y + .03, -2, 2.62, "concrete", "#4a4f4a", 0)
    for s in (-1, 1):
        t.wall(np.array([(q, 190 * s), (85, 190 * s)])[::s], -12, Z, "concrete", "#b9b5a8", closed=False)
    t.wall(np.array([(85, 190), (85, -190)]), -1, Z, "concrete", "#b9b5a8", closed=False)
    # paving in large fields, the road a little lower in colour
    ax0, ax1, ay0, ay1 = 45.0, 84.2, -176.0, -88.0
    for r in ((q + .9, ax0 - .3, -190, 190), (ax0 - .3, 85, ay1 + .3, 190), (ax0 - .3, 85, -190, ay0 - .3), (ax1 + .3, 85, ay0 - .3, ay1 + .3)):
        t.plate(rect(*r), (), Z, 0, "paving", "#f3ead9")
    for x0, x1, y0, y1 in ((ax0 - .3, ax0, ay0 - .3, ay1 + .3), (ax1, ax1 + .3, ay0 - .3, ay1 + .3), (ax0, ax1, ay0 - .3, ay0), (ax0, ax1, ay1, ay1 + .3)):
        t.plate(rect(x0, x1, y0, y1), (), Z + .004, 0, "concrete", "#f2efe6")
    t.plate(rect(ax0, ax1, ay0, ay1), (), Z, 0, "asphalt", "#c9ccd0")
    # a ribbon of waves along the boulevard, light blue and white, at both ends of the painted sea (zee.py)
    n = 760
    y = np.linspace(-189.5, 189.5, n)
    f = .55 * np.sin(y * .55)
    for x, w, c in ((38.6, .95, "#2f9fd0"), (39.65, .12, "#f7f5ee"), (40.0, .22, "#8fd0ea")):
        for m in (y < zee.Y0 + 3.5, y > zee.Y1 - 3.5):        # they run on under the painted sea
            k = int(m.sum())
            t.sheet([np.column_stack([x - w / 2 + f[m], y[m], np.full(k, Z + .006)]), np.column_stack([x + w / 2 + f[m], y[m], np.full(k, Z + .006)])], "mosaic", c, flip=False)
    t.plate(rect(30.6, 30.85, -190, 190), (), Z + .006, 0, "paint", "#fdc51c")
    # lights in the paving
    for yy in np.arange(-186, 187, 6.0):
        t.cyl((31.4, yy, Z - .02), (31.4, yy, Z + .012), .11, "glow", rgb("#7fdcff"), 12)
    fenders(t)
    railing(t)
    toe(t)
    roads(t)


_stone = {}


def stone(k):
    """A light boulder of radius 1 (90 triangles): most of them lie under water."""
    if k not in _stone:
        rng = np.random.default_rng(300 + k)
        n, m = 6, 9
        th = np.linspace(-PI / 2, PI / 2, n)
        R = 1 + rng.uniform(-.18, .18, (n, m))
        P = [[(R[i, j] * math.cos(th[i]) * math.cos(j / m * 2 * PI), R[i, j] * math.cos(th[i]) * math.sin(j / m * 2 * PI), R[i, j if 0 < i < n - 1 else 0] * math.sin(th[i]))
              for j in range(m)] for i in range(n)]
        p = Part()
        p.sheet(P, "rock", "#ffffff", closed_v=True, smooth=True, flip=True)
        _stone[k] = p
    return _stone[k]


def toe(t):
    """Big rocks where the railing ends: down the slope of the land, along the edge of the berth (L.TOE)."""
    rng = np.random.default_rng(77)
    for sg in (-1, 1):
        ys, zs = np.array(L.TOE[sg]).T
        for y in np.arange(ys[0] - .3, ys[-1] + .01, .95):
            g = float(np.interp(y, ys, zs))
            dark = float(np.clip(-g / 6, 0, 1))                  # deeper rocks are greener and darker
            for x, z, r in ((28.1, g + .3, .82), (27.45, g - 1.0, 1.0), (27.2, g - 2.5, 1.1)):
                if z - r < -12.5:
                    continue
                c = rng.uniform(.88, 1.06)
                base = np.array([.66, .64, .60]) * (1 - dark) + np.array([.36, .42, .36]) * dark
                t.put(stone(int(rng.integers(0, 4))), [(x + rng.uniform(-.12, .12), sg * (y + rng.uniform(-.15, .15)), z)], rng.uniform(0, 6),
                      np.array([[r * 1.15, r, r * .8]]), tint={"rock": [list(base * c)]})


def railing(t):
    """Along the edge: white posts, a blue hand rail and two tubes, also down the slope of the land to the water."""
    x = sum(L.QRAIL) / 2
    end = L.SLOPE[-3][0]
    ys = np.arange(-end, end + .01, 2.0)
    ys = np.unique(np.r_[ys, -end, end])
    g = np.array([L.ground_at(y) for y in ys])
    d0, d1 = L.SHELLDOOR[0] - .14, L.SHELLDOOR[1] + .14       # the way into the engine room
    t.boxes([[x - .045, x + .045, y - .045, y + .045, z - .25, z + 1.06] for y, z in zip(ys, g) if not d0 < y < d1], "gloss", "#f4f6f7", .015)
    fine = np.unique(np.r_[np.arange(-end, -185, .5), np.arange(-185, 185, 5.0), np.arange(185, end + .01, .5)])
    gz = np.array([L.ground_at(y) for y in fine])
    for h, r, mat, col in ((1.08, .035, "gloss", "#2f87c4"), (.72, .018, "steel", WHITE), (.38, .018, "steel", WHITE)):
        P = np.column_stack([np.full(len(fine), x), fine, gz + h])
        # one pipe per stretch, so that it may bend where the land does
        for stretch in (np.vstack([P[P[:, 1] < d0], [x, d0, Z + h]]), np.vstack([[x, d1, Z + h], P[P[:, 1] > d1]])):
            t.pipe(stretch, r, mat, col, 8 if h > 1 else 6)
    t.box(x - .03, x + .03, -190, d0, Z + .02, Z + .14, "paint", "#14457f", 0)
    t.box(x - .03, x + .03, d1, 190, Z + .02, Z + .14, "paint", "#14457f", 0)


def fenders(t):
    q = L.QUAY
    for y in np.arange(-185, 186, 10.0):                     # rubber panels on the wall
        t.box(q - .42, q - .10, y - .9, y + .9, -.9, 2.3, "rubber", "#23282c", .10)
        t.box(q - .50, q - .40, y - .75, y + .75, -.7, 2.1, "gloss", "#1c2226", .03)
        for s in (-1, 1):
            t.pipe([(q - .4, y + s * .7, 2.1), (q - .1, y + s * .9, 2.75)], .03, "steel", "#9aa4a8", 6)
    # the big ones that float between the ship and the wall
    for y in (-118, -72, -44, 34, 78, 118):
        p = Part()
        p.lathe([(0, -2.9), (.6, -2.85), (1.25, -2.45), (1.62, -1.9), (1.7, -1.5), (1.7, 1.5), (1.62, 1.9), (1.25, 2.45), (.6, 2.85), (0, 2.9)], "rubber", "#2b3136", 24)
        for k in range(-3, 4):
            p.lathe([(1.70, k * .55 - .09), (1.80, k * .55 - .04), (1.80, k * .55 + .04), (1.70, k * .55 + .09)], "paint", "#16191c", 24)
        for k in range(8):
            a = k * PI / 4
            p.box(1.72 * math.cos(a) - .05, 1.72 * math.cos(a) + .05, 1.72 * math.sin(a) - .05, 1.72 * math.sin(a) + .05, -1.75, 1.75, "paint", "#16191c", 0)
        t.put(p, [(26.14, y, .15)], R=rotx(PI / 2))
        for s in (-1, 1):
            t.pipe(curve([(26.14, y + s * 2.9, .3), (27.2, y + s * 3.1, .9), (27.98, y + s * 3.3, 2.4)], 6), .04, "steel", "#9aa4a8", 6)


def roads(t):
    z = Z + .006
    line = lambda x0, x1, y0, y1, c=W: t.plate(rect(x0, x1, y0, y1), (), z, 0, "paint", c)
    x0, x1, y0, y1 = L.PARKING
    # parking: places along the south side and one very large P
    for k in range(9):
        x = x0 + 1.6 + k * 3.4
        line(x, x + .14, y0 + 12.4, y1 + .6)
    line(x0 + 1.6, x0 + 1.6 + 8 * 3.4 + .14, y0 + 12.26, y0 + 12.4)
    floor_sign(t, "p_parkeren", 59, -101.5, z, -PI / 2, 3.4)
    for x in (48.0, 70.0):
        floor_arrow(t, x, -101.5, z, PI / 2, 2.6, W, "paint")
    # the ring: road at the east side, bus lane and taxi lane around two islands
    for y, l in ((-142.2, "bus"), (-119.0, "taxi")):
        c = "#f3ead9"
        i = rrect(50, 78, y - 7.6, y - 1.6, 2.4, 8)
        t.plate(i, (), z, 0, "paving", c)
        t.plate(rrect(49.8, 78.2, y - 7.8, y - 1.4, 2.5, 8), [i[::-1]], z + .002, 0, "concrete", "#f7f5ee")
    for x in np.arange(47, 82, 3.0):
        line(x, x + 1.5, -131.6, -131.46)
        line(x, x + 1.5, -155.6, -155.46)
        line(x, x + 1.5, -166.4, -166.26)
    for x in (54, 66):
        line(x, x + 10.4, -139.9, -139.76, "#fdc51c")
        line(x, x + 10.4, -136.4, -136.26, "#fdc51c")
        line(x, x + .14, -139.9, -136.26, "#fdc51c")
        line(x + 10.26, x + 10.4, -139.9, -136.26, "#fdc51c")
        floor_sign(t, "p_bus", x + 5.2, -138.1, z + .002, PI / 2, 2.2)
    for k in range(4):
        x = 52 + k * 6.2
        line(x, x + 5.4, -116.9, -116.76, "#fdc51c")
        line(x, x + 5.4, -114.2, -114.06, "#fdc51c")
        line(x, x + .14, -116.9, -114.06, "#fdc51c")
        line(x + 5.26, x + 5.4, -116.9, -114.06, "#fdc51c")
    floor_sign(t, "p_taxi", 64.9, -115.5, z + .002, PI / 2, 2.0)
    # crossing with the broad stripes, from the parking to the boulevard
    for k in range(7):
        line(45.4 + 0, 49.4, -113.4 + k * 1.0, -112.9 + k * 1.0)
    for k in range(9):
        line(60 + k * 1.0, 60.5 + k * 1.0, -134.6, -127.6)
    # the way to the ship: an arrow, and from there the little fishes of the painted sea swim along (zee.py), all the way to the gangway
    for x, y, a in ((44.0, -87.5, 2.4),):
        floor_arrow(t, x, y, Z + .012, a, 2.0)
    floor_arrow(t, L.GANG_X, 12.0, Z + .012, -PI / 2, 1.8)


# ------------------------------------------------------------------ mooring
def bollard():
    p = Part()
    p.lathe([(0, 0), (.46, 0), (.46, .06), (.30, .10), (.24, .2), (.24, .46), (.36, .56), (.38, .66), (.30, .76), (0, .80)], "gloss", "#fdc51c", 20)
    p.lathe([(.245, .24), (.25, .24), (.25, .34), (.245, .34)], "paint", "#20282f", 20)
    return p


def mooring(t):
    b = bollard()
    t.put(b, [(29.3, y, Z) for y in L.BOLLARDS])
    by = np.array(L.BOLLARDS, float)
    near = lambda y: float(by[np.argmin(abs(by - y))])
    # from the hull to the bollards: forward lines, breast lines and springs at both ends
    for y, z, to in ((-171, 18.6, -182), (-168, 18.6, -182), (-160, 18.4, -162), (-157, 18.4, -162), (-146, 17.6, -122), (-143, 17.6, -122),
                     (176, 17.6, 178), (173.5, 17.6, 178), (160, 17.2, 158), (157.5, 17.2, 158), (140, 16.8, 118), (137.5, 16.8, 118)):
        import hull
        p, n, r = hull.point(y, z, 1)
        e = np.array([29.3, near(to), Z + .42])
        a = p + n * .05
        d = e - a
        u = np.linspace(0, 1, 22)
        q = a + d * u[:, None] - np.array([0, 0, 1.0]) * (4 * u * (1 - u) * (.045 * np.linalg.norm(d)))[:, None]
        t.pipe(q, .055, "fabric", "#f2f0e6", 6)
        a_ = np.linspace(0, 2 * PI, 13)[:-1]
        t.pipe([e + [.30 * math.cos(v), .30 * math.sin(v), 0] for v in a_], .06, "fabric", "#f2f0e6", 6, loop=True)
        # a plate against the rats
        m = q[7]
        dd = unit(q[8] - q[6])
        t.cyl(m - dd * .015, m + dd * .015, .42, "gloss", "#f58a1f", 18)
        # the hole in the hull with its ring
        c = circle(0, 0, .52, 20)
        up = np.cross(r, n) * 1.0
        up = up if up[2] > 0 else -up
        P = p + n * .03 + c[:, :1] * r + c[:, 1:] * .62 * up
        T = np.array([(0, i, i + 1) for i in range(1, 19)])
        f = np.cross(P[1] - P[0], P[2] - P[0])
        t.add("paint", P, T if f @ n > 0 else T[:, ::-1], None, None, rgb("#15191d"))
        t.pipe(p + n * .05 + c[:, :1] * 1.05 * r + c[:, 1:] * .67 * up, .075, "paint", "#dfe6ea", 8, loop=True)


# ------------------------------------------------------------ on the quay
def things(parts):
    t, g = parts["QuayThings"], parts["GangwayGlass"]
    rng = np.random.default_rng(70)
    mooring(t)
    tb = tub(1.7, .85, False)
    for i, (x, y) in enumerate(L.PALMS_Q):
        t.put(tb, [(x, y, Z)])
        t.put(palm(6.8 if x < 45 else 6.0, i % 3, 15, True, 2.6), [(x, y, Z + .72)], rng.uniform(0, 6), rng.uniform(.95, 1.1))
        for sx in (-.45, .45):
            greenery(t, [(x + sx, y + rng.uniform(-.4, .4), Z + .75)], rng, ("fern",), 1.1, 0, want=450)
    col = [y for x, y in L.PALMS_Q if x < 45]
    for a, b in zip(col[:-1], col[1:]):
        if b - a < 15:
            garland(t, (41.5, a, Z + 5.3), (41.5, b, Z + 5.3), 1.1, .6, ("#ffdca0", "#fff0c8"), .06)
    for x, y in L.QBENCH:
        t.put(bench(2.2), [(x, y, Z)], PI)
    lp = lamppost(7.6, True)
    for y in np.arange(-184, 186, 23):
        if not -26 < y < 12:
            t.put(lp, [(32.6, y, Z)], 0)
    # railing-free edge: lifebuoys on posts
    lb = lifebuoy()
    for y in np.arange(-150, 160, 60.0):
        t.cyl((31.2, y + 3, Z), (31.2, y + 3, Z + 1.7), .05, "gloss", "#e2262c", 10)
        t.put(lb, [(31.26, y + 3, Z + 1.3)])
    # suitcases on their little train
    for x, y in L.CARTS:
        luggage(t, x, y, rng)
    flags(t, rng)
    for x, y, kind in L.SHELTERS:
        shelter(t, g, x, y, kind)
    # posts with pictograms where he has to choose
    totem(t, 44.0, -82.0, Z, -PI / 2, ("p_parkeren", "p_kade", "p_taxi"), 3.8)
    totem(t, 43.6, 17.0, Z, -PI / 2, ("p_kade", "p_zwemmen", "p_glijbaan"), 3.8)
    totem(t, 48.0, -122.0, Z, -PI / 2, ("p_bus", "p_taxi", "p_parkeren"), 3.8)
    board(t, 43.0, 32.4)
    # a drinks and ice cream cart beside the gangway
    icecart(t, 45.6, 10.0, rng)


def board(t, x, y):
    """Big picture of the ship with its size, standing on the quay."""
    for s in (-1, 1):
        t.box(x - .1, x + .1, y + s * 2.0 - .08, y + s * 2.0 + .08, Z, Z + 3.4, "gloss", NAVYC, .02)
    t.box(x - .07, x + .07, y - 2.1, y + 2.1, Z + .8, Z + 3.3, "gloss", W, .03)
    atlas.sign(t, "v_schip", (x - .08, y, Z + 2.05), (0, 1, 0), w=3.9)
    atlas.sign(t, "v_dek", (x + .08, y, Z + 2.05), (0, -1, 0), h=2.2)


def icecart(t, x, y, rng):
    t.box(x - .6, x + .6, y - 1.1, y + 1.1, Z + .35, Z + 1.15, "gloss", "#ff8ab8", .08)
    t.box(x - .68, x + .68, y - 1.18, y + 1.18, Z + 1.15, Z + 1.22, "gloss", W, .03)
    for yy in (-.7, .7):
        for s in (-1, 1):
            t.cyl((x + s * .62, y + yy, Z + .36), (x + s * .70, y + yy, Z + .36), .36, "rubber", "#23282c", 20)
            t.cyl((x + s * .70, y + yy, Z + .36), (x + s * .715, y + yy, Z + .36), .24, "gloss", "#fdd02a", 16)
    t.put(parasol("#ff8ab8", "#f7f5ee", 1.7, 2.9), [(x, y, Z)])
    for k, c in enumerate(("#ffd9e6", "#fff3cf", "#7a4a2e", "#bfe8b0")):
        t.lathe([(0, 0), (.16, .0), (.17, .09), (.1, .17), (0, .19)], "gloss", c, 14, (x - .25, y - .75 + k * .5, Z + 1.22))
    cone(t, (x, y + .0, Z + 1.22), .7)
    atlas.sign(t, "s_ijs", (x - .61, y, Z + .75), (0, 1, 0), w=1.9)
    atlas.sign(t, "s_ijs", (x + .61, y, Z + .75), (0, -1, 0), w=1.9)


def luggage(t, x, y, rng):
    # the tug in front
    p = Part()
    p.box(-.55, .55, -.95, .95, .30, .78, "gloss", "#f58a1f", .08)
    p.box(-.55, .55, -.95, -.35, .78, .95, "gloss", "#f58a1f", .06)
    p.box(-.40, .40, .10, .62, .78, .90, "fabric", "#20282f", .04)
    p.box(-.40, .40, .55, .66, .85, 1.35, "fabric", "#20282f", .04)
    p.pipe([(0, -.35, .9), (0, -.12, 1.18)], .03, "paint", "#20282f", 8)
    p.lathe([(.17, -.015), (.20, 0), (.17, .015), (.14, 0), (.17, -.015)], "paint", "#20282f", 16, (0, -.10, 1.2))
    for s in (-1, 1):
        for yy in (-.62, .62):
            p.cyl((s * .48, yy, .27), (s * .62, yy, .27), .27, "rubber", "#23282c", 18)
            p.cyl((s * .62, yy, .27), (s * .63, yy, .27), .15, "gloss", W, 14)
        p.cyl((s * .38, -.95, .62), (s * .38, -.985, .62), .09, "lamp", rgb("#fff0c8"), 12)
    t.put(p, [(x, y - 4.6, Z)])
    cols = ("#e2262c", "#2a86d8", "#fdd02a", "#7a3fb4", "#35b6a4", "#f58a1f", "#ff8ab8", "#57b947", NAVYC)
    for k in range(3):
        c = y - 2.3 + k * 2.7
        t.box(x - .75, x + .75, c - 1.1, c + 1.1, Z + .40, Z + .48, "steel", WHITE, .02)
        t.cyl((x, c - 1.1, Z + .42), (x, c - 1.65, Z + .42), .03, "steel", WHITE, 6)
        for s in (-1, 1):
            for yy in (-.75, .75):
                t.cyl((x + s * .56, c + yy, Z + .2), (x + s * .68, c + yy, Z + .2), .2, "rubber", "#23282c", 16)
        t.pipe([(x - .72, c + 1.06, Z + .45), (x - .72, c + 1.06, Z + 1.3), (x + .72, c + 1.06, Z + 1.3), (x + .72, c + 1.06, Z + .45)], .025, "steel", WHITE, 8)
        for layer, zz in enumerate((Z + .48, Z + .48 + .36)):
            for sy in (-.72, .0, .66):
                for sx in (-.36, .36):
                    if layer and rng.random() < .35:
                        continue
                    w, l, h = rng.uniform(.28, .34), rng.uniform(.25, .31), rng.uniform(.26, .34)
                    cc = cols[int(rng.integers(0, len(cols)))]
                    a, b = x + sx, c + sy
                    t.box(a - w, a + w, b - l, b + l, zz + .005, zz + h, "gloss", cc, .05)
                    t.boxes([[a - w - .006, a + w + .006, b + e - .025, b + e + .025, zz + .002, zz + h + .006] for e in (-.13, .13)], "fabric", tone(cc, .55), 0)
                    t.pipe([(a - .09, b - l, zz + h * .62), (a - .09, b - l - .04, zz + h * .72), (a + .09, b - l - .04, zz + h * .72), (a + .09, b - l, zz + h * .62)], .013, "paint", "#20282f", 5)


FLAGS = [("#c8202c", "#f7f5ee", "#1f4fa0"), ("#2f87c4", "#f7f5ee", "#14457f"), ("#f58a1f", "#fdd02a", "#f58a1f"), ("#2e9d4e", "#f7f5ee", "#2e9d4e")]


def flags(t, rng):
    for k, (x, y) in enumerate(L.MASTS):
        h = 10.0
        t.lathe([(0, 0), (.22, 0), (.22, .05), (.09, .12), (.085, .9), (.05, h), (.0, h)], "gloss", W, 12, (x, y, Z))
        t.ball((x, y, Z + h + .06), .11, "steel", "#f2cf7a", 12, 8)
        u = np.linspace(0, 1, 16)
        ph = rng.uniform(0, 6)
        for j, c in enumerate(FLAGS[k % 4]):
            a, b = Z + h - .25 - j * .62, Z + h - .25 - (j + 1) * .62
            q = [[(x + .06 + v * 2.8, y + .20 * math.sin(v * 7 + ph) * v, zz - .16 * v) for v in u] for zz in (a, b)]
            t.sheet(q, "fabric", c, two=True)


def shelter(t, g, x, y, kind):
    c = "#2f9fd0" if kind == "bus" else "#fdc51c"
    t.plate(rrect(x - 4.7, x + 4.7, y - 1.5, y + 1.7, .5, 6), (), Z + 2.82, .18, "gloss", W)
    t.wall(rrect(x - 4.72, x + 4.72, y - 1.52, y + 1.72, .52, 6), Z + 2.69, Z + 2.77, "glow", rgb(tone(c, 1.2)[:3]))
    for xx in (-4.2, -1.4, 1.4, 4.2):
        t.cyl((x + xx, y - 1.2, Z), (x + xx, y - 1.2, Z + 2.66), .05, "gloss", c, 10)
    for xx in (-3.0, 0, 3.0):
        t.box(x + xx - .5, x + xx + .5, y + .2, y + .5, Z + 2.60, Z + 2.645, "lamp", "#fff2d8", 0)
    for a, b in ((-4.15, -1.45), (-1.35, 1.35), (1.45, 4.15)):
        g.sheet([[(x + a, y - 1.2, Z + .25), (x + b, y - 1.2, Z + .25)], [(x + a, y - 1.2, Z + 2.5), (x + b, y - 1.2, Z + 2.5)]], "glass", "#dcf2fa", flip=False)
    for xx in (-2.2, 2.2):
        t.put(bench(2.4), [(x + xx, y - .75, Z)], PI / 2)
    n = "s_bus" if kind == "bus" else "s_taxi"
    for s in (-1, 1):
        atlas.panel(t, n, (x, y + (1.78 if s > 0 else -1.58), Z + 3.35), (s, 0, 0), h=.8)
    t.box(x - 1.4, x + 1.4, y - 1.5, y + 1.7, Z + 2.8, Z + 2.9, "gloss", c, .02)


# ------------------------------------------------------------------ terminal
def terminal(parts):
    t, g = parts["Terminal"], parts["TerminalGlass"]
    rng = np.random.default_rng(72)
    ZC = 12.7                                                # underside of the roof slab structure at the glass
    top = L.terminal_top
    # roof: a wave with an overhang, white edge, wooden underside with lamps
    ya = np.linspace(Y0 - 3, Y1 + 3, 60)
    xa, xb = X0 - 4.5, X1 + 2
    th = .75
    for (za, flip, mat, col) in ((-th, True, "wood", "#f0c890"),):                # what lies on top is dak.py: the lagoon
        t.sheet([np.column_stack([np.full(60, x), ya, [top(v) + za - (.45 if za and x == xa else 0) * 0 for v in ya]]) for x in (xa, xb)], mat, col, flip=flip)
    for x, s in ((xa, -1), (xb, 1)):
        # 5 cm behind the blue edge of the lagoon (dak.py), that hides it everywhere but at the lift and the dragon
        t.sheet([np.column_stack([np.full(60, x - s * .05), ya, [top(v) - th for v in ya]]), np.column_stack([np.full(60, x - s * .05), ya, [top(v) for v in ya]])], "gloss", W, flip=s > 0)
        t.sheet([np.column_stack([np.full(60, x + s * .02), ya, [top(v) - .62 for v in ya]]), np.column_stack([np.full(60, x + s * .02), ya, [top(v) - .50 for v in ya]])], "glow", rgb("#7fdcff"), flip=s > 0)
    for y, s in ((Y0 - 3, -1), (Y1 + 3, 1)):
        t.wall(np.array([(xa, y - s * .05), (xb, y - s * .05)])[::-s], top(y) - th, top(y), "gloss", W, closed=False)
    for y in np.arange(Y0 - 2, Y1 + 3, 1.2):                 # ribs of wood under the overhang
        zz = top(y) - th
        t.box(xa + .3, X0 + .1, y - .06, y + .06, zz - .22, zz, "wood", "#e8bb80", .01)
    for y in np.arange(Y0 + .5, Y1, 6):
        zz = top(y) - th
        t.cyl((xa + 2.0, y, zz - .06), (xa + 2.0, y, zz - .01), .20, "lamp", rgb("#ffe9c4"), 16)
    # slender columns outside
    for y in np.arange(Y0 + 1, Y1, 12.2):
        zz = top(y) - th
        for d in (-1.6, 1.6):
            t.cyl((X0 - 2.9, y, Z), (X0 - 2.2, y + d, zz), .17, "gloss", W, 14, .13)
        t.lathe([(0, 0), (.42, 0), (.42, .12), (.24, .2)], "concrete", "#f2efe6", 18, (X0 - 2.9, y, Z))
    # west: real glass with a hall behind it; the north corner is the great aquarium (bak.py). South and east: windows with pictures
    D = 5.0                                                  # depth of the hall that he can look into
    xi, yi = X0 + D, Y0 + D
    cz = 9.0
    H0, H1 = L.HAL[2], L.HAL[3]                              # between these lies the big hall (koffer.py)
    t.plate(rect(X0, X0 + D, H0, Y1), (), Z + .02, 0, "stone", "#f7efe0")
    t.wall(np.array([(xi, Y1), (xi, H1), (X0, H1)]), Z, cz, "paint", "#fdf3df", closed=False)
    t.plate(rect(X0, xi, H1, Y1), (), cz + .3, .3, "paint", W)
    for k, y in enumerate(np.arange(yi + 4, Y1 - 3, 9.4)):
        if y < H1 + 3:
            continue
        uv = atlas.shop_uv(3)
        atlas.pictures(t, [(xi - .03, y, Z + 2.9)], (0, 1, 0), (0, 0, 1), 5.2, 5.2, uv, [rgb(WHITE)], "shop") if k % 2 == 0 else None
        if k % 2:
            n = ("v_poster0", "v_film", "v_poster1", "v_schip", "v_poster2")[(k // 2) % 5]
            atlas.panel(t, n, (xi - .06, y, Z + 3.0), (0, 1, 0), h=4.0 if "poster" in n else 2.6, mat="screen")
    for y in np.arange(Y0 + 4, Y1 - 2, 4.7):                 # rings of light, benches, plants, desks
        if y < H1 + 1.2:
            continue
        a = np.linspace(0, 2 * PI, 25)[:-1]
        t.pipe([(X0 + 2.6 + .9 * math.cos(v), y + .9 * math.sin(v), cz - 1.1) for v in a], .05, "lamp", rgb("#fff0d0"), 6, loop=True)
        t.cyl((X0 + 2.6, y, cz - .1), (X0 + 2.6, y, cz), .05, "steel", WHITE, 8)
    for k, y in enumerate(np.arange(Y0 + 8, Y1 - 3, 7.1)):
        if y < H1 + 1.8:
            continue
        if k % 3 == 0:
            t.put(tub(1.2, .7, True), [(X0 + 1.6, y, Z + .02)])
            t.put(palm(3.4, k % 3, 13, False, 1.5), [(X0 + 1.6, y, Z + .6)], k)
        elif k % 3 == 1:
            t.put(bench(2.2), [(X0 + 2.4, y, Z + .02)], PI)
        else:
            t.box(xi - 1.3, xi - .5, y - 1.5, y + 1.5, Z, Z + 1.05, "gloss", "#2f9fd0", .05)
            t.box(xi - 1.36, xi - .44, y - 1.56, y + 1.56, Z + 1.05, Z + 1.12, "wood", "#f0c890", .02)
            atlas.sign(t, "v_vertrek", (xi - .05, y, Z + 2.9), (0, 1, 0), w=3.4, mat="screen")
    # glass skin with slim white posts
    d0, d1 = L.HALDEUR
    glassfront(t, g, "y", X0, H0, d0 - .05, -1, cz)
    glassfront(t, g, "y", X0, d1 + .05, Y1, -1, cz)
    g.sheet([[(X0, d0, Z + 3.5), (X0, d1, Z + 3.5)], [(X0, d0, cz), (X0, d1, cz)]], "glass", "#d3ecf5", flip=False)
    t.box(X0 - .12, X0 + .12, d0, d1, Z + 3.44, Z + 3.58, "gloss", W, .015)
    # broad blue band with the name, above it a row of high windows up to the roof
    band = 12.7
    b = "#15508f"
    t.wall(np.array([(X0 - .12, Y0 - .12), (X1 + .12, Y0 - .12), (X1 + .12, Y1 + .12), (X0 - .12, Y1 + .12)]), cz - .25, band, "gloss", b, closed=False)
    p = Part()                                               # the front of it, with the hole of the tube of the suitcases
    p.plate(rect(-Y1 - .12, -Y0 + .12, cz - .25, band), [circle(-L.BUIS_Y, L.BUIS_Z, 1.62, 36)], 0, 0, "gloss", b, under=False)
    t.put(p, [(X0 - .12, 0, 0)], R=np.array([[0, 0, -1.], [-1., 0, 0], [0, 1., 0]]))
    t.plate(rect(X0 - .12, X0 + .2, Y0 - .12, Y1 + .12)[::-1], (), cz - .25, 0, "gloss", b, under=False)
    t.wall(np.array([(X0 - .15, Y1), (X0 - .15, Y0 - .15), (X1 + .15, Y0 - .15)]), cz - .18, cz - .06, "glow", rgb("#7fdcff"), closed=False)
    F_ = font()
    for p, r in (((X0 - .14, 14.0, 9.75), (0, 1, 0)), (((X0 + X1) / 2, Y0 - .14, 9.75), (-1, 0, 0))):
        write_on(t, "CRUISETERMINAL", p, r, (0, 0, 1), 3.0 if r[1] else 2.1, .22, "glowpaint", rgb("#ffffff", .9), F_, "CENTER", 1.06)
    for y in (-26.5, 54.5):
        atlas.sign(t, "p_kade", (X0 - .15, y, 10.75), (0, 1, 0), h=2.6)
    # high windows between the band and the roof
    for y in np.arange(Y0 + 1.5, Y1, 3.0):
        hh = top(y) - th - band - .12
        if hh > .6:
            atlas.window(t, (X0 + .02, y, band + hh / 2 + .05), (0, 1, 0), 2.8, hh, rng.integers(0, 4), True, rng, "hall")
            atlas.window(t, (X1 - .02, y, band + hh / 2 + .05), (0, -1, 0), 2.8, hh, rng.integers(0, 4), True, rng, "hall")
    t.wall(np.array([(X0 + .05, Y1 - .05), (X0 + .05, Y0 + .05), (X1 - .05, Y0 + .05), (X1 - .05, Y1 - .05)]), band - .1, 14.0, "paint", "#c9dbe6")
    # east and south
    t.wall(np.array([(X1, Y0), (X1, Y1), (X0, Y1)]), Z, cz, "plate", W, closed=False)
    for y in np.arange(Y0 + 3, Y1 - 1, 4.2):
        atlas.window(t, (X1 + .03, y, Z + 2.9), (0, -1, 0), 3.6, 4.4, rng.integers(0, 4), True, rng, "hall")
        t.boxes([[X1, X1 + .1, y + e - .05, y + e + .05, Z + .6, Z + 5.2] for e in (-1.86, 1.86)] + [[X1, X1 + .1, y - 1.9, y + 1.9, Z + e, Z + e + .09] for e in (.6, 5.1)], "paint", W, .01)
    for x in np.arange(X0 + 3, X1 - 1, 4.2):
        atlas.window(t, (x, Y1 + .03, Z + 2.9), (1, 0, 0), 3.6, 4.4, rng.integers(0, 4), True, rng, "hall")
        t.boxes([[x + e - .05, x + e + .05, Y1, Y1 + .1, Z + .6, Z + 5.2] for e in (-1.86, 1.86)] + [[x - 1.9, x + 1.9, Y1, Y1 + .1, Z + e, Z + e + .09] for e in (.6, 5.1)], "paint", W, .01)
    t.box(X0 - .1, X1 + .1, Y0 - .1, Y1 + .1, Z, Z + .06, "concrete", "#d9d4c8", .02)
    # the way in, shut today: a portal with the sliding doors in it
    for y in (14.0,):
        t.box(X0 - 2.0, X0 + .3, y - 4.3, y - 3.9, Z, Z + 4.2, "gloss", "#fdc51c", .05)
        t.box(X0 - 2.0, X0 + .3, y + 3.9, y + 4.3, Z, Z + 4.2, "gloss", "#fdc51c", .05)
        t.box(X0 - 2.0, X0 + .3, y - 4.3, y + 4.3, Z + 3.8, Z + 4.25, "gloss", "#fdc51c", .05)
        t.box(X0 - 1.6, X0 - .2, y - 3.6, y + 3.6, Z + 3.74, Z + 3.80, "lamp", "#fff2d8", 0)
        atlas.panel(t, "v_vertrek", (X0 - 2.04, y, Z + 4.9), (0, 1, 0), w=3.6, mat="screen")


def glassfront(t, g, axis, at, a, b, s, cz):
    """Posts every 2.35 m, two rails, panes between them."""
    n = int(round((b - a) / 2.35))
    v = np.linspace(a, b, n + 1)
    P = (lambda u, z: (at, u, z)) if axis == "y" else (lambda u, z: (u, at, z))
    def bar(u0, u1, z0, z1, d=.09):
        (x0, y0, _), (x1, y1, _) = P(u0, 0), P(u1, 0)
        if axis == "y":
            t.box(at - d, at + d, min(y0, y1), max(y0, y1), z0, z1, "gloss", W, .015)
        else:
            t.box(min(x0, x1), max(x0, x1), at - d, at + d, z0, z1, "gloss", W, .015)
    for u in v:
        bar(u - .045, u + .045, Z, cz, .14)
    for z in (Z + .05, Z + 2.9, cz - .1):
        bar(a, b, z - .05, z + .05)
    g.sheet([[P(a, Z), P(b, Z)], [P(a, cz), P(b, cz)]], "glass", "#d3ecf5", flip=False)


# ------------------------------------------------------------------- gangway
def gangway(parts):
    t, g = parts["Gangway"], parts["GangwayGlass"]
    x, (y0, y1), hw = L.GANG_X, L.GANG_Y, L.GANG_HALF
    z0, z1 = Z, L.Z_PROM
    zr = lambda y: z0 + (z1 - z0) * (y0 - y) / (y0 - y1)
    # deck of the ramp, its sides and the belly
    e = hw + .12
    q = lambda xx, dz, a=y0, b=y1: [(xx, a, zr(a) + dz), (xx, b, zr(b) + dz)]
    t.sheet([q(x - hw, .0), q(x + hw, .0)], "rubber", "#3f7fb0", flip=True)
    for k in np.arange(y0 - .5, y1, -.5):                    # ribs against slipping
        t.sheet([[(x - hw + .25, k, zr(k) + .012), (x - hw + .25, k - .05, zr(k - .05) + .012)], [(x + hw - .25, k, zr(k) + .012), (x + hw - .25, k - .05, zr(k - .05) + .012)]], "paint", "#dfe9ee", flip=True)
    for s in (-1, 1):
        t.sheet([q(x + s * (hw - .02), .006), q(x + s * (hw - .16), .006)], "glow", rgb("#ffe0a0"), flip=s < 0)
        pts = np.array([(x + s * hw, y0, zr(y0)), (x + s * hw, y1, zr(y1))])
        t.sweep(pts, rrect(-.12, .12, -.55, .32, .03, 2), "gloss", W, up=(0, 0, 1))
    t.sheet([q(x - e, -.5), q(x + e, -.5)], "paint", "#c9d3d8", flip=False)
    # arches, glass at both sides and a white roof that is curved
    ya = np.arange(y0 - .3, y1 - .1, -2.5)
    hh = 3.1
    arc = np.array([(-hw - .05, .2), (-hw - .05, hh - .7), (-hw + .12, hh - .28), (-hw + .55, hh + .02), (0, hh + .16), (hw - .55, hh + .02), (hw - .12, hh - .28), (hw + .05, hh - .7), (hw + .05, .2)])
    for k, y in enumerate(ya):
        z = zr(y)
        t.pipe([(x + a, y, z + b) for a, b in arc], .075, "gloss", "#fdc51c" if k == 0 else W, 10)
        if k:
            t.pipe([(x + a * .94, y, z + b - .10) for a, b in arc[2:7]], .025, "lamp", rgb("#fff0d0"), 6)
    ends = [(y, zr(y)) for y in (y0 - .1, y1)]
    roof = [(a * 1.04, b + .05) for a, b in arc[1:-1]]
    t.sheet([[(x + a, y, z + b) for y, z in ends] for a, b in roof], "paint", W, flip=True, two=False)
    t.sheet([[(x + a * .99, y, z + b - .03) for y, z in ends] for a, b in roof], "paint", "#eaf3f7", flip=False)
    for s in (-1, 1):
        g.sheet([[(x + s * (hw + .05), y, z + .3) for y, z in ends], [(x + s * (hw + .05), y, z + hh - .72) for y, z in ends]], "glass", "#dcf2fa", flip=s < 0)
        t.pipe([(x + s * (hw - .12), y, z + 1.0) for y, z in ends], .03, "steel", WHITE, 8)
    # legs
    for y in (2.2, -5.4):
        z = zr(y) - .5
        for s in (-1, 1):
            t.cyl((x + s * 1.9, y, Z), (x + s * 1.5, y, z), .14, "gloss", W, 12)
        t.box(x - 2.2, x + 2.2, y - .3, y + .3, Z, Z + .25, "concrete", "#e6e2d8", .04)
        t.box(x - 1.8, x + 1.8, y - .14, y + .14, z - .25, z + .02, "gloss", W, .03)
    # the name above the entrance and a mat of lights
    atlas.panel(t, "s_aan", (x, y0 + .12, z0 + 3.95), (1, 0, 0), w=4.2)
    for s in (-1, 1):
        t.cyl((x + s * 2.05, y0 + .05, Z), (x + s * 2.05, y0 + .05, Z + 4.3), .09, "gloss", "#fdc51c", 12)
    # landing in front of the door
    a, b, c, d = L.LAND
    zl, zt = L.Z_PROM, 12.9
    t.plate(rect(a, b, c, d), (), zl, .5, "rubber", "#3f7fb0")
    t.box(b - .06, b + .12, c - .1, d + .1, zl - .52, zl + .12, "gloss", W, .03)
    for yy in (c - .05, d + .05):
        t.box(a, b, yy - .08, yy + .08, zl - .52, zl + (.12 if yy < -20 else .0), "gloss", W, .03)
    t.plate(rrect(a, b + .3, c - .3, d + .3, .05, 2), (), 13.2, .28, "gloss", W)
    for yy in np.arange(c + 1.6, d, 2.9):
        t.box(a + .6, b - .4, yy - .06, yy + .06, 12.87, 12.925, "lamp", "#fff0d0", 0)
    t.wall(np.array([(a, c - .32), (b + .32, c - .32), (b + .32, d + .32), (a, d + .32)]), 12.98, 13.1, "glow", rgb("#7fdcff"), closed=False)
    for xx, yy in [(a + .25, c), (28.4, c), (32.5, c), (b, c), (b, -20.7), (b, -16.8), (b, d), (a + .25, d), (28.2, d), (x - hw - .05, d)]:
        t.box(xx - .06, xx + .06, yy - .06, yy + .06, zl, 12.93, "gloss", W, .015)
    for p0, p1 in (((a + .25, c), (b, c)), ((b, c), (b, L.BUIS_Y - 1.5)), ((b, L.BUIS_Y + 1.5), (b, d)), ((x - hw - .05, d), (a + .25, d)), ((b, d), (x + hw + .05, d))):
        g.sheet([[(*p0, zl + .1), (*p1, zl + .1)], [(*p0, 12.9), (*p1, 12.9)]], "glass", "#dcf2fa", flip=True)
        t.pipe([(*p0, zl + 1.05), (*p1, zl + 1.05)], .03, "steel", WHITE, 8)
    for xx, yy in ((29.6, -23.4), (29.6, -14.4), (35.6, -23.4), (35.6, -14.4)):
        t.lathe([(0, 0), (.55, 0), (.55, .25), (.33, .4), (.27, 5.2), (.42, 5.45)], "gloss", W, 18, (xx, yy, Z))
        t.lathe([(.34, .42), (.34, .50)], "glow", rgb("#7fdcff"), 18, (xx, yy, Z))
    # the way on: arrows on the floor, welcome above the door
    floor_arrow(t, x, -15.6, zl + .006, -PI / 2, 1.7)
    floor_arrow(t, 30.2, -19.0, zl + .006, PI, 2.2)
    for s in (-1, 1):
        k = Part()
        k.put(tub(.9, .65, True), [(0, 0, 0)])
        t.put(k, [(25.4, -19 + s * 4.4, zl)])
        t.put(palm(1.9, 1, 12, False, 1.1), [(25.4, -19 + s * 4.4, zl + .5)], s)


DONE = {"quayrail", "toe", "quay", "terminal", "terminalroof", "gangglass", "landing", "gangroof", "column", "bollard", "planter", "bench", "shelter", "cart", "mast"}


def make(parts, origins):
    ground(parts)
    things(parts)
    terminal(parts)
    gangway(parts)
