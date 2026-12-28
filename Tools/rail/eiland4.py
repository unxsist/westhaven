"""The house of his brother on the green of the valley at home (round eight, step 2): two floors to walk through, a balcony with a slide into the sandpit. Parts Eil<Name>.
x to the right of whoever stands inside the front door looking out ... seen from the garden x runs to the right, y into the house, z up; its front stands on y 0 and looks to -y.
What is solid of it, turned half round because the front looks to the sun: Source/Eiland/IslandBroer.inl, with the same numbers."""
from werk import *
from eiland import ster, TEAL, ORANGE, CREAM, WIT, GEEL, ROOD, ZWART, BLAUW
from eiland3 import voor, rotz

GROEN, HOUTL, MUUR_, DAK = "#4fae4a", "#d9a566", "#fbf3e2", "#e0563a"
W, D, V1, V2 = 6.0, 10.0, 3.6, 6.7          # half its width, its depth, the floor upstairs, the eaves
NOK = 9.75
rond = lambda x, z, r, n=36: [(x + r * math.cos(t), z + r * math.sin(t)) for t in np.arange(n) / n * 2 * PI]
rh = lambda a, b, c, d: [(a, c), (b, c), (b, d), (a, d)]


def wand(p, kant, outline, holes, dicht, thick, mat, col):
    """A plate in one of the four walls, (u, z) as seen from outside along the wall: kant 0 front, 1 the right side (x = W), 2 back, 3 left. Its face lies `dicht` before the wall."""
    q = Part(); f = lambda o: np.asarray(o, float); o = f(outline); plaat(q, o if area(o) > 0 else o[::-1], [f(h) for h in holes], 0, 1, thick, mat, col, None, 0.)
    p.put(q, [((0, -dicht, 0), (W + dicht, 0, 0), (0, D + dicht, 0), (-W - dicht, 0, 0))[kant]], R=rotz((-PI / 2, 0, PI / 2, PI)[kant]))


def raam(p, kant, u, z, r, col):
    """A round window: a ring of bright paint, a cross and glass."""
    q = Part(); q.pipe([(.02, u + r * math.cos(t), z + r * math.sin(t)) for t in np.linspace(0, 2 * PI, 37)[:-1]], .085, "lak", col, 10, True); q.pipe([(-.32, u + r * math.cos(t), z + r * math.sin(t)) for t in np.linspace(0, 2 * PI, 37)[:-1]], .06, "lak", WIT, 8, True)
    q.box(-.16, -.10, u - r, u + r, z - .03, z + .03, "lak", WIT, 0); q.box(-.16, -.10, u - .03, u + .03, z - r, z + r, "lak", WIT, 0)
    g = Part(); plaat(g, rond(u, z, r), (), 0, 1, .012, "glas", "#dff2ff", None, -.12); q.merge(g)
    p.put(q, [((0, 0, 0), (W, 0, 0), (0, D, 0), (-W, 0, 0))[kant]], R=rotz((-PI / 2, 0, PI / 2, PI)[kant]))


# The windows: (u, z, r, colour). Along the back and the left side u runs the other way.
RAMEN = {0: [(-3.6, 1.75, .95, BLAUW), (3.6, 1.75, .95, ROOD), (0, 5.05, 1.20, GEEL), (-3.9, 5.0, .70, GROEN), (3.9, 5.0, .70, ORANGE)], 1: [(7.0, 1.85, .85, GEEL), (7.2, 5.1, .70, BLAUW), (5.0, 8.05, .50, ROOD)],
         2: [(-3.5, 1.95, .75, GROEN), (3.4, 5.1, .85, ROOD), (-3.4, 5.1, .85, GEEL)], 3: [(-3.7, 1.85, .95, ORANGE), (-6.6, 5.1, .85, GROEN), (-5.0, 8.05, .50, BLAUW)]}


