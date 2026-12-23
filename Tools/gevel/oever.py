"""The waterfront of the new city: a terraced block with stairs and a slide over its terraces, a block with a gate through it, a
sail of glass, and a pile of pebbles."""
from bouw import *
from torens import lobby

WIT = "#f7f5ef"


def goot(p, l, r=.62, kleur="#e8362f", rand="#ffcf3a", grond=None):
    """A slide along a line of points: a red trough with yellow edges, and posts down to grond(x, y)."""
    a = np.linspace(-PI * .98, -.02, 11)
    gt = np.concatenate([np.column_stack([r * np.cos(a), r * np.sin(a)]), np.column_stack([(r + .07) * np.cos(a[::-1]), (r + .07) * np.sin(a[::-1])])])
    m = l + [0, 0, r]
    p.sweep(m, gt[::-1], "gloss", kleur, up=(0, 0, 1), hard=60)
    t = np.gradient(l, axis=0)
    s = unit(np.column_stack([-t[:, 1], t[:, 0], np.zeros(len(t))]))
    for e in (-1, 1):
        p.pipe(m + s * e * (r + .035) + [0, 0, .02], .06, "gloss", rand, 7)
    if grond:
        for k in range(6, len(l) - 4, 8):
            z = grond(l[k][0], l[k][1])
            if l[k][2] - z > .35:
                p.cyl((l[k][0], l[k][1], z), (l[k][0], l[k][1], l[k][2] - .02), .08, "gloss", rand, 8)
    return p


def glij(g, l, n=26):
    """Its path for the game: the bottom of the trough."""
    q = np.asarray(l, float)
    L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))])
    for k, s in enumerate(np.linspace(0, L[-1], n)):
        g.plek["Glij%02d" % k] = tuple(float(np.interp(s, L, q[:, j])) for j in range(3))


def liftbaan(g, x0, yl, z1, muur=None, stap=6.6, wit=WIT, onder=0.):
    """The open frame of a glass lift: four posts, rings, crosses, bulbs, a yellow plate on the ground and at the top a landing
    of glass with a gangway to y = muur. The cage itself is the game's (gevel/Liftkooi)."""
    p, b = g.p, 1.55
    for s in (-1, 1):
        for y in (yl - 1.45, yl + 1.45):
            p.box(x0 + s * b - .09, x0 + s * b + .09, y - .09, y + .09, onder, z1 + 3.5, "gloss", wit, 0)
    L = list(np.arange(onder + 3.4, z1 - 1.5, stap / 2)) + [z1 - .1, z1 + 3.4]
    for z in L:
        for y in (yl - 1.45, yl + 1.45):
            if abs(z - z1) > 1:
                p.box(x0 - b, x0 + b, y - .07, y + .07, z - .07, z + .07, "gloss", wit, 0)
        for s in (-1, 1):
            p.box(x0 + s * b - .06, x0 + s * b + .06, yl - 1.4, yl + 1.4, z - .07, z + .07, "gloss", wit, 0)
            if z < z1 and yl - 1.5 > .1:
                p.box(x0 + s * b - .05, x0 + s * b + .05, .0, yl - 1.45, z - .05, z + .05, "gloss", wit, 0)
    for a, c in zip(L[:-2], L[1:-1]):
        for s in (-1, 1):
            p.cyl((x0 + s * b, yl - 1.4, a), (x0 + s * b, yl + 1.4, c), .035, "gloss", wit, 5)
    looplicht(p, punten([(x0 + b + .13, yl + 1.5, 1.), (x0 + b + .13, yl + 1.5, z1 + 3.4), (x0 - b - .13, yl + 1.5, z1 + 3.4), (x0 - b - .13, yl + 1.5, 1.)], 1.2), .09, ("#a8ecff", "#ffe9b8", "#ff9ad0"), 6)
    p.box(x0 - b - .45, x0 + b + .45, yl - 1.7, yl + 1.7, onder, onder + .10, "gloss", "#ffd23f", .02)
    # an arrow: up!
    p.plate(np.array([(x0 - .55, yl + 1.50), (x0 + .55, yl + 1.50), (x0, yl + 2.0)])[:, :2], (), onder + .115, .02, "glow", rgb("#ffcf3a", .4))
    if muur is not None:
        p.box(x0 - 1.5, x0 + 1.5, muur, yl - 1.32, z1 - .14, z1, "gloss", wit, .02)
        g.doos(x0 - 1.5, x0 + 1.5, muur, yl - 1.3, z1, z1 - .3, True)
    g.plek["Lift"] = (x0, yl, onder + .10)
    g.plek["LiftBoven"] = (x0, yl, z1)


