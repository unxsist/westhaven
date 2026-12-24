"""The summit, 650 m up: the MEGASPRONG as a real ski jump for everything with wheels. A way up beside the run-in, a platform 14 m high, the run-in, the jump; a tower with
a round cafe, a lift and a slide that winds round it; the observatory with a dome that turns; stands for the people, a flag he hoists himself.
Schans and Aanloop lie in the axes of the world, measured from the middle of the summit (x east, y south); their slopes are those of `Ramps` in IslandSim.h."""
from basis import *
from land import vel, aarde
from baan import band, glas_, tafeltje, parasol, schrijf, hoekig, schil

IJSBLAUW, STAAL, WIT, ROOD_, GEEL_, NACHT = "#8fd3f2", "#b4bec6", "#f4f4ee", "#d8322b", "#ffd23a", "#22303c"
SX0, SX1, SH, SB = 16., 70., 26., 9.                       # the jump
AX0, AX1, AH, AB = -12., -56., 14., 6.5                     # the run-in: from its foot (east) up to the platform (west)
OY, OB = 18.5, 5.                                           # the way up beside it
PX0, PX1, PY0, PY1 = -70., -56., -7., 24.                    # the platform
TX, TY = -77., 8.5                                          # the tower
KAFE = 31.                                                  # the floor of the cafe
LX = -66.9                                                  # the lift: a glass tube on the platform, cars turn round it


def staaf(p, a, b, r, col=STAAL, mat="steel", n=8):
    p.cyl(tuple(a), tuple(b), r, mat, col, n)


def dek(p, x0, z0, x1, z1, y0, y1, col, dik=.30, mat="steel"):
    """A sloping floor between two places along x."""
    n = max(2, int(abs(x1 - x0) / 3))
    t = np.linspace(0, 1, n + 1)
    X, Z = x0 + (x1 - x0) * t, z0 + (z1 - z0) * t
    p.sweep(np.column_stack([X, 0 * X + (y0 + y1) / 2, Z - dik / 2]), rect(-(y1 - y0) / 2, (y1 - y0) / 2, -dik / 2, dik / 2), mat, col, up=(0, 0, 1))


def strook(p, x0, z0, x1, z1, y0, y1, col, mat="gloss", op=.012):
    """Paint on such a floor."""
    a, b = np.array([x0, 0, z0 + op]), np.array([x1, 0, z1 + op])
    K = np.array([[a + [0, y0, 0], a + [0, y1, 0]], [b + [0, y0, 0], b + [0, y1, 0]]])
    n = np.cross(K[1, 0] - K[0, 0], K[0, 1] - K[0, 0])
    p.sheet(K, mat, col, None, True, flip=n[2] < 0)


def vakwerk(p, x0, x1, y0, y1, hoogte, voet, stap, col=STAAL):
    """Lattice under a sloping floor: hoogte(x) is its underside, voet(x, y) the ground."""
    n = max(1, int(round(abs(x1 - x0) / stap)))
    xs = np.linspace(x0, x1, n + 1)
    vorig = None
    for x in xs:
        h = hoogte(x)
        if h - max(voet(x, y0), voet(x, y1)) < .9:
            vorig = None
            continue
        for y in (y0, y1):
            staaf(p, (x, y, voet(x, y) - 1.2), (x, y, h), .16), p.box(x - .55, x + .55, y - .55, y + .55, voet(x, y) - 1., voet(x, y) + .35, "concrete", "#a9aaa6", .04)
        m = max(voet(x, y0), voet(x, y1)) + .5
        staaf(p, (x, y0, h - .2), (x, y1, h - .2), .12)
        k = max(1, int((h - m) / 5.5))
        for i in range(k):
            a, b = m + (h - .3 - m) * i / k, m + (h - .3 - m) * (i + 1) / k
            staaf(p, (x, y0, a), (x, y1, b), .07), staaf(p, (x, y1, a), (x, y0, b), .07), staaf(p, (x, y0, a), (x, y1, a), .08)
        if vorig is not None:
            xv, hv, mv = vorig
            for y in (y0, y1):
                staaf(p, (xv, y, max(mv, voet(xv, y) + .4)), (x, y, h - .3), .08), staaf(p, (xv, y, hv - .3), (x, y, max(m, voet(x, y) + .4)), .08)
        vorig = (x, h, m)


