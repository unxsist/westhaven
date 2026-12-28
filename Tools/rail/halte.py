"""The stations, each its own (13 and 14 in haltes2.py). A model stands in the middle of its platform: x along the line, y away from the rails: -8.5 is the edge of the platform,
-2 its back, 0..11 the building. z 0 is the square, the platform lies at .45, the rails at -.60. PLAN goes to the game (Source/Eiland/IslandRailPlan.inl):
where the clocks and the name hang, how large the solid building is, and what stands in the way on the platform."""
from werk import *
from lijn import viaduct
from panorama import leafs, bloem, frond, plant, ijsje, fish, sun
from goederen import container, art_fish, art_star, art_wave
from stoom import star

P0 = .45                                                        # the platform
WHT, INK_, RED, GRN, BLU, YEL, TEAK = "#fbf6ea", "#1b1d20", "#c9302a", "#2f7d4a", "#2b6cb0", "#f4c21c", "#a8662f"
PLAN = {}


class Halte:
    def __init__(self, parts, k):
        self.p, self.g, self.k = parts["Halte%d" % k], parts["Halte%dGlas" % k], k
        self.clocks, self.solid, self.half, self.depth, self.sign, self.lights = [], [], 14.0, 11.0, (0., -.25, 4.4, 1.3), []
        self.rng = np.random.default_rng(100 + k)

    def clock(self, x, y, z, yaw=0., size=1.):
        """The large clock on a wall that looks along -y (yaw in degrees turns it)."""
        self.clocks.append((x, y, z, yaw, size))

    def done(self):
        PLAN[self.k] = dict(clocks=self.clocks, solid=self.solid, half=self.half, depth=self.depth, sign=self.sign, lights=self.lights)


def turnwall(p, q, x, y, yaw):
    p.put(q, [(x, y, 0)], yaw=math.radians(yaw))


def gevel(p, outer, wins=(), at=(0, 0), yaw=0, mat="pleister", col=WHT, thick=.30, frame="#ffffff", sill="#efe6d2", shut=None, glass="kamer", seed=1, reveal=None):
    """A wall that looks along -y, with real openings. wins: (x, z, w, h, kind): x the middle, z the sill; kind r rectangle, a arch, o round, d door, g glass door."""
    rng = np.random.default_rng(seed + int(abs(at[0]) * 7 + abs(at[1]) * 3))
    q, holes = Part(), []
    for x, z, w, h, kind in wins:
        if kind == "a":
            r = w / 2
            holes.append(np.array([(x - r, z), (x + r, z)] + [(x + r * math.cos(t), z + h - r + r * math.sin(t)) for t in np.linspace(0, PI, 15)]))
        elif kind == "o":
            holes.append(circle(x, z + h / 2, w / 2, 28))
        else:
            holes.append(rect(x - w / 2, x + w / 2, z, z + h))
    plaat(q, outer, holes, 0, -1, thick, mat, col, reveal)
    R = np.array([-1.0, 0, 0]); U = np.array([0, 0, 1.0])
    for (x, z, w, h, kind), o in zip(wins, holes):
        d = .20
        if kind in "rao" and glass:
            q.quad((x, d + .02, z + h / 2), R, U, w, h, glass, (0, 0, 1, 1), rgb("#ffffff", rng.uniform(.05, .95)))
        t = .07
        if kind == "o":
            inn = circle(x, z + h / 2, w / 2 - t, 28)
        elif kind == "a":
            r = w / 2 - t
            inn = np.array([(x - r, z + t), (x + r, z + t)] + [(x + r * math.cos(a), z + h - w / 2 + r * math.sin(a)) for a in np.linspace(0, PI, 15)])
        else:
            inn = rect(x - w / 2 + t, x + w / 2 - t, z + t, z + h - t)
        plaat(q, o, [inn], -(d - .07), -1, .08, "lak", frame)
        if kind in "rag":
            n = max(1, int(round(w / .75)))
            for i in range(1, n):
                q.box(x - w / 2 + w * i / n - .022, x - w / 2 + w * i / n + .022, d - .06, d, z + .02, z + h - (.02 if kind != "a" else .05), "lak", frame, .005)
            m = max(1, int(round(h / .85)))
            for i in range(1, m):
                q.box(x - w / 2 + .02, x + w / 2 - .02, d - .06, d, z + h * i / m - .02, z + h * i / m + .02, "lak", frame, .005)
        if kind == "o":
            q.box(x - .02, x + .02, d - .06, d, z, z + h, "lak", frame, 0); q.box(x - w / 2, x + w / 2, d - .06, d, z + h / 2 - .02, z + h / 2 + .02, "lak", frame, 0)
        if kind in "ra" and sill:
            q.box(x - w / 2 - .10, x + w / 2 + .10, -.09, .10, z - .10, z, "blok", sill, .015)
        if kind == "d":                                           # a panelled door with a window in it
            q.box(x - w / 2 + t, x + w / 2 - t, d - .05, d + .02, z, z + h - t, "lak", shut or GRN, .01)
            for zz, hh in ((.15, h * .38), (h * .5, h * .40)):
                plaat(q, rrect(x - w * .33, x + w * .33, z + zz, z + zz + hh, .05), (), -(d - .06), -1, .02, "lak" if zz < .3 else "glowpaint", (shut or GRN) if zz < .3 else rgb("#ffe6b0", .35))
            q.ball((x + w * .36, d - .09, z + h * .47), .035, "messing", WHITE, 10, 6)
        if kind == "g":
            q.quad((x, d - .01, z + h / 2), R, U, w - .1, h - .1, "kamer", (0, 0, 1, 1), rgb("#ffffff", rng.uniform(.05, .95)))
            q.cyl((x - .06, d - .12, z + .8), (x - .06, d - .12, z + 1.4), .018, "messing", WHITE, 8); q.cyl((x + .06, d - .12, z + .8), (x + .06, d - .12, z + 1.4), .018, "messing", WHITE, 8)
        if shut and kind == "r":                                  # shutters with a heart
            for s in (-1, 1):
                a, b = x + s * (w / 2 + .03), x + s * (w / 2 + .03 + w * .48)
                q.box(a, b, -.05, 0, z - .03, z + h + .03, "plankhout", shut, .012)
                for zz in np.arange(z + .12, z + h - .08, .13):
                    q.box(min(a, b) + .05, max(a, b) - .05, -.066, -.04, zz, zz + .06, "plankhout", shut, .004)
    turnwall(p, q, at[0], at[1], yaw)
    return p


def dak(p, x0, x1, y0, y1, z, h, mat="pannen", col="#b8452f", over=.45, thick=.16, ends=.35, trim=WHT, ridge=True, bend=0.):
    """A pitched roof with its ridge along x over the walls y0..y1 (their top at z). bend > 0: it curls up a little at the eaves."""
    ym = (y0 + y1) / 2
    w = (y1 - y0) / 2
    sl = h / w
    n = 7
    t = np.linspace(0, 1, n)
    line_ = [(ym + s_ * (w + over) * (1 - q), z + h - (h + over * sl) * (1 - q) ** (1 + bend) if False else z + h * q - over * sl * (1 - q) + bend * (1 - q) ** 3) for s_, r_ in ((1, 1),) for q in t]
    left = [(2 * ym - a, b) for a, b in line_[::-1][1:]]
    top = line_ + left
    low = [(a, b - thick) for a, b in top[::-1]]
    beam(p, x0 - ends, x1 + ends, [(a, b + thick) for a, b in top] + [(a, b + .02) for a, b in top[::-1]], mat, col, 30)
    beam(p, x0 - ends + .02, x1 + ends - .02, [(a * 1, b + .02) for a, b in top] + low, "plankhout", trim, 30)
    for x in (x0 - ends, x1 + ends):
        hoop(p, x, top, .06, .26, "plankhout", trim, -.06)
    if ridge:
        p.cyl((x0 - ends, ym, z + h + thick - .01), (x1 + ends, ym, z + h + thick - .01), .11, mat, col, 10)
    for s in (-1, 1):                                             # gutters
        y = ym + s * (w + over + .05); zz = z - over * sl + bend + thick * .4
        p.pipe([(x0 - ends, y, zz), (x1 + ends, y, zz)], .06, "ijzer", "#6a7076", 8)
    return z + h


def schoorsteen(p, x, y, z0, z1, col="#b5674a", w=.55, mat="metselsteen"):
    p.box(x - w / 2, x + w / 2, y - w / 2, y + w / 2, z0, z1, mat, col, .01); p.box(x - w * .62, x + w * .62, y - w * .62, y + w * .62, z1 - .22, z1 - .08, "blok", "#efe6d2", .02)
    for e in (-.13, .13):
        turned(p, [(.09, 0), (.08, .3), (.10, .34), (.07, .34), (.06, .1)], (x + e, y, z1 - .02), "z", "pannen", "#c9603f", 12)


def bloembak(p, x0, x1, y, z, rng, f=-1, box=GRN, cols=("#ff5d8f", "#ffd23f", "#ffffff", "#ff7a3a", "#e2342c", "#b48cff")):
    p.box(x0, x1, y + f * .24, y, z, z + .22, "plankhout", box, .015)
    n = int((x1 - x0) * 16)
    for _ in range(n):
        q = np.array([rng.uniform(x0 + .04, x1 - .04), y + f * rng.uniform(.02, .26), z + .22 + rng.uniform(-.04, .16)])
        if rng.random() < .42:
            p.ball(q - [0, 0, .06], rng.uniform(.05, .08), "leaf", ("#3f9a3c", "#4aa64a", "#2f7d34")[rng.integers(3)], 7, 4)
        else:
            bloem(p, q, cols[rng.integers(len(cols))], rng.uniform(.035, .055))


def lantaarn(h, x, y, z, f=-1, col=INK_, s=1.):
    """A lantern on a wall, and a real light in the game."""
    p = h.p
    p.pipe([(x, y, z), (x, y + f * .22 * s, z + .10 * s), (x, y + f * .36 * s, z)], .018 * s, "ijzer", col, 7)
    c = (x, y + f * .36 * s, z - .42 * s)
    turned(p, [(.03 * s, .42 * s), (.13 * s, .34 * s), (.14 * s, .31 * s), (.09 * s, 0), (.02, -.03 * s)][::-1], c, "z", "ijzer", col, 8); turned(p, [(.02, .01), (.085 * s, .02), (.13 * s, .30 * s), (.02, .31 * s)], c, "z", "lamp", rgb("#ffe0a8"), 8)
    h.lights.append((x, y + f * .7, z - .3))


def bank(p, x, y, yaw=0., z=P0, col="#b5723c", iron="#1f4a43"):
    q = Part()
    for e in (-.85, .85):
        q.pipe([(e, -.28, 0), (e, -.24, .42), (e, .16, .44), (e, .30, .95)], .028, "ijzer", iron, 7); q.pipe([(e, .24, 0), (e, .12, .42)], .028, "ijzer", iron, 7)
    for k in range(5):
        q.box(-1.0, 1.0, -.27 + k * .092, -.19 + k * .092, .43, .465, "plankhout", col, .010)
    for k in range(4):
        q.box(-1.0, 1.0, .175 + k * .032, .20 + k * .032, .55 + k * .108, .635 + k * .108, "plankhout", col, .008)
    p.put(q, [(x, y, z)], yaw=math.radians(yaw))


def kap(h, style, x0=-12.0, x1=12.0, col="#1f4a43", roof="#e7e2d6", n=5):
    """A canopy over the middle of the platform. style: ijzer (cast iron with glass and a wooden valance), vleugel (a white wing), hout, zeil (sails), sneeuw."""
    p = h.p
    xs = np.linspace(x0 + 1.4, x1 - 1.4, n)
    if style == "ijzer":
        for x in xs:
            for y in (-2.7, -6.2):
                turned(p, [(.20, 0), (.20, .10), (.12, .18), (.13, .7), (.075, .8), (.065, 3.0), (.10, 3.06), (.15, 3.2)], (x, y, P0), "z", "ijzer", col, 16)
                h.solid.append((x, y, .2))
                for e in (-1, 1):                                  # curls
                    p.pipe([(x, y, 2.95), (x, y + e * .35, 3.55), (x, y + e * .95, 3.80)], .028, "ijzer", col, 7); p.pipe([(x, y + e * (.42 + .16 * math.cos(t)), 3.40 + .16 * math.sin(t)) for t in np.linspace(0, 5.2, 12)], .014, "ijzer", col, 6)
                    p.pipe([(x, y, 2.95), (x + e * .35, y, 3.5), (x + e * 1.1, y, 3.75)], .024, "ijzer", col, 7)
            p.box(x - .05, x + .05, -8.2, -2.2, 3.78, 3.90, "ijzer", col, .01)
            for a, b in (((-8.2, 3.9), (-5.2, 4.75)), ((-5.2, 4.75), (-2.2, 3.9))):
                p.sweep([(x, a[0], a[1]), (x, b[0], b[1])], [(-.05, -.05), (.05, -.05), (.05, .05), (-.05, .05)], "ijzer", col, True, up=(1, 0, 0))
            p.cyl((x, -5.2, 3.85), (x, -5.2, 4.75), .03, "ijzer", col, 8)
        for a, b, y0, y1 in ((3.92, 4.79, -8.3, -5.2), (4.79, 3.92, -5.2, -2.1)):
            h.g.sheet(np.array([[(x, y0, a), (x, y1, b)] for x in (x0, x1)]), "glas", rgb("#d8ece6"), None, False)
            for k in range(int((x1 - x0) / .75) + 1):
                x = x0 + k * .75
                p.sweep([(x, y0, a + .01), (x, y1, b + .01)], [(-.018, -.02), (.018, -.02), (.018, .02), (-.018, .02)], "ijzer", col, True, up=(0, 0, 1))
            p.sweep([(x0, (y0 + y1) / 2, (a + b) / 2 + .01), (x1, (y0 + y1) / 2, (a + b) / 2 + .01)], [(-.03, -.03), (.03, -.03), (.03, .03), (-.03, .03)], "ijzer", col, True, up=(0, 0, 1))
        p.cyl((x0, -5.2, 4.82), (x1, -5.2, 4.82), .05, "ijzer", col, 8)
        for y in (-8.3, -2.1):                                    # a saw edge of painted wood
            for k in range(int((x1 - x0) / .22)):
                x = x0 + k * .22
                q = Part().plate(np.array([(x, 3.52), (x + .11, 3.42), (x + .22, 3.52), (x + .22, 3.94), (x, 3.94)]), (), 0, .03, "plankhout", "#fff7e4"); p.put(q, [(0, y, 0)], R=side(-1))
            p.box(x0, x1, y - .04, y + .04, 3.90, 3.99, "ijzer", col, .01)
    elif style == "vleugel":
        arc = [(-8.4 + 6.4 * t, 4.0 + .75 * (1 - t) ** 1.7 + .10 * math.sin(PI * t)) for t in np.linspace(0, 1, 17)]
        beam(p, x0, x1, [(a, b + .14) for a, b in arc] + arc[::-1], "lak", roof, 40)
        for i in range(len(arc) - 1):                             # slats of light wood under the white wing
            (a, b), (c, d) = arc[i], arc[i + 1]
            for u in (.25, .75):
                m = (a + (c - a) * u, b + (d - b) * u); beam(p, x0 + .06, x1 - .06, [(m[0] - .07, m[1] - .03 - .07 * (d - b) / (c - a)), (m[0] + .07, m[1] - .03 + .07 * (d - b) / (c - a)), (m[0] + .07, m[1] + .02), (m[0] - .07, m[1] + .02)][::-1], "plankhout", "#dba968")
        for x in xs:
            p.sweep([(x, -2.4, P0), (x, -2.6, 2.6), (x, -4.2, 4.05), (x, -7.2, 4.42)], [(-.14, -.09), (.14, -.09), (.14, .09), (-.14, .09)], "lak", col, True, up=(1, 0, 0), hard=80, scale=[1.1, 1.0, .8, .4])
            h.solid.append((x, -2.4, .25))
        p.box(x0 + .2, x1 - .2, -5.6, -5.45, 4.12, 4.17, "schijn", "#dff3ff", .01)
        p.box(x0, x1, -8.46, -8.36, 4.70, 4.92, "lak", col, .03)
    elif style in ("hout", "sneeuw", "stro"):
        for x in xs:
            for y in (-2.7, -6.4):
                p.box(x - .11, x + .11, y - .11, y + .11, P0, 3.9, "plankhout", col, .02); p.box(x - .2, x + .2, y - .2, y + .2, P0, P0 + .35, "steen", "#cfc4b0", .03); h.solid.append((x, y, .25))
                for e in (-1, 1):
                    p.sweep([(x, y, 3.0), (x + e * .8, y, 3.8)], [(-.06, -.06), (.06, -.06), (.06, .06), (-.06, .06)], "plankhout", col, True, up=(0, 1, 0))
            p.box(x - .09, x + .09, -8.0, -2.3, 3.8, 3.98, "plankhout", col, .015)
        for y in (-2.7, -6.4):
            p.box(x0, x1, y - .10, y + .10, 3.78, 3.96, "plankhout", col, .015)
        top = [(-8.3, 3.98), (-5.0, 5.15), (-2.1, 4.05)]
        beam(p, x0 - .3, x1 + .3, [(a, b + .10) for a, b in top] + [(a, b + .02) for a, b in top[::-1]], "gras" if style == "stro" else "plankhout", roof if style != "sneeuw" else "#7d5a3a")
        beam(p, x0 - .28, x1 + .28, [(a, b + .03) for a, b in top] + [(a, b - .03) for a, b in top[::-1]], "plankhout", "#e2b884")
        for x in np.arange(x0, x1, .6):
            for a, b in ((top[0], top[1]), (top[1], top[2])):
                p.sweep([(x, a[0], a[1] - .05), (x, b[0], b[1] - .05)], [(-.03, -.03), (.03, -.03), (.03, .03), (-.03, .03)], "plankhout", "#c9935a", True, up=(1, 0, 0))
        if style == "sneeuw":
            sneeuwlaag(p, x0 - .3, x1 + .3, [(a, b + .10) for a, b in top], h.rng)
    elif style == "zeil":                                         # sails between masts, in the colours of the sea
        for i, x in enumerate(xs):
            for y, zt in ((-2.6, 5.1), (-7.2, 4.4)):
                p.cyl((x, y, P0), (x, y, zt), .06, "lak", WHT, 12); p.ball((x, y, zt + .05), .09, "messing", WHITE, 12, 8); h.solid.append((x, y, .2))
        for i in range(len(xs) - 1):
            a, b = xs[i], xs[i + 1]
            u, v = np.meshgrid(np.linspace(0, 1, 11), np.linspace(0, 1, 9), indexing="ij")
            z = 5.0 * (1 - v) + 4.3 * v - .55 * np.sin(PI * u) * np.sin(PI * v) - .18 * np.sin(PI * u)
            P = np.stack([a + (b - a) * u, -2.6 - 4.9 * v, z], -1)
            c = (col, "#ffffff")[i % 2]
            C = np.where((np.arange(10)[:, None] % 2 == 0)[..., None] * np.ones((10, 8, 1), bool), rgb(col), rgb("#ffffff"))
            p.sheet(P, "stof", C, None, True, two=True)
    for x in (-9, -3, 3, 9):
        if x0 < x < x1:
            h.lights.append((float(x), -5.0, 3.7))


