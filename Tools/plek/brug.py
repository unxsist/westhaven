"""The two great bridges. West: a red suspension bridge with stepped towers, round cables and a gold star on each tower. East: white
pylons with the cables of a rainbow. Everything follows the same road as the game (Bridge and Crossing in IslandSim.cpp) and stands
where the towers and pillars always stood. Origin of the long parts: the middle of the bridge, z the height above the sea; of a tower:
the middle of the road between its legs."""
import colorsys
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *
from kasteel import rond
GROUND = 3.0
RED, DEEP, GOLD = "#cf2f1c", "#a8230f", "#f0b93a"
rng = np.random.default_rng(680)


def ease(p):
    p = np.clip(p, 0, 1)
    return p * p * (3 - 2 * p)


class W:                                                    # the bridge to the city in the west
    A, B, HALF, H, STEPS, RISE, RUN = -680., -141., 8.4, 76., 80, 19., 174.


class O:                                                    # and the long one in the east
    A, B, HALF, H, STEPS, RISE, RUN = 898., 1520., 11.7, 105., 104, 32., 218.


for K in (W, O):
    K.MID, K.SPAN, K.EDGE = (K.A + K.B) / 2, K.B - K.A, K.HALF + 1.51
    K.TOWER = K.SPAN * .167
    K.STEP = K.SPAN / K.STEPS
    K.deck = staticmethod(lambda x, K=K: GROUND + K.RISE * ease(np.minimum(x + K.SPAN / 2, K.SPAN / 2 - x) / K.RUN))
    K.TOP = float(K.deck(np.array(K.TOWER)))


def line(K, y, h, n=None, x0=None, x1=None):
    n = n or K.STEPS * 2
    x = np.linspace(-K.SPAN / 2 if x0 is None else x0, K.SPAN / 2 if x1 is None else x1, n + 1)
    return np.column_stack([x, np.full(n + 1, y), K.deck(x) + h])


def leuning(p, K, post, top, bars, kerb):
    """What he sees from the car: a kerb, a railing with bars and a round rail on top; a lamp at every fifth step."""
    for s in (-1, 1):
        e = s * (K.HALF - .19)
        p.sweep(line(K, e, 0), rect(-.17, .17, -.3, .42), "steenblok", kerb, up=(0, 0, 1))
        p.pipe(line(K, e, 1.5), .085, "staal", top, 10)
        p.pipe(line(K, e, .62), .04, "staal", post, 6)
        n = K.STEPS * 3
        x = np.linspace(-K.SPAN / 2, K.SPAN / 2, n + 1)
        z = K.deck(x)
        p.boxes(np.column_stack([x - .07, x + .07, np.full(n + 1, e - .09), np.full(n + 1, e + .09), z + .2, z + 1.5]), "staal", post, .02)
        m = K.STEPS * bars
        x = np.linspace(-K.SPAN / 2, K.SPAN / 2, m + 1)
        z = K.deck(x)
        p.boxes(np.column_stack([x - .022, x + .022, np.full(m + 1, e - .022), np.full(m + 1, e + .022), z + .62, z + 1.44]), "staal", post, 0)
        for i in range(1, K.STEPS, 5):
            x = -K.SPAN / 2 + i * K.STEP
            z = float(K.deck(np.array(x)))
            q = Part()
            q.lathe([(.34, 0), (.34, .5), (.22, .75), (.15, .9), (.10, 9.2), (.01, 9.25)], "staal", post, 12)
            a = np.linspace(0, PI * .5, 9)
            q.pipe([(0, 1.5 * (1 - math.cos(t)) * 1.0, 9.1 + 1.25 * math.sin(t)) for t in a] + [(0, 2.4, 10.36)], .075, "staal", post, 8)
            q.box(-.26, .26, 2.0, 3.5, 10.3, 10.52, "staal", post, .06).box(-.18, .18, 2.12, 3.4, 10.22, 10.31, "lamp", "#ffe2b0", .02)
            q.ball((0, 0, 9.3), .16, "goud", WHITE, 12, 8)
            p.put(q, [(x, e, z + .3)], 0 if s < 0 else PI)
    return p


