"""Rooms behind the big front doors, where he walks in: the nave of the church with an organ he plays with his feet, the library with a
book to jump on, the toy floor of the department store with a train and a bear. What moves is hung and moved by the game
(IslandGevelHal.cpp); its places are counted from the middle of the door, the same numbers stand there."""
from bouw import *
from torens import TOETS, muurbeeld


def binnenmuur(p, x0, x1, y, z0, z1, col, g=.16, gaten=(), dik=.06, mat="stuc"):
    """A plastered wall that is looked at from inside the room, seen from +y."""
    upright(p, np.array([(x0, z0), (x1, z0), (x1, z1), (x0, z1)], float), gaten, y, dik, mat, rgb(col, g) if mat == "glowpaint" else col)


def tegels(p, x0, x1, y0, y1, z, a, kleuren, mat="gloss"):
    """A floor like a chess board, two triangles a tile."""
    nx, ny = max(1, int(round((x1 - x0) / a))), max(1, int(round((y1 - y0) / a)))
    bx, by = (x1 - x0) / nx, (y1 - y0) / ny
    for i in range(nx):
        for j in range(ny):
            p.quad((x0 + (i + .5) * bx, y0 + (j + .5) * by, z), RIGHT, (0, -1, 0), bx, by, mat, (0, 0, 1, 1), kleuren[(i + j) % len(kleuren)])


def bank_(p, x0, x1, y, z, col="#a8703c"):
    """A church bench."""
    p.box(x0, x1, y - .22, y + .22, z + .40, z + .46, "wood", col, .015)
    p.box(x0, x1, y + .20, y + .25, z + .46, z + .95, "wood", tone(col, .92), .015)
    for x in (x0, x1 - .07):
        p.box(x, x + .07, y - .24, y + .30, z, z + 1.02, "wood", tone(col, .8), .02)


# ------------------------------------------------------------------ the church
def kerkzaal(g, p, X, y0, y1, Z, spits, rng):
    """The nave. Its door is at y0; the organ stands against the far wall. The numbers of the pedals: IslandGevelHal.cpp, Kind 4."""
    w_, D = X - .42, y0 - y1 - .5
    pleister, steen = "#fbf0da", "#e8d4ae"
    # white walls with the coloured windows in them
    for s in (-1, 1):
        q = Part()
        for k in range(5):
            m = (k - 2) * 4.8
            upright(q, np.array([(m - 2.4, 0), (m + 2.4, 0), (m + 2.4, Z), (m - 2.4, Z)]), [np.array([(m - 1.12, 1.5)] + spits(m, 2.24, 6.0, 1.75) + [(m + 1.12, 1.5)])], 0, .06, "stuc", pleister)
            lijn(q, [(m - 1.12, 1.5)] + spits(m, 2.24, 6.0, 1.75) + [(m + 1.12, 1.5)], .16, .12, .05, "stone", steen)
            for e in (-1, 1):                              # half columns between the windows that carry the vault
                if (k == 0 and e < 0) or e > 0:
                    x = m + e * 2.4
                    q.cyl((x, .06, 0), (x, .06, 7.6), .15, "stone", steen, 10)
                    q.lathe([(.15, 0), (.26, .22), (.26, .32)], "gloss", GOLD, 10, (x, .06, 7.5))
        q.box(-12, 12, 0, .10, .9, 1.05, "wood", "#8a5a34", .01)
        q.box(-12, 12, 0, .06, 0, .9, "wood", "#a8703c", 0)
        p.put(q, [(s * (w_ + .02), (y0 + y1) / 2, 0)], -s * PI / 2 if s < 0 else PI / 2)
    # the vault: blue with golden stars, ribs of light stone
    n = 9
    prof = [(-w_ - .05, Z - 1.4)] + [(x, Z - 1.4 + 7.2 * (1 - (abs(x) / (w_ + .05)) ** 1.35)) for x in np.linspace(-w_, w_, n)] + [(w_ + .05, Z - 1.4)]
    for a, b in zip(prof[:-1], prof[1:]):
        m = np.array([(a[0] + b[0]) / 2, (y0 + y1) / 2, 0.])
        P = [(a[0], y0 - .1, a[1]), (b[0], y0 - .1, b[1]), (b[0], y1 + .1, b[1]), (a[0], y1 + .1, a[1])]
        P = np.array(P)
        nrm = np.cross(P[1] - P[0], P[2] - P[0])
        T = np.array([(0, 1, 2), (0, 2, 3)]) if nrm[2] < 0 else np.array([(0, 2, 1), (0, 3, 2)])
        p.add("glowpaint", P, T, None, None, rgb("#3a5fa8", .20))
    for k in range(70):
        x = float(rng.uniform(-w_ + .6, w_ - .6))
        zz = Z - 1.4 + 7.2 * (1 - (abs(x) / (w_ + .05)) ** 1.35)
        ell(p, (x, float(rng.uniform(y1 + .8, y0 - .8)), zz - .10), (.075, .075, .03), rgb("#ffe08a", .8), "glow", 6, 4)
    for k in range(6):
        y = min(y0 - .25, max(y1 + .25, y0 - 4.8 * k))
        p.sweep([(x, y, zz - .08) for x, zz in prof[1:-1]], rect(-.12, .12, -.12, .12), "stone", steen, up=(0, 1, 0))
    # the floor, a red carpet, the benches
    tegels(p, -w_, w_, y1 + .3, y0 - .3, .02, .96, ("#efe2c6", "#c8876a"))
    p.box(-1.0, 1.0, y1 + 5.2, y0 - .4, .02, .034, "fabric", "#c8342c", 0)
    for s in (-1, 1):
        p.box(s * .92, s * .98, y1 + 5.2, y0 - .4, .034, .04, "fabric", "#ffc52e", 0)
        for k in range(6):
            y = y0 - 4.4 - 1.75 * k
            u0, u1 = sorted((s * 1.55, s * 5.35))
            bank_(p, u0, u1, y, .02)
            g.binnen.append((u0, u1, y - .24, y + .27, 0., .48, True))
    # lamps like crowns
    for y in (y0 - 6.5, y0 - 14.):
        p.cyl((0, y, 5.4), (0, y, 13.6), .025, "paint", IRON, 5)
        c = circle(0, 0, 1.1, 28)
        lijn(q := Part(), np.vstack([c, c[:1]]), .10, .14, 0, "gloss", GOLD)
        p.put(q, [(0, y, 5.0)], R=np.array([[1., 0, 0], [0, 0, -1.], [0, 1., 0]]))
        for k in range(10):
            a = k * PI / 5
            c_ = np.array([1.1 * math.cos(a), y + 1.1 * math.sin(a), 5.0])
            p.cyl(c_, c_ + [0, 0, .28], .04, "paint", WHITE, 7)
            ell(p, c_ + [0, 0, .38], (.045, .045, .10), rgb("#ffd98a", 1.), "glow", 7, 6)
            if k % 2 == 0:
                p.cyl(c_, (0, y, 5.9), .012, "paint", IRON, 4)
    # the organ: a case of wood, small pipes that stand still; the eight big ones are hung by the game
    yo = y1 + 1.0
    p.box(-4.3, 4.3, y1 + .32, yo + .35, .02, 1.7, "wood", "#8a4f2c", .04)
    p.box(-4.5, 4.5, y1 + .30, yo + .55, 1.7, 1.9, "wood", "#b87a44", .04)
    for k in range(7):
        x = -3.6 + 1.2 * k
        p.box(x - .48, x + .48, yo + .35, yo + .38, .3, 1.5, "wood", "#a8683a", .02)
        ell(p, (x, yo + .39, .9), (.16, .03, .16), GOLD, "gloss", 12, 6)
    for s in (-1, 1):
        for k in range(9):
            x, h = s * (2.75 + .19 * k), 3.4 - .16 * k
            p.lathe([(0, 0), (.05, .22), (.075, .24), (.075, h), (.06, h)], "steel", "#dfe6ea", 9, (x, yo + .10, 1.9), 40)
            p.box(x - .035, x + .035, yo + .165, yo + .185, 2.18, 2.28, "paint", "#2a2320", 0)
        p.box(*sorted((s * 2.6, s * 4.5)), yo - .1, yo + .32, 2.9, 3.05, "gloss", GOLD, .02)
        p.lathe([(0, 0), (.24, 0), (.30, .2), (.22, 2.3), (.32, 2.5), (.10, 2.9), (0, 3.6)], "wood", "#b87a44", 12, (s * 4.45, yo, 1.9), 40)
        p.ball((s * 4.45, yo, 5.6), .16, "gloss", GOLD, 12, 8)
    # the pedals: a stage of eight coloured planks before it
    for k in range(8):
        x = (k - 3.5) * .62
        p.box(x - .29, x + .29, yo + 1.1, yo + 2.7, .02, .075, "gloss", TOETS[k], .012)
    p.box(-2.75, 2.75, yo + .98, yo + 1.08, .02, .10, "gloss", GOLD, .02)
    p.box(-2.75, 2.75, yo + 2.72, yo + 2.82, .02, .10, "gloss", GOLD, .02)
    # flowers left and right, candles as tall as he is
    for s in (-1, 1):
        x = s * 4.9
        p.lathe([(0, 0), (.30, 0), (.18, .10), (.10, .3), (.10, .7), (.34, .9), (.40, 1.0), (0, .98)], "stone", steen, 16, (x, yo + 2.2, .02), 30)
        groen(p, (x - .4, yo + 1.8, 1.0), (x + .4, yo + 2.6, 1.6), 60, rng, .2)
        bloesem(p, (x - .4, yo + 1.8, 1.2), (x + .4, yo + 2.6, 1.8), 26, rng, COLS[1 if s < 0 else 3], 2.2)
        for k in range(2):
            c_ = (s * (3.4 + k * .5), yo + 1.5)
            p.lathe([(0, 0), (.20, 0), (.05, .08), (.04, .9), (.14, .96), (.14, 1.0), (0, 1.0)], "gloss", GOLD, 12, (*c_, .02), 30)
            p.cyl((*c_, 1.0), (*c_, 1.45), .06, "paint", "#fff6e0", 9)
            ell(p, (*c_, 1.56), (.04, .04, .10), rgb("#ffd98a", 1.), "glow", 7, 6)
    g.binnen.append((-4.4, 4.4, y1 + .2, yo + .4, 0., 1.9, False))
    for y, k_, c in ((y0 - 6.5, 520., "#ffe0b0"), (y0 - 14., 520., "#ffe0b0"), (yo + 2.4, 420., "#ffd8a8")):
        g.lamp(0, y, 4.4, k_, c, .5)
    t = Part()
    kuil(t, 2 * w_, D, Z - .2, 2.6, 4)
    p.put(t, [(0, y0, 0)])