def sneeuwlaag(p, x0, x1, top, rng, thick=.26):
    """Snow that stays all year: a soft thick layer over a roof outline (y, z), with icicles along both eaves."""
    t = np.asarray(top, float)
    s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(t, axis=0), axis=1))]); u = np.linspace(0, s[-1], 25)
    yz = np.stack([np.interp(u, s, t[:, 0]), np.interp(u, s, t[:, 1])], 1)
    edge = np.clip(np.minimum(u, u[::-1]) / .35, 0, 1) ** .5
    nx = int((x1 - x0) / .5)
    X = np.linspace(x0, x1, nx)
    ex = np.clip(np.minimum(X - x0, x1 - X) / .3, 0, 1) ** .5
    bump = rng.normal(0, .025, (nx, 25))
    P = np.stack([np.repeat(X[:, None], 25, 1), np.repeat(yz[None, :, 0], nx, 0), yz[None, :, 1] + (thick * edge[None] * ex[:, None]) + bump * edge[None] + .01], -1)
    p.sheet(P, "sneeuw", "#ffffff", None, True, flip=yz[0, 0] > yz[-1, 0])
    for e in (0, -1):
        for x in np.arange(x0 + .1, x1, .17):
            if rng.random() < .7:
                l = rng.uniform(.10, .42); p.cyl((x, yz[e, 0], yz[e, 1] - .02), (x, yz[e, 0], yz[e, 1] - l), .024, "gloss", "#dff1fb", 6, .002)


def box_house(h, x0, x1, y0, y1, z1, front=(), back=(), left=(), right=(), mat="pleister", col=WHT, gable=0., z0=0., **kw):
    """Four walls. gable: the height of the triangles on the left and right sides."""
    p = h.p
    L, D = x1 - x0, y1 - y0
    gevel(p, rect(-L / 2, L / 2, z0, z1), [(-(x - (x0 + x1) / 2) if False else x - (x0 + x1) / 2, *r) for x, *r in front], ((x0 + x1) / 2, y0), 0, mat, col, **kw)
    gevel(p, rect(-L / 2, L / 2, z0, z1), [((x0 + x1) / 2 - x, *r) for x, *r in back], ((x0 + x1) / 2, y1), 180, mat, col, **kw)
    o = rect(-D / 2, D / 2, z0, z1) if not gable else np.array([(-D / 2, z0), (D / 2, z0), (D / 2, z1), (0, z1 + gable), (-D / 2, z1)])
    gevel(p, o, [(y - (y0 + y1) / 2, *r) for y, *r in right], (x1, (y0 + y1) / 2), 90, mat, col, **kw)
    gevel(p, o, [((y0 + y1) / 2 - y, *r) for y, *r in left], (x0, (y0 + y1) / 2), -90, mat, col, **kw)
    p.box(x0 + .28, x1 - .28, y0 + .5, y1 - .5, z0, z0 + .05, "beton", "#6a645c", 0)


def bord(h, x, y, z, w, hh=1.5, col="#1f4a43", edge="messing"):
    """The board behind the name of the station (the game writes it)."""
    p = h.p
    plaat(p, rrect(x - w / 2, x + w / 2, z - hh / 2, z + hh / 2, .18), (), -(y), -1, .08, "lak", col)
    line(p, x - w / 2 + .08, x + w / 2 - .08, z - hh / 2 + .08, z + hh / 2 - .08, -y, -1, .035, .14, "#e8b23c", edge)
    h.sign = (x, y - .05, z, 1.0)


# ================================================================== 0 the mountain pass
def bergpas(h):
    p, r = h.p, h.rng
    box_house(h, -11, 11, .4, 10.4, 3.3, front=[(-8.6, 1.0, 1.4, 1.5, "a"), (-6.2, 1.0, 1.4, 1.5, "a"), (-3.6, .02, 1.5, 2.6, "d"), (6.2, 1.0, 1.4, 1.5, "a"), (8.6, 1.0, 1.4, 1.5, "a"), (3.6, .02, 1.5, 2.6, "d")], back=[(x, 1.0, 1.4, 1.5, "a") for x in (-8, -4, 4, 8)] + [(0, .02, 1.6, 2.6, "d")],
              left=[(3, 1, 1.4, 1.5, "a"), (7.5, 1, 1.4, 1.5, "a")], right=[(3, 1, 1.4, 1.5, "a"), (7.5, 1, 1.4, 1.5, "a")], mat="steen", col="#d9d2c4", thick=.45, shut="#8a3b22", frame="#6b3a1e")
    p.box(-11.3, 11.3, .1, 10.7, 3.25, 3.5, "plankhout", "#5a3a22", .02)
    gevel(p, np.array([(-11.0, 3.5), (11.0, 3.5), (11.0, 4.3), (0, 11.0), (-11.0, 4.3)]), [(x, 4.3, 1.3, 1.6, "r") for x in (-6.6, -3.3, 3.3, 6.6)] + [(-1.3, 7.55, .9, 1.2, "r"), (1.3, 7.55, .9, 1.2, "r")] + [(0, 3.95, 1.8, 2.2, "g")], (0, .4), 0, "plankhout", "#9a6238", shut="#c9302a", frame="#fff3dc")
    gevel(p, np.array([(-11.0, 3.5), (11.0, 3.5), (11.0, 4.3), (0, 11.0), (-11.0, 4.3)]), [(x, 4.3, 1.3, 1.6, "r") for x in (-6.6, -2.2, 2.2, 6.6)], (0, 10.4), 180, "plankhout", "#9a6238", shut="#c9302a", frame="#fff3dc")
    for z in np.arange(3.7, 10.6, .30):                            # boards
        w = 11.0 if z < 4.3 else 11.0 * (11.0 - z) / 6.7
        for y, f in ((.4, -1), (10.4, 1)):
            p.box(-w, w, y + f * .0, y + f * .025, z, z + .035, "plankhout", "#7d4c2a", 0) if not (3.9 < z < 6.2 or 7.4 < z < 8.9) else None
    # the great roof with its ridge towards the rails, snow on it
    q = Part(); T = [(-12.6, 3.55), (0, 11.25), (12.6, 3.55)]
    beam(q, -1.6, 12.2, [(a, b + .22) for a, b in T] + T[::-1], "leien", "#5a6470"); sneeuwlaag(q, -1.6, 12.2, [(a, b + .22) for a, b in T], r, .42)
    for x in (-1.6, 12.2):
        hoop(q, x, T, .10, .5, "plankhout", "#6b3a1e", -.12)
    for a, b in T[:1] + T[2:]:
        pass
    p.put(q, R=np.array([[0, 1.0, 0], [1.0, 0, 0], [0, 0, 1.0]]))
    for x in (-10.4, -7, 7, 10.4):                                 # carved beams under the eaves
        z = 11.0 - abs(x) * .611 - .3
        p.sweep([(x, .4, z - 1.0), (x, -.9, z - .1)], [(-.08, -.08), (.08, -.08), (.08, .08), (-.08, .08)], "plankhout", "#6b3a1e", True, up=(1, 0, 0))
    # a balcony the whole width with flower boxes
    p.box(-9.5, 9.5, -1.15, .4, 3.62, 3.78, "plankhout", "#7d5a3a", .02)
    for x in np.arange(-9.4, 9.5, .32):
        q = Part().plate(chaikin(np.array([(-.10, 3.8), (.10, 3.8), (.06, 4.1), (.12, 4.35), (.10, 4.6), (-.10, 4.6), (-.12, 4.35), (-.06, 4.1)]), 1), (), 0, .035, "plankhout", "#a86a3c"); p.put(q, [(x, -1.1, 0)], R=side(-1))
    p.box(-9.6, 9.6, -1.20, -1.02, 4.60, 4.70, "plankhout", "#7d4c2a", .02)
    for a in (-9.2, -4.4, 1.0, 5.6):
        bloembak(p, a, a + 3.4, -1.20, 4.28, r, -1, "#7d4c2a", ("#e2342c", "#ff5d5d", "#ffffff", "#ff8fb8"))
    for x in (-9.4, -4.8, 4.8, 9.4):
        p.sweep([(x, .4, 2.5), (x, -1.0, 3.6)], [(-.07, -.07), (.07, -.07), (.07, .07), (-.07, .07)], "plankhout", "#6b3a1e", True, up=(1, 0, 0))
    p.box(-6.2, 6.2, .24, .42, 6.28, 7.22, "plankhout", "#5a3a22", .03); h.sign = (0., .20, 6.75, .72)
    h.clock(0, .36, 9.35, 0, .72)
    schoorsteen(p, 6.2, 6.5, 6.5, 10.4, "#b8b0a2", .9, "steen")
    kap(h, "sneeuw", -12, 12, "#6b3a1e", n=5)
    for k, x in enumerate((-10.3, -10.0, -9.75, 10.1, 10.4)):       # skis, a sledge, wood for the stove, a big bell
        c = ("#e2342c", "#2f8fe0", "#ffd23f", "#42a84f", "#ff7a3a")[k]
        p.sweep([(x, -.10, .02), (x, .22, 1.95), (x, .14, 2.12)], [(-.05, -.012), (.05, -.012), (.05, .012), (-.05, .012)], "gloss", c, True, up=(1, 0, 0))
    for k in range(40):
        i, j = k % 8, k // 8; p.cyl((11.35, 2.0 + i * .26 + (j % 2) * .13, .14 + j * .23), (12.2, 2.0 + i * .26 + (j % 2) * .13, .14 + j * .23), .125, "biels", "#8a6342", 9); p.cyl((12.2, 2.0 + i * .26 + (j % 2) * .13, .14 + j * .23), (12.205, 2.0 + i * .26 + (j % 2) * .13, .14 + j * .23), .118, "hout", "#e6bd84", 9)
    for s in (-1, 1):
        lantaarn(h, s * 2.0, .40, 2.8, -1); lantaarn(h, s * 5.0, .40, 2.8, -1)
    for x in (-13.0, 13.2):                                        # snowy fir trees
        dennen(p, x, 3.0, 5.4, r, True); dennen(p, x * .99, 6.6, 4.2, r, True)
    h.half, h.depth = 11.3, 10.6


def dennen(p, x, y, hh, rng, snow=False, col="#2f6a3a"):
    p.cyl((x, y, 0), (x, y, hh * .5), .13, "biels", "#6b4a2f", 9)
    n = 6
    for k in range(n):
        z = hh * (.16 + .13 * k); r = hh * .27 * (1 - k / (n + .6))
        a = np.arange(25) / 24 * 2 * PI
        zig = 1 + .13 * np.cos(a * 12)
        P = np.array([[(x + r * q * zz * math.cos(t), y + r * q * zz * math.sin(t), z + h_) for t, zz in zip(a, zig if q > .5 else np.ones(25))] for q, h_ in ((1.0, 0), (.55, hh * .10), (.02, hh * .24))])
        p.sheet(P, "leaf", col, None, False, two=True)
        if snow:
            p.sheet(P * [1, 1, 1] + np.array([0, 0, .03]) + (np.array([x, y, 0]) - P) * np.array([.22, .22, 0]), "sneeuw", "#ffffff", None, False, two=True)