def west_rand():
    """The road's sides: a red truss below, the railing, the cross beams."""
    K, p = W, Part()
    leuning(p, K, RED, "#fbf4e6", 18, "#e9e2d2")
    n = K.STEPS
    x = np.linspace(-K.SPAN / 2, K.SPAN / 2, n + 1)
    z = K.deck(x)
    for s in (-1, 1):
        y = s * (K.HALF + .30)
        p.sweep(line(K, y, -.55), rect(-.22, .22, -.38, .38), "staal", RED, up=(0, 0, 1))
        p.sweep(line(K, y, -3.9), rect(-.22, .22, -.26, .26), "staal", RED, up=(0, 0, 1))
        keep = z > 7.4
        for i in range(n + 1):
            if not keep[i]:
                continue
            p.box(x[i] - .16, x[i] + .16, y - .14, y + .14, z[i] - 3.8, z[i] - .6, "staal", RED, 0)
            if i < n:
                a, b = ((x[i], y, z[i] - 3.8), (x[i + 1], y, z[i + 1] - .8)) if i % 2 == 0 else ((x[i], y, z[i] - .8), (x[i + 1], y, z[i + 1] - 3.8))
                p.cyl(a, b, .13, "staal", RED, 6)
        # shoes for the hangers
        p.boxes(np.column_stack([x[1:-1] - .3, x[1:-1] + .3, np.full(n - 1, min(y, y + s * 1.0)), np.full(n - 1, max(y, y + s * 1.0)), z[1:-1] - .5, z[1:-1] - .1]), "staal", RED, .04)
    for i in range(1, n):
        if z[i] < 7.4:
            continue
        p.box(x[i] - .15, x[i] + .15, -K.HALF - .2, K.HALF + .2, z[i] - 3.95, z[i] - 3.6, "staal", DEEP, 0)
        p.box(x[i] - .15, x[i] + .15, -K.HALF - .2, K.HALF + .2, z[i] - 2.0, z[i] - 1.7, "staal", DEEP, 0)
        if i % 2 == 0:
            p.cyl((x[i], -K.HALF, z[i] - 3.8), (x[i], 0, z[i] - 1.9), .10, "staal", DEEP, 6).cyl((x[i], K.HALF, z[i] - 3.8), (x[i], 0, z[i] - 1.9), .10, "staal", DEEP, 6)
    return p


def kabel_west(x):
    """The height of the great cable above the sea."""
    K = W
    x = np.abs(np.asarray(x, float))
    top = K.TOP + K.H - 1.2
    low = float(K.deck(np.array(0.))) + 4.6
    mid = low + (top - low) * (x / K.TOWER) ** 2
    end = K.SPAN / 2 - 9
    u = np.clip((x - K.TOWER) / (end - K.TOWER), 0, 1)
    foot = float(K.deck(np.array(end))) + 1.0
    side = top + (foot - top) * u - 15 * u * (1 - u)
    return np.where(x <= K.TOWER, mid, side)


def kabel_y(K, x):
    """From the head of the towers a little inward to the side of the road."""
    return np.full_like(np.asarray(x, float), K.EDGE)


def west_kabel():
    K, p = W, Part()
    end = K.SPAN / 2 - 9
    x = np.concatenate([np.linspace(-end, -K.TOWER, 34)[:-1], np.linspace(-K.TOWER, K.TOWER, 57), np.linspace(K.TOWER, end, 34)[1:]])
    hang = np.array([-K.SPAN / 2 + i * K.STEP for i in range(1, K.STEPS)])
    hang = hang[(np.abs(hang) < end - 6) & (np.abs(np.abs(hang) - K.TOWER) > 3.5)]
    for s in (-1, 1):
        P = np.column_stack([x, s * kabel_y(K, x), kabel_west(x)])
        p.pipe(P, .40, "staal", RED, 12)
        a = np.column_stack([hang, np.full(len(hang), s * K.EDGE), kabel_west(hang)])
        b = np.column_stack([hang, np.full(len(hang), s * (K.HALF + 1.1)), K.deck(hang) - .2])
        far = a[:, 2] - b[:, 2] > 1.2
        for d in (-.16, .16):
            p.cyls(a[far] + [d, 0, 0], b[far] + [d, 0, 0], .05, "staal", tone(RED, .92), 5)
        t = np.gradient(kabel_west(hang), hang)
        w = unit(np.column_stack([np.ones(len(hang)), np.zeros(len(hang)), t]))
        p.cyls(a - w * .45, a + w * .45, .50, "staal", DEEP, 12)
        # the anchor at both ends
        for e in (-1, 1):
            X, Z = e * end, float(kabel_west(end))
            p.box(X - 3.4, X + 3.4, s * K.EDGE - 1.2, s * K.EDGE + 1.2, -2, Z + .1, "steenblok", "#efe6d6", .15)
            p.box(X - 2.8, X + 2.8, s * K.EDGE - 1.0, s * K.EDGE + 1.0, Z + .1, Z + .9, "staal", RED, .12)
    return p


