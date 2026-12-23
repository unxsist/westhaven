"""Trees, garlands, wreaths and lights."""
from basis import *


def grote(P):
    """The tree of the square: seventeen metres, two thousand lights, balls as big as his head and a star."""
    p, r = P["Boom"], rng(5)
    H, R = 17.0, 5.0
    ends, size = spruce(p, H, R, 3, z0=1.5, gap=.66)
    # A round planter of stone with presents painted on it, and a bench round it.
    p.lathe([(2.05, 0), (2.10, .62), (1.98, .70), (1.80, .70), (1.76, .56), (.0, .56)], "stone", "#c9c2b4", 40)
    p.lathe([(2.14, .18), (2.20, .24), (2.20, .40), (2.14, .46)], "gloss", RED, 40)
    order = r.permutation(len(ends))
    cols = (RED, GOLD, "#d3202a", "#1d5fd0", SILVER, GOLD, "#1c8f4a")
    placed = []
    for i in order:
        q, s = ends[i], size[i]
        rad = .10 + .042 * s
        a = q * [.985, .985, 1] - [0, 0, rad * 1.35]
        if any(np.linalg.norm(a - b) < rad * 4.6 for b, _ in placed): continue
        placed.append((a, rad))
        bauble(p, a, rad, cols[len(placed) % 7])
        if len(placed) > 210: break
    # Lights wound round it from the bottom to the top.
    z = np.linspace(1.75, 15.9, 6000)
    rr = R * (1 - (z - 1.5) / (H - 1.5)) ** .86 * .93 + .06
    ang = np.cumsum(np.concatenate([[0], np.diff(z) / .80 * 2 * PI]))
    pts = np.stack([np.cos(ang) * rr, np.sin(ang) * rr, z - .10 * rr], 1)
    L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(pts, axis=0), axis=1))])
    s = np.arange(0, L[-1], .27)
    pts = np.stack([np.interp(s, L, pts[:, k]) for k in range(3)], 1) + r.uniform(-.09, .09, (len(s), 3))
    bulbrow(p, pts, .050, (WARM, WARM, "#ffe3b0", WARM))
    # Bows of red ribbon, and candy canes among the branches.
    for k in range(26):
        f = .06 + .80 * ((k * .618) % 1)
        zz = 1.6 + (H - 1.6) * f
        rad = R * (1 - f) ** .86 * .97 + .1
        a = k * 2.39996
        out = np.array([math.cos(a), math.sin(a), 0])
        right = np.array([out[1], -out[0], 0])
        M = np.stack([right, out, [0, 0, 1.0]], 1)
        bow(p, out * rad + [0, 0, zz], .34 if f < .6 else .24, RED, R=M)
    q = P["Ster"]                                                   # it turns
    star3(q, (0, 0, 0), 1.05, .26, "lamp", "#ffd23e")
    star3(q, (0, 0, 0), .62, .40, "lamp", "#fff0b0")
    q.cyl((0, 0, -1.5), (0, 0, -.35), .06, "steel", GOLD, 10)


def kleine(P):
    """The tree in his living room: two metres twenty, in a red pot, everything on it within reach."""
    p, r = P["Kamerboom"], rng(8)
    H, R = 2.15, .82
    q = Part()
    ends, size = spruce(q, H - .30, R, 11, z0=.10, gap=.125, twigs=9, teeth=5)
    up = np.array([0, 0, .30])
    p.put(q, [up])
    ends = ends + up
    p.lathe([(.20, 0), (.27, .30), (.29, .31), (.29, .35), (.25, .35), (.24, .30), (.0, .30)], "gloss", RED, 28)
    p.lathe([(.255, .16), (.275, .17), (.282, .21), (.262, .22)], "gloss", GOLD, 28)
    cols = (RED, GOLD, BLUE, SILVER, "#ff6ec0", GOLD, GREEN)
    placed = []
    for i in r.permutation(len(ends)):
        rad = .030 + .014 * r.random()
        a = ends[i] * [.98, .98, 1] - [0, 0, rad * 1.4]
        if any(np.linalg.norm(a - b) < .135 for b in placed): continue
        placed.append(a)
        bauble(p, a, rad, cols[len(placed) % 7])
        if len(placed) > 70: break
    z = np.linspace(.46, H - .12, 1500)
    rr = R * (1 - (z - .4) / (H - .4)) ** .86 * .94 + .02
    ang = (z - .46) / .19 * 2 * PI
    pts = np.stack([np.cos(ang) * rr, np.sin(ang) * rr, z], 1)
    L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(pts, axis=0), axis=1))])
    s = np.arange(0, L[-1], .105)
    pts = np.stack([np.interp(s, L, pts[:, k]) for k in range(3)], 1)
    bulbrow(p, pts, .0125, (WARM, "#ff5a48", WARM, "#58a6ff", WARM, "#59e07c"))
    star3(p, (0, 0, H + .10), .15, .045, "lamp", "#ffd23e")


