"""The climbing trees over the lagoon (IslandTochtBoom.cpp): the floors round the trunks of real kapoks with their rails of rope, two huts, the strip with handholds up the
trunk, the hatch, the ropes with their seat, the bough with the swings. A floor lies with its planks at z 0, its axes are those of the world."""
from basis import *
from water import stam, wikkel, TOUW, HOUT
PLEK = [(2641.5, 2731.9, 6.6), (2634.8, 2785.9, 5.2), (2621.8, 2837.9, 5.2), (2591.5, 2722.5, 6.4)]                 # as in Boom::Van; the places come from tmp/zoek2.py on the land of 23 Dec 16:45
def naar(i, j): return math.atan2(PLEK[j][1] - PLEK[i][1], PLEK[j][0] - PLEK[i][0])
KANON = math.atan2(2462. - 2722.5, 1836. - 2591.5); ZWAAI = 3.05
# Where the rail is open (angle, half as wide in metres): the ropes out and in, the swings, the cannon, where the geese set him down. The same list stands in Boom::Open.
OPEN = [[(naar(0, 1), 1.1), (3.41, 1.6)], [(naar(1, 0), 1.4), (naar(1, 2), 1.1), (ZWAAI, 2.1)], [(naar(2, 1), 1.4), (naar(2, 3), 1.1)], [(naar(3, 2), 1.4), (KANON, 1.5)]]
HUT = {0: (.10, 4.05, 1.50, 1.65), 2: (.55, 3.55, 1.20, 1.45)}                                                         # angle, how far, half deep, half wide: as in Boom::Hut
VLAG = ("#e5352d", "#f9cf2e", "#2aa4dc", "#4fb84a", "#f58a25")


def cirkelplanken(p, r, gat, g):
    """Planks along x, cut to the circle, with a round hole for the trunk."""
    b = .36; n = int(math.ceil(2 * r / b)); b = 2 * r / n
    for i in range(n):
        y = -r + (i + .5) * b; h = math.sqrt(max(0., r * r - max(abs(y) - b * .3, 0) ** 2)) + g.uniform(-.07, .07); k = rgb(HOUT[int(g.integers(5))]) * (*[g.uniform(.86, 1.08)] * 3, 1.); z = g.uniform(-.006, .006)
        if h < .4: continue
        d = math.sqrt(max(0., gat * gat - max(0., abs(y) - b * .5) ** 2)) if abs(y) - b * .5 < gat else 0.; st = [(-h, -d), (d, h)] if d > .02 else [(-h, h)]
        for a, e in st:
            m = g.uniform(a + .8, e - .8) if e - a > 4.5 else None
            for u, v in ([(a, m - .006), (m + .006, e)] if m else [(a, e)]): p.box(u, v, y - b * .5 + .009, y + b * .5 - .009, -.085 + z, z, "hout", k, .010)


