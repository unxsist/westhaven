"""The play gardens between the streets of the cities: a dragon to walk over, a whale to walk into, a maze, the table of a giant,
a pirate ship, an octopus, an elephant, a train of blocks. Each lies on a round terrace of its own (on a slope with a low wall under
it and steps at four sides); the toys of the hamlets stand in them (IslandHof.cpp). y = 0 is the edge towards the street."""
from bouw import *
from kit import vertex_normals
from oever import goot, glij
from verre import planken, paal, touwleuning, lampion, zitkussen
from villa import bank, schaap, boom
from berg2 import telescoop
from verre3 import vlinder, reuzenbloem

WIT, ROOD, GEEL, BLAUW, GROEN, ORANJE, ROZE = "#fff8ea", "#e8362f", "#ffc52e", "#2f7fd0", "#3fae5a", "#ff7a2e", "#ff7fae"
VOETDIEP = 2.6


# ------------------------------------------------------------------ what they share
def rand_(R, golf=.02, seed=0., n=72):
    """The outline of a garden: nearly a circle round (0, -R), counter-clockwise."""
    a = np.arange(n) / n * 2 * PI
    r = R * (1 + golf * np.sin(3 * a + seed) + golf * .8 * np.sin(5 * a + 2.1 * seed))
    return np.column_stack([r * np.cos(a), -R + r * np.sin(a)])


def stroken(g, o, top, low=0., breed=.8):
    """An outline as boxes that carry him: strips along x."""
    y0, y1 = o[:, 1].min(), o[:, 1].max()
    n = max(2, int(round((y1 - y0) / breed)))
    def snij(y):
        x = [o[i - 1][0] + (y - o[i - 1][1]) / (o[i][1] - o[i - 1][1]) * (o[i][0] - o[i - 1][0]) for i in range(len(o)) if (o[i - 1][1] <= y) != (o[i][1] <= y)]
        return (min(x), max(x)) if x else None
    for k in range(n):
        a, b = y0 + (y1 - y0) * k / n, y0 + (y1 - y0) * (k + 1) / n
        P = [q for q in (snij(a + .02), snij((a + b) / 2), snij(b - .02)) if q]
        x0, x1 = sum(q[0] for q in P) / len(P), sum(q[1] for q in P) / len(P)
        g.doos(float(x0), float(x1), float(a), float(b), top, low, True)


def perk(naam, R, seed, veld="#7ab648", mat="turf", steen="#cfc6b4", bloemen=("#ffffff", "#ffd23f", "#ff8fc0"), poorten=(0., PI / 2, PI, -PI / 2), diep=None, voet=VOETDIEP):
    """The terrace: grass or rubber, a low kerb with flowers on it, a wall of stone under it, four openings."""
    g = Gebouw(naam, 2 * R, diep or 2 * R, seed)
    g.voet, g.grond = None, []
    p, rng = g.p, g.rng
    o = rand_(R, .018, seed)
    p.plate(o, (), .05, .04, mat, veld)
    p.wall(o, -voet, .03, "blok", tone(steen, .92))
    a = np.arctan2(o[:, 1] + R, o[:, 0])
    vrij = lambda t, b=1.75: all(abs((t - (PI / 2 - q) + PI) % (2 * PI) - PI) * R > b for q in poorten)
    rij = []
    for k in range(len(o) + 1):                             # the kerb, open where he comes in
        i = k % len(o)
        if vrij(a[i]) and k < len(o):
            rij.append(o[i])
        elif rij:
            if len(rij) > 1:
                p.sweep(np.array([(x, y, .05) for x, y in rij]), np.array([(-.17, -.10), (.17, -.10), (.17, .16), (.12, .21), (-.12, .21), (-.17, .16)]), "stone", steen, up=(0, 0, 1))
                for x, y in rij[1:-1:2]:
                    q = np.array([x, y + R]) * (1 - .55 / R) + [0, -R]
                    groen(p, (q[0] - .55, q[1] - .55, .05), (q[0] + .55, q[1] + .55, .38), 26, rng, .15)
                    bloesem(p, (q[0] - .55, q[1] - .55, .16), (q[0] + .55, q[1] + .55, .46), 9, rng, bloemen, 1.35)
            rij = []
    stroken(g, o, .05)
    g.deuren = [(float(R * math.sin(q)), float(-R + R * math.cos(q)), 3.2, float(-q)) for q in poorten]
    return g


def padje(p, pts, b, col, rng, z=.055, mat="stone", stap=.62):
    """Flagstones along a line."""
    l = punten([(x, y, 0.) for x, y in pts], stap)
    for k, (x, y, _) in enumerate(l):
        for e in np.arange(b) - (b - 1) / 2:
            i = min(k, len(l) - 2)
            t = unit(np.array(l[i + 1][:2]) - np.array(l[i][:2]))
            c = np.array([x, y]) + np.array([t[1], -t[0]]) * e * .60 + rng.uniform(-.04, .04, 2)
            ell(p, (c[0], c[1], z), (.27 + rng.uniform(-.03, .03), .27 + rng.uniform(-.03, .03), .028), tone(col, rng.uniform(.88, 1.1)), mat, 12, 4, R=rotz(rng.uniform(0, 3)))


def lantaarn(g, x, y, z=.05, h=3.0, col="#2f7f6a", licht="#ffd9a0", kracht=260.):
    p = g.p
    p.lathe([(.17, 0), (.17, .10), (.09, .18), (.055, .30), (.05, h - .35), (.10, h - .28), (.05, h - .2)], "gloss", col, 12, (x, y, z))
    p.ball((x, y, z + h), .24, "glow", rgb(licht, .35), 14, 9)
    p.lathe([(.27, 0), (.20, .10), (.05, .19), (0, .24)], "gloss", col, 14, (x, y, z + h + .12))
    g.doos(x - .15, x + .15, y - .15, y + .15, z + h)
    g.lamp(x, y, z + h - .1, kracht, licht)


def netto(pts, n):
    """n points of a smooth line through pts, evenly spread; also for more than three columns."""
    q = np.asarray(pts, float)
    l = np.array(buig([tuple(v[:3]) for v in q], n)) if q.shape[1] == 3 else None
    return l


def lijf(p, pts, r, col, mat="gloss", seg=22, n=60, buik=None, plat=1., ringen=None, kap=True):
    """A body: a tube through pts whose thickness r (a list as long as pts, or longer) changes along it. buik: the colour below.
    Returns the line, the radii and the frames (right, up)."""
    q = np.asarray(pts, float)
    l = np.array(buig([tuple(v) for v in q], n))
    s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(l, axis=0), axis=1))])
    r = np.asarray(r, float)
    R_ = np.interp(s / s[-1], np.linspace(0, 1, len(r)), r)
    t = unit(np.gradient(l, axis=0))
    zij = unit(np.cross(t, np.array([0, 0, 1.])))
    op = np.cross(zij, t)
    a = np.arange(seg) / seg * 2 * PI
    G = l[:, None] + zij[:, None] * (np.cos(a)[None, :, None] * R_[:, None, None]) + op[:, None] * (np.sin(a)[None, :, None] * R_[:, None, None] * plat)
    C = np.zeros((len(l) - 1, seg, 4))
    for i in range(len(l) - 1):
        for j in range(seg):
            c = col if not callable(col) else col(i / (len(l) - 1), a[j])
            C[i, j] = rgb(buik) if buik and math.sin(a[j] + PI / seg) < -.55 else c if isinstance(c, np.ndarray) else rgb(c)
    p.sheet(G, mat, C, None, True, False, True)
    if kap:
        for e in (0, -1):
            if R_[e] > .03:
                ell(p, tuple(l[e]), (R_[e],) * 3, col if not callable(col) else col(0. if e == 0 else 1., PI / 2), mat, seg, 10)
    return l, R_, zij, op


def huid(p, G, mat, col, masker, flip=False):
    """A sheet with holes: only the cells that masker(i, j) wants. The normals run on over the holes."""
    G = np.asarray(G, float)
    a, b = G.shape[:2]
    T, C = [], []
    for i in range(a - 1):
        for j in range(b - 1):
            if masker(i, j):
                q = (i * b + j, (i + 1) * b + j, (i + 1) * b + j + 1, i * b + j + 1)
                T += [(q[0], q[1], q[2]), (q[0], q[2], q[3])]
                c = col(i, j) if callable(col) else col
                C += [c if isinstance(c, np.ndarray) else rgb(c)] * 2
    T = np.array(T)
    if flip:
        T = T[:, ::-1]
    V = G.reshape(-1, 3)
    goed = np.linalg.norm(np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]), axis=1) > 1e-9
    T, C = T[goed], np.array(C)[goed]
    p.add(mat, V, T, vertex_normals(V, T)[T], None, C)


def oog(p, x, y, z, r, yaw=0., kijk=(0., 0.), iris="#2f64b0", wit="#ffffff", R=None, diep=1.):
    """An eye that looks along +y (turned by yaw)."""
    q = Part()
    ell(q, (0, 0, 0), (r, r * .8, r), wit, "gloss", 20, 13)
    kx, kz = kijk[0] * r, kijk[1] * r
    ell(q, (kx, r * .52, kz), (r * .55, r * .36, r * .55), iris, "gloss", 16, 10)
    ell(q, (kx, r * .74, kz), (r * .32, r * .20, r * .34), "#14161c", "gloss", 14, 9)
    q.ball((kx + r * .17, r * .92, kz + r * .20), r * .11, "glowpaint", rgb("#ffffff", .12), 8, 6)
    p.put(q, [(x, y, z)], yaw, np.array([[1., diep, 1.]])) if R is None else p.put(q, [(x, y, z)], R=R)


def treetjes(g, pts, n, breed, col=("#ffc52e", "#ff9a3f"), dik=.10, mat="gloss", dicht=True, stap=None, diepte=None):
    """Steps along a line of points that goes up: slabs square to the line, and boxes square to the model that carry him."""
    p = g.p
    l = np.array(buig([tuple(v) for v in pts], 80)) if len(pts) > 2 else np.linspace(pts[0], pts[1], 80)
    s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(l[:, :2], axis=0), axis=1))])
    uit = []
    for k in range(n):
        u = (k + .5) / n * s[-1]
        c = np.array([np.interp(u, s, l[:, j]) for j in range(2)])
        d = unit(np.array([np.interp(u + .05, s, l[:, j]) - np.interp(u - .05, s, l[:, j]) for j in range(2)]))
        z = l[0][2] + (l[-1][2] - l[0][2]) * (k + 1) / n
        half = (diepte or s[-1] / n) / 2 + .03
        yaw = math.atan2(d[1], d[0]) - PI / 2
        q = Part()
        q.box(-breed / 2, breed / 2, -half, half, -dik, 0, mat, col[k % len(col)], .03)
        if dicht:
            q.box(-breed / 2 + .06, breed / 2 - .06, -half + .02, half - .02, -max(dik + .02, min(1.2, z - .02)), -dik + .01, mat, tone(col[k % len(col)], .72), .02)
        p.put(q, [(c[0], c[1], z)], yaw)
        # the box: as large as fits in the turned slab, a little more along it
        ca, sa = abs(math.cos(yaw)), abs(math.sin(yaw))
        hx, hy = max(half * 1.1, (breed / 2 * ca + half * sa) * (.80 if min(ca, sa) > .2 else 1.)), max(half * 1.1, (breed / 2 * sa + half * ca) * (.80 if min(ca, sa) > .2 else 1.))
        g.doos(float(c[0] - hx), float(c[0] + hx), float(c[1] - hy), float(c[1] + hy), float(z), float(max(.02, z - .32)), True)
        uit.append((c[0], c[1], z, yaw))
    return uit


def hekje(g, pts, z, h=.85, col=WIT, rail=ROOD, stap=.9, touw_=False, doos=True):
    """A railing along points; every piece gets a box."""
    p = g.p
    pts = np.asarray(pts, float)
    p.pipe([(x, y, z + h) for x, y in pts], .05, "gloss", rail, 8), p.pipe([(x, y, z + h * .52) for x, y in pts], .032, "gloss", rail, 6)
    for a, b in zip(pts[:-1], pts[1:]):
        L = np.linalg.norm(b - a)
        for t in np.arange(0, 1 - 1e-6, 1 / max(1, round(L / stap))):
            q = a + (b - a) * t
            p.cyl((*q, z - .02), (*q, z + h), .045, "gloss", col, 8)
        m = max(1, int(math.ceil(min(abs(b - a)) / .35)))      # a slanting piece in several boxes
        for k in range(m if doos else 0):
            u, v = a + (b - a) * k / m, a + (b - a) * (k + 1) / m
            g.doos(float(min(u[0], v[0]) - .06), float(max(u[0], v[0]) + .06), float(min(u[1], v[1]) - .06), float(max(u[1], v[1]) + .06), z + h, z - .05)
    p.cyl((*pts[-1], z - .02), (*pts[-1], z + h), .045, "gloss", col, 8)
    for x, y in pts:
        p.ball((x, y, z + h + .04), .075, "gloss", rail, 10, 7)


def ster(p, x, y, z, r, c, dik=.05, yaw=0.):
    a = np.arange(10) * PI / 5 + PI / 2 + yaw
    p.plate(np.column_stack([x + np.where(np.arange(10) % 2, .46, 1.) * r * np.cos(a), y + np.where(np.arange(10) % 2, .46, 1.) * r * np.sin(a)]), (), z, dik, "gloss", c)


# ------------------------------------------------------------------ 1: the dragon that lies asleep in a ring
def drakenei(p, x, y, z, r, c, stip, yaw=0.):
    p.lathe([(0, 0), (.42 * r, .05 * r), (.80 * r, .42 * r), (.92 * r, .95 * r), (.80 * r, 1.55 * r), (.48 * r, 2.12 * r), (.18 * r, 2.40 * r), (0, 2.44 * r)], "gloss", c, 22, (x, y, z))
    for k in range(9):
        a, h = yaw + k * 2.4, .45 + .19 * k
        q = np.interp(h, [.05, .42, .95, 1.55, 2.12], [.42, .80, .92, .80, .48])
        ell(p, (x + q * r * math.cos(a), y + q * r * math.sin(a), z + h * r), (.13 * r,) * 3, stip, "gloss", 9, 6)


def draakje(p, x, y, z, yaw, s=1., gr="#ffb03a", buik="#fff0c0"):
    """A baby dragon that looks out of its egg."""
    q = Part()
    ell(q, (0, 0, .30), (.30, .27, .36), gr, "gloss", 16, 10), ell(q, (0, .12, .28), (.20, .18, .28), buik, "gloss", 14, 9)
    ell(q, (0, .06, .82), (.27, .27, .24), gr, "gloss", 18, 12), ell(q, (0, .28, .76), (.18, .16, .13), gr, "gloss", 14, 9)
    for e in (-1, 1):
        oog(q, e * .13, .22, .92, .085), q.ball((e * .06, .43, .80), .022, "gloss", "#7a3a14", 7, 5)
        q.cyl((e * .14, -.05, 1.00), (e * .22, -.14, 1.20), .045, "gloss", WIT, 8, .008)
        ell(q, (e * .30, .14, .42), (.07, .13, .07), gr, "gloss", 10, 7)
        P = np.array([[(e * .22, -.12, .48), (e * .22, -.12, .48)], [(e * .52, -.24, .82), (e * .46, -.20, .50)], [(e * .72, -.28, .72), (e * .58, -.24, .46)]])
        q.sheet(P, "fabric", "#ff7a2e", None, two=True)
    for k in range(3):
        q.cyl((0, -.12 - .07 * k, 1.02 - .12 * k), (0, -.24 - .06 * k, 1.14 - .12 * k), .05, "gloss", "#ff7a2e", 6, .008)
    p.put(q, [(x, y, z)], yaw, s)


def vleugel(p, wortel, uit, op, naar, col="#ff8a3a", bot="#1f7f48", s=1.):
    """A dragon's wing: from its root an arm goes up, four fingers spread, cloth between them. uit: outwards, naar: where the fingers point (2D unit vectors)."""
    w = np.asarray(wortel, float)
    U, N, Z = np.array([*uit, 0.]), np.array([*naar, 0.]), np.array([0, 0, 1.])
    elleb = w + (U * .75 + Z * 1.55 * op) * s
    pols = w + (U * 1.35 + Z * 3.0 * op - N * .5) * s
    toppen = [pols + (U * a + N * b + Z * c) * s for a, b, c in ((1.15, 1.2, 1.5), (1.45, 2.4, .30), (1.15, 2.95, -1.05), (.45, 2.6, -2.15))]
    p.pipe(curve([tuple(w), tuple(elleb), tuple(pols)], 12), .13 * s, "gloss", bot, 10)
    ell(p, tuple(pols), (.19 * s,) * 3, bot, "gloss", 12, 8), p.cyl(tuple(pols), tuple(pols + (Z * .62 - N * .25) * s), .09 * s, "gloss", WIT, 8, .01)
    banen = []
    for t in toppen:
        m = (pols + t) / 2 + (Z * .30 + U * .12) * s
        l = np.array(buig([tuple(pols), tuple(m), tuple(t)], 14))
        p.pipe([tuple(v) for v in l], .055 * s, "gloss", bot, 8), p.ball(tuple(t), .075 * s, "gloss", WIT, 8, 6)
        banen.append(l)
    laatste = np.array(buig([tuple(pols), tuple((pols + w) / 2 + N * .5 * s), tuple(w + N * .9 * s - Z * .1)], 14))
    banen.append(laatste)
    for i, (a, b) in enumerate(zip(banen[:-1], banen[1:])):          # the cloth hangs a little between the fingers and is scooped at its edge
        G = []
        for v in np.linspace(0, 1, 9):
            holt = 1 - .20 * math.sin(PI * v)
            ks = np.linspace(0, 13 * holt, 14)
            rij = np.array([[np.interp(k, np.arange(14), (a * (1 - v) + b * v)[:, j]) for j in range(3)] for k in ks])
            rij += np.outer(np.linspace(0, 1, 14) * math.sin(PI * v) * .16 * s, -U)
            G.append(rij)
        p.sheet(np.array(G), "fabric", tone(col, 1.08 - .07 * i), None, two=True)


