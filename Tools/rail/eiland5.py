"""The stunt park in its colours (round eight, step 2): every ramp a beast of its own, with as many stars on its side as it is high, a gate on two piles of giant
tyres, tall flags, and tubes full of air that dance. Parts Eil<Name>. A ramp stands with its foot on x 0 and rises along +x (IslandSim.h: Ramps); IslandKleed.inl puts them down."""
from werk import *
from eiland import ster, TEAL, ORANGE, CREAM, WIT, GEEL, ROOD, ZWART, BLAUW

SCHANS = dict(EilSchansKikker=(24., 7., 6., "#43b449", "#2f8f3b", 1), EilSchansHaai=(32., 13., 7., "#2f86d8", "#1d5fa8", 2), EilSchansRaket=(44., 22., 8.5, "#e8432f", "#b52a22", 3), EilSchansMonster=(34., 16., 7.1, "#8a4fd0", "#6435a3", 3))
rond = lambda x, z, r, n=32, sx=1., sz=1.: np.array([(x + r * sx * math.cos(t), z + r * sz * math.sin(t)) for t in np.arange(n) / n * 2 * PI])
boog = lambda x, z, r, a0, a1, w, n=22: np.array([(x + r * math.cos(t), z + r * math.sin(t)) for t in np.linspace(a0, a1, n)] + [(x + (r - w) * math.cos(t), z + (r - w) * math.sin(t)) for t in np.linspace(a1, a0, n)])


