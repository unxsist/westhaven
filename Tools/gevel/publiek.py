"""What a city has one of: town hall, library, cinema, theatre, school, police, fire station, museum, market hall, church, hospital."""
from bouw import *
from blokken import krul_


def beeldje(p, x, y, z, s=1.0, col=STONE, arm=True):
    """A stone figure for a niche or a parapet."""
    q = Part()
    q.lathe([(0, 0), (.34, 0), (.30, .1), (.24, .5), (.20, .95), (.25, 1.15), (.24, 1.35), (.10, 1.48), (0, 1.5)], "stone", col, 14)
    ell(q, (0, 0, 1.68), (.13, .14, .17), col, "stone", 12, 8)
    if arm:
        q.pipe(curve([(.22, 0, 1.3), (.42, .1, 1.45), (.40, .15, 1.8)], 7), .055, "stone", col, 6)
        q.pipe(curve([(-.22, 0, 1.3), (-.34, .12, 1.05), (-.16, .24, .95)], 7), .055, "stone", col, 6)
    p.put(q, [(x, y, z)], 0, s)


def stadhuis():
    """The town hall on the market: red brick with bands of stone, stepped gables, a balcony for the mayor, and a tower with a clock
    whose little doors open when it strikes."""
    w, d = 31.4, 21.8
    g = Gebouw("Stadhuis", w, d, 61)
    p, rng = g.p, g.rng
    mat, col, tr = "baksteen", BRICKS["rood"], "#f1e4c8"
    fo = 3.0                                               # the wings lie three metres behind the tower
    H, S = 5.2, 4.2
    b = 8.4
    # a stairway up to the door
    dorp = .96
    treden(p, -3.6, 3.6, 6, .16, .34, 0., "#cfc6b4", True)
    for s in (-1, 1):                                      # lions on both sides of it
        x = s * 3.8
        p.box(x - .55, x + .55, .9, 2.5, 0, 1.25, "stone", tr, .04)
        q = Part()
        ell(q, (0, -.15, .42), (.30, .55, .34), "#e8d6ae", "stone", 16, 9)
        ell(q, (0, .42, .72), (.34, .30, .38), "#d8b878", "stone", 16, 9)
        ell(q, (0, .56, .74), (.22, .22, .24), "#e8d6ae", "stone", 14, 8)
        for e in (-1, 1):
            ell(q, (e * .20, .60, .12), (.10, .26, .12), "#e8d6ae", "stone", 10, 6)
            ell(q, (e * .20, .44, 1.04), (.08, .05, .09), "#d8b878", "stone", 8, 5)
            ell(q, (e * .08, .76, .80), (.028, .02, .035), "#1c1c20", "gloss", 6, 4)
        ell(q, (0, .78, .70), (.05, .04, .035), "#4a3020", "gloss", 8, 5)
        q.pipe(curve([(0, -.66, .3), (.12, -.9, .5), (.05, -.8, .9)], 7), .05, "stone", "#e8d6ae", 6)
        ell(q, (.05, -.8, .95), (.10, .10, .13), "#d8b878", "stone", 8, 5)
        p.put(q, [(x, 1.6, 1.25)], 0., 1.05)
    o = np.array([(-w / 2, -fo), (-b / 2, -fo), (-b / 2, 0), (b / 2, 0), (b / 2, -fo), (w / 2, -fo), (w / 2, -d), (-w / 2, -d)], float)
    beg = raamvak(mat, col, 1.7, 1.5, 3.7, soort="kruis", hoog=.7, sill=tr, lintel=tr, bloem=.6)

    def deur_(q, B, h, r):
        slab(q, B, h, mat, col, [gat(-1.6, 1.6, dorp, 3.4, 1.0)])
        for k, u in enumerate((1.75, 2.1)):
            lijn(q, boog(-u, u, 3.4, 1.0 + .2 + k * .32, 18), .30, .3 + .1 * k, .10 + .16 * k, "stone", tr if k else tone(tr, .85))
            for s in (-1, 1):
                q.cyl((s * u, .06 + .12 * k, dorp), (s * u, .06 + .12 * k, 3.4), .13, "stone", tr if k else tone(tr, .85), 12)
        voordeur(q, 0, 3.2, dorp, 3.4, "#3a5f3a", y=-.30, hoog=1.0, trim="#2a4a2a")
        for s in (-1, 1):
            lantaarnpaal(q, s * 2.9, .35, 2.9)
    g.ring(o, 0, H, [[beg] * 3, [blind(mat, col)], [deur_], [blind(mat, col)], [beg] * 3, [beg] * 4, [beg] * 7, [beg] * 4])
    plint(p, o, 1.0, "#a39c90", .10)
    band = lambda z, h=.22: strook(p, o, [(0, 0), (.09, 0), (.12, .06), (.12, h - .04), (0, h)], "stone", tr, z=z)
    band(H - .22, .34)
    groot = raamvak(mat, col, 1.9, .9, 3.0, soort="kruis", hoog=.5, sill=tr, lintel=tr, bloem=.5)

    def bordes_(q, B, h, r):
        slab(q, B, h, mat, col, [gat(-1.9, -.75, .1, 2.9, .5), gat(-.6, .6, .1, 3.0, .6), gat(.75, 1.9, .1, 2.9, .5)])
        for a, c, t, u in ((-1.9, -.75, 2.9, .5), (-.6, .6, 3.0, .6), (.75, 1.9, 2.9, .5)):
            raam(q, a, c, .1, t, hoog=u, soort="stolp", sill=None, lintel=tr, rng=r, kans=0)
        q.box(-3.1, 3.1, -.1, 1.7, -.22, .06, "stone", tr, .04)
        for x in (-2.6, -.9, .9, 2.6):
            q.sweep(curve([(x, .02, -1.2), (x, .30, -.95), (x, 1.3, -.24)], 8), rrect(-.12, .12, -.12, .12, .03, 1), "stone", tr)
        balustrade(q, -3.0, 3.0, 1.58, .06, .95, tr, 1.5)
        bloembak(q, -2.8, 2.8, 1.70, 1.95, .55, .24, r, "#3a5a40", COLS[1], 1.)
        for x in (-2.9, 2.9):
            vlag_schuin(q, x, 1.6, .9, ("#d8332a", "#ffffff", "#2f64c0") if x < 0 else ("#ffd23f", "#2f9f5a"))
    g.ring(o, H, S, [[groot] * 3, [blind(mat, col)], [bordes_], [blind(mat, col)], [groot] * 3, [groot] * 4, [groot] * 7, [groot] * 4])
    z = H + S
    band(z - .1, .3)
    kroon(p, o, z + .1, .7, .45, tr)
    # the roofs of the wings with their stepped gables
    for s in (-1, 1):
        x0, x1 = sorted((s * b / 2, s * w / 2))
        m = (x0 + x1) / 2
        B = (x1 - x0) / 2
        mid = np.array([m, -d / 2, z])
        yv, ya, top = -fo + .1, -d - .05, z + .7 + 6.2
        r0, r1 = (x0 - .1, x1 + .25) if s > 0 else (x0 - .25, x1 + .1)
        ym = (yv + ya) / 2
        # ridge along the street, hipped away behind the tower
        vlak(p, [(r0, yv + .35, z + .75), (r1, yv + .35, z + .75), (r1, ym, top), (r0, ym, top)], np.array([m, ym, z]), "leisteen", WHITE)
        vlak(p, [(r0, ya, z + .75), (r1, ya, z + .75), (r1, ym, top), (r0, ym, top)], np.array([m, ym, z]), "leisteen", WHITE)
        p.cyl((r0, ym, top + .02), (r1, ym, top + .02), .13, "steel", "#7d8a92", 8)
        # stepped gable on the short side
        q = Part()
        n = 6
        hb = (yv - ya) / 2
        st = [(hb, 0)]
        for k in range(n):
            st += [(hb - (hb - .7) * k / n, .9 + 6.4 * k / n), (hb - (hb - .7) * (k + 1) / n, .9 + 6.4 * k / n)]
        st += [(.7, 8.0)]
        ol = [(-x, h) for x, h in st] + [(x, h) for x, h in st[::-1]]
        upright(q, np.array(ol), [gat(-3.4, -2.2, 1.0, 2.6, .5), gat(-.65, .65, 1.0, 3.4, .6), gat(2.2, 3.4, 1.0, 2.6, .5)], .02, .4, mat, col)
        for a, c, t, u in ((-3.4, -2.2, 2.6, .5), (-.65, .65, 3.4, .6), (2.2, 3.4, 2.6, .5)):
            raam(q, a, c, 1.0, t, hoog=u, soort="kruis", sill=tr, lintel=tr, rng=rng)
        for (x, h), (x1_, h1) in zip(st[1::2], st[2::2]):
            for e in (-1, 1):
                q.box(e * (x + .06), e * (x1_ - .06), -.42, .10, h, h + .16, "stone", tr, .02)
        q.box(-.78, .78, -.44, .12, 8.0, 8.16, "stone", tr, .02)
        q.cyl((0, -.15, 8.1), (0, -.15, 9.4), .05, "gloss", GOLD, 8)
        q.ball((0, -.15, 8.5), .18, "gloss", GOLD, 12, 8)
        zet(p, q, [(s * w / 2, ym, z + .1)], -s * PI / 2, 0., rng)
        q = Part()                                          # its back, seen over the roof, and the end of the roof beside the tower
        upright(q, np.array(ol), (), .0, .02, mat, col)
        p.put(q, [(s * (w / 2 - .40), ym, z + .1)], s * PI / 2)
        q = Part()
        upright(q, np.array([(hb - .1, .3), (0, top - z), (-hb + .1, .3)]), (), .0, .05, mat, col)
        p.put(q, [(s * b / 2 - s * .02, ym, z)], s * PI / 2)
        for k in range(2):
            dakkapel(p, m + (k - .5) * 4.6, yv + .1, z + 1.1, 1.5, 1.8, 2.4, rng, "zadel", "leisteen", wang=tr)
        schoorsteen(p, m, ya + 3.6, top - 3., top + 1.6, mat, col, 1.2, .8, 4)
    # the tower
    t0 = z + .5
    T = b - .8
    c = np.array([0, -T / 2 - .15])
    to = np.array([(-T / 2, 0), (T / 2, 0), (T / 2, -T), (-T / 2, -T)]) + [0, -.15]
    tr_ = raamvak(mat, col, .95, .7, 2.7, n=2, tussen=.5, soort="kruis", hoog=.45, sill=tr, lintel=tr)
    g.ring(to, t0, 3.9, [[tr_]] * 4)
    klokz = t0 + 3.9 + 2.9

    def klokvak(q, B, h, r):
        slab(q, B, h, mat, col)
        q.box(-2.35, 2.35, -.1, .14, .3, 5.4, "stone", tr, .05)
        klokplaat(q, 0, 2.9, 1.95, .14)
        # the golden rays in the corners
        for sx in (-1, 1):
            for sz in (-1, 1):
                ell(q, (sx * 1.98, .16, 2.86 + sz * 2.12), (.20, .06, .20), GOLD, "gloss", 12, 6)
    g.ring(to, t0 + 3.9, 6.3, [[klokvak]] * 4)
    for yy in (0, 3.9, 9.9):
        strook(p, to, [(0, 0), (.16, .04), (.22, .16), (.22, .34), (0, .40)], "stone", tr, z=t0 + yy)
    for x, y in to:
        s = np.sign(np.array([x, y]) - c)
        q = c + (np.array([x, y]) - c) * 1.01
        p.box(q[0] - .42, q[0] + .42, q[1] - .42, q[1] + .42, t0, t0 + 10.2, mat, tone(col, .92), .03)
        k_ = (q[0], q[1])
        p.box(q[0] - .55, q[0] + .55, q[1] - .55, q[1] + .55, t0 + 10.2, t0 + 10.5, "stone", tr, .03)
        p.lathe([(.42, 0), (.42, 1.5), (.55, 1.5), (.55, 1.75), (.40, 1.8), (0, 4.0)], "stone", tr, 8, (*k_, t0 + 10.5), 20)
        p.ball((*k_, t0 + 14.6), .16, "gloss", GOLD, 10, 6)
    zz = t0 + 10.3
    # the bell floor: open arches on all four sides
    p.plate(to, (), zz + .1, .2, "stone", tr)
    for a in range(4):
        q = Part()
        W = T - 1.6
        upright(q, rect(-W / 2, W / 2, 0, 5.0), [gat(-2.4, -.35, .9, 3.2, 1.0), gat(.35, 2.4, .9, 3.2, 1.0)], 0, .5, mat, col)
        for x in (-1.375, 1.375):
            lijn(q, boog(x - 1.12, x + 1.12, 3.2, 1.1, 14), .2, .3, .08, "stone", tr)
        balustrade(q, -W / 2, W / 2, .1, 0, .9, tr, 0)
        n = np.array([math.sin(a * PI / 2), math.cos(a * PI / 2)])
        zet(p, q, [(*(c + n * (T / 2 - .55)), zz + .1)], -a * PI / 2, 0.)
    p.plate(dij(to, -.6), (), zz + 5.3, .25, "wood", "#7a5232")
    # the bells that play
    for k, (x, y, r) in enumerate(((0, 0, .85), (-1.7, .8, .5), (1.7, .8, .55), (-1.6, -1.2, .42), (1.6, -1.2, .46))):
        p.lathe([(r, 0), (r * .92, r * .25), (r * .62, r * .9), (r * .5, r * 1.35), (r * .2, r * 1.5), (0, r * 1.52)], "gloss", "#d8a23a", 20, (x, c[1] + y, zz + 4.9 - r * 1.8), 70)
        p.lathe([(0, r * .06), (r * .98, 0)], "gloss", "#6b4a16", 20, (x, c[1] + y, zz + 4.9 - r * 1.8))
        p.cyl((x, c[1] + y, zz + 4.9 - r * .4), (x, c[1] + y, zz + 5.1), .04, "steel", "#8c969c", 6)
    zt = zz + 5.3
    kroon(p, dij(to, -.15), zt - .3, .8, .5, tr)
    o8 = [(c[0] + (T / 2) * 1.02 * math.cos(a), c[1] + (T / 2) * 1.02 * math.sin(a)) for a in PI / 8 + np.arange(8)[::-1] * PI / 4]
    p.lathe([(0, 0), (T * .60, 0), (T * .56, .5), (T * .40, 2.6), (T * .24, 4.6), (T * .21, 5.0)], "leisteen", WHITE, 8, (*c, zt + .4), 20, turn=(PI / 8, 2 * PI + PI / 8))
    p.lathe([(T * .23, 0), (T * .23, .3), (0, .3)], "stone", tr, 8, (*c, zt + 5.3), 20)
    for k in range(8):
        a = k * PI / 4
        p.cyl((c[0] + 1.5 * math.cos(a), c[1] + 1.5 * math.sin(a), zt + 5.5), (c[0] + 1.5 * math.cos(a), c[1] + 1.5 * math.sin(a), zt + 8.0), .11, "stone", tr, 8)
    p.lathe([(0, 0), (1.05, 0), (1.05, 2.3), (0, 2.3)], "glow", rgb("#ffdfa0"), 16, (*c, zt + 5.6))
    p.lathe([(0, 0), (1.9, 0), (1.9, .25), (1.35, 1.3), (.5, 3.6), (.12, 6.6), (0, 6.8)], "gloss", COPPER, 16, (*c, zt + 8.0), 70)
    p.ball((*c, zt + 14.9), .36, "gloss", GOLD, 14, 8)
    # a golden ship as weather vane
    q = Part()
    q.cyl((0, 0, 0), (0, 0, 2.2), .05, "gloss", GOLD, 8)
    q.plate(np.array([(-.9, 0), (-1.1, .35), (.9, .35), (1.3, .5), (.8, 0)]), (), .03, .06, "gloss", GOLD)
    q.plate(np.array([(-.7, .45), (-.7, 1.5), (0, 1.3), (0, .45)]), (), .03, .06, "gloss", GOLD)
    q.plate(np.array([(.1, .45), (.1, 1.8), (.8, .5)]), (), .03, .06, "gloss", GOLD)
    r = Part()
    r.put(q, [(0, 0, 1.0)], R=STAND)
    p.put(r, [(*c, zt + 15.)], .4)
    p.cyl((*c, zt + 14.6), (*c, zt + 17.6), .06, "gloss", GOLD, 8)
    # a gilded sun above the balcony, a coat of arms in the wall
    ell(p, (0, .05, H + S - .28), (.55, .10, .5), "#2f64c0", "gloss", 20, 10)
    for a in np.arange(12) * PI / 6:
        p.sweep([(.62 * math.cos(a), .06, H + S - .28 + .56 * math.sin(a)), (.95 * math.cos(a), .06, H + S - .28 + .86 * math.sin(a))], rect(-.05, .05, -.04, .04), "gloss", GOLD, up=(0, 1, 0), scale=[1, .3])
    g.doos(-w / 2, w / 2, -d, -fo, z + 1.4)
    g.doos(-b / 2, b / 2, -T - .15, 0, zt + 1.)
    for k in range(6):
        g.doos(-3.6, 3.6, -.05, .34 * (6 - k), .16 * (k + 1), 0, True)
    for s in (-1, 1):
        g.doos(s * 3.8 - .55, s * 3.8 + .55, .9, 2.5, 2.4)
    g.lamp(-2.9, .8, 2.9, 260.)
    g.lamp(2.9, .8, 2.9, 260.)
    g.lamp(0, 5.5, .8, 900., "#ffd9a0", .1)
    g.plek["Klok0"] = (0, .30, klokz)
    g.plek["Klok1"] = (T / 2 + .32, c[1], klokz)
    g.plek["Klok2"] = (0, c[1] - T / 2 - .32, klokz)
    g.plek["Klok3"] = (-T / 2 - .32, c[1], klokz)
    g.plek["Pop"] = (0, 1.0, H + .06)
    g.plek["Deur"] = (0, .4, dorp)
    return g.klaar()


