"""De Wadweg: a low road of oak on piles over the mud flats. When the tide is in, a film of water stands on it.
x along the road, y to its right, z up from the deck (1.2 m above the sea at low water)."""
from basis import *
from fjord import HOUT, HOUT2, WIT, GOUD_

RAND = 7.9
EIK, EIK2, GRIJS = "#b79a78", "#9c8262", "#c9c2b4"


def dek(soort=0):
    """Six metres: oak planks across the whole road, wet in places, with what the sea left behind; a kerb he can step over, a striped post, beams below."""
    p = Part()
    H = 3.
    rng = np.random.default_rng(7 + soort)
    p.box(-H, H, -RAND + .8, RAND - .8, -.34, -.07, "plankdonker", EIK2, 0)
    n = 24                                                 # the road itself: long planks, joints that jump, a yellowed line of studs in the middle
    x = np.linspace(-H, H, n + 1)
    for i in range(n):
        naad = [-RAND + .96] + sorted((rng.uniform(-3.6, -1.6), rng.uniform(1.8, 3.8))) + [RAND - .96]
        for a, b in zip(naad[:-1], naad[1:]):
            nat = .62 if rng.random() < .14 else 1.
            z = float(rng.uniform(-.006, .004))
            p.box(x[i] + .011, x[i + 1] - .011, a + .008, b - .008, -.09, z, "plank", tone((EIK, "#a98a66", "#c4a986")[rng.integers(3)], nat * float(rng.uniform(.88, 1.08))), .012)
    for q in (-2.25, -.75, .75, 2.25):
        p.lathe([(.085, -.01), (.085, .012), (.05, .022), (.001, .024)], "verf", "#f4c430", 14, (q, 0, 0))
    for _ in range(3):                                     # puddles: a thin mirror with a soft edge
        q = rng.uniform(-2.0, 2.0), rng.uniform(-6.0, 6.0)
        a = np.linspace(0, 2 * PI, 29)[:-1]
        r = rng.uniform(.35, .75) * (1 + .22 * np.sin(2 * a + rng.uniform(0, 6)) + .10 * np.sin(5 * a + rng.uniform(0, 6)))
        P = np.column_stack([q[0] + np.cos(a) * r * 1.0, q[1] + np.sin(a) * r * 1.7, 0 * a + .009])
        M = np.array([q[0], q[1], .010])
        S = np.stack([np.vstack([P, P[:1]]), np.tile(M, (29, 1))], 1)
        p.sheet(S, "gloss", rgb("#6d8790", .95), None, True, flip=True)
    for _ in range(5):                                     # sand along the kerb, weed and shells in it
        s, u = rng.choice((-1, 1)), rng.uniform(-2.5, 2.5)
        p.ball((u, s * (RAND - 1.15 - rng.uniform(0, .5)), -.015), (rng.uniform(.5, 1.1), rng.uniform(.2, .45), rng.uniform(.03, .055)), "klei", rgb("#dcc79c", .05), 18, 6)
        for k in range(3):
            a = rng.uniform(0, 6.28)
            p.pipe([(u + .1 * k, s * (RAND - 1.1), .02), (u + .1 * k + .16 * math.cos(a), s * (RAND - 1.1) + .16 * math.sin(a), .045), (u + .1 * k + .34 * math.cos(a + .6), s * (RAND - 1.1) + .34 * math.sin(a + .6), .02)], .016, "klei", rgb("#4a6a2c", .5), 5)
        p.ball((u + rng.uniform(-.4, .4), s * (RAND - 1.3), .03), (.07, .055, .03), "gloss", ("#fff1df", "#ffc2b4", "#dfe8f2")[rng.integers(3)], 10, 6)
    for s in (-1, 1):
        n = 28
        x = np.linspace(-H, H, n + 1)
        a, b = sorted((s * (RAND - .95), s * RAND))
        p.boxes(np.column_stack([x[:-1] + .012, x[1:] - .012, np.full(n, a), np.full(n, b), np.full(n, -.10), np.full(n, .10)]), "plank",
                np.array([tone(EIK, float(v)) for v in rng.uniform(.85, 1.12, n)]), .015)
        p.box(-H, H, s * (RAND - .38), s * (RAND - .10), .10, .42, "plankdonker", GRIJS, .05)                       # the kerb: a squared trunk
        for q in (-2.2, .8):
            p.box(q, q + .5, s * (RAND - .42), s * (RAND - .06), .06, .30, "staal", "#4a5056", .02)
        # a post against losing the way under water: white with a red cap, a reed of scale in feet
        p.cyl((0, s * (RAND + .22), -1.6), (0, s * (RAND + .22), 1.9), .13, "plankdonker", GRIJS, 12)
        for i, (z, c) in enumerate(((.55, "#f4f1e8"), (.95, "#d8342a"), (1.35, "#f4f1e8"), (1.75, "#d8342a"))):
            p.cyl((0, s * (RAND + .22), z - .2), (0, s * (RAND + .22), z + .2), .142, "paint", c, 12)
        p.lathe([(.14, 1.95), (.10, 2.05), (.001, 2.09)], "paint", "#d8342a", 12, (0, s * (RAND + .22), 0))
        p.cyl((-H, s * (RAND - 1.2), -.62), (H, s * (RAND - 1.2), -.62), .22, "bark", "#8a7458", 10)
        p.cyl((-H, s * 2.2, -.62), (H, s * 2.2, -.62), .22, "bark", "#8a7458", 10)
    return p