def orgelpijp():
    """One big pipe, two metres tall: the game stretches it and makes it hop."""
    p = Part()
    p.lathe([(0, 0), (.07, .30), (.155, .34), (.155, 2.0), (.13, 2.0), (.13, 1.7)], "steel", "#e6edf0", 16, hard=50)
    p.lathe([(.158, 1.90), (.17, 1.92), (.17, 1.97), (.158, 1.99)], "gloss", GOLD, 16)
    p.box(-.08, .08, .14, .17, .42, .56, "paint", "#2a2320", .01)
    p.pipe(curve([(-.08, .165, .58), (0, .165, .66), (.08, .165, .58)], 7), .014, "gloss", GOLD, 5)
    return p


# ------------------------------------------------------------------ the library
def boekenzaal(g, p, yd, zd, rng):
    """Books up to the ceiling and one as big as a bed. Kind 2; the middle of the big book: (-3.6, -5.2) from the door."""
    B, D, H = 15.0, 9.4, 4.5
    q = Part()
    hout = "#8a5a34"
    binnenmuur(q, -B / 2, B / 2, -D, 0, H, "#d8ead8")
    voor = Part()
    binnenmuur(voor, -B / 2, B / 2, 0, 0, H, "#f3e2bf", gaten=[gat(-1.34, 1.34, .02, 2.62, .9)])
    q.put(voor, [(0, -.72, 0)], PI)
    for s in (-1, 1):
        t = Part()
        binnenmuur(t, -D / 2, D / 2, 0, 0, H, "#d8ead8")
        q.put(t, [(s * B / 2, -D / 2, 0)], s * PI / 2)
    q.box(-B / 2, B / 2, -D, -.3, H, H + .06, "glowpaint", rgb("#fff6e4", .20), 0)
    for k in range(8):
        q.box(-B / 2, B / 2, -.9 - 1.15 * k - .12, -.9 - 1.15 * k, H - .22, H, "wood", hout, .01)
    q.box(-B / 2, B / 2, -D, -.2, -.02, .012, "teak", WHITE, 0)
    # shelves: the back wall and both sides, with big books in all colours
    kl = ("#c8342c", "#2f6fb0", "#2f8f5a", "#e8a02e", "#f4f1e8", "#8a5bd0", "#ff8fb0", "#36a6c8", "#ff7a3a")

    def kast(t, b, h, n):
        t.box(-b / 2, b / 2, -.36, -.32, 0, h, "wood", tone(hout, .7), 0)
        for x in np.linspace(-b / 2, b / 2, max(2, int(b / 1.8) + 1)):
            t.box(x - .05, x + .05, -.34, .04, 0, h + .08, "wood", hout, .012)
        t.box(-b / 2 - .06, b / 2 + .06, -.36, .10, h, h + .14, "wood", tone(hout, 1.15), .02)
        for k in range(n):
            z = .12 + (h - .12) * k / n
            t.box(-b / 2, b / 2, -.33, .0, z - .05, z, "wood", hout, 0)
            x, hh = -b / 2 + .08, (h - .12) / n
            while x < b / 2 - .2:
                d_ = float(rng.uniform(.07, .16))
                c = kl[int(rng.integers(0, 9))]
                z1 = z + hh * float(rng.uniform(.58, .84))
                if rng.random() < .93:
                    t.box(x, x + d_ - .012, -.30, -.03 - float(rng.uniform(0, .05)), z, z1, "paint", c, 0)
                    if d_ > .11:
                        t.box(x + .012, x + d_ - .024, -.03, -.024, z1 - .10, z1 - .06, "gloss", GOLD, 0)
                x += d_
    t = Part()
    kast(t, 11.4, 3.7, 7)
    q.put(t, [(0, -D + .42, 0)])
    for s in (-1, 1):
        t = Part()
        kast(t, 6.6, 3.7, 7)
        q.put(t, [(s * (B / 2 - .44), -D / 2 - .3, 0)], s * PI / 2)
    # a ladder on wheels, a globe as tall as he is, a lamp, cushions, piles of books to climb
    for s in (-1, 1):
        q.cyl((3.0 + s * .24, -D + 1.35, 0), (3.0 + s * .24, -D + .62, 3.5), .03, "wood", "#e0a860", 7)
    for k in range(9):
        f = (k + .7) / 9.6
        q.cyl((2.76, -D + 1.35 - .73 * f, 3.5 * f), (3.24, -D + 1.35 - .73 * f, 3.5 * f), .022, "wood", "#e0a860", 6)
    gx, gy = 4.4, -2.6
    q.lathe([(0, 0), (.42, 0), (.36, .08), (.08, .16), (.07, .5), (0, .5)], "wood", hout, 16, (gx, gy, 0))
    ell(q, (gx, gy, 1.12), (.58, .58, .58), "#3f9fd8", "gloss", 26, 16)
    r_ = np.random.default_rng(8)
    for k in range(13):
        a, b_ = float(r_.uniform(0, 2 * PI)), float(r_.uniform(-.8, 1.0))
        v = np.array([math.cos(a) * math.cos(b_), math.sin(a) * math.cos(b_), math.sin(b_)])
        ell(q, np.array([gx, gy, 1.12]) + v * .50, (.16, .16, .16), ("#5fae4a", "#8fc04a", "#e8c86a")[k % 3], "gloss", 10, 7)
    lijn(t := Part(), np.vstack([circle(0, 0, .66, 30), circle(0, 0, .66, 30)[:1]]), .05, .05, 0, "gloss", GOLD)
    q.put(t, [(gx, gy, 1.12)], .5)
    g.binnen.append((gx - .5, gx + .5, yd + gy - .5, yd + gy + .5, 0., zd + 1.7, False))
    for k, (x, y, c) in enumerate(((3.2, -5.6, "#e8604a"), (4.2, -6.4, "#ffc52e"), (4.4, -5.2, "#4fb0a0"), (3.4, -6.7, "#8a5ac8"))):
        ell(q, (x, y, .16), (.55, .52, .19), c, "fabric", 20, 9)
    q.lathe([(1.75, 0), (1.75, .02), (0, .02)], "fabric", "#f3c86a", 34, (3.8, -5.9, .012))
    q.lathe([(1.45, .02), (1.45, .026), (0, .026)], "fabric", "#e8604a", 34, (3.8, -5.9, .012))
    q.lathe([(0, 0), (.22, 0), (.03, .06), (.03, 1.9), (0, 1.9)], "gloss", IRON, 12, (5.4, -6.3, 0))
    q.lathe([(.40, 0), (.18, .36), (.16, .36), (.36, .02)], "glowpaint", rgb("#ffe0a0", .9), 18, (5.4, -6.3, 1.75))
    for j, (x, y, n) in enumerate(((-6.0, -2.2, 3), (-5.0, -2.0, 6), (6.0, -2.3, 4))):
        for k in range(n):
            t = Part().box(-.42, .42, -.30, .30, 0, .17, "gloss", kl[(k * 2 + j) % 9], .02)
            t.box(-.40, .435, -.28, .29, .03, .14, "paint", "#f7f0dc", 0)
            q.put(t, [(x, y, .012 + .17 * k)], [(.2, -.15, .1, -.25, .05, .2)[(k + j) % 6]])
        g.binnen.append((x - .44, x + .44, yd + y - .34, yd + y + .34, 0., zd + .012 + .17 * n, True))
    # the big book, open on the floor: it bounces
    bx, by = -3.6, -5.2
    g.binnen.append((bx - 1.75, bx + 1.75, yd + by - 1.15, yd + by + 1.15, 0., zd + .42, True))
    for s in (-1, 1):
        L_ = [(s * 1.75 * u, .30 + .22 * math.sin(PI * min(1, u * 1.25)) * (1 - .4 * u)) for u in np.linspace(0, 1, 9)]
        for i, (a, b) in enumerate(zip(L_[:-1], L_[1:])):
            P = np.array([(bx + a[0], by + 1.15, a[1]), (bx + b[0], by + 1.15, b[1]), (bx + b[0], by - 1.15, b[1]), (bx + a[0], by - 1.15, a[1])])
            q.add("paint", P, np.array([(0, 1, 2), (0, 2, 3)] if s > 0 else [(0, 2, 1), (0, 3, 2)]), None, None, rgb("#fff8e6"))
            for y_ in (by + 1.15, by - 1.15):
                o = np.array([(bx + a[0], .06), (bx + b[0], .06), (bx + b[0], b[1]), (bx + a[0], a[1])])
                t = o if s > 0 else o[::-1]
                q.add("paint", np.array([(u, y_, v) for u, v in t]), np.array([(0, 1, 2), (0, 2, 3)] if y_ > by else [(0, 2, 1), (0, 3, 2)]), None, None, rgb("#efe2c4"))
        q.box(*sorted((bx, bx + s * 1.86)), by - 1.25, by + 1.25, .012, .07, "gloss", "#c8342c", .02)
        q.box(*sorted((bx + s * 1.74, bx + s * 1.76)), by - 1.15, by + 1.15, .06, L_[-1][1], "paint", "#efe2c4", 0)
        # what stands in it: a sun and a boat
        for k in range(5):
            u0 = .30 + .13 * k
            zz = .30 + .22 * math.sin(PI * min(1, u0 * 1.25)) * (1 - .4 * u0)
            q.box(*sorted((bx + s * 1.75 * u0 - .05, bx + s * 1.75 * u0 + .05)), by - .85 + .2 * (k % 2), by + (.85 if s < 0 else .2), zz + .002, zz + .012, "paint", TOETS[(k * 2 + (s > 0)) % 8], 0)
    for x in (-3.6, 0, 3.8):                               # round lamps
        q.cyl((x, -4.6, H), (x, -4.6, H - .9), .014, "paint", IRON, 5)
        q.ball((x, -4.6, H - 1.15), .27, "glow", rgb("#ffe6b8", .9), 14, 9)
    p.put(q, [(0, yd, zd)])
    t = Part()
    kuil(t, B - .3, D - .4, H - .1, 2.6, 2)
    p.put(t, [(0, yd, zd)])
    g.lamp(-3.6, yd - 4.6, zd + 3.0, 300., "#ffe2b8", .3)
    g.lamp(3.8, yd - 4.6, zd + 3.0, 300., "#ffe2b8", .3)


