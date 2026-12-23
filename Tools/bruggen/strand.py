"""Something small to do on every islet: shells that sound when he runs over them, a sand castle he climbs and slides down from, a diving board on the
bridge, jellyfish to bounce on, turtles that have just hatched and crawl to the sea. x along the road or the way up, y to the right, z up from the sand."""
from basis import *

ZAND, ZAND2, ZAND3 = "#ecd29a", "#d9b878", "#f6e6bd"
WIT, ROOD, BLAUW, GEEL_ = "#f6f6f3", "#e2473c", "#2c86d1", "#ffc72e"


def schelp(kleur, rand):
    """A scallop as large as a drum, lying on its back in the sand: 1.5 m wide, ribbed, with a light middle. The hinge at -x."""
    p = Part()
    n, m = 45, 9
    a = np.radians(np.linspace(-128, 128, n))
    r = np.linspace(0, 1, m)
    A, S = np.meshgrid(a, r, indexing="ij")
    rib = .5 + .5 * np.cos(A * 13)
    vorm = (.74 + .05 * rib) * (1 - .22 * (np.abs(A) / math.radians(128)) ** 3)
    X = -.42 + np.cos(A) * S * vorm + .42 * S * 0
    Y = np.sin(A) * S * vorm * 1.02
    Z = .30 * np.sin(np.clip(S, 0, 1) * PI * .62) * (1 - .35 * S) + .035 * rib * S + .02
    X = X + .30 * S
    C = np.ones((n - 1, m - 1, 4))
    k0, k1, k2 = (np.array(rgb(c)[:3]) for c in (rand, kleur, "#fff6ea"))
    for j in range(m - 1):
        t = (j + .5) / (m - 1)
        c = k0 + (k1 - k0) * min(1, t * 1.6) if t < .62 else k1 + (k2 - k1) * ((t - .62) / .38)
        C[:, j, :3] = c
    C[:, :, :3] *= (.90 + .12 * rib[:-1, 1:])[..., None]
    p.sheet(np.stack([X, Y, Z], 2), "gloss", np.clip(C, 0, 1).astype(F), None, True, two=True)
    p.ball((-.46, 0, .07), (.13, .24, .09), "gloss", rand, 14, 8)
    k = Klei(.08)                                          # it lies in a hollow of sand
    rng = np.random.default_rng(7)
    for t in np.linspace(0, 2 * PI, 15)[:-1]:              # pushed up by the water: low, uneven, open here and there
        r, h = .88 + rng.uniform(-.07, .10), rng.uniform(.03, .10)
        k.bol((-.10 + math.cos(t) * r, math.sin(t) * r, -.03), (rng.uniform(.20, .32), rng.uniform(.20, .32), h + .03), ZAND, .12)
    k.af(p, .055, ruw=.02, grof=.3)
    return p


def toren(k, p, x, y, r, h, vlag=None):
    """A tower from a bucket: a little narrower on top, teeth round it."""
    k.vorm(lambda P: np.maximum(np.hypot(P[..., 0] - x, P[..., 1] - y) - (r - .10 * np.clip(P[..., 2] / h, 0, 1) * r), np.maximum(P[..., 2] - h, -.4 - P[..., 2])) - .02, (x - r - .1, y - r - .1, -.4), (x + r + .1, y + r + .1, h + .1), ZAND, .10)
    k.vorm(lambda P: np.maximum(np.hypot(P[..., 0] - x, P[..., 1] - y) - r * .66, h - .16 - P[..., 2]), (x - r, y - r, h - .2), (x + r, y + r, h + .5), None, .04, cut=True)
    for i in range(8):
        a = i * PI / 4
        k.blok((x + math.cos(a) * r * .82, y + math.sin(a) * r * .82, h + .10), (.13, .13, .15), ZAND3, .05, .05, R=rotz(a))
    if vlag:
        p.cyl((x, y, h - .2), (x, y, h + 1.5), .025, "plank", "#c99a63", 6)
        u, v = np.meshgrid(np.linspace(0, 1, 8), np.linspace(0, 1, 5), indexing="ij")
        p.sheet(np.stack([x + u * .85, y + 0 * u, h + 1.46 - v * .5 * (1 - u * .75) - .12 * u], 2), "vlagdoek", vlag, np.stack([u, v], 2), True)