def vloer(i):
    x0, y0, r = PLEK[i]; p = Part(); g = np.random.default_rng(60 + i); cirkelplanken(p, r, 1.22, g)
    # Under it: a ring of beams, struts down to the trunk, tied with rope.
    for a in np.arange(8) * PI / 4 + .2:
        c, s = math.cos(a), math.sin(a); stam(p, (c * .9, s * .9, -.24), (c * (r - .25), s * (r - .25), -.21), .13, g, "#7d5532"); stam(p, (c * .95, s * .95, -3.5), (c * (r - 1.1), s * (r - 1.1), -.32), .11, g, "#8a5f36"); wikkel(p, (c * (r - 1.0), s * (r - 1.0), -.26), (-s, c, 0), .17, 4, .028)
    t = np.linspace(0, 2 * PI, 49)[:-1]; p.pipe(np.column_stack([np.cos(t) * (r - .10), np.sin(t) * (r - .10), 0 * t - .17]), .085, "hout", rgb("#8a5f36"), 8, loop=True)
    for k in range(3): q = np.linspace(0, 2 * PI, 25)[:-1]; p.pipe(np.column_stack([np.cos(q) * 1.24, np.sin(q) * 1.24, 0 * q - 3.6 + k * .07]), .035, "stof", rgb(TOUW), 6, loop=True)
    # The rail: posts with two ropes and a net of rope between them, little flags; open where one goes on.
    R = r - .12; dicht = lambda a: any(abs((a - o + PI) % (2 * PI) - PI) * R < w for o, w in OPEN[i]); palen = []
    for o, w in OPEN[i]: palen += [o - (w + .06) / R, o + (w + .06) / R]
    palen = sorted(a % (2 * PI) for a in palen); vol = []
    for k in range(len(palen)):
        a, b = palen[k], palen[(k + 1) % len(palen)] + (2 * PI if k == len(palen) - 1 else 0)
        if dicht(.5 * (a + b)): continue
        n = max(1, int(round((b - a) * R / 1.5))); vol.append([a + (b - a) * j / n for j in range(n + 1)])
    for rij in vol:
        for a in rij: x, y = R * math.cos(a), R * math.sin(a); stam(p, (x, y, -.35), (x, y, 1.06), .062, g, "#8a5f36", False); p.ball((x, y, 1.09), .075, "verf", rgb(VLAG[int(g.integers(5))]), 12, 8); wikkel(p, (x, y, .94), (0, 0, 1), .064, 4, .016)
        for a, b in zip(rij[:-1], rij[1:]):
            t = np.linspace(0, 1, 9); h = a + (b - a) * t; zak = 4 * t * (1 - t); boven = np.column_stack([R * np.cos(h), R * np.sin(h), .94 - .10 * zak]); onder = np.column_stack([R * np.cos(h), R * np.sin(h), .16 - .02 * zak]); p.pipe(boven, .022, "stof", rgb(TOUW), 7); p.pipe(onder, .018, "stof", rgb(TOUW), 6)
            for q in range(6):
                f0, f1 = q / 6, (q + 1) / 6; P = lambda L, f: np.array([np.interp(f, t, L[:, c]) for c in range(3)])
                p.cyl(P(boven, f0), P(onder, f1), .010, "stof", rgb("#c9b47c"), 5, caps=False); p.cyl(P(onder, f0), P(boven, f1), .010, "stof", rgb("#c9b47c"), 5, caps=False)
            for q in range(4):
                f = (q + .5) / 4; m = np.array([np.interp(f, t, boven[:, c]) for c in range(3)]); u = np.array([-math.sin(a + (b - a) * f), math.cos(a + (b - a) * f), 0]) * .11; P = np.array([m - u, m + u, m - (0, 0, .26)]); k = rgb(VLAG[(q + len(palen)) % 5]); p.add("stof", P, [[0, 1, 2]], None, None, k); p.add("stof", P, [[0, 2, 1]], None, None, k)
    if i in HUT: a, ver, hu, hv = HUT[i]; q = Part(); hut(q, hu, hv, g, ("#e5352d", "#2aa4dc")[i > 0]); p.put(q, [(ver * math.cos(a), ver * math.sin(a), 0)], yaw=a)
    return p