def juk():
    """Every six metres four piles with a cross-beam; the piles go two metres and a half down into the mud."""
    p = Part()
    p.cyl((0, -RAND - .3, -1.02), (0, RAND + .3, -1.02), .24, "bark", "#8a7458", 10)
    rng = np.random.default_rng(2)
    for y in (-RAND + .8, -2.3, 2.3, RAND - .8):
        p.cyl((0, y, -3.6), (0, y * .985, -.85), .27, "bark", "#94805f", 12, .23)
        k = Klei(.05)                                          # mussels and weed as high as the water comes
        for i in range(26):
            a, z = rng.uniform(0, 2 * PI), -1.25 - rng.beta(1.3, 1.6) * 1.0
            p.put(Part().ball((0, 0, 0), .07, "paint", ("#2c3550", "#3b4766", "#4a5a3a")[i % 3], 6, 4), [(math.cos(a) * .27, y + math.sin(a) * .27, z)], scale=np.array([[.8, .8, 1.5]]))
    for f in (-1, 1):
        lat(p, (0, f * (RAND - .8), -1.2), (0, f * 2.3, -2.3), .12, .2, "bark", "#8a7458")
    return p


def hut():
    """A refuge on legs beside the road: a stair from the deck (at y = 0, going outwards), a platform 3 m up, a little red house with a round window.
    The platform: x -3.4..3.4, y 4.6..10.4, z 3.0."""
    p = Part()
    rng = np.random.default_rng(11)
    for x in (-3.0, 3.0):
        for y in (5.0, 10.0):
            p.cyl((x * 1.12, y + (y - 7.5) * .12, -4.4), (x, y, 3.0), .24, "bark", "#94805f", 12, .20)
        lat(p, (x * 1.09, 4.8, -1.0), (x * 1.02, 10.0, 2.4), .14, .2, "bark", "#8a7458")
        lat(p, (x * 1.09, 10.2, -1.0), (x * 1.02, 5.0, 2.4), .14, .2, "bark", "#8a7458")
    for y in (5.0, 10.0):
        lat(p, (-3.3, y, -1.0), (3.0, y, 2.4), .14, .2, "bark", "#8a7458")
    for y in (5.0, 7.5, 10.0):
        p.cyl((-3.5, y, 2.72), (3.5, y, 2.72), .17, "bark", "#8a7458", 10)
    n = 30
    y = np.linspace(4.6, 10.4, n + 1)
    p.boxes(np.column_stack([np.full(n, -3.4), np.full(n, 3.4), y[:-1] + .012, y[1:] - .012, np.full(n, 2.86), np.full(n, 3.0)]), "plank", np.array([tone(EIK, float(v)) for v in rng.uniform(.85, 1.12, n)]), .015)
    # the stair, 1.7 wide, from the deck up along y
    for s in (-1, 1):
        lat(p, (s * .92, -.2, .0), (s * .92, 4.7, 2.9), .1, .34, "plankdonker", EIK2)
        p.pipe([(s * .92, -.1, .1), (s * .92, -.1, 1.15), (s * .92, 4.7, 4.05)], .05, "paint", "#f4f1e8", 8)
    for i in range(14):
        t = (i + .5) / 14
        p.box(-.9, .9, -.05 + 4.65 * t - .16, -.05 + 4.65 * t + .16, .02 + 2.95 * t - .02, .02 + 2.95 * t + .06, "plank", EIK, .01)
    # the railing round the platform
    def hek(a, b):
        a, b = np.array(a, float), np.array(b, float)
        m = max(1, int(round(np.linalg.norm(b - a) / 1.2)))
        for i in range(m + 1):
            q = a + (b - a) * i / m
            p.cyl((q[0], q[1], 3.0), (q[0], q[1], 4.08), .05, "paint", "#f4f1e8", 8)
        for z in (3.45, 4.08):
            p.cyl((*a, z), (*b, z), .05 if z > 4 else .035, "paint", "#f4f1e8", 8)
    hek((-3.3, 4.7), (-.95, 4.7)), hek((.95, 4.7), (3.3, 4.7)), hek((-3.3, 4.7), (-3.3, 10.3)), hek((3.3, 4.7), (3.3, 10.3)), hek((-3.3, 10.3), (3.3, 10.3))
    # the house: open on the side of the sea
    q = Part()
    q.box(-1.9, 1.9, -1.0, -.94, 0, 2.2, "plankdonker", "#7a2a20", 0)
    for f in (-1, 1):
        q.box(f * 1.9, f * 1.84, -1., .7, 0, 2.2, "plankdonker", "#7a2a20", 0)
        for i in range(8):
            v = -1.0 + 1.7 * (i + .5) / 8
            q.box(f * 1.9, f * 1.96, v - .1, v + .1, 0, 2.2 + .5 * (1 - abs(v + .15) / .95), "verf", tone("#c93a2c", float(rng.uniform(.9, 1.1))), .012)
        q.box(f * 1.86, f * 2.0, .64, .8, 0, 2.2, "verf", "#f4f1e8", .02)
    for i in range(16):
        u = -1.9 + 3.8 * (i + .5) / 16
        if abs(u) < .55:
            q.box(u - .115, u + .115, -1.06, -1.0, 0, .62, "verf", tone("#c93a2c", float(rng.uniform(.9, 1.1))), .012).box(u - .115, u + .115, -1.06, -1.0, 1.72, 2.2, "verf", "#c93a2c", .012)
        else:
            q.box(u - .115, u + .115, -1.06, -1.0, 0, 2.2, "verf", tone("#c93a2c", float(rng.uniform(.9, 1.1))), .012)
    q.pipe([(.56 * math.cos(a), -1.05, 1.17 + .56 * math.sin(a)) for a in np.linspace(0, 2 * PI, 25)[:-1]], .07, "verf", "#f4f1e8", 8, True)
    q.box(-.5, .5, -1.02, -.99, .67, 1.67, "glas", "#d8f0f6", 0)
    q.box(-1.6, 1.6, -.9, -.45, .40, .48, "plank", EIK, .02).box(-1.5, -1.4, -.85, -.5, 0, .4, "plank", EIK2, .01).box(1.4, 1.5, -.85, -.5, 0, .4, "plank", EIK2, .01)
    zadeldak(q, (0, -.15, 2.2), 1.95, .95, .95, .42, .12, "leien", WHITE, randkleur="#f4f1e8", rand="verf", bocht=.03)
    q.box(-.16, .16, -.31, .01, 1.96, 2.12, "lamp", rgb("#ffd890", .8), .03)
    p.put(q, [(0, 8.0, 3.0)])
    # a flag pole with a pennant, and a life buoy
    p.cyl((3.0, 10.0, 3.0), (3.0, 10.0, 8.2), .06, "paint", "#f4f1e8", 10, .035).ball((3.0, 10.0, 8.25), .1, "goud", WHITE, 10, 6)
    b = Part()
    t = np.linspace(0, 2 * PI, 25)[:-1]
    b.pipe(np.column_stack([np.cos(t) * .33, 0 * t, np.sin(t) * .33]), .09, "paint", "#f4f1e8", 10, True)
    for a in range(4):
        w = a * PI / 2 + PI / 4
        b.pipe([(math.cos(w + d) * .33, 0, math.sin(w + d) * .33) for d in np.linspace(-.28, .28, 5)], .096, "paint", "#e0402c", 10)
    p.put(b, [(-2.2, 10.3, 3.62)])
    return p