def boekvleugel():
    """Half a flying book: the spine in the origin, the pages to the right."""
    p = Part()
    p.box(0, .30, -.20, .20, -.012, 0, "gloss", "#c8342c", .004)
    p.box(.0, .28, -.18, .18, 0, .030, "paint", "#fff8e6", .004)
    for k in range(4):
        p.box(.05, .24, -.14 + .08 * k, -.12 + .08 * k, .030, .032, "paint", "#5a7a9a", 0)
    return p


# ------------------------------------------------------------------ the toys
def speelzaal(g, p, yd, rng):
    """The toy floor. Kind 3: the drum at (-4.6, -4.4), the bear at (5.4, -7.0), the track along the walls 2.55 high."""
    B, D, H = 17.0, 9.6, 4.6
    q = Part()
    binnenmuur(q, -B / 2, B / 2, -D, 0, H, "#bfe6f0")
    voor = Part()
    binnenmuur(voor, -B / 2, B / 2, 0, 0, H, "#ffe3a8", gaten=[gat(-2.12, 2.12, .02, 3.58, .8)])
    q.put(voor, [(0, -.06, 0)], PI)
    for s in (-1, 1):
        t = Part()
        binnenmuur(t, -D / 2, D / 2, 0, 0, H, "#ffd0b8" if s < 0 else "#cfeec0")
        q.put(t, [(s * B / 2, -D / 2, 0)], s * PI / 2)
    q.box(-B / 2, B / 2, -D, 0, H, H + .06, "glowpaint", rgb("#fffaf0", .24), 0)
    tegels(q, -B / 2, B / 2, -D, 0, .013, .85, ("#fff6e6", "#ffd27a", "#fff6e6", "#8fd4e8"))
    # hills and clouds on the back wall
    t = Part()
    muurbeeld(t, -4.2, 3.0, 1.0, 3.9, -D + .02, 3)
    q.merge(t)
    # a shelf all round for the train
    zr = 2.55
    for a in ((-B / 2, B / 2, -D, -D + .55), (-B / 2, -B / 2 + .55, -D, -.2), (B / 2 - .55, B / 2, -D, -.2)):
        q.box(*a, zr - .12, zr - .04, "wood", "#e8b86a", .015)
    m, R = np.array([B / 2 - .30, D - .30]), .5
    spoor = [(-m[0], -.25)] + [(-m[0] + R - R * math.cos(t), -m[1] + R - R * math.sin(t)) for t in np.linspace(0, PI / 2, 8)] + [(m[0] - R + R * math.sin(t), -m[1] + R - R * math.cos(t)) for t in np.linspace(0, PI / 2, 8)] + [(m[0], -.25)]
    for u in (-.09, .09):
        l = pad(np.array(spoor), u)
        q.sweep([(x, y, zr + .01) for x, y in l], rect(-.012, .012, -.015, .015), "steel", "#b8c0c6", up=(0, 0, 1))
    for a, b in zip(spoor[:-1], spoor[1:]):
        a, b = np.array(a), np.array(b)
        n = max(1, int(np.linalg.norm(b - a) / .3))
        for k in range(n):
            c = a + (b - a) * (k + .5) / n
            t = Part().box(-.03, .03, -.15, .15, 0, .02, "wood", "#8a5a34", 0)
            q.put(t, [(*c, zr - .04)], math.atan2(*(b - a)[::-1]))
    for s in (-1, 1):                                      # it comes out of a tunnel and goes into another
        t = Part()
        o = [(-.30, 0)] + boog(-.30, .30, .34, .26, 12) + [(.30, 0)]
        upright(t, np.array(o + [(.44, 0), (.44, .72), (-.44, .72), (-.44, 0)][::1]) if False else np.array([(-.46, -.04), (.46, -.04), (.46, .78), (-.46, .78)]), [gat(-.29, .29, .0, .34, .27)], .03, .07, "paint", "#e8604a")
        t.quad((0, -.02, .32), RIGHT, UP, .64, .70, "paint", (0, 0, 1, 1), "#2a2a34")
        lijn(t, o, .06, .05, .06, "gloss", "#ffc52e")
        q.put(t, [(s * m[0], -.16, zr)], PI)
    # the side walls: shelves with toys below the train
    for s in (-1, 1):
        t = Part()
        for k in range(3):
            z = .25 + .72 * k
            t.box(-3.1, 3.1, 0, .42, z - .05, z, "wood", "#f3d19a", .012)
            for i in range(9):
                x = -2.8 + .70 * i
                c, c2 = TOETS[(i * 3 + k * 2 + (s > 0)) % 8], TOETS[(i + k * 5 + 3) % 8]
                f = (i + k * 2 + (s > 0)) % 6
                if f == 0:                                 # a ball
                    ell(t, (x, .22, z + .19), (.19, .19, .19), c, "gloss", 14, 9)
                    t.lathe([(.193, -.03), (.196, 0), (.193, .03)], "gloss", WHITE, 14, (x, .22, z + .19))
                elif f == 1:                               # a little car
                    t.box(x - .24, x + .24, .10, .34, z + .06, z + .19, "gloss", c, .03)
                    t.box(x - .10, x + .13, .12, .32, z + .19, z + .31, "gloss", c2, .03)
                    for u in (-.15, .15):
                        t.cyl((x + u, .08, z + .07), (x + u, .36, z + .07), .07, "rubber", "#24282c", 10)
                elif f == 2:                               # a tower of rings
                    for j in range(4):
                        r = .19 - .035 * j
                        t.lathe([(r - .06, 0), (r, .02), (r, .08), (r - .06, .10)], "gloss", TOETS[(j * 2 + i) % 8], 14, (x, .22, z + .10 * j))
                    t.ball((x, .22, z + .45), .06, "gloss", c, 9, 6)
                elif f == 3:                               # a small bear
                    ell(t, (x, .20, z + .15), (.13, .11, .15), "#c88a4a", "fabric", 12, 8)
                    ell(t, (x, .22, z + .37), (.115, .10, .105), "#c88a4a", "fabric", 12, 8)
                    for e in (-1, 1):
                        ell(t, (x + e * .09, .22, z + .46), (.045, .03, .045), "#c88a4a", "fabric", 8, 5)
                        ell(t, (x + e * .07, .33, z + .06), (.05, .08, .05), "#e0b078", "fabric", 8, 5)
                        t.ball((x + e * .04, .315, z + .39), .014, "gloss", "#1c1a1e", 6, 4)
                    ell(t, (x, .31, z + .34), (.05, .035, .035), "#f0d0a0", "fabric", 8, 5)
                elif f == 4:                               # blocks
                    for j, (u, v) in enumerate(((-.12, 0), (.12, 0), (0, .2))):
                        t.box(x + u - .10, x + u + .10, .12, .32, z + v, z + v + .2, "paint", TOETS[(i + j * 3 + k) % 8], .015)
                else:                                      # a duck on wheels
                    ell(t, (x, .22, z + .16), (.17, .10, .11), "#ffd23f", "gloss", 12, 8)
                    ell(t, (x + .10, .22, z + .32), (.09, .085, .085), "#ffd23f", "gloss", 12, 8)
                    ell(t, (x + .20, .22, z + .31), (.05, .05, .02), "#ff8a2e", "gloss", 8, 5)
                    for u in (-.1, .1):
                        t.cyl((x + u, .12, z + .045), (x + u, .32, z + .045), .045, "gloss", c, 9)
        q.put(t, [(s * (B / 2 - .04), -5.0, 0)], s * PI / 2)
        g.binnen.append((*sorted((s * (B / 2 - .5), s * B / 2)), yd - 8.1, yd - 1.9, 0., 2.2, False))
    # the drum he jumps on
    dx, dy = -4.6, -4.4
    g.binnen.append((dx - 1.15, dx + 1.15, yd + dy - 1.15, yd + dy + 1.15, 0., .5, True))
    q.lathe([(0, .012), (1.30, .012), (1.36, .05), (1.30, .10), (1.30, .40), (1.36, .45), (1.30, .50), (1.22, .50)], "gloss", "#e8362f", 36, (dx, dy, 0), 30)
    q.lathe([(1.24, .492), (0, .492)][::-1], "paint", "#fff3d8", 36, (dx, dy, 0))
    for k in range(14):
        a0, a1 = k * PI / 7, (k + .5) * PI / 7
        for a, b in ((a0, a1), (a1, a0 + PI / 7)):
            f = lambda t, z: (dx + 1.33 * math.cos(t), dy + 1.33 * math.sin(t), z)
            q.cyl(f(a, .09 if a == a0 else .41), f(b, .41 if a == a0 else .09), .018, "gloss", GOLD, 5)
    # the bear: sits against the back wall, as tall as a door; head and arm are hung by the game
    x, y = 5.4, -7.0
    c, l = "#c98a48", "#ecc48e"
    ell(q, (x, y, .95), (.98, .82, 1.02), c, "fabric", 30, 18)
    ell(q, (x, y + .42, .88), (.66, .46, .72), l, "fabric", 24, 14)
    for s in (-1, 1):
        ell(q, (x + s * .72, y + .92, .34), (.36, .74, .34), c, "fabric", 20, 12)
        ell(q, (x + s * .76, y + 1.58, .40), (.34, .16, .38), l, "fabric", 18, 11)
        for k in range(3):
            ell(q, (x + s * .76 + (k - 1) * .16, y + 1.72, .58 - .05 * abs(k - 1)), (.055, .03, .065), "#8a5a34", "fabric", 8, 5)
        ell(q, (x + s * .76, y + 1.73, .34), (.13, .03, .11), "#8a5a34", "fabric", 10, 6)
    q.pipe(curve([(x - .88, y + .10, 1.42), (x - 1.10, y + .42, 1.05), (x - .82, y + .80, .82)], 9), .22, "fabric", c, 12)
    ell(q, (x - .80, y + .84, .80), (.25, .22, .25), l, "fabric", 14, 9)
    q.box(x - .20, x + .20, y + .74, y + .86, 1.44, 1.58, "fabric", "#e8362f", .03)
    for s in (-1, 1):
        ell(q, (x + s * .32, y + .76, 1.52), (.27, .10, .19), "#e8362f", "fabric", 14, 8)
    g.binnen.append((x - .95, x + .95, yd + y - .9, yd + y + 1.55, 0., 1.1, True))
    # a rocking horse, a tower of blocks to climb, bunting, balloons on the ceiling
    hx, hy = 1.6, -6.6
    for s in (-1, 1):
        q.pipe(curve([(hx - .8, hy + s * .24, .26), (hx - .4, hy + s * .24, .07), (hx + .4, hy + s * .24, .07), (hx + .8, hy + s * .24, .26)], 11), .045, "wood", "#e8362f", 7)
        for u in (-.34, .34):
            q.cyl((hx + u * 1.2, hy + s * .24, .09), (hx + u, hy + s * .14, .62), .05, "wood", "#fff3d8", 7)
    ell(q, (hx, hy, .74), (.52, .20, .22), "#fff3d8", "gloss", 18, 11)
    q.pipe(curve([(hx + .40, hy, .82), (hx + .56, hy, 1.10), (hx + .58, hy, 1.30)], 8), .13, "gloss", "#fff3d8", 11)
    ell(q, (hx + .72, hy, 1.30), (.23, .11, .13), "#fff3d8", "gloss", 14, 9)
    q.box(hx - .20, hx + .14, hy - .21, hy + .21, .90, .97, "fabric", "#2f8fd0", .03)
    for k in range(7):
        ell(q, (hx + .44 + .02 * k, hy, 1.46 - .08 * k), (.08, .05, .07), "#ffc52e", "fabric", 8, 5)
    g.binnen.append((hx - .6, hx + .85, yd + hy - .3, yd + hy + .3, 0., .95, True))
    for k, (u, v, z) in enumerate(((-6.9, -8.2, 0), (-6.2, -8.2, 0), (-5.5, -8.2, 0), (-6.55, -8.2, .5), (-5.85, -8.2, .5), (-6.2, -8.2, 1.0), (-4.4, -8.4, 0))):
        t = Part().box(-.25, .25, -.25, .25, 0, .5, "paint", TOETS[(k * 3) % 8], .03)
        for a in range(4):
            t2 = Part().box(-.15, .15, .25, .258, .10, .40, "paint", "#fff6e6", .01)
            t.put(t2, [(0, 0, 0)], a * PI / 2)
        q.put(t, [(u, v, z)], (.05, -.08, .1, -.05, .06, .15, .5)[k])
    g.binnen += [(-7.2, -5.2, yd - 8.5, yd - 7.9, 0., .5, True), (-6.85, -5.55, yd - 8.5, yd - 7.9, .5, 1.0, True), (-6.5, -5.9, yd - 8.5, yd - 7.9, 1.0, 1.5, True)]
    for y in (-2.6, -6.2):
        l = curve([(-B / 2 + .1, y, H - .25), (-B / 4, y, H - .85), (0, y, H - .30), (B / 4, y, H - .85), (B / 2 - .1, y, H - .25)], 41)
        q.pipe(l, .010, "fabric", WHITE, 4)
        for k, c_ in enumerate(l[1:-1]):
            t = np.array([(-.13, 0), (0, -.27), (.13, 0)])
            q3 = Part()
            upright(q3, t, (), .006, .012, "fabric", TOETS[k % 8])
            q.put(q3, [tuple(c_)])
    for x in (-5.4, 0, 5.4):
        q.cyl((x, -4.4, H), (x, -4.4, H - .5), .014, "paint", IRON, 5)
        q.lathe([(.42, 0), (.40, .05), (.12, .34), (0, .36)], "gloss", TOETS[int(x) % 8], 20, (x, -4.4, H - .82), 40)
        q.ball((x, -4.4, H - .80), .18, "glow", rgb("#ffeccc", .9), 12, 8)
    p.put(q, [(0, yd, 0)])
    t = Part()
    kuil(t, B - .3, D - .2, H - .1, 4.2, 3)
    p.put(t, [(0, yd, 0)])
    for x in (-5.4, 0, 5.4):
        g.lamp(x, yd - 4.4, 3.2, 300., "#ffe8cc", .3)