def lantaarnpaal(p, x, y, z, s=1.0):
    p.pipe(curve([(x, 0, z), (x, y * .6, z + .35), (x, y, z + .25)], 8), .03, "gloss", IRON, 7)
    p.lathe([(0, -.55), (.16, -.55), (.24, -.08), (.08, .06), (0, .14)], "glow", rgb("#ffdf9f"), 8, (x, y, z + .12), hard=20)
    p.lathe([(.08, .06), (.28, -.07), (.28, -.03), (.03, .24)], "gloss", IRON, 8, (x, y, z + .12), hard=20)


def balustrade(p, x0, x1, y, z, h=.95, col=STONE, terug=0.):
    """A stone railing with turned posts; `terug`: its two short sides back to the wall."""
    paal = Part().lathe([(.08, 0), (.08, .06), (.045, .12), (.10, .32), (.05, .56), (.08, .62), (.08, .68)], "stone", col, 10)
    f = (h - .25) / .68
    p.box(x0, x1, y - .12, y + .12, z, z + .12, "stone", col, .02)
    p.box(x0 - .03, x1 + .03, y - .15, y + .15, z + h - .13, z + h, "stone", col, .03)
    n = max(2, int((x1 - x0) / .30))
    p.put(paal, [(x, y, z + .12) for x in np.linspace(x0 + .2, x1 - .2, n)], 0., np.array([[1, 1, f]] * n))
    for x in (x0, x1):
        p.box(x - .16, x + .16, y - .16, y + .16, z, z + h + .06, "stone", col, .03)
        if terug:
            p.box(x - .12, x + .12, y - terug, y - .1, z, z + .12, "stone", col, .02)
            p.box(x - .15, x + .15, y - terug, y - .1, z + h - .13, z + h, "stone", col, .03)
            m = max(2, int(terug / .3))
            p.put(paal, [(x, v, z + .12) for v in np.linspace(y - terug + .15, y - .3, m)], 0., np.array([[1, 1, f]] * m))