def gezicht(kind, h, r):
    """The beast on the back of a ramp, as outlines (y, z) one over the other: [(colour, outline)]. h: how high the ramp is, r: half its width."""
    m = h * .5
    if kind == "EilSchansKikker":
        k = 2.6
        q = [("#8fe06a", rond(0, m - .45, k, sx=1.45, sz=.98))]
        for s in (-1, 1):
            q += [("#8fe06a", rond(s * 2.0, m + 1.75, 1.05)), (WIT, rond(s * 2.0, m + 1.85, .78)), (ZWART, rond(s * 1.85, m + 1.80, .42)), (WIT, rond(s * 1.85 + .14, m + 1.98, .13)), ("#ff9db0", rond(s * 2.7, m - .55, .42)), ("#2f8f3b", rond(s * .35, m + .35, .11, 12))]
        return q + [("#2f6b2a", boog(0, m + .45, 2.6, PI + .45, 2 * PI - .45, .26))]
    if kind == "EilSchansHaai":
        k = 5.4; z = m + .4
        q = [("#d9ecf8", rond(0, z - .6, k, sz=1.02)), ("#7c1f2c", np.vstack([boog(0, z - 1.0, 3.9, PI, 2 * PI, 0., 20)[:20], [(3.9, z - .3), (-3.9, z - .3)]])), ("#ff7d8c", rond(0, z - 3.6, 1.7, sz=.55))]
        n = 9
        for i in range(n):                                               # teeth above and below, blunt: he laughs
            x = -3.6 + 7.2 * (i + .5) / n; q.append((WIT, np.array([(x - .39, z - .28), (x, z - 1.25), (x + .39, z - .28)])))
            if 0 < i < n - 1:
                f = z - 1.0 - math.sqrt(max(0, 3.86 ** 2 - x * x)); q.append((WIT, np.array([(x - .30, f + .10), (x + .30, f + .10), (x, f + .95)])))
        for s in (-1, 1):
            q += [(WIT, rond(s * 2.5, z + 2.3, 1.05)), (ZWART, rond(s * 2.25, z + 2.25, .58)), (WIT, rond(s * 2.25 + .2, z + 2.5, .19)), ("#1d5fa8", np.array([(s * 1.2, z + 3.5), (s * 3.7, z + 3.1), (s * 3.7, z + 3.5), (s * 1.3, z + 3.95)])[::s])]
        return q
    if kind == "EilSchansRaket":
        q = [("#ffd23a", ster(7.6, .60, 14) + [0, 7.2]), ("#ff8420", ster(5.8, .62, 14, .2) + [0, 7.0])]
        lijf = np.array([(-2.1, 7.4), (2.1, 7.4), (2.35, 11.5), (1.9, 15.4), (1.0, 18.0), (0, 19.5), (-1.0, 18.0), (-1.9, 15.4), (-2.35, 11.5)])
        for s in (-1, 1):
            q.append((BLAUW, np.array([(s * 1.9, 11.2), (s * 4.5, 7.4), (s * 4.3, 5.9), (s * 1.9, 7.5)])))
        q += [(WIT, lijf), (BLAUW, np.array([(-1.62, 16.5), (1.62, 16.5), (1.0, 18.0), (0, 19.5), (-1.0, 18.0)])), (BLAUW, rond(0, 13.6, 1.42)), ("#bfeaff", rond(0, 13.6, 1.12)), (BLAUW, np.array([(-.35, 6.2), (.35, 6.2), (.35, 9.9), (0, 10.5), (-.35, 9.9)])), (ZWART, rond(-.42, 13.75, .17, 14)), (ZWART, rond(.42, 13.75, .17, 14)), (ROOD, boog(0, 13.55, .62, PI + .3, 2 * PI - .3, .14, 12))]
        for x, c, a in ((-1.0, "#ff8420", 2.7), (0, ROOD, 4.0), (1.0, "#ff8420", 2.7)):
            q.append((c, np.array([(x - .72, 7.35), (x - .55, 7.35 - a * .5), (x, 7.35 - a), (x + .55, 7.35 - a * .5), (x + .72, 7.35)])))
        return q
    z = m + .3                                                            # one large eye, two small horns, one tooth that sticks out
    q = [("#ffd23a", np.array([(s * 2.2, z + 4.6), (s * 3.9, z + 7.0), (s * 4.1, z + 3.6)])[::s]) for s in (-1, 1)]
    q += [("#b685f0", rond(0, z, 5.2, sz=1.05)), (WIT, rond(0, z + 1.5, 2.3)), ("#25b3a7", rond(.2, z + 1.4, 1.35)), (ZWART, rond(.2, z + 1.4, .74)), (WIT, rond(.62, z + 1.95, .30))]
    q += [("#4a1f6e", np.vstack([boog(0, z - 1.3, 2.7, PI, 2 * PI, 0., 18)[:18]])), ("#ff7d8c", rond(.3, z - 3.25, 1.15, sz=.5)), (WIT, np.array([(-1.7, z - 1.31), (-.7, z - 1.31), (-1.2, z - 2.4)])), (WIT, np.array([(.9, z - 1.31), (1.7, z - 1.31), (1.3, z - 2.1)]))]
    return q


