"""What stands on the squares of the hamlets: things that answer whoever touches them (IslandHamletSpel), the stones of their paths and their lanterns.
Each one a part of its own with its foot at z 0, set down on the ground one by one. What moves is a part of its own with its pivot in the origin."""
import math
from berg import *
from bezoek import grijs
from bouw import *
from verre import GRAS, HOUT, SNEEUW, lampion, paal, touw
from verre3 import GOUD, ROOD


def band(p, r, z, col, dik=.03, mat="gloss", n=24, at=(0, 0)):
    p.pipe([(at[0] + r * math.cos(a), at[1] + r * math.sin(a), z) for a in np.linspace(0, 2 * PI, n + 1)[:-1]], dik, mat, col, 6, loop=True)


def zigzag(p, r, z, h, col, n=18, dr=.012):
    """Painted points round a drum."""
    for k in range(n):
        a, b = 2 * PI * k / n, 2 * PI * (k + 1) / n
        m = (a + b) / 2
        P = np.array([[(r * math.cos(a), r * math.sin(a), z), (r * math.cos(b), r * math.sin(b), z)], [(r * math.cos(m) * 1.0, r * math.sin(m), z + h), (r * math.cos(m), r * math.sin(m), z + h)]]) * [1 + dr, 1 + dr, 1]
        p.sheet(P, "gloss", col, None, flip=True)


# ------------------------------------------------------------------ things to jump on
def trommel():
    p = Part()
    p.lathe([(.70, 0), (.80, .04), (.98, .34), (1.02, .56), (1.0, .66)], "gloss", "#c8402c", 34, hard=60)
    p.lathe([(1.0, .66), (.97, .70), (0, .72)], "fabric", "#f4e2bc", 34, hard=60)
    p.lathe([(.40, .7205), (.42, .7215), (0, .7225)], "fabric", "#e8a03c", 28)
    zigzag(p, .90, .18, .24, "#ffc52e"), zigzag(p, .985, .54, -.16, "#fff3d6")
    band(p, 1.01, .655, "#6b3a22", .045, "fabric", 34), band(p, .80, .06, "#6b3a22", .05, "wood", 30)
    for k in range(12):
        a, b = 2 * PI * k / 12, 2 * PI * (k + .5) / 12
        for u, v in ((a, b), (b, 2 * PI * (k + 1) / 12)):
            c = (u, .64, 1.03), (v, .10, .86)
            c = c if u == a else ((u, .10, .86), (v, .64, 1.03))
            p.pipe([(r * math.cos(t), r * math.sin(t), z) for t, z, r in c], .016, "fabric", "#f0dcb0", 4)
    return p


def paddo():
    p, rng = Part(), np.random.default_rng(3)
    p.lathe([(.42, -.3), (.46, 0), (.34, .18), (.30, .52), (.38, .62)], "gloss", "#fff1da", 22)
    p.lathe([(.38, .56), (1.0, .60), (1.12, .64)], "fabric", "#f0d8b4", 30, hard=60)
    for k in range(26):
        a = 2 * PI * k / 26
        p.pipe([(.40 * math.cos(a), .40 * math.sin(a), .585), (1.06 * math.cos(a), 1.06 * math.sin(a), .625)], .014, "fabric", "#d8b88c", 4)
    p.lathe([(1.12, .64), (1.16, .70), (1.08, .84), (.80, .97), (.40, 1.03), (0, 1.045)], "gloss", "#e8362f", 34, hard=60)
    for k in range(11):
        a, r = k * 2.4, .14 + .88 * math.sqrt((k + .3) / 11)
        z = np.interp(r, [0, .4, .8, 1.08, 1.16], [1.045, 1.03, .97, .84, .70])
        s = .09 + .07 * ((k * 5) % 7) / 7
        n = np.interp(r, [0, .5, .9, 1.12], [0, .16, .55, 1.0])
        ell(p, (r * math.cos(a), r * math.sin(a), z), (s, s, .028), "#fff8ea", "gloss", 11, 6, R=rotz(a) @ roty(n) if False else None)
    p.lathe([(.40, .40), (.48, .37), (.44, .43)], "fabric", "#fff6e2", 18)
    for k in range(5):
        a = k * 1.3 + .4
        x, y, s = .62 * math.cos(a), .62 * math.sin(a), .10 + .03 * (k % 3)
        p.lathe([(s * .4, 0), (s * .3, s * 1.2), (0, s * 1.3)], "gloss", "#fff1da", 8, (x, y, 0)), p.lathe([(s, 0), (s * .8, s * .5), (0, s * .8)], "gloss", "#e8362f", 12, (x, y, s * 1.1))
    return p


def pudding():
    p = Part()
    p.lathe([(1.30, 0), (1.36, .04), (1.30, .07), (1.05, .06)], "gloss", "#fff6ee", 34, hard=50)
    n, rows = 48, []
    for r, z in ((1.06, .06), (1.10, .16), (1.0, .44), (.86, .68), (.74, .78), (.40, .80), (0, .80)):
        rows.append([(r * (1 + (.06 if z < .75 else .02) * math.cos(8 * a)) * math.cos(a), r * (1 + (.06 if z < .75 else .02) * math.cos(8 * a)) * math.sin(a), z) for a in np.linspace(0, 2 * PI, n + 1)])
    p.sheet(np.array(rows), "gloss", "#ff6f9c", None, flip=True)
    for k in range(9):
        a = 2 * PI * k / 9
        ell(p, (.55 * math.cos(a), .55 * math.sin(a), .83), (.12, .12, .09), "#fff6ee", "gloss", 10, 7), p.lathe([(.075, 0), (.05, .06), (0, .10)], "gloss", "#fff6ee", 8, (.55 * math.cos(a), .55 * math.sin(a), .88))
    ell(p, (0, 0, .92), (.15, .15, .15), "#d8202c", "gloss", 16, 11), p.pipe([(0, 0, 1.05), (.05, .02, 1.18), (.14, .03, 1.28)], .014, "leaf", "#5f9a3a", 5)
    return p