def hofdraak():
    from verre3 import drakenkop
    R = 11.2
    g = perk("HofDraak", R, 1501, "#74b244", steen="#c9bfae", bloemen=("#ff7a2e", "#ffd23f", "#ffffff"))
    p, rng = g.p, g.rng
    M, Rs = np.array([0., -R]), 7.35
    op_ = lambda t, r=Rs: M + r * np.array([math.cos(t), math.sin(t)])
    A = np.radians(np.linspace(58, -190, 26))
    # how thick it is, from the tip of its tail to its shoulders
    dik = lambda u: float(np.interp(u, [0, .12, .30, .50, .72, .88, 1.], [.13, .26, .52, .92, 1.34, 1.50, 1.48]))
    U = np.linspace(0, 1, len(A))
    pts = [(*op_(a), dik(u) * .98 - .02) for a, u in zip(A, U)]
    schub = lambda i, a: "#2f9f5a" if math.sin(a) > .35 else "#3fae66"
    l, r, zij, _ = lijf(p, pts, [dik(u) for u in np.linspace(0, 1, 40)], schub, n=96, seg=26, buik="#ffd76a")
    s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(l, axis=0), axis=1))])
    L = s[-1]
    # the tip of its tail: a heart that sticks up
    e0 = np.array(l[0])
    p.pipe(curve([tuple(e0), tuple(e0 + [.45, .55, .25]), tuple(e0 + [.55, .95, .95]), tuple(e0 + [.35, 1.0, 1.55])], 14), .12, "gloss", "#2f9f5a", 10)
    q = Part()
    hart = np.array([(0, 0), (.42, .40), (.46, .72), (.26, .88), (0, .70), (-.26, .88), (-.46, .72), (-.42, .40)])
    q.plate(hart, (), .06, .12, "gloss", ORANJE)
    p.put(q, [tuple(e0 + [.33, 1.06, 1.5])], R=rotz(.35) @ rotx(PI / 2))
    # the way over its back: plates of horn, one step at a time
    n = 41
    for k in range(n):
        u = (k + .5) / n
        i = min(len(l) - 2, int(np.searchsorted(s, u * L)))
        c = np.array([np.interp(u * L, s, l[:, j]) for j in range(3)])
        d = unit(np.array([np.interp(u * L + .2, s, l[:, j]) - np.interp(u * L - .2, s, l[:, j]) for j in range(3)]))
        z = float(2 * np.interp(u * L, s, r) * .985 + .05)
        yaw = math.atan2(d[1], d[0]) - PI / 2
        b, h = float(np.interp(u, [0, .15, .4, 1], [.75, .95, 1.25, 1.45])), L / n / 2 + .015
        q = Part()
        q.box(-b / 2, b / 2, -h, h, -.26, 0, "gloss", ("#ffcf4a", "#ffb03a")[k % 2], .045)
        p.put(q, [(c[0], c[1], z)], yaw)
        ca, sa = abs(math.cos(yaw)), abs(math.sin(yaw))
        f = .82 if min(ca, sa) > .25 else 1.
        hx, hy = (b / 2 * ca + h * sa) * f + .05, (b / 2 * sa + h * ca) * f + .05
        g.doos(float(c[0] - hx), float(c[0] + hx), float(c[1] - hy), float(c[1] + hy), z, 0., True)
        w = r[i] * .86 / math.sqrt(2) * (1.18 if min(ca, sa) > .25 else 1.3)
        if z > .5:
            g.doos(float(c[0] - w), float(c[0] + w), float(c[1] - w), float(c[1] + w), z - .28, 0., True)
        for e in (-1, 1):                                  # spikes at both sides, large and small by turns
            v = c + zij[i] * e * (b / 2 + .04)
            m = (.50 if k % 2 else .34) * float(np.interp(u, [0, .3, 1], [.5, .9, 1.25]))
            zz = float(c[2] + math.sqrt(max(.0, r[i] ** 2 - min(r[i] * .97, b / 2 + .04) ** 2)))
            p.cyl((v[0], v[1], zz - .10), tuple(v + zij[i] * e * .10 * m + [0, 0, zz - v[2] + m]), .17 * (.5 + m * .6), "gloss", (ORANJE, ROOD)[k % 2], 7, .015)
    for v in np.arange(L * .30, L * .97, .8):             # a pattern of round scales on its sides
        i = int(np.searchsorted(s, v))
        for e in (-1, 1):
            for a in (.25, -.12):
                a_ = a + .12 * (int(v / .8) % 2)
                c = l[i] + zij[i] * e * r[i] * math.cos(a_) * .985 + [0, 0, r[i] * math.sin(a_) * .985]
                ell(p, tuple(c), (.17, .17, .17), ("#57c47c", "#8fdc8a")[int(v / .8) % 2], "gloss", 10, 6)
    # four paws under it, and the wings: he walks between them
    for a, e in ((-52, 1), (-52, -1), (-158, 1), (-158, -1)):
        i = int(np.argmin(np.linalg.norm(l[:, :2] - op_(math.radians(a)), axis=1)))
        c = l[i] + zij[i] * e * (r[i] + .22)
        ell(p, (c[0], c[1], .55), (.62, .62, .72), "#2f9f5a", "gloss", 18, 11), ell(p, tuple(c + zij[i] * e * .45 + [0, 0, .20 - c[2]]), (.55, .55, .24), "#2f9f5a", "gloss", 16, 9)
        for j in (-1, 0, 1):
            t = unit(l[i + 1] - l[i])
            f = c + zij[i] * e * .95 + t * j * .30
            p.cyl((f[0], f[1], .16), tuple(np.array([f[0], f[1], .10]) + zij[i] * e * .30), .10, "gloss", WIT, 8, .015)
    i = int(np.argmin(np.linalg.norm(l[:, :2] - op_(math.radians(-128)), axis=1)))
    t = unit(l[i + 1] - l[i])
    for e in (-1, 1):
        w = l[i] + zij[i] * e * (r[i] * .78) + [0, 0, r[i] * .55]
        vleugel(p, w, (zij[i] * e)[:2], 1., -t[:2], s=1.0)
    # the saddle at the end of its back, and the slide through its neck: out over its tongue, towards the street
    e1 = l[-1]
    zs = float(2 * r[-1] * .985 + .05)
    hekje(g, [(e1[0] - .92, e1[1] - 1.2), (e1[0] - .92, e1[1] + .95)], zs, .8, WIT, ROOD, .7)
    g.doos(float(e1[0] - 1.05), float(e1[0] + 1.05), float(e1[1] + .1), float(e1[1] + 1.35), zs - .5, 0., True), g.doos(float(e1[0] - .2), float(e1[0] + 1.5), float(e1[1] + .8), float(e1[1] + 2.0), zs - .9, 0., True)
    q0 = np.array([e1[0], e1[1] - .05, zs + .02])
    P = [tuple(q0), (e1[0] + .20, e1[1] + 1.1, zs - .10), (-5.7, -8.0, zs - .42), (-3.9, -7.9, zs - .85), (-2.7, -9.4, zs - 1.22), (-2.5, -11.6, zs - 1.55), (-1.2, -13.3, zs - 1.86), (.7, -13.3, zs - 2.12), (1.75, -11.8, zs - 2.33), (1.8, -9.9, .52), (1.75, -8.2, .36), (1.72, -7.2, .34)]
    b_ = np.array(buig(P, 150))
    goot(p, b_, .60, "#2f9f5a", "#ffcf3a")
    glij(g, b_, 34)
    hals = b_[8:-10:6] - [0, 0, .42]
    hals[:, 2] = np.maximum(hals[:, 2], .20)
    lijf(p, hals, np.interp(np.linspace(0, 1, 20), [0, .15, 1], [1.05, .86, .66]), schub, n=70, seg=20, buik="#ffd76a", plat=.92)
    ts = unit(np.gradient(b_, axis=0))
    zz = unit(np.column_stack([-ts[:, 1], ts[:, 0], np.zeros(len(ts))]))
    ss = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(b_, axis=0), axis=1))])
    for v in np.arange(1.6, ss[-1] - 2.6, .62):
        k = int(np.searchsorted(ss, v))
        for e in (-1, 1):
            a, m = b_[k] + zz[k] * e * .72 + [0, 0, .56], .34 if int(v / .62) % 2 else .22
            p.cyl(tuple(a), tuple(a + zz[k] * e * m * .6 + [0, 0, m]), .13, "gloss", (ORANJE, GEEL)[int(v / .62) % 2], 6, .01)
        if b_[k][2] > .8:                                  # what is under the neck stops him
            g.doos(float(b_[k][0] - .5), float(b_[k][0] + .5), float(b_[k][1] - .5), float(b_[k][1] + .5), float(b_[k][2] - .25))
    kop = b_[-1] - unit(ts[-1]) * 1.05
    drakenkop(p, (float(kop[0]), float(kop[1]), .04), math.atan2(ts[-1][1], ts[-1][0]) - PI / 2, 1.0)
    for e in (-1, 1):
        g.doos(float(kop[0] + e * 1.02 - .3), float(kop[0] + e * 1.02 + .3), float(kop[1] - 2.0), float(kop[1] + .6), 2.2)
    # the nest: branches, three eggs, one of them just open
    nx, ny = 4.1, -14.2
    for k in range(46):
        a = k * .62
        r_ = 1.45 + .22 * math.sin(k * 1.7)
        a2 = a + rng.uniform(.5, .9)
        p.pipe(curve([(nx + r_ * math.cos(a), ny + r_ * math.sin(a), .10 + .035 * (k % 11)), (nx + (r_ + .12) * math.cos((a + a2) / 2), ny + (r_ + .12) * math.sin((a + a2) / 2), .16 + .035 * (k % 11)), (nx + r_ * math.cos(a2), ny + r_ * math.sin(a2), .10 + .035 * ((k + 3) % 11))], 5), rng.uniform(.035, .06), "bark", tone("#8a6442", rng.uniform(.8, 1.2)), 6)
    ell(p, (nx, ny, .08), (1.4, 1.4, .14), "#e8cf8a", "riet", 24, 6)
    drakenei(p, nx - .62, ny + .20, .14, .56, "#ffd76a", ORANJE, .3), drakenei(p, nx + .22, ny - .70, .14, .60, "#8fd8f0", "#ffffff", 1.2)
    eo = (nx + .66, ny + .42, .14)
    tand = lambda f: np.array([(.62 * math.cos(a) * f, .62 * math.sin(a) * f, .62 + (.12 if k % 2 else -.02)) for k, a in enumerate(np.linspace(0, 2 * PI, 19))])
    G = np.array([[(.62 * w * math.cos(a), .62 * w * math.sin(a), h) for a in np.linspace(0, 2 * PI, 19)] for w, h in ((.05, .0), (.45, .03), (.85, .25), (.99, .48))] + [tand(1.)])
    p.sheet(G + np.array(eo), "gloss", "#ff9ad0", None, True, False, False, False, two=True)
    draakje(p, eo[0], eo[1], eo[2] + .06, .25, 1.05)
    for x, y, r_ in ((nx - .62, ny + .2, .5), (nx + .22, ny - .7, .52), (nx + .66, ny + .42, .55)):
        g.doos(x - r_, x + r_, y - r_, y + r_, 1.2)
    padje(p, [(0, -.9), (.8, -3.2), (1.6, -5.2)], 3, "#d9cdb8", rng), padje(p, [(3.2, -1.6), (4.3, -3.2)], 2, "#d9cdb8", rng), padje(p, [(10.2, -11), (9.6, -11)], 3, "#d9cdb8", rng)
    padje(p, [(3.6, -6.4), (4.4, -9.4), (4.3, -12.2)], 2, "#d9cdb8", rng)
    lantaarn(g, -3.4, -2.4), lantaarn(g, 4.6, -8.6, licht="#ffb070"), lantaarn(g, -4.0, -19.6), lantaarn(g, 9.9, -14.5)
    bank(p, -5.6, -3.4, .05, .5, "#ff7a2e"), g.doos(-6.3, -4.9, -3.9, -2.9, .5)
    g.lamp(float(kop[0]), float(kop[1]) + 1.3, 2.4, 200., "#ffd9a0"), g.lamp(float(e1[0]), float(e1[1]), zs + 2., 200., "#ffc890")
    g.top = (float(e1[0]), float(e1[1]) - .7, zs, 0.)
    g.mens(1, 2.3, -13.0, (4.1, -14.2), "Hop"), g.mens(0, -3.0, -3.0, (-7.2, -9.9), "Photo")
    g.bek("Smoke", *(kop + unit(ts[-1]) * 1.35)[:2], 1.25, (*unit(ts[-1])[:2], .55))
    return g.klaar()