def treintje():
    """The engine of the toy train, 60 cm long, on its wheels, looks along +y."""
    p = Part()
    p.box(-.10, .10, -.28, .26, .07, .12, "gloss", "#24508a", .01)
    p.cyl((0, -.05, .21), (0, .26, .21), .095, "gloss", "#e8362f", 16)
    p.cyl((0, .26, .21), (0, .285, .21), .10, "gloss", GOLD, 16)
    p.box(-.115, .115, -.28, -.05, .12, .34, "gloss", "#2f7fd0", .015)
    p.box(-.135, .135, -.31, -.02, .34, .37, "gloss", "#ffc52e", .01)
    p.lathe([(.035, 0), (.035, .09), (.06, .13), (.05, .13), (.03, .10)], "gloss", GOLD, 10, (0, .18, .30))
    p.ball((0, .06, .315), .035, "gloss", GOLD, 9, 6)
    ell(p, (0, .30, .21), (.045, .02, .045), rgb("#fff0b0", 1.), "glow", 10, 6)
    for s in (-1, 1):
        for y, r in ((-.17, .075), (.0, .075), (.17, .055)):
            p.cyl((s * .09, y, r + .005), (s * .125, y, r + .005), r, "gloss", "#ffc52e", 12)
    return p


def wagon():
    p = Part()
    p.box(-.11, .11, -.22, .22, .08, .24, "deurverf", rgb("#e8e8e8"), .015)
    p.box(-.09, .09, -.20, .20, .235, .245, "wood", "#6a4426", 0)
    for k, (x, y, c) in enumerate(((-.04, -.12, "#ff5f8f"), (.04, .02, "#ffc52e"), (-.03, .13, "#4fc0c8"), (.03, -.06, "#8fc04a"))):
        p.ball((x, y, .275), .055, "gloss", c, 10, 7)
    for s in (-1, 1):
        for y in (-.13, .13):
            p.cyl((s * .09, y, .055), (s * .12, y, .055), .05, "gloss", "#ffc52e", 10)
    return p