def poot(p, y, tiers, bottom):
    """A leg: a core with thick corners and ribs, narrower with every step."""
    z0 = bottom
    for i, (z1, w, d) in enumerate(tiers):
        a, b = w / 2, d / 2
        p.box(-a + .22, a - .22, y - b + .22, y + b - .22, z0, z1, "staal", DEEP, .03)
        for sx in (-1, 1):
            for sy in (-1, 1):
                x, q = sx * (a - .30), y + sy * (b - .30)
                p.box(x - .30, x + .30, q - .30, q + .30, z0, z1, "staal", RED, .05)
        for u in np.linspace(-a, a, 5)[1:-1]:
            for sy in (-1, 1):
                q = y + sy * (b - .14)
                p.box(u - .16, u + .16, q - .14, q + .14, z0, z1, "staal", RED, .03)
        for u in np.linspace(-b, b, 4)[1:-1]:
            for sx in (-1, 1):
                x = sx * (a - .14)
                p.box(x - .14, x + .14, y + u - .16, y + u + .16, z0, z1, "staal", RED, .03)
        k = int((z1 - z0) / 6.2) + 1
        for z in np.linspace(z0, z1, k + 1)[1:-1]:
            p.box(-a - .02, a + .02, y - b - .02, y + b + .02, z - .16, z + .16, "staal", RED, .04)
        p.box(-a - .22, a + .22, y - b - .22, y + b + .22, z1 - .5, z1 + .05, "staal", RED, .08)
        p.box(-a - .02, a + .02, y - b - .02, y + b + .02, z1, z1 + .4, "staal", RED, .06)
        z0 = z1
    return p


def ligger(p, K, z0, z1, thick, wide, arch):
    """A beam between the legs, with panels and a rounded corner under it on either side."""
    p.box(-thick / 2 + .2, thick / 2 - .2, -wide, wide, z0, z1, "staal", DEEP, .02)
    for z, h in ((z0, .45), (z1 - .45, .45)):
        p.box(-thick / 2, thick / 2, -wide, wide, z, z + h, "staal", RED, .05)
    n = 9
    for k in range(n + 1):
        y = -wide + 2 * wide * k / n
        p.box(-thick / 2 + .02, thick / 2 - .02, y - .16, y + .16, z0 + .4, z1 - .4, "staal", RED, .02)
    for s in (-1, 1):
        a = np.linspace(0, PI / 2, 9)
        P = [(s * wide, z0), (s * wide, z0 - arch)] + [(s * (wide - arch * 1.35 * (1 - math.cos(t))), z0 - arch * (1 - math.sin(t))) for t in a[1:]]
        P = np.array(P)
        q = Part()
        q.plate(P if s > 0 else P, (), thick / 2 - .25, thick - .5, "staal", RED)
        for l in q.mats["staal"]:
            # the plate lies flat: stand it up, x of the plate along y, y of the plate along z
            M = np.array([[0, 0, 1], [1, 0, 0], [0, 1, 0]], float)
            p.add("staal", l[0] @ M.T, l[1], l[2] @ M.T, None, l[4][0])