def huisje(p):
    # ---- the four walls: warm white outside, a colour of its own inside
    zij = [(0, -.7), (D, -.7), (D, V2), (D / 2, NOK - .12), (0, V2)]
    muur = {0: rh(-W, W, -.7, V2), 1: zij, 2: rh(-W, W, -.7, V2), 3: [(-a, b) for a, b in zij]}; deur = rh(-.95, .95, 0, 2.45); balkon = rh(2.1, 3.7, V1, V1 + 2.25)
    for k in range(4):
        g = [rond(u, z, r) for u, z, r, _ in RAMEN[k]] + ([deur] if k == 0 else [balkon] if k == 1 else []); wand(p, k, muur[k], g, 0., .16, "stuc" if False else "lak", MUUR_)
        # inside: downstairs soft yellow, upstairs blue as the sky; the plate stops at the floors
        for z0, z1, c in ((0, V1 - .25, "#ffe2a0"), (V1, 20, "#a9d8f2")):
            o = np.array(muur[k]); lo, hi = o[:, 0].min() + .16, o[:, 0].max() - .16
            if z1 > 10:
                o = [(lo, z0), (hi, z0), (hi, V2 - .02), ((lo + hi) / 2, NOK - .20), (lo, V2 - .02)] if k in (1, 3) else rh(lo, hi, z0, V2 - .02)
            else:
                o = rh(lo, hi, z0, z1)
            gg = [h for h in g if z0 - .01 <= min(z for _, z in h) and max(z for _, z in h) <= z1]
            gg = [[(u, max(z, z0 + .004)) for u, z in h] for h in gg]; wand(p, k, o, gg, -.16, .14, "lak", c)
        for u, z, r, c in RAMEN[k]:
            raam(p, k, u, z, r, c)
    p.box(-W - .12, W + .12, -.12, D + .12, -.8, -.06, "steen", "#a9a39a", .02)
    # ---- the corners are stacked from bright blocks
    kl = (ROOD, GEEL, BLAUW, GROEN, ORANGE, TEAL); n = 0
    for i, (sx, y) in enumerate(((-1, 0), (1, 0), (1, D), (-1, D))):
        for k in range(8):
            z = -.05 + k * .795; t = .05 * ((k * 7 + i * 3) % 3 - 1); g = .44 if k % 2 else .48; x_ = sx * W; p.box(x_ - g + t, x_ + g + t, y - g, y + g, z, z + .775, "lak", kl[(n + i) % 6], .055); n += 1
    # ---- the front door: a frame like a gate of blocks, a little roof, a lamp
    for s in (-1, 1):
        for k in range(3):
            p.box(s * 1.18 - .22, s * 1.18 + .22, -.34, .10, .0 + k * .83, .81 + k * .83, "lak", kl[(k * 2 + (s > 0)) % 6], .045)
    p.box(-1.55, 1.55, -.42, .10, 2.50, 2.86, "lak", BLAUW, .06)
    q = Part(); plaat(q, ster(.30), (), 0, 1, .06, "nacht", GEEL, None, 0.); p.put(q, [(0, -.45, 2.68)], R=rotz(-PI / 2)); p.box(-1.25, 1.25, -1.25, .0, -.35, -.015, "beton", "#cfc9bd", .02)
    p.cyl((1.75, -.10, 2.05), (1.75, -.32, 2.05), .03, "messing", WHITE, 8); p.ball((1.75, -.36, 1.95), .13, "lamp", rgb("#ffcf7a"), 14, 9)
    # ---- the roof: rows of large tiles on two slopes, and their wood underneath
    L = W + .62; lengte = math.hypot(D / 2 + .7, NOK - (V2 - .40)); n = 8
    for s in (-1, 1):
        ey, ez = (-.7 if s < 0 else D + .7), V2 - .40; dy, dz = (D / 2 - ey) / n, (NOK - ez) / n; nrm = np.array([0, s * abs(dz), abs(dy)]); nrm /= np.linalg.norm(nrm)
        for r in range(n):
            a, b = np.array([0, ey + dy * r, ez + dz * r]) + nrm * .16, np.array([0, ey + dy * (r + 1.12), ez + dz * (r + 1.12)]) + nrm * .06
            for i in range(14):
                x0, x1 = -L + 2 * L * i / 14 + .012, -L + 2 * L * (i + 1) / 14 - .012; c = (DAK, "#d64d33", "#ea6a45")[(i * 5 + r * 3 + (s > 0)) % 3]
                P = np.array([[(x0, a[1], a[2]), (x1, a[1], a[2])], [(x0, b[1], b[2]), (x1, b[1], b[2])]]); k = np.cross(P[1, 0] - P[0, 0], P[0, 1] - P[0, 0]); p.sheet(P, "lak", c, None, False, flip=k[2] < 0)
                o = a - nrm * .12; P = np.array([[(x0, a[1], a[2]), (x1, a[1], a[2])], [(x0, o[1], o[2]), (x1, o[1], o[2])]]); k = np.cross(P[1, 0] - P[0, 0], P[0, 1] - P[0, 0]); p.sheet(P, "lak", "#a83a24", None, False, flip=k[1] * s < 0)
        a, b = np.array([0, ey, ez]), np.array([0, D / 2, NOK]); P = np.array([[(-L, a[1], a[2]), (L, a[1], a[2])], [(-L, b[1], b[2]), (L, b[1], b[2])]]); k = np.cross(P[1, 0] - P[0, 0], P[0, 1] - P[0, 0]); p.sheet(P, "hout", "#e8c48e", None, False, flip=k[2] > 0)
        for x in (-L, L):                                               # the boards along the gables, white
            c = [a + nrm * .17, b + nrm * .17, b - [0, 0, .22], a - [0, 0, .16]]; P = np.array([[(x, *c[0][1:]), (x, *c[1][1:])], [(x, *c[3][1:]), (x, *c[2][1:])]]); p.sheet(P, "lak", WIT, None, False, two=True)
    p.pipe([(x, D / 2, NOK + .14) for x in np.linspace(-L, L, 6)], .13, "lak", "#a83a24", 10)
    p.box(3.4, 4.2, 6.6, 7.4, 8.36, 10.3, "lak", ROOD, .05); p.box(3.28, 4.32, 6.48, 7.52, 10.25, 10.55, "lak", WIT, .05)                        # the chimney
    p.cyl((-3.6, D / 2, NOK), (-3.6, D / 2, NOK + 1.5), .035, "chroom", WHITE, 8); q = Part(); plaat(q, ster(.42), (), 0, 1, .05, "nacht", GEEL, None, 0.); p.put(q, [(-3.6, D / 2, NOK + 1.85)], yaw=.5)
    # ---- the balcony with its posts and rails, and the slide
    p.box(W, 7.95, 1.2, 4.4, V1 - .20, V1, "plankhout", HOUTL, .02)
    for y in (1.32, 4.28):
        p.box(7.70, 7.90, y - .10, y + .10, -.6, V1 - .2, "lak", BLAUW, .03)
    def hek(a, b, c):
        a, b = np.array(a, float), np.array(b, float); m = max(2, int(np.linalg.norm(b - a) / .22)); p.pipe([(*a, V1 + .95), (*b, V1 + .95)], .045, "lak", c, 8); p.pipe([(*a, V1 + .12), (*b, V1 + .12)], .03, "lak", c, 8)
        for i in range(m + 1):
            o = a + (b - a) * i / m; p.cyl((*o, V1), (*o, V1 + .95), .02 if 0 < i < m else .05, "lak", WIT if 0 < i < m else c, 8)
    hek((7.87, 1.28), (7.87, 4.32), ROOD); hek((7.87, 4.32), (6.15, 4.32), ROOD); hek((7.87, 1.28), (7.55, 1.28), ROOD)
    S = np.array(GLIJ); t = np.linspace(0, 1, 33); far = np.r_[0, np.cumsum(np.linalg.norm(np.diff(S, axis=0), axis=1))]; M = np.column_stack([np.interp(t * far[-1], far, S[:, i]) for i in range(3)])
    for _ in range(3):
        M[1:-1] = M[1:-1] * .5 + (M[2:] + M[:-2]) * .25
    d = np.gradient(M, axis=0); d /= np.linalg.norm(d, axis=1, keepdims=True); h = np.linspace(-1.35, 1.35, 11); P = np.array([[m + np.array([1, 0, 0]) * .56 * math.sin(a) + np.cross([1, 0, 0], u) * -(.40 * (1 - math.cos(a)) - .06) for a in h] for m, u in zip(M, d)])
    if P[0, 0, 2] < M[0, 2]:
        P = np.array([[m + np.array([1, 0, 0]) * .56 * math.sin(a) + np.cross([1, 0, 0], u) * (.40 * (1 - math.cos(a)) - .06) for a in h] for m, u in zip(M, d)])
    p.sheet(P, "lak", GEEL, None, True, two=True)
    for j in (0, -1):
        p.pipe(P[:, j], .05, "lak", ORANGE, 8)
    for i in (9, 17, 25):
        p.cyl((M[i, 0], M[i, 1], -.6), (M[i, 0], M[i, 1], M[i, 2] - .05), .06, "lak", BLAUW, 10)


