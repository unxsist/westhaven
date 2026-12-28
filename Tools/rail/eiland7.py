"""The three signs in the sky (round eight, step 2): what tells from two kilometres out at sea which island is which, and by night too, because half of each is the paint that
shines by itself after dark. A silver airship at its mast for the airport, a giant football on four lines over the entrance of the stadium, a bunch of balloons as large as houses out of
a present on the hill of the fair. IslandKleed.inl puts them down (KleedSkyline), with what is solid about them."""
from eiland import *

LANG, BUIK, MASTTOP = 84., 11.5, 44.                            # the airship: how long, how thick; how high its nose hangs over the grass


def straal(x):
    """How thick the airship is so many metres behind its nose."""
    u = np.clip(np.asarray(x, float) / LANG, 0, 1); f = lambda t: t ** .5 * (1 - t) ** .60
    return BUIK * f(u) / f(.5 / 1.1)


def schip(p):
    """The airship. Its nose is at (0, 0, 0), it lies along -x."""
    n = 52; X = LANG * (1 - np.cos(np.linspace(0, PI, 58))) / 2; R = np.maximum(straal(X), .03); a = np.arange(n) * 2 * PI / n + PI / n
    def kleur(u, v, m):
        h = math.degrees(math.atan2(m[2], abs(m[1])))
        return "#e9a13a" if m[0] > -2.6 or m[0] < -LANG + 3 else TEAL if h < -38 else ORANGE if h < -27 else WIT
    loft(p, [np.column_stack([np.full(n, -x), r * np.cos(a), r * np.sin(a)]) for x, r in zip(X, R)], "nacht", kleur, False)
    b = np.linspace(0, 2 * PI, 49)[:-1]
    for x in (9., 20., 31.5, 43.5, 55., 65.):                          # the hoops of its frame under the skin
        r = float(straal(x)) + .015; p.pipe([(-x, r * math.cos(k), r * math.sin(k)) for k in b], .10, "lak", "#cfd8da", 5, True)
    # a star on both sides, bent along with the skin
    o = ster(5.4); rim = np.array([o[i] * (1 - s) + o[(i + 1) % 10] * s for i in range(10) for s in (0, .25, .5, .75)])
    for s in (-1, 1):
        P = []
        for t in (.002, .25, .5, .75, 1.):
            ring = []
            for x, z in rim * t:
                r = float(straal(35. - s * x)) + .09; e = (z + 1.2) / r; ring.append((-35. + s * x, s * r * math.cos(e), r * math.sin(e)))
            P.append(ring)
        P = np.array(P); k = np.cross(P[2, 0] - P[1, 0], P[1, 1] - P[1, 0]); p.sheet(P, "nacht", GEEL, None, True, closed_v=True, flip=float(k[1]) * s < 0)
    # four fins, and what steers it at the end of each
    for k in range(4):
        q = Part()
        for x0, x1, x2, x3, h0, h1, c in ((-61., -73.5, -74.2, -67.5, 4.5, 13.4, ORANGE), (-74.0, -80.2, -79.4, -74.7, 1.9, 12.9, TEAL)):
            Z = np.linspace(0, 1, 7); W = vleugel(9); rg = []
            for t in Z:
                n0, n1 = x0 + (x3 - x0) * t, x1 + (x2 - x1) * t; c_ = n0 - n1; d = (.62 if c == ORANGE else .42) * (1 - .45 * t); rg.append([(n0 - u * c_, (v - .20) * d * 1.2, h0 + (h1 - h0) * t) for u, v in W])
            loft(q, rg, "nacht" if c == ORANGE else "lak", lambda u, v, m, c=c: WIT if u > .84 else c)
        p.put(q, R=rotx(k * PI / 2))
    # the cabin with its windows, and two engines on arms
    q = Part(); r = [(-29.0, .25, .5), (-29.6, 1.0, 1.25), (-31.0, 1.5, 1.6), (-34., 1.65, 1.75), (-41., 1.65, 1.75), (-44., 1.35, 1.5), (-46.2, .5, .8)]
    e = np.linspace(0, 2 * PI, 25)[:-1]; sq = lambda t: np.sign(t) * np.abs(t) ** .55
    loft(q, [np.column_stack([np.full(24, x), h * sq(np.cos(e)), v * sq(np.sin(e))]) for x, h, v in r], "lak", lambda u, v, m: TEAL if m[2] < -.55 else WIT)
    for s in (-1, 1):
        for i in range(8):
            x = -33.2 - i * 1.28; q.box(x - .48, x + .48, s * 1.62 - .06, s * 1.62 + .06, -.28, .78, "nacht", "#ffe6a8", .04)
    for y in (-.62, .62):
        q.box(-30.25, -30.05, y - .52, y + .52, -.10, .85, "nacht", "#ffe6a8", .04)
    p.put(q, [(0, 0, -BUIK - .75)])
    m = Part(); schroef(m, 2.5)
    for s in (-1, 1):
        g = np.array([-49.5, s * 9.6, -9.0]); g2 = np.array([-49.5, s * 7.2, -7.4])
        turned(p, [(.04, -2.6), (.50, -2.2), (.82, -1.2), (.90, .1), (.80, 1.0), (.45, 1.35), (.04, 1.36)], tuple(g), "x", "lak", ORANGE, 24)
        p.cyl(tuple(g), tuple(g2), .24, "chroom", WHITE, 12); p.cyl(tuple(g + [-1.4, 0, 0]), tuple(g2 + [-1.8, 0, .1]), .14, "chroom", WHITE, 10)
        p.put(m, [tuple(g + [1.3, 0, 0])], R=rotx(.5 * s))
    # ropes from the tail and the belly down to weights in the grass: so it does not swing round
    for x, y in ((-62., -17.), (-62., 17.), (-26., -15.), (-26., 15.)):
        r = float(straal(-x)); t = np.array([x, math.copysign(r * .80, y), -r * .60]); w = np.array([x + (-4 if x < -40 else 4), y, -MASTTOP + .9])
        p.pipe([t * (1 - k) + w * k - [0, 0, 1.6 * 4 * k * (1 - k)] for k in np.linspace(0, 1, 9)], .07, "chroom", "#c9ced0", 6)
        turned(p, [(1.5, -1.6), (1.5, -.25), (1.3, 0), (.02, .02)], tuple(w), "z", "beton", GEEL, 24)