# ================================================================== 1 the container harbour
def haven(h):
    p, r = h.p, h.rng
    # two long containers below, two above, one across the top as a look-out over the platform
    for x0, x1, y, z, c, art in ((-13, -1.2, 2.0, 0, "#d8332a", art_star), (1.2, 13, 2.0, 0, "#1f7fc4", art_wave), (-13, -1.2, 4.6, 0, "#2f8f4f", None), (1.2, 13, 4.6, 0, "#e88a1e", None), (-10.5, 1.3, 2.6, 2.62, "#f0b81e", art_fish)):
        q = Part(); container(q, x0, x1, 0, c, art); p.put(q, [(0, y, z)])
    q = Part(); container(q, -6.1, 6.1, 0, "#7d4fc0", None); p.put(q, [(6.6, 3.0, 2.62)], yaw=PI / 2)
    # the end towards the rails is all glass
    gevel(p, rect(-1.22, 1.22, 2.62, 5.17), [(0, 2.95, 2.1, 1.95, "r")], (6.6, -3.15), 0, "lak", "#7d4fc0", frame="#ffffff", thick=.12)
    for x, y, a in ((-9.8, .75, 0), (-6.8, .75, 0), (-3.8, .75, 0), (4.0, .75, 0), (7.0, .75, 0), (10.0, .75, 0)):                                          # portholes and doors cut in the walls
        turned(p, [(.42, 0), (.55, .01), (.55, .07), (.44, .09), (.43, .03)], (x, y, 1.45), "y", "messing", WHITE, 30, s=-1); p.quad((x, y - .045, 1.45), (-1, 0, 0), (0, 0, 1), .62, .62, "kamer", (0, 0, 1, 1), rgb("#ffffff", abs(x) / 11)); turned(p, [(.43, .03), (.30, .035)], (x, y, 1.45), "y", "ijzer", INK_, 30, s=-1)
    p.box(-1.2, 1.2, 1.0, 5.6, 0, .06, "ijzer", "#6a7076", 0)
    gevel(p, rect(-1.25, 1.25, 0, 2.62), [(0, .02, 1.9, 2.4, "g")], (0, .95), 0, "lak", "#3c4650", frame=YEL); gevel(p, rect(-1.25, 1.25, 0, 2.62), [(0, .02, 1.9, 2.4, "g")], (0, 5.6), 180, "lak", "#3c4650", frame=YEL)
    bord(h, -4.6, 1.30, 3.92 + .0, 9.0, 1.05, "#12304f"); h.sign = (-4.6, 1.22, 3.92, .84)
    # stairs and rails to the roof terrace, deck chairs, parasol
    p.box(-10.5, 1.3, 1.4, 3.8, 5.18, 5.26, "plankhout", "#b5824c", .01)
    for y in (1.42, 3.78):
        p.pipe([(-10.4, y, 6.2), (1.2, y, 6.2)], .03, "lak", YEL, 8); p.pipe([(-10.4, y, 5.75), (1.2, y, 5.75)], .018, "lak", YEL, 6)
        for x in np.arange(-10.4, 1.3, 1.45):
            p.cyl((x, y, 5.2), (x, y, 6.2), .022, "lak", YEL, 7)
    for k in range(13):
        p.box(-12.9 + k * .30, -12.6 + k * .30, 3.4, 4.4, 2.62 + k * .20 - .04 if False else k * .40 + .1, k * .40 + .14, "ijzer", YEL, .01) if False else None
    # a harbour crane over it all: it carries the clock
    cx, cy = 3.2, 8.4
    for z in np.arange(0, 11.2, 1.4):
        for sx, sy in ((-1, -1), (-1, 1), (1, -1), (1, 1)):
            p.box(cx + sx * .8 - .07, cx + sx * .8 + .07, cy + sy * .8 - .07, cy + sy * .8 + .07, z, z + 1.4, "brugstaal", YEL, .01)
        for a, b in (((-1, -1), (1, -1)), ((1, -1), (1, 1)), ((1, 1), (-1, 1)), ((-1, 1), (-1, -1))):
            p.cyl((cx + a[0] * .8, cy + a[1] * .8, z), (cx + b[0] * .8, cy + b[1] * .8, z + 1.4), .04, "brugstaal", YEL, 7)
            p.cyl((cx + a[0] * .8, cy + a[1] * .8, z + 1.4), (cx + b[0] * .8, cy + b[1] * .8, z + 1.4), .04, "brugstaal", YEL, 7)
    p.box(cx - 1.2, cx + 1.2, cy - 1.2, cy + 1.2, 11.2, 13.2, "lak", RED, .06); gevel(p, rect(-1.2, 1.2, 11.2, 13.2), [(0, 11.7, 1.7, 1.1, "r")], (cx, cy - 1.21), 0, "lak", RED, thick=.05)
    for y in (-.5, .5):
        p.pipe([(cx - 5, cy + y, 13.5), (cx + 9.5, cy + y, 13.5)], .07, "brugstaal", YEL, 8)
    for x in np.arange(-5, 9.4, 1.2):
        p.cyl((cx + x, cy - .5, 13.5), (cx + x + 1.2, cy + .5, 13.5), .03, "brugstaal", YEL, 6); p.cyl((cx + x, cy, 14.4), (cx + x + .6, cy - .5, 13.5), .03, "brugstaal", YEL, 6); p.cyl((cx + x, cy, 14.4), (cx + x + .6, cy + .5, 13.5), .03, "brugstaal", YEL, 6)
    p.pipe([(cx - 5, cy, 14.4), (cx + 9.0, cy, 14.4)], .06, "brugstaal", YEL, 8); p.box(cx - 5.6, cx - 3.8, cy - .8, cy + .8, 12.7, 13.5, "beton", "#8a857c", .05)
    p.cyl((cx + 7.4, cy, 13.4), (cx + 7.4, cy, 10.2), .015, "ijzer", INK_, 5); p.pipe([(cx + 7.4, cy, 10.2), (cx + 7.4, cy, 9.9), (cx + 7.62, cy, 9.72), (cx + 7.4, cy, 9.55), (cx + 7.2, cy, 9.7)], .05, "ijzer", RED, 9)
    h.clock(cx, cy - .92, 8.6, 0, 1.15)
    kap(h, "vleugel", -12, 4.6, "#1f5f9a", "#f1ede2", 4)
    for x, y, c in ((-12.2, -.7, "#e2342c"), (-11.5, -1.1, "#42a84f"), (12.4, -.9, "#e2342c")):                                                            # buoys, bollards, an anchor, a gull
        turned(p, [(.05, 0), (.36, .05), (.42, .35), (.36, .62), (.10, .95), (.06, 1.35), (.10, 1.40), (.02, 1.5)], (x, y, 0), "z", "lak", c, 24); turned(p, [(.425, .30), (.425, .40)], (x, y, 0), "z", "lak", WHT, 24); h.solid.append((x, y, .5))
    p.pipe([(10.6, -.5, .15), (10.6, -.5, 1.9)], .07, "ijzer", "#30353a", 10); p.pipe([(10.6 + .85 * math.cos(t), -.5, .85 + .75 * math.sin(t)) for t in np.linspace(PI * 1.08, PI * 1.92, 13)], .08, "ijzer", "#30353a", 9); p.cyl((10.15, -.5, 1.65), (11.05, -.5, 1.65), .05, "ijzer", "#30353a", 8); p.pipe([(10.6 + .14 * math.cos(t), -.5, 2.04 + .14 * math.sin(t)) for t in np.linspace(0, 2 * PI, 13)[:-1]], .03, "ijzer", "#30353a", 7, loop=True)
    meeuw(p, (6.0, -3.0, 5.2), .3); meeuw(p, (-8.0, 1.42, 6.23), 2.2)
    for x in (-9.8, -3.8, 4.0, 10.0):
        lantaarn(h, x + 1.5, .76, 2.35, -1, YEL)
    h.half, h.depth = 13.1, 9.8


def meeuw(p, at, yaw):
    q = Part(); q.put(Part().ball((0, 0, 0), 1., "leaf", "#ffffff", 14, 9), [(0, 0, .22)], R=roty(-.25), scale=np.array([[.20, .09, .09]])); q.ball((.17, 0, .34), .06, "leaf", "#ffffff", 10, 7); q.cyl((.21, 0, .34), (.30, 0, .32), .016, "leaf", "#ffb01e", 6, .002)
    for s in (-1, 1):
        q.put(Part().ball((0, 0, 0), 1., "leaf", "#b9c2ca", 10, 6), [(-.05, s * .075, .25)], R=roty(-.15), scale=np.array([[.22, .025, .07]])); q.cyl((0, s * .03, .14), (0, s * .03, 0), .009, "leaf", "#ffb01e", 5); q.ball((.205, s * .042, .355), .010, "gloss", INK_, 6, 4)
    p.put(q, [at], yaw=yaw)


# ================================================================== 2 the city hall with its glass roof
def stadshal(h):
    p, g, r = h.p, h.g, h.rng
    brick, stone = "#b9624a", "#f1e6cf"
    wins = [(x, .9, 2.0, 4.4, "a") for x in (-12, -9, -6, 6, 9, 12)] + [(x, .02, 2.2, 5.2, "a") for x in (-2.6, 0, 2.6)]
    gevel(p, rect(-14, 14, 0, 7.6), wins, (0, .3), 0, "metselsteen", brick, thick=.5, frame="#2f4a45", sill=stone)
    gevel(p, rect(-14, 14, 0, 7.6), wins, (0, 10.8), 180, "metselsteen", brick, thick=.5, frame="#2f4a45", sill=stone)
    for x, a in ((14, 90), (-14, -90)):
        gevel(p, rect(-5.25, 5.25, 0, 7.6), [(-2.6, .9, 2.0, 4.4, "a"), (2.6, .9, 2.0, 4.4, "a")], (x, 5.55), a, "metselsteen", brick, thick=.5, frame="#2f4a45", sill=stone)
    for y, f in ((.3, -1), (10.8, 1)):
        for x in (-14, -10.5, -7.5, -4.2, 4.2, 7.5, 10.5, 14):
            p.box(x - .32, x + .32, min(y, y + f * .22), max(y, y + f * .22), 0, 7.6, "blok", stone, .02)
        for z0, z1, d in ((0, .7, .16), (5.75, 5.95, .14), (7.45, 7.75, .32), (7.75, 8.15, .20), (8.15, 8.3, .30)):
            p.box(-14.2, 14.2, min(y, y + f * d), max(y, y + f * d), z0, z1, "blok", stone, .015)
        for x, *_ in wins:                                        # keystones and rays over the arches
            for k in range(9):
                t0, t1 = PI * k / 9 + .02, PI * (k + 1) / 9 - .02; rr = 1.0 if abs(x) > 3 else 1.1; zc = (.9 + 4.4 if abs(x) > 3 else .02 + 5.2) - rr
                seg = [(x + (rr + a) * math.cos(t), zc + (rr + a) * math.sin(t)) for a, tt in ((0, (t0, t1)), (.42 if k == 4 else .30, (t1, t0))) for t in tt]
                plaat(p, seg, (), f * y + (.12 if k == 4 else .06), f, .2, "blok", stone if k % 2 == 0 else "#d9b79a")
    beam(p, -13.8, 13.8, [(.6, 8.2), (2.6, 10.0), (8.4, 10.0), (10.5, 8.2)], "leien", "#6f8a86"); p.box(-12.5, 12.5, 2.7, 8.3, 9.98, 10.12, "leien", "#7f9a96", .02)
    for x in (-10, -5.5, 5.5, 10):                                 # dormers
        gevel(p, np.array([(-.8, 8.2), (.8, 8.2), (.8, 9.4), (0, 10.0), (-.8, 9.4)]), [(0, 8.5, .8, .8, "o")], (x, .75), 0, "blok", stone, thick=1.6)
    # the tower with four clocks and a green cap
    T = 2.1
    for yaw, x, y in ((0, 0, 1.6), (180, 0, 1.6 + 2 * T), (90, T, 1.6 + T), (-90, -T, 1.6 + T)):
        gevel(p, rect(-T, T, 7.6, 17.0), [(-.9, 8.9, .8, 2.4, "a"), (.9, 8.9, .8, 2.4, "a")], (x, y), yaw, "metselsteen", brick, thick=.4, frame="#2f4a45", sill=stone)
        q = Part()
        for z0, z1, d in ((12.0, 12.3, .18), (16.7, 17.1, .30), (17.1, 17.3, .42)):
            q.box(-T - d, T + d, -d, .1, z0, z1, "blok", stone, .015)
        for e in (-1, 1):
            q.box(e * T - .28, e * T + .28, -.10, .2, 7.6, 16.8, "blok", stone, .015)
        turned(q, [(1.42, 0), (1.62, .03), (1.62, .14), (1.42, .18)], (0, -.02, 14.5), "y", "blok", stone, 40, s=-1); turnwall(p, q, x, y, yaw)
    for yaw, x, y in ((0, 0, 1.5), (90, T + .1, 1.6 + T), (-90, -T - .1, 1.6 + T), (180, 0, 1.7 + 2 * T)):
        h.clock(x, y, 14.5, yaw, 1.5)
    turned(p, [(3.4, 17.2), (2.9, 18.2), (2.1, 19.2), (1.7, 20.2), (1.65, 20.3)], (0, 1.6 + T, 0), "z", "brugstaal", "#5fa08f", 4, hard=10) if False else None
    q = Part(); turned(q, [(3.25, 17.3), (2.7, 18.4), (1.9, 19.3), (1.5, 20.2), (1.45, 20.4)], (0, 0, 0), "z", "brugstaal", "#5fa08f", 4, hard=60); turned(q, [(1.25, 20.4), (1.25, 21.8)], (0, 0, 0), "z", "brugstaal", "#4f8f7f", 8); turned(q, [(1.6, 21.8), (1.2, 22.5), (.45, 23.4), (.12, 24.6), (.02, 25.6)], (0, 0, 0), "z", "brugstaal", "#5fa08f", 8, hard=60); p.put(q, [(0, 1.6 + T, 0)], yaw=PI / 4)
    p.ball((0, 1.6 + T, 25.5), .22, "messing", WHITE, 16, 10)
    p.box(-6.6, 6.6, -.10, .32, 6.05, 7.35, "lak", "#1f3f3a", .04); line(p, -6.5, 6.5, 6.15, 7.25, .10, -1, .04, .1); h.sign = (0, -.16, 6.7, 1.0)
    # the great roof of glass over the platform and the rails
    y0, y1, zs, rise = -17.2, -.9, 5.6, 7.4
    A = lambda t, d=0.: ((y0 + y1) / 2 + ((y1 - y0) / 2 + d) * math.cos(t), zs + (rise + d) * math.sin(t))
    X = np.arange(-36, 36.1, 6.0); G = "#2f6a62"
    for x in X:
        for d, w in ((0, .11), (-.75, .08)):
            p.sweep([(x, *A(t, d)) for t in np.linspace(.0, PI, 33)], [(-w, -w), (w, -w), (w, w), (-w, w)], "brugstaal", G, True, up=(1, 0, 0))
        t = np.linspace(.03, PI - .03, 25)
        for k in range(24):
            a, b = A(t[k], 0 if k % 2 else -.75), A(t[k + 1], -.75 if k % 2 else 0); p.cyl((x, *a), (x, *b), .035, "brugstaal", G, 6)
        for y in (y0, y1):
            turned(p, [(.42, 0), (.42, .25), (.28, .4), (.26, 1.2), (.18, 1.35), (.16, zs - .9), (.24, zs - .75), (.34, zs - .4), (.30, zs), (.01, zs)], (x, y, 0 if y > -2 else -.5), "z", "ijzer", G, 20); h.solid.append((float(x), float(y), .4))
        if abs(x) < 35:
            p.cyl((x, *A(PI / 2, -.75)), (x, A(PI / 2)[0], zs + rise - 2.6), .03, "messing", WHITE, 7); q = (x, A(PI / 2)[0], zs + rise - 3.2); turned(p, [(.58, 0), (.62, .02), (.55, .20), (.30, .52), (.08, .62), (.07, .60), (.28, .50), (.53, .18), (.57, .0)], q, "z", "lak", "#1f3f3a", 24); p.ball((q[0], q[1], q[2] + .10), .30, "schijn", rgb("#ffe3b0"), 16, 10)
    for t in np.linspace(.12, PI - .12, 13):                       # purlins and glass
        a = A(t, .06); p.box(X[0] - .5, X[-1] + .5, a[0] - .05, a[0] + .05, a[1] - .05, a[1] + .05, "brugstaal", G, 0)
    for x in np.arange(X[0], X[-1] + .1, 1.5):
        p.sweep([(x, *A(t, .10)) for t in np.linspace(.12, PI - .12, 33)], [(-.025, -.03), (.025, -.03), (.025, .03), (-.025, .03)], "brugstaal", "#dfe9e4", True, up=(1, 0, 0))
    v = np.linspace(.12, PI - .12, 33)
    g.sheet(np.array([[(x, *A(t, .10)) for t in v] for x in np.linspace(X[0], X[-1], 13)]), "glas", rgb("#d5ebe6"), None, True, flip=True)
    for e, x in ((-1, X[0]), (1, X[-1])):                          # a fan of glass in both ends, above the trains
        for t in np.linspace(.42, PI - .42, 15):
            a = A(t, -.8); c = ((y0 + y1) / 2, zs + 1.4); k = .80; p.cyl((x, *a), (x, c[0] + (a[0] - c[0]) * k * .86, c[1] + (a[1] - c[1]) * k), .03, "brugstaal", G, 6)
    h.half, h.depth = 14.3, 11.0