def hut(p, hu, hv, g, dak):
    """A hut of planks: x away from the trunk; the door is on the side of the trunk, windows at the sides, a round one behind, a roof like a hat."""
    H = 2.25; kl = ("#d9a35c", "#c98f4a", "#e2b170", "#c58a48")
    def wand(R, at, breed, gaten):                                                      # planks standing up along the local y, with openings (y0, y1, z0, z1)
        n = int(round(breed / .24)); b = breed / n
        for i in range(n):
            y = -breed / 2 + (i + .5) * b; st = [(0., H + g.uniform(-.0, .06))]
            for a0, a1, z0, z1 in gaten:
                if a0 < y < a1: st = [q for s, e in st for q in ((s, min(e, z0)), (max(s, z1), e)) if q[1] - q[0] > .05]
            for s, e in st: q = Part(); q.box(-.035, .035, y - b * .5 + .006, y + b * .5 - .006, s, e, "hout", rgb(kl[int(g.integers(4))]) * (*[g.uniform(.88, 1.08)] * 3, 1.), .008); p.put(q, [at], R=R)
    wand(np.eye(3), (hu, 0, 0), 2 * hv, [(-.42, .42, .95, 1.75)]); wand(np.eye(3), (-hu, 0, 0), 2 * hv, [(-.74, .74, 0, 1.98)])
    for e in (-1, 1): wand(rotz(PI / 2), (0, e * hv, 0), 2 * hu, [(-.45, .45, .85, 1.6)])
    for x in (-hu, hu):
        for y in (-hv, hv): stam(p, (x, y, -.05), (x, y, H + .12), .085, g, "#7d5532", False)
    for a, b in (((-hu, -.80, 0), (-hu, -.80, 2.05)), ((-hu, .80, 0), (-hu, .80, 2.05)), ((-hu, -.95, 2.06), (-hu, .95, 2.06))): stam(p, a, b, .055, g, "#e5352d" if dak != "#e5352d" else "#2aa4dc", False)
    for e in (-1, 1):
        for a, b in (((-.52, 1.63), (.52, 1.63)), ((-.52, .82), (.52, .82))): p.cyl((a[0], e * hv, a[1]), (b[0], e * hv, b[1]), .035, "verf", rgb("#fff4dc"), 8)
    q = Part(); t = np.linspace(0, 2 * PI, 25)[:-1]; q.pipe(np.column_stack([0 * t, np.cos(t) * .46, np.sin(t) * .42 + 1.35]), .045, "verf", rgb("#fff4dc"), 8, loop=True); p.put(q, [(hu + .02, 0, 0)])
    # The roof: three rows of shingles like leaves round a tip that leans a little.
    top = np.array([.12, .08, H + 1.75]); R0 = (hu + .55, hv + .55); rijen = 6
    for j in range(rijen):
        f0, f1 = j / rijen, (j + 1) / rijen; n = 28
        for i in range(n):
            a = (i + .5 * (j % 2)) / n * 2 * PI; da = PI / n * 1.12; pt = lambda an, f, o: np.array([np.sign(math.cos(an)) * abs(math.cos(an)) ** .62 * R0[0] * (1 - f) + top[0] * f, np.sign(math.sin(an)) * abs(math.sin(an)) ** .62 * R0[1] * (1 - f) + top[1] * f, H - .12 + (top[2] - H + .12) * (f ** .86) + o])
            P = np.array([pt(a - da, f1 + .03, .0), pt(a + da, f1 + .03, .0), pt(a + da, f0 + .03, .045), pt(a, f0 - .015, .055), pt(a - da, f0 + .03, .045)]); T = np.array([[0, 2, 1], [0, 3, 2], [0, 4, 3]]); nn = np.cross(P[T[0, 1]] - P[0], P[T[0, 2]] - P[0]); T = T if nn[2] > 0 else T[:, ::-1]; k = rgb(dak) * (*[g.uniform(.74, 1.10)] * 3, 1.); p.add("verf", P, T, None, None, k); p.add("verf", P, T[:, ::-1], None, None, k * (.5, .5, .5, 1))
    p.ball(top + (0, 0, .02), .13, "metaal", rgb("#e8b23a"), 14, 8); p.cyl(top, top + (0, 0, .75), .02, "metaal", rgb("#e8b23a"), 6); P = np.array([top + (0, 0, .74), top + (0, 0, .42), top + (.55, .1, .58)]); p.add("stof", P, [[0, 1, 2]], None, None, rgb("#f9cf2e")); p.add("stof", P, [[0, 2, 1]], None, None, rgb("#f9cf2e"))
    # Inside: a hammock, a rug, a lamp of crystal, a drawing of the dragon on the wall.
    t = np.linspace(-1, 1, 11); u = np.linspace(-1, 1, 6); T_, U_ = np.meshgrid(t, u, indexing="ij"); W = .30 * (1 - .72 * T_ ** 4); P = np.stack([hu - .52 + U_ * W, T_ * (hv - .15), .62 + .52 * T_ ** 2 + .10 * U_ ** 2 * (1 - T_ ** 2)], 2); C = np.zeros((10, 5, 4), np.float32)
    for k in range(5): C[:, k] = rgb(("#f58a25", "#fff4dc", "#2aa4dc", "#fff4dc", "#f58a25")[k])
    p.sheet(P, "stof", C, two=True); p.lathe([(.78, .004), (.78, .018), (0, .020)], "stof", rgb("#c8452e"), 28, (-.2, 0, 0)); p.lathe([(.60, .0205), (.52, .0215), (.44, .0205)], "stof", rgb("#f9cf2e"), 28, (-.2, 0, 0)); p.cyl((-.1, 0, 2.02), (-.1, 0, H + .9), .012, "stof", rgb(TOUW), 5); tros(p, (-.1, 0, 2.04), (0, 0, -1.), .34, 4, ["#ffb648", "#ff8a3c"], 5, .5, "kristal", .9, .20)


