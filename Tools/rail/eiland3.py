"""The boats between the islands with their jetty, and the ghost house of the fair with its little train (round eight, step 2). Parts Eil<Name>, like eiland.py.
Nobody is frightened here: every ghost smiles. The house has x to the right, y into the house and z up, its front stands on y 0; its walls and the way of the
train are the same numbers in Source/Eiland/IslandSpook.h and .inl."""
from werk import *
from eiland import loft, vleugel, ster, voetbal, TEAL, ORANGE, CREAM, WIT, GEEL, ROOD, ZWART, BLAUW

PAARS, NACHT, LIME, LILA, ROZE = "#5a3f96", "#241a45", "#9be04a", "#b79bf0", "#ff7fb0"
rotz = lambda a: np.array([[math.cos(a), -math.sin(a), 0], [math.sin(a), math.cos(a), 0], [0, 0, 1.0]])


# ------------------------------------------------------------------ the boat
def romp(p, kleur, streep):
    """The hull: 11.6 m long, 4.2 wide, its deck .95 above the water (z 0)."""
    S = [(-5.7, 1.62, .62), (-5.4, 1.82, .72), (-4.2, 2.02, .84), (-1.5, 2.10, .90), (1.5, 2.08, .90), (3.2, 1.90, .86), (4.4, 1.52, .74), (5.2, 1.02, .54), (5.7, .50, .30), (5.95, .06, .06)]
    sec = [(1.0, .95), (1.0, .78), (.995, .60), (.985, .40), (.96, .16), (.90, -.12), (.74, -.42), (.42, -.62), (0, -.68)]
    P = []
    for x, w, d in S:
        r = [(x - (.0 if z > 0 else .10 * abs(z)), w * a, z if z > 0 else z * d / .90) for a, z in sec]; P.append(r + [(x_, -y_, z_) for x_, y_, z_ in r[::-1][1:]])
    loft(p, np.array(P), "lak", lambda u, v, m: "#c9362c" if m[2] < -.02 else WIT if m[2] < .34 else streep if m[2] < .5 else kleur)
    dek = [(x, w * .985) for x, w, _ in S]; o = np.array(dek + [(x, -y) for x, y in dek[::-1]]); p.plate(o if area(o) > 0 else o[::-1], (), .952, .02, "plankhout", "#c08a52")
    p.pipe([(x, w + .03, .90) for x, w, _ in S] + [(x, -w - .03, .90) for x, w, _ in S[::-1]], .075, "rubber", "#22262a", 10, True)
    for s in (-1, 1):                                                  # the eyes and a smile at the bow: the brother of the little train
        q = Part(); a = math.atan2(1.52 - 1.02, .8); n = np.array([math.sin(a), s * math.cos(a), 0]); c = np.array([4.72, s * 1.36, .70])
        q.ball((0, 0, 0), .25, "lak", WIT, 18, 10); q.ball((.02, 0, .19), .13, "lak", ZWART, 14, 8); q.ball((.05, .05, .285), .04, "lak", WIT, 8, 5); R = along((0, 0, 0), n); p.put(q, [c], R=R)


def pinguin(p, at, yaw=0.):
    """The captain, 1.15 m tall: he looks along +x."""
    q = Part(); q.lathe([(.02, 0), (.24, .02), (.31, .18), (.33, .42), (.29, .66), (.22, .80), (.225, .92), (.20, 1.04), (.11, 1.13), (.01, 1.15)], "stof", "#23272e", 22, hard=70)
    b = Part(); b.ball((0, 0, 0), .30, "stof", WIT, 18, 10); q.put(b.moved(R=np.diag([.62, .84, 1.12])), [(.165, 0, .42)]); b = Part(); b.ball((0, 0, 0), .17, "stof", WIT, 14, 8); q.put(b.moved(R=np.diag([.6, .95, .8])), [(.125, 0, .95)])
    for s in (-1, 1):
        q.ball((.215, s * .075, .985), .030, "lak", ZWART, 10, 6); f = Part(); f.ball((0, 0, 0), .13, "lak", ORANGE, 12, 6); q.put(f.moved(R=np.diag([1.2, .75, .28])), [(.12, s * .14, .03)]); w = Part(); w.ball((0, 0, 0), .24, "stof", "#23272e", 12, 8); q.put(w.moved(R=np.diag([.9, .25, 1.0])), [(.12, s * .31, .56)], R=roty(-.75))
    q.lathe([(.055, 0), (.05, .05), (.0, .16)], "lak", ORANGE, 10); k = Part(); k.lathe([(.055, 0), (.045, .06), (.001, .17)], "lak", ORANGE, 12); q.put(k, [(.19, 0, .925)], R=roty(PI / 2 + .1))
    turned(q, [(.20, 1.07), (.235, 1.08), (.235, 1.12), (.20, 1.13), (.27, 1.24), (.25, 1.28), (.02, 1.29)], (0, 0, 0), "z", "lak", WIT, 24); turned(q, [(.236, 1.085), (.242, 1.09), (.242, 1.12), (.236, 1.125)], (0, 0, 0), "z", "lak", BLAUW, 24)
    o = np.array([(.16 + .16 * math.cos(t), .19 * math.sin(t)) for t in np.linspace(-PI / 2, PI / 2, 12)]); q.plate(o if area(o) > 0 else o[::-1], (), 1.09, .02, "lak", ZWART); p.put(q, [at], yaw=yaw)