def beerkop():
    """The head of the bear in the toy shop; its neck in the origin."""
    p = Part()
    c, l = "#c98a48", "#ecc48e"
    ell(p, (0, .05, .52), (.70, .62, .62), c, "fabric", 30, 18)
    ell(p, (0, .56, .38), (.30, .26, .23), l, "fabric", 20, 12)
    ell(p, (0, .80, .48), (.11, .07, .08), "#3a2418", "gloss", 14, 8)
    p.pipe(curve([(-.16, .76, .26), (-.06, .82, .21), (0, .83, .28), (.06, .82, .21), (.16, .76, .26)], 13), .014, "paint", "#3a2418", 5)
    for s in (-1, 1):
        ell(p, (s * .50, -.02, 1.02), (.23, .13, .23), c, "fabric", 16, 10)
        ell(p, (s * .50, .07, 1.02), (.14, .08, .14), l, "fabric", 14, 8)
        ell(p, (s * .25, .60, .66), (.085, .05, .10), "#1c1a1e", "gloss", 14, 9)
        p.ball((s * .25 - .03, .648, .70), .028, "gloss", WHITE, 7, 5)
        ell(p, (s * .44, .50, .42), (.12, .06, .09), "#f0a07a", "fabric", 12, 7)
    return p


def beerarm():
    """Its right arm (for who looks at it): the shoulder in the origin, hangs down along -z."""
    p = Part()
    c, l = "#c98a48", "#ecc48e"
    p.pipe(curve([(0, 0, 0), (.10, .10, -.34), (.06, .20, -.74)], 9), .22, "fabric", c, 12)
    ell(p, (0, 0, 0), (.25, .25, .25), c, "fabric", 16, 10)
    ell(p, (.05, .24, -.84), (.25, .22, .25), c, "fabric", 14, 9)
    ell(p, (.05, .40, -.86), (.14, .07, .14), l, "fabric", 12, 7)
    return p


