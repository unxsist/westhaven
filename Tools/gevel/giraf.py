"""The giraffes with the zip lines (IslandKabel): a glass lift up to the crown under the head, where two cables go off side by side to the next giraffe; whoever
arrives lands on the back, and goes on up the stairs round the neck, or down the slide that winds round the belly and between the legs."""
from speeltuin2 import *
from oever import goot, glij, liftbaan
from bouw import looplicht, punten, buig, cirkel

RUG, KROON, STRAAL = 18.0, 28.0, 8.6                       # the deck on the back, the crown, half the garden (IslandKabel.h knows them too)


def vloer_(g, C, wil, r, top, low, cel=.42):
    """A floor of any shape as boxes: strips along x where wil(x, y) says so (x, y from the heart C)."""
    n = int(math.ceil(r / cel))
    for j in range(-n, n):
        y, rij = (j + .5) * cel, []
        X = np.arange(-n * 2, n * 2 + 1) * cel / 2
        ok = [wil(x, y) for x in X]
        k = 0
        while k < len(X):
            if ok[k]:
                m = k
                while m + 1 < len(X) and ok[m + 1]:
                    m += 1
                if m > k:
                    g.doos(float(C[0] + X[k] - .08), float(C[0] + X[m] + .08), float(C[1] + y - cel / 2), float(C[1] + y + cel / 2), top, low, True)
                k = m + 1
            else:
                k += 1


def vlekken(zaad, stap, los, warm=("#d9822b", "#c9701f", "#e39a3e"), room="#ffe6b0", rand=.16):
    """The coat of a giraffe: brown patches with cream between them, in space, so that it runs on from body to leg to neck. Gives for a point how far it lies
    inside a patch (below zero: cream) and which brown that is."""
    import random as R_
    had = {}

    def punt(c):
        if c not in had:
            q = R_.Random(hash((zaad,) + c) & 0xffffffff)
            had[c] = ((c[0] + .5 + (q.random() - .5) * los) * stap, (c[1] + .5 + (q.random() - .5) * los) * stap, (c[2] + .5 + (q.random() - .5) * los) * stap, q.randrange(len(warm)))
        return had[c]

    def vlek(P):
        c = tuple(int(math.floor(v / stap)) for v in P)
        d = sorted((math.dist(P, q[:3]), q[3]) for q in (punt((c[0] + i, c[1] + j, c[2] + k)) for i in (-1, 0, 1) for j in (-1, 0, 1) for k in (-1, 0, 1)))
        return d[1][0] - d[0][0] - rand, d[0][1]
    vlek.warm, vlek.room = [rgb(w) for w in warm], rgb(room)
    return vlek


def vel(p, G, vlek, flip=False, sluit=True, mat="gloss"):
    """A sheet in the coat. Where the edge of a patch runs through a little square, that square is cut along it, so that the patches are smooth from nearby too."""
    from kit import vertex_normals
    G = np.asarray(G, float)
    a, b = G.shape[:2]
    V = [tuple(q) for q in G.reshape(-1, 3)]
    vol = [vlek(q) for q in V]
    m = b if sluit else b - 1
    Q = [(i * b + j, (i + 1) * b + j, (i + 1) * b + (j + 1) % b, i * b + (j + 1) % b) for i in range(a - 1) for j in range(m)]
    T0 = np.array([t for q in Q for t in ((q[0], q[1], q[2]), (q[0], q[2], q[3]))])
    N = [tuple(q) for q in vertex_normals(np.array(V), T0[:, ::-1] if flip else T0)]
    snee, T, C = {}, [], []

    def rand_(u, v):                                       # where the edge crosses the line from u to v
        k = (min(u, v), max(u, v))
        if k not in snee:
            fu, fv = vol[k[0]][0], vol[k[1]][0]
            t = min(.97, max(.03, fu / (fu - fv)))
            snee[k] = len(V)
            V.append(tuple(V[k[0]][e] * (1 - t) + V[k[1]][e] * t for e in range(3))), N.append(tuple(N[k[0]][e] * (1 - t) + N[k[1]][e] * t for e in range(3)))
        return snee[k]
    for q in Q:
        for d in ((q[0], q[1], q[2]), (q[0], q[2], q[3])):
            in_ = [vol[k][0] > 0 for k in d]
            bruin = next((vlek.warm[vol[k][1]] for k, w in zip(d, in_) if w), vlek.room)
            if all(in_) or not any(in_):
                T.append(d), C.append(bruin)
                continue
            alleen = next(k for k in range(3) if in_.count(in_[k]) == 1)      # the corner that is different from the two others
            u, v, w = d[alleen], d[(alleen + 1) % 3], d[(alleen + 2) % 3]
            x, y = rand_(u, v), rand_(u, w)
            een, twee = (bruin, vlek.room) if in_[alleen] else (vlek.room, bruin)
            T += [(u, x, y), (x, v, w), (x, w, y)]
            C += [een, twee, twee]
    T, V, N = np.array(T), np.array(V), np.array(N)
    if flip:
        T = T[:, ::-1]
    goed = np.linalg.norm(np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]), axis=1) > 1e-9
    p.add(mat, V, T[goed], unit(N)[T[goed]], None, np.array(C)[goed])