def veer(p, soort):
    A, B = (ORANGE, BLAUW) if soort == "Bal" else ("#ff5d9e", "#8a4fd0"); romp(p, A, B)
    # railing, open amidships on both sides so that he steps in from a jetty
    for s in (-1, 1):
        for X in ((-5.2, -4.2, -3.0, -1.15), (1.15, 2.4, 3.4, 4.3, 5.0)):
            w = [np.interp(x, [-5.7, -4.2, -1.5, 1.5, 3.2, 4.4, 5.2, 5.7], [1.62, 2.02, 2.10, 2.08, 1.90, 1.52, 1.02, .5]) - .10 for x in X]; L = [(x, s * y) for x, y in zip(X, w)]
            for x, y in L:
                p.cyl((x, y, .95), (x, y, 1.78), .032, "lak", WIT, 8); p.ball((x, y, 1.80), .05, "lak", GEEL, 8, 5)
            p.pipe([(x, y, 1.76) for x, y in L], .034, "lak", B, 8); p.pipe([(x, y, 1.38) for x, y in L], .018, "chroom", WHITE, 7)
    # benches in the front, one across at the back, the wheel of the captain
    for x, f in ((2.9, 1), (3.95, 1), (-2.35, 1)):
        h = 1.35 if x < 3.5 else .95; h = 1.6 if x < 0 else h; p.box(x - .20, x + .20, -h, h, 1.30, 1.37, "hout", "#d79a58", .015); p.box(x - .26, x - .20, -h, h, 1.45, 1.78, "hout", "#d79a58", .015)
        for y in (-h + .15, h - .15):
            p.box(x - .16, x + .16, y - .04, y + .04, .95, 1.30, "ijzer", "#3a3f45", .01)
    p.box(-3.75, -3.35, -.42, .42, .95, 1.85, "lak", B, .06); q = Part(); R_ = .34; q.pipe([(0, R_ * math.cos(t), R_ * math.sin(t)) for t in np.linspace(0, 2 * PI, 25)[:-1]], .028, "hout", "#8a5a33", 8, True)
    for k in range(6):
        t = k * PI / 3; q.cyl((0, 0, 0), (0, (R_ + .10) * math.cos(t), (R_ + .10) * math.sin(t)), .018, "hout", "#8a5a33", 7)
    q.ball((0, 0, 0), .06, "messing", WHITE, 10, 6); p.put(q, [(-3.86, 0, 1.72)]); pinguin(p, (-4.45, 0, .95))
    # a roof with stripes on six poles, bulbs along its edge
    x0, x1, n = -5.4, -1.35, 7; xs = np.linspace(x0, x1, n + 1); t = np.linspace(-1, 1, 11); boog = lambda x: [(x, 1.98 * v, 3.10 + .42 * (1 - v * v)) for v in t]
    for i in range(n):
        P = np.array([boog(xs[i]), boog(xs[i + 1])]); k = np.cross(P[1, 5] - P[0, 5], P[0, 6] - P[0, 5]); p.sheet(P, "stof", WIT if i % 2 else A, None, True, flip=k[2] < 0); p.sheet(P - [0, 0, .03], "stof", CREAM, None, True, flip=k[2] > 0)
        for s in (-1, 1):
            m = (xs[i] + xs[i + 1]) / 2; w = xs[i + 1] - xs[i]; p.sheet(np.array([[(xs[i], s * 1.985, 3.11), (xs[i] + .001, s * 1.99, 2.94)], [(m, s * 1.985, 3.11), (m, s * 1.99, 2.82)], [(xs[i + 1], s * 1.985, 3.11), (xs[i + 1] - .001, s * 1.99, 2.94)]]), "stof", WIT if i % 2 else A, None, True, two=True)
            p.ball((m, s * 2.02, 3.13), .065, "lamp", rgb(("#fff1c4", "#ffd2e4", "#c9f0ff")[i % 3]), 9, 6)
    for x, w in ((-4.9, 1.70), (-1.5, 1.86)):
        for s in (-1, 1):
            p.cyl((x, s * w, .95), (x, s * w, 3.16), .05, "lak", WIT, 10)
    for x in (-4.4, -2.4):
        p.ball((x, 0, 3.36), .10, "lamp", rgb("#ffe9c0"), 10, 6)
    # what he sails to stands on the roof
    if soort == "Bal":
        p.cyl((-5.62, 0, .95), (-5.62, 0, 4.3), .07, "lak", WIT, 12); voetbal(p, (-5.62, 0, 5.05), .80)
    else:
        q = Part(); R_ = 1.15
        for y in (-.12, .12):
            q.pipe([(R_ * math.cos(a), y, R_ * math.sin(a)) for a in np.linspace(0, 2 * PI, 37)[:-1]], .035, "lak", WIT, 7, True)
        for k in range(8):
            a = k * PI / 4; c, s = math.cos(a), math.sin(a)
            for y in (-.12, .12):
                q.cyl((0, y, 0), (R_ * c, y, R_ * s), .022, "lak", GEEL, 6)
            q.ball((R_ * c, 0, R_ * s - .10), .17, "lak", (ROOD, GEEL, LIME, BLAUW, "#ff5d9e", TEAL, ORANGE, "#8a4fd0")[k], 12, 7); q.ball((R_ * c, -.16, R_ * s), .045, "lamp", rgb("#fff1c4"), 8, 5); q.ball((R_ * c, .16, R_ * s), .045, "lamp", rgb("#fff1c4"), 8, 5)
        q.cyl((0, -.2, 0), (0, .2, 0), .09, "chroom", WHITE, 12)
        for y in (-.18, .18):
            q.cyl((0, y, 0), (-.55, y * 1.6, -1.45), .04, "lak", B, 8); q.cyl((0, y, 0), (.55, y * 1.6, -1.45), .04, "lak", B, 8)
        q.cyl((0, 0, -1.4), (0, 0, -3.75), .07, "lak", WIT, 12); p.put(q, [(-5.62, 0, 4.75)])
    for s in (-1, 1):                                                  # life rings
        for x in (-2.0,):
            q = Part()
            for k in range(8):
                a0 = k * PI / 4; q.pipe([(.26 * math.cos(a0 + d), 0, .26 * math.sin(a0 + d)) for d in np.linspace(0, PI / 4, 5)], .07, "lak", ROOD if k % 2 else WIT, 9)
            p.put(q, [(x, s * 2.06, 1.42)])


def steiger(p):
    """A floating jetty of 16 x 3 m, its deck .95 above the water; the boat lies on the side of -y, the gangway comes in the middle of the other side."""
    n = 32
    for i in range(n):
        x0 = -8 + i * .5; p.box(x0 + .02, x0 + .48, -1.5, 1.5, .87, .95, "plankhout", ("#b98a55", "#a97a48", "#c29562")[(i * 7) % 3], .006)
    for s in (-1, 1):
        p.box(-8, 8, s * 1.44 - .08, s * 1.44 + .08, .55, .87, "hout", "#8a6038", .02); p.box(-7.7, 7.7, s * .9 - .45, s * .9 + .45, -.45, .52, "rubber", "#3a5f7a", .12)
    for x in (-7.8, -2.6, 2.6, 7.8):
        p.pipe([(x - .0, -1.56, .84), (x, -1.62, .60), (x, -1.56, .30)], .10, "rubber", "#22262a", 9)
        p.cyl((x, 1.62, -5.5), (x, 1.62, 2.1), .15, "hout", "#7a5532", 14); p.lathe([(.19, 0), (.19, .10), (.0, .22)], "lak", WIT, 14, at=(x, 1.62, 2.1))
    for a, b in ((-7.8, -1.7), (1.7, 7.8)):                            # a rail along the back, open where the gangway comes in; and at both ends
        X = np.linspace(a, b, 5)
        for x in X:
            p.cyl((x, 1.40, .95), (x, 1.40, 1.85), .03, "lak", WIT, 8)
        p.pipe([(x, 1.40, 1.85) for x in X], .035, "lak", TEAL, 8); p.pipe([(x, 1.40, 1.45) for x in X], .018, "chroom", WHITE, 7)
    for x in (-7.8, 7.8):
        for y in (-1.3, 0, 1.4):
            p.cyl((x, y, .95), (x, y, 1.85), .03, "lak", WIT, 8)
        p.pipe([(x, y, 1.85) for y in (-1.3, 0, 1.4)], .035, "lak", TEAL, 8)
    for x in (-6.9, 6.9):                                              # lamps like balls on the ends: one sees from the sea where to land
        p.cyl((x, 1.1, .95), (x, 1.1, 3.6), .055, "lak", TEAL, 12); p.ball((x, 1.1, 3.82), .27, "lamp", rgb("#fff1c4"), 16, 10)
    p.box(-6.0, -3.0, .72, 1.16, 1.36, 1.43, "hout", "#d79a58", .015); p.box(-6.0, -3.0, 1.18, 1.24, 1.52, 1.86, "hout", "#d79a58", .015)
    for x in (-5.7, -3.3):
        p.box(x - .04, x + .04, .76, 1.2, .95, 1.36, "ijzer", "#3a3f45", .01)


