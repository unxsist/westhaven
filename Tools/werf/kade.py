"""The container port: containers with animals on their sides, a hollow one with doors, the great cranes (one of them is a giraffe), the lorry with its trailer,
the carrier on high legs, the forklift, the quay wall, bollards, the hall that looks through a container, the gate. z 0 is the ground, vehicles look along +x."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *
from wagens import cabine, stoel, stuur, lampen, zwaai, poppetje, SUN, SEA, RED2
OWNC = OWNPAINT
CREAM3, NIGHT = "#f7f1e3", "#1f2a33"
BL, BW, BH = 12.19, 2.44, 2.59                       # a container


# ------------------------------------------------------------ pictures on steel: flat shapes in the plane x-z, seen from +y (turned round for the other side)
def vlak(p, outline, y, col, mat="laknieuw"):
    from mathutils.geometry import tessellate_polygon
    from mathutils import Vector
    o = np.asarray(outline, float)
    t = np.array(tessellate_polygon([[Vector((a, b, 0)) for a, b in o]]))
    q = o[t]
    s = np.cross(q[:, 1] - q[:, 0], q[:, 2] - q[:, 0])
    t[s > 0] = t[s > 0][:, ::-1]                      # outwards is +y
    t = t[np.abs(s) > 1e-9]
    p.add(mat, np.column_stack([o[:, 0], np.full(len(o), y), o[:, 1]]), t, np.broadcast_to(np.array([0, 1.0, 0]), (len(t), 3, 3)), None, col)


def rond(p, x, z, rx, rz, y, col, turn=0., n=28, mat="laknieuw"):
    a = np.linspace(0, 2 * PI, n + 1)[:-1]
    u, v = rx * np.cos(a), rz * np.sin(a)
    vlak(p, np.column_stack([x + u * math.cos(turn) - v * math.sin(turn), z + u * math.sin(turn) + v * math.cos(turn)]), y, col, mat)


def streep(p, path, w, y, col, mat="laknieuw"):
    """A brush stroke that may grow thinner: w one number or one for every point."""
    q = np.asarray(path, float)
    d = unit(np.gradient(q, axis=0))
    n = np.column_stack([-d[:, 1], d[:, 0]]) * (np.broadcast_to(np.asarray(w, float), (len(q),))[:, None] / 2)
    vlak(p, np.r_[q + n, (q - n)[::-1]], y, col, mat)


def boogje(x, z, r, a0, a1, n=10):
    a = np.linspace(a0, a1, n)
    return np.column_stack([x + r * np.cos(a), z + r * np.sin(a)])


def dier(p, wie, y, col=CREAM3, eye=NIGHT):
    e = .003
    if wie == "walvis":
        o = [(-2.3, .15), (-1.9, .62), (-1.0, .92), (.2, .90), (1.2, .55), (1.75, .12), (2.0, .55), (2.55, .78), (2.42, .35), (2.62, -.02), (2.05, -.05), (1.5, -.42), (.4, -.75), (-1.0, -.80), (-1.9, -.50)]
        vlak(p, smooth(o), y, col)
        rond(p, -1.45, .22, .11, .13, y + e, eye)
        streep(p, boogje(-1.55, -.05, .42, -2.7, -1.2), .06, y + e, eye)
        for k in (-1, 1):
            streep(p, [(-.75, 1.0), (-.75 + k * .10, 1.35), (-.75 + k * .42, 1.42)], [.10, .10, .05], y, col)
        for k in range(4):
            streep(p, [(-1.1 + .33 * k, -.42 - .03 * k), (-.95 + .33 * k, -.72)], .045, y + e, eye)
    elif wie == "octo":
        rond(p, 0, .52, .78, .72, y, col)
        for k in range(6):
            s = -1 if k < 3 else 1
            j = k % 3
            x0 = s * (.18 + .22 * j)
            path = [(x0, .05), (x0 + s * (.10 + .25 * j), -.38), (x0 + s * (.35 + .38 * j), -.70 + .12 * j), (x0 + s * (.62 + .45 * j), -.52 + .22 * j)]
            streep(p, bezier(path), np.linspace(.26, .07, 14), y, col)
        for s in (-1, 1):
            rond(p, s * .27, .55, .15, .17, y + e, "#ffffff")
            rond(p, s * .24, .53, .075, .09, y + 2 * e, eye)
        streep(p, boogje(0, .38, .22, -2.6, -.55), .05, y + e, eye)
    elif wie == "olifant":
        rond(p, .55, .12, 1.15, .82, y, col)
        rond(p, -.85, .42, .62, .60, y, col)
        rond(p, -.48, .45, .42, .52, y + e, "#d9d3c4")
        streep(p, bezier([(-1.32, .35), (-1.95, .0), (-1.55, -.85), (-2.15, -.62)]), np.linspace(.36, .16, 14), y, col)
        for x in (-.15, .30, 1.05, 1.42):
            vlak(p, [(x - .18, -1.12), (x + .18, -1.12), (x + .18, -.2), (x - .18, -.2)], y, col)
        streep(p, bezier([(1.62, .35), (1.95, .2), (1.90, -.2), (2.02, -.35)]), .07, y, col)
        rond(p, -1.05, .55, .07, .09, y + e, eye)
    else:                                             # the sun over the waves
        a = np.linspace(0, PI, 20)
        vlak(p, np.column_stack([.78 * np.cos(a), .78 * np.sin(a) - .1]), y, col)
        for k in range(7):
            t = .26 + k * (PI - .52) / 6
            c, s = math.cos(t), math.sin(t)
            streep(p, [(.95 * c, .95 * s - .1), (1.32 * c, 1.32 * s - .1)], .13, y, col)
        for j in range(2):
            x = np.linspace(-2.1 + .3 * j, 2.1 - .3 * j, 41)
            streep(p, np.column_stack([x, -.42 - .30 * j + .10 * np.sin(x * 4.4 + j)]), .13, y, col)


def smooth(pts, n=4):
    """A closed line through the points, rounded (Catmull-Rom)."""
    q = np.asarray(pts, float)
    out = []
    for i in range(len(q)):
        a, b, c, d = q[i - 1], q[i], q[(i + 1) % len(q)], q[(i + 2) % len(q)]
        for t in np.arange(n) / n:
            out.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return np.array(out)


def bezier(q, n=14):
    q = np.asarray(q, float)
    t = np.linspace(0, 1, n)[:, None]
    return (1 - t) ** 3 * q[0] + 3 * (1 - t) ** 2 * t * q[1] + 3 * (1 - t) * t * t * q[2] + t ** 3 * q[3]


# ------------------------------------------------------------ containers
def ribbel(p, x0, x1, y, z0, z1, side, mat, col, pitch=.29, deep=.036):
    """A wall of folded steel along x at y; `side`: which way it looks (+1: +y)."""
    n = max(1, int(round((x1 - x0) / pitch)))
    s = (x1 - x0) / n
    q = []
    for i in range(n):
        for u, v in ((0, 0), (.25, 0), (.50, -deep), (.75, -deep)):
            q.append((x0 + (i + u) * s, y + side * v))
    q.append((x1, y))
    q = np.array(q)
    p.wall(q[::-1] if side > 0 else q, z0, z1, mat, col, False, 20.)


def deurblad(p, w, z0, z1, mat, col, hinge=1):
    """A leaf of the door at the end: seen from +x, from its hinge along -y*hinge..., 0 to w. In its own frame: hinge at y 0, leaf along +y, outside at x 0."""
    p.box(-.05, 0, 0, w, z0, z1, mat, col, .008)
    for z in np.linspace(z0 + .25, z1 - .25, 5):
        p.box(-.002, .018, .10, w - .08, z - .13, z + .13, mat, col, .01)
    for y in (w * .30, w * .74):
        p.cyl((.045, y, z0 - .06), (.045, y, z1 + .06), .018, "steel", ALU, 8)
        for z in (z0 + .12, z0 + .9, z1 - .9, z1 - .12):
            p.box(.0, .065, y - .05, y + .05, z - .035, z + .035, "steel", "#7e878d", .004)
        p.box(.05, .075, y - .02, y + .34, z0 + 1.02, z0 + 1.07, "steel", ALU, .004)
    for z in np.linspace(z0 + .2, z1 - .2, 4):
        p.box(-.03, .03, -.05, .07, z - .06, z + .06, "steel", "#6d767c", .004)


def bak(wie=None, word=None, hollow=False, koel=False, mat="lak", col=OWNC, doors=True, tekst=CREAM3):
    p = Part()
    a, b, h, t = BL / 2, BW / 2, BH, .16
    dark = (OWNPAINT[0] * .72, OWNPAINT[1] * .72, OWNPAINT[2] * .72, 0.) if col is OWNC else rgb(col) * np.array([.72, .72, .72, 1.0], F)
    dark = np.asarray(dark, F)
    for sx in (-1, 1):
        for sy in (-1, 1):
            p.box(sx * a, sx * (a - .15), sy * b, sy * (b - .12), .11, h - .11, mat, col, .008)
            for z in (0, h - .118):                                      # the corner blocks with their holes, by which the crane takes it
                p.box(sx * (a + .004), sx * (a - .175), sy * (b + .004), sy * (b - .158), z, z + .118, "steel", "#8b949a", .008)
                p.box(sx * (a + .006), sx * (a + .001), sy * (b - .06), sy * (b - .115), z + .034, z + .086, "rubber", BLACKISH, 0)
                p.box(sx * (a - .06), sx * (a - .13), sy * (b + .006), sy * (b + .001), z + .034, z + .086, "rubber", BLACKISH, 0)
    for sy in (-1, 1):
        p.box(-a + .15, a - .15, sy * (b - .002), sy * (b - .07), .02, .17, mat, col, .01)
        p.box(-a + .15, a - .15, sy * (b - .002), sy * (b - .06), h - .075, h - .015, mat, col, .008)
        if koel:
            p.box(-a + .15, a - .15, sy * (b - .012), sy * (b - .05), .17, h - .07, mat, col, 0)
            for x in np.arange(-a + .7, a - .3, .62):
                p.box(x - .012, x + .012, sy * (b - .004), sy * (b - .013), .2, h - .1, mat, col, 0)
        else:
            ribbel(p, -a + .15, a - .15, sy * (b - .008), .165, h - .07, sy, mat, col)
        for x in (-1.05, 1.05):                                          # slots for the forklift
            p.box(x - .18, x + .18, sy * (b + .001), sy * (b - .04), .035, .150, "rubber", BLACKISH, 0)
    # roof: folds across; the closed end; the floor
    if koel:
        p.box(-a + .06, a - .06, -b + .05, b - .05, h - .08, h - .012, mat, col, .01)
    else:
        n = int(round((BL - .3) / .30))
        s = (BL - .3) / n
        x, z = [], []
        for i in range(n):
            for u, v in ((0, 0), (.3, 0), (.5, -.02), (.8, -.02)):
                x.append(-a + .15 + (i + u) * s)
                z.append(h - .022 + v)
        x.append(a - .15)
        z.append(h - .022)
        x, z = np.array(x), np.array(z)
        g = np.stack([np.column_stack([x, x * 0 - b + .06, z]), np.column_stack([x, x * 0 + b - .06, z])], 1)
        p.sheet(g, mat, col, None, False)
        p.box(-a + .02, -a + .16, -b + .1, b - .1, h - .09, h - .012, mat, col, .006)
        p.box(a - .16, a - .02, -b + .1, b - .1, h - .12, h - .012, mat, col, .006)
    if koel:                                                             # a cold one: its machine at the front end
        p.box(-a + .02, -a + .2, -b + .12, b - .12, .13, h - .1, mat, col, .01)
        p.box(-a - .002, -a + .03, -b + .2, b - .2, .2, h - .3, "lak", "#d5dadd", .01)
        for k in (-1, 1):
            p.lathe([(.40, 0), (.40, .02), (.05, .03)], "rubber", INK, 24, (0, 0, 0)) if False else None
            q = Part().lathe([(.40, 0), (.40, .015), (.36, .02), (.36, .005), (.001, .005)], "rubber", "#2b3137", 26)
            for m in range(6):
                q.box(.05, .34, -.035, .035, .012, .02, "steel", ALU, 0, rotz(m * PI / 3))
            p.put(q, [(-a - .002, k * .46, 1.72)], R=roty(-PI / 2))
        for k in range(7):
            p.box(-a - .012, -a + .0, -.80, .80, .45 + k * .10, .50 + k * .10, "rubber", "#4a5359", 0)
        p.box(-a - .02, -a + .01, .55, .80, 1.12, 1.26, "bordlicht", "#58ff9a", 0)
    else:
        q = Part()
        ribbel(q, -b + .12, b - .12, 0, .12, h - .09, 1, mat, col)
        p.put(q, [(-a + .012, 0, 0)], PI / 2)
    p.box(-a + .1, a - .1, -b + .06, b - .06, .10, .165, "wood" if hollow else mat, "#a98254" if hollow else dark, 0)
    for x in np.arange(-a + .7, a - .3, .9):
        p.box(x - .03, x + .03, -b + .08, b - .08, .03, .10, mat, dark, 0)
    # the door end
    p.box(a - .13, a - .01, -b + .12, b - .12, .02, .13, mat, col, .008)
    if doors:
        for s in (-1, 1):
            q = Part()
            deurblad(q, b - .13, .15, h - .14, mat, col)
            p.put(q, [(a - .012, -s * (b - .125), 0)], R=np.diag([1.0, s, 1.0]))
        for z, w in ((h - .42, .46), (h - .54, .34), (h - .66, .40)):
            p.box(a + .008, a + .012, .30, .30 + w, z, z + .055, mat, tekst, 0)
        p.box(a + .008, a + .012, -.92, -.62, h - .72, h - .42, mat, "#f3b61f", 0)
    if hollow:                                                           # what one sees from inside
        for sy in (-1, 1):
            ribbel(p, -a + .15, a - .12, sy * (b - .062), .165, h - .07, -sy, mat, dark)
        q = Part()
        ribbel(q, -b + .1, b - .1, 0, .165, h - .09, -1, mat, dark)
        p.put(q, [(-a + .10, 0, 0)], PI / 2)
        p.box(-a + .1, a - .12, -b + .06, b - .06, h - .075, h - .05, mat, dark, 0)
        p.box(-a + 1.0, a - 1.0, -.05, .05, h - .13, h - .075, "bordlicht", "#fff0c8", .01)
    if wie:
        y = b - .004
        for s in (-1, 1):
            q = Part()
            dier(q, wie, y, tekst)
            r = Part()
            r.put(q, [(-2.6 if s > 0 else 2.6, 0, 1.36)], scale=.86)
            if word:
                words(r, word, 2.35 if s > 0 else -2.2, y - .012, 1.36, .92, tekst, .014, mat, 0, 5.4)
            p.put(r, [(0, 0, 0)], 0 if s > 0 else PI)
            for k in range(2):
                p.box(s * (4.9 + k * .0), s * 5.7, s * (b - .009), s * (b - .003), h - .40 - k * .11, h - .345 - k * .11, mat, tekst, 0)
    return p


def bakdeur():
    """A leaf by itself, 1.09 wide: its hinge in the origin, along +y, outside +x."""
    p = Part()
    deurblad(p, BW / 2 - .13, .15, BH - .14, "lak", OWNC)
    p.box(-.055, -.048, .02, 1.07, .17, BH - .16, "lak", OWNC, 0)
    return p


def bakdeurlinks():
    return Part().put(bakdeur(), [(0, 0, 0)], R=np.diag([1.0, -1.0, 1.0]))


def kadetrap(kort=False):
    """A flight that climbs one box (2.59 m) along +x from its foot, with a landing to step off sideways; the short one ends on the next box."""
    import kadeplan as K
    p = Part()
    n = math.ceil(BH / .185)
    trap(p, 0, 0, BH, 1.14, K.RUN / n, col="#d9dee1")
    if not kort:
        x0, x1 = K.RUN, K.RUN + 1.1
        rooster(p, x0, x1, -.60, .60, BH)
        reling(p, [(x0, -.60, BH), (x1, -.60, BH), (x1, .58, BH)], 1.0, 1.1, "lak", SUN)
        for y in (-.56, .56):
            for x in (x0 + .05, x1 - .05):
                p.cyl((x, y, 0), (x, y, BH - .05), .045, "lak", "#d9dee1", 8)
            p.cyl((x0 + .05, y, .2), (x1 - .05, y, BH - .2), .025, "lak", "#d9dee1", 6)
    for y in (-.57, .57):
        p.box(-.12, .30, y - .06, y + .06, 0, .03, "steel", "#6d767c", .01)
    return p


def koker():
    """The yellow chute from the highest stack down to the street: half a pipe on posts; and the rails of that stack."""
    import kadeplan as K
    p = Part()
    pts = np.array(K.CHUTE)
    fine = []
    for i in range(len(pts) - 1):
        a, b, c, d = pts[max(0, i - 1)], pts[i], pts[i + 1], pts[min(len(pts) - 1, i + 2)]
        for t in np.arange(6) / 6:
            fine.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    fine.append(pts[-1])
    fine = np.array(fine)
    w, h = .74, .52
    a = np.linspace(PI, 2 * PI, 13)
    prof = [(w * math.cos(q), h + h * math.sin(q) - .10) for q in a] + [((w + .05) * math.cos(q), h + (h + .05) * math.sin(q) - .10) for q in a[::-1]]
    p.sweep(fine, prof, "gloss", SUN, up=UP, hard=50)
    for s in (-1, 1):
        d = unit(np.gradient(fine, axis=0))
        n = unit(np.column_stack([-d[:, 1], d[:, 0], d[:, 0] * 0]))
        p.pipe(fine + n * s * (w + .02) + [0, 0, h - .10], .055, "gloss", RED2, 10)
    for i in range(8, len(fine) - 4, 11):
        q = fine[i]
        n = unit(np.array([-(fine[i + 1] - fine[i - 1])[1], (fine[i + 1] - fine[i - 1])[0], 0]))
        for s in (-1, 1):
            f = q + n * s * .95
            p.cyl((f[0], f[1], 0), tuple(q + n * s * .55 + [0, 0, -.06]), .055, "lak", "#d9dee1", 10)
            p.box(f[0] - .16, f[0] + .16, f[1] - .16, f[1] + .16, 0, .03, "steel", "#6d767c", .01)
    # the rails and a flag up there
    cx, cy, n = K.CLIMB[2]
    z = n * BH
    reling(p, [(cx - 1.18, cy - 4.5, z), (cx - 1.18, cy - 6.06, z), (cx + 1.18, cy - 6.06, z), (cx + 1.18, cy + 6.06, z)], 1.05, 1.5, "lak", SUN)
    reling(p, [(cx - 1.18, cy + 6.06, z), (cx - 1.18, cy - 2.6, z)], 1.05, 1.5, "lak", SUN)
    for path in K.RAILS:                                                                   # and of the two lower ones
        reling(p, list(path), 1.05, 1.5, "lak", SUN)
    for s in (-4.5, -2.6):
        p.pipe([(cx - 1.18, cy + s, z), (cx - 1.18, cy + s, z + 1.9)], .05, "gloss", RED2, 10)
    p.pipe([(cx - 1.18, cy - 4.5, z + 1.9), (cx - 1.18, cy - 4.2, z + 2.2), (cx - 1.18, cy - 2.9, z + 2.2), (cx - 1.18, cy - 2.6, z + 1.9)], .05, "gloss", RED2, 10)
    # field glasses on a post, looking at the cranes
    p.lathe([(.18, z), (.16, z + .03), (.035, z + .06), (.035, z + 1.05)], "lak", SEA, 18, (cx - .55, cy - 1.0, 0))
    for e in (-1, 1):
        q = Part().lathe([(.045, -.20), (.05, .0), (.075, .16), (.08, .26), (.001, .24)], "lak", "#1c2126", 16)
        p.put(q, [(cx - .55, cy - 1.0 + e * .075, z + 1.16)], R=roty(-PI / 2))
    # pads of rubber where he lands
    x, y, _ = K.CHUTE[-1]
    p.box(x - 1.3, x + 1.3, y - .2, y + 3.2, -.02, .06, "rubber", "#2f7fd0", .03)
    for k in range(3):
        rr = 1.1 - .35 * k
        c = np.linspace(0, 2 * PI, 33)
        P = np.array([[(x + r * math.cos(t), y + 1.6 + r * math.sin(t), .064) for t in c] for r in (max(.001, rr - .16), rr)])
        p.sheet(P, "paint", SUN if k % 2 == 0 else "#ffffff", None, False)
    return p


def baktank():
    """A tank in a frame, as big as half a container, twice."""
    p = Part()
    a, b, h = BL / 2, BW / 2, BH
    for sx in (-1, 0, 1):
        for sy in (-1, 1):
            p.box(sx * a - .08 * (sx if sx else 1), sx * a + .08 * (1 if not sx else 0) - (.16 * sx if sx else 0), sy * b, sy * (b - .14), 0, h, "lak", OWNC, .01)
    for sy in (-1, 1):
        for z in (.07, h - .07):
            p.box(-a, a, sy * b, sy * (b - .12), z - .06, z + .06, "lak", OWNC, .01)
        for x0 in (-a, 0):
            p.cyl((x0 + .1, sy * (b - .06), .12), (x0 + 1.2, sy * (b - .06), h * .5), .035, "lak", OWNC, 8)
            p.cyl((x0 + a - .1, sy * (b - .06), .12), (x0 + a - 1.2, sy * (b - .06), h * .5), .035, "lak", OWNC, 8)
    for x0 in (-a / 2, a / 2):
        q = Part().lathe([(.001, -2.85), (.55, -2.78), (.95, -2.55), (1.10, -2.2), (1.10, 2.2), (.95, 2.55), (.55, 2.78), (.001, 2.85)], "steel", "#d5dade", 32)
        for z in (-1.4, 0, 1.4):
            q.lathe([(1.10, z - .05), (1.125, z - .05), (1.125, z + .05), (1.10, z + .05)], "steel", "#aab2b8", 32)
        p.put(q, [(x0, 0, 1.30)], R=roty(PI / 2))
        p.lathe([(.24, 0), (.24, .09), (.17, .13), (.001, .14)], "steel", ALU, 18, (x0, 0, 2.38))
        for s in (-1, 1):
            p.box(x0 - .22, x0 + .22, s * 1.105, s * 1.125, 1.1, 1.54, "laknieuw", "#ff8a1e", 0)
    p.box(-a + .2, a - .2, -.25, .25, h - .05, h - .01, "traanplaat", "#ffffff", 0)
    return p


# ------------------------------------------------------------ what drives
def trekwagen():
    """Lorry and trailer: the box lies with its middle at x -4.15, its floor at z 1.38."""
    p = Part()
    # cab
    prof = np.array([(2.42, .75), (4.52, .75), (4.60, 1.5), (4.50, 2.35), (4.24, 3.08), (2.42, 3.14)])
    q = Part().plate(prof, (), 1.24, 2.48, "laknieuw", OWNC)
    p.put(q, [(0, 0, 0)], R=np.array([[1.0, 0, 0], [0, 0, -1.0], [0, 1.0, 0]]))
    n = unit([.73, 0, .26])
    p.quad((4.375, 0, 2.70), (0, -1, 0), unit([-.26, 0, .73]), 2.2, .74, "darkglass", col="#8fb4c0")
    p.box(4.30, 4.56, -1.18, 1.18, 3.02, 3.09, "laknieuw", OWNC, .02, roty(-.35))
    for k in range(5):
        p.box(4.32, 4.40, -.9 + k * .45 - .05, -.9 + k * .45 + .05, 3.12, 3.18, "bordlicht", "#ffb040", .01)
    for s in (-1, 1):
        p.quad((3.62, s * 1.247, 2.42), (1 if s > 0 else -1, 0, 0), (0, 0, 1), 1.05, .82, "darkglass", col="#8fb4c0")
        p.box(3.02, 4.2, s * 1.243, s * 1.256, 1.0, 1.05, "laknieuw", CREAM3, 0)
        p.box(3.02, 4.2, s * 1.243, s * 1.256, 1.12, 1.15, "laknieuw", CREAM3, 0)
        p.box(4.08, 4.14, s * 1.24, s * 1.27, 1.55, 1.62, "steel", ALU, .005)
        p.pipe([(4.35, s * 1.24, 2.9), (4.58, s * 1.48, 2.92), (4.58, s * 1.48, 2.1)], .02, "rubber", INK, 6)
        p.box(4.50, 4.60, s * 1.36, s * 1.60, 1.98, 2.62, "rubber", INK, .03)
        p.box(2.95, 3.35, s * 1.02, s * 1.25, .38, .68, "traanplaat", "#ffffff", .01)
        p.cyl((2.28, s * 1.02, .95), (2.28, s * 1.02, 3.42), .075, "steel", "#d9dee1", 14)
        p.box(1.0, 2.1, s * .72, s * 1.18, .55, 1.10, "steel", "#cdd4d8", .05)
        p.box(-.55, 1.6, s * .92, s * 1.24, 1.06, 1.10, "rubber", "#22262a", .02)
    for k in range(7):
        p.box(4.585, 4.625, -.85, .85, 1.0 + k * .10, 1.05 + k * .10, "steel", ALU, .006)
    p.box(4.50, 4.72, -1.24, 1.24, .42, .84, "laknieuw", OWNC, .05)
    q = Part()
    dier(q, "olifant", 0, CREAM3)
    p.put(q, [(4.612, 0, 1.92)], R=np.array([[0, 1.0, 0], [1.0, 0, 0], [0, 0, 1.0]]), scale=.20)
    lampen(p, 4.70, .92, .64, r=.11)
    zwaai(p, 3.0, .7, 3.14)
    # chassis of the lorry, fifth wheel, trailer
    p.box(-.9, 4.3, -.42, .42, .72, .96, "rubber", "#2a2e33", .02)
    p.lathe([(.48, .96), (.48, 1.10), (.001, 1.12)], "rubber", "#3a3f44", 20, (.5, 0, 0))
    for s in (-1, 1):
        ibeam(p, (-10.25, s * .52, 1.20), (1.9, s * .52, 1.20), .30, .16, .025, "lak", RED2)
        p.box(-10.3, -10.2, s * .6, s * 1.2, .86, 1.02, "bordlicht", "#ff2a1c", .01)
        for x in (-8.9, -7.6, -6.3):
            p.box(x - .62, x + .62, s * .80, s * 1.24, 1.14, 1.18, "rubber", "#22262a", .02)
        p.box(-3.2, -3.0, s * .45, s * .60, .18, 1.10, "steel", "#8a939a", .01)
        p.box(-3.3, -2.9, s * .40, s * .66, .12, .18, "steel", "#8a939a", .01)
        for k in range(9):
            p.box(-5.4 + k * .55, -5.4 + k * .55 + .27, s * 1.20, s * 1.215, .98, 1.06, "laknieuw", RED2 if k % 2 else "#ffffff", 0)
        p.cyl((-5.6, s * 1.19, 1.02), (-.6, s * 1.19, 1.02), .035, "steel", ALU, 8)
    for x in (-10.18, -7.0, -3.4, .2, 1.86):
        p.box(x - .09, x + .09, -1.20, 1.20, 1.12, 1.355, "lak", RED2, .01)
        for s in (-1, 1):
            if x in (-10.18, 1.86):
                p.box(x - .08, x + .08, s * 1.04, s * 1.20, 1.355, 1.42, "steel", "#6d767c", .01)
    p.box(-10.36, -10.28, -1.22, 1.22, .52, .66, "lak", "#d9dee1", .01)
    for x, r, d in ((3.55, .50, False), (.95, .50, True), (-.35, .50, True)):
        for s in (-1, 1):
            wiel(p, x, s * (1.08 if not d else .92), r, .30 if not d else .25, "#e9ecee", dual=d)
    for x in (-8.9, -7.6, -6.3):
        for s in (-1, 1):
            wiel(p, x, s * .92, .48, .25, "#e9ecee", dual=True)
    return p


def straddle():
    """The carrier that walks over the boxes on eight high wheels. A box hangs in it with its floor at z 2.9."""
    p = Part()
    for s in (-1, 1):
        y = s * 2.2
        p.box(-4.3, 4.3, y - .24, y + .24, 1.35, 1.95, "lak", OWNC, .05)
        for x in (-3.3, -1.25, 1.25, 3.3):
            wiel(p, x, y, .72, .42, "#e9ecee")
            p.box(x - .10, x + .10, y + s * .24, y + s * .36, .66, 1.5, "lak", OWNC, .03)
        for x in (-3.6, 3.6):
            p.box(x - .26, x + .26, y - .22, y + .22, 1.95, 9.3, "lak", OWNC, .05)
        for k in range(8):
            p.box(-4.3 + k * .16, -4.3 + k * .16 + .08, y + s * .243, y + s * .25, 1.38, 1.92, "lak", INK, 0)
            p.box(4.22 - k * .16, 4.22 - k * .16 + .08, y + s * .243, y + s * .25, 1.38, 1.92, "lak", INK, 0)
        p.box(-4.5, 4.5, y - .30, y + .30, 9.2, 9.8, "lak", OWNC, .05)
        reling(p, [(-4.4, y + s * .25, 9.8), (4.4, y + s * .25, 9.8)], 1.0, 1.5, "lak", SUN, kick=False)
        lampen(p, 4.52, 2.2, 9.5, r=.12) if s > 0 else None
        lampen(p, -4.52, 2.2, 9.5, False, .10) if s > 0 else None
        p.cyls([(x, y, 9.2) for x in (-2.2, 2.2)], [(x, s * 1.0, 5.75) for x in (-2.2, 2.2)], .02, "rubber", INK, 6)
        p.boxes([[-3.4, 3.4, y - .07, y + .07, 5.4, 5.54]], "lak", OWNC, .02, None)
        for a, b in (((-3.4, 1.95), (3.4, 5.4)), ((3.4, 5.4), (-3.4, 9.2))):
            p.cyl((a[0], y, a[1]), (b[0], y, b[1]), .06, "lak", OWNC, 8)
    for x in (-3.6, 3.6):
        p.box(x - .3, x + .3, -2.0, 2.0, 9.2, 9.75, "lak", OWNC, .04)
    p.box(-3.2, 1.2, -1.5, 1.5, 9.75, 10.95, "lak", OWNC, .06)
    for k in range(9):
        p.box(-2.9 + k * .34, -2.9 + k * .34 + .2, -1.52, 1.52, 10.05, 10.7, "rubber", "#2b3137", .01)
    p.cyl((-2.6, .9, 10.9), (-2.6, .9, 11.6), .10, "steel", "#8d969c", 12)
    p.box(-4.0, 4.0, -1.0, 1.0, 9.66, 9.72, "traanplaat", "#ffffff", 0)
    # cab, hung at the front corner, and the ladder to it
    p.box(3.05, 4.75, .95, 2.45, 7.0, 7.10, "lak", OWNC, .03)
    p.box(3.05, 4.75, .95, 2.45, 8.9, 9.02, "lak", CREAM3, .03)
    p.box(3.10, 4.70, 1.0, 2.4, 7.15, 8.88, "darkglass", "#8fb4c0", .05)
    p.cyls([(x, y, 7.05) for x in (3.08, 4.72) for y in (.98, 2.42)], [(x, y, 8.95) for x in (3.08, 4.72) for y in (.98, 2.42)], .045, "lak", OWNC, 8)
    ladder(p, 3.95, 2.62, 1.9, 7.6, -PI / 2)
    # its grab, on top of the box
    p.box(-4.2, 4.2, -.22, .22, 5.62, 5.92, "lak", SUN, .03)
    for x in (-5.95, 5.95):
        p.box(x - .12, x + .12, -1.2, 1.2, 5.52, 5.74, "lak", SUN, .02)
        p.box(min(x, x * .7), max(x, x * .7), -.12, .12, 5.60, 5.84, "lak", "#c9ced2", .02)
    zwaai(p, 0, 1.2, 10.95)
    zwaai(p, 3.0, -1.6, 9.75)
    return p


def heftruck():
    p = Part()
    p.box(-1.25, .55, -.60, .60, .28, .92, "laknieuw", OWNC, .10)
    p.box(-1.38, -.72, -.62, .62, .30, 1.16, "laknieuw", INK, .12)
    q = Part()
    words(q, "5 T", 0, 0, 0, .26, SUN, .01, "laknieuw", 0)
    p.put(q, [(-1.385, 0, .74)], PI / 2)
    stoel(p, -.50, 0, .95)
    stuur(p, .16, 0, 1.42, .15)
    for sx, x in ((0, -.95), (1, .42)):
        p.cyls([(x, s * .52, .9) for s in (-1, 1)], [(x - (.15 if sx else -.05), s * .50, 2.12) for s in (-1, 1)], .035, "rubber", INK, 8)
    for k in range(6):
        p.box(-.98 + k * .25, -.92 + k * .25, -.54, .54, 2.11, 2.15, "rubber", INK, 0)
    for s in (-1, 1):
        p.box(-.96, .34, s * .54 - .03, s * .54 + .03, 2.09, 2.16, "rubber", INK, .01)
        p.box(.70, .80, s * .30 - .05, s * .30 + .05, .10, 2.25, "lak", "#3a4147", .01)
        p.box(.80, .87, s * .24 - .06, s * .24 + .06, .12, .95, "steel", "#6d767c", .01)
        p.box(.84, 2.0, s * .24 - .06, s * .24 + .06, .12, .17, "steel", "#6d767c", .01)
        wiel(p, .42, s * .50, .33, .22, "#e9ecee")
        wiel(p, -.88, s * .48, .28, .18, "#e9ecee")
    p.box(.78, .84, -.46, .46, .5, .62, "lak", "#3a4147", .01)
    p.box(.78, .84, -.46, .46, .9, 1.02, "lak", "#3a4147", .01)
    p.cyl((.75, 0, .15), (.75, 0, 1.9), .045, "steel", "#8a939a", 10)
    lampen(p, .56, .42, 1.02, r=.06)
    zwaai(p, -.3, 0, 2.16)
    poppetje(p, -.50, 0, 1.06, "#ff8a1e", "#ffd21e")
    # what lies on its forks: a pallet with crates of oranges
    for y in (-.42, 0, .42):
        p.box(.92, 1.98, y - .05, y + .05, .18, .27, "wood", "#c79a63", .005)
    for x in np.arange(.94, 1.95, .17):
        p.box(x, x + .11, -.50, .50, .27, .295, "wood", "#d0a670", .004)
    for i in range(2):
        for j in range(2):
            for k in range(2):
                x, y, z = .95 + i * .51, -.49 + j * .50, .295 + k * .31
                p.box(x, x + .49, y, y + .02, z, z + .28, "wood", "#d9b07a", 0)
                p.box(x, x + .49, y + .46, y + .48, z, z + .28, "wood", "#d9b07a", 0)
                p.box(x, x + .02, y + .02, y + .46, z, z + .28, "wood", "#c99b62", 0)
                p.box(x + .47, x + .49, y + .02, y + .46, z, z + .28, "wood", "#c99b62", 0)
                p.box(x + .02, x + .47, y + .02, y + .46, z + .02, z + .20, "paint", "#e07a1a", 0)
                if k == 1:
                    for a in range(4):
                        for b in range(4):
                            p.ball((x + .075 + a * .112, y + .075 + b * .11, z + .23), .058, "paint", "#ff9a2e" if (a + b) % 3 else "#ffae45", 9, 6)
    return p


# ------------------------------------------------------------ the great crane: origin on the ground between its rails; water at -x
GIRDER, RAILS, LEGY = 29.4, (-6.6, 7.4), 8.0


def kraan(giraf=False):
    p = Part()
    col, m = ("#f4b32e", "lak") if giraf else (OWNC, "lak")
    lite = "#f4efe2"
    for x in RAILS:
        for s in (-1, 1):                                                # bogies
            y = s * LEGY
            for k in (-1, 1):
                yy = y + k * 1.15
                p.box(x - .30, x + .30, yy - .85, yy + .85, .34, .95, "lak", "#3a4147", .05)
                for w in (-1, 1):
                    q = Part().lathe([(.10, -.11), (.36, -.11), (.36, -.07), (.31, -.06), (.31, .06), (.36, .07), (.36, .11), (.10, .11)], "steel", "#7d868c", 22)
                    p.put(q, [(x, yy + w * .45, .34)], R=roty(PI / 2))
                p.cyl((x - .34, yy, .85), (x + .34, yy, .85), .14, "steel", ALU, 14)
            p.box(x - .24, x + .24, y - 1.6, y + 1.6, .95, 1.45, m, col, .05)
            p.cyl((x - .4, y, 1.45), (x + .4, y, 1.45), .2, "steel", ALU, 14)
            e = y + s * 2.35
            p.box(x - .3, x + .3, min(e, e + s * .25), max(e, e + s * .25), .30, .85, "rubber", INK, .03)
            for k in range(5):
                p.box(x - .245, x + .245, y - 1.6 + k * .7, y - 1.6 + k * .7 + .35, 1.0, 1.40, "lak", INK, .05) if False else None
        p.box(x - .55, x + .55, -LEGY - .9, LEGY + .9, 1.6, 2.75, m, col, .06)
        for s in (-1, 1):
            p.box(x - .62, x + .62, s * LEGY - .72, s * LEGY + .72, 2.7, GIRDER + 1.4, m, col, .06)
        p.box(x - .5, x + .5, -LEGY, LEGY, GIRDER + .1, GIRDER + 1.7, m, col, .06)
        for k in range(12):
            y = -LEGY - .85 + k * 1.52
            for s in (-1, 1):
                p.boxes([[x + s * .552 - .004, x + s * .552 + .004, y, y + .70, 1.75, 2.6]], "lak", INK if not giraf else "#8a4b1e", 0)
    for s in (-1, 1):                                                    # the sides of the portal: ties and braces
        y = s * LEGY
        p.box(RAILS[0], RAILS[1], y - .42, y + .42, 13.2, 14.4, m, col, .05)
        p.cyl((RAILS[0] + .3, y, 14.4), (RAILS[1] - .3, y, GIRDER + .3), .26, m, col, 14)
        p.cyl((RAILS[0] + .3, y, 13.2), (.4, y, 4.2), .20, m, col, 14) if False else None
    # boom: two box girders with the rails of the trolley, cross pieces at the ends, a walkway with a rail
    x0, x1 = -50.0, 27.0
    for s in (-1, 1):
        y = s * 2.7
        p.box(x0, x1, y - .40, y + .40, GIRDER, GIRDER + 1.9, m, col, .04)
        p.box(x0 + .3, x1 - .3, y - s * .40 - s * .20, y - s * .40, GIRDER + .30, GIRDER + .44, m, col, .01)
        p.box(x0 + .5, x1 - .5, y - s * .55 - .05, y - s * .55 + .05, GIRDER + .44, GIRDER + .56, "steel", "#6d767c", .01)
        for x in np.arange(x0 + 2, x1, 3.0):
            p.box(x - .03, x + .03, y + s * .40, y + s * .43, GIRDER + .05, GIRDER + 1.85, m, col, 0)
        w = y + s * .85
        rooster(p, x0 + 1, x1 - .5, min(y + s * .42, y + s * 1.3), max(y + s * .42, y + s * 1.3), GIRDER + 1.0, step=.16)
        reling(p, [(x0 + 1, y + s * 1.3, GIRDER + 1.0), (x1 - .5, y + s * 1.3, GIRDER + 1.0)], 1.05, 2.0, "lak", SUN, kick=False)
        # letters on the boom
        q = Part()
        words(q, "WESTHAVEN" if not giraf else "GERRIT GIRAF", 0, 0, 0, 1.55, lite if not giraf else "#8a4b1e", .02, "laknieuw", 0)
        p.put(q, [(-30.0, s * 3.105, GIRDER + .95)], 0 if s > 0 else PI)
    for x in (x0 + .25, -36, -22, 13.5, x1 - .25):
        p.box(x - .25, x + .25, -2.4, 2.4, GIRDER + (1.15 if x not in (x0 + .25, x1 - .25) else .1), GIRDER + 1.85, m, col, .03)
    for x in np.arange(-46, 26, 9.0):                                    # lamps below the boom
        for s in (-1, 1):
            p.box(x - .25, x + .25, s * 3.5 - .18, s * 3.5 + .18, GIRDER + .72, GIRDER + .9, "lak", "#3b4248", .02)
            p.box(x - .20, x + .20, s * 3.5 - .13, s * 3.5 + .13, GIRDER + .70, GIRDER + .72, "lamp", "#fff2d8", 0)
    # the A above the legs and its stays
    top = np.array([-5.2, 0, 50.5])
    for s in (-1, 1):
        ty = s * 1.3
        p.sweep([(RAILS[0], s * 5.2, GIRDER + 1.6), (top[0], ty, top[2])], rrect(-.42, .42, -.42, .42, .06), m, col, up=(1, 0, 0))
        p.sweep([(RAILS[1], s * 5.2, GIRDER + 1.6), (top[0] + .4, ty, top[2] - .4)], rrect(-.30, .30, -.30, .30, .05), m, col, up=(1, 0, 0))
        for e in (-24.0, -44.0):
            p.cyl((top[0], ty, top[2] + .3), (e, s * 2.7, GIRDER + 1.9), .13, m, col, 10)
            p.box(e - .4, e + .4, s * 2.7 - .12, s * 2.7 + .12, GIRDER + 1.85, GIRDER + 2.5, m, col, .03)
        p.cyl((top[0] + .3, ty, top[2] + .2), (22.0, s * 2.7, GIRDER + 1.9), .13, m, col, 10)
        for t in (.30, .62):
            a = np.array([RAILS[0], s * 5.2, GIRDER + 1.6]) * (1 - t) + np.array([top[0], ty, top[2]]) * t
            if s > 0:
                p.box(a[0] - .22, a[0] + .22, -a[1], a[1], a[2] - .22, a[2] + .22, m, col, .03)
    p.box(top[0] - .8, top[0] + .8, -1.9, 1.9, top[2] - .3, top[2] + .6, m, col, .05)
    for y in (-1.0, 0, 1.0):
        q = Part().lathe([(.14, -.09), (.55, -.09), (.60, -.07), (.52, 0), (.60, .07), (.55, .09), (.14, .09)], "steel", "#5d666c", 26)
        p.put(q, [(top[0], y, top[2] + 1.0)], R=rotx(PI / 2))
    # engine house
    p.box(9.5, 21.0, -3.5, 3.5, GIRDER + 1.9, GIRDER + 2.05, "traanplaat", "#ffffff", 0)
    q = Part()
    for a, b in (((9.9, -2.9), (20.6, -2.9)), ((20.6, -2.9), (20.6, 2.9)), ((20.6, 2.9), (9.9, 2.9)), ((9.9, 2.9), (9.9, -2.9))):
        profielplaat(q, [a, b], GIRDER + 2.05, GIRDER + 5.6, "lak", lite, .34, .05)
    p.merge(q)
    p.box(9.6, 20.9, -3.2, 3.2, GIRDER + 5.6, GIRDER + 5.82, "lak", col if giraf else OWNC, .04)
    for s in (-1, 1):
        for x in (11.5, 14.6, 17.7):
            for k in range(6):
                p.box(x, x + 1.7, s * 2.96, s * 3.02, GIRDER + 3.2 + k * .22, GIRDER + 3.32 + k * .22, "rubber", "#525b61", .01)
    # the lift beside the leg on the land side, with its door at the bottom
    lx0, lx1, ly = RAILS[1] + .75, RAILS[1] + 2.35, LEGY
    for x in (lx0, lx1):
        for y in (ly - .8, ly + .8):
            p.box(x - .05, x + .05, y - .05, y + .05, 0, GIRDER + 1.4, "lak", "#d9dee1", 0)
    zz = np.arange(2.6, GIRDER + 1.3, 1.8)
    for (xa, ya), (xb, yb) in (((lx0, ly - .8), (lx1, ly - .8)), ((lx1, ly - .8), (lx1, ly + .8)), ((lx1, ly + .8), (lx0, ly + .8))):
        p.cyls([(xa, ya, z) for z in zz], [(xb, yb, z) for z in zz], .035, "lak", "#d9dee1", 6)
        p.cyls([(xa, ya, z) for z in zz[:-1]], [(xb, yb, z + 1.8) for z in zz[:-1]], .028, "lak", "#d9dee1", 6)
    p.box(lx0 + .08, lx1 - .08, ly - .74, ly + .74, .10, 2.35, "lak", SUN, .03)
    p.box(lx1 - .085, lx1 - .06, ly - .56, ly + .56, .25, 2.15, "darkglass", "#a9d2df", .01)
    p.box(lx1 - .07, lx1 - .045, ly - .02, ly + .02, .25, 2.15, "lak", INK, 0)
    p.box(lx1 - .02, lx1 + .03, ly - .62, ly + .62, 2.42, 2.95, "laknieuw", SEA, .02)
    q = Part()                                                           # a picture of a hand on two levers above the door: here he goes up
    streep(q, [(-.28, -.12), (.28, -.12)], .10, .0, CREAM3)
    for s in (-1, 1):
        streep(q, [(s * .16, -.12), (s * .22, .10)], .05, .0, CREAM3)
        rond(q, s * .22, .13, .06, .06, .002, "#ffb21e")
    p.put(q, [(lx1 + .034, ly, 2.68)], R=np.array([[0, 1.0, 0], [-1.0, 0, 0], [0, 0, 1.0]]))
    p.box(lx1 - .05, lx1 + .02, ly + .86, ly + .98, 1.0, 1.5, "bordlicht", "#58ff9a", .01)
    # red lamps on the tips
    for x, z in ((x0 + .3, GIRDER + 2.1), (x1 - .3, GIRDER + 2.1), (top[0], top[2] + 1.7)):
        p.ball((x, 0, z), .22, "knipper", "#ff2a1c", 14, 8)
    for s in (-1, 1):
        p.box(RAILS[0] - .75, RAILS[0] - .60, s * LEGY - .3, s * LEGY + .3, 3.4, 4.0, "bordlicht", "#ffd9a0", .02)
    if giraf:
        vlek(p)
        kop(p, top)
    return p


def vlek(p):
    """The patches of a giraffe on legs, ties and boom."""
    rng = np.random.default_rng(7)
    brown = "#9a5320"

    def patch(at, u, v, n, w, h):
        k = rng.integers(5, 7)
        a = np.sort(np.linspace(0, 2 * PI, k + 1)[:-1] + rng.uniform(-.25, .25, k))
        r = rng.uniform(.80, 1.05, k)
        o = np.column_stack([np.cos(a) * r * w, np.sin(a) * r * h])
        o = smooth(o, 3)
        u, v, n = (np.asarray(q, float) for q in (u, v, n))
        c = np.asarray(at, float) + n * .012
        P = c + o[:, :1] * u + o[:, 1:] * v
        T = np.array([(0, i, i + 1) for i in range(1, len(o) - 1)])
        nn = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]])
        T[(nn @ n) < 0] = T[(nn @ n) < 0][:, ::-1]
        p.add("lak", P, T, np.broadcast_to(n, (len(T), 3, 3)), None, brown)
    for x in RAILS:
        for s in (-1, 1):
            z = 3.9
            while z < GIRDER - .6:
                h = rng.uniform(.62, .95)
                for n, u, d in (((1, 0, 0), (0, 1, 0), .62), ((-1, 0, 0), (0, 1, 0), .62), ((0, 1, 0), (1, 0, 0), .72), ((0, -1, 0), (1, 0, 0), .72)):
                    j = rng.uniform(-.10, .10)
                    patch(np.array([x, s * LEGY, z + h + rng.uniform(-.25, .25)]) + np.array(n) * d + np.array(u) * j, u, (0, 0, 1), n, .44, h * .82)
                z += 2 * h + .28
    for s in (-1, 1):
        for x in np.arange(RAILS[0] + 1.5, RAILS[1] - .8, 1.55):
            patch((x + rng.uniform(-.1, .1), s * (LEGY + .42), 13.8), (1, 0, 0), (0, 0, 1), (0, s, 0), .58, .42)
        for x in np.r_[np.arange(-48.6, -40.5, 1.9), np.arange(-20.0, 26, 1.9)]:
            patch((x + rng.uniform(-.15, .15), s * 3.10, GIRDER + .95 + rng.uniform(-.12, .12)), (1, 0, 0), (0, 0, 1), (0, s, 0), .74, .62)


def kop(p, top):
    """Its head, high on top, looking out over the water."""
    y, b = "#f4b32e", "#9a5320"
    q = Part()
    blob = lambda x, yy, z, rx, ry, rz, c, m="lak", sg=22, rw=12: q.put(Part().ball((0, 0, 0), 1.0, m, c, sg, rw), [(x, yy, z)], scale=np.array([[rx, ry, rz]]))
    q.sweep([(.3, 0, -.6), (.0, 0, 1.0), (-.35, 0, 2.6)], circle(0, 0, .95, 20), "lak", y, up=(1, 0, 0), scale=np.array([1.25, 1.0, .92]))
    blob(-.75, 0, 3.4, 1.45, 1.10, 1.15, y)
    blob(-2.05, 0, 3.0, 1.15, .82, .78, "#fbe3ae")
    for s in (-1, 1):
        blob(-3.02, s * .30, 3.15, .10, .13, .11, "#6b3a18")
        blob(-1.25, s * .92, 3.85, .36, .26, .40, "#ffffff", "laknieuw")
        blob(-1.42, s * 1.12, 3.86, .20, .12, .24, "#1c2126", "gloss")
        blob(-1.50, s * 1.22, 3.96, .06, .03, .07, "#ffffff", "laknieuw")
        for k in range(4):
            a = .5 + k * .36
            q.cyl((-1.25 - .34 * math.cos(a), s * 1.05, 3.85 + .38 * math.sin(a)), (-1.25 - .58 * math.cos(a), s * 1.22, 3.85 + .62 * math.sin(a)), .035, "lak", "#1c2126", 6)
        q.cyl((-.35, s * .42, 4.3), (-.25, s * .52, 5.35), .13, "lak", y, 12)
        blob(-.25, s * .52, 5.45, .24, .24, .24, b)
        e = Part().ball((0, 0, 0), 1.0, "lak", y, 18, 10)
        q.put(e, [(.15, s * 1.45, 4.0)], R=rotx(-s * .35), scale=np.array([[.22, .72, .34]]))
        e = Part().ball((0, 0, 0), 1.0, "lak", "#f7c9a0", 18, 10)
        q.put(e, [(.0, s * 1.47, 3.99)], R=rotx(-s * .35), scale=np.array([[.12, .52, .22]]))
    a = np.linspace(.45, PI - .45, 11)
    q.pipe(np.column_stack([-2.35 - .62 * np.sin(a) * .9, .62 * np.cos(a), 2.72 - .10 * np.sin(a) * 0 + .10 * np.abs(np.cos(a)) * 2]), .045, "lak", "#6b3a18", 8)
    for (x, yy, z, r) in ((-.2, 1.0, 3.0, .34), (.35, .75, 3.6, .30), (.1, 1.0, 2.2, .30), (-.2, -1.0, 3.0, .34), (.35, -.75, 3.6, .30), (.1, -1.0, 2.2, .30)):
        blob(x, yy * .93, z, r, .16, r * 1.1, b)
    p.put(q, [(top[0], 0, top[2] + .9)], scale=1.35)


def kraankat():
    """The trolley with his cabin below it. z is measured from the ground, x 0 is where the cables hang; the water lies at -x."""
    p = Part()
    g = GIRDER + .56
    for s in (-1, 1):
        p.box(-2.6, 5.0, s * 2.02, s * 1.72, g - .06, g + .36, "lak", SUN, .03)
        for x in (-2.0, 2.0, 4.4):
            q = Part().lathe([(.05, -.09), (.26, -.09), (.26, -.05), (.22, -.04), (.22, .09), (.05, .09)], "steel", "#5d666c", 20)
            p.put(q, [(x, s * 2.16, g + .22)], R=rotx(PI / 2))
    for x in (-2.4, -.9, .9, 2.4, 4.8):
        p.box(x - .12, x + .12, -1.75, 1.75, g - .02, g + .30, "lak", SUN, .02)
    for sx in (-1, 1):
        for sy in (-1, 1):
            q = Part().lathe([(.05, -.05), (.34, -.05), (.30, 0), (.34, .05), (.05, .05)], "steel", "#5d666c", 22)
            p.put(q, [(sx * .9, sy * 1.55, g - .02)], R=rotx(PI / 2))
    p.box(-.7, .7, -.7, .7, g + .3, g + 1.0, "lak", "#3b4248", .04)
    # cabin: x 1.7 to 4.3, eyes at x 3.1, z 27.6 above the sea = 24.5 above the quay
    x0, x1, w, z0, z1 = 1.75, 4.45, 1.12, 23.05, 25.62
    for x in (x1 - .12, x0 + .75):
        for s in (-1, 1):
            p.cyl((x, s * .95, z1), (x, s * 1.6, g), .07, "lak", SUN, 10)
    p.box(x0 + .45, x1, -w, w, z0, z0 + .10, "lak", SUN, .02)
    p.box(x0 - .10, x1 + .10, -w - .10, w + .10, z1 - .12, z1 + .04, "lak", CREAM3, .03)
    for s in (-1, 1):
        p.cyl((x0 + .45, s * w, z0 + .05), (x0, s * w, z0 + .85), .04, "lak", SUN, 8)
        p.cyl((x0, s * w, z0 + .85), (x0, s * w, z1 - .1), .04, "lak", SUN, 8)
        p.box(x1 - .10, x1, s * w - .05, s * w + .05, z0, z1 - .1, "lak", SUN, .01)
        p.box(x0 + 1.45, x1, s * w - .025, s * w + .025, z0 + .1, z0 + 1.0, "lak", SUN, .01)
        p.cyl((x0 + 1.45, s * w, z0 + .1), (x0 + 1.45, s * w, z1 - .1), .03, "lak", SUN, 8)
    p.box(x1 - .05, x1, -w, w, z0, z1 - .1, "lak", CREAM3, .01)
    p.cyl((x0, -w, z0 + .85), (x0, w, z0 + .85), .03, "lak", SUN, 8)
    p.box(x1 - .95, x1 - .45, -.27, .27, z0 + .10, z0 + .55, "rubber", INK, .05)
    p.box(x1 - .50, x1 - .38, -.25, .25, z0 + .5, z0 + 1.25, "fabric", "#c8432c", .05)
    for s in (-1, 1):                                                    # a lever for each hand
        p.box(x0 + 1.15, x1 - .5, s * .52 - .11, s * .52 + .11, z0 + .1, z0 + .78, "lak", "#4b545a", .03)
        p.cyl((x0 + 1.35, s * .52, z0 + .78), (x0 + 1.28, s * .52, z0 + 1.0), .016, "steel", ALU, 8)
        p.ball((x0 + 1.275, s * .52, z0 + 1.02), .045, "gloss", "#ffb21e" if s > 0 else "#e4572e", 12, 8)
        for k in range(3):
            p.ball((x0 + 1.60 + k * .13, s * .52, z0 + .79), .022, "bordlicht", ("#58ff9a", "#ffd21e", "#ff5a3a")[k], 8, 5)
    return p


def kraangrijper():
    """The grab: it lies along y on top of a box; its underside is z 0."""
    p = Part()
    p.box(-.30, .30, -3.4, 3.4, .22, .72, "lak", SUN, .04)
    for s in (-1, 1):
        p.box(-.18, .18, s * 3.2, s * 5.95, .28, .62, "lak", "#d3d8db", .03)
        p.box(-1.22, 1.22, s * 5.88, s * 6.10, .16, .46, "lak", SUN, .03)
        for sx in (-1, 1):
            p.box(sx * 1.05, sx * 1.22, s * 5.92, s * 6.08, -.06, .2, "steel", "#6d767c", .01)
            p.boxes([[sx * 1.24 - .03, sx * 1.24 + .03, s * 5.6 - .16, s * 5.6 + .16, -.42, .30]], "lak", RED2, .02, roty(-sx * .16))
        p.box(-.9, .9, s * 1.55 - .16, s * 1.55 + .16, .70, .95, "lak", "#3b4248", .02)
        for sx in (-1, 1):
            q = Part().lathe([(.05, -.05), (.32, -.05), (.28, 0), (.32, .05), (.05, .05)], "steel", "#5d666c", 20)
            p.put(q, [(sx * .9, s * 1.55, 1.05)], R=rotx(PI / 2))
        p.box(-.36, .36, s * 2.4 - .2, s * 2.4 + .2, .70, .74, "lak", INK, 0)
        p.ball((0, s * 2.9, .78), .09, "bordlicht", "#58ff9a", 12, 7)
    p.box(-.55, .55, -1.5, 1.5, .72, 1.12, "lak", "#3b4248", .04)
    zwaai(p, 0, 0, 1.12)
    return p


def kraankabel():
    """The four falls of cable, one metre long: stretched to where the grab hangs."""
    p = Part()
    pts = [(sx * .9 + d, sy * 1.55) for sx in (-1, 1) for sy in (-1, 1) for d in (-.30, .30)]
    p.cyls([(x, y, 0) for x, y in pts], [(x, y, 1.0) for x, y in pts], .022, "rubber", "#2a2e33", 6, caps=False)
    return p


# ------------------------------------------------------------ the quay
def kademuur():
    """12.8 m of quay along y; the edge at x 0, the water at -x, z 0 the ground: a capping beam, sheet piles, tyres on chains, posts to rub along."""
    p = Part()
    p.box(-.75, .62, -6.4, 6.4, -.95, .012, "kadewand", "#c9c5b8", .06)
    p.box(-.78, -.70, -6.4, 6.4, -.12, .03, "steel", "#7b8388", .02)
    n = 16
    q = []
    for i in range(n):
        for u, v in ((0, 0), (.22, 0), (.36, .34), (.64, .34), (.78, 0)):
            q.append((-.32 - v, -6.4 + (i + u) * 12.8 / n))
    q.append((-.32, 6.4))
    p.wall(np.array(q)[::-1], -7.0, -.90, "roest", "#b98a6a", False, 20.)
    for y in (-3.2, 3.2):
        q = Part().lathe([(.62, -.17), (.86, -.17), (.98, -.10), (.98, .10), (.86, .17), (.62, .17), (.55, .10), (.55, -.10), (.62, -.17)], "rubber", "#1d1f21", 26)
        p.put(q, [(-.93, y, -1.65)], R=roty(PI / 2))
        for s in (-1, 1):
            p.pipe([(-.76, y + s * .34, -.20), (-.90, y + s * .40, -.60), (-.98, y + s * .55, -1.05)], .03, "steel", "#6d767c", 6)
        for s in (-1, 1):
            p.box(-1.02, -.74, y + s * 1.5 - .16, y + s * 1.5 + .16, -4.8, -.10, "pierhout", "#8d7a60", .04)
    return p


def bolder():
    p = Part()
    p.lathe([(.42, 0), (.42, .05), (.27, .10), (.22, .34), (.30, .46), (.37, .56), (.33, .66), (.16, .71), (.001, .72)], "lak", SUN, 26)
    p.lathe([(.225, .20), (.29, .22), (.225, .36)], "touw", "#ffffff", 22) if False else None
    for k in range(3):
        a = np.linspace(0, 2 * PI, 19)[:-1]
        p.pipe(np.column_stack([.27 * np.cos(a), .27 * np.sin(a), .16 + .055 * k + a * 0]), .032, "touw", "#ffffff", 7, True)
    p.box(-.5, .5, -.5, .5, -.05, .015, "steel", "#5d666c", .02)
    return p


def rail():
    """12 m of crane rail in its gutter, level with the ground, along y."""
    p = Part()
    p.box(-.20, .20, -6, 6, -.15, .010, "rubber", "#2b2d30", 0)
    p.box(-.055, .055, -6, 6, -.1, .035, "steel", "#aab1b6", .012)
    for s in (-1, 1):
        p.box(s * .20, s * .27, -6, 6, -.1, .016, "steel", "#737b80", .005)
    return p


# ------------------------------------------------------------ the hall that looks through things. The lane runs along y; one drives in at +y
SX, SY, SH = 4.6, 13.0, 9.6


def scanhal():
    p = Part()
    m, c1, c2 = "lak", "#f4efe2", SEA
    for s in (-1, 1):
        for a, b, z0, z1, col in ((-SY, SY, .9, 6.0, c1), (-SY, SY, 6.0, SH, c2)):
            profielplaat(p, [(s * SX, s * a * -1 if False else (a if s > 0 else b)), (s * SX, (b if s > 0 else a))], z0, z1, m, col, .34, .05)
        p.box(s * (SX - .16), s * (SX + .10), -SY, SY, 0, .9, "beton", "#cfcabd", .03)
        p.box(s * (SX - .02), s * (SX - .20), -SY, SY, .9, SH, m, "#59636a", 0)
        for y in np.linspace(-SY + .3, SY - .3, 6):
            p.box(s * (SX - .50), s * (SX - .20), y - .15, y + .15, 0, SH - .3, m, "#3d474e", .02)
        for y in (-7.8, -2.6, 2.6, 7.8):
            p.box(s * (SX + .06), s * (SX + .12), y - .9, y + .9, 4.2, 5.2, "darkglass", "#9cc6d2", .02)
    p.box(-SX - .35, SX + .35, -SY - .35, SY + .35, SH, SH + .32, m, SUN, .06)
    # the loft where the boxes go: a floor with a hatch over the lane
    p.box(-SX + .2, -1.5, -SY + .1, SY - .1, 5.45, 5.7, m, "#4d575e", 0)
    p.box(1.5, SX - .2, -SY + .1, SY - .1, 5.45, 5.7, m, "#4d575e", 0)
    for s in (-1, 1):
        p.box(-1.5, 1.5, s * (SY - .1), s * 7.0, 5.45, 5.7, m, "#4d575e", 0)
        p.box(s * 1.42, s * 1.5, -7.0, 7.0, 5.40, 5.75, m, SUN, 0)
        p.box(-1.5, 1.5, s * 6.92, s * 7.0, 5.40, 5.75, m, SUN, 0)
        p.box(s * 2.6 - .1, s * 2.6 + .1, -SY + .5, SY - .5, 5.32, 5.42, "lamp", "#eaf4ff", 0)
        # the frames of light he drives through
        for y in (-4.0, 0.0, 4.0):
            p.box(s * 2.55, s * 2.95, y - .3, y + .3, 0, 5.2, m, "#e9ecee", .05)
            p.box(s * 2.53, s * 2.55, y - .10, y + .10, .3, 5.0, "bordlicht", "#7dffb0", 0)
    for y in (-4.0, 0.0, 4.0):
        p.box(-2.95, 2.95, y - .3, y + .3, 5.0, 5.4, m, "#e9ecee", .05)
    # the two gates: a frame with stripes
    for e in (-1, 1):
        y = e * (SY + .02)
        for s in (-1, 1):
            p.box(s * 2.35, s * (SX + .1), y - .18, y + .18, 0, SH, m, c1, .03)
            for k in range(8):
                o = np.array([(0, 0), (.42, .42), (.42, .84), (0, .42)]) + [0, k * .62 + .1]
                q = Part()
                vlak(q, np.column_stack([o[:, 0] * 1.0, o[:, 1]]), 0, INK, m)
                p.put(q, [(s * 2.35 if s > 0 else -2.77, y + e * .186, 0)], R=np.array([[1.0, 0, 0], [0, e, 0], [0, 0, 1.0]])) if e > 0 else p.put(q, [(s * 2.35 + (.42 if s > 0 else 0) if s > 0 else -2.35, y - .186, 0)], PI)
        p.box(-2.35, 2.35, y - .18, y + .18, 5.0, SH, m, c1, .03)
        p.box(-2.9, 2.9, y + e * .18, y + e * .30, 5.05, 5.45, m, SUN, .02)
        for k in range(5):
            p.ball((-2.0 + k, y + e * .32, 5.25), .13, "bordlicht", "#ff5a3a" if e < 0 else "#58ff9a", 12, 7)
    # the screen above the way in, towards whoever comes from the south: 8.2 by 6.1 m, its middle at z 10.4
    y = SY + .5
    p.box(-4.35, 4.35, y - .25, y + .05, 7.05, 13.75, m, "#2b3238", .06)
    p.box(-4.10, 4.10, y + .05, y + .07, 7.30, 13.50, "bordlicht", "#06262f", 0)
    for k in range(-3, 4):
        p.box(k * 1.17 - .012, k * 1.17 + .012, y + .070, y + .074, 7.32, 13.48, "bordlicht", "#0d4654", 0)
    for k in range(5):
        p.box(-4.08, 4.08, y + .070, y + .074, 7.32 + 1.23 * (k + .5) - .012, 7.32 + 1.23 * (k + .5) + .012, "bordlicht", "#0d4654", 0)
    for s in (-1, 1):
        ibeam(p, (s * 3.4, y - .3, SH + .2), (s * 3.4, y - 3.4, SH + .2), .3, .2, .03, m, "#59636a")
        p.cyl((s * 3.4, y - .25, 13.0), (s * 3.4, y - 3.4, SH + .3), .09, m, "#59636a", 8)
    q = Part()
    words(q, "WAT ZIT ERIN?", 0, 0, 0, .86, CREAM3, .04, "bordlicht", 0)
    p.put(q, [(0, y + .08, 14.25)])
    p.box(-3.6, 3.6, y - .10, y + .06, 13.80, 14.72, m, SEA, .05)
    # its trays for wires, a fan, a door for the men
    p.box(SX + .1, SX + .7, -9.5, -7.8, .0, 1.9, m, "#8d969c", .03)
    p.box(SX + .05, SX + .13, 9.6, 10.6, 0, 2.1, m, RED2, .02)
    p.box(SX + .10, SX + .15, 9.7, 10.5, 1.3, 1.9, "darkglass", "#9cc6d2", .01)
    return p


def slierten():
    """Strips of rubber in the two gates: single sheets."""
    p = Part()
    for e in (-1, 1):
        for k in range(12):
            x = -2.3 + k * .385
            y = e * (SY - .25) + (.03 if k % 2 else -.03)
            z = np.linspace(5.0, 3.55, 5)
            P = np.stack([np.column_stack([z * 0 + x, z * 0 + y, z]), np.column_stack([z * 0 + x + .42, z * 0 + y, z])], 1)
            p.sheet(P, "rubber", SUN if k % 2 else "#3a4147", None, False, two=True)
    return p


def inhoudauto():
    """A car as the great scanner sees it, with somebody in it who waves. Size and origin as the other pictures (Inhoud...)."""
    from terminal import ell
    p = Part()
    m, y = "bordlicht", .02
    line = [(-.58, -.22), (-.56, -.05), (-.36, .0), (-.22, .20), (.12, .21), (.30, .01), (.54, -.05), (.58, -.22)]
    p.pipe([(x, y, z) for x, z in line], .013, m, "#58d8ff", 7)
    p.pipe([(-.58, y, -.22), (.58, y, -.22)], .013, m, "#58d8ff", 7)
    for x in (-.34, .34):
        a = np.linspace(0, 2 * PI, 19)[:-1]
        p.pipe(np.column_stack([x + .12 * np.cos(a), a * 0 + y + .01, -.24 + .12 * np.sin(a)]), .014, m, "#9fe4ff", 6, True)
        p.pipe(np.column_stack([x + .05 * np.cos(a), a * 0 + y + .01, -.24 + .05 * np.sin(a)]), .008, m, "#9fe4ff", 6, True)
    p.box(.30, .50, y, y + .012, -.17, -.07, m, "#ffb46a", .0)
    c = "#f2fff6"
    ell(p, (-.04, y + .012, .12), (.055, .008, .065), c, m, 16, 9)
    for s in (-1, 1):
        ell(p, (-.04 + s * .021, y + .022, .13), (.013, .006, .016), "#06222e", m, 9, 6)
    p.pipe([(-.05, y + .01, .05), (-.07, y + .01, -.13)], .011, m, c, 6)
    for k in range(4):
        p.pipe([(-.115 - .004 * k, y + .012, .02 - k * .032), (-.055, y + .012, .03 - k * .032), (.0 - .004 * k, y + .012, .02 - k * .032)], .006, m, c, 5)
    p.pipe([(-.05, y + .01, .035), (.05, y + .01, .02), (.13, y + .01, .05)], .009, m, c, 5)
    p.pipe([(-.05, y + .01, .035), (-.15, y + .01, .10), (-.13, y + .01, .27)], .009, m, c, 5)
    for k in range(4):
        p.pipe([(-.13, y + .01, .27), (-.17 + k * .028, y + .01, .335)], .006, m, c, 5)
    p.pipe([(-.07, y + .01, -.13), (.06, y + .01, -.10), (.13, y + .01, -.19)], .010, m, c, 5)
    return p


def slagboom():
    """The arm of the barrier: 5.6 m along +x from its pivot at z 1.05."""
    p = Part()
    for k in range(8):
        p.box(k * .7, k * .7 + .7, -.045, .045, -.075, .075, "laknieuw", "#e4572e" if k % 2 else "#ffffff", .01)
        if k > 1:
            p.ball((k * .7, .05, 0), .035, "bordlicht", "#ff3a2a", 8, 5)
    p.box(-.75, 0, -.09, .09, -.16, .16, "lak", "#3b4248", .03)
    return p


def slagboompaal():
    p = Part()
    p.box(-.20, .20, -.36, -.06, 0, 1.18, "laknieuw", SUN, .04)
    for k in range(3):
        p.box(-.205, .205, -.365, -.055, .18 + k * .30, .32 + k * .30, "laknieuw", INK, .04)
    zwaai(p, 0, -.21, 1.18)
    return p


def poortletters():
    """CONTAINERHAVEN, to stand on the edge of a box; read from +y."""
    p = Part()
    q = Part()
    words(q, "HAVEN", 0, 0, 0, 2.3, "#ffd9a0", .16, "bordlicht", 0)
    p.put(q, [(0, 0, 1.15)])
    q = Part()
    words(q, "HAVEN", 0, 0, 0, 2.3, "#ffd9a0", .16, "bordlicht", 0)
    p.put(q, [(0, -.16, 1.15)], PI)
    for x in (-4, -1.4, 1.4, 4):
        p.cyl((x, -.08, 0), (x, -.08, .5), .05, "lak", "#3b4248", 8)
    p.box(-5.2, 5.2, -.14, -.02, .10, .22, "lak", "#3b4248", .02)
    return p


# ------------------------------------------------------------ paint on the quay. Frame: x from the edge of the quay, y from the middle of the port
def verfkade():
    p = Part()
    z, m, W, Y = .012, "lijnkade", "#f5f3ea", "#f3b61f"
    strook(p, .85, 1.15, -214, 214, z, m, Y)                            # the edge
    for k in range(27):
        strook(p, 1.15, 1.75, -210 + k * 16, -209.4 + k * 16, z, m, Y)
    for x in (6.6, 14.2):                                                # the lane below the cranes
        lijn(p, [(x, -150), (x, 112)], .18, z, m, W, (4, 2))
    for x in (30.6, 37.4):
        lijn(p, [(x, -152), (x, 112)], .18, z, m, W, (4, 2))
    for y in (-140, -100, -30, 20, 84):
        pijl(p, 10.4, y, z + .001, PI / 2, 1.3, m, W)
    for y in (100, 60, 24, -52, -110):
        pijl(p, 34, y, z + .001, -PI / 2, 1.3, m, W)
    for k, y in enumerate((-58, -6)):                                    # where the lorry stands below its crane
        lijn(p, [(8.6, y - 7.4), (12.2, y - 7.4), (12.2, y + 9.4), (8.6, y + 9.4)], .16, z, m, Y, None, True)
        cijfers(p, str(k + 1), 10.4, y - 11.4, z + .001, 2.6, m, Y, PI / 2 * 0, 1.2)
    for x in (44, 64):                                                   # the rows of the carrier
        for y0, y1 in ((-126, -42), (22, 90)):
            for s in (-1, 1):
                lijn(p, [(x + s * 3.3, y0), (x + s * 3.3, y1)], .14, z, m, W)
            for y in np.arange(y0 + 6, y1, 14.0):
                lijn(p, [(x - 1.3, y - 6.2), (x + 1.3, y - 6.2), (x + 1.3, y + 6.2), (x - 1.3, y + 6.2)], .10, z, m, Y, None, True)
    for i, (x, y) in enumerate(((44, -132), (64, -132), (44, 98), (64, 98))):
        cijfers(p, "ABCD"[i], x, y, z, 3.6, m, W, 0, 1.0)
    # a crossing for people with footprints, from the gate to his crane
    for k in range(9):
        strook(p, 30.9 + k * .72, 31.3 + k * .72, 62.4, 66.0, z, m, W)
    for k in range(16):
        x = 29.0 - k * .56
        rond2(p, x, 64.2 + (.26 if k % 2 else -.26), .20, .11, z, m, Y)
        rond2(p, x - .22, 64.2 + (.26 if k % 2 else -.26), .09, .09, z, m, Y)
    lijn(p, [(19.6, 52.2), (19.6, 55.8)], .16, z, m, Y)
    # the road in from the gate
    for x in (54.5, 61.5):
        lijn(p, [(x, 212), (x, 118)], .18, z, m, W)
    lijn(p, [(58, 210), (58, 118)], .16, z, m, W, (3, 3))
    # The rows each in a colour of their own, worn by the wheels; so "the blue street" means something.
    for (x, y0, y1), col in zip(((44, -126, -42), (64, -126, -42), (44, 22, 90), (64, 22, 90)), ("#4f93c4", "#d8694c", "#e2b13f", "#5fa56b")):
        strook(p, x - 3.2, x + 3.2, y0, y1, z - .004, m, col)
    # The streets between the high stacks: a dashed line, and the name in letters as long as a car.
    for x, col, naam in ((86.3, "#3f86b8", "WALVIS STRAAT"), (102.8, "#c4587a", "OCTO STRAAT")):
        lijn(p, [(x, -192), (x, 88 if x > 90 else 52)], .16, z, m, W, (3, 3))
        for y in (-168, -60):
            strook(p, x - 1.5, x + 1.5, y - 11.5, y + 11.5, z + .003, m, col)
            cijfers(p, naam, x, y, z + .006, 1.9, m, W, PI / 2, 1.15)
    # For people a green way with footprints, from the gate past the ducks to the crossing and his crane.
    voetpad = np.array([(66.6, 209.), (66.6, 118.), (39.1, 118.), (39.1, 64.2)])
    lijn(p, voetpad, 2.2, z, m, "#5fa56b")
    for q in (voetpad + [(-1.2, 0), (-1.2, -1.2), (-1.2, -1.2), (-1.2, 0)], voetpad + [(1.2, 0), (1.2, 1.2), (1.2, 1.2), (1.2, 0)]):
        lijn(p, q, .10, z + .003, m, W)
    lengte = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(voetpad, axis=0), axis=1))])
    for k, s_ in enumerate(np.arange(1.2, lengte[-1] - 1, 1.1)):
        i = min(np.searchsorted(lengte, s_) - 1, 2)
        d = unit(voetpad[i + 1] - voetpad[i])
        c_ = voetpad[i] + d * (s_ - lengte[i]) + np.array([-d[1], d[0]]) * (.24 if k % 2 else -.24)
        for ver, rx, ry in ((0, .17, .10), (-.22, .08, .08)):
            a = np.linspace(0, 2 * PI, 13)[:-1]
            o = np.column_stack([ver + rx * np.cos(a), ry * np.sin(a)])
            flatten(p, c_ + np.outer(o[:, 0], d) + np.outer(o[:, 1], [-d[1], d[0]]), z + .003, m, W)
    # The three who sail on the boxes, as large as a tennis court: from the cranes and from the air he sees who lives here.
    def groot(wie, x, y, s_, op, kleur):
        """The animal flat on the ground; op: the way its head points up."""
        q = Part()
        dier(q, wie, 0., kleur)
        op = unit(np.array(op, float))
        naar = np.array([-op[1], op[0]])                                    # to the right of whoever reads it (seen from above, y to the south)
        for lijst in q.pack().mats.values():
            for P_, T_, N_, U_, C_ in lijst:
                G_ = np.column_stack([x + s_ * (P_[:, 0] * naar[0] + P_[:, 2] * op[0]), y + s_ * (P_[:, 0] * naar[1] + P_[:, 2] * op[1]), z + np.abs(P_[:, 1]) * 1.5])
                T_ = np.array(T_)
                k = np.cross(G_[T_[:, 1]] - G_[T_[:, 0]], G_[T_[:, 2]] - G_[T_[:, 0]])[:, 2] < 0
                T_[k] = T_[k][:, ::-1]
                N_ = np.zeros((len(T_), 3, 3))
                N_[..., 2] = 1
                C_ = np.array(C_)
                p.add(m, G_, T_, N_, None, C_)
    groot("walvis", 119.5, 38, 6.6, (1, 0), "#3f86b8")
    groot("octo", 119.5, -128, 7.6, (1, 0), "#c4587a")
    groot("zon", 42, 171, 4.4, (0, -1), "#e8a92c")
    # Where he steps out on a trip (his lorry stands at 34,-205): a road to drive round on, round a sea with the whale and the octopus, and a green way with footprints that leads
    # him past it, along the rows, to his crane.
    weg = rrect(34, 68, -199, -159, 11, 12)
    lijn(p, weg, 7., z - .004, m, "#74797f", None, True)
    for r in (-3.5, 3.5):
        lijn(p, rrect(34 - r, 68 + r, -199 - r, -159 + r, 11 + r, 12), .18, z + .001, m, W, None, True)
    lijn(p, weg, .16, z + .001, m, W, (2.4, 2.4), True)
    for x, y, h in ((35.7, -176, PI / 2), (52, -157.3, 0), (69.7, -181, -PI / 2), (50, -200.7, PI)):
        pijl(p, x, y, z + .002, h, 1.5, m, W)
    lijn(p, [(31.1, -213), (31.1, -203.4), (36.9, -203.4), (36.9, -213)], .16, z + .002, m, Y, None, True)      # the bay of the lorry
    for x in (30.6, 37.4):
        lijn(p, [(x, -155.3), (x, -152)], .18, z, m, W)
    flatten(p, rrect(41.4, 63.6, -194.4, -163.6, 7, 10), z - .004, m, "#93c9e6")
    lijn(p, rrect(41.4, 63.6, -194.4, -163.6, 7, 10), .30, z, m, "#f4e2b0", None, True)                          # a beach round it
    groot("walvis", 52.3, -185.5, 3.7, (0, 1), "#2f7fb8")
    groot("octo", 52.6, -170.4, 3.7, (0, 1), "#c4587a")
    for i, (x, y) in enumerate(((45.4, -190.6), (57.2, -191.4), (46.0, -178.4), (59.4, -177.2), (51.6, -177.6), (45.2, -168.2), (60.4, -168.4), (52.4, -192.4))):      # waves: three humps
        b_ = np.linspace(0, 1, 25)
        lijn(p, np.column_stack([x + 2.6 * (b_ - .5), y - .34 * np.abs(np.sin(b_ * 3 * PI))]), .15, z, m, W if i % 2 else "#d9eef7")
    for x, y, r in ((56.6, -180.2, .34), (57.6, -178.9, .24), (56.9, -178.0, .17), (47.4, -174.4, .28), (46.6, -173.2, .19)):
        lijn(p, boogje(x, y, r, 0, 2 * PI, 17), .07, z, m, W)
    groen = np.array([(39.1, -209.), (39.1, 62.)])
    lijn(p, groen, 2.2, z + .002, m, "#5fa56b")
    for h in (-1.2, 1.2):
        lijn(p, groen + [(h, 0)], .10, z + .005, m, W)
    for y0 in (-199, -159):                                              # where it crosses the road: broad white stripes
        for k in range(7):
            strook(p, 37.7, 40.5, y0 - 3.1 + k * .94, y0 - 2.6 + k * .94, z + .006, m, W)
    for k, y in enumerate(np.arange(-208, 61, 1.1)):
        if min(abs(y + 199), abs(y + 159)) < 3.6:
            continue
        for ver, rx, ry in ((0, .10, .17), (-.22, .08, .08)):
            rond2(p, 39.1 + (.24 if k % 2 else -.24), y + ver, rx, ry, z + .005, m, W)
    # and somebody small who came out of the water, walked along with him for a while and went back in
    eend = np.vstack([np.column_stack([np.linspace(3., 40.6, 48), -146 + 2.2 * np.sin(np.linspace(0, 5, 48))]), np.column_stack([np.full(34, 40.9), np.linspace(-145, -119, 34)]), np.column_stack([np.linspace(40., 3., 47), -116 + 1.6 * np.sin(np.linspace(0, 6, 47))])])
    for k in range(1, len(eend) - 1):
        d = unit(eend[k + 1] - eend[k - 1])
        n_ = np.array([-d[1], d[0]])
        c_ = eend[k] + n_ * (.13 if k % 2 else -.13)
        for h in (-.55, 0, .55):
            q = d * math.cos(h) + n_ * math.sin(h)
            w_ = np.array([-q[1], q[0]]) * .028
            flatten(p, [c_ - w_, c_ + q * .24 - w_ * .5, c_ + q * .24 + w_ * .5, c_ + w_], z + .006, m, "#e8872a")
    # a square to play on, beside the gate: hopscotch and a big compass rose
    for k in range(8):
        n = (1, 2, 1, 2, 1, 2, 1, 1)[k]
        for j in range(n):
            x = 92 + (j - (n - 1) / 2) * 1.1
            y = 176 - k * 1.05
            lijn(p, [(x - .5, y - .5), (x + .5, y - .5), (x + .5, y + .5), (x - .5, y + .5)], .08, z, m, W, None, True)
            cijfers(p, str(1 + sum((1, 2, 1, 2, 1, 2, 1, 1)[:k]) + j), x, y, z, .62, m, ("#ffb21e", "#58c4ff", "#ff7f9a")[(k + j) % 3], PI, 1.0)
    for k in range(8):
        a = k * PI / 4
        r = 4.2 if k % 2 == 0 else 2.5
        c, s = math.cos(a), math.sin(a)
        for h in (-1, 1):
            flatten(p, [(76 + r * c, 170 + r * s), (76 + .95 * math.cos(a + h * PI / 8), 170 + .95 * math.sin(a + h * PI / 8)), (76, 170)], z, m, (W if h > 0 else "#2f7fd0"))
    lijn(p, boogje(76, 170, 4.6, 0, 2 * PI, 49), .16, z, m, W)
    cijfers(p, "N", 76, 164.4, z, 1.1, m, W, 0)
    return p


def rond2(p, x, y, rx, ry, z, m, col):
    a = np.linspace(0, 2 * PI, 15)[:-1]
    flatten(p, np.column_stack([x + rx * np.cos(a), y + ry * np.sin(a)]), z, m, col)


from veld import pijl
loose("KadeTrap", "KadeTrapKort", "Koker", "BakDeurL", "Slierten", "BakHol", "BakDeur", "InhoudAuto", "KraanKabel", "Kademuur", "Scanhal", "Bak0", "Bak1", "Bak2", "Bak3", "BakKoel", "BakTank", "Trekwagen", "Heftruck", "Straddle", "KraanKat", "Kraan", "KraanGiraf", "KraanGrijper", "Bolder", "PoortLetters")


def bouw():
    return dict(Bak0=lambda: bak("walvis", "WALVIS"), Bak1=lambda: bak("octo", "OCTO LIJN"), Bak2=lambda: bak("olifant", "OLIFANT & CO"), Bak3=lambda: bak("zon", "NOORDERZON"),
                BakKoel=lambda: bak("octo", "IJSKOUD", koel=True, mat="laknieuw", col="#f3f5f4", tekst="#2f8fc8"), BakTank=baktank, BakHol=lambda: bak("olifant", "SPEELGOED", hollow=True, doors=False), BakDeur=bakdeur, BakDeurL=bakdeurlinks, KadeTrap=kadetrap, KadeTrapKort=lambda: kadetrap(True), Koker=koker,
                Trekwagen=trekwagen, Straddle=straddle, Heftruck=heftruck, Kraan=kraan, KraanGiraf=lambda: kraan(True), KraanKat=kraankat, KraanGrijper=kraangrijper, KraanKabel=kraankabel,
                Kademuur=kademuur, Bolder=bolder, KraanRail=rail, Scanhal=scanhal, Slierten=slierten, InhoudAuto=inhoudauto, Slagboom=slagboom, SlagboomPaal=slagboompaal, PoortLetters=poortletters,
                VerfKade=verfkade)


def foto(obs, out, put):
    def kleur(ob, c):
        ob.color = (*rgb(c)[:3], 1)
        return ob
    for k in range(4):
        put("Bak%d" % k, 0, k * 3.4 - 12)
        put("Bak%d" % ((k + 1) % 4), 13.0, k * 3.4 - 12, 0 if k % 2 else 2.62)
    put("BakKoel", 0, 2.6)
    put("BakTank", 0, 6)
    put("BakHol", -14, 0)
    for s in (-1, 1):
        put("BakDeur", -14 + 6.08, s * 1.095, 0, PI / 2 * 1.1 if s < 0 else -PI / 2 * 1.1)
    put("Trekwagen", 0, 12)
    put("Bak0", -4.15, 12, 1.38)
    put("Straddle", 14, 12)
    put("Bak1", 14, 12, 2.9)
    put("Heftruck", 8, 7.6)
    put("Bolder", 9, 9.4)
    put("Slagboom", 6, 16.5, 1.05)
    put("SlagboomPaal", 6, 16.5)
    put("Kraan", 0, 60)
    put("KraanGiraf", 0, 84)
    for y, o, h in ((60, 13, 14.0), (84, 20, 10)):
        put("KraanKat", -10 - o, y)
        put("KraanGrijper", -10 - o, y, h)
        c = put("KraanKabel", -10 - o, y, h + 1.05)
        c.scale = (1, 1, 29.4 - h - 1.05)
    put("Bak2", -30, 84, 10 - 2.59, PI / 2)
    put("Scanhal", 46, 20)
    put("Slierten", 46, 20)
    b = put("InhoudAuto", 46, 20 + 13.58, 10.4)
    b.scale = (5.8, 5.8, 5.8)
    for k in range(4):
        put("Kademuur", -10, 41 + 12.8 * k)
        for x in (-6.6, 7.4):
            put("KraanRail", x, 40 + 12 * k)
    to_blender(Part().box(-9.4, 120, -90, 140, -.2, -.01, "stone", "#8f9190", 0), "grond", material)
    to_blender(Part().box(-200, -9.4, -90, 140, -3.6, -3.4, "stone", "#2f6f80", 0), "water", material)
    put("Koker", 60 - 78, 60 - 100)
    for k, h in enumerate((1, 2, 3)):
        for j in range(h):
            put("Bak%d" % (k + 1), 60 - 78 + 78, 118.8 - 12.35 * k + 60 - 100, j * BH, PI / 2)
    stage(0)
    beeld(out / "k9.png", (60 - 78 + 60, 60 - 100 + 122, 4.0), (60 - 78 + 74, 60 - 100 + 100, 4), 22)
    beeld(out / "k1.png", (12, 22, 5.0), (0, 4, 1.8), 26)
    beeld(out / "k2.png", (-3.6, 3.6, 1.6), (-14, 0, 1.3), 26)
    beeld(out / "k3.png", (34, 118, 3.0), (-12, 70, 20), 20)
    beeld(out / "k4.png", (-29, 79, 46), (-6, 84, 54), 24)
    beeld(out / "k5.png", (42, 56, 3.0), (46, 32, 7), 24)
    beeld(out / "k6.png", (20, 20, 5), (12, 11, 5), 20)
    beeld(out / "k7.png", (-6.6, 80, 24.6), (-30, 84, 8), 18)
    beeld(out / "k8.png", (7.5, 17.5, 1.8), (-.5, 12, 1.8), 24)


if __name__ == "__main__":
    go(bouw(), foto)