def grepen():
    """The way up the trunk: two poles with rungs and thick knobs in all colours, 13.6 m, its top at z 0 (the floor). x away from the trunk: his hands are at x 1.35."""
    p = Part(); g = np.random.default_rng(71)
    for e in (-1, 1): stam(p, (1.18, e * .52, -13.6), (1.18, e * .52, .95), .075, g, "#8a5f36")
    for k in range(40):
        z = -13.4 + .36 * k; stam(p, (1.22, -.60, z), (1.22, .60, z + g.uniform(-.03, .03)), .045, g, HOUT[k % 5], False)
        for e in (-1, 1): wikkel(p, (1.20, e * .52, z), (0, .5, 1), .078, 2, .016)
        y = (-.30, .26, -.02, .34, -.22)[k % 5]; q = Part(); f = geo.Field(); f.ell(np.zeros(3), np.array([.075, .115, .085]) * g.uniform(.9, 1.2), k=.02); f.ell(np.array([.05, .02, -.05]), np.array([.05, .07, .04]), k=.03, cut=True); V, T, N, op = klei(f, .022, 260, 1.); huid(q, "verf", V, T, N, np.column_stack([np.tile(kleur(VLAG[k % 5]), (len(V), 1)), np.ones(len(V))])); p.put(q, [(1.29, y, z + .02)], R=rotx(g.uniform(-.8, .8)))
    return p


def luik():
    """The hatch where the strip comes through the floor: a round cloth with a star, slit in eight; he pops up through it. Lies on the planks, x away from the trunk."""
    p = Part(); M = np.array([1.72, 0, 0]); t = np.linspace(0, 2 * PI, 33)[:-1]; p.pipe(np.column_stack([np.cos(t) * .62, np.sin(t) * .62, 0 * t + .035]) + M, .045, "stof", rgb(TOUW), 8, loop=True)
    for i in range(8):
        a0, a1 = i * PI / 4, (i + 1) * PI / 4; P = np.array([M + (0, 0, .045), M + (.6 * math.cos(a0 + .02), .6 * math.sin(a0 + .02), .03), M + (.62 * math.cos((a0 + a1) / 2), .62 * math.sin((a0 + a1) / 2), .03), M + (.6 * math.cos(a1 - .02), .6 * math.sin(a1 - .02), .03)]); k = rgb(("#e5352d", "#f9cf2e")[i % 2]); p.add("stof", P, [[0, 1, 2], [0, 2, 3]], None, None, k)
    return p


def zitje():
    """The seat of a rope way: the wheel runs on the rope at z 0, a round cushion 2.05 m lower."""
    p = Part(); w = Part(); w.lathe([(.03, -.03), (.10, -.03), (.075, 0), (.10, .03), (.03, .03)], "metaal", rgb("#e8b23a"), 20); p.put(w, [(-.14, 0, .075), (.14, 0, .075)], R=rotx(PI / 2)); p.box(-.24, .24, -.055, -.04, -.10, .16, "verf", rgb("#e5352d"), .02); p.box(-.24, .24, .04, .055, -.10, .16, "verf", rgb("#e5352d"), .02)
    p.cyl((0, 0, -.08), (0, 0, -2.0), .022, "stof", rgb(TOUW), 8); p.lathe([(0, -2.14), (.30, -2.14), (.34, -2.10), (.34, -2.07), (.28, -2.04), (0, -2.03)], "stof", rgb("#2aa4dc"), 28, hard=80); p.lathe([(.343, -2.095), (.352, -2.085), (.343, -2.075)], "stof", rgb("#fff4dc"), 28); p.cyl((0, -.20, -1.05), (0, .20, -1.05), .024, "hout", rgb("#c59a63"), 9); p.ball((0, 0, -2.2), .07, "stof", rgb(TOUW), 10, 6); wikkel(p, (0, 0, -1.05), (0, 0, 1), .024, 3, .014); return p