def schutting(p, L, hoogte, rng, h=2.7, uit=1):
    """Painted boards round the foot of the scaffold, along the ground (L: places with the height of the ground); uit: which side is painted.
    Mountains with snow on them, a sun now and then: nobody gets under it, and one sees that."""
    d = [0.]
    for a, b in zip(L[:-1], L[1:]):
        d.append(d[-1] + math.hypot(b[0] - a[0], b[1] - a[1]))
    P = lambda s: [np.interp(s, d, [q[i] for q in L]) for i in range(3)]
    n = max(1, int(round(d[-1] / 2.)))
    for k in range(n):
        s0, s1 = d[-1] * k / n, d[-1] * (k + 1) / n
        a, b = P(s0), P(s1)
        g = min(a[2], b[2])
        top = [min(max(a[2], b[2]) + h, hoogte(q[0], q[1])) for q in (a, b)]
        if max(top) - g < .25:
            continue
        o = np.array([b[1] - a[1], -(b[0] - a[0])]) * uit
        o = o / np.linalg.norm(o)
        vlak = lambda u, w, e: (a[0] + (b[0] - a[0]) * u + o[0] * e, a[1] + (b[1] - a[1]) * u + o[1] * e, min(w, top[0] + (top[1] - top[0]) * u))
        def veld(pts, kl, e, mat="paint", punt=False, achter=False):       # achter: looks to the inside; punt: a fan out of the first corner instead of out of the middle
            K = [np.array(vlak(u, w, e)) for u, w in pts]
            m = K[0] if punt else sum(K) / len(K)
            N = np.array([o[0], o[1], 0.]) * (-1 if achter else 1)
            for i in range(len(K)):
                q0, q1 = K[i], K[(i + 1) % len(K)]
                f = np.dot(np.cross(q0 - m, q1 - m), N)
                if abs(f) > 1e-7:
                    p.add(mat, np.array([m, q0, q1] if f > 0 else [m, q1, q0]), np.array([[0, 1, 2]]), None, None, rgb(kl))
        z0 = g - .9
        veld([(0, z0), (1, z0), (1, top[1]), (0, top[0])], ("#4aa3dc", "#55acdf")[k % 2], .06)
        veld([(1, z0), (0, z0), (0, top[0]), (1, top[1])], "#8a6a48", -.0, achter=True)
        j, v = k % 3, (.62, .85, .5)[k % 3] * h
        berg = [(0, g - .5), (1, g - .5), (1, g + .35 * h), (.52, g + v), (0, g + .2 * h)]
        veld(berg, ("#2f7a5a", "#2466b8", "#3c8f6a")[j], .075)
        if v > .55 * h and g + v < min(top):
            veld([(.52, g + v), (.70, g + v - .17 * h), (.58, g + v - .13 * h), (.50, g + v - .22 * h), (.40, g + v - .13 * h), (.33, g + v - .20 * h)], WIT, .09, punt=True)
        if k % 7 == 3:
            veld([(.25 + .11 * math.cos(c), g + .82 * h + .22 * math.sin(c)) for c in np.linspace(0, 2 * PI, 13)[:-1]], GEEL_, .09)
        for u in (0., 1.) if k == n - 1 else (0.,):
            q = vlak(u, 1e9, .02)
            p.box(q[0] - .07, q[0] + .07, q[1] - .07, q[1] + .07, z0, q[2] + .06, "wood", "#7a5a3a", 0)


def leuning(p, x0, z0, x1, z1, y, col, h=1.05, stap=2.2, bord=None):
    n = max(1, int(abs(x1 - x0) / stap))
    P = [(x0 + (x1 - x0) * i / n, y, z0 + (z1 - z0) * i / n) for i in range(n + 1)]
    for a in P:
        staaf(p, a, (a[0], a[1], a[2] + h), .045, col, "gloss")
    for u in (.45, .75, 1.):
        p.pipe([(a[0], a[1], a[2] + h * u) for a in P], .035 if u < 1 else .055, "gloss", col, 8)
    if bord:
        for i in range(n):
            a, b = P[i], P[i + 1]
            K = np.array([[(a[0], y, a[2] + .08), (b[0], y, b[2] + .08)], [(a[0], y, a[2] + .42 * h), (b[0], y, b[2] + .42 * h)]])
            for om in (False, True):
                p.sheet(K, "fabric", bord[i % len(bord)], None, True, flip=om)


def schans():
    """The jump itself: 54 m long, 26 m high at the lip, over the edge of the mountain."""
    p, rng = Part(), np.random.default_rng(61)
    H = aarde("topplein")
    voet = lambda x, y: float(H(x - 1190., y - 2760.)) - 650.
    z = lambda x: SH * (x - SX0) / (SX1 - SX0)
    dek(p, SX0 - .4, z(SX0 - .4), SX1, SH, -SB, SB, "#39434c", .34)
    for k in range(27):                                     # planks of rough steel by turns, lines, arrows that glow
        a, b = SX0 + 2 * k, SX0 + 2 * k + 1.96
        strook(p, a, z(a), b, z(b), -SB + .7, SB - .7, ("#4b5862", "#445059")[k % 2], "steel")
    for s in (-1, 1):
        strook(p, SX0, 0, SX1, SH, s * SB - (.62 if s > 0 else 0), s * SB + (.62 if s < 0 else 0), GEEL_, op=.016)
        strook(p, SX0, 0, SX1, SH, s * 2.6 - .12, s * 2.6 + .12, WIT, op=.02)
        L = [(x, s * (SB + .1), z(x) + .12) for x in np.linspace(SX0, SX1, 14)]
        p.pipe(L, .14, "gloss", ROOD_, 9), p.pipe([(a, b, c + .15) for a, b, c in L], .05, "glowpaint", rgb(IJSBLAUW, .9), 7)
    for k in range(6):
        x = SX0 + 5 + k * 8.4
        for s in (-1, 1):
            K = np.array([[(x + a, s * b, z(x + a) + .026) for a, b in ((2.2, .0), (.9, .0))], [(x + a, s * b, z(x + a) + .026) for a, b in ((.2, 2.1), (-1.1, 2.1))]])
            n = np.cross(K[1, 0] - K[0, 0], K[0, 1] - K[0, 0])
            p.sheet(K, "glowpaint", rgb(IJSBLAUW, .8), None, True, flip=n[2] < 0)
    for i in range(18):                                     # the lip
        for j in range(2):
            a, b = SX1 - 1.6 + j * .8, SX1 - .8 + j * .8
            strook(p, a, z(a), b, z(b), -SB + i, -SB + i + 1, (WIT, "#20262c")[(i + j) % 2], op=.03)
    vakwerk(p, 20., 69.5, -7.6, 7.6, lambda x: z(x) - .34, voet, 6.2)
    G = lambda x, y: (x, y, voet(x, y))
    onder = lambda x, y: z(min(x, SX1)) - .36
    for s in (-1, 1):
        schutting(p, [G(x, s * (SB - .12)) for x in np.linspace(SX0 + .9, SX1 - .1, 28)], onder, rng, uit=-s)
    schutting(p, [G(SX1 - .1, y) for y in np.linspace(-SB + .12, SB - .12, 10)], onder, rng, uit=1)
    for s in (-1, 1):
        for k in range(9):
            a, b = 24 + k * 5.0, 24 + (k + 1) * 5.0 - .25
            K = np.array([[(a, s * (SB + .02), z(a) - .55), (b, s * (SB + .02), z(b) - .55)], [(a, s * (SB + .02), z(a) - 2.3 - .02 * k), (b, s * (SB + .02), z(b) - 2.3 - .02 * k)]])
            for om in (False, True):
                p.sheet(K, "fabric", (ROOD_, WIT, "#2466b8")[k % 3], None, True, flip=om)
    # the arch before it: a bow of steel with ten lamps, which light up one after the other as he flies further
    B = [(7., y, 1.0 + 9.4 * math.sqrt(max(0, 1 - (y / 11.2) ** 2))) for y in np.linspace(-11.2, 11.2, 33)]
    p.pipe(B, .28, "gloss", ROOD_, 12), p.pipe([(9., b, c) for _, b, c in B], .28, "gloss", ROOD_, 12)
    for i in range(0, 33, 2):
        staaf(p, B[i], (9., *B[i][1:]), .09, WIT, "gloss")
        if i < 31:
            staaf(p, B[i], (9., *B[i + 2][1:]), .06, WIT, "gloss")
    for s in (-1, 1):
        for x in (7., 9.):
            staaf(p, (x, s * 11.2, -.5), (x, s * 11.2, 1.05), .28, ROOD_, "gloss", 12)
        p.box(6.2, 9.8, s * 11.2 - .8, s * 11.2 + .8, -.8, .3, "concrete", "#a9aaa6", .05)
    for x, w in ((6.72, 1), (9.28, 0)):                     # the board, to be read from both sides
        p.box(min(x, 8.), max(x, 8.), -6.4, 6.4, 9.0, 10.9, "gloss", NACHT, .05)
        q = Part()
        schrijf(q, "MEGASPRONG", 11.6, 1.15, GEEL_, .07)
        p.put(q, [(x, -5.8 if w else 5.8, 9.36)], PI / 2 if w else -PI / 2)
    return {"Schans": p}