def schans(p, naam):
    run, h, r, c, c2, n = SCHANS[naam]; top = lambda x: x * h / run - .30; k = run / h
    rng = np.random.default_rng(len(naam))
    for s in (-1, 1):
        y = r + .05
        plaat(p, [(.75 * k * .3, -.12), (run - .02, -.12), (run - .02, top(run))], (), y, s, .06, "lak", c)
        # what runs along the side: bubbles, waves, flames, spots, never outside the wedge
        q = []
        if naam == "EilSchansKikker":
            while len(q) < 26:
                x, z, a = rng.uniform(4, run - .9), rng.uniform(.4, h), rng.uniform(.16, .52)
                if z + a * 1.15 < top(x - a) and all(math.hypot(x - u, z - v) > a + b + .12 for u, v, b in q) and (x < run - 6.2 or z < .9):
                    q.append((x, z, a))
            for x, z, a in q:
                plaat(p, rond(x, z, a, 18), (), y + .006, s, .012, "lak", "#8fe06a")
        elif naam == "EilSchansHaai":
            for j, col in enumerate(("#7cc4f5", "#1d5fa8")):
                x = np.linspace(3 + 3 * j, run - .05, 60); g = np.minimum(np.maximum(top(x) - .4, -.1), 2.7 - 1.15 * j + .42 * np.sin(x * 1.15 + j * 1.7))
                plaat(p, np.vstack([np.column_stack([x, g]), [(run - .05, -.11), (3 + 3 * j, -.11)]]), (), y + .006 + .006 * j, s, .012, "lak", col)
        elif naam == "EilSchansRaket":
            for j, col in enumerate((ORANGE, GEEL)):
                f = 1 - .34 * j; pts = [(run - .05, -.11), (5 + 4 * j, -.11)]
                for i in range(7 - j):
                    x0 = 7 + 5.3 * i + 2.4 * j; pts += [(x0 + 1.6, max(.1, min(top(x0 + 1.6) - 1.3, 7.2 * f) * .32)), (x0 + 3.0, max(.3, min(top(x0 + 3) - 1.3, (5.4 + 3.4 * math.sin(i * 2.2 + 1)) * f)))]
                pts += [(run - .05, 2.6 * f)]; plaat(p, np.array(pts), (), y + .006 + .006 * j, s, .012, "lak", col)
        else:
            while len(q) < 22:
                x, z, a = rng.uniform(5, run - 1.4), rng.uniform(.6, h), rng.uniform(.30, .85)
                if z + a * 1.2 < top(x - a) and all(math.hypot(x - u, z - v) > a + b + .3 for u, v, b in q) and (x < run - 9.5 or z < 3.4):
                    q.append((x, z, a))
            for i, (x, z, a) in enumerate(q):
                plaat(p, rond(x, z, a, 20), (), y + .006, s, .012, "lak", ("#b685f0", "#25b3a7", "#6435a3")[i % 3])
        # how high it is, for whoever cannot read: one, two or three stars at the tall end
        a = min(1.35, h * .135)
        for i in range(n):
            plaat(p, ster(a * 1.16) + [run - 1.5 - a - i * a * 2.25, h * .60 - i * a * 2.25 / k], (), y + .02, s, .02, "lak", WIT); plaat(p, ster(a * .98) + [run - 1.5 - a - i * a * 2.25, h * .60 - i * a * 2.25 / k], (), y + .034, s, .02, "nacht", GEEL)
        for x in np.arange(3.0, run - .4, 2.0):
            p.ball((x, s * (r + .11), top(x) - .03), .11, "lamp", rgb("#ffe3a8"), 9, 6)
    plaat(p, [(-r, -.12), (r, -.12), (r, h - .10), (-r, h - .10)], (), 0, 1, .06, "lak", c, None, run + .09)
    w = .55
    for i in range(int(2 * r / w)):                                       # a chequered edge under the lip
        for j in range(2):
            u = -r + (i + .5) * (2 * r / int(2 * r / w)); plaat(p, [(u - w * .53, h - .12 - (j + 1) * w), (u + w * .53, h - .12 - (j + 1) * w), (u + w * .53, h - .12 - j * w), (u - w * .53, h - .12 - j * w)], (), 0, 1, .012, "lak", ZWART if (i + j) % 2 else WIT, None, run + .10)
    f = min(1., (r - .5) / 5.6, (h - 1.6) / 11.) if naam in ("EilSchansHaai", "EilSchansMonster") else 1.
    for i, (col, o) in enumerate(gezicht(naam, h if f == 1 else h, r)):
        o = np.asarray(o, float); o = (o - [0, h * .5]) * f + [0, h * .5 - .35]; o = o if area(o) > 0 else o[::-1]
        plaat(p, o, (), 0, 1, .012, "lak", col, None, run + .102 + i * .004)