def kasteel():
    """The sand castle: a court of 6.4 by 6.4 m at 1.3 m, four towers, a keep at 2.9 m in the middle; a stair in front (-x), a slide behind (+x)."""
    p = Part()
    k = Klei(.14)
    k.blok((0, 0, .45), (3.2, 3.2, .85), ZAND, .22)
    k.blok((0, 0, 2.0), (1.35, 1.35, .90), ZAND, .16)
    for i in range(8):                                     # the stair up to the court, and the one up to the keep
        x0 = -5.55 + i * .32
        k.blok((x0 + 1.3, 0, (i + 1) * .1625 - .75), (1.36, .95, .75), ZAND3 if i % 2 else ZAND, .05, .03)
    for i in range(8):
        x0 = -2.62 + i * .17
        k.blok((x0 + .8, 0, 1.3 + (i + 1) * .20 - .8), (.82, .78, .80), ZAND3 if i % 2 else ZAND, .04, .03)
    for s in (-1, 1):
        for x in (-3.0, 3.0):
            toren(k, p, x, s * 3.0, .95, 2.9, (ROOD, BLAUW, GEEL_, "#4f9a3c")[(x > 0) * 2 + (s > 0)])
        for i in range(5):                                 # teeth on the wall
            k.blok((-1.7 + i * .85, s * 3.02, 1.52), (.24, .15, .28), ZAND3, .06, .06)
        for y in (1.35, 2.0):
            k.blok((-3.02, s * y, 1.52), (.15, .22, .28), ZAND3, .06, .06)
            k.blok((3.02, s * y, 1.52), (.15, .22, .28), ZAND3, .06, .06)
        for i in range(3):
            k.blok((-1.0 + i * 1.0, s * 1.25, 3.08), (.20, .12, .24), ZAND3, .05, .05)
        k.buis([(1.3, s * .62, 3.05), (2.7, s * .62, 2.35), (4.6, s * .62, 1.05), (6.0, s * .62, .30), (7.0, s * .62, .16)], [.17] * 5, ZAND2, .08)       # the sides of the slide
        k.vorm(lambda P, s=s: np.maximum(np.abs(P[..., 1] - s * 2.2) - .34, np.hypot(np.maximum(0, P[..., 2] - .75), 0) - .34 + 0 * P[..., 0]) + 0 * P[..., 0], (3.0, s * 2.2 - .5, .0), (3.4, s * 2.2 + .5, 1.2), "#a9854c", .02, only=True)
    k.buis([(1.0, 0, 2.55), (2.7, 0, 1.92), (4.6, 0, .62), (6.0, 0, -.12), (7.0, 0, -.26)], [.55] * 5, ZAND3, .10)      # its bed
    k.af(p, .085, ruw=.018, grof=.35, kleur=.07)
    rng = np.random.default_rng(12)
    for i in range(46):                                    # shells and pebbles pressed into it
        s, w = int(rng.integers(4)), rng.uniform(-2.0, 2.0)
        x, y = ((3.22, w), (-3.22, math.copysign(1.2 + abs(w) * .4, w)), (w, 3.22), (w, -3.22))[s]
        p.ball((x, y, rng.uniform(.25, 1.1)), (.07, .07, .055), "gloss", ("#f5b7a5", "#ffffff", "#b8d8e8", "#f7d58a")[i % 4], 8, 6)
    p.lathe([(.26, 0), (.36, .62), (.38, .66), (.34, .66), (.25, .04), (.001, .04)], "gloss", ROOD, 22, (-4.4, 2.5, 0))        # the bucket and the spade of a giant
    p.pipe([(-4.4 + .37 * math.cos(a), 2.5, .62 + .34 * math.sin(a)) for a in np.linspace(0, PI, 11)], .022, "gloss", WIT, 6)
    p.cyl((-4.9, -2.4, .0), (-4.9, -2.15, 1.5), .05, "gloss", BLAUW, 8).box(-5.12, -4.68, -2.18, -2.10, 1.45, 1.53, "gloss", BLAUW, .02)
    return p


