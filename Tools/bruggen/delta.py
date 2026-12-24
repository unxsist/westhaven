"""De Deltaboog: a high white arch of two ribs that lean together. In each rib lies a gutter: on one side the lift runs through it, on the other
one climbs a stair with a slide beside it. On top a white terrace with a golden bell. Everything the same when turned half round.
Axes: x along the road, y to its right, z = 0 the deck where the ribs pass it. The measures below are those of IslandBruggen.cpp."""
from basis import *

HALF, HOOG, TOP, UIT, KROM = 120., 46., 3.05, 9.25, 1.5         # half the span at the deck, how high, half between the ribs up there, how far they go out, how
VOET = 28.                                                     # so far under the deck lies the water
WIT, WIT2, BLAUW, GEEL_, STAAL = "#f4f5f2", "#dfe5e8", "#2f7fbf", "#ffc83c", "#c9d0d4"
RAND = 7.9
REGENBOOG = ("#e8453c", "#f58a2c", "#ffc93c", "#5fb84f", "#2f9fd0", "#6f5fc8")


def hart(x):
    """The middle of the floor of a rib (the one with y > 0)."""
    x = np.asarray(x, float)
    return np.stack([x, TOP + UIT * (np.abs(x) / HALF) ** KROM, HOOG * (1 - (x / HALF) ** 2)], -1)


def assen(x):
    """Along the rib, to its right (level) and away from the floor."""
    d = unit(hart(x + .05) - hart(x - .05))
    r = np.stack([-d[:, 1], d[:, 0], np.zeros(len(d))], 1)
    r = unit(r)
    return d, r, np.cross(d, r)


def langs(x0, x1, stap=2.):
    n = max(2, int(math.ceil(abs(x1 - x0) / stap)))
    return np.linspace(x0, x1, n + 1)


def huidje(p, x, prof, mat, col, dicht=True, maat=None, smooth=True):
    """A profile (right, up; clockwise as one looks along) drawn along the rib: smooth along it, sharp at its corners."""
    H = hart(x)
    d, r, u = assen(x)
    m = np.ones(len(x)) if maat is None else maat
    n = len(prof)
    pts = [H + r * (a * m)[:, None] + u * (b * m)[:, None] for a, b in prof]
    for k in range(n if dicht else n - 1):
        p.sheet(np.stack([pts[k], pts[(k + 1) % n]], 1), mat, col, None, smooth)
    return pts


def dop(p, x, prof, mat, col, eind):
    """Closes the end of a rib with a convex profile."""
    H = hart(np.array([x, x]))
    d, r, u = assen(np.array([x, x]))
    P = H[0] + np.array([r[0] * a + u[0] * b for a, b in prof])
    f = np.array([(0, i, i + 1) for i in range(1, len(prof) - 1)])
    p.add(mat, P, f[:, ::-1] if eind else f, None, None, col)       # the profile runs clockwise as one looks along the rib


def spiegel(q):
    """The same on the other side of the road."""
    return Part().put(q, scale=[[1, -1, 1]])


def hek(p, a, b, n=2):
    """A railing of glass with a white rail from a to b, on the floor."""
    a, b = np.array(a, float), np.array(b, float)
    p.pipe([(*a, 1.12), (*b, 1.12)], .055, "verf", WIT, 8)
    lat(p, (*a, .58), (*b, .58), .04, .95, "glas", WHITE, (0, 0, 1), 0)
    for t in np.linspace(0, 1, n + 1):
        q = a * (1 - t) + b * t
        p.cyl((*q, 0), (*q, 1.12), .042, "verf", WIT, 8)


BINNEN, RONDOM = 9.9, [(-1.80, .95), (-1.40, 1.25), (1.40, 1.25), (1.80, .95), (1.80, -.15), (1.30, -1.45), (.45, -2.35), (-.45, -2.35), (-1.30, -1.45), (-1.80, -.15)]


