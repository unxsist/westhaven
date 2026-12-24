"""ZOEF, the little plane that does what his arms say, its round field beside the old town, its shed and the bench for who watches. Metres; +x is ahead for the plane,
z 0 the ground. For the field: the origin in the middle of the round floor.
  blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P zoef.py -- [--only A,B] [--foto DIR]
The numbers are those of IslandZwaai.h."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *
from lanceer import opvlak
from kade import smooth

WIT, ROOD, GEEL, BLAUW, GROEN, ORANJE, DONKER, LEER = "#f6f4ee", "#e2362b", "#ffc62b", "#2f7fd0", "#3aa655", "#ff7a1f", "#23282d", "#8a5230"
MID = 1.25                                                      # the middle of the body above the ground
XS = np.array([-2.72, -2.5, -2.1, -1.5, -.9, -.3, .3, .9, 1.35, 1.36, 1.7, 2.05, 2.28, 2.42, 2.50])
RS = np.array([.05, .13, .24, .42, .57, .68, .75, .79, .80, .87, .90, .88, .80, .64, .45])
ZS = np.array([.26, .23, .17, .09, .04, .01, 0, 0, 0, 0, 0, 0, 0, 0, 0]) + MID


def straal(x):
    return float(np.interp(x, XS, RS))


def neus(r):
    """Where on its nose the skin is this far from the middle."""
    return float(np.interp(r, RS[:10:-1], XS[:10:-1]))


def ster(r, k=.42, n=5, turn=PI / 2):
    return [((r if i % 2 == 0 else r * k) * math.cos(turn + PI * i / n), (r if i % 2 == 0 else r * k) * math.sin(turn + PI * i / n)) for i in range(2 * n)]


def vlak(p, P, mat, col, naar, smooth=True):
    """A sheet that shows the side towards `naar`."""
    P = np.asarray(P, float)
    i, j = (P.shape[0] - 1) // 2, (P.shape[1] - 1) // 2
    n = np.cross(P[i + 1, j] - P[i, j], P[i, j + 1] - P[i, j])
    p.sheet(P, mat, col, None, smooth, False, False, bool(np.dot(n, naar) < 0))


def huidje(p, a, b, col, seg=36, extra=0.0):
    """A stretch of the body between two of its rings."""
    t = np.linspace(0, 2 * PI, seg + 1)[:-1]
    P = np.array([np.column_stack([np.full(seg, XS[i]), (RS[i] + extra) * np.cos(t), ZS[i] + (RS[i] + extra) * np.sin(t)]) for i in range(a, b + 1)])
    p.sheet(P, "laknieuw", col, None, True, False, True, False)


def vleugel(p, x0, span, chord, z, mat, col, dihedral=.10, dik=.13, seg=17):
    """A round wing, tip to tip along y; col(y) gives its colour."""
    ys = span * np.sin(np.linspace(-PI / 2, PI / 2, seg))
    q = np.linspace(0, 2 * PI, 25)[:-1]
    P, C = [], []
    for y in ys:
        c = chord * max(.02, (1 - abs(y / span) ** 5) ** .5)
        u, w = .5 * np.cos(q), .5 * np.sin(q) * (1 - .55 * (.5 - .5 * np.cos(q))[::1] * 0 - .5 * (.5 - .5 * np.cos(q)))
        P.append(np.column_stack([x0 - chord * .10 + c * u, np.full(len(q), y), z + dihedral * abs(y / span) ** 1.3 * span * .28 + dik * w * min(1, c / chord * 1.2)]))
    for i in range(seg - 1):
        C.append([rgb(col((ys[i] + ys[i + 1]) / 2))] * len(q))
    p.sheet(np.array(P), mat, np.array(C, F), None, True, False, True, True)


def zoef():
    p = Part()
    huidje(p, 0, 8, GEEL)
    huidje(p, 9, 14, ROOD)
    t = np.linspace(0, 2 * PI, 37)[:-1]
    # the step between the yellow body and the red nose, and the round mouth where the propeller sits
    p.sheet(np.array([np.column_stack([np.full(36, 1.355), r * np.cos(t), MID + r * np.sin(t)]) for r in (.87, .78)]), "laknieuw", WIT, None, False, False, True, False)
    p.sheet(np.array([np.column_stack([np.full(36, x), r * np.cos(t), MID + r * np.sin(t)]) for x, r in ((2.50, .45), (2.42, .40), (2.40, .02))]), "laknieuw", DONKER, None, False, False, True, False)
    p.pipe(np.column_stack([np.full(36, 1.36), .872 * np.cos(t), MID + .872 * np.sin(t)]), .035, "laknieuw", WIT, 8, loop=True)
    # its face: eyes that look a little up at who waves, eyelids, cheeks and a broad smile round the propeller
    for s in (-1, 1):
        p.ball((1.98, s * .40, MID + .80), .285, "gloss", "#ffffff", 26, 16).ball((2.135, s * .375, MID + .885), .165, "gloss", "#2b78c9", 20, 12).ball((2.215, s * .365, MID + .925), .098, "gloss", "#11151a", 16, 10).ball((2.262, s * .40, MID + .985), .032, "gloss", "#ffffff", 10, 6)
        q = Part()
        a = np.linspace(-.15, PI + .15, 15)
        P = np.array([[(.315 * math.cos(b) * math.cos(g), .315 * math.sin(b), .315 * math.cos(b) * math.sin(g)) for b in np.linspace(-1.25, 1.25, 13)] for g in np.linspace(1.15, 2.9, 9)])
        q.sheet(P, "laknieuw", ROOD, None, True, two=True)
        p.put(q, [(1.98, s * .40, MID + .80)])
        q = Part().ball((0, 0, 0), .17, "laknieuw", "#ff8d7a", 18, 10)
        p.put(q, [(neus(.74) - .035, s * .685, MID - .20)], R=np.diag([.42, 1.0, 1.0]))
    m = [(neus(.70) + .012, .70 * math.cos(g), MID + .70 * math.sin(g)) for g in np.radians(np.linspace(212, 328, 21))]
    p.pipe(m, .045, "laknieuw", "#4a0b0e", 9)
    for e in (m[0], m[-1]):
        p.ball(e, .066, "laknieuw", "#4a0b0e", 10, 7)
    # two open places with a padded rim, a little screen before each
    for x in (.12, -.95):
        z = MID + straal(x) - .045
        o = np.array([(x + .37 * math.cos(g), .35 * math.sin(g)) for g in np.linspace(0, 2 * PI, 29)[:-1]])
        rim = np.array([(a_, b_, MID + math.sqrt(max(.01, straal(a_) ** 2 - b_ ** 2)) + .005) for a_, b_ in o])
        top = lambda a_, b_: MID + math.sqrt(max(.01, straal(a_) ** 2 - b_ ** 2)) + .014
        G = np.array([[(x + (u_ - x) * k, v_ * k, top(x + (u_ - x) * k, v_ * k)) for u_, v_ in o] for k in (.02, .35, .68, 1.0)])
        p.sheet(G, "fabric", "#1d1715", None, False, False, True, bool(np.cross(G[1, 0] - G[0, 0], G[0, 1] - G[0, 0])[2] < 0))
        p.pipe(rim, .052, "fabric", LEER, 9, loop=True)
        g = np.linspace(-1.05, 1.05, 11)
        P = np.array([[(x + .40 + .10 * math.cos(b) - k * .10, .36 * math.sin(b), MID + math.sqrt(straal(x + .45) ** 2 - (.36 * math.sin(b)) ** 2) - .02 + .30 * k * math.cos(b * .8)) for b in g] for k in (0, 1)])
        p.sheet(P, "darkglass", "#a9dcee", None, True, two=True)
        p.pipe(P[1], .016, "laknieuw", WIT, 6)
    # the wings: red with white bands and a star, low enough to step on; the tail
    vleugel(p, .35, 3.5, 1.42, 1.02, "laknieuw", lambda y: WIT if 2.35 < abs(y) < 2.85 else ROOD)
    vleugel(p, -2.36, 1.18, .66, MID + .22, "laknieuw", lambda y: WIT if abs(y) > .86 else ROOD, 0, .07, 13)
    fin = smooth([(-1.95, .20), (-2.10, .62), (-2.38, 1.12), (-2.66, 1.18), (-2.86, .96), (-2.84, .40), (-2.62, .16)], 5)
    q = Part()
    q.prism([(a_, b_) for a_, b_ in fin], -.045, .045, "laknieuw", ROOD)
    R = np.array([[1, 0, 0], [0, 0, -1], [0, 1, 0]])
    p.put(q, [(0, 0, MID)], R=R)
    for s in (-1, 1):
        opvlak(p, [(a_, b_) for a_, b_ in ster(.21)], (-2.52, s * .052, MID + .70), (s, 0, 0), (0, 0, 1), "laknieuw", WIT)
        for u, r in ((-1, .30),):
            opvlak(p, ster(.30), (.35, s * 1.72, 1.02 + .10 * (1.72 / 3.5) ** 1.3 * .98 + .075), (0, -1, 0), (1, 0, 0), "laknieuw", WIT)
    # its name on both sides, along the body
    for s in (-1, 1):
        x = -.62
        dr = (straal(-.25) - straal(-1.05)) / .8
        write_on(p, "ZOEF", (x, s * (straal(x) + .012), MID - .10), (s * 1.0, dr * 1.0 if s > 0 else dr * 1.0 * 1.0, 0) if s > 0 else (-1.0, dr * 1.0, 0), (0, 0, 1), .36, .03, "laknieuw", BLAUW, spacing=1.05)
    # its legs with round shoes, the little wheel at the back, lamps at the wing tips
    for s in (-1, 1):
        p.cyl((.86, s * .52, .95), (.98, s * .95, .42), .055, "laknieuw", WIT, 10)
        q = Part().lathe([(.001, -.46), (.10, -.42), (.19, -.22), (.21, .05), (.15, .32), (.06, .46), (.001, .49)], "laknieuw", ROOD, 18)
        p.put(q, [(.96, s * .95, .40)], R=np.array([[0, 0, 1], [0, 1, 0], [-1, 0, 0]]))
        p.cyl((1.0, s * .95 - .075, .27), (1.0, s * .95 + .075, .27), .27, "rubber", DONKER, 22).cyl((1.0, s * .95 - .085, .27), (1.0, s * .95 + .085, .27), .11, "laknieuw", WIT, 14)
        p.ball((.30, s * 3.47, 1.13), .075, "glow", "#ff4a3a" if s < 0 else "#3aff7a", 10, 7)
    p.cyl((-2.35, 0, MID - .02), (-2.45, 0, .16), .035, "laknieuw", WIT, 8).cyl((-2.45, -.05, .12), (-2.45, .05, .12), .12, "rubber", DONKER, 14)
    # where the smoke comes from: two pipes under its belly
    for s in (-1, 1):
        p.pipe([(1.1, s * .40, MID - .72), (.4, s * .42, MID - .74), (-.5, s * .40, MID - .60), (-.8, s * .42, MID - .56)], .055, "staal", "#9aa3a9", 9)
    return p


def prop():
    """The propeller, turning round +x; its origin where it sits."""
    p = Part()
    q = Part().lathe([(.20, 0), (.20, .05), (.17, .16), (.09, .27), (.001, .31)], "laknieuw", GEEL, 22)
    q.lathe([(.001, -.02), (.20, 0)], "laknieuw", GEEL, 22)
    p.put(q, [(0, 0, 0)], R=np.array([[0, 0, 1], [0, 1, 0], [-1, 0, 0]]))
    for k in range(3):
        a = 2 * PI * k / 3
        q = Part()
        zs = np.linspace(.12, .98, 11)
        w = .13 * np.sqrt(np.maximum(.02, 1 - ((zs - .55) / .47) ** 4)) + .02
        P = np.array([[(.06 + .045 * math.sin(b) + .28 * (0 if z < .2 else 1) * wv * math.cos(b) * .5, wv * math.cos(b), z) for b in np.linspace(0, 2 * PI, 13)[:-1]] for z, wv in zip(zs, w)])
        C = np.array([[rgb(GEEL if z > .80 else WIT)] * 12 for z in zs[:-1]], F)
        q.sheet(P, "laknieuw", C, None, True, False, True, True, True)
        q.sheet(np.array([P[-1], np.tile(P[-1].mean(0), (12, 1))]), "laknieuw", GEEL, None, False, False, True, True, True)
        p.put(q, [(0, 0, 0)], R=np.array([[1, 0, 0], [0, math.cos(a), -math.sin(a)], [0, math.sin(a), math.cos(a)]]))
    return p


def cirkel(r, n=72, a0=0., a1=2 * PI):
    return [(r * math.cos(a), r * math.sin(a)) for a in np.linspace(a0, a1, n + 1)[:-1]]


def band(p, r0, r1, z, mat, col, a0=0., a1=2 * PI, n=72):
    a = np.linspace(a0, a1, n + 1)
    P = np.array([np.column_stack([r * np.cos(a), r * np.sin(a), np.full(n + 1, z)]) for r in (r0, r1)])
    p.sheet(P, mat, col, None, False)


def veld():
    """The round floor of 24 m, 6 cm high, its rays and rings, the way to the taxiway, the dot where he stands (north, -y)."""
    p = Part()
    p.lathe([(24.35, -.12), (24.0, .06), (.001, .06)], "concrete", "#c4bdae", 96)
    p.box(-6, 6, 23.0, 31.2, -.2, .045, "concrete", "#b9b2a4", 0)
    z = .066
    # joints
    for k in range(24):
        a = 2 * PI * k / 24
        lijn(p, [(6.2 * math.cos(a), 6.2 * math.sin(a)), (23.8 * math.cos(a), 23.8 * math.sin(a))], .035, z - .002, "lijnplaat", "#8f897c")
    for r in (6.2, 12.0, 18.0):
        band(p, r - .018, r + .018, z - .002, "lijnplaat", "#8f897c")
    # the sun in the middle: twelve rays in turns yellow and orange, a white ring, and the wide ring where the plane may go
    flatten(p, cirkel(3.1), z, "lijnplaat", GEEL)
    for k in range(12):
        a, w = 2 * PI * k / 12, .20
        flatten(p, [(3.4 * math.cos(a - w), 3.4 * math.sin(a - w)), (5.7 * math.cos(a), 5.7 * math.sin(a)), (3.4 * math.cos(a + w), 3.4 * math.sin(a + w))], z, "lijnplaat", ORANJE if k % 2 else GEEL)
    for s in (-1, 1):
        flatten(p, [(s * 1.05 + .30 * math.cos(b), -.75 + .42 * math.sin(b)) for b in np.linspace(0, 2 * PI, 19)[:-1]], z + .003, "lijnplaat", "#3a2a10")
    lijn(p, [(1.75 * math.cos(b), 1.75 * math.sin(b)) for b in np.radians(np.linspace(25, 155, 17))], .26, z + .003, "lijnplaat", "#3a2a10")
    band(p, 19.55, 19.95, z, "lijnplaat", WIT)
    for k in range(36):
        a0 = 2 * PI * k / 36
        band(p, 20.25, 21.35, z, "lijnplaat", ROOD if k % 2 else WIT, a0, a0 + 2 * PI / 36, 3)
    # arrows all round: which way he can point
    for k in range(4):
        a = PI / 2 * k
        R = lambda u, v: (u * math.cos(a) - v * math.sin(a), u * math.sin(a) + v * math.cos(a))
        flatten(p, [R(*q) for q in ((13.0, -.45), (15.6, -.45), (15.6, -1.25), (17.4, 0), (15.6, 1.25), (15.6, .45), (13.0, .45))], z, "lijnplaat", WIT)
    # the lane to the runway
    lijn(p, [(0, 24.4), (0, 31.0)], .18, .052, "lijnplaat", GEEL)
    for s in (-1, 1):
        lijn(p, [(s * 5.7, 24.0), (s * 5.7, 31.1)], .14, .052, "lijnplaat", WIT)
    # black streaks of tyres and a few drops of oil
    r = np.random.default_rng(5)
    for k in range(9):
        a, q = r.random() * 6.28, 6 + 9 * r.random()
        lijn(p, [(q * math.cos(a + u), q * math.sin(a + u)) for u in np.linspace(0, .5 + .5 * r.random(), 9)], .17, z + .001, "lijnplaat", "#9d9788")
    # the dot: a round step of 1.7 m, yellow, with two shoes
    q = Part().lathe([(1.95, -.12), (1.85, .06), (.001, .06)], "concrete", "#d8d2c4", 40)
    flatten(q, cirkel(1.55, 48), .066, "lijnplaat", GEEL)
    band(q, 1.55, 1.72, .066, "lijnplaat", DONKER)
    for s in (-1, 1):
        flatten(q, [(s * .24 + .115 * math.cos(b), .12 + .20 * math.sin(b)) for b in np.linspace(0, 2 * PI, 17)[:-1]], .070, "lijnplaat", DONKER)
        flatten(q, [(s * .24 + .095 * math.cos(b), -.22 + .11 * math.sin(b)) for b in np.linspace(0, 2 * PI, 15)[:-1]], .070, "lijnplaat", DONKER)
    p.put(q, [(0, -25.6, 0)])
    return p


def loods():
    """The shed of the plane: a round roof in stripes, 9 m wide (y) and 8 m deep, its opening to -x; a sign with its name, shelves, a tool wall."""
    p = Part()
    n, w, h = 22, 4.6, 5.2
    a = np.linspace(0, PI, n + 1)
    boog = lambda r: np.column_stack([r * w * np.cos(a), .9 + (h - .9) * r * np.sin(a) ** .92])
    for i in range(10):
        x0, x1 = .8 * i, .8 * (i + 1)
        c = ROOD if i % 2 else WIT
        for r, f in ((1.0, 1), (.965, -1)):
            b = boog(r)
            vlak(p, [np.column_stack([np.full(n + 1, x), b]) for x in (x0, x1)], "laknieuw", c, (0, 0, f))
    b0, b1 = boog(1.0) * [1.02, 1.01], boog(.93)
    for x, f in ((-.03, -1), (8.03, 1)):
        vlak(p, [np.column_stack([np.full(n + 1, x), b]) for b in (b0, b1)], "laknieuw", WIT, (f, 0, 0), False)
        vlak(p, [np.column_stack([np.full(n + 1, u), b0]) for u in (x, x - f * .35)], "laknieuw", WIT, (0, 0, 1))
    vlak(p, [np.column_stack([np.full(n + 1, u), b1]) for u in (-.03, .35)], "laknieuw", WIT, (0, 0, -1))
    for s in (-1, 1):
        p.box(0, 8, s * w - .10, s * w + .10, 0, .92, "laknieuw", BLAUW, .03)
    opvlak(p, [tuple(v) for v in b1[::-1]] + [(w * .93, 0), (-w * .93, 0)], (7.96, 0, 0), (0, 1, 0), (0, 0, 1), "laknieuw", "#ffe9c4")
    opvlak(p, [tuple(v) for v in b1[::-1]] + [(w * .93, 0), (-w * .93, 0)], (8.0, 0, 0), (0, -1, 0), (0, 0, 1), "laknieuw", BLAUW)
    p.box(-.6, 8.1, -w - .15, w + .15, -.1, .05, "concrete", "#c4bdae", 0)
    # the sign over the opening, with lamps
    p.box(-.30, -.10, -2.3, 2.3, h + .05, h + 1.25, "laknieuw", BLAUW, .05).box(-.34, -.28, -2.2, 2.2, h + .13, h + 1.17, "laknieuw", "#1b4f8f", .02)
    write_on(p, "ZOEF", (-.36, 0, h + .31), (0, 1, 0), (0, 0, 1), .82, .07, "laknieuw", GEEL, spacing=1.1)
    for y in np.linspace(-2.15, 2.15, 9):
        p.ball((-.36, y, h + 1.25), .075, "glow", "#fff0c8", 10, 6)
    for y in (-1.5, 1.5):
        p.cyl((-.2, y, h - .35), (-.2, y, h + .08), .05, "laknieuw", WIT, 8)
    # inside: a wall with tools, a shelf with tins of paint in the colours of the smoke, a drum, a ladder, a lamp
    p.box(7.6, 7.92, -3.0, 3.0, 1.75, 1.83, "plank", "#a9794a", .01).box(7.84, 7.93, -3.0, 3.0, .95, 1.72, "plank", "#c79a66", .01)
    for i, c in enumerate(("#ff4f7a", GEEL, "#38b6ff", "#4fd16a", ORANJE, "#a86bff")):
        p.cyl((7.72, -2.3 + .42 * i, 1.83), (7.72, -2.3 + .42 * i, 2.10), .14, "staal", "#c9ced2", 18).cyl((7.72, -2.3 + .42 * i, 1.88), (7.72, -2.3 + .42 * i, 2.04), .143, "laknieuw", c, 18)
    for i in range(6):
        y = -2.4 + .8 * i
        p.box(7.80, 7.84, y - .03, y + .03, 1.05, 1.55, "laknieuw", [ROOD, GEEL, BLAUW][i % 3], .01).box(7.79, 7.84, y - .09, y + .09, 1.50, 1.62, "staal", "#9aa3a9", .01)
    p.lathe([(.001, 0), (.30, 0), (.31, .30), (.30, .60), (.31, .88), (.001, .88)], "laknieuw", GROEN, 24, (7.1, 3.4, .05))
    p.box(6.6, 7.5, -3.9, -3.1, .05, .85, "laknieuw", ROOD, .03)
    for z in (.25, .48, .70):
        p.box(6.57, 6.62, -3.82, -3.18, z - .09, z + .07, "laknieuw", WIT, .01)
    p.cyl((4, 0, h - .3), (4, 0, h - .9), .02, "rubber", DONKER, 6).lathe([(.34, 0), (.08, .26), (.001, .28)], "laknieuw", GEEL, 20, (4, 0, h - 1.15)).ball((4, 0, h - 1.13), .12, "glow", "#fff0c8", 12, 8)
    return p


def bank():
    """The seat for who watches: a wing on two wheels."""
    p = Part()
    vleugel(p, 0, 1.5, .62, .46, "laknieuw", lambda y: WIT if .9 < abs(y) < 1.15 else BLAUW, 0, .11, 13)
    for s in (-1, 1):
        p.cyl((0, s * .9 - .06, .22), (0, s * .9 + .06, .22), .22, "rubber", DONKER, 20).cyl((0, s * .9 - .07, .22), (0, s * .9 + .07, .22), .09, "laknieuw", GEEL, 12)
    p.box(-.34, -.26, -1.3, 1.3, .62, .98, "laknieuw", ROOD, .035)
    for s in (-1, 1):
        p.cyl((-.10, s * 1.0, .46), (-.30, s * 1.0, .82), .025, "laknieuw", WIT, 8)
    return p


def bouw():
    return dict(Zoef=zoef, ZoefProp=prop, ZoefVeld=veld, ZoefLoods=loods, ZoefBank=bank)


loose("Zoef", "ZoefProp", "ZoefVeld", "ZoefLoods")


def foto(obs, out, put):
    def al(name, *a):
        if name in obs:
            return put(name, *a)
    al("ZoefVeld", 0, 0, 0)
    al("Zoef", 0, 2, .06, -PI / 2)
    al("ZoefProp", 0, 2 - 2.44, .06 + MID, -PI / 2)
    al("ZoefLoods", 29, -8, 0)
    al("ZoefBank", 14, -25.5, 0, PI / 2)
    z = Part()
    z.box(-200, 200, -200, 200, -.6, 0, "turf", "#7fae55", 0)
    to_blender(z.pack(), "gras", material)
    stage(-.6)
    setattr(bpy.context.scene.view_settings, "exposure", -1.0)
    beeld(out / "z1.png", (0, -25.6, 1.9), (0, 0, 1.0), 26)
    beeld(out / "z2.png", (2.4, -5.0, 1.7), (0, 1.0, 1.35), 30)
    beeld(out / "z3.png", (6.5, 1.5, 2.6), (0, 2.6, 1.1), 28)
    beeld(out / "z4.png", (-30, -36, 24), (3, 0, 0), 26)
    beeld(out / "z5.png", (14, -6, 2.2), (31, -8, 2.7), 24)
    beeld(out / "z6.png", (-2.6, 6.4, 3.6), (0, 1.6, 1.3), 30)


if __name__ == "__main__":
    go(bouw(), foto)