# ------------------------------------------------------------------ things that sound
def gongrek():
    """Two posts and a beam with curled ends: the disc is a part of its own."""
    p = Part()
    for s in (-1, 1):
        p.lathe([(.17, -1.4), (.17, .10), (.20, .12), (.20, .20), (.13, .24)], "stone", "#b8b0a4", 12, (s * 1.15, 0, 0)), p.cyl((s * 1.15, 0, .2), (s * 1.12, 0, 2.62), .10, "gloss", ROOD, 14, .09)
        band(p, .108, 1.2, GOUD, .018, at=(s * 1.135, 0)), band(p, .106, 1.7, GOUD, .018, at=(s * 1.13, 0))
        p.pipe(curve([(s * 1.0, 0, 2.70), (s * 1.45, 0, 2.72), (s * 1.75, 0, 2.86), (s * 1.80, 0, 3.05), (s * 1.66, 0, 3.10), (s * 1.62, 0, 3.0)], 14), .075, "gloss", ROOD, 10), p.ball((s * 1.62, 0, 2.99), .09, "gloss", GOUD, 12, 8)
        lampion(p, s * 1.62, 0, 2.52, "#ff7a3a", .17, .22)
    p.box(-1.2, 1.2, -.09, .09, 2.60, 2.78, "gloss", ROOD, .03), p.box(-.9, .9, -.11, .11, 2.65, 2.73, "gloss", GOUD, .01)
    krul = curve([(-1.5, 0, 2.98), (-.7, 0, 2.86), (0, 0, 2.84), (.7, 0, 2.86), (1.5, 0, 2.98)], 17)
    p.sweep(krul, [(-.30, 0), (0, .16), (.30, 0), (0, .05)], "leisteen", "#3f7a68", up=(0, 0, 1)) if False else [p.box(-1.35 + k * .30, -1.35 + (k + 1) * .30, -.30, .30, 2.80 + .02 * abs(k - 4), 2.86 + .02 * abs(k - 4), "leisteen", "#3f7a68", .01) for k in range(9)]
    p.cyl((1.02, .16, .9), (.80, .22, 1.62), .03, "wood", "#8a5a34", 8), p.ball((.79, .22, 1.70), .12, "fabric", "#f4e2bc", 14, 9)
    return p


def gong():
    """Hangs from the origin: middle at z -1.05."""
    p = Part()
    prof = [(0, .045), (.20, .040), (.24, .02), (.62, .0), (.74, .015), (.78, -.02), (.76, -.09)]
    q = Part()
    q.lathe(prof, "gloss", "#d8a03c", 40, hard=60), q.lathe([(.76, -.09), (.72, -.03), (0, -.01)], "gloss", "#a8742a", 34, hard=60)
    for r, c in ((.30, "#b8802c"), (.52, "#f0c060"), (.66, "#b8802c")):
        band(q, r, .012, c, .010, "gloss", 34)
    p.put(q, [(0, 0, -1.05)], R=rotx(-PI / 2))
    for s in (-1, 1):
        p.cyl((s * .42, 0, 0), (s * .42, 0, -.42), .014, "fabric", "#f0dcb0", 6)
    return p


def alphoorn():
    """The long horn on its trestle; he stands behind the mouthpiece at y -1.9, the bell looks towards +y."""
    p = Part()
    l = curve([(0, -1.9, 1.10), (0, -.6, .88), (0, .9, .62), (0, 1.9, .50), (0, 2.45, .62), (0, 2.75, 1.02)], 26)
    n = len(l)
    p.pipe(l, 1., "wood", "#c8935a", 14) if False else p.sweep(l, [(math.cos(a), math.sin(a)) for a in np.linspace(0, 2 * PI, 15)[:-1]], "wood", "#c8935a", scale=[.032 + .20 * (k / (n - 1)) ** 2.6 for k in range(n)])
    e, d = np.array(l[-1]), unit(np.subtract(l[-1], l[-2]))
    q = Part()
    q.lathe([(.225, -.03), (.30, .08), (.42, .15), (.44, .17), (.40, .165), (.22, .02), (.12, -.2)], "wood", "#b87c40", 26, hard=60), q.lathe([(.20, 0), (0, -.02)], "paint", "#2a1a10", 20)
    p.put(q, [tuple(e)], R=rotx(-(PI / 2 - math.atan2(d[2], d[1]))))
    for u, c in ((.18, "#e8362f"), (.40, "#ffffff"), (.44, "#e8362f"), (.62, "#ffffff"), (.66, "#e8362f")):
        k = int(u * (n - 1))
        r = .036 + .20 * (k / (n - 1)) ** 2.6
        a, b = np.array(l[k]), np.array(l[k + 1])
        p.cyl(tuple(a), tuple(a + (b - a) * .7), r + .008, "fabric", c, 14)
    p.lathe([(.05, 0), (.035, .05), (.05, .09)], "gloss", GOUD, 12, (0, -1.93, 1.06))
    for y, z in ((-.9, .90), (1.0, .56)):
        for s in (-1, 1):
            p.cyl((s * .34, y, -.6), (-s * .05, y, z + .10), .04, "bark", "#8a6442", 8)
        p.pipe([(-.10, y, z + .02), (0, y, z - .09), (.10, y, z + .02)], .02, "fabric", "#f0dcb0", 5)
    for k in range(5):
        a = k * 1.256
        ell(p, (.33 * math.cos(a), 2.80 + .33 * math.sin(a) * .5, 1.10 + .33 * math.sin(a) * .75), (.05, .03, .05), ("#ffffff", "#ff8ac0", "#ffc52e")[k % 3], "gloss", 8, 5)
    return p