def krans(P):
    """A wreath for a door or a wall, front towards +y."""
    p, r = P["Krans"], rng(3)
    n = 46
    for ring, k0, l in ((.33, 0, .30), (.40, 1, .26), (.26, 2, .24)):
        for i in range(n if ring > .3 else 30):
            a = 2 * PI * i / (n if ring > .3 else 30) + k0
            c = np.array([math.cos(a) * ring, .03 + r.uniform(0, .05), math.sin(a) * ring])
            t = np.array([-math.sin(a), r.uniform(-.1, .55), math.cos(a)]) + np.array([math.cos(a), 0, math.sin(a)]) * r.uniform(-.5, .8)
            t = unit(t)
            up = unit(np.array([0, 1.0, 0]) - t * t[1])
            M = np.stack([t, np.cross(up, t), up], 1)
            p.put(frond(i % 4, 5, 4), [c], R=M, scale=l)
    for i in range(9):
        a = 2 * PI * i / 9 + .35
        bauble(p, (math.cos(a) * .34, .135, math.sin(a) * .34), .042, (RED, GOLD, RED)[i % 3])
    a = 2 * PI * np.arange(26) / 26
    bulbrow(p, np.stack([np.cos(a) * (.33 + .07 * np.sin(a * 5)), np.full(26, .13), np.sin(a) * (.33 + .07 * np.sin(a * 5))], 1), .014)
    bow(p, (0, .16, -.36), .20)


def slinger(P):
    """Four metres of spruce garland with lights and bows, to hang along a wall, a rail or a roof (front +y); its ends meet the next one."""
    p, r = P["Slinger"], rng(21)
    L, sag = 4.0, .34
    f = lambda x: np.array([x - L / 2, .05, -sag * 4 * (x / L) * (1 - x / L)])
    for i in range(46):
        x = (i + .5) / 46 * L
        d = unit(f(min(L, x + .05)) - f(max(0, x - .05))) * (1 if i % 2 else -1)
        t = unit(d + np.array([0, r.uniform(-.2, .7), r.uniform(-.75, .45)]))
        up = unit(np.array([0, .8, .6]) - t * float(np.dot(t, [0, .8, .6])))
        p.put(frond(i % 4, 5, 4), [f(x)], R=np.stack([t, np.cross(up, t), up], 1), scale=.34 * r.uniform(.85, 1.15))
    x = np.linspace(.08, L - .08, 30)
    bulbrow(p, np.array([f(v) for v in x]) + np.stack([np.zeros(30), .10 + 0 * x, .09 * np.sin(x * 11)], 1), .024)
    for x in (1.0, 2.0, 3.0): bauble(p, f(x) + [0, .10, -.16], .065, GOLD if x == 2 else RED)
    bow(p, f(.0) + [0, .13, -.04], .22)


def ijspegels(P):
    """Four metres of lights that hang down like icicles, for the edge of a roof (front +y)."""
    p, r = P["IJslicht"], rng(4)
    L = 4.0
    p.cyl((-L / 2, .03, 0), (L / 2, .03, 0), .010, "rubber", "#20262e", 5)
    pts, A, B = [], [], []
    for i in range(24):
        x = -L / 2 + (i + .5) / 24 * L
        n = (3, 6, 4, 8, 5)[i % 5]
        A.append((x, .03, 0)); B.append((x, .03, -.11 * n))
        pts += [(x, .03, -.11 * (k + 1)) for k in range(n)]
    p.cyls(A, B, .004, "rubber", "#d9e2ec", 3, caps=False)
    bulbrow(p, pts, .019, ("#eaf3ff", "#fff1d6"))


def lichtsnoer(P):
    """Six metres of coloured lights on a cable, with a sag. And the same in warm white."""
    for name, cols in (("Snoer", LIGHTS), ("SnoerWarm", (WARM,))):
        p = P[name]
        L, sag, n = 6.0, .55, 18
        x = np.linspace(0, 1, 25)
        q = np.stack([(x - .5) * L, 0 * x, -sag * 4 * x * (1 - x)], 1)
        p.cyls(q[:-1], q[1:], .009, "rubber", "#20262e", 4, caps=False)
        x = (np.arange(n) + .5) / n
        q = np.stack([(x - .5) * L, 0 * x, -sag * 4 * x * (1 - x) - .075], 1)
        for k, c in enumerate(cols):
            s = q[k::len(cols)]
            p.put(Part().lathe([(.0005, -.075), (.030, -.055), (.044, -.015), (.034, .025), (.016, .045)], "bulb", rgb(c), 9), s)
            p.put(Part().cyl((0, 0, .035), (0, 0, .085), .018, "rubber", "#20262e", 6), s)