def loopbrug(p):
    """Six metres of gangway along x, its planks on top at z 0; posts down to four metres under it."""
    for i in range(12):
        x0 = -3 + i * .5; p.box(x0 + .02, x0 + .48, -1.25, 1.25, -.08, 0, "plankhout", ("#a97a48", "#c29562", "#b98a55")[(i * 5) % 3], .006)
    for s in (-1, 1):
        p.box(-3, 3, s * 1.1 - .07, s * 1.1 + .07, -.34, -.08, "hout", "#8a6038", .015)
        for x in (-2.25, .75):
            p.cyl((x, s * 1.18, -4.0), (x, s * 1.18, .95), .085, "hout", "#7a5532", 10); p.ball((x, s * 1.18, .98), .10, "lak", WIT, 10, 6)
        p.pipe([(-3, s * 1.18, .86), (3, s * 1.18, .86)], .045, "touw" if False else "hout", "#d8c49a", 7); p.pipe([(-3, s * 1.18, .44), (3, s * 1.18, .44)], .03, "hout", "#d8c49a", 6)


# ------------------------------------------------------------------ the ghosts
def geest(p, groot=False):
    """A ghost of .95 m that looks along +x: a sheet with a wavy hem, round eyes, a laughing mouth, blushing cheeks, two stubs that wave."""
    n, m = (56, 26) if groot else (30, 13); t = np.linspace(0, 1, m); a = np.arange(n) / n * 2 * PI; mat = "nacht" if groot else "stof"; P = []
    for u in t:
        z = .95 * (1 - u) + .0; r = .335 * math.sqrt(max(0, 1 - ((z - .615) / .335) ** 2)) if z > .615 else .335 + (.615 - z) * .20
        w = max(0, (.42 - z) / .42); P.append([((r + .045 * w * math.sin(7 * q)) * math.cos(q), (r + .045 * w * math.sin(7 * q)) * math.sin(q), z + .075 * w * w * math.sin(7 * q + .6) + (.012 if u == 0 else 0)) for q in a])
    loft(p, np.array(P[::-1]), mat, WIT if not groot else "#f3f6ff"); g = lambda y, z: math.sqrt(max(.01, .335 ** 2 - y * y - max(0, z - .615) ** 2)) if z > .3 else .33
    for s in (-1, 1):
        q = Part(); q.ball((0, 0, 0), .062, "lak", ZWART, 16, 10); p.put(q.moved(R=np.diag([.42, .85, 1.3])), [(g(s * .115, .70) + .004, s * .115, .70)]); p.ball((g(s * .1, .73) + .032, s * .100, .735), .018, "lak", WIT, 8, 5)
        q = Part(); q.ball((0, 0, 0), .05, "lak", ROZE, 12, 6); p.put(q.moved(R=np.diag([.25, 1.1, .7])), [(g(s * .205, .60) + .002, s * .205, .60)])
        q = Part(); q.ball((0, 0, 0), .095, mat, WIT if not groot else "#f3f6ff", 14, 9); p.put(q.moved(R=np.diag([.8, 1.7, .72])), [(.06, s * .40, .50)], R=rotx(s * .5))
    lip = [(.105 * math.cos(t), -.115 * math.sin(t)) for t in np.linspace(0, PI, 15)]; tong = [(.062 * math.cos(t), -.058 + .040 * math.sin(t) - (.0 if math.sin(t) > 0 else -.050 * math.sin(t) * 0)) for t in np.linspace(0, PI, 9)] + [(-.04, -.088), (.0, -.100), (.04, -.088)]      # a laughing mouth: flat above, round below
    for o, c, d in ((lip, "#5a1330", .006), (tong, "#ff6f8a", .012)):
        o = np.array(o); q = Part(); plaat(q, o if area(o) > 0 else o[::-1], (), 0, 1, .02, "lak", c, None, 0.); p.put(q, [(g(.06, .50) + d + .016, 0, .585)], R=roty(.10))


def reus(p):
    """The large one that leans out of the roof, 7 m tall, with a hat and a bow: the sign of the house over the whole island, and light after dark."""
    q = Part(); geest(q, True); p.put(q, [(0, 0, 0)], scale=7.4); h = Part()
    turned(h, [(1.75, 0), (1.80, .06), (1.75, .14), (1.12, .16), (1.05, .30), (1.18, 2.1), (1.14, 2.2), (.02, 2.24)], (0, 0, 0), "z", "lak", "#2a2050", 40); turned(h, [(1.10, .22), (1.13, .24), (1.17, .72), (1.10, .74)], (0, 0, 0), "z", "nacht", LIME, 40); p.put(h, [(-.35, .55, 6.65)], R=rotx(-.22) @ roty(-.10))
    for s in (-1, 1):
        o = np.array([(0, -.16), (0, .16), (s * 1.15, .62), (s * 1.15, -.62)]); plaat(p, o if area(o) > 0 else o[::-1], (), 0, 1, .28, "nacht", ORANGE, None, 2.62) if False else None
        b = Part(); b.ball((0, 0, 0), .55, "nacht", ORANGE, 16, 10); p.put(b.moved(R=np.diag([.45, 1.15, .75])), [(2.52, s * .62, 2.85)], R=rotx(s * .25))
    p.ball((2.72, 0, 2.85), .30, "nacht", ROOD, 14, 9)