def touw():
    """A piece of rope along x, one metre: the game puts them one behind the other."""
    p = Part(); t = np.linspace(0, 1, 9)
    for k in range(3): a = t * 4 * PI + k * 2 * PI / 3; p.pipe(np.column_stack([t, np.cos(a) * .017, np.sin(a) * .017]), .019, "stof", rgb(TOUW), 5, caps=False)
    return p



def slinger():
    """Five little flags on a cord, along x from 0 to 5, beside the rope way: so that he sees from afar where a rope runs to. The game stretches it."""
    p = Part(); t = np.linspace(0, 5, 31); hang = -.05 * np.sin((t % 1.) * PI); p.pipe(np.column_stack([t, 0 * t, hang]), .012, "stof", rgb("#fff4dc"), 5, caps=False)
    for k, c in enumerate(("#e5352d", "#ffd21f", "#2aa4dc", "#ff7fb8", "#3fb54a")):
        x = np.linspace(k + .34, k + .66, 7); z0 = -.05 * np.sin((x % 1.) * PI); q = np.linspace(0, 1, 6); m = k + .5; P = np.stack([m + (x - m)[None] * (1 - q)[:, None] ** .9, .05 * np.sin(q[:, None] * 4. + (x[None] - m) * 9. + k), z0[None] - .48 * q[:, None]], 2)
        p.sheet(P, "stof", rgb(c), None, True, two=True)
    return p

def tak():
    """The bough that carries the swings, for house 1: from its trunk over the edge, in the axes of the world; a cross beam hangs under it."""
    p = Part(); g = np.random.default_rng(75); c, s = math.cos(ZWAAI), math.sin(ZWAAI); r = 5.2 + .55; pt = lambda u, v, z: np.array([c * u - s * v, s * u + c * v, z]); f = geo.Field(); f.tube([pt(.3, 0, 5.4), pt(1.6, .05, 6.7), pt(3.6, -.05, 7.55), pt(5.4, .05, 7.85), pt(6.9, .1, 7.8), pt(8.0, .3, 8.3)], [.50, .36, .28, .22, .15, .04], k=.2); f.tube([pt(3.8, 0, 7.6), pt(4.7, .9, 8.3), pt(5.5, 1.7, 9.1)], [.16, .10, .03], k=.1); f.tube([pt(2.4, 0, 7.1), pt(3.0, -1.0, 7.9), pt(3.9, -1.9, 8.8)], [.17, .10, .03], k=.1)
    V, T, N, op = klei(f, .07, 4200, 1.); n = Ruis(76); V = V + N * (.03 * n(V * (1, 1, .4), .22, 2))[:, None]; mos = ramp(N[:, 2] + .3 * n(V, .4, 2), .3, .8); C = meng(kleur("#8b7a68"), kleur("#7da23c"), .7 * mos) * (.6 + .4 * op)[:, None]; huid(p, "hout", V, T, N, np.column_stack([np.clip(C, 0, 1), np.ones(len(V))]))
    stam(p, pt(r, -1.75, 7.48), pt(r, 1.75, 7.48), .10, g, "#8a5f36")
    for v in (-.35, .35): wikkel(p, pt(r, v, 7.66), (-s * .9, c * .9, .1), .30, 5, .028)
    return p


def schommel():
    """A swing: hangs from the origin, its board 6.7 m lower; x is where he looks."""
    p = Part()
    for e in (-1, 1): p.cyl((0, e * .30, .0), (0, e * .30, -6.72), .018, "stof", rgb(TOUW), 6); wikkel(p, (0, e * .30, -.02), (0, 1, 0), .10, 4, .018); wikkel(p, (0, e * .30, -5.9), (0, 0, 1), .018, 6, .014)
    p.box(-.17, .17, -.40, .40, -6.76, -6.70, "verf", rgb("#e5352d"), .02); p.box(-.172, .172, -.10, .10, -6.762, -6.698, "verf", rgb("#fff4dc"), .02)
    for e in (-1, 1): p.ball((0, e * .30, -6.80), .035, "stof", rgb(TOUW), 8, 5)
    return p