# ------------------------------------------------------------------ what stands in the police station and in the hospital
def tegelvloer(q, x0, x1, y0, y1, c0, c1, m=.8, z=.0):
    """A floor like a chess board."""
    nx, ny = max(1, int(round((x1 - x0) / m))), max(1, int(round((y1 - y0) / m)))
    a, b = (x1 - x0) / nx, (y1 - y0) / ny
    for i in range(nx):
        for j in range(ny):
            q.quad((x0 + a * (i + .5), y0 + b * (j + .5), z + .025), RIGHT, (0, -1, 0), a - .012, b - .012, "gloss", (0, 0, 1, 1), rgb(c0 if (i + j) % 2 else c1))
    q.box(x0, x1, y0, y1, z - .12, z + .018, "stone", "#8f969a", 0)


def balonnen(q, x, y, z, h, n=5):
    """Balloons on strings."""
    for k in range(n):
        a = 2.4 * k
        c = ("#e8362f", "#ffd23f", "#3f8fd8", "#4fb86a", "#ff7fb0", "#8a5fd0")[k % 6]
        t = np.array([x + .30 * math.cos(a) * (k > 0), y + .26 * math.sin(a) * (k > 0), z + h + .16 * (k % 3)])
        q.pipe([(x, y, z), tuple((np.array([x, y, z]) + t) / 2 + [.04, 0, 0]), tuple(t - [0, 0, .2])], .006, "fabric", WHITE, 3)
        ell(q, tuple(t), (.17, .17, .21), c, "gloss", 14, 9)


def hond(q, x, y, z, yaw=0., col="#a8743f", s=1.):
    """A dog asleep in its basket."""
    b = Part()
    b.lathe([(.0, .03), (.42, .03), (.50, .08), (.54, .22), (.48, .24), (.42, .12), (0, .10)], "fabric", "#2f64b0", 20, squash=.8)
    ell(b, (0, 0, .22), (.34, .24, .16), col, "fabric", 16, 9)
    ell(b, (.26, .14, .24), (.16, .13, .12), tone(col, 1.1), "fabric", 14, 8)
    ell(b, (.38, .20, .21), (.08, .07, .06), "#3a2a20", "fabric", 10, 6)
    for e in (-1, 1):
        ell(b, (.20 + .05 * e, .16 + .11 * e, .32), (.07, .03, .09), "#5a3a24", "fabric", 9, 6)
    b.pipe(curve([(-.30, .02, .22), (-.44, .12, .20), (-.34, .28, .18), (-.12, .28, .17)], 9), .035, "fabric", col, 6)
    q.put(b, [(x, y, z)], yaw, s)


def beer_zit(q, x, y, z, yaw=0., s=1., streep=True):
    """A teddy bear on a bench, in striped pyjamas."""
    b, c = Part(), "#b87a45"
    for k in range(5):
        ell(b, (0, 0, .12 + k * .075), (.20 - .012 * abs(k - 2), .16 - .01 * abs(k - 2), .05), ("#f4f4f0", "#2a3038")[k % 2] if streep else c, "fabric", 14, 6)
    ell(b, (0, .02, .60), (.18, .165, .165), c, "fabric", 16, 10)
    ell(b, (0, .15, .56), (.08, .07, .06), "#e8c89a", "fabric", 12, 7)
    ell(b, (0, .22, .585), (.026, .018, .02), "#2a1c14", "gloss", 8, 5)
    for e in (-1, 1):
        ell(b, (e * .15, .0, .73), (.065, .04, .065), c, "fabric", 10, 6)
        ell(b, (e * .065, .155, .64), (.018, .014, .022), "#16181c", "gloss", 7, 5)
        ell(b, (e * .14, .24, .09), (.075, .17, .075), c, "fabric", 10, 7)
        ell(b, (e * .25, .08, .32), (.06, .07, .15), c, "fabric", 10, 7)
    q.put(b, [(x, y, z)], yaw, s)