def pompoen(p):
    """A pumpkin with light in it, .62 across; it laughs along +x."""
    n, m = 40, 12; a = np.arange(n) / n * 2 * PI; P = []
    for u in np.linspace(.04, .98, m):
        t = (u - .5) * PI; P.append([(math.cos(t) * .31 * (1 - .10 * abs(math.sin(4 * q)) ** .6 + .05), 0, 0) for q in a]); P[-1] = [(r[0] * math.cos(q), r[0] * math.sin(q), .25 + .25 * math.sin(t)) for r, q in zip(P[-1], a)]
    loft(p, np.array(P), "lak", "#ff8a1f"); p.pipe([(0, 0, .48), (.01, .01, .56), (.05, .02, .62)], .032, "lak", "#5f8a2c", 8)
    for s in (-1, 1):
        q = Part(); o = np.array([(-.055, -.04), (.055, -.04), (0, .06)]); plaat(q, o, (), 0, 1, .02, "lamp", rgb("#ffd65a"), None, 0.); p.put(q, [(.285, s * .105, .32)], yaw=s * .35)
    q = Part(); o = np.array([(.14 * math.cos(t), -.10 * math.sin(t)) for t in np.linspace(0, PI, 12)] + [(-.10, .01), (-.05, -.035), (0, .012), (.05, -.035), (.10, .01)]); plaat(q, o if area(o) > 0 else o[::-1], (), 0, 1, .02, "lamp", rgb("#ffd65a"), None, 0.); p.put(q, [(.306, 0, .20)])


def spin(p):
    """A spider that comes down on its thread: as large as a football, violet, with a party hat, and it smiles. Its thread goes up 6 m."""
    p.cyl((0, 0, .2), (0, 0, 6.2), .012, "stof", WIT, 6); p.ball((-.10, 0, 0), .36, "stof", PAARS, 24, 14); p.ball((.24, 0, -.04), .25, "stof", "#7a5cc0", 20, 12)
    for s in (-1, 1):
        p.ball((.40, s * .10, .06), .085, "lak", WIT, 14, 9); p.ball((.47, s * .09, .06), .042, "lak", ZWART, 10, 7)
        for k in range(4):
            a = -.75 + k * .5; c, d = math.sin(a), s * math.cos(a); p.pipe([(c * .25, d * .25, 0), (c * .55, d * .55, .28 - .05 * k), (c * .85, d * .85, .05), (c * .92, d * .92, -.34)], .030, "stof", "#3a2a6a", 7); p.ball((c * .92, d * .92, -.35), .05, "stof", LIME, 8, 5)
    p.pipe([(.478 - 1.0 * y * y, y, -.10 + 2.6 * y * y) for y in np.linspace(-.10, .10, 7)], .014, "lak", "#ffb0c8", 6)
    q = Part(); q.lathe([(.13, 0), (.01, .34)], "lak", GEEL, 20); q.ball((0, 0, .36), .045, "lak", ROOD, 10, 6)
    for k in range(3):
        turned(q, [(.112 - k * .036, .05 + k * .09), (.116 - k * .036, .055 + k * .09), (.102 - k * .036, .09 + k * .09), (.098 - k * .036, .095 + k * .09)], (0, 0, 0), "z", "lak", ROOD, 18)
    p.put(q, [(.16, .10, .17)], R=rotx(-.35))


# ------------------------------------------------------------------ the house
BREED, DIEP, MUUR = 14.0, 20.0, 6.2
DEUR = (8.5, 11.9, 3.1)
SPOOR = [(-10.2, -2.0), (10.2, -2.0), (10.2, 17.0), (3.4, 17.0), (3.4, 3.2), (-3.4, 3.2), (-3.4, 17.0), (-10.2, 17.0)]; BOCHT = 2.4


def spoor(step=.4):
    """The way of the little train as the game has it: straight pieces and rounded corners (Way::Set), a closed line."""
    P = np.array(SPOOR); n = len(P); out = []
    for i in range(n):
        a, b, c = P[i - 1], P[i], P[(i + 1) % n]; u, w = unit2(a - b), unit2(c - b); p0, p1 = b + u * BOCHT, b + w * BOCHT; m = p0 + w * BOCHT; s = np.sign(-u[0] * w[1] + u[1] * w[0])
        for t in np.linspace(0, PI / 2, 9):
            out.append(m - w * BOCHT * math.cos(t) - u * BOCHT * math.sin(t))
    out = np.array(out); fine = []
    for i in range(len(out)):
        a, b = out[i], out[(i + 1) % len(out)]; k = max(1, int(np.linalg.norm(b - a) / step)); fine += [a + (b - a) * j / k for j in range(k)]
    return np.array(fine)


def unit2(v):
    return v / np.linalg.norm(v)


def voor(p, outline, holes, dicht, thick, mat, col, sidecol=None):
    """A plate that stands in the front (or anywhere across y) and looks to -y: points (x, z), its face `dicht` metres before y 0."""
    q = Part(); f = lambda o: np.asarray(o, float); o = f(outline); plaat(q, o if area(o) > 0 else o[::-1], [f(h) for h in holes], 0, 1, thick, mat, col, sidecol, 0.); p.put(q, [(0, -dicht, 0)], R=rotz(-PI / 2))


def boogdeur(x0, x1, h, n=9):
    m, r = (x0 + x1) / 2, (x1 - x0) / 2; return [(x0, 0), (x1, 0)] + [(m + r * math.cos(t), h - r * .55 + r * .55 * math.sin(t)) for t in np.linspace(0, PI, n)]


