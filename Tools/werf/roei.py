"""SPUTTER, the dragon boat of the harbour: the boat, its head and jaw that move, the penguins that row, the beaver with the drum, the paddles, the bell buoys of
Vader Jacob and the board at the pier. Metres; +x is ahead, y to the right hand, z 0 the water; the middle of the boat is the origin.
  blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P roei.py -- [--only A,B] [--foto DIR]
The numbers are those of IslandRoei.h and IslandRoeiShow.cpp."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *
from lanceer import opvlak

GROEN, GROEN2, DIEP, ROOM, ORANJE, ROOD, GOUD, WIT, HOUT, HOUT2, INKT = "#2fb89a", "#27a58d", "#17786f", "#ffe9b8", "#ff8a2b", "#e2362b", "#f5b829", "#f8f5ec", "#b9814b", "#a06c3c", "#1c2126"
BOW, HALF, ZIT = 5.7, .92, .60
NEK = [(4.55, 0, .30), (5.25, 0, .62), (5.72, 0, 1.20), (5.86, 0, 1.85), (5.98, 0, 2.38), (6.20, 0, 2.72)]
KOP = (6.22, 0, 2.74)                                          # where the head sits on the neck
RIJEN = (2.35, 1.10, -.15)                                      # the benches of the penguins


def smooth(pts, n=4):
    """An open line through the points, rounded."""
    q = np.asarray(pts, float)
    q = np.vstack([2 * q[0] - q[1], q, 2 * q[-1] - q[-2]])
    out = []
    for i in range(1, len(q) - 2):
        a, b, c, d = q[i - 1:i + 3]
        for t in np.arange(n) / n:
            out.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return np.array(out + [q[-2]])


def breed(x):
    return HALF * max(.0, 1 - abs(x / 5.78) ** 2.7) ** .62


def boord(x):
    return .60 + .40 * abs(x / BOW) ** 3


def kiel(x):
    return -.44 + .86 * abs(x / BOW) ** 4.5


def ring(x, inn=0., n=25, vloer=None):
    w, g, k = max(.02, breed(x) - inn), boord(x), kiel(x) + inn
    out = []
    for a in np.linspace(-PI / 2, PI / 2, n):
        y = w * math.copysign(abs(math.sin(a)) ** .72, math.sin(a))
        z = g - (g - k) * max(0., math.cos(a)) ** .60
        if vloer is not None:
            z = max(z, vloer)
        out.append((x, y, z))
    return out


def vlak(p, P, mat, col, naar, smooth=True, two=False):
    P = np.asarray(P, float)
    i, j = (P.shape[0] - 1) // 2, (P.shape[1] - 1) // 2
    n = np.cross(P[i + 1, j] - P[i, j], P[i, j + 1] - P[i, j])
    p.sheet(P, mat, col, None, smooth, False, False, bool(np.dot(n, naar) < 0), two)


def druppel(p, stations, mat, col, seg=26, caps=True):
    """A skin over ellipses: stations (x, half width, bottom, top, y)."""
    t = np.linspace(0, 2 * PI, seg + 1)[:-1]
    P = np.array([np.column_stack([np.full(seg, x), y + w * np.cos(t), (a + b) / 2 + (b - a) / 2 * np.sin(t)]) for x, w, a, b, y in stations])
    p.sheet(P, mat, col, None, True, False, True, False)


def schub(p, at, uit, op, r, col):
    """One scale: half a round tile, standing a little off the skin."""
    at, uit, op = np.asarray(at, float), unit(np.asarray(uit, float)), unit(np.asarray(op, float))
    zij = np.cross(op, uit)
    t = np.linspace(0, PI, 9)
    rnd = [at + zij * r * math.cos(a) - op * r * 1.15 * math.sin(a) + uit * (.030 + .012 * math.sin(a)) for a in t]
    P = np.array([[at + op * r * .25 + uit * .004 + zij * r * math.cos(a) for a in t], [at + uit * .034 + zij * r * .7 * math.cos(a) - op * r * .3 * math.sin(a) for a in t], rnd,
                  [q - uit * .034 for q in rnd]])
    vlak(p, P, "laknieuw", col, uit)


def romp():
    p = Part()
    X = BOW * np.sin(np.linspace(-PI / 2, PI / 2, 45)) * .998
    # the skin, with a cream belly and an orange line where the water comes
    P = np.array([ring(x) for x in X])
    z = (P[:-1, :-1, 2] + P[1:, 1:, 2]) / 2
    C = np.empty(z.shape + (4,), F)
    C[:] = rgb(GROEN)
    C[z < .16] = rgb(ORANJE)
    C[z < .03] = rgb(ROOM)
    p.sheet(P, "laknieuw", C, None, True, False, False, False)
    # inside: planks
    Q = np.array([ring(x, .055, vloer=.07) for x in X[2:-2]])
    C = np.empty((Q.shape[0] - 1, Q.shape[1] - 1, 4), F)
    for j in range(C.shape[1]):
        C[:, j] = rgb(HOUT if j % 2 else HOUT2)
    p.sheet(Q, "laknieuw", C, None, True, False, False, True)
    # the edge, gold, with a red one below it
    for s in (-1, 1):
        lijn_ = [(x, s * max(.012, breed(x) - .02), boord(x) + .015) for x in X]
        p.pipe(lijn_, .055, "gloss", GOUD, 10)
        p.pipe([(x, s * (breed(x) + .004), boord(x) - .11) for x in X[3:-3]], .022, "laknieuw", ROOD, 6)
    # scales along its sides, three rows over each other like tiles
    for s in (-1, 1):
        for r, (dz, nn) in enumerate(((-.36, 0), (-.24, 1), (-.13, 0))):
            for k in range(36):
                x = -4.55 + .26 * (k + .5 * nn)
                if x > 4.6:
                    continue
                a = ring(x, 0., 61)
                g = boord(x) + dz
                y = max((abs(q[1]) for q in a if abs(q[2] - g) < .06), default=breed(x))
                nx = -(breed(x + .1) - breed(x - .1)) / .2
                schub(p, (x, s * (y - .008), g), (nx, s, -.12), (0, 0, 1), .152, (GROEN2, GROEN, DIEP)[(k + r) % 3])
    # benches with a red cushion, and ribs
    for x in (*RIJEN, -3.05, -1.75):
        w = breed(x) - .05
        eigen = x == -3.05
        p.box(x - .17, x + .17, -w, w, (ZIT if eigen else .52) - .10, (ZIT if eigen else .52) - .05, "laknieuw", HOUT, .015)
        for y0, y1 in ((-w + .06, -.04), (.04, w - .06)):
            p.box(x - .16, x + .16, y0, y1, (ZIT if eigen else .52) - .05, (ZIT if eigen else .52), "fabric" if eigen else "laknieuw", GOUD if eigen else ROOD, .025)
    for x in np.arange(-4.3, 4.5, .62):
        p.pipe([q for q in ring(x, .075, 17, .09)], .024, "laknieuw", HOUT2, 6)
    # a back for him to lean on, with a heart cut in gold
    p.sheet(np.array([[(-3.30 - .10 * t - .10 * (1 - (y / .8) ** 2) * 0, y * (breed(-3.35) - .05) / .8, .60 + (.42 + .10 * math.cos(y / .8 * PI / 2)) * t) for y in np.linspace(-.8, .8, 13)] for t in np.linspace(0, 1, 5)]), "laknieuw", ROOD, None, True, two=True)
    for y in (-.60, .60):
        h = [(16 * math.sin(a) ** 3 / 16 * .13, (13 * math.cos(a) - 5 * math.cos(2 * a) - 2 * math.cos(3 * a) - math.cos(4 * a)) / 16 * .13) for a in np.linspace(0, 2 * PI, 25)[:-1]]
        opvlak(p, h, (-3.345, y, .84), (0, 1, 0), (-.23, 0, 1), "gloss", GOUD, .012)
    # what lies in it: a rope, a basket with a striped cloth, a small chest
    p.pipe([(-1.75 + .22 * math.cos(a) * (1 - a / 60), -.34 + .22 * math.sin(a) * (1 - a / 60), .55 + .012 * a) for a in np.linspace(0, 6 * PI, 60)], .025, "laknieuw", "#e9d9b0", 6)
    p.box(-1.95, -1.55, .16, .58, .52, .76, "laknieuw", "#c98f4e", .03).box(-1.97, -1.53, .14, .60, .74, .79, "laknieuw", WIT, .015)
    for k in range(4):
        p.box(-1.93 + .11 * k, -1.88 + .11 * k, .135, .605, .741, .795, "laknieuw", ROOD, .01)
    p.pipe([(-1.75, .20 + .17 * (1 - math.cos(a)), .77 + .24 * math.sin(a)) for a in np.linspace(0, PI, 13)], .018, "laknieuw", HOUT2, 6)
    # the drum
    p.lathe([(.26, .09), (.35, .30), (.36, .55), (.30, .80)], "gloss", ROOD, 28, (3.42, 0, 0)).lathe([(.30, .80), (.27, .825), (.001, .830)], "laknieuw", ROOM, 28, (3.42, 0, 0))
    for z_, r in ((.80, .315), (.12, .285), (.42, .368)):
        p.pipe([(3.42 + r * math.cos(a), r * math.sin(a), z_) for a in np.linspace(0, 2 * PI, 33)[:-1]], .022, "gloss", GOUD, 7, loop=True)
    p.box(3.95, 4.25, -.30, .30, .42, .50, "laknieuw", HOUT, .02).box(3.96, 4.24, -.27, .27, .50, .55, "laknieuw", GOUD, .02)
    # the neck: thick below, a cream front with folds, plates of orange along its back
    path = np.array(smooth(NEK, 6))
    m = len(path)
    dik = np.interp(np.linspace(0, 1, m), [0, .35, 1], [.50, .40, .265])
    a = np.linspace(0, 2 * PI, 23)[:-1]
    R_, U_ = make_frames(path, False, (0, 1, 0))
    P = path[:, None] + (R_[:, None] * (np.cos(a)[None, :, None]) + U_[:, None] * (np.sin(a)[None, :, None])) * dik[:, None, None]
    mid = path[:, None]
    fr = np.gradient(path, axis=0)
    voor = np.array([unit(np.array([d[2], 0, -d[0]])) for d in fr])              # to the front of the neck
    V = ((P - mid) * voor[:, None]).sum(2) / dik[:, None]
    C = np.empty((m - 1, len(a), 4), F)
    for i in range(m - 1):
        for j in range(len(a)):
            v = (V[i, j] + V[i, (j + 1) % len(a)]) / 2
            C[i, j] = rgb((ROOM if i % 3 else "#f6d694") if v > .62 else (GROEN if (i // 2 + j) % 2 else GROEN2))
    p.sheet(P, "laknieuw", C, None, True, False, True, False)
    q = np.cross(P[1, 0] - P[0, 0], P[0, 1] - P[0, 0])
    if np.dot(q, P[0, 0] - path[0]) < 0:
        p.mats["laknieuw"].pop()
        p.sheet(P, "laknieuw", C, None, True, False, True, True)
    for i in range(3, m - 1, 3):
        stekel(p, path[i] - voor[i] * (dik[i] - .03), -voor[i], unit(fr[i]), .20 + .10 * math.sin(i / m * PI))
    # the tail: up in a curl, a flame at the end, and a lantern that hangs from it
    st = np.array(smooth([(-4.75, 0, .45), (-5.45, 0, .78), (-6.02, 0, 1.30), (-6.26, 0, 1.95), (-5.98, 0, 2.48), (-5.50, 0, 2.52), (-5.30, 0, 2.20)], 6))
    m = len(st)
    dk = np.interp(np.linspace(0, 1, m), [0, .4, 1], [.42, .26, .075])
    R_, U_ = make_frames(st, False, (0, 1, 0))
    P = st[:, None] + (R_[:, None] * (np.cos(a)[None, :, None]) + U_[:, None] * (np.sin(a)[None, :, None])) * dk[:, None, None]
    C = np.empty((m - 1, len(a), 4), F)
    for i in range(m - 1):
        for j in range(len(a)):
            C[i, j] = rgb(GROEN if (i // 2 + j) % 2 else GROEN2)
    q = np.cross(P[1, 0] - P[0, 0], P[0, 1] - P[0, 0])
    p.sheet(P, "laknieuw", C, None, True, False, True, bool(np.dot(q, P[0, 0] - st[0]) < 0))
    ft = np.gradient(st, axis=0)
    for i in range(4, m - 4, 3):
        n = unit(np.array([-ft[i][2], 0, ft[i][0]]))
        stekel(p, st[i] + n * (dk[i] - .03) * (1 if n[0] < 0 or i > m * .5 else -1) * 1., n * (1 if n[0] < 0 or i > m * .5 else -1), unit(ft[i]), .17)
    vlam_ = [(0, -.30), (.16, -.12), (.17, .06), (.09, .16), (.10, .32), (0, .20), (-.10, .36), (-.08, .16), (-.17, .06), (-.16, -.12)]
    for s in (-1, 1):
        opvlak(p, vlam_ if s < 0 else [(-x, z) for x, z in vlam_], (-5.26, s * .035, 2.02), (-s * 1., 0, 0), (0, 0, -1.), "laknieuw", ORANJE, .0)
    p.cyl((-5.98, 0, 2.24), (-5.98, 0, 1.98), .010, "laknieuw", INKT, 6)
    p.lathe([(.001, 1.58), (.07, 1.585), (.08, 1.62), (.15, 1.70), (.165, 1.80), (.15, 1.90), (.08, 1.97), (.001, 1.985)], "glow", rgb("#ffb347", 1.), 18, (-5.98, 0, 0))
    for k in range(9):
        t = 2 * PI * k / 9
        p.pipe([(-5.98 + r * math.cos(t), r * math.sin(t), z_) for r, z_ in ((.085, 1.62), (.156, 1.70), (.171, 1.80), (.156, 1.90), (.085, 1.97))], .008, "laknieuw", ROOD, 5)
    # its name on the back of his bench, for who comes after it
    write_on(p, "SPUTTER", (-3.375, 0, .74), (0, 1, 0), unit(np.array([-.23, 0, 1.])), .20, .012, "gloss", GOUD)
    return p


def stekel(p, at, uit, langs, h):
    """A soft plate on its back: a rounded triangle, thick below."""
    at, uit, langs = np.asarray(at, float), np.asarray(uit, float), np.asarray(langs, float)
    zij = unit(np.cross(uit, langs))
    rnd = np.array([at + langs * u * h * .62 + uit * v * h for u, v in ((-1, 0), (-.72, .42), (-.30, .82), (.10, 1.0), (.34, .88), (.62, .45), (1, 0))])
    mid = at + uit * h * .30
    for s in (-1, 1):
        P = np.array([[mid + zij * s * .045 + (q - mid) * f for q in rnd] for f in (.02, .55)] + [[q for q in rnd]])
        P[0:2] += zij * s * .0
        vlak(p, P, "laknieuw", ORANJE, zij * s)


def kop():
    """The head, looking ahead; the origin where it sits on the neck."""
    p = Part()
    S = [(-.40, .05, .10, .20, 0), (-.36, .20, -.02, .33, 0), (-.24, .33, -.12, .47, 0), (-.05, .40, -.16, .56, 0), (.15, .40, -.14, .56, 0), (.32, .36, -.10, .47, 0), (.50, .325, -.07, .33, 0),
         (.72, .32, -.06, .28, 0), (.92, .33, -.06, .30, 0), (1.06, .31, -.05, .31, 0), (1.16, .24, .0, .28, 0), (1.21, .11, .07, .21, 0), (1.22, .01, .13, .15, 0)]
    druppel(p, S, "laknieuw", GROEN, 30)
    # the palate and a row of little round teeth
    vlak(p, [[(x, y * w, -.055 + .02 * (1 - y * y)) for y in np.linspace(-.93, .93, 7)] for x, w in ((.20, .34), (.5, .31), (.8, .30), (1.0, .28), (1.10, .20))], "laknieuw", "#c8404a", (0, 0, -1))
    for s in (-1, 1):
        for x, y in ((.98, .265), (.76, .285)):
            p.lathe([(.001, -.125), (.025, -.115), (.040, -.075), (.040, -.02)], "gloss", WIT, 12, (x, s * y, 0))
        # nostrils on two bumps
        p.ball((1.04, s * .165, .275), .105, "laknieuw", GROEN, 18, 10).ball((1.115, s * .175, .315), .045, "gloss", "#0f4f49", 12, 8)
        # eyes: large, shining, looking ahead and a little up
        p.ball((.16, s * .265, .47), .215, "gloss", "#ffffff", 28, 16).ball((.285, s * .285, .515), .125, "gloss", "#ffb020", 22, 12).ball((.348, s * .290, .535), .078, "gloss", "#141a1c", 18, 10).ball((.392, s * .325, .585), .026, "gloss", "#ffffff", 10, 6)
        P = np.array([[(.232 * math.cos(b) * math.cos(g), .232 * math.sin(b), .232 * math.cos(b) * math.sin(g)) for b in np.linspace(-1.35, 1.35, 13)] for g in np.linspace(1.25, 3.0, 9)])
        q = Part()
        q.sheet(P, "laknieuw", GROEN2, None, True, two=True)
        p.put(q, [(.16, s * .265, .47)])
        p.pipe([(.16 + .245 * math.cos(1.05), s * (.265 + .245 * math.sin(1.05) * 0) + .17 * math.sin(b), .47 + .245 * math.sin(1.05) + .045 * math.cos(b * 1.6) - .015) for b in np.linspace(-1., 1., 9)], .032, "laknieuw", ORANJE, 8)
        # cheeks, whiskers, ears like fins, horns
        c = Part().ball((0, 0, 0), .11, "laknieuw", "#ff9c86", 16, 8)
        p.put(c, [(.52, s * .335, .08)], R=np.diag([1., .35, .8]))
        p.pipe(smooth([(1.02, s * .29, .10), (1.10, s * .46, .04), (.98, s * .66, .10), (.74, s * .74, .26), (.60, s * .70, .36)], 5), .020, "gloss", GOUD, 7)
        oor = [(-.10, s * .33, .20), (-.22, s * .60, .46), (-.40, s * .74, .50), (-.42, s * .62, .30), (-.52, s * .60, .14), (-.36, s * .46, .04), (-.20, s * .34, -.02)]
        oor = [tuple(o) for o in np.vstack([smooth(oor, 5), [oor[0]]])]
        m_ = np.array([-.24, s * .46, .20])
        vlak(p, np.array([[m_ + (np.array(o) - m_) * f + np.array([.045 * (1 - f), 0, 0]) for o in oor + oor[:1]] for f in (.02, .55, 1.)]), "laknieuw", ORANJE, (1, 0, 0), two=True)
        h = np.array(smooth([(-.10, s * .20, .50), (-.24, s * .27, .74), (-.46, s * .30, .88), (-.68, s * .27, .92)], 5))
        p.sweep(h, np.stack([np.cos(np.linspace(0, 2 * PI, 13)[:-1]), np.sin(np.linspace(0, 2 * PI, 13)[:-1])], 1) * .075, "gloss", ROOM, True, False, True, None, 80, None, False, np.linspace(1, .16, len(h)))
    # a tuft like flames between its horns
    for x, z_, h, y in ((.02, .54, .24, 0), (-.14, .54, .32, .06), (-.16, .54, .30, -.06), (-.30, .40, .26, 0), (-.38, .24, .20, 0)):
        b = np.array(smooth([(x, y, z_ - .06), (x - .05, y * 1.4, z_ + h * .5), (x - .20, y * 1.8, z_ + h)], 4))
        p.sweep(b, np.stack([np.cos(np.linspace(0, 2 * PI, 9)[:-1]) * 1.3, np.sin(np.linspace(0, 2 * PI, 9)[:-1])], 1) * .07, "laknieuw", ORANJE, True, False, True, None, 80, None, False, np.linspace(1, .12, len(b)))
    return p


def kaak():
    """The lower jaw with the tongue: hinges at the origin, which lies in the head at (.10, 0, -.06)."""
    p = Part()
    S = [(-.10, .20, -.10, .0, 0), (.05, .31, -.15, .02, 0), (.30, .305, -.16, .015, 0), (.60, .29, -.145, .01, 0), (.80, .27, -.12, .005, 0), (.93, .20, -.09, .0, 0), (.99, .08, -.05, -.015, 0), (1.0, .01, -.035, -.025, 0)]
    druppel(p, S, "laknieuw", GROEN2, 24)
    druppel(p, [(.05, .10, .0, .025, 0), (.25, .15, .005, .055, 0), (.55, .16, .005, .065, 0), (.75, .12, .005, .055, 0), (.84, .04, .01, .04, 0)], "gloss", "#f0566a", 16)
    for s in (-1, 1):
        for x, y in ((.80, .205), (.55, .245)):
            p.lathe([(.034, -.01), (.032, .05), (.018, .085), (.001, .092)], "gloss", WIT, 10, (x, s * y, 0))
    return p


def pinguin():
    """Sits on its bench, its nose ahead: the origin where it sits. Its hat and scarf have a colour of their own."""
    p = Part()
    t = np.linspace(0, 2 * PI, 27)[:-1]
    H = [(.0, .10, .10, 0), (.02, .19, .18, 0), (.12, .245, .225, .01), (.26, .250, .225, .015), (.40, .215, .195, .01), (.50, .165, .150, .0), (.56, .160, .150, .0), (.63, .190, .185, .01), (.72, .200, .195, .015), (.80, .175, .17, .01), (.86, .12, .115, 0), (.89, .05, .05, 0), (.893, .004, .004, 0)]
    P = np.array([np.column_stack([dx + b * np.cos(t), a * np.sin(t), np.full(len(t), z)]) for z, a, b, dx in H])
    p.sheet(P, "laknieuw", "#27324d", None, True, False, True, True)
    def huid(z, a):                                             # on its skin: how high, how far round from its nose
        i = np.interp(z, [h[0] for h in H], range(len(H)))
        A, B, D = (np.interp(i, range(len(H)), [h[k] for h in H]) for k in (1, 2, 3))
        return np.array([D + (B + .008) * math.cos(a), (A + .008) * math.sin(a), z])
    vlak(p, [[huid(z, a * w) for a in np.linspace(-1, 1, 11)] for z, w in ((.03, .55), (.08, .85), (.18, 1.0), (.30, 1.0), (.42, .92), (.50, .7), (.53, .45))], "laknieuw", WIT, (1, 0, 0))
    for s in (-1, 1):
        vlak(p, [[huid(.70 + .085 * math.sin(b) * f, s * .42 + .40 * math.cos(b) * f) for b in np.linspace(0, 2 * PI, 17)] for f in (.05, 1.)], "laknieuw", WIT, (1, 0, 0))
        e = huid(.725, s * .40)
        p.ball(e, .034, "gloss", "#11151a", 14, 8).ball(e + np.array([.026, s * .006, .016]), .011, "gloss", "#ffffff", 8, 5)
        c = Part().ball((0, 0, 0), .035, "laknieuw", "#ffb0a0", 12, 6)
        p.put(c, [huid(.655, s * .78)], R=np.diag([.6, .8, .6]))
        voet = Part()
        druppel(voet, [(-.10, .02, -.03, .02, 0), (-.05, .055, -.035, .03, 0), (.06, .085, -.035, .035, 0), (.14, .07, -.035, .02, 0), (.17, .015, -.03, -.01, 0)], "laknieuw", ORANJE, 14)
        p.put(voet, [(.25, s * .11, .035)], R=np.array([[.94, 0, -.34], [0, 1, 0], [.34, 0, .94]]))
    bek = Part()
    druppel(bek, [(-.06, .05, -.035, .040, 0), (.0, .052, -.03, .036, 0), (.06, .036, -.02, .022, 0), (.105, .01, -.010, .004, 0)], "gloss", ORANJE, 12)
    p.put(bek, [(.215, 0, .675)])
    # a woollen hat with a ball on it, and a scarf with one end flying behind
    p.lathe([(.202, .775), (.212, .79), (.212, .835), (.200, .85)], "lak", WIT, 24, (.012, 0, 0), squash=1.02).lathe([(.196, .845), (.175, .93), (.11, 1.0), (.03, 1.03), (.001, 1.032)], "lak", WIT, 24, (.012, 0, 0), squash=1.02)
    p.ball((.0, 0, 1.065), .058, "laknieuw", WIT, 14, 8)
    p.pipe([(.0 + .172 * math.cos(a), .180 * math.sin(a), .545 + .012 * math.sin(2 * a)) for a in np.linspace(0, 2 * PI, 25)[:-1]], .042, "lak", WIT, 9, loop=True)
    vlak(p, [[(-.16 - .30 * u, .06 + .10 * v + .04 * math.sin(5 * u), .545 + .05 * math.sin(4 * u) - .05 * u) for v in np.linspace(-.6, .6, 3)] for u in np.linspace(0, 1, 7)], "lak", WIT, (0, 0, 1), two=True)
    return p


def steel(p, vinnen):
    """A paddle on his right side: turns about the shoulders, which are the origin; the blade ahead of and beside the boat."""
    a, b = np.array([.40, .16, .36]), np.array([.46, .98, -1.32])
    d = unit(b - a)
    p.cyl(a, a + d * 1.42, .021, "laknieuw", "#d9a566", 10)
    zij = unit(np.cross(d, (1, 0, 0)))
    p.cyl(a - np.array([.085, 0, 0]), a + np.array([.085, 0, 0]), .024, "gloss", ROOD, 10)
    m = a + d * 1.62
    blad = [(-.045, -.30), (-.10, -.18), (-.115, .02), (-.105, .20), (-.05, .27), (.05, .27), (.105, .20), (.115, .02), (.10, -.18), (.045, -.30)]
    for s in (-1, 1):
        P = np.array([[m + np.array([x * f, 0, 0]) + d * z_ * f + zij * s * .017 * (1.4 - f) for x, z_ in blad + blad[:1]] for f in (.02, .6, 1.)])
        vlak(p, P, "laknieuw", GROEN if vinnen else ROOD, zij * s)
        opvlak(p, [(.06 * math.cos(t), .06 * math.sin(t)) for t in np.linspace(0, 2 * PI, 17)[:-1]] if s > 0 else [(.06 * math.cos(t), .06 * math.sin(t)) for t in np.linspace(0, 2 * PI, 17)[:-1]],
               m + zij * s * .024, unit(np.cross(zij * s, d)), d, "laknieuw", GOUD, .004)
    p.pipe([a + d * .60 + zij * .024 * math.cos(t) + np.array([.024 * math.sin(t), 0, 0]) for t in np.linspace(0, 2 * PI, 9)[:-1]], .012, "laknieuw", ROOD, 5, loop=True)
    if vinnen:
        for s, hand in ((-1, a), (1, a + d * .62)):
            q = np.array(smooth([(0, s * .17, .0), (.14, s * .22 + .02, .03 if s < 0 else -.06), tuple(hand)], 5))
            w = np.interp(np.linspace(0, 1, len(q)), [0, .4, .85, 1], [.9, 1.15, .85, .35])
            t = np.linspace(0, 2 * PI, 13)[:-1]
            p.sweep(q, np.stack([np.cos(t) * .030, np.sin(t) * .072], 1), "laknieuw", "#27324d", True, False, True, (0, 0, 1), 80, None, False, w)
    return p


def bever():
    """The drummer: sits facing the rowers, the origin on its cushion. Its arms are apart (RoeiStok)."""
    p = Part()
    t = np.linspace(0, 2 * PI, 25)[:-1]
    H = [(.0, .12, .12, 0), (.03, .20, .20, 0), (.14, .245, .24, .02), (.28, .235, .225, .02), (.42, .19, .18, .0), (.50, .17, .16, .0), (.58, .19, .19, .02), (.70, .195, .20, .025), (.80, .16, .165, .015), (.87, .09, .09, .0), (.89, .005, .005, 0)]
    BR, LI = "#8a5a35", "#d9ae7c"
    p.sheet(np.array([np.column_stack([dx + b * np.cos(t), a * np.sin(t), np.full(len(t), z)]) for z, a, b, dx in H]), "laknieuw", BR, None, True, False, True, True)
    def huid(z, a, o=.008):
        i = np.interp(z, [h[0] for h in H], range(len(H)))
        A, B, D = (np.interp(i, range(len(H)), [h[k] for h in H]) for k in (1, 2, 3))
        return np.array([D + (B + o) * math.cos(a), (A + o) * math.sin(a), z])
    vlak(p, [[huid(z, a * w) for a in np.linspace(-1, 1, 11)] for z, w in ((.04, .5), (.12, .85), (.24, .9), (.36, .8), (.44, .5))], "laknieuw", LI, (1, 0, 0))
    druppel(p, [(.12, .06, .55, .70, 0), (.17, .12, .54, .71, 0), (.25, .115, .55, .69, 0), (.29, .06, .58, .67, 0), (.30, .01, .62, .63, 0)], "laknieuw", LI, 18)
    p.ball((.295, 0, .672), .042, "gloss", "#2a1a12", 14, 8)
    p.box(.265, .285, -.045, -.003, .47, .565, "gloss", WIT, .01).box(.265, .285, .003, .045, .47, .565, "gloss", WIT, .01)
    for s in (-1, 1):
        e = huid(.735, s * .42, .0)
        p.ball(e, .036, "gloss", "#11151a", 14, 8).ball(e + np.array([.028, s * .004, .016]), .012, "gloss", "#ffffff", 8, 5)
        p.ball((.0, s * .175, .82), .058, "laknieuw", BR, 12, 8).ball((.022, s * .178, .822), .036, "laknieuw", LI, 10, 6)
        druppel(p, [(.10, .02, -.02, .03, s * .13), (.16, .06, -.04, .05, s * .13), (.27, .075, -.04, .06, s * .14), (.35, .05, -.03, .09, s * .14), (.37, .01, .0, .07, s * .14)], "laknieuw", LI, 12)
    # a captain's cap and a red neckerchief
    p.lathe([(.176, .81), (.180, .855), (.225, .90), (.215, .93), (.001, .955)], "laknieuw", WIT, 22, (.0, 0, 0)).lathe([(.181, .812), (.186, .82), (.186, .85), (.181, .858)], "laknieuw", "#23395f", 22)
    vlak(p, [[(.0 + r * math.cos(a), r * math.sin(a), z_) for a in np.linspace(-1.0, 1.0, 9)] for r, z_ in ((.176, .825), (.275, .800))], "gloss", INKT, (0, 0, 1), two=True)
    opvlak(p, [(.032 * math.cos(q) * (1 if k % 2 else .45), .032 * math.sin(q) * (1 if k % 2 else .45)) for k, q in enumerate(np.linspace(PI / 2 - PI / 5, PI / 2 + 2 * PI - PI / 5, 11)[:-1])], (.1885, 0, .836), (0, -1, 0), (0, 0, 1), "gloss", GOUD, .003)
    p.pipe([(.0 + .172 * math.cos(a), .178 * math.sin(a), .492) for a in np.linspace(0, 2 * PI, 21)[:-1]], .034, "laknieuw", ROOD, 8, loop=True)
    # the flat tail over the edge of the bench
    vlak(p, [[(-.18 - .42 * u, .13 * v * math.sin(PI * min(1, .25 + u * .7)) * 1.2, .05 + .10 * u * u) for v in np.linspace(-1, 1, 7)] for u in np.linspace(0, 1, 9)], "laknieuw", "#5d3b22", (0, 0, 1), two=True)
    return p


def stok():
    """One arm of the drummer with a stick; the shoulder is the origin, the drum ahead and below."""
    p = Part()
    p.pipe(smooth([(0, 0, 0), (.13, .015, -.09), (.25, .0, -.02)], 5), .046, "laknieuw", "#8a5a35", 10).ball((.26, 0, -.015), .055, "laknieuw", "#8a5a35", 12, 8)
    p.cyl((.20, 0, -.0), (.56, 0, .02), .014, "laknieuw", "#e3c08a", 8).ball((.575, 0, .021), .042, "laknieuw", ROOD, 12, 8)
    return p


def boei():
    """One bell buoy: a round float with its own colour, a cage of three bows, a lamp. The bell hangs apart (RoeiKlok) at z .98."""
    p = Part()
    p.lathe([(.05, -.55), (.22, -.45), (.36, -.12), (.38, .06), (.33, .20), (.20, .28), (.001, .30)], "lak", WIT, 26)
    p.lathe([(.381, .02), (.395, .035), (.395, .075), (.378, .09)], "laknieuw", WIT, 26)
    for k in range(3):
        a = 2 * PI * k / 3 + .4
        p.pipe([(r * math.cos(a), r * math.sin(a), z) for r, z in smooth([(.27, .22), (.27, .62), (.22, .98), (.06, 1.20), (.0, 1.22)], 4)], .022, "laknieuw", WIT, 7)
    p.pipe([(.268 * math.cos(a), .268 * math.sin(a), .62) for a in np.linspace(0, 2 * PI, 25)[:-1]], .018, "laknieuw", WIT, 6, loop=True)
    p.lathe([(.055, 1.20), (.055, 1.25), (.001, 1.25)], "laknieuw", INKT, 12).ball((0, 0, 1.30), .062, "glow", rgb("#ffd98a", 1.), 14, 8)
    return p


def klok():
    """The bell: hangs from the origin."""
    p = Part()
    p.lathe([(.198, -.30), (.205, -.275), (.165, -.20), (.135, -.10), (.105, -.045), (.04, -.02), (.001, -.018)], "gloss", GOUD, 24).lathe([(.001, -.06), (.095, -.07), (.150, -.20), (.186, -.29), (.198, -.30)][::-1], "gloss", "#b9831a", 24)
    p.cyl((0, 0, -.08), (0, 0, -.29), .010, "laknieuw", INKT, 6).ball((0, 0, -.30), .040, "gloss", "#8f6a1c", 12, 8).cyl((0, 0, 0), (0, 0, -.03), .03, "gloss", GOUD, 10)
    return p


def bord():
    """At the pier: a board in the shape of a wave, with the dragon, two paddles and the bells of the song on it. It looks along +x; the origin on the planks."""
    p = Part()
    for s in (-1, 1):
        p.cyl((0, s * .62, 0), (0, s * .62, 2.05), .05, "laknieuw", HOUT2, 12).ball((0, s * .62, 2.08), .075, "gloss", GOUD, 14, 8)
    vorm = [(-.95, .85), (.95, .85), (1.0, 1.45), (.92, 1.72), (.62, 1.80), (.35, 1.98), (.0, 2.05), (-.35, 1.98), (-.62, 1.80), (-.92, 1.72), (-1.0, 1.45)]
    for x, f, c in ((.05, 1., "#1f6f9e"), (.062, .93, "#37a7d8")):
        o = [(y * f, 1.42 + (z - 1.42) * f) for y, z in vorm]
        opvlak(p, [(-y, z) for y, z in o], (x, 0, 0), (0, -1, 0), (0, 0, 1), "laknieuw", c, 0)
        opvlak(p, o, (-x, 0, 0), (0, 1, 0), (0, 0, 1), "laknieuw", c, 0)
    W = np.array([(0, y, z) for y, z in vorm + vorm[:1]])
    vlak(p, [W + [-.05, 0, 0], W + [.05, 0, 0]], "laknieuw", WIT, (0, 0, -1), False, True)
    # a picture for who cannot read: the head of the dragon, waves, the round of bells
    for zij in (1, -1):
        X, R = zij * .064, (0, -zij, 0)
        def op(o, col, l=.0):
            opvlak(p, o, (X, 0, 0), R, (0, 0, 1), "laknieuw", col, l)
        def cir(y, z, r, n=20, r2=None):
            return [(y + r * math.cos(a), z + (r2 or r) * math.sin(a)) for a in np.linspace(0, 2 * PI, n + 1)[:-1]]
        for k in range(3):
            op([(y, 1.02 - .05 * k + .035 * math.sin(9 * y + 2 * k)) for y in np.linspace(-.86, .86, 25)] + [(.86, .90), (-.86, .90)], ("#9fdcf2", "#5fbfe4", "#2c8fc0")[k], .004 + .003 * k)
        op([(-.55, 1.06), (.36, 1.06), (.44, 1.20), (.30, 1.22), (-.50, 1.22), (-.62, 1.40), (-.70, 1.30)], GROEN, .016)
        op([(.28, 1.16), (.44, 1.18), (.46, 1.50), (.33, 1.52)], GROEN, .018)
        op(cir(.46, 1.56, .15), GROEN, .020)
        op(cir(.60, 1.52, .13, 20, .085), GROEN, .021)
        op(cir(.45, 1.62, .062), WIT, .024)
        op(cir(.465, 1.625, .032), INKT, .027)
        op([(.32, 1.66), (.22, 1.82), (.40, 1.70)], ROOM, .022)
        for y in (-.32, .02):
            op(cir(y, 1.32, .075), "#f2c39a", .019)
            op([(y - .06, 1.20), (y + .06, 1.20), (y + .05, 1.27), (y - .05, 1.27)], ROOD if y < 0 else "#2f7fd0", .018)
            op([(y + .04, 1.30), (y + .07, 1.31), (y + .19, 1.02), (y + .15, 1.01)], "#d9a566", .023)
        for k in range(9):
            a = PI * (.12 + .76 * k / 8)
            op(cir(-.02 + .62 * math.cos(a), 1.52 + .40 * math.sin(a), .040, 12), (ROOD, ORANJE, GOUD, "#8bd05a", GROEN, "#2f7fd0", "#8a5fd0", "#e36bb0", ROOD)[k], .012)
    # the bell he can hear from the pier hangs at the side
    p.cyl((0, .62, 1.90), (.26, .62, 1.90), .022, "laknieuw", INKT, 8)
    k = klok()
    p.put(k, [(.22, .62, 1.88)])
    return p


def bouw():
    return dict(RoeiRomp=romp, RoeiKop=kop, RoeiKaak=kaak, RoeiPinguin=pinguin, RoeiPeddel=lambda: steel(Part(), True), RoeiSpaan=lambda: steel(Part(), False), RoeiBever=bever, RoeiStok=stok,
                RoeiBoei=boei, RoeiKlok=klok, RoeiBord=bord)


loose("RoeiRomp", "RoeiKop", "RoeiKaak", "RoeiPinguin", "RoeiPeddel", "RoeiSpaan", "RoeiBever", "RoeiStok", "RoeiBoei", "RoeiBord", "RoeiKlok")


def foto(obs, out, put):
    from mathutils import Matrix, Euler
    def al(name, *a):
        if name in obs:
            return put(name, *a)
    al("RoeiRomp", 0, 0, 0)
    al("RoeiKop", *KOP)
    al("RoeiKaak", KOP[0] + .10, 0, KOP[2] - .06)
    if "RoeiKaak" in obs:
        obs["RoeiKaak"].matrix_world = obs["RoeiKaak"].matrix_world @ Matrix.Rotation(.32, 4, "Y")
    for x in RIJEN:
        for s in (-1, 1):
            al("RoeiPinguin", x, s * .44, .52)
            for n in ("RoeiPeddel",):
                o = al(n, x, s * .44, 1.02)
                if o and s < 0:
                    o.matrix_world = o.matrix_world @ Matrix.Scale(-1, 4, (0, 1, 0))
    al("RoeiSpaan", -3.05, .44, 1.05)
    al("RoeiBever", 4.10, 0, .55, PI)
    for s in (-1, 1):
        al("RoeiStok", 3.98, s * .17, .98, PI)
    al("RoeiBord", 2.0, -4.6, 1.4, PI / 2)
    al("RoeiBoei", -1.5, 5., 0)
    al("RoeiKlok", -1.5, 5., .98)
    z = Part()
    z.box(-200, 200, -200, 200, -.6, -.02, "turf", "#2d7fa6", 0)
    to_blender(z.pack(), "water", material)
    stage(-.6)
    setattr(bpy.context.scene.view_settings, "exposure", -1.0)
    beeld(out / "r1.png", (10.5, 6.5, 2.9), (1.2, 0, .9), 30)
    beeld(out / "r2.png", (8.8, 2.4, 3.1), (5.9, 0, 2.6), 34)
    beeld(out / "r3.png", (-9.8, 1.4, 3.6), (1., 0, .9), 30)
    beeld(out / "r4.png", (.6, 3.4, 2.5), (1.6, 0, .8), 30)
    beeld(out / "r5.png", (1.2, 1.6, 2.2), (4.1, 0, .9), 32)
    beeld(out / "r6.png", (2.0, 1.6, 2.6), (2.0, -4.6, 2.6), 34)
    beeld(out / "r7.png", (-1.5, 8.4, 1.4), (-1.5, 5, .5), 36)
    beeld(out / "r8.png", (0., 13.5, 3.2), (0., 0, 1.1), 34)


if __name__ == "__main__":
    go(bouw(), foto)