GLIJ = [(6.95, 1.5, V1 + .02), (6.95, .7, V1 - .03), (6.95, -.6, 3.05), (6.95, -2.2, 2.15), (6.95, -3.8, 1.28), (6.95, -5.2, .68), (6.95, -6.4, .42), (6.95, -7.2, .40)]


def binnen(p):
    """What stands in it."""
    p.box(-W + .28, W - .28, .28, D - .28, -.07, 0, "plankhout", HOUTL, 0)
    for a, b, c, d in ((-W + .28, W - .28, .28, 8.2), (1.9, W - .28, 8.2, D - .28), (-W + .28, -4.6, 8.2, D - .28)):
        p.box(a, b, c, d, V1 - .02, V1, "plankhout", "#e8c48e", 0); p.box(a, b, c, d, V1 - .25, V1 - .02, "lak", WIT, 0)
    # ---- the stairs: every step another colour; a wall under them with a door for a mouse
    n = 18; kl = (ROOD, ORANGE, GEEL, GROEN, TEAL, BLAUW, "#8a5fd0")
    for i in range(n):
        x, z = -4.4 + 6.3 * i / n, V1 * (i + 1) / n; p.box(x, x + 6.3 / n + .03, 8.30, 9.70, z - .06, z, "hout", HOUTL, .01); p.box(x, x + .02, 8.32, 9.68, z - V1 / n, z - .05, "lak", kl[i % 7], 0)
    wand_ = [(-4.4, 0), (1.9, 0), (1.9, V1 - .08), (-4.4, .06)]; voor(p, wand_, (), -8.24, .08, "lak", "#fff0cf"); p.box(1.84, 1.92, 8.24, 9.72, 0, V1 - .1, "lak", "#fff0cf", 0)
    voor(p, [(1.0, 0), (1.5, 0), (1.5, .34)] + [(1.25 + .25 * math.cos(t), .34 + .22 * math.sin(t)) for t in np.linspace(0, PI, 9)][1:], (), -8.20, .05, "lak", "#8a5a33"); p.ball((1.42, 8.17, .28), .025, "messing", WHITE, 8, 5)
    p.pipe([(-4.4, 8.30, .95), (1.9, 8.30, V1 + .95)], .04, "lak", ROOD, 8)
    for i in range(0, n + 1, 2):
        x = -4.4 + 6.3 * i / n; z = V1 * i / n; p.cyl((x, 8.30, z), (x, 8.30, z + .95), .022, "lak", WIT, 7)
    for a, b in (((-4.6, 8.14), (1.9, 8.14)), ((-4.66, 8.2), (-4.66, 9.7))):
        a, b = np.array(a), np.array(b); m = int(np.linalg.norm(b - a) / .25); p.pipe([(*a, V1 + .95), (*b, V1 + .95)], .04, "lak", BLAUW, 8)
        for i in range(m + 1):
            o = a + (b - a) * i / m; p.cyl((*o, V1), (*o, V1 + .95), .02, "lak", WIT, 7)
    # ---- downstairs: a round carpet with a wooden railway on it, the sofa, the table with a cake, the kitchen
    for r, c, z in ((2.05, BLAUW, .012), (1.75, "#8fd0ff", .016), (.85, GEEL, .020)):
        p.plate(np.array([(-1.9 + r * math.cos(t), 4.6 + r * math.sin(t)) for t in np.arange(48) / 48 * 2 * PI]), (), z, .012, "stof", c)
    baan = [(-1.9 + 1.35 * math.cos(t), 4.6 + 1.0 * math.sin(t) + .18 * math.sin(2 * t)) for t in np.linspace(0, 2 * PI, 49)[:-1]]; B = np.array(baan); nx = np.roll(B, -1, 0) - B; nx /= np.linalg.norm(nx, axis=1, keepdims=True); nn = np.column_stack([-nx[:, 1], nx[:, 0]])
    p.pipe([(*q, .035) for q in B], .05, "hout", "#e2b878", 6, True)
    for o in (-.035, .035):
        p.pipe([(*q, .075) for q in B + nn * o], .010, "hout", "#8a5a33", 5, True)
    for k, (i, c) in enumerate(((4, ROOD), (6, GROEN), (8, BLAUW))):
        q = Part(); q.box(-.10, .10, -.055, .055, .03, .12, "lak", c, .012)
        if k == 0:
            q.box(-.10, -.02, -.055, .055, .12, .20, "lak", GEEL, .01); q.cyl((.05, 0, .12), (.05, 0, .20), .022, "lak", ZWART, 10)
        for x in (-.06, .06):
            for s in (-1, 1):
                q.cyl((x, s * .055, .03), (x, s * .075, .03), .03, "lak", ZWART, 10)
        p.put(q, [(*B[-i], .085)], yaw=math.atan2(-nx[-i, 1], -nx[-i, 0]), scale=1.5)
    p.box(-5.62, -4.62, 2.2, 5.2, .10, .44, "stof", TEAL, .09); p.box(-5.70, -5.36, 2.2, 5.2, .30, .98, "stof", TEAL, .10)
    for y in (2.2, 5.2):
        p.box(-5.62, -4.62, y - .13, y + .13, .10, .64, "stof", "#148f88", .08)
    for y, c in ((2.8, GEEL), (4.5, ORANGE)):
        q = Part(); q.box(-.08, .08, -.24, .24, -.24, .24, "stof", c, .07); p.put(q, [(-5.24, y, .72)], R=roty(-.3))
    turned(p, [(.02, .68), (.80, .68), (.83, .70), (.83, .73), (.80, .75), (.02, .75)], (3.1, 5.2, 0), "z", "hout", HOUTL, 36); turned(p, [(.30, 0), (.26, .05), (.07, .10), (.07, .68)], (3.1, 5.2, 0), "z", "lak", WIT, 20)
    for a, c in ((.5, ROOD), (2.1, GEEL), (3.7, BLAUW), (5.2, GROEN)):
        x, y = 3.1 + 1.25 * math.cos(a), 5.2 + 1.25 * math.sin(a); turned(p, [(.02, .38), (.21, .38), (.22, .42), (.20, .46), (.02, .46)], (x, y, 0), "z", "lak", c, 20)
        for t in np.arange(3) * 2 * PI / 3 + a:
            p.cyl((x + .16 * math.cos(t), y + .16 * math.sin(t), 0), (x + .10 * math.cos(t), y + .10 * math.sin(t), .38), .022, "hout", HOUTL, 7)
    turned(p, [(.02, .755), (.27, .755), (.27, .87), (.24, .89), (.02, .89)], (3.1, 5.2, 0), "z", "lak", "#ff9ec4", 28); turned(p, [(.02, .89), (.17, .89), (.17, .97), (.15, .985), (.02, .985)], (3.1, 5.2, 0), "z", "lak", CREAM, 24)
    for t in np.arange(5) * 2 * PI / 5:
        p.cyl((3.1 + .11 * math.cos(t), 5.2 + .11 * math.sin(t), .98), (3.1 + .11 * math.cos(t), 5.2 + .11 * math.sin(t), 1.07), .012, "lak", (ROOD, GEEL, BLAUW, GROEN, ORANGE)[int(t)% 5], 6); p.ball((3.1 + .11 * math.cos(t), 5.2 + .11 * math.sin(t), 1.09), .016, "lamp", rgb("#ffcf5a"), 6, 4)
    p.box(2.3, 4.85, 9.02, 9.68, 0, .86, "lak", "#5fb9e6", .02); p.box(2.26, 4.88, 8.97, 9.70, .86, .92, "hout", HOUTL, .015); p.box(4.92, 5.66, 8.98, 9.68, 0, 1.92, "lak", ROOD, .09); p.box(5.00, 5.04, 8.92, 8.96, 1.0, 1.6, "chroom", WHITE, .015)
    for i, x in enumerate((2.62, 3.25, 3.88, 4.5)):
        p.box(x - .28, x + .28, 8.99, 9.02, .08, .80, "lak", "#7fcbf0", .01); p.ball((x + .2, 8.97, .62), .025, "lak", GEEL, 8, 5)
    turned(p, [(.02, .92), (.16, .92), (.17, 1.10), (.15, 1.10), (.14, .95), (.02, .95)], (2.75, 9.35, 0), "z", "lak", ORANGE, 20); p.pipe([(3.6, 9.55, .92), (3.6, 9.55, 1.22), (3.6, 9.40, 1.28), (3.6, 9.28, 1.18)], .02, "chroom", WHITE, 8); p.box(3.35, 3.85, 9.12, 9.50, .915, .93, "chroom", WHITE, .005)
    # a shelf with what he saved, drawings on the wall
    p.box(5.42, 5.70, 2.4, 4.8, 0, 1.30, "hout", HOUTL, .02)
    for k, z in enumerate((.12, .52, .92)):
        p.box(5.40, 5.44, 2.5, 4.7, z, z + .32, "lak", "#7a4c28", 0)
        for i in range(7):
            y = 2.62 + i * .30; c = (ROOD, GEEL, BLAUW, GROEN, ORANGE, TEAL, "#8a5fd0")[(i + k * 3) % 7]
            (p.box(5.36, 5.44, y - .05, y + .06 , z, z + .20 + .04 * (i % 3), "lak", c, .01) if (i + k) % 3 else p.ball((5.37, y, z + .09), .09, "lak", c, 12, 8))
    q = Part(); q.pipe([(0, 0, 0), (0, .10, .22), (0, .02, .42), (0, -.14, .52)], .07, "lak", GROEN, 10); q.ball((0, -.18, .54), .10, "lak", GROEN, 12, 8); q.ball((0, .12, .10), .16, "lak", GROEN, 14, 9); q.pipe([(0, .20, .08), (0, .42, .05), (0, .58, .12)], .045, "lak", GROEN, 8); p.put(q, [(5.55, 3.4, 1.30)])      # a dragon of clay
    for i, (y, z, c) in enumerate(((5.9, 2.35, GEEL), (2.0, 2.5, "#8fd0ff"))):
        q = Part(); plaat(q, rrect(-.34, .34, -.26, .26, .02, 2), (), 0, 1, .012, "lak", WIT, None, 0.)
        if i == 0:
            plaat(q, rond(0, .02, .11, 16), (), 0, 1, .01, "lak", GEEL, None, .012)
            for t in np.arange(8) * PI / 4:
                q.box(.012, .02, .15 * math.cos(t) - .012, .15 * math.cos(t) + .012, .02 + .15 * math.sin(t) - .012, .02 + .15 * math.sin(t) + .012, "lak", ORANGE, 0)
        else:
            plaat(q, [(-.2, -.12), (.2, -.12), (.26, -.02), (-.26, -.02)], (), 0, 1, .01, "lak", ROOD, None, .012); plaat(q, [(-.02, .0), (.16, .0), (-.02, .2)], (), 0, 1, .01, "lak", BLAUW, None, .012)
        p.put(q, [(W - .32, y, z)], yaw=PI)
    for x, y, z in ((3.1, 5.2, 2.3), (-1.9, 4.6, 2.55)):
        p.cyl((x, y, z + .2), (x, y, V1 - .25), .010, "ijzer", "#22262a", 5); turned(p, [(.05, .24), (.14, .20), (.30, .0), (.27, .0), (.10, .17)], (x, y, z), "z", "lak", ORANGE if x > 0 else GROEN, 24); p.ball((x, y, z + .05), .09, "lamp", rgb("#ffe2ae"), 12, 8)
    # ---- upstairs: two beds above each other, a tent, a chest full of toys, a desk with a globe
    z = V1; hx = (-5.62, -4.58)
    for x in hx:
        for y in (.55, 2.75):
            p.box(x - .05 if x < -5 else x - .05, x + .05, y - .05, y + .05, z, z + 2.35, "lak", BLAUW, .012); p.ball((x, y, z + 2.40), .075, "lak", GEEL, 10, 6)
    for h, c, d in ((.26, ROOD, GEEL), (1.46, GROEN, ORANGE)):
        p.box(-5.62, -4.58, .55, 2.75, z + h - .10, z + h + .06, "hout", HOUTL, .02); p.box(-5.56, -4.64, .62, 2.70, z + h + .06, z + h + .21, "stof", WIT, .05); p.box(-5.55, -4.60, 1.15, 2.72, z + h + .10, z + h + .26, "stof", c, .05); p.box(-5.50, -4.70, .66, 1.05, z + h + .18, z + h + .32, "stof", d, .06)
    for y0, y1 in ((.55, 1.7), ):
        p.pipe([(-4.58, y0, z + 1.95), (-4.58, y1, z + 1.95)], .03, "lak", BLAUW, 8)
    for y in (2.05, 2.5):
        p.cyl((-4.50, y, z), (-4.50, y, z + 1.95), .03, "hout", HOUTL, 8)
    for k in range(6):
        p.cyl((-4.50, 2.05, z + .28 + k * .28), (-4.50, 2.5, z + .28 + k * .28), .022, "hout", HOUTL, 7)
    q = Part(); m = 6; r = 1.05; h = 2.15
    for i in range(m):
        a, b = (i + .5) * 2 * PI / m, (i + 1.5) * 2 * PI / m
        if i == 4:
            continue
        P = np.array([[(r * math.cos(t), r * math.sin(t), 0.) for t in (a, b)], [(.10 * math.cos(t), .10 * math.sin(t), h) for t in (a, b)]]); q.sheet(P, "stof", (CREAM, ORANGE)[i % 2], None, False, two=True)
    for i in range(m):
        a = (i + .5) * 2 * PI / m; q.cyl((r * math.cos(a), r * math.sin(a), 0), (-.12 * math.cos(a), -.12 * math.sin(a), h + .28), .022, "hout", HOUTL, 6)
    q.pipe([(r * .93 * math.cos(a), r * .93 * math.sin(a), .10) for a in np.linspace(0, 2 * PI, 13)], .03, "stof", ROOD, 6); p.put(q, [(3.9, 6.6, z)], yaw=.45); p.plate(np.array([(3.9 + .8 * math.cos(t), 6.6 + .8 * math.sin(t)) for t in np.arange(20) / 20 * 2 * PI]), (), z + .015, .012, "stof", "#8fd0ff")
    p.box(4.2, 5.5, .45, 1.15, z, z + .50, "hout", HOUTL, .03); p.box(4.15, 5.55, .40, 1.20, z + .50, z + .58, "lak", ROOD, .03); q = Part(); plaat(q, ster(.16), (), 0, 1, .02, "lak", GEEL, None, 0.); p.put(q, [(4.85, 1.17, z + .27)], yaw=PI / 2)
    p.box(-2.6, -1.3, .42, 1.02, z + .66, z + .72, "hout", HOUTL, .012)
    for x in (-2.52, -1.38):
        p.box(x - .04, x + .04, .46, .98, z, z + .66, "lak", WIT, .01)
    turned(p, [(.10, .72), (.03, .75), (.03, .84)], (-2.2, .70, z), "z", "hout", "#8a5a33", 14); p.ball((-2.2, .70, z + 1.02), .18, "lak", "#3d8fd6", 20, 12); q = Part(); q.ball((0, 0, 0), .182, "lak", GROEN, 9, 7); p.put(q.moved(R=np.diag([.98, .62, .7])), [(-2.22, .66, z + 1.03)])
    p.box(-1.75, -1.42, .50, .80, z + .72, z + .735, "lak", WIT, 0); turned(p, [(.02, .40), (.20, .40), (.21, .44), (.02, .47)], (-1.95, 1.45, z), "z", "lak", GEEL, 18); p.cyl((-1.95, 1.45, z), (-1.95, 1.45, z + .40), .035, "chroom", WHITE, 8); turned(p, [(.02, 0), (.18, 0), (.16, .03), (.02, .04)], (-1.95, 1.45, z), "z", "chroom", WHITE, 18)
    for i, (x, y, h) in enumerate(((.7, 5.9, 0), (1.12, 5.9, 0), (.90, 5.9, 1), (1.6, 5.3, 0), (.2, 6.5, 0))):
        q = Part(); q.box(-.19, .19, -.19, .19, 0, .38, "lak", (ROOD, BLAUW, GEEL, GROEN, ORANGE)[i], .04); p.put(q, [(x, y, z + h * .38)], yaw=(.05, -.08, .2, .7, 1.1)[i])
    for r, c, h in ((1.55, GROEN, .012), (1.25, "#a5dc7a", .016)):
        p.plate(np.array([(-.6 + r * math.cos(t), 4.4 + r * math.sin(t)) for t in np.arange(40) / 40 * 2 * PI]), (), z + h, .012, "stof", c)
    p.ball((-1.1, 3.6, z + .19), .17, "lak", ROOD, 18, 12); p.cyl((0, D / 2, NOK - .35), (0, D / 2, z + 3.6), .010, "ijzer", "#22262a", 5); q = Part(); q.ball((0, 0, 0), .26, "lamp", rgb("#fff0c8"), 18, 12); p.put(q, [(0, D / 2, z + 3.4)])