def buitentrap(g, x0, richting, y1, b, z, h, n, col=WIT, rail="#e2e7ea", muurkant=-1, bordes=0.):
    """Open stairs along a wall: from (x0, z) in the direction of x, b deep in front of y1, h up in n steps. bordes: a landing at the top, as long as that."""
    p = g.p
    T, R = .27, h / n
    for k in range(n):
        a, c = sorted((x0 + richting * T * k, x0 + richting * (T * (k + 1) + .03)))
        p.box(a, c, y1, y1 + b, z + R * (k + 1) - .10, z + R * (k + 1), "stone", tone(col, .97 if k % 2 else .92), .012)
    for y in (y1 + .06, y1 + b - .06):
        p.sweep([(x0, y, z + .0), (x0 + richting * T * n, y, z + h - .06)], rect(-.05, .05, -.16, .10), "paint", col, up=(0, 0, 1))
    y = y1 + b - .04
    p.pipe([(x0, y, z + 1.0), (x0 + richting * T * n, y, z + h + 1.0)], .035, "steel", rail, 7)
    for k in range(0, n + 1, 3):
        x = x0 + richting * T * k
        p.cyl((x, y, z + R * k), (x, y, z + R * k + 1.0), .02, "steel", rail, 6)
    for k in range(0, n, 2):
        a, c = sorted((x0 + richting * T * k, x0 + richting * T * (k + 2)))
        g.doos(a, c, y1, y1 + b, z + R * (k + 1.5), z + R * k - .3, True)
    x1 = x0 + richting * T * n
    if bordes:
        x2 = x1 + richting * bordes
        a, c = sorted((x1, x2))
        p.box(a, c, y1, y1 + b, z + h - .16, z + h, "stone", col, .015)
        g.doos(a, c, y1 - .05, y1 + b, z + h, z + h - .3, True)
        p.pipe([(x1, y, z + h + 1.0), (x2 - richting * .04, y, z + h + 1.0), (x2 - richting * .04, y1 + .05, z + h + 1.0)], .035, "steel", rail, 7)
        for q in ((x2 - richting * .04, y), ((x1 + x2) / 2, y), (x2 - richting * .04, y1 + .05)):
            p.cyl((*q, z + h), (*q, z + h + 1.0), .02, "steel", rail, 6)
        g.doos(a, c, y1 + b - .1, y1 + b, z + h + 1.0, z + h)
        g.doos(*sorted((x2 - richting * .1, x2)), y1, y1 + b, z + h + 1.0, z + h)
        for q in (a + .10, c - .10):                       # posts carry it
            p.box(q - .05, q + .05, y1 + b - .16, y1 + b - .06, z, z + h - .16, "paint", col, .008)
    return x1