def vlag_schuin(p, x, y, z, c, s=1.0):
    """A flag on a pole that leans out over the street."""
    a, b = np.array([x, y, z]), np.array([x, y + 1.6 * s, z + 2.3 * s])
    p.cyl(a, b, .035, "paint", WHITE, 7)
    p.ball(b, .08, "gloss", GOLD, 8, 6)
    n = len(c)
    e = (b - a)
    for k, col in enumerate(c):
        rows = []
        for u in np.linspace(0, 1, 8):
            q0, q1 = a + e * (.96 - .52 * k / n), a + e * (.96 - .52 * (k + 1) / n)
            off = np.array([.10 * math.sin(u * 6) * u, .30 * u, -1.25 * u * s])
            rows.append([tuple(q0 + off), tuple(q1 + off)])
        p.sheet(rows, "fabric", col, None, True, two=True)


def bibliotheek():
    """The library: columns that are pencils, steps that are books, and a girl who reads on the roof."""
    w, d = 22.8, 13.8
    g = Gebouw("Bibliotheek", w, d, 62)
    p, rng = g.p, g.rng
    mat, col = "blok", "#f1e2c6"
    # books as steps
    boeken = ("#c8342c", "#2f6fb0", "#2f8f5a", "#e8a02e")
    for k, c in enumerate(boeken):
        y1, z0 = .45 + .42 * (4 - k), .17 * k
        p.box(-5.2 + .12 * k, 5.2 - .12 * k, -.4, y1, z0, z0 + .17, "gloss", c, .03)
        p.box(-5.0 + .12 * k, 5.22 - .12 * k, -.4, y1 - .06, z0 + .035, z0 + .135, "paint", "#f7f0dc", 0)
        words(p, ("DOORNROOSJE", "DE GROTE REIS", "OP ZEE", "STERREN")[k], -1.5 + k, y1, z0 + .085, .12, GOLD, .012)
    dorp = .68
    H, S = 5.4, 4.0
    o = np.array([(-w / 2, -1.4), (w / 2, -1.4), (w / 2, -d), (-w / 2, -d)], float)

    def portaal(q, b, h, r):
        slab(q, b, h, mat, col, [gat(-1.3, 1.3, dorp, 3.3, .9)] + [gat(s * 3.6 - 1.0, s * 3.6 + 1.0, dorp + .6, 3.6, .7) for s in (-1, 1)])
        for s in (-1, 1):                                  # two tall doors that always stand open
            q.box(*sorted((s * 1.3, s * 1.2)), -.40, .12, dorp, 3.3, "paint", WHITE, .012)
            d_ = Part().box(0, 1.18, -.035, .035, 0, 2.56, "gloss", "#1f5a4a", .01)
            for z0_, z1_ in ((.2, .95), (1.1, 1.75), (1.9, 2.42)):
                for u in (-1, 1):
                    d_.box(.14, 1.04, *sorted((u * .035, u * .06)), z0_, z1_, "gloss", "#2a6f5c", .015)
            q.put(d_, [(s * 1.24, -.34, dorp + .02)], -PI / 2 + (.22 if s < 0 else -.22))
        q.box(-1.3, 1.3, -.40, .10, 3.24, 3.34, "paint", WHITE, .012)
        ruit(q, -1.2, 1.2, 3.34, 4.15, -.22)
        for s in (-1, 1):
            x0, x1 = s * 3.6 - 1.0, s * 3.6 + 1.0
            raam(q, x0, x1, dorp + .6, 3.6, hoog=.7, soort="kruis", rng=None, sill=STONE, lintel=STONE)
            boekenkast(q, x0 + .15, x1 - .15, dorp + .75, 3.3, -.16, r)
    ho = raamvak(mat, col, 1.9, 1.3, 3.7, soort="kruis", hoog=.7, sill=STONE, lintel=STONE)
    g.ring(o, 0, H, [[ho, (portaal, 11.4), ho], [ho] * 3, [ho] * 5, [ho] * 3])
    plint(p, o, 1.0, "#b3aa9a", .10)
    bo = raamvak(mat, col, 1.9, .8, 2.7, soort="kruis", hoog=.6, sill=STONE, lintel=STONE, bloem=.4)
    strook(p, o, [(0, 0), (.12, 0), (.16, .14), (0, .26)], "stone", STONE, z=H - .13)
    g.ring(o, H, S, [[bo, (None, 11.4), bo], [bo] * 3, [bo] * 5, [bo] * 3])
    g.wand((-5.7, -1.4), (5.7, -1.4), H, S, [raamvak(mat, col, 1.9, .8, 2.7, soort="kruis", hoog=.6, sill=None, lintel=STONE)] * 3)
    # six pencils
    kl = ("#e8362f", "#f39a1f", "#ffd23f", "#35a84a", "#2f8fd0", "#8a5bd0")
    zt = H + S - .9
    for k, c in enumerate(kl):
        x = -4.75 + k * 1.9
        p.lathe([(0, 0), (.40, 0), (.40, .5), (.36, .55), (.36, .72), (.40, .75)], "gloss", "#ff9fb0", 24, (x, -.55, dorp))
        p.lathe([(.41, .74), (.43, .78), (.43, .92), (.41, .96), (.43, 1.0), (.43, 1.14), (.40, 1.18)], "steel", "#d9dee2", 24, (x, -.55, dorp))
        p.lathe([(.39, 1.15), (.39, zt - dorp - 1.35)], "gloss", c, 6, (x, -.55, dorp), 20)
        p.lathe([(.39, 0), (.13, .95)], "paint", "#eac79a", 6, (x, -.55, zt - 1.35), 20)
        p.lathe([(.13, .95), (0, 1.35)], "gloss", c, 6, (x, -.55, zt - 1.35), 20)
    p.box(-5.8, 5.8, -1.6, .25, zt, zt + .9, "stone", STONE, .04)
    words(p, "BIBLIOTHEEK", 0, .25, zt + .47, .72, GOLD, .08, wide=9.5)
    fronton(p, -6.0, 6.0, zt + 1.1, 2.3, -1.6, .4, STONE, veld="#3f8fa0")
    # an open book in the triangle
    for s in (-1, 1):
        q = np.array([(0, 0), (s * .55, .16), (s * 1.15, .02), (s * 1.15, .86), (s * .55, 1.0), (0, .84)])
        upright(p, q if s > 0 else q[::-1], (), -.0 + (zt * 0) + .20, .06, "paint", WHITE)
    for c in p.mats["paint"][-2:]:
        c[0][:, 2] += zt + 1.35
    z = H + S
    kroon(p, o, z, .8, .5)
    dakrand(p, dij(o, -.2), z + .75, .6, mat, col)
    # the girl who reads, on a pile of books
    y0 = -3.4
    for k, c in enumerate(("#8a5bd0", "#e8a02e", "#2f8f5a", "#c8342c")):
        a = (-.1, .12, -.06, .1)[k]
        q = Part().box(-1.6 + k * .12, 1.6 - k * .12, -1.0, 1.0, 0, .42, "gloss", c, .05)
        q.box(-1.5 + k * .12, 1.64 - k * .12, -.95, .94, .07, .35, "paint", "#f7f0dc", 0)
        p.put(q, [(0, y0, z + .85 + .42 * k)], a)
    lezer(p, (0, y0 + .15, z + .85 + 1.68), 1.7)
    p.lathe([(2.6, 0), (2.6, .4), (2.4, .4)], "stone", STONE, 28, (0, -9.2, z + .8))
    koepel(p, 0, -9.2, z + 1.2, 2.3, 2.0, "#7fc0d0", "darkglass", 12)
    for s in (-1, 1):
        for y in (-5.5, -10.5):
            plantenbak(p, s * 8.6 - 1.4, s * 8.6 + 1.4, y - .5, y + .5, z + .8, .6, rng, "#c8703f", .5)
    g.doos(-w / 2, w / 2, -d, -1.4, z + 1.4)
    g.doos(-5.8, 5.8, -1.6, .25, zt + 1.2, zt)
    for k in range(6):
        x = -4.75 + k * 1.9
        g.doos(x - .42, x + .42, -.97, -.13, zt)
    for k in range(4):
        g.doos(-5.2, 5.2, -1.5, .45 + .42 * (4 - k), .17 * (k + 1), 0, True)
    from zalen import boekenzaal
    boekenzaal(g, p, -1.4, dorp, rng)
    g.lamp(-2.8, .4, 4.2, 260.)
    g.lamp(2.8, .4, 4.2, 260.)
    g.plek["Lezer"] = (0, y0 + .15, z + 2.5)
    return g.klaar()