def west_toren():
    K, p = W, Part()
    tiers = [(24., 5.2, 4.3), (43., 4.6, 3.8), (60., 4.0, 3.3), (K.H - .6, 3.4, 2.8)]
    bottom = 9.6 - K.TOP
    for s in (-1, 1):
        y = s * K.EDGE
        poot(p, y, tiers, bottom)
        p.box(-2.2, 2.2, y - 1.5, y + 1.5, K.H - .3, K.H + .5, "staal", RED, .12)
        p.cyl((-1.7, y, K.H - .7), (1.7, y, K.H - .7), .62, "staal", RED, 16)
        p.lathe_at = None
        rond(p, [(.35, K.H + .4), (.35, K.H + .9), (.22, K.H + 1.0), (.22, K.H + 1.5), (.01, K.H + 1.5)], "staal", "#fbf4e6", 16, (0, y))
        p.ball((0, y, K.H + 1.75), .42, "glowpaint", rgb("#ff3a24", .95), 16, 10)
        # rivets where he drives past
        for sx in (-1, 1):
            for sy in (-1, 1):
                for z in np.arange(-.6, 12, .55):
                    p.ball((sx * 2.32, y + sy * 2.15, z), .065, "staal", RED, 6, 4)
    w = K.EDGE - 1.2
    ligger(p, K, 22.6, 26.2, 3.0, w, 4.2)
    ligger(p, K, 42.0, 45.0, 2.6, w + .2, 3.4)
    ligger(p, K, 58.8, 61.4, 2.3, w + .4, 2.8)
    ligger(p, K, 71.6, 74.9, 2.1, w + .5, 2.6)
    # crosses below the road
    for x in (-1.2, 1.2):
        for a, b in (((x, -w, bottom + .5), (x, w, -4.6)), ((x, w, bottom + .5), (x, -w, -4.6))):
            p.cyl(a, b, .34, "staal", RED, 8)
    p.box(-1.8, 1.8, -w, w, -5.2, -4.2, "staal", RED, .06)
    # the gold star
    st = Part()
    upright(st, ster(3.0), [], .22, .22, "goud", WHITE)
    upright(st, ster(2.4), [], .42, .2, "goud", WHITE)
    for a in (0, PI):
        p.put(st, [(0, 0, 77.6)], a + PI / 2)
    p.cyl((0, 0, 74.8), (0, 0, 76.0), .22, "goud", WHITE, 12)
    return p


def voet(K, col):
    """A pier in the water: stepped blocks of stone with round noses. Origin: the sea, in the middle of the road."""
    p = Part()
    for s in (-1, 1):
        y = s * K.EDGE
        for z0, z1, w, d, wet in ((-9, .9, 6.6, 4.9, 1), (.9, 4.4, 6.2, 4.6, 0), (4.4, 7.6, 5.4, 4.0, 0), (7.6, 9.8, 4.6, 3.5, 0)):
            a = np.linspace(0, 2 * PI, 49)[:-1]
            r = lambda k: np.column_stack([np.sign(np.cos(a)) * np.abs(np.cos(a)) ** .5 * (w - k), y + np.sign(np.sin(a)) * np.abs(np.sin(a)) ** .5 * (d - k)])
            c = "#7d8078" if wet else col
            p.plate(r(.18)[::-1] if False else r(.18), (), z1, .25, "steenblok", c).plate(r(0), (), z1 - .2, z1 - z0 - .2, "steenblok", c)
        for k in range(4):
            x = -4.2 + k * 2.8
            p.box(x - .3, x + .3, y + s * 4.5 - .3, y + s * 4.5 + .3, -2, 2.4, "rubber", "#23262b", .08)
    return p


def pijler(K):
    """A round pillar under the ends, one metre high: the game makes it as long as it has to be. With a head and a foot of its own."""
    p = Part()
    rond(p, [(1.25, 0), (1.25, 1)], "steenblok", "#efe6d6", 32)
    return p


def kop(K, col):
    """The beam on two pillars, right under the road. Origin: its top in the middle."""
    p = Part()
    y = K.HALF * .64
    p.box(-1.5, 1.5, -y - 1.9, y + 1.9, -1.0, 0, "steenblok", "#efe6d6", .12)
    for s in (-1, 1):
        rond(p, [(1.22, -2.4), (1.26, -2.0), (1.62, -1.35), (1.62, -.95)], "steenblok", "#efe6d6", 32, (0, s * y))
    return p


def bollen(K, places, r=.24):
    p = Part()
    q = Part().ball((0, 0, 0), r, "brugbol", WHITE, 10, 7)
    for x, y, z, c in places:
        o = Part()
        for l in q.mats["brugbol"]:
            o.add("brugbol", l[0] + [x, y, z], l[1], l[2], None, rgb(c))
        p.merge(o) if hasattr(p, "merge") else p.put(o, [(0, 0, 0)], 0)
    return p