def aanloop():
    """The way up, the platform and the run-in, with the tower behind it."""
    p, rng = Part(), np.random.default_rng(62)
    H = aarde("topplein")
    voet = lambda x, y: float(H(x - 1190., y - 2760.)) - 650.
    z = lambda x: AH * (AX0 - x) / (AX0 - AX1)
    dek(p, AX0 + .4, -.1, AX1, AH, -AB, AB, "#dfe8ee", .30), dek(p, AX0 + .4, -.1, AX1, AH, OY - OB, OY + OB, "#39434c", .30)
    for k in range(22):
        a, b = AX0 - 2 * k, AX0 - 2 * k - 1.96
        strook(p, a, z(a), b, z(b), -AB + .5, AB - .5, ("#cfe6f3", "#c2dded")[k % 2], "steel"), strook(p, a, z(a), b, z(b), OY - OB + .4, OY + OB - .4, ("#4b5862", "#445059")[k % 2], "steel")
        if k % 3 == 1:                                      # arrows: down here, up there
            for s in (-1, 1):
                for y0, richt, kl in ((0., 1, "#2f8fd0"), (OY, -1, GEEL_)):
                    x = a - 1.
                    K = np.array([[(x + richt * u, y0 + s * b_, z(x + richt * u) + .024) for u, b_ in ((1.4, .0), (.5, .0))], [(x + richt * u, y0 + s * b_, z(x + richt * u) + .024) for u, b_ in ((.1, 1.5), (-.8, 1.5))]])
                    n = np.cross(K[1, 0] - K[0, 0], K[0, 1] - K[0, 0])
                    p.sheet(K, "gloss", kl, None, True, flip=n[2] < 0)
    for y, kl, bord in ((-AB, ROOD_, (ROOD_, WIT)), (AB, ROOD_, (WIT, ROOD_)), (OY - OB, GEEL_, None), (OY + OB, GEEL_, None)):
        leuning(p, AX0, 0, AX1, AH, y, kl, 1.05, 2.2, bord)
    for s in (-1, 1):
        p.pipe([(x, s * (AB - .25), z(x) + .06) for x in np.linspace(AX0, AX1, 12)], .05, "glowpaint", rgb(IJSBLAUW, .9), 7)
    # the platform: rough steel, a painted turn, rails, lamps
    p.box(PX0, PX1, PY0, PY1, AH - .34, AH, "steel", "#39434c", .03), p.box(PX0 + .4, PX1 - .02, PY0 + .4, PY1 - .4, AH, AH + .012, "steel", "#4b5862", 0)
    T = [(PX1 - 5.6 - 4.6 * math.sin(u), 9.3 - 9.2 * math.cos(u)) for u in np.linspace(0, PI, 15)]
    for a, b in zip(T[:-1:2], T[1::2]):
        d = np.array([b[0] - a[0], b[1] - a[1]])
        n = np.array([-d[1], d[0]]) / np.linalg.norm(d) * .22
        K = np.array([[(a[0] - n[0], a[1] - n[1], AH + .024), (a[0] + n[0], a[1] + n[1], AH + .024)], [(b[0] - n[0], b[1] - n[1], AH + .024), (b[0] + n[0], b[1] + n[1], AH + .024)]])
        nn = np.cross(K[1, 0] - K[0, 0], K[0, 1] - K[0, 0])
        p.sheet(K, "gloss", GEEL_, None, True, flip=nn[2] < 0)
    q = Part()
    leuning(q, PY0, 0, .9, 0, 0, ROOD_, 1.1, 2.2, (ROOD_, WIT)), leuning(q, 3.5, 0, PY1, 0, 0, ROOD_, 1.1, 2.2, (WIT, ROOD_)), p.put(q, [(PX0 + .06, 0, AH)], PI / 2)
    q = Part()
    leuning(q, AB, 0, OY - OB, 0, 0, ROOD_, 1.1, 1.8, (WIT, ROOD_)), p.put(q, [(PX1 - .06, 0, AH)], PI / 2)
    leuning(p, PX0, AH, PX1, AH, PY0 + .06, ROOD_, 1.1, 2.2, (ROOD_, WIT)), leuning(p, PX0, AH, PX1, AH, PY1 - .06, ROOD_, 1.1, 2.2, (WIT, ROOD_))
    vakwerk(p, -18., -55.5, -5.4, 5.4, lambda x: z(x) - .30, voet, 6.2), vakwerk(p, -18., -55.5, OY - 4.2, OY + 4.2, lambda x: z(x) - .30, voet, 6.2)
    for y0, y1 in ((-6., 1.8), (1.8, 10.), (10., 16.), (16., 23.)):
        vakwerk(p, -58., -69., y0, y1, lambda x: AH - .34, voet, 5.4)
    G = lambda x, y: (x, y, voet(x, y))
    onder = lambda x, y: (AH if x <= AX1 + .2 else z(x)) - .36
    xs = np.linspace(AX1, AX0 - 1.2, 22)
    schutting(p, [G(x, -AB + .1) for x in xs], onder, rng, uit=1), schutting(p, [G(x, AB - .1) for x in xs], onder, rng, uit=-1)
    schutting(p, [G(x, OY - OB + .1) for x in xs], onder, rng, uit=1), schutting(p, [G(x, OY + OB - .1) for x in xs], onder, rng, uit=-1)
    schutting(p, [G(PX1 - .1, y) for y in np.linspace(AB - .1, OY - OB + .1, 5)], onder, rng, uit=1)
    schutting(p, [G(PX0 + .1, y) for y in np.linspace(PY0 + .1, PY1 - .1, 16)], onder, rng, uit=-1)
    for y, u in ((PY0 + .1, 1), (PY1 - .1, -1)):
        schutting(p, [G(x, y) for x in np.linspace(PX0 + .1, PX1 - .1, 8)], onder, rng, uit=u)
    # a start gate on the edge: two posts, a beam with a clock and lamps
    for y in (-AB + .15, AB - .15):
        p.box(PX1 - .5, PX1 - .2, y - .15, y + .15, AH, AH + 5.2, "gloss", "#2466b8", .03)
    p.box(PX1 - .7, PX1, -AB, AB, AH + 5.1, AH + 6.3, "gloss", "#2466b8", .05)
    q = Part()
    schrijf(q, "START", 5., .8, WIT, .06), p.put(q, [(PX1 - .7, 2.5 - 5., AH + 5.3)], PI / 2), p.put(q, [(PX1, 2.5, AH + 5.3)], -PI / 2)
    for k in range(4):                                     # flags all along the run-in, and strings of small ones
        for y in (-AB - .1, OY + OB + .1):
            x = AX0 - 5 - k * 12.
            staaf(p, (x, y, z(x) - .2), (x, y, z(x) + 5.2), .05, WIT, "paint")
            kl = (ROOD_, GEEL_, "#2466b8", "#35a24a")[k]
            K = np.array([[(x - .04 - u * 2.1, y + .16 * math.sin(u * 5 + k) * u, z(x) + 5.1 - v * 1.25 - .10 * u) for u in np.linspace(0, 1, 9)] for v in np.linspace(0, 1, 3)])
            for om in (False, True):
                vel(p, "fabric", K, rgb(kl), None, om=om)
    # ---- the tower: a slim mast of concrete, a ring of glass, a terrace, a hat with flags
    b = voet(TX, TY)
    p.lathe([(5.2, b - 4.), (5.2, b + .6), (3.5, b + 1.6), (3.0, b + 8.), (2.7, 14.), (2.5, 22.), (2.6, 26.5), (3.6, 28.4), (6.4, 30.2), (8.4, 30.75), (8.4, KAFE)], "concrete", "#e8e6de", 40, (TX, TY, 0))
    p.lathe([(8.4, KAFE), (2.4, KAFE)], "wood", "#a88a66", 40, (TX, TY, 0))
    for k in range(3):
        zz = 16.5 + k * 3.4
        p.lathe([(2.74 - k * .08, zz), (2.74 - k * .08, zz + .5)], "gloss", (ROOD_, GEEL_, "#2466b8")[k], 40, (TX, TY, 0))
    R0 = 5.4
    for i in range(24):                                     # the glass room, open on the side of the mountain (east) as a door
        a, c = 2 * PI * i / 24, 2 * PI * (i + 1) / 24
        m = (a + c) / 2
        staaf(p, (TX + R0 * math.cos(a), TY + R0 * math.sin(a), KAFE), (TX + R0 * math.cos(a), TY + R0 * math.sin(a), KAFE + 3.), .05, WIT, "gloss")
        if abs((m + PI) % (2 * PI) - PI) < .42 or abs((m - PI + PI) % (2 * PI) - PI) < .42:
            continue
        K = np.array([[(TX + R0 * math.cos(u), TY + R0 * math.sin(u), KAFE + v) for u in (a, c)] for v in (.0, .8)])
        for om in (False, True):
            p.sheet(K, "gloss", ROOD_, None, True, flip=om)
        K = np.array([[(TX + R0 * math.cos(u), TY + R0 * math.sin(u), KAFE + v) for u in (a, c)] for v in (.8, 3.)])
        for om in (False, True):
            p.sheet(K, "glass", "#cfe8f4", None, True, flip=om)
    p.lathe([(5.0, KAFE + 3.0), (8.9, KAFE + 3.0), (9.1, KAFE + 3.2), (8.6, KAFE + 3.45), (3.2, KAFE + 4.6), (1.0, KAFE + 6.4), (.35, KAFE + 7.0), (0, KAFE + 7.0)], "gloss", WIT, 48, (TX, TY, 0)), p.lathe([(5.0, KAFE + 3.0), (0, KAFE + 3.0)][::-1], "paint", WIT, 40, (TX, TY, 0))
    p.lathe([(9.12, KAFE + 3.12), (9.18, KAFE + 3.2), (9.12, KAFE + 3.28)], "glowpaint", rgb(IJSBLAUW, 1.), 48, (TX, TY, 0))
    staaf(p, (TX, TY, KAFE + 6.8), (TX, TY, KAFE + 13.), .09, WIT, "paint", 10), p.ball((TX, TY, KAFE + 13.1), .22, "gloss", GOLD, 14, 10)
    K = np.array([[(TX + .1 + u * 4.2, TY + .34 * math.sin(u * 5.) * u, KAFE + 12.8 - v * 2.6 - .2 * u) for u in np.linspace(0, 1, 12)] for v in np.linspace(0, 1, 4)])
    for om in (False, True):
        vel(p, "fabric", K, rgb(ROOD_), None, om=om)
    # the lift: a tube of glass on the platform, open at the bottom towards the cars and on top towards the terrace; cars turn round it
    for k, a in enumerate(np.linspace(0, 2 * PI, 9)[:-1]):
        x, y = LX + 1.35 * math.cos(a + .39), TY + 1.35 * math.sin(a + .39)
        staaf(p, (x, y, AH), (x, y, KAFE + 3.1), .05, WIT, "gloss")
    for k in range(10):
        zz = AH + 2.4 + k * (KAFE - .2 - AH - 2.4) / 9
        p.pipe([(LX + 1.35 * math.cos(a), TY + 1.35 * math.sin(a), zz) for a in np.linspace(0, 2 * PI, 25)], .045, "gloss", (ROOD_, WIT)[k % 2], 7)
    p.lathe([(1.30, AH + 2.4), (1.30, KAFE - .2)], "glass", "#cfe8f4", 32, (LX, TY, 0)), p.lathe([(1.5, KAFE + 3.0), (1.6, KAFE + 3.1), (1.2, KAFE + 3.6), (.2, KAFE + 4.0), (0, KAFE + 4.0)], "gloss", ROOD_, 32, (LX, TY, 0)), p.lathe([(0, KAFE + 3.0), (1.5, KAFE + 3.0)], "paint", WIT, 32, (LX, TY, 0))
    p.lathe([(1.9, AH - .1), (1.9, AH + .035), (1.8, AH + .045), (0, AH + .045)], "gloss", GEEL_, 36, (LX, TY, 0))
    for a in (-1., 1.):                                     # two posts that shine keep the cars away from it, a sill towards the terrace
        for x in (LX - 2.3, LX + 2.3):
            staaf(p, (x, TY + a * 1.7, AH), (x, TY + a * 1.7, AH + .8), .09, "#20262c", "gloss", 12), p.ball((x, TY + a * 1.7, AH + .86), .13, "glowpaint", rgb(GEEL_, 1.), 12, 8)
    p.box(TX + 8.0, LX - .9, TY - .85, TY + .85, KAFE - .12, KAFE + .004, "steel", "#4b5862", .01)
    # bar, stools, tables
    p.lathe([(1.0, KAFE), (1.0, KAFE + 1.05)], "gloss", ROOD_, 28, (TX - 1.6, TY, 0)), p.lathe([(1.22, KAFE + 1.05), (1.22, KAFE + 1.12), (0, KAFE + 1.12)], "wood", "#c89a5c", 28, (TX - 1.6, TY, 0)), p.lathe([(0, KAFE + 1.05), (1.22, KAFE + 1.05)], "wood", "#c89a5c", 28, (TX - 1.6, TY, 0))
    for k in range(5):
        glas_(p, TX - 1.6 + .8 * math.cos(k * 1.25), TY + .8 * math.sin(k * 1.25), KAFE + 1.12, rng, k % 2 == 0)
    for k, a in enumerate((1.0, 1.75, -1.0, -1.75)):
        tafeltje(p, TX + 3.9 * math.cos(a), TY + 3.9 * math.sin(a), KAFE, (GEEL_, WIT)[k % 2], rng), p.ball((TX + 3.9 * math.cos(a), TY + 3.9 * math.sin(a), KAFE + 2.5), .20, "lamp", rgb("#ffd9a0"), 12, 8), staaf(p, (TX + 3.9 * math.cos(a), TY + 3.9 * math.sin(a), KAFE + 2.6), (TX + 3.9 * math.cos(a), TY + 3.9 * math.sin(a), KAFE + 3.), .012, NACHT, "rubber", 5)
    n = 48                                                 # the rail of the terrace, with a gap where the slide begins (to the south) and one at the lift (to the east)
    for i in range(n):
        a, c = 2 * PI * i / n, 2 * PI * (i + 1) / n
        if abs(((a + c) / 2 - PI / 2 + PI) % (2 * PI) - PI) < .16 or abs(((a + c) / 2 + PI) % (2 * PI) - PI) < .14:
            continue
        A, C = (TX + 8.2 * math.cos(a), TY + 8.2 * math.sin(a)), (TX + 8.2 * math.cos(c), TY + 8.2 * math.sin(c))
        staaf(p, (*A, KAFE), (*A, KAFE + 1.1), .035, WIT, "gloss"), p.pipe([(*A, KAFE + 1.1), (*C, KAFE + 1.1)], .05, "gloss", ROOD_, 7)
        K = np.array([[(*A, KAFE + .08), (*C, KAFE + .08)], [(*A, KAFE + 1.02), (*C, KAFE + 1.02)]])
        for om in (False, True):
            p.sheet(K, "glass", "#cfe8f4", None, True, flip=om)
    # the slide round the tower: one and a half times, down to the platform
    L = np.array(WINDING(60))
    T_ = np.gradient(L, axis=0)
    z_ = np.column_stack([T_[:, 1], -T_[:, 0], 0 * T_[:, 0]])
    z_ /= np.linalg.norm(z_, axis=1)[:, None]
    goot_ = [(.62, .62), (.55, .62), (.48, .16), (.30, .0), (-.30, .0), (-.48, .16), (-.55, .62), (-.62, .62), (-.55, .08), (-.34, -.08), (.34, -.08), (.55, .08)]
    p.sweep(L, goot_, "gloss", GEEL_, up=(0, 0, 1), caps=False)
    for e in (0, -1):                                       # the ends: a gutter is hollow, so its cap is made by hand
        t_ = T_[e] / np.linalg.norm(T_[e])
        E_ = np.array([L[e] + z_[e] * a + np.cross(z_[e], t_) * b for a, b in goot_])
        D = np.array([(7, 8, 6), (6, 8, 5), (5, 8, 9), (5, 9, 4), (4, 9, 10), (4, 10, 3), (3, 10, 2), (2, 10, 11), (2, 11, 1), (1, 11, 0)])
        N = np.cross(E_[8] - E_[7], E_[6] - E_[7])
        p.add("gloss", E_, D if (N @ t_ > 0) == (e == -1) else D[:, [0, 2, 1]], None, None, rgb(GEEL_))
    for s in (-1, 1):
        p.pipe(L + z_ * s * .585 + [0, 0, .64], .06, "gloss", ROOD_, 8)
    for i in range(6, 56, 7):                              # arms from the mast
        x, y, zz = L[i]
        d = np.array([TX - x, TY - y])
        r = np.linalg.norm(d)
        d /= r
        staaf(p, (x, y, zz - .06), (x + d[0] * (r - 2.6), y + d[1] * (r - 2.6), zz - 1.1), .08)
    glas = Part()                                           # what one sees through is a model of its own: Nanite cannot draw it
    glas.mats["glass"] = p.mats.pop("glass")
    return {"Aanloop": p, "AanloopGlas": glas}