def plein():
    """A place to stop beside the road, half-way: 17 along it, 7.4 deep (y from 0), at the height of the planks. A railing on three sides, two benches."""
    p = Part()
    rng = np.random.default_rng(21)
    n = 84
    x = np.linspace(-8.5, 8.5, n + 1)
    p.boxes(np.column_stack([x[:-1] + .012, x[1:] - .012, np.full(n, 0.), np.full(n, 7.4), np.full(n, -.10), np.full(n, .10)]), "plank", np.array([tone(EIK, float(v)) for v in rng.uniform(.85, 1.12, n)]), .015)
    for y in (.6, 3.7, 6.9):
        p.cyl((-8.6, y, -.32), (8.6, y, -.32), .2, "bark", "#8a7458", 10)
    for x_ in (-7.6, -2.6, 2.6, 7.6):
        for y in (2.4, 6.9):
            p.cyl((x_, y, -3.6), (x_, y, -.1), .26, "bark", "#94805f", 12, .22)
    def hek(a, b):
        a, b = np.array(a, float), np.array(b, float)
        m = max(1, int(round(np.linalg.norm(b - a) / 1.45)))
        for i in range(m + 1):
            q = a + (b - a) * i / m
            p.cyl((q[0], q[1], .05), (q[0], q[1], 1.12), .055, "paint", "#f4f1e8", 8)
        for z in (.5, .82, 1.12):
            p.cyl((*a, z), (*b, z), .055 if z > 1 else .035, "paint", "#f4f1e8", 8)
    hek((-8.35, .5), (-8.35, 7.25)), hek((-8.35, 7.25), (8.35, 7.25)), hek((8.35, 7.25), (8.35, .5))
    for s in (-1, 1):
        for i in range(4):
            p.box(s * 5.6 - 1.1, s * 5.6 + 1.1, 5.7 + i * .13, 5.81 + i * .13, .52, .57, "plank", EIK, .01)
        for i in range(2):
            p.box(s * 5.6 - 1.1, s * 5.6 + 1.1, 6.26, 6.30, .72 + i * .2, .87 + i * .2, "plank", EIK, .01)
        for q in (-.9, .9):
            p.box(s * 5.6 + q - .05, s * 5.6 + q + .05, 5.7, 6.26, .1, .52, "plankdonker", EIK2, .01).box(s * 5.6 + q - .05, s * 5.6 + q + .05, 6.18, 6.27, .5, 1.1, "plankdonker", EIK2, .01)
    return p