def huis(p):
    W, D, H = BREED, DIEP, MUUR; rng = np.random.default_rng(8)
    # ---- outside: the front is a face. Two round windows are its eyes, the platform lies under its grin, and one rides in at one side and out at the other.
    gevel = [(-W - .5, -.3), (W + .5, -.3), (W + .7, 6.6), (W - 1.6, 7.2), (W - 1.0, 9.0), (W - 4.4, 9.4), (6.4, 8.2), (4.2, 9.0), (3.4, 11.4), (0.4, 13.6), (-3.0, 11.0), (-4.4, 8.8), (-6.8, 8.4), (-9.0, 9.8), (-W + 1.2, 8.6), (-W + 1.4, 7.0), (-W - .8, 6.8)]
    deuren = [boogdeur(s * 10.2 - 1.7, s * 10.2 + 1.7, 3.1) for s in (-1, 1)]; oog = lambda x, z, r, n=30: [(x + r * math.cos(t), z + r * 1.08 * math.sin(t)) for t in np.arange(n) / n * 2 * PI]
    for h in deuren:
        h[0], h[1] = (h[0][0], -.3), (h[1][0], -.3)
    # doors reach down to the edge of the plate: cut them as notches
    lijn = [(-W - .5, 0)] + [(-11.9, 0)] + [(x, z) for x, z in boogdeur(-11.9, -8.5, 3.1)[2:][::-1]] + [(-8.5, 0), (8.5, 0)] + [(x, z) for x, z in boogdeur(8.5, 11.9, 3.1)[2:][::-1]] + [(11.9, 0)] + [(W + .5, 0)] + gevel[2:]
    voor(p, lijn, [oog(-3.1, 6.3, 1.45), oog(3.1, 6.3, 1.45)], .0, .30, "lak", PAARS, "#3d2a6e")
    for i in range(27):                                                # boards: thin dark lines, a little crooked
        x = -W + .3 + i * 1.05 + rng.uniform(-.1, .1); top = np.interp(x, [-14.8, -12.7, -12.65, -9, -6.8, -4.4, -3, .4, 3.4, 4.2, 6.4, 9.6, 12.3, 12.35, 14.7], [6.8, 7, 8.6, 9.8, 8.4, 8.8, 11, 13.6, 11.4, 9, 8.2, 9.4, 8.9, 7.1, 6.6]) - .15
        lo = 3.25 if 8.3 < abs(x) < 12.1 else 0
        for a, b in ([(lo, 4.6), (8.1, top)] if abs(abs(x) - 3.1) < 1.75 else [(lo, 2.2), (5.0, top)] if abs(x) < 6 else [(lo, top)]):
            if b > a + .1:
                p.box(x - .025, x + .025, -.335, -.28, a, b, "lak", "#3d2a6e", 0)
    for x, s in ((-3.1, 1), (3.1, -1)):
        voor(p, oog(x, 6.3, 1.72), [oog(x, 6.3, 1.42)], .06, .34, "lak", LIME); voor(p, oog(x, 6.3, 1.45), (), -.12, .05, "nacht", "#ffe26a"); voor(p, oog(x + s * .42, 6.05, .62), (), -.02, .06, "lak", ZWART); voor(p, oog(x + s * .30, 6.35, .17, 14), (), .05, .05, "nacht", WIT)
        b = np.array([(x - 1.9, 7.55 - s * .35), (x + 1.9, 7.55 + s * .35), (x + 1.8, 8.05 + s * .35), (x - 1.8, 8.05 - s * .35)]); voor(p, b, (), .22, .30, "lak", "#2a2050")
    grijns = [(-5.6, 4.7), (-5.0, 3.6), (-3.2, 2.75), (0, 2.45), (3.2, 2.75), (5.0, 3.6), (5.6, 4.7), (4.6, 4.15), (2.6, 3.75), (0, 3.62), (-2.6, 3.75), (-4.6, 4.15)]; voor(p, chaikin(np.array(grijns + [grijns[0]]), 0)[:-1], (), .05, .12, "lak", "#3a0f24")
    for x, h in ((-3.7, .44), (-2.2, .5), (-.75, .5), (.75, .5), (2.2, .5), (3.7, .44)):
        z = 3.62 + .055 * x * x * .55; voor(p, [(x - .52, z + .02), (x + .52, z + .02), (x + .44, z - h), (x - .44, z - h)], (), .12, .14, "nacht", WIT)
    neus = Part(); neus.ball((0, 0, 0), .62, "nacht", "#ff5d5d", 22, 14); p.put(neus, [(0, -.35, 5.05)])
    for s in (-1, 1):                                                  # round the doors: a frame of bones and a lantern
        for t in np.linspace(0, PI, 9):
            p.ball((s * 10.2 + 1.92 * math.cos(t), -.36, 2.2 + .95 * math.sin(t)), .20, "lak", CREAM, 10, 7)
        for z in (.35, .85, 1.35, 1.8):
            for q in (-1, 1):
                p.ball((s * 10.2 + q * 1.95, -.36, z), .19, "lak", CREAM, 10, 7)
        voor(p, [(s * 10.2 + x, 4.15 + z) for x, z in ster(.8)], (), .10, .16, "nacht", LIME if s > 0 else ORANGE)
    # ---- the sides, the back, the roof
    p.box(-W, -W + .3, 0, D, 0, H + .3, "lak", PAARS, 0); p.box(W - .3, W, 0, D, 0, H + .3, "lak", PAARS, 0); p.box(-W, W, D - .3, D, 0, H + .3, "lak", PAARS, 0)
    for s in (-1, 1):
        for k in range(4):
            y = 3.2 + k * 4.5; x = s * (W + .02); p.box(min(x, x + s * .10), max(x, x + s * .10), y - .75, y + .75, 2.2, 4.4, "lak", LIME, .03); p.box(min(x, x + s * .14), max(x, x + s * .14), y - .58, y + .58, 2.38, 4.22, "nacht", "#ffcf5a" if k % 2 else "#8ff07a", .02); p.box(min(x, x + s * .18), max(x, x + s * .18), y - .05, y + .05, 2.38, 4.22, "lak", "#2a2050", 0); p.box(min(x, x + s * .18), max(x, x + s * .18), y - .58, y + .58, 3.24, 3.34, "lak", "#2a2050", 0)
        for y in np.arange(.6, D, 1.1):
            p.box(min(s * W, s * (W + .02)), max(s * W, s * (W + .02)), y - .025, y + .025, .1, H + .2, "lak", "#3d2a6e", 0)
    n = 14; ys = np.linspace(.35, D + .35, n + 1)
    for s in (-1, 1):                                                  # two steep slopes with scales in rows
        rows = 9
        for r in range(rows):
            u0, u1 = r / rows, (r + 1) / rows; a, b = (s * (W + .6) * (1 - u0), H + .1 + 5.0 * u0), (s * (W + .6) * (1 - u1), H + .1 + 5.0 * u1); nrm = np.array([s * 5.0, 0, W + .6]); nrm = nrm / np.linalg.norm(nrm) * .09
            P = np.array([[(a[0] + nrm[0], y, a[1] + nrm[2]), (b[0], y, b[1])] for y in (ys[0], ys[-1])]); k = np.cross(P[1, 0] - P[0, 0], P[0, 1] - P[0, 0]); p.sheet(P, "lak", ("#33265e", "#3d2f70", "#2c2154")[r % 3], None, False, flip=k[2] < 0)
            P = np.array([[(a[0], y, a[1]), (a[0] + nrm[0], y, a[1] + nrm[2])] for y in (ys[0], ys[-1])]); p.sheet(P, "lak", "#1d1540", None, False, two=True)
    g = np.array([(-W - .3, H), (W + .3, H), (0, H + 5.0)]); q = Part(); plaat(q, g, (), 0, 1, .1, "lak", "#4a3380", None, 0.); p.put(q, [(0, D + .3, 0)], R=rotz(PI / 2))
    p.pipe([(0, y, H + 5.12) for y in np.linspace(.4, D + .35, 8)], .14, "lak", LIME, 8)
    for x, z, k in ((W - 1.0, 9.0, .06), (-W + 1.2, 8.6, -.08)):       # two crooked little towers on the corners
        q = Part(); turned(q, [(1.7, -2.6), (1.7, 1.6), (1.95, 1.7), (1.95, 1.9), (1.6, 1.95)], (0, 0, 0), "z", "lak", "#6a4cab", 20); turned(q, [(2.35, 1.8), (1.6, 3.0), (.8, 4.9), (.02, 7.0)], (0, 0, 0), "z", "lak", "#2a2050", 20); q.ball((0, 0, 7.05), .22, "nacht", LIME, 12, 8)
        for a in (-PI / 2, 0, PI):
            r = Part(); plaat(r, chaikin(np.array([(-.45, -.5), (.45, -.5), (.45, .4), (0, .95), (-.45, .4), (-.45, -.5)]), 1)[:-1], (), 0, 1, .06, "nacht", "#ffcf5a", None, 0.); q.put(r, [(1.72 * math.cos(a), 1.72 * math.sin(a), .3)], yaw=a)
        p.put(q, [(x, 1.7, z)], R=roty(k) @ rotx(k * .7))
    # ---- the platform, the rails
    p.box(-7.2, 7.2, -5.6, -3.0, -.4, .30, "plankhout", "#8a6a9a", .03); p.box(-7.2, 7.2, -3.12, -3.0, .30, .315, "nacht", LIME, 0)
    for x in (-7.0, -2.4, 2.4, 7.0):
        if abs(x) > 3:
            p.cyl((x, -5.4, .3), (x, -5.4, 2.7), .06, "lak", "#2a2050", 10); p.ball((x, -5.4, 2.95), .26, "lamp", rgb("#ffb347"), 16, 10)
    L = spoor(); nx = np.roll(L, -1, 0) - L; nx /= np.linalg.norm(nx, axis=1, keepdims=True); s_ = np.column_stack([-nx[:, 1], nx[:, 0]])
    for o in (-.36, .36):
        p.pipe([(x, y, .10) for x, y in L + s_ * o], .035, "chroom", WHITE, 6, True)
    for i in range(0, len(L), 2):
        q = Part(); q.box(-.09, .09, -.55, .55, .0, .07, "hout", "#5a4632", 0); p.put(q, [(*L[i], 0)], yaw=math.atan2(nx[i, 1], nx[i, 0]))
    # ---- inside
    vl = "#2b2140"; p.box(-W + .2, W - .2, .1, D - .2, -.4, .012, "beton", "#3a3350", 0); p.box(-W + .3, W - .3, .3, D - .3, H - .02, H + .12, "lak", "#141028", 0)
    for x, c in ((-W + .33, "#23306a"), (W - .33, "#23306a")):
        p.box(x - .03, x + .03, .3, D - .3, 0, H, "lak", c, 0)
    p.box(-W + .3, W - .3, D - .36, D - .3, 0, H, "lak", "#2a2458", 0)
    for a, b in ((-W + .3, -11.9), (-8.5, 8.5), (11.9, W - .3)):
        p.box(a, b, .0, .06, 0, H, "lak", "#2a2458", 0)
    for s in (-1, 1):
        p.box(s * 10.2 - 1.7, s * 10.2 + 1.7, 0, .06, 3.05, H, "lak", "#2a2458", 0)
    for x, y0, y1, c in ((6.8, .06, 13.4, "#3a2a6a"), (0, 6.6, D - .3, "#1f4a4a"), (-6.8, .06, 13.4, "#5a2a52")):
        p.box(x - .1, x + .1, y0, y1, 0, H, "lak", c, 0); e = y1 if y0 < 1 else y0; p.box(x - .16, x + .16, e - .12, e + .12, 0, H, "lak", LILA, .03)
        for f in (-1, 1):
            p.box(min(x + f * .1, x + f * .13), max(x + f * .1, x + f * .13), y0, y1, 1.0, 1.10, "lak", LILA, 0)
    for i in range(110):                                               # stars on the ceiling that always give light
        x, y = rng.uniform(-13.3, 13.3), rng.uniform(.8, 19.2); p.ball((x, y, H - .05), rng.uniform(.025, .06), "lamp", rgb(("#fff6d0", "#c9f0ff", "#ffd2f0")[i % 3]), 6, 4)
    # one: the gallery. Their faces look at whoever comes by.
    for i, y in enumerate((3.6, 6.8, 10.0, 13.2)):
        q = Part(); c = (LIME, ORANGE, ROZE, "#59d6ff")[i]; plaat(q, rrect(-.62, .62, -.80, .80, .12, 4), (), 0, 1, .10, "messing", rgb("#e8c060"), None, .0); plaat(q, rrect(-.50, .50, -.68, .68, .08, 4), (), 0, 1, .03, "lak", c, None, .02)
        o = [(.34 * math.cos(t), .10 + .36 * math.sin(t)) for t in np.linspace(0, PI, 12)] + [(-.34, -.42), (-.22, -.32), (-.11, -.42), (0, -.32), (.11, -.42), (.22, -.32), (.34, -.42)]; o = np.array(o); plaat(q, o if area(o) > 0 else o[::-1], (), 0, 1, .03, "lak", WIT, None, .04)
        for s in (-1, 1):
            plaat(q, [(s * .13 + .055 * math.cos(t), .16 + .085 * math.sin(t)) for t in np.arange(12) / 12 * 2 * PI], (), 0, 1, .03, "lak", ZWART, None, .06)
        plaat(q, [(.10 * math.cos(t), -.06 - .10 * math.sin(t)) for t in np.linspace(0, PI, 9)][::-1], (), 0, 1, .03, "lak", "#5a1330", None, .06); p.put(q, [(W - .40, y, 2.5)], yaw=PI)
        p.cyl((W - .42, y + 1.6, 2.0), (W - .75, y + 1.6, 2.0), .03, "messing", WHITE, 8); p.cyl((W - .75, y + 1.6, 1.98), (W - .75, y + 1.6, 2.30), .045, "lak", CREAM, 10); f = Part(); f.ball((0, 0, 0), .06, "lamp", rgb("#ffb347"), 10, 8); p.put(f.moved(R=np.diag([1, 1, 1.9])), [(W - .75, y + 1.6, 2.40)])
    p.box(11.6, 13.4, 18.0, 19.4, 0, .75, "hout", "#8a5a33", .05); p.box(11.5, 13.5, 19.0, 19.5, .75, 1.9, "hout", "#7a4c28", .05)
    for x in (12.0, 13.0):
        p.box(x - .06, x + .06, 17.96, 18.0, 0, .75, "messing", WHITE, .01)
    # two: the garden of pumpkins at night, with a tree that waves
    p.box(.12, 6.68, 6.7, 16.0, .0, .02, "gras", "#3f6a3a", 0); q = Part()
    q.pipe([(0, 0, 0), (.10, .1, .9), (-.10, .2, 1.7), (.15, .1, 2.5), (.05, .3, 3.2)], .20, "hout", "#4a3a5a", 10)
    for a, l, h in ((.4, 1.3, 2.2), (2.2, 1.2, 2.6), (3.9, 1.4, 1.9), (5.3, 1.0, 3.0)):
        c, s = math.cos(a), math.sin(a); q.pipe([(0, .15, h - .5), (c * l * .5, s * l * .5 + .1, h), (c * l * .8, s * l * .8, h + .7), (c * l * 1.0, s * l, h + .55)], .07, "hout", "#4a3a5a", 8)
    p.put(q, [(5.9, 11.4, 0)]); p.ball((5.72, 11.3, 1.5), .09, "lamp", rgb("#ffe26a"), 10, 7); p.ball((5.72, 11.62, 1.5), .09, "lamp", rgb("#ffe26a"), 10, 7)
    k = Part(); pompoen(k)
    for x, y, s, a in ((.95, 14.6, 1.1, .4), (1.4, 13.6, .7, .2), (.85, 11.4, .9, 0), (1.0, 8.6, 1.25, 0), (1.75, 7.9, .7, .5), (5.9, 14.4, 1.0, 2.8), (5.2, 9.0, .8, 3.0), (5.9, 8.2, 1.3, 3.3)):
        p.put(k, [(x, y, .01)], yaw=a, scale=s)
    for x, y in ((6.1, 15.6), (.8, 16.6)):                             # rounded stones with a smile, not a name
        q = Part(); plaat(q, chaikin(np.array([(-.38, 0), (.38, 0), (.38, .7), (.2, 1.0), (-.2, 1.0), (-.38, .7), (-.38, 0)]), 1)[:-1], (), 0, 1, .20, "steen", "#a9a4c0", None, 0.); p.put(q, [(x, y, 0)], yaw=PI if x > 3 else 0)
    p.put(k, [(0, 1.7, .01)], yaw=PI / 2, scale=1.5)                   # where the little ones dance round it
    # three: the ghosts have tea
    turned(p, [(.02, .02), (.45, .02), (.40, .10), (.09, .16), (.09, .80), (1.0, .86), (1.05, .90), (1.0, .94), (.02, .95)], (-5.3, 10.2, 0), "z", "hout", "#a8713f", 30); turned(p, [(1.03, .955), (1.10, .93), (1.12, .60), (1.10, .58)], (-5.3, 10.2, 0), "z", "stof", "#f7f5ee", 30)
    turned(p, [(.02, 0), (.12, 0), (.20, .08), (.20, .20), (.10, .27), (.03, .32)], (-5.3, 10.2, .96), "z", "lak", "#ff5d9e", 20); p.pipe([(-5.10, 10.2, 1.05), (-4.98, 10.2, 1.12), (-4.92, 10.2, 1.22)], .03, "lak", "#ff5d9e", 8)
    for a in (.5, 2.6, 4.7):
        turned(p, [(.02, 0), (.05, 0), (.085, .09), (.075, .09), (.02, .02)], (-5.3 + .7 * math.cos(a), 10.2 + .7 * math.sin(a), .96), "z", "lak", (GEEL, TEAL, ORANGE)[int(a)% 3], 14)
    turned(p, [(.02, 0), (.30, 0), (.30, .16), (.02, .17)], (-5.55, 9.75, .96), "z", "lak", CREAM, 20); p.ball((-5.55, 9.75, 1.17), .06, "lak", ROOD, 10, 6)
    q = Part(); q.cyl((0, 0, 0), (0, 0, -1.3), .012, "ijzer", "#22262a", 5); turned(q, [(.03, -1.3), (.34, -1.36), (.30, -1.44), (.03, -1.40)], (0, 0, 0), "z", "messing", WHITE, 24)
    for k_ in range(6):
        a = k_ * PI / 3; q.cyl((.30 * math.cos(a), .30 * math.sin(a), -1.38), (.30 * math.cos(a), .30 * math.sin(a), -1.20), .03, "lak", CREAM, 8); q.ball((.30 * math.cos(a), .30 * math.sin(a), -1.14), .05, "lamp", rgb("#ffb347"), 8, 6)
    p.put(q, [(-5.3, 10.2, H - .1)])
    # four: somebody jumps on the bed
    p.box(-13.5, -11.3, 9.0, 10.8, .25, .55, "hout", "#8a5a33", .05); p.box(-13.45, -11.4, 9.08, 10.72, .52, .82, "stof", WIT, .10); p.box(-12.9, -11.3, 9.0, 10.8, .70, .88, "stof", "#59a6ff", .08); p.box(-13.4, -12.95, 9.4, 10.4, .80, 1.02, "stof", WIT, .10); p.box(-13.62, -13.45, 8.9, 10.9, .0, 1.7, "hout", "#a8713f", .06); p.box(-11.36, -11.22, 8.9, 10.9, .0, 1.05, "hout", "#a8713f", .06)
    for y in (9.0, 10.8):
        p.ball((-13.53, y, 1.78), .12, "messing", WHITE, 10, 7)
    q = Part(); plaat(q, oog(0, 0, .75), (), 0, 1, .05, "lamp", rgb("#fff1c4"), None, 0.); plaat(q, oog(.28, .12, .62), (), 0, 1, .06, "lak", "#23306a", None, .02); p.put(q, [(-W + .40, 6.0, 3.9)])      # the moon behind the window


