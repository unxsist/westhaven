"""The building box of ZOEF: six noses, six bellies, six pairs of wings and six tails that all fit on each other, so 1296 little planes; and the tiles on both sides of it
where he changes them. The same measures as zoef.py: metres, +x ahead, z 0 the ground; the belly runs from x -2.1 to 1.355, the propeller turns at x 2.44.
Nothing in front of x 2.40 comes nearer than a metre to the middle: there go the blades.
  blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P bouwdoos.py -- [--only A,B] [--foto DIR]"""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from zoef import *

ZWART, ROZE, HAAI, HAAIWIT, ZACHT, SCHUB, BUIK, STAART, ZILVER, WORST, BROOD = "#15181c", "#ff8fb0", "#5f86a3", "#eef3f5", "#d8f0ff", "#46a94e", "#ffc75a", "#ff7a1f", "#cfd6dc", "#c9502e", "#e2a050"
NOEP = ("#e2362b", "#ffc62b", "#38b6ff", "#4fd16a", "#ffffff", "#a86bff")
XZ = np.array([[1, 0, 0], [0, 0, -1], [0, 1, 0]], float)        # a drawing (ahead, up) that stands upright


def ei(p, at, r, col, mat="laknieuw", seg=22, rows=14, R=None):
    p.put(Part().ball((0, 0, 0), 1.0, mat, col, seg, rows), [at], scale=np.array([r], float), R=R)
    return p


def bol(p, vorm_, dik, col, at=(0, 0, 0), R=None, mat="laknieuw", rings=6, mid=None, rug=None):
    """A drawing blown up like a cushion; star shaped round mid. rug: the colour of its other side."""
    v = np.asarray(vorm_, float)
    if np.sum(v[:, 0] * np.roll(v[:, 1], -1) - np.roll(v[:, 0], -1) * v[:, 1]) < 0:
        v = v[::-1]
    m = v.mean(0) if mid is None else np.asarray(mid, float)
    t = np.linspace(0, PI / 2, rings + 1)
    q = Part()
    for s in (1, -1):
        G = np.array([np.column_stack([m + (v - m) * max(math.cos(a), .004), np.full(len(v), s * dik * math.sin(a))]) for a in t])
        q.sheet(G, mat, col if s > 0 or rug is None else rug, None, True, False, True, s > 0)
    p.put(q, [at], R=R)
    return p


def huid(p, a, b, kleur, n=34, seg=48, extra=0.0):
    """The skin from x a to x b; kleur(x, angle) with the angle from the left side (+y) over the top."""
    xs = np.linspace(a, b, n + 1)
    t = np.linspace(0, 2 * PI, seg + 1)[:-1]
    r, z = np.interp(xs, XS, RS) + extra, np.interp(xs, XS, ZS)
    P = np.array([np.column_stack([np.full(seg, x), q * np.cos(t), w + q * np.sin(t)]) for x, q, w in zip(xs, r, z)])
    C = np.array([[rgb(kleur((xs[i] + xs[i + 1]) / 2, t[j] + PI / seg)) for j in range(seg)] for i in range(n)], F)
    p.sheet(P, "laknieuw", C, None, True, False, True, False)


# ---------------------------------------------------------------- noses
def koepel(p, kleur, rand=WIT, mond=DONKER):
    huid(p, 1.36, 2.50, kleur, 22)
    t = np.linspace(0, 2 * PI, 37)[:-1]
    p.sheet(np.array([np.column_stack([np.full(36, 1.355), r * np.cos(t), MID + r * np.sin(t)]) for r in (.87, .70)]), "laknieuw", rand, None, False, False, True, False)
    p.sheet(np.array([np.column_stack([np.full(36, x), r * np.cos(t), MID + r * np.sin(t)]) for x, r in ((2.50, .45), (2.42, .40), (2.40, .02))]), "laknieuw", mond, None, False, False, True, False)
    p.pipe(np.column_stack([np.full(36, 1.36), .872 * np.cos(t), MID + .872 * np.sin(t)]), .035, "laknieuw", rand, 8, loop=True)


def oog(p, x, y, z, r=.285, iris="#2b78c9", pupil=1.0, wit="#ffffff"):
    s = 1 if y > 0 else -1
    p.ball((x, y, z), r, "gloss", wit, 26, 16)
    ei(p, (x + .155 * r / .285, y - s * .025, z + .085 * r / .285), (.165 * r / .285,) * 3, iris, "gloss")
    ei(p, (x + .235 * r / .285, y - s * .035, z + .125 * r / .285), (.098 * r / .285 * pupil,) * 3, ZWART, "gloss")
    p.ball((x + .285 * r / .285, y, z + .19 * r / .285), .032, "gloss", "#ffffff", 10, 6)


def lid(p, x, y, z, col, r=.315, van=1.15, tot=2.9, kantel=0.0):
    q = Part()
    P = np.array([[(r * math.cos(b) * math.cos(g), r * math.sin(b), r * math.cos(b) * math.sin(g)) for b in np.linspace(-1.25, 1.25, 13)] for g in np.linspace(van, tot, 9)])
    q.sheet(P, "laknieuw", col, None, True, two=True)
    p.put(q, [(x, y, z)], R=rotx(kantel))


def lach(p, r=.70, a0=212, a1=328, col="#4a0b0e", dik=.045):
    m = [(neus(r) + .012, r * math.cos(g), MID + r * math.sin(g)) for g in np.radians(np.linspace(a0, a1, 21))]
    p.pipe(m, dik, "laknieuw", col, 9)
    for e in (m[0], m[-1]):
        p.ball(e, dik * 1.45, "laknieuw", col, 10, 7)


def blos(p, col="#ff8d7a"):
    for s in (-1, 1):
        ei(p, (neus(.74) - .035, s * .685, MID - .20), (.0714, .17, .17), col, seg=18, rows=10)


def neus0():
    p = Part()
    koepel(p, lambda x, a: ROOD)
    for s in (-1, 1):
        oog(p, 1.98, s * .40, MID + .80)
        lid(p, 1.98, s * .40, MID + .80, ROOD)
    blos(p)
    lach(p)
    return p