# ================================================================== 3 the village halt
def dorp(h):
    p, r = h.p, h.rng
    box_house(h, -8.5, 8.5, .8, 7.4, 3.0, front=[(-6.9, .95, 1.1, 1.4, "r"), (-4.0, .95, 1.1, 1.4, "r"), (-1.6, .02, 1.1, 2.3, "d"), (1.3, .95, 1.1, 1.4, "r"), (4.0, .95, 1.1, 1.4, "r"), (6.9, .95, 1.1, 1.4, "r")],
              back=[(-6, .95, 1.1, 1.4, "r"), (-3, .95, 1.1, 1.4, "r"), (0, .02, 1.2, 2.3, "d"), (3, .95, 1.1, 1.4, "r"), (6, .95, 1.1, 1.4, "r")], left=[(4.1, .95, 1.1, 1.4, "r"), (4.1, 3.5, .9, 1.1, "r")], right=[(4.1, .95, 1.1, 1.4, "r"), (4.1, 3.5, .9, 1.1, "r")], col="#fff6e4", gable=3.3, shut=GRN)
    p.box(-8.62, 8.62, .68, 7.52, 0, .55, "metselsteen", "#a8563c", .01)
    dak(p, -8.5, 8.5, .8, 7.4, 3.0, 3.3, "pannen", "#c2492f", .6, bend=.12)
    # a dormer over the door with the clock in it
    gevel(p, np.array([(-1.9, 2.9), (1.9, 2.9), (1.9, 4.7), (0, 6.2), (-1.9, 4.7)]), [], (0, .55), 0, "pleister", "#fff6e4", thick=.3); h.clock(0, .50, 4.55, 0, .85)
    q = Part(); dak(q, -.4, 3.4, -1.9, 1.9, 4.7, 1.5, "pannen", "#c2492f", .3, .14, .2, ridge=True); p.put(q, [(0, .55, 0)], R=np.array([[0, 1.0, 0], [1.0, 0, 0], [0, 0, 1.0]]))
    schoorsteen(p, -5.6, 4.6, 4.8, 7.6); schoorsteen(p, 5.8, 3.6, 4.8, 7.4)
    for x in (-6.9, -4.0, 1.3, 4.0, 6.9):
        bloembak(p, x - .7, x + .7, .78, .62, r)
    # roses climb round the door and along the wall
    for _ in range(520):
        t = r.random(); x = r.choice([-1, 1]) * (.75 + abs(r.normal()) * .22) - 1.6; z = r.uniform(.2, 2.6)
        if r.random() < .45:
            a = r.uniform(0, PI); x, z = -1.6 + 1.0 * math.cos(a), 2.35 + .75 * math.sin(a) + r.normal() * .08
        q = np.array([x + r.normal() * .06, .72 - r.uniform(0, .12), min(z, 2.82)]); leafs(p, q, unit(np.array([r.normal() * .5, -1, r.normal() * .5])), r.uniform(.10, .17), ("#3f8a3a", "#5aa648", "#2f7434")[r.integers(3)], r)
        if t < .24:
            bloem(p, q - [0, .06, 0], ("#ff4f7a", "#ff8fb0", "#ffffff")[r.integers(3)], .055)
    p.box(-4.4, 4.4, .30, .52, 6.05 - 3.0, 6.10 - 3.0, "lak", GRN, 0) if False else None
    bord(h, 5.0, .62, 3.55 - .95 + .0, 5.6, .72, "#1f6a3f") if False else None
    for x in (-11.8, 11.8):                                        # gardens with a white fence, apple trees
        for k in range(9):
            y = .4 + k * .85; p.box(x + (2.0 if x > 0 else -2.0) - .03, x + (2.0 if x > 0 else -2.0) + .03, y - .3, y + .3, .45, .55, "plankhout", WHT, 0)
        for a in np.arange(-2.0, 2.05, .22):
            q = Part().plate(np.array([(-.07, 0), (.07, 0), (.07, .82), (0, .95), (-.07, .82)]), (), 0, .03, "plankhout", WHT); p.put(q, [(x + a, .2, 0)], R=side(-1))
        for z in (.30, .66):
            p.box(x - 2.05, x + 2.05, .23, .28, z - .04, z + .04, "plankhout", WHT, .005)
        boom(p, x, 4.6, r, True); h.solid.append((x, 4.6, .4))
        for _ in range(60):
            q = np.array([x + r.uniform(-1.8, 1.8), r.uniform(.5, 1.5), .02]); hh = r.uniform(.25, .7); p.cyl(q, q + [0, 0, hh], .010, "leaf", "#4aa64a", 4); bloem(p, q + [0, 0, hh], ("#ff5d8f", "#ffd23f", "#ffffff", "#a36bff", "#ff7a3a", "#5f9cff")[r.integers(6)], .06)
    for i, x in enumerate((9.3, 9.8, 9.55)):                       # milk churns
        y = -.6 - .35 * (i == 2) + .3
        turned(p, [(.17, 0), (.19, .05), (.19, .48), (.11, .62), (.10, .72), (.14, .74), (.14, .80), (.03, .84)], (x, y, 0), "z", "chroom", "#d5d9dc", 22)
    kap(h, "hout", -8, 8, "#fbf6ea", "#c2492f", 4)
    p.box(-4.6, 4.6, -8.38, -8.30, 3.30, 3.98, "lak", "#1f6a3f", .02); line(p, -4.55, 4.55, 3.36, 3.92, 8.38, -1, .03, .08); h.sign = (0, -8.42, 3.64, .52)
    p.pipe([(8.0, 4.1, 6.4), (8.0, 4.1, 7.6)], .02, "ijzer", INK_, 6); haan(p, (8.0, 4.1, 7.6))
    for x in (-2.6, -.6):
        lantaarn(h, x, .78, 2.5, -1)
    lantaarn(h, 5.4, .78, 2.5, -1); h.half, h.depth = 8.8, 7.7


def haan(p, at):
    q = Part(); o = np.array([(-.42, .10), (-.30, .02), (.05, -.02), (.22, .10), (.26, .34), (.40, .36), (.28, .44), (.22, .54), (.12, .46), (.08, .28), (-.12, .24), (-.22, .50), (-.44, .52), (-.36, .34), (-.50, .30)])
    q.plate(o, (), .02, .04, "messing", WHITE); p.put(q, [at], R=side(-1)); p.cyl((at[0] - .55, at[1], at[2] - .12), (at[0] + .5, at[1], at[2] - .12), .012, "messing", WHITE, 5)


def boom(p, x, y, rng, apples=False, hh=4.6, col=("#3f8a3a", "#55a044", "#2f7434")):
    p.pipe([(x, y, 0), (x + .05, y, hh * .28), (x - .04, y, hh * .5)], .14, "biels", "#7a5a40", 10)
    c = np.array([x, y, hh * .66])
    for _ in range(620):
        d = unit(rng.normal(size=3)); q = c + d * rng.uniform(.75, 1.0) * np.array([1.5, 1.5, 1.25]) * (hh / 4.6) * (.86 + .22 * math.sin(d[0] * 5 + d[2] * 4 + d[1] * 3)); leafs(p, q, d, rng.uniform(.26, .40), col[rng.integers(3)], rng)
    if apples:
        for _ in range(26):
            d = unit(rng.normal(size=3)); p.ball(c + d * np.array([1.5, 1.5, 1.25]) * .97, .075, "gloss", "#e2342c", 9, 6)


# ================================================================== 4 the rocket base
def raket(h):
    p, r = h.p, h.rng
    W_, ICE = "#f3f6f8", "#9fe0ff"
    # a low ring of white shells with three domes behind it
    for x, y, R in ((-8.2, 5.4, 4.6), (8.2, 5.4, 4.6)):
        turned(p, [(R, 0), (R, 1.0), (R * 1.03, 1.05), (R * 1.03, 1.25), (R * .995, 1.3)] + [(R * .995 * math.cos(t), 1.3 + R * .86 * math.sin(t)) for t in np.linspace(.05, PI / 2 - .01, 14)], (x, y, 0), "z", "lak", W_, 56, hard=30)
        turned(p, [(R * 1.036, 1.10), (R * 1.036, 1.20)], (x, y, 0), "z", "schijn", "#4fc3ff", 56)
        for k in range(12):                                       # ribs, round windows
            a = k / 12 * 2 * PI
            p.pipe([(x + R * 1.0 * math.cos(t) * math.cos(a), y + R * 1.0 * math.cos(t) * math.sin(a), 1.3 + R * .865 * math.sin(t)) for t in np.linspace(.05, 1.45, 11)], .05, "lak", "#c5d0d8", 7)
            b = a + PI / 12; n = np.array([math.cos(b) * math.cos(.42), math.sin(b) * math.cos(.42), math.sin(.42)]); c = np.array([x, y, 1.3]) + n * [R, R, R * .87]
            q = Part(); turned(q, [(.40, .0), (.50, .01), (.50, .08), (.41, .10), (.41, .03)], (0, 0, 0), "z", "messing", WHITE, 26); turned(q, [(.42, .03), (.01, .05)], (0, 0, 0), "z", "glowpaint", rgb("#8fd8ff", .25), 26); p.put(q, [c], R=along((0, 0, 0), n))
    gevel(p, rect(-4.2, 4.2, 0, 4.6), [(-2.4, .02, 1.8, 3.2, "g"), (0, .02, 1.8, 3.2, "g"), (2.4, .02, 1.8, 3.2, "g")], (0, .6), 0, "lak", W_, frame="#2b6cb0"); gevel(p, rect(-4.2, 4.2, 0, 4.6), [(-2.4, .02, 1.8, 3.2, "g"), (0, .02, 1.8, 3.2, "g"), (2.4, .02, 1.8, 3.2, "g")], (0, 10.2), 180, "lak", W_, frame="#2b6cb0")
    p.box(-4.2, 4.2, .7, 10.1, 4.5, 4.75, "lak", W_, .05); p.box(-4.5, 4.5, .3, .62, 4.3, 5.9, "lak", "#12304f", .06); p.box(-4.45, 4.45, .27, .31, 4.36, 4.42, "schijn", "#4fc3ff", 0); p.box(-4.45, 4.45, .27, .31, 5.78, 5.84, "schijn", "#4fc3ff", 0); h.sign = (0, .22, 5.1, .80)
    # a rocket is the clock tower, on three fins, with steps of light
    x, y = 0, 5.6
    turned(p, [(.9, 6.0), (1.35, 6.5), (1.62, 8.0), (1.65, 11.0), (1.45, 13.4), (1.05, 15.4), (.50, 17.0), (.10, 17.9), (.01, 18.0)], (x, y, 0), "z", "gloss", W_, 44, hard=60); turned(p, [(1.466, 13.4), (1.066, 15.4), (.515, 17.0), (.115, 17.9), (.012, 18.02)], (x, y, 0), "z", "gloss", RED, 44, hard=60)
    turned(p, [(1.63, 7.9), (1.66, 7.95), (1.66, 8.35), (1.63, 8.4)], (x, y, 0), "z", "gloss", RED, 44); turned(p, [(.62, 5.3), (.88, 4.8), (1.05, 4.74), (.85, 5.5), (.7, 6.1)], (x, y, 0), "z", "chroom", WHITE, 30)
    for k in range(3):
        a = PI / 2 + k * 2 * PI / 3 + PI / 3; q = Part(); q.plate(chaikin(np.array([(1.2, 9.0), (1.2, 6.4), (2.5, 4.8), (2.9, 4.8), (2.85, 6.4)]), 1), (), .08, .16, "gloss", RED); p.put(q, [(x, y, 0)], R=rotz(a) @ np.array([[1.0, 0, 0], [0, 0, 1.0], [0, 1.0, 0]]))
    turned(p, [(1.05, 0), (1.32, .03), (1.32, .22), (1.05, .28), (1.05, 0)], (0, y - 1.52, 10.6), "y", "messing", WHITE, 40, s=-1); h.clock(0, y - 1.72, 10.6, 0, 1.1); h.clock(0, y + 1.72, 10.6, 180, 1.1); turned(p, [(1.05, 0), (1.32, .03), (1.32, .22), (1.05, .28), (1.05, 0)], (0, y + 1.52, 10.6), "y", "messing", WHITE, 40)
    q = Part(); turned(q, [(1.7, .75), (1.3, .38), (.7, .12), (.05, 0), (.05, -.05), (.7, .06), (1.3, .32), (1.72, .72)], (0, 0, 0), "z", "lak", W_, 36, hard=70); q.cyl((0, 0, 0), (0, 0, 1.1), .03, "chroom", WHITE, 8); q.ball((0, 0, 1.15), .10, "lamp", rgb("#ff5a3a"), 12, 8); p.put(q, [(-8.2, 5.4, 6.0)], R=rotz(.7) @ roty(.7)); p.cyl((-8.2, 5.4, 5.0), (-8.2, 5.4, 6.0), .16, "chroom", WHITE, 14)
    p.cyl((8.2, 5.4, 5.1), (8.2, 5.4, 8.6), .05, "chroom", WHITE, 10); p.ball((8.2, 5.4, 8.7), .14, "lamp", rgb("#ff3524"), 14, 9)
    for k in range(3):
        p.pipe([(8.2 + (.5 - .12 * k) * math.cos(t), 5.4 + (.5 - .12 * k) * math.sin(t), 6.4 + k * .7) for t in np.linspace(0, 2 * PI, 21)[:-1]], .025, "chroom", WHITE, 6, loop=True)
    kap(h, "vleugel", -12.4, 12.4, "#2b6cb0", W_, 5); p.box(-12.4, 12.4, -8.50, -8.45, 4.78, 4.84, "schijn", "#4fc3ff", 0)
    for x in (-4.0, 4.0):                                          # a small rocket each side to climb on, planets on sticks
        p.cyl((x * 2.95, -.9, 0), (x * 2.95, -.9, 1.9), .04, "chroom", WHITE, 8); p.ball((x * 2.95, -.9, 2.3), .45, "gloss", "#ff9a3a" if x < 0 else "#5f8cff", 24, 14)
        if x < 0:
            q = Part(); q.lathe([(.60, -.01), (.86, 0), (.60, .01)], "gloss", "#ffe0a0", 36); p.put(q, [(x * 2.95, -.9, 2.3)], R=rotx(.4))
        h.solid.append((x * 2.95, -.9, .3)); h.lights.append((x, -.4, 3.4))
    h.half, h.depth = 12.9, 10.6


# ================================================================== 5 the southern lake
def zuidmeer(h):
    p, r = h.p, h.rng
    A, B = "#3f86b8", "#fbf8ef"
    box_house(h, -10, 10, .8, 8.6, 3.2, front=[(-8.2, .9, 1.2, 1.5, "r"), (-5.6, .9, 1.2, 1.5, "r"), (0, .02, 2.6, 2.7, "g"), (5.6, .9, 1.2, 1.5, "r"), (8.2, .9, 1.2, 1.5, "r")], back=[(x, .9, 1.2, 1.5, "r") for x in (-7.5, -4, 4, 7.5)] + [(0, .02, 1.6, 2.5, "g")], left=[(4.7, .9, 1.6, 1.6, "r")], right=[(4.7, .9, 1.6, 1.6, "r")], mat="plankhout", col=B, thick=.25, shut=A)
    for x in np.arange(-9.9, 10, .42):                              # broad blue and white boards
        for y, f in ((.8, -1), (8.6, 1)):
            for a, b in ((.0, .85), (2.62, 3.2)):
                if abs(x) > 1.5 or a > 1:
                    p.box(x, x + .21, min(y, y + f * .03), max(y, y + f * .03), a, b, "plankhout", A, .004)
    q = [(.2, 3.05), (1.6, 5.2), (4.7, 6.6), (7.8, 5.2), (9.2, 3.05)]  # a boat house roof with two slopes
    beam(p, -10.6, 10.6, [(a, b + .2) for a, b in q] + q[::-1], "leien", "#4f7f9a")
    for e in (-1, 1):
        gevel(p, np.array([(-3.9, 3.2), (3.9, 3.2), (3.1, 5.1), (0, 6.5), (-3.1, 5.1)]), [(0, 3.7, 1.3, 1.3, "o")], (e * 10, 4.7), 90 * e, "plankhout", A, thick=.2)
        hoop(p, e * 10.6, q, .10, .34, "plankhout", B, -.08)
    # the look-out: a small lighthouse with red bands
    x, y = 6.4, 4.7
    turned(p, [(1.45, 5.0), (1.2, 10.2)], (x, y, 0), "z", "lak", B, 36)
    for a, b in ((6.1, 7.2), (8.3, 9.4)):
        turned(p, [(1.45 - (a - 5) * .048 + .01, a), (1.45 - (b - 5) * .048 + .01, b)], (x, y, 0), "z", "lak", RED, 36)
    turned(p, [(1.2, 10.2), (1.65, 10.3), (1.65, 10.45), (.95, 10.45)], (x, y, 0), "z", "lak", INK_, 36); turned(p, [(.80, 10.45), (.80, 11.5)], (x, y, 0), "z", "lamp", rgb("#ffe9b0"), 24); turned(p, [(1.05, 11.5), (.98, 11.6), (.5, 12.1), (.08, 12.35), (.05, 12.9), (.01, 13.0)], (x, y, 0), "z", "lak", RED, 30, hard=50)
    p.pipe([(x + 1.6 * math.cos(t), y + 1.6 * math.sin(t), 11.2) for t in np.linspace(0, 2 * PI, 29)[:-1]], .025, "lak", INK_, 6, loop=True)
    for k in range(14):
        a = k / 14 * 2 * PI; p.cyl((x + 1.6 * math.cos(a), y + 1.6 * math.sin(a), 10.45), (x + 1.6 * math.cos(a), y + 1.6 * math.sin(a), 11.2), .016, "lak", INK_, 5)
    h.lights.append((x, y - 2.2, 11.0))
    gevel(p, np.array([(-1.6, 3.0), (1.6, 3.0), (1.6, 4.9), (0, 6.3), (-1.6, 4.9)]), [], (-3.4, .45), 0, "plankhout", B, thick=1.2); h.clock(-3.4, .40, 4.5, 0, .85)
    zz = [(-1.95, 4.65), (0, 6.35), (1.95, 4.65)]; q_ = Part(); beam(q_, -.35, 2.6, [(a, b + .16) for a, b in zz] + zz[::-1], "leien", "#4f7f9a"); p.put(q_, [(-3.4, .45, 0)], R=np.array([[0, 1.0, 0], [1.0, 0, 0], [0, 0, 1.0]]))
    kap(h, "zeil", -12, 12, A, n=6)
    bord(h, 2.9, .72, 3.0 + .75, 7.4, .95, "#12507a") if False else None
    p.box(-3.9, 3.9, .30, .56, 2.86, 3.72, "lak", "#12507a", .03) if False else None
    p.box(-1.4, 5.4, .22, .48, 3.05, 3.95, "lak", "#12507a", .03); line(p, -1.35, 5.35, 3.11, 3.89, -.22, -1, .03, .08); h.sign = (2.0, .15, 3.5, .62)
    roei(p, (-6.4, -.55, 1.55), 0, "#e2342c"); roei(p, (11.9, 4.5, .45), 90, "#ffd23f")
    for x in (-8.3, -4.5):
        p.pipe([(x, .75, 2.4), (x, -.55, 2.6), (x, -.55, 1.6)], .02, "stof", "#d9c39a", 5)
    for x in (9.0, 9.5):                                            # oars, a net with floats, reeds in pots
        p.cyl((x, .60, 0), (x, .72, 2.4), .025, "hout", TEAK, 8); q = Part().plate(chaikin(np.array([(-.10, 2.2), (.10, 2.2), (.13, 2.95), (-.13, 2.95)]), 2), (), 0, .03, "lak", RED); p.put(q, [(x, .73, 0)], R=side(-1))
    for x in (-11.4, -10.9, 10.9):
        turned(p, [(.02, 0), (.26, 0), (.32, .5), (.28, .5), (.24, .3), (.01, .3)], (x, -.8, 0), "z", "pannen", "#c9603f", 20); h.solid.append((x, -.8, .35))
        for k in range(26):
            a, d = r.uniform(0, 6.28), r.uniform(.02, .22); hh = r.uniform(1.1, 1.9); q = np.array([x + d * math.cos(a), -.8 + d * math.sin(a), .4]); e = q + [d * .8 * math.cos(a), d * .8 * math.sin(a), hh]; p.cyl(q, e, .012, "leaf", "#6aa04a", 4, .006)
            if k % 3 == 0:
                p.cyl(e, e + [0, 0, .20], .028, "stof", "#7a4a28", 7)
    for x in (-7, 1.9, -1.9, 7):
        lantaarn(h, x, .8, 2.75, -1)
    h.half, h.depth = 10.6, 9.0