def schelphoorn():
    """A shell as big as he is, on a crutch of driftwood: a cone that winds round its own axis, with knobs on every turn. He blows at the pointed end, at y -1.05."""
    p = Part()
    turns, per, seg = 5.4, 26, 18
    n = int(turns * per) + 1
    rows, C = [], []
    for k in range(n):
        u = k / (n - 1)
        a = u * turns * 2 * PI
        r = .045 + .47 * u ** 1.75
        R_ = .03 + .37 * u ** 1.6
        c = np.array([R_ * math.cos(a), -1.0 + 1.78 * u ** .80, R_ * math.sin(a)])
        e1, e2 = np.array([math.cos(a), 0, math.sin(a)]), np.array([0, 1., 0])
        knob = max(0, math.cos(a * 7)) ** 3 * .16
        rows.append([tuple(c + r * (1 + .035 * math.cos(9 * t) + knob * max(0, math.cos(t + .9)) ** 6) * (math.cos(t) * e1 * .95 + math.sin(t) * e2 * .82)) for t in np.linspace(0, 2 * PI, seg + 1)])
    rng = np.random.default_rng(9)
    for k in range(n - 1):
        vlek = rng.random(seg) < .12
        C.append([rgb("#c86a48" if vlek[j] else ("#f6d8b8", "#eeb890", "#fbe8d4", "#f2c8a4", "#fff0e0", "#e8a078")[j // 3 % 6]) for j in range(seg)])
    q = Part()
    q.sheet(np.array(rows), "gloss", np.array(C), None, two=True)
    e = np.array(rows[-1])
    m = e.mean(0)
    f = np.array([e * .9 + m * .1, e * .45 + m * .55 - [0, .25, 0], np.repeat(m[None] - [0, .4, 0], seg + 1, 0)])
    q.sheet(f, "gloss", "#ff9ab0", None, two=True), q.pipe([tuple(v) for v in e[:-1]], .055, "gloss", "#ffd0c8", 7, loop=True)
    q.pipe([(0, -1.0, 0), (0, -1.12, .01)], .05, "gloss", GOUD, 10)
    p.put(q, [(0, 0, 1.05)], R=rotx(.10))
    for y, z in ((-.55, .92), (.55, .62)):
        for s in (-1, 1):
            p.pipe([(s * .55, y + .05 * s, -.5), (s * .34, y, z * .5), (-s * .06, y, z + .02)], .055, "bark", "#c8b498", 7)
    for x, y, c in ((.8, .5, "#ff8a5a"), (-.75, -.4, "#ffc52e")):
        for k in range(5):
            a = k * 1.256
            p.pipe([(x, y, .03), (x + .16 * math.cos(a), y + .16 * math.sin(a), .03)], .035, "gloss", c, 6)
    return p


def boeirek():
    """A post by the water with an arm: a painted float hangs from it (Boei, at (0,.55,2.05))."""
    p = Part()
    paal(p, 0, 0, -1.6, 2.35, .10, "#8a6442")
    p.pipe(curve([(0, 0, 2.0), (0, .28, 2.18), (0, .60, 2.12)], 8), .05, "bark", "#8a6442", 7), p.cyl((0, .55, 2.12), (0, .55, 2.05), .012, "fabric", "#d9c59a", 5)
    for z in (1.86, 1.92, 1.98):
        band(p, .108, z, "#d9c59a", .022, "fabric", 14)
    ell(p, (0, 0, 2.44), (.10, .16, .09), "#ffffff", "gloss", 12, 8), p.ball((0, .16, 2.54), .075, "gloss", "#ffffff", 12, 8), p.cyl((0, .22, 2.54), (0, .31, 2.52), .022, "gloss", "#ffa02e", 6, .004)
    for s in (-1, 1):
        ell(p, (s * .10, -.03, 2.46), (.02, .14, .06), "#c4ccd4", "gloss", 9, 6), p.ball((s * .045, .205, 2.565), .014, "gloss", "#1c1c20", 6, 4)
    return p


def boei():
    """Hangs from the origin."""
    p = Part()
    p.cyl((0, 0, 0), (0, 0, -.18), .012, "fabric", "#d9c59a", 5)
    p.lathe([(0, -.86), (.10, -.84), (.24, -.66), (.27, -.50), (.27, -.34), (.18, -.20), (.05, -.15), (0, -.14)], "deurverf", grijs(.86), 22, hard=60)
    p.lathe([(.273, -.52), (.273, -.36)], "gloss", "#ffffff", 22), p.cyl((0, 0, -.86), (0, 0, -1.02), .035, "wood", "#8a6442", 7)
    return p


def pijp():
    """Crystals of ice that grew out of the snow: one as tall as he is and seven small ones that lean away from it. Blue at the foot, white of frost at the edges, light inside."""
    p, rng = Part(), np.random.default_rng(5)
    def kristal(x, y, r, h, leun, kant, n=6, licht=True):
        a = np.linspace(0, 2 * PI, n + 1) + kant
        f = 1 + .22 * np.array([math.sin(k * 2.4 + kant * 3) for k in range(n)] + [math.sin(kant * 3)])
        d = np.array([math.cos(kant), math.sin(kant), 0]) * leun
        top = np.array([x, y, h]) + d * h + [r * .35 * math.cos(kant * 5), r * .35 * math.sin(kant * 5), 0]
        def ring(u, w, scheef=0.):
            return [tuple(np.array([x + r * w * f[j] * math.cos(t), y + r * w * f[j] * math.sin(t), h * u + scheef * r * math.cos(t - kant * 5)]) + d * h * u) for j, t in enumerate(a)]
        P = [ring(-.12, 1.1), ring(0, 1.08), ring(.30, 1.0), ring(.60, .93), ring(.84, .86, .45), [tuple(top)] * (n + 1)]
        kl = ("#3f9fd8", "#5cb8e6", "#8ad2f0", "#b4e6f8", "#e6f8ff")
        p.sheet(np.array(P), "gloss", np.array([[rgb(kl[i]) if (j + i) % 3 else rgb(kl[min(4, i + 1)]) for j in range(n)] for i in range(5)]), None, smooth=False, flip=True)
        for j in range(n):                                   # frost along the edges: a thin line of light
            b = [np.array(P[i][j]) for i in range(1, 6)]
            p.pipe([tuple(v) for v in b], r * .045, "glowpaint" if licht else "gloss", rgb("#dff6ff", .35 if licht else 1.), 4)
        if licht:                                            # what shines in its heart comes out through two of its sides
            for j in (1, 4):
                A = np.array([[(1 - v) * np.array(P[i][j]) + v * np.array(P[i][j + 1]) for v in (.28, .72)] for i in (1, 2, 3, 4)])
                m = np.array([x, y, 0]) + d * h * .5
                A = np.array([[c + unit(np.array([c[0] - m[0], c[1] - m[1], 0])) * .006 for c in rij] for rij in A])
                p.sheet(A, "glowpaint", np.array([[rgb("#8fe0ff", .25)], [rgb("#a8ecff", .40)], [rgb("#c8f4ff", .62)]]), None, smooth=False, two=True)
    kristal(0, 0, .25, 2.0, .02, .4)
    for k in range(7):
        t = k * .898 + .3
        kristal(.36 * math.cos(t), .36 * math.sin(t), .085 + .03 * (k % 3), .46 + .22 * ((k * 3) % 5) / 2, .20 + .04 * (k % 2), t, 5, k % 3 == 0)
    sneeuw_(p, 0, 0, 0, .56, .17)
    for k in range(5):
        t = k * 1.256 + .8
        sneeuw_(p, .52 * math.cos(t), .52 * math.sin(t), 0, .15 + .03 * (k % 2), .10)
    return p


def sneeuw_(p, x, y, z, r, h):
    p.lathe([(r * 1.02, -.02), (r, h * .35), (r * .72, h * .8), (0, h)], "fabric", SNEEUW, 16, (x, y, z), hard=80)


def klankplank():
    """One big key of a xylophone, across the path: 1.9 long, .46 wide, on two ropes."""
    p = Part()
    n = 7
    for k in range(n):
        y0, y1 = -.23, .23
    p.box(-.95, .95, -.23, .23, .10, .19, "deurverf", grijs(.86), .03)
    for s in (-1, 1):
        p.box(s * .62 - .05, s * .62 + .05, -.30, .30, -.3, .085, "bark", "#6f5138", .02), band(p, .05, .194, GOUD, .014, at=(s * .62, 0), n=12), p.cyl((s * .62, 0, .15), (s * .62, 0, .205), .035, "gloss", GOUD, 10)
    ell(p, (0, 0, .19), (.16, .16, .008), "#fff6e2", "gloss", 18, 5)
    return p


def tulpsteel():
    p, rng = Part(), np.random.default_rng(6)
    p.pipe(curve([(0, 0, -.2), (.03, .02, .8), (-.02, 0, 1.55)], 8), .055, "leaf", "#5f9a3a", 8)
    for s, L in ((1, 1.25), (-1, 1.05)):
        rows = []
        for u in np.linspace(0, 1, 9):
            w = .17 * math.sin(PI * min(1, u * .92 + .08)) ** .8
            c = np.array([s * (.06 + .34 * u ** 1.5), .05 * s, L * u - .30 * u ** 3])
            rows.append([tuple(c + [0, w * v, .05 * abs(v)]) for v in (-1, -.5, 0, .5, 1)])
        p.sheet(np.array(rows), "leaf", "#6fae44", None, two=True)
    for k in range(10):
        a, r = k * 2.4, rng.uniform(.15, .5)
        p.lathe([(.02, 0), (.012, .14), (0, .22)], "leaf", GRAS[k % len(GRAS)], 5, (r * math.cos(a), r * math.sin(a), 0))
    return p


def tulpkop():
    """The flower of the origin: six leaves that stand up; the game makes it wider and lower to open it."""
    p = Part()
    for ring, (c, r0) in enumerate(((grijs(.86), .22), (grijs(.74), .19))):
        for k in range(3):
            a = 2 * PI * (k + .5 * ring) / 3
            e, s = np.array([math.cos(a), math.sin(a), 0]), np.array([-math.sin(a), math.cos(a), 0])
            rows = []
            for u in np.linspace(0, 1, 9):
                r = r0 * (.35 + 1.0 * math.sin(PI * min(.72, u * .72 + .06))) * (1. if u < .8 else 1. - .25 * (u - .8) / .2)
                w = .24 * math.sin(PI * (.10 + .86 * u)) ** .7
                rows.append([tuple(e * (r - .10 * v * v * (1 - .3 * u)) + s * w * v + [0, 0, .56 * u + .02]) for v in np.linspace(-1, 1, 7)])
            p.sheet(np.array(rows), "deurverf", c, None, two=True)
    p.lathe([(.05, 0), (.07, .10), (.05, .26), (0, .30)], "glow", rgb("#ffe08a", .15), 10, (0, 0, .04))
    return p


def molenrek():
    """A frame with a roof for one wheel that turns (Molen, at z 1.05)."""
    p = Part()
    for s in (-1, 1):
        p.box(s * .46 - .06, s * .46 + .06, -.07, .07, -1.0, 1.85, "gloss", ROOD, .02), p.box(s * .46 - .10, s * .46 + .10, -.11, .11, 0, .20, "stone", "#b8b0a4", .02)
    p.box(-.56, .56, -.08, .08, .28, .38, "gloss", GOUD, .02), p.box(-.56, .56, -.08, .08, 1.72, 1.84, "gloss", GOUD, .02)
    for s in (-1, 1):
        P = np.array([[(x, 0, 2.22) for x in (-.72, 0, .72)], [(x, s * .26, 2.03 + .04 * abs(x)) for x in (-.76, 0, .76)], [(x, s * .46, 1.93 + .08 * abs(x)) for x in (-.80, 0, .80)]])
        p.sheet(P, "gloss", "#2f8f7a", None, two=True)
    p.cyl((-.74, 0, 2.24), (.74, 0, 2.24), .045, "gloss", GOUD, 9)
    for s in (-1, 1):
        p.ball((s * .78, 0, 2.25), .07, "gloss", GOUD, 10, 7)
    return p


def molen():
    p = Part()
    p.cyl((0, 0, -.66), (0, 0, .66), .035, "gloss", GOUD, 9)
    cs = ("#e8362f", "#ffc52e", "#2f8f5a", "#2f74c8", "#ffffff", "#ff8a2e", "#8a4fc8", "#2fb8c8")
    t = np.linspace(0, 2 * PI, 33)
    P = np.array([[(r * math.cos(a), r * math.sin(a), z) for a in t] for r, z in ((.30, -.52), (.34, -.46), (.34, .46), (.30, .52))])
    p.sheet(P, "gloss", np.array([[rgb(cs[j // 4]) for j in range(32)] for i in range(3)]), None, flip=True)
    for z in (-.52, .52):
        p.plate(cirkel(0, 0, .30, 24), (), z + (.0 if z > 0 else .02), .02, "gloss", GOUD)
    for z in (-.40, .40):
        band(p, .345, z, GOUD, .022, n=28)
    for k in range(8):
        a = 2 * PI * (k + .5) / 8
        ell(p, (.345 * math.cos(a), .345 * math.sin(a), 0), (.10, .10, .16), "#fff6e2", "gloss", 10, 7) if k % 2 else ell(p, (.345 * math.cos(a), .345 * math.sin(a), 0), (.09, .09, .09), GOUD, "gloss", 10, 7)
    p.cyl((.33, 0, -.44), (.62, 0, -.44), .02, "wood", "#8a5a34", 6), p.ball((.64, 0, -.44), .055, "gloss", ROOD, 10, 7)
    return p


def wipvoet():
    p = Part()
    for s in (-1, 1):
        P = np.array([(-.55, 0), (.55, 0), (.12, .74), (-.12, .74)])
        upright(p, P, (), s * .34 + .05, .10, "gloss", "#2f74c8")
    p.cyl((0, -.44, .66), (0, .44, .66), .07, "steel", "#8c949a", 14), p.box(-.62, .62, -.42, .42, -.6, .03, "stone", "#b8b0a4", .02)
    return p


def wip():
    """The plank, 5 m long, its axle in the origin; a round cushion on both ends."""
    p = Part()
    p.box(-2.55, 2.55, -.30, .30, .05, .15, "wood", "#e8a94e", .03)
    for s in (-1, 1):
        p.lathe([(.50, 0), (.54, .05), (.50, .12), (0, .15)], "gloss", ("#e8362f", "#2f9f5a")[s > 0], 26, (s * 2.15, 0, .13)), p.lathe([(.20, .001), (0, .004)], "gloss", "#fff6e2", 18, (s * 2.15, 0, .28))
        p.pipe([(s * 1.25, -.22, .15), (s * 1.25, -.22, .55), (s * 1.25, .22, .55), (s * 1.25, .22, .15)], .03, "gloss", "#ffffff", 8)
        for k in range(3):
            p.box(s * (.4 + k * .28) - .05, s * (.4 + k * .28) + .05, -.302, .302, .048, .152, "gloss", ("#ffffff", "#e8362f")[k % 2], .01)
    return p


def pomp():
    """A water pump with a frog on top: the frog spits. The handle is a part of its own (Zwengel, at (0,-.16,1.20))."""
    p = Part()
    p.lathe([(.44, -.5), (.44, .10), (.30, .14), (.17, .20), (.15, .70), (.17, 1.0), (.23, 1.04), (.23, 1.14), (.15, 1.18), (.13, 1.28)], "gloss", "#2f8f6a", 22, hard=40)
    for z in (.24, 1.09):
        band(p, .175 if z < 1 else .235, z, GOUD, .022, n=22)
    p.pipe(curve([(0, .12, .86), (0, .42, .90), (0, .58, .78), (0, .60, .66)], 9), .055, "gloss", "#2f8f6a", 10)
    p.lathe([(.36, 0), (.52, .05), (.56, .34), (.60, .36), (.52, .34), (.46, .08), (0, .08)], "stone", "#c8c0b0", 24, (0, .78, 0)), p.lathe([(.49, .26), (0, .26)], "glow", rgb("#4fc0e0", .55), 22, (0, .78, 0))
    ell(p, (0, 0, 1.42), (.24, .21, .19), "#7ac043", "gloss", 18, 12), ell(p, (0, .12, 1.36), (.20, .12, .12), "#d8efa0", "gloss", 14, 9)
    for s in (-1, 1):
        p.ball((s * .13, .06, 1.61), .085, "gloss", "#7ac043", 13, 9), p.ball((s * .135, .115, 1.63), .058, "gloss", "#ffffff", 11, 8), p.ball((s * .137, .162, 1.635), .028, "gloss", "#14161c", 8, 6)
        ell(p, (s * .24, .02, 1.30), (.08, .16, .07), "#6aae38", "gloss", 11, 7, R=rotz(s * .4)), ell(p, (s * .22, .20, 1.26), (.07, .09, .025), "#7ac043", "gloss", 9, 5)
    p.pipe([(-.12, .205, 1.46), (0, .235, 1.42), (.12, .205, 1.46)], .012, "gloss", "#3a6a1a", 5), p.ball((0, .23, 1.44), .035, "gloss", "#ff8a9a", 8, 6)
    return p


def zwengel():
    p = Part()
    p.pipe(curve([(0, .10, 0), (0, -.10, .03), (0, -.42, -.02), (0, -.66, -.22)], 10), .032, "gloss", GOUD, 9), p.ball((0, -.68, -.25), .07, "gloss", "#e8362f", 12, 8)
    return p


def schommelrek():
    """Two crooked trunks and a beam for two swings (seats at x -1 and 1, hung at z 2.36: stad/Zitje)."""
    p, rng = Part(), np.random.default_rng(9)
    for s in (-1, 1):
        for y in (-1, 1):
            p.pipe(curve([(s * 2.25, y * .95, -.8), (s * 2.15, y * .52, 1.2), (s * 2.0, y * .06, 2.62)], 9), .095, "bark", "#8a6442", 9)
        p.cyl((s * 2.17, -.60, 1.0), (s * 2.17, .60, 1.0), .055, "bark", "#8a6442", 8)
        for z in (2.40, 2.47, 2.54):
            band(p, .15, z, "#d9c59a", .024, "fabric", 14, (s * 2.0, 0))
    p.pipe(curve([(-2.45, 0, 2.50), (-1, 0, 2.47), (0, 0, 2.52), (1, 0, 2.47), (2.45, 0, 2.55)], 15), .11, "bark", "#7a5636", 10)
    for k in range(46):
        t = rng.uniform(-2.3, 2.3)
        a = rng.uniform(0, 6.28)
        ell(p, (t, .13 * math.cos(a), 2.50 + .13 * math.sin(a)), (.07, .05, .05), LOOF[k % 3][0], "leaf", 6, 4)
    for k in range(13):
        t = -2.2 + k * .36
        ell(p, (t, .10 * math.cos(k * 2.), 2.62 + .03 * math.sin(k)), (.07, .07, .045), ("#ff8ac0", "#ffffff", "#ffc52e")[k % 3], "gloss", 8, 5)
    return p


def vuurkuil():
    """A ring of stones with a fire and five trunks to sit on."""
    p, rng = Part(), np.random.default_rng(12)
    for k in range(13):
        a = 2 * PI * k / 13
        ell(p, (.82 * math.cos(a), .82 * math.sin(a), .10), (rng.uniform(.17, .23), rng.uniform(.14, .19), rng.uniform(.14, .19)), ("#a8a29a", "#8f8982", "#bcb4a8")[k % 3], "stone", 10, 7, R=rotz(a))
    p.lathe([(.74, .03), (0, .06)], "stone", "#3a3430", 20)
    for k in range(6):
        a = k * PI / 3 + .2
        p.cyl((.58 * math.cos(a), .58 * math.sin(a), .07), (.05 * math.cos(a), .05 * math.sin(a), .62), .065, "bark", "#5a3f2a", 8)
    for k in range(16):
        a, r = k * 2.4, .40 * math.sqrt(k / 16)
        h = (.95 - r * 1.3) * rng.uniform(.75, 1.1)
        p.lathe([(0, 0), (.12, .14), (.085, h * .5), (0, h)], "glow", rgb(("#ff6a1e", "#ffa52e", "#ffe27a")[k % 3], 0.), 7, (r * math.cos(a), r * math.sin(a), .10), 80)
    for k in range(5):
        a = 2 * PI * k / 5 + .45
        e, s = np.array([math.cos(a), math.sin(a)]), np.array([-math.sin(a), math.cos(a)])
        A, B = e * 2.35 - s * .62, e * 2.35 + s * .62
        p.cyl((*A, .24), (*B, .24), .22, "bark", "#7a5636", 13), [p.cyl((*(q - s * d * .0), .24), (*(q + s * d * .012), .24), .205, "wood", "#d8b483", 13) for q, d in ((A, -1), (B, 1))]
    return p


def kruikje():
    """A jar as high as his belly, that sings when he claps on it."""
    p = Part()
    p.lathe([(.26, -.05), (.30, .02), (.46, .36), (.48, .60), (.38, .86), (.22, .96), (.21, 1.06), (.29, 1.12), (.30, 1.15), (.24, 1.14), (.18, 1.02), (0, .9)], "gloss", "#c8643a", 28, hard=60)
    zigzag(p, .477, .52, .16, "#ffc52e", 16), zigzag(p, .455, .40, -.13, "#1f8fa8", 16), band(p, .468, .46, "#fff3d6", .014, n=26), band(p, .30, .90, "#fff3d6", .014, n=22)
    for s in (-1, 1):
        p.pipe(curve([(s * .24, 0, 1.0), (s * .46, 0, 1.0), (s * .50, 0, .80), (s * .42, 0, .72)], 8), .035, "gloss", "#a8482c", 8)
    return p


# ------------------------------------------------------------------ paths and lanterns
def tegel(seed):
    p, rng = Part(), np.random.default_rng(seed)
    n = 7 + seed % 2
    o = np.array([(rng.uniform(.33, .44) * math.cos(2 * PI * (k + rng.uniform(-.18, .18)) / n), rng.uniform(.27, .36) * math.sin(2 * PI * (k + rng.uniform(-.18, .18)) / n)) for k in range(n)])
    c = ("#b8b0a4", "#a8a296", "#c4bbae")[seed % 3]
    rij = lambda f, z: np.array([(x * f, y * f, z) for x, y in np.vstack([o, o[:1]])])
    P = np.array([rij(1.05, -.14), rij(1.04, .015), rij(.94, .05), rij(.5, .058), rij(0., .06)])
    p.sheet(P, "stone", c, np.stack([P[:, :, 0] + P[:, :, 2], P[:, :, 1]], 2), smooth=False, flip=True)
    for k in range(6):                                     # moss at its edge
        a = rng.uniform(0, 6.28)
        ell(p, (.39 * math.cos(a), .31 * math.sin(a), .02), (.09, .06, .035), "#6f9a45", "leaf", 7, 4, R=rotz(a + 1.57))
    return p


def pad_plank():
    p = Part()
    p.box(-.19, .19, -.78, .78, .02, .075, "wood", "#ffffff", .014)
    for s in (-1, 1):
        p.box(-.23, .23, s * .55 - .06, s * .55 + .06, -.25, .018, "bark", "#7a5a3f", .01), p.cyl((.09, s * .55, .07), (.09, s * .55, .080), .014, "steel", "#5a636a", 6), p.cyl((-.09, s * .55, .07), (-.09, s * .55, .080), .014, "steel", "#5a636a", 6)
    return p


def pad_schelp():
    """A flat piece of coral, and a shell at both edges of the path."""
    p = Part()
    P = cirkel(0, 0, .30, 11) * [1.15, .85]
    p.plate(P, (), .045, .15, "stone", "#f4ead8")
    for s, c in ((-1, "#ffb8a0"), (1, "#fff3e2")):
        q = Part()
        a = np.linspace(-1.15, 1.15, 12)
        rows = [[(r * math.sin(t), r * math.cos(t) - .02, h * (1 if (j % 2) else .75)) for j, t in enumerate(a)] for r, h in ((.02, .01), (.09, .055), (.16, .05), (.205, .012))]
        q.sheet(np.array(rows), "gloss", np.array([[rgb(tone(c, 1. - .10 * (j % 2))) for j in range(11)] for i in range(3)]), None, smooth=False, two=True)
        p.put(q, [(.05 * s, s * .70, .01)], s * 1.1)
    return p


def pad_sneeuw():
    """Trodden snow, with the prints of two boots."""
    p = Part()
    p.lathe([(.46, -.10), (.45, .015), (.36, .035), (0, .03)], "fabric", "#dbe8f4", 15, hard=80, squash=1.)
    for s in (-1, 1):
        ell(p, (.02 * s, s * .13, .030), (.145, .062, .010), "#a8c0d8", "fabric", 12, 5), ell(p, (-.16 + .02 * s, s * .13, .030), (.055, .055, .010), "#a8c0d8", "fabric", 9, 5)
    return p


def pad_hout():
    """A slice of a trunk."""
    p = Part()
    p.cyl((0, 0, -.14), (0, 0, .045), .345, "bark", "#7a5636", 19, .335), p.lathe([(.335, .045), (.30, .052), (0, .054)], "wood", "#dcb887", 19)
    for r in (.10, .17, .235, .285):
        band(p, r, .0535, "#b88a58", .006, "wood", 18)
    return p


def licht0():
    """A small lantern of stone."""
    p = Part()
    p.lathe([(.20, -.5), (.20, .06), (.11, .12), (.09, .52), (.16, .60), (.19, .66)], "stone", "#a8a49a", 9, hard=30)
    for k in range(4):
        a = k * PI / 2 + PI / 4
        p.box(.15 * math.cos(a) * 1.0 - .025, .15 * math.cos(a) + .025, .15 * math.sin(a) - .025, .15 * math.sin(a) + .025, .66, .90, "stone", "#a8a49a", .005)
    p.lathe([(.10, 0), (.12, .10), (.08, .22)], "glow", rgb("#ffd88a", .05), 10, (0, 0, .67))
    P = lambda r, z: [(r * math.cos(k * PI / 2 + PI / 4), r * math.sin(k * PI / 2 + PI / 4), z + (.05 if r > .3 else 0)) for k in range(5)]
    p.sheet(np.array([P(.36, .89), P(.34, .93), P(.14, 1.06), P(.05, 1.12)]), "stone", "#98948a", None, smooth=False, flip=True), p.ball((0, 0, 1.15), .055, "stone", "#a8a49a", 9, 6)
    ell(p, (.12, .10, 1.04), (.11, .09, .035), "#6f9a45", "leaf", 9, 5), ell(p, (-.12, .06, .08), (.10, .10, .04), "#6f9a45", "leaf", 9, 5)
    return p


def licht1():
    """A post with a glass float in a net."""
    p = Part()
    paal(p, 0, 0, -1.2, 1.35, .065, "#9a7650"), p.pipe(curve([(0, 0, 1.22), (0, .16, 1.36), (0, .30, 1.30)], 7), .028, "bark", "#9a7650", 6), p.cyl((0, .28, 1.31), (0, .28, 1.16), .008, "fabric", "#d9c59a", 4)
    p.ball((0, .28, 1.02), .145, "glow", rgb("#8ff0d8", .12), 16, 11)
    for k in range(4):
        a = k * PI / 4
        p.pipe([(.150 * math.cos(t) * math.cos(a), .28 + .150 * math.cos(t) * math.sin(a), 1.02 + .150 * math.sin(t)) for t in np.linspace(0, 2 * PI, 17)[:-1]], .006, "fabric", "#d9c59a", 4, loop=True)
    return p


def licht2():
    """A torch of bamboo."""
    p = Part()
    p.cyl((0, 0, -.8), (0, 0, 1.30), .038, "gloss", "#c8b060", 9)
    for z in (.2, .55, .9, 1.2):
        band(p, .040, z, "#8a7434", .010, n=10)
    p.lathe([(.04, 0), (.10, .14), (.115, .24), (.09, .24)], "bark", "#a8824a", 12, (0, 0, 1.26)), p.lathe([(.0, 0), (.075, .08), (.045, .22), (0, .36)], "glow", rgb("#ffb04a", 0.), 8, (0, 0, 1.44), 80), p.lathe([(.0, 0), (.04, .05), (.02, .14), (0, .22)], "glow", rgb("#ffe8a0", 0.), 7, (.02, .03, 1.46), 80)
    return p


def licht3():
    """Snowballs in a heap with a candle inside, and a red pole to find the way."""
    p = Part()
    for ring, (n, r, z) in enumerate(((8, .30, .10), (7, .235, .27), (5, .16, .43), (3, .085, .57))):
        for k in range(n):
            a = 2 * PI * (k + .5 * (ring % 2)) / n
            p.ball((r * math.cos(a), r * math.sin(a), z), .108, "fabric", SNEEUW, 10, 7)
    p.ball((0, 0, .70), .10, "fabric", SNEEUW, 10, 7), p.lathe([(.16, .04), (.12, .40), (0, .56)], "glow", rgb("#ffc070", .0), 12)
    p.cyl((.42, .10, -.5), (.42, .10, 1.75), .028, "gloss", "#e8362f", 8)
    for z in (.5, 1.0, 1.5):
        p.cyl((.42, .10, z), (.42, .10, z + .16), .0295, "gloss", "#ffffff", 8)
    return p


def licht4():
    """Three toadstools that give light."""
    p = Part()
    for x, y, h, r, c in ((0, 0, .72, .27, "#ffb45a"), (.26, .10, .42, .18, "#ff8a6a"), (-.10, .25, .30, .14, "#ffd27a")):
        p.pipe(curve([(x, y, -.1), (x + .03, y + .02, h * .5), (x, y, h)], 6), .045 * r / .2, "gloss", "#fff1da", 9)
        p.lathe([(r * .3, -.02), (r * .97, -.01)], "glow", rgb("#fff0c0", .10), 16, (x, y, h)), p.lathe([(r, 0), (r * .96, r * .25), (r * .6, r * .6), (0, r * .75)], "glowpaint", rgb(c, .45), 18, (x, y, h - .01), hard=70)
        for k in range(5):
            a = k * 1.256 + h
            ell(p, (x + r * .62 * math.cos(a), y + r * .62 * math.sin(a), h + r * .56), (r * .13, r * .13, r * .06), "#ffffff", "gloss", 8, 5)
    return p


def toeter():
    """The horn of a ship on a red post, with a yellow button as big as his hand. It blows over the water, away from the quay."""
    p = Part()
    p.lathe([(.17, 0), (.17, .05), (.10, .09), (.085, .92), (.12, .96), (.12, 1.02), (0, 1.03)], "gloss", "#e0332c", 20, hard=40)
    band(p, .098, .30, "#ffffff", .018), band(p, .094, .55, "#ffffff", .018)
    for e, L_, r in ((-.10, .62, .17), (.13, .44, .13)):  # a long low one and a short high one
        q = Part()
        q.lathe([(0, -.06), (.05, -.06), (.055, 0), (.045, .05), (.05, L_ * .55), (.085, L_ * .8), (r, L_), (r * 1.06, L_ + .012), (r * .92, L_ - .02), (.05, L_ * .62), (0, L_ * .5)], "gloss", GOUD, 24)
        p.put(q, [(e, -.02, 1.16)], R=rotx(PI / 2 + .10))
        p.cyl((e, .0, 1.0), (e, .0, 1.13), .03, "gloss", GOUD, 8)
    q = Part()                                             # the button, on the side of whoever stands on board
    q.lathe([(.115, 0), (.115, .03), (.09, .035), (.088, .07), (0, .085)], "gloss", "#ffc81e", 20)
    p.put(q, [(0, .085, .80)], R=rotx(-PI / 2 + .25))
    return p


def lijst():
    alles = (("Trommel", trommel), ("Paddo", paddo), ("Pudding", pudding), ("Gongrek", gongrek), ("Gong", gong), ("Alphoorn", alphoorn), ("Schelphoorn", schelphoorn), ("Boeirek", boeirek), ("Boei", boei), ("Pijp", pijp),
             ("Klankplank", klankplank), ("Tulpsteel", tulpsteel), ("Tulpkop", tulpkop), ("Molenrek", molenrek), ("Molen", molen), ("Wipvoet", wipvoet), ("Wip", wip), ("Pomp", pomp), ("Zwengel", zwengel),
             ("Schommelrek", schommelrek), ("Vuurkuil", vuurkuil), ("Kruikje", kruikje), ("TegelA", lambda: tegel(1)), ("TegelB", lambda: tegel(2)), ("TegelC", lambda: tegel(3)), ("PadPlank", pad_plank), ("PadSchelp", pad_schelp),
             ("PadSneeuw", pad_sneeuw), ("PadHout", pad_hout), ("Licht0", licht0), ("Licht1", licht1), ("Licht2", licht2), ("Licht3", licht3), ("Licht4", licht4), ("Toeter", toeter))
    return [("Sp" + n, (lambda n=n, f=f: [(n, f())])) for n, f in alles]