def wimpel():
    """The pennant on the pole: held at its left end."""
    p = Part()
    n, m = 14, 4
    U, V = np.meshgrid(np.linspace(0, 1, n + 1), np.linspace(0, 1, m + 1), indexing="ij")
    P = np.stack([U * 1.9, 0 * U, -(V - .5) * .62 * (1 - .75 * U)], 2)
    C = np.ones((n, m, 4))
    C[..., :3] = rgb("#f2f2ee")[:3]
    C[:, 0, :3], C[:, 3, :3] = rgb("#c8281e")[:3], rgb("#21468b")[:3]
    p.sheet(P, "vlagdoek", C.astype(F), np.stack([U, V], 2), True)
    return p


def bel():
    """The frame of the great bell: two posts with a roof, two ropes of its own. x across the ropes. The bell itself swings (KlokWad)."""
    p = Part()
    for s in (-1, 1):
        p.box(s * 1.15 - .11, s * 1.15 + .11, -.11, .11, 0, 2.7, "plankdonker", EIK2, .03)
        lat(p, (s * 1.15, -.55, 0), (s * 1.15, 0, 1.0), .1, .12, "plankdonker", EIK2)
        lat(p, (s * 1.15, .55, 0), (s * 1.15, 0, 1.0), .1, .12, "plankdonker", EIK2)
    p.box(-1.35, 1.35, -.1, .1, 2.55, 2.8, "plankdonker", EIK2, .03)
    zadeldak(p, (0, 0, 2.8), 1.25, .3, .6, .3, .08, "leien", WHITE, randkleur="#c93a2c", rand="verf", bocht=.05)
    return p


