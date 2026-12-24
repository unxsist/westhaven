"""The great lamps he aims himself, and the pictures they throw on the clouds. The lamp is a bear with one eye: a foot, a fork that turns with him on the
saddle, the head that nods, the glass that burns, the wheel with eight little pictures. The pictures are drawings of light, one unit from the middle to the rim.
  blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P schijn.py -- [--only A,B] [--foto DIR]
Metres; the head looks along +x and its axle is the origin; a picture stands upright and is seen by whoever looks along +x. The numbers are those of IslandSchijn.h."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *

GEEL, ORANJE, ROOD, ZEE, NACHT, ROOM, WIT, ROZE, INKT = "#ffc62b", "#ff8a2b", "#e2362b", "#2b86c5", "#17386b", "#ffe9b8", "#f8f5ec", "#ff8fb0", "#1c2126"
AXLE, STEP, BEHIND, ZIT = 1.62, .20, 1.40, .60
basis_plek.OWN.update(wolkbeeld=None, wolkstraal=None)
LOOSE.update(("wolkbeeld", "wolkstraal"))
import kant as _kant
_kant.TWEE = set(_kant.TWEE) | {"wolkbeeld", "wolkstraal"}
OP = np.array([[0, 0, 1], [1, 0, 0], [0, 1, 0]], float)            # a drawing (right, up) stands upright: right is +y, up is +z


# ---------------------------------------------------------------- drawing with light
def rond(pts, n=8):
    """A closed line through the points, rounded."""
    q = np.asarray(pts, float)
    out = []
    for i in range(len(q)):
        a, b, c, d = q[i - 1], q[i], q[(i + 1) % len(q)], q[(i + 2) % len(q)]
        for t in np.arange(n) / n:
            out.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return np.array(out)


def lijnig(pts, n=8):
    """An open line through the points, rounded."""
    q = np.asarray(pts, float)
    q = np.vstack([2 * q[0] - q[1], q, 2 * q[-1] - q[-2]])
    out = [.5 * (2 * q[i] + (q[i + 1] - q[i - 1]) * t + (2 * q[i - 1] - 5 * q[i] + 4 * q[i + 1] - q[i + 2]) * t * t + (3 * q[i] - q[i - 1] - 3 * q[i + 1] + q[i + 2]) * t ** 3)
           for i in range(1, len(q) - 2) for t in np.arange(n) / n]
    return np.array(out + [q[-2]])


def ovaal(x, y, rx, ry, turn=0., n=40):
    a = np.arange(n) * 2 * PI / n
    u, v = rx * np.cos(a), ry * np.sin(a)
    return np.column_stack([x + u * math.cos(turn) - v * math.sin(turn), y + u * math.sin(turn) + v * math.cos(turn)])


def buiten(o):
    """The way out at every point of a closed outline."""
    d = unit(np.roll(o, -1, 0) - np.roll(o, 1, 0))
    n = np.column_stack([d[:, 1], -d[:, 0]])
    A = np.sum(o[:, 0] * np.roll(o[:, 1], -1) - np.roll(o[:, 0], -1) * o[:, 1])
    return n if A > 0 else -n


class Licht:
    """Everything adds up, as light does. How bright: in u (0 full, 1 nothing)."""
    def __init__(self):
        self.p = Part()

    def vul(self, o, col, much=.4):
        from mathutils.geometry import tessellate_polygon
        from mathutils import Vector
        o = np.asarray(o, float)
        t = np.array(tessellate_polygon([[Vector((x, y, 0)) for x, y in o]]))
        U = np.zeros((len(t), 3, 2))
        U[..., 0] = 1 - much
        self.p.add("wolkbeeld", np.column_stack([o, np.zeros(len(o))]), t, np.broadcast_to(np.array([0, 0, 1.]), (len(t), 3, 3)), U, col)
        return self

    def lint(self, rijen, u, col, loop):
        P = np.stack([np.column_stack([r, np.zeros(len(r))]) for r in rijen], 1)
        uv = np.zeros(P.shape[:2] + (2,))
        uv[..., 0] = np.asarray(u)[None]
        self.p.sheet(P, "wolkbeeld", col, uv, False, loop)
        return self

    def gloed(self, o, col, w=.16, much=.5):
        o, n = np.asarray(o, float), buiten(np.asarray(o, float))
        f = np.array([0, .25, .6, 1.])
        return self.lint([o + n * w * k for k in f], 1 - much * (1 - f) ** 2, col, True)

    def rand(self, o, col, w=.034, much=1.):
        """The bright line round it: soft on both sides."""
        o, n = np.asarray(o, float), buiten(np.asarray(o, float))
        return self.lint([o + n * w * k for k in (-1, -.35, .35, 1)], [1, 1 - much, 1 - much, 1], col, True)

    def streek(self, path, col, w=.034, much=1.):
        q = np.asarray(path, float)
        d = unit(np.gradient(q, axis=0))
        n = np.column_stack([-d[:, 1], d[:, 0]])
        e = np.sin(np.linspace(0, 1, len(q)) * PI)[:, None] ** .35
        return self.lint([q + n * w * k * e for k in (-1, -.35, .35, 1)], [1, 1 - much, 1 - much, 1], col, False)

    def vorm(self, o, col, line=None, fill=.34):
        return self.gloed(o, col).vul(o, col, fill).rand(o, line or col)

    def klaar(self):
        return Part().put(self.p, R=OP)


def oog(l, x, y, r=.075, col=WIT):
    l.vul(ovaal(x, y, r, r * 1.25), col, .95)
    l.gloed(ovaal(x, y, r, r * 1.25), col, r * .8, .4)


def walvis():
    l = Licht()
    B = "#48b4ff"
    lijf = rond([(.92, -.10), (.84, .22), (.50, .43), (.05, .44), (-.36, .20), (-.62, .10), (-.78, .30), (-1.00, .46), (-.92, .18), (-.96, -.10), (-.74, -.02), (-.52, -.20), (-.20, -.42), (.30, -.50), (.72, -.40)])
    l.vorm(lijf, B, "#a8e2ff")
    l.vul(rond([(.90, -.12), (.70, -.38), (.30, -.48), (-.16, -.42), (.20, -.24), (.60, -.16)]), "#d8f4ff", .40)
    for k in range(3):
        l.streek(lijnig([(.60 - .24 * k, -.21 - .03 * k), (.46 - .24 * k, -.34 - .02 * k), (.26 - .24 * k, -.42)]), "#a8e2ff", .016, .7)
    l.rand(rond([(.24, -.20), (.10, -.52), (-.16, -.66), (-.10, -.36), (.02, -.16)]), "#a8e2ff", .026)
    oog(l, .62, .06)
    l.streek(lijnig([(.90, -.08), (.78, -.14), (.66, -.12), (.58, -.05)]), "#ffffff", .024)
    for s in (-1, 1):
        l.streek(lijnig([(.34, .52), (.34 + .05 * s, .74), (.34 + .20 * s, .90), (.34 + .38 * s, .80)]), "#e8fbff", .040)
    for x, y in ((.34, .98), (.04, .66), (.66, .64)):
        l.vul(ovaal(x, y, .036, .05), "#e8fbff", .9)
    return l.klaar()


def ster():
    l = Licht()
    o = []
    for k in range(10):
        a, r = PI / 2 + k * PI / 5, .98 if k % 2 == 0 else .52
        o.append((r * math.cos(a), r * math.sin(a) - .06))
    q = np.asarray(o)
    o = np.concatenate([[q[i] * .86 + q[i - 1] * .14, q[i], q[i] * .86 + q[(i + 1) % 10] * .14] for i in range(10)])
    l.vorm(rond(o, 4), "#ffc21a", "#fff0a0", .42)
    for s in (-1, 1):
        oog(l, .17 * s, .10)
        l.vul(ovaal(.32 * s, -.09, .075, .05), "#ff7a5a", .7)
    l.streek(lijnig([(-.19, -.10), (-.10, -.21), (0, -.24), (.10, -.21), (.19, -.10)]), "#ffffff", .032)
    return l.klaar()


def hart():
    l = Licht()
    t = np.linspace(0, 2 * PI, 61)[:-1]
    h = np.column_stack([16 * np.sin(t) ** 3, 13 * np.cos(t) - 5 * np.cos(2 * t) - 2 * np.cos(3 * t) - np.cos(4 * t)]) / 17.4 + (0, .10)
    l.vorm(h, "#ff3f78", "#ffb0cc", .46)
    l.rand((h - (0, .06)) * .72 + (0, .06), "#ff8fb0", .022, .7)
    l.streek(lijnig([(-.66, .30), (-.60, .50), (-.42, .60)]), "#ffffff", .045)
    return l.klaar()


def raket():
    l = Licht()
    c, s = math.cos(-.55), math.sin(-.55)
    T = lambda o: np.asarray(o, float) @ np.array([[c, s], [-s, c]])
    l.vorm(T(rond([(0, .98), (.20, .72), (.30, .34), (.29, -.16), (.22, -.46), (-.22, -.46), (-.29, -.16), (-.30, .34), (-.20, .72)])), "#dfeaff", "#ffffff", .32)
    l.vul(T(rond([(0, .98), (.20, .72), (.25, .56), (0, .50), (-.25, .56), (-.20, .72)])), "#ff4a3a", .8)
    for k in (-1, 1):
        l.vorm(T(rond([(.29 * k, -.02), (.54 * k, -.28), (.56 * k, -.62), (.38 * k, -.50), (.24 * k, -.42)])), "#ff4a3a", "#ffa090", .5)
    l.rand(T(ovaal(0, .18, .145, .145)), "#7fd8ff", .034)
    l.vul(T(ovaal(0, .18, .13, .13)), "#48b4ff", .6)
    l.vorm(T(rond([(.17, -.50), (.20, -.72), (.08, -.86), (0, -1.02), (-.08, -.86), (-.20, -.72), (-.17, -.50)])), "#ff9a1a", "#ffe07a", .7)
    l.vul(T(rond([(.08, -.52), (.09, -.66), (0, -.80), (-.09, -.66), (-.08, -.52)])), "#fff6c0", .8)
    for x, y in ((-.78, .62), (.84, -.10), (-.62, -.02), (.74, -.70)):
        for a in (0, PI / 2):
            l.streek([(x + .09 * math.cos(a) * f, y + .09 * math.sin(a) * f) for f in np.linspace(-1, 1, 7)], "#ffffff", .022)
    return l.klaar()


def hond():
    l = Licht()
    G = "#ffb55a"
    kop = rond([(0, .66), (.36, .60), (.56, .32), (.56, -.04), (.42, -.40), (.18, -.62), (-.18, -.62), (-.42, -.40), (-.56, -.04), (-.56, .32), (-.36, .60)])
    l.vorm(kop, G, "#ffe0ae", .34)
    for s in (-1, 1):
        l.vorm(rond([(.34 * s, .64), (.62 * s, .66), (.88 * s, .30), (.90 * s, -.14), (.72 * s, -.30), (.58 * s, -.02), (.54 * s, .34)]), "#c8722a", "#ffc080", .5)
        oog(l, .22 * s, .16, .085)
    l.vul(rond([(0, .02), (.26, -.10), (.30, -.36), (.12, -.52), (-.12, -.52), (-.30, -.36), (-.26, -.10)]), "#fff4e0", .5)
    l.vul(rond([(-.12, -.04), (0, 0), (.12, -.04), (.06, -.15), (0, -.18), (-.06, -.15)], 5), "#ffffff", .9)
    l.streek(lijnig([(0, -.18), (-.02, -.28), (-.14, -.34), (-.24, -.26)]), "#ffffff", .024)
    l.streek(lijnig([(0, -.18), (.02, -.28), (.14, -.34), (.24, -.26)]), "#ffffff", .024)
    l.vorm(rond([(-.08, -.34), (.08, -.34), (.10, -.56), (0, -.70), (-.10, -.56)]), "#ff5f86", "#ffb0cc", .8)
    return l.klaar()


def dino():
    l = Licht()
    B = "#5fe07a"
    lijf = rond([(.98, .68), (.94, .84), (.72, .92), (.54, .80), (.50, .48), (.44, .16), (.20, .12), (-.10, .16), (-.38, .02), (-.66, -.24), (-1.0, -.34), (-.70, -.44), (-.44, -.40), (-.42, -.78), (-.20, -.80), (-.16, -.44), (.16, -.44),
                 (.18, -.80), (.42, -.78), (.46, -.36), (.66, -.06), (.74, .40), (.76, .60), (.88, .58)])
    l.vorm(lijf, B, "#c8ffce", .36)
    for x, y, r in ((-.24, -.04, .07), (.02, -.02, .09), (.26, -.10, .07), (-.06, -.24, .06), (.58, .22, .05), (-.46, -.20, .05)):
        l.vul(ovaal(x, y, r, r), "#fff09a", .6)
    oog(l, .74, .76, .052)
    l.streek(lijnig([(.96, .66), (.88, .64), (.80, .67)]), "#ffffff", .020)
    for k in range(7):
        a = np.array([(.46, .58), (.40, .34), (.26, .16), (.02, .18), (-.22, .15), (-.44, .02), (-.64, -.16)][k])
        n = np.array([(-1, .15), (-.9, .4), (-.3, 1), (.05, 1), (-.25, 1), (-.45, .9), (-.5, .9)][k], float)
        n /= np.linalg.norm(n)
        d = np.array([n[1], -n[0]])
        l.vorm(rond([a - d * .075, a + n * .15, a + d * .075], 4), "#ff9a3a", "#ffd9a0", .7)
    return l.klaar()


def octo():
    l = Licht()
    P = "#b06bff"
    kop = rond([(0, .92), (.36, .82), (.54, .50), (.48, .16), (.34, -.04), (-.34, -.04), (-.48, .16), (-.54, .50), (-.36, .82)])
    l.vorm(kop, P, "#e2c4ff", .38)
    for k in range(6):
        s = (k - 2.5) / 2.5
        x = .32 * s
        tip = .92 * s
        q = lijnig([(x, .02), (x + .10 * s, -.24), (tip * .72, -.46 - .10 * (1 - abs(s))), (tip * .80, -.72 - .10 * (1 - abs(s))), (tip * .98, -.76 - .06 * (k % 2)), (tip * 1.06, -.58)], 7)
        l.streek(q, P, .090, .45)
        l.streek(q, "#e2c4ff", .030, .9)
    for s in (-1, 1):
        oog(l, .19 * s, .44, .10)
        l.vul(ovaal(.34 * s, .22, .07, .05), "#ff7aa8", .7)
    l.streek(lijnig([(-.14, .22), (-.07, .14), (0, .12), (.07, .14), (.14, .22)]), "#ffffff", .028)
    return l.klaar()


def kroon():
    l = Licht()
    G = "#ffc21a"
    o = [(-.74, -.52), (-.90, .36), (-.70, .22), (-.46, .02), (-.30, .34), (0, .72), (.30, .34), (.46, .02), (.70, .22), (.90, .36), (.74, -.52), (.36, -.60), (0, -.62), (-.36, -.60)]
    l.vorm(np.asarray(o), G, "#fff0a0", .40)
    l.streek(lijnig([(-.76, -.30), (-.36, -.38), (0, -.40), (.36, -.38), (.76, -.30)]), "#fff0a0", .028)
    for x, y, r, c in ((-.92, .46, .085, "#ff4a6a"), (0, .84, .10, "#48b4ff"), (.92, .46, .085, "#5fe07a")):
        l.vorm(ovaal(x, y, r, r), c, "#ffffff", .7)
    for x, c in ((-.42, "#48b4ff"), (0, "#ff4a6a"), (.42, "#b06bff")):
        l.vorm(np.array([(x, -.02 - .10 * (x == 0)), (x + .10, -.17), (x, -.32), (x - .10, -.17)]) + (0, .02), c, "#ffffff", .7)
    return l.klaar()


BEELDEN = [walvis, ster, hart, raket, hond, dino, octo, kroon]
TINT = ["#48b4ff", "#ffc21a", "#ff3f78", "#dfeaff", "#ffb55a", "#5fe07a", "#b06bff", "#ff9a1a"]


def straal():
    """The beam: one metre long, 1 wide at its end, that the game stretches. Along u its length."""
    p = Part()
    n = 40
    a = np.arange(n + 1) * 2 * PI / n
    h = np.array([0, .04, .12, .25, .45, .7, 1.])
    r = .05 + .95 * h
    P = np.stack([np.broadcast_to(h[None], (n + 1, len(h))), np.cos(a)[:, None] * r[None], np.sin(a)[:, None] * r[None]], 2)
    return p.sheet(P, "wolkstraal", WIT, np.stack([np.broadcast_to(h[None], (n + 1, len(h))), np.broadcast_to((a / (2 * PI))[:, None], (n + 1, len(h)))], 2), True)


# ---------------------------------------------------------------- the lamp
def liggend(prof, mat, col, n=44):
    """A lathe round the x axis: (radius, along)."""
    return Part().lathe(prof, mat, col, n)


def voet():
    p = Part()

    def plaat(half, r, z0, z1, mat, col):
        q = []
        for cx, cy, a0 in ((half - r, half - r, 0), (r - half, half - r, PI / 2), (r - half, r - half, PI), (half - r, r - half, 1.5 * PI)):
            q += [(cx + r * math.cos(a0 + t), cy + r * math.sin(a0 + t)) for t in np.linspace(0, PI / 2, 9)]
        p.prism(q, z0, z1, mat, col)
    plaat(1.95, .60, 0, .12, "steenrond", "#a9a497")
    plaat(1.86, .55, .12, STEP, "laknieuw", NACHT)
    # a yellow star of rays on the floor, and dots of light round it
    for k in range(16):
        a, b = 2 * PI * k / 16, PI / 16 * .52
        flatten(p, [(1.06 * math.cos(a - b), 1.06 * math.sin(a - b)), (1.62 * math.cos(a), 1.62 * math.sin(a)), (1.06 * math.cos(a + b), 1.06 * math.sin(a + b))], STEP + .003, "laknieuw", GEEL if k % 2 else ORANJE)
    for sx in (-1, 1):
        for sy in (-1, 1):
            p.lathe([(.09, STEP - .01), (.085, STEP + .03), (.05, STEP + .055), (.001, STEP + .06)], "bordlicht", "#ffd9a0", 16, (sx * 1.52, sy * 1.52, 0))
    p.lathe([(1.02, STEP - .02), (1.0, STEP + .06), (.90, STEP + .09), (.001, STEP + .09)], "staal", "#b8bec2", 44)
    return p


def vork():
    """What turns with him: the table, the two arms, the saddle behind it and the little wheel in his hands."""
    p = Part()
    p.lathe([(.86, STEP + .08), (.86, STEP + .17), (.80, STEP + .20), (.001, STEP + .20)], "laknieuw", ROOD, 40)
    p.box(-.24, .24, -1.08, 1.08, STEP + .16, STEP + .32, "laknieuw", ZEE, .05)
    for s in (-1, 1):
        o = [(-.30, STEP + .24), (.30, STEP + .24), (.17, AXLE), (.10, AXLE + .16), (-.10, AXLE + .16), (-.17, AXLE)]
        g = Part().prism(o, -.055, .055, "laknieuw", ZEE)
        p.put(g, [(0, s * 1.00, 0)], R=rotx(PI / 2))
        p.cyl((0, s * .90, AXLE), (0, s * 1.10, AXLE), .15, "goud", "#ffffff", 22)
        p.ball((0, s * 1.11, AXLE), .09, "laknieuw", ROOD, 14, 8)
        for z in (.75, 1.15):
            p.cyl((0, s * 1.05, z), (0, s * 1.066, z), .07, "laknieuw", WIT, 16)
    # the saddle on a curved arm
    p.pipe([(-.30, 0, STEP + .22), (-.80, 0, STEP + .16), (-1.22, 0, STEP + .20), (-1.38, 0, ZIT + .02)], .055, "laknieuw", ROOD, 10)
    p.lathe([(.001, -.04), (.20, -.03), (.27, .02), (.26, .055), (.17, .02), (.001, .005)], "laknieuw", GEEL, 26, (-BEHIND, 0, ZIT))
    r = np.linspace(PI * .62, PI * 1.38, 9)
    p.sheet(np.stack([np.column_stack([-BEHIND + .27 * np.cos(r), .27 * np.sin(r), np.full(9, ZIT + h)]) * (1, 1, 1) + ((-.05 * k, 0, 0)) for k, h in enumerate((.03, .11, .19))]), "laknieuw", GEEL, None, True, False, False, False, True)
    # the little wheel before him
    p.pipe([(-.26, 0, STEP + .26), (-.62, 0, .82), (-.92, 0, 1.02)], .035, "staal", "#b8bec2", 8)
    c, w = np.array([-.95, 0, 1.04]), unit(np.array([-.72, 0, .70]))
    v = np.cross(w, [0, 1, 0])
    a = np.arange(24) * 2 * PI / 24
    p.pipe(c + .19 * (np.cos(a)[:, None] * np.array([0, 1, 0]) + np.sin(a)[:, None] * v), .022, "rubber", "#22262a", 8, loop=True)
    for k in range(3):
        t = PI / 2 + k * 2 * PI / 3
        p.cyl(tuple(c), tuple(c + .185 * (math.cos(t) * np.array([0, 1, 0]) + math.sin(t) * v)), .014, "staal", "#b8bec2", 6)
    p.ball(tuple(c), .045, "goud", "#ffffff", 12, 6)
    return p


def kop():
    """The head: a drum with a snout of a rim, round ears, a red eyelid and a smile. Its eye is the lamp."""
    p = Part()
    q = liggend([(.001, -.66), (.34, -.64), (.60, -.48), (.73, -.16), (.76, .20), (.76, .44), (.86, .48), (.87, .56), (.86, .64), (.74, .65), (.70, .48)], "laknieuw", GEEL)
    q.lathe([(.71, .50), (.36, .56), (.001, .58)], "darkglass", "#22303a", 40)
    for z in (-.06, .10):
        q.lathe([(.745 + .02 * (z > 0), z - .03), (.795, z - .02), (.795, z + .02), (.75 + .015 * (z > 0), z + .03)], "laknieuw", ORANJE, 44)
    p.put(q, R=roty(PI / 2))
    for s in (-1, 1):                                                              # the axle
        p.cyl((0, s * .74, 0), (0, s * .97, 0), .11, "staal", "#b8bec2", 18)
    for s in (-1, 1):                                                              # ears
        t = .62 * s
        c = np.array([.10, .84 * math.sin(t), .84 * math.cos(t)])
        g = Part().lathe([(.001, -.07), (.20, -.07), (.25, -.03), (.25, .03), (.20, .07), (.001, .07)], "laknieuw", GEEL, 26)
        g.lathe([(.155, .072), (.14, .085), (.001, .085)], "laknieuw", ROZE, 22)
        p.put(g, [tuple(c)], R=roty(PI / 2))
    # the eyelid: a shell over the upper half of the rim, that sticks out
    t = np.linspace(-1.28, 1.28, 33)
    rij = [(.885, .42), (.90, .60), (.885, .80), (.84, .93), (.82, .92), (.865, .79), (.875, .60), (.865, .42)]
    P = np.array([[(x, r * math.sin(a), r * math.cos(a)) for a in t] for r, x in rij])
    p.sheet(P, "laknieuw", ROOD, None, True, True, False, False, True)
    for s in (0, -1):                                                              # its two ends closed
        e = P[:, s]
        m = e.mean(0)
        p.sheet(np.stack([e, np.repeat(m[None], len(e), 0)], 1), "laknieuw", ROOD, None, False, True, False, False, True)
    # the smile under the eye, on the rim, and two cheeks
    a = np.linspace(PI * 1.22, PI * 1.78, 19)
    p.pipe(np.column_stack([np.full(19, .66), .80 * np.cos(a), .80 * np.sin(a)]), .030, "laknieuw", INKT, 8)
    for s in (-1, 1):
        p.ball((.655, s * .80 * math.cos(PI * .22), -.80 * math.sin(PI * .22)), .055, "laknieuw", ROOD, 14, 7)
    # the axle of the wheel with the pictures
    p.cyl((-.78, 0, .80), (-.40, 0, .80), .035, "staal", "#b8bec2", 10)
    p.pipe([(-.44, 0, .80), (-.42, 0, .66), (-.40, 0, .50)], .05, "laknieuw", ORANJE, 8)
    return p


def glas():
    """The eye, burning."""
    q = Part().lathe([(.70, .52), (.36, .585), (.001, .60)], "bordlicht", "#fff6df", 40)
    q.lathe([(.30, .592), (.29, .606), (.001, .612)], "bordlicht", "#ffffff", 28)
    return Part().put(q, R=roty(PI / 2))


def schijfwiel():
    """The wheel with the eight pictures, seen from behind (from -x): the uppermost is the one that burns. Picture k stands k eighths further to the left, as he sees it."""
    p = Part()
    q = Part().lathe([(.12, -.025), (.50, -.025), (.53, -.012), (.53, .012), (.50, .025), (.12, .025)], "laknieuw", NACHT, 56)
    q.lathe([(.07, -.045), (.12, -.04), (.12, .04), (.07, .045)], "goud", "#ffffff", 24)
    p.put(q, R=roty(PI / 2))
    for k in range(8):
        a = 2 * PI * k / 8                                                          # from the top, over -y: he looks along +x, so +y is on his right
        c = np.array([0, -.355 * math.sin(a), .355 * math.cos(a)])
        for s in (-1, 1):
            g = Part().lathe([(.115, .026), (.110, .032), (.001, .036)], "bordlicht", TINT[k], 26)
            g.lathe([(.118, .024), (.132, .036), (.140, .024)], "goud", "#ffffff", 26)
            p.put(g, [tuple(c)], R=roty(PI / 2 * s))
        # the picture itself, small and black on the glass, on his side
        b = BEELDEN[k]().pack()
        for P, T, N, U, C in b.mats["wolkbeeld"]:
            u = U[..., 0].reshape(len(T), 3).mean(1)
            keep = u < .72
            Q = np.column_stack([np.full(len(P), -.0385), P[:, 1], P[:, 2]]) * (1, .088, .088)
            ca, sa = math.cos(a), math.sin(a)
            R = np.column_stack([Q[:, 0], Q[:, 1] * ca - Q[:, 2] * sa, Q[:, 1] * sa + Q[:, 2] * ca]) + c
            t = T[keep]
            p.add("laknieuw", R, t[:, ::-1] if np.cross(R[t[0, 1]] - R[t[0, 0]], R[t[0, 2]] - R[t[0, 0]])[0] > 0 else t, None, None, INKT)
    return p


def bouw():
    d = dict(SchijnVoet=voet, SchijnVork=vork, SchijnKop=kop, SchijnGlas=glas, SchijnWiel=schijfwiel, SchijnStraal=straal)
    for k, f in enumerate(BEELDEN):
        d["SchijnBeeld%d" % k] = f
    return d


loose("SchijnStraal", "SchijnGlas", "SchijnWiel", *["SchijnBeeld%d" % k for k in range(8)])


def foto(obs, out, put):
    from mathutils import Matrix
    to_blender(Part().box(-60, 60, -60, 60, -.3, -.005, "turf", "#ffffff", 0), "gras", material)
    P = .62
    for n, z in (("SchijnVoet", 0), ("SchijnVork", 0)):
        put(n, 0, 0, z)
    kant_ = Matrix.Rotation(-P, 4, "Y")
    for n in ("SchijnKop", "SchijnGlas"):
        o = put(n, 0, 0, AXLE)
        o.matrix_world = Matrix.Translation((0, 0, AXLE)) @ kant_
    o = put("SchijnWiel", 0, 0, AXLE)
    o.matrix_world = Matrix.Translation((0, 0, AXLE)) @ kant_ @ Matrix.Translation((-.66, 0, .80))
    # the pictures on a dark wall, eight in two rows
    m = bpy.data.materials.new("licht")
    m.use_nodes = True
    nt = m.node_tree
    nt.nodes.clear()
    outn, em, vc, uv, sep, mul = [nt.nodes.new(t) for t in ("ShaderNodeOutputMaterial", "ShaderNodeEmission", "ShaderNodeVertexColor", "ShaderNodeUVMap", "ShaderNodeSeparateXYZ", "ShaderNodeMath")]
    add, tr, inv = nt.nodes.new("ShaderNodeAddShader"), nt.nodes.new("ShaderNodeBsdfTransparent"), nt.nodes.new("ShaderNodeMath")
    inv.operation, inv.inputs[0].default_value = "SUBTRACT", 1.
    mul.operation, mul.inputs[1].default_value = "POWER", 1.5
    nt.links.new(uv.outputs[0], sep.inputs[0])
    nt.links.new(sep.outputs[0], inv.inputs[1])
    nt.links.new(inv.outputs[0], mul.inputs[0])
    nt.links.new(vc.outputs[0], em.inputs[0])
    nt.links.new(mul.outputs[0], em.inputs[1])
    nt.links.new(em.outputs[0], add.inputs[0])
    nt.links.new(tr.outputs[0], add.inputs[1])
    nt.links.new(add.outputs[0], outn.inputs[0])
    w = to_blender(Part().box(40, 40.2, -30, 30, -2, 40, "rubber", "#101820", 0), "nacht", material)
    for k in range(8):
        o = put("SchijnBeeld%d" % k, 38, -7.5 + 5 * (k % 4), 14.5 - 5 * (k // 4))
        o.data = o.data.copy()
        o.data.materials.clear()
        o.data.materials.append(m)
        o.matrix_world = o.matrix_world @ Matrix.Scale(2.1, 4)
    stage(0)
    beeld(out / "s1.png", (4.2, -3.6, 2.3), (0, 0, 1.25), 34)
    beeld(out / "s2.png", (-4.6, .95, 3.0), (0, .1, 1.5), 34)
    beeld(out / "s3.png", (4.6, .4, 3.6), (0, 0, 1.5), 40)
    beeld(out / "s4.png", (-1.9, .5, 3.4), (-.4, 0, 2.2), 40)
    beeld(out / "s5.png", (10, 0, 12), (38, 0, 12), 44, (1400, 760))


if __name__ == "__main__":
    go(bouw(), foto)