def terrasblok():
    """Every floor lies a terrace further back; white waves along the edges, gardens, a stair that climbs from terrace to terrace
    and a red slide that goes down over all of them."""
    w, d = 34., 22.
    g = Gebouw("Terrasblok", w, d, 401)
    p, rng = g.p, g.rng
    H, S, t, n = 4.2, 3.5, 3.4, 4
    fr, hout, aq = "#33403e", "#d9a566", "#4fc0c8"
    golf = lambda x, k: .42 * math.sin(x * .52 + k * 1.7)
    o = blokvorm(w, d)
    ijs = pui(14, "", "#f4f1ea", "#2f8f9a", "#ffffff", "#ff7fa8", "#fff6e6", bloem=False)
    surf = pui(16, "", "#f4f1ea", "#2f8f9a", "#ffffff", "#4fc0c8", "#fff6e6", bloem=False)
    gl = glasvak(WIT, aq, "kantoor", n=2, band=.45, vinuit=.03)
    zij = raamvak("stuc", WIT, 1.6, .8, 2.7, soort="strak", lintel=None, sill=None, frame=fr)
    g.ring(o, 0, H, lambda i, L: [(ijs, 7.2), (lobby("DE GOLF", fr, 2.4), 7.6), (surf, 7.2), (gl, 4.0), (gl, 4.0), (gl, 4.0)] if i == 0 else [zij] * max(1, int(L / 3.6)))
    ra = raamvak("stuc", WIT, 3.0, .08, 2.85, soort="strak", lintel=None, sill=None, frame=fr, kans=.8)
    rh = raamvak("wood", hout, 3.0, .08, 2.85, soort="strak", lintel=None, sill=None, frame=fr, kans=.8)
    tr = blind("stuc", WIT)
    trapx = [(-9.6, -1), (-16.1, 1), (-9.6, -1), (-16.1, 1)]  # where the stairs begin on every terrace
    N = 80
    for k in range(1, n + 1):
        z = H + S * (k - 1)
        y0 = -t * k
        q = rechthoek(-w / 2, w / 2, y0, -d)
        m = 9
        g.ring(q, z, S, lambda i, L: [tr if j < 2 else (rh if (j + k) % 3 == 0 else ra) for j in range(m)] if i == 0 else [zij] * max(1, int(round(L / 3.6))))
        # the terrace before it: a slab with a wavy white edge
        xs = np.linspace(-w / 2, w / 2, N + 1)
        rand = np.array([(x, y0 + t + (golf(x, k) if abs(x) < w / 2 - .8 else 0)) for x in xs])
        vloer = np.vstack([rand, [(w / 2, y0 - .1), (-w / 2, y0 - .1)]])
        p.plate(vloer, (), z + .06, .40, "paint", WIT)
        p.plate(dij(np.vstack([rand + [0, -.35], [(w / 2, y0 - .05), (-w / 2, y0 - .05)]]), -.02), (), z + .09, .05, "teak", WHITE)
        strook(p, rand, [(0, -.42), (.10, -.36), (.12, -.05), (.05, .10), (-.12, .10)], "gloss", WIT, False, z=z)
        strook(p, rand, [(.02, -.52), (.08, -.50), (.08, -.44), (.02, -.42)], "gloss", aq, False, z=z)
        # its rail of glass, with a gap where the slide crosses
        gx = {1: 9.0, 2: 4.2, 3: -.8, 4: -5.8}[k]
        tx = {1: (-17.1, -15.5), 2: (-10.4, -8.9), 3: (-16.3, -14.8), 4: (-10.4, -8.9)}[k]     # and one where the stairs from below arrive
        los = [i for i, x in enumerate(xs) if (abs(x - gx) > 1.0 and not tx[0] < x < tx[1])]
        stuk = [rand[np.array(r)] for r in np.split(np.array(los), np.where(np.diff(los) > 1)[0] + 1) if len(r) > 1]
        for r in stuk:
            glaswand(p, r + [0, -.12], z + .09, 1.0, "#bfe8ea")
            for a, b in [(r[i], r[min(i + 8, len(r) - 1)]) for i in range(0, len(r) - 1, 8)]:
                g.doos(float(a[0]), float(b[0]), float(min(a[1], b[1])) - .2, float(max(a[1], b[1])) - .02, z + 1.1, z - .3)
        for r in stuk:                                     # troughs of flowers behind the glass
            for a, b in zip(r[2:-6:14], r[8::14]):
                if a[0] < -8.6:                            # there he walks from one flight to the next
                    continue
                yy = min(a[1], b[1]) - .75
                plantenbak(p, a[0], b[0], yy, yy + .42, z + .09, .42, rng, (WIT, hout, aq)[(k + int(a[0])) % 3], .45)
        # what they put on it
        for j in range(5):
            x = -5.5 + j * 4.7 + (k % 2) * .8
            if abs(x - gx) < 2.2 or abs(x - (gx - 2.4)) < 1.9 or x > w / 2 - 1.5:
                continue
            c = (("#e8452e", "#fff6e2"), ("#2f8fd0", "#ffffff"), ("#ffc52e", "#ffffff"), ("#ff7fa8", "#ffffff"))[(j + k) % 4]
            y = y0 + 1.25
            r = rng.random()
            if r < .42:
                p.put(parasol(*c, 1.15, 2.35), [(x, y, z + .09)])
                p.put(chair("#ffffff"), [(x - .75, y + .05, z + .09), (x + .75, y + .05, z + .09)], [PI / 2, -PI / 2])
                p.put(table(.34), [(x, y, z + .09)])
            elif r < .62:
                boompje(p, x, y, z + .5, .85, 1.3, rng, LOOF[(j + k) % 3])
                p.lathe([(0, 0), (.34, 0), (.42, .50), (.34, .50), (0, .42)], "gloss", c[0], 16, (x, y, z + .09))
            elif r < .8:                                   # a surfboard and a paddling pool
                p.lathe([(.85, 0), (.95, .15), (.85, .30), (.72, .15), (.85, 0)], "gloss", c[0], 22, (x, y, z + .09), 80)
                p.lathe([(.80, .20), (0, .20)], "glow", rgb("#5fd4ea", .25), 22, (x, y, z + .09))
                q_ = Part()
                q_.plate(np.array([(.24 * math.sin(a) * (1 - .3 * math.cos(a)), 1.05 * math.cos(a)) for a in np.linspace(0, 2 * PI, 25)[:-1]][::-1]), (), .03, .06, "gloss", c[0])
                p.put(q_, [(x + 1.4, y0 + .18, z + 1.15)], R=STAND)
            else:
                from huizen_ import kleren
                kleren(p, x - 1.1, x + 1.1, y - .2, z + 1.95, rng)
                for u in (-1.1, 1.1):
                    p.cyl((x + u, y - .2, z), (x + u, y - .2, z + 2.05), .022, "steel", "#cfd6da", 6)
        g.doos(-w / 2, w / 2, y0 - .2, y0 + t, z + .09, z - .4 if k > 1 else 0., True) if k > 1 else None
    # its body: one box per floor
    g.doos(-w / 2, w / 2, -d, 0, H + .09)
    for k in range(1, n + 1):
        g.doos(-w / 2, w / 2, -d, -t * k, H + S * k + .1)
    # stairs from the street to the first terrace, then from terrace to terrace
    buitentrap(g, -9.2, -1, .12, 1.35, .0, H + .09, 25)
    p.box(-w / 2, -15.8, .0, 1.5, H - .15, H + .09, "paint", WIT, .02)
    g.doos(-w / 2, -15.8, -.3, 1.5, H + .09, H - .3, True)
    for k in range(1, n + 1):
        z = H + S * (k - 1) + .09
        x0, r = trapx[(k - 1) % 4]
        x0 = -15.6 if k % 2 else -9.6
        r = 1 if k % 2 else -1
        x1 = buitentrap(g, x0, r, -t * k + .02, 1.2, z, S, 20, bordes=1.25)
    z = H + S * n
    # the roof: boards, a pool to splash in, a bar under a sail, the start of the slide
    q = rechthoek(-w / 2, w / 2, -t * n, -d)
    p.plate(q, (), z + .10, .3, "teak", WHITE)
    strook(p, q, [(0, -.42), (.12, -.36), (.14, .0), (.05, .16), (-.2, .16)], "gloss", WIT, z=z)
    for a, b in ((-14.7, -11.6), (-7.4, w / 2 - .15)):       # open for the stairs, and where the slide goes over the edge
        glaswand(p, [(a, -t * n - .12), (b, -t * n - .12)], z + .10, 1.0, "#bfe8ea")
        g.doos(a, b, -t * n - .2, -t * n - .02, z + 1.1, z)
    glaswand(p, [(w / 2 - .15, -t * n - .12), (w / 2 - .15, -d + .15)], z + .10, 1.0, "#bfe8ea")
    glaswand(p, [(w / 2 - .15, -d + .15), (-w / 2 + .15, -d + .15)], z + .10, 1.0, "#bfe8ea")
    glaswand(p, [(-w / 2 + .15, -d + .15), (-w / 2 + .15, -t * n - .12)], z + .10, 1.0, "#bfe8ea")
    p.box(2.5, 13.5, -d + 1.2, -t * n - 1.6, z + .1, z + .62, "stone", "#e9e2d2", .05)
    p.box(3.0, 13.0, -d + 1.7, -t * n - 2.1, z + .52, z + .64, "glow", rgb("#4fd0e8", .22), 0)
    for x, y, c in ((5.0, -17.4, "#ff7fa8"), (9.4, -18.6, "#ffd23f"), (11.2, -16.6, "#4fb86a")):
        p.lathe([(.34, -.12), (.46, 0), (.34, .12), (.22, 0), (.34, -.12)], "gloss", c, 20, (x, y, z + .72), 80)
    for x in (4.2, 7.0, 9.8):
        p.put(chair("#ffffff"), [(x, -t * n - .9, z + .1)], PI)
    for x, y in ((-6.0, -20.0), (-1.0, -20.0), (-6.0, -16.4), (-1.0, -16.4)):
        p.cyl((x, y, z), (x, y, z + (3.4 if y > -18 else 2.6)), .07, "gloss", WIT, 9)
    P = [[(x, y, z + (3.4 if v else 2.6) - .55 * math.sin(PI * u) - .0) for u, x in zip(np.linspace(0, 1, 9), np.linspace(-6.0, -1.0, 9))] for v, y in ((0, -20.0), (1, -16.4))]
    p.sheet(P, "fabric", "#ffc52e", two=True)
    p.box(-5.6, -1.4, -20.4, -19.6, z + .1, z + 1.15, "wood", hout, .03)
    for k in range(7):
        p.lathe([(0, 0), (.05, 0), (.05, .16), (.02, .22), (0, .24)], "gloss", ("#e8362f", "#4fb86a", "#ffc52e", "#2f8fd0")[k % 4], 8, (-5.2 + k * .6, -20.0, z + 1.15))
    boompje(p, 15.2, -15.0, z + .5, 1.1, 1.8, rng, LOOF[1])
    boompje(p, 15.2, -20.4, z + .5, 1.0, 1.6, rng, LOOF[0])
    for y in (-15.0, -20.4):
        p.lathe([(0, 0), (.55, 0), (.65, .55), (.5, .55), (0, .46)], "gloss", WIT, 18, (15.2, y, z + .1))
    garland(p, (-6, -16.4, z + 3.3), (2.4, -14.2, z + 2.6), .5, .5, ("#ffdca0", "#ffb0d0", "#a8ecff"), .06)
    # the slide
    zt = lambda y: H + S * (min(n, max(0, math.ceil(-y / t))) - 1) + .09 if y < 0 else 0.
    P = [(-11.2, -15.3, z + 1.25), (-10.0, -14.6, z + 1.10), (-6.0, -10.35, z - 2.05), (-1.0, -6.95, z - 5.55), (4.0, -3.55, z - 9.05), (8.8, .15, z - 12.55), (12.4, 2.0, 1.75), (14.9, 2.35, .52), (16.2, 2.35, .22)]
    l = buig(P, 100)
    goot(p, l, grond=lambda x, y: zt(y - .5))
    glij(g, l, 30)
    for k in range(4):                                     # its little steps
        p.box(-13.0 + k * .3, -11.4, -16.0, -14.6, z + .1 + .28 * k, z + .1 + .28 * (k + 1), "gloss", ("#ffcf3a", "#4fc0c8")[k % 2], .02)
        g.doos(-13.0 + k * .3, -11.4, -16.0, -14.6, z + .1 + .28 * (k + 1), 0, True)
    p.box(-11.8, -10.6, -16.4, -14.2, z + 1.10, z + 1.2, "gloss", "#ffcf3a", .02) if False else None
    g.top = (-1.0, -18.2, z + .1, 0.)
    g.lamp(-6.2, 1.0, 2.9, 260.)
    g.lamp(-13.4, 1.0, 2.9, 220.)
    g.lamp(1.2, 1.0, 2.9, 260.)
    g.lamp(-3.5, -18., z + 2.4, 300.)
    g.top = None
    g.deuren = [(-6.1, 0., 4., 0.), (-9.0, 1.4, 2.4, 0.)]
    return g.klaar()