def klok():
    """A bronze bell: hangs from its origin."""
    p = Part()
    p.lathe([(.44, -.86), (.47, -.84), (.42, -.70), (.33, -.45), (.29, -.22), (.22, -.10), (.08, -.05), (.06, 0.)], "goud", "#e8b070", 28)
    p.lathe([(.40, -.84), (.36, -.68), (.28, -.45), (.24, -.22), (.001, -.14)][::-1], "goud", "#8a6440", 28)
    p.cyl((0, 0, -.3), (0, 0, -.86), .03, "staal", "#4a4d50", 8).ball((0, 0, -.88), .10, "staal", "#4a4d50", 12, 8)
    p.box(-.1, .1, -.05, .05, -.06, .08, "staal", "#4a4d50", .02)
    for s in (-1, 1):                                          # the arms the ropes are on
        lat(p, (0, 0, .02), (s * .8, 0, .10), .06, .08, "staal", "#4a4d50")
    return p


def boot(col, col2):
    """A flat-bottomed fishing boat of 9.4 m with leeboards and a tan sail, its keel at 0: it can stand on the mud. Bow towards +x."""
    p = Part()
    n, m = 44, 12
    t = np.linspace(-1, 1, n + 1)
    v = np.linspace(0, 1, m + 1)
    half = 1.75 * np.maximum(0, 1 - np.abs(t) ** 2.8) ** .62
    top = 1.15 + .55 * np.abs(t) ** 2.4 + .12 * t
    kiel = .55 * np.abs(t) ** 3.4
    X = 4.7 * t
    zij = []
    for s in (-1, 1):
        y = s * half[:, None] * np.minimum(1, (v[None] * 2.1)) ** .55 * (.90 + .10 * v[None])
        z = kiel[:, None] + (top - kiel)[:, None] * np.maximum(0, (v[None] - .18) / .82) ** 1.15
        P = np.stack([np.broadcast_to(X[:, None], y.shape), y, z], 2)
        C = np.ones((n, m, 4))
        c = np.array([rgb("#4a3a30")[:3]] * 5 + [rgb(col)[:3]] * 5 + [rgb("#f2ead8")[:3]] + [rgb(col2)[:3]])
        C[..., :3] = c[None]
        C[..., 3] = .7
        p.sheet(P, "verf", C.astype(F), None, True, flip=s > 0, two=True)
        zij.append(P[:, -1])
        p.pipe(P[1:-1, -1], .06, "plankdonker", HOUT2, 8)
        # the leeboard: a wing of oak beside the hull
        q = Part()
        w = np.linspace(-PI / 2, PI / 2, 12)
        upright(q, np.vstack([[(-.16, 0)], np.column_stack([np.cos(w[::-1]) * 0 + np.sin(w) * .62, -1.35 - .35 * np.cos(w)]), [(.16, 0)]]), (), .04, .08, "plankdonker", HOUT)
        p.put(q, [(.5, s * 1.86, 1.42)], R=roty(.5))
    d = np.stack([zij[0], zij[1]], 1) - [0, 0, .28]
    p.sheet(d, "plank", EIK, None, False, flip=True, two=True)
    p.box(-1.3, 1.0, -.62, .62, .95, 1.55, "verf", col, .06).box(-1.4, 1.1, -.72, .72, 1.52, 1.62, "verf", "#f2ead8", .03)
    p.cyl((1.7, 0, .9), (1.55, 0, 7.4), .10, "plankdonker", HOUT, 12, .06).ball((1.55, 0, 7.45), .09, "goud", WHITE, 10, 6)
    lat(p, (1.5, 0, 2.1), (-3.6, 0, 2.35), .11, .11, "plankdonker", HOUT)
    k = Klei(.10)                                              # the sail, rolled up on its boom
    for i in range(9):
        a = i / 8
        k.bol((1.2 - 4.4 * a, 0, 2.35 + .22 * a), (.42, .20 + .05 * math.sin(i * 2.1), .20 + .04 * math.cos(i * 1.7)), "#b5593a")
    k.af(p, .06, kleur=.08)
    for i in range(4):
        p.cyl((.9 - 1.15 * i, 0, 2.14 + .05 * i), (.9 - 1.15 * i + .08, 0, 2.14 + .05 * i), .27, "touw", WHITE, 10)
    for a, b in (((1.56, 0, 7.2), (4.6, 0, 1.75)), ((1.56, 0, 7.0), (.6, 1.6, 1.3)), ((1.56, 0, 7.0), (.6, -1.6, 1.3)), ((1.56, 0, 7.2), (-3.6, 0, 2.4))):
        p.cyl(a, b, .018, "touw", WHITE, 5)
    q = Part()
    upright(q, [(-4.62, .35), (-4.62, 1.75), (-5.0, 1.8), (-5.35, .45)], (), .04, .08, "plankdonker", HOUT2)
    p.merge(q)
    lat(p, (-4.8, 0, 1.75), (-3.3, .15, 1.85), .07, .07, "plankdonker", HOUT)
    p.lathe([(.26, .92), (.26, .98), (.20, 1.06), (.001, 1.06)], "touw", WHITE, 14, (-2.6, .5, 0)).ball((3.3, .25, 1.25), .20, "verf", "#f07818", 12, 8).ball((3.0, -.25, 1.22), .17, "verf", "#f07818", 12, 8)
    return p