def duikplank():
    """A platform outside the railing with a springboard over the water: x along the road, +y away from it; 0 is the edge of the deck."""
    p = Part()
    p.box(-1.7, 1.7, -.15, 2.7, -.28, -.10, "verf", WIT, .02)
    for i in range(11):
        p.box(-1.7 + i * .309 + .01, -1.7 + (i + 1) * .309 - .01, -.10, 2.7, -.10, .02, "plank", ("#e9c48d", "#dcb277")[i % 2], .01)
    for s in (-1, 1):
        p.cyl((s * 1.45, 2.4, -7.), (s * 1.45, 2.4, -.2), .13, "verf", WIT, 12).cyl((s * 1.45, .1, -.9), (s * 1.45, 2.4, -.25), .06, "verf", WIT, 8)
        for y in (.15, 1.35, 2.6):
            p.cyl((s * 1.64, y, -.1), (s * 1.64, y, 1.12), .04, "verf", BLAUW, 8).ball((s * 1.64, y, 1.15), .06, "goud", WHITE, 10, 7)
        for z in (.55, 1.05):
            p.pipe([(s * 1.64, .1, z), (s * 1.64, 2.6, z)], .028, "verf", WIT, 8)
        p.pipe([(s * 1.64, 2.6, 1.05), (s * .55, 2.6, 1.05)], .028, "verf", WIT, 8)
        p.box(*sorted((s * .20, s * .50)), 1.2, 2.9, .02, .22, "verf", BLAUW, .02)
    y = np.linspace(.9, 5.6, 14)
    P = np.stack([np.stack([np.full(14, x), y, .24 + .010 * (y - .9) ** 2], 1) for x in (-.42, .42)])
    p.sheet(P, "verf", GEEL_, None, True, two=True).sheet(P - [0, 0, .06], "verf", "#e0a512", None, True, two=True)
    for i in range(6):
        p.box(-.42, .42, 3.4 + i * .36, 3.5 + i * .36, .245 + .010 * (2.5 + i * .36) ** 2, .262 + .010 * (2.6 + i * .36) ** 2, "verf", WIT, 0)
    q = Part()
    a = np.linspace(0, 2 * PI, 33)
    for i in range(8):                                      # a lifebuoy on the railing
        b = a[i * 4:i * 4 + 5]
        q.pipe(np.stack([np.cos(b) * .33, np.sin(b) * .33, 0 * b], 1), .085, "gloss", (ROOD, WIT)[i % 2], 10)
    p.put(q, [(1.72, .75, .62)], R=np.array([[0, 0, 1.], [1., 0, 0], [0, 1., 0]]))
    return p


def slier(p, pts, r0, r1, col, n=8):
    """A soft thread that gets thinner; it ends in a point."""
    P = np.asarray(pts, float)
    T = unit(np.gradient(P, axis=0))
    Q = unit(np.cross(T, [0, 0, 1.]))
    U = np.cross(Q, T)
    r = np.linspace(r0, r1, len(P))
    r[-1] = .001
    a = np.arange(n) / n * 2 * PI
    p.sheet(P[:, None] + (np.cos(a)[None, :, None] * Q[:, None] + np.sin(a)[None, :, None] * U[:, None] * .7) * r[:, None, None], "gloss", col, None, True, closed_v=True)