def neus_haai():
    """A shark that is glad to see him: a wide grin full of teeth below the propeller."""
    p = Part()
    koepel(p, lambda x, a: HAAIWIT if math.sin(a) < -.13 else HAAI, HAAIWIT, "#7a1f2b")
    for s in (-1, 1):
        oog(p, 1.92, s * .52, MID + .70, .25, "#ffc62b", .9)
        lid(p, 1.92, s * .52, MID + .70, HAAI, .278, 1.25, 2.9, s * .30)
    # the mouth: a dark red band round the lower half, teeth on both edges
    g = np.radians(np.linspace(196, 344, 31))
    q = lambda r, a, uit=.012: (neus(r) + uit, r * math.cos(a), MID + r * math.sin(a))
    p.sheet(np.array([[q(r, a) for a in g] for r in (.56, .65, .74, .81)]), "laknieuw", "#8f1d2c", None, True, two=True)
    for i in range(12):
        a0, a1 = np.radians(199 + 11.9 * i), np.radians(199 + 11.9 * (i + 1))
        for r0, r1 in ((.55, .67), (.82, .70)):
            am, w = (a0 + a1) / 2, .5
            A, B, D = np.array(q(r0, a0, .02)), np.array(q(r0, a1, .02)), np.array(q(r1, am, .055))
            top = (A + B) / 2 + (.045, 0, 0)
            p.add("gloss", [A, B, D, top], [[0, 3, 2], [3, 1, 2], [0, 2, 3], [3, 2, 1], [0, 1, 3], [1, 0, 3]], None, None, "#ffffff")
    for s in (-1, 1):                                            # its gills
        for k in range(3):
            x = 1.50 + .13 * k
            r = straal(x) + .008
            p.pipe([(x + .05 * math.sin(u * 3), s * r * math.cos(u), MID + r * math.sin(u)) for u in np.linspace(-.15, .42, 9)], .022, "laknieuw", "#3d5f78", 7)
    return p


def neus_bij():
    p = Part()
    koepel(p, lambda x, a: ZWART if 1.52 < x < 1.74 else GEEL, ZWART, "#3b2a12")
    for s in (-1, 1):
        ei(p, (1.95, s * .47, MID + .60), (.26, .22, .34), "#20140c", "gloss", 26, 18, rotx(-s * .35))
        p.ball((2.16, s * .50, MID + .78), .075, "gloss", "#ffffff", 12, 8).ball((2.19, s * .40, MID + .66), .035, "gloss", "#ffffff", 10, 6)
        u = np.linspace(0, 1, 14)
        p.pipe(np.column_stack([1.72 + .30 * u, s * (.18 + .30 * u ** 1.6), MID + .84 + .62 * np.sin(u * 1.7)]), .032, "laknieuw", ZWART, 9)
        p.ball((2.03, s * .49, MID + 1.47), .115, "laknieuw", ROOD, 18, 12)
        for k in range(3):                                       # lashes
            p.pipe([(1.98 + .02 * k, s * (.62 + .05 * k), MID + .84 - .10 * k), (2.0 + .02 * k, s * (.74 + .06 * k), MID + .95 - .10 * k)], .014, "laknieuw", ZWART, 6)
    blos(p, "#ff9a4a")
    lach(p, .68, 218, 322, "#3b1d08", .04)
    return p


def neus_draak():
    p = Part()
    koepel(p, lambda x, a: BUIK if math.sin(a) < -.62 else (SCHUB if (int(x * 9) + int(a * 48 / 6.2832 / 3)) % 2 else "#3f9c47"), BUIK, "#7a2410")
    for s in (-1, 1):
        oog(p, 1.86, s * .46, MID + .78, .27, "#ffcf2e", .8)
        lid(p, 1.86, s * .46, MID + .78, "#358a3d", .30, 1.05, 2.9, s * .22)
        u = np.linspace(0, 1, 13)
        q = Part()                                               # its horns
        for i in range(12):
            q.cyl((1.62 - .55 * u[i] ** 1.4, s * (.38 + .22 * u[i]), MID + .80 + .72 * u[i] ** .8), (1.62 - .55 * u[i + 1] ** 1.4, s * (.38 + .22 * u[i + 1]), MID + .80 + .72 * u[i + 1] ** .8), .115 * (1 - u[i]) + .012, "laknieuw", "#fff0cf", 14, .115 * (1 - u[i + 1]) + .012, False)
        p.merge(q)
        ei(p, (2.36, s * .17, MID + .60), (.10, .11, .09), "#358a3d").ball((2.435, s * .17, MID + .61), .045, "laknieuw", "#1d3b20", 10, 7)
        bol(p, smooth([(0, -.22), (.30, -.34), (.18, -.10), (.44, 0), (.18, .12), (.30, .36), (0, .24)], 4), .035, STAART, (1.62, s * .80, MID + .22), np.array([[-.35, 0, -.94 * s], [s * .94, 0, -.35], [0, 1, 0]], float))
        ei(p, (neus(.66) + .03, s * .30, MID - .56), (.05, .055, .12), "#ffffff", "gloss", 12, 8)
    lach(p, .66, 205, 335, "#1d5a26", .05)
    return p


def neus_robot():
    p = Part()
    koepel(p, lambda x, a: "#e2362b" if 1.60 < x < 1.70 else ZILVER, ROOD, "#2a3138")
    for k in range(20):
        a = 2 * PI * k / 20
        p.ball((1.50, .855 * math.cos(a), MID + .855 * math.sin(a)), .03, "staal", "#8f999f", 8, 5)
    for s in (-1, 1):
        q = np.array([.80, s * .22, .56]) / np.linalg.norm([.80, .22, .56])
        A = np.array([1.80, s * .43, MID + .66])
        p.cyl(A, A + q * .28, .255, "laknieuw", "#2f7fd0", 28).cyl(A + q * .28, A + q * .34, .285, "laknieuw", "#ffffff", 28)
        p.cyl(A + q * .33, A + q * .352, .215, "glow", "#bff6ff", 28).cyl(A + q * .35, A + q * .366, .09, "gloss", ZWART, 20)
        p.cyl((1.75, s * .84, MID + .05), (1.75, s * 1.02, MID + .05), .16, "laknieuw", ROOD, 22).cyl((1.75, s * 1.0, MID + .05), (1.75, s * 1.10, MID + .05), .06, "staal", "#8f999f", 12)
    p.pipe([(1.62, 0, MID + .86), (1.58, 0, MID + 1.30)], .025, "staal", "#8f999f", 8).ball((1.58, 0, MID + 1.36), .085, "glow", "#ff5a3a", 16, 10)
    for y in np.linspace(-.42, .42, 7):                          # a mouth of little lamps
        g = math.radians(270) + y * 1.15
        p.put(Part().box(-.02, .02, -.052, .052, -.065, .065, "glow", ("#ffd23f", "#4fd16a", "#ff5a3a")[int(abs(y) * 7) % 3], .012), [(neus(.67) + .02, .67 * math.cos(g), MID + .67 * math.sin(g))], R=rotx(g - 1.5 * PI))
    return p