def deurblad(p):
    """The front door, 1.86 wide from its hinge along +y; it looks to +x from outside: blue planks, a round window, a brass knob."""
    q = Part(); plaat(q, rh(.02, 1.86, .02, 2.42), [rond(.94, 1.72, .28, 24)], 0, 1, .07, "lak", BLAUW, None, .035); plaat(q, rond(.94, 1.72, .28, 24), (), 0, 1, .01, "glas", "#dff2ff", None, .005)
    for x in (.036, -.036):
        q.pipe([(x, .94 + .28 * math.cos(t), 1.72 + .28 * math.sin(t)) for t in np.linspace(0, 2 * PI, 25)[:-1]], .035, "lak", GEEL, 8, True); q.ball((x * 2.6, 1.66, 1.05), .055, "messing", WHITE, 12, 8)
        for y in (.48, .94, 1.40):
            q.box(min(x, x * 1.3), max(x, x * 1.3), y - .012, y + .012, .1, 1.36, "lak", "#1f5f9e", 0)
    p.merge(q)


def tuin(p):
    """The garden: a white fence with a gate that stands open, stepping stones, the sandpit under the slide, a letter box with a star."""
    def lat(a, b):
        a, b = np.array(a, float), np.array(b, float); m = max(1, int(np.linalg.norm(b - a) / .26)); u = (b - a) / np.linalg.norm(b - a); w = math.atan2(u[1], u[0])
        for z in (.28, .66):
            q = Part(); q.box(0, np.linalg.norm(b - a), -.02, .02, z - .04, z + .04, "lak", WIT, 0); p.put(q, [(*a, 0)], yaw=w)
        for i in range(m + 1):
            q = Part(); plaat(q, [(-.06, -.12), (.06, -.12), (.06, .80), (0, .90), (-.06, .80)], (), 0, 1, .03, "lak", WIT, None, .035); p.put(q, [(*(a + (b - a) * i / m), 0)], yaw=w - PI / 2)
    for a, b in (((-9, -10), (-1.3, -10)), ((1.3, -10), (10, -10)), ((-9, -10), (-9, 1)), ((10, -10), (10, 1)), ((-1.3, -10), (-1.3, -8.9)), ((1.3, -10), (1.3, -8.9))):
        lat(a, b)
    for x, c in ((-1.3, ROOD), (1.3, GEEL)):
        p.box(x - .16, x + .16, -10.16, -9.84, -.3, 1.25, "lak", c, .04); p.ball((x, -10, 1.40), .17, "nacht", WIT, 14, 9)
    for i in range(8):
        a = i * 1.7; p.plate(np.array([(.10 * math.sin(a * 2) + (.46 + .06 * math.sin(3 * t + a)) * math.cos(t), -1.75 - i * 1.08 + (.40 + .05 * math.cos(2 * t + a)) * math.sin(t)) for t in np.arange(14) / 14 * 2 * PI]), (), .03, .16, "steen", "#c9c2b4")
    x0, x1, y0, y1 = 5.1, 8.9, -9.3, -6.4
    for a, b, c, d in ((x0, x1, y0 - .1, y0 + .1), (x0, x1, y1 - .1, y1 + .1), (x0 - .1, x0 + .1, y0, y1), (x1 - .1, x1 + .1, y0, y1)):
        p.box(a, b, c, d, -.2, .24, "hout", "#c98a4e", .03)
    p.box(x0, x1, y0, y1, -.2, .12, "beton", "#ead09a", 0)
    for x, y, r, h in ((5.8, -8.6, .30, .42), (6.25, -8.75, .20, .30), (5.65, -8.05, .20, .32)):
        turned(p, [(r, .12), (r * .9, .12 + h), (r * .65, .12 + h), (r * .60, .12 + h * .85), (.01, .12 + h * .85)], (x, y, 0), "z", "beton", "#e6c98e", 18)
    p.cyl((5.8, -8.6, .5), (5.8, -8.6, .9), .012, "hout", HOUTL, 5); p.box(5.8, 6.02, -8.605, -8.595, .76, .90, "lak", ROOD, 0); turned(p, [(.10, .12), (.13, .32), (.12, .32), (.09, .14)], (7.9, -8.7, 0), "z", "lak", BLAUW, 16)
    p.cyl((2.1, -9.7, -.2), (2.1, -9.7, .95), .05, "hout", HOUTL, 8); q = Part(); q.box(-.26, .26, -.16, .16, 0, .24, "lak", ORANGE, .02); q.box(-.26, .26, -.16, .16, .24, .30, "lak", ORANGE, .02); plaat(q, ster(.09), (), 0, 1, .02, "nacht", GEEL, None, .27); p.put(q, [(2.1, -9.7, .95)], yaw=-PI / 2)


LOOSE = ("EilHuisje", "EilHuisjeIn", "EilVoordeur", "EilTuin")


def make(parts, seats):
    huisje(parts["EilHuisje"]); binnen(parts["EilHuisjeIn"]); deurblad(parts["EilVoordeur"]); tuin(parts["EilTuin"])


def views(parts, out):
    P = parts; al = [(P["EilHuisje"], (0, 0, 0)), (P["EilHuisjeIn"], (0, 0, 0)), (P["EilTuin"], (0, 0, 0)), (P["EilVoordeur"], (-.93, .06, 0), -90)]
    look_at(scene(al), {"broer_voor": ((-7, -21, 2.4), (.8, 0, 4.0), 60), "broer_zij": ((19, -14, 7), (3, 1, 3.2), 52), "broer_in": ((4.6, .8, 2.3), (-2.6, 6.2, .8), 84), "broer_in2": ((-4.8, 1.0, 2.4), (3.4, 6.6, .7), 84), "broer_op": ((4.9, 4.8, V1 + 2.3), (-4.2, 1.6, V1 + .6), 84), "broer_op2": ((-3.6, 1.2, V1 + 2.5), (4.0, 6.5, V1 + .5), 84)}, out, ground=0)