def deurtje(p):
    """One leaf of the swing doors: 1.66 wide along +y from its hinge, 2.5 high; both sides laugh."""
    o = np.array([(0, .12), (1.66, .12), (1.66, 2.62), (1.1, 2.78), (.5, 2.72), (0, 2.45)]); q = Part(); plaat(q, o if area(o) > 0 else o[::-1], (), 0, 1, .07, "lak", "#2f7d6a", None, .035); p.merge(q)
    for s in (-1, 1):
        q = Part(); c = .83
        for m, w in ((.45, 0), (1.21, 0)):
            plaat(q, [(m + .17 * math.cos(t), 1.75 + .22 * math.sin(t)) for t in np.arange(16) / 16 * 2 * PI], (), 0, 1, .02, "lak", "#ffe26a", None, .05); plaat(q, [(m + .07 * math.cos(t), 1.72 + .10 * math.sin(t)) for t in np.arange(12) / 12 * 2 * PI], (), 0, 1, .02, "lak", ZWART, None, .06)
        plaat(q, [(c + .5 * math.cos(t), 1.25 - .34 * math.sin(t)) for t in np.linspace(0, PI, 14)][::-1], (), 0, 1, .02, "lak", "#1c4a40", None, .05)
        p.put(q, [(0, 0 if s > 0 else 1.66, 0)], yaw=0 if s > 0 else PI)