def neus_taart():
    """A scoop of strawberry ice in a waffle, with sprinkles and a cherry."""
    p = Part()
    koepel(p, lambda x, a: "#ffa9c4", "#c98a45", "#7d3b22")
    t = np.linspace(0, 2 * PI, 73)[:-1]
    P = np.array([np.column_stack([np.full(72, x) + (.09 * np.sin(5 * t) + .05 * np.sin(9 * t + 1)) * k, (np.interp(x, XS, RS) + d) * np.cos(t), MID + (np.interp(x, XS, RS) + d) * np.sin(t)]) for x, d, k in ((1.36, .035, 0), (1.55, .05, .4), (1.72, .045, 1), (1.76, .0, 1))])
    p.sheet(P, "laknieuw", np.array([[rgb("#e0a35c" if (i + j // 4) % 2 else "#c98a45") for j in range(72)] for i in range(3)], F), None, True, False, True, False)
    r = np.random.default_rng(3)
    for k in range(64):
        x, a = 1.85 + .5 * r.random(), r.random() * 6.283
        R_ = straal(x) + .008
        d = unit(np.array([.3 * r.normal(), -math.sin(a) * r.normal(), math.cos(a) * r.normal()]) + 1e-3)
        c = np.array([x, R_ * math.cos(a), MID + R_ * math.sin(a)])
        p.cyl(c - d * .045, c + d * .045, .017, "laknieuw", NOEP[k % 6], 7)
    for s in (-1, 1):
        oog(p, 1.98, s * .40, MID + .72, .25, "#7a4a2c", 1.15)
        lid(p, 1.98, s * .40, MID + .72, "#ff8fb0", .278, 1.45, 2.9)
    p.ball((1.62, 0, MID + 1.03), .21, "gloss", "#d3122b", 26, 18)
    u = np.linspace(0, 1, 9)
    p.pipe(np.column_stack([1.62 - .14 * u ** 2, .10 * u, MID + 1.22 + .30 * u]), .018, "laknieuw", "#5d7a2a", 7)
    blos(p, "#ff6f96")
    lach(p, .68, 215, 325, "#7d1f35", .042)
    return p


# ---------------------------------------------------------------- bellies: the skin with its two places, and what it stands on
def zitjes(p, rand=LEER, lijst=WIT):
    for x in (.12, -.95):
        o = np.array([(x + .37 * math.cos(g), .35 * math.sin(g)) for g in np.linspace(0, 2 * PI, 29)[:-1]])
        rim = np.array([(a_, b_, MID + math.sqrt(max(.01, straal(a_) ** 2 - b_ ** 2)) + .005) for a_, b_ in o])
        top = lambda a_, b_: MID + math.sqrt(max(.01, straal(a_) ** 2 - b_ ** 2)) + .016
        G = np.array([[(x + (u_ - x) * k, v_ * k, top(x + (u_ - x) * k, v_ * k)) for u_, v_ in o] for k in (.02, .35, .68, 1.0)])
        p.sheet(G, "fabric", "#1d1715", None, False, False, True, bool(np.cross(G[1, 0] - G[0, 0], G[0, 1] - G[0, 0])[2] < 0))
        p.pipe(rim, .052, "fabric", rand, 9, loop=True)
        g = np.linspace(-1.05, 1.05, 11)
        P = np.array([[(x + .40 + .10 * math.cos(b) - k * .10, .36 * math.sin(b), MID + math.sqrt(straal(x + .45) ** 2 - (.36 * math.sin(b)) ** 2) - .02 + .30 * k * math.cos(b * .8)) for b in g] for k in (0, 1)])
        p.sheet(P, "darkglass", "#a9dcee", None, True, two=True)
        p.pipe(P[1], .016, "laknieuw", lijst, 6)


def pijpen(p):
    for s in (-1, 1):
        p.pipe([(1.1, s * .40, MID - .72), (.4, s * .42, MID - .74), (-.5, s * .40, MID - .60), (-.8, s * .42, MID - .56)], .055, "staal", "#9aa3a9", 9)


def been(p, s, col=WIT):
    p.cyl((.86, s * .52, .95), (.98, s * .95, .42), .055, "laknieuw", col, 10)


def wielen(p, col=ROOD, naaf=WIT, poot=WIT):
    for s in (-1, 1):
        been(p, s, poot)
        q = Part().lathe([(.001, -.46), (.10, -.42), (.19, -.22), (.21, .05), (.15, .32), (.06, .46), (.001, .49)], "laknieuw", col, 18)
        p.put(q, [(.96, s * .95, .40)], R=np.array([[0, 0, 1], [0, 1, 0], [-1, 0, 0]]))
        p.cyl((1.0, s * .95 - .075, .27), (1.0, s * .95 + .075, .27), .27, "rubber", DONKER, 22).cyl((1.0, s * .95 - .085, .27), (1.0, s * .95 + .085, .27), .11, "laknieuw", naaf, 14)


def romp0():
    p = Part()
    huid(p, -2.1, 1.36, lambda x, a: GEEL)
    zitjes(p)
    for s in (-1, 1):
        x = -.62
        dr = (straal(-.25) - straal(-1.05)) / .8
        write_on(p, "ZOEF", (x, s * (straal(x) + .012), MID - .10), (s * 1.0, dr, 0), (0, 0, 1), .36, .03, "laknieuw", BLAUW, spacing=1.05)
    wielen(p)
    pijpen(p)
    return p


def romp_haai():
    """Blue above, white below, a fin behind his back; it stands on flippers."""
    p = Part()
    huid(p, -2.1, 1.36, lambda x, a: HAAIWIT if math.sin(a) < -.13 else HAAI)
    zitjes(p, "#2f4b5f")
    q = Part().prism([tuple(v) for v in smooth([(-1.42, .36), (-1.98, .26), (-2.10, .92), (-1.98, 1.02), (-1.72, .78)], 5)], -.05, .05, "laknieuw", HAAI)
    p.put(q, [(0, 0, MID)], R=XZ)
    for s in (-1, 1):
        been(p, s, HAAI)
        bol(p, smooth([(-.30, -.10), (.10, -.16), (.62, -.34), (.72, -.10), (.66, .08), (.72, .30), (.10, .16), (-.30, .10)], 4), .075, ORANJE, (.86, s * .95, .13))
        ei(p, (.80, s * .95, .20), (.24, .15, .15), ORANJE)
        for k in (-1, 0, 1):
            p.pipe([(1.02, s * .95 + .05 * k, .205), (1.48, s * .95 + .20 * k, .15)], .018, "laknieuw", "#d55f10", 6)
    for s in (-1, 1):
        for k, (x, z, r) in enumerate(((-.3, .02, .07), (.55, .20, .05), (-1.2, .12, .055), (.9, -.02, .045))):
            y = s * math.sqrt(max(.01, straal(x) ** 2 - z * z))
            ei(p, (x, y, MID + z + (.09 if x < -1 else 0)), (r, .012, r), "#7fa6c0", seg=14, rows=8)
    pijpen(p)
    return p


def romp_bij():
    """Stripes, a collar of fluff, and four boots."""
    p = Part()
    huid(p, -2.1, 1.36, lambda x, a: ZWART if int((x + 2.3) / .36) % 2 else GEEL, 48)
    zitjes(p, "#fff3cf", GEEL)
    r = np.random.default_rng(8)
    for k in range(70):
        a = 2 * PI * k / 70
        q = .80 + .05 * r.random()
        ei(p, (1.18 + .10 * r.random(), q * math.cos(a), MID + q * math.sin(a)), (.13, .085, .085), "#fff0b8" if k % 3 else "#ffe28a", seg=8, rows=6)
    for x in (.92, -.55):
        for s in (-1, 1):
            u = np.linspace(0, 1, 9)
            p.pipe(np.column_stack([x + .10 * np.sin(u * 3), s * (.50 + .42 * u), .92 - .60 * u]), .05, "laknieuw", ZWART, 8)
            y = s * .93
            p.cyl((x, y, .14), (x, y, .44), .12, "gloss", ROOD, 18, .135).cyl((x, y, .40), (x, y, .47), .15, "gloss", "#ffffff", 18)
            ei(p, (x + .11, y, .14), (.27, .145, .13), ROOD, "gloss")
            p.cyl((x + .10, y, .0), (x + .10, y, .06), .20, "rubber", DONKER, 18)
    pijpen(p)
    return p


def romp_draak():
    """Scales, a belly of plates, spikes along its back, and feet with claws."""
    p = Part()
    huid(p, -2.1, 1.36, lambda x, a: (BUIK if int((x + 3) / .19) % 2 else "#f0ae3e") if math.sin(a) < -.62 else (SCHUB if (int((x + 3) * 7) + int(a * 48 / 6.2832 / 3)) % 2 else "#3f9c47"), 48)
    zitjes(p, "#7a4a2c", BUIK)
    for x, h in ((1.12, .30), (.80, .34), (-.42, .32), (-1.52, .40), (-1.90, .34)):
        q = Part().prism([(x + .20, -.05), (x - .06, h), (x - .22, -.05)], -.05, .05, "laknieuw", STAART)
        p.put(q, [(0, 0, MID + straal(x) + float(np.interp(x, XS, ZS)) - MID)], R=XZ)
    for s in (-1, 1):
        ei(p, (.82, s * .66, .74), (.30, .20, .34), "#3f9c47")
        p.cyl((.86, s * .80, .62), (.92, s * .93, .22), .13, "laknieuw", SCHUB, 16, .11)
        ei(p, (1.06, s * .95, .14), (.33, .22, .14), SCHUB)
        for k in (-1, 0, 1):
            q = Part().lathe([(.065, 0), (.045, .09), (.001, .19)], "gloss", "#fff0cf", 10)
            p.put(q, [(1.33, s * .95 + .13 * k, .10)], R=roty(PI / 2 + .25))
    pijpen(p)
    return p


def romp_raket():
    """White with red squares like a rocket, round windows, and landing legs with plates."""
    p = Part()
    blok = lambda x, a: ROOD if (.86 < x < 1.20 or -1.86 < x < -1.52) and (int((x + 3) / .17) + int(a / 6.2832 * 16)) % 2 else WIT
    huid(p, -2.1, 1.36, blok, 61)
    zitjes(p, "#2a3138", ROOD)
    for s in (-1, 1):
        for x in (-.42, .52):
            y = straal(x)
            M = np.array([[1, 0, 0], [0, 0, s], [0, 1, 0]], float)
            q = Part().lathe([(.20, -.06), (.20, .03), (.15, .045), (.145, .02)], "laknieuw", BLAUW, 26).lathe([(.15, .012), (.001, .05)], "gloss", "#9fdcff", 26)
            p.put(q, [(x, s * y * .985, MID + .02)], R=M)
        # a landing leg
        for x0, x1 in ((.98, 1.30), (.30, .02)):
            p.cyl((x0, s * .50, .82), (x1, s * 1.05, .14), .045, "staal", "#9aa3a9", 10)
            p.lathe([(.001, .0), (.20, .0), (.21, .04), (.10, .10), (.001, .12)], "laknieuw", GEEL, 20, (x1, s * 1.05, .01))
        p.cyl((1.10, s * .72, .54), (.20, s * .72, .54), .03, "staal", "#9aa3a9", 8)
    pijpen(p)
    return p


def romp_worst():
    """A sausage in its bun with mustard; it rolls on doughnuts."""
    p = Part()
    huid(p, -2.1, 1.36, lambda x, a: WORST)
    zitjes(p, "#ffe9b8", "#ffe9b8")
    for s in (-1, 1):
        ei(p, (-.28, s * .52, MID - .26), (1.62, .50, .58), BROOD, seg=40, rows=22, R=rotx(-s * .30))
        ei(p, (-.28, s * .40, MID - .20), (1.52, .46, .56), "#fbe3ae", seg=36, rows=18, R=rotx(-s * .30))
        r = np.random.default_rng(5 + s)
        for k in range(26):                                      # sesame
            x, g = -.28 + 1.25 * (2 * r.random() - 1), -.75 + 1.1 * r.random()
            q = math.sqrt(max(0, 1 - ((x + .28) / 1.62) ** 2))
            v = rotx(-s * .30) @ np.array([0, s * .50 * q * math.cos(g), .58 * q * math.sin(g)])
            ei(p, (x, s * .52 + v[1], MID - .26 + v[2]), (.045, .024, .024), "#fff6dc", seg=8, rows=6)
        # mustard, in waves along its flank above the bun
        u = np.linspace(-1.75, 1.15, 74)
        hoek = .62 + .16 * np.sin(u * 9.5)
        p.pipe(np.array([(x, s * (straal(x) + .012) * math.cos(h), float(np.interp(x, XS, ZS)) + (straal(x) + .012) * math.sin(h)) for x, h in zip(u, hoek)]), .05, "gloss", "#ffcc1f", 9)
        been(p, s, "#ffe9b8")
        a = np.linspace(0, 2 * PI, 33)[:-1]
        p.pipe(np.column_stack([1.0 + .17 * np.cos(a), np.full(32, s * .95), .27 + .17 * np.sin(a)]), .105, "laknieuw", BROOD, 14, loop=True)
        p.pipe(np.column_stack([1.0 + .17 * np.cos(a), np.full(32, s * .985 + s * .012 * np.sin(5 * a)), .27 + .17 * np.sin(a)]), .093, "gloss", ROZE if s > 0 else "#7d3b22", 14, loop=True)
        for k in range(16):
            b = r.random() * 6.283
            ei(p, (1.0 + (.17 + .05 * r.normal() * .6) * math.cos(b), s * 1.078, .27 + .17 * math.sin(b)), (.022, .010, .010), NOEP[k % 6], seg=7, rows=5, R=roty(b * 3))
    pijpen(p)
    return p


# ---------------------------------------------------------------- wings, both at once
def tiplamp(p, x=.30, y=3.47, z=1.13):
    for s in (-1, 1):
        p.ball((x, s * y, z), .075, "glow", "#ff4a3a" if s < 0 else "#3aff7a", 10, 7)


def spiegel(p, maak):
    """The right wing (+y), and the same on the left."""
    q = Part()
    maak(q)
    p.merge(q)
    p.put(q, [(0, 0, 0)], scale=np.array([[1., -1., 1.]]))
    return p


def helling(p, a):
    """Lifts a flat wing towards its tip."""
    for l in p.mats.values():
        for e in l:
            e[0] = e[0] + np.column_stack([np.zeros(len(e[0])), np.zeros(len(e[0])), a * np.abs(e[0][:, 1]) ** 1.3])
    return p


def vleugel0():
    p = Part()
    vleugel(p, .35, 3.5, 1.42, 1.02, "laknieuw", lambda y: WIT if 2.35 < abs(y) < 2.85 else ROOD)
    for s in (-1, 1):
        opvlak(p, ster(.30), (.35, s * 1.72, 1.02 + .10 * (1.72 / 3.5) ** 1.3 * .98 + .075), (0, -1, 0), (1, 0, 0), "laknieuw", WIT)
    tiplamp(p)
    return p


def vleugel_haai():
    p = Part()

    def een(q):
        w = smooth([(1.00, .30), (.72, 1.40), (.10, 2.60), (-.62, 3.52), (-.80, 3.46), (-.52, 2.50), (-.34, 1.40), (-.42, .30)], 5)
        bol(q, w, .085, HAAI, mid=(.12, 1.35), rug=HAAIWIT)
        for k in range(3):
            q.pipe([(.30 - .22 * k, 1.35 + .42 * k, .088 - .012 * k), (-.18 - .20 * k, 1.60 + .42 * k, .070 - .010 * k)], .016, "laknieuw", "#4a7088", 6)
    helling(spiegel(p, een), .045)
    p2 = Part()
    p2.put(p, [(0, 0, 1.02)])
    tiplamp(p2, -.68, 3.40, 1.02 + .045 * 3.4 ** 1.3)
    return p2


def vleugel_bij():
    p = Part()

    def een(q):
        for a, b, x, y, turn, z in ((1.75, .62, .55, 1.85, .10, .10), (1.25, .48, -.42, 1.45, -.38, .02)):
            t = np.linspace(0, 2 * PI, 45)[:-1]
            o = np.column_stack([b * np.sin(t) * (1 + .25 * np.cos(t)), a * np.cos(t)]) @ np.array([[math.cos(turn), math.sin(turn)], [-math.sin(turn), math.cos(turn)]])
            bol(q, o + (x, y), .05, ZACHT, (0, 0, z), mat="gloss")
            q.pipe(np.column_stack([o + (x, y), np.full(44, z)]), .035, "laknieuw", "#ffffff", 8, loop=True)
            for d in (-.55, -.18, .20, .56):                     # the veins
                m = np.array([[b * .8 * d * math.sin(PI * u) * 1.1, -a * .92 + a * 1.75 * u] for u in np.linspace(0, .97, 9)]) @ np.array([[math.cos(turn), math.sin(turn)], [-math.sin(turn), math.cos(turn)]])
                q.pipe(np.column_stack([m + (x, y), z + .052 * np.sqrt(np.maximum(.02, 1 - (np.linspace(-1, 1, 9)) ** 2)) + .004]), .014, "laknieuw", "#8fc3e6", 6)
    helling(spiegel(p, een), .06)
    p2 = Part()
    p2.put(p, [(0, 0, 1.12)])
    tiplamp(p2, .72, 3.52, 1.22 + .06 * 3.5 ** 1.3)
    return p2


def vleugel_draak():
    p = Part()

    def een(q):
        # a wrist, four fingers and the skin between them
        pols = np.array([1.02, 1.55, .30])
        einden = np.array([(.62, 3.62, .06), (-.62, 3.05, .0), (-1.10, 2.10, -.04), (-1.02, 1.05, -.04), (-.62, .42, -.02)])
        schouder = np.array([.55, .45, .0])
        q.pipe([schouder, (.86, 1.0, .20), pols], .085, "laknieuw", SCHUB, 12)
        for e in einden[:-1]:
            u = np.linspace(0, 1, 11)[:, None]
            L = pols * (1 - u) + e * u + np.array([0, 0, .16]) * np.sin(u * PI)
            for i in range(10):
                q.cyl(L[i], L[i + 1], .055 * (1 - .75 * u[i, 0]), "laknieuw", SCHUB, 10, .055 * (1 - .75 * u[i + 1, 0]))
            q.ball(e, .03, "laknieuw", "#fff0cf", 8, 6)
        ei(q, pols, (.12, .12, .12), "#3f9c47")
        q.put(Part().lathe([(.06, 0), (.04, .12), (.001, .26)], "gloss", "#fff0cf", 12), [pols], R=rotx(-.5) @ roty(.5))
        ster_ = [einden[0], einden[1], einden[2], einden[3], einden[4]]
        for A, B in zip(ster_[:-1], ster_[1:]):
            G = []
            for u in np.linspace(0, 1, 10):
                rij = []
                for w in np.linspace(0, 1, 11):
                    a_, b_ = pols * (1 - u) + A * u, pols * (1 - u) + B * u
                    c = a_ * (1 - w) + b_ * w
                    c = c + (pols - c) * .22 * math.sin(PI * w) * u ** 2 + np.array([0, 0, .16 * math.sin(u * PI) - .07 * math.sin(PI * w) * math.sin(PI * min(1, u * .9))])
                    rij.append(c)
                G.append(rij)
            C = np.array([[rgb("#ff8a2b" if i < 6 else "#ff6a1c" if i < 8 else "#e2501a")] * 10 for i in range(9)], F)
            q.sheet(np.array(G), "laknieuw", C, None, True, two=True)
        bol(q, [(.55, .30), (1.0, 1.50), (.4, 1.35), (-.62, .42), (-.55, .28)], .05, "#ff8a2b", (0, 0, .02), mid=(.3, .7))
    spiegel(p, een)
    p2 = Part()
    p2.put(p, [(0, 0, 1.05)])
    tiplamp(p2, .62, 3.62, 1.05 + .10)
    return p2


def vleugel_raket():
    p = Part()

    def een(q):
        q.prism([(1.10, .55), (-.05, 3.05), (-.62, 3.05), (-.72, .45)], -.05, .05, "laknieuw", WIT)
        for y0, y1, c in ((1.00, 1.30, ROOD), (1.42, 1.56, BLAUW)):
            f = lambda y: 1.10 - (y - .55) * .46
            for z in (.053, -.053):
                q.prism([(f(y0) + .005, y0), (f(y1) + .005, y1), (-.725 + (y1 - .45) * .0385, y1), (-.725 + (y0 - .45) * .0385, y0)], z - .004, z + .004, "laknieuw", c)
        # its little boosters
        M = np.array([[0, 0, 1], [0, 1, 0], [-1, 0, 0]], float)
        b = Part().lathe([(.001, 1.28), (.07, 1.18), (.16, .92), (.20, .62)], "laknieuw", ROOD, 24).lathe([(.20, .62), (.20, -.62), (.15, -.66)], "laknieuw", WIT, 24).lathe([(.10, -.64), (.17, -.88), (.15, -.88), (.08, -.66)], "staal", "#6d757b", 22)
        b.lathe([(.206, .20), (.206, .34)], "laknieuw", GEEL, 24).lathe([(.206, -.42), (.206, -.30)], "laknieuw", BLAUW, 24)
        b.lathe([(.13, -.80), (.10, -1.00), (.05, -1.18), (.001, -1.34)], "glow", "#ff9a2a", 16).lathe([(.07, -.80), (.04, -1.02), (.001, -1.14)], "glow", "#fff2b0", 12)
        q.put(b, [(-.30, 3.20, 0)], R=M)
    helling(spiegel(p, een), .02)
    p2 = Part()
    p2.put(p, [(0, 0, 1.02)])
    tiplamp(p2, -.30, 3.44, 1.13)
    return p2


def vleugel_meloen():
    """Two slices of water melon: the rind behind, pips on top."""
    p = Part()

    def een(q):
        c, R_ = np.array([.92, 1.98]), 1.52
        a = np.linspace(PI / 2, 3 * PI / 2, 33)
        rand_ = lambda r: np.column_stack([c[0] + r * np.cos(a) * 1.05, c[1] + r * np.sin(a)])
        for r0, r1, k in ((0, 1.24, "#f2384a"), (1.24, 1.36, "#ffd9d2"), (1.36, 1.44, "#dff2b8"), (1.44, R_, "#2f8f3e")):
            for s in (1, -1):
                P = np.array([np.column_stack([rand_(r), np.full(33, s * h)]) for r, h in ((r0, .085), (r1, .085 if r1 < 1.5 else .06))])
                q.sheet(P, "laknieuw" if k != "#f2384a" else "gloss", k, None, False, False, False, s > 0)
        o = rand_(R_)
        q.sheet(np.array([np.column_stack([o, np.full(33, z)]) for z in (-.06, .06)]), "laknieuw", "#2f8f3e", None, True, two=True)
        q.box(c[0] - .004, c[0] + .012, c[1] - R_, c[1] + R_, -.085, .085, "gloss", "#f2384a", 0)
        for r, n, o_ in ((.45, 4, .3), (.82, 7, .1), (1.10, 9, .22)):
            for k in range(n):
                g = PI / 2 + PI * (k + .5) / n
                for s in (1, -1):
                    ei(q, (c[0] + r * math.cos(g) * 1.05, c[1] + r * math.sin(g), s * .088), (.055, .034, .014), "#1d120c", "gloss", 10, 6, rotz(g))
        # a bite out of nobody's sight: the stalk that holds it
        q.cyl((.35, .55, 0), (.35, .95, 0), .07, "laknieuw", "#3aa655", 12)
    helling(spiegel(p, een), .03)
    p2 = Part()
    p2.put(p, [(0, 0, 1.03)])
    tiplamp(p2, .80, 3.52, 1.13)
    return p2


# ---------------------------------------------------------------- tails
def staartwiel(p):
    p.cyl((-2.35, 0, MID - .02), (-2.45, 0, .16), .035, "laknieuw", WIT, 8).cyl((-2.45, -.05, .12), (-2.45, .05, .12), .12, "rubber", DONKER, 14)


def staart0():
    p = Part()
    huid(p, -2.72, -2.1, lambda x, a: GEEL, 8, 36)
    vleugel(p, -2.36, 1.18, .66, MID + .22, "laknieuw", lambda y: WIT if abs(y) > .86 else ROOD, 0, .07, 13)
    fin = smooth([(-1.95, .20), (-2.10, .62), (-2.38, 1.12), (-2.66, 1.18), (-2.86, .96), (-2.84, .40), (-2.62, .16)], 5)
    p.put(Part().prism([tuple(v) for v in fin], -.045, .045, "laknieuw", ROOD), [(0, 0, MID)], R=XZ)
    for s in (-1, 1):
        opvlak(p, ster(.21), (-2.52, s * .052, MID + .70), (s, 0, 0), (0, 0, 1), "laknieuw", WIT)
    staartwiel(p)
    return p


def staart_haai():
    p = Part()
    huid(p, -2.72, -2.1, lambda x, a: HAAIWIT if math.sin(a) < -.13 else HAAI, 8, 36)
    v = smooth([(-2.30, .22), (-2.55, .55), (-2.92, 1.28), (-3.12, 1.38), (-3.14, 1.22), (-2.95, .62), (-2.90, .26), (-2.98, -.12), (-3.12, -.52), (-3.02, -.60), (-2.72, -.32), (-2.36, .10)], 5)
    p.put(Part().prism([tuple(q) for q in v], -.055, .055, "laknieuw", HAAI), [(0, 0, MID)], R=XZ)
    for s in (-1, 1):
        w = smooth([(-2.02, .10), (-2.22, .62), (-2.60, 1.02), (-2.70, .96), (-2.52, .50), (-2.44, .10)], 4)
        bol(p, np.column_stack([w[:, 0], s * w[:, 1]]), .045, HAAI, (0, 0, MID + .20), mid=(-2.32, s * .40), rug=HAAIWIT)
    staartwiel(p)
    return p


def staart_bij():
    p = Part()
    huid(p, -2.72, -2.1, lambda x, a: ZWART if int((x + 3.02) / .30) % 2 else GEEL, 14, 36)
    q = Part().lathe([(.10, 0), (.085, .12), (.045, .34), (.001, .56)], "gloss", ZWART, 18)
    p.put(q, [(-2.62, 0, MID + .25)], R=roty(-PI / 2))
    for s in (-1, 1):                                            # a bow round it
        bol(p, smooth([(0, .04), (.30, .24), (.44, .14), (.44, -.14), (.30, -.24), (0, -.04)], 5), .10, ROZE, (-2.52, s * .10, MID + .52), np.array([[0, 0, -1], [s, 0, 0], [0, 1, 0]], float), mid=(.27, 0))
        bol(p, [(-.06, 0), (.06, 0), (.13, -.42), (.0, -.36), (-.10, -.44)], .03, ROZE, (-2.55, s * .13, MID + .50), np.array([[0, 0, -1], [s * .9, .3 * s, 0], [0, 1, 0]], float), mid=(.01, -.2))
        vl = np.column_stack([.34 * np.sin(np.linspace(0, 2 * PI, 33)[:-1]), .62 * np.cos(np.linspace(0, 2 * PI, 33)[:-1])])
        bol(p, vl + (-2.34, s * .74), .04, ZACHT, (0, 0, MID + .20), mat="gloss")
        p.pipe(np.column_stack([vl + (-2.34, s * .74), np.full(32, MID + .20)]), .026, "laknieuw", "#ffffff", 7, loop=True)
    ei(p, (-2.52, 0, MID + .52), (.10, .11, .12), "#ff6f96")
    staartwiel(p)
    return p


def staart_draak():
    p = Part()
    huid(p, -2.40, -2.1, lambda x, a: BUIK if math.sin(a) < -.62 else SCHUB, 5, 36)
    u = np.linspace(0, 1, 27)
    L = np.column_stack([-2.35 - .95 * np.sin(u * 2.1) * .92, .20 * np.sin(u * 5.5), MID + .20 + 1.18 * u ** 1.7])
    r = np.interp(u, [0, .12, .7, 1], [.25, .22, .10, .05])
    p.sweep(L, np.array([(math.cos(a), math.sin(a)) for a in np.linspace(0, 2 * PI, 19)[:-1]]), "laknieuw", SCHUB, scale=r, caps=True)
    for i in range(3, 24, 4):
        d = unit(L[i + 1] - L[i - 1])
        n = unit(np.cross(np.cross(d, (0, 1, 0)), d)) * (1 if np.cross(np.cross(d, (0, 1, 0)), d)[0] < 0 else -1)
        q = Part().lathe([(.075, 0), (.045, .13), (.001, .26)], "laknieuw", STAART, 8)
        z = -n if n[2] < -.2 else n
        p.put(q, [L[i] + z * r[i] * .8], R=along_(z))
    d = unit(L[-1] - L[-3])
    bol(p, smooth([(-.10, 0), (-.34, .12), (-.20, .34), (0, .62), (.20, .34), (.34, .12), (.10, 0)], 5), .07, STAART, L[-1] - d * .04, np.column_stack([np.cross((0, 1, 0), d), d, np.cross(np.cross((0, 1, 0), d), d)]), mid=(0, .22))
    for s in (-1, 1):
        w = smooth([(-2.05, .10), (-2.10, .66), (-2.30, .98), (-2.42, .70), (-2.62, .72), (-2.56, .42), (-2.66, .12)], 4)
        bol(p, np.column_stack([w[:, 0], s * w[:, 1]]), .035, "#ff8a2b", (0, 0, MID + .20), mid=(-2.32, s * .38))
    staartwiel(p)
    return p


def along_(d):
    d = unit(np.asarray(d, float))
    a = np.array([1., 0, 0]) if abs(d[0]) < .8 else np.array([0, 1., 0])
    x = unit(np.cross(a, d))
    return np.column_stack([x, np.cross(d, x), d])


def staart_raket():
    p = Part()
    huid(p, -2.36, -2.1, lambda x, a: ROOD, 5, 36)
    M = np.array([[0, 0, 1], [0, 1, 0], [-1, 0, 0]], float)
    q = Part().lathe([(.24, 0), (.20, -.10), (.23, -.24), (.33, -.44), (.29, -.44), (.18, -.22), (.001, -.18)], "staal", "#7d868c", 28)
    q.lathe([(.27, -.40), (.25, -.60), (.15, -.88), (.001, -1.12)], "glow", "#ff8a1e", 20).lathe([(.16, -.40), (.12, -.62), (.001, -.86)], "glow", "#ffef9a", 16)
    p.put(q, [(-2.34, 0, MID + .20)], R=M)
    f = [(-1.92, .18), (-2.30, .74), (-2.78, .98), (-2.78, .52), (-2.52, .16)]
    for k, c in ((0, BLAUW), (2.2, ROOD), (-2.2, ROOD)):
        p.put(Part().prism(f, -.045, .045, "laknieuw", c), [(0, 0, MID + .18)], R=rotx(k) @ XZ)
    p.cyl((-2.30, 0, MID), (-2.42, 0, .16), .035, "laknieuw", WIT, 8).cyl((-2.42, -.05, .12), (-2.42, .05, .12), .12, "rubber", DONKER, 14)
    return p


def staart_lolly():
    """A lollipop as large as a cart wheel, two sugar canes and a twist of paper."""
    p = Part()
    huid(p, -2.72, -2.1, lambda x, a: "#ffe9b8", 8, 36)
    p.cyl((-2.42, 0, MID + .20), (-2.56, 0, MID + .72), .05, "laknieuw", "#ffffff", 12)
    m = np.array([-2.68, 0, MID + 1.18])
    M = np.array([[1, 0, 0], [0, 0, 1], [0, 1, 0]], float)
    n = 64
    a = np.linspace(0, 2 * PI, n + 1)[:-1]
    kl = (ROOD, WIT, ORANJE, WIT, "#ff5f9a", WIT)
    rr = np.linspace(.0, .56, 12)
    for s in (1, -1):
        P = np.array([np.column_stack([m[0] + r * np.cos(a), np.full(n, s * .085 * math.sqrt(max(0, 1 - (r / .56) ** 4))), m[2] + r * np.sin(a)]) for r in np.maximum(rr, .004)])
        C = np.array([[rgb(kl[int(((j / n * 6 + s * i * .28) % 6))]) for j in range(n)] for i in range(11)], F)
        p.sheet(P, "gloss", C, None, True, False, True, s < 0)
    for s in (-1, 1):                                            # the canes
        u = np.linspace(0, 1, 31)
        x, y = -2.32 - .05 * u, .12 + .78 * u
        b = u > .72
        w = (u - .72) / .28 * PI
        K = np.column_stack([np.where(b, -2.36 - .16 * (1 - np.cos(w)), x), np.where(b, .68 + .16 * np.sin(np.maximum(0, w)) + .0, y), np.full(31, MID + .22)])
        K[:, 1] = np.where(b, .68 + .17 * np.sin(np.maximum(0, w)), .12 + .56 * u / .72)
        K[:, 1] *= s
        for i in range(30):
            p.cyl(K[i], K[i + 1], .065, "gloss", ROOD if (i // 2) % 2 else WIT, 12, None, True)
    staartwiel(p)
    return p


# ---------------------------------------------------------------- the tiles
def tegels():
    """Two rows of four round tiles beside the plane where it is at home: nose, wings, belly, tail, seen from above with the nose to the north (-y). Origin: that of ZoefVeld."""
    p = Part()
    for s in (-1, 1):
        for k, c in enumerate((ROOD, BLAUW, GEEL, GROEN)):
            x, y = s * 5.6, 2 - 3.0 + 2.0 * k
            p.lathe([(.93, .0), (.90, .078), (.001, .078)], "concrete", "#efe9dc", 40, (x, y, 0))
            z = .081
            flatten(p, [(x + .84 * math.cos(a), y + .84 * math.sin(a)) for a in np.linspace(0, 2 * PI, 41)[:-1]], z, "lijnplaat", c)
            q = lambda pts: [(x + u, y + v) for u, v in pts]
            # two arrows that chase each other round it: change!
            for h in (0, PI):
                r = lambda a0, a1, r0, r1: [(r1 * math.cos(b), r1 * math.sin(b)) for b in np.linspace(a0, a1, 13)] + [(r0 * math.cos(b), r0 * math.sin(b)) for b in np.linspace(a1, a0, 13)]
                flatten(p, q(r(h + .25, h + 2.35, .66, .77)), z + .003, "lijnplaat", WIT)
                b = h + 2.35
                flatten(p, q([(.56 * math.cos(b), .56 * math.sin(b)), (.87 * math.cos(b), .87 * math.sin(b)), (.715 * math.cos(b + .42), .715 * math.sin(b + .42))]), z + .003, "lijnplaat", WIT)
            w, d = WIT, DONKER
            cirk = lambda u, v, a_, b_: [(u + a_ * math.cos(b), v + b_ * math.sin(b)) for b in np.linspace(0, 2 * PI, 25)[:-1]]
            # the whole plane small and pale, and the part that changes large in white
            deel = {0: [cirk(0, -.26, .26, .22)], 1: [cirk(0, -.08, .56, .135)], 2: [cirk(0, .0, .18, .46)], 3: [cirk(0, .36, .27, .10), cirk(0, .30, .07, .22)]}
            for j in range(4):
                if j != k:
                    for o in deel[j]:
                        flatten(p, q(o), z + .003 + .0005 * j, "lijnplaat", np.asarray(rgb(c), F) * np.array([.62, .62, .62, 1], F))
            for i, o in enumerate(deel[k]):
                flatten(p, q(o), z + .006 + .0005 * i, "lijnplaat", w)
            if k == 0:
                for t in (-.10, .10):
                    flatten(p, q(cirk(t, -.30, .055, .065)), z + .009, "lijnplaat", d)
                flatten(p, q([(-.50, -.50), (.50, -.50), (.50, -.545), (-.50, -.545)]), z + .009, "lijnplaat", w)
    # the slate with its name, between it and who waves: a dark plate with round corners and a line of chalk round it (the letters come from the game)
    def plank(lx, ly, r, z, mat, col):
        o = []
        for cx, cy, a in ((lx - r, ly - r, 0), (-lx + r, ly - r, PI / 2), (-lx + r, -ly + r, PI), (lx - r, -ly + r, 1.5 * PI)):
            o += [(cx + r * math.cos(b), 2 - 7.4 + cy + r * math.sin(b)) for b in np.linspace(a, a + PI / 2, 9)]
        flatten(p, o, z, mat, col)
    plank(7.6, 1.12, .5, .066, "lijnplaat", rgb("#efe9dc"))
    plank(7.5, 1.02, .42, .072, "lijnplaat", rgb("#2c4a52"))
    return p


NEUZEN = [neus0, neus_haai, neus_bij, neus_draak, neus_robot, neus_taart]
ROMPEN = [romp0, romp_haai, romp_bij, romp_draak, romp_raket, romp_worst]
VLEUGELS = [vleugel0, vleugel_haai, vleugel_bij, vleugel_draak, vleugel_raket, vleugel_meloen]
STAARTEN = [staart0, staart_haai, staart_bij, staart_draak, staart_raket, staart_lolly]


def bouw():
    d = {}
    for naam, rij in (("Neus", NEUZEN), ("Romp", ROMPEN), ("Vleugel", VLEUGELS), ("Staart", STAARTEN)):
        for k, f in enumerate(rij):
            d["Zoef%s%d" % (naam, k)] = f
    d["ZoefTegels"] = tegels
    return d


loose(*bouw().keys())


def foto(obs, out, put):
    from zoef import prop, veld
    extra = export({"ZoefProp": prop, "ZoefVeld": veld}, False)
    obs.update(extra)
    z = Part()
    z.box(-300, 300, -300, 300, -.6, 0, "turf", "#7fae55", 0)
    to_blender(z.pack(), "gras", material)

    def toestel(n, r, v, s, x, y, yaw):
        for naam, k in (("Neus", n), ("Romp", r), ("Vleugel", v), ("Staart", s)):
            if "Zoef%s%d" % (naam, k) in obs:
                put("Zoef%s%d" % (naam, k), x, y, .06, yaw)
        put("ZoefProp", x + 2.44 * math.cos(yaw), y + 2.44 * math.sin(yaw), .06 + MID, yaw)
    for k in range(6):
        toestel(k, k, k, k, 60 + 9 * (k % 3), 9 * (k // 3), -PI / 2 + .5)
    r = np.random.default_rng(11)
    for k in range(6):
        toestel(*[int(q) for q in (k, (k + 2) % 6, (k + 4) % 6, (k + 3) % 6)], 120 + 9 * (k % 3), 9 * (k // 3), -PI / 2 + .5)
    put("ZoefVeld", 0, 0, 0)
    if "ZoefTegels" in obs:
        put("ZoefTegels", 0, 0, 0)
    toestel(1, 5, 3, 4, 0, 2, -PI / 2)
    stage(-.6)
    setattr(bpy.context.scene.view_settings, "exposure", -1.0)
    maat = (1500, 860)
    beeld(out / "b1.png", (66, -14.5, 4.2), (69, 3, 1.2), 30, maat)
    beeld(out / "b2.png", (126, -14.5, 4.2), (129, 3, 1.2), 30, maat)
    beeld(out / "b3.png", (60, 19, 5.0), (69.5, 5, 1.2), 30, maat)
    beeld(out / "b4.png", (-8.6, 6.6, 3.4), (-.4, 1.2, .9), 26, maat)
    for k in range(6):
        x, y = 60 + 9 * (k % 3), 9 * (k // 3)
        beeld(out / ("n%d.png" % k), (x - .6, y - 6.0, 2.0), (x + .3, y - .5, 1.3), 34, (900, 640))
        beeld(out / ("s%d.png" % k), (x - 5.6, y + 3.4, 3.0), (x, y, 1.2), 34, (900, 640))


if __name__ == "__main__":
    go(bouw(), foto)