def band(p, z, r, w, col, turn=0.):
    """A giant tyre that lies on its side: tread, a bright wall, a white ring."""
    turned(p, [(r * .52, 0), (r * .60, -.02), (r * .93, .02), (r, .14), (r, w - .14), (r * .93, w - .02), (r * .60, w + .02), (r * .52, w)], (0, 0, z), "z", "lak", col, 44)
    turned(p, [(r * .52, w), (r * .46, w - .1), (r * .46, .1), (r * .52, 0)], (0, 0, z), "z", "ijzer", ZWART, 44)
    for i in range(30):
        a = i * 2 * PI / 30 + turn; q = Part(); q.box(-.03, .07, -.13, .13, .16, w - .16, "ijzer", ZWART, .02); p.put(q, [(r * math.cos(a), r * math.sin(a), z)], yaw=a)


def poort(p):
    """The gate over the end of the asphalt, 92 m from pile to pile: a truss that arches, with the name in letters as large as a car, chequered cloth under it, a star on top. He drives through along x."""
    H = 46.; bow = lambda y: 7.4 + 8.2 * (1 - (y / H) ** 2)
    for s in (-1, 1):
        q = Part()
        for i, c in enumerate((ROOD, GEEL, TEAL, ORANGE, BLAUW)):
            band(q, .02 + i * 1.5, 2.15 - .09 * i, 1.46, c, i * .1)
        p.put(q, [(0, s * H, 0)]); turned(p, [(1.0, 0), (1.0, 1.2), (.2, 1.6), (.12, 1.7), (.10, 5.4), (.02, 5.45)], (0, s * H, 7.5), "z", "lak", WIT, 26)
        P = np.array([[(-.02 - u * 3.0, s * H + .18 * math.sin(u * 5) * (u + .2), 12.8 - .10 * u - v * 1.7) for v in (0, 1)] for u in np.linspace(0, 1, 13)]); p.sheet(P, "stof", ROOD if s > 0 else TEAL, None, True, two=True)
    n = 76; ys = np.linspace(-H + .6, H - .6, n + 1); z = bow(ys)
    for dx, dz, r in ((-.7, 0, .13), (.7, 0, .13), (0, 1.15, .11)):
        p.pipe([(dx, a, b + dz) for a, b in zip(ys, z)], r, "lak", WIT, 10)
    A, B = [], []
    for i in range(n):
        a, b = np.array([0, ys[i], z[i]]), np.array([0, ys[i + 1], z[i + 1]]); e = 1 if i % 2 else -1
        A += [a + [-.7, 0, 0], a + [-.7 * e, 0, 0], a + [.7 * e, 0, 0]]; B += [a + [.7, 0, 0], b + [0, 0, 1.15], b + [0, 0, 1.15]]
    p.cyls(np.array(A), np.array(B), .045, "lak", WIT, 7)
    for i in range(n):                                                   # chequered cloth
        for j in range(2):
            q = np.array([[(.05 * math.sin(y * .8), y, zz - .12 - (j + h) * .72) for h in (0, 1)] for y, zz in ((ys[i], z[i]), (ys[i + 1], z[i + 1]))]); p.sheet(q, "stof", ZWART if (i + j) % 2 else WIT, None, True, two=True)
    word, kleur = "STUNTPARK", (ROOD, ORANGE, GEEL, "#43b449", TEAL, BLAUW, "#8a4fd0", "#e0457b", ROOD); step = 5.0
    for s in (-1, 1):
        for i, ch in enumerate(word):
            y = -s * (i - 4) * step; k = -2 * 8.2 * y / H ** 2; right = np.array([0, 1, k]) * -s; up = np.array([0, -k, 1.0])
            write_on(p, ch, (s * .10, y, bow(y) + 1.25), right, up, 6.0, .42, "nacht", kleur[i], FONT, "CENTER", 1., 5)
    q = Part(); q.plate(ster(3.2), (), .25, .5, "nacht", GEEL); q.plate(ster(2.5), (), .30, .6, "lak", ORANGE); p.put(q, [(0, 0, bow(0) + 9.0)], R=FRONT);
    for s in (-1, 1):                                                    # the star stands on two legs behind the middle letter
        p.cyl((0, s * 2.1, bow(2.1) + 1.0), (0, s * 1.55, bow(0) + 7.0), .11, "lak", WIT, 10)
    for y in np.linspace(-H + 3, H - 3, 45):
        for dx in (-.7, .7):
            p.ball((dx, y, bow(y) - .16), .15, "lamp", rgb("#ffe3a8"), 10, 7)