def rib(lift=False):
    """Half a rib, from the terrace down to the water (x > 0, y > 0). Its gutter begins outside the terrace. For who climbs it ends on a level platform
    beside the deck; the ball of the lift runs a little further down, and there the inner edge is open."""
    p = Part()
    # under the terrace
    vlak = [(-1.80, -.10), (1.80, -.10), (1.80, -.15), (1.30, -1.45), (.45, -2.35), (-.45, -2.35), (-1.30, -1.45), (-1.80, -.15)]
    huidje(p, langs(3., BINNEN + .1, 1.), vlak, "verf", WIT)
    # clockwise as one looks along x: over the left edge, down inside, over the floor, up, over the right edge, and round below
    eind = HALF - .75 if lift else HALF
    x = langs(BINNEN, eind)
    goot = [(-1.80, .95), (-1.62, 1.05), (-1.50, 1.05), (-1.50, 0), (1.50, 0), (1.50, 1.05), (1.62, 1.05), (1.80, .95), (1.80, -.15), (1.30, -1.45), (.45, -2.35), (-.45, -2.35), (-1.30, -1.45), (-1.80, -.15)]
    huidje(p, x, goot, "verf", WIT)
    for q, e in ((x[0], False), (x[-1], True)):                              # the ends of both edges
        for r in (-1.65, 1.65):
            dop(p, q, [(r - .15, 0), (r - .15, 1.0), (r + .15, 1.0), (r + .15, 0)], "verf", WIT, e)
    if lift:
        x = langs(eind, HALF + 2.6, .6)
        huidje(p, x, [(-1.80, -.05)] + goot[3:], "verf", WIT)
        dop(p, x[-1], [(1.50, 0), (1.50, 1.0), (1.80, 1.0), (1.80, 0)], "verf", WIT, True)
        H, (d, r, u) = hart(x[-1:]), assen(x[-1:])
        lat(p, (H - r * 1.4 + u * .45)[0], (H + r * 1.4 + u * .45)[0], .85, .22, "verf", "#d8322b", tuple(d[0]), .04)
    # below that it is closed and grows thicker down to the water
    x = langs(HALF + 2.5 if lift else HALF, 155.5)
    dik = [(a, b - .9 * (b > 0)) for a, b in RONDOM]
    huidje(p, x, dik, "verf", WIT, maat=np.linspace(1., 1.5, len(x)))
    dop(p, x[0], dik, "verf", WIT, False)
    y = TOP + UIT
    if not lift:
        loft(p, [vierkant(HALF + 1.2, y, -2.6, 1.2, .9, .3), vierkant(HALF + 1.7, y, -.55, 1.95, 1.8, .35), vierkant(HALF + 1.7, y, -.03, 1.95, 1.86, .35)], "verf", WIT)
        p.box(HALF - .1, HALF + 3.55, y - 1.8, y + 1.75, -.05, .02, "verf", WIT2, .02)
        for a, b in (((HALF + .1, y + 1.7), (HALF + 3.4, y + 1.7)), ((HALF + 3.5, y + 1.6), (HALF + 3.5, y - 1.75))):
            hek(p, a, b)
    # a blue line along both flanks, and one of light on the edge: at night the arch is drawn in the sky
    x = langs(BINNEN, HALF)
    for i, c in enumerate(REGENBOOG):                        # by night both flanks burn in all colours, from the top down to the deck
        xx = np.linspace(BINNEN + (HALF - BINNEN) * i / 6, BINNEN + (HALF - BINNEN) * (i + 1) / 6, max(2, len(x) // 6 + 1))
        for s in (-1, 1):
            q = [(s * 1.80, .92), (s * 1.835, .92), (s * 1.835, .06), (s * 1.80, .06)]
            huidje(p, xx, q if s > 0 else q[::-1], "neon", rgb(c), True)
    for s in (-1, 1):
        q = [(s * 1.79, -.02), (s * 1.86, -.02), (s * 1.86, -.30), (s * 1.74, -.34)]
        huidje(p, x, q if s > 0 else q[::-1], "verf", BLAUW, True)
        q = [(s * 1.60, 1.045), (s * 1.60, 1.12), (s * 1.70, 1.12), (s * 1.70, 1.03)]
        huidje(p, x, q if s > 0 else q[::-1], "straal", rgb("#ffeccb", .7), True)
    return p


def trap():
    """What lies in the gutter on the climbing side: steps on the outside, a slide on the inside, a handrail between them."""
    p = Part()
    x = langs(6., HALF + .9, 1.)
    # the slide: a smooth half pipe in colour, from the terrace to the deck
    a = np.linspace(-PI * .5, PI * .5, 11)
    r = .66
    prof = [(-.80 + math.sin(t) * r, .72 - math.cos(t) * r) for t in a]
    H = hart(x)
    d, rr, u = assen(x)
    G = H.copy()                                                   # on the terrace it begins nearer to the middle, and it ends level on the platform
    t = np.clip((x - 6.) / 4.5, 0, 1)[:, None]
    G[:, 2] = np.maximum(G[:, 2], np.where(x < 11, HOOG - .02 - (np.maximum(x, 8.) - 8.) * .09, -1e3))
    G = G - rr * (1 - t) * .55
    pts = np.stack([G + rr * q[0] + u * q[1] for q in prof], 1)
    baan = np.linspace(0, len(REGENBOOG), len(x) - 1, endpoint=False).astype(int)
    C = np.array([rgb(REGENBOOG[i]) for i in baan], F)[:, None].repeat(len(prof) - 1, 1)
    p.sheet(pts, "gloss", C, None, True, flip=True)
    p.sheet(pts - u[:, None] * .05, "gloss", C, None, True)
    for s in (-1, 1):
        p.pipe(G + rr * (-.80 + s * r) + u * .74, .065, "gloss", "#ffffff", 8)
    # the steps: level treads, one for every 17 centimetres
    hx = lambda z: HALF * np.sqrt(np.maximum(0., 1 - z / HOOG))
    n = int(HOOG / .17)
    z = (np.arange(n) + 1) * .17
    z = z[hx(z) > 7.6]
    kl = [np.array(rgb(c)) for c in REGENBOOG]
    for i, h in enumerate(z):
        x0, x1 = float(hx(h)), float(hx(h - .17))                     # from this height out to the one below
        x1 = min(x1 + .05, x0 + 1.6)
        y = float(hart((x0 + x1) / 2)[1])
        p.box(x0, x1, y - .02, y + 1.47, h - .22, h, "verf", "#ffffff" if i % 8 else BLAUW, .012)
        if i % 2 == 0:
            p.box(x1 - .07, x1 + .012, y + .05, y + 1.40, h - .055, h + .008, "gloei", tuple(kl[(i // 16) % 6]), .008)
    m = (x > 9.) & (x < HALF - .3)
    p.pipe((H + rr * -.10 + u * .98)[m], .04, "staal", STAAL, 8)
    for i in np.nonzero(m)[0][::3]:
        p.cyl(H[i] - rr[i] * .10, H[i] - rr[i] * .10 + u[i] * .98, .03, "staal", STAAL, 8)
    return p


BOL, HOEP, VLOER, HART = 1.6, .55, -1.22, 1.72          # the glass ball: its radius, where its hoops run, its floor under its middle, its middle above the gutter


def spoor():
    """What lies in the gutter on the side of the lift: two rails for the hoops of the glass ball, sleepers and a rope over rollers."""
    p = Part()
    x = langs(BINNEN + .1, HALF + 2.4, 1.5)
    H = hart(x)
    d, r, u = assen(x)
    for s in (-1, 1):
        q = [(s * HOEP - .07, .05), (s * HOEP - .07, .12), (s * HOEP + .07, .12), (s * HOEP + .07, .05)]
        huidje(p, x, q, "staal", "#9aa4aa", True)
    p.pipe(H + u * .10, .022, "staal", "#6f777c", 6)
    for i in range(len(x)):
        lat(p, H[i] - r[i] * 1.2 + u[i] * .035, H[i] + r[i] * 1.2 + u[i] * .035, .24, .07, "verf", "#8b98a0", tuple(u[i]), .01)
    return p


def bordes():
    """Where one gets on: a white jetty between the deck and the platform of each rib, a gate of colours to it, and a beam under the road.
    x from the place where the ribs pass the deck, away from the middle of the arch; both sides alike."""
    b = Part()
    q = np.array([(-14.1, -.6), (-8.2, -.42), (8.2, -.42), (14.1, -.6), (14.1, -1.5), (8., -2.5), (-8., -2.5), (-14.1, -1.5)])
    upright(b, q, (), .9, 1.8, "verf", WIT)
    p = Part().put(b, yaw=PI / 2)
    y0, a, e = RAND - .06, -2.2, 3.75
    for lift in (False, True):
        f = Part()
        y1 = TOP + UIT - 1.78
        f.box(a, e, y0, y1, -.42, .0, "verf", WIT2, .03)
        for i in range(10):                                                  # its floor in planks
            x = a + .06 + i * .59
            f.box(x, x + .53, y0 + .05, y1 + .02, -.01, .03, "plank", tone("#c9a878", .94 + .06 * (i % 3)), .008)
        hek(f, (a + .05, y0 + .1), (a + .05, y1))
        hek(f, (e - .05, y0 + .1), (e - .05, y1))
        if lift:                                                             # a tongue to the door of the ball
            f.box(.15, 2.33, y1 - .1, 11.22, -.16, .03, "verf", WIT2, .03)
            for i in range(4):
                f.box(.18 + i * .54, .67 + i * .54, y1, 11.20, .02, .045, "plank", "#c9a878", .008)
            hek(f, (a + .05, y1 - .05), (.12, y1 - .05))
            hek(f, (2.36, y1 - .05), (e - .05, y1 - .05), 1)
        else:
            hek(f, (a + .05, y1 - .05), (.0, y1 - .05))
        for i, c in enumerate(REGENBOOG[:5]):                                # a rainbow to walk through: here it goes up
            t = np.linspace(0, PI, 29)
            R = 1.75 + i * .14
            w = np.stack([1.2 + np.cos(t) * R, np.full(29, y0 + .28), .02 + np.sin(t) * R * 1.45], 1)
            f.pipe(w, .074, "gloss", c, 8)
        p.merge(spiegel(f) if lift else f)
    return p


def kroon():
    """The terrace on top: a long white oval, glass round it, four white fins that carry a roof like a shell with the bell under it."""
    p = Part()
    n = 56
    a = np.arange(n) / n * 2 * PI
    def ovaal(rx, ry, z):
        c, s = np.cos(a), np.sin(a)
        return np.stack([np.sign(c) * np.abs(c) ** .8 * rx, np.sign(s) * np.abs(s) ** .8 * ry, np.full(n, z)], 1)
    loft(p, [ovaal(3.0, .8, -3.0), ovaal(6.6, 3.0, -2.2), ovaal(9.2, 5.0, -.9), ovaal(9.7, 5.55, -.35), ovaal(9.7, 5.55, -.02)], "verf", WIT, False, True)
    vloer = ovaal(9.7, 5.55, 0.)
    p.plate(vloer[:, :2], (), .02, .06, "plank", "#d8bd92")
    p.plate(ster(2.6, .55, 8), (), .035, .02, "verf", BLAUW)
    p.plate(ster(1.5, .5, 8, PI / 8), (), .045, .02, "goud", WHITE)
    f = np.array([(0, i + 1, i) for i in range(1, n - 1)])
    p.add("verf", ovaal(3.0, .8, -3.0), f, None, None, WIT)
    # the glass, open where the ribs arrive (four places)
    rnd = ovaal(9.45, 5.3, 0.)
    open_ = lambda q: abs(q[0]) > 6.0 and abs(abs(q[1]) - 3.1) < 1.62
    for i in range(n):
        A, B = rnd[i], rnd[(i + 1) % n]
        if open_((A + B) / 2):
            continue
        lat(p, A + [0, 0, .58], B + [0, 0, .58], .04, .95, "glas", WHITE, (0, 0, 1), 0)
        p.pipe([A + [0, 0, 1.1], B + [0, 0, 1.1]], .055, "verf", WIT, 8)
        if i % 2 == 0:
            p.cyl(A, A + [0, 0, 1.1], .04, "verf", WIT, 8)
    # fins: they grow out of the edge and bow towards each other
    for sx in (-1, 1):
        for sy in (-1, 1):
            t = np.linspace(0, 1, 15)
            pad = np.stack([sx * (3.9 - 2.7 * t ** 1.7), sy * (5.1 - 3.9 * t ** 1.9), .0 + 7.6 * np.sin(t * PI / 2) ** .9], 1)
            pr = np.array([(-.10, -.55), (.10, -.55), (.16, 0), (.10, .55), (-.10, .55), (-.16, 0)])
            p.sweep(pad, pr, "verf", WIT, up=(sx * 1., sy * 1., 0), scale=1 - .55 * t)
            p.pipe(pad + [sx * .02, sy * .02, 0] + np.array([sx, sy, 0]) * .30, .03, "straal", rgb("#ffe6bd", .7), 6)
    # the roof: a shell of ribs, gold underneath
    m, k = 64, 14
    U = np.linspace(0, 2 * PI, m + 1)
    V = np.linspace(0, 1, k + 1)
    u, v = np.meshgrid(U, V, indexing="ij")
    golf = 1 + .07 * np.cos(u * 16) * v
    R = np.stack([np.cos(u) * 3.1 * v * golf, np.sin(u) * 3.1 * v * golf, 8.55 - 1.45 * v ** 2.1 + .10 * np.cos(u * 16) * v], 2)
    p.sheet(R, "verf", WIT, None, True, flip=False)
    p.sheet(R - [0, 0, .09], "goud", WHITE, None, True, flip=True)
    p.pipe(R[:-1, -1] - [0, 0, .04], .06, "straal", rgb("#ffe6bd", .8), 6, True)
    p.lathe([(.34, 0), (.30, .25), (.12, .5), (.10, 1.3), (.22, 1.45), (.26, 1.65), (.18, 1.85), (.05, 2.0), (.03, 3.2), (.001, 3.25)], "goud", WHITE, 20, (0, 0, 8.45))
    p.cyl((0, 0, 7.9), (0, 0, 8.5), .16, "goud", WHITE, 14)
    p.box(-.12, .12, -1.35, 1.35, 7.62, 7.86, "goud", WHITE, .05)
    for s in (-1, 1):
        p.box(-.09, .09, s * 1.28 - .06, s * 1.28 + .06, 6.75, 7.7, "goud", WHITE, .02)
    return p


def bel():
    """The bell itself, hanging from its axle at the origin."""
    p = Part()
    prof = [(.05, -.10), (.34, -.13), (.50, -.30), (.56, -.62), (.62, -1.02), (.78, -1.36), (.98, -1.62), (1.02, -1.74), (.95, -1.78), (.80, -1.66), (.56, -1.30), (.46, -.70), (.30, -.32), (.001, -.28)]
    p.lathe(prof[::-1], "goud", WHITE, 40)                                # from the lip up: a lathe is seen from outside when it climbs
    for z, r in ((-.42, .545), (-1.12, .665), (-1.50, .90)):
        p.pipe(np.stack([np.cos(np.arange(40) / 40 * 2 * PI) * r, np.sin(np.arange(40) / 40 * 2 * PI) * r, np.full(40, z)], 1), .028, "goud", WHITE, 6, True)
    p.box(-.10, .10, -1.24, 1.24, -.08, .12, "goud", WHITE, .04)
    p.cyl((0, 0, -.3), (0, 0, -1.62), .035, "staal", "#4a4f54", 8)
    p.ball((0, 0, -1.72), .16, "staal", "#4a4f54", 14, 8)
    for s in (-1, 1):                                                  # an arm on each side with a rope on it
        p.box(-.05, .05, s * 1.36 - .05, s * 1.36 + .05, -.05, .05, "goud", WHITE, .01)
    return p


def beltouw():
    """A rope with a knot of wool in red and white, hanging down from the origin."""
    p = Part()
    p.pipe([(0, 0, 0), (0, 0, -6.3)], .03, "touw", WHITE, 8)
    for i in range(6):
        p.cyl((0, 0, -5.4 - i * .13), (0, 0, -5.53 - i * .13), .062, "verf", ("#d8322b", "#f6f2e8")[i % 2], 12)
    p.ball((0, 0, -6.35), .11, "verf", "#d8322b", 12, 8)
    return p


def cabine():
    """The lift: a glass ball with a red floor and a bench. Its middle at the origin; it stays level. Open towards the terrace (x-) and towards the road
    (y+), as it hangs in the rib with x > 0, y < 0. Two hoops roll round it (Hoepel)."""
    p = Part()
    n, m = 60, 34
    u = np.linspace(0, 2 * PI, n + 1)
    v = np.linspace(-1.02, PI / 2, m + 1)
    U, V = np.meshgrid(u, v, indexing="ij")
    G = np.stack([np.cos(V) * np.cos(U), np.cos(V) * np.sin(U), np.sin(V)], 2) * (BOL - .06)
    M = (G[:-1, :-1] + G[1:, 1:]) / 2
    deur = (M[..., 2] < .92) & (((M[..., 0] < 0) & (np.abs(M[..., 1]) < .50)) | ((M[..., 1] > 0) & (np.abs(M[..., 0]) < .62)))
    for i in range(n):
        for j in range(m):
            if not deur[i, j]:
                p.sheet(G[i:i + 2, j:j + 2], "glas", WHITE, None, True, two=True)
    z = VLOER
    r = math.sqrt((BOL - .06) ** 2 - z * z)
    p.lathe([(.001, -BOL + .10), (.45, -BOL + .16), (.80, -BOL + .30), (r - .02, z - .06), (r + .03, z - .02), (r + .03, z + .05), (r - .06, z + .07), (.001, z + .07)], "gloss", "#d8322b", 44)
    p.plate(circle(0, 0, r - .10, 36), (), z + .075, .02, "verf", "#f2d9a8")
    a = np.linspace(math.radians(-62), math.radians(20), 13)                 # a bench along the side where there is no door
    for h, w, c in ((.46, .34, "#ffc83c"), (.40, .30, "#b8791c")):
        out = np.vstack([np.stack([np.cos(a), np.sin(a)], 1) * 1.36, np.stack([np.cos(a), np.sin(a)], 1)[::-1] * (1.36 - w)])
        p.plate(out, (), z + h, .06, "gloss", c)
    for t in a[::4]:
        p.cyl((math.cos(t) * 1.1, math.sin(t) * 1.1, z + .05), (math.cos(t) * 1.15, math.sin(t) * 1.15, z + .36), .035, "goud", WHITE, 8)
    p.lathe([(.001, BOL - .10), (.42, BOL - .12), (.46, BOL - .06), (.30, BOL + .06), (.001, BOL + .10)], "gloss", "#d8322b", 30)
    p.cyl((0, 0, BOL - .22), (0, 0, BOL - .12), .22, "straal", rgb("#ffe6bd", .8), 18)
    for c, q in (((-1, 0), .54), ((0, 1), .66)):                             # frames of brass round both doors
        t = np.concatenate([np.linspace(z + .1, .55, 8), .55 + .36 * np.sin(np.linspace(0, PI, 15))[1:-1], np.linspace(.55, z + .1, 8)])
        w = np.concatenate([np.full(8, -q), -q * np.cos(np.linspace(0, PI, 15))[1:-1], np.full(8, q)])
        d = np.sqrt(np.maximum(.01, (BOL - .04) ** 2 - t ** 2 - w ** 2))
        p.pipe(np.stack([c[0] * d + (w if c[0] == 0 else 0), c[1] * d + (w if c[1] == 0 else 0), t], 1), .036, "goud", WHITE, 8)
    k = np.arange(40) / 40 * 2 * PI
    e = np.stack([np.cos(k), np.sin(k), np.zeros(40)], 1) * (BOL - .03)
    ok = ~(((e[:, 0] < 0) & (np.abs(e[:, 1]) < .56)) | ((e[:, 1] > 0) & (np.abs(e[:, 0]) < .68)))
    i0 = int(np.nonzero(ok & ~np.roll(ok, 1))[0][0])
    rij = []
    for i in range(41):
        j = (i0 + i) % 40
        if ok[j] and i < 40:
            rij.append(e[j])
        elif len(rij) > 1:
            p.pipe(np.array(rij), .03, "goud", WHITE, 6)
            rij = []
        else:
            rij = []
    return p


def hoepel():
    """The two hoops that roll over the rails, striped red and white, so that one sees them turn."""
    p = Part()
    n = 48
    k = np.arange(n + 1) / n * 2 * PI
    R = math.sqrt(BOL ** 2 - HOEP ** 2)
    for s in (-1, 1):
        for i in range(n):
            pts = np.stack([np.cos(k[i:i + 2]) * (R + .06), np.full(2, s * HOEP), np.sin(k[i:i + 2]) * (R + .06)], 1)
            p.pipe(pts, .068, "gloss", "#d8322b" if (i // 6) % 2 else "#fbf8f0", 10, caps=False)
    for i in range(0, n, 12):
        x, z = np.cos(k[i + 3]) * (R + .05), np.sin(k[i + 3]) * (R + .05)
        p.cyl((x, -HOEP, z), (x, HOEP, z), .035, "goud", WHITE, 8)
    return p


def voet():
    """Where a rib stands in the water: a round foot of blue stone, a white collar, a ring of rubber for boats and a lamp. z = 0 the water."""
    p = Part()
    p.lathe([(6.2, -14.), (6.0, -1.), (5.6, .55), (5.2, .95), (.001, 1.0)], "steenblok", "#aebcc4", 44, hard=25)
    p.lathe([(4.4, .9), (4.3, 1.6), (3.7, 2.1), (.001, 2.15)], "verf", WIT, 44)
    p.lathe([(4.42, 1.12), (4.50, 1.16), (4.50, 1.34), (4.40, 1.38)], "verf", BLAUW, 44)
    a = np.arange(24) / 24 * 2 * PI
    for t in a:
        p.cyl((math.cos(t) * 6.02, math.sin(t) * 6.02, -.6), (math.cos(t) * 5.9, math.sin(t) * 5.9, .42), .20, "verf", "#30353a" if int(round(t / (2 * PI) * 24)) % 4 else GEEL_, 10)
    for s in (-1, 1):
        p.cyl((0, s * 4.9, .9), (0, s * 4.9, 2.6), .10, "verf", "#d8322b", 10)
        p.lathe([(.16, 0), (.22, .1), (.22, .42), (.10, .56), (.001, .6)], "straal", rgb("#ff6a4a" if s > 0 else "#6affa0", .9), 14, (0, s * 4.9, 2.6))
    return p


def dek(kleuren=REGENBOOG[:3]):
    """Six metres of deck: a slim white wing with its belly towards the water, a kerb and a railing with panes in the colours of the rainbow under a white rail that waves."""
    p = Part()
    L = 6.
    q = np.array([(-7.9, .10), (-7.9, -.18), (-6.4, -.62), (-3.4, -1.45), (3.4, -1.45), (6.4, -.62), (7.9, -.18), (7.9, .10), (7.05, .10), (7.05, -.04), (-7.05, -.04), (-7.05, .10)])
    for k in range(len(q)):
        a, b = q[k], q[(k + 1) % len(q)]
        p.sheet([[(-3, a[0], a[1]), (-3, b[0], b[1])], [(3, a[0], a[1]), (3, b[0], b[1])]], "verf", WIT if k not in (0, 6) else BLAUW, None, False, flip=True)
    for s in (-1, 1):
        y = s * 7.64
        for i in range(3):
            x = -2. + i * 2.
            p.box(x - .95, x + .95, y - .012, y + .012, .22, 1.02, "gloss", kleuren[i], 0)
            p.box(x + .96, x + 1.04, y - .05, y + .05, .08, 1.10, "verf", WIT, .01)
        t = np.linspace(-3, 3, 13)
        p.pipe(np.stack([t, np.full(13, y), 1.17 + .07 * np.sin(t / L * 2 * PI)], 1), .055, "verf", WIT, 8, caps=False)
        p.box(-3, 3, y - .03, y + .03, .10, .16, "straal", rgb("#bfe4ff", .45), 0)
    return p


def juk():
    """The head of a pier: two white arms that open like a flower under the deck. Its foot 6 metres below the deck."""
    p = Part()
    for s in (-1, 1):
        t = np.linspace(0, 1, 13)
        pad = np.stack([np.zeros(13), s * (.55 + 5.6 * t ** 1.8), -6. + 5.1 * t ** .8], 1)
        rond = [(math.cos(k / 12 * 2 * PI) * .95, math.sin(k / 12 * 2 * PI) * .62) for k in range(12)]
        p.sweep(pad, np.array(rond), "verf", WIT, up=(1, 0, 0), scale=1 - .35 * t)
    p.box(-.9, .9, -6.9, 6.9, -1.0, -.62, "verf", WIT, .08)
    return p


def paal():
    """And its shaft, one metre long."""
    p = Part()
    p.lathe([(1.35, -1.), (1.25, 0.)], "verf", WIT, 28)
    p.lathe([(1.25, 0.), (.001, 0.)], "verf", WIT, 28)
    return p


def mast():
    """At both ends: two slender masts that lean out over the road with a pennant of light."""
    p = Part()
    t = np.linspace(0, 1, 17)
    pad = np.stack([-1.2 * t ** 2, np.zeros(17), 15. * t], 1)
    rond = np.array([(math.cos(k / 10 * 2 * PI) * .34, math.sin(k / 10 * 2 * PI) * .34) for k in range(10)])
    p.sweep(pad, rond, "verf", WIT, up=(0, 1, 0), scale=1 - .72 * t)
    p.lathe([(1.0, -1.5), (1.0, .35), (.8, .6), (.001, .62)], "steenblok", "#aebcc4", 24)
    p.pipe(pad[3:] + [.33, 0, 0] * (1 - .72 * t[3:, None]), .03, "straal", rgb("#bfe4ff", .8), 6)
    p.ball(pad[-1] + [0, 0, .15], .22, "goud", WHITE, 14, 8)
    return p


DELEN = dict(BoogRibR=rib, BoogRibL=lambda: spiegel(rib(True)), BoogTrap=trap, BoogSpoor=lambda: spiegel(spoor()), BoogBordes=bordes, BoogKroon=kroon, BoogBel=bel, BelTouw=beltouw, Cabine=cabine, Hoepel=hoepel,
             BoogVoet=voet, DekDelta=dek, DekDelta2=lambda: dek(REGENBOOG[3:]), JukDelta=juk, PaalDelta=paal, MastDelta=mast)
LOOSE = ("Cabine", "Hoepel")
