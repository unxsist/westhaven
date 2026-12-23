"""The marina (jachthaven): yachts with a picture on every sail, the balloon sail with a face, little sailing boats, cruisers, sloops and houseboats, jetties and quay,
the duck with its lift and wash, and the tower with the slide. Metres; +x is ahead for whatever sails, z 0 the water (boats) or the floor (the rest).
  blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P jacht.py -- [--only A,B] [--foto DIR]
The numbers are those of IslandJachten.h."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *
from lanceer import opvlak
from kade import smooth, boogje

R0 = np.random.default_rng(23)
WIT, ROOD, GEEL, BLAUW, GROEN, ORANJE, ROZE, PAARS, DONKER, NACHT = "#f6f4ee", "#e2362b", "#ffc62b", "#2f7fd0", "#3aa655", "#ff7a1f", "#ff7fae", "#8a5bd6", "#2a2f35", "#1b2f57"
TEAKH, HOUT, HOUTD = "#b98a58", "#a9794a", "#6f4c2f"
REGEN = [ROOD, ORANJE, GEEL, GROEN, BLAUW, PAARS]
MAST = .9                                                       # the mast stands here on a yacht, and the boom begins at this height
GIEK = 2.6
HOOG = 10.6                                                     # how high the great sail goes above the boom


# ------------------------------------------------------------------ hulls
def romp(X, B, D, T, soft=4, n=46):
    s = np.linspace(X[0], X[-1], n)
    v = [np.interp(s, X, q).astype(float) for q in (B, D, T)]
    for q in v:
        for _ in range(soft):
            q[1:-1] = (q[:-2] + 2 * q[1:-1] + q[2:]) / 4
    return s, *v


def huid(p, vorm, a0, a1, mat, col, na=7, flare=.10, lift=0.):
    """A strip of the skin on both sides: a -1 the keel, 0 the water line, 1 the edge of the deck."""
    s, B, D, T = vorm
    for y in (-1, 1):
        rows = []
        for a in np.linspace(a0, a1, na):
            if a < 0:
                c = math.cos(a * PI / 2) ** .7
                w, z = B * (1 - flare) * c, D * abs(math.sin(a * PI / 2)) ** .9
            else:
                w, z = B * (1 - flare + flare * a), T * a
            rows.append(np.column_stack([s, y * (w + lift), z]))
        p.sheet(np.array(rows), mat, col, None, True, False, False, y > 0)


def spiegel(p, vorm, mat, col):
    """The flat stern."""
    s, B, D, T = vorm
    b, d, t = B[0], D[0], T[0]
    o = [(b * .9 * math.cos(q) ** .7, d * abs(math.sin(q)) ** .9) for q in np.linspace(-PI / 2, 0, 7)[1:]] + [(b, t)]
    o = [(0, d)] + o + [(-u, v) for u, v in o[::-1]]
    opvlak(p, o, (s[0], 0, 0), (0, -1, 0), (0, 0, 1), mat, col)


def dek(p, vorm, mat, col, inset=.03, zoff=0.):
    s, B, D, T = vorm
    p.sheet(np.array([np.column_stack([s, y * np.maximum(.001, B - inset), T + zoff]) for y in (-1, 1)]), mat, col, None, False, False, False, False)


def rand(p, vorm, r, mat, col):
    s, B, D, T = vorm
    for y in (-1, 1):
        p.pipe(np.column_stack([s, y * B, T]), r, mat, col, 8)
    p.pipe([(s[0], v * B[0], T[0]) for v in (-1, 0, 1)], r, mat, col, 8)


def stootwil(p, x, y, z, col=WIT):
    p.cyl((x, y, z - .28), (x, y, z + .28), .115, "laknieuw", col, 14).ball((x, y, z - .28), .115, "laknieuw", BLAUW, 14, 8).ball((x, y, z + .28), .115, "laknieuw", BLAUW, 14, 8).cyl((x, y, z + .36), (x, y * .97, z + .85), .012, "touw", "#e9e2cf", 6)


def lijntje(p, a, b, zak=.25, r=.022, col="#e9e2cf"):
    a, b = np.asarray(a, float), np.asarray(b, float)
    p.pipe([a + (b - a) * t - [0, 0, zak * 4 * t * (1 - t)] for t in np.linspace(0, 1, 9)], r, "touw", col, 6)


JX = [-5.0, -4.2, -2.4, -.2, 1.8, 3.6, 4.8, 5.4]


def jacht():
    """A yacht of 10.4 m, her sail in its bag on the boom. The band along the hull and the bag have the colour of their own."""
    p = Part()
    v = romp(JX, [1.22, 1.44, 1.62, 1.66, 1.46, .92, .36, .02], [-.14, -.32, -.54, -.60, -.50, -.32, -.10, .22], [.98, .97, .96, .99, 1.05, 1.15, 1.26, 1.33])
    s, B, D, T = v
    huid(p, v, -1, 0, "laknieuw", NACHT, 6)
    huid(p, v, 0, .10, "laknieuw", WIT, 2)
    huid(p, v, .10, .66, "laknieuw", WIT, 5)
    huid(p, v, .66, .84, "laknieuw", OWNPAINT, 3)
    huid(p, v, .84, 1, "laknieuw", WIT, 3)
    spiegel(p, v, "laknieuw", WIT)
    dek(p, v, "teak", TEAKH)
    rand(p, v, .035, "laknieuw", WIT)
    p.prism([(-1.5, -.10), (1.2, -.10), (.8, .10), (-1.1, .10)], -1.75, -.45, "laknieuw", NACHT)
    # the house: rounded, with long dark windows
    q = np.linspace(-1.55, 3.0, 16)
    W = np.interp(q, [-1.55, 0, 1.8, 3.0], [1.02, 1.04, .82, .30])
    H = np.interp(q, [-1.55, .4, 2.0, 3.0], [.62, .60, .40, .04])
    dz = np.interp(q, s, T)
    ang = np.linspace(0, PI, 15)
    p.sheet(np.array([np.column_stack([q, W * np.sign(math.cos(a)) * abs(math.cos(a)) ** .45, dz + H * abs(math.sin(a)) ** .55]) for a in ang]), "laknieuw", WIT, None, True, False, False, True)
    opvlak(p, [(W[0] * np.sign(math.cos(a)) * abs(math.cos(a)) ** .45, H[0] * abs(math.sin(a)) ** .55) for a in ang[::-1]], (-1.55, 0, float(dz[0])), (0, -1, 0), (0, 0, 1), "laknieuw", WIT)
    p.box(-1.60, -1.52, -.34, .34, 1.02, 1.50, "teak", HOUTD, .02)
    for y in (-1, 1):
        g = np.linspace(-1.1, 1.7, 8)
        p.sheet(np.array([[(x, y * (float(np.interp(x, q, W)) * (.995 if k == 0 else .93) + .012), float(np.interp(x, q, dz)) + float(np.interp(x, q, H)) * h) for x in g] for k, h in ((0, .32), (1, .72))]), "darkglass", "#9fd2e2", None, True, False, False, y > 0)
        p.pipe([(x, y * .74, float(np.interp(x, q, dz)) + float(np.interp(x, q, H)) + .10) for x in (-1.1, 0., 1.3)], .022, "teak", HOUTD, 8)
    p.box(.95, 1.5, -.27, .27, 1.52, 1.60, "darkglass", "#8fc8dc", .03)
    # the cockpit: benches, a floor of slats, the wheel
    p.box(-4.55, -1.62, -.98, -.52, .96, 1.34, "laknieuw", WIT, .04).box(-4.55, -1.62, .52, .98, .96, 1.34, "laknieuw", WIT, .04)
    for y in (-1, 1):
        p.box(-4.5, -1.7, y * .75 - .20, y * .75 + .20, 1.34, 1.39, "teak", TEAKH, .012).box(-4.55, -1.62, y * 1.06 - .05, y * 1.06 + .05, .96, 1.56, "laknieuw", WIT, .03)
    p.cyl((-3.75, 0, .96), (-3.75, 0, 1.78), .055, "lak", ALU, 10).box(-3.86, -3.64, -.14, .14, 1.62, 1.86, "laknieuw", DONKER, .03)
    a = np.linspace(0, 2 * PI, 25)[:-1]
    p.pipe([(-3.92, .46 * math.cos(t), 1.72 + .46 * math.sin(t)) for t in a], .022, "lak", ALU, 8, loop=True)
    for k in range(6):
        p.cyl((-3.92, 0, 1.72), (-3.92, .46 * math.cos(k * PI / 3), 1.72 + .46 * math.sin(k * PI / 3)), .010, "lak", ALU, 6)
    # mast, boom, bag, wires
    p.cyl((MAST, 0, 1.0), (MAST, 0, 14.1), .082, "lak", "#eceff0", 14).cyl((MAST - .10, 0, GIEK), (MAST - 5.0, 0, GIEK + .08), .062, "lak", "#eceff0", 12)
    p.pipe([(MAST - .16, 0, GIEK + .20), (MAST - 2.4, 0, GIEK + .24), (MAST - 4.7, 0, GIEK + .16)], .155, "laknieuw", OWNPAINT, 12)
    for z, w in ((5.6, 1.05), (9.6, .8)):
        p.cyl((MAST, -w, z), (MAST, w, z), .024, "lak", "#eceff0", 8)
    for a_, b_ in (((5.25, 0, 1.36), (MAST + .06, 0, 13.5)), ((-4.95, 0, 1.0), (MAST - .06, 0, 14.0))):
        p.cyl(a_, b_, .010, "lak", STEEL, 6)
    for y in (-1, 1):
        p.pipe([(MAST - .2, y * 1.60, 1.0), (MAST, y * 1.05, 5.6), (MAST, y * .8, 9.6), (MAST, 0, 13.4)], .009, "lak", STEEL, 6)
    p.cyl((MAST, 0, 14.1), (MAST, 0, 14.7), .010, "lak", STEEL, 6)
    p.sheet(np.array([[(MAST - .02 - .5 * u, .03 * math.sin(u * 6), 14.66 - .22 * k - (.11 - .22 * k) * u) for u in (0, .5, 1)] for k in (0, 1)]), "laknieuw", ROOD, None, True, two=True)
    # rails at bow and stern with a wire between, fenders, lines to the jetty, a life belt
    for y in (-1, 1):
        w = lambda x: float(np.interp(x, s, B)) * .96
        h = lambda x: float(np.interp(x, s, T))
        p.pipe([(5.1, y * .10, h(5.1) + .62), (4.4, y * w(4.4), h(4.4) + .62), (3.5, y * w(3.5), h(3.5) + .62), (3.5, y * w(3.5), h(3.5))], .017, "lak", STEEL, 8)
        p.pipe([(-4.9, y * .5, 1.62), (-4.9, y * w(-4.9), 1.62), (-3.9, y * w(-3.9), 1.60), (-3.9, y * w(-3.9), h(-3.9))], .017, "lak", STEEL, 8)
        for x in (-2.2, -.4, 1.6):
            p.cyl((x, y * w(x), h(x)), (x, y * w(x), h(x) + .60), .012, "lak", STEEL, 6)
        p.pipe([(x, y * w(x), h(x) + .59) for x in (-3.9, -2.2, -.4, 1.6, 3.5)], .007, "lak", STEEL, 5)
        for x in (-3.1, -.6, 1.9):
            stootwil(p, x, y * (float(np.interp(x, s, B)) + .12), .55)
        lijntje(p, (-4.8, y * 1.1, 1.02), (-6.5, y * 1.6, 1.32), .20)
    a = np.linspace(0, 2 * PI, 25)[:-1]
    for k, c in enumerate((ORANJE, WIT)):
        for j in range(2):
            t = np.linspace(k * PI / 2 + j * PI, k * PI / 2 + j * PI + PI / 2, 7)
            p.pipe([(-4.95, .75 + .26 * math.cos(q_), 1.34 + .26 * math.sin(q_)) for q_ in t], .055, "laknieuw", c, 8)
    return p


# ------------------------------------------------------------------ sails with pictures
def breed(v):
    return 4.75 * (1 - v) ** .9 + .75 * np.sin(PI * np.clip(v, 0, 1)) ** .8 * (1 - v) ** .15


def bol(x, z):
    """How far the great sail bulges at a place, seen from the foot of the mast at the boom."""
    v = np.clip(np.asarray(z) / HOOG, 0, 1)
    u = np.clip(-np.asarray(x) / np.maximum(.2, breed(v)), 0, 1)
    return .62 * np.sin(PI * u ** .75) * np.sin(PI * np.clip(v * .86 + .10, 0, 1)) ** .8


def lap(p, outline, col, lift, vorm=None, fine=.45, mat="fabric"):
    """A piece of coloured cloth sewn on both sides: an outline in x and z, bent with the sail."""
    from mathutils.geometry import tessellate_polygon
    from mathutils import Vector
    vorm = vorm or (lambda x, z: np.column_stack([x, bol(x, z), z]))
    o = np.asarray(outline, float)
    t = np.array(tessellate_polygon([[Vector((a, b, 0)) for a, b in o]]))
    P = o
    q = P[t]
    s = np.cross(q[:, 1] - q[:, 0], q[:, 2] - q[:, 0])
    t[s > 0] = t[s > 0][:, ::-1]
    t = t[np.abs(s) > 1e-9]
    for _ in range(5):                                            # smaller, until it follows the curve
        e = np.linalg.norm(P[t] - P[np.roll(t, -1, 1)], axis=2).max(1)
        big = e > fine
        if not big.any():
            break
        T = t[big]
        n = len(P)
        M = np.concatenate([(P[T[:, i]] + P[T[:, (i + 1) % 3]]) / 2 for i in range(3)])
        k = np.arange(len(T))
        a, b, c = n + k, n + len(T) + k, n + 2 * len(T) + k
        P = np.vstack([P, M])
        t = np.vstack([t[~big], np.column_stack([T[:, 0], a, c]), np.column_stack([a, T[:, 1], b]), np.column_stack([c, b, T[:, 2]]), np.column_stack([a, b, c])])
    V = vorm(P[:, 0], P[:, 1])
    N = np.cross(V[t[:, 1]] - V[t[:, 0]], V[t[:, 2]] - V[t[:, 0]])
    ax = 1 if vorm.__name__ != "ballon" else 0
    N = unit(np.where(N[:, ax:ax + 1] < 0, -N, N))
    vn = np.zeros_like(V)
    for i in range(3):
        np.add.at(vn, t[:, i], N)
    vn = unit(vn)
    w = np.cross(V[t[:, 1]] - V[t[:, 0]], V[t[:, 2]] - V[t[:, 0]])[:, ax] < 0
    t = np.where(w[:, None], t[:, ::-1], t)
    p.add(mat, V + vn * lift, t, vn[t], None, col)
    p.add(mat, V - vn * lift, t[:, ::-1], -vn[t[:, ::-1]], None, col)


def cirkel(x, z, r, n=30, r2=None, turn=0.):
    a = np.linspace(0, 2 * PI, n + 1)[:-1]
    u, v = r * np.cos(a), (r2 or r) * np.sin(a)
    return np.column_stack([x + u * math.cos(turn) - v * math.sin(turn), z + u * math.sin(turn) + v * math.cos(turn)])


def ringstuk(x, z, r0, r1, a0, a1, n=24):
    a = np.linspace(a0, a1, n)
    return np.r_[np.column_stack([x + r1 * np.cos(a), z + r1 * np.sin(a)]), np.column_stack([x + r0 * np.cos(a), z + r0 * np.sin(a)])[::-1]]


def ster(x, z, r, r2=None, n=5, turn=PI / 2):
    a = turn + np.arange(2 * n) * PI / n
    q = np.where(np.arange(2 * n) % 2 == 0, r, r2 or r * .45)
    return np.column_stack([x + q * np.cos(a), z + q * np.sin(a)])


def oog(put, x, z, r, kijk=.0):
    put(cirkel(x, z, r), WIT, 1)
    put(cirkel(x + kijk * r, z, r * .52), "#16202c", 2)
    put(cirkel(x + kijk * r + r * .18, z + r * .20, r * .17, 12), WIT, 3)


def beeldje(k, put):
    """The picture of sail k, round (0, 0), some 2.7 m across. put(outline, colour, layer)."""
    if k == 0:                                                    # a rocket
        put(smooth([(-.62, -.75), (-.60, .15), (-.38, .95), (0, 1.5), (.38, .95), (.60, .15), (.62, -.75), (0, -.85)], 5), WIT, 0)
        put([(-.60, -.10), (-1.12, -.95), (-.62, -.75)], ROOD, 0)
        put([(.60, -.10), (1.12, -.95), (.62, -.75)], ROOD, 0)
        put(smooth([(-.40, .92), (0, 1.52), (.40, .92), (0, .78)], 5), ROOD, 1)
        put(cirkel(0, .28, .34), BLAUW, 1)
        put(cirkel(0, .28, .22), "#bfe6ff", 2)
        put([(-.42, -.85), (-.30, -1.35), (-.14, -1.05), (0, -1.6), (.14, -1.05), (.30, -1.35), (.42, -.85)], ORANJE, 0)
        put([(-.22, -.85), (0, -1.25), (.22, -.85)], GEEL, 1)
    elif k == 1:                                                  # a dinosaur that laughs
        put(smooth([(-1.35, -1.25), (-1.0, -.1), (-.75, .75), (-.25, 1.25), (.55, 1.28), (1.25, .95), (1.42, .45), (1.05, .15), (.30, .02), (.20, -.45), (.45, -1.25)], 5), GROEN, 0)
        put(smooth([(.25, .10), (.75, .16), (1.25, .32), (.9, .02), (.45, -.05)], 5), "#1f5c33", 1)
        for i in range(3):
            put([(.52 + .24 * i, .17 + .035 * i), (.62 + .24 * i, .02 + .03 * i), (.72 + .24 * i, .20 + .04 * i)], WIT, 2)
        oog(put, .22, .82, .23, .25)
        for i, (x, z) in enumerate([(-.62, 1.02), (-.98, .42), (-1.18, -.22), (-1.36, -.86)]):
            put([(x - .06, z - .28), (x - .40, z + .20), (x + .16, z + .12)], ORANJE, 0)
        for x, z, r in ((-.55, -.35, .13), (-.25, -.80, .16), (-.75, -.95, .11)):
            put(cirkel(x, z, r, 16), "#7fd08a", 1)
    elif k == 2:                                                  # a heart
        a = np.linspace(0, 2 * PI, 60)[:-1]
        h = lambda q: np.column_stack([q * 1.0 * np.sin(a) ** 3, q * (13 * np.cos(a) - 5 * np.cos(2 * a) - 2 * np.cos(3 * a) - np.cos(4 * a)) / 15])
        put(h(1.45), ROOD, 0)
        put(h(1.05) + [0, .03], ROZE, 1)
        oog(put, -.36, .22, .17)
        oog(put, .36, .22, .17)
        put(ringstuk(0, .02, .30, .40, PI + .35, 2 * PI - .35), "#16202c", 2)
    elif k == 3:                                                  # a star with a face
        put(ster(0, 0, 1.55, .78), GEEL, 0)
        put(ster(0, 0, 1.16, .60), "#ffe07a", 1)
        oog(put, -.28, .10, .18)
        oog(put, .28, .10, .18)
        put(ringstuk(0, -.10, .24, .33, PI + .3, 2 * PI - .3), "#16202c", 2)
    elif k == 4:                                                  # a whale that blows
        put(smooth([(-1.4, -.15), (-1.25, .42), (-.6, .72), (.25, .55), (.85, .10), (1.15, .45), (1.52, .62), (1.45, .22), (1.55, -.08), (1.12, -.10), (.6, -.55), (-.3, -.82), (-1.1, -.62)], 5), BLAUW, 0)
        put(smooth([(-1.32, -.30), (-.5, -.22), (.5, -.35), (.45, -.62), (-.3, -.80), (-1.05, -.62)], 5), "#cfe6f5", 1)
        oog(put, -.86, .14, .17, -.2)
        for s_ in (-1, 1):
            put(ringstuk(-.45 + s_ * .30, .95, .22, .34, PI / 2 - s_ * PI / 2 + (0 if s_ > 0 else -PI / 1.3 + PI / 1.3), PI / 2 - s_ * PI / 2 + s_ * PI * .9 if s_ > 0 else PI * .1 + PI * .9 * 0 + PI) if 0 else cirkel(-.45 + s_ * .26, 1.18, .17, 18), "#7cc7f0", 1)
        put([(-.51, .70), (-.51, 1.10), (-.39, 1.10), (-.39, .70)], "#7cc7f0", 0)
    elif k == 5:                                                  # the sun
        for i in range(12):
            a = i * PI / 6
            q = np.array([[.95, -.20], [1.55, 0], [.95, .20]])
            put(q @ np.array([[math.cos(a), math.sin(a)], [-math.sin(a), math.cos(a)]]), ORANJE if i % 2 else GEEL, 0)
        put(cirkel(0, 0, 1.02, 40), GEEL, 1)
        oog(put, -.34, .16, .19)
        oog(put, .34, .16, .19)
        put(ringstuk(0, -.02, .40, .52, PI + .3, 2 * PI - .3), "#c4501a", 2)
        for s_ in (-1, 1):
            put(cirkel(s_ * .62, -.18, .15, 16), ORANJE, 2)
    elif k == 6:                                                  # moon and stars
        a = np.linspace(-PI * .62, PI * .62, 30)
        out = np.column_stack([-1.25 * np.cos(a), 1.25 * np.sin(a)])
        b = np.linspace(PI * .45, -PI * .45, 24)
        put(np.r_[out, np.column_stack([.30 - 1.02 * np.cos(b), 1.0 * np.sin(b)])], GEEL, 0)
        for x, z, r in ((.45, .55, .34), (.95, -.25, .24), (.25, -.55, .20)):
            put(ster(x, z, r), WIT, 0)
        put(ringstuk(-.98, .22, .10, .16, .2, PI - .2, 10), "#16202c", 1)
    elif k == 7:                                                  # an anchor with a crab colour ring
        put(ringstuk(0, 1.10, .20, .38, 0, 2 * PI - .001, 30), GEEL, 0)
        put([(-.13, -1.0), (-.13, .80), (.13, .80), (.13, -1.0)], GEEL, 0)
        put([(-.62, .32), (-.62, .56), (.62, .56), (.62, .32)], GEEL, 1)
        put(ringstuk(0, -.05, .95, 1.22, PI + .15, 2 * PI - .15, 30), GEEL, 0)
        for s_ in (-1, 1):
            put([(s_ * 1.42, -.42), (s_ * 1.02, .22), (s_ * .72, -.40)], GEEL, 1)
    elif k == 8:                                                  # an octopus
        for i in range(6):
            x = -.95 + .38 * i
            put(smooth([(x * .62 - .16, -.05), (x * 1.0 - .15, -.75), (x * 1.18 - .05, -1.35 + .12 * (i % 2)), (x * 1.18 + .16, -1.25 + .12 * (i % 2)), (x * 1.0 + .17, -.70), (x * .62 + .18, -.05)], 5), PAARS, 0)
        put(cirkel(0, .48, .95, 36, .88), PAARS, 1)
        oog(put, -.34, .52, .24)
        oog(put, .34, .52, .24)
        put(ringstuk(0, .22, .20, .29, PI + .3, 2 * PI - .3), "#3b2170", 2)
        for x, z in ((-.6, .98), (.05, 1.18), (.55, 1.0)):
            put(cirkel(x, z, .10, 14), "#c4a4f2", 2)
    elif k == 9:                                                  # a rainbow with two clouds
        for i, c in enumerate(REGEN):
            put(ringstuk(0, -.55, 1.45 - .17 * (i + 1), 1.45 - .17 * i, 0, PI, 34), c, 0)
        for s_ in (-1, 1):
            for x, z, r in ((0, 0, .34), (-.30, -.06, .25), (.30, -.06, .25)):
                put(cirkel(s_ * .98 + x, -.62 + z, r, 20), WIT, 1 + (x != 0))
    elif k == 10:                                                 # a lion
        put(ster(0, 0, 1.5, 1.12, 13), ORANJE, 0)
        put(cirkel(0, 0, .92, 36), "#ffcf6b", 1)
        oog(put, -.33, .20, .18)
        oog(put, .33, .20, .18)
        put([(-.18, -.06), (.18, -.06), (0, -.26)], "#7a3b16", 2)
        for s_ in (-1, 1):
            put(ringstuk(s_ * .17, -.28, .12, .20, PI, 2 * PI, 12), "#7a3b16", 2)
            put(cirkel(s_ * .72, .82, .24, 18), "#ffcf6b", 1)
    else:                                                         # a lightning bolt in a round
        put(cirkel(0, 0, 1.42, 40), GEEL, 0)
        put(cirkel(0, 0, 1.22, 40), NACHT, 1)
        put([(.28, 1.05), (-.62, -.10), (-.10, -.10), (-.32, -1.05), (.62, .18), (.10, .18)], GEEL, 2)


BANEN = [("#8fd0f5", BLAUW), (WIT, "#bfe6c4"), (WIT, "#ffd0de"), (NACHT, "#33539b"), ("#fff0c4", "#ffd98a"), ("#8fd0f5", "#d6f0ff"), (NACHT, PAARS), (ROOD, WIT), ("#ffe07a", "#fff0c4"), ("#d6f0ff", WIT), (GROEN, "#a8dcae"), (ROOD, ORANJE)]


def zeil(k):
    """The two sails of yacht k, hoisted: the great one behind the mast with the picture on it, the other one in front. Origin: the mast at the boom."""
    p = Part()
    main, other = BANEN[k]
    n = 7
    for i in range(n):                                            # bands of cloth, one above the other
        v = np.linspace(i / n, (i + 1) / n, 5)
        u = np.linspace(0, 1, 12)
        g = np.array([[(-.10 - float(breed(b)) * a, float(bol(-float(breed(b)) * a, b * HOOG)), b * HOOG + .10 + .12 * a * (1 - b)) for a in u] for b in v])
        c = other if i in (0, 4, 6) else main
        p.sheet(g + [0, .012, 0], "fabric", c, None, True, False, False, True)
        p.sheet(g - [0, .012, 0], "fabric", c, None, True, False, False, False)
        w = np.array([g[0, 0], *g[0, 1:]])
        if i:
            for s in (-1, 1):
                p.sheet(np.array([w + [0, s * .018, -.02], w + [0, s * .018, .02]]), "fabric", WIT, None, True, False, False, s > 0)
    for v in (.22, .42, .62, .80):                                # battens
        b = float(breed(v))
        for s in (-1, 1):
            p.sheet(np.array([[(-.10 - b * a, float(bol(-b * a, v * HOOG)) + s * .022, v * HOOG + .10 + d) for a in np.linspace(.45, 1, 7)] for d in (-.035, .035)]), "fabric", "#e2e2da", None, True, False, False, s > 0)
    # the picture: a round of white below it so that it can be read from afar, larger than the heads of those who look up at it
    cx, cz, m = -2.02, 3.35, 1.0
    vorm = lambda x, z: np.column_stack([x - .10, bol(x, z), z + .10])

    def put(o, col, layer):
        o = np.asarray(o, float) * m + [cx, cz]
        lap(p, o, col, .030 + .012 * layer, vorm)
    if k not in (7, 11):
        lap(p, cirkel(cx, cz, 1.78, 44), WIT if k not in (0, 6) else ("#33539b" if k == 6 else "#ffe07a"), .022, vorm)
    beeldje(k, put)
    # the sail in front, along the wire from the bow
    v = np.linspace(0, 1, 26)
    u = np.linspace(0, 1, 10)
    L = lambda b: np.array([4.15 * (1 - b), 0, -1.05 + 11.6 * b])
    g = np.array([[L(b) + [-3.55 * (1 - b) ** .95 * a, .50 * math.sin(PI * a ** .8) * math.sin(PI * min(1, b * .8 + .18)), .30 * a * (1 - b)] for a in u] for b in v])
    for i, (a, b) in enumerate(((0, 8), (8, 17), (17, 26))):
        q = g[a:min(26, b + 1)]
        c = (main, other, main)[i]
        p.sheet(q + [0, .010, 0], "fabric", c, None, True, False, False, True)
        p.sheet(q - [0, .010, 0], "fabric", c, None, True, False, False, False)
    return p


def ballonvorm(y, z):
    v = np.clip(np.asarray(z) / 9.8, 0, 1)
    w = .30 + 3.25 * np.sin(PI * np.clip(v * .84 + .10, 0, 1)) ** .8
    u = np.clip(np.asarray(y) / w, -1, 1)
    return 2.9 * (1 - u ** 2) * np.sin(PI * np.clip(v * .80 + .14, 0, 1)) ** .8 + .9 * (1 - v) - .5


def ballonzeil():
    """The balloon sail before the bow: eight lanes of colour, and a laughing face. Origin: the bow at the deck."""
    p = Part()
    kl = [ROOD, ORANJE, GEEL, GROEN, "#3fc1c9", BLAUW, PAARS, ROZE]
    v = np.linspace(0, 1, 26)
    for i in range(8):
        u = np.linspace(-1 + i / 4, -1 + (i + 1) / 4, 5)
        w = .30 + 3.25 * np.sin(PI * np.clip(v * .84 + .10, 0, 1)) ** .8
        g = np.array([[(float(ballonvorm(a * b, c * 9.8)), a * b, c * 9.8 + .25 * abs(a) * (1 - c)) for a in u] for b, c in zip(w, v)])
        p.sheet(g + [.012, 0, 0], "fabric", kl[i], None, True, False, False, True)
        p.sheet(g - [.012, 0, 0], "fabric", kl[i], None, True, False, False, False)

    def ballon(y, z):
        return np.column_stack([ballonvorm(y, z), y, z])

    def put(o, col, layer):
        lap(p, np.asarray(o, float) + [0, 5.4], col, .035 + .012 * layer, ballon)
    for s in (-1, 1):
        put(cirkel(s * 1.05, .55, .62, 32), WIT, 0)
        put(cirkel(s * .95, .50, .33, 26), "#16202c", 1)
        put(cirkel(s * .95 + .12, .66, .11, 14), WIT, 2)
        put(cirkel(s * 1.85, -.55, .33, 20), ROZE, 0)
    put(ringstuk(0, -.35, .95, 1.22, PI + .25, 2 * PI - .25, 28), "#16202c", 0)
    for s in (-1, 1):
        p.cyl((-.2, 0, .0), (float(ballonvorm(s * 1.3, 0.)), s * 1.3, .25), .014, "touw", "#e9e2cf", 6)
    return p


# ------------------------------------------------------------------ other boats
def opti():
    """A little sailing boat of 2.7 m; hull and sail in its own colour, a white dot on the sail. A duckling sits in it (its own model)."""
    p = Part()
    v = romp([-1.25, -.6, .3, 1.0, 1.42], [.50, .62, .66, .54, .34], [-.12, -.16, -.16, -.06, .10], [.40, .38, .39, .44, .50], 2, 18)
    huid(p, v, -1, 0, "laknieuw", WIT, 4)
    huid(p, v, 0, 1, "laknieuw", OWNPAINT, 4)
    spiegel(p, v, "laknieuw", OWNPAINT)
    s, B, D, T = v
    o = [(B[-1] * .9, 0), (B[-1], T[-1]), (-B[-1], T[-1]), (-B[-1] * .9, 0), (0, D[-1])]
    opvlak(p, o[::-1], (s[-1], 0, 0), (0, 1, 0), (0, 0, 1), "laknieuw", WIT)
    dek(p, (s, B * .92, D, T * 0 + .16), "laknieuw", WIT, 0)
    rand(p, v, .035, "laknieuw", WIT)
    p.box(-.20, .02, -.60, .60, .26, .31, "teak", TEAKH, .01).box(.62, .82, -.50, .50, .30, .35, "teak", TEAKH, .01)
    p.cyl((.72, 0, .16), (.72, 0, 2.75), .026, "teak", TEAKH, 10).cyl((.70, 0, .72), (-1.05, 0, .82), .020, "teak", TEAKH, 8).cyl((.70, 0, .95), (-.72, 0, 2.95), .015, "teak", TEAKH, 8)
    a = np.linspace(0, 1, 9)
    g = np.array([[(.68 - (1.70 - .28 * t) * q, .20 * math.sin(PI * q) * math.sin(PI * min(1, t * .7 + .2)), .80 + (1.75 + .42 * q) * t) for q in a] for t in np.linspace(0, 1, 9)])
    p.sheet(g + [0, .008, 0], "fabric", OWNPAINT, None, True, False, False, True)
    p.sheet(g - [0, .008, 0], "fabric", OWNPAINT, None, True, False, False, False)
    vorm = lambda x, z: np.column_stack([x, .20 * np.sin(PI * np.clip((.68 - x) / 1.6, 0, 1)) * np.sin(PI * np.clip((z - .8) / 1.9 * .7 + .2, 0, 1)), z])
    lap(p, cirkel(-.10, 1.78, .42, 24), WIT, .02, vorm, .3)
    lap(p, ster(-.10, 1.78, .33), GEEL, .03, vorm, .3)
    p.box(-1.32, -1.26, -.03, .03, -.30, .42, "teak", HOUTD, .01).cyl((-1.26, 0, .46), (-.55, 0, .52), .014, "teak", TEAKH, 6)
    p.ball((1.44, 0, .30), .10, "laknieuw", ROOD, 12, 8)
    return p


def kruiser():
    """A motor cruiser of 9 m; a band in its own colour."""
    p = Part()
    v = romp([-4.4, -3, -1, 1, 2.8, 4.0, 4.6], [1.42, 1.52, 1.56, 1.46, 1.02, .46, .03], [-.30, -.36, -.40, -.38, -.24, -.04, .32], [1.0, 1.02, 1.08, 1.18, 1.32, 1.44, 1.50])
    s, B, D, T = v
    huid(p, v, -1, 0, "laknieuw", NACHT, 5)
    huid(p, v, 0, .46, "laknieuw", WIT, 4, .16)
    huid(p, v, .46, .80, "laknieuw", OWNPAINT, 4, .16)
    huid(p, v, .80, 1, "laknieuw", WIT, 3, .16)
    spiegel(p, v, "laknieuw", WIT)
    dek(p, v, "laknieuw", "#ece8dc")
    rand(p, v, .05, "rubber", DONKER)
    q = np.linspace(-1.9, 2.5, 14)
    W = np.interp(q, [-1.9, .8, 2.5], [1.18, 1.10, .40])
    dz = np.interp(q, s, T)
    for z0, z1, mat, col, k0, k1 in ((0, .34, "laknieuw", WIT, 1, .97), (.34, .92, "darkglass", "#9fd2e2", .97, .80), (.92, 1.02, "laknieuw", WIT, .84, .82)):
        hz = lambda h: np.minimum(h, np.interp(q, [-1.9, 1.1, 2.5], [2, 1.2, .05]))
        ring = lambda h, k: np.r_[np.column_stack([q, W * k, dz + hz(h)]), np.column_stack([q, -W * k, dz + hz(h)])[::-1]]
        p.sheet(np.array([ring(z0, k0), ring(z1, k1)]), mat, col, None, False, False, True)
    p.sheet(np.array([np.column_stack([q, y * W * .82, dz + np.minimum(1.02, np.interp(q, [-1.9, 1.1, 2.5], [2, 1.2, .05]))]) for y in (-1, 1)]), "laknieuw", WIT, None, True, flip=True)
    p.box(-4.1, -2.1, -1.15, 1.15, 1.02, 1.07, "teak", TEAKH, .01).box(-4.2, -3.7, -1.1, 1.1, 1.05, 1.48, "fabric", "#f1ead6", .08).box(-2.7, -2.2, -.95, -.35, 1.05, 1.55, "fabric", BLAUW, .08).box(-2.7, -2.2, .35, .95, 1.05, 1.55, "fabric", BLAUW, .08)
    p.pipe([(-1.7, -1.1, 2.1), (-2.2, -1.05, 2.85), (-2.2, 1.05, 2.85), (-1.7, 1.1, 2.1)], .05, "laknieuw", WIT, 10).ball((-2.2, 0, 3.02), .16, "laknieuw", WIT, 14, 8).cyl((-2.2, .5, 2.85), (-2.2, .5, 4.6), .012, "lak", WIT, 6)
    for y in (-1, 1):
        p.pipe([(4.35, y * .12, 2.10), (3.4, y * .74, 1.98), (1.6, y * 1.28, 1.86), (.6, y * 1.40, 1.80), (.6, y * 1.40, 1.16)], .020, "lak", STEEL, 8)
        for x, w, h in ((3.4, .74, 1.38), (2.4, 1.06, 1.28), (1.6, 1.28, 1.24)):
            p.cyl((x, y * w, h), (x, y * w, float(np.interp(x, [.6, 1.6, 3.4], [1.80, 1.86, 1.98]))), .014, "lak", STEEL, 6)
        for x in (-2.8, -.6, 1.4):
            stootwil(p, x, y * (float(np.interp(x, s, B)) + .14), .62)
        lijntje(p, (-4.3, y * 1.2, 1.06), (-6.1, y * 1.7, 1.32), .18)
    return p


def sloep():
    """An open sloop of wood, 5.6 m, with benches, a rope round it and an awning in its own colour."""
    p = Part()
    v = romp([-2.7, -2, -.6, .8, 2.0, 2.7, 2.95], [.78, .95, 1.06, 1.02, .70, .26, .02], [-.10, -.22, -.30, -.30, -.18, 0, .30], [.66, .62, .60, .64, .76, .90, .96], 3, 34)
    s, B, D, T = v
    huid(p, v, -1, 0, "laknieuw", ROOD, 5)
    for i in range(4):                                            # planks that lie over each other
        huid(p, v, i / 4, (i + 1) / 4, "teak", HOUT if i % 2 else TEAKH, 2, .12, .012 * (i % 2))
    spiegel(p, v, "teak", HOUT)
    dek(p, (s, B * .90, D, T * 0 + .14), "teak", HOUTD, 0)
    for y in (-1, 1):                                             # inside
        p.sheet(np.array([np.column_stack([s, y * B * .90, s * 0 + .14]), np.column_stack([s, y * (B - .05), T])]), "teak", HOUTD, None, True, False, False, y < 0)
    rand(p, v, .055, "touw", "#e9e2cf")
    for x in (-1.9, -.5, .9):
        w = float(np.interp(x, s, B)) - .06
        p.box(x - .17, x + .17, -w, w, .40, .45, "teak", TEAKH, .012)
    p.box(-2.55, -1.6, -.72, .72, .42, .50, "fabric", OWNPAINT, .05)
    for x in (-.9, .1, 1.1):
        p.pipe([(x, y * (.98 - .10 * (x > 1)), z) for y, z in ((-1, .62), (-.98, 1.5), (-.55, 1.95), (0, 2.05), (.55, 1.95), (.98, 1.5), (1, .62))], .018, "lak", STEEL, 6)
    a = [(-1.0, 1.42), (-.98, 1.5), (-.55, 1.97), (0, 2.07), (.55, 1.97), (.98, 1.5), (1.0, 1.42)]
    g = np.array([[(x, y * (1 - .10 * max(0, x - .1)), z) for x in np.linspace(-1.0, 1.2, 5)] for y, z in a])
    p.sheet(g + [0, 0, .012], "fabric", OWNPAINT, None, True, False, False, False)
    p.sheet(g - [0, 0, .012], "fabric", OWNPAINT, None, True, False, False, True)
    p.box(-3.02, -2.72, -.16, .16, .30, 1.0, "laknieuw", DONKER, .05).cyl((-2.9, 0, .3), (-2.9, 0, -.5), .05, "lak", STEEL, 8)
    lijntje(p, (-2.6, .5, .68), (-3.6, .9, 1.30), .16)
    lijntje(p, (-2.6, -.5, .68), (-3.6, -.9, 1.30), .16)
    return p


def woonboot():
    """A houseboat of 13 by 4.6 m, moored with its side to the jetty (-y): walls in its own colour, white windows, flowers, a roof to sit on."""
    p = Part()
    p.box(-6.5, 6.5, -2.3, 2.3, -.55, .75, "laknieuw", NACHT, .12).box(-6.55, 6.55, -2.36, 2.36, .60, .82, "laknieuw", WIT, .04)
    p.box(-6.3, 6.3, -2.2, 2.2, .80, .84, "teak", TEAKH, 0)
    X0, X1, Y, Z0, Z1 = -4.9, 4.6, 1.75, .84, 3.35
    p.box(X0, X1, -Y, Y, Z0, Z1, "laknieuw", OWNPAINT, .03)
    for z in np.arange(Z0 + .22, Z1, .22):                       # boards
        p.box(X0 - .012, X1 + .012, -Y - .012, Y + .012, z - .012, z + .004, "laknieuw", paint(0, .86), 0)
    p.box(X0 - .35, X1 + .35, -Y - .32, Y + .32, Z1, Z1 + .16, "laknieuw", WIT, .03)

    def raam(x, side, w, z0, z1, gordijn=ROOD):
        y = side * Y
        p.box(x - w / 2 - .08, x + w / 2 + .08, y - .05, y + .05, z0 - .08, z1 + .08, "laknieuw", WIT, .015)
        p.box(x - w / 2, x + w / 2, y - .062, y + .062, z0, z1, "darkglass", "#bfe0ea", 0)
        p.box(x - .025, x + .025, y - .07, y + .07, z0, z1, "laknieuw", WIT, 0)
        p.box(x - w / 2 - .05, x + w / 2 + .05, y + side * .06 - .10, y + side * .06 + .10, z0 - .30, z0 - .10, "plank", HOUT, .02)
        for i in range(int(w / .16)):
            c = [ROOD, GEEL, ROZE, PAARS, WIT][int(R0.integers(5))]
            q = (x - w / 2 + .08 + i * .16, y + side * (.08 + .04 * (i % 2)), z0 - .03 + .05 * float(R0.random()))
            p.ball(q, .065, "laknieuw", c, 8, 5).ball((q[0] + .05, q[1], q[2] - .06), .075, "laknieuw", "#3f8f4a", 8, 5)
    for side in (-1, 1):
        for x in (-3.6, -1.6, 3.2):
            raam(x, side, 1.15, 1.75, 2.75)
    p.box(.55, 1.55, -Y - .06, -Y + .02, Z0, 2.95, "laknieuw", WIT, .015).box(.64, 1.46, -Y - .075, -Y, Z0 + .06, 2.86, "laknieuw", ROOD, .015).cyl((1.36, -Y - .12, 1.85), (1.36, -Y - .06, 1.85), .04, "gloss", "#e9c45a", 10)
    a = np.linspace(0, 2 * PI, 25)[:-1]
    p.pipe([(1.05 + .20 * math.cos(t), -Y - .10, 2.42 + .20 * math.sin(t)) for t in a], .04, "laknieuw", WIT, 8, loop=True)
    # on the roof: a rail, a table with a parasol, pots, a chimney with a cap, a line of bulbs
    z = Z1 + .16
    reling(p, [(X0 - .2, -Y - .15, z), (X1 + .2, -Y - .15, z), (X1 + .2, Y + .15, z), (X0 - .2, Y + .15, z)], .85, 1.6, "laknieuw", WIT, kick=False, loop=True)
    p.cyl((-1.2, 0, z), (-1.2, 0, z + .72), .05, "laknieuw", WIT, 10).cyl((-1.2, 0, z + .70), (-1.2, 0, z + .75), .55, "teak", TEAKH, 24).cyl((-1.2, 0, z + .75), (-1.2, 0, z + 2.4), .03, "teak", HOUTD, 8)
    for i in range(8):
        t = np.linspace(i * PI / 4, (i + 1) * PI / 4, 4)
        p.sheet(np.array([[(-1.2, 0, z + 2.5)] * 4, [(-1.2 + 1.45 * math.cos(q), 1.45 * math.sin(q), z + 2.08) for q in t]]), "fabric", ROOD if i % 2 else WIT, None, False, two=True)
    for x, y, r in ((-4.4, -1.4, .24), (-4.4, 1.4, .24), (2.4, 1.3, .30), (4.1, -1.2, .26)):
        p.lathe([(.001, 0), (r * .75, 0), (r, r * 1.3), (r * .85, r * 1.3), (.001, r * 1.2)], "laknieuw", ORANJE, 16, (x, y, z))
        for i in range(9):
            q = R0.random(3) - .5
            p.ball((x + q[0] * r * 1.6, y + q[1] * r * 1.6, z + r * (1.7 + q[2])), r * .42, "laknieuw", "#3f8f4a" if i % 3 else "#f2d34a", 8, 5)
    p.cyl((3.5, .9, z), (3.5, .9, z + 1.0), .13, "lak", DONKER, 14).cyl((3.5, .9, z + 1.05), (3.5, .9, z + 1.16), .24, "lak", DONKER, 14, .05)
    for x in (X0 - .2, X1 + .2):
        p.cyl((x, 0, z), (x, 0, z + 2.6), .03, "teak", HOUTD, 8)
    q = [(X0 - .2 + (X1 - X0 + .4) * t, 0, z + 2.58 - .55 * 4 * t * (1 - t)) for t in np.linspace(0, 1, 15)]
    p.pipe(q, .010, "lak", DONKER, 5)
    for k, c in enumerate(q[1:-1]):
        p.ball((c[0], c[1], c[2] - .09), .06, "glow", ("#ffd27a", "#ff9a6a", "#a8e07a", "#8fc8ff")[k % 4], 8, 5)
    # a bicycle rack at the bow deck, a tyre, a little plank to the jetty
    p.box(.55, 1.55, -3.0, -2.2, .84, .90, "plank", HOUT, .01)
    for x in (-5.8, -2.0, 2.4, 5.8):
        stootwil(p, x, -2.44, .42, ORANJE)
    return p


# ------------------------------------------------------------------ jetties and quay
def steiger():
    """Eight metres of the great jetty (along x), 4.6 m wide, its top at z 0: planks with a gap, two beams, posts with white caps."""
    p = Part()
    n = 34
    for i in range(n):
        x = -4 + (i + .5) * 8 / n
        c = [HOUT, TEAKH, "#b08659", "#9c7148"][int(R0.integers(4))]
        d = float(R0.random()) * .012
        p.box(x - .108, x + .108, -2.3, 2.3, -.07, -d, "plank", c, .008)
    for y in (-2.05, 0, 2.05):
        p.box(-4, 4, y - .10, y + .10, -.42, -.07, "plankdonker", HOUTD, .01)
    for y in (-2.36, 2.36):
        p.box(-4, 4, y - .06, y + .06, -.34, .10, "plankdonker", HOUTD, .015)
        p.cyl((-2.2, y * 1.05, -9), (-2.2, y * 1.05, .92), .17, "plankdonker", HOUTD, 14).lathe([(.001, .20), (.10, .16), (.19, .04), (.19, 0)], "laknieuw", WIT, 14, (-2.2, y * 1.05, .92))
        for k in range(3):
            p.pipe([(-2.2 + .19 * math.cos(t), y * 1.05 + .19 * math.sin(t), .34 + .05 * k) for t in np.linspace(0, 2 * PI, 13)[:-1]], .026, "touw", "#e9e2cf", 6, loop=True)
        # a cleat for a line
        p.box(1.3, 1.5, y * .965 - .05, y * .965 + .05, .0, .09, "lak", STEEL, .02).cyl((1.16, y * .965, .12), (1.64, y * .965, .12), .028, "lak", STEEL, 8)
    return p


def vinger():
    """The narrow jetty between two boats (along y, away from the great one): 10 m by 1.2 m, top at z 0, origin at its foot."""
    p = Part()
    for i in range(44):
        y = (i + .5) * 10 / 44
        p.box(-.6, .6, y - .103, y + .103, -.06, -float(R0.random()) * .01, "plank", [HOUT, TEAKH, "#b08659"][int(R0.integers(3))], .008)
    for x in (-.55, .55):
        p.box(x - .05, x + .05, 0, 10, -.30, -.05, "plankdonker", HOUTD, .01)
    for x, y in ((0, 10.12), (.66, 5.2), (-.66, 5.2)):
        p.cyl((x, y, -9), (x, y, .62), .13, "plankdonker", HOUTD, 12).lathe([(.001, .15), (.08, .12), (.145, .03), (.145, 0)], "laknieuw", WIT, 12, (x, y, .62))
    p.cyl((-.62, 9.2, .02), (.62, 9.2, .02), .02, "lak", STEEL, 6)
    return p


def kast():
    """A post on the jetty with water, light and a lamp that shines down."""
    p = Part()
    p.box(-.13, .13, -.13, .13, 0, .95, "laknieuw", WIT, .03).box(-.15, .15, -.15, .15, .95, 1.06, "laknieuw", BLAUW, .03).box(-.10, .10, -.10, .10, 1.06, 1.20, "glow", "#ffe2a8", .02).box(-.16, .16, -.16, .16, 1.20, 1.25, "laknieuw", BLAUW, .02)
    p.pipe([(.14 + .02 * k, .19 * math.cos(t), .55 + .19 * math.sin(t)) for k in range(3) for t in np.linspace(0, 2 * PI, 13)[:-1]], .018, "laknieuw", GEEL, 6)
    return p


def kade():
    """Twenty metres of quay (along y), from the edge at x 0 to x 28, its top at z 0: a walk of planks beside the water, stones with joints, a gutter; rings, a ladder and tyres on the wall."""
    p = Part()
    p.box(-.02, .9, -10, 10, -.55, .06, "steenrond", "#c9c1b0", .05)
    for k in range(10):
        p.box(-.03, .91, -10 + 2 * k - .008, -10 + 2 * k + .008, -.55, .061, "steenrond", "#8d867a", 0)
    p.box(.0, .8, -10, 10, -7.5, -.5, "steen", "#a59d8e", 0)
    for i in range(96):
        y = -10 + (i + .5) * 20 / 96
        p.box(.92, 5.9, y - .096, y + .096, -.10, -float(R0.random()) * .008, "plank", [HOUT, TEAKH, "#b08659", "#9c7148"][int(R0.integers(4))], .006)
    p.box(5.9, 6.2, -10, 10, -.10, .02, "steenrond", "#b8b0a0", .02)
    p.box(6.2, 6.5, -10, 10, -.20, -.06, "lak", "#4a5258", 0)
    for y in np.arange(-10, 10, .16):
        p.box(6.2, 6.5, y, y + .10, -.07, -.004, "lak", "#5c666c", 0)
    p.box(6.5, 28, -10, 10, -.30, -.045, "concrete", "#8c867b", 0)
    tint = ["#c8bfae", "#bdb4a4", "#d2c9b8", "#b5ab9a", "#c3b49c"]
    w = 1.0
    for j in range(20):
        off = .5 * (j % 2)
        x = 6.5 - off
        while x < 28:
            a, b = max(6.5, x), min(28, x + w * 1.4)
            if b - a > .1:
                p.box(a + .012, b - .012, -10 + j + .012, -9 + j - .012, -.08, -float(R0.random()) * .010, "steenrond", tint[int(R0.integers(5))], .010)
            x += w * 1.4
    for y in (-7, 3):                                             # bollards of iron, rings, tyres
        p.lathe([(.30, 0), (.26, .06), (.17, .12), (.16, .40), (.27, .48), (.27, .58), (.18, .66), (.001, .68)], "laknieuw", DONKER, 20, (.48, y, .05))
    for y in (-3.4, 6.6):
        a = np.linspace(0, 2 * PI, 17)[:-1]
        p.pipe([(-.16, y + .36 * math.cos(t), -.95 + .36 * math.sin(t)) for t in a], .15, "rubber", DONKER, 10, loop=True).cyl((-.10, y, -.60), (.02, y, .06), .02, "lak", STEEL, 6)
    q = Part()
    ladder(q, 0, 0, -4.2, .9, 0., .5, "laknieuw", GEEL)
    p.put(q, [(-.14, 9.0, 0)], yaw=PI)
    return p


def brug():
    """From the quay down to the jetty: 5 m long, 1.85 m lower at -x. Origin at the foot, on the jetty."""
    p = Part()
    L, H = 5.05, 1.85
    n = 22
    d = unit(np.array([L, 0, H]))
    u = np.array([-d[2], 0, d[0]])
    for i in range(n):
        c = np.array([L, 0, H]) * (i + .5) / n
        R = np.column_stack([d, [0, 1, 0], u])
        p.boxes([[c[0] - .105, c[0] + .105, -1.6, 1.6, c[2] - .06, c[2]]], "plank", [HOUT, TEAKH, "#b08659"][i % 3], .006, R)
    for y in (-1.6, 1.6):
        p.cyl((0, y, -.10), (L, y, H - .10), .09, "laknieuw", WIT, 10)
        for k in range(5):
            a = np.array([L, 0, H]) * k / 4 + [0, y, 0]
            p.cyl(a, a + [0, 0, 1.02], .035, "laknieuw", WIT, 8)
        p.cyl((0, y, 1.02), (L, y, H + 1.02), .045, "laknieuw", WIT, 10).cyl((0, y, .55), (L, y, H + .55), .022, "laknieuw", WIT, 8)
    return p


def poort():
    """The gate over the way to the middle jetty: two masts with stripes, a sign, an anchor, two lamps. Seen from the quay (+x) and from the water."""
    p = Part()
    for y in (-2.6, 2.6):
        for k in range(9):
            p.cyl((0, y, k * .6), (0, y, (k + 1) * .6), .16, "laknieuw", ROOD if k % 2 else WIT, 16)
        p.ball((0, y, 5.62), .26, "glow", "#ffe2a8", 16, 10).lathe([(.34, 0), (.30, .06), (.14, .12), (.12, .2)], "laknieuw", NACHT, 16, (0, y, 5.24)).box(-.32, .32, y - .32, y + .32, 0, .22, "steenrond", "#b8b0a0", .04)
    t = np.linspace(-1, 1, 19)
    o = [(2.42 * a, 3.55 + .28 * (1 - a * a)) for a in t] + [(2.42 * a, 4.55 + .55 * (1 - a * a)) for a in t[::-1]]
    from mathutils.geometry import tessellate_polygon
    for x, right in ((-.10, (0, 1, 0)), (.10, (0, -1, 0))):
        opvlak(p, o, (x, 0, 0), right, (0, 0, 1), "laknieuw", NACHT)
        write_on(p, "JACHTHAVEN", (x * 1.05, 0, 4.18), right, (0, 0, 1), .62, .05, "laknieuw", WIT, spacing=1.05)
    p.pipe([(0, 2.42 * a, 3.55 + .28 * (1 - a * a)) for a in t], .11, "laknieuw", WIT, 10).pipe([(0, 2.42 * a, 4.55 + .55 * (1 - a * a)) for a in t], .11, "laknieuw", WIT, 10)
    for y in (-2.42, 2.42):
        p.cyl((0, y, 3.5), (0, y, 4.6), .11, "laknieuw", WIT, 10)
    return p


# ------------------------------------------------------------------ the duck and its wash
def eend():
    """The duck, a boat for two, 5.3 m, nose +x, origin at its water line. Its skin has its own colour."""
    p = Part()
    X = np.linspace(-2.75, 2.35, 40)
    B = 1.28 * np.sqrt(np.clip(1 - ((X + .15) / 2.72) ** 2, 0, 1)) ** .85 + .02
    lo = -.62 * np.sqrt(np.clip(1 - ((X + .1) / 2.75) ** 2, 0, 1)) + np.where(X < -1.8, (-1.8 - X) * .75, 0)
    hi = .78 * np.sqrt(np.clip(1 - ((X + .15) / 2.95) ** 2, 0, 1)) + np.where(X < -1.5, (-1.5 - X) * .72, 0) + .02
    k = np.array([1., .97, .86, .68, .40])                       # the tail comes to a round point
    c, m, h = np.sqrt(1 - k ** 2), (lo[0] + hi[0]) / 2 + .20 * k, (hi[0] - lo[0]) / 2
    X, B, lo, hi = np.r_[X[0] - .42 * k, X], np.r_[B[0] * c, B], np.r_[m - h * c, lo], np.r_[m + h * c, hi]
    mid = (lo + hi) / 2 * np.where(X < -2.5, 1, .7 + .3 * np.clip((-1.2 - X) / 1.3, 0, 1))
    a = np.linspace(0, 2 * PI, 33)
    g = np.array([np.column_stack([X, B * math.cos(t), np.where(math.sin(t) > 0, mid + (hi - mid) * math.sin(t), mid + (mid - lo) * math.sin(t))]) for t in a[:-1]])
    p.sheet(g, "laknieuw", OWNPAINT, None, True, True, False, True)
    # breast and head, a tuft, cheeks, eyes with lashes, a broad laughing beak
    for (x0, z0, r0), (x1, z1, r1) in (((1.35, .55, .86), (1.62, 1.35, .62)),):
        t = np.linspace(0, 1, 9)
        p.sweep(np.column_stack([x0 + (x1 - x0) * t, 0 * t, z0 + (z1 - z0) * t]), [(math.cos(q), math.sin(q)) for q in np.linspace(0, 2 * PI, 25)[:-1]], "laknieuw", OWNPAINT, scale=np.interp(t, [0, 1], [r0, r1]), hard=80)
    p.ball((1.72, 0, 1.92), .82, "laknieuw", OWNPAINT, 32, 20)
    for k in range(3):
        p.pipe([(1.5 - .06 * k, .0 + .05 * (k - 1), 2.66), (1.36 - .10 * k, .10 * (k - 1), 2.92 - .03 * k), (1.12 - .10 * k, .14 * (k - 1), 2.98 - .07 * k)], .075, "laknieuw", OWNPAINT, 10)
    for y in (-1, 1):
        c = np.array([2.18, y * .48, 2.14])
        p.ball(c, .25, "gloss", WIT, 22, 14).ball(c + [.15, y * .055, .02], .145, "gloss", "#16202c", 18, 12).ball(c + [.26, y * .05, .09], .045, "glow", "#ffffff", 10, 6)
        for k in range(3):
            p.pipe([c + [.12 - .04 * k, y * (.17 + .03 * k), .20 - .02 * k], c + [.17 - .05 * k, y * (.27 + .05 * k), .32 - .05 * k]], .022, "laknieuw", DONKER, 6)
        p.ball((2.22, y * .60, 1.72), .15, "laknieuw", ROZE, 14, 8)
        # a wing with three feathers
        for k in range(3):
            t = np.linspace(0, 1, 12)
            w = np.sin(PI * t ** .7) * (.42 - .08 * k)
            o = np.r_[np.column_stack([.55 - (2.1 - .35 * k) * t, .42 - .24 * k + w * .5 + .30 * t]), np.column_stack([.55 - (2.1 - .35 * k) * t, .42 - .24 * k - w * .5 + .30 * t])[::-1]]
            opvlak(p, o if y < 0 else o, (0, y * (1.30 + .035 * (2 - k)), 0), (1, 0, 0) if y > 0 else (1, 0, 0), (0, 0, 1), "laknieuw", paint(0, .90 + .05 * k)) if 0 else p.ball((-.25 - .25 * k, y * (1.16 - .03 * k), .30 - .20 * k), .5 - .07 * k, "laknieuw", paint(0, .92 + .04 * k), 18, 10)
    for s, z, col in ((1, 1.80, ORANJE), (-1, 1.66, "#e8641a")):
        t = np.linspace(0, 1, 9)
        q = np.linspace(0, 2 * PI, 21)[:-1]
        g = np.array([[(2.40 + .62 * v - (.05 if s < 0 else 0), (.44 * (1 - .45 * v ** 2)) * math.cos(b) * (1 if v < .99 else .02), z + s * .03 + s * .02 * v + (.10 if s > 0 else .055) * math.sin(b) * (1 - .4 * v) + s * .10 * v * v) for v in t] for b in q])
        p.sheet(g, "gloss", col, None, True, True, False, True)
        p.ball((2.98, 0, z + s * .15), .19 if s > 0 else .16, "gloss", col, 14, 8)
    # the seats on its back, with a rail to hold
    p.box(-1.75, .45, -.52, .52, .58, .70, "laknieuw", WIT, .05)
    for x in (-.15, -1.05):
        p.box(x - .30, x + .30, -.40, .40, .66, .80, "fabric", BLAUW, .06).box(x - .44, x - .28, -.40, .40, .70, 1.32, "fabric", BLAUW, .07)
    for x in (.45, -.52):
        p.pipe([(x, -.34, .62), (x + .04, -.34, 1.10), (x + .04, .34, 1.10), (x, .34, .62)], .035, "gloss", ROOD, 10)
    a = np.linspace(0, 2 * PI, 41)[:-1]
    p.pipe([(-.15 + 2.68 * math.cos(t) * .97, 1.24 * abs(math.cos(t * .5 * 0) * math.sin(t)) ** .85 * np.sign(math.sin(t)), .02) for t in a], .07, "laknieuw", WIT, 8, loop=True)
    return p


def schuim():
    """Foam that sits on the duck: heaps of bubbles. Grows from nothing."""
    p = Part()
    r = np.random.default_rng(5)
    for i in range(64):
        a, x = r.random() * PI, -2.4 + 4.6 * r.random()
        w = 1.25 * math.sqrt(max(.05, 1 - ((x + .15) / 2.9) ** 2))
        p.ball((x, w * math.cos(a), .15 + .75 * math.sin(a) + (.25 if abs(x + .6) < 1 and .7 < a < 2.4 else 0) * 0), .20 + .22 * r.random(), "gloss", "#ffffff" if i % 4 else "#e4f3ff", 12, 8)
    for i in range(12):
        a = i * PI / 6
        p.ball((1.62 + .5 * math.cos(a), .5 * math.sin(a), 2.62 + .16 * (i % 3)), .20 + .07 * (i % 2), "gloss", "#ffffff", 12, 8)
    return p


def waslift():
    """The lift that carries the duck: four legs on wheels, 10.4 m apart, two bridges; a face on the front. Origin on the quay in the middle below it."""
    p = Part()
    H = 9.2
    for x in (-1.7, 1.7):
        for y in (-5.2, 5.2):
            p.box(x - .20, x + .20, y - .20, y + .20, .55, H, "laknieuw", BLAUW, .05)
            q = Part()
            wiel(q, 0, 0, .42, .34, WIT, "laknieuw")
            p.put(q, [(x, y, 0)])
            p.box(x - .30, x + .30, y - .26, y + .26, .48, .82, "laknieuw", GEEL, .05)
            for k in range(3):
                p.box(x - .21, x + .21, y - .21, y + .21, 1.1 + .5 * k, 1.35 + .5 * k, "laknieuw", GEEL if k % 2 == 0 else DONKER, 0)
        p.box(x - .24, x + .24, -5.4, 5.4, H - .05, H + .55, "laknieuw", BLAUW, .06)
        for y in (-1.55, 1.55):
            p.cyl((x * .76, y - .22, H - .22), (x * .76, y + .22, H - .22), .20, "laknieuw", GEEL, 16)
    for y in (-5.2, 5.2):
        p.box(-1.9, 1.9, y - .16, y + .16, 2.7, 3.0, "laknieuw", BLAUW, .04).box(-1.9, 1.9, y - .18, y + .18, H, H + .45, "laknieuw", BLAUW, .05)
    for s in (-1, 1):                                             # a face to both sides: it likes its work
        for y in (-.95, .95):
            p.ball((s * 1.92, y, H + .62), .46, "gloss", WIT, 24, 14).ball((s * 2.22, y * .92, H + .56), .24, "gloss", "#16202c", 18, 10).ball((s * 2.40, y * .92 + .06, H + .68), .07, "glow", "#ffffff", 8, 6)
        p.pipe([(s * 1.98, .80 * math.cos(t), H + .02 + .34 * math.sin(t)) for t in np.linspace(PI + .25, 2 * PI - .25, 13)], .055, "laknieuw", DONKER, 8)
    p.lathe([(.001, .42), (.16, .38), (.20, .10), (.20, 0)], "glow", "#ffb020", 16, (0, 0, H + .55)) if 0 else p.box(-.10, .10, -.10, .10, H + .5, H + .52, "laknieuw", BLAUW, 0)
    return p


def band():
    """The bottom of the two slings, a U below the duck. Origin: the lowest point."""
    p = Part()
    for x in (-1.3, 1.3):
        a = np.linspace(PI, 2 * PI, 17)
        g = np.array([[(x + d, 1.55 * math.cos(t), .95 + .95 * math.sin(t)) for t in a] for d in (-.16, .16)])
        p.sheet(g, "fabric", GEEL, None, True, two=True)
    return p


def riem():
    """One metre of the four straps that go up from it; stretched to its length."""
    p = Part()
    for x in (-1.3, 1.3):
        for y in (-1.55, 1.55):
            p.box(x - .16, x + .16, y - .015, y + .015, 0, 1, "fabric", GEEL, 0)
    return p


def wastoren():
    """One side of the wash (at +y, looking to -y): a post with shelves of soap, spouts, lamps; the brush turns before it."""
    p = Part()
    p.box(-1.2, 1.2, 3.0, 4.2, 0, .25, "steenrond", "#c3b49c", .04).box(-1.0, 1.0, 3.3, 4.0, .25, 6.6, "laknieuw", "#3fc1c9", .10)
    for k in range(8):
        p.box(-1.02, 1.02, 3.28, 4.02, .5 + k * .78, .72 + k * .78, "laknieuw", WIT, .02)
    p.box(-.35, .35, 1.7, 3.5, 6.0, 6.35, "laknieuw", GEEL, .06).box(-.35, .35, 1.7, 3.5, .30, .55, "laknieuw", GEEL, .06)
    for x in (-1.0, 1.0):
        p.pipe([(x, 3.2, .6), (x, 3.0, .9), (x, 3.0, 5.8), (x, 2.6, 6.2)], .07, "laknieuw", ROOD, 10)
        for z in np.arange(1.2, 6., .8):
            p.cyl((x, 3.0, z), (x * .92, 2.72, z - .05), .05, "lak", STEEL, 8)
    for x, c in ((-.6, ROOD), (0, GEEL), (.6, GROEN)):
        p.ball((x, 3.65, 6.78), .20, "glow", c, 16, 10)
    q = Part()                                                    # a bottle of soap as tall as a man, on the outside
    q.lathe([(.001, 0), (.62, 0), (.66, .1), (.66, 1.5), (.45, 1.85), (.18, 1.95), (.18, 2.2), (.001, 2.2)], "laknieuw", ROZE, 28).cyl((0, 0, 2.2), (0, 0, 2.5), .07, "laknieuw", WIT, 10).box(-.12, .42, -.12, .12, 2.46, 2.60, "laknieuw", WIT, .04)
    q.lathe([(.665, .45), (.672, .47), (.672, 1.25), (.665, 1.27)], "laknieuw", WIT, 28)
    p.put(q, [(0, 4.95, 0)])
    return p


def borstel():
    """The brush: a roll of 5 m with soft arms in three colours. Origin at its foot; turns about z."""
    p = Part()
    p.cyl((0, 0, .1), (0, 0, 5.4), .12, "lak", STEEL, 12)
    kl = [BLAUW, "#bfe6ff", ROZE]
    for j in range(16):
        z = .45 + j * .31
        for i in range(12):
            a = i * PI / 6 + j * .22
            c, s = math.cos(a), math.sin(a)
            p.cyl((c * .10, s * .10, z), (c * .74, s * .74, z - .08), .055, "fabric", kl[(i + j) % 3], 6, .10)
    return p


def verfpoort():
    """The paint shower (at +y): three great tubes of paint that hang over the way, with a rainbow behind them."""
    p = Part()
    p.box(-1.4, 1.4, 3.1, 4.1, 0, .25, "steenrond", "#c3b49c", .04)
    a = np.linspace(0, PI, 25)
    for i, c in enumerate(REGEN):
        r0, r1 = 2.3 - .24 * (i + 1), 2.3 - .24 * i
        g = [np.array([[(r * math.cos(t), y, 3.6 + r * math.sin(t)) for t in a] for r in rr]) for y, rr in ((3.55, (r0, r1)), (3.85, (r1, r0)))]
        for q in g:
            p.sheet(q, "laknieuw", c, None, True, False, False, True)
        if i == 0:
            p.sheet(np.array([[(r1 * math.cos(t), y, 3.6 + r1 * math.sin(t)) for t in a] for y in (3.55, 3.85)]), "laknieuw", c, None, True, False, False, True)
    for s in (-1, 1):
        p.box(s * 1.57 - .75, s * 1.57 + .75, 3.5, 3.9, .25, 3.62, "laknieuw", WIT, .06)
    for x, c in ((-.95, ROOD), (0, GEEL), (.95, BLAUW)):
        q = Part()
        q.lathe([(.001, 0), (.10, 0), (.14, .18), (.34, .30), (.36, 1.15), (.30, 1.45), (.04, 1.55), (.001, 1.55)], "laknieuw", c, 22).lathe([(.362, .5), (.368, .52), (.368, .95), (.362, .97)], "laknieuw", WIT, 22)
        p.put(q, [(x, 2.1, 5.2)], R=rotx(.35))
        p.cyl((x, 2.5, 6.2), (x, 3.7, 4.2), .06, "lak", STEEL, 8)
    return p


def droger():
    """A hair dryer as big as a car, on a post: it blows towards -x. Origin on the quay below its nose."""
    p = Part()
    p.lathe([(.001, 0), (1.3, 0), (1.3, .2), (.5, .3), (.32, .5), (.32, 1.6), (.001, 1.6)], "laknieuw", WIT, 28, (2.0, 0, 0))
    q = Part()
    q.lathe([(1.02, 0), (1.12, .02), (1.12, .30), (1.02, .34), (1.28, 1.2), (1.45, 2.4), (1.35, 3.2), (.95, 3.75), (.001, 3.9)], "gloss", ROZE, 36)
    q.lathe([(.001, .28), (.98, .25), (1.02, .0)], "lak", DONKER, 30)
    q.lathe([(1.13, .10), (1.17, .12), (1.17, .22), (1.13, .24)], "laknieuw", WIT, 36)
    for k in range(4):
        a = np.linspace(0, 2 * PI, 33)[:-1]
        q.pipe([((.22 + .22 * k) * math.cos(t), (.22 + .22 * k) * math.sin(t), .02) for t in a], .025, "glow", "#ff9a4a", 6, loop=True)
    p.put(q, [(0, 0, 3.4)], R=roty(PI / 2))
    p.pipe([(2.6, 0, 2.4), (2.75, 0, 1.4), (2.9, 0, .55)], .42, "gloss", ROZE, 18).box(2.28, 2.42, -.14, .14, 1.35, 1.75, "gloss", ROOD, .04)
    for y in (-1, 1):
        p.ball((1.05, y * 1.10, 4.35), .34, "gloss", WIT, 20, 12).ball((.82, y * 1.16, 4.38), .19, "gloss", "#16202c", 16, 10).ball((.68, y * 1.14, 4.46), .055, "glow", "#ffffff", 8, 6)
    p.pipe([(2.9, 0, .3), (3.6, .5, .08), (4.6, .1, .06), (5.6, .8, .05)], .07, "rubber", DONKER, 8)
    return p


def knop():
    """The big button for the foam, on a desk with a drawing of the duck; looked at from -y."""
    p = Part()
    p.prism([(-.62, -.35), (.62, -.35), (.62, .35), (-.62, .35)], 0, .12, "steenrond", "#c3b49c")
    p.box(-.50, .50, -.28, .28, .12, .82, "laknieuw", BLAUW, .06).box(-.58, .58, -.36, .36, .80, .92, "laknieuw", WIT, .04)
    p.lathe([(.36, .92), (.36, .98), (.30, 1.0)], "laknieuw", DONKER, 28, (0, 0, 0))
    for k in range(3):
        q = (-.30 + .30 * k, -.292, .48)
        p.ball(q, .11 + .03 * (k == 1), "gloss", "#ffffff", 14, 8)
    p.box(-.05, .05, .30, .38, .8, 2.3, "laknieuw", WIT, .02).box(-.62, .62, .30, .40, 1.75, 2.75, "laknieuw", GEEL, .05)
    # the duck on the sign
    y = .29
    for o, c, e in ((smooth([(-.42, 2.10), (-.30, 1.92), (.10, 1.90), (.26, 2.05), (.24, 2.22), (.0, 2.20), (-.20, 2.18)], 4), WIT, 0), (cirkel(.20, 2.40, .16, 20), WIT, 0), ([(.33, 2.44), (.50, 2.38), (.33, 2.33)], ORANJE, 0), (cirkel(.24, 2.44, .035, 10), DONKER, 1)):
        opvlak(p, [tuple(q) for q in np.asarray(o)], (0, y - .004 * e, 0), (1, 0, 0), (0, 0, 1), "laknieuw", c)
    for x, z, r in ((-.30, 2.36, .10), (-.42, 2.50, .07), (-.18, 2.52, .08), (-.05, 2.36, .06)):
        opvlak(p, [tuple(q) for q in cirkel(x, z, r, 16)], (0, y - .004, 0), (1, 0, 0), (0, 0, 1), "laknieuw", "#d6f0ff")
    return p


def knopdop():
    p = Part()
    p.lathe([(.001, .14), (.20, .12), (.285, .04), (.29, 0)], "gloss", ROOD, 28)
    return p


def wasbaan():
    """What the lift runs on: two beams on posts over the water, the low landing for the duck between them, its stairs up to the quay. Origin at the edge of the quay, z 0 its top."""
    p = Part()
    for y in (-5.2, 5.2):
        p.box(-15.5, .2, y - .30, y + .30, -.55, .0, "laknieuw", WIT, .03).box(-15.5, 40, y - .05, y + .05, -.01, .035, "lak", STEEL, 0)
        for x in (-15, -8.5, -2.5):
            p.cyl((x, y, -12), (x, y, -.5), .24, "laknieuw", WIT, 16)
        for x in np.arange(-15, 0, 1.0):
            p.box(x, x + .5, y - .305, y + .305, -.56, -.28, "laknieuw", ROOD, 0)
        p.box(-15.75, -15.45, y - .34, y + .34, -.6, .42, "laknieuw", GEEL, .04)
    # the landing: planks at .62 above the sea, 2.42 below the quay
    z = -2.42
    for i in range(46):
        x = -10.8 + (i + .5) * 10.4 / 46
        p.box(x - .105, x + .105, 1.95, 3.85, z - .06, z - float(R0.random()) * .008, "plank", [HOUT, TEAKH, "#b08659"][i % 3], .006)
    for y in (2.05, 3.75):
        p.box(-10.8, -.4, y - .06, y + .06, z - .34, z - .06, "plankdonker", HOUTD, .01)
    for x in (-10.4, -6.4, -.9):
        p.cyl((x, 3.98, -10), (x, 3.98, z + .9), .13, "plankdonker", HOUTD, 12)
    q = Part()
    trap(q, 0, z, 0, 1.6, .33, "laknieuw", WIT, GEEL)
    p.put(q, [(-4.4, 2.9, 0)])
    p.ball((-10.4, 3.98, z + 1.02), .17, "glow", "#ffe2a8", 14, 8)
    # an arrow to the duck on the planks
    lijn(p, [(-6.2, 2.9), (-8.0, 2.9)], .22, z + .008, "lijnkade", WIT)
    flatten(p, [(-8.0, 2.5), (-8.0, 3.3), (-8.7, 2.9)][::-1], z + .008, "lijnkade", WIT)
    return p


# ------------------------------------------------------------------ the tower, the shops
def helling(n=60):
    """The slide round the tower: the same line as Jachten::Slide in IslandJachten.cpp."""
    t = np.linspace(0, 1, n + 1)
    a = -PI / 2 + 2 * PI * 2.25 * np.minimum(1, t / .9)
    r = 3.65 + .35 * t
    P = np.column_stack([r * np.cos(a), r * np.sin(a), 11.1 - 10.4 * t])
    k = t > .9                                                    # the end goes straight on
    e = P[~k][-1]
    d = np.array([-math.sin(a[~k][-1]), math.cos(a[~k][-1]), 0])
    P[k] = e + d[None] * ((t[k] - t[~k][-1]) * 44)[:, None] + np.column_stack([0 * t[k], 0 * t[k], -10.4 * (t[k] - t[~k][-1])])
    return P


def toren():
    """The harbour office: a tower with blue stripes, a round room of glass on top, a balcony, a clock, and the yellow slide that winds round it down to the quay."""
    p = Part()
    R = 2.6
    for k in range(6):
        z0, z1 = .4 + 1.75 * k, .4 + 1.75 * (k + 1)
        r0, r1 = R - .07 * k, R - .07 * (k + 1)
        p.lathe([(r0, z0), (r1, z1)], "laknieuw", WIT if k % 2 == 0 else BLAUW, 44)
    p.lathe([(R + .35, 0), (R + .35, .32), (R + .12, .42), (R - .02, .42)], "steenrond", "#b8b0a0", 44)
    F = 10.9
    p.lathe([(R - .42, F - .5), (R + .9, F - .18), (R + 1.05, F - .14), (R + 1.05, F), (.001, F)], "laknieuw", WIT, 44)
    g = [(2.05 * math.cos(t), 2.05 * math.sin(t)) for t in np.linspace(0, 2 * PI, 17)[:-1]]
    p.lathe([(2.05, F), (2.05, F + .75), (2.0, F + .75)], "laknieuw", BLAUW, 32).lathe([(2.0, F + .75), (2.0, F + 2.35)], "darkglass", "#a9d8e6", 32)
    for x, y in g[::2]:
        p.cyl((x * .985, y * .985, F + .7), (x * .985, y * .985, F + 2.4), .055, "laknieuw", WIT, 8)
    p.lathe([(2.5, F + 2.32), (2.55, F + 2.42), (1.5, F + 3.1), (.45, F + 3.5), (.001, F + 3.55)], "laknieuw", ROOD, 36).lathe([(.001, F + 2.32), (2.5, F + 2.32)], "laknieuw", WIT, 36) if 1 else None
    p.ball((0, 0, F + 3.75), .30, "glow", "#ffe2a8", 18, 12).cyl((0, 0, F + 4.0), (0, 0, F + 6.6), .035, "lak", WIT, 8)
    p.sheet(np.array([[(-.04 - 1.5 * u, .12 * math.sin(u * 7), F + 6.55 - .85 * k - .1 * u) for u in np.linspace(0, 1, 9)] for k in (0, 1)]), "fabric", ORANJE, None, True, two=True)
    # the rail of the balcony, open where the slide begins (north) and where the lift arrives (south)
    r = R + .95
    for a0, a1 in ((-PI / 2 + .30, PI / 2 - .28), (PI / 2 + .28, 3 * PI / 2 - .30)):
        t = np.linspace(a0, a1, max(4, int((a1 - a0) * 6)))
        for h in (.45, 1.05):
            p.pipe([(r * math.cos(q), r * math.sin(q), F + h) for q in t], .035, "laknieuw", WIT, 8)
        for q in t[::2]:
            p.cyl((r * math.cos(q), r * math.sin(q), F), (r * math.cos(q), r * math.sin(q), F + 1.05), .030, "laknieuw", WIT, 8)
    # clock faces, round windows, a door with a roof
    for a in (PI, 0.):
        c = np.array([math.cos(a), math.sin(a), 0])
        rr = R - .07 * 4.9
        n = c
        side = np.array([-math.sin(a), math.cos(a), 0])
        m = c * (rr - .02) + [0, 0, 9.0]
        p.cyl(m, m + n * .16, .95, "laknieuw", NACHT, 32).cyl(m + n * .14, m + n * .19, .84, "glowpaint", "#fff6dc", 32)
        for k in range(12):
            q = k * PI / 6
            o = m + n * .20 + side * .68 * math.sin(q) + np.array([0, 0, .68 * math.cos(q)])
            p.ball(o, .06 if k % 3 else .09, "laknieuw", NACHT, 8, 5)
        p.cyl(m + n * .21, m + n * .21 + side * .30 + [0, 0, .34], .035, "laknieuw", NACHT, 6).cyl(m + n * .21, m + n * .21 + side * -.05 + [0, 0, .62], .028, "laknieuw", NACHT, 6)
    for k, a in enumerate((2.2, 3.9, 5.2, 1.0)):
        z = 2.6 + 1.75 * k
        rr = R - .07 * (z - .4) / 1.75
        c = np.array([math.cos(a), math.sin(a), 0])
        p.cyl(c * (rr - .10) + [0, 0, z], c * (rr + .07) + [0, 0, z], .46, "laknieuw", WIT, 24).cyl(c * (rr) + [0, 0, z], c * (rr + .09) + [0, 0, z], .35, "darkglass", "#ffe9b0", 22)
    p.box(-R - .16, -R + .3, -.62, .62, .32, 2.62, "laknieuw", WIT, .04).box(-R - .19, -R, -.50, .50, .34, 2.50, "laknieuw", ROOD, .02).box(-R - 1.0, -R + .1, -.95, .95, 2.72, 2.84, "laknieuw", BLAUW, .03)
    p.box(-R - 1.04, -R - .96, -1.75, 1.75, 2.84, 3.42, "laknieuw", WIT, .02)                     # a white board: dark letters on the blue of the tower could not be read
    write_on(p, "HAVENKANTOOR", (-R - 1.06, 0, 3.12), (0, 1, 0), (0, 0, 1), .34, .05, "laknieuw", NACHT)
    # the slide
    L = helling()
    w, h = .70, .52
    a = np.linspace(PI, 2 * PI, 13)
    prof = [(w * math.cos(q), h + h * math.sin(q) - .10) for q in a] + [((w + .05) * math.cos(q), h + (h + .05) * math.sin(q) - .10) for q in a[::-1]]
    prof = prof[::-1]
    p.sweep(L, prof, "gloss", GEEL, up=(0, 0, 1), hard=50)
    d = unit(np.gradient(L, axis=0))
    n = unit(np.column_stack([-d[:, 1], d[:, 0], 0 * d[:, 0]]))
    for s in (-1, 1):
        p.pipe(L + n * s * (w + .02) + [0, 0, h - .10], .055, "gloss", ROOD, 10)
    for i in range(3, len(L) - 6, 5):                             # arms from the tower, and posts at the end
        q = L[i]
        c = unit(np.array([q[0], q[1], 0]))
        p.cyl(c * 2.2 + [0, 0, q[2] - .45], q - [0, 0, .14], .07, "laknieuw", WIT, 8)
    for i in (len(L) - 4,):
        p.cyl((L[i][0], L[i][1], 0), L[i] - [0, 0, .1], .07, "laknieuw", WIT, 8)
    e, f = L[-1], d[-1]
    p.box(e[0] - 1.6, e[0] + 1.6, e[1] - 1.6, e[1] + 1.6, -.02, .10, "rubber", BLAUW, .05) if 0 else p.lathe([(.001, .09), (1.7, .08), (1.8, .0)], "rubber", BLAUW, 28, (e[0] + f[0] * 1.5, e[1] + f[1] * 1.5, 0))
    # the lift on the south side, beyond the slide: two rails up, a bridge to the balcony, two ties to the tower where nobody slides by
    for x in (-1.16, 1.16):
        p.cyl((x, 5.9, 0), (x, 5.9, F + 2.6), .08, "laknieuw", GEEL, 12).box(x - .28, x + .28, 5.62, 6.18, 0, .12, "steenrond", "#b8b0a0", .02)
        for z in (2.3, 7.5):
            p.cyl((x * .8, 2.3, z), (x, 5.9, z), .05, "laknieuw", GEEL, 8)
        p.pipe([(x * .86, 3.55, F + 1.05), (x * .86, 5.0, F + 1.05), (x * .86, 5.0, F)], .035, "laknieuw", WIT, 8).cyl((x * .86, 3.55, F + .5), (x * .86, 5.0, F + .5), .025, "laknieuw", WIT, 8)
    p.box(-1.3, 1.3, 5.7, 6.1, F + 2.55, F + 2.85, "laknieuw", GEEL, .06).box(-.98, .98, 3.4, 4.93, F - .14, F, "laknieuw", ROOD, .02)
    p.cyl((-.3, 5.9, F + 2.95), (.3, 5.9, F + 2.95), .22, "laknieuw", WIT, 18)
    return p


def liftbak():
    """The open lift on the side of the tower: a round floor with a rail. Origin its floor; the tower at -x."""
    p = Part()
    p.lathe([(.001, 0), (.95, 0), (1.0, -.04), (1.0, -.14), (.001, -.14)], "laknieuw", ROOD, 28)
    for h in (.5, 1.0):
        p.pipe([(.92 * math.cos(t), .92 * math.sin(t), h) for t in np.linspace(-2.2, 2.2, 21)], .032, "laknieuw", WIT, 8)
    for t in np.linspace(-2.2, 2.2, 8):
        p.cyl((.92 * math.cos(t), .92 * math.sin(t), 0), (.92 * math.cos(t), .92 * math.sin(t), 1.0), .026, "laknieuw", WIT, 8)
    return p


def waar(p, k, y0):
    """What lies in the front of shop k: tubs of ice, rolls of sailcloth with a little yacht, or fish on ice."""
    if k == 0:
        smaak = [ROZE, "#f7efd8", "#7a4a2c", "#9fd8a0", GEEL, "#8fc7ea", ROOD, "#c9a6e8"]
        for i in range(8):
            x, y = .24 + .30 * (i % 2), y0 + 1.12 + .44 * (i // 2) * 1.0 + .0
            p.lathe([(.001, 0), (.15, 0), (.17, .16), (.155, .16), (.001, .13)], "lak", STEEL, 16, (x, y, .93)).lathe([(.155, 0), (.14, .07), (.09, .13), (.001, .15)], "laknieuw", smaak[i], 14, (x, y, 1.07))
        for i in range(4):
            y = y0 + 3.2 + .34 * i
            p.box(.18, .52, y - .10, y + .10, .93, .98, "plank", TEAKH, .01).lathe([(.001, 0), (.025, .02), (.095, .34), (.001, .34)], "laknieuw", "#d99a52", 12, (.35, y, .98))
            for q in range(1 + i % 3):
                p.ball((.35, y, 1.38 + .13 * q), .105 - .008 * q, "laknieuw", smaak[(3 * i + 2 * q) % 8], 14, 9)
    elif k == 1:
        for i, c in enumerate((ROOD, WIT, BLAUW, GEEL, GROEN)):
            y, z = y0 + 1.2 + .30 * (i % 3) + .15 * (i // 3), 1.07 + .25 * (i // 3)
            p.cyl((.10, y, z), (.72, y, z), .145, "fabric", c, 18).cyl((.09, y, z), (.73, y, z), .045, "plank", TEAKH, 10)
        for i in range(4):
            p.pipe([(.40 + .19 * math.cos(t), y0 + 2.45 + .19 * math.sin(t), .97 + .055 * i) for t in np.linspace(0, 2 * PI, 25)[:-1]], .03, "touw", "#e8d9b0", 7, loop=True)
        # a little yacht: the hull, the mast, two sails
        y = y0 + 3.75
        p.box(.30, .46, y - .30, y + .30, .93, .98, "plank", TEAKH, .01).box(.36, .40, y - .03, y + .03, .98, 1.06, "plank", TEAKH, 0)
        q = np.linspace(-1, 1, 13)
        B = .13 * np.sqrt(np.maximum(0, 1 - np.abs(q) ** 2.2)) + .003
        p.prism([(.38 + b, y + .50 * a) for a, b in zip(q, B)] + [(.38 - b, y + .50 * a) for a, b in zip(q[::-1], B[::-1])], 1.06, 1.24, "laknieuw", ROOD)
        p.cyl((.38, y - .06, 1.24), (.38, y - .06, 2.52), .012, "plank", TEAKH, 8)
        for o, c in (([(y - .03, 1.34), (y + .46, 1.34), (y - .03, 2.46)], WIT), ([(y - .09, 1.30), (y - .09, 2.34), (y - .46, 1.30)], GEEL)):
            o = np.array(o if area(np.array(o)) > 0 else o[::-1])
            V = np.array([[[.38, a, b]] * 2 for a, b in o])
            p.sheet(np.array([[(.38, *o[0]), (.38, *o[1])], [(.38, *o[0]), (.38, *o[2])]]), "fabric", c, None, False, two=True)
    else:
        q = Part()
        q.box(-.34, .34, -1.95, 1.95, 0, .10, "laknieuw", "#e9f6fb", .03)
        for i in range(46):
            a = R0.random(3)
            q.box(-.32 + .60 * a[0], -.26 + .60 * a[0], -1.9 + 3.74 * a[1], -1.83 + 3.74 * a[1], .08, .12 + .03 * a[2], "gloss", "#f4fbff", .01)
        for i in range(9):
            v = Part()
            c = [ORANJE, "#7fa7c4", ROOD, "#8fb7a0", GEEL][i % 5]
            o = smooth([(-.24, 0), (-.10, .085), (.10, .07), (.20, .015), (.31, .10), (.28, 0), (.31, -.10), (.20, -.015), (.10, -.07), (-.10, -.085)], 4)
            v.prism([tuple(e) for e in o], .10, .165, "laknieuw", c).ball((-.15, .035, .165), .022, "gloss", WIT, 8, 5).ball((-.155, .036, .180), .012, "gloss", DONKER, 7, 5)
            q.put(v, [(.02 - .04 * (i % 2), -1.68 + .42 * i, 0)], yaw=.10 * (i % 3 - 1))
        a = math.radians(24)
        p.put(q, [(.42, y0 + 2.80, 1.10)], R=np.array([[math.cos(a), 0, -math.sin(a)], [0, 1, 0], [math.sin(a), 0, math.cos(a)]]))
        p.box(.10, .74, y0 + .84, y0 + 4.76, .93, 1.04, "laknieuw", WIT, .02)


def winkels():
    """Three little houses of wood on the quay, fronts to -x: ice, sails, fish. 24 m along y, 8 m deep; origin in the middle of the front, on the quay."""
    p = Part()
    for k, (c, naam, dakc, luifel) in enumerate(((ROZE, "IJS", "#8a4b3a", ROOD), ("#3f8fb0", "ZEILMAKERIJ", "#5a6470", BLAUW), (GROEN, "VISJES", "#8a4b3a", GROEN))):
        y0 = -12 + 8 * k + .25
        y1 = y0 + 7.5
        ym = (y0 + y1) / 2
        H, N = 3.6 + .3 * (k == 1), 6.6 + .5 * (k == 1)
        # the house, and before it the shop front of .8 m deep: open above the counter
        p.box(.8, 8, y0, y1, 0, H, "laknieuw", c, 0).box(0, .8, y0, y1, 0, .90, "laknieuw", c, 0).box(0, .8, y0, y1, 2.70, H, "laknieuw", c, 0)
        p.box(0, .8, y0, y0 + .76, .90, 2.70, "laknieuw", c, 0).box(0, .8, y0 + 4.84, y1, .90, 2.70, "laknieuw", c, 0)
        p.box(.76, .80, y0 + .74, y0 + 4.86, .88, 2.72, "laknieuw", "#fff0d2", 0).box(.02, .78, y0 + .74, y0 + 4.86, .86, .93, "plank", TEAKH, .01).box(.10, .22, y0 + .95, y0 + 4.65, 2.62, 2.69, "glow", "#fff0c8", 0)
        waar(p, k, y0)
        for x, s in ((0, -1), (8, 1)):                            # the gables
            opvlak(p, [(-(3.75), 0), (3.75, 0), (0, N - H)] if s < 0 else [(-(3.75), 0), (3.75, 0), (0, N - H)], (x, ym, H), (0, -s, 0), (0, 0, 1), "laknieuw", c)
        for z in np.arange(.3, H, .3):
            if .88 < z < 2.72:
                p.box(.78, 8.014, y0 - .014, y1 + .014, z - .014, z + .004, "laknieuw", c, 0).box(-.014, .79, y0 - .014, y0 + .75, z - .014, z + .004, "laknieuw", c, 0).box(-.014, .79, y0 + 4.85, y1 + .014, z - .014, z + .004, "laknieuw", c, 0)
            else:
                p.box(-.014, 8.014, y0 - .014, y1 + .014, z - .014, z + .004, "laknieuw", c, 0)
        for s in (-1, 1):
            a, b = np.array([ym, N + .10]), np.array([ym + s * 4.15, H - .28])
            t = unit(b - a)
            nn = np.array([-t[1], t[0]]) * s
            if nn[1] < 0:
                nn = -nn
            q = [a, b, b + nn * .16, a + nn * .16]
            pts = [np.array([[(x, u[0], u[1]) for u in (q[i], q[(i + 1) % 4])] for x in (-.55, 8.45)]) for i in range(4)]
            m = Part()
            m.prism([(0, 0), (9.0, 0), (9.0, float(np.linalg.norm(b - a))), (0, float(np.linalg.norm(b - a)))], 0, .16, "leien", dakc)
            R = np.column_stack([[1, 0, 0], [0, t[0], t[1]], [0, nn[0], nn[1]]])
            if np.linalg.det(R) < 0:
                R[:, 0] = [-1, 0, 0]
                p.put(m, [(8.45, a[0], a[1])], R=R)
            else:
                p.put(m, [(-.55, a[0], a[1])], R=R)
        # the front: a great window or a hatch, a door, white corners, an awning with stripes, the name
        p.box(-.07, .05, y0 - .05, y0 + .16, 0, H, "laknieuw", WIT, .01).box(-.07, .05, y1 - .16, y1 + .05, 0, H, "laknieuw", WIT, .01)
        for a in ((y0 + .66, y0 + .82, .80, 2.80), (y0 + 4.78, y0 + 4.94, .80, 2.80), (y0 + .66, y0 + 4.94, 2.64, 2.80)):
            p.box(-.08, .06, *a, "laknieuw", WIT, .02)
        p.box(-.26, .06, y0 + .60, y0 + 5.0, .82, .92, "plank", TEAKH, .02)
        p.box(-.08, .02, y1 - 1.9, y1 - .7, 0, 2.7, "laknieuw", WIT, .02).box(-.11, .0, y1 - 1.8, y1 - .8, .05, 2.6, "laknieuw", NACHT, .02).box(-.12, -.1, y1 - 1.6, y1 - 1.0, 1.3, 2.4, "darkglass", "#ffe9b8", 0)
        n = 14
        for j in range(n):
            u0, u1 = y0 + .45 + 4.7 * j / n, y0 + .45 + 4.7 * (j + 1) / n
            g = np.array([[(-.05, u, 3.05) for u in (u0, u1)], [(-1.45, u, 2.62) for u in (u0, u1)], [(-1.47, u0, 2.40), (-1.47, u1, 2.40)]])
            p.sheet(g, "fabric", luifel if j % 2 else WIT, None, False, two=True)
        for u in (y0 + .5, y0 + 5.1):
            p.cyl((-.05, u, 2.3), (-1.42, u, 2.6), .022, "lak", WIT, 6)
        p.box(-.16, -.04, ym - 2.6, ym + 2.6, 3.28, 4.12, "laknieuw", NACHT, .03)
        write_on(p, naam, (-.17, ym, 3.70), (0, 1, 0), (0, 0, 1), .56, .05, "laknieuw", WIT, spacing=1.08)
        p.cyl((-.05, ym, N - 1.35), (.05, ym, N - 1.35), .42, "laknieuw", WIT, 24).cyl((-.07, ym, N - 1.35), (.0, ym, N - 1.35), .32, "darkglass", "#ffe9b8", 22)
        for u in np.linspace(y0 + 1.1, y0 + 4.5, 3):
            p.lathe([(.001, 0), (.22, 0), (.28, .42), (.24, .42), (.001, .38)], "laknieuw", ORANJE, 14, (-.45, u, 0))
            for i in range(7):
                q = R0.random(3) - .5
                p.ball((-.45 + q[0] * .4, u + q[1] * .4, .58 + q[2] * .22), .12, "laknieuw", ["#3f8f4a", ROZE, GEEL][i % 3], 8, 5)
    # what each sells, large on its roof: an ice cream, a sail, a fish
    q = Part()
    q.lathe([(.001, 0), (.10, .05), (.62, 1.9), (.66, 2.0), (.001, 2.0)], "laknieuw", "#d99a52", 20)
    for x, y, z, c in ((0, -.30, 2.25, ROZE), (0, .32, 2.25, WIT), (0, 0, 2.85, "#7a4a2c")):
        q.ball((x, y, z), .52, "laknieuw", c, 22, 14)
    q.ball((0, 0, 3.42), .15, "gloss", ROOD, 14, 8)
    p.put(q, [(1.3, -8, 6.3)])
    q = Part()
    o = smooth([(-1.2, 0), (-.5, .55), (.45, .50), (1.0, .10), (1.55, .55), (1.45, 0), (1.55, -.55), (1.0, -.10), (.45, -.50), (-.5, -.55)], 5)
    for y, rgt in ((-.18, (1, 0, 0)), (.18, (-1, 0, 0))):
        opvlak(q, [tuple(v) for v in (np.asarray(o) if y < 0 else np.asarray(o) * [-1, 1])], (0, y, 0), rgt, (0, 0, 1), "laknieuw", ORANJE)
    oo = np.asarray(o)
    q.sheet(np.array([np.column_stack([oo[:, 0], np.full(len(oo), y), oo[:, 1]]) for y in (-.18, .18)]), "laknieuw", ORANJE, None, True, True)
    for y in (-.2, .2):
        q.ball((-.72, y, .15), .13, "gloss", WIT, 12, 8).ball((-.76, y * 1.35, .16), .07, "gloss", DONKER, 10, 6)
    p.put(q, [(1.4, 8, 7.7)], yaw=PI / 2)
    p.cyl((1.4, 8, 6.4), (1.4, 8, 7.3), .06, "lak", WIT, 8)
    return p


def boei():
    p = Part()
    p.lathe([(.001, -.45), (.40, -.35), (.55, 0), (.50, .20), (.20, .95), (.10, 1.0), (.10, 1.25), (.001, 1.25)], "laknieuw", OWNPAINT, 24).lathe([(.42, .38), (.43, .40), (.315, .68), (.305, .68)], "laknieuw", WIT, 24).ball((0, 0, 1.36), .13, "glow", "#ffe2a8", 14, 8)
    return p


def bok():
    """A cradle on the quay for a boat that is being mended."""
    p = Part()
    for x in (-2.2, 1.6):
        p.box(x - .10, x + .10, -1.5, 1.5, 0, .22, "plankdonker", HOUTD, .02)
        for y in (-1, 1):
            p.cyl((x, y * 1.35, .2), (x, y * 1.12, 1.15), .09, "laknieuw", GEEL, 10).box(x - .14, x + .14, y * 1.10 - .10, y * 1.10 + .10, 1.10, 1.32, "rubber", DONKER, .03)
    p.box(-2.6, 2.0, -.12, .12, .1, .42, "plankdonker", HOUTD, .02)
    return p


def lichtje():
    """The light at the head of a jetty: a little tower of 4 m. Its colour is its own."""
    p = Part()
    for k in range(4):
        p.lathe([(.52 - .05 * k, .75 * k), (.52 - .05 * (k + 1), .75 * (k + 1))], "laknieuw", WIT if k % 2 else OWNPAINT, 24)
    p.lathe([(.60, 2.95), (.60, 3.05), (.001, 3.05)], "laknieuw", WIT, 24).lathe([(.30, 3.05), (.30, 3.62)], "glow", "#fff0c8", 20).lathe([(.42, 3.60), (.001, 3.95)], "laknieuw", OWNPAINT, 22).lathe([(.001, 3.60), (.42, 3.60)], "laknieuw", WIT, 22)
    return p


loose("JachtBal", "JachtBand", *["JachtZeil%d" % k for k in range(12)])


def bouw():
    d = dict(JachtRomp=jacht, JachtBal=ballonzeil, JachtOpti=opti, JachtKruiser=kruiser, JachtSloep=sloep, JachtWoonboot=woonboot, JachtSteiger=steiger, JachtVinger=vinger, JachtKast=kast,
             JachtKade=kade, JachtBrug=brug, JachtPoort=poort, JachtEend=eend, JachtSchuim=schuim, JachtLift=waslift, JachtBand=band, JachtRiem=riem, JachtWastoren=wastoren, JachtBorstel=borstel,
             JachtVerf=verfpoort, JachtDroger=droger, JachtKnop=knop, JachtKnopDop=knopdop, JachtBaan=wasbaan, JachtToren=toren, JachtLiftbak=liftbak, JachtWinkels=winkels, JachtBoei=boei, JachtBok=bok, JachtLicht=lichtje)
    for k in range(12):
        d["JachtZeil%d" % k] = lambda k=k: zeil(k)
    return d


def foto(obs, out, put):
    from mathutils import Matrix
    def al(name, *a):
        if name in obs:
            return put(name, *a)
    for k in range(12):                                           # the row of yachts at the middle jetty
        s = 1 if k % 2 else -1
        x, y = 1312 - 1363 + 11 * k, s * 8.85
        al("JachtRomp", x, y, 0, s * PI / 2)
        al("JachtZeil%d" % k, x, y + s * MAST, GIEK, s * PI / 2)
        if k in (3, 8):
            al("JachtBal", x, y + s * 4.6, 1.5, s * PI / 2)
        al("JachtVinger", x + 2.95, s * 2.36, 1.15, 0 if s > 0 else PI)
    for i in range(19):
        al("JachtSteiger", -60 + 8 * i, 0, 1.25)
    for i in range(4):
        al("JachtKade", 92, -47 + 20 * i, 3.04)
    al("JachtBrug", 87, 0, 1.25)
    al("JachtPoort", 94.5, 0, 3.04)
    al("JachtToren", 118, 0, 3.04)
    al("JachtLiftbak", 118, 5.9, 3.04, PI / 2)
    al("JachtWinkels", 124, 30, 3.04)
    al("JachtBaan", 92, -47, 3.04)
    al("JachtLift", 82.6, -47, 3.04)
    al("JachtEend", 82.6, -47, .3)
    al("JachtWastoren", 107, -47, 3.04)
    al("JachtWastoren", 107, -47, 3.04, PI)
    al("JachtBorstel", 107, -44.9, 3.04)
    al("JachtBorstel", 107, -49.1, 3.04)
    al("JachtVerf", 118, -47, 3.04)
    al("JachtVerf", 118, -47, 3.04, PI)
    al("JachtDroger", 135, -47, 3.04)
    al("JachtKnop", 104, -55.05, 3.04)
    al("JachtKnopDop", 104, -55.05, 4.02)
    for k in range(6):
        al("JachtOpti", -10 + 6 * k, 34 + 2 * math.sin(k), 0, 0)
    al("JachtWoonboot", -20, 60, 0)
    al("JachtKruiser", 0, 60, 0)
    al("JachtSloep", 14, 60, 0)
    z = Part()
    z.box(-220, 92, -220, 220, -.6, -.02, "gloss", "#2f8fb8", 0)
    z.box(92, 300, -220, 220, 2.0, 2.98, "concrete", "#a9a294", 0)
    to_blender(z.pack(), "zee", material)
    stage(-.6)
    setattr(bpy.context.scene.view_settings, "exposure", -1.0)
    beeld(out / "j1.png", (76, 2.2, 5.2), (20, -2, 5.5), 22)
    beeld(out / "j2.png", (20, 1.0, 3.1), (-4, 9, 6.5), 20)
    beeld(out / "j3.png", (88, -62, 9), (112, -46, 5), 24)
    beeld(out / "j4.png", (100, 14, 5.2), (122, 4, 8), 20)
    beeld(out / "j5.png", (4, 44, 3.2), (4, 33, 1.0), 26)
    beeld(out / "j6.png", (-6, 48, 4.2), (-2, 60, 1.6), 20)
    beeld(out / "j7.png", (75, -52, 3.2), (82.6, -47, 1.8), 26)
    beeld(out / "j8.png", (108, 30, 5.0), (124, 30, 6), 20)
    for k, n in enumerate(("j9", "j10", "j11")):
        beeld(out / (n + ".png"), (121.6, 20.2 + 8 * k, 4.75), (125.3, 21.05 + 8 * k, 4.55), 26)


if __name__ == "__main__":
    go(bouw(), foto)