def bol_(c, r, na, nb, knijp=1.):
    """The points of an egg: c the middle, r its three half sizes."""
    T, A = np.linspace(.012, PI - .012, na), np.arange(nb) / nb * 2 * PI
    return np.array([[(c[0] + r[0] * math.sin(t) ** knijp * math.cos(a), c[1] + r[1] * math.sin(t) ** knijp * math.sin(a), c[2] + r[2] * math.cos(t)) for a in A] for t in T])


def giraffekop(p, H, kleur, sjaal, s=1.):
    """The head, looking along -y; H: the top of the neck."""
    x, y, z = H
    room, bruin = "#ffe6b0", "#8a4a1e"
    vel(p, bol_((x, y - .35 * s, z + .95 * s), (.98 * s, 1.18 * s, .98 * s), 26, 40), kleur)
    ell(p, (x, y - 1.75 * s, z + .45 * s), (.76 * s, 1.18 * s, .62 * s), room, "gloss", 32, 20)
    for e in (-1, 1):
        ell(p, (x + e * .26 * s, y - 2.78 * s, z + .72 * s), (.10 * s, .10 * s, .13 * s), bruin, "gloss", 12, 8)
        q = Part()
        oog(q, 0, 0, 0, .34 * s, 0., (.05 * -e, .05), "#6a3d1c")
        for k in range(4):                                 # lashes
            t = -.5 + k * .33
            q.pipe([(e * .10 * s + .30 * s * math.sin(t), .18 * s, .28 * s), (e * .16 * s + .42 * s * math.sin(t), .32 * s, .50 * s)], .026 * s, "gloss", "#3a2214", 5)
        p.put(q, [(x + e * .62 * s, y - 1.02 * s, z + 1.42 * s)], PI - e * .42)
        # ears and horns
        q = Part()
        ell(q, (.62 * s, 0, 0), (.62 * s, .16 * s, .32 * s), rgb("#d9822b"), "gloss", 20, 12), ell(q, (.60 * s, -.09 * s, 0), (.44 * s, .11 * s, .20 * s), "#ffc7b0", "gloss", 16, 10)
        p.put(q, [(x + e * .84 * s, y + .10 * s, z + 1.40 * s)], R=rotz(0. if e > 0 else PI) @ rotx(0.) @ np.array([[math.cos(.35), 0, math.sin(.35)], [0, 1, 0], [-math.sin(.35), 0, math.cos(.35)]]).T)
        p.cyl((x + e * .36 * s, y + .05 * s, z + 1.72 * s), (x + e * .44 * s, y + .10 * s, z + 2.62 * s), .15 * s, "gloss", "#d9822b", 14)
        ell(p, (x + e * .45 * s, y + .11 * s, z + 2.76 * s), (.25 * s,) * 3, bruin, "gloss", 18, 12)
        p.ball((x + e * .60 * s, y - 1.72 * s, z + .72 * s), .13 * s, "gloss", "#ff9f8a", 10, 7)
    p.pipe([(x + .56 * s * math.sin(t), y - 1.75 * s - 1.12 * s * math.cos(t), z + .28 * s + .16 * s * (1 - math.cos(t * 1.4))) for t in np.linspace(-1.05, 1.05, 19)], .045 * s, "gloss", bruin, 7)
    # a tuft
    for k in range(7):
        t = k / 6
        ell(p, (x, y - .35 * s + t * 1.0 * s, z + (1.92 - .75 * t * t) * s), (.15 * s, .17 * s, .24 * s), bruin, "gloss", 10, 7)