def poortflat():
    """A block with a gate through it as wide as a street: under the arch a sky full of stars."""
    w, d = 36., 16.
    g = Gebouw("Poortflat", w, d, 402)
    p, rng = g.p, g.rng
    H, S, G, hoog = 5.0, 3.4, 7.0, 16.0
    mat, col, fr = "steenlicht", BRICKS["roze"], "#2f3f4a"
    cols = ("#ffc52e", "#2f9fc8", "#e8573a", "#4fb86a", "#ff8fb0")
    lo = [loggia(mat, col, 1.35, fr, "glas", "#cfe8ec", vol=1., dicht=.18, plafond=c) for c in cols]
    ra = raamvak(mat, col, 1.9, .35, 2.75, soort="strak", lintel=None, sill=WIT, frame=fr, kans=.75, bloem=.25)
    benen = [rechthoek(-w / 2, -G, 0, -d), rechthoek(G, w / 2, 0, -d)]
    g.grond = benen
    r_ = 3.0                                               # the arch: rounded upper corners of the gate
    for b, q in enumerate(benen):
        L_ = lobby("DE POORT" if b == 0 else "", fr, 2.4)
        g.ring(q, 0, H, lambda i, L: [glasvak(fr, "#e8d3c4", "kantoor", n=1, band=.45), (L_, 6.0), glasvak(fr, "#e8d3c4", "kantoor", n=1, band=.45)] if i == 0 else [pui(3 if b else 13, "", cols[b * 2], tone(cols[b * 2], .5), WIT, cols[b * 2], "#fff6e6", deur=False)] * 2 if (i == 1 and b == 0) or (i == 3 and b == 1) else [ra] * max(1, int(L / 3.2)))
        for e in range(3):
            z = H + S * e + (hoog - H - 3 * S) * 0
            g.ring(q, z, S, lambda i, L: [(lo[(j + e) % 5] if (j + e) % 2 else ra) for j in range(3)] if i in (0, 2) else [ra] * 4)
            strook(p, q, [(0, -.06), (.07, -.05), (.07, .07), (0, .08)], "paint", WIT, z=z)
        strook(p, q, [(0, hoog - H - 3 * S), (0, 0)][::-1], mat, col, z=H + 3 * S)
    # over the gate
    z0 = hoog
    q = blokvorm(w, d)
    n = 8
    strook(p, q, [(0, -.5), (.16, -.45), (.16, .06), (0, .10)], "gloss", WIT, z=z0)
    for e in range(n):
        z = z0 + S * e
        g.ring(q, z, S, lambda i, L: [(lo[(j * 2 + e) % 5] if (j + e) % 2 else ra) for j in range(10)] if i in (0, 2) else [ra] * 5)
        strook(p, q, [(0, -.06), (.07, -.05), (.07, .07), (0, .08)], "paint", WIT, z=z) if e else None
    z = z0 + S * n
    # the ceiling of the gate: rounded, dark blue, with stars and a moon
    a = np.linspace(0, PI / 2, 8)
    boog_ = np.array([(-G, 6.0)] + [(-G + r_ - r_ * math.cos(t), hoog - .1 - r_ + r_ * math.sin(t)) for t in a] + [(G - r_ + r_ * math.sin(t), hoog - .1 - r_ + r_ * math.cos(t)) for t in a] + [(G, 6.0)])
    P = np.array([[(x, .02, z_), (x, -d - .02, z_)] for x, z_ in boog_])
    p.sheet(P, "gloss", "#1d2f6f", two=True, smooth=True)
    for y in (.02, -d - .02):                              # the corners between arch and wall
        for s in (-1, 1):
            c = [(s * G, hoog)] + [(s * (G - r_ + r_ * math.cos(t)), hoog - .1 - r_ + r_ * math.sin(t)) for t in a] + [(s * (G - r_), hoog)]
            upright(p, np.array(c if s > 0 else c[::-1]) if False else np.array(sorted_ccw(c)), (), max(y, y) if y > -1 else y + .3, .3, mat, col)
        p.sweep([(x, y, z_) for x, z_ in boog_], rrect(-.18, .18, -.18, .18, .06, 2), "gloss", WIT, up=(0, 1, 0))
    looplicht(p, punten([(x * .985, .24, z_ - .1) for x, z_ in boog_], .75), .09, ("#ffe08a", "#a8ecff"), 6)
    looplicht(p, punten([(x * .985, -d - .24, z_ - .1) for x, z_ in boog_], .75), .09, ("#ffe08a", "#a8ecff"), 6)
    st = np.array([(r * math.sin(t), r * math.cos(t)) for t, r in zip(np.arange(10) * PI / 5, [1., .42] * 5)])
    ster = Part().plate(st[::-1], (), .03, .03, "glowpaint", rgb("#ffe9a0", .85))
    for _ in range(46):
        x, y = rng.uniform(-G + r_ * .7, G - r_ * .7), rng.uniform(-d + .7, -.7)
        s = rng.uniform(.16, .52)
        p.put(ster, [(x, y, hoog - .16)], rng.uniform(0, 2), s, R=rotx(PI) @ rotz(rng.uniform(0, 2))) if False else p.put(Part().ball((0, 0, 0), .5, "glowpaint", rgb(("#ffe9a0", "#ffffff", "#a8ecff")[int(rng.integers(0, 3))], .85), 8, 5), [(x, y, hoog - .13)], 0., np.array([[s * .5, s * .5, s * .3]]))
    for x, y, s in ((-2.8, -4.0, 1.25), (3.2, -11.0, 1.4), (-1.0, -12.4, .9), (2.4, -5.4, .8)):
        q_ = Part()
        q_.plate(st, (), .05, .05, "glowpaint", rgb("#ffe08a", .9))
        p.put(q_, [(x, y, hoog - .11)], R=rotx(PI), scale=s)
    maan = np.array([(1.5 * math.cos(t), 1.5 * math.sin(t)) for t in np.linspace(-1.9, 1.9, 21)] + [(-.55 + 1.62 * math.cos(t) * .98, 1.62 * math.sin(t) * .88) for t in np.linspace(1.42, -1.42, 17)])
    q_ = Part().plate(maan[::-1] if np.cross(maan[1] - maan[0], maan[5] - maan[1]) < 0 else maan, (), .05, .05, "glowpaint", rgb("#fff2c8", .95))
    p.put(q_, [(-.2, -8.0, hoog - .11)], R=rotx(PI))
    for x in (-G + .3, G - .3):                            # benches and lamps in the gate
        for y in (-4., -12.):
            p.box(x - .25, x + .25, y - 1.1, y + 1.1, .38, .46, "wood", "#c98f56", .02)
            for v in (-.8, .8):
                p.box(x - .2, x + .2, y + v - .06, y + v + .06, 0, .38, "gloss", fr, .01)
    # the roof: a garden with trees, a windmill, panels
    kroon(p, q, z, .55, .30, WIT, False)
    p.plate(dij(q, -.3), (), z + .35, .2, "turf", "#6fa84a")
    glaswand(p, dij(q, -.5), z + .35, .95, closed=True)
    dakterras(p, -16.5, -7.5, -6.8, -1.2, z + .35, rng, 2)
    for x, y in ((-3, -4), (1.5, -11), (5, -5), (9, -12), (13.5, -3.6)):
        boompje(p, x, y, z + .35, 1.4, 2.1, rng, LOOF[int(abs(x)) % 3], .1)
    p.box(8.0, 14.5, -10.0, -6.0, z + .3, z + 3.0, mat, col, .05)
    zonnepanelen(p, 8.2, 14.3, -9.8, -6.2, z + 3.0, 2)
    p.box(-14, -8, -14.8, -11, z + .3, z + .9, "stone", "#e9e2d2", .04)
    p.box(-13.6, -8.4, -14.4, -11.4, z + .82, z + .92, "glow", rgb("#4fd0e8", .22), 0)
    for a0, a1 in ((-w / 2, -G), (G, w / 2)):
        g.doos(a0, a1, -d, 0, z + .35)
    g.doos(-w / 2, w / 2, -d, 0, z + .35, hoog - .4)
    for s in (-1, 1):
        g.lamp(s * (G - 1.), -2.5, 5.2, 260.)
        g.lamp(s * (G - 1.), -d + 2.5, 5.2, 260.)
        g.lamp(s * 12.5, 1.0, 2.9, 240., "#fff0d8")
    g.lamp(0, -8, 12.5, 420., "#ffe9c0")
    g.top = (4.0, -8.0, z + .37, 0.)
    g.top = None
    g.deuren = [(-12.5, 0., 4., 0.), (12.5, 0., 4., 0.)]
    return g.klaar()