def west_licht():
    """The lights on the great cables, and small ones along the railing."""
    K = W
    P = []
    end = K.SPAN / 2 - 12
    for x in np.arange(-end, end, 3.4):
        if abs(abs(x) - K.TOWER) < 2:
            continue
        for s in (-1, 1):
            P.append((x, s * K.EDGE, float(kabel_west(x)) + .58, "#ffd27a"))
    return bollen(K, P, .26)


def hue(k, s=.86, v=1.0):
    return tuple(colorsys.hsv_to_rgb(k, s, v))


def oost_rand():
    K, p = O, Part()
    leuning(p, K, "#2f86d6", "#ffffff", 16, "#eef0ee")
    s0 = np.array([(-K.HALF - .35, -.35), (-K.HALF - .35, .05), (K.HALF + .35, .05), (K.HALF + .35, -.35), (K.HALF - 3.4, -3.0), (-K.HALF + 3.4, -3.0)])
    p.sweep(line(K, 0, -.42, K.STEPS), s0[::-1], "staal", "#e8edf1", up=(0, 0, 1))
    for s in (-1, 1):
        p.sweep(line(K, s * (K.HALF + .42), -.55), rect(-.12, .12, -.32, .30), "staal", "#2f86d6", up=(0, 0, 1))
        p.sweep(line(K, s * (K.HALF + .56), -.45), rect(-.05, .05, -.08, .08), "glowpaint", rgb("#7fd0ff", .85), up=(0, 0, 1))
    return p


def oost_toren():
    """A white pylon: two slender legs that meet in a round arch, blue bands, a star on top."""
    K, p = O, Part()
    bottom = 9.6 - K.TOP
    H = K.H
    lean = 1.7
    # one line up the left leg, over the top and down the right leg
    Z0, ZA = bottom, H - 13.
    up = [(-K.EDGE + lean * (z - 0) / H if z > 0 else -K.EDGE, z) for z in np.linspace(Z0, ZA, 25)]
    r = -up[-1][0]
    arc = [(-r * math.cos(t), ZA + 13. * math.sin(t)) for t in np.linspace(0, PI, 33)[1:-1]]
    path = np.array(up + arc + [(-y, z) for y, z in up[::-1]])
    P = np.column_stack([np.zeros(len(path)), path])
    n = 32
    a = np.linspace(0, 2 * PI, n + 1)[:-1]
    t = np.gradient(P, axis=0)
    t = unit(t)
    X = np.array([1., 0, 0])
    rings = []
    for q, d in zip(P, t):
        k = min(1, max(0, (q[2] - bottom) / (H - bottom)))
        w, h = 2.7 - 1.0 * k, 2.15 - .75 * k
        v = np.cross(d, X)
        ca, sa = np.cos(a), np.sin(a)
        rings.append(q + np.outer(np.sign(ca) * np.abs(ca) ** .62 * w, X) + np.outer(np.sign(sa) * np.abs(sa) ** .62 * h, v))
    p.sheet(np.array(rings), "staal", "#f4f7f8", None, True, closed_v=True, flip=True)
    for s in (-1, 1):
        y = lambda z: s * (K.EDGE - lean * max(0, z) / H)
        for z in (6., 34.):
            p.box(-2.9 + z * .012, 2.9 - z * .012, y(z) - 2.25 + z * .009, y(z) + 2.25 - z * .009, z - .5, z + .5, "staal", "#2f86d6", .12)
        # the plates that hold the cables
        for k in range(1, 13):
            z = H - 29 + k * 2.35
            for d in (-1, 1):
                p.box(min(d * 1.2, d * 2.5), max(d * 1.2, d * 2.5), y(z) - .22, y(z) + .22, z - .5, z + .35, "staal", rgb(hue((k - 1) / 13.)), .06)
    w = K.EDGE - 1.6
    for z0, z1 in ((-5.4, -3.4), (32., 35.4)):
        p.box(-1.7, 1.7, -w, w, z0, z1, "staal", "#f4f7f8", .3)
    st = Part()
    upright(st, ster(3.4), [], .22, .22, "goud", WHITE)
    upright(st, ster(2.7), [], .42, .2, "goud", WHITE)
    for a_ in (0, PI):
        p.put(st, [(0, 0, H + 4.4)], a_ + PI / 2)
    p.cyl((0, 0, H + .8), (0, 0, H + 2.4), .3, "goud", WHITE, 12)
    p.ball((0, 0, H + 8.3), .36, "glowpaint", rgb("#ff3a24", .95), 14, 9)
    return p