def WINDING(n):
    """The line of the slide, from the terrace to the platform (also in IslandDorp.cpp, Glijbanen); n = 60."""
    uit = [(TX, TY + 7.6, KAFE + .06), (TX, TY + 8.7, KAFE - .02)]
    for k in range(1, n):
        u = k / (n - 1)
        a = PI / 2 + 3 * PI * u                             # one and a half times: from the south side past the west to the north side, and there straight on to the platform
        r = 9.25 - 2.95 * float(np.clip((u - .15) / .22, 0, 1)) ** 2 * (3 - 2 * float(np.clip((u - .15) / .22, 0, 1)))
        uit.append((TX + r * math.cos(a), TY + r * math.sin(a), KAFE - .25 - (KAFE - AH - 1.35) * u))
    uit += [(TX + 2.2, TY - 6.3, AH + .72), (TX + 4.6, TY - 6.3, AH + .50), (TX + 7.4, TY - 6.3, AH + .40), (TX + 9.0, TY - 6.3, AH + .36)]
    return uit


def sterrenwacht():
    """The observatory: a round house with a balcony; the dome is a model of its own and turns."""
    g = Huis("Sterrenwacht", 15., 15., 4210)
    p, rng = g.p, g.rng
    c, R = (0., -7.4), 5.8
    p.lathe([(7.2, -2.), (7.2, .3), (6.9, .42)], "stone", "#8f9398", 44, (*c, 0)), p.lathe([(6.9, .42), (0, .42)], "stone", "#a9adb0", 44, (*c, 0))
    p.lathe([(R + .15, .42), (R + .15, 1.1), (R, 1.2), (R, 4.7), (R + .25, 4.8), (R + .25, 5.2)], "stuc", "#f2efe6", 44, (*c, 0)), p.lathe([(R + .25, 5.2), (0, 5.2)], "steel", STAAL, 44, (*c, 0))
    p.lathe([(R + .02, 3.95), (R + .06, 4.0), (R + .06, 4.35), (R + .02, 4.4)], "gloss", "#22407a", 44, (*c, 0))
    for k in range(9):                                      # windows all round, warm behind them; the door in front
        a = PI / 2 + (k + 1) * 2 * PI / 10
        q = Part()
        q.box(-.62, .62, -.05, .10, 1.55, 3.45, "gloss", "#22407a", .03), q.box(-.50, .50, .08, .115, 1.67, 3.33, "kamer", "#ffffff", 0), q.box(-.03, .03, .11, .14, 1.67, 3.33, "gloss", WIT, 0), q.box(-.50, .50, .11, .14, 2.47, 2.53, "gloss", WIT, 0), q.box(-.75, .75, .0, .28, 1.42, 1.55, "stone", "#d8d4ca", .02)
        p.put(q, [(c[0] + (R - .02) * math.cos(a), c[1] + (R - .02) * math.sin(a), 0)], a - PI / 2)
    y = c[1] + R
    p.box(-1.3, 1.3, y - .35, y + .75, .42, 3.75, "stuc", "#f2efe6", .04), p.box(-1.55, 1.55, y - .4, y + 1.05, 3.75, 3.98, "gloss", "#22407a", .03), p.box(-.62, .62, y + .74, y + .80, .42, 2.75, "gloss", "#22407a", .02), p.box(-.42, .42, y + .79, y + .815, 1.5, 2.5, "glowpaint", rgb("#ffe2a0", .8), 0)
    s5 = [((.48 if k % 2 == 0 else .2) * math.cos(PI / 2 + k * PI / 5), (.48 if k % 2 == 0 else .2) * math.sin(PI / 2 + k * PI / 5)) for k in range(10)]
    q = Part()
    q.prism(s5, 0, .06, "gloss", GOLD), p.put(q, [(0, y + .75, 3.25)], 0, R=rotx(-PI / 2))
    for k in range(2):
        p.box(-1.5 - .3 * (1 - k), 1.5 + .3 * (1 - k), y + .7, y + 1.75 - .45 * k, .0 if k == 0 else .2, .21 + .21 * k, "stone", "#a9adb0", .02), g.doos(-1.8, 1.8, y + .7, y + 1.75 - .45 * k, .21 + .21 * k, 0, True)
    n = 30                                                 # the rail round the dome
    for i in range(n):
        a, b = 2 * PI * i / n, 2 * PI * (i + 1) / n
        staaf(p, (c[0] + 5.95 * math.cos(a), c[1] + 5.95 * math.sin(a), 5.2), (c[0] + 5.95 * math.cos(a), c[1] + 5.95 * math.sin(a), 6.1), .025, WIT, "gloss", 6)
    for zz in (5.65, 6.1):
        p.pipe([(c[0] + 5.95 * math.cos(a), c[1] + 5.95 * math.sin(a), zz) for a in np.linspace(0, 2 * PI, 41)], .03, "gloss", WIT, 7)
    schijf(g, c, 7.05, .42)                                 # the stone ring he walks round the wall on
    for f in (1., .72, .38):
        g.doos(-R * f, R * f, c[1] - R * math.sqrt(1 - f * f) - .3, c[1] + R * math.sqrt(1 - f * f) + .3, 9.5)
    g.doos(-1.3, 1.3, y - .3, y + .75, 3.98)
    g.plek.update(Koepel=(c[0], c[1], 5.25), Ster=(0, y + 2.1, .0))
    g.lamp(0, y + 1.4, 3.4, 320, "#ffd9a0", .3)
    return g.klaar()