def vaan(p, c, c2):
    """A tall flag in the shape of a feather."""
    t = np.linspace(0, 1, 15); mast = np.array([(.0 + .9 * max(0, u - .62) ** 1.6 * 4.2, 0, 6.2 * u) for u in t]); p.pipe(mast, .035, "lak", WIT, 8); turned(p, [(.34, 0), (.34, .10), (.12, .16), (.07, .4)], (0, 0, 0), "z", "ijzer", "#3a3f45", 18)
    for a, b, col in ((.16, .40, c2), (.40, .72, c), (.72, 1., c2)):
        u = np.linspace(a, b, 9); g = np.array([[(np.interp(v, t, mast[:, 0]) + w * 1.15 * (1 - max(0, v - .78) ** 2 * 18) * (1. if v > .24 else .55 + (v - .16) * 5.6), .09 * math.sin(v * 9 + w * 2) * w, 6.2 * v) for w in np.linspace(0, 1, 5)] for v in u]); p.sheet(g, "stof", col, None, True, two=True)


def pop(lijf, arm, kop, voet):
    """A tube full of air that dances: pieces of it, each with its foot at 0; IslandKleedShow.cpp strings them together."""
    turned(lijf, [(.40, -.10), (.44, .06), (.445, .5), (.44, .94), (.40, 1.10)], (0, 0, 0), "z", "stof", ROOD, 26); turned(lijf, [(.452, .40), (.462, .44), (.462, .56), (.452, .60)], (0, 0, 0), "z", "stof", GEEL, 26)
    turned(arm, [(.02, -.12), (.15, -.06), (.165, .1), (.165, .7), (.15, .86), (.02, .92)], (0, 0, 0), "z", "stof", GEEL, 14)
    turned(kop, [(.40, -.10), (.45, .1), (.47, .5), (.44, .92), (.30, 1.12), (.02, 1.18)], (0, 0, 0), "z", "stof", ROOD, 26)
    for s in (-1, 1):
        kop.ball((.40, s * .17, .74), .135, "stof", WIT, 12, 8); kop.ball((.50, s * .16, .75), .065, "stof", ZWART, 10, 7)
    a = np.linspace(-.95, .95, 13); kop.pipe([(.475 * math.cos(b), .475 * math.sin(b), .40 - .13 * math.cos(b * 1.6)) for b in a], .045, "stof", WIT, 8)
    for i in range(11):
        a = i * 2 * PI / 11; c, s = math.cos(a), math.sin(a); kop.pipe([(.12 * c, .12 * s, 1.12), (.22 * c, .22 * s, 1.42), (.42 * c, .42 * s, 1.60), (.62 * c, .62 * s, 1.50)], .035, "stof", (GEEL, ORANGE, TEAL)[i % 3], 6)
    turned(voet, [(.95, 0), (.95, .10), (.80, .22), (.62, .55), (.56, .58), (.40, .58), (.40, .30)], (0, 0, 0), "z", "lak", BLAUW, 30)
    for i in range(12):
        a = i * PI / 6; q = Part(); q.box(.60, .78, -.03, .03, .16, .46, "ijzer", ZWART, .01); voet.put(q, [(0, 0, 0)], yaw=a)


def wolk(x, z, r, c="#ffffff"):
    return [(c, rond(x + a * r, z + b * r, k * r, 24)) for a, b, k in ((-1.25, 0, .62), (-.45, .42, .80), (.45, .30, .92), (1.3, 0, .60), (0, -.12, .75))]