def boekenkast(p, x0, x1, z0, z1, y, rng):
    """Shelves full of books behind a window."""
    p.box(x0, x1, y - .22, y - .18, z0, z1, "paint", "#5a3a22", 0)
    n = max(2, int((z1 - z0) / .48))
    h = (z1 - z0) / n
    for k in range(n):
        z = z0 + h * k
        p.box(x0, x1, y - .2, y, z, z + .04, "paint", "#8a5a34", 0)
        x = x0 + .03
        while x < x1 - .1:
            b = rng.uniform(.05, .11)
            c = ("#c8342c", "#2f6fb0", "#2f8f5a", "#e8a02e", "#f4f1e8", "#8a5bd0", "#ff8fb0", "#36a6c8")[rng.integers(0, 8)]
            if rng.random() < .9:
                p.box(x, x + b - .008, y - .17, y - .02 - rng.uniform(0, .04), z + .04, z + .04 + h * rng.uniform(.6, .86), "paint", c, 0)
            x += b


def lezer(p, at, s=1.0):
    """A bronze-green girl with a book on her knees and her legs hanging over the edge."""
    q = Part()
    c, k = "#6fb8a2", "#4f9a86"
    ell(q, (0, -.1, .42), (.30, .24, .42), c, "gloss", 18, 10)
    ell(q, (0, .0, 1.02), (.25, .25, .27), c, "gloss", 18, 10)
    ell(q, (0, -.08, 1.10), (.28, .26, .26), k, "gloss", 18, 10)
    for e in (-1, 1):
        q.pipe(curve([(e * .22, -.12, 1.12), (e * .42, -.22, 1.02), (e * .46, -.25, .72)], 8), .075, "gloss", k, 8)
        q.pipe(curve([(e * .16, .05, .12), (e * .18, .55, .16), (e * .18, .66, -.35)], 10), .10, "gloss", c, 9)
        ell(q, (e * .18, .74, -.38), (.09, .17, .08), k, "gloss", 10, 6)
        q.pipe(curve([(e * .28, -.05, .70), (e * .40, .22, .48), (e * .20, .44, .50)], 9), .065, "gloss", c, 8)
        w_ = np.array([(0, 0), (e * .42, .05), (e * .42, .55), (0, .50)])
        q.plate(w_ if e > 0 else w_[::-1], (), .03, .05, "gloss", "#f3e3b0")
    p.put(q, [at], 0, s)