def mast(p):
    """The mast it is tied to: a red and white lattice of 41 m on a round floor, and a ring at the top that catches the nose at (0, 0, 44)."""
    H = 41.; half = lambda z: 3.4 - 2.5 * (z / H) ** .8; Zs = [0, 5.2, 10.2, 15., 19.6, 24., 28.2, 32.2, 36.4, H]
    turned(p, [(9.0, -.8), (9.0, .10), (8.8, .22), (.02, .22)], (0, 0, 0), "z", "steen", "#d8d2c4", 56)
    for a, b, i in zip(Zs, Zs[1:], range(99)):
        c = ROOD if i % 2 == 0 else WIT; h0, h1 = half(a), half(b); K0 = [(sx * h0, sy * h0, a) for sx, sy in ((1, 1), (-1, 1), (-1, -1), (1, -1))]; K1 = [(sx * h1, sy * h1, b) for sx, sy in ((1, 1), (-1, 1), (-1, -1), (1, -1))]
        for k in range(4):
            p.cyl(K0[k], K1[k], .21, "lak", c, 10); p.cyl(K1[k], K1[(k + 1) % 4], .10, "lak", c, 8); p.cyl(K0[k], K1[(k + 1) % 4], .08, "lak", c, 6); p.cyl(K0[(k + 1) % 4], K1[k], .08, "lak", c, 6)
    turned(p, [(.02, H - .1), (2.5, H - .1), (2.7, H + .05), (2.7, H + .22), (.02, H + .22)], (0, 0, 0), "z", "lak", TEAL, 36)
    for k in range(12):
        a = k * PI / 6; p.cyl((2.55 * math.cos(a), 2.55 * math.sin(a), H + .2), (2.55 * math.cos(a), 2.55 * math.sin(a), H + 1.2), .05, "chroom", WHITE, 8)
    p.pipe([(2.55 * math.cos(a), 2.55 * math.sin(a), H + 1.2) for a in np.linspace(0, 2 * PI, 37)[:-1]], .06, "chroom", WHITE, 8, True)
    p.cyl((.9, 0, H + .2), (.9, 0, MASTTOP), .34, "ijzer", "#3a3f45", 16); p.cyl((.9, 0, MASTTOP), (-.35, 0, MASTTOP), .30, "ijzer", "#3a3f45", 16, .62); p.ball((.9, 0, MASTTOP + .1), .46, "nacht", ROOD, 16, 10)
    p.cyl((0, 0, .2), (0, 0, H), .30, "chroom", "#c9ced0", 12)            # the pipe the ropes run through


STRAAL = 21.


def reuzebal(p):
    """The giant ball, its middle at (0, 0, 0). White paint that shines after dark: by night it is the moon of the stadium, with the patches of a football."""
    voetbal(p, (0, 0, 0), STRAAL, rotz(.4) @ rotx(.35), "nacht", 88, 44)