def wand(p, kind):
    """A painting for the bare back of a hangar, 34 m wide and 7 m high, its foot at 0; it looks along +y. First sky, then what flies there, then hills."""
    W = 17.0; golf = lambda z, a, k, f: np.vstack([[(x, z + a * math.sin(x * k + f)) for x in np.linspace(W, -W, 40)], [(-W, 0), (W, 0)]]); q = [("#58b9ea", np.array([(-W, 0), (W, 0), (W, 7), (-W, 7)]))]
    if kind == "EilWandVlieg":
        q += [("#ffe06a", rond(-11.6, 4.7, 1.55)), ("#fff0a8", rond(-11.6, 4.7, 1.15))] + wolk(12.2, 5.2, 1.0) + wolk(-4.6, 5.6, .8, "#e8f6ff") + wolk(3.8, 1.9, .9, "#e8f6ff")
        t = np.linspace(0, 1, 26); mid = np.column_stack([-16 + 19.5 * t, 1.6 + 2.35 * t ** 1.6]); q.append((WIT, np.vstack([mid + [0, .10 + .32 * 1], (mid - [0, .22])[::-1]])))     # its trail
        a = math.radians(14); R = np.array([[math.cos(a), math.sin(a)], [-math.sin(a), math.cos(a)]]); f = lambda o: np.asarray(o, float) @ R * 1.12 + [7.0, 4.55]
        q += [(TEAL, f([(-3.9, .1), (-5.2, 2.5), (-3.9, 2.5), (-2.2, .55)])), (WIT, f([(-4.4, .30), (-3.4, -.55), (3.2, -.72), (4.7, -.35), (5.1, .05), (4.3, .55), (3.0, .80), (-3.6, .70)])), (TEAL, f([(-4.2, -.02), (5.08, -.02), (4.7, -.35), (3.2, -.72), (-3.4, -.55)])), (ORANGE, f([(1.4, -.15), (-.2, -.15), (-2.2, -2.0), (-1.1, -2.0)])), (ORANGE, f([(-3.4, .15), (-4.3, .15), (-5.0, -.55), (-4.3, -.55)]))]
        q += [(BLAUW, f(rond(x, .32, .19, 16))) for x in np.linspace(-2.4, 2.2, 8)] + [(BLAUW, f([(3.1, .16), (4.4, .16), (4.1, .52), (3.1, .62)]))]
    else:
        for i, c in enumerate((ROOD, ORANGE, GEEL, "#43b449", BLAUW, "#8a4fd0")):
            r = 9.6 - .55 * i; q.append((c, np.array([(-6 + r * math.cos(t), -3.3 + r * math.sin(t)) for t in np.linspace(.36, PI - .36, 40)] + [(-6 + (r - .56) * math.cos(t), -3.3 + (r - .56) * math.sin(t)) for t in np.linspace(PI - .36, .36, 40)])))
        q += wolk(-14.0, 1.9, 1.0) + wolk(1.8, 1.8, 1.0) + wolk(14.2, 5.6, .8, "#e8f6ff")
        for x, z, k, c, d in ((8.6, 4.4, 1.0, ROOD, GEEL), (13.6, 2.9, .72, "#8a4fd0", "#ff9ec4"), (4.9, 5.5, .55, TEAL, WIT)):      # balloons
            b = lambda w: np.array([(x + w * k * 1.75 * math.sin(t) * (1 if t < 2.0 else 1), z + k * (.2 + 1.85 * math.cos(t) * (1 if math.cos(t) > 0 else 1.15))) for t in np.linspace(.0, 2 * PI, 33)[:-1]])[::-1]
            q += [(c, b(1)), (d, b(.62)), (c, b(.26)), ("#c98a4e", np.array([(x - .38 * k, z - 2.95 * k), (x + .38 * k, z - 2.95 * k), (x + .44 * k, z - 2.35 * k), (x - .44 * k, z - 2.35 * k)]))]
    q += [("#6cc75a", golf(1.05, .32, .33, 1.1)), ("#43a63e", golf(.60, .22, .52, 0.))]
    for i, (c, o) in enumerate(q):
        o = np.asarray(o, float); o = np.column_stack([np.clip(o[:, 0], -W, W), np.clip(o[:, 1], 0, 7)]); o = o if area(o) > 0 else o[::-1]; plaat(p, o, (), .03 + .004 * i, 1, .012 if i else .05, "lak", c)
    for a, b, c, d in ((-W - .12, W + .12, -.10, .06), (-W - .12, W + .12, 6.94, 7.12), (-W - .12, -W + .06, 0, 7), (W - .06, W + .12, 0, 7)):
        p.box(a, b, -.02, .20, c, d, "lak", WIT, .02)