def koepel():
    """The dome with its slit and the telescope that looks out of it (towards +y, half way up)."""
    p, R = Part(), 5.1
    n, m = 104, 20
    K = np.array([[(R * math.cos(u) * math.cos(t), R * math.cos(u) * math.sin(t), .55 + R * math.sin(u)) for t in np.linspace(0, 2 * PI, n, endpoint=False)] for u in np.linspace(0, PI / 2 - .02, m + 1)])
    keep, col = np.ones((m, n), bool), np.zeros((m, n, 4))
    for j in range(m):
        for i in range(n):
            t = 2 * PI * (i + .5) / n
            x, y = K[j, i, 0], K[j, i, 1]
            mid = (K[j, i] + K[j + 1, (i + 1) % n]) / 2
            keep[j, i] = not (abs(mid[0]) < .95 and mid[1] > -.9)
            col[j, i] = rgb(("#eef2f4", "#dfe6ea")[(i // 13) % 2])
    schil(p, "gloss", K, col, keep, False), schil(p, "paint", K * [.97, .97, 1] - [0, 0, .06], rgb("#3a4a66"), keep, True)
    p.lathe([(R + .05, 0), (R + .14, .1), (R + .14, .5), (R, .58)], "steel", STAAL, 48), p.lathe([(R - .3, .58), (R - .3, 0)], "steel", "#5a646c", 48)
    for s in (-1, 1):                                       # the rims of the slit
        p.pipe([(s * 1.0, (R + .05) * math.cos(u) * math.sqrt(1 - (1.0 / R) ** 2) if u < PI / 2 else (R + .05) * math.cos(u), .55 + (R + .05) * math.sin(u) * .99) for u in np.linspace(.0, PI / 2 + .18, 24)], .15, "gloss", "#22407a", 8)
    d = np.array([0, math.cos(.72), math.sin(.72)])
    o = np.array([0, .2, 1.7])
    a = lambda s: tuple(o + d * s)
    p.cyl(a(-1.9), a(3.3), .62, "gloss", "#f4f4ee", 26), p.cyl(a(3.3), a(4.9), .78, "gloss", "#22407a", 26), p.cyl(a(4.86), a(4.93), .66, "darkglass", "#1a2a48", 26), p.cyl(a(-2.6), a(-1.9), .34, "steel", STAAL, 18), p.cyl(a(1.0), a(1.4), .70, "gloss", GOLD, 26)
    for s in (-1, 1):
        p.box(s * .80 - .12, s * .80 + .12, -.5, .9, 0, 1.95, "gloss", "#c8322b", .04)
    p.cyl((-.95, .2, 1.7), (.95, .2, 1.7), .22, "steel", STAAL, 16), p.lathe([(1.5, 0), (1.5, .2), (0, .2)], "steel", "#5a646c", 28)
    return {"Koepel": p}


def juichtribune():
    """Steps of planks for forty people, with bunting: along the run before the jump."""
    g = Huis("Juichtribune", 15., 5., 4220)
    p, rng = g.p, g.rng
    w = 7.2
    for k in range(4):
        y0, z = -.4 - k * 1.05, .45 + k * .48
        planken(p, -w, w, y0 - 1.0, y0, z, rng, "x", .24, "#b08a5c", .06), p.box(-w, w, y0 - .04, y0, z - .42, z - .08, "gloss", (ROOD_, WIT, "#2466b8", WIT)[k], 0), g.doos(-w, w, y0 - 1.05, y0, z, 0, True)
        for x in np.linspace(-w + .2, w - .2, 7):
            p.box(x - .06, x + .06, y0 - .95, y0 - .05, -.6, z - .08, "wood", "#7a5a3a", 0)
    y = -.4 - 4 * 1.05
    for x in np.linspace(-w, w, 8):
        staaf(p, (x, y + .04, 1.5), (x, y + .04, 3.1), .04, WIT, "gloss")
    for zz in (2.5, 3.1):
        p.pipe([(-w, y + .04, zz), (w, y + .04, zz)], .04, "gloss", ROOD_, 8)
    g.doos(-w, w, y, y + .1, 3.1)
    for s in (-1, 1):
        staaf(p, (s * w, y + .04, 1.5), (s * w, y + .04, 6.2), .05, WIT, "paint"), p.ball((s * w, y + .04, 6.25), .09, "gloss", GOLD, 9, 7)
    m = 22
    P = [(-w + 2 * w * i / m, y + .04, 6.1 - .9 * 4 * (i / m) * (1 - i / m)) for i in range(m + 1)]
    p.pipe(P, .012, "rubber", NACHT, 5)
    for i in range(m):
        a = np.array(P[i])
        b = np.array(P[i + 1])
        K = np.array([[a + (b - a) * .15, a + (b - a) * .85], [(a + b) / 2 - [.02, 0, .55], (a + b) / 2 - [-.02, 0, .55]]])
        for om in (False, True):
            p.sheet(K, "fabric", (ROOD_, GEEL_, "#2466b8", "#35a24a", WIT)[i % 5], None, True, flip=om)
    return g.klaar()


def liftvloer():
    """What he stands on in the lift: a floor with a rail and a lamp."""
    p = Part()
    p.lathe([(0, 0), (1.18, 0), (1.22, .05), (1.18, .10), (0, .10)], "gloss", ROOD_, 32)
    for a in np.linspace(0, 2 * PI, 13)[:-1]:
        if abs(math.sin(a)) > .5:
            staaf(p, (1.12 * math.cos(a), 1.12 * math.sin(a), .1), (1.12 * math.cos(a), 1.12 * math.sin(a), 1.05), .03, GEEL_, "gloss")
    for s in (-1, 1):
        p.pipe([(1.12 * math.cos(a), 1.12 * math.sin(a), 1.05) for a in np.linspace(s * PI / 2 - .95, s * PI / 2 + .95, 12)], .04, "gloss", GEEL_, 8)
    p.ball((0, 1.05, 1.18), .12, "glowpaint", rgb("#7dff9a", 1.), 12, 8)
    return {"Liftvloer": p}


def topvlag():
    """The pole on the highest point with a winch he turns; the cloth is a model of its own."""
    g = Huis("Topvlag", 3., 3., 4230)
    p, rng = g.p, g.rng
    c = (0., -1.)
    p.lathe([(1.3, -1.), (1.25, .15), (.9, .5), (.45, .75), (0, .8)], "stone", "#8f9398", 14, (*c, 0))
    p.cyl((*c, .6), (*c, 10.4), .075, "paint", WIT, 12), p.ball((*c, 10.5), .17, "gloss", GOLD, 14, 10), p.cyl((c[0] + .1, c[1], .9), (c[0] + .1, c[1], 10.2), .008, "fabric", "#d8c8a0", 5)
    p.box(-.16, .16, c[1] + .05, c[1] + .4, 1.0, 1.5, "gloss", ROOD_, .03), p.cyl((-.3, c[1] + .24, 1.26), (.3, c[1] + .24, 1.26), .10, "steel", STAAL, 14), p.pipe([(.3, c[1] + .24, 1.26), (.42, c[1] + .24, 1.26), (.42, c[1] + .46, 1.40), (.60, c[1] + .46, 1.40)], .022, "steel", STAAL, 7)
    g.doos(-.5, .5, c[1] - .5, c[1] + .5, 2.)
    g.plek.update(Hijs=(0, .35, 0), Mast=(c[0], c[1], 1.6))
    return g.klaar()


def hijsvlag():
    """The flag for it: red, white and blue with a golden star, two metres and a half; its upper corner at the origin, along +x."""
    p = Part()
    for k, kl in enumerate(("#c8202c", WIT, "#21468b")):
        K = np.array([[(.08 + u * 2.6, .20 * math.sin(u * 5.2) * u, -.55 * (k + v) - .16 * u) for u in np.linspace(0, 1, 14)] for v in np.linspace(0, 1, 3)])
        for om in (False, True):
            vel(p, "fabric", K, rgb(kl), None, om=om)
    return {"Hijsvlag": p}


def grondtop():
    """Trodden snow between everything up there."""
    from land import grondvlak
    return grondvlak("top")


def vaantje():
    """A little flag on a stick, for whoever stands on the stand: the hand is the origin."""
    p = Part()
    p.cyl((0, 0, -.16), (0, 0, .62), .012, "wood", "#d9b88a", 6)
    for k, kl in enumerate(("#c8202c", WIT, "#21468b")):
        K = np.array([[(.012 + u * .46, .035 * math.sin(u * 5.2) * u, .61 - .105 * (k + v)) for u in np.linspace(0, 1, 7)] for v in np.linspace(0, 1, 2)])
        for om in (False, True):
            vel(p, "fabric", K, rgb(kl), None, om=om)
    return {"Vaantje": p}


def schanslamp():
    a, b = Part(), Part()
    a.ball((0, 0, 0), .34, "lamp", rgb("#ffcf40"), 16, 11), b.ball((0, 0, 0), .33, "gloss", rgb("#5a6470"), 16, 11)
    return {"Schanslampaan": a, "Schanslampuit": b}


GEBOUWEN = (sterrenwacht, juichtribune, topvlag)
DINGEN = (schans, aanloop, koepel, hijsvlag, schanslamp, liftvloer, vaantje, grondtop)
