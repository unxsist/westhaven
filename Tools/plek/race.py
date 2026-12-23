"""The two race circuits: stands full of seats, pit boxes he can drive into, the tower of the race control, the start gantry, the big
screen and the podium. Pieces that the game puts side by side (IslandPlekRace.inl): x along a front, the front looks along -y, z above
the ground."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *
from kasteel import rond
from stadion import SEAT, spant, upright_x
RED, BLUE, YELLOW, GREEN, NAVY, WHITE_ = "#d8241c", "#1f63d8", "#f5b81a", "#1f9d4d", "#17255a", "#fbfaf5"
TINTS = dict(Rood=RED, Blauw=BLUE, Geel=YELLOW, Groen=GREEN)
STANDS = dict(Rood=14, Blauw=12, Geel=10, Groen=14)         # rows; the game knows them too (kRaceStands)
DEEP, RISE, FIRST, LOW = .95, .62, 1.4, .95
rng = np.random.default_rng(33)


def vlaggetjes(p, a, b, n, z=.5):
    """A line of little pennants from a to b."""
    a, b = np.array(a, float), np.array(b, float)
    t = np.linspace(0, 1, n * 2 + 1)[:, None]
    P = a + (b - a) * t
    P[:, 2] -= .5 * np.sin(PI * t[:, 0])
    p.pipe(P, .015, "fabric", WHITE, 4)
    cols = (RED, YELLOW, BLUE, "#ffffff", GREEN)
    for i in range(n):
        u, v, w = P[2 * i], P[2 * i + 2], P[2 * i + 1] - [0, 0, z]
        V = np.array([u, v, w])
        n_ = unit(np.cross(v - u, w - u))
        for T, m in (((0, 1, 2), n_), ((0, 2, 1), -n_)):
            p.add("fabric", V + m * .004, [T], np.tile(m, (1, 3, 1)), None, rgb(cols[i % 5]))
    return p


def vak(name):
    """Ten metres of a stand: rows of bucket seats in one colour with white, a roof on white trusses."""
    p, w, n, tint = Part(), 10., STANDS[name], TINTS[name]
    y = FIRST + np.arange(n) * DEEP
    z = LOW + np.arange(n) * RISE
    x0 = -w / 2 + 1.62
    p.boxes(np.column_stack([np.full(n, -w / 2), np.full(n, w / 2), y, y + DEEP + .06, z - RISE - .25, z]), "concrete", "#c3c5c3", 0)
    p.boxes(np.column_stack([np.full(n, x0 - .35), np.full(n, w / 2), y - .02, y + .04, z - .06, z + .005]), "paint", "#ffffff", 0)
    p.boxes(np.column_stack([np.full(n, -w / 2 + .08), np.full(n, x0 - .42), y - DEEP * .5, y + .02, z - RISE - .1, z - RISE * .5]), "concrete", "#d2d4d2", 0)
    p.boxes(np.r_[np.column_stack([np.full(n, -w / 2 + .08), np.full(n, x0 - .42), y - .03, y + .05, z - .05, z + .006]),
                  np.column_stack([np.full(n, -w / 2 + .08), np.full(n, x0 - .42), y - DEEP * .5 - .03, y - DEEP * .5 + .05, z - RISE * .5 - .05, z - RISE * .5 + .006])], "paint", "#f2c21a", 0)
    X, J = np.meshgrid(x0 + np.arange(13) * .63, np.arange(n), indexing="ij")
    X, J = X.ravel(), J.ravel()
    # a big chequered band through the coloured seats
    chk = ((J // 2 + (X * 1.6).astype(int) // 2) % 2 == 0) & (J >= n - 6) & (J < n - 2)
    lite = (J == 0) | chk
    c = np.where(lite[:, None], rgb("#ffffff")[None, :3], rgb(tint)[None, :3])
    p.put(SEAT, np.column_stack([X, y[J] + .42, z[J]]), tint={"gloss": c})
    # the front: pictures, and a rail
    p.box(-w / 2, w / 2, 0, .30, 0, 1.55, "concrete", "#e9e7df", .03)
    p.box(-w / 2, w / 2, -.08, .0, .06, 1.38, "paint", NAVY, .02)
    for i in range(3):
        p.quad((-w / 2 + (i + .5) * w / 3, -.10, .72), -RIGHT, UP, w / 3 - .10, 1.16, "bord")
    p.box(-w / 2, w / 2, -.12, .34, 1.50, 1.58, "paint", tint, .02)
    for h in (1.95, 2.3):
        p.cyl((-w / 2, .16, h), (w / 2, .16, h), .032, "paint", WHITE_, 7)
    for x in np.arange(-w / 2 + .5, w / 2, 1.5):
        p.cyl((x, .16, 1.55), (x, .16, 2.3), .028, "paint", WHITE_, 6)
    p.box(-w / 2, w / 2, .3, FIRST + .02, 0, LOW - RISE, "concrete", "#b4b6b4", 0)
    # behind: a wall with a coloured band and windows
    back = FIRST + n * DEEP
    top = LOW + n * RISE
    p.box(-w / 2, w / 2, back, back + .22, 0, top + 1.2, "paint", WHITE_, 0).box(-w / 2, w / 2, back + .2, back + .30, top - 1.4, top - .2, "paint", tint, 0)
    p.box(-w / 2, w / 2, back + .2, back + .26, 0, .5, "stone", "#7d8385", 0)
    for x in (-3.3, 0, 3.3):
        p.box(x - 1.2, x + 1.2, back + .18, back + .27, 1.2, 2.5, "glowpaint", rgb("#ffe2a8", .7), .02).box(x - 1.32, x + 1.32, back + .18, back + .25, 1.08, 2.62, "paint", NAVY, .02)
    # the roof: a white wing with an edge in the colour, lamps under it
    f, b = -1.2, back + .6
    zf, zb = top + 5.2, top + 3.3
    Z = lambda q: zf + (zb - zf) * ((q - f) / (b - f)) - .0
    ys = np.linspace(f, b, 13)
    zs = np.array([Z(q) + .55 * math.sin(PI * (q - f) / (b - f)) for q in ys])
    up = np.column_stack([ys, zs])
    prof = np.vstack([up, up[::-1] - [0, .20]])
    for k in range(2):
        a, e = -w / 2 + k * w / 2, -w / 2 + (k + 1) * w / 2
        V, T, N_ = [], [], len(up)
        col = WHITE_ if k == 0 else tint
        G = np.array([[(x, q[0], q[1]) for q in up] for x in (a, e)])
        p.sheet(G, "paint", col, None, True)
        p.sheet(G - [0, 0, .20], "paint", "#f0f1ef", None, True, flip=True)
    p.box(-w / 2, w / 2, f - .10, f + .10, zf - .45, zf + .22, "paint", tint, .05).box(-w / 2, w / 2, f - .13, f - .09, zf - .30, zf - .20, "glow", "#fff4d8", 0)
    p.box(-w / 2, w / 2, b - .05, b + .05, zb - .3, zb + .1, "paint", tint, .02)
    spant(p, -w / 2 + .1, f + .1, back - .1, zf, zb + .2, 0, .11)
    for x in (-2.5, 2.5):
        p.box(x - .7, x + .7, f + 3.4, f + 3.7, Z(f + 3.4) + .12, Z(f + 3.4) + .22, "glow", "#fff4d8", 0)
    vlaggetjes(p, (-w / 2, f - .16, zf - .42), (w / 2, f - .16, zf - .42), 16, .42)
    return p


def zij(name):
    """The side of a stand."""
    p, n, tint = Part(), STANDS[name], TINTS[name]
    back, top = FIRST + n * DEEP, LOW + n * RISE
    upright_x(p, [(0, 0), (back + .2, 0), (back + .2, top + 1.2), (back - 1.2, top + 1.2), (.3, 1.9), (0, 1.9)], 0, .26, "paint", WHITE_)
    upright_x(p, [(0, 1.0), (back + .2, 1.0), (back + .2, 2.2), (0, 2.2)], -.02, .30, "paint", tint)
    m = 9
    for i in range(m):
        for k in range(2):
            if (i + k) % 2 == 0:
                upright_x(p, [(i * back / m, 0 + k * .5), ((i + 1) * back / m, 0 + k * .5), ((i + 1) * back / m, .5 + k * .5), (i * back / m, .5 + k * .5)], -.03, .32, "paint", "#1d2025")
    # a tall flag at the front corner
    p.cyl((.13, -.6, 0), (.13, -.6, 9.5), .06, "steel", "#dfe3e6", 10).ball((.13, -.6, 9.6), .12, "goud", WHITE, 10, 7)
    return p


def bay(tint):
    """A pit box of 10.67 m: open in front, so he can drive in; tools, tyres and a screen inside; a lounge of glass above it.
    y 0 is the front, the box goes back to y 9."""
    p, w = Part(), 32 / 3.
    h, H = 4.4, 8.4
    a = w / 2
    ink = "#23262b"
    p.box(-a, a, -1.6, 9, -.02, .035, "paint", "#8b9298", 0)
    # before the door a plate of light concrete with an arrow: here he may drive in
    p.box(-a + .5, a - .5, -7.4, -1.55, -.12, .058, "concrete", "#c9c5ba", 0)
    for s in (-1, 1):
        p.box(min(s * (a - .72), s * (a - .98)), max(s * (a - .72), s * (a - .98)), -7.2, -1.7, .05, .068, "paint", tint, 0)
    p.box(-.38, .38, -6.4, -4.3, .05, .070, "paint", "#f5c21a", 0)
    p.add("paint", [(-1.25, -4.3, .070), (1.25, -4.3, .070), (0, -2.5, .070)], [(0, 1, 2)], [[(0, 0, 1)] * 3], None, rgb("#f5c21a"))
    # chequers on the floor in front of the door, and lines to park between
    for i in range(16):
        for k in range(2):
            if (i + k) % 2 == 0:
                p.box(-4.4 + i * .55, -4.4 + (i + 1) * .55, .2 + k * .5, .7 + k * .5, .03, .045, "paint", WHITE_, 0)
    for s in (-1, 1):
        p.box(s * 2.0 - .07, s * 2.0 + .07, 1.6, 7.6, .03, .045, "paint", "#f5c21a", 0)
    p.box(-2.0, 2.0, 7.5, 7.64, .03, .045, "paint", "#f5c21a", 0)
    # walls: the partition is shared, half here and half next door
    for s in (-1, 1):
        p.box(min(s * a, s * (a - .16)), max(s * a, s * (a - .16)), 0, 9, 0, h, "paint", WHITE_, 0)
        p.box(min(s * (a - .15), s * (a - .19)), max(s * (a - .15), s * (a - .19)), .3, 8.8, .5, 1.3, "paint", tint, 0)
    p.box(-a, a, 8.8, 9.0, 0, h, "paint", WHITE_, 0).box(-a, a, 8.76, 8.82, .5, 1.3, "paint", tint, 0)
    p.box(-a, a, 0, 9, h - .1, h, "paint", "#eceeec", 0)
    for x in (-2.6, 0, 2.6):
        p.box(x - .12, x + .12, 1.0, 8.0, h - .16, h - .09, "glow", "#f4fbff", 0)
    # the frame of the door
    for s in (-1, 1):
        p.box(min(s * a, s * (a - .86)), max(s * a, s * (a - .86)), -.22, .3, 0, h, "paint", tint, .06)
        p.box(min(s * (a - .86), s * (a - .92)), max(s * (a - .86), s * (a - .92)), -.24, -.2, .3, h - .5, "glow", "#ffffff", 0)
    p.box(-a, a, -.24, .3, h - .55, h + .35, "paint", tint, .06)
    p.box(-.95, .95, -1.68, -1.5, h + .02, h + 1.46, "paint", WHITE_, .08)
    # a rolled-up door
    p.cyl((-a + .9, .55, h - .45), (a - .9, .55, h - .45), .28, "steel", "#c7cdd1", 14)
    # inside: a bench with drawers, tools on a board, tyres, a jack, a screen, a cooler
    p.box(-4.6, -1.2, 8.0, 8.7, 0, .95, "gloss", "#d8241c", .04).box(-4.65, -1.15, 7.94, 8.74, .95, 1.03, "steel", "#cfd4d8", .02)
    for i in range(4):
        for k in range(3):
            p.box(-4.5 + i * .83, -3.8 + i * .83, 7.97, 8.02, .14 + k * .27, .37 + k * .27, "gloss", "#ee3a30", .015).box(-4.3 + i * .83, -4.0 + i * .83, 7.94, 7.98, .27 + k * .27, .30 + k * .27, "steel", WHITE, 0)
    p.box(-4.6, -1.2, 8.72, 8.78, 1.3, 2.7, "paint", ink, .02)
    for i in range(9):
        x = -4.35 + i * .36
        p.box(x - .03, x + .03, 8.66, 8.72, 1.5, 1.9 + .1 * (i % 3), "steel", "#dfe4e8", .01).ball((x, 8.69, 2.02 + .1 * (i % 3)), .075, "steel", "#dfe4e8", 8, 6).box(x - .045, x + .045, 8.65, 8.73, 1.42, 1.62, "gloss", (RED, YELLOW, BLUE)[i % 3], .01)
    p.box(1.0, 4.5, 8.66, 8.76, 1.5, 3.4, "gloss", ink, .04).quad((2.75, 8.64, 2.45), -RIGHT, UP, 3.3, 1.72, "bord")
    tyre = Part()
    tyre.lathe([(.18, .02), (.30, .0), (.33, .03), (.34, .15), (.33, .27), (.30, .30), (.18, .28)], "rubber", "#17191c", 22)
    tyre.lathe([(.01, .22), (.15, .22), (.185, .26), (.19, .05)], "steel", "#d6dadd", 18)
    for s, m in ((1, 5), (1, 5), (-1, 0)):
        pass
    for j, y in enumerate((3.4, 4.3, 5.2, 6.1)):
        for k in range(4 if j % 2 else 3):
            q = Part()
            p.put(tyre, [(a - .75, y, .03 + k * .31)], 0)
            p.lathe_at = None
        q = Part().lathe([(.335, .11), (.347, .13), (.347, .17), (.335, .19)], "paint", (RED, YELLOW, "#ffffff", GREEN)[j], 22)
        for k in range(4 if j % 2 else 3):
            p.put(q, [(a - .75, y, .03 + k * .31)], 0)
    p.box(-a + .4, -a + 1.2, 3.2, 4.4, .12, 1.15, "gloss", tint, .06).box(-a + .42, -a + 1.18, 3.24, 4.36, 1.15, 1.2, "steel", "#cfd4d8", .01)
    for y in (3.4, 4.2):
        for x in (-a + .55, -a + 1.05):
            p.cyl((x - .05, y, .08), (x + .05, y, .08), .08, "rubber", ink, 10)
    p.cyl((-a + .55, 5.4, 0), (-a + .55, 5.4, .95), .20, "gloss", "#2f7dff", 14).cyl((-a + .55, 6.1, 0), (-a + .55, 6.1, .95), .20, "gloss", "#2f7dff", 14).ball((-a + .55, 5.4, .95), .2, "gloss", "#2f7dff", 12, 8).ball((-a + .55, 6.1, .95), .2, "gloss", "#2f7dff", 12, 8)
    # hoses that hang from the ceiling
    for s in (-1, 1):
        y = np.linspace(0, 1, 13)
        p.pipe([(s * (1.7 + .5 * math.sin(t * PI)), 2.4 + 1.2 * t, h - .2 - 1.6 * math.sin(t * PI * .55)) for t in y], .035, "rubber", (RED, BLUE)[s > 0], 7)
    # above: a lounge of glass with a balcony
    p.box(-a, a, -1.5, 9, h, h + .32, "paint", WHITE_, .03).box(-a, a, -1.56, -1.46, h - .04, h + .36, "paint", tint, .03)
    p.box(-a, a, .9, 1.02, h + .32, H, "darkglass", "#5f98b4", 0)
    for x in np.linspace(-a, a, 7):
        p.box(x - .05, x + .05, .84, 1.06, h + .32, H, "paint", WHITE_, 0)
    p.box(-a, a, .84, 1.06, h + 1.3, h + 1.36, "paint", WHITE_, 0)
    p.box(-a, a, 8.8, 9.0, h + .32, H, "paint", WHITE_, 0)
    for z in (h + .75, h + 1.05, h + 1.35):
        p.cyl((-a, -1.4, z), (a, -1.4, z), .03 if z < h + 1.3 else .045, "steel", "#e4e8ea", 8)
    for x in np.arange(-a + .3, a, 1.26):
        p.cyl((x, -1.4, h + .3), (x, -1.4, h + 1.35), .028, "steel", "#e4e8ea", 6)
    # the roof
    p.box(-a, a, -2.0, 9.3, H, H + .3, "paint", WHITE_, .04).box(-a, a, -2.12, -1.96, H - .1, H + .5, "paint", tint, .04).box(-a, a, -2.15, -2.11, H + .14, H + .24, "glow", "#ffffff", 0)
    p.box(-2.4, 2.4, 3.4, 5.4, H + .3, H + 1.1, "steel", "#cfd4d8", .05)
    for x in (-1.2, 1.2):
        p.cyl((x, 4.4, H + 1.1), (x, 4.4, H + 1.2), .8, "paint", ink, 24)
    return p


def rug(w=32 / 3., deep=7.0):
    """The rear half of the big pit building, on the side of the yard: doors and windows, stairs of light."""
    p = Part()
    a, H = w / 2, 8.4
    p.box(-a, a, 0, deep - .1, 0, H, "paint", WHITE_, 0).box(-a, a, -.3, deep + .5, H, H + .3, "paint", WHITE_, .04).box(-a, a, deep + .44, deep + .56, H - .1, H + .45, "paint", RED, .03)
    p.box(-a, a, deep - .12, deep - .04, 0, .6, "stone", "#7d8385", 0).box(-a, a, deep - .12, deep - .02, 4.3, 4.75, "paint", NAVY, 0)
    q = Part()
    for x in (-3.4, 0, 3.4):
        q.box(x - 1.35, x + 1.35, deep - .12, deep - .02, 5.4, 7.6, "paint", NAVY, .03).box(x - 1.2, x + 1.2, deep - .1, deep + .0, 5.55, 7.45, "glowpaint", rgb("#ffe2a8", .6), .01).box(x - .04, x + .04, deep - .06, deep + .03, 5.5, 7.5, "paint", NAVY, 0)
    q.box(-1.3, 1.3, deep - .12, deep, 0, 3.0, "paint", BLUE, .04).box(-1.05, 1.05, deep - .1, deep + .04, .1, 2.8, "darkglass", "#6fa9c4", .02)
    q.box(-1.9, 1.9, deep - .1, deep + 1.3, 3.15, 3.32, "paint", RED, .04)
    for x in (-3.6, 3.6):
        q.box(x - 1.15, x + 1.15, deep - .12, deep - .02, 1.2, 3.0, "paint", NAVY, .03).box(x - 1.0, x + 1.0, deep - .1, deep + .0, 1.35, 2.85, "glowpaint", rgb("#ffe2a8", .6), .01)
    p.merge(q)
    return p


def eind(deep):
    """The end wall of the pits."""
    p = Part()
    upright_x(p, [(0, 0), (deep, 0), (deep, 8.4), (0, 8.4)], 0, .2, "paint", WHITE_)
    for i in range(int(deep / .8)):
        for k in range(3):
            if (i + k) % 2 == 0:
                p.box(-.02, .22, i * .8, (i + 1) * .8, 4.6 + k * .8, 5.4 + k * .8, "paint", "#1d2025", 0)
    p.box(-.03, .23, 0, deep, 4.2, 4.6, "paint", RED, 0).box(-.03, .23, 0, deep, 7.0, 7.4, "paint", RED, 0)
    return p


def toren():
    """Race control: a white shaft with a chequered belt, a room of glass all round, a clock and flags. 11 metres square at its foot."""
    p = Part()
    s = 5.2
    a = np.linspace(0, 2 * PI, 41)[:-1]
    sq = lambda k, r=.34: np.column_stack([np.sign(np.cos(a)) * np.abs(np.cos(a)) ** r * k, np.sign(np.sin(a)) * np.abs(np.sin(a)) ** r * k])
    p.plate(sq(s + .3), (), .6, .7, "stone", "#8b9092").plate(sq(s), (), 13, 12.6, "paint", WHITE_)
    for z, h, c in ((3.9, .5, RED), (12.2, .8, RED)):
        p.plate(sq(s + .06), (), z + h, h, "paint", c)
    n = 14
    for f in range(4):
        q = Part()
        for i in range(n):
            for k in range(3):
                if (i + k) % 2 == 0:
                    q.box(-s + .35 + i * (2 * s - .7) / n, -s + .35 + (i + 1) * (2 * s - .7) / n, -s - .05, -s + .1, 9.4 + k * .72, 10.12 + k * .72, "paint", "#1d2025", 0)
        for x in (-2.4, 0, 2.4):
            q.box(x - .75, x + .75, -s - .06, -s + .1, 5.6, 8.2, "paint", NAVY, .03).box(x - .6, x + .6, -s - .09, -s + .1, 5.75, 8.05, "glowpaint", rgb("#ffe2a8", .6), .02)
        if f == 0:
            q.box(-1.3, 1.3, -s - .1, -s + .1, .6, 3.4, "paint", NAVY, .03).box(-1.1, 1.1, -s - .13, -s + .1, .6, 3.2, "darkglass", "#6fa9c4", .02).box(-1.9, 1.9, -s - 1.4, -s, 3.5, 3.7, "paint", RED, .05)
        p.put(q, [(0, 0, 0)], f * PI / 2)
    p.plate(sq(s + 1.5), (), 13.5, .5, "paint", WHITE_)
    # glass that leans out
    lo, hi = sq(s + .95), sq(s + 1.75)
    ring = lambda P, z: np.column_stack([P, np.full(len(P), z)])
    p.sheet(np.array([np.vstack([ring(lo, 13.5), ring(lo, 13.5)[:1]]), np.vstack([ring(hi, 16.6), ring(hi, 16.6)[:1]])]), "darkglass", "#6fb2cf", None, False, flip=True)
    for i in range(0, 40, 2):
        p.cyl((*lo[i], 13.5), (*hi[i], 16.6), .06, "paint", WHITE_, 6)
    p.plate(sq(s + 2.3), (), 17.3, .7, "paint", RED).plate(sq(s + 1.9), (), 17.6, .3, "paint", WHITE_)
    p.plate(sq(s + .9), (), 13.55, .1, "paint", "#5a6066")
    for z in (14.0, 14.35):
        pass
    p.cyl((0, 0, 17.6), (0, 0, 25), .15, "steel", "#e4e8ea", 12).ball((0, 0, 25.1), .3, "goud", WHITE, 14, 9)
    for k, c in enumerate(("#ffffff", "#ffffff", "#ffffff")):
        t = k * 2 * PI / 3 + .4
        x, y = 4.2 * math.cos(t), 4.2 * math.sin(t)
        p.cyl((x, y, 17.6), (x, y, 22.6), .07, "steel", "#e4e8ea", 8)
        for i in range(8):
            for j in range(5):
                u0, u1 = i * .34, (i + 1) * .34
                off = lambda u: .16 * math.sin(u * 2.6 + k)
                V = [(x + .07 + u0, y + off(u0), 22.4 - j * .34), (x + .07 + u1, y + off(u1), 22.4 - j * .34), (x + .07 + u1, y + off(u1), 22.06 - j * .34), (x + .07 + u0, y + off(u0), 22.06 - j * .34)]
                p.add("fabric", V, [(0, 1, 2), (0, 2, 3), (0, 2, 1), (0, 3, 2)], None, None, rgb("#17191c" if (i + j) % 2 else "#ffffff"))
    # a clock on the front
    q = Part()
    q.lathe([(1.05, 0), (1.05, .12), (.95, .16), (.01, .16)], "glowpaint", rgb("#ffffff", .6), 32)
    for k in range(12):
        t = k * PI / 6
        q.box(-.04, .04, .70, .88, .16, .18, "paint", "#1d2025", 0) if k == 0 else q.put(Part().box(-.04, .04, .70, .88, .16, .18, "paint", "#1d2025", 0), [(0, 0, 0)], t)
    q.box(-.05, .05, -.05, .55, .17, .20, "paint", RED, 0).box(-.05, .75, -.04, .04, .17, .20, "paint", "#1d2025", 0)
    A = np.array([[1, 0, 0], [0, 0, -1], [0, 1, 0]], float)
    for m, l in q.mats.items():
        for c in l:
            p.add(m, c[0] @ A.T + [0, -s - .55, 11.0], c[1], c[2] @ A.T, c[3], c[4])
    return p


def poort():
    """The start gantry over the road (x across it, the legs at 10.1 m either way). -y is where the racers wait: START; behind it FINISH."""
    p = Part()
    e = 10.1
    for s in (-1, 1):
        p.box(s * e - .8, s * e + .8, -.8, .8, 0, .7, "concrete", "#d5d2c8", .08)
        for x in (-.42, .42):
            for y in (-.42, .42):
                p.cyl((s * e + x, y, .6), (s * e + x, y, 9.4), .09, "paint", RED, 10)
        for i in range(8):
            z0, z1 = .8 + i * 1.07, .8 + (i + 1) * 1.07
            for a_, b_ in (((-.42, -.42), (.42, -.42)), ((.42, -.42), (.42, .42)), ((.42, .42), (-.42, .42)), ((-.42, .42), (-.42, -.42))):
                a2, b2 = (a_, b_) if i % 2 else (b_, a_)
                p.cyl((s * e + a2[0], a2[1], z0), (s * e + b2[0], b2[1], z1), .045, "paint", WHITE_, 6)
        p.box(s * e - .7, s * e + .7, -.7, .7, 9.2, 9.5, "paint", YELLOW, .06)
        # a tall pennant on either side
        for i in range(12):
            z = 2.4 + i * .5
            p.box(s * (e + .6) - .02 + (0 if s > 0 else -.9), s * (e + .6) + .02 + (.9 if s > 0 else 0), -.03, .03, z, z + .5, "fabric", "#17191c" if i % 2 else "#ffffff", 0)
    W = e + .9
    p.box(-W, W, -.55, .55, 7.6, 9.5, "paint", NAVY, .08)
    for z in (7.62, 9.36):
        p.box(-W, W, -.62, .62, z, z + .14, "paint", YELLOW, .03)
    k = 22
    d = 2 * W / k
    for i in range(k):
        for j in range(2):
            p.box(-W + i * d, -W + (i + 1) * d, -.5, .5, 9.55 + j * .5, 10.05 + j * .5, "paint", "#17191c" if (i + j) % 2 else "#ffffff", 0)
    words(p, "START", 5.2, -.60, 8.55, 1.75, "#ffd21f", .12, "glowpaint", .85, 8.2, UP, -RIGHT)
    words(p, "WESTHAVEN", -5.0, -.60, 8.55, 1.5, "#ffffff", .12, "glowpaint", .85, 8.6, UP, -RIGHT)
    words(p, "FINISH", 0, .60, 8.55, 1.75, "#ffd21f", .12, "glowpaint", .85, 12)
    for s in (-1, 1):
        q = Part()
        upright(q, ster(.8), [], 0, .16, "goud", WHITE)
        p.put(q, [(s * 7.4, .62, 8.5)], PI)
    st = Part()
    upright(st, ster(1.35), [], 0, .3, "goud", WHITE)
    p.put(st, [(0, -.15, 11.7)], 0).put(st, [(0, .15, 11.7)], PI)
    # the box the five lamps hang in
    p.box(-3.5, 3.5, -.98, -.45, 6.2, 7.7, "gloss", "#14161a", .1)
    for i in range(5):
        x = -2.4 + i * 1.2
        q = Part().lathe([(.52, 0), (.56, .04), (.56, .26), (.50, .26), (.50, .05), (.01, .05)], "gloss", "#23262b", 24)
        for m, l in q.mats.items():
            for c in l:
                A = np.array([[1, 0, 0], [0, 0, -1], [0, 1, 0]], float)
                p.add(m, c[0] @ A.T + [x, -.96, 6.95], c[1], c[2] @ A.T, c[3], c[4])
    return p


def scherm():
    """A big screen on two legs, seen from -y. The game draws on it."""
    p = Part()
    w, h, z = 13.2, 4.18, 5.0
    for s in (-1, 1):
        p.box(s * 4.6 - .35, s * 4.6 + .35, .1, .9, 0, z + h * .8, "paint", RED, .08).box(s * 4.6 - .8, s * 4.6 + .8, -.4, 1.4, 0, .5, "concrete", "#d5d2c8", .08)
    p.box(-w / 2 - .35, w / 2 + .35, -.1, .7, z - .35, z + h + .35, "gloss", "#17191c", .12)
    p.quad((0, -.12, z + h / 2), -RIGHT, UP, w, h, "beeld")
    n = 26
    for j in range(2):
        for i in range(n):
            d = (w + .7) / n
            p.box(-w / 2 - .35 + i * d, -w / 2 - .35 + (i + 1) * d, .0, .5, z + h + .35 + j * .5, z + h + .85 + j * .5, "paint", "#17191c" if (i + j) % 2 else "#ffffff", 0)
    st = Part()
    upright(st, ster(1.1), [], 0, .25, "goud", WHITE)
    p.put(st, [(0, .1, z + h + 2.3)], 0)
    return p


def podium():
    """Gold, silver and bronze before a wall with a star. Seen from -y; the steps at x 0, -3.2 and 3.2."""
    p = Part()
    for x, h, c, t in ((0, 1.5, "#f0b429", "1"), (-3.2, 1.1, "#cfd6dc", "2"), (3.2, .8, "#cf8240", "3")):
        p.box(x - 1.55, x + 1.55, -1.3, 1.3, 0, h, "gloss", c, .07).box(x - 1.45, x + 1.45, -1.2, 1.2, h, h + .02, "fabric", "#c4182a", 0)
        words(p, t, x, -1.32, h * .5, min(1.1, h * .8), "#ffffff", .05, "glowpaint", .8, None, UP, -RIGHT)
    p.box(-7, 7, 2.6, 2.9, 0, 5.8, "paint", NAVY, .08).box(-7.15, 7.15, 2.5, 3.0, 5.7, 5.95, "paint", YELLOW, .05)
    for i in range(28):
        for k in range(2):
            if (i + k) % 2 == 0:
                for z in (0, 4.7):
                    p.box(-7 + i * .5, -6.5 + i * .5, 2.55, 2.62, z + k * .5, z + .5 + k * .5, "paint", "#ffffff", 0)
    st = Part()
    upright(st, ster(1.3), [], 0, .2, "goud", WHITE)
    p.put(st, [(0, 2.5, 3.1)], 0)
    q = Part()
    upright(q, ster(.6), [], 0, .12, "goud", WHITE)
    p.put(q, [(-3.6, 2.52, 3.0), (3.6, 2.52, 3.0), (-5.6, 2.52, 2.4), (5.6, 2.52, 2.4)], 0)
    p.box(-2.0, 2.0, -5.5, -1.3, 0, .03, "fabric", "#c4182a", 0)
    vlaggetjes(p, (-7, 2.4, 5.9), (7, 2.4, 5.9), 20, .5)
    return p


LOOSE = ("RVakRood", "RVakBlauw", "RVakGeel", "RVakGroen", "RToren", "RPodium")


def alle(parts):
    for t in TINTS:
        parts["RVak" + t] = vak(t)
        parts["RZij" + t] = zij(t)
    for i, c in enumerate((RED, BLUE, YELLOW, GREEN)):
        parts["RBox%d" % i] = bay(c)
    parts["RRug"], parts["RRugDun"], parts["REind9"], parts["REind16"] = rug(), rug(deep=.5), eind(9.0), eind(16.0)
    parts["RToren"], parts["RPoort"], parts["RScherm"], parts["RPodium"] = toren(), poort(), scherm(), podium()


if __name__ == "__main__":
    parts = Parts()
    alle(parts)
    if "--foto" in sys.argv:
        from mathutils import Matrix
        out = Path(sys.argv[sys.argv.index("--foto") + 1])
        obs = export(parts, False, LOOSE)
        for ob in obs.values():
            ob.hide_render = True

        def zet(n, x, y, yaw=0, z=0):
            o = obs[n].copy()
            o.hide_render = False
            bpy.context.scene.collection.objects.link(o)
            o.matrix_world = Matrix.Translation((x, -y, z)) @ Matrix.Rotation(-math.radians(yaw), 4, "Z")
        for i in range(5):
            zet("RVakRood", i * 10 - 40, 0)
        zet("RZijRood", 5, 0)
        for i in range(4):
            zet("RBox%d" % i, i * 32 / 3 - 40, 60, 0)
            zet("RRug", i * 32 / 3 - 40, 69, 0)
        zet("REind16", 4 * 32 / 3 - 40 - 5.33, 60)
        zet("RToren", 14, 66)
        zet("RPoort", 40, 0)
        zet("RScherm", 66, 0)
        zet("RPodium", 40, 30)
        stage(0)
        shoot(out / "race1.png", (-24, -26, 6), (-20, 6, 5), 24, (1000, 620), 12)
        shoot(out / "race2.png", (-34, 45, 3), (-24, 64, 3.6), 22, (1000, 620), 12)
        shoot(out / "race3.png", (22, 36, 12), (8, 66, 9), 22, (1000, 620), 12)
        shoot(out / "race4.png", (48, -26, 4), (52, 0, 6), 24, (1000, 620), 12)
    else:
        export(parts, True, LOOSE)