def giraf(naam, m, sjaal, veld, zaad):
    R = STRAAL
    C = np.array([0., -R])
    g = perk(naam, R, zaad, veld, steen="#d8c8a4", bloemen=("#ffffff", "#ffd23f", "#ff8a3a"), voet=4.1)
    p, rng = g.p, g.rng
    kleur = vlekken(zaad, 1.32, .72)
    cx, cy = C
    # ---- the beast: legs with knees and hooves, the belly, the neck, the head, a tail
    vel(p, bol_((cx, cy + .1, RUG - 2.65), (2.62, 4.15, 2.32), 58, 110, .86), kleur)
    for ex in (-1, 1):
        for ey in (-1, 1):
            bx, by = cx + ex * 1.72, cy + .1 + ey * 2.72
            Z = np.linspace(RUG - 3.4, .52, 104)
            r = np.interp(Z, [.5, 1.0, 5.6, 6.6, 7.6, 11.5, RUG - 3.4], [.36, .33, .37, .47, .40, .56, .86])
            A = np.arange(26) / 26 * 2 * PI
            uit = np.interp(Z, [.5, 6.6, RUG - 3.4], [.32, .16, 0.])
            vel(p, np.array([[(bx + ex * u + q * math.cos(a), by + ey * u * .5 + q * math.sin(a), z) for a in A] for z, q, u in zip(Z, r, uit)]), kleur)
            hx, hy = bx + ex * .32, by + ey * .16
            p.lathe([(.50, .05), (.50, .12), (.44, .58), (.36, .60)], "gloss", "#6e3c1a", 26, (hx, hy, 0), 50)
            g.doos(hx - .40, hx + .40, hy - .40, hy + .40, 5.0), g.doos(bx - .5, bx + .5, by - .5, by + .5, RUG - 4., 5.)
    g.doos(cx - 2.2, cx + 2.2, cy - 3.6, cy + 3.8, RUG - .4, RUG - 4.6, True)
    Z = np.linspace(RUG - 1.4, KROON + 3.4, 126)
    r = np.interp(Z, [RUG - 1.4, RUG - .6, RUG + .4, RUG + 5., KROON + 3.4], [1.75, 1.35, 1.02, .90, .78])
    A = np.arange(46) / 46 * 2 * PI
    vel(p, np.array([[(cx + q * math.cos(a), cy + q * math.sin(a), z) for a in A] for z, q in zip(Z, r)])[::-1], kleur)
    g.doos(cx - 1.02, cx + 1.02, cy - .74, cy + .74, KROON + 3.6, RUG - .2), g.doos(cx - .74, cx + .74, cy - 1.02, cy + 1.02, KROON + 3.6, RUG - .2)
    ell(p, (cx, cy, KROON + 3.36), (.79, .79, .34), "#ffe6b0", "gloss", 30, 12)              # the head is a model of its own (KabelKop): it looks at him
    p.pipe(curve([(cx, cy + 4.05, RUG - 2.1), (cx + m * .4, cy + 4.32, RUG - 2.8), (cx + m * .5, cy + 4.34, RUG - 4.1), (cx + m * .45, cy + 4.25, RUG - 5.4)], 24), .11, "gloss", "#e39a3e", 9)
    ell(p, (cx + m * .44, cy + 4.22, RUG - 5.8), (.22, .22, .55), "#8a4a1e", "gloss", 14, 10)
    # ---- the deck on the back: open where the lift goes by
    r0, r1 = 1.12, 5.6
    open_ = lambda x, y: abs(x) < 1.98 and y > 4.12
    op_rug = lambda x, y: r0 - .1 < math.hypot(x, y) < r1 + .02 and not open_(x, y)
    n = 88
    a0 = math.asin(1.98 / r1)
    B = np.linspace(PI / 2 + a0, PI / 2 - a0 + 2 * PI, n)
    buiten = [(cx + r1 * math.cos(a), cy + r1 * math.sin(a)) for a in B]
    omtrek = np.array(buiten + [(cx + 1.98, cy + 4.12), (cx - 1.98, cy + 4.12)])
    p.plate(omtrek, (cirkel(cx, cy, r0, 40),), RUG, .20, "wood", "#e0b070")
    for q, c in ((5.35, sjaal), (3.2, WIT)):               # rings painted on it
        D = [a for a in np.linspace(0, 2 * PI, 97) if not open_(q * math.cos(a), q * math.sin(a))]
        for a, b in zip(D, D[1:]):
            if b - a < .1:
                P = np.array([[(cx + w * math.cos(t), cy + w * math.sin(t), RUG + .012) for t in (a, b)] for w in (q - .09, q + .09)])
                p.sheet(P, "gloss", c, None, False, False)
    p.pipe([(x, y, RUG - .10) for x, y in buiten], .13, "gloss", sjaal, 9)
    for k in range(0, n - 1, 2):                           # a fringe of cloth in two colours
        a, b = B[k], B[min(n - 1, k + 2)]
        t = np.linspace(0, 1, 7)
        P = np.array([[(cx + (r1 + .06) * math.cos(a + (b - a) * u), cy + (r1 + .06) * math.sin(a + (b - a) * u), RUG - .18 - v * (.24 + .34 * math.sin(PI * u) ** .6)) for u in t] for v in (0., 1.)])
        p.sheet(P, "fabric", (sjaal, "#fff4d8")[(k // 2) % 2], None, False, False, two=True)
    for k in range(10):                                    # struts from the belly
        a = PI / 2 + a0 + .25 + (2 * PI - 2 * a0 - .5) * k / 9
        p.cyl((cx + 2.2 * math.cos(a), cy + 3.2 * math.sin(a), RUG - 1.9), (cx + 5.1 * math.cos(a), cy + 5.1 * math.sin(a), RUG - .2), .085, "gloss", WIT, 9)
    vloer_(g, C, op_rug, r1, RUG, RUG - .25)
    for pts in ([(-1.98, 5.2), (-1.98, 4.12), (1.98, 4.12), (1.98, 5.2)],):           # a railing round the hole of the lift
        P = [(cx + x, cy + y) for x, y in pts]
        for h, w in ((1.0, .055), (.55, .035)):
            p.pipe([(x, y, RUG + h) for x, y in P], w, "gloss", sjaal, 8)
        for (xa, ya), (xb, yb) in zip(P, P[1:]):
            k = max(1, round(math.dist((xa, ya), (xb, yb)) / .55))
            for i in range(k + 1):
                x, y = xa + (xb - xa) * i / k, ya + (yb - ya) * i / k
                p.cyl((x, y, RUG), (x, y, RUG + 1.0), .035, "gloss", WIT, 7)
            g.doos(min(xa, xb) - .06, max(xa, xb) + .06, min(ya, yb) - .06, max(ya, yb) + .06, RUG + 1.05, RUG)
    # ---- the crown under the head, with a hole where the stairs come up
    q1 = 4.3
    s0, s1 = PI / 2 + m * 1.35, PI / 2 + m * 1.35 - m * 2 * PI * .955       # the stairs: from beside the lift once round the neck
    gat = 1.78                                             # so many radians of the last steps lie under the open sky
    hoek = lambda x, y: ((math.atan2(y, x) - s1) * m) % (2 * PI)
    dicht = lambda x, y: .74 < math.hypot(x, y) < q1 + .02 and (math.hypot(x, y) > 2.52 or hoek(x, y) > gat)
    G0 = [s1 + m * gat * k / 24 for k in range(25)]
    binnen = [(cx + 2.52 * math.cos(a), cy + 2.52 * math.sin(a)) for a in G0] + [(cx + .98 * math.cos(a), cy + .98 * math.sin(a)) for a in G0[::-1]]
    if m < 0:
        binnen = binnen[::-1]
    p.plate(cirkel(cx, cy, q1, 72), (np.array(binnen),), KROON, .20, "wood", "#e0b070")
    p.pipe([(cx + q1 * math.cos(a), cy + q1 * math.sin(a), KROON - .10) for a in np.arange(72) * 2 * PI / 72], .12, "gloss", sjaal, 9, loop=True)
    for k in range(36):
        a, b = 2 * PI * k / 36, 2 * PI * (k + 1) / 36
        t = np.linspace(0, 1, 7)
        P = np.array([[(cx + (q1 + .05) * math.cos(a + (b - a) * u), cy + (q1 + .05) * math.sin(a + (b - a) * u), KROON - .18 - v * (.18 + .28 * math.sin(PI * u) ** .6)) for u in t] for v in (0., 1.)])
        p.sheet(P, "fabric", (sjaal, "#fff4d8")[k % 2], None, False, False, two=True)
    for k in range(8):
        a = PI / 8 + 2 * PI * k / 8
        p.cyl((cx + .85 * math.cos(a), cy + .85 * math.sin(a), KROON - 1.75 if hoek(math.cos(a), math.sin(a)) > gat + .5 else KROON - .5), (cx + 3.6 * math.cos(a), cy + 3.6 * math.sin(a), KROON - .2), .075, "gloss", WIT, 8) if hoek(math.cos(a), math.sin(a)) > gat + .5 else None
    vloer_(g, C, dicht, q1, KROON, KROON - .25)

    def hek(a, b, r, z, n_, kleur_=None):                  # a railing along an arc, with its boxes
        T = np.linspace(a, b, n_ * 4 + 1)
        for h, w in ((1.0, .055), (.55, .035)):
            p.pipe([(cx + r * math.cos(t), cy + r * math.sin(t), z + h) for t in T], w, "gloss", kleur_ or sjaal, 8)
        for i, t in enumerate(T[::2]):
            x, y = cx + r * math.cos(t), cy + r * math.sin(t)
            p.cyl((x, y, z), (x, y, z + 1.0), .04, "gloss", WIT, 7)
            if i % 2 == 0:
                p.ball((x, y, z + 1.08), .085, "gloss", GEEL, 9, 6)
        for t0, t1 in zip(T[:-4:4], T[4::4]):
            x0, x1 = sorted((r * math.cos(t0), r * math.cos(t1)))
            y0, y1 = sorted((r * math.sin(t0), r * math.sin(t1)))
            if max(x1 - x0, y1 - y0) > .55 and min(x1 - x0, y1 - y0) > .30:           # slanting: two small ones instead of a fat one
                tm = (t0 + t1) / 2
                xm, ym = r * math.cos(tm), r * math.sin(tm)
                for (xa, ya), (xb, yb) in (((r * math.cos(t0), r * math.sin(t0)), (xm, ym)), ((xm, ym), (r * math.cos(t1), r * math.sin(t1)))):
                    g.doos(cx + min(xa, xb) - .05, cx + max(xa, xb) + .05, cy + min(ya, yb) - .05, cy + max(ya, yb) + .05, z + 1.05, z)
            else:
                g.doos(cx + x0 - .05, cx + x1 + .05, cy + y0 - .05, cy + y1 + .05, z + 1.05, z)
    v = math.asin(2.02 / (q1 - .1))                        # open: the two gates in front, the lift behind
    l = math.asin(1.55 / (q1 - .1))
    hek(-PI / 2 + v, PI / 2 - l, q1 - .1, KROON, 9), hek(PI / 2 + l, 1.5 * PI - v, q1 - .1, KROON, 9)
    hek(s1 + m * .30, s1 + m * gat, 2.58, KROON, 5)        # round the hole
    e = s1 + m * gat
    for h, w in ((1.0, .05), (.55, .035)):
        p.pipe([(cx + r_ * math.cos(e), cy + r_ * math.sin(e), KROON + h) for r_ in (.95, 2.58)], w, "gloss", sjaal, 8)
    for r_ in (1.25, 1.75, 2.2):
        x, y = cx + r_ * math.cos(e), cy + r_ * math.sin(e)
        g.doos(x - .27, x + .27, y - .27, y + .27, KROON + 1.05, KROON)
    # ---- the stairs round the neck
    rondtrap(g, cx, cy, 1.84, s0, s1, RUG, KROON, 25, 1.20, (GEEL, ORANJE), sjaal, WIT, vloer=RUG)
    # ---- the gates of the two cables, and the yoke that holds them
    p.box(cx - .22, cx + .22, cy - q1 - .02, cy - q1 + .55, KROON, KROON + 1.15, "gloss", sjaal, .06), p.ball((cx, cy - q1 + .26, KROON + 1.34), .22, "gloss", GEEL, 14, 10)
    g.doos(cx - .24, cx + .24, cy - q1 - .05, cy - q1 + .58, KROON + 1.3, KROON)
    for e in (-1, 1):
        x = cx + e * 1.15
        c = (ROOD, BLAUW)[e > 0]
        for d in (-.86, .86):                              # an arch of its own colour over each start
            p.cyl((x + d, cy - q1 + .16, KROON), (x + d, cy - q1 + .16, KROON + 2.75), .075, "gloss", c, 10)
        p.pipe([(x + .86 * math.cos(t), cy - q1 + .16, KROON + 2.75 + .42 * math.sin(t)) for t in np.linspace(0, PI, 15)], .075, "gloss", c, 9)
        ster(p, x, cy - q1 + .20, KROON + 3.18, .30, GEEL, .10)
        for k in range(3):                                 # arrows on the floor: this way
            y = cy - q1 + .75 + k * .52
            p.plate(np.array([(x - .34, y + .20), (x, y - .14), (x + .34, y + .20), (x + .34, y + .02), (x, y - .32), (x - .34, y + .02)])[::-1], (), KROON + .012, .01, "glow", rgb(c, .35))
        g.doos(x + e * .86 - .08, x + e * .86 + .08, cy - q1 + .08, cy - q1 + .24, KROON + 2.7, KROON)
    # ---- the yoke
    p.box(cx - 1.75, cx + 1.75, cy - 1.22, cy - .92, KROON + 2.12, KROON + 2.42, "wood", "#c98a48", .07)
    for e in (-1, 1):
        p.lathe([(.26, -.12), (.30, 0), (.26, .12)], "gloss", GEEL, 18, (cx + e * 1.15, cy - 1.07, KROON + 2.27), 50)
        p.pipe([(cx + e * .5, cy - 1.0, KROON + 2.4), (cx + e * .62, cy - .45, KROON + 2.75), (cx + e * .30, cy + .70, KROON + 2.95)], .07, "fabric", sjaal, 8)
    P = [(KROON + q, b) for q, b in ((2.55, .92), (2.62, 1.04), (2.95, 1.08), (3.25, 1.02), (3.32, .88))]           # a scarf
    p.lathe([(b, a) for a, b in P], "fabric", sjaal, 40, (cx, cy, 0), 50)
    q = Part()
    q.sheet(np.array([[(x, .10 * math.sin(4. * z), -z) for x in np.linspace(-.24, .24, 4)] for z in np.linspace(0, 1.75, 12)]), "fabric", sjaal, None, False, False, two=True)
    p.put(q, [(cx + m * .75, cy + .92, KROON + 2.8)], .2 * m)
    # ---- the slide: from the back outward, once round the belly and between the legs down
    W = []
    for t, r_, z in ((52, 5.35, RUG + .06), (40, 5.95, RUG - .15), (22, 6.35, RUG - .95), (-10, 6.35, RUG - 2.0), (-50, 6.0, RUG - 3.1), (-95, 5.4, RUG - 4.2), (-128, 4.95, RUG - 5.0), (-150, 4.25, RUG - 5.75), (-176, 2.9, RUG - 6.6), (-205, 2.05, RUG - 7.4)):
        W.append((t, r_, z))
    t0, z0 = W[-1][0], W[-1][2]
    eind = -205 - 735                                      # out between the front legs, to the side
    for k in range(1, 21):
        W.append((t0 + (eind - t0) * k / 20, 1.92, z0 + (.95 - z0) * k / 20))
    P = [(cx + m * r_ * math.cos(math.radians(t)), cy + r_ * math.sin(math.radians(t)), z) for t, r_, z in W]
    e = math.radians(eind)
    ex, ey = m * math.cos(e), math.sin(e)
    tx, ty = m * math.sin(e), -math.cos(e)                 # the way it runs there
    x, y, z = P[-1]
    P += [(x + tx * 1.4 + ex * .25, y + ty * 1.4 + ey * .25, .62), (x + tx * 3.0 + ex * .9, y + ty * 3.0 + ey * .9, .42), (x + tx * 4.3 + ex * 1.6, y + ty * 4.3 + ey * 1.6, .36)]
    L = np.array(buig(P, 210))
    L[:, 2] = np.minimum.accumulate(L[:, 2] - np.arange(210) * 1e-4)
    goot(p, L, .58, (BLAUW, ROOD)[m < 0], WIT), glij(g, L, 40)
    p.cyl((cx, cy, .05), (cx, cy, RUG - 4.6), .26, "gloss", WIT, 20)
    for k in range(28):                                    # a barber's pole in the middle that carries it
        t = np.linspace(0, 1, 7) + k * .5
        p.pipe([(cx + .275 * math.cos(v * 2.2), cy + .275 * math.sin(v * 2.2), .1 + v * .94) for v in t if v * .94 < RUG - 4.8], .05, "gloss", ROOD, 6) if k * .5 * .94 < RUG - 5.2 else None
    g.doos(cx - .28, cx + .28, cy - .28, cy + .28, RUG - 4.6)
    for k in range(60, 206, 9):
        a = L[k]
        if math.hypot(a[0] - cx, a[1] - cy) < 2.3 and a[2] > .8:
            p.cyl((cx, cy, a[2] - .12), (a[0], a[1], a[2] - .04), .05, "gloss", WIT, 7)
    for k in range(4, 56, 9):                              # outside it hangs on the deck
        a = L[k]
        h = math.atan2(a[1] - cy, a[0] - cx)
        p.cyl((cx + 5.5 * math.cos(h), cy + 5.5 * math.sin(h), RUG - .2), (a[0], a[1], a[2] + .03), .05, "gloss", WIT, 7) if a[2] < RUG - .5 else None
    p.plate(np.array(cirkel(L[-1][0], L[-1][1], 1.25, 30)), (), .075, .03, "rubber", "#ff8a5a")
    # ---- the lift, behind
    liftbaan(g, cx, cy + 5.9, KROON, muur=cy + 4.05)
    # ---- the lawn: a baby that looks up, an acacia, leaves, a path, lanterns, a board that tells it without words
    q = Part()
    kb = vlekken(zaad + 5, .52, .7, rand=.07)
    vel(q, bol_((0, 0, 1.55), (.42, .72, .42), 22, 34), kb)
    for ex in (-1, 1):
        for ey in (-1, 1):
            q.lathe([(.12, 1.45), (.085, .9), (.10, .72), (.075, .2), (.11, .0)][::-1], "gloss", "#e39a3e", 12, (ex * .24, ey * .42, .06), 50)
    vel(q, np.array([[(0 + r_ * math.cos(a), -.55 - .28 * u + r_ * math.sin(a), 1.7 + 1.55 * u) for a in np.arange(16) / 16 * 2 * PI] for u, r_ in zip(np.linspace(0, 1, 24)[::-1], np.linspace(.15, .24, 24))]), kb)
    giraffekop(q, (0, -.83, 3.2), kb, sjaal, .34)
    p.put(q, [(cx - m * 5.6, cy - 2.6, .05)], -m * .7), g.doos(cx - m * 5.6 - .6, cx - m * 5.6 + .6, cy - 3.3, cy - 1.9, 2.0)
    boompje(p, cx - m * 5.4, cy + 3.4, 0, 1.55, 4.4, rng, ("#6f9a3a", "#8ab548", "#a9cc5c"), .13), g.doos(cx - m * 5.4 - .25, cx - m * 5.4 + .25, cy + 3.15, cy + 3.65, 2.4)
    for a in (-2.5, -1.9):
        lantaarn(g, cx + 7.2 * math.cos(a) * m, cy + 7.2 * math.sin(a))
    # the board: a child under a cable, and an arrow
    x, y = cx + 2.75, cy + 6.55
    p.box(x - .06, x + .06, y - .06, y + .06, 0, 1.0, "gloss", WIT, .02), p.box(x - .75, x + .75, y - .07, y + .07, .95, 2.25, "gloss", sjaal, .10), p.box(x - .66, x + .66, y + .06, y + .09, 1.04, 2.16, "gloss", "#fff8e6", .06)
    p.pipe([(x - .56, y + .11, 2.02), (x + .56, y + .11, 1.80)], .022, "gloss", "#3a3f46", 6)
    ell(p, (x - .02, y + .11, 1.60), (.10, .05, .10), "#f2b98a", "gloss", 12, 8), p.box(x - .09, x + .09, y + .09, y + .13, 1.24, 1.50, "gloss", ROOD, .03)
    p.pipe([(x - .02, y + .11, 1.48), (x - .10, y + .11, 1.72), (x - .02, y + .11, 1.90)], .025, "gloss", "#f2b98a", 6), p.pipe([(x, y + .11, 1.26), (x - .16, y + .11, 1.12)], .035, "gloss", BLAUW, 6)
    g.doos(x - .75, x + .75, y - .1, y + .1, 2.2)
    A = np.linspace(0, 2 * PI, 60)
    looplicht(p, [(cx + (q1 + .13) * math.cos(a), cy + (q1 + .13) * math.sin(a), KROON - .10) for a in A[:-1:2]], .075, ("#ffe9b8", "#ffd23f"), 4)
    looplicht(p, [(cx + (r1 + .14) * math.cos(a), cy + (r1 + .14) * math.sin(a), RUG - .10) for a in np.linspace(B[0], B[-1], 40)], .075, ("#ffe9b8", "#ff9ad0"), 4)
    g.lamp(cx, cy - 2.6, KROON + 2.4, 420.), g.lamp(cx, cy - 4.4, RUG - 1.2, 420.), g.lamp(cx, cy, 3.2, 300.)
    g.top = (cx, cy - 3.0, KROON, 0.)
    g.mens(1, cx + m * 3.2, cy - 1.2, (cx + m * 6., cy - 6.), "Wave", KROON), g.mens(0, cx + m * 5.6, cy + .8, (cx, cy), "Photo"), g.mens(1, cx - m * 3.2, cy - 6.4, (cx, cy), "Point")
    g.bek("Petals", cx, cy - 2.9, KROON + 4.0, (0., -1., .3)), g.bek("Bubbles", cx - m * 4.8, cy + .6, RUG + 1.2, (-m * .6, 0., .8))
    g.speel("Gong", cx + m * 3.9, cy - 5.4, .05, 0., 1., 2)
    return g.klaar()


# ------------------------------------------------------------------ what the game puts there itself
def kop():
    """The head: it turns on the top of the neck, looking along -y."""
    p = Part()
    giraffekop(p, (0, 0, 0), vlekken(2101, 1.32, .72), "#e8452e", 1.18)
    return p


def hekstuk():
    """Fifteen degrees of the railing on the back; the game leaves it out where a cable comes in."""
    p, b = Part(), 5.45 * math.sin(math.radians(7.5))
    for h, w in ((1.0, .055), (.55, .035)):
        p.pipe([(-b, 0, h), (0, .045, h), (b, 0, h)], w, "gloss", GEEL, 8)
    for x in (-b, -b / 3, b / 3, b):
        p.cyl((x, .03 if abs(x) < b else 0, 0), (x, .03 if abs(x) < b else 0, 1.0), .035, "gloss", WIT, 7)
    p.ball((-b, 0, 1.08), .085, "gloss", ROOD, 9, 6)
    return p


def poort():
    """Where a cable comes in: an arch with a bell, and behind it a heap of cushions. The rider comes from +y."""
    p = Part()
    for e in (-1, 1):
        p.box(e * 2.05 - .10, e * 2.05 + .10, -.10, .10, 0, 2.55, "gloss", WIT, .03), p.ball((e * 2.05, 0, 3.02), .17, "gloss", GEEL, 14, 9)
        for z in (.35, 1.0, 1.65, 2.25):
            p.box(e * 2.05 - .108, e * 2.05 + .108, -.108, .108, z - .14, z + .14, "gloss", ROOD, .03)
    p.box(-2.4, 2.4, -.13, .13, 2.55, 2.85, "gloss", GEEL, .05)
    for e in (-1, 1):                                      # the ends of the two cables
        p.lathe([(.18, -.10), (.21, 0), (.18, .10)], "gloss", (ROOD, BLAUW)[e > 0], 16, (e * 1.15, .16, 2.30), 50), p.cyl((e * 1.15, .1, 2.30), (e * 1.15, 0, 2.6), .04, "gloss", "#5a626b", 7)
    p.lathe([(0, 0), (.30, .0), (.26, .10), (.17, .22), (.14, .36), (0, .42)], "gloss", "#ffc52e", 24, (0, 0, 2.88), 50), p.ball((0, 0, 2.86), .08, "gloss", "#8a4a1e", 10, 7)
    kl = ("#4db3ff", "#ff8fc0", "#ffd23f", "#7ed957", "#ff8a3a", "#b79cff")
    i = 0
    for z, rij in ((.32, (-1.35, -.45, .45, 1.35)), (.84, (-.9, 0., .9)), (1.30, (-.45, .45))):
        for x in rij:
            b = Part()
            ell(b, (0, 0, 0), (.54, .34, .34), kl[i % 6], "fabric", 26, 16)
            b.ball((0, .33, 0), .05, "gloss", WIT, 8, 6)
            p.put(b, [(x, -.42 - z * .10, z)], .06 * (-1) ** i)
            i += 1
    return p


def mat():
    """Two soft rolls on the edge where a cable comes in: too high to step over, low enough to fly over."""
    p = Part()
    for z, k in ((.17, 0), (.50, 3)):
        kl = ("#ff5a4a", "#fff4d8")
        X = np.linspace(-1.5, 1.5, 8)
        for i, (x0, x1) in enumerate(zip(X, X[1:])):
            p.cyl((float(x0), 0, z), (float(x1), 0, z), .175, "fabric", kl[(i + k) % 2], 18)
    for e in (-1, 1):
        p.ball((e * 1.5, 0, .17), .19, "gloss", GEEL, 14, 9), p.ball((e * 1.5, 0, .50), .19, "gloss", GEEL, 14, 9)
    return p


def rol():
    """What he hangs on: two wheels on the cable, a toucan on top, and a bar with grips. The origin is where his feet are; the cable is 2.05 higher."""
    p = Part()
    K = 2.05
    for y in (-.20, .20):
        p.lathe([(.05, -.05), (.13, -.05), (.13, -.03), (.095, 0), (.13, .03), (.13, .05), (.05, .05)], "gloss", "#5a626b", 20, (0, 0, 0), 50) if False else None
        q = Part()
        q.lathe([(0, -.05), (.13, -.05), (.10, 0), (.13, .05), (0, .05)], "gloss", GEEL, 20, (0, 0, 0), 50)
        p.put(q, [(0, y, K + .10)], R=np.array([[0, 0, 1.], [0, 1., 0], [-1., 0, 0]]))
    for x in (-.075, .075):
        p.box(x - .012, x + .012, -.30, .30, K - .10, K + .16, "gloss", ROOD, .02)
    p.cyl((0, 0, K - .06), (0, 0, K - .30), .03, "gloss", "#5a626b", 8), p.cyl((-.34, 0, K - .32), (.34, 0, K - .32), .032, "gloss", "#5a626b", 10)
    for e in (-1, 1):
        p.cyl((e * .16, 0, K - .32), (e * .34, 0, K - .32), .045, "rubber", ROOD, 10)
    # the toucan
    z = K + .42
    ell(p, (0, .02, z), (.15, .20, .19), "#22262c", "gloss", 20, 13), ell(p, (0, -.07, z + .02), (.12, .14, .14), "#fff4d8", "gloss", 16, 10), ell(p, (0, -.12, z + .22), (.13, .14, .13), "#22262c", "gloss", 18, 12)
    p.sweep(np.array([(0, -.22, z + .24), (0, -.36, z + .25), (0, -.50, z + .20), (0, -.58, z + .12)]), np.array([(.055 * math.cos(a), .075 * math.sin(a)) for a in np.arange(12) / 12 * 2 * PI]), "gloss", ORANJE, up=(0, 0, 1), scale=[1, .95, .65, .15])
    for e in (-1, 1):
        ell(p, (e * .085, -.17, z + .26), (.045, .05, .05), "#ffffff", "gloss", 12, 8), p.ball((e * .115, -.195, z + .265), .022, "gloss", "#14161c", 8, 6)
        q = Part()
        ell(q, (e * .20, 0, 0), (.24, .13, .03), "#22262c", "gloss", 18, 8), ell(q, (e * .30, .02, .0), (.14, .09, .034), "#3a8ae0", "gloss", 14, 8)
        p.put(q, [(e * .10, .04, z + .06)], R=np.array([[math.cos(e * .35), 0, math.sin(e * .35)], [0, 1, 0], [-math.sin(e * .35), 0, math.cos(e * .35)]]))
    ell(p, (0, .26, z - .06), (.07, .14, .03), "#e8452e", "gloss", 12, 7)
    return p


def lampion():
    """A paper lantern that hangs on the middle cable."""
    p = Part()
    p.cyl((0, 0, 0), (0, 0, -.22), .012, "gloss", "#5a4a3a", 5), p.lathe([(.10, -.20), (.10, -.24)][::-1], "gloss", "#5a4a3a", 14, (0, 0, 0), 50)
    T = np.linspace(.30, PI - .30, 13)
    p.lathe([(.34 * math.sin(t), -.52 + .30 * math.cos(t)) for t in T][::-1], "lamp", rgb("#ffd08a", .75), 24, (0, 0, 0), 50)
    for t in T[1:-1:2]:
        p.pipe([(.345 * math.sin(t) * math.cos(a), .345 * math.sin(t) * math.sin(a), -.52 + .30 * math.cos(t)) for a in np.arange(20) / 20 * 2 * PI], .008, "gloss", "#c9702a", 4, loop=True)
    p.lathe([(.10, -.80), (.10, -.84)][::-1], "gloss", "#5a4a3a", 14, (0, 0, 0), 50), p.cyl((0, 0, -.83), (0, 0, -1.05), .02, "fabric", ROOD, 6)
    return p


def beer():
    """A bear that goes along the cable by himself, holding on with both paws; the same origin as rol()."""
    p = Part()
    b, l = "#b9773a", "#f0cf9a"
    ell(p, (0, 0, .78), (.27, .23, .34), b, "fabric", 26, 17), ell(p, (0, -.10, .76), (.19, .16, .25), l, "fabric", 20, 13), ell(p, (0, -.02, 1.27), (.25, .23, .22), b, "fabric", 26, 17)
    ell(p, (0, -.21, 1.21), (.11, .09, .085), l, "fabric", 16, 10), ell(p, (0, -.295, 1.24), (.038, .03, .028), "#2a1a12", "gloss", 10, 7)
    for e in (-1, 1):
        ell(p, (e * .19, .01, 1.45), (.085, .05, .085), b, "fabric", 14, 9), p.ball((e * .085, -.225, 1.32), .026, "gloss", "#14161c", 8, 6)
        p.pipe(curve([(e * .22, 0, .98), (e * .33, -.02, 1.28), (e * .25, 0, 1.70)], 10), .075, "fabric", b, 10), ell(p, (e * .25, 0, 1.74), (.085, .085, .085), l, "fabric", 12, 8)
        p.pipe(curve([(e * .13, 0, .52), (e * .16, -.14, .34), (e * .17, -.30, .30)], 10), .09, "fabric", b, 10), ell(p, (e * .17, -.36, .32), (.09, .06, .11), l, "fabric", 12, 8)
    p.lathe([(.20, 1.03), (.25, 1.08), (.22, 1.13)], "fabric", ROOD, 24, (0, 0, 0), 50)
    return p


def lijst():
    return [("KabelKop", lambda: [("KabelKop", kop())]), ("HofGiraf3", lambda: giraf("HofGiraf3", 1, "#e8452e", "#8fb54a", 2101)), ("HofGiraf4", lambda: giraf("HofGiraf4", -1, "#2f8fd8", "#8fb54a", 2102)),
            ("KabelHek", lambda: [("KabelHek", hekstuk())]), ("KabelPoort", lambda: [("KabelPoort", poort())]), ("KabelMat", lambda: [("KabelMat", mat())]), ("KabelRol", lambda: [("KabelRol", rol())]), ("KabelLampion", lambda: [("KabelLampion", lampion())]), ("KabelBeer", lambda: [("KabelBeer", beer())])]