def springkwal(kleur, stip):
    """A jellyfish the size of a trampoline that lies on the beach and likes it when somebody jumps on it. Top at .62 m; 3.4 m across."""
    p = Part()
    n, m = 49, 13
    a, r = np.linspace(0, 2 * PI, n), np.linspace(0, 1, m)
    A, S = np.meshgrid(a, r, indexing="ij")
    R = S * (1.62 + .08 * np.cos(A * 8) * S ** 3)
    Z = .62 * (1 - S ** 2.6) + .10 * S ** 6 * (.5 + .5 * np.cos(A * 16))
    C = np.ones((n - 1, m - 1, 4))
    k0, k1 = np.array(rgb(kleur)[:3]), np.array(rgb(stip)[:3])
    for i in range(n - 1):
        for j in range(m - 1):
            f = (j + .5) / (m - 1)
            C[i, j, :3] = k1 if (.38 < f < .54 and (i // 3) % 4 < 2) or f > .92 or f < .12 else k0 * (.86 + .2 * (1 - f))
    C[..., 3] = .16
    p.sheet(np.stack([np.cos(A) * R, np.sin(A) * R, Z], 2), "gloss", np.clip(C, 0, 1).astype(F), None, True, two=True)
    rng = np.random.default_rng(9)
    for i in range(13):                                     # its threads lie round it in curls, thinner and thinner; none before its face
        b = -PI / 2 + .75 + i * (2 * PI - 1.5) / 12
        lang, golf, fase = rng.uniform(.75, 1.35), rng.uniform(.10, .17), rng.uniform(0, 6)
        t = np.linspace(0, 1, 23)
        zij = golf * np.sin(fase + t * 11.5) * np.minimum(1, t * 3) + .30 * t ** 2 * math.cos(b)
        d, q = np.array([math.cos(b), math.sin(b)]), np.array([-math.sin(b), math.cos(b)])
        c = d * (1.48 + t[:, None] * lang) + q * zij[:, None]
        slier(p, np.column_stack([c, .055 + .05 * (1 - t) - .03 * t]), .075, .016, stip if i % 2 else tone(kleur, 1.12))
    for s in (-1, 1):                                       # a face towards the road (-y)
        p.ball((s * .34, -1.22, .42), (.13, .09, .15), "gloss", WIT, 14, 9).ball((s * .33, -1.295, .43), (.065, .035, .08), "gloss", "#1b1d21", 10, 7)
        p.ball((s * .62, -1.17, .28), (.10, .05, .055), "gloss", "#ff9fb5", 10, 6)
    b = np.linspace(-1, 1, 9)
    p.pipe(np.stack([b * .16, -1.375 + .03 * b ** 2, .27 + .07 * b ** 2], 1), .022, "gloss", "#1b1d21", 6)
    return p


def schildpadje():
    """A turtle that has just hatched, .5 m long, looking along +x: green skin, a brown shell with plates and a pale edge, big eyes."""
    p = Part()
    k = Klei(.03)
    k.bol((0, 0, .07), (.19, .15, .055), "#e9d9a0", .02)
    k.bol((.25, 0, .135), (.09, .08, .075), "#7cbf52", .03).bol((.18, 0, .10), (.07, .06, .05), "#7cbf52", .03)
    for s in (-1, 1):
        k.buis([(.12, s * .13, .08), (.20, s * .24, .05), (.15, s * .33, .03)], [.045, .042, .022], "#7cbf52", .02)
        k.buis([(-.13, s * .12, .07), (-.22, s * .20, .03)], [.038, .024], "#7cbf52", .02)
        k.bol((.265, s * .055, .115), (.02, .02, .015), "#f2a7a0", .01, only=True)
    k.buis([(-.19, 0, .08), (-.27, 0, .05)], [.025, .01], "#7cbf52", .02)
    k.af(p, .014)
    q = Klei(.008)                                         # the shell sits on it as a thing of its own
    q.bol((-.01, 0, .115), (.215, .178, .035), "#e4c46a")
    q.bol((-.01, 0, .13), (.195, .158, .105), "#7a4f27")
    platen = [(-.01, 0, .066), (.115, 0, .052), (-.135, 0, .052)] + [(x, s * .095, .052) for s in (-1, 1) for x in (.055, -.075)]
    for x, y, r in platen:                                 # seven plates, each a little cushion
        h = .105 * math.sqrt(max(0, 1 - ((x + .01) / .195) ** 2 - (y / .158) ** 2))
        q.bol((x, y, .13 + h - .012), (r * 1.12, r * 1.12, .018), "#b07a3c", .012)
    q.af(p, .010, shine=.35)
    for s in (-1, 1):
        p.ball((.295, s * .055, .165), .032, "gloss", WIT, 12, 8).ball((.317, s * .060, .170), .019, "gloss", "#111114", 10, 6).ball((.332, s * .057, .178), .006, "gloss", WIT, 6, 4)
    a = np.linspace(-1, 1, 7)
    p.pipe(np.stack([.336 - .018 * a ** 2, a * .032, .108 + .012 * a ** 2], 1), .004, "gloss", "#33521f", 5)
    return p


def nest():
    """The hollow they came out of: a ring of sand, eggs, half shells."""
    p = Part()
    k = Klei(.12)
    t = np.linspace(0, 2 * PI, 25)
    k.buis(np.stack([np.cos(t) * 1.35, np.sin(t) * 1.35, .06 + .05 * np.sin(t * 3)], 1), .24, ZAND, .1, fine=1)
    k.af(p, .07, ruw=.03, grof=.4)
    rng = np.random.default_rng(4)
    for i in range(9):
        a, r = rng.uniform(0, 2 * PI), rng.uniform(0, .8)
        if i % 2:
            p.ball((math.cos(a) * r, math.sin(a) * r, .12), (.13, .13, .16), "gloss", "#fbf4e4", 14, 9)
        else:
            p.put(Part().lathe([(.001, 0), (.10, .03), (.13, .12), (.12, .19), (.10, .12), (.001, .03)], "gloss", "#fbf4e4", 14), [(math.cos(a) * r, math.sin(a) * r, .02)], yaw=float(a))
    return p


DELEN = dict(Schelpnoot0=lambda: schelp("#ff8f7a", "#c9503f"), Schelpnoot1=lambda: schelp("#ffcf5c", "#d9922a"), Schelpnoot2=lambda: schelp("#7fd0c8", "#2f8f94"), Schelpnoot3=lambda: schelp("#b9a0ee", "#7455b8"),
             Zandkasteel=kasteel, Duikplank=duikplank, SpringkwalA=lambda: springkwal("#ff8fc0", "#fff0a8"), SpringkwalB=lambda: springkwal("#7fb8ff", "#ffffff"), SpringkwalC=lambda: springkwal("#a88cf0", "#ffd0f0"),
             Schildpadje=schildpadje, Nest=nest)
LOOSE = tuple(DELEN)