def oost_kabel():
    K, p = O, Part()
    for t in (-1, 1):
        for s in (-1, 1):
            for d in (-1, 1):
                for k in range(1, 13):
                    z = K.TOP + K.H - 29 + k * 2.35
                    y = s * (K.EDGE - 1.7 * (z - K.TOP) / K.H)
                    x = t * K.TOWER
                    end = x + d * k * K.SPAN * .0127
                    a, b = np.array((x + d * 2.4, y, z)), np.array((end, s * (K.HALF + .5), float(K.deck(np.array(end))) - .1))
                    p.cyl(a, b, .23, "glowpaint", rgb(hue((k - 1) / 13.), .72), 10)
                    q = b + (a - b) / np.linalg.norm(a - b) * 2.2
                    p.cyl(b, q, .33, "staal", "#f4f7f8", 8)
    return p


def oost_licht():
    K = O
    P = []
    for i in range(0, K.STEPS + 1):
        x = -K.SPAN / 2 + i * K.STEP
        for s in (-1, 1):
            P.append((x, s * (K.HALF - .19), float(K.deck(np.array(x))) + 1.72, hue((i / 13.) % 1., .75)))
    return bollen(K, P, .17)


LOOSE = ("BrugOostToren",)


def alle(parts):
    for name, f in dict(BrugWestRand=west_rand, BrugWestKabel=west_kabel, BrugWestToren=west_toren, BrugWestVoet=lambda: voet(W, "#efe6d6"), BrugWestKop=lambda: kop(W, RED),
                        BrugOostRand=oost_rand, BrugOostKabel=oost_kabel, BrugOostToren=oost_toren, BrugOostVoet=lambda: voet(O, "#e6e3dc"), BrugOostKop=lambda: kop(O, RED),
                        BrugPijler=lambda: pijler(W), BrugWestLicht=west_licht, BrugOostLicht=oost_licht).items():
        parts[name] = f()


if __name__ == "__main__":
    parts = Parts()
    alle(parts)
    if "--foto" in sys.argv:
        from mathutils import Matrix
        out = Path(sys.argv[sys.argv.index("--foto") + 1])
        obs = export(parts, False, LOOSE)
        gap = 300.
        for n, ob in obs.items():
            if n == "BrugPijler":
                ob.hide_render = True
                continue
            K, off = (W, 0.) if "West" in n else (O, gap)
            at = [(0, 0)]
            z = 0.
            if "Toren" in n or "Voet" in n:
                at = [(-K.TOWER, 0), (K.TOWER, 0)]
                z = K.TOP if "Toren" in n else 0.
            if "Kop" in n:
                z = float(K.deck(np.array(-K.SPAN / 2 + 12 * K.STEP))) - 1.2
                at = [(-K.SPAN / 2 + 12 * K.STEP, 0)]
            for i, (x, y) in enumerate(at):
                o = ob if i == 0 else ob.copy()
                if i:
                    bpy.context.scene.collection.objects.link(o)
                o.matrix_world = Matrix.Translation((x, -(y + off), z))
        # the road itself, for the picture only
        q = Part()
        for K, off in ((W, 0.), (O, gap)):
            q.sweep(line(K, off, -.1), rect(-K.HALF, K.HALF, -.1, .1), "rubber", "#5a5c60", up=(0, 0, 1))
        to_blender(q, "weg", material)
        stage(0)
        shoot(out / "brug1.png", (-330, 150, 40), (0, -10, 45), 30, (1200, 640), 12)
        shoot(out / "brug2.png", (-125, 3.5, W.TOP + 2.2), (-60, 0, W.TOP + 12), 20, (1000, 640), 12)
        shoot(out / "brug3.png", (-300, 480, 60), (0, 300, 60), 28, (1200, 640), 12)
        shoot(out / "brug4.png", (-150, 304.5, O.TOP + 2.2), (-60, 300, O.TOP + 14), 20, (1000, 640), 12)
    else:
        export(parts, True, LOOSE)