def roei(p, at, yaw, col, L=3.6):
    """A rowing boat."""
    q = Part(); n = 15; t = np.linspace(-1, 1, n); w = .62 * (1 - np.abs(t) ** 2.6 * .92); k = .10 * t ** 2
    prof = lambda i: [(t[i] * L / 2, y * w[i], z + k[i]) for y, z in ((-1, .46), (-.92, .22), (-.6, .06), (0, 0), (.6, .06), (.92, .22), (1, .46))]
    q.sheet(np.array([prof(i) for i in range(n)]), "gloss", col, None, True, two=True)
    for s in (-1, 1):
        q.pipe([(t[i] * L / 2, s * w[i], .47 + k[i]) for i in range(n)], .028, "hout", TEAK, 7)
    for x in (-.9, 0, .9):
        ww = .60 * (1 - abs(x / (L / 2)) ** 2.6 * .92); q.box(x - .12, x + .12, -ww, ww, .30, .335, "hout", TEAK, .006)
    p.put(q, [at], yaw=math.radians(yaw))


# ================================================================== 6 by the cruise ship
def schip(h):
    p, r = h.p, h.rng
    WH, BLUE = "#fbfaf5", "#12304f"
    def deck(x0, x1, y0, y1, z0, z1, rr, col=WH):
        o = rrect(x0, x1, y0, y1, rr, 10); p.prism([tuple(v) for v in o], z0, z1, "lak", col)
        return o
    deck(-13, 13, .6, 10.2, 0, 3.4, 4.2); deck(-13.05, 13.05, .55, 10.25, .55, .95, 4.2, BLUE)
    deck(-10.4, 9.4, 1.8, 9.4, 3.4, 6.2, 3.4); deck(-6.4, 4.2, 3.0, 8.8, 6.2, 8.6, 2.6)
    for (x0, x1, y0, y1, z, rr) in ((-13, 13, .6, 10.2, 3.4, 4.2), (-10.4, 9.4, 1.8, 9.4, 6.2, 3.4)):                                                    # rails round the decks, teak on the floor
        o = rrect(x0 + .15, x1 - .15, y0 + .15, y1 - .15, rr, 9); p.plate(o, (), z + .015, 0, "plankhout", "#c08a52")
        p.pipe([(a, b, z + 1.0) for a, b in o], .035, "hout", TEAK, 7, loop=True)
        for zz in (.35, .67):
            p.pipe([(a, b, z + zz) for a, b in o], .012, "chroom", WHITE, 5, loop=True)
        s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.roll(o, -1, 0) - o, axis=1))]); oo = np.vstack([o, o[:1]])
        for d in np.arange(0, s[-1], 1.15):
            q = (np.interp(d, s, oo[:, 0]), np.interp(d, s, oo[:, 1])); p.cyl((*q, z), (*q, z + 1.0), .018, "lak", WH, 6)
    for x in np.arange(-8.4, 8.5, 1.4):                             # rows of portholes
        for y, z, rr in ((.6, 2.05, .34), (1.8, 4.8, .32)):
            if (abs(x) > 1.9 or z > 3) and (z < 3 or -7 < x < 6.2):
                turned(p, [(rr, 0), (rr + .10, .01), (rr + .10, .06), (rr + .02, .08), (rr + .02, .015)], (x, y, z), "y", "messing", WHITE, 26, s=-1); p.quad((x, y - .03, z), (-1, 0, 0), (0, 0, 1), rr * 1.42, rr * 1.42, "kamer", (0, 0, 1, 1), rgb("#ffffff", abs(math.sin(x * 3 + z)))); turned(p, [(rr + .02, .015), (rr * .70, .02)], (x, y, z), "y", "ijzer", BLUE, 26, s=-1)
    gevel(p, rect(-1.7, 1.7, 0, 3.0), [(-.75, .02, 1.3, 2.4, "g"), (.75, .02, 1.3, 2.4, "g")], (0, .48), 0, "lak", BLUE, frame="#ffffff", thick=.2)
    gevel(p, rect(-5.6, 3.4, 6.5, 8.2), [(x, 6.85, 1.2, 1.0, "r") for x in (-4.6, -3.2, -1.8, -.4, 1.0, 2.4)], (0, 2.72), 0, "lak", WH, frame=BLUE, thick=.1, sill=None)
    # the funnel wears the clock, a mast with flags
    q = Part(); o = np.array([(1.5 * math.cos(t), 1.0 * math.sin(t)) for t in np.linspace(0, 2 * PI, 33)[:-1]])
    for z0, z1, c, d in ((8.6, 10.0, "#e2342c", 0), (10.0, 10.35, WH, .25), (10.35, 11.6, "#e2342c", .32), (11.6, 12.3, INK_, .55)):
        P = np.array([[(a * (1 - .0 * z0) - (z - 8.6) * .18, b, z) for a, b in np.vstack([o, o[:1]])] for z in (z0, z1)]); q.sheet(P, "lak", c, None, True, flip=True)
    q.plate(o + [-(12.3 - 8.6) * .18, 0], (), 12.28, 0, "kool", "#111111"); p.put(q, [(-1.2, 5.9, 0)]); turned(p, [(.95, 0), (1.12, .02), (1.12, .16), (.95, .2), (.95, 0)], (-1.5, 4.92, 10.35), "y", "messing", WHITE, 36, s=-1); h.clock(-1.5, 4.78, 10.35, 0, 1.0)
    p.cyl((7.4, 5.6, 6.2), (7.4, 5.6, 13.0), .07, "lak", WH, 12); p.cyl((6.3, 5.6, 11.2), (8.5, 5.6, 11.2), .035, "lak", WH, 8)
    for a, b in (((7.4, 5.6, 12.9), (13.0, 3.0, 3.6)), ((7.4, 5.6, 12.9), (-1.6, 5.9, 12.3))):
        a, b = np.array(a), np.array(b); p.cyl(a, b, .012, "stof", "#d9c39a", 4)
        for k in range(1, 15):
            q = a + (b - a) * k / 15; d = unit(b - a) * .16; c = ("#e2342c", "#ffd23f", "#2f8fe0", "#ffffff", "#42a84f")[k % 5]; p.add("stof", [q - d, q + d, q - [0, 0, .42]], [(0, 1, 2), (0, 2, 1)], None, None, c)
    for x in (-11.2, -5.0, 5.0, 11.2):                               # lifebuoys
        reddingsboei(p, (x if abs(x) < 9 else x * .86, .52, 1.35), .36) if abs(x) < 9 else None
    p.box(-6.2, 6.2, 1.52, 1.82, 3.62, 4.18, "lak", BLUE, .02) if False else None
    p.box(-7.0, 7.0, .36, .56, 2.62, 3.36, "lak", BLUE, .05); line(p, -6.9, 6.9, 2.68, 3.30, -.36, -1, .03, .08); h.sign = (0, .30, 3.0, .56)
    kap(h, "vleugel", -12.4, 12.4, BLUE, WH, 5)
    for x in (-3.0, 3.0, -8, 8):
        lantaarn(h, x, .52, 2.35, -1, "#c9a227")
    for x in (-10.4, 10.4):                                          # bollards with a thick rope between them
        turned(p, [(.24, 0), (.18, .1), (.17, .55), (.27, .62), (.27, .74), (.05, .80)], (x, -1.0, 0), "z", "ijzer", BLUE, 22); h.solid.append((x, -1.0, .3))
    h.half, h.depth = 13.0, 10.3


def reddingsboei(p, at, r=.4):
    q = Part(); a = np.linspace(0, 2 * PI, 41)[:-1]
    for k in range(8):
        t = np.linspace(k / 8 * 2 * PI, (k + 1) / 8 * 2 * PI, 6); q.pipe([(r * math.cos(u), 0, r * math.sin(u)) for u in t], r * .22, "lak", RED if k % 2 else "#ffffff", 10)
    p.put(q, [at])


# ================================================================== 7 by his own house
def thuis(h):
    p, r = h.p, h.rng
    LM, TK = "#f4efe4", "#a8713f"
    box_house(h, -12, -3.2, .8, 9.0, 4.0, front=[(-10.2, .5, 1.8, 2.6, "r"), (-7.6, .5, 1.8, 2.6, "r"), (-5.0, .5, 1.8, 2.6, "r")], back=[(-10, .5, 1.8, 2.6, "r"), (-6, .5, 1.8, 2.6, "r")], left=[(4.9, .5, 3.4, 2.6, "r")], mat="pleister", col=LM, frame=INK_)
    box_house(h, 3.2, 12, .8, 9.0, 4.0, front=[(5.0, .5, 1.8, 2.6, "r"), (7.6, .5, 1.8, 2.6, "r"), (10.2, .5, 1.8, 2.6, "r")], back=[(10, .5, 1.8, 2.6, "r"), (6, .5, 1.8, 2.6, "r")], right=[(4.9, .5, 3.4, 2.6, "r")], mat="pleister", col=LM, frame=INK_)
    box_house(h, -3.4, 3.4, .1, 9.6, 7.6, front=[(-1.15, .02, 2.0, 3.6, "g"), (1.15, .02, 2.0, 3.6, "g")], back=[(0, .02, 2.4, 3.2, "g"), (0, 4.2, 3.0, 2.0, "r")], left=[(3, 4.6, 1.4, 2.0, "r"), (7, 4.6, 1.4, 2.0, "r")], right=[(3, 4.6, 1.4, 2.0, "r"), (7, 4.6, 1.4, 2.0, "r")], mat="pleister", col="#ffffff", frame=INK_)
    for x0, x1, y0, y1, z in ((-12.5, -3.2, .2, 9.4, 4.0), (3.2, 12.5, .2, 9.4, 4.0), (-3.9, 3.9, -.7, 10.0, 7.6)):
        p.box(x0, x1, y0, y1, z, z + .30, "lak", "#ffffff", .03); p.box(x0 + .25, x1 - .25, y0 + .25, y1 - .25, z + .28, z + .32, "kool", "#7d8a72", 0); p.box(x0 + .1, x1 - .1, y0 + .1, y1 - .1, z - .06, z, "plankhout", TK, 0)
    for x in np.arange(-3.2, 3.25, .22):                             # teak slats round the brass board (the game writes his name on it)
        p.box(x - .07, x + .07, -.02, .12, 3.9, 7.5, "plankhout", TK, .008)
    p.box(-3.25, 3.25, -.16, -.04, 5.40, 6.70, "messing", WHITE, .03); h.sign = (0, -.24, 6.05, .8)
    h.clock(0, -.10, 4.62, 0, .55)
    # on the roof: a model railway goes round, a slide comes down to the garden, a big bear keeps watch
    o = rrect(-11.8, -3.9, .9, 8.7, 1.4, 9); p.pipe([(a, b, 4.42) for a, b in o], .03, "spoorstaal", "#7c5a44", 6, loop=True)
    o2 = rrect(-11.5, -4.2, 1.2, 8.4, 1.2, 9); p.pipe([(a, b, 4.42) for a, b in o2], .03, "spoorstaal", "#7c5a44", 6, loop=True)
    for a, b in zip(o[::2], o2[::2]):
        p.cyl((a[0], a[1], 4.37), (b[0], b[1], 4.37), .05, "biels", "#6f5038", 5)
    for k, c in enumerate(("#e2342c", "#2f8fe0", "#ffd23f", "#42a84f")):
        x = -9.4 + k * 1.15; p.box(x - .48, x + .48, .82, 1.28, 4.62, 5.02, "gloss", c, .05)
        for e in (-.28, .28):
            for y in (.80, 1.30):
                p.cyl((x + e, y - .03, 4.56), (x + e, y + .03, 4.56), .12, "gloss", INK_, 14)
        if k == 3:
            p.cyl((x + .30, 1.05, 5.0), (x + .30, 1.05, 5.35), .09, "messing", WHITE, 12); p.box(x - .48, x - .12, .85, 1.25, 5.0, 5.35, "gloss", "#e2342c", .03)
    from panorama import teddy
    q = Part(); teddy(q, 0, .3, 0, "#b5793f"); p.put(q, [(8.0, 3.4, 4.3)], scale=5.2)
    t = np.linspace(0, 1, 26)
    p.sweep([(12.2 + 1.3 * math.sin(q * PI * 1.0), 7.6 - 6.0 * q, 4.4 - 3.9 * q ** 1.12) for q in t], [(-.36, .22), (-.31, .22), (-.28, .04), (-.16, 0), (.16, 0), (.28, .04), (.31, .22), (.36, .22), (.33, -.03), (.16, -.06), (-.16, -.06), (-.33, -.03)][::-1], "gloss", "#ff9a1f", True, up=(0, 0, 1), hard=60)
    for x in (13.3,):
        p.cyl((x, 4.6, 0), (x, 4.6, 2.2), .05, "chroom", WHITE, 10)
    for x in (-13.0,):                                                # his own post box, an apple tree with a swing
        boom(p, x, 5.2, r, True, 5.2); h.solid.append((x, 5.2, .4))
        for e in (-.25, .25):
            p.cyl((x + 1.1 + e, 3.4, 3.2), (x + 1.1 + e, 3.4, .62), .014, "stof", "#d9c39a", 5)
        p.box(x + .75, x + 1.45, 3.2, 3.6, .58, .62, "plankhout", RED, .01)
    p.cyl((4.4, -.9, 0), (4.4, -.9, 1.0), .05, "plankhout", WHT, 8); p.box(4.15, 4.65, -1.2, -.6, 1.0, 1.35, "gloss", RED, .08); p.box(4.66, 4.70, -1.0, -.95, 1.2, 1.55, "gloss", YEL, .005); h.solid.append((4.4, -.9, .3))
    for x in (-11.4, -8.9, -6.3, 6.3, 8.9, 11.4):
        bloembak(p, x - .7, x + .7, .78, .10, r, -1, "#ffffff")
    kap(h, "vleugel", -11.5, 11.5, TK, "#ffffff", 5)
    for x in (-3.0, 3.0):
        lantaarn(h, x, .1, 3.3, -1); h.lights.append((x * 2.6, .1, 3.2))
    h.half, h.depth = 12.4, 9.9