def kar(p):
    """A car of the little train: 1.9 long, 1.24 wide, two seats behind each other's elbows, wings of a bat on its sides and a lantern in front. Its floor is .30 above the rails."""
    p.box(-.92, .90, -.52, .52, .14, .24, "ijzer", "#2a2f36", .03); p.box(-.88, .60, -.56, .56, .24, .30, "hout", "#6b4a86", .01)
    for x in (-.55, .55):
        for s in (-1, 1):
            q = Part(); q.lathe([(.05, -.05), (.15, -.05), (.16, 0), (.13, .05), (.05, .05)], "chroom", WHITE, 16); p.put(q, [(x, s * .40, .16)], R=rotx(PI / 2))
    zij = np.array([(-.95, .20), (.98, .20), (1.05, .55), (.92, .92), (.55, .80), (.20, .66), (-.25, .72), (-.62, 1.05), (-.95, 1.22)])
    for s in (-1, 1):
        q = Part(); o = zij; Q = np.array([(x, z) for x, z in o]); r = Part(); plaat(r, Q if area(Q) > 0 else Q[::-1], (), 0, 1, .06, "lak", "#7a3fc0", None, 0.); q.put(r, [(0, 0, 0)], R=rotz(-PI / 2)); p.put(q, [(0, s * .59 + (.03 if s < 0 else .03), 0)])
        v = np.array([(-.75, .52), (-.40, .86), (-.18, .70), (.05, .82), (.28, .70), (.50, .86), (.85, .52), (.55, .56), (.40, .42), (.22, .54), (.05, .34), (-.12, .54), (-.30, .42), (-.45, .56)]); r = Part(); plaat(r, v if area(v) > 0 else v[::-1], (), 0, 1, .02, "nacht", LIME, None, 0.)
        p.put(r, [(0, s * .62 + (0 if s < 0 else .0), 0)], R=rotz(-PI / 2) if s < 0 else rotz(-PI / 2) @ np.diag([-1., 1., 1.])) if s < 0 else p.put(r, [(0, .635, 0)], R=rotz(PI / 2))
    kap = np.array([[(x, .60 * v, z) for v in np.linspace(-1, 1, 7)] for x, z in ((.98, .20), (1.10, .45), (1.06, .72), (.92, .92), (.74, .94))]); p.sheet(kap, "lak", "#7a3fc0", None, True, two=True)
    p.box(-.62, -.16, -.54, .54, .30, .66, "stof", "#d8425a", .06); p.box(-.78, -.62, -.54, .54, .30, 1.28, "stof", "#d8425a", .06); p.box(-.96, -.80, -.60, .60, .20, 1.26, "lak", "#5a2f96", .04)
    p.pipe([(.62, -.46, .30), (.62, -.46, .95), (.62, .46, .95), (.62, .46, .30)], .028, "chroom", WHITE, 8)
    p.ball((1.13, 0, .62), .13, "lamp", rgb("#ffb347"), 14, 9); turned(p, [(.10, 0), (.16, .02), (.16, .06), (.12, .08)], (1.04, 0, .62), "x", "messing", WHITE, 18)