def ballon(p, at, r, c, naar, kind=0):
    """One balloon, its middle at 'at', on a string to 'naar'."""
    at = np.array(at, float); naar = np.array(naar, float); d = unit(at - naar); u = unit(np.cross([0, 1, 0], d)); w = np.cross(d, u); R = np.column_stack([u, w, d]); q = Part()
    if kind == 1:                                                       # a star, as fat as a cushion
        o = ster(1.35, .52, turn=0.); rim = np.array([o[i] * (1 - s) + o[(i + 1) % 10] * s for i in range(10) for s in (0, .34, .67)]); rg = []
        for s in np.linspace(-1, 1, 11):
            k = max(.03, (1 - abs(s) ** 2.4)) ** .5; rg.append([(x * (.18 + .82 * k), s * .52, z * (.18 + .82 * k)) for x, z in rim])
        loft(q, rg, "nacht", c); low = -1.09
    else:
        t = np.linspace(0, PI, 25); prof = [(max(.012, math.sin(k)) * (1 - .13 * (1 - math.cos(k)) * .5 * 1.), math.cos(k) * (1. if k < PI / 2 else 1.22)) for k in t]
        turned(q, [(a, b) for a, b in prof][::-1], (0, 0, 0), "z", "nacht", c, 44); low = -1.22
    q.cyl((0, 0, low + .02), (0, 0, low - .11), .035, "nacht", c, 12, .10)
    p.put(q, [tuple(at)], R=R, scale=r)
    a = at + d * (low - .05) * r; p.pipe([a * (1 - k) + naar * k - [0, 0, 1.1 * 4 * k * (1 - k)] for k in np.linspace(0, 1, 9)], .075, "lak", WIT, 6)


TROS = ((0, 0, 73, 7.4, GEEL, 1), (-13.5, 3, 62, 6.4, TEAL, 0), (12.5, -4, 61, 6.6, "#ff4d8d", 0), (3, 13.5, 58.5, 6.0, GEEL, 0), (-2.5, -13.5, 57.5, 6.2, "#8a4fd0", 0),
        (-15.5, -10.5, 48.5, 5.2, "#7fd34a", 0), (15.5, 9.5, 47, 5.3, BLAUW, 0), (-12, 14, 46, 5.0, ROOD, 0), (13, -16, 45, 4.9, WIT, 0), (0, 1, 46, 5.6, ORANGE, 0))


def ballonnen(p):
    """The present and what flies out of it."""
    c, h = "#ff4d8d", 6.4
    p.box(-4, 4, -4, 4, -1.6, h - 1.5, "lak", c, .12); p.box(-4.35, 4.35, -4.35, 4.35, h - 1.5, h, "lak", "#ff76a8", .14)
    for a, b in ((0, 0), (PI / 2, 0)):
        q = Part(); q.box(-.75, .75, -4.06, 4.06, -1.5, h - 1.5, "nacht", GEEL, .03); q.box(-.75, .75, -4.41, 4.41, h - 1.52, h + .06, "nacht", GEEL, .03); p.put(q, R=rotz(a))
    for k in range(4):                                                  # the bow
        q = Part(); t = np.linspace(0, 1, 23); path = np.stack([2.9 * np.sin(PI * t) ** .8 * (1 - .0 * t) + .1, 0 * t, .15 + 2.6 * np.sin(PI * t) * (t - .15) * 1.25 + .35 * np.sin(PI * t)], 1)
        q.sweep(path, [(-.72, -.05), (.72, -.05), (.72, .05), (-.72, .05)], "nacht", GEEL, True, hard=50); p.put(q, [(0, 0, h)], R=rotz(k * PI / 2 + PI / 4))
    p.ball((0, 0, h + .55), .75, "nacht", GEEL, 20, 12)
    for x, y, z, r, k, s in TROS:
        ballon(p, (x, y, z), r, k, (x * .02, y * .02, h + .9), s)


LOOSE = ("EilLuchtschip", "EilMast", "EilReuzebal", "EilTros")


def make(parts, seats):
    schip(parts["EilLuchtschip"]); mast(parts["EilMast"]); reuzebal(parts["EilReuzebal"]); ballonnen(parts["EilTros"])


def views(parts, out):
    P = parts
    look_at(scene([(P["EilMast"], (0, 0, 0)), (P["EilLuchtschip"], (0, 0, MASTTOP))]), {"schip_zij": ((-42, -92, 2.4), (-40, 0, 38), 72), "schip_voor": ((48, -52, 2.4), (-16, 0, 34), 66), "schip_onder": ((-58, -34, 2.4), (-40, 0, 36), 80)}, out, ground=0)
    look_at(scene([(P["EilReuzebal"], (0, 0, 60))]), {"reuzebal": ((-90, -60, 2.4), (0, 0, 56), 46)}, out, ground=0)
    look_at(scene([(P["EilTros"], (0, 0, 0))]), {"tros": ((-78, -58, 2.4), (0, 0, 40), 66), "tros_doos": ((-15, -12, 2.0), (0, 0, 7), 74)}, out, ground=0)