LOOSE = tuple(SCHANS) + ("EilStuntPoort", "EilVaanA", "EilVaanB", "EilVaanC", "EilPopLijf", "EilPopArm", "EilPopKop", "EilPopVoet", "EilVerfSter", "EilWandVlieg", "EilWandBallon")


def make(parts, seats):
    for k in SCHANS:
        schans(parts[k], k)
    poort(parts["EilStuntPoort"]); vaan(parts["EilVaanA"], ORANGE, GEEL); vaan(parts["EilVaanB"], TEAL, WIT); vaan(parts["EilVaanC"], "#8a4fd0", "#ff9ec4"); pop(parts["EilPopLijf"], parts["EilPopArm"], parts["EilPopKop"], parts["EilPopVoet"])
    wand(parts["EilWandVlieg"], "EilWandVlieg"); wand(parts["EilWandBallon"], "EilWandBallon")
    parts["EilVerfSter"].plate(ster(2.4), (), .012, .014, "lak", GEEL)


def views(parts, out):
    P = parts; x = 0; al = []; helling = Part()
    for k, (run, h, r, *_) in SCHANS.items():
        q = Part(); q.sweep([(0, 0, -.2), (run, 0, h - .2)], [(-r, -.3), (r, -.3), (r, .3), (-r, .3)], "beton", "#777b80", True, up=(0, 0, 1)); al += [(P[k], (0, x, 0)), (q, (0, x, 0))]; x += 24
    look_at(scene(al), {"stunt_zij": ((8, -34, 6), (24, 30, 6), 62), "stunt_rug": ((92, 36, 7), (30, 36, 9), 56), "stunt_voor": ((-30, -14, 3), (20, 30, 6), 66)}, out, ground=0)
    look_at(scene([(P["EilStuntPoort"], (0, 0, 0))]), {"stunt_poort": ((-60, 8, 2.6), (0, 0, 10), 70), "stunt_poort2": ((-22, 30, 2.6), (0, 14, 10), 64)}, out, ground=0)
    look_at(scene([(P["EilWandVlieg"], (0, 0, 0)), (P["EilWandBallon"], (0, 0, 9))]), {"stunt_wand": ((0, 32, 6), (0, 0, 8), 62)}, out, ground=-1)
    d = [(P["EilPopVoet"], (0, 0, 0))] + [(P["EilPopLijf"], (.12 * i, 0, .5 + i)) for i in range(6)] + [(P["EilPopKop"], (.72, 0, 6.5))] + [(P["EilPopArm"].moved(R=rotx(s * 1.0)), (.5, s * .35, 5.2)) for s in (-1, 1)]
    look_at(scene(d + [(P["EilVaanA"], (0, 4, 0)), (P["EilVaanB"], (0, 7, 0)), (P["EilVaanC"], (0, 10, 0)), (P["EilVerfSter"], (6, 4, 0))]), {"stunt_pop": ((15, 3, 2.4), (0, 4, 3.8), 60)}, out, ground=0)