def politiezaal(g, q, r):
    """The hall of the police: a floor of tiles, a board with a very wanted cat, a cell for playing, a dog asleep. x to the right, wall at -4."""
    tegelvloer(q, -6.6, 6.6, -4.0, .3, "#f4f6f8", "#9fc0e8", .82)
    # the cell: bars, a gate that stands open, a bench with a bear in stripes
    x0, x1, y0, y1, h = -6.55, -3.7, -3.95, -1.7, 2.7
    for x in np.arange(x0 + .1, x1, .22):
        if not -5.6 < x < -4.5:
            q.cyl((x, y1, 0), (x, y1, h), .028, "steel", "#ffc52e", 7)
    for y in np.arange(y0 + .1, y1, .22):
        q.cyl((x1, y, 0), (x1, y, h), .028, "steel", "#ffc52e", 7)
    for a, b in (((x0, y1), (x1, y1)), ((x1, y0), (x1, y1))):
        for z in (h, 2.25):
            q.cyl((*a, z), (*b, z), .04, "steel", "#ffc52e", 8)
    for k in range(6):                                     # the gate, open inwards
        q.cyl((-4.5, y1 - .06 - k * .2, .06), (-4.5, y1 - .06 - k * .2, 2.2), .024, "steel", "#ffc52e", 7)
    for z in (.10, 1.1, 2.2):
        q.cyl((-4.5, y1, z), (-4.5, y1 - 1.08, z), .03, "steel", "#ffc52e", 7)
    q.box(x0 + .05, x0 + .75, y0 + .05, y1 - .3, .36, .46, "wood", "#b9824a", .02)
    q.box(x0 + .05, x0 + .72, y0 + .1, y1 - .35, .46, .54, "fabric", "#5f8fd0", .03)
    beer_zit(q, x0 + .35, y0 + 1.2, .52, -PI / 2, 1.15)
    q.box(-5.3, -4.8, y0 + .02, y0 + .05, 1.4, 1.95, "glowpaint", rgb("#ffe9a8", .4), 0)          # a little window with bars and a moon
    for x in (-5.2, -5.05, -4.9):
        q.cyl((x, y0 + .08, 1.38), (x, y0 + .08, 1.97), .015, "steel", "#59636a", 5)
    g.binnen += [(x0, -5.65, y1 - .06, y1 + .06, 0., h, False), (-4.48, x1, y1 - .06, y1 + .06, 0., h, False), (x1 - .06, x1 + .06, y0, y1, 0., h, False), (x0, x0 + .75, y0, y1 - .3, 0., .5, True)]
    # the board: who has seen this cat? and drawings from the school
    q.box(3.1, 6.2, -3.99, -3.93, 1.05, 2.75, "wood", "#b9824a", .02)
    q.box(3.18, 6.12, -3.935, -3.92, 1.13, 2.67, "fabric", "#d8b07a", 0)
    q.box(3.4, 4.4, -3.92, -3.91, 1.30, 2.55, "paint", "#fff6dc", 0)
    ell(q, (3.9, -3.90, 1.88), (.30, .02, .27), "#e8923a", "paint", 18, 5)
    for e in (-1, 1):
        upright(q, np.array([(3.9 + e * .12, 2.08), (3.9 + e * .29, 2.02), (3.9 + e * .26, 2.30)][::e]), (), -3.895, .012, "paint", "#e8923a")
        ell(q, (3.9 + e * .11, -3.885, 1.94), (.035, .01, .045), "#1c1c20", "gloss", 8, 4)
        for v in (-.03, .03):
            q.pipe([(3.9 + e * .08, -3.882, 1.82), (3.9 + e * .36, -3.882, 1.82 + v * 1.6)], .006, "paint", "#fff6ec", 4)
    ell(q, (3.9, -3.882, 1.84), (.03, .01, .022), "#e86a8a", "gloss", 8, 4)
    words(q, "???", 3.9, -3.905, 1.44, .24, "#c8302f", .02)
    for k, (x, z, c, e) in enumerate(((4.85, 2.2, "#bfe4f4", "#ffd23f"), (5.55, 2.25, "#f6c8d4", "#4fb86a"), (4.95, 1.55, "#d8ecc0", "#e8362f"), (5.65, 1.5, "#fff0b8", "#3f8fd8"))):
        q.box(x - .28, x + .28, -3.92, -3.91, z - .22, z + .22, "paint", c, 0)
        ell(q, (x, -3.905, z), (.12, .008, .12), e, "paint", 12, 4)
        q.ball((x, -3.90, z + .19), .022, "gloss", "#e8362f", 7, 5)
    # a row of chairs, a dog, a hat stand with caps
    for k, c in enumerate(("#2f64b0", "#ffc52e", "#2f64b0")):
        x = 4.1 + k * .75
        q.box(x - .27, x + .27, -3.55, -3.0, .40, .46, "gloss", c, .03)
        q.box(x - .27, x + .27, -3.62, -3.55, .46, .92, "gloss", c, .03)
        for e in (-.2, .2):
            q.cyl((x + e, -3.45, 0), (x + e, -3.45, .4), .02, "steel", "#cfd6da", 6)
            q.cyl((x + e, -3.08, 0), (x + e, -3.08, .4), .02, "steel", "#cfd6da", 6)
    g.binnen.append((3.8, 5.9, -3.62, -3.0, 0., .46, True))
    hond(q, 3.35, -2.1, .025, 2.6)
    q.cyl((6.2, -3.4, 0), (6.2, -3.4, 1.8), .03, "wood", "#7a4a2c", 7)
    for a in range(3):
        c = (6.2 + .2 * math.cos(a * 2.1), -3.4 + .2 * math.sin(a * 2.1), 1.62)
        q.lathe([(.13, 0), (.15, .06), (.17, .10), (0, .13)], "fabric", "#1546b0", 14, c)
        q.lathe([(.135, .0), (.135, .035)], "gloss", GOLD, 14, c)
    plant_(q, 3.0, -3.6, r)


def plant_(q, x, y, r, col=WHITE, h=1.3):
    q.lathe([(0, 0), (.24, 0), (.30, .45), (.25, .45), (0, .40)], "gloss", col, 16, (x, y, .02))
    groen(q, (x - .42, y - .36, .5), (x + .42, y + .36, .4 + h), 120, r, .24, LOOF[0])