def bioscoop():
    """Cinema De Maan: a tall sign with the moon, a canopy with running bulbs and posters in frames of light."""
    w, d = 22.8, 28.0
    g = Gebouw("Bioscoop", w, d, 63)
    p, rng = g.p, g.rng
    col, dk, rood = "#f6e7cc", "#1f3f5a", "#c8342c"
    H = 5.6
    o = blokvorm(w, d)

    def ingang(q, b, h, r):
        # a deep hall under the canopy: ticket office in the middle, doors on both sides
        for s in (-1, 1):
            q.box(s * b / 2, s * (b / 2 - .35), -3.0, .0, 0, h, "gloss", dk, 0)
        q.box(-b / 2, b / 2, -3.1, -3.0, 0, h, "gloss", rood, 0)
        q.box(-b / 2, b / 2, -3.1, 0, 4.0, h, "paint", col, 0)
        q.box(-b / 2, b / 2, -3.0, .1, 0, .05, "gloss", "#efe0c4", 0)
        for x in np.arange(-b / 2 + .6, b / 2, 1.2):
            q.boxes([[x - .3, x + .3, y, y + .6, .05, .055] for y in (-2.7, -1.5, -.3 - .3)], "gloss", dk, 0)
        for s in (-1, 1):
            for k in range(2):
                x = s * (2.6 + 1.5 * k)
                q.box(x - .68, x + .68, -3.0, -2.92, .05, 2.6, "gloss", GOLD, .01)
                q.box(x - .56, x + .56, -2.93, -2.88, .3, 2.45, "ruit13", WHITE, 0)
                q.box(x - .56, x + .56, -2.92, -2.86, 1.05, 1.13, "gloss", GOLD, 0)
        kuil(q, b - .7, 3.0, 4.0, b - .8, 1)
        # the ticket office: half round, with somebody in it
        a = np.linspace(PI, 0, 13)
        ring = np.array([(1.25 * math.cos(t), -3.0 + 1.6 * math.sin(t)) for t in a])
        strook(q, ring, [(0, .05), (.02, .05), (.02, 1.0), (.10, 1.02), (.10, 1.10), (-.1, 1.10)], "gloss", dk, False)
        strook(q, ring, [(0, 2.5), (.12, 2.52), (.12, 3.1), (-.3, 3.1)], "gloss", GOLD, False)
        for t in a[1:-1:2]:
            q.cyl((1.25 * math.cos(t), -3.0 + 1.6 * math.sin(t), 1.1), (1.25 * math.cos(t), -3.0 + 1.6 * math.sin(t), 2.5), .03, "gloss", GOLD, 6)
        mens(q, 0, -2.45, 1.05, r, True, 1.05)
        q.quad((0, -2.95, 1.8), RIGHT, UP, 2.2, 1.5, "glow", col=rgb("#ffe2a8", .6))
        words(q, "KASSA", 0, -1.26, 2.80, .34, WHITE, .05)
        # popcorn stand
        q.box(3.9, 5.3, -1.9, -1.0, .05, 1.0, "gloss", rood, .03)
        q.boxes([[u, u + .14, -.995, -.985, .1, .95] for u in np.arange(4.0, 5.2, .28)], "gloss", WHITE, 0)
        q.box(3.95, 5.25, -1.85, -1.05, 1.0, 1.9, "darkglass", rgb("#fff2c0"), 0)
        ell(q, (4.6, -1.45, 1.15), (.55, .34, .45), "#fff0b8", "glowpaint", 14, 8)
        q.box(3.85, 5.35, -1.95, -.95, 1.9, 2.15, "gloss", GOLD, .03)
        words(q, "POPCORN", 4.6, -.95, 2.02, .20, rood, .03)
        for x in np.linspace(-b / 2 + 1, b / 2 - 1, 6):
            ell(q, (x, -1.5, 3.98), (.22, .22, .06), rgb("#ffe7bd"), "glow", 12, 5)
    zij = blind("stuc", col, nis=True)

    def affiche(q, b, h, r):
        slab(q, b, h, "gloss", dk)
        q.box(-1.35, 1.35, -.02, .10, .8, 4.2, "gloss", GOLD, .03)
        q.quad((0, .11, 2.5), RIGHT, UP, 2.35, 3.05, "affiche", (0, 0, 1, 1), rgb("#ffffff", .5))
        looplicht(q, punten([(-1.27, .14, .88), (1.27, .14, .88), (1.27, .14, 4.12), (-1.27, .14, 4.12), (-1.27, .14, .88)], .24), .05, ("#ffe08a",), 6)
    g.ring(o, 0, H, [[(affiche, 4.4), ingang, (affiche, 4.4)], [zij] * 7, [zij] * 6, [zij] * 7])
    # the canopy with its running lights and the title of the film
    kap = np.array([(-7.6, -.05), (-7.6, 1.9), (-6.6, 3.0), (6.6, 3.0), (7.6, 1.9), (7.6, -.05)])
    p.plate(kap, (), H - .4, .25, "paint", "#fff6e6")
    strook(p, kap, [(0, -.2), (.08, -.2), (.08, 1.05), (-.1, 1.05)], "gloss", rood, False, z=H - .4)
    p.plate(kap, (), H + .62, .1, "gloss", rood)
    for zz in (H - .48, H + .56):
        looplicht(p, punten([(x * 1.012, y + .10, zz) for x, y in kap[1:-1]], .26), .075, ("#ffe08a",), 6)
    p.box(-6.2, 6.2, 3.06, 3.12, H - .30, H + .40, "glow", rgb("#fff6dc", .55), 0)
    words(p, "NAAR DE MAAN EN TERUG", 0, 3.12, H + .05, .56, "#1a1c20", .04, "paint", 0., wide=11.8)
    for x in np.arange(-6.6, 6.7, 1.1):
        for y in (.6, 1.6, 2.5):
            ell(p, (x, y, H - .66), (.10, .10, .06), rgb("#fff0c0"), "lamp", 8, 4)
    # the front above: tall ribs, rounded at the top, with the sign in the middle
    Z = 13.6
    g.ring(o, H, 4.0, [None, [zij] * 7, [zij] * 6, [zij] * 7])
    g.ring(o, H + 4, Z - H - 4, [None, [zij] * 7, [zij] * 6, [zij] * 7])
    slab(p2 := Part(), w, Z - H, "stuc", col)
    zet(p, p2, [(0, 0, H)])
    for k, (r, h) in enumerate(((7.4, 3.2), (5.6, 4.6), (3.8, 5.8))):
        lo = np.array([(-r, 0), (r, 0), (r, h - 1.2)] + [(r - 1.2 + 1.2 * math.cos(t), h - 1.2 + 1.2 * math.sin(t)) for t in np.linspace(.2, PI / 2, 6)] + [(-r + 1.2 - 1.2 * math.cos(t), h - 1.2 + 1.2 * math.sin(t)) for t in np.linspace(PI / 2, .2, 6)] + [(-r, h - 1.2)])
        upright(p, lo + [0, H + .2 + 4.2], (), .22 + .22 * k, .4, "stuc", (tone(col, 1.0), tone("#3f8fa0", 1.0), dk)[k])
        rand = np.array([q for q in lo[2:]]) + [0, H + .2 + 4.2]
        looplicht(p, punten([(x * .985, .24 + .22 * k, z - .10) for x, z in rand], .30), .06, ("#ffe08a", "#ff9ad0", "#a8ecff"), 6, k * 2)
    for s in (-1, 1):
        for k in range(3):
            x = s * (8.3 + k * 1.0)
            p.box(x - .22, x + .22, -.1, .30, H, Z + .9 - k * .5, "gloss", ("#3f8fa0", col, dk)[k], .04)
    # the moon with a face, on a tall blade
    y = .75
    q = Part()
    q.lathe([(1.75 * math.sin(t), -1.75 * math.cos(t) * .24) for t in np.linspace(0, PI, 15)], "glowpaint", rgb("#ffe48a", .55), 32, hard=80)
    m = Part().put(q, [(0, 0, 0)], R=STAND)
    for e in (-1, 1):
        ell(m, (e * .58, .40, .32), (.20, .10, .28), "#2a1c10", "gloss", 12, 7)
        ell(m, (e * .55, .49, .40), (.06, .04, .08), WHITE, "gloss", 8, 5)
        ell(m, (e * .98, .30, -.22), (.26, .10, .16), "#ffab7a", "glowpaint", 10, 6)
    m.pipe(curve([(-.72, .36, -.42), (-.35, .42, -.80), (.35, .42, -.80), (.72, .36, -.42)], 14), .07, "gloss", "#a8332a", 7)
    ell(m, (0, .50, -.05), (.20, .16, .18), "#ffd05a", "glowpaint", 12, 7)
    p.put(m, [(0, y, H + 7.5)], 0, 1.25)
    words(p, "DE MAAN", 0, .68, H + 9.35, 1.05, "#ffe48a", .14, wide=6.6)
    for k in range(9):                                      # stars around it
        a = rng.uniform(-.2, PI + .2)
        x, zz = 2.9 * math.cos(a), H + 7.4 + 2.2 * math.sin(a)
        st = np.array([(r_ * math.sin(t), r_ * math.cos(t)) for t, r_ in zip(np.arange(10) * PI / 5, [.26, .11] * 5)])
        upright(p, st + [x, zz], (), .74, .08, "glowpaint", rgb("#ffffff", .6))
    dakrand(p, o, Z, .6, "stuc", col)
    p.box(-6, 6, -22, -9, Z, Z + 2.6, "stuc", tone(col, .95), .05)
    for x in (-3.4, 0, 3.4):
        airco(p, x, -15, Z + 2.6)
    p.put(Part().ball((0, 0, 0), .5, "gloss", WHITE, 12, 8), [(8, -9, Z + .6)])
    g.doos(-w / 2, -6.65, -d, 0, Z + .6)
    g.doos(6.65, w / 2, -d, 0, Z + .6)
    g.doos(-6.7, 6.7, -d, -3.0, Z + .6)
    g.doos(-6.7, 6.7, -3.1, 0, Z + .6, 4.0)
    g.doos(-1.3, 1.3, -3.1, -1.4, 3.1)
    g.doos(3.85, 5.35, -1.95, -.95, 2.1)
    g.doos(-7.7, 7.7, 0, 3.05, H + .65, H - .62)
    for x in (-5, 0, 5):
        g.lamp(x, 1.6, H - 1.0, 420., "#ffdf9f")
    g.lamp(0, -1.4, 3.4, 420., "#ffe7bd")
    g.lamp(0, 2.6, H + 7.5, 260., "#ffe08a")
    g.plek["Popcorn"] = (4.6, -1.45, 1.6)
    g.plek["Maan"] = (0, y, H + 7.5)
    return g.klaar()