def zeehond():
    """A seal that lies like a banana: head and tail up. Looks along +x, its belly on 0."""
    k = Klei(.10)
    G, B_ = "#8d9298", "#d9d6cc"
    k.buis([(-.98, 0, .44), (-.70, 0, .27), (-.2, 0, .31), (.35, 0, .33), (.72, 0, .52)], [.10, .20, .33, .34, .22], G)
    k.bol((.90, 0, .68), (.22, .19, .185), G, .12)
    k.bol((1.05, 0, .635), (.115, .125, .09), "#b9bbb8", .06)
    k.buis([(-.3, 0, .14), (.3, 0, .13), (.62, 0, .32)], [.17, .19, .12], B_, .12)
    k.bol((1.155, 0, .665), (.035, .045, .03), "#17191c", .015)
    for s in (-1, 1):
        k.bol((1.005, s * .115, .745), .038, "#0c0e10", .006)
        k.bol((1.035, s * .128, .757), .011, "#ffffff", .002)
        k.buis([(.42, s * .27, .20), (.40, s * .46, .10), (.28, s * .60, .05)], [.10, .08, .03], "#7a7f85", .05)
        k.buis([(-.96, s * .03, .45), (-1.14, s * .13, .60), (-1.27, s * .20, .70)], [.08, .075, .02], "#7a7f85", .04)
        for i in range(3):
            k.bol((1.10, s * (.05 + .025 * i), .605 + .02 * i), .012, "#3a3d40", .004)
    rng = np.random.default_rng(3)
    for i in range(22):
        x = rng.uniform(-.7, .6)
        a = rng.uniform(-1.1, 1.1)
        k.bol((x, .33 * math.sin(a), .33 + .33 * math.cos(a)), rng.uniform(.03, .07), "#5f646b", .03, only=True)
    p = Part()
    k.af(p, .024, ruw=.004, grof=.3, kleur=.05, shine=.55)
    return p