def omboom(P):
    """Lights for a tree that is there already: a spiral round its trunk (one metre round it, one high) and a cloud for its crown (radius one)."""
    p, r = P["Stamlicht"], rng(9)
    t = np.linspace(0, 1, 44, endpoint=False)
    a = t * 2 * PI * 6
    bulbrow(p, np.stack([np.cos(a), np.sin(a), t], 1), .05)
    p = P["Kroonlicht"]
    n = 150
    k = np.arange(n) + .5
    ph, th = np.arccos(1 - 1.72 * k / n), PI * (1 + 5 ** .5) * k
    q = np.stack([np.cos(th) * np.sin(ph), np.sin(th) * np.sin(ph), np.cos(ph)], 1) * r.uniform(.90, 1.03, (n, 1))
    bulbrow(p, q, .017)


def straat(P):
    """For the lamp posts: a star with a tail of light in a frame of spruce; and a span over the street, fourteen metres wide."""
    p, r = P["Lampster"], rng(2)
    # It hangs beside the post: the post is at x = 0, the ornament towards +x, to be seen from both sides (+y and -y).
    c = np.array([.78, 0, 0])
    star3(p, c, .46, .10, "bulb", "#ffd873")
    for s in (0, 1): star3(p, c, .60, .05, "gloss", GOLD, turn=PI / 5)
    a = np.linspace(-.5 * PI, 1.5 * PI, 41)
    ring = np.stack([c[0] + np.cos(a) * .74, 0 * a, np.sin(a) * .74], 1)
    p.pipe(ring, .020, "steel", GOLD, 8)
    bulbrow(p, ring[:-1][::1] + np.array([0, .035, 0]), .026)
    bulbrow(p, ring[:-1][::1] - np.array([0, .035, 0]), .026)
    p.pipe([(0, 0, .52), (.30, 0, .60), (.52, 0, .66)], .022, "steel", GOLD, 8)
    p.pipe([(0, 0, -.52), (.30, 0, -.60), (.52, 0, -.66)], .022, "steel", GOLD, 8)
    for s in (1, -1):
        for k in range(7):
            t = unit(np.array([(k - 3) * .28, s * .35, -1.0 + .10 * abs(k - 3)]))
            up = unit(np.array([0, s, .2]) - t * float(np.dot(t, [0, s, .2])))
            p.put(frond(k % 4, 5, 4), [(c[0] + (k - 3) * .03, s * .03, -.66)], R=np.stack([t, np.cross(up, t), up], 1), scale=.42)
        bow(p, (c[0], s * .10, -.72), .20, R=np.array([[s, 0, 0], [0, s, 0], [0, 0, 1.0]]))
    # Over the street: x across. Two lines of light that meet under a big star.
    p = P["Overspan"]
    W = 14.0
    for z0, z1, top in ((0, -.95, .0), (0, -.35, .0)):
        x = np.linspace(-1, 1, 65)
        z = z0 + (z1 - z0) * (1 - np.abs(x) ** 1.7)
        q = np.stack([x * W / 2, 0 * x, z], 1)
        p.cyls(q[:-1], q[1:], .012, "rubber", "#20262e", 4, caps=False)
        L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))])
        s = np.arange(.12, L[-1], .20)
        bulbrow(p, np.stack([np.interp(s, L, q[:, k]) for k in range(3)], 1), .034)
    for x, s, h in ((0, .95, -1.45), (-3.4, .50, -1.0), (3.4, .50, -1.0)):
        star3(p, (x, 0, h), s, .14 * s, "bulb", "#ffd873")
        star3(p, (x, 0, h), s * 1.22, .07 * s, "gloss", GOLD, turn=PI / 5)
        for k in range(9 if x == 0 else 6):                           # a tail of falling light
            for e in (-1, 1):
                u = (k + 1) / 9
                bulbrow(p, [(x + e * (s * .4 + u * .9 * s), 0, h - s * .75 - u * u * 1.2 * s)], .032)
    for x in (-5.6, 5.6):
        for k in range(8): bulbrow(p, [(x + (k - 3.5) * .16, 0, -.35 - .13 * (3 - abs(k - 3.5)))], .03, ("#ff5a48",))


def alle(P):
    grote(P); kleine(P); krans(P); slinger(P); ijspegels(P); lichtsnoer(P); omboom(P); straat(P)