def theater():
    """The theatre: a round front with a loggia of columns, red curtains behind it, masks, and an angel with a trumpet on the dome."""
    w, d = 22.8, 24.0
    g = Gebouw("Theater", w, d, 64)
    p, rng = g.p, g.rng
    mat, col, dp = "stuc", "#f4d9b0", "#a8323a"
    H, S = 5.0, 6.4
    # the front is a wide bow between two corner blocks
    e = 4.4
    diep_, hb = 2.6, w / 2 - e
    R = (hb * hb + diep_ * diep_) / (2 * diep_)
    a0 = math.acos(hb / R)
    a = np.linspace(PI - a0, a0, 13)
    boogv = [(R * math.cos(t), R * math.sin(t) - R) for t in a]
    o = np.array([(-w / 2, -diep_)] + boogv + [(w / 2, -diep_), (w / 2, -d), (-w / 2, -d)], float)
    n = len(boogv)
    L = np.linalg.norm(np.subtract(boogv[1], boogv[0]))
    bocht = lambda i: 1 <= i < n

    def deurtje(q, b, h, r):
        slab(q, b, h, mat, col, [gat(-b / 2 + .22, b / 2 - .22, .18, 3.0, .55)])
        voordeur(q, 0, b - .44, .18, 3.0, dp, hoog=.55, trim=GOLD)
    ond = raamvak(mat, col, 1.5, 1.0, 3.2, soort="stolp", hoog=.6, sill=WHITE, lintel=WHITE, bloem=.6)

    def posters(q, b, h, r):
        slab(q, b, h, mat, col)
        q.box(-1.2, 1.2, -.02, .10, .9, 3.9, "gloss", GOLD, .03)
        q.quad((0, .11, 2.4), RIGHT, UP, 2.1, 2.7, "affiche", (0, 0, 1, 1), rgb("#ffffff", .45))
    g.ring(o, 0, H, lambda i, l: [posters] if i in (0, len(o) - 4) else [deurtje] if bocht(i) else [ond] * max(1, int(l / 3.4)) if l > 6 else [blind(mat, col)])
    bz = np.array(boogv)
    m = np.array([0, -R])
    for k in range(2):
        q = pad(bz, .5 + .45 * (1 - k))
        q[:, 1] += 0
        p.plate(np.vstack([q, bz[::-1] + [0, -.3]]), (), .09 * (k + 1), .09, "stone", "#d9cfbc")
    strook(p, o, [(0, 0), (.14, 0), (.24, .16), (.24, .36), (0, .44)], "stone", WHITE, z=H - .34)
    # the loggia: columns before red curtains
    z = H + .1
    hi = raamvak(mat, col, 1.7, 1.0, 4.2, soort="stolp", hoog=.85, sill=WHITE, lintel=WHITE)

    def nis(q, b, h, r):
        q.box(-b / 2, b / 2, -2.3, -2.2, 0, h, mat, dp, 0)
        q.box(-b / 2, b / 2, -2.2, .0, h - .9, h, mat, col, 0)
        u = np.linspace(0, 1, 11)
        for s in (-1, 1):
            rows = [[(s * (b / 2 - (.10 + .36 * v ** 1.5 * (1 if v < .62 else 1 - (v - .62) * 1.6)) * b * t), -1.9 + .08 * math.sin(t * 20), h - .9 - v * (h - .9)) for t in u] for v in np.linspace(0, 1, 9)]
            q.sheet(rows, "fabric", "#c0282a", two=True)
        q.quad((0, -2.18, h * .42), RIGHT, UP, b * .72, h * .74, "glow", col=rgb("#ffd89a", .55))
    g.ring(o, z, S, lambda i, l: [nis] if bocht(i) else [hi] if i in (0, len(o) - 4) else [hi] * max(1, int(l / 3.4)) if l > 6 else [blind(mat, col)])
    for i in range(n):
        q = bz[i]
        out = unit(q - m)
        if i % 2 == 0:
            zuil(p, *(q + out * -.05), z, z + S - .7, .30, WHITE)
        paal = q + out * .02
    langs(p, bz, L / 5, lambda q: q.lathe([(.09, 0), (.05, .1), (.11, .3), (.06, .52), (.09, .6)], "stone", WHITE, 10), z + .06, False)
    strook(p, bz, [(-.14, .64), (.14, .64), (.16, .72), (.14, .82), (-.14, .82)], "stone", WHITE, False, z=z)
    strook(p, bz, [(.05, -.72), (.12, -.72), (.12, 0), (-.4, 0)], "stone", WHITE, False, z=z + S)
    # letters round the bow
    tekst = "THEATER"
    for k, c in enumerate(tekst):
        t = a[0] + (a[-1] - a[0]) * (.5 + (k - 3) * .085)
        q = np.array([R * math.cos(t), R * math.sin(t) - R])
        out = unit(np.array([math.cos(t), math.sin(t)]))
        l_ = Part()
        words(l_, c, 0, .13, 0, .95, GOLD, .10)
        p.put(l_, [(*q, z + S - .36)], math.atan2(out[1], out[0]) - PI / 2)
    z += S
    kroon(p, o, z, 1.0, .6, WHITE)
    dakrand(p, dij(o, -.3), z + .9, .7, mat, col)
    # corner blocks with a mask each: one laughs, one is sad
    for s in (-1, 1):
        x = s * (w / 2 - e / 2)
        p.box(x - e / 2 + .1, x + e / 2 - .1, -e - 2.4, -2.65, z + .9, z + 3.3, mat, col, .04)
        p.box(x - e / 2 - .1, x + e / 2 + .1, -e - 2.6, -2.45, z + 3.3, z + 3.6, "stone", WHITE, .04)
        k_ = Part()
        ell(k_, (0, 0, 0), (.95, .28, 1.15), "#ffd98a" if s < 0 else "#a8d8f0", "glowpaint", 24, 12)
        for q in (-1, 1):
            ell(k_, (q * .36, .23, .28), (.22, .10, .13), "#24282d", "gloss", 12, 6)
        v = 1 if s < 0 else -1
        k_.pipe(curve([(-.48, .20, -.40 + .12 * v), (0, .27, -.48 - .18 * v), (.48, .20, -.40 + .12 * v)], 12), .085, "gloss", "#24282d", 8)
        p.put(k_, [(x, -2.4, z + 2.1)])
        p.lathe([(.5, 0), (.6, .2), (.45, .6), (.8, 1.2), (.7, 1.3), (0, 1.2)], "stone", WHITE, 18, (x, -4.6, z + 3.6))
        groen(p, (x - .8, -5.4, z + 4.6), (x + .8, -3.8, z + 5.8), 260, rng, .2)
    # drum and dome
    c = (0, -9.6)
    p.lathe([(5.4, 0), (5.4, 2.6)], mat, col, 48, (*c, z + .9))
    for k in range(16):
        t = k * PI / 8
        q = Part()
        raam(q, -.5, .5, .5, 1.6, -.08, hoog=.4, soort="stolp", sill=None, lintel=WHITE)
        q.box(-.5, .5, -.2, -.03, .5, 2.0, "paint", "#2a3138", 0)
        zet(p, q, [(c[0] + 5.42 * math.cos(t), c[1] + 5.42 * math.sin(t), z + .9)], t - PI / 2, 0., rng)
    koepel(p, *c, z + 3.7, 5.5, 5.0, "#c8453a", "gloss", 20)
    # the angel with her trumpet
    q = Part()
    q.lathe([(0, 0), (.6, 0), (.5, .3), (.36, .9), (.24, 1.5), (.28, 1.8), (.10, 2.0), (0, 2.02)], "gloss", GOLD, 16)
    ell(q, (0, 0, 2.28), (.20, .20, .24), GOLD, "gloss", 14, 8)
    q.pipe(curve([(.2, 0, 1.75), (.5, .2, 1.9), (.42, .4, 2.2)], 8), .06, "gloss", GOLD, 7)
    q.sweep([(.08, .2, 2.22), (.6, .75, 2.42), (1.0, 1.15, 2.55)], circle(0, 0, .07, 10), "gloss", GOLD, scale=[.5, .7, 2.6])
    for s in (-1, 1):
        ell(q, (s * .55, -.25, 1.85), (.60, .07, .30), GOLD, "gloss", 14, 7, R=roty(-s * .6))
    p.put(q, [(*c, z + 3.7 + 5.0 + 4.4)], .2, 1.2)
    p.box(-w / 2 + .5, w / 2 - .5, -d + .4, -d + 6.0, z + .6, z + 5.0, mat, tone(col, .95), .05)
    for x in (-6, -2, 2, 6):
        airco(p, x, -d + 3.2, z + 5.0)
    g.doos(-w / 2, w / 2, -d, -diep_, z + 1.4)
    for q0, q1 in zip(boogv[:-1], boogv[1:]):               # the bow, in slices
        g.doos(*sorted((q0[0], q1[0])), -diep_ - .1, min(q0[1], q1[1]) - .12, z + 1.4)
    g.lamp(0, .9, 4.0, 420.)
    for x in (-8.6, 8.6):
        g.lamp(x, -1.2, 4.4, 260.)
    g.lamp(0, -1.0, H + 5.0, 420., "#ffcf8a")
    g.plek["Engel"] = (c[0], c[1], z + 13.)
    return g.klaar()


def lijst():
    return [("Stadhuis", stadhuis), ("Bibliotheek", bibliotheek), ("Bioscoop", bioscoop), ("Theater", theater)]