LOOSE = ("EilVeerBal", "EilVeerRad", "EilSteiger", "EilLoopbrug", "EilGeest", "EilReus", "EilPompoen", "EilSpin", "EilSpookhuis", "EilSpookdeur", "EilSpookkar")


def make(parts, seats):
    veer(parts["EilVeerBal"], "Bal"); veer(parts["EilVeerRad"], "Rad"); steiger(parts["EilSteiger"]); loopbrug(parts["EilLoopbrug"])
    geest(parts["EilGeest"]); reus(parts["EilReus"]); pompoen(parts["EilPompoen"]); spin(parts["EilSpin"]); huis(parts["EilSpookhuis"]); deurtje(parts["EilSpookdeur"]); kar(parts["EilSpookkar"])


def views(parts, out):
    P = parts
    look_at(scene([(P["EilVeerBal"], (0, 0, 0)), (P["EilVeerRad"], (3, 7.5, 0)), (P["EilSteiger"], (0, -3.8, 0), 180), (P["EilLoopbrug"], (0, -8.4, .95), 90)]), {"eil_veer": ((15, -13, 4.6), (-1, 0, 2.4), 50), "eil_veer_dek": ((1.6, .5, 2.6), (-5, 0, 1.7), 82)}, out, ground=0)
    D = P["EilSpookdeur"]; deur = [(D, (s * 10.2 - 1.7, -.02, 0), 90 - 90) for s in (-1, 1)]; g = P["EilGeest"]
    tab = [(g, (12.5, 18.4, .9), -90), (g, (.95, 1.7, .1), 90), (g, (-.95, 1.7, .1), 90), (g, (-6.1, 9.0, .5), 50), (g, (-6.2, 11.2, .5), -40), (g, (-12.4, 9.9, 1.1), 0), (g, (-13.0, 2.2, .4), 20), (g, (-7.6, 2.2, .4), 160), (P["EilSpin"], (-1.6, 13.2, 2.7), 180)]
    look_at(scene([(P["EilSpookhuis"], (0, 0, 0)), (P["EilReus"], (6.7, 3.6, 6.9), -90)] + tab + [(P["EilSpookkar"], (2 - 2.2 * i, -2.0, 0), 0) for i in range(2)]), {"eil_spook": ((-9, -27, 3.2), (0, 4, 6.4), 62), "eil_spook_zij": ((-34, -20, 15), (0, 8, 5), 50), "eil_spook1": ((10.2, 1.4, 1.7), (11.4, 12, 1.9), 80), "eil_spook2": ((3.4, 16.4, 1.7), (3.0, 6, 1.4), 84), "eil_spook3": ((-3.4, 3.6, 1.7), (-4.2, 12, 1.6), 84), "eil_spook4": ((-10.2, 16.4, 1.7), (-11.2, 6, 1.4), 84)}, out, ground=-.05)
    look_at(scene([(g, (0, 0, 0)), (P["EilPompoen"], (0, 1, 0)), (P["EilSpin"], (0, 2.3, .6)), (P["EilSpookkar"], (0, -1.6, 0))]), {"eil_geest": ((4.2, -.2, 1.3), (0, .4, .6), 48)}, out, ground=0)