def rotsvoet():
    """The ledge a climbing tree stands on: a block of the cliff itself that sticks out, broken in layers, moss on its top. Middle of the trunk at the origin, the foot of the tree
    at z 0; its top lies on 1.1 so that the walls of root go into the stone; x points out over the edge. What lies on the side of the hill is inside the hill."""
    n = Ruis(83); G = np.linspace(0, 360, 361)[:-1]; A = np.radians(G)
    pr = np.array([(r, 1.12 - .05 * (r / 4.6) ** 2) for r in np.linspace(1.25, 4.5, 14)] + [(4.8, 1.0), (5.02, .82), (5.16, .55), (5.22, .2)] + [(5.22 - .95 * ramp(z, 0, -13.) - .25 * math.sin(-z * .8) * ramp(z, 0, -2.), z) for z in np.linspace(-.15, -16., 58)])
    R_ = pr[None, :, 0] * np.ones((len(G), 1)); V = np.stack([R_ * np.cos(A)[:, None], R_ * np.sin(A)[:, None], np.broadcast_to(pr[None, :, 1], R_.shape)], 2).reshape(-1, 3)
    AA = np.repeat(A, len(pr)); D = np.stack([np.cos(AA), np.sin(AA), 0 * AA], 1); z = V[:, 2].copy(); r = np.hypot(V[:, 0], V[:, 1]); rand = .075 * np.sin(AA * 3 + .8) + .05 * np.sin(AA * 5 + 2.6) + .035 * np.sin(AA * 8 + 1.1); V[:, :2] *= (1 + rand * ramp(r, 1.6, 4.4))[:, None]; zij = ramp(r, 4.3, 5.1) * ramp(z, 1.1, .5); W = V + .30 * np.stack([n(V, 3.), n(V + 50., 3.), n(V + 90., 3.)], 1)
    a, b, wie, scheef = cellen(W / (2.6, 2.6, 1.15), 7, True); a2, b2, _, s2 = cellen(W / (.95, .95, .5), 8, True); naad = 1 - ramp(b - a, 0, .10); naad2 = 1 - ramp(b2 - a2, 0, .12)
    uit = .52 * scheef + .16 * s2 + .22 * n(V, 2.4, 2) + .05 * n(V, .4, 2) - .26 * naad - .07 * naad2
    V = V + D * (np.clip(uit, -.75, .62) * zij)[:, None]; V[:, 2] += (1 - zij) * ramp(z, .3, .8) * (.09 * n(V, 1.7, 2) + .035 * n(V, .45, 2)) + zij * (.10 * n(V + 30., 1.2, 2) - .55 * ramp(z, .2, 1.) * ramp(n(V + 60., 1.8, 1), .05, .45))
    n_, m_ = len(G), len(pr); i, j = np.meshgrid(np.arange(n_), np.arange(m_ - 1), indexing="ij"); i, j = i.ravel(), j.ravel(); i1 = (i + 1) % n_
    q = np.stack([i * m_ + j, i * m_ + j + 1, i1 * m_ + j + 1, i1 * m_ + j], 1); T = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]]); N = geo.vertex_normals(V, T)
    if (N * D).sum() < 0: T, N = T[:, ::-1], -N
    c = meng(kleur("#565f68"), kleur("#8d9290"), np.clip(.45 + .5 * n(V, 2.2, 3) + .25 * scheef, 0, 1)); c = meng(c, kleur("#7c6b58"), np.clip(n(V + 70., 4., 2) * 1.2 - .30, 0, .45)); c = c * (1 - .50 * naad * zij - .25 * naad2)[:, None]
    mos = ramp(N[:, 2] + .55 * n(V, 1.3, 3), .55, .85); c = meng(c, meng(kleur("#3f5f22"), kleur("#6d8f35"), .5 + .5 * n(V, .7, 2)), .92 * mos)
    p = Part(); huid(p, "rots", V, T, N, np.column_stack([np.clip(c, 0, 1), np.ones(len(V))])); return p


def maak():
    d = {"Vloer%d" % i: (lambda i=i: vloer(i)) for i in range(4)}; d.update(Grepen=grepen, Luik=luik, Zitje=zitje, Slinger=slinger, Rotsvoet=rotsvoet, Touw=touw, Tak=tak, Schommel=schommel); return d