# ================================================================== 8 the old town
def oudestad(h):
    p, r = h.p, h.rng
    stone = "#f1e6cf"
    houses = ((-13.4, -8.6, "#a8452f", 8.6, "trap"), (-8.6, -3.4, "#d9a25a", 7.6, "klok"), (3.4, 8.6, "#8f3a2c", 8.2, "trap"), (8.6, 13.4, "#c9785a", 7.4, "hals"))
    for x0, x1, col, z, kind in houses:
        c, w = (x0 + x1) / 2, (x1 - x0) / 2
        if kind == "trap":                                         # a stepped gable
            n = 5; o = [(-w, 0), (w, 0), (w, z)]
            for k in range(n):
                a = w * (1 - (k + 1) / (n + .6)); o += [(o[-1][0], z + k * .62 + .62 - .62 * (k == 0) * 0), (a, z + k * .62 + .62)]
            o += [(-a, b) for a, b in o[2:][::-1]]
        elif kind == "klok":
            o = [(-w, 0), (w, 0), (w, z)] + [(w * (1 - q) ** 1.1 * (1 - .18 * math.sin(q * PI * 2)) + .55 * q, z + 3.0 * q) for q in np.linspace(.05, 1, 9)]; o += [(-a, b) for a, b in o[2:][::-1]]
        else:
            o = [(-w, 0), (w, 0), (w, z), (w * .55, z + .25), (w * .45, z + 2.3), (0, z + 3.0), (-w * .45, z + 2.3), (-w * .55, z + .25), (-w, z)]
        o = np.array(o); ztop = o[:, 1].max()
        wins = [(e * w * .52, zz, 1.15, 1.7, "r") for e in (-1, 1) for zz in (3.9, 6.05) if zz + 1.7 < z + .2] + [(0, z + .15, .9, 1.2, "a")]
        arch = [(e * w * .48, .02, w * .78, 3.0, "a") for e in (-1, 1)]
        gevel(p, o, wins + arch, (c, .5), 0, "metselsteen", col, thick=.4, shut=None, frame="#ffffff", sill=stone)
        gevel(p, o, wins, (c, 10.4), 180, "metselsteen", col, thick=.4, frame="#ffffff", sill=stone)
        for y, f in ((.5, -1), (10.4, 1)):
            for zz in (3.45, z - .1):
                p.box(x0 + .02, x1 - .02, min(y, y + f * .12), max(y, y + f * .12), zz, zz + .18, "blok", stone, .015)
            if kind == "trap":
                for k in range(5):
                    a = w * (1 - (k + 1) / 5.6); b = w * (1 - k / 5.6)
                    for e in (-1, 1):
                        p.box(c + e * a, c + e * (b + .06), y - .12 if f < 0 else y - .3, y + .3 if f < 0 else y + .12, z + k * .62 + .62, z + k * .62 + .74, "blok", stone, .01)
                p.box(c - w * .12, c + w * .12, y - .1, y + .1, ztop, ztop + .7, "blok", stone, .02); p.ball((c, y, ztop + .8), .16, "messing", WHITE, 12, 8)
        q = Part(); dak(q, .7, 10.2, -w + .1, w - .1, z - .35, 2.9 if kind != "klok" else 2.6, "pannen", ("#b0432c", "#8a4a3a", "#a8513a", "#b5563c")[houses.index((x0, x1, col, z, kind))], .02, .14, 0., ridge=True); p.put(q, [(c, 0, 0)], R=np.array([[0, 1.0, 0], [1.0, 0, 0], [0, 0, 1.0]]))
        for e in (-1, 1):
            bloembak(p, c + e * w * .52 - .55, c + e * w * .52 + .55, .46, 3.62, r, -1, "#2f7d4a", ("#e2342c", "#ff5d8f", "#ffffff"))
    for x, a in ((13.4, 90), (-13.4, -90)):
        gevel(p, rect(-4.95, 4.95, 0, 7.4 if x > 0 else 8.6), [(-2.4, 1, 1.2, 1.8, "r"), (2.4, 1, 1.2, 1.8, "r"), (-2.4, 4.2, 1.2, 1.8, "r"), (2.4, 4.2, 1.2, 1.8, "r")], (x, 5.45), a, "metselsteen", "#a8452f" if x < 0 else "#c9785a", frame="#ffffff", sill=stone)
    # the gate tower in the middle: you walk through under the clock
    for yaw, x, y, open_ in ((0, 0, .1, True), (180, 0, 10.8, True)):
        gevel(p, rect(-3.4, 3.4, 0, 12.6), [(0, .02, 3.4, 5.2, "a"), (-1.7, 8.8, .8, 1.8, "a"), (1.7, 8.8, .8, 1.8, "a")], (x, y), yaw, "blok", "#eadcc0", thick=.6, frame="#5a3a22", glass="kamer")
    for x, a in ((3.4, 90), (-3.4, -90)):
        gevel(p, rect(-5.35, 5.35, 0, 12.6), [(-2, 9.8, .9, 1.6, "a"), (2, 9.8, .9, 1.6, "a")], (x, 5.45), a, "blok", "#eadcc0", thick=.5)
    for s in (-1, 1):
        for y in (.1, 10.8):
            p.box(s * 3.4 - .35, s * 3.4 + .35, y - .35, y + .35, 0, 12.6, "blok", stone, .03)
    p.box(-3.8, 3.8, -.3, 11.2, 12.5, 12.8, "blok", stone, .04)
    for x in np.arange(-3.5, 3.6, 1.0):                             # battlements
        for y in (-.1, 11.0):
            p.box(x - .30, x + .30, y - .2, y + .2, 12.8, 13.5, "blok", stone, .03)
    for y in np.arange(.9, 10.5, 1.0):
        for x in (-3.6, 3.6):
            p.box(x - .2, x + .2, y - .3, y + .3, 12.8, 13.5, "blok", stone, .03)
    q = Part(); turned(q, [(4.0, 12.8), (3.2, 14.2), (.9, 18.2), (.1, 20.0), (.02, 20.6)], (0, 0, 0), "z", "leien", "#5f7480", 4, hard=60); p.put(q, [(0, 5.45, 0)], yaw=PI / 4, scale=np.array([[.86, .86, 1.0]])); p.ball((0, 5.45, 20.6), .2, "messing", WHITE, 14, 9); haan(p, (0, 5.45, 21.0)); p.cyl((0, 5.45, 20.6), (0, 5.45, 21.2), .025, "messing", WHITE, 6)
    turned(p, [(1.32, 0), (1.55, .03), (1.55, .14), (1.32, .2)], (0, .08, 7.05), "y", "blok", stone, 40, s=-1); h.clock(0, .0, 7.05, 0, 1.4); turned(p, [(1.32, 0), (1.55, .03), (1.55, .14), (1.32, .2)], (0, 10.85, 7.05), "y", "blok", stone, 40); h.clock(0, 10.9, 7.05, 180, 1.4)
    p.box(-3.0, 3.0, -.16, .1, 11.25, 12.15, "lak", "#1f3f5a", .03); line(p, -2.95, 2.95, 11.31, 12.09, .16, -1, .03, .08); h.sign = (0, -.22, 11.7, .62)
    kap(h, "ijzer", -12, 12, "#23405a", n=5)
    for x in (-2.6, 2.6, -8.6, 8.6):
        lantaarn(h, x, .1 if abs(x) < 3 else .5, 3.3, -1, INK_, 1.25)
    h.half, h.depth = 13.6, 11.0