def zeehondkop():
    """The same one in the water: only its head and neck come up. The water at 0."""
    k = Klei(.08)
    G = "#8d9298"
    k.buis([(-.35, 0, -.55), (-.08, 0, -.15), (0, 0, .12)], [.32, .25, .19], G)
    k.bol((.05, 0, .24), (.22, .19, .185), G, .1).bol((.20, 0, .195), (.115, .125, .09), "#b9bbb8", .06).bol((.305, 0, .225), (.035, .045, .03), "#17191c", .015)
    for s in (-1, 1):
        k.bol((.155, s * .115, .305), .038, "#0c0e10", .006).bol((.185, s * .128, .317), .011, "#ffffff", .002)
    for i in range(8):
        a = i * 2.4
        k.bol((-.08 + .12 * math.cos(a), .15 * math.sin(a), .30), .035, "#5f646b", .03, only=True)
    p = Part()
    k.af(p, .02, kleur=.05, shine=.65)
    return p


def scholekster(vliegt):
    """An oystercatcher, black and white with a long orange bill: standing, or with its wings spread (their flapping is in the material: V 0 at the body, 1 at the tip)."""
    k = Klei(.03)
    Z, W, O = "#1d1f24", "#f6f5f0", "#ff7a1a"
    h = 0. if vliegt else .24
    k.buis([(-.17, 0, h + .02), (-.02, 0, h), (.11, 0, h + .04)], [.035, .085, .065], Z)
    k.bol((-.02, 0, h - .045), (.13, .07, .055), W, .03)
    k.buis([(.10, 0, h + .05), (.15, 0, h + (.06 if vliegt else .13))], [.055, .05], Z).bol((.175, 0, h + (.07 if vliegt else .15)), (.052, .046, .045), Z)
    kz = h + (.065 if vliegt else .145)
    k.buis([(.21, 0, kz), (.34, 0, kz - .03)], [.016, .007], O, .008)
    for s in (-1, 1):
        k.bol((.19, s * .04, kz + .014), .012, "#ff4a1a", .002)
        if not vliegt:
            k.bol((-.05, s * .072, h + .015), (.12, .02, .05), Z, .01)
    p = Part()
    k.af(p, .010, kleur=.04)
    if vliegt:
        for s in (-1, 1):
            v = np.linspace(0, 1, 9)
            u = np.linspace(0, 1, 4)
            V, U = np.meshgrid(v, u, indexing="ij")
            d = .15 * (1 - V ** 2.2) + .012
            P = np.stack([.05 - .10 * V ** 2 - U * d, s * (.04 + .36 * V), h + .03 + 0 * V], 2)
            C = np.ones((8, 3, 4))
            C[..., :3] = rgb(Z)[:3]
            C[1:7, 2, :3] = rgb(W)[:3]
            p.sheet(P, "vleugel", C.astype(F), np.stack([U, V], 2), True, two=True)
    else:
        for s in (-1, 1):
            p.cyls([(-.01, s * .035, 0), (-.01, s * .035, .012)], [(0, s * .035, h - .07), (.06, s * .035, .005)], .008, "paint", "#ff9a7a", 5)
    return p