def ziekenzaal(g, q, r):
    """The hall of the hospital: tiles with coloured feet that lead to the beds, a tank of fish, a giraffe to see how tall he is,
    a skeleton that waves. The wall behind is at -5.8."""
    tegelvloer(q, -7.3, 7.3, -5.8, .3, "#ffffff", "#bfe8dc", .9)
    for s, c in ((-1, "#ff7fb0"), (1, "#3f8fd8")):
        l = curve([(s * .5, .1, 0), (s * 1.2, -1.2, 0), (s * 3.2, -2.0, 0), (s * 4.7, -2.4, 0)], 11)
        for k in range(1, 11):
            d = unit(l[k] - l[k - 1])
            f = Part()
            ell(f, (0, .0, 0), (.055, .10, .006), c, "gloss", 10, 3)
            ell(f, (0, -.13, 0), (.042, .045, .006), c, "gloss", 9, 3)
            q.put(f, [(l[k][0] - d[1] * .10 * (1 if k % 2 else -1), l[k][1] + d[0] * .10 * (1 if k % 2 else -1), .032)], math.atan2(d[1], d[0]) - PI / 2)
        balonnen(q, s * 6.05, -3.75, .98, 1.1, 5)
    # the tank: water that glows, sand, weed and seven fish
    x0, x1, y0, y1 = -6.9, -3.3, -5.75, -5.05
    q.box(x0, x1, y0, y1, 0, .75, "wood", "#c8935a", .03)
    for x in (x0 + .9, x0 + 1.8, x0 + 2.7):
        q.box(x - .01, x + .01, y1, y1 + .01, .08, .68, "paint", "#7a4a2c", 0)
    q.box(x0 + .05, x1 - .05, y0, y0 + .06, .78, 2.0, "glowpaint", rgb("#4fc0e8", .25), 0)
    q.box(x0 + .05, x1 - .05, y0 + .06, y1 - .06, .75, .86, "stone", "#f2dca0", .02)
    q.box(x0, x1, y0, y1, 2.0, 2.12, "gloss", "#2f8f7f", .02)
    for x in (x0, x1 - .06):
        for y in (y0, y1 - .06):
            q.box(x, x + .06, y, y + .06, .75, 2.0, "gloss", "#2f8f7f", 0)
    for k in range(7):
        x, z, c, e = x0 + .5 + k * .44, 1.1 + .22 * ((k * 5) % 4), ("#ff8a2e", "#ffd23f", "#e8362f", "#8a5fd0", "#ff7fb0", "#4fb86a", "#2f64b0")[k], 1 if k % 2 else -1
        ell(q, (x, y1 - .28 - .1 * (k % 3), z), (.14, .05, .085), c, "gloss", 14, 8)
        upright(q, np.array([(x - e * .12, z), (x - e * .25, z + .09), (x - e * .25, z - .09)][::e]), (), y1 - .27 - .1 * (k % 3), .02, "gloss", tone(c, 1.2))
        q.ball((x + e * .08, y1 - .23 - .1 * (k % 3), z + .02), .016, "gloss", "#16181c", 6, 4)
    groen(q, (x0 + .2, y0 + .1, .85), (x0 + .7, y1 - .15, 1.6), 40, r, .16)
    groen(q, (x1 - .8, y0 + .1, .85), (x1 - .3, y1 - .15, 1.45), 40, r, .16)
    g.binnen.append((x0, x1, y0, y1, 0., 2.1, False))
    # how tall is he? a giraffe on the wall with stripes beside its neck
    x, y = 3.4, -5.77
    geel, vlek = "#f6c445", "#b8702a"
    q.box(x - .10, x + .14, y, y + .05, .85, 2.55, "paint", geel, .02)
    ell(q, (x - .30, y + .03, .78), (.48, .05, .26), geel, "paint", 20, 6)
    for e in (-.66, -.48, -.10, .06):
        q.box(x + e - .045, x + e + .045, y, y + .05, .05, .75, "paint", geel, .01)
        q.box(x + e - .05, x + e + .05, y, y + .055, .03, .12, "paint", vlek, .01)
    ell(q, (x + .16, y + .04, 2.62), (.24, .06, .13), geel, "paint", 16, 6)
    for e in (-.02, .07):
        q.cyl((x + e, y + .04, 2.70), (x + e, y + .04, 2.90), .012, "paint", vlek, 5)
        q.ball((x + e, y + .04, 2.92), .03, "paint", vlek, 8, 5)
    q.ball((x + .16, y + .10, 2.67), .025, "gloss", "#16181c", 8, 5)
    for u, v, w in ((.02, 1.1, .07), (.05, 1.5, .06), (0, 1.9, .07), (.04, 2.25, .055), (-.5, .82, .10), (-.22, .86, .09), (-.35, .66, .08)):
        ell(q, (x + u, y + .052, v), (w, .012, w * 1.15), vlek, "paint", 10, 4)
    for k in range(14):
        z = .5 + k * .15
        q.box(x + .30, x + (.62 if k % 5 == 0 else .46), y, y + .03, z - .01, z + .01, "paint", ("#e8362f", "#3f8fd8", "#4fb86a")[k % 3], 0)
    # a skeleton of plastic on a stand, with a bow tie; it waves
    b, wit = Part(), "#fbf7ea"
    b.cyl((0, -.16, 0), (0, -.16, 1.75), .018, "steel", "#cfd6da", 6)
    b.cyl((0, -.16, .02), (0, -.16, .05), .24, "steel", "#cfd6da", 14)
    ell(b, (0, 0, 1.66), (.12, .13, .14), wit, "gloss", 16, 10)
    b.box(-.07, .07, .0, .11, 1.50, 1.56, "gloss", wit, .02)
    for e in (-1, 1):
        ell(b, (e * .048, .11, 1.67), (.034, .03, .04), "#22262a", "gloss", 9, 6)
        b.pipe([(e * .09, 0, .92), (e * .10, .02, .50), (e * .10, 0, .10)], .024, "gloss", wit, 7)
        ell(b, (e * .10, .06, .06), (.045, .11, .03), wit, "gloss", 9, 5)
        ell(b, (e * .10, .02, .50), (.04, .04, .04), wit, "gloss", 8, 5)
        b.pipe([(0, 0, 1.40), (e * .18, 0, 1.38)], .02, "gloss", wit, 6)
    b.pipe([(0, 0, 1.52), (0, -.02, 1.2), (0, 0, .94)], .026, "gloss", wit, 7)
    for k in range(4):
        b.pipe([(.15 * math.sin(a), .10 * math.cos(a), 1.34 - k * .085) for a in np.linspace(-2.6, 2.6, 12)], .013, "gloss", wit, 5)
    ell(b, (0, 0, .93), (.13, .07, .07), wit, "gloss", 12, 7)
    b.pipe([(-.18, 0, 1.38), (-.24, .04, 1.12), (-.20, .12, .90)], .018, "gloss", wit, 6)
    b.pipe([(.18, 0, 1.38), (.36, .05, 1.30), (.40, .10, 1.62)], .018, "gloss", wit, 6)
    for k in range(4):
        b.pipe([(.40, .10, 1.62), (.36 + k * .03, .11, 1.74)], .008, "gloss", wit, 4)
    for e in (-1, 1):
        upright(b, np.array([(0, 1.45), (e * .11, 1.51), (e * .11, 1.39)][::e]), (), .13, .03, "fabric", "#e8362f")
    q.put(b, [(6.6, -5.1, .02)], .35)
    g.binnen.append((6.3, 6.9, -5.4, -4.8, 0., 1.6, False))



def lijst():
    return [("Zaal", lambda: [("Zaal" + n, f()) for n, f in (("Orgelpijp", orgelpijp), ("Boekvleugel", boekvleugel), ("Trein", treintje), ("Wagon", wagon), ("Beerkop", beerkop), ("Beerarm", beerarm))])]