# ------------------------------------------------------------------ 2: the whale he walks into
def hofwalvis():
    R = 11.4
    g = perk("HofWalvis", R, 1502, "#4fa8d8", "rubber", steen="#f0e6cc", bloemen=("#ffffff", "#8fe0ff", "#ffd23f"))
    p, rng = g.p, g.rng
    # waves on the ground
    for k in range(26):
        a, r_ = k * 2.4, 3.6 + 6.6 * math.sqrt((k + .5) / 26)
        x, y = r_ * math.cos(a), -R + r_ * math.sin(a)
        if abs(x) < 4.0 and -17.5 < y:
            continue
        l = [(x + .30 * j, y + .16 * math.sin(j * 1.57 + k), .062) for j in range(-3, 4)]
        p.pipe(curve(l, 18), .035, "rubber", WIT, 5)
    ys = [-3.3, -4.3, -6.5, -9.5, -12.6, -15.0, -17.2, -18.8]
    wb, ho = [2.55, 2.95, 3.35, 3.35, 2.9, 2.0, 1.10, .62], [3.70, 4.15, 4.62, 4.70, 4.35, 3.25, 2.05, 1.55]
    mx, lo = [0, 0, 0, 0, 0, -.35, -1.15, -2.0], [0, 0, 0, 0, 0, 0, .10, .55]
    Y = np.linspace(ys[0], ys[-1], 64)
    glad_ = lambda v: np.interp(Y, ys[::-1], v[::-1])
    def zacht(v):
        v = glad_(v)
        for _ in range(3):
            v[1:-1] = (v[:-2] + 2 * v[1:-1] + v[2:]) / 4
        return v
    W, H, X, Z0 = zacht(wb), zacht(ho), zacht(mx), zacht(lo)
    F = np.linspace(0, PI, 37)
    e_ = lambda v, k: np.sign(v) * np.abs(v) ** k
    def schil(d, i0, i1, dz=0.):
        G = []
        for i in range(i0, i1):
            voor = .95 * np.sin(F) * np.exp(-(Y[0] - Y[i]) / 1.1)              # its forehead sticks out over its mouth
            G.append(np.column_stack([X[i] + (W[i] - d) * e_(np.cos(F), .82), np.full(len(F), Y[i]) + voor, Z0[i] + (H[i] - Z0[i] - d) * e_(np.sin(F), .74) + dz]))
        return np.array(G)
    G = schil(0, 0, len(Y))
    ly0, ly1, hb = -10.60, -13.05, .78                    # the hatch in its back
    luik_ = lambda i, j: Y[i] < ly0 and Y[min(len(Y) - 1, i + 1)] > ly1 and abs(W[i] * math.cos((F[j] + F[j + 1]) / 2) ** 1) < hb + .15 and 9 < j < 27
    def kleur(i, j):
        z = (G[i, j, 2] + G[i, j + 1, 2]) / 2
        if z < .95 + .25 * math.sin(i * .12):
            return rgb("#f4f8ff") if j % 2 else rgb("#d3e4f2")
        return tone("#3f86c8", 1.0 + .10 * math.sin(i * .5 + j) * (1 if (i * 7 + j * 3) % 5 == 0 else 0) - .10 * (z > 3.6))
    huid(p, G, "gloss", kleur, lambda i, j: not luik_(i, j), flip=True)
    n_in = int(np.searchsorted(-Y, 14.1))
    Gi = schil(.24, 0, n_in)
    huid(p, Gi, "gloss", lambda i, j: rgb("#ff9aa8") if i % 6 else rgb("#ffb6bd"), lambda i, j: not luik_(i, j))
    rand__ = np.array([G[0], Gi[0]])
    p.sheet(rand__, "gloss", "#2f6aa8", None, True, two=True)
    p.pipe([tuple(v) for v in (G[0] + Gi[0]) / 2], .20, "gloss", "#2f6aa8", 10)          # its lips
    onder_ = [(x, Y[0] + .55 * (1 - (x / W[0]) ** 2) + .04, .07) for x in np.linspace(-W[0], W[0], 17)]
    p.pipe(onder_, .11, "gloss", "#2f6aa8", 8)
    for f in np.linspace(.55, PI - .55, 17):              # white baleen like a fringe in its mouth
        i = int(round(f / PI * 36))
        a = Gi[1, i]
        h = .42 + .30 * abs(math.cos(f)) + .10 * (i % 2)
        p.box(a[0] - .10, a[0] + .10, a[1] - .02, a[1] + .05, a[2] - h, a[2] + .10, "gloss", WIT, .03)
    # the end of its belly, ribs, and a tongue like a carpet
    p.plate(np.column_stack([Gi[-1][:, 0], Gi[-1][:, 2]]), (), 0, 0, "gloss", "#ff9aa8") if False else None
    mid = np.array([X[n_in - 1], Y[n_in - 1] - .05, 1.4])
    ring_ = Gi[-1]
    p.sheet(np.array([ring_, ring_ * .0 + mid]), "gloss", "#ff8796", None, True, two=True)
    for i in range(6, n_in - 2, 6):
        if ly1 - .2 < Y[i] < ly0 + .2:
            for h_ in (Gi[i][:14], Gi[i][-14:]):
                p.pipe([tuple(v * [1, 1, 1] + [-.07 * np.sign(v[0] - X[i]), 0, -.04]) for v in h_], .10, "gloss", "#fff0d8", 8)
            continue
        p.pipe([tuple(v * [.985, 1, .985]) for v in Gi[i]], .10, "gloss", "#fff0d8", 8)
    ell(p, (0, -5.6, .06), (1.55, 3.3, .075), "#e8506a", "gloss", 30, 6), p.box(-.025, .025, -8.3, -3.1, .125, .137, "gloss", "#c83a56", 0)
    ell(p, (0, -9.0, .05), (2.7, 4.8, .035), "#ffb6bd", "rubber", 30, 4)
    # round windows in its sides: a glow by day and by night
    for yy in (-7.4, -9.4, -11.4):
        i = int(np.argmin(abs(Y - yy)))
        for e in (-1, 1):
            for D, naar in ((0., 1), (.24, -1)):
                k = 6 if e > 0 else 30
                c = schil(D, i, i + 1)[0][k]
                c2 = schil(D, i, i + 1)[0][k + 1]
                t = unit(c2 - c)
                nn = unit(np.cross(np.array([0, 1., 0]), t))
                nn = nn * (1 if nn[0] * e * naar > 0 else -1)
                q = Part()
                q.lathe([(.44, 0), (.50, .06), (.44, .10), (.36, .07), (.36, .03)], "gloss", GEEL, 22), q.lathe([(.37, .035), (0, .06)], "glowpaint", rgb("#a8ecff", .45), 22)
                u_ = unit(np.cross(np.array([0, 1., 0]), nn))
                p.put(q, [tuple(c)], R=np.column_stack([np.cross(u_, nn), u_, nn]))
    # eyes, a smile, and cheeks
    def huid_(i, z, e, uit=0.):
        """The place on its skin at row i, height z, at the right (e = 1) or left side."""
        s_ = min(1., max(0., (z - Z0[i]) / (H[i] - Z0[i]))) ** (1 / .74)
        return np.array([X[i] + e * (W[i] * math.sqrt(1 - s_ * s_) ** .82 + uit), Y[i] + .95 * s_ * math.exp(-(Y[0] - Y[i]) / 1.1), z])
    i = int(np.argmin(abs(Y + 5.2)))
    for e in (-1, 1):
        c = huid_(i, 2.15, e, .06)
        oog(p, *c, .62, -e * PI / 2 * .84, (.18 * e, .06), "#1f4f8f", diep=.46)
        ell(p, tuple(huid_(i, 2.66, e, .02)), (.20, .74, .28), "#2f6aa8", "gloss", 18, 8)
        l = [tuple(huid_(k, z, e, .02)) for k, z in ((1, 1.30), (3, 1.02), (6, .86), (9, .90), (12, 1.12), (14, 1.44))]
        p.pipe(curve(l, 24), .075, "gloss", "#1f4f8f", 8)
        ell(p, tuple(huid_(14, 1.66, e, -.06)), (.13, .42, .28), "#ff9ab0", "gloss", 14, 8)
        # its fins lie on the water: he can walk over them
        q = Part()
        o = np.array([(0, .85), (1.0, .70), (2.1, .05), (2.75, -.95), (2.2, -1.05), (1.1, -.80), (0, -.85)])
        from mural import curve as vloei
        o = np.asarray(vloei([tuple(v) for v in o], True, 6))[:, :2]
        q.plate(o if area(o) > 0 else o[::-1], (), .34, .26, "gloss", "#3f86c8"), q.pipe([(x, y, .30) for x, y in o], .10, "gloss", "#2f6aa8", 8, loop=True)
        p.put(q, [(e * 3.05, -8.6, .0)], 0. if e > 0 else 0., np.array([[e, 1., 1.]]))
        g.doos(*sorted((e * 3.0, e * 5.0)), -9.4, -7.9, .34, .0, True)
    # its tail comes up at the back
    t0 = np.array([X[-1], Y[-1], 1.05])
    lijf(p, [tuple(t0 + [.10, .35, -.02]), tuple(t0 + [-.45, -.7, .35]), tuple(t0 + [-1.0, -1.3, 1.15]), tuple(t0 + [-1.35, -1.55, 2.1])], [.56, .44, .32, .22], "#3f86c8", n=24, seg=18, buik="#f4f8ff")
    q = Part()
    vin = np.asarray(vloei([(0, -.25), (.55, .10), (1.35, .75), (2.05, 1.25), (1.55, 1.30), (.75, 1.05), (0, .60)], True, 6))[:, :2]
    for e in (-1, 1):
        w = vin * [e, 1]
        q.plate(w if area(w) > 0 else w[::-1], (), .10, .20, "gloss", "#3f86c8"), q.pipe([(x, y, .0) for x, y in w], .10, "gloss", "#2f6aa8", 8, loop=True)
    p.put(q, [tuple(t0 + [-1.36, -1.52, 2.05])], R=rotz(-.75) @ rotx(1.05))
    # the walls that hold him: slices of .8 m
    for y0 in np.arange(-3.3, -18.6, -.8):
        y1 = max(-18.8, y0 - .8)
        i = int(np.argmin(abs(Y - (y0 + y1) / 2)))
        wo, x_ = W[i] * .97, X[i]
        if y0 > -14.0:
            wi = W[i] - .42
            for e in (-1, 1):
                g.doos(*sorted((float(x_ + e * wi), float(x_ + e * wo))), y1, y0, float(H[i] * .72), 0., True)
                g.doos(*sorted((float(x_ + e * W[i] * .62), float(x_ + e * wi))), y1, y0, float(H[i] * .84), float(H[i] * .62), True)
            if not (y0 < ly0 + .7 and y1 > ly1 - .7):
                g.doos(float(x_ - W[i] * .66), float(x_ + W[i] * .66), y1, y0, float(H[i] - .02), float(H[i] - .30))
        else:
            g.doos(float(x_ - wo * .9), float(x_ + wo * .9), y1, y0, float(H[i] * .9), 0., True)
    g.doos(-2.6, 2.6, -14.55, -14.0, 3.6, 0., True)
    # up through its back: stairs in the belly, a deck on top
    zd, nt = 4.86, 17
    y_a, y_b = -8.15, -13.05
    for k in range(nt):
        y = y_a + (y_b - y_a) * (k + .5) / nt
        z = .06 + (zd - .06) * (k + 1) / nt
        p.box(-.62, .62, y - .16, y + .16, z - .09, z, "wood", ("#d8a868", "#c8935a")[k % 2], .02)
        g.doos(-.66, .66, y - .16, y + .16, z, z - .30 if z > 1.5 else 0., True)
    for e in (-.68, .68):
        p.cyl((e, y_a + .1, .16), (e, y_b + .05, zd - .08), .06, "gloss", ROOD, 8), p.cyl((e, y_a - .1, 1.16), (e, y_b + 1.2, zd - .22), .045, "gloss", GEEL, 8)
        for k in (2, 7, 12):
            y = y_a + (y_b - y_a) * k / nt
            p.cyl((e, y, .06 + (zd - .06) * k / nt), (e, y, 1.0 + (zd - .06) * k / nt), .035, "gloss", GEEL, 6)
    X0, X1, Y1d, Y0d = -2.05, 2.05, -6.1, -14.6
    stuk = ((X0, X1, ly0 + .35, Y1d), (X0, -hb, ly1 - .02, ly0 + .35), (hb, X1, ly1 - .02, ly0 + .35), (X0, X1, Y0d, ly1 - .02))
    for a, b, c, d in stuk:
        planken(p, a, b, c, d, zd, rng, "y"), p.box(a, b, c, d, zd - .17, zd - .07, "wood", "#a8703c", .01)
        g.doos(a, b, c, d, zd, zd - .22, True)
    for x in (X0 + .12, X1 - .12):
        for y in (Y1d - .15, -8.6, -11.0, -13.4, Y0d + .15):
            i = int(np.argmin(abs(Y - y)))
            p.cyl((x, y, float(H[i]) * .80), (x, y, zd - .08), .07, "wood", "#a8703c", 8)
    p.box(X0, X1, Y1d - .06, Y1d + .02, zd - .20, zd + .02, "wood", ROOD, .02), p.box(X0 - .03, X0 + .05, Y0d, Y1d, zd - .20, zd + .02, "wood", ROOD, .02), p.box(X1 - .05, X1 + .03, Y0d, Y1d, zd - .20, zd + .02, "wood", ROOD, .02)
    hekje(g, [(X1 - .06, Y0d + .06), (X1 - .06, Y1d - .06), (X0 + .06, Y1d - .06), (X0 + .06, Y0d + .06), (-.75, Y0d + .06)], zd, .85, WIT, ROOD, 1.05), hekje(g, [(.95, Y0d + .06), (X1 - .06, Y0d + .06)], zd, .85, WIT, ROOD, 1.05)
    hekje(g, [(-hb - .05, ly1 + .1), (-hb - .05, ly0 + .30), (hb + .05, ly0 + .30), (hb + .05, ly1 + .1)], zd, .8, WIT, GEEL, .9)
    telescoop(p, 1.35, -6.75, zd, -.4, 1.), g.doos(1.15, 1.55, -6.95, -6.55, zd + 1.1, zd)
    # the slide: over its tail and round to the front
    l = np.array(buig([(.10, Y0d + .35, zd + .02), (.12, -15.6, zd - .45), (.75, -17.3, 3.35), (2.4, -18.75, 2.45), (4.6, -18.7, 1.72), (6.3, -17.2, 1.12), (6.9, -15.2, .68), (6.9, -13.2, .40), (6.85, -11.9, .34)], 120))
    goot(p, l, .58, GEEL, ROOD, grond=lambda x, y: .05), glij(g, l, 28)
    for k in range(10, 90, 7):
        if l[k][2] > .9:
            g.doos(float(l[k][0] - .4), float(l[k][0] + .4), float(l[k][1] - .4), float(l[k][1] + .4), float(l[k][2] - .2), float(max(.05, l[k][2] - .6)))
    # in the belly: a chest, a lamp of jellyfish, cushions
    for x, y, c in ((-1.75, -9.6, "#8fe0ff"), (1.75, -7.0, "#ff9ad0"), (-1.7, -5.9, "#ffd97a"), (1.7, -10.6, "#b8ffcf")):
        z = 3.05
        p.lathe([(.02, .30), (.20, .22), (.28, .06), (.26, 0), (.0, .05)], "glow", rgb(c, .45), 16, (x, y, z), 60.), p.cyl((x, y, z + .28), (x * 1.0, y, z + 1.1), .012, "steel", "#c8d0d4", 5)
        for k in range(6):
            a = k * PI / 3
            p.pipe(curve([(x + .18 * math.cos(a), y + .18 * math.sin(a), z), (x + .22 * math.cos(a + .4), y + .22 * math.sin(a + .4), z - .25), (x + .13 * math.cos(a + .2), y + .13 * math.sin(a + .2), z - .55)], 6), .014, "glow", rgb(c, .35), 5)
    g.lamp(0, -6.6, 3.0, 340., "#ffc8b0", .4), g.lamp(-1.0, -10.8, 2.8, 260., "#b8e8ff", .4)
    kx, ky = -1.75, -12.6
    p.box(kx - .55, kx + .55, ky - .35, ky + .35, .06, .55, "wood", "#8a5a34", .03), p.box(kx - .57, kx + .57, ky - .62, ky - .30, .50, 1.10, "wood", "#9a6a3c", .06, R=rotx(-.35))
    for x in (-.35, .35):
        p.box(kx + x - .05, kx + x + .05, ky - .37, ky + .37, .05, .57, "gloss", GEEL, .01)
    for k in range(60):
        a, r_ = k * 2.4, .42 * math.sqrt(k / 60)
        ell(p, (kx + r_ * 1.15 * math.cos(a), ky + r_ * .72 * math.sin(a), .56 + .14 * (1 - k / 60)), (.075, .075, .02), GEEL if k % 7 else ("#e8362f", "#4fc0e8", "#5ac85a")[k % 3], "gloss", 9, 4, R=rotx(rng.uniform(-.5, .5)))
    g.doos(kx - .6, kx + .6, ky - .4, ky + .4, .75), g.lamp(kx, ky + .3, 1.3, 90., "#ffd23f")
    zitkussen(p, 1.75, -12.2, .06, "#ffc52e", .34), zitkussen(p, 2.1, -11.3, .06, "#4fb8d8", .32), zitkussen(p, 1.5, -11.4, .06, "#ff7fae", .30)
    # a small whale beside its mother, and gulls on the deck
    q = Part()
    ell(q, (0, 0, .62), (.72, 1.15, .66), "#5fa8e0", "gloss", 24, 14), ell(q, (0, .10, .40), (.66, 1.02, .42), "#f4f8ff", "gloss", 22, 10)
    for e in (-1, 1):
        oog(q, e * .55, .55, .78, .13, -e * .9), ell(q, (e * .78, -.05, .22), (.38, .22, .05), "#5fa8e0", "gloss", 14, 5, R=rotz(-e * .5)), ell(q, (e * .30, -1.42, 1.02), (.32, .18, .05), "#5fa8e0", "gloss", 14, 5, R=rotz(e * .6))
    q.pipe(curve([(0, -.95, .70), (0, -1.25, .85), (0, -1.40, 1.02)], 8), .13, "gloss", "#5fa8e0", 9)
    p.put(q, [(-6.4, -5.2, .05)], .5, 1.15), g.doos(-7.2, -5.6, -6.2, -4.2, 1.3)
    padje(p, [(0, -.4), (0, -2.4)], 4, "#f0dca8", rng), padje(p, [(-6.0, -11), (-10.6, -11)], 2, "#f0dca8", rng), padje(p, [(8.4, -11), (10.8, -11)], 2, "#f0dca8", rng)
    lantaarn(g, -4.2, -2.9, col="#2f6aa8"), lantaarn(g, 4.4, -2.9, col="#2f6aa8"), lantaarn(g, 3.0, -20.9, col="#2f6aa8"), lantaarn(g, -8.4, -15.4, col="#2f6aa8")
    bank(p, 7.2, -5.2, .05, -.6, "#ffc52e"), g.doos(6.5, 7.9, -5.8, -4.6, .5)
    g.lamp(0, -7.5, zd + 2.2, 200., "#ffe0b0")
    g.top = (-1.4, -9.6, zd, 0.)
    g.mens(1, 2.4, -3.0, (0, -6.0), "Point"), g.mens(0, 4.4, -2.6, (0, -6.0), "Photo")
    g.bek("Spout", 0., -5.7, 4.5)
    return g.klaar()


# ------------------------------------------------------------------ 3: the maze, with a tower in the middle and a slide out over the hedges
def snoeidier(p, soort, x, y, z, yaw, rng, s=1.):
    """An animal clipped out of a hedge, with a ribbon: he knows by it where he is."""
    q = Part()
    d, l = "#2f6a26", "#4f9a34"
    if soort == "haas":
        for c, r in (((0, 0, .34), (.30, .36, .34)), ((0, .20, .84), (.22, .23, .22))):
            ell(q, c, r, d, "leaf", 16, 10)
        for e in (-1, 1):
            ell(q, (e * .10, .12, 1.28), (.07, .06, .30), d, "leaf", 10, 8, R=roty(e * .18)), ell(q, (e * .20, .30, .12), (.10, .20, .09), d, "leaf", 10, 6)
        kraag, hoog_ = "#ff5f8f", .62
    elif soort == "kat":
        for c, r in (((0, 0, .36), (.27, .30, .38)), ((0, .14, .92), (.25, .23, .22))):
            ell(q, c, r, d, "leaf", 16, 10)
        for e in (-1, 1):
            q.cyl((e * .15, .12, 1.05), (e * .19, .12, 1.32), .10, "leaf", d, 8, .01)
        q.pipe(curve([(0, -.25, .15), (.30, -.42, .35), (.34, -.40, .75), (.22, -.36, 1.0)], 10), .07, "leaf", d, 8)
        kraag, hoog_ = "#ffc52e", .70
    elif soort == "eend":
        ell(q, (0, -.02, .30), (.30, .46, .30), d, "leaf", 18, 10), ell(q, (0, .30, .74), (.20, .21, .20), d, "leaf", 14, 9), ell(q, (0, .54, .70), (.12, .16, .045), ORANJE, "gloss", 12, 6)
        q.cyl((0, -.36, .38), (0, -.60, .60), .14, "leaf", d, 8, .02)
        kraag, hoog_ = "#4fb8f0", .54
    else:                                                  # a bear
        ell(q, (0, 0, .42), (.36, .32, .44), d, "leaf", 18, 11), ell(q, (0, .06, 1.02), (.28, .25, .25), d, "leaf", 16, 10), ell(q, (0, .30, .96), (.12, .12, .10), l, "leaf", 12, 7)
        for e in (-1, 1):
            ell(q, (e * .22, .04, 1.26), (.10, .07, .10), d, "leaf", 10, 7), ell(q, (e * .38, .12, .56), (.10, .12, .24), d, "leaf", 10, 7, R=roty(e * .5)), ell(q, (e * .20, .26, .10), (.13, .20, .11), d, "leaf", 10, 6)
        kraag, hoog_ = "#e8362f", .82
    for l_ in q.mats.get("leaf", [])[:]:
        P = l_[0]
        lo, hi = P.min(0), P.max(0)
        k = max(8, int(150 * np.prod(np.maximum(hi - lo, .12)) ** (2 / 3)))
        groen(q, tuple(lo + .01), tuple(hi - .01), k, rng, .085, ("#3f7a2c", "#5c9a38", "#79b548"))
    q.pipe(circle(0, .10, .19, 18).tolist() and [(.19 * math.cos(a), .10 + .19 * math.sin(a), hoog_) for a in np.arange(18) * PI / 9], .045, "gloss", kraag, 7, loop=True)
    for e in (-1, 1):
        ell(q, (e * .10, .30, hoog_ - .02), (.10, .035, .065), kraag, "gloss", 10, 6)
    p.put(q, [(x, y, z)], yaw, s)