def sorted_ccw(c):
    c = np.array(c, float)
    x, y = c[:, 0], c[:, 1]
    return c if (x * np.roll(y, -1) - np.roll(x, -1) * y).sum() > 0 else c[::-1]


def zeil():
    """A sailing ship of glass: a white mast, a sail that swells over the bay, striped like a spinnaker, with a crow's nest."""
    w, d = 30., 20.
    g = Gebouw("Zeil", w, d, 403)
    p, rng = g.p, g.rng
    H, S, n = 5.2, 3.45, 25
    top = H + S * n
    fr = "#e9eef0"
    xm = 11.6                                              # the mast
    yb = -9.0
    links = lambda t: xm - 24.6 * max(0., 1 - t ** 1.9) ** .86 - 1.2
    buik = lambda t: 7.4 * math.sin(PI * min(1., .30 + .70 * t)) ** .55 * (1 - .52 * t)

    def vorm(t, K=13, dik=5.6):
        xl, xr = links(t), xm - .5
        b, h = buik(t), dik * (1 - .55 * t)
        u = np.linspace(0, 1, K)
        voor = np.column_stack([xl + (xr - xl) * u, yb + b * np.sin(PI * u ** .85) ** .8 + .9])
        ach = np.column_stack([xl + (xr - xl) * u[::-1], yb - h * np.sin(PI * u[::-1] ** .8) ** .7 * .9 - .9])
        return np.vstack([voor, ach]), K

    # the foot: a deck like that of a ship, with a round hall
    o = rond(np.array([(-w / 2, -1.5), (-9, 0), (9, 0), (w / 2, -1.5), (w / 2, -d), (-w / 2, -d)]), [2.5, 6, 6, 2.5, 2., 2.], n=5)
    kort = lambda L: L < 2.2
    g.ring(o, 0, H, lambda i, L: [glasvak(fr, "#1f5f7a", "kantoor", n=1, band=.45)] if kort(L) else [glasvak(fr, "#1f5f7a", "kantoor", n=1, band=.45), (lobby("HET ZEIL", "#1f4a66", 2.8), 9.0), glasvak(fr, "#1f5f7a", "kantoor", n=1, band=.45)] if L > 11 and o[i][1] > -.2 else [glasvak(fr, "#1f5f7a", "kantoor", n=2, band=.45)] * max(1, int(L / 3)))
    strook(p, o, [(0, -.4), (.5, -.36), (.6, .0), (.5, .22), (-.2, .24)], "gloss", WIT, z=H)
    p.plate(o, (), H + .12, .4, "teak", WHITE)
    leuning(p, dij(o, .3), H + .2, 1.0, "#cfd6da", True, .35, "steel")
    kleur = ["#ffffff", "#ffffff", "#e8573a", "#e8573a", "#ffffff", "#ffffff", "#2f7fc0", "#2f7fc0", "#ffffff", "#ffffff", "#ffc52e", "#ffc52e"]
    rand_l, rand_r = [], []
    for e in range(n + 1):
        t = e / n
        z = H + .12 + S * e
        q, K = vorm(t)
        rand_l.append((*q[0], z))
        lip = dij(q, .45)
        p.plate(lip, (), z + .12, .30, "gloss", WIT)
        c = kleur[(e // 1) % 12]
        strook(p, lip, [(0, -.20), (.06, -.18), (.06, .12), (0, .14)], "gloss", c if c != "#ffffff" else WIT, z=z)
        if e == n:
            break
        q2, _ = vorm((e + .5) / n)
        L = np.linalg.norm(np.roll(q2, -1, 0) - q2, axis=1)
        tint = tuple(.55 + .45 * v for v in rgb(c)[:3]) if c != "#ffffff" else (1., 1., 1.)
        v1 = glasvak("#f4f6f7", c, "kantoor", tint, n=1, vinuit=.03, band=.32 if c == "#ffffff" else .55)
        v2 = glasvak("#f4f6f7", c, "kamerbreed", tint, n=1, vinuit=.03, band=.32 if c == "#ffffff" else .55)
        g.ring(q2, z + .12, S - .30, lambda i, l: None if l < .25 else [v1 if (i + e) % 4 else v2] * max(1, int(round(l / 3.4))), soorten=2)
        if e % 3 == 1:                                     # somebody on a balcony: plants along the front
            for i in range(2, K - 3, 3):
                m_ = (lip[i] + lip[i + 1]) / 2
                ee = unit(lip[i + 1] - lip[i])
                bb = Part()
                groen(bb, (-.9, -.42, 0), (.9, -.08, .55), 60, rng, .18)
                zet(p, bb, [(*m_, z + .12)], math.atan2(ee[1], ee[0]))
    # the leech of the sail: a white spar along the left side, and the mast
    rug = np.array(rand_l) + [-.35, 0, .05]
    p.sweep(rug, rrect(-.34, .34, -.42, .42, .16, 3), "gloss", WIT, up=(0, 1, 0))
    looplicht(p, punten(rug + [-.36, .25, 0], 2.0), .13, ("#ffe9b8", "#a8ecff"), 6)
    p.lathe([(1.15, 0), (1.05, 12), (.80, 60), (.52, top + 1.), (.30, top + 5.5), (0, top + 5.6)], "gloss", WIT, 24, (xm + .5, yb, H - .2), 60)
    for z in np.arange(12, top, 8.6):
        r = 1.05 - .5 * z / top
        p.lathe([(r + .10, -.16), (r + .22, -.12), (r + .22, .12), (r + .10, .16), (r, 0)], "gloss", GOLD, 24, (xm + .5, yb, z), 60)
    # the crow's nest near the top, a pennant, stays to the deck
    zk = top - 9.0
    p.lathe([(.9, -1.2), (2.0, -.2), (2.15, 0), (2.15, .16), (0, .16)], "gloss", "#e8573a", 28, (xm + .5, yb, zk), 50)
    leuning(p, cirkel(xm + .5, yb, 2.0, 24), zk + .16, 1.0, WIT, True, .3, "gloss")
    mens(p, xm + .5, yb + 1.3, zk + .7, rng, True, 1.2)
    zz = top + 5.0
    rows = [[(xm + .5 - .1 - u * 7.0, yb + .5 * math.sin(u * 8), zz - .3 - u * .5 + v * (.95 * (1 - u) + .05)) for v in (-1, 1)] for u in np.linspace(0, 1, 18)]
    p.sheet(rows, "fabric", "#e8362f", None, True, two=True)
    p.ball((xm + .5, yb, top + 5.7), .28, "lamp", rgb("#ff5a3a"), 10, 6)
    for (x, y), z in (((w / 2 - .6, -2.2), top - 2), ((w / 2 - .6, -d + 1.), top - 2), ((w / 2 - .4, -d / 2), top - 22)):
        p.cyl((x, y, H + .2), (xm + .7, yb, z), .055, "steel", "#cfd6da", 6)
        looplicht(p, punten([(x, y, H + 1.), (xm + .7, yb, z)], 3.4), .11, ("#ffe08a", "#ff9ad0", "#a8ecff"), 6)
    # on the deck: a wheel, lifebuoys, a bell, palms
    from water import boei
    p.put(boei("#e8362f", .8), [(-11.5, -.65, 2.6), (11.5, -.65, 2.6)], R=STAND)
    for x in (-12.5, 12.6):
        boompje(p, x, -3.4, H + .1, 1.3, 2.3, rng, LOOF[0], .1)
    # its boxes
    g.doos(-w / 2 + .6, w / 2 - .6, -d, -.6, H + .12)
    g.doos(-w / 2, w / 2, -d + 1, -2.0, H + .12)
    m = 5
    for k in range(m):
        q, K = vorm((k + .35) / m)
        x0, x1 = q[:, 0].min(), q[:, 0].max()
        for a, b in ((x0, (x0 + x1) / 2), ((x0 + x1) / 2, x1)):
            s_ = q[(q[:, 0] > a - .1) & (q[:, 0] < b + .1)]
            g.doos(float(a), float(b), float(s_[:, 1].min()) + .8, float(s_[:, 1].max()) - .5, H + S * n * (k + 1) / m, H)
    g.doos(xm - .5, xm + 1.5, yb - 1., yb + 1., top + 3)
    g.doos(xm - 1.3, xm + 2.3, yb - 1.8, yb + 1.8, zk + .16, zk - .5, True)
    g.deuren = [(0., 0., 4.4, 0.)]
    g.lamp(0, 1.0, 2.9, 340., "#fff0d8")
    return g.klaar()


def kiezel():
    """A pile of pebbles, as he makes them on the beach: five round stones on top of each other, every one a house of its own,
    with gardens in the cracks."""
    w, d = 24., 24.
    g = Gebouw("Kiezel", w, d, 404)
    p, rng = g.p, g.rng
    m = np.array([0., -d / 2])
    S = 3.4
    st = [(11.4, 9.9, 5, WIT, 0., (0, 0)), (9.8, 9.2, 4, "#d9b28a", .5, (.9, .3)), (8.6, 7.9, 4, "#9fb4bd", 1.1, (-.8, -.3)), (7.0, 6.5, 3, "#d88a6a", .3, (.6, .2)), (5.2, 4.7, 3, WIT, .9, (-.3, 0))]
    z = 0.
    N = 28
    deur_i = 0
    for j, (a, b, n, col, draai__, off) in enumerate(st):
        c = m + np.array(off)
        h = S * n + (1.0 if j == 0 else .6)
        prof = lambda u: max(.0, 1 - abs(u) ** 2.5) ** .42     # u from -1 (foot) to 1 (top)
        z0 = z
        for e in range(n):
            u = (e + .5) / n * 2 - 1
            f = prof(u * (.93 if j else .86) if u > 0 or j else u * .62)
            ff = [prof(((e + v) / n * 2 - 1) * (.93 if j else (.86 if (e + v) / n > .5 else .62))) for v in (0, 1)]
            hh = S + (.9 if j == 0 and e == 0 else 0)
            q = draai(cirkel(0, 0, a * f, N, b * f), draai__) + c
            lip = dij(q, .55)
            if j == 0 and e == 0:
                i0 = int(np.argmax((q[:, 1] + np.roll(q, -1, 0)[:, 1])))
                g.grond = [q]
                L = np.linalg.norm(q[(i0 + 1) % N] - q[i0])
                gl = glasvak("#2f3a42", "#c9a27a", "kantoor", n=1, band=.4)
                hal = lobby("", "#2f3a42", 1.8)
                g.ring(q, 0, hh, lambda i, l: [hal] if i == i0 else [gl])
                k = (q[i0] + q[(i0 + 1) % N]) / 2
                yaw = math.atan2(*(q[(i0 + 1) % N] - q[i0])[::-1])
                deur = (float(k[0]), float(k[1]), 2.2, float(yaw))
            else:
                r1 = glasvak(WIT, col, "kamerbreed", n=1, band=.30, vinuit=.03)
                r2 = glasvak(WIT, col, "kantoor", n=1, band=.85, vinuit=.03)
                r3 = raamvak("stuc", col, 1.2, .5, 2.6, soort="strak", lintel=None, sill=None, frame="#33403e", kans=.8)
                g.ring(q, z, hh - .3, lambda i, l: [(r1, r2, r1, r3)[(i * 3 + e * 2 + j) % 4]], soorten=2)
            z += hh
            # the skin between the floors: a soft rounded band
            p.plate(lip, (), z + .02, .34, "stuc", col) if e < n - 1 else None
            strook(p, lip, [(-.5, -.42), (-.10, -.36), (.04, -.20), (.04, .0), (-.06, .12), (-.5, .14)], "stuc", col, z=z - .02)
            if e < n - 1 and (e + j) % 2 == 0:
                glaswand(p, dij(lip, -.12), z + .02, .9, "#cfe8ec", "#e2e7ea", closed=True)
                for _ in range(4):
                    i = int(rng.integers(0, N))
                    v = (lip[i] + lip[(i + 1) % N]) / 2 + (c - (lip[i] + lip[(i + 1) % N]) / 2) * .045
                    p.lathe([(0, 0), (.18, 0), (.24, .34), (.18, .34), (0, .28)], "gloss", ("#e8573a", "#ffc52e", "#2f9fc8", WIT)[int(rng.integers(0, 4))], 12, (*v, z + .02))
                    groen(p, (v[0] - .3, v[1] - .3, z + .32), (v[0] + .3, v[1] + .3, z + 1.3), 50, rng, .19)
        # the top of the stone: domed, with a garden in the crack where the next one rests
        f = prof(.86 if j == 0 else .93)
        q = draai(cirkel(0, 0, a * f, N, b * f), draai__) + c
        kap = [(1.0, .05), (.86, .34), (.62, .55), (.0, .62)]
        o1 = dij(q, .5)
        rijen_ = [np.column_stack([c + (o1 - c) * k_, np.full(N, z + h_)]) for k_, h_ in kap[:-1]]
        P = np.array([np.vstack([r, r[:1]]) for r in rijen_])
        p.sheet(P, "stuc", col, two=True)
        p.plate(c + (o1 - c) * .62, (), z + .56, .2, "turf", "#6fa84a")
        if j < len(st) - 1:
            na = st[j + 1]
            for i in range(0, N, 2):
                v = c + (o1[i] - c) * .80
                r_ = np.linalg.norm((v - (m + na[5])) / [na[0], na[1]])
                if r_ > .72:
                    groen(p, (v[0] - .8, v[1] - .8, z + .30), (v[0] + .8, v[1] + .8, z + 1.25), 60, rng, .22)
                    if i % 6 == 0 and r_ > .95:
                        boompje(p, *v, z + .35, .8, 1.5, rng, LOOF[(i + j) % 3])
            looplicht(p, [(*(c + (o1[i] - c) * .93), z + .30) for i in range(N)], .10, ("#ffe08a", "#ff9ad0", "#a8ecff"), 6)
            z += .6
        g.doos(float(c[0] - a * .74), float(c[0] + a * .74), float(c[1] - b * .74), float(c[1] + b * .74), z + .0, z0 if j else 0.)
        g.doos(float(c[0] - a * .93), float(c[0] + a * .93), float(c[1] - b * .42), float(c[1] + b * .42), z + .0, z0 if j else 0.)
        g.doos(float(c[0] - a * .42), float(c[0] + a * .42), float(c[1] - b * .93), float(c[1] + b * .93), z + .0, z0 if j else 0.)
    # on top: a nest with an egg and a gull as big as he is
    c = m + np.array(st[-1][5])
    from water import meeuw
    for k in range(60):
        t = rng.uniform(0, 2 * PI)
        p.cyl((c[0] + 1.5 * math.cos(t), c[1] + 1.5 * math.sin(t), z + .7 + rng.uniform(0, .5)), (c[0] + 1.6 * math.cos(t + .7), c[1] + 1.6 * math.sin(t + .7), z + .8 + rng.uniform(0, .5)), .07, "wood", ("#8a6a4a", "#a5845c", "#6f5840")[k % 3], 5)
    ell(p, (c[0] - .5, c[1] + .5, z + 1.15), (.38, .38, .5), "#bfe0ea", "gloss", 16, 9)
    meeuw(p, c[0] + .4, c[1] - .2, z + .85, 1.9, 6.0)
    g.deuren = [deur]
    g.lamp(deur[0], deur[1] + 1.2, 2.9, 320., "#fff0d8")
    return g.klaar()


def lijst():
    return [("Terrasblok", terrasblok), ("Poortflat", poortflat), ("Zeil", zeil), ("Kiezel", kiezel)]