def baken():
    """A sea mark on three legs with a red ball in its top."""
    p = Part()
    for i in range(3):
        a = i * 2 * PI / 3
        p.cyl((math.cos(a) * 1.9, math.sin(a) * 1.9, -3.), (math.cos(a) * .2, math.sin(a) * .2, 7.4), .14, "bark", "#94805f", 10, .10)
    for z in (.8, 3., 5.):
        r = .2 + 1.7 * (7.4 - z) / 10.4
        q = [(math.cos(i * 2 * PI / 3) * r, math.sin(i * 2 * PI / 3) * r, z) for i in range(3)]
        for i in range(3):
            p.cyl(q[i], q[(i + 1) % 3], .06, "bark", "#8a7458", 8)
    p.cyl((0, 0, 7.2), (0, 0, 8.4), .08, "paint", "#f4f1e8", 10)
    for i in range(6):                                         # a ball of slats
        a = i * PI / 6
        t = np.linspace(0, 2 * PI, 21)[:-1]
        p.pipe(np.column_stack([np.cos(t) * math.cos(a) * .75, np.cos(t) * math.sin(a) * .75, 9.0 + np.sin(t) * .75]), .05, "paint", "#d8342a", 6, True)
    p.lathe([(.76, 8.94), (.79, 9.0), (.76, 9.06)], "paint", "#d8342a", 24)
    return p


def prik():
    """A young birch stuck in the mud: this is how one marks a channel here."""
    p = Part()
    rng = np.random.default_rng(6)
    p.pipe([(0, 0, -1.4), (.03, .02, .8), (-.04, .03, 2.3), (.05, 0, 3.4)], .045, "bark", "#8a7458", 6)
    for i in range(16):
        a, z = rng.uniform(0, 2 * PI), 1.9 + 1.5 * i / 16
        L = .8 * (1.25 - (z - 1.9) / 2.)
        c, s = math.cos(a), math.sin(a)
        p.pipe([(0, 0, z), (c * L * .5, s * L * .5, z + .35 * L), (c * L * .9, s * L * .9, z + 1.0 * L)], .014, "bark", "#6d5a44", 4)
    return p


def lamp():
    """A low storm lantern beside the road, on a post of its own."""
    p = Part()
    p.cyl((0, 0, -1.6), (0, 0, 2.7), .09, "plankdonker", GRIJS, 10)
    lat(p, (0, 0, 2.62), (0, -.75, 2.72), .07, .08, "plankdonker", GRIJS)
    p.lathe([(.16, 2.12), (.18, 2.16), (.18, 2.2), (.13, 2.24)], "staal", "#2f3a48", 14, (0, -.7, 0)).lathe([(.12, 2.22), (.14, 2.34), (.12, 2.46)], "bol", rgb("#ffd890", .9), 14, (0, -.7, 0))
    p.lathe([(.17, 2.46), (.17, 2.5), (.05, 2.62), (.04, 2.68)], "staal", "#2f3a48", 14, (0, -.7, 0))
    return p


def tij():
    """The water of the flood: 640 along the road, 420 across, its rim 1.6 lower so that it goes under the sea and the land. The surface at 0."""
    p = Part()
    n, m = 64, 48
    u, v = np.linspace(-1, 1, n + 1), np.linspace(-1, 1, m + 1)
    U, V = np.meshgrid(u, v, indexing="ij")
    f = lambda q, r: np.clip((np.abs(q) - r) / (1 - r), 0, 1)
    e = np.maximum(f(U, .72), f(V, .42))
    Z = -1.6 * e * e * (3 - 2 * e)
    p.sheet(np.stack([U * 320, V * 210, Z], 2), "zee", WHITE, np.stack([U * 32, V * 21], 2), True, flip=True)
    return p


DELEN = dict(WadDek=dek, WadDek2=lambda: dek(1), WadDek3=lambda: dek(2), WadPlein=plein, WadJuk=juk, WadHut=hut, Wimpel=wimpel, WadBel=bel, KlokWad=klok, BootA=lambda: boot("#1f5f8f", "#e0b040"), BootB=lambda: boot("#3f7a4a", "#d8342a"), BootC=lambda: boot("#a83a2c", "#2f6fb5"),
             Zeehond=zeehond, ZeehondKop=zeehondkop, Scholekster=lambda: scholekster(False), ScholeksterVlucht=lambda: scholekster(True), Baken=baken, Prik=prik, WadLamp=lamp, Tij=tij)
LOOSE = ("BootA", "BootB", "BootC", "Wimpel", "ScholeksterVlucht", "Tij", "WadHut", "KlokWad")
SCHETS = ("Tij",)            # the game lays this water itself (IslandBruggen.inl)