def hofdoolhof():
    R = 11.6
    g = perk("HofDoolhof", R, 1503, "#e8d8b0", "stone", steen="#c9bfae", bloemen=("#ff5f8f", "#ffffff", "#ffd23f"))
    p, rng = g.p, np.random.default_rng(77)
    N, c, H = 9, 2.05, 1.20
    mid = lambda i, j: ((i - (N - 1) / 2) * c, -R + (j - (N - 1) / 2) * c)
    in_ = {(i, j) for i in range(N) for j in range(N) if math.hypot(i - 4, j - 4) * c < 9.0}
    hart = {(i, j) for i in (3, 4, 5) for j in (3, 4, 5)}
    open_ = set()
    door = lambda a, b: open_.add((min(a, b), max(a, b)))
    for a in hart:
        for b in hart:
            if abs(a[0] - b[0]) + abs(a[1] - b[1]) == 1:
                door(a, b)
    gezien, pad_ = {(4, 8)}, [(4, 8)]
    while pad_:                                            # every way once: a walk that turns back where it cannot go on
        a = pad_[-1]
        n = [b for b in ((a[0] + 1, a[1]), (a[0] - 1, a[1]), (a[0], a[1] + 1), (a[0], a[1] - 1)) if b in in_ and b not in gezien and b not in hart]
        if not n:
            pad_.pop()
            continue
        b = n[rng.integers(len(n))]
        door(a, b), gezien.add(b), pad_.append(b)
    door((3, 4), (2, 4)), door((5, 4), (6, 4))              # two ways into the heart
    dicht = [(a, b) for a in in_ - hart for b in ((a[0] + 1, a[1]), (a[0], a[1] + 1)) if b in in_ - hart and (a, b) not in open_]
    for k in rng.permutation(len(dicht))[:9]:               # and a few short cuts, so that nobody gets cross
        door(*dicht[k])
    # the hedges: every closed side, joined into long pieces
    muur = {}
    for a in in_:
        for d in ((1, 0), (0, 1), (-1, 0), (0, -1)):
            b = (a[0] + d[0], a[1] + d[1])
            if (min(a, b), max(a, b)) in open_ or (b not in in_ and a in ((4, 8), (4, 0)) and d[0] == 0):
                continue
            x, y = mid(*a)
            if d[0]:
                muur.setdefault(("v", round(x + d[0] * c / 2, 3)), set()).add(round(y - c / 2, 3))
            else:
                muur.setdefault(("h", round(y + d[1] * c / 2, 3)), set()).add(round(x - c / 2, 3))
    D, stukken = .27, []
    for (richting, vast), l in muur.items():
        l = sorted(l)
        i = 0
        while i < len(l):
            j = i
            while j + 1 < len(l) and abs(l[j + 1] - l[j] - c) < .01:
                j += 1
            stukken.append((richting, vast, l[i] - D, l[j] + c + D))
            i = j + 1
    roos = (("#ff5f8f", "#ffd0dc"), ("#ffffff", "#fff0b0"), ("#ffd23f", "#ff9a3f"))
    for k, (richting, vast, a, b) in enumerate(stukken):
        L = b - a
        r_ = (a, b, vast - D, vast + D) if richting == "h" else (vast - D, vast + D, a, b)
        g.doos(*r_, H, 0.)
        p.box(r_[0] + .06, r_[1] - .06, r_[2] + .06, r_[3] - .06, .04, H - .07, "leaf", "#24501c", .06)
        bx_, by_ = r_[1] - r_[0], r_[3] - r_[2]
        for lo, hi, m in (((r_[0], r_[2], H - .11), (r_[1], r_[3], H + .04), 62 * L), ((r_[0] - .02, r_[2], .06), (r_[0] + .05, r_[3], H), 78 * by_), ((r_[1] - .05, r_[2], .06), (r_[1] + .02, r_[3], H), 78 * by_),
                          ((r_[0], r_[2] - .02, .06), (r_[1], r_[2] + .05, H), 78 * bx_), ((r_[0], r_[3] - .05, .06), (r_[1], r_[3] + .02, H), 78 * bx_)):
            for z0, z1 in ((lo[2], hi[2]),) if hi[2] - lo[2] < .5 else ((.04, .46), (.40, .82), (.78, H)):      # leaves gather at the top of what they are given
                groen(p, (lo[0], lo[1], z0), (hi[0], hi[1], z1), int(m / (1 if hi[2] - lo[2] < .5 else 2.2)), rng, .155, ("#2f6a26", "#3f7f30", "#5c9a3e"))
        if k % 3 == 0:
            bloesem(p, (r_[0] - .02, r_[2] - .02, .3), (r_[1] + .02, r_[3] + .02, H + .05), int(9 * L), rng, roos[k // 3 % 3], 1.15)
    dood = [a for a in sorted(in_ - hart) if sum((min(a, b), max(a, b)) in open_ for b in ((a[0] + 1, a[1]), (a[0] - 1, a[1]), (a[0], a[1] + 1), (a[0], a[1] - 1))) == 1 and a not in ((4, 8), (4, 0))]
    prijs = [("Drum", .78, 0), ("Jelly", .74, 4), ("Mushroom", .70, 7), ("Tulip", 1., 0), ("Honk", 1., 2), ("Jar", 1., 5), ("Tulip", 1., 7), ("Jelly", .74, 9), ("Honk", 1., -3)]
    for k, a in enumerate(dood[:len(prijs)]):               # at the end of a blind alley there is always something nice
        x, y = mid(*a)
        g.speel(prijs[k][0], x, y, .05, 0., prijs[k][1], prijs[k][2])
    print("MAZE", len(stukken), "hedges,", len(dood), "blind alleys")
    kant = [a for a in in_ if a not in hart]
    hoeken = [(richting, vast, a, b) for richting, vast, a, b in stukken if b - a > 3.]
    for k, soort in enumerate(("haas", "kat", "eend", "beer", "haas", "eend", "kat", "beer")):       # animals on the hedges
        richting, vast, a, b = hoeken[(k * 5 + 1) % len(hoeken)]
        m = a + (b - a) * (.3 if k % 2 else .7)
        x, y = (m, vast) if richting == "h" else (vast, m)
        snoeidier(p, soort, x, y, H - .10, math.atan2(-(0 - x), (-R - y)) if k % 2 else math.atan2(x, -y) * 0., rng, 1.0)
    # arches of roses over the two entrances
    for y, yaw in ((-R + 9.35, 0.), (-R - 9.35, PI)):
        q = Part()
        for e in (-.05, .55):
            q.pipe(curve([(-1.05, -e, 0), (-1.05, -e, 1.7), (-.62, -e, 2.45), (0, -e, 2.70), (.62, -e, 2.45), (1.05, -e, 1.7), (1.05, -e, 0)], 30), .045, "gloss", WIT, 8)
        for k in range(9):
            t = k / 8 * PI
            q.cyl((1.05 * math.cos(t), .05, 1.65 + 1.05 * math.sin(t)), (1.05 * math.cos(t), -.55, 1.65 + 1.05 * math.sin(t)), .03, "gloss", WIT, 6)
        for t in np.linspace(0, 1, 26):
            x = -1.05 if t < .3 else 1.05 if t > .7 else 1.05 * -math.cos((t - .3) / .4 * PI)
            z = t / .3 * 1.65 if t < .3 else (1 - t) / .3 * 1.65 if t > .7 else 1.65 + 1.05 * math.sin((t - .3) / .4 * PI)
            groen(q, (x - .17, -.62, z - .15), (x + .17, .12, z + .17), 26, rng, .12), bloesem(q, (x - .2, -.66, z - .17), (x + .2, .16, z + .2), 6, rng, roos[0 if yaw else 1], 1.35)
        p.put(q, [(0, y, .05)], yaw)
        for e in (-1, 1):
            g.doos(*sorted((e * .93, e * 1.17)), *sorted((y, y - .6 * (1 if yaw == 0 else -1))), 1.9)
    # the heart: a tower with a striped roof, stairs and a slide that flies over the hedges
    C, zt = np.array([.25, -R]), 2.95
    for sx in (-1, 1):
        for sy in (-1, 1):
            p.cyl((C[0] + sx * 1.15, C[1] + sy * 1.15, .05), (C[0] + sx * 1.15, C[1] + sy * 1.15, zt + 1.95), .10, "gloss", (ROOD, WIT)[(sx * sy + 1) // 2], 12)
            g.doos(C[0] + sx * 1.15 - .12, C[0] + sx * 1.15 + .12, C[1] + sy * 1.15 - .12, C[1] + sy * 1.15 + .12, zt + 1.9)
    planken(p, C[0] - 1.3, C[0] + 1.3, C[1] - 1.3, C[1] + 1.3, zt, rng, "x"), p.box(C[0] - 1.32, C[0] + 1.32, C[1] - 1.32, C[1] + 1.32, zt - .20, zt - .07, "wood", ROOD, .02)
    g.doos(C[0] - 1.3, C[0] + 1.3, C[1] - 1.3, C[1] + 1.3, zt, zt - .25, True)
    a = np.arange(8) * PI / 4 + PI / 8
    for k in range(8):                                     # a tent as a roof
        P = [(C[0] + 1.75 * math.cos(v), C[1] + 1.75 * math.sin(v), zt + 1.90) for v in (a[k], a[k] + PI / 4)]
        m = [(C[0] + .75 * math.cos(v), C[1] + .75 * math.sin(v), zt + 2.45) for v in (a[k], a[k] + PI / 4)]
        t = (C[0], C[1], zt + 3.45)
        p.sheet(np.array([P, m, [t, t]]), "fabric", (ROOD, WIT)[k % 2], None, True, two=True)
        p.sheet(np.array([[(x, y, z - .28) for x, y, z in P], P]), "fabric", (GEEL, ROOD)[k % 2], None, True, two=True)
    vlaggetje(p, C[0], C[1], zt + 3.3, 1.7, (ROOD, WIT, GEEL), .9)
    ty = np.linspace(C[1] + 2.45, C[1] - .02, 12)
    for k in range(11):                                    # the stairs go up along its right side
        z = .05 + (zt - .05) * (k + 1) / 11
        y0, y1 = ty[k + 1], ty[k]
        p.box(C[0] + 1.34, C[0] + 2.50, y0 - .02, y1, z - .08, z, "wood", ("#d8a868", "#c8935a")[k % 2], .02)
        g.doos(C[0] + 1.30, C[0] + 2.52, y0 - .02, y1, z, z - .3 if z > 1.7 else 0., True)
    for x in (C[0] + 1.36, C[0] + 2.48):
        p.cyl((x, ty[0], .05), (x, ty[-1], zt - .12), .055, "gloss", ROOD, 8)
    p.cyl((C[0] + 2.48, ty[0], 1.0), (C[0] + 2.48, ty[-1], zt + .85), .04, "gloss", GEEL, 8)
    for k in (0, 4, 8, 11):
        z = .05 + (zt - .05) * k / 11
        p.cyl((C[0] + 2.48, ty[k], .05), (C[0] + 2.48, ty[k], z + .92), .04, "gloss", GEEL, 7)
    p.box(C[0] + 1.30, C[0] + 2.52, C[1] - 1.32, ty[-1] + .02, zt - .10, zt, "wood", "#c8935a", .02), g.doos(C[0] + 1.25, C[0] + 2.52, C[1] - 1.32, ty[-1] + .02, zt, zt - .3, True)
    hekje(g, [(C[0] + 2.48, ty[-1]), (C[0] + 2.48, C[1] - 1.26), (C[0] - 1.24, C[1] - 1.26), (C[0] - 1.24, C[1] - .62)], zt, .85, WIT, GEEL, .85)
    hekje(g, [(C[0] - 1.24, C[1] + .62), (C[0] - 1.24, C[1] + 1.24), (C[0] + 1.24, C[1] + 1.24), (C[0] + 1.24, ty[-1] + .02)], zt, .85, WIT, GEEL, .85)
    telescoop(p, C[0] + .75, C[1] + .85, zt, 0., .9), g.doos(C[0] + .55, C[0] + .95, C[1] + .65, C[1] + 1.05, zt + 1., zt)
    l = np.array(buig([(C[0] - 1.05, C[1], zt + .02), (C[0] - 2.2, C[1] + .1, zt - .28), (-4.2, C[1] + 1.0, 2.24), (-6.6, C[1] + 1.7, 1.86), (-8.7, C[1] + 1.6, 1.62), (-10.1, C[1] + .2, 1.20), (-10.45, C[1] - 1.8, .70), (-10.0, C[1] - 3.7, .36), (-9.5, C[1] - 4.7, .32)], 110))
    goot(p, l, .56, "#2f9fd8", GEEL), glij(g, l, 26)
    for k in (18, 34, 50, 66, 80):
        p.cyl((l[k][0], l[k][1], .05), (l[k][0], l[k][1], l[k][2]), .07, "gloss", GEEL, 8)
    for v in ((-3.6, 1.6), (-3.6, -8.6 + 7), (3.4, 2.6)):
        pass
    lantaarn(g, C[0] - 2.6, C[1] + 2.5, licht="#ffd9a0", kracht=300.), lantaarn(g, C[0] + 2.7, C[1] - 2.4, licht="#ffd9a0", kracht=300.)
    lantaarn(g, 2.2, -1.1), lantaarn(g, -2.2, -2 * R + 1.1)
    g.lamp(C[0], C[1], zt + 1.7, 220.)
    g.top = (C[0], C[1], zt, 0.)
    g.mens(1, 1.0, -0.95, (0, -8.0), "Hop"), g.mens(0, -1.9, -0.95, (0, -11.0), "Wave")
    g.bek("Petals", C[0], C[1], zt + 3.0)
    return g.klaar()


# ------------------------------------------------------------------ 4: the table of a giant
def aardbei(p, x, y, z, r, yaw=0., rng=None):
    q = Part()
    q.lathe([(0, 0), (.42, .10), (.80, .52), (.98, 1.05), (.92, 1.48), (.62, 1.78), (.25, 1.86), (0, 1.84)], "gloss", "#e8262f", 26)
    for k in range(40):
        a, h = k * 2.4, .25 + 1.35 * k / 40
        w = np.interp(h, [.10, .52, 1.05, 1.48, 1.78], [.42, .80, .98, .92, .62])
        ell(q, (w * 1.0 * math.cos(a), w * math.sin(a), h), (.045, .045, .075), "#ffd76a", "gloss", 7, 5)
    for k in range(7):
        a = k * 2 * PI / 7
        q.sheet(np.array([[(.10 * math.cos(a - .5), .10 * math.sin(a - .5), 1.88), (.10 * math.cos(a + .5), .10 * math.sin(a + .5), 1.88)], [(.50 * math.cos(a - .30), .50 * math.sin(a - .30), 1.94), (.50 * math.cos(a + .30), .50 * math.sin(a + .30), 1.94)], [(.88 * math.cos(a), .88 * math.sin(a), 1.76), (.88 * math.cos(a + .02), .88 * math.sin(a + .02), 1.76)]]), "leaf", "#4f9a34", None, two=True)
    q.pipe(curve([(0, 0, 1.85), (.05, .03, 2.1), (.18, .06, 2.3)], 6), .06, "leaf", "#5c9a38", 7)
    p.put(q, [(x, y, z)], R=rotz(yaw) @ rotx(1.15), scale=r)


def mier(p, x, y, yaw, s=1., last=None):
    q = Part()
    for c, r in (((0, -.30, .24), (.16, .22, .15)), ((0, 0, .22), (.10, .12, .10)), ((0, .24, .28), (.13, .13, .12))):
        ell(q, c, r, "#7a2f1f", "gloss", 14, 9)
    for e in (-1, 1):
        for t in (-.10, .02, .14):
            q.pipe([(e * .07, t, .20), (e * .24, t * 1.8, .30), (e * .34, t * 2.6, .0)], .018, "gloss", "#5a2014", 5)
        q.pipe([(e * .05, .32, .36), (e * .12, .42, .52), (e * .16, .54, .50)], .014, "gloss", "#5a2014", 5), oog(q, e * .07, .33, .32, .05)
    if last:
        last(q)
    p.put(q, [(x, y, .06)], yaw, s)


def hoftafel():
    R = 11.4
    g = perk("HofTafel", R, 1504, "#78b848", steen="#d8c8a8", bloemen=("#ffffff", "#ffd23f", "#ffffff"))
    p, rng = g.p, g.rng
    # a chequered cloth, askew on the grass
    K, n = 1.42, 10
    q = Part()
    for i in range(n):
        for j in range(n):
            a, b = (i - n / 2) * K, (j - n / 2) * K
            q.plate(np.array([(a, b), (a + K, b), (a + K, b + K), (a, b + K)]), (), 0., 0., "rubber", (WIT, "#f0989a", "#f0989a", ROOD)[(i % 2) + 2 * (j % 2)])
    for e in (-1, 1):
        for k in range(48):
            t = (k + .5) / 48 * n * K - n * K / 2
            for a, b in ((t, e * (n * K / 2 + .10)), (e * (n * K / 2 + .10), t)):
                q.box(a - .05, a + .05, b - .12, b + .12, -.006, .004, "rubber", WIT, 0) if abs(b) > abs(a) else q.box(a - .12, a + .12, b - .05, b + .05, -.006, .004, "rubber", WIT, 0)
    p.put(q, [(0, -R, .066)], .12)
    # the teapot on a pile of books: the stairs are lumps of sugar
    T = np.array([-3.5, -13.6])
    zb = .06
    for w, d, h, c, a in ((6.2, 5.9, .46, "#2f64c0", .06), (5.5, 5.2, .46, "#e8a22e", -.05)):
        b_ = Part()
        b_.box(-w / 2, w / 2, -d / 2, d / 2, 0, .06, "gloss", c, .02), b_.box(-w / 2, w / 2, -d / 2, d / 2, h - .06, h, "gloss", c, .02), b_.box(-w / 2, -w / 2 + .10, -d / 2, d / 2, 0, h, "gloss", c, .03)
        b_.box(-w / 2 + .08, w / 2 - .12, -d / 2 + .12, d / 2 - .12, .05, h - .05, "paint", "#fff4dc", 0)
        for z in np.arange(.10, h - .06, .045):
            b_.box(-w / 2 + .08, w / 2 - .115, -d / 2 + .115, d / 2 - .115, z, z + .012, "paint", "#e8d8b4", 0)
        p.put(b_, [(T[0], T[1], zb)], a)
        g.doos(T[0] - w / 2, T[0] + w / 2, T[1] - d / 2, T[1] + d / 2, zb + h, 0., True)
        zb += h
    pot = [(0, 0), (1.05, 0), (1.10, .10), (1.55, .45), (1.92, 1.05), (2.0, 1.60), (1.86, 2.15), (1.48, 2.62), (1.10, 2.82), (1.06, 2.92)]
    p.lathe(pot, "gloss", "#4fb0c8", 44, (*T, zb))
    for h, r, c in ((.62, 1.70, WIT), (2.30, 1.76, WIT)):
        p.pipe([(T[0] + (r + .02) * math.cos(a), T[1] + (r + .02) * math.sin(a), zb + h) for a in np.arange(44) * PI / 22], .05, "gloss", c, 7, loop=True)
    for k in range(9):                                     # daisies on its belly
        a = k * 2 * PI / 9 + .2
        c, nrm = np.array([T[0] + 1.99 * math.cos(a), T[1] + 1.99 * math.sin(a), zb + 1.45]), np.array([math.cos(a), math.sin(a), 0.])
        z_ = np.array([-math.sin(a), math.cos(a), 0.])
        for j in range(8):
            b = j * PI / 4
            ell(p, tuple(c + z_ * .22 * math.cos(b) + np.array([0, 0, .22 * math.sin(b)])), (.12, .12, .12), WIT, "gloss", 9, 6)
        ell(p, tuple(c + nrm * .05), (.12, .12, .12), GEEL, "gloss", 10, 7)
    zk = zb + 3.0                                          # its lid lies beside it: up there is a round deck in the opening
    p.plate(circle(*T, 1.42, 36), (), zk, .16, "wood", "#d8a868"), p.pipe([(T[0] + 1.42 * math.cos(a), T[1] + 1.42 * math.sin(a), zk - .06) for a in np.arange(36) * PI / 18], .10, "gloss", GEEL, 8, loop=True)
    for r0, r1 in ((1.42, .55), (1.0, 1.0), (.55, 1.42)):
        g.doos(T[0] - r0 * .97, T[0] + r0 * .97, T[1] - r1 * .97, T[1] + r1 * .97, zk, zk - .3, True)
    for hh, rr in ((.55, 1.88), (1.2, 1.9), (1.9, 1.9), (2.55, 1.45)):
        g.doos(T[0] - rr * .92, T[0] + rr * .92, T[1] - rr * .45, T[1] + rr * .45, zb + hh + .35, zb + hh - .45, True), g.doos(T[0] - rr * .45, T[0] + rr * .45, T[1] - rr * .92, T[1] + rr * .92, zb + hh + .35, zb + hh - .45, True), g.doos(T[0] - rr * .7, T[0] + rr * .7, T[1] - rr * .7, T[1] + rr * .7, zb + hh + .35, zb + hh - .45, True)
    oor = curve([(T[0] - 1.40, T[1] - .4, zb + 2.55), (T[0] - 2.5, T[1] - .75, zb + 2.75), (T[0] - 3.0, T[1] - .90, zb + 1.9), (T[0] - 2.6, T[1] - .78, zb + .95), (T[0] - 1.72, T[1] - .52, zb + .70)], 26)
    p.pipe(oor, .19, "gloss", GEEL, 12)
    # the spout is a slide: out of the opening, over the cloth into a saucer of cream
    d = unit(np.array([1., .34]))
    l = np.array(buig([(T[0] + 1.05 * d[0], T[1] + 1.05 * d[1], zk + .02), (T[0] + 2.0 * d[0], T[1] + 2.0 * d[1], zk - .30), (T[0] + 3.4 * d[0], T[1] + 3.4 * d[1], zk - 1.25), (T[0] + 5.2 * d[0], T[1] + 5.2 * d[1], zk - 2.35), (T[0] + 7.0 * d[0], T[1] + 7.0 * d[1], zk - 3.05), (T[0] + 8.6 * d[0], T[1] + 8.9 * d[1], .46), (T[0] + 9.8 * d[0], T[1] + 10.3 * d[1], .38)], 90))
    goot(p, l, .58, "#4fb0c8", WIT, grond=lambda x, y: .06), glij(g, l, 24)
    lijf(p, [tuple(np.array([*(T + d * 1.70), zb + .9])), tuple(np.array([*(T + d * 2.35), zb + 1.35])), tuple(np.array([*(T + d * 2.75), zb + 1.75]))], [.50, .42, .34], "#4fb0c8", n=16, seg=20)
    # lumps of sugar round it, up to the opening
    m = 12
    for k in range(m):
        z = zb + (zk - zb) * (k + 1) / (m + .0)
        a = math.radians(168 + k * 15.0)
        r = 2.62 if k < m - 1 else 1.80
        x, y = T[0] + r * math.cos(a), T[1] + r * math.sin(a)
        q_ = Part()
        h = .56
        q_.box(-.52, .52, -.46, .46, -h, 0, "stone", "#fffdf6", .06)
        p.put(q_, [(x, y, z)], a + PI / 2 + (.06 if k % 2 else -.05))
        for j in range(6):
            ell(p, (x + rng.uniform(-.4, .4), y + rng.uniform(-.35, .35), z), (.03, .03, .02), "#ffffff", "gloss", 5, 4)
        g.doos(x - .50, x + .50, y - .50, y + .50, z, 0., True)
        if k < m - 1:                                      # and no slit between it and the belly of the pot
            xi, yi = T[0] + 2.18 * math.cos(a), T[1] + 2.18 * math.sin(a)
            g.doos(xi - .44, xi + .44, yi - .44, yi + .44, z, 0., True)
        for zz in np.arange(z - .56 - .56, .1, -.56):      # they are piled up from the ground
            q2 = Part().box(-.50, .50, -.44, .44, -h, 0, "stone", tone("#fffdf6", .97), .06)
            p.put(q2, [(x + rng.uniform(-.03, .03), y + rng.uniform(-.03, .03), zz + .56)], a + PI / 2 + rng.uniform(-.1, .1))
    z = zb + (zk - zb) * 11 / 12                           # the last lump, in the corner against the pot
    p.put(Part().box(-.36, .36, -.34, .34, -1.6, 0, "stone", "#fffdf6", .06), [(T[0] + 1.12, T[1] - 1.50, z)], .4), g.doos(T[0] + .72, T[0] + 1.55, T[1] - 1.86, T[1] - 1.18, z, 0., True)
    a0, a1 = math.radians(168 + 11 * 15.0), math.atan2(d[1], d[0])
    boog_ = [t for t in np.linspace(a0 + .42, a0 + 2 * PI - .42, 40) if abs((t - a1 + PI) % (2 * PI) - PI) > .46]
    rij = []
    for t in boog_ + [None]:
        if t is not None and (not rij or t - rij[-1] < .3):
            rij.append(t)
            continue
        if len(rij) > 1:
            hekje(g, [(T[0] + 1.34 * math.cos(v), T[1] + 1.34 * math.sin(v)) for v in rij[::3] + ([rij[-1]] if (len(rij) - 1) % 3 else [])], zk, .8, WIT, ROOD, .9)
        rij = [t]
    # the lid lies in the grass, with a knob like a ball
    q_ = Part()
    q_.lathe([(0, .0), (1.05, 0), (1.20, 0), (1.18, .10), (.95, .34), (.42, .55), (0, .62)], "gloss", "#4fb0c8", 34), q_.ball((0, 0, .82), .24, "gloss", GEEL, 16, 10)
    p.put(q_, [(-8.0, -9.4, .12)], R=rotz(.4) @ rotx(-.32)), g.doos(-8.9, -7.1, -10.3, -8.5, .75)
    # a plate with pancakes: he jumps on them; syrup, butter
    P = np.array([4.4, -7.2])
    p.lathe([(0, .02), (1.5, .02), (1.7, .06), (2.55, .30), (2.62, .36), (2.50, .36), (1.66, .16), (0, .14)], "gloss", "#fdfaf2", 48, (*P, .06)), p.pipe([(P[0] + 2.40 * math.cos(a), P[1] + 2.40 * math.sin(a), .375) for a in np.arange(48) * PI / 24], .045, "gloss", "#2f64c0", 6, loop=True)
    for r, h in ((1.7, .20), (2.45, .38)):
        g.doos(P[0] - r * .92, P[0] + r * .92, P[1] - r * .4, P[1] + r * .4, h, 0., True), g.doos(P[0] - r * .4, P[0] + r * .4, P[1] - r * .92, P[1] + r * .92, h, 0., True), g.doos(P[0] - r * .7, P[0] + r * .7, P[1] - r * .7, P[1] + r * .7, h, 0., True)
    g.speel("Jelly", P[0] - .95, P[1] - .35, .20, 0., .92, 0), g.speel("Jelly", P[0] + .95, P[1] + .45, .20, 0., .92, 5), g.speel("Jelly", P[0] + .35, P[1] - 1.25, .20, 0., .62, 9)
    # a cup of tea to sit in, a spoon as a bridge, strawberries, a cake with candles
    K_ = np.array([5.6, -14.6])
    p.lathe([(0, .02), (1.0, .02), (1.8, .14), (2.0, .24), (1.9, .25), (1.0, .10), (0, .10)], "gloss", "#fdfaf2", 40, (*K_, .06)), p.pipe([(K_[0] + 1.86 * math.cos(a), K_[1] + 1.86 * math.sin(a), .30) for a in np.arange(40) * PI / 20], .04, "gloss", ROOD, 6, loop=True)
    kop_ = [(.55, .10), (.75, .16), (1.12, .55), (1.32, 1.15), (1.38, 1.42), (1.30, 1.44), (1.24, 1.15), (1.02, .60), (.0, .50)]
    p.lathe(kop_, "gloss", "#fdfaf2", 40, (*K_, .06)), p.lathe([(1.22, .0), (.0, .0)], "gloss", "#b86a2a", 36, (*K_, 1.10))
    p.pipe(curve([(K_[0] + 1.24, K_[1] - .1, 1.25), (K_[0] + 1.9, K_[1] - .15, 1.32), (K_[0] + 1.95, K_[1] - .15, .80), (K_[0] + 1.12, K_[1] - .1, .62)], 16), .11, "gloss", "#fdfaf2", 10)
    for k in range(8):
        a = k * PI / 4
        ell(p, (K_[0] + 1.33 * math.cos(a), K_[1] + 1.33 * math.sin(a), 1.02), (.13, .13, .13), (ROOD, "#2f64c0")[k % 2], "gloss", 10, 7)
    g.doos(K_[0] - 1.25, K_[0] + 1.25, K_[1] - .55, K_[1] + .55, 1.10, 0., True), g.doos(K_[0] - .55, K_[0] + .55, K_[1] - 1.25, K_[1] + 1.25, 1.10, 0., True), g.doos(K_[0] - .9, K_[0] + .9, K_[1] - .9, K_[1] + .9, 1.10, 0., True)
    p.ball((K_[0] - .3, K_[1] + .3, 1.02), .30, "gloss", "#ffe26a", 16, 9)
    s0, s1 = np.array([K_[0] - 4.6, K_[1] + 2.05, .12]), np.array([K_[0] - .75, K_[1] + .35, 1.42])       # the spoon leans on its edge
    dd = unit(s1 - s0)
    zz = unit(np.cross(dd, [0, 0, 1.]))
    for k in range(9):
        c = s0 + (s1 - s0) * (k + .5) / 9
        w = .55
        g.doos(float(c[0] - .36), float(c[0] + .36), float(c[1] - w), float(c[1] + w), float(c[2] + .02), max(0., float(c[2] - .3)) if c[2] > 1. else 0., True)
    p.sweep([tuple(s0 + dd * 1.1), tuple(s0 + dd * 2.4), tuple(s1 + dd * .25)], rrect(-.44, .44, -.06, .04, .05, 3), "gloss", "#e8edf0", up=(0, 0, 1))
    A = np.linspace(0, 2 * PI, 25)
    G = [[tuple(s0 + dd * (.35 + .98 * r_ * math.cos(a)) + zz * .80 * r_ * math.sin(a) + np.array([0, 0, .03 + .16 * r_ ** 2 - .06])) for a in A] for r_ in (0, .4, .75, 1.)]
    p.sheet(np.array(G), "gloss", "#e8edf0", None, two=True)
    aardbei(p, 1.7, -17.4, .72, 1.05, .6), g.doos(.8, 2.6, -18.4, -16.4, 1.6), aardbei(p, 3.6, -18.3, .55, .8, -.7), g.doos(2.9, 4.4, -19.0, -17.6, 1.2)
    TA = np.array([-4.6, -6.2])                             # the cake: two steps up, a drum of icing on top
    for r, h0, h1, c, rnd in ((1.95, .10, .46, "#f7c0d0", "#fff6ee"), (1.45, .46, .86, "#a8dcc0", "#fff6ee")):
        p.lathe([(0, h0 - .04), (r, h0 - .04), (r, h1 - .08), (r - .06, h1), (0, h1)], "gloss", c, 40, (*TA, .06))
        for k in range(int(r * 13)):
            a = k * 2 * PI / int(r * 13)
            ell(p, (TA[0] + (r + .0) * math.cos(a), TA[1] + (r + .0) * math.sin(a), h1 + .02), (.12, .12, .11 + .06 * (k % 2)), rnd, "gloss", 10, 7)
        g.doos(TA[0] - r * .92, TA[0] + r * .92, TA[1] - r * .4, TA[1] + r * .4, h1 + .06, 0., True), g.doos(TA[0] - r * .4, TA[0] + r * .4, TA[1] - r * .92, TA[1] + r * .92, h1 + .06, 0., True), g.doos(TA[0] - r * .7, TA[0] + r * .7, TA[1] - r * .7, TA[1] + r * .7, h1 + .06, 0., True)
    for k in range(7):
        a = k * 2 * PI / 7 + .3
        x, y = TA[0] + 1.68 * math.cos(a), TA[1] + 1.68 * math.sin(a)
        p.cyl((x, y, .5), (x, y, 1.55), .075, "gloss", (ROOD, GEEL, BLAUW, GROEN)[k % 4], 10)
        for j in range(4):
            p.pipe([(x + .078 * math.cos(b), y + .078 * math.sin(b), .62 + .24 * j + b * .028) for b in np.linspace(0, 2 * PI, 9)], .014, "gloss", WIT, 4)
        p.lathe([(.0, 0), (.07, .08), (.055, .18), (0, .32)], "glow", rgb("#ffb03a", .8), 9, (x, y, 1.60)), g.doos(x - .1, x + .1, y - .1, y + .1, 1.7)
    g.speel("Drum", TA[0], TA[1], .90, 0., .82, 0), g.lamp(TA[0], TA[1], 2.2, 220., "#ffb060")
    # ants carry off the crumbs
    kruimel = lambda q: (ell(q, (0, .02, .56), (.22, .26, .16), "#e0a860", "stone", 10, 7))
    kers_ = lambda q: (ell(q, (0, .02, .60), (.22, .22, .22), "#e8262f", "gloss", 14, 9), q.pipe(curve([(0, .02, .80), (.05, .04, .98), (.16, .06, 1.10)], 5), .018, "leaf", "#5c9a38", 5))
    blad_ = lambda q: q.sheet(np.array([[(-.02, -.5, .50), (.02, -.5, .50)], [(-.34, -.1, .72), (.34, -.1, .72)], [(-.26, .3, .74), (.26, .3, .74)], [(-.02, .62, .60), (.02, .62, .60)]]), "leaf", "#6ab04a", None, two=True)
    for k in range(7):
        a = .15 - k * .20
        x, y = 9.4 * math.sin(a + 1.9), -R + 9.4 * math.cos(a + 1.9)
        mier(p, x, y, -(a + 1.9) + PI / 2, 1.5, (kruimel, kers_, blad_)[k % 3])
    padje(p, [(0, -.8), (0, -3.0)], 3, "#e0d0b0", rng)
    lantaarn(g, -2.6, -1.9, col=ROOD), lantaarn(g, 8.8, -6.0, col=ROOD), lantaarn(g, -9.3, -14.8, col=ROOD), lantaarn(g, 1.0, -21.4, col=ROOD)
    vlinder(p, (4.4, -5.0, 1.9), .4, "#ff9a3f", 1.6), vlinder(p, (-8.0, -9.0, 1.7), 2., "#8f6ff0", 1.5), vlinder(p, (K_[0], K_[1] + .9, 1.9), 1., "#ffd23f", 1.4)
    g.lamp(T[0], T[1], zk + 2., 240., "#ffe0b0")
    g.top = (float(T[0]), float(T[1]), zk, 0.)
    g.mens(1, -1.8, -3.2, (-3.5, -13.0), "Point"), g.mens(0, 3.2, -2.4, (-3.5, -13.6), "Photo")
    g.bek("Steam", T[0], T[1], zk + 2.0)
    return g.klaar()


# ------------------------------------------------------------------ 5: the pirate ship that ran aground in a lawn
def papegaai(p, x, y, z, yaw=0., s=1., c=ROOD):
    q = Part()
    ell(q, (0, 0, .20), (.13, .15, .22), c, "gloss", 14, 9), ell(q, (0, .05, .47), (.12, .13, .12), c, "gloss", 14, 9), ell(q, (0, .09, .18), (.10, .10, .16), GEEL, "gloss", 12, 7)
    q.lathe([(.0, 0), (.055, .02), (.045, .09), (0, .13)], "gloss", "#ffd76a", 8, (0, .19, .40)), q.cyl((0, -.10, .10), (0, -.34, -.22), .06, "gloss", BLAUW, 7, .02)
    for e in (-1, 1):
        ell(q, (e * .13, -.03, .21), (.04, .12, .18), "#2f9f5a", "gloss", 10, 7), oog(q, e * .07, .13, .51, .042)
    p.put(q, [(x, y, z)], yaw, s)


def hofschip():
    R = 11.6
    g = perk("HofSchip", R, 1505, "#49a7d6", "rubber", steen="#f0e2c0", bloemen=("#ffffff", "#8fe0ff", "#ffffff"))
    p, rng = g.p, g.rng
    CX, CY = 0., -11.6
    # rings of surf round it, a small beach with a palm
    for f, c in ((1.10, "#8fd0ec"), (1.22, "#6fbfe4")):
        A = np.linspace(0, 2 * PI, 60)
        p.pipe([(CX + 8.0 * f * math.cos(a) * (1 + .02 * math.sin(9 * a)), CY + 3.0 * f * 1.12 * math.sin(a) * (1 + .05 * math.sin(7 * a)), .062) for a in A], .06, "rubber", c, 5, loop=False)
    # the hull: stations along x, the bow to the right
    xs = np.linspace(-7.6, 8.2, 44)
    u = (xs + 7.6) / 15.8
    breed = np.interp(u, [0, .05, .25, .55, .78, .92, 1.], [2.0, 2.25, 2.62, 2.66, 2.05, .95, .05])
    dek_ = np.interp(u, [0, .30, .55, .80, 1.], [3.55, 2.45, 2.28, 2.62, 3.35])
    V = np.linspace(0, 1, 13)
    def punt(i, v, e, d=0.):
        w = breed[i] * (.52 + .48 * min(1., v * 1.5) ** .6) * (1 - .06 * max(0, v - .7) / .3) + d
        return (CX + xs[i] + (.55 * (v - .5) if i == len(xs) - 1 else .0), CY + e * w, .02 + dek_[i] * v)
    plank = ("#a8683a", "#b8743f", "#9a5e34")
    for e in (-1, 1):
        G = np.array([[punt(i, v, e) for v in V] for i in range(len(xs))])
        C = np.array([[rgb(ROOD if j == 9 else WIT if j == 10 else plank[(j + i // 5) % 3]) for j in range(12)] for i in range(len(xs) - 1)])
        p.sheet(G, "wood", C, None, True, flip=e > 0)
        p.sheet(np.array([[punt(i, v, e, -.14) for v in V[6:]] for i in range(len(xs))]), "wood", "#8a5630", None, True, flip=e < 0)
        p.sweep(np.array([punt(i, 1., e, -.07) for i in range(len(xs))]), rect(-.13, .13, -.05, .08), "gloss", GEEL, up=(0, 0, 1))
    achter = np.array([[punt(0, v, e) for v in V] for e in np.linspace(-1, 1, 9)])
    p.sheet(achter, "wood", np.array([[rgb(ROOD if j == 9 else plank[(j + i) % 3]) for j in range(12)] for i in range(8)]), None, True, flip=True, two=True)
    for k in range(3):                                     # windows in the stern, with a light behind them
        p.box(CX - 7.70, CX - 7.62, CY - 1.35 + k * .95, CY - .55 + k * .95, 1.55, 2.35, "gloss", GEEL, .03), p.box(CX - 7.73, CX - 7.68, CY - 1.27 + k * .95, CY - .63 + k * .95, 1.63, 2.27, "glowpaint", rgb("#ffd98a", .5), 0)
    # decks: the waist, the stern castle, the bow
    zw, za, zb = 1.30, 2.60, 1.95
    def dek(x0, x1, z):
        rij = [(x, float(np.interp(x - CX, xs, breed)) - .16) for x in np.linspace(x0, x1, 14)]
        o = np.array([(x, CY + b) for x, b in rij[::-1]] + [(x, CY - b) for x, b in rij])
        p.plate(o if area(o) > 0 else o[::-1], (), z, .12, "wood", "#d8a868")
        for y in np.arange(-2.4, 2.41, .24):
            xx = [x for x, b in rij if b > abs(y)]
            if len(xx) > 1:
                p.box(xx[0], xx[-1], CY + y - .008, CY + y + .008, z, z + .004, "wood", "#8a5a30", 0)
        for (xa, ba), (xb, bb) in zip(rij[:-1], rij[1:]):
            b = min(ba, bb)
            g.doos(xa, xb, CY - b, CY + b, z, 0., True)
    dek(-7.4, -3.3, za), dek(-3.3, 4.2, zw), dek(4.2, 7.3, zb)
    p.box(CX - 3.36, CX - 3.26, CY - 2.45, CY + 2.45, zw, za, "wood", "#9a5e34", .02), p.box(CX + 4.16, CX + 4.26, CY - 2.0, CY + 2.0, zw, zb, "wood", "#9a5e34", .02)
    for y in (-.9, .9):
        p.box(CX - 3.24, CX - 3.19, CY + y * 1.0 - .42, CY + y + .42, zw + .30, zw + 1.0, "gloss", GEEL, .02), p.box(CX - 3.21, CX - 3.17, CY + y - .35, CY + y + .35, zw + .37, zw + .93, "glowpaint", rgb("#ffcf7a", .5), 0)
    # the boards that keep him in, and the gap for the gangway in the middle of the street side
    for (a, b) in zip(range(0, len(xs) - 1), range(1, len(xs))):
        xa, xb = CX + xs[a], CX + xs[b]
        w = float(min(breed[a], breed[b]))
        top = float(max(dek_[a], dek_[b])) + .06
        for e in (-1, 1):
            if e > 0 and xb > -.75 and xa < .75:
                continue
            if w > .3:
                g.doos(xa, xb, *sorted((CY + e * (w - .20), CY + e * (w + .06))), top, 0.)
    g.doos(CX - 7.75, CX - 7.45, CY - 2.0, CY + 2.0, 3.6, 0.)
    # stairs between the decks
    for k in range(5):
        z = zw + (za - zw) * (k + 1) / 5
        x = CX - 3.3 + .30 * (4 - k) + .15
        for yy in (1.65,):
            p.box(x - .16, x + .16, CY + yy - .55, CY + yy + .55, z - .07, z, "wood", "#c8935a", .015), g.doos(x - .16, x + .16, CY + yy - .6, CY + yy + .6, z, zw, True)
    for k in range(2):
        z, x = zw + (zb - zw) * (k + 1) / 3, CX + 3.62 + .30 * k + .15
        p.box(x - .16, x + .16, CY - 1.1, CY + 1.1, z - .3, z, "wood", "#c8935a", .02), g.doos(x - .16, x + .16, CY - 1.1, CY + 1.1, z, zw, True)
    # the gangway, from the grass over the side
    y0, y1 = CY + 6.1, CY + 2.45
    n = 9
    for k in range(n):
        y = y0 + (y1 - y0) * (k + .5) / n
        z = .05 + (2.02 - .05) * (k + 1) / n
        p.box(-.62, .62, y - .22, y + .22, z - .07, z, "wood", ("#d8a868", "#c8935a")[k % 2], .015), g.doos(-.62, .62, y - .22, y + .22, z, 0., True)
    for e in (-.66, .66):
        p.cyl((e, y0, .06), (e, y1, 1.96), .06, "wood", "#9a5e34", 8), p.pipe(curve([(e, y0, 1.0), (e, (y0 + y1) / 2, 1.75), (e, y1, 2.9)], 12), .03, "fabric", "#e8d8a8", 6)
        p.cyl((e, y0, .05), (e, y0, 1.05), .055, "wood", "#9a5e34", 8), p.cyl((e, y1, 1.9), (e, y1, 2.95), .055, "wood", "#9a5e34", 8)
    p.box(-.70, .70, y1 - .45, y1 + .05, 1.90, 2.02, "wood", "#d8a868", .02), g.doos(-.70, .70, y1 - .50, y1 + .06, 2.02, 0., True)
    for e in (-1, 1):                                      # no slit between the steps and the side of the ship
        g.doos(min(e * .58, e * 1.04), max(e * .58, e * 1.04), y1 - .05, y1 + .27, 2.02, 0., True)
    for k in range(2):                                     # and inside down again
        z, y = 2.02 - .24 * (k + 1), y1 - .62 - .30 * k
        p.box(-.62, .62, y - .16, y + .16, zw, z, "wood", "#c8935a", .02), g.doos(-.62, .62, y - .16, y + .16, z, zw, True)
    # two masts with bellied striped sails, a crow's nest with a teddy bear, the flag
    def mast(x, h, sz):
        p.lathe([(.20, 0), (.17, h * .6), (.09, h)], "wood", "#8a5a34", 14, (CX + x, CY, zw)), g.doos(CX + x - .2, CX + x + .2, CY - .2, CY + .2, zw + h, zw)
        for z0, z1, b0, b1 in sz:
            p.cyl((CX + x + .12, CY - b1 - .3, zw + z1), (CX + x + .12, CY + b1 + .3, zw + z1), .07, "wood", "#9a6a3c", 9), p.cyl((CX + x + .12, CY - b0 - .3, zw + z0), (CX + x + .12, CY + b0 + .3, zw + z0), .07, "wood", "#9a6a3c", 9)
            G = np.array([[(CX + x + .16 + .95 * math.sin(PI * v) ** .8 * (1 - .35 * t * t), CY + t * (b0 + (b1 - b0) * v), zw + z0 + (z1 - z0) * v) for t in np.linspace(-1, 1, 17)] for v in np.linspace(0, 1, 13)])
            C = np.array([[rgb(ROOD if (j // 2) % 2 else WIT) for j in range(16)] for i in range(12)])
            p.sheet(G, "fabric", C, None, two=True)
    mast(-1.6, 9.2, ((2.7, 5.1, 2.5, 2.1), (5.4, 7.2, 1.9, 1.45))), mast(3.0, 7.0, ((2.7, 4.9, 1.9, 1.55),))
    kz = zw + 7.55
    p.lathe([(.35, 0), (.62, .10), (.72, .62), (.78, .66), (.70, .70), (.60, .18), (0, .14)], "wood", "#a8683a", 18, (CX - 1.6, CY, kz)), p.pipe([(CX - 1.6 + .74 * math.cos(a), CY + .74 * math.sin(a), kz + .40) for a in np.arange(18) * PI / 9], .04, "gloss", GEEL, 6, loop=True)
    vlaggetje(p, CX - 1.6, CY, zw + 8.6, 2.6, (BLAUW, WIT, ROOD), 1.6)
    beer = Part()
    ell(beer, (0, 0, .28), (.24, .21, .28), "#b8743f", "gloss", 14, 9), ell(beer, (0, .03, .70), (.21, .19, .19), "#b8743f", "gloss", 14, 9), ell(beer, (0, .20, .65), (.09, .08, .07), "#f0d0a0", "gloss", 10, 7)
    for e in (-1, 1):
        ell(beer, (e * .16, 0, .88), (.07, .05, .07), "#b8743f", "gloss", 9, 6), beer.ball((e * .08, .19, .75), .026, "gloss", "#14161c", 7, 5)
    ell(beer, (0, .02, .84), (.22, .20, .10), ROOD, "gloss", 14, 6), beer.ball((0, .275, .67), .025, "gloss", "#14161c", 7, 5)
    p.put(beer, [(CX - 1.35, CY + .15, kz + .20)], -.8, 1.15)
    for e in (-1, 1):                                      # shrouds like nets
        for x, zt_ in ((-1.6, 6.9), (3.0, 5.2)):
            i = [int(np.argmin(abs(xs - (x + d_)))) for d_ in (-.75, -.25, .25, .75)]
            voeten = [np.array([CX + x + d_, CY + e * (breed[j] - .05), dek_[j]]) for d_, j in zip((-.75, -.25, .25, .75), i)]
            top_ = np.array([CX + x, CY + e * .16, zw + zt_])
            for v in voeten:
                p.cyl(tuple(v), tuple(top_), .02, "fabric", "#d9c59a", 5)
            for t in np.linspace(.06, .82, 12):
                a_, b_ = voeten[0] + (top_ - voeten[0]) * t, voeten[-1] + (top_ - voeten[-1]) * t
                p.cyl(tuple(a_), tuple(b_), .014, "fabric", "#d9c59a", 4)
    p.cyl((CX + 7.6, CY, 3.1), (CX + 10.4, CY, 4.35), .10, "wood", "#8a5a34", 10, .06)          # bowsprit and a figurehead: a unicorn's cheerful cousin, a seahorse
    zee = [(CX + 8.45, CY, 1.35), (CX + 8.75, CY, 1.75), (CX + 8.55, CY, 2.35), (CX + 8.75, CY, 2.85), (CX + 9.05, CY, 3.02)]
    lijf(p, zee, [.10, .22, .30, .22, .19], GEEL, n=26, seg=16), p.cyl((CX + 9.10, CY, 3.0), (CX + 9.55, CY, 2.86), .09, "gloss", GEEL, 10, .07)
    for e in (-1, 1):
        oog(p, CX + 9.05, CY + e * .16, 3.10, .075, 0. if e > 0 else PI)
    for k in range(6):
        p.cyl((CX + 8.62 - .02 * k, CY, 3.18 - .22 * k), (CX + 8.32 - .03 * k, CY, 3.30 - .22 * k), .07, "gloss", ORANJE, 6, .01)
    # the wheel, a parrot on it, a treasure, lanterns, barrels
    hx, hz = CX - 5.2, za
    p.cyl((hx, CY, hz), (hx, CY, hz + 1.0), .10, "wood", "#8a5a34", 10), g.doos(hx - .25, hx + .25, CY - .5, CY + .5, hz + 1.2, hz)
    p.pipe([(hx + .16, CY + .52 * math.cos(a), hz + 1.0 + .52 * math.sin(a)) for a in np.arange(24) * PI / 12], .045, "wood", "#c8935a", 8, loop=True)
    for k in range(8):
        a = k * PI / 4
        p.cyl((hx + .16, CY, hz + 1.0), (hx + .16, CY + .74 * math.cos(a), hz + 1.0 + .74 * math.sin(a)), .025, "wood", "#c8935a", 7), p.ball((hx + .16, CY + .74 * math.cos(a), hz + 1.0 + .74 * math.sin(a)), .045, "gloss", GEEL, 8, 6)
    p.cyl((hx - .05, CY, hz + 1.0), (hx + .24, CY, hz + 1.0), .09, "gloss", GEEL, 12)
    papegaai(p, CX - 3.35, CY - 1.9, za + .92, -.5, 1.2), papegaai(p, CX + 4.3, CY + 1.75, zb + .85, .3, 1.1, "#2f7fd0")
    hekje(g, [(CX - 3.35, CY - 2.35), (CX - 3.35, CY + .95)], za, .88, "#a8683a", GEEL, .66), hekje(g, [(CX + 4.25, CY + 1.15), (CX + 4.25, CY + 1.95)], zb, .8, "#a8683a", GEEL, .6), hekje(g, [(CX + 4.25, CY - 1.95), (CX + 4.25, CY - 1.15)], zb, .8, "#a8683a", GEEL, .6)
    telescoop(p, CX + 6.0, CY + .3, zb, -PI / 2, .95), g.doos(CX + 5.8, CX + 6.2, CY + .1, CY + .5, zb + 1.1, zb)
    for x, y, z in ((2.0, -1.75, zw), (1.45, -1.95, zw), (-6.6, 1.3, za)):
        p.lathe([(.24, 0), (.31, .18), (.33, .38), (.31, .58), (.24, .76), (0, .76)], "wood", "#a8703c", 16, (CX + x, CY + y, z))
        for h in (.14, .62):
            p.pipe([(CX + x + .292 * math.cos(a), CY + y + .292 * math.sin(a), z + h) for a in np.arange(16) * PI / 8], .022, "steel", "#6a7278", 5, loop=True)
        g.doos(CX + x - .3, CX + x + .3, CY + y - .3, CY + y + .3, z + .76, z)
    for k in range(9):                                     # apples in the open one
        ell(p, (CX + 1.45 + .13 * math.cos(k * 2.4), CY - 1.95 + .13 * math.sin(k * 2.4), zw + .80 + .03 * (k % 3)), (.07, .07, .07), (ROOD, "#8fc83a")[k % 2], "gloss", 9, 6)
    # a slide from the stern castle over the side, and a plank over a pit of balls
    l = np.array(buig([(CX - 5.9, CY - 1.55, za + .06), (CX - 5.95, CY - 2.35, za + .02), (CX - 5.6, CY - 3.7, za - .55), (CX - 4.4, CY - 5.2, za - 1.20), (CX - 2.6, CY - 6.0, .85), (CX - .8, CY - 6.2, .45), (CX + .6, CY - 6.2, .34)], 90))
    goot(p, l, .56, ORANJE, GEEL, grond=lambda x, y: .05 if y < CY - 3.2 else 9.), glij(g, l, 22)
    g.dozen = [b for b in g.dozen if not (b[6] is False and b[2] < CY - 2.1 and b[3] < CY - 1.7 and b[0] < CX - 5.2 and b[1] > CX - 6.7)]
    bx, by = CX + 4.6, CY + 5.0                            # the pit of balls, and the plank above it
    A = np.arange(28) * PI / 14
    p.lathe([(1.75, 0), (1.80, .44), (1.72, .50), (1.60, .44), (1.55, .10)], "gloss", GEEL, 30, (bx, by, .05), squash=.86), p.plate(np.column_stack([bx + 1.56 * np.cos(A), by + 1.34 * np.sin(A)]), (), .30, .0, "rubber", "#2f7fd0")
    for k in range(230):
        a, r_ = k * 2.39996, 1.44 * math.sqrt((k + .5) / 230)
        p.ball((bx + r_ * math.cos(a), by + .86 * r_ * math.sin(a), .36 + .05 * math.sin(k * 1.9) + .07 * (1 - r_ / 1.5)), .115, "gloss", (ROOD, GEEL, BLAUW, GROEN, ROZE, WIT)[k % 6], 9, 6)
    for e in (-1, 1):
        g.doos(bx - 1.8, bx + 1.8, *sorted((by + e * 1.35, by + e * 1.58)), .50), g.doos(*sorted((bx + e * 1.60, bx + e * 1.83)), by - 1.4, by + 1.4, .50)
    g.doos(bx - 1.6, bx + 1.6, by - 1.35, by + 1.35, .40, 0., True)
    x_ = CX + 4.75
    p.box(x_ - .34, x_ + .34, CY + 1.55, by - .1, zb + .55, zb + .64, "wood", "#d8a868", .02), g.doos(x_ - .36, x_ + .36, CY + 1.45, by - .1, zb + .64, zb + .30, True)
    p.box(x_ - .4, x_ + .4, CY + .95, CY + 1.55, zb, zb + .34, "wood", "#c8935a", .02), g.doos(x_ - .4, x_ + .4, CY + .95, CY + 1.50, zb + .34, zb, True)
    p.cyl((x_, CY + 2.2, 1.2), (x_, CY + 3.4, zb + .54), .07, "wood", "#8a5a34", 8)
    # an island with a palm and a chest, and crabs
    ix, iy = -7.4, -4.4
    ell(p, (ix, iy, .02), (2.3, 1.9, .42), "#f0d89a", "stone", 30, 8), g.doos(ix - 1.3, ix + 1.3, iy - 1.0, iy + 1.0, .30, 0., True)
    from verre2 import palm_
    palm_(p, ix - .5, iy + .3, .30, 4.4, rng), g.doos(ix - .7, ix - .3, iy + .1, iy + .5, 3.)
    kx, ky = ix + .75, iy - .2
    p.box(kx - .42, kx + .42, ky - .28, ky + .28, .34, .74, "wood", "#8a5a34", .03), p.box(kx - .44, kx + .44, ky - .50, ky - .22, .70, 1.16, "wood", "#9a6a3c", .06, R=rotx(-.35))
    for x in (-.27, .27):
        p.box(kx + x - .04, kx + x + .04, ky - .30, ky + .30, .33, .76, "gloss", GEEL, .01)
    for k in range(34):
        a, r_ = k * 2.4, .32 * math.sqrt(k / 34)
        ell(p, (kx + r_ * 1.1 * math.cos(a), ky + r_ * .72 * math.sin(a), .75 + .10 * (1 - k / 34)), (.065, .065, .02), GEEL if k % 6 else (ROOD, "#4fc0e8", "#5ac85a")[k % 3], "gloss", 8, 4, R=rotx(rng.uniform(-.5, .5)))
    g.doos(kx - .45, kx + .45, ky - .35, ky + .35, .9)
    for x, y, a in ((-5.3, -3.2, .4), (7.0, -4.4, -.5), (-8.8, -7.2, 1.0)):
        q = Part()
        ell(q, (0, 0, .20), (.32, .22, .16), ORANJE, "gloss", 16, 9)
        for e in (-1, 1):
            oog(q, e * .11, .14, .42, .07), q.cyl((e * .11, .12, .28), (e * .11, .13, .38), .025, "gloss", ORANJE, 6), ell(q, (e * .46, .20, .26), (.13, .10, .11), ORANJE, "gloss", 12, 8)
            for j in range(3):
                q.pipe([(e * .26, -.10 + .09 * j, .16), (e * .44, -.14 + .12 * j, .20), (e * .52, -.16 + .14 * j, .0)], .025, "gloss", tone(ORANJE, .85), 5)
        p.put(q, [(x, y, .06)], a, 1.25)
    padje(p, [(0, -.6), (0, -5.0)], 2, "#f0dca8", rng)
    g.speel("Honk", CX - 6.3, CY - .9, za, 0., 1., -5), g.speel("Honk", CX + 6.3, CY - .6, zb, 0., 1., 3)
    lantaarn(g, -3.4, -2.0, col="#8a5a34"), lantaarn(g, 8.6, -7.4, col="#8a5a34"), lantaarn(g, 3.2, -20.8, col="#8a5a34"), lantaarn(g, -9.6, -13.4, col="#8a5a34")
    for x, y, z in ((-7.2, 0., za + 1.75), (-3.3, 2.2, za + 1.2)):
        p.cyl((CX + x, CY + y, z - .9), (CX + x, CY + y, z - .15), .04, "gloss", GEEL, 7), p.lathe([(.05, -.02), (.15, .04), (.17, .16), (.13, .34), (.05, .40)], "glow", rgb("#ffc870", .5), 10, (CX + x, CY + y, z - .15)), g.lamp(CX + x, CY + y, z + .1, 170., "#ffc070")
    g.lamp(CX + 1., CY, zw + 2.4, 200., "#ffd9a0")
    g.top = (CX - 4.4, CY + .2, za, 0.)
    g.mens(1, 4.2, -3.0, (0, -11.0), "Cheer"), g.mens(0, -1.8, -2.6, (0, -11.0), "Photo")
    g.bek("Bell", CX - 1.6, CY, zw + 8.2)
    return g.klaar()


# ------------------------------------------------------------------ 6: the octopus: two arms are slides, one is a stair, one holds a swing
def hofoctopus():
    R = 11.2
    g = perk("HofOctopus", R, 1506, "#f2dca6", "stone", steen="#fff2d8", bloemen=("#ff8fc0", "#ffffff", "#8fe0ff"))
    p, rng = g.p, g.rng
    M = np.array([0., -R - .3])
    roze, licht = "#ff6f9c", "#ffc2d2"
    zd, Rk = 2.75, 3.05
    # its head: a big ball on a stem; round its neck runs a ring of planks
    p.lathe([(2.35, 0), (2.20, .7), (2.02, 1.6), (1.95, 2.4), (2.10, 3.0), (2.42, 3.7), (2.55, 4.5), (2.42, 5.3), (1.98, 6.05), (1.25, 6.55), (.55, 6.75), (0, 6.78)], "gloss", roze, 48, (*M, .04))
    for k in range(26):
        a, h = k * 2.4, 4.4 + 1.9 * (k / 26)
        w = np.interp(h, [4.5, 5.3, 6.05, 6.55], [2.55, 2.42, 1.98, 1.25])
        if math.sin(a) > .35 and h < 5.6:
            continue
        ell(p, (M[0] + w * .985 * math.cos(a), M[1] + w * .985 * math.sin(a), h), (.20 + .06 * (k % 3),) * 3, licht, "gloss", 12, 7)
    for e in (-1, 1):
        a = PI / 2 - e * .40
        oog(p, M[0] + 2.30 * math.cos(a), M[1] + 2.30 * math.sin(a), 4.55, .62, -e * .40, (-.10 * e, -.16), "#7a4fd0")
        ell(p, (M[0] + 2.25 * math.cos(a), M[1] + 2.25 * math.sin(a), 4.92), (.66, .56, .36), roze, "gloss", 18, 8)
        a = PI / 2 - e * .72
        ell(p, (M[0] + 2.36 * math.cos(a), M[1] + 2.36 * math.sin(a), 3.86), (.24, .24, .17), "#ff4f86", "gloss", 14, 8)
    p.pipe(curve([(M[0] + 2.40 * math.sin(v), M[1] + 2.40 * math.cos(v), 3.80 - .34 * math.cos(v * 2.6)) for v in np.linspace(-.46, .46, 9)], 24), .075, "gloss", "#b8305c", 8)
    p.lathe([(.98, 0), (1.02, .06), (.95, .12)], "gloss", GEEL, 28, (M[0], M[1], 6.42)), p.lathe([(.90, 0), (.86, .55), (.94, 1.15), (0, 1.15)], "gloss", BLAUW, 28, (M[0], M[1], 6.50)), p.lathe([(1.45, 0), (1.42, .07), (0, .07)], "gloss", BLAUW, 30, (M[0], M[1], 6.46)), p.pipe([(M[0] + .90 * math.cos(a), M[1] + .90 * math.sin(a), 6.72) for a in np.arange(26) * PI / 13], .07, "gloss", GEEL, 7, loop=True)
    for r, z0, z1 in ((2.35, 0, 1.4), (2.05, 1.0, 3.4), (2.5, 3.0, 6.0)):
        for hx, hy in ((r * .92, r * .4), (r * .4, r * .92), (r * .71, r * .71)):
            g.doos(M[0] - hx, M[0] + hx, M[1] - hy, M[1] + hy, z1, z0)
    # the ring: 2.0 to 3.4 m from its middle
    o, i_ = circle(*M, 3.45, 48), circle(*M, 1.98, 36)
    p.plate(o, (i_,), zd, .16, "wood", "#e8b878")
    for k in range(48):
        a = k * PI / 24
        q = np.array([math.cos(a), math.sin(a)])
        p.cyls([(*(M + q * 2.02), zd + .001)], [(*(M + q * 3.42), zd + .001)], .007, "wood", "#9a6a3c", 4)
    p.pipe([(*v, zd - .08) for v in o], .10, "gloss", GEEL, 8, loop=True)
    for k in range(24):
        a = (k + .5) * PI / 12
        c, s = math.cos(a), math.sin(a)
        r0, r1 = 1.95, 3.42
        pts = [(r * math.cos(b), r * math.sin(b)) for r in (r0, r1) for b in (a - PI / 24, a + PI / 24)]
        g.doos(M[0] + min(q[0] for q in pts), M[0] + max(q[0] for q in pts), M[1] + min(q[1] for q in pts), M[1] + max(q[1] for q in pts), zd, zd - .25, True)
    armen = np.radians([118, 62, 12, -28, -72, -112, 208, 166])
    zuig = lambda c, r, n_: None
    openingen = []
    def arm(l, r0, r1, n=70, onder=True):
        l_, r_, zij, op = lijf(p, l, np.interp(np.linspace(0, 1, 24), [0, .35, 1], [r0, (r0 + r1) / 2 + .06, r1]), lambda i, a: roze, n=n, seg=20, buik=licht)
        if onder:
            s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(l_, axis=0), axis=1))])
            for v in np.arange(.5, s[-1] - .1, .42):
                k = int(np.searchsorted(s, v))
                for e in (-1, 1):
                    a = -PI / 2 + e * .62
                    c = l_[k] + zij[k] * r_[k] * math.cos(a) + op[k] * r_[k] * math.sin(a)
                    ell(p, tuple(c), (r_[k] * .30,) * 3, "#fff2f0", "gloss", 9, 6)
        return l_, r_
    # arm 1 (front left): a stair; steps along its back
    P = lambda a, r, z: (float(M[0] + r * math.cos(a)), float(M[1] + r * math.sin(a)), z)
    a = armen[0]
    st = [P(a + .95, 8.6, .05), P(a + .80, 7.4, .55), P(a + .52, 6.0, 1.35), P(a + .22, 4.7, 2.15), P(a, 3.4, zd)]
    l = np.array(buig(st, 90))
    n = 11
    arm([tuple(v - [0, 0, .62 + .0]) for v in l[4::9]] + [P(a - .05, 2.2, zd - .7)], .40, .62) if False else arm([(v[0], v[1], max(.18, v[2] - .50)) for v in l[2::9]] + [P(a - .03, 2.1, zd - .75)], .30, .72)
    treetjes(g, [tuple(v) for v in l[::11]] + [tuple(l[-1])], 11, 1.35, (GEEL, ORANJE), .12, dicht=False)
    s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(l[:, :2], axis=0), axis=1))])
    for e in (-1, 1):                                      # a rope at both sides
        t = unit(np.gradient(l[:, :2], axis=0))
        zz = np.column_stack([-t[:, 1], t[:, 0]]) * e * .74
        h = [(l[k][0] + zz[k][0], l[k][1] + zz[k][1], l[k][2] + .92) for k in range(4, 90, 14)]
        p.pipe(curve(h, 30), .035, "fabric", "#fff2d8", 7)
        for v in h:
            p.cyl((v[0], v[1], v[2] - 1.0), v, .04, "gloss", WIT, 8), p.ball(v, .065, "gloss", ORANJE, 9, 6)
    openingen.append((a, .25))
    # arms 2 and 5: slides, one steep and one that winds
    for a, st, c in ((armen[1], [(0, 3.2, zd + .02), (-.02, 4.2, zd - .30), (-.08, 5.6, 1.35), (-.20, 7.0, .60), (-.34, 8.2, .36), (-.40, 9.0, .34)], GEEL),):
        l = np.array(buig([P(a + da, r, z) for da, r, z in st], 80))
        goot(p, l, .56, c, WIT), glij(g, l, 20), openingen.append((a, .22))
        arm([(v[0], v[1], max(.20, v[2] - .42)) for v in l[2:-4:8]], .62, .26)
        for k in range(8, 60, 6):
            if l[k][2] > .9:
                g.doos(l[k][0] - .5, l[k][0] + .5, l[k][1] - .5, l[k][1] + .5, float(l[k][2] - .15), 0.)
    # the other arms: arches to run under, curls, one that holds up a drum of its own, one with an umbrella
    a = armen[2]
    arm([P(a, 2.0, 1.2), P(a, 3.4, 2.5), P(a - .05, 5.2, 2.75), P(a - .12, 7.0, 1.75), P(a - .18, 8.3, .40), P(a - .12, 9.3, .28), P(a - .02, 9.8, .62), P(a + .03, 9.4, .95)], .70, .16)
    q = P(a - .18, 8.3, 0)
    g.doos(q[0] - .5, q[0] + .5, q[1] - .5, q[1] + .5, 1.0)
    a = armen[3]
    arm([P(a, 2.0, .9), P(a, 3.8, 1.0), P(a - .05, 5.4, 2.3), P(a - .05, 6.2, 3.6), P(a - .02, 6.3, 4.7)], .66, .20)
    q = P(a - .02, 6.3, 0)
    A = np.linspace(0, 2 * PI, 25)                         # an umbrella with stripes
    C_ = np.array([[rgb(ROOD if j // 2 % 2 else WIT) for j in range(24)] for i in range(4)])
    p.sheet(np.array([[(q[0] + r * math.cos(t), q[1] + r * math.sin(t), z) for t in A] for r, z in ((2.0, 4.75), (1.6, 5.10), (1.0, 5.42), (.45, 5.60), (.03, 5.68))]), "fabric", C_, None, True, two=True)
    p.cyl((q[0], q[1], 4.5), (q[0], q[1], 5.75), .05, "gloss", WIT, 8), p.ball((q[0], q[1], 5.80), .10, "gloss", GEEL, 10, 7)
    q2 = P(a, 4.0, 0)
    g.doos(q2[0] - .6, q2[0] + .6, q2[1] - .6, q2[1] + .6, 1.5), g.doos(q[0] - .35, q[0] + .35, q[1] - .35, q[1] + .35, 4.2, 1.8)
    zitkussen(p, q[0] + .9, q[1] - .3, .05, GEEL, .34), zitkussen(p, q[0] - .1, q[1] - 1.0, .05, BLAUW, .34), zitkussen(p, q[0] - .8, q[1] + .55, .05, GROEN, .32)
    a = armen[4]
    arm([P(a, 2.0, .8), P(a, 3.6, .75), P(a + .08, 5.4, .55), P(a + .25, 7.0, .42), P(a + .45, 8.0, .34), P(a + .60, 7.6, .32), P(a + .62, 6.7, .34)], .66, .15)
    for r_, da in ((2.8, 0), (3.8, 0), (4.8, .05), (5.8, .12)):
        q = P(a + da, r_, 0)
        g.doos(q[0] - .55, q[0] + .55, q[1] - .55, q[1] + .55, 1.1, 0., True)
    a = armen[5]                                           # two arms hold a rainbow between them
    b = armen[6]
    for v, d in ((a, -1), (b, 1)):
        arm([P(v, 2.0, .9), P(v, 3.6, 1.0), P(v, 5.0, 1.0), P(v, 6.4, 1.6), P(v, 7.0, 2.6)], .66, .22)
        for r_ in (2.8, 3.8, 4.8, 5.8):
            q = P(v, r_, 0)
            g.doos(q[0] - .5, q[0] + .5, q[1] - .5, q[1] + .5, 1.5)
    A_, B_ = np.array(P(a, 7.0, 2.55)), np.array(P(b, 7.0, 2.55))
    for k, c in enumerate(("#e8362f", "#ff8a2e", "#ffd23f", "#4fb85a", "#3f8fe0", "#8f5fd0")):
        m = (A_ + B_) / 2
        L_ = np.linalg.norm(B_ - A_) / 2
        d = unit(B_ - A_)
        p.pipe([tuple(m + d * -math.cos(t) * (L_ + .28 - k * .11) + np.array([0, 0, math.sin(t) * (L_ * .62 + .28 - k * .11)])) for t in np.linspace(.03, PI - .03, 26)], .058, "gloss", c, 8)
    a = armen[7]
    arm([P(a, 2.0, 1.0), P(a, 3.2, 2.2), P(a + .05, 4.8, 3.0), P(a + .12, 6.4, 2.6), P(a + .16, 7.4, 1.4), P(a + .15, 8.0, .45), P(a + .06, 8.7, .26), P(a - .04, 8.6, .40)], .68, .17)
    q = P(a + .15, 8.0, 0)
    g.doos(q[0] - .45, q[0] + .45, q[1] - .45, q[1] + .45, 1.2)
    # the railing of the ring, open at the stair and the slide
    hoek = np.linspace(0, 2 * PI, 49)
    rij = []
    for t in list(hoek) + [None]:
        if t is not None and all(abs((t - q + PI) % (2 * PI) - PI) > b for q, b in openingen):
            rij.append((M[0] + 3.36 * math.cos(t), M[1] + 3.36 * math.sin(t)))
            continue
        if len(rij) > 1:
            hekje(g, rij[::2] + ([rij[-1]] if len(rij) % 2 == 0 else []), zd, .85, WIT, "#4fb8d8", 1.0)
        rij = []
    # shells and starfish on the sand
    for k in range(16):
        a, r_ = k * 2.4 + .3, 5.0 + 4.6 * ((k * .618) % 1)
        ster(p, M[0] + r_ * math.cos(a), M[1] + r_ * math.sin(a), .085, .26 + .10 * (k % 3), (ORANJE, "#ff8fb0", GEEL)[k % 3], .05, k)
    x, y = P(armen[5] - .37, 5.6, 0)[:2]
    g.speel("Swing", *P((armen[5] + armen[6] + 2 * PI) / 2 if armen[6] < 0 else (armen[5] + 2 * PI + armen[6]) / 2, 6.6, .05), 0., .9, 0) if False else None
    g.speel("Drum", *P(armen[2] - .62, 7.6, .05), 0., .90, 0), g.speel("Drum", *P(armen[2] - .33, 5.9, .05), 0., .66, 5), g.speel("Shell", *P(armen[7] - .52, 7.4, .05), 0., 1., 0), g.speel("Jelly", *P(armen[4] - .42, 6.4, .05), 0., .85, 3)
    padje(p, [(0, -.6), (-.2, -4.0)], 3, "#ffffff", rng)
    lantaarn(g, 2.4, -1.6, col="#7a4fd0"), lantaarn(g, 9.4, -15.0, col="#7a4fd0"), lantaarn(g, -4.4, -20.8, col="#7a4fd0"), lantaarn(g, -9.8, -8.4, col="#7a4fd0")
    g.lamp(M[0] - 1.6, M[1] + 3.6, zd + 1.9, 200., "#ffd0e0"), g.lamp(M[0] + 2.6, M[1] - 2.4, zd + 1.8, 180., "#ffd0e0")
    g.top = (float(M[0]), float(M[1]) - 2.75, zd, 0.)
    g.mens(1, 1.5, -2.6, (0, -11.0), "Dance"), g.mens(0, -2.6, -2.4, (0, -11.0), "Clap")
    g.bek("Bubbles", M[0], M[1], 6.8)
    return g.klaar()


# ------------------------------------------------------------------ 7: an elephant: its trunk is the slide (a small garden)
def hofolifant():
    R = 8.6
    g = perk("HofOlifant", R, 1507, "#86bf50", steen="#d8cab0", bloemen=("#ffd23f", "#ffffff", "#ff8a2e"))
    p, rng = g.p, g.rng
    gr, dg, X, Y = "#8fa2b8", "#7488a0", .6, -9.4
    # it stands square to the street, its head to the left; a rug with tassels and a basket on its back
    B = np.array([X + .4, Y])
    ell(p, (B[0], B[1], 2.55), (2.55, 1.62, 1.55), gr, "gloss", 36, 20)
    for sx in (-1, 1):
        for sy in (-1, 1):
            x, y = B[0] + sx * 1.42, B[1] + sy * .92
            p.lathe([(.62, 0), (.66, .12), (.58, .45), (.56, 1.3), (.62, 2.2)], "gloss", gr, 22, (x, y, .04)), g.doos(x - .6, x + .6, y - .6, y + .6, 2.0)
            for k in range(4):
                a = -PI / 2 * (sy < 0) + (PI / 2 if sy > 0 else 0) + (k - 1.5) * .42 if False else (PI if sx < 0 else 0) * 0 + PI + (k - 1.5) * .45
                ell(p, (x + .60 * math.cos(a), y + .60 * math.sin(a), .16), (.12, .12, .13), WIT, "gloss", 10, 6)
    g.doos(B[0] - 2.4, B[0] + 1.45, B[1] - 1.45, B[1] + 1.45, 3.9, 1.6, True), g.doos(B[0] + 1.45, B[0] + 2.3, B[1] - 1.1, B[1] + 1.1, 2.9, 1.4, True)
    p.pipe(curve([(B[0] + 2.45, B[1], 2.9), (B[0] + 2.95, B[1] + .05, 2.4), (B[0] + 2.98, B[1] + .15, 1.7)], 10), .09, "gloss", gr, 9), ell(p, (B[0] + 2.98, B[1] + .17, 1.55), (.14, .14, .26), dg, "gloss", 10, 8)
    A = np.linspace(-1.12, 1.12, 21)                       # the rug
    G = np.array([[(B[0] + x, B[1] + 1.68 * math.sin(a), 2.55 + 1.62 * math.cos(a) * math.sqrt(max(.05, 1 - (x / 2.75) ** 2)) ) for a in A] for x in np.linspace(-1.35, 1.35, 11)])
    C_ = np.array([[rgb(GEEL if i in (0, 9) or j in (0, 19) else (ROOD if (i + j) % 2 else "#c8287a")) for j in range(20)] for i in range(10)])
    p.sheet(G, "fabric", C_, None, True, two=True)
    for i in range(0, 11):
        for j in (0, -1):
            v = G[i, j]
            p.cyl(tuple(v), tuple(v - [0, 0, .24]), .035, "fabric", GEEL, 6, .055)
    zd = 4.22
    planken(p, B[0] - 1.35, B[0] + 1.5, B[1] - 1.2, B[1] + 1.2, zd, rng, "x"), p.box(B[0] - 1.37, B[0] + 1.52, B[1] - 1.22, B[1] + 1.22, zd - .24, zd - .07, "wood", GEEL, .03), g.doos(B[0] - 1.37, B[0] + 1.52, B[1] - 1.22, B[1] + 1.22, zd, zd - .4, True)
    for sx in (-1.28, 1.43):
        for sy in (-1.13, 1.13):
            p.cyl((B[0] + sx, B[1] + sy, zd), (B[0] + sx, B[1] + sy, zd + 2.0), .06, "gloss", GEEL, 9), g.doos(B[0] + sx - .08, B[0] + sx + .08, B[1] + sy - .08, B[1] + sy + .08, zd + 2., zd)
    top = np.array([B[0] + .075, B[1], zd + 2.95])
    ring_ = [(B[0] + sx, B[1] + sy) for sx, sy in ((-1.55, -1.4), (.07, -1.4), (1.70, -1.4), (1.70, 0), (1.70, 1.4), (.07, 1.4), (-1.55, 1.4), (-1.55, 0))]
    for k in range(8):
        a, b = ring_[k], ring_[(k + 1) % 8]
        V = [np.array([*a, zd + 1.95]), np.array([*b, zd + 1.95])]
        m = [v * .5 + top * .5 - np.array([0, 0, .16]) for v in V]
        p.sheet(np.array([V, m, [top, top]]), "fabric", (ROOD, GEEL)[k % 2], None, True, two=True), p.sheet(np.array([[v - [0, 0, .26] for v in V], V]), "fabric", ("#c8287a", ORANJE)[k % 2], None, True, two=True)
    p.ball(tuple(top + [0, 0, .08]), .13, "gloss", GEEL, 12, 8)
    # its head, ears like sails, kind eyes, tusks of ivory-white candy
    H = np.array([B[0] - 3.0, B[1], 3.15])
    ell(p, tuple(H), (1.12, 1.12, 1.15), gr, "gloss", 28, 16), ell(p, tuple(H + [.75, 0, -.1]), (.95, .85, .95), gr, "gloss", 22, 12), g.doos(H[0] - .9, H[0] + 1.0, H[1] - .95, H[1] + .95, 4.1, 2.0, True)
    for e in (-1, 1):
        o = np.array([(0, .65), (.55, .95), (1.25, .85), (1.62, .25), (1.45, -.55), (.95, -1.15), (.35, -1.0), (0, -.55)])
        from mural import curve as vloei
        o = np.asarray(vloei([tuple(v) for v in o], True, 6))[:, :2]
        q = Part()
        q.plate(o if area(o) > 0 else o[::-1], (), .07, .14, "gloss", gr), q.pipe([(x, y, 0.) for x, y in o], .09, "gloss", gr, 8, loop=True)
        bin_ = o * .74 + [.16, -.02]
        q.plate(bin_ if area(bin_) > 0 else bin_[::-1], (), .085, .0, "gloss", "#f2a8b8"), q.plate(bin_ if area(bin_) < 0 else bin_[::-1], (), -.085, .0, "gloss", "#f2a8b8") if False else None
        # upright, spread to the side and a little forward (to -x)
        U = unit(np.array([-.25, e * 1., 0.]))
        N = np.cross(U, [0, 0, 1.]) * (1 if np.cross(U, [0, 0, 1.])[0] < 0 else -1)
        q2 = Part().put(q, [(0, 0, 0)], scale=np.array([[1., 1., 1.]]))
        M_ = np.column_stack([U, [0, 0, 1.], N])
        p.put(q2, [tuple(H + [.10, e * .82, .15])], R=M_)
        ex = H + np.array([-.86, e * .58, .38])
        oog(p, *ex, .22, PI / 2 + e * -.45, (0, 0), "#5a3a1e")
        ell(p, tuple(ex + [.02, 0, .13]), (.25, .25, .13), dg, "gloss", 14, 7)
        p.pipe(curve([tuple(H + [-.80, e * .52, -.55]), tuple(H + [-1.35, e * .72, -.95]), tuple(H + [-1.75, e * .74, -.75])], 10), .12, "gloss", WIT, 10), ell(p, tuple(H + [-.55, e * .85, -.35]), (.22, .14, .15), "#ff9ab0", "gloss", 12, 7)
    ell(p, tuple(H + [-.15, 0, 1.05]), (.75, .62, .28), ROOD, "gloss", 20, 8), ell(p, tuple(H + [-.35, 0, 1.28]), (.18, .18, .14), GEEL, "gloss", 12, 8)
    # the slide: from the basket, beside its head, along the trunk
    l = np.array(buig([(B[0] - 1.15, B[1] - .1, zd + .02), (B[0] - 2.0, B[1] - .1, zd + .06), (H[0] - .2, H[1] - .05, 4.24), (H[0] - 1.25, H[1], 3.55), (H[0] - 2.0, H[1] + .15, 2.45), (H[0] - 2.55, H[1] + .75, 1.45), (H[0] - 2.55, H[1] + 2.2, .72), (H[0] - 1.9, H[1] + 3.9, .38), (H[0] - 1.1, H[1] + 5.0, .34)], 100))
    l[:, 2] = np.minimum.accumulate(l[:, 2])
    goot(p, l, .55, ROOD, GEEL), glij(g, l, 24)
    lijf(p, [(v[0], v[1], max(.16, v[2] - .46)) for v in l[36:-10:8]], np.interp(np.linspace(0, 1, 16), [0, 1], [.66, .30]), gr, n=50, seg=20)
    for k in range(40, 84, 5):
        if l[k][2] > .8:
            g.doos(l[k][0] - .4, l[k][0] + .4, l[k][1] - .4, l[k][1] + .4, float(l[k][2] - .15), 0.)
    # stairs behind it: a wooden flight with a landing
    n = 15
    x0, x1 = B[0] + 5.3, B[0] + 1.52
    for k in range(n):
        x = x0 + (x1 - x0) * (k + .5) / n
        z = .05 + (zd - .05) * (k + 1) / n
        p.box(x - .15, x + .15, B[1] - .62, B[1] + .62, z - .08, z, "wood", ("#d8a868", "#c8935a")[k % 2], .015), g.doos(x - .15, x + .15, B[1] - .66, B[1] + .66, z, z - .3 if z > 1.9 else 0., True)
    for e in (-.66, .66):
        p.cyl((x0, B[1] + e, .05), (x1, B[1] + e, zd - .14), .06, "gloss", ROOD, 8), p.cyl((x0 - .1, B[1] + e, 1.05), (x1, B[1] + e, zd + .86), .04, "gloss", GEEL, 8)
        for k in (0, 5, 10, 15):
            x, z = x0 + (x1 - x0) * k / n, .05 + (zd - .05) * k / n
            p.cyl((x, B[1] + e, .05), (x, B[1] + e, z + .92), .04, "gloss", GEEL, 7)
    hekje(g, [(B[0] - 1.28, B[1] + .55), (B[0] - 1.28, B[1] + 1.13), (B[0] + 1.43, B[1] + 1.13), (B[0] + 1.43, B[1] + .70)], zd, .85, WIT, "#c8287a", .9), hekje(g, [(B[0] - 1.28, B[1] - .75), (B[0] - 1.28, B[1] - 1.13), (B[0] + 1.43, B[1] - 1.13), (B[0] + 1.43, B[1] - .70)], zd, .85, WIT, "#c8287a", .9)
    zitkussen(p, B[0] + .6, B[1] + .7, zd, "#c8287a", .30), zitkussen(p, B[0] + .6, B[1] - .7, zd, GEEL, .30)
    # a mouse with a flag, a ball, a calf
    from verre3 import olifantje
    olifantje(p, 4.4, -4.2, .05, .9, 1.25), g.doos(3.6, 5.2, -5.0, -3.4, 1.3)
    p.ball((-5.4, -13.2, .62), .58, "gloss", ROOD, 26, 16)
    for a in (0, PI / 2):
        p.pipe([(-5.4 + .585 * math.cos(t) * math.cos(a), -13.2 + .585 * math.cos(t) * math.sin(a), .62 + .585 * math.sin(t)) for t in np.arange(28) * PI / 14], .035, "gloss", WIT, 6, loop=True)
    g.doos(-5.9, -4.9, -13.7, -12.7, 1.2)
    g.speel("Drum", 3.6, -13.6, .05, 0., .85, 0), g.speel("Honk", 1.4, -15.2, .05, 0., 1., -7)
    padje(p, [(0, -.6), (-.3, -4.6)], 2, "#e0d0b0", rng), padje(p, [(8.0, -8.6), (6.6, -9.2)], 2, "#e0d0b0", rng)
    lantaarn(g, 2.3, -1.9, col="#c8287a"), lantaarn(g, -4.6, -14.9, col="#c8287a")
    g.lamp(B[0], B[1], zd + 1.8, 200., "#ffd0a0"), g.lamp(H[0] - 2.2, H[1] + 3.0, 2.0, 120., "#ffe0b0")
    g.top = (float(B[0]) + .2, float(B[1]), zd, 0.)
    g.mens(1, 1.6, -2.4, (0, -8.0), "Hop"), g.mens(0, -2.4, -2.2, (0, -8.0), "Photo")
    g.bek("Shower", H[0] - 2.75, H[1] + .75, 1.9, (-.25, .45, 1.))
    return g.klaar()


def lijst():
    return [("HofDraak", hofdraak), ("HofWalvis", hofwalvis), ("HofDoolhof", hofdoolhof), ("HofTafel", hoftafel), ("HofSchip", hofschip), ("HofOctopus", hofoctopus), ("HofOlifant", hofolifant)]