# ================================================================== 9 the western city
def westerstad(h):
    p, g, r = h.p, h.g, h.rng
    W_, C1 = "#f5f7f8", "#e2445f"
    # a hall of glass under a roof like a wave
    for y, f in ((.7, -1), (10.3, 1)):
        q = Part()
        zt = lambda x: 5.4 + 1.5 * math.sin((x + 14) / 28 * 2 * PI * .9 + .5)
        n = 14
        for k in range(n):
            a, b = -13.6 + 27.2 * k / n, -13.6 + 27.2 * (k + 1) / n; za = min(zt(a), zt(b)) - .1
            m = int(za // 1.35)
            for j in range(m):
                z0, z1 = .45 + j * (za - .5) / m, .45 + (j + 1) * (za - .5) / m
                if abs((a + b) / 2) < 2.5 and j < 2:
                    continue
                q.quad(((a + b) / 2, 0, (z0 + z1) / 2), (-1, 0, 0), (0, 0, 1), b - a - .08, z1 - z0 - .08, "kamer", (0, 0, 1, 1), rgb("#ffffff", (k * .37 + j * .61) % 1.))
                q.box(a, b, -.05, .03, z1 - .04, z1 + .04, "lak", W_, .005)
            q.box(a - .05, a + .05, -.12, .06, 0, zt(a), "lak", W_, .01)
        q.box(-13.6, 13.6, -.02, .2, 0, .45, "blok", "#d9dde0", .02)
        turnwall(p, q, 0, y, 0 if f < 0 else 180) if f < 0 else p.put(q, [(0, y, 0)], R=np.diag([1.0, -1.0, 1.0]))
    xs = np.linspace(-15.2, 15.2, 41); zt = lambda x: 5.4 + 1.5 * math.sin((x + 14) / 28 * 2 * PI * .9 + .5)
    top = np.array([[(x, y, zt(x) + .32) for y in (-1.4, 11.4)] for x in xs]); low = np.array([[(x, y, zt(x)) for y in (-1.4, 11.4)] for x in xs])
    p.sheet(top, "lak", W_, None, True, flip=False); p.sheet(low, "plankhout", "#c9935a", None, True, flip=True)
    for y, f in ((-1.4, False), (11.4, True)):
        p.sheet(np.array([[(x, y, zt(x)), (x, y, zt(x) + .32)] for x in xs]), "lak", C1, None, True, two=True)
    for x in (-15.2, 15.2):
        p.box(x - .02, x + .02, -1.4, 11.4, zt(x), zt(x) + .32, "lak", C1, 0)
    for x, a in ((13.6, 90), (-13.6, -90)):
        gevel(p, rect(-4.8, 4.8, 0, zt(x) - .02), [(-2.4, .5, 3.8, 3.6, "r"), (2.4, .5, 3.8, 3.6, "r")], (x, 5.5), a, "lak", W_, thick=.15, frame=W_)
    for x in (-9, -3, 3, 9):                                        # leaning white trees carry it
        for y in (-.9, 10.9):
            for e in (-1.6, 0, 1.6):
                p.cyl((x, y, 0), (x + e, y, zt(x + e) + .02), .09, "lak", W_, 12, .06)
        h.solid.append((x, -.9, .25))
    gevel(p, rect(-2.6, 2.6, 0, 3.2), [(-1.25, .02, 2.1, 2.9, "g"), (1.25, .02, 2.1, 2.9, "g")], (0, .55), 0, "lak", C1, frame="#ffffff", thick=.25)
    # a tower of coloured glass boxes with the clock
    for k, c in enumerate(("#e2445f", "#f2b414", "#2fa39a", "#2f74d0", "#7d4fc0")):
        z = 6.0 + k * 1.9; q = Part().box(-1.5, 1.5, -1.5, 1.5, z, z + 1.78, "gloss", c, .05); q.box(-1.52, 1.52, -1.2, 1.2, z + .25, z + 1.5, "glowpaint", rgb("#ffffff", .5), 0) if False else None; p.put(q, [(9.4, 5.6, 0)], yaw=(.12 if k % 2 else -.08))
    p.box(8.0, 10.8, 4.2, 7.0, 3.6, 6.05, "lak", W_, .04)
    q = Part().box(-1.55, 1.55, -1.55, 1.55, 15.5, 18.6, "lak", W_, .06); p.put(q, [(9.4, 5.6, 0)])
    for yaw, x, y in ((0, 9.4, 4.02), (180, 9.4, 7.18), (90, 10.98, 5.6), (-90, 7.82, 5.6)):
        h.clock(x, y, 17.05, yaw, 1.35)
    # a big board with trains that leave, benches of concrete, a tree in a round bed
    p.box(-10.9, -5.5, .30, .55, 2.0, 4.0, "lak", "#14181c", .05)
    for k in range(5):
        z = 3.62 - k * .34; c = ("#ffd23f", "#e2445f", "#2f8fe0", "#42c84f", "#ff9a3a")[k]; p.box(-10.6, -10.3, .28, .31, z, z + .2, "schijn", c, 0); p.box(-10.1, -10.1 + (2.2, 1.7, 2.6, 1.4, 2.0)[k], .28, .31, z + .05, z + .15, "schijn", "#ffffff", 0); p.box(-6.6, -5.9, .28, .31, z + .05, z + .15, "schijn", "#ffd23f", 0)
    p.box(-4.9, 4.9, -1.62, -1.44, 5.6, 6.7, "lak", C1, .04) if False else None
    p.box(-4.4, 4.4, .12, .30, 3.4, 4.45, "lak", C1, .04); h.sign = (0, .05, 3.94, .72)
    turned(p, [(1.0, 0), (1.05, .45), (.85, .47), (.85, .35), (.02, .35)], (-12.2, -.6 + .3, 0), "z", "beton", "#d9d4c8", 30) if False else None
    kap(h, "vleugel", -12.4, 12.4, C1, W_, 5)
    for x in (-10.5, -5, 5, 10.5):
        h.lights.append((x, -.6, 4.6))
    h.half, h.depth = 13.8, 10.6


# ================================================================== 10 the beach
def strand(h):
    p, r = h.p, h.rng
    cols = ("#ff8f8f", "#ffd27a", "#8fd9c9", "#8fc6f2", "#d9a6f0", "#ffb27a", "#a8e08f")
    for k in range(7):                                             # seven beach huts shoulder to shoulder on a deck
        x = -12.0 + k * 3.45; c = cols[k]; w = 1.55; z = 2.9 + .35 * (k % 2)
        o = np.array([(-w, .3), (w, .3), (w, z), (0, z + 1.5), (-w, z)])
        gevel(p, o, [(0, .32, 1.3, 2.2, "d")] if k not in (3,) else [(0, .32, 2.2, 2.3, "g")], (x, .8), 0, "plankhout", c, thick=.2, frame="#ffffff", shut=("#ffffff", "#3f86b8", "#e2445f", "#ffffff", "#2fa39a", "#3f86b8", "#e2342c")[k])
        gevel(p, o, [(0, 1.1, 1.0, 1.1, "r")], (x, 6.0), 180, "plankhout", c, thick=.2, frame="#ffffff")
        for q in np.arange(-w + .1, w, .40):                        # white stripes
            zz = z + 1.5 * (1 - abs(q + .1) / w); p.box(x + q, x + q + .20, .775, .80, .3, zz - .03, "plankhout", "#ffffff", 0) if abs(q + .1) > .78 or k == 9 else p.box(x + q, x + q + .20, .775, .80, 2.75, max(2.76, zz - .03), "plankhout", "#ffffff", 0)
        for e, xx in ((90, x + w), (-90, x - w)):
            gevel(p, rect(-2.6, 2.6, .3, z), [], (xx, 3.4), e, "plankhout", c, thick=.15)
        q = Part(); dak(q, .8, 6.0, -w, w, z, 1.5, "plankhout", "#ffffff" if k % 2 else "#f6e9cf", .16, .10, .25, trim="#ffffff", ridge=True); p.put(q, [(x, 0, 0)], R=np.array([[0, 1.0, 0], [1.0, 0, 0], [0, 0, 1.0]]))
        plaat(p, circle(x, z + .55, .26, 20), (), -.76, -1, .03, "lak", "#ffffff"); (fish(p, (x, -.78, z + .55), "#ff7a1f", 1) if False else None)
        lantaarn(h, x + 1.1, .78, 2.6, -1, "#ffffff", .8) if k % 2 == 0 else None
    p.box(-14.0, 12.5, -.4, 6.4, 0, .30, "plankhout", "#d9b27a", .02)
    # the tower of the life guard with the clock
    x, y = 12.4, 3.2
    for sx, sy in ((-1, -1), (-1, 1), (1, -1), (1, 1)):
        p.cyl((x + sx * 1.35, y + sy * 1.35, 0), (x + sx * 1.0, y + sy * 1.0, 4.2), .10, "plankhout", "#ffffff", 9)
    for s in (-1, 1):
        p.cyl((x - 1.3, y + s * 1.3, .3), (x + 1.05, y + s * 1.05, 3.9), .05, "plankhout", "#ffffff", 7); p.cyl((x + 1.3, y + s * 1.3, .3), (x - 1.05, y + s * 1.05, 3.9), .05, "plankhout", "#ffffff", 7)
    p.box(x - 1.7, x + 1.7, y - 1.7, y + 1.7, 4.15, 4.3, "plankhout", "#d9b27a", .02)
    q = h.p; hh = Halte.__new__(Halte); hh.p, hh.g = h.p, h.g
    box_house(hh, x - 1.2, x + 1.2, y - 1.2, y + 1.2, 6.5, front=[(x, 5.0, 1.6, 1.0, "r")], back=[(x, 5.0, 1.6, 1.0, "r")], left=[(y, 5.0, 1.6, 1.0, "r")], right=[(y, 5.0, 1.6, 1.0, "r")], mat="plankhout", col="#e2342c", z0=4.3, thick=.12)
    q = Part(); turned(q, [(2.45, 6.4), (.05, 7.8), (.01, 7.9)], (0, 0, 0), "z", "plankhout", "#ffffff", 4, hard=60); p.put(q, [(x, y, 0)], yaw=PI / 4); p.cyl((x, y, 7.8), (x, y, 10.2), .04, "lak", "#ffffff", 8); q = Part().sheet(np.array([[(u * 1.5, .10 * math.sin(u * 5), 9.2 + v * .9) for v in (0, 1)] for u in np.linspace(0, 1, 9)]), "stof", "#ffd23f", None, True, two=True); p.put(q, [(x, y, 0)])
    p.pipe([(x - 1.6, y - 1.65, 5.1), (x + 1.6, y - 1.65, 5.1)], .03, "plankhout", "#ffffff", 7); reddingsboei(p, (x + 1.1, y - 1.72, 4.75), .30)
    h.clock(8.70, .70, 5.05, 0, .62); plaat(p, circle(8.70, 5.05, .78, 30), (), -.74, -1, .9, "lak", "#ffffff")
    # surf boards in the sand, a giant ice cream, palms
    for k, x in enumerate((-13.3, -12.7, 10.2)):
        o = chaikin(np.array([(-.26, .0), (.26, 0), (.32, 1.1), (.16, 2.2), (0, 2.4), (-.16, 2.2), (-.32, 1.1)]), 2); q = Part().plate(o, (), 0, .06, "gloss", ("#2fa8ff", "#ff7fc0", "#ffc91f")[k]); q.plate(o * [.25, .98], (), .004, .066, "gloss", "#ffffff"); p.put(q, [(x, -.55 + .2 * k * 0, .1)], R=rotx(-.14) @ side(-1))
    ijsje(p, 1.75, -.9, .3, 11.0, ("#ff9ec2", "#fff3c4", "#8fd9c9")); h.solid.append((1.75, -.9, .5))
    for x, hh_ in ((-13.6, 5.6), (13.9, 4.8)):
        palm(p, x, 7.8, hh_, r); palm(p, x * .97, -1.0 if x < 0 else 7.0, hh_ * .8, r) if x > 0 else None; h.solid.append((x, 7.8, .35))
    # parasols are the canopy here
    for k, x in enumerate(np.linspace(-11, 11, 6)):
        y = -4.4 + 1.3 * (-1) ** k; p.cyl((x, y, P0), (x, y, 4.35), .055, "lak", "#ffffff", 10); turned(p, [(.4, 0), (.38, .14), (.08, .18)], (x, y, P0), "z", "beton", "#e9e2d2", 20); h.solid.append((float(x), float(y), .35))
        for i in range(12):
            a0, a1 = i / 12 * 2 * PI, (i + 1) / 12 * 2 * PI; c = cols[k % 7] if i % 2 else "#ffffff"
            P = np.array([[(x + q * math.cos(t), y + q * math.sin(t), z) for t in np.linspace(a0, a1, 3)] for q, z in ((2.35, 3.72), (2.35, 3.90), (1.5, 4.18), (.05, 4.42))]); p.sheet(P, "stof", c, None, False, two=True)
        p.ball((x, y, 4.45), .07, "messing", WHITE, 10, 7); h.lights.append((float(x), float(y), 3.5))
    p.box(-4.6, 4.6, -2.25, -2.10, 3.0, 3.95, "plankhout", "#2fa39a", .03) if False else None
    for s in (-1, 1):                                               # the name on a board between two poles, wound with a rope
        p.cyl((s * 4.4 - 3.0, -1.6, 0), (s * 4.4 - 3.0, -1.6, 4.9), .09, "plankhout", "#ffffff", 10); h.solid.append((s * 4.4 - 3.0, -1.6, .2))
    p.box(-7.5, 1.5, -1.72, -1.60, 3.85, 4.75, "plankhout", "#2fa39a", .03); h.sign = (-3.0, -1.78, 4.3, .66)
    h.half, h.depth = 13.9, 6.3


def palm(p, x, y, hh, rng):
    b = np.array([x, y, 0]); t = np.linspace(0, 1, 9); path = [b + [.5 * q ** 2 * (1 if x < 0 else -1), .2 * q ** 2, hh * q] for q in t]
    p.pipe(path, .13, "biels", "#a07c55", 10)
    for k in range(1, 9):
        q = path[k]; p.cyl(q - [0, 0, .05], q + [0, 0, .05], .165, "biels", "#8a6846", 10, .14)
    for k in range(15):
        frond(p, np.asarray(path[-1]), k * 2.399, rng.uniform(1.7, 2.3), rng.uniform(.3, 1.2), "#3f9a3c" if k % 3 else "#64b84a", 0, 9) if False else blad(p, np.asarray(path[-1]), k * 2.399, rng.uniform(1.7, 2.3), rng.uniform(.3, 1.1), "#3f9a3c" if k % 3 else "#64b84a")
    for k in range(4):
        a = k * 1.6; p.ball(path[-1] + np.array([.18 * math.cos(a), .18 * math.sin(a), -.14]), .12, "biels", "#7a5232", 10, 7)


def blad(p, at, a, L, up, col, n=9):
    t = np.linspace(0, 1, n); d = np.array([math.cos(a), math.sin(a), 0]); s = np.array([-d[1], d[0], 0])
    mid = at + d * (L * t)[:, None] + np.array([0, 0, 1.0]) * (up * np.sin(t * PI * .8) - .85 * t ** 2.2)[:, None]
    w = .26 * np.sin(PI * np.clip(t * .9 + .06, 0, 1)) ** .6; w = w * (1 - .35 * (np.arange(n) % 2))
    P = np.stack([mid - s * w[:, None] - [0, 0, .10], mid, mid + s * w[:, None] - [0, 0, .10]], 1); p.sheet(P, "leaf", col, None, True, two=True)


# ================================================================== 11 the mountain lake
def bergmeer(h):
    p, r = h.p, h.rng
    LOG, D = "#a8703f", "#7a4c2a"
    x0, x1, y0, y1, zt = -9.5, 9.5, .9, 8.3, 3.4
    n = 10; rr = zt / n / 2
    holes = ((-7.2, 1.0, 1.4, 1.5), (-3.8, 1.0, 1.4, 1.5), (0, 0, 1.5, 2.5), (3.8, 1.0, 1.4, 1.5), (7.2, 1.0, 1.4, 1.5))
    for k in range(n):                                             # a wall of logs that cross at the corners
        z = rr + k * 2 * rr
        for y in (y0, y1):
            cut = [x0 - .4] + [v for a, b, w, hh in holes if b - .02 < z < b + hh for v in (a - w / 2, a + w / 2)] + [x1 + .4]
            for a, b in zip(cut[::2], cut[1::2]):
                p.cyl((a, y, z), (b, y, z), rr * 1.06, "biels", LOG if k % 2 else "#b57c48", 12)
        for x in (x0, x1):
            p.cyl((x, y0 - .4, z + rr), (x, y1 + .4, z + rr), rr * 1.06, "biels", "#b57c48" if k % 2 else LOG, 12)
    for a, b, w, hh in holes:
        for y, yaw in ((y0 - .02, 0), (y1 + .02, 180)):
            gevel(p, rect(-w / 2 - .12, w / 2 + .12, max(0, b - .12), b + hh + .12), [(0, b + .01, w - .06, hh - .06, "r" if b else "d")], (a if yaw == 0 else a, y), yaw, "plankhout", "#fff1d2", thick=.2, shut=RED if b else GRN, frame="#ffffff", sill=None)
        if b:
            bloembak(p, a - .75, a + .75, y0 - .22, b - .32, r, -1, D)
    for x, a in ((x1 - .05, 90), (x0 + .05, -90)):
        gevel(p, np.array([(-4.2, zt), (4.2, zt), (0, zt + 3.1)]), [(0, zt + .7, 1.2, 1.2, "o")], (x, 4.6), a, "plankhout", LOG, thick=.2, frame="#fff1d2")
    top = [(.1, 3.15), (4.6, 6.75), (9.1, 3.15)]                    # a roof of grass and flowers
    beam(p, -10.4, 10.4, top + [(a, b - .16) for a, b in top[::-1]], "plankhout", D)
    beam(p, -10.35, 10.35, [(a, b + .30) for a, b in top] + [(a, b + .02) for a, b in top[::-1]], "gras", "#6fae4a")
    for x in (-10.4, 10.4):
        hoop(p, x, top, .14, .42, "plankhout", D, -.1)
    for _ in range(620):
        x, u = r.uniform(-10.2, 10.2), r.uniform(.02, .98); y = .1 + 9.0 * u; z = np.interp(y, [t[0] for t in top], [t[1] for t in top]) + .30
        if r.random() < .75:
            q = np.array([x, y, z]); e = q + [r.normal() * .06, r.normal() * .06, r.uniform(.12, .30)]; p.cyl(q, e, .014, "leaf", ("#6fae4a", "#8cc45a", "#4f8f3a")[r.integers(3)], 3, .002)
        else:
            bloem(p, (x, y, z + r.uniform(.08, .2)), ("#ffffff", "#ffd23f", "#ff8fb0", "#b48cff")[r.integers(4)], .05)
    q = Part(); schoorsteen(q, 0, 0, 0, 8.2, "#b8b0a2", 1.3, "steen"); p.put(q, [(9.9, 4.6, 0)]); h.solid.append((10.2, 4.6, .9))
    # the porch: a gable of logs over the door with the clock, a carved owl
    for x in (-2.0, 2.0):
        p.cyl((x, -.8, 0), (x, -.8, 3.5), .16, "biels", LOG, 12); h.solid.append((x, -.8, .25))
    zz = [(-2.7, 3.35), (0, 5.4), (2.7, 3.35)]; q = Part(); beam(q, -1.1, 2.4, [(a, b + .28) for a, b in zz] + [(a, b + .02) for a, b in zz[::-1]], "gras", "#6fae4a"); beam(q, -1.15, 2.45, zz + [(a, b - .14) for a, b in zz[::-1]], "plankhout", D); p.put(q, R=np.array([[0, 1.0, 0], [1.0, 0, 0], [0, 0, 1.0]]))
    gevel(p, np.array([(-2.4, 3.3), (2.4, 3.3), (0, 5.2)]), [], (0, -.72), 0, "plankhout", "#c08a52", thick=.15); h.clock(0, -.76, 4.05, 0, .60)
    p.box(-3.3, 3.3, -.98, -.80, 2.72, 3.40, "plankhout", D, .03); h.sign = (0, -1.03, 3.06, .50)
    q = Part(); roei(q, (0, 0, 0), 0, "#2f7d4a", 4.6); p.put(q, [(-5.6, .1, 4.15)], R=rotx(PI - .62))                                              # a canoe on the roof
    kap(h, "stro", -11, 11, LOG, "#6fae4a", 5)
    # a camp fire with logs to sit on, a wood pile, firs, an owl
    fx, fy = -12.6, 2.2
    for k in range(9):
        a = k / 9 * 2 * PI; p.ball((fx + .55 * math.cos(a), fy + .55 * math.sin(a), .08), .16, "steen", "#c9c2b4", 9, 6)
    for k in range(5):
        a = k / 5 * 2 * PI; p.cyl((fx + .42 * math.cos(a), fy + .42 * math.sin(a), .06), (fx, fy, .55), .06, "biels", "#6b4a2f", 8)
    for k in range(9):
        a = k * 2.4; d = .13 * (k % 3); hh = .85 - .09 * k; q = np.array([fx + d * math.cos(a), fy + d * math.sin(a), .12]); p.put(Part().lathe([(.10, 0), (.13, .12), (.09, .34), (.03, .60), (.005, .75)], "vuur", ("#ff8a1e", "#ffc33a", "#ff5a1e")[k % 3], 9), [q], scale=np.array([[1, 1, hh * 1.3]]))
    h.lights.append((fx, fy, .9)); h.solid.append((fx, fy, .7))
    for a in (-1.9, 1.3):
        p.cyl((fx + 1.4 * math.cos(a) - .7, fy + 1.4 * math.sin(a), .24), (fx + 1.4 * math.cos(a) + .7, fy + 1.4 * math.sin(a), .24), .22, "biels", "#8a6342", 12)
    for x, y, hh in ((13.0, 2.4, 5.8), (12.4, 6.8, 7.0), (-13.4, 6.6, 6.4), (-11.8, 9.4, 5.2)):
        dennen(p, x, y, hh, r); h.solid.append((x, y, .3))
    uil(p, (2.0, -.8, 3.5)) if False else uil(p, (-2.0, -1.08, 3.42))
    for x in (-5.5, 5.5, -1.3, 1.3):
        lantaarn(h, x, y0 - .15, 2.7, -1)
    h.half, h.depth = 10.0, 9.0


def uil(p, at):
    q = Part(); q.put(Part().ball((0, 0, 0), 1., "stof", "#8a5a34", 16, 11), [(0, 0, .17)], scale=np.array([[.12, .10, .18]])); q.put(Part().ball((0, 0, 0), 1., "stof", "#e9d3a8", 14, 9), [(0, -.04, .14)], scale=np.array([[.085, .075, .12]]))
    for s in (-1, 1):
        q.ball((s * .048, -.085, .25), .040, "gloss", "#ffffff", 12, 8); q.ball((s * .048, -.118, .25), .020, "gloss", INK_, 9, 6); q.cyl((s * .07, 0, .32), (s * .10, 0, .40), .028, "stof", "#8a5a34", 6, .002)
    q.cyl((0, -.10, .21), (0, -.15, .18), .016, "gloss", "#ffb01e", 6, .002); p.put(q, [at], scale=1.35)


# ================================================================== 12 the town of the gold miners
def erts(p, x0, x1, y0, y1, z, high, rng, n, gold=.35):
    """A heap of broken rock with gold in it."""
    for _ in range(n):
        u, v = rng.uniform(-1, 1), rng.uniform(-1, 1)
        top = z + high * max(.05, 1 - abs(u) ** 1.7) * max(.05, 1 - abs(v) ** 1.7)
        g = rng.random() < gold
        p.ball(((x0 + x1) / 2 + u * (x1 - x0) / 2, (y0 + y1) / 2 + v * (y1 - y0) / 2, top - rng.uniform(0, .10)), rng.uniform(.07, .13) if g else rng.uniform(.10, .20), "messing" if g else "steen", GOLD if g else ("#8a5a3e", "#a06a48", "#74503a")[rng.integers(3)], 7, 5)


def vat(p, x, y, z=0., r=.34, hh=.95, col="#9a6238"):
    """A barrel with its iron hoops."""
    turned(p, [(r * .80, 0), (r * .94, hh * .22), (r, hh * .5), (r * .94, hh * .78), (r * .80, hh), (r * .72, hh), (r * .72, hh - .05), (.01, hh - .05)], (x, y, z), "z", "plankhout", col, 18)
    for t in (.12, .34, .66, .88):
        rr = r * (1 - .20 * (2 * abs(t - .5)) ** 2) + .008
        turned(p, [(rr - .02, -.035), (rr, -.035), (rr, .035), (rr - .02, .035)], (x, y, z + hh * t), "z", "ijzer", "#3a3f45", 18)


def goudstad(h):
    p, r = h.p, h.rng
    OCH, RUST, DARK, CREAM, TIN = "#d99a3a", "#a8452a", "#5a3a22", "#fff0cf", "#8f9aa0"
    ok, door = [(x, 1.0, 1.25, 1.55, "r") for x in (-9.3, -6.6, 6.6, 9.3)], [(-2.2, .02, 1.35, 2.45, "d"), (2.2, .02, 1.35, 2.45, "d"), (0, .95, 1.7, 1.6, "r")]
    # the long low house of boards on a foot of stone, with a tin roof
    box_house(h, -11.2, 11.2, 1.0, 8.6, 3.35, front=ok + door, back=[(x, 1.0, 1.25, 1.55, "r") for x in (-8.5, -5.0, 5.0, 8.5)] + [(0, .02, 2.2, 2.7, "d")], left=[(3.2, 1.0, 1.2, 1.5, "r"), (6.4, 1.0, 1.2, 1.5, "r")],
              right=[(3.2, 1.0, 1.2, 1.5, "r"), (6.4, 1.0, 1.2, 1.5, "r")], mat="plankhout", col=OCH, gable=2.5, frame=CREAM, shut=RUST, thick=.24)
    p.box(-11.34, 11.34, .86, 8.74, 0, .42, "steen", "#a88a6a", .02)
    for x in np.arange(-11.0, 11.05, .55):                          # battens over the joints of the boards
        if min(abs(x - a[0]) - a[2] / 2 for a in ok + door) > .12:
            p.box(x - .035, x + .035, .955, 1.0, .42, 3.35, "plankhout", "#c4862e", 0)
        if min(abs(x - a) - b for a, b in ((-8.5, .63), (-5, .63), (5, .63), (8.5, .63), (0, 1.1))) > .12:
            p.box(x - .035, x + .035, 8.6, 8.645, .42, 3.35, "plankhout", "#c4862e", 0)
    dak(p, -11.2, 11.2, 1.0, 8.6, 3.35, 2.5, "lak", TIN, .5, trim=RUST)
    for x in np.arange(-11.3, 11.35, .62):                          # the seams of the tin
        if abs(x) > 5.0:
            for a, b in (((.52, 3.18), (4.8, 6.03)), ((9.08, 3.18), (4.8, 6.03))):
                p.sweep([(x, *a), (x, *b)], [(-.022, -.0), (.022, -.0), (.022, .055), (-.022, .055)], "lak", "#a3adb2", True, up=(0, 0, 1))
    # the false front: steps up to a round top with the sun of gold, the clock below it and the name over the doors
    o = [(-5.0, 3.2), (5.0, 3.2), (5.0, 5.7), (3.9, 5.7), (3.9, 6.7), (2.5, 6.7)] + [(2.5 * math.cos(t), 6.7 + 2.1 * math.sin(t)) for t in np.linspace(.08, PI - .08, 19)] + [(-2.5, 6.7), (-3.9, 6.7), (-3.9, 5.7), (-5.0, 5.7)]
    plaat(p, o, (), -.62, -1, .30, "plankhout", CREAM)
    for x in np.arange(-4.8, 4.85, .40):                            # its boards stand upright
        t = 5.7 if abs(x) > 3.9 else 6.7 if abs(x) > 2.45 else 6.7 + 2.1 * math.sqrt(max(0, 1 - (x / 2.5) ** 2))
        p.box(x - .012, x + .012, .60, .625, 3.2, t - .1, "plankhout", "#e3cf9f", 0)
    edge = [(5.0, 5.7), (3.9, 5.7), (3.9, 6.7), (2.5, 6.7)] + [(2.5 * math.cos(t), 6.7 + 2.1 * math.sin(t)) for t in np.linspace(.08, PI - .08, 19)] + [(-2.5, 6.7), (-3.9, 6.7), (-3.9, 5.7), (-5.0, 5.7)]
    for (a, b), (c, d) in zip(edge[:-1], edge[1:]):
        L_ = math.hypot(c - a, d - b) or 1; e = (.05 * (a - c) / L_, .05 * (b - d) / L_)
        p.sweep([(a + e[0], .78, b + e[1]), (c - e[0], .78, d - e[1])], [(-.26, -.07), (.26, -.07), (.26, .09), (-.26, .09)], "plankhout", RUST, True, up=(0, 0, 1) if abs(d - b) < abs(c - a) else (1, 0, 0))
    for x in (-4.45, 4.45, -3.2, 3.2):                              # balls on the steps
        turned(p, [(.16, 0), (.18, .06), (.08, .12), (.17, .30), (.12, .44), (.02, .50)], (x, .78, 5.78 if abs(x) > 4 else 6.78), "z", "messing", WHITE, 16)
    for x in (-4.6, 4.6):                                           # what holds it up behind
        p.sweep([(x, .95, 5.5), (x, 3.2, 4.9)], [(-.06, -.06), (.06, -.06), (.06, .06), (-.06, .06)], "plankhout", DARK, True, up=(1, 0, 0))
    q = Parts()["x"]; sun(q, 0, 1, 0, 0, .62); p.put(q, [(0, .60, 8.02)], R=np.diag([1.0, -1.0, 1.0]) if False else side(-1) @ np.array([[1.0, 0, 0], [0, 0, 1.0], [0, -1.0, 0]]))
    h.clock(0, .58, 6.55, 0, .82)
    p.box(-3.7, 3.7, .40, .62, 4.42, 5.36, "plankhout", RUST, .03); line(p, -3.62, 3.62, 4.50, 5.28, -.40, -1, .035, .08, GOLD); h.sign = (0., .36, 4.89, .80)
    # a veranda with turned posts and a railing, on a floor of planks
    for k, x in enumerate(np.arange(-11.1, 11.1, .30)):
        p.box(x + .01, x + .29, -.95, .86, .02, .14, "plankhout", ("#b98450", "#a87443", "#c28f5a")[k % 3], 0)
    beam(p, -11.5, 11.5, [(1.0, 3.42), (-1.25, 2.86), (-1.25, 2.78), (1.0, 3.34)], "lak", TIN); beam(p, -11.5, 11.5, [(1.0, 3.33), (-1.18, 2.77), (-1.18, 2.72), (1.0, 3.28)], "plankhout", "#e2b884")
    p.box(-11.5, 11.5, -1.30, -1.20, 2.70, 2.90, "plankhout", RUST, .01)
    posts = [-11.2, -8.4, -5.6, -3.6, 3.6, 5.6, 8.4, 11.2]
    for x in posts:
        turned(p, [(.11, 0), (.11, .34), (.075, .40), (.095, .75), (.065, .95), (.06, 1.7), (.09, 1.80), (.09, 1.90), (.11, 1.95), (.11, 2.58)], (x, -.92, .14), "z", "plankhout", CREAM, 14); h.solid.append((x, -.92, .16))
        for e in (-1, 1):
            p.sweep([(x, -.92, 2.12), (x + e * .22, -.92, 2.48), (x + e * .62, -.92, 2.68)], [(-.035, -.035), (.035, -.035), (.035, .035), (-.035, .035)], "plankhout", CREAM, True, up=(0, 1, 0))
    for a, b in ((-11.2, -8.4), (-8.4, -5.6), (5.6, 8.4), (8.4, 11.2)):
        for z in (.36, .98):
            p.box(a, b, -.95, -.89, z - .035, z + .035, "plankhout", CREAM, .01)
        for x in np.arange(a + .22, b - .1, .24):
            p.cyl((x, -.92, .36), (x, -.92, .98), .022, "plankhout", CREAM, 8)
    for x in (-9.3, 9.3):
        bank(p, x, .52, 0, .14, "#a8562c", INK_)
    for x in (-3.0, 3.0, -7.0, 7.0):
        lantaarn(h, x, .92, 2.55, -1, INK_, .9)
    # a horseshoe over the door, the scales of the gold buyer behind the window, a bell
    t = np.linspace(-.75 * PI + PI / 2, .75 * PI + PI / 2, 21); p.sweep([(.24 * math.cos(a), .84, 2.93 + .26 * math.sin(a)) for a in t], [(-.045, -.02), (.045, -.02), (.045, .02), (-.045, .02)], "messing", WHITE, True, up=(0, 1, 0))
    turned(p, [(.03, .30), (.09, .28), (.13, .10), (.19, 0), (.17, -.01), (.01, .02)], (4.6, -.60, 2.18), "z", "messing", WHITE, 20); p.pipe([(4.6, -.60, 2.48), (4.6, -.60, 2.80)], .02, "ijzer", INK_, 7)
    # the stone chimney
    schoorsteen(p, -8.6, 6.0, 4.3, 7.7, "#a8745a", .8, "steen")
    # ---- left: the ore bin on its legs with the head of a small mine above it: a great wheel, a rope, a bucket of gold ore; a track with a full cart
    X = -15.2
    for x in (X - 1.35, X + 1.35):
        for y in (3.2, 6.2):
            p.sweep([(x, y, 0), (X + (x - X) * .42, 4.7 + (y - 4.7) * .42, 7.6)], [(-.12, -.12), (.12, -.12), (.12, .12), (-.12, .12)], "plankhout", DARK, True, up=(0, 1, 0)); h.solid.append((x, y, .2))
    for z in (2.6, 5.0):
        w = 1.35 * (1 - .58 * z / 7.6) + .10; d = 1.5 * (1 - .58 * z / 7.6) + .10
        for y in (4.7 - d, 4.7 + d):
            p.box(X - w, X + w, y - .07, y + .07, z - .1, z + .1, "plankhout", "#7a5232", .01)
        for x in (X - w, X + w):
            p.box(x - .07, x + .07, 4.7 - d, 4.7 + d, z - .1, z + .1, "plankhout", "#7a5232", .01)
    for y, e in ((3.2, 1), (6.2, -1)):                              # crosses between the legs
        for a, b in ((1, -1), (-1, 1)):
            f = lambda z: 1 - .58 * z / 7.6
            p.cyl((X + a * 1.35 * f(2.6), 4.7 - e * 1.5 * f(2.6), 2.6), (X + b * 1.35 * f(5.0), 4.7 - e * 1.5 * f(5.0), 5.0), .045, "ijzer", "#3a3f45", 8)
    p.box(X - .85, X + .85, 3.9, 5.5, 7.5, 7.72, "plankhout", "#7a5232", .02)
    dak(p, X - .95, X + .95, 3.75, 5.65, 9.35, .85, "lak", RUST, .25, .10, .22, trim=CREAM)
    for x in (X - .8, X + .8):
        for y in (3.95, 5.45):
            p.box(x - .07, x + .07, y - .07, y + .07, 7.7, 9.4, "plankhout", DARK, .01)
    a = np.linspace(0, 2 * PI, 33)                                  # the wheel, red, in a frame of its own
    for rr, w, c in ((.70, .055, RUST), (.62, .03, "#d9c08a")):
        p.sweep([(X, 4.7 + rr * math.cos(t), 8.45 + rr * math.sin(t)) for t in a], [(-w, -w), (w, -w), (w, w), (-w, w)], "lak", c, True, up=(1, 0, 0))
    for k in range(8):
        t = k * PI / 4; p.cyl((X, 4.7, 8.45), (X, 4.7 + .68 * math.cos(t), 8.45 + .68 * math.sin(t)), .026, "lak", RUST, 8)
    p.cyl((X - .8, 4.7, 8.45), (X + .8, 4.7, 8.45), .05, "chroom", WHITE, 10)
    p.cyl((X, 5.42, 8.45), (X, 5.42, 3.9), .018, "ijzer", "#2a2d31", 6)
    turned(p, [(.02, 0), (.34, .0), (.42, .62), (.38, .62), (.32, .05)], (X, 5.42, 3.05), "z", "ijzer", "#59616a", 18); erts(p, X - .26, X + .26, 5.16, 5.68, 3.55, .22, r, 22, .6)
    p.pipe([(X - .40, 5.42, 3.65), (X - .30, 5.42, 3.95), (X, 5.42, 4.05), (X + .30, 5.42, 3.95), (X + .40, 5.42, 3.65)], .02, "ijzer", INK_, 7)
    for e in (-.32, .32):                                           # the little track and its cart
        p.box(X - 1.9, X + 3.0, 1.35 + e - .025, 1.35 + e + .025, .10, .18, "spoorstaal", "#b9bdc0", 0)
    for x in np.arange(X - 1.8, X + 3.0, .5):
        p.box(x - .07, x + .07, .85, 1.85, .02, .10, "biels", "#6a4a33", 0)
    cx = X + 1.0
    tub = np.array([(-.72, .95), (-.50, .42), (.50, .42), (.72, .95)])
    for y, s_ in ((.92, -1), (1.78, 1)):
        plaat(p, tub, (), s_ * abs(y), s_, .05, "plankhout", "#a8562c", None, cx) if False else p.put(Part().plate(tub[::1], (), 0, .05, "plankhout", "#a8562c"), [(cx, y, 0)], R=side(s_))
    for a_, b_ in (((-.72, .95), (-.50, .42)), ((.50, .42), (.72, .95))):
        p.sweep([(cx + a_[0], 1.35, a_[1]), (cx + b_[0], 1.35, b_[1])], [(-.43, -.03), (.43, -.03), (.43, .03), (-.43, .03)], "plankhout", "#a8562c", True, up=(1, 0, 0))
    p.box(cx - .52, cx + .52, .92, 1.78, .38, .44, "ijzer", "#3a3f45", 0)
    for e in (-.33, .33):
        for y in (1.02, 1.68):
            turned(p, [(.02, -.03), (.16, -.03), (.16, .03), (.02, .03)], (cx + e, y, .32), "y", "ijzer", "#59616a", 16)
    erts(p, cx - .62, cx + .62, .98, 1.72, .86, .34, r, 64, .55); h.solid.append((cx, 1.35, .75))
    # ---- right: the water tower for the steam engine, a tub of planks with hoops, a round tin roof and its spout
    Y = 4.0; X2 = 15.0
    for k in range(6):
        t = k * PI / 3 + .3; b = (X2 + 1.45 * math.cos(t), Y + 1.45 * math.sin(t)); c = (X2 + 1.15 * math.cos(t), Y + 1.15 * math.sin(t))
        p.sweep([(*b, 0), (*c, 4.3)], [(-.11, -.11), (.11, -.11), (.11, .11), (-.11, .11)], "plankhout", DARK, True, up=(0, 1, 0)); t2 = t + PI / 3
        p.cyl((*b, .5), (X2 + 1.18 * math.cos(t2), Y + 1.18 * math.sin(t2), 3.9), .035, "ijzer", "#3a3f45", 7)
        h.solid.append((*b, .2))
    turned(p, [(.02, 4.25), (1.72, 4.25), (1.72, 4.42), (1.58, 4.42), (1.62, 7.0), (.02, 7.0)], (X2, Y, 0), "z", "plankhout", "#a8713f", 30, 24.)
    for k in range(30):
        t = k * PI / 15; p.sweep([(X2 + 1.585 * math.cos(t), Y + 1.585 * math.sin(t), 4.44), (X2 + 1.625 * math.cos(t), Y + 1.625 * math.sin(t), 6.98)], [(-.012, -.012), (.012, -.012), (.012, .012), (-.012, .012)], "plankhout", "#7a5232", True, up=(0, 1, 0))
    for z in (4.75, 5.35, 5.95, 6.55):
        turned(p, [(1.58, -.04), (1.655, -.04), (1.655, .04), (1.58, .04)], (X2, Y, z), "z", "ijzer", "#3a3f45", 30)
    turned(p, [(.02, 6.94), (1.92, 6.94), (1.92, 7.02), (.10, 8.15), (.08, 8.45), (.02, 8.47)], (X2, Y, 0), "z", "lak", RUST, 30); p.ball((X2, Y, 8.52), .12, "messing", WHITE, 14, 9)
    p.pipe([(X2 - .9, Y - 1.3, 5.0), (X2 - 1.2, Y - 2.2, 4.9), (X2 - 1.35, Y - 3.4, 4.55), (X2 - 1.4, Y - 4.1, 4.0), (X2 - 1.4, Y - 4.25, 3.4)], .13, "ijzer", "#3a3f45", 14)
    # barrels, sacks, a crate with picks and shovels, cactuses in the garden of stones
    for x, y in ((-12.2, .35), (-12.0, 1.1), (12.1, .3)):
        vat(p, x, y); h.solid.append((x, y, .36))
    vat(p, -12.1, .72, .95)
    for k, (x, y, z) in enumerate(((12.9, .5, 0), (13.4, .65, 0), (13.15, .58, .34))):
        turned(p, [(.02, 0), (.24, .02), (.28, .16), (.23, .34), (.07, .40), (.10, .48), (.02, .47)], (x, y, z), "z", "stof", ("#d9c08a", "#cdb27a", "#e2cb98")[k], 14)
    for x, y, hh in ((12.9, 7.6, 2.6), (-12.6, 8.0, 1.9)):
        c = "#4f8a4a"
        p.pipe([(x, y, -.1), (x, y, hh)], .20, "leaf", c, 12); p.ball((x, y, hh), .20, "leaf", c, 12, 8)
        for e, z in ((1, .42), (-1, .56)):
            p.pipe([(x, y, hh * z), (x + e * .42, y, hh * z + .04), (x + e * .52, y, hh * z + .22), (x + e * .52, y, hh * z + .75)], .13, "leaf", c, 10); p.ball((x + e * .52, y, hh * z + .75), .13, "leaf", c, 10, 7)
        bloem(p, (x, y - .16, hh + .14), "#ff5d8f", .07); h.solid.append((x, y, .3))
        for _ in range(9):
            t = r.uniform(0, 2 * PI); p.ball((x + .55 * math.cos(t), y + .5 * math.sin(t), .02), r.uniform(.10, .20), "steen", ("#b98a68", "#a8745a", "#c9a07a")[r.integers(3)], 8, 5)
    kap(h, "hout", -8.4, 8.4, "#8a5a33", RUST, 4)
    h.half, h.depth = 11.6, 8.9


ORDER = (bergpas, haven, stadshal, dorp, raket, zuidmeer, schip, thuis, oudestad, westerstad, strand, bergmeer, goudstad)
LOOSE = tuple("Halte%d" % k for k in range(15))


def make(parts, seats):
    from haltes2 import vliegveld, stadion
    want = [int(a[5:]) for a in sys.argv if a.startswith("halte") and a[5:].isdigit()] or range(15)
    for k in want:
        h = Halte(parts, k); (ORDER + (vliegveld, stadion))[k](h); h.done()
    seats["PLAN"] = PLAN


def views(parts, out):
    from lijn import platform, track
    q = Parts(); platform(q); track(q["Track"], ballast=False)
    for k in range(15):
        if "Halte%d" % k not in parts:
            continue
        # the platform and a bit of track, in the axes of the station: the rails 10.25 m before it
        it = [(q["Platform"], (x, -10.25, -.60)) for x in range(-30, 30, 5)] + [(q["Track"], (x, -10.25, -.60)) for x in range(-30, 30, 4)] + [(parts["Halte%d" % k], (0, 0, 0)), (parts["Halte%dGlas" % k], (0, 0, 0))]
        c = [(x, y, z, math.radians(a), s) for x, y, z, a, s in PLAN[k]["clocks"]]
        import lijn
        t = Parts(); lijn.things(t) if c else None
        for x, y, z, a, s in c:
            it.append((t["KlokGevel"].moved(scale=s), (x, y, z), a))
        look_at(scene(it), {"halte%d_a" % k: ((17, -24, 9.0), (0, 1.5, 3.6), 52), "halte%d_b" % k: ((-8.5, -7.4, 2.4), (2.5, 1.0, 2.9), 72)}, out, ground=-.02)
