"""Houses for the islands of the archipelago, every one from its own climate: on piles in the lagoon and the mangrove, round a giant tree, of snow
and logs in the north, an old boat upside down, a round door in a hill. The other half (desert, savanna, blossom, ice) is in verre2.py."""
import math
from berg import *
from bouw import *
from villa import kapdak, laarzen, rookschoorsteen, schaap
from oever import goot, glij
from bezoek import pinguin

RIET, RIET_D = "#c9a870", "#a8854e"
HOUT = ("#b9824a", "#a8703c", "#c8935a", "#9a6a3c")
SNEEUW, SNEEUW_D = "#f3f7fc", "#d5e2f0"
GRAS = ("#5f9440", "#6fa548", "#548838")


# ------------------------------------------------------------------ things that come back
def planken(p, x0, x1, y0, y1, z, rng, langs_="y", b=.24, col=HOUT, dik=.06, mat="wood"):
    """A deck of loose planks; langs_: the direction they lie in."""
    L, W = (x1 - x0, y1 - y0) if langs_ == "y" else (y1 - y0, x1 - x0)
    n = max(1, int(round(L / b)))
    for k in range(n):
        a, c = L * k / n + .008, L * (k + 1) / n - .008
        e = rng.uniform(-.03, .03, 2)
        q = (x0 + a, x0 + c, y0 + e[0], y1 + e[1]) if langs_ == "y" else (x0 + e[0], x1 + e[1], y0 + a, y0 + c)
        p.box(*q, z - dik, z + rng.uniform(-.006, .006), mat, tone(col[rng.integers(0, len(col))], rng.uniform(.93, 1.06)), .008)


def paal(p, x, y, z0, z1, r=.12, col="#7a5636", kop=True):
    p.cyl((x, y, z0), (x, y, z1), r, "bark", col, 9, r * .92)
    if kop:
        p.cyl((x, y, z1), (x, y, z1 + .02), r * .92, "wood", "#d8b483", 9)


def touw(p, a, b, zak=.25, r=.022, col="#d9c59a"):
    a, b = np.asarray(a, float), np.asarray(b, float)
    t = np.linspace(0, 1, 9)
    p.pipe([tuple(a + (b - a) * u - np.array([0, 0, zak * 4 * u * (1 - u)])) for u in t], r, "fabric", col, 5)


def touwleuning(p, pts, z, rng, h=.95, stap=1.5, g=None):
    """Posts with two ropes between them."""
    pts = [np.asarray(q, float) for q in pts]
    for a, b in zip(pts[:-1], pts[1:]):
        L = float(np.linalg.norm(b - a))
        n = max(1, int(round(L / stap)))
        for k in range(n + 1):
            q = a + (b - a) * k / n
            p.cyl((q[0], q[1], z - .1), (q[0], q[1], z + h + .06), .045, "bark", "#8a6442", 7)
            if k < n:
                c = a + (b - a) * (k + 1) / n
                for u in (h, h * .52):
                    touw(p, (q[0], q[1], z + u), (c[0], c[1], z + u), .07, .018)
        if g is not None:
            lo, hi = np.minimum(a, b) - .05, np.maximum(a, b) + .05
            g.doos(lo[0], hi[0], lo[1], hi[1], z + h, z)


def kegel(p, x, y, z, R, h, rng, col=RIET, lagen=3, seg=26, mat="riet", punt=True, recht=.0, open_=None):
    """A pointed roof of reed in layers, each a little thicker at its edge than the one above it."""
    for k in range(lagen):
        r0, r1 = R * (1 - k / lagen), R * (1 - (k + 1) / lagen) + (.10 if k < lagen - 1 else 0.)
        vorm = lambda r: z + h * (1 - (r / R) ** (1. + recht))
        a = np.linspace(0, 2 * PI, seg + 1)
        rand = 1 + .015 * np.sin(a * 9 + k) + .01 * np.sin(a * 17)
        rijen_ = [(r0 * .97, vorm(r0) - .26), (r0, vorm(r0) - .24), (r0, vorm(r0) + .02), ((r0 + r1) / 2, vorm((r0 + r1) / 2) + .05), (max(r1, .01), vorm(r1) + .03)]
        P = np.array([[(x + r * f * math.cos(t), y + r * f * math.sin(t), q) for t, f in zip(a, rand)] for r, q in rijen_])
        L = np.concatenate([[0], np.cumsum([math.dist(rijen_[i], rijen_[i + 1]) for i in range(len(rijen_) - 1)])])
        uv = np.stack(np.broadcast_arrays(a[None] * r0, L[:, None]), 2)
        p.sheet(P, mat, tone(col, 1. - .05 * (k % 2)), uv, flip=True)
    p.lathe([(R * .95, 0), (.02, h * .93)][::1], mat, tone(col, .5), seg, (x, y, z - .28), 80) if False else None
    p.plate(cirkel(x, y, R * .96, seg), (), z - .20, 0., mat, tone(col, .45))
    if punt:
        p.lathe([(.34, 0), (.30, .10), (.20, .16), (.12, .34), (.16, .42), (.05, .62), (0, .64)], mat, tone(col, .78), 14, (x, y, z + h - .16))
        for q in (.02, .20):
            p.lathe([(.33 - q * .6, 0), (.35 - q * .6, .03), (.33 - q * .6, .06)], "fabric", "#8a6442", 14, (x, y, z + h - .13 + q))


def golfdak(p, x0, x1, y0, y1, z, h, rng, col=RIET, uit=.7, zeeg=.35, mat="riet", dik=.30, nokl=None):
    """A hipped roof of reed with a hollow line, its ridge along x, a thick edge and a darker cap."""
    cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
    A, B = (x1 - x0) / 2 + uit, (y1 - y0) / 2 + uit
    nk = max(.3, A - B * .85) if nokl is None else nokl
    n, m = 9, 14
    for kant in range(4):
        rows, uv = [], []
        for i in range(n + 1):
            t = i / n                                      # 0 at the edge, 1 at the ridge
            f = t - zeeg * t * (1 - t)
            ex, ey = A + (nk - A) * t, B * (1 - t)
            c = [(-ex, ey), (ex, ey), (ex, -ey), (-ex, -ey)]
            a, b = np.array(c[kant]), np.array(c[(kant + 1) % 4])
            r = []
            for j in range(m + 1):
                q = a + (b - a) * j / m
                krul = .22 * (abs(2 * j / m - 1) ** 3) * (1 - t) ** 2
                r.append((cx + q[0], cy + q[1], z + h * f + krul))
            rows.append(r)
        P = np.array(rows)
        L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(P[:, m // 2], axis=0), axis=1))])
        S = np.linalg.norm(P - P[:, :1], axis=2) - np.linalg.norm(P[:, -1:] - P[:, :1], axis=2) / 2
        U = np.stack(np.broadcast_arrays(S, L[:, None]), 2)
        p.sheet(P, mat, col, U, flip=False)
        O = P[:2] - [[[0, 0, dik]], [[0, 0, dik]]]
        p.sheet(np.array([P[0] - [0, 0, dik], P[0]]), mat, tone(col, .72), np.stack([np.stack([S[0], S[0] * 0], 1), np.stack([S[0], S[0] * 0 + dik], 1)]), flip=False)
        p.sheet(P[::3] - [0, 0, dik], mat, tone(col, .5), U[::3], flip=True)      # below it follows the hollow line, or it shows through
    p.pipe([(cx - nk - .15, cy, z + h + .10), (cx + nk + .15, cy, z + h + .10)], .17, mat, tone(col, .78), 9)
    for k in range(int(nk * 2 / .5) + 1):
        x = cx - nk + k * .5
        for s in (-1, 1):
            p.cyl((x, cy, z + h + .28), (x + .02, cy + s * .55, z + h - .28), .03, "bark", "#8a6442", 5)


def hangmat(p, a, b, col, col2, zak=.75):
    """Two trees and somebody's nap."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    d = unit(b - a)
    s = np.array([-d[1], d[0], 0])
    rows = []
    for u in np.linspace(.12, .88, 15):
        c = a + (b - a) * u - [0, 0, zak * 4 * u * (1 - u) * 1.05]
        w = .52 * math.sin(PI * (u - .06) / .88) ** .6
        rows.append([tuple(c + s * w * v + [0, 0, .26 * v * v]) for v in np.linspace(-1, 1, 9)])
    P = np.array(rows)
    C = np.array([[rgb(col if (j // 2) % 2 else col2) for j in range(8)] for i in range(14)])
    p.sheet(P, "fabric", C, None, two=True)
    for e, q in ((0, a), (-1, b)):
        for j in (0, 2, 4, 6, 8):
            p.pipe([tuple(q), tuple(P[e][j])], .010, "fabric", "#e9dcc0", 4)


def kano(col="#e8362f", rand="#fff6e2", L=4.2):
    q = Part()
    t = np.linspace(0, 1, 15)
    rows = []
    for u in t:
        w = .44 * math.sin(PI * (.04 + .92 * u)) ** .75
        k = .30 * abs(2 * u - 1) ** 3
        rows.append([(w * math.cos(a), L * (u - .5), .42 + k + .42 * math.sin(a) * (1 if a < 0 else 0)) for a in np.linspace(-PI, 0, 9)])
    P = np.array(rows)
    q.sheet(P, "gloss", col, None, two=True)
    for j in (0, -1):
        q.pipe([tuple(v) for v in P[:, j]], .035, "wood", rand, 6)
    for u in (4, 10):
        q.box(P[u, 0, 0], P[u, -1, 0], P[u, 0, 1] - .1, P[u, 0, 1] + .1, .32, .36, "wood", "#c8935a", .01)
    return q


def peddel(p, a, b, col="#ffc52e"):
    p.cyl(a, b, .022, "wood", "#d8b483", 6)
    d = unit(np.subtract(b, a))
    q = np.asarray(b, float)
    p.pipe([tuple(q), tuple(q + d * .42)], .055, "gloss", col, 6)


def vuurpot(p, x, y, z, s=1.):
    """A bowl with a fire that glows."""
    p.lathe([(.12, 0), (.30, .08), (.46, .26), (.50, .30), (.40, .28), (0, .18)], "stone", "#5a5450", 16, (x, y, z), squash=1.)
    rng = np.random.default_rng(4)
    for k in range(5):
        a = k * 1.26
        p.cyl((x + .32 * math.cos(a), y + .32 * math.sin(a), z + .24), (x - .08 * math.cos(a), y - .08 * math.sin(a), z + .42), .045, "bark", "#5a3f2a", 6)
    for k in range(9):
        a, r = rng.uniform(0, 6.28), rng.uniform(0, .2)
        h = rng.uniform(.3, .62) * (1.2 - r * 2.)
        p.lathe([(.0, 0), (.085, .10), (.05, h * .6), (0, h)], "glow", rgb(("#ff7a1e", "#ffb52e", "#ffe27a")[k % 3], .0), 7, (x + r * math.cos(a), y + r * math.sin(a), z + .26), 80)


def vacht(p, x, y, z, r, col="#efe6d6", yaw=0.):
    """A skin on the floor."""
    a = np.linspace(0, 2 * PI, 31)[:-1]
    o = np.array([(x + r * (1 + .16 * math.sin(t * 5 + 1) + .05 * math.sin(t * 11)) * math.cos(t + yaw), y + r * .78 * (1 + .12 * math.sin(t * 4)) * math.sin(t + yaw)) for t in a])
    p.plate(o, (), z + .035, .035, "fabric", col)


def zitkussen(p, x, y, z, col, r=.27):
    p.lathe([(0, 0), (r * .9, .01), (r, .09), (r * .8, .17), (0, .19)], "fabric", col, 14, (x, y, z), 80)


def lampion(p, x, y, z, col="#ff6a3a", r=.20, touw_=.3):
    p.cyl((x, y, z + r * 1.1), (x, y, z + r * 1.1 + touw_), .008, "paint", IRON, 4)
    p.lathe([(r * .35, -r * 1.05), (r * .85, -r * .6), (r, 0), (r * .85, r * .6), (r * .35, r * 1.05)], "glow", rgb(col, .25), 14, (x, y, z), 80)
    for k in (-1, 1):
        p.lathe([(r * .38, 0), (r * .40, .03), (r * .2, .04)], "gloss", GOLD, 12, (x, y, z + k * r * 1.05 - .02))


# ------------------------------------------------------------------ 1: a house in the lagoon
def paal1():
    """A bungalow on piles: a deck all round, a roof of reed like a hat, a front that stands open, a hammock, a red canoe."""
    w, d = 10.0, 11.0
    g = Gebouw("Paal1", w, d, 901)
    g.voet = None
    p, rng = g.p, g.rng
    z = .16
    muur, blauw = "#f3e6cb", "#2f9fb0"
    planken(p, -w / 2, w / 2, -d, 0, z, rng, "x")
    p.box(-w / 2, w / 2, -d, 0, z - .30, z - .07, "wood", "#6f4a2c", .02)
    for x in (-4.6, -1.6, 1.6, 4.6):
        for y in (-.4, -3.8, -7.2, -10.6):
            paal(p, x, y, -7., z - .1, .15)
    for x in (-4.6, 1.6):                                  # crosses between the piles
        for y in (-.4,):
            p.cyl((x, y, -.5), (x + 3., y, -3.2), .05, "bark", "#6f5138", 6)
            p.cyl((x + 3., y, -.5), (x, y, -3.2), .05, "bark", "#6f5138", 6)
    g.doos(-w / 2, w / 2, -d, 0, z, -.4, True)
    # the room: walls of plaster and bamboo, open at the front
    X, y0, y1, H = 3.5, -9.4, -3.6, 2.75
    q = Part()
    slab(q, 2 * X, H, "stuc", muur, [gat(-1.7, 1.7, .02, 2.35)])
    for s in (-1, 1):                                      # curtains, tied back
        t = np.linspace(0, 1, 9)
        rows = [[(s * (1.72 - (.75 if v == 0 else .30 if v == 1 else .42) * u), .02 + .05 * math.sin(u * 20), (2.32, 1.05, .05)[v]) for u in t] for v in range(3)]
        q.sheet(np.array(rows), "fabric", "#fff6ea", None, two=True)
        q.box(s * 2.55 - .45, s * 2.55 + .45, .0, .06, .95, 2.05, "wood", blauw, .01)                # a shutter with slats
        for k in range(8):
            q.box(s * 2.55 - .38, s * 2.55 + .38, .06, .085, 1.02 + k * .125, 1.10 + k * .125, "wood", tone(blauw, 1.2), 0)
    q.box(-1.85, 1.85, -.02, .10, 2.35, 2.5, "wood", "#8a5a34", .02)
    p.put(bak(q), [(0, y1, z)])
    q = Part()
    slab(q, 2 * X, H, "stuc", muur, [gat(-2.4, -1.0, .9, 2.1), gat(1.0, 2.4, .9, 2.1)])
    for a in (-2.4, 1.0):
        raam(q, a, a + 1.4, .9, 2.1, frame=blauw, soort="stolp", sill="#c8935a", lintel=None, rng=rng, kans=1.)
    p.put(bak(q), [(0, y0, z)], PI)
    for s in (-1, 1):
        q = Part()
        slab(q, y1 - y0, H, "stuc", muur, [gat(-.9, .9, .8, 2.1)])
        raam(q, -.9, .9, .8, 2.1, frame=blauw, soort="kruis", sill="#c8935a", lintel=None, rng=rng, kans=1.)
        bloembak(q, -.9, .9, .12, .34, .58, .2, rng, "#8a5a34", COLS[(s + 1) // 2], 1.)
        p.put(bak(q), [(s * X, (y0 + y1) / 2, z)], -PI / 2 * s)
    # inside: a floor with a window onto the fish, a bed under a net, a shelf with shells
    r = z + .02
    p.quad((0, (y0 + y1) / 2, r), RIGHT, (0, -1, 0), 2 * X - .5, y1 - y0 - .5, "wood", (0, 0, 6.5, 5.3), "#d6a873")
    zij = lambda x, r_: p.quad((x, (y0 + y1) / 2, z + H / 2), r_, UP, y1 - y0 - .6, H, "glowpaint", (0, 0, 1, 1), rgb("#f6ead0", .22))
    zij(-X + .36, (0, -1, 0)), zij(X - .36, (0, 1, 0))
    p.quad((0, y0 + .36, z + H / 2), RIGHT, UP, 2 * X - .6, H, "glowpaint", (0, 0, 1, 1), rgb("#bfe6e4", .25))
    p.quad((0, (y0 + y1) / 2, z + H - .02), RIGHT, (0, 1, 0), 2 * X - .6, y1 - y0 - .6, "glowpaint", (0, 0, 1, 1), rgb("#d8b483", .15))
    p.lathe([(.72, 0), (.82, .05), (.92, .05), (.92, 0)], "wood", "#8a5a34", 26, (0, -5.0, r - .02))
    p.lathe([(.74, .012), (0, .012)], "glow", rgb("#2fb8d8", .45), 26, (0, -5.0, r))
    for k, (a, c) in enumerate(((.3, "#ff8a2e"), (2.2, "#ffd23f"), (4.1, "#ff5f8f"), (5.3, "#ffffff"))):
        x, y = .42 * math.cos(a), -5.0 + .42 * math.sin(a)
        ell(p, (x, y, r + .02), (.13, .07, .015), c, "glowpaint", 10, 4, R=rotz(a + 1.2))
        p.plate(np.array([(x - .10, y), (x - .22, y + .07), (x - .22, y - .07)]), (), r + .028, 0., "glowpaint", c)
    p.box(1.1, 3.0, -8.9, -7.2, z, z + .38, "wood", "#a8703c", .02)
    p.box(1.15, 2.95, -8.85, -7.25, z + .38, z + .58, "fabric", "#ffffff", .06)
    p.box(1.12, 2.98, -8.0, -7.2, z + .46, z + .61, "fabric", "#ff8a6a", .05)
    for x in (1.6, 2.5):
        p.box(x - .34, x + .34, -8.8, -8.45, z + .56, z + .72, "fabric", "#fff3d6", .06)
    kegel_net = [[(2.05 + rr * math.cos(t), -8.05 + rr * .9 * math.sin(t), zz) for t in np.linspace(0, 2 * PI, 17)] for rr, zz in ((.12, z + 2.6), (.5, z + 2.1), (1.15, z + 1.0), (1.2, z + .7))]
    p.sheet(np.array(kegel_net)[:3], "darkglass", rgb("#ffffff", .0), None, two=True) if False else None
    p.box(-3.05, -1.4, -9.0, -8.7, z + .9, z + .96, "wood", "#a8703c", .01)
    for k in range(5):
        c = ("#ffd9c0", "#fff6ea", "#ffb8a0", "#e9d0f0", "#fff0c8")[k]
        ell(p, (-2.9 + k * .34, -8.84, z + 1.05), (.11, .08, .09), c, "gloss", 10, 6)
    zitkussen(p, -2.2, -6.2, z, "#ffc52e"), zitkussen(p, -1.5, -7.0, z, "#2f9fb0"), zitkussen(p, -2.7, -7.2, z, "#ff6f91")
    p.lathe([(0, .34), (.42, .34), (.42, .40), (0, .40)], "wood", "#c8935a", 18, (-2.2, -6.95, z))
    p.cyl((-2.2, -6.95, z), (-2.2, -6.95, z + .35), .09, "bark", "#7a5636", 8)
    lampion(p, 0, -6.4, z + 2.15, "#ffcf7a", .26, .3)
    # the roof
    golfdak(p, -X, X, y0, y1 + .9, z + H - .05, 3.3, rng, uit=.85)
    for s in (-1, 1):                                      # posts carry its brim
        paal(p, s * 3.3, y1 + 1.35, z, z + H - .05, .09, kop=False)
    # the porch: a hammock, lanterns, a table made of a barrel, the canoe
    for x in (-4.55, -1.2):
        pass
    paal(p, -4.6, -1.0, z, z + 2.5, .10)
    paal(p, -4.6, -4.4, z, z + 2.5, .10)
    hangmat(p, (-4.6, -1.0, z + 1.75), (-4.6, -4.4, z + 1.75), "#ff8a3d", "#fff3d6")
    p.put(kano(), [(4.35, -6.6, z + .02)])
    peddel(p, (4.75, -4.2, z + .1), (4.9, -4.0, z + 1.5))
    p.lathe([(.26, 0), (.32, .2), (.32, .4), (.26, .6), (0, .6)], "wood", "#a8703c", 14, (2.6, -1.5, z))
    p.lathe([(.29, 0), (.335, .05)], "steel", "#6a7278", 14, (2.6, -1.5, z + .12))
    p.lathe([(.05, 0), (.10, .16), (.09, .16), (0, .10)], "gloss", "#ff7fa8", 10, (2.5, -1.45, z + .6))
    for x, c in ((1.75, "#2f9fb0"), (3.45, "#ffc52e")):
        zitkussen(p, x, -1.5, z, c, .33)
    for k, (x, y) in enumerate(((-4.8, -.2), (-1.7, -.2), (1.7, -.2), (4.8, -.2))):
        paal(p, x, y, z, z + (2.4 if k in (0, 3) else 1.0), .08)
    P = [(-4.8, -.2, z + 2.3), (-3.3, y1 + 1.35, z + 2.4), (0, y1 + 1.35, z + 2.6), (3.3, y1 + 1.35, z + 2.4), (4.8, -.2, z + 2.3)]
    for a, b in zip(P[:-1], P[1:]):
        garland(p, a, b, .3, .42, ("#ffdca0", "#ff9ad0", "#8fe0ff"), .05)
    touwleuning(p, [(-4.85, -.12), (-1.6, -.12)], z, rng, g=g)
    touwleuning(p, [(1.6, -.12), (4.85, -.12)], z, rng, g=g)
    touwleuning(p, [(4.9, -.2), (4.9, -3.4)], z, rng, g=g)
    boompje(p, 3.9, -3.0, z + .1, .75, 1.2, rng, LOOF[1])
    dorpje(p, -1.75, y1 + .4, z, rng, "#2f9fb0", .2, 1.0)
    dorpje(p, 2.1, y1 + .4, z, rng, "#c8643a", .22, 1.1)
    # steps down into the water at the back
    for k in range(6):
        p.box(-4.4, -3.2, -d - .3 * (k + 1), -d - .3 * k - .02, z - .30 * (k + 1) - .06, z - .30 * (k + 1), "wood", HOUT[k % 4], .01)
        g.doos(-4.4, -3.2, -d - .3 * (k + 1), -d - .3 * k, z - .3 * (k + 1), z - .3 * (k + 1) - .4, True) if False else None
    q = Part()
    kuil(q, 2 * X - .72, y1 - y0 - .4, H - .1, 3.4, 1)
    p.put(q, [(0, y1 + .02, z)])
    g.doos(-X, X, y0, y1, z + H + .2)
    g.doos(-X + .6, X - .6, y0 + 1.5, y1 - .6, z + H + 2.2, z + H)
    g.binnen += [(1.1, 3.0, -8.9, -7.2, 0., z + .58, True)]
    g.lamp(0, -5.6, 2.3, 260., "#ffd39a")
    g.lamp(0, -1.5, 2.4, 160.)
    g.deuren = [(0., 0., 3.0, 0.)]
    return g.klaar()


# ------------------------------------------------------------------ 2: the tree house
def boom1():
    """A giant tree with a stair that winds up round it, two huts, a bridge of rope, and a slide that winds down again."""
    w, d = 17.0, 17.0
    g = Gebouw("Boom1", w, d, 902)
    g.voet = None
    p, rng = g.p, g.rng
    M = np.array([0., -8.6])
    schors = "#7a5a3f"
    # the trunk: ribs that run up it, roots that grip the ground
    zs = np.array([-3.8, -1., 0, .5, 1.2, 2.5, 5, 8, 11, 14, 16.5, 18.5])
    rs = np.array([3.6, 3.2, 2.9, 2.45, 2.1, 1.85, 1.7, 1.6, 1.5, 1.35, 1.2, .9])
    A = np.linspace(0, 2 * PI, 49)
    P = np.array([[(M[0] + r * (1 + (.07 + .10 * max(0, (2.4 - r_) * 0)) * math.sin(9 * t + z * .25) + .035 * math.sin(17 * t - z * .4)) * math.cos(t), M[1] + r * (1 + .07 * math.sin(9 * t + z * .25) + .035 * math.sin(17 * t - z * .4)) * math.sin(t), z) for t in A] for z, r, r_ in zip(zs, rs, rs)])
    p.sheet(P, "bark", schors, np.stack(np.broadcast_arrays(A[None] * 1.8, zs[:, None]), 2), flip=True)
    for k in range(9):
        t = k * 2 * PI / 9 + .25
        e = np.array([math.cos(t), math.sin(t)])
        l = rng.uniform(4.2, 5.6)
        p.pipe(curve([(*(M + e * 1.6), 1.6), (*(M + e * 2.6), .55), (*(M + e * 3.7), .12), (*(M + e * l), -.35)], 10), .34, "bark", tone(schors, rng.uniform(.9, 1.05)), 8)
    # branches and the clouds of leaves
    wolk = [(0, 0, 20.5, 4.6)]
    for k in range(7):
        t = k * .9 + .4
        zb = 13.0 + (k % 3) * 1.5
        l = 5.0 + (k % 2) * 1.2
        e = (l * math.cos(t), l * math.sin(t), zb + 2.6 + (k % 2) * 1.0)
        p.pipe(curve([(M[0] + .8 * math.cos(t), M[1] + .8 * math.sin(t), zb), (M[0] + e[0] * .5, M[1] + e[1] * .5, zb + 1.0), (M[0] + e[0], M[1] + e[1], e[2])], 9), .42, "bark", schors, 8)
        wolk.append((e[0], e[1], e[2] + .9, 2.9 + .5 * (k % 2)))
    for k in range(5):                                     # and a closed crown between them
        t = k * 2 * PI / 5 + .2
        wolk.append((3.1 * math.cos(t), 3.1 * math.sin(t), 18.6 + .8 * (k % 2), 2.7))
    for x, y, zc, r in wolk:
        groen(p, (M[0] + x - r, M[1] + y - r, zc - r * .55), (M[0] + x + r, M[1] + y + r, zc + r * .7), int(95 * r * r), rng, .55, LOOF[0])
    # the stair: round the trunk, against the clock, from the front
    r0, r1, n1, stijg = 1.75, 3.15, 18, .34
    def trede(k, t0, dt, z):
        t, u = t0 + dt * k, t0 + dt * (k + 1.12)
        o = np.array([M + r0 * np.array([math.cos(t), math.sin(t)]), M + r1 * np.array([math.cos(t), math.sin(t)]), M + r1 * np.array([math.cos(u), math.sin(u)]), M + r0 * np.array([math.cos(u), math.sin(u)])])
        p.plate(o, (), z, .10, "wood", tone(HOUT[k % 4], 1.03))
        m = (t + u) / 2
        c = M + 2.5 * np.array([math.cos(m), math.sin(m)])
        p.cyl((*(M + 1.5 * np.array([math.cos(m), math.sin(m)])), z - .75), (*c, z - .08), .05, "bark", schors, 5)
        q = M + 2.45 * np.array([math.cos(m), math.sin(m)])
        g.doos(q[0] - .70, q[0] + .70, q[1] - .70, q[1] + .70, z, z - .3 if z > 1. else 0, True)
        e = M + (r1 - .06) * np.array([math.cos(m), math.sin(m)])
        return e
    def trap_(t0, dt, z, n, eerst=2):
        E = []
        for k in range(n):
            E.append((*trede(k, t0, dt, z + stijg * (k + 1)), z + stijg * (k + 1)))
        for k, e in enumerate(E):
            if k >= eerst and k % 2 == 0:
                p.cyl(e, (e[0], e[1], e[2] + .95), .04, "bark", "#8a6442", 6)
        for h_ in (.92, .5):
            p.pipe([(x, y, zz + h_) for x, y, zz in E[eerst:]], .022, "fabric", "#d9c59a", 5)
        return E
    t0, dt = PI / 2 + .10, 2 * PI / 17.
    trap_(t0, dt, 0., 16)
    z1 = stijg * 16 + .02                                  # 5.46
    # the first floor: a ring of planks with an opening where the stair comes up
    r_gat = 3.32
    def ring_(z, R, gat0, gat1, kant=26):
        a = np.linspace(gat1, gat0 + 2 * PI, kant)
        r_in = 1.55
        o = np.vstack([[M + R * np.array([math.cos(t), math.sin(t)]) for t in a], [M + r_in * np.array([math.cos(t), math.sin(t)]) for t in a[::-1]]])
        p.plate(o, (), z, .14, "wood", "#b98a5a")
        ab = np.linspace(gat0 - .02, gat1 + .02, 14)       # the band outside the opening
        o = np.vstack([[M + R * np.array([math.cos(t), math.sin(t)]) for t in ab], [M + r_gat * np.array([math.cos(t), math.sin(t)]) for t in ab[::-1]]])
        p.plate(o, (), z - .002, .14, "wood", "#b98a5a")
        for t in ab[1:-1]:
            e = np.array([math.cos(t), math.sin(t)])
            p.sweep([(*(M + e * (r_gat + .03)), z + .004), (*(M + e * (R - .03)), z + .004)], rect(-.012, .012, -.01, .004), "wood", "#6f4a2c", up=(0, 0, 1))
        e = lambda t: (*(M + (r_gat + .06) * np.array([math.cos(t), math.sin(t)])), z)
        for t in np.linspace(gat0 + .05, gat1 - .55, 5):   # a rope along the opening
            p.cyl(e(t), (*e(t)[:2], z + .9), .04, "bark", "#8a6442", 6)
        for h_ in (.86, .48):
            p.pipe([(*e(t)[:2], z + h_) for t in np.linspace(gat0 + .05, gat1 - .55, 12)], .022, "fabric", "#d9c59a", 5)
        for k in range(len(a) - 1):                        # planks like the rays of the sun
            for s in (0, .5):
                t = a[k] + (a[k + 1] - a[k]) * s
                e = np.array([math.cos(t), math.sin(t)])
                p.sweep([(*(M + e * 1.7), z + .004), (*(M + e * (R - .03)), z + .004)], rect(-.012, .012, -.01, .004), "wood", "#6f4a2c", up=(0, 0, 1))
        for k in range(8):
            t = k * PI / 4 + .2
            e = np.array([math.cos(t), math.sin(t)])
            p.cyl((*(M + e * 1.5), z - 2.0), (*(M + e * (R - .5)), z - .14), .11, "bark", schors, 7)
        return a
    e0 = t0 + dt * 16 + .10                                # where the stair arrives
    ga, gb = e0 - 2.62, e0 + .02
    a1 = ring_(z1, 5.4, ga, gb)
    q0 = lambda t, r: M + r * np.array([math.cos(t), math.sin(t)])
    stukken = [a1[(a1 > e0 + 1.1)]]
    touwleuning(p, [q0(t, 5.3) for t in np.linspace(gb, e0 + 2.72, 9)], z1, rng, 1.0, 2.0)
    touwleuning(p, [q0(t, 5.3) for t in np.linspace(e0 + 3.48, gb + 2 * PI - .5, 8)], z1, rng, 1.0, 2.0)
    # floor for him: boxes that together make the ring
    th = e0 + 3.1                                          # the hut hangs over the edge here, on a round floor of its own
    h1 = q0(th, 4.95)
    def vloer(z, R, ga, gb):
        extra = z == z1
        G = R + (1.6 if extra else 0)
        n = 21 if extra else 15
        s = 2 * G / n
        for i in range(n):
            for j in range(n):
                x, y = -G + s * (i + .5), -G + s * (j + .5)
                r = math.hypot(x, y)
                t = (math.atan2(y, x) - ga) % (2 * PI)
                if (r < R - .1 or extra and math.hypot(M[0] + x - h1[0], M[1] + y - h1[1]) < 1.8) and r > 1.2 and not (t < (gb - ga) % (2 * PI) and r < r_gat):
                    yield i, j, M[0] + x, M[1] + y, s
    def leg(z, R, ga, gb):                                 # join them in rows
        rij = {}
        for i, j, x, y, s in vloer(z, R, ga, gb):
            rij.setdefault(j, []).append((i, x, y, s))
        for l in rij.values():
            l.sort()
            b = [l[0]]
            for v in l[1:] + [None]:
                if v is None or v[0] != b[-1][0] + 1:
                    s = b[0][3]
                    g.doos(b[0][1] - s / 2, b[-1][1] + s / 2, b[0][2] - s / 2, b[0][2] + s / 2, z, z - .3, True)
                    b = []
                if v is not None:
                    b.append(v)
    leg(z1, 5.4, ga, gb)
    # a hut on the first floor, at the side away from the stair
    p.lathe([(0, -.14), (1.95, -.14), (1.95, 0), (0, 0)], "wood", "#a87c4e", 30, (h1[0], h1[1], z1 - .004))
    for s_ in (-.32, 0, .32):
        p.cyl((*q0(th + s_ * .3, 1.55), z1 - 2.5), (*q0(th + s_, 5.6), z1 - .15), .12, "bark", schors, 7)
    def hut(x, y, z, R, H, kap, col, deur, seed):
        kleur = lambda c: rgb(c, .25)
        n = 11
        a = np.linspace(deur + .42, deur - .42 + 2 * PI, n)
        o = np.array([(x + R * math.cos(t), y + R * math.sin(t)) for t in a])
        for k in range(n - 1):                             # staves with a window now and then
            q_, b_ = o[k], o[k + 1]
            m, L = (q_ + b_) / 2, np.linalg.norm(b_ - q_)
            yaw = math.atan2((b_ - q_)[1], (b_ - q_)[0]) + PI
            s = Part()
            gt = [gat(-.30, .30, .95, 1.75)] if k % 3 == 1 else []
            slab(s, L + .05, H, "wood", tone(HOUT[k % 4], .95), gt, dik=.18)
            if gt:
                raam(s, -.30, .30, .95, 1.75, -.18, "#fff3d6", "kruis", 0, "#8a5a34", None, rng, kans=.4)
            p.put(bak(s), [(m[0], m[1], z)], yaw)
        for t in (deur - .40, deur + .40):
            p.cyl((x + R * math.cos(t), y + R * math.sin(t), z), (x + R * math.cos(t), y + R * math.sin(t), z + H), .09, "bark", schors, 7)
        p.lathe([(R - .1, .02), (0, .02)], "fabric", "#c8643a", 20, (x, y, z))
        p.lathe([(R * .6, .03), (0, .03)], "fabric", "#ffcf7a", 20, (x, y, z))
        p.lathe([(R - .13, .0), (R - .13, H)], "glowpaint", kleur("#f0d8a8"), 24, (x, y, z), 80, turn=(deur + .42, deur - .42 + 2 * PI)) if False else None
        kegel(p, x, y, z + H - .05, R + .45, kap, rng, col, 3, 22)
        lampion(p, x, y, z + H - .45, "#ffcf7a", .2, .3)
    R1 = 1.55
    hut(h1[0], h1[1], z1, R1, 2.2, 1.9, RIET, th + PI, 1)
    for t in np.linspace(th + PI + .62, th + 3 * PI - .62, 12):
        c = h1 + R1 * np.array([math.cos(t), math.sin(t)])
        g.doos(c[0] - .22, c[0] + .22, c[1] - .22, c[1] + .22, z1 + 2.2, z1)
    # the second stair and the crow's nest
    e1 = e0 + .55
    trap_(e1, dt, z1, 13, 1)
    z2 = z1 + stijg * 13 + .02
    e2 = e1 + dt * 13 + .1
    ring_(z2, 4.3, e2 - 3.0, e2 + .02, 20)
    leg(z2, 4.3, e2 - 3.0, e2 + .02)
    tg = e2 + 1.75                                          # there the slide begins
    touwleuning(p, [q0(t, 4.2) for t in np.linspace(tg + .24, e2 + .5 + 2 * PI, 13)], z2, rng, 1.0, 2.0)
    touwleuning(p, [q0(t, 4.2) for t in np.linspace(e2 + .5, tg - .24, 3)], z2, rng, 1.0, 2.0)
    kegel(p, M[0], M[1], z2 + 2.9, 3.6, 1.7, rng, RIET, 3, 24, punt=False)
    for k in range(6):
        t = k * PI / 3 + .3
        c = q0(t, 3.2)
        p.cyl((*c, z2), (*c, z2 + 2.95), .07, "bark", schors, 6)
    from berg2 import telescoop
    c = q0(e2 + 3.4, 3.3)
    telescoop(p, c[0], c[1], z2, 0., 1.)
    vlaggetje(p, *q0(e2 + 2.6, 4.15), z2 + 1.0, 2.2)
    # the slide: once and a half round the tree
    n = 60
    draai_ = 2 * PI * 1.40
    P = []
    for k in range(n + 1):
        u = k / n
        t = tg + draai_ * u
        r = 4.1 + (7.5 - 4.1) * min(1., u * 4.2) ** .8
        P.append((*q0(t, r), .30 + (z2 + .32 - .30) * (1 - u) ** 1.0))
    P[0] = (*q0(tg, 3.6), z2 + .36)
    l = buig(P, 130)
    goot(p, l, .60, "#e8362f", "#ffcf3a", grond=lambda x, y: 0.)
    glij(g, l, 40)
    # things that hang and stand about
    for k in range(9):
        t = k * .7 + .3
        c = q0(t, 4.9)
        lampion(p, c[0], c[1], z1 - .62, ("#ffcf7a", "#ff9ad0", "#a8ecff")[k % 3], .17, .3)
    c = q0(th - 1.25, 4.4)
    dorpje(p, c[0], c[1], z1, rng, "#2f9fb0", .2, .9)
    a, b = q0(-.55 + e0, 6.2), None
    # a swing under the first floor, a rope with a knot
    for t, l_ in ((-PI / 2 + 2.9, 4.6),):
        c = q0(t, 4.6)
        for s in (-.28, .28):
            p.cyl((c[0] + s, c[1], z1 - .1), (c[0] + s, c[1], z1 - l_), .014, "fabric", "#e9dcc0", 5)
        p.box(c[0] - .38, c[0] + .38, c[1] - .14, c[1] + .14, z1 - l_ - .05, z1 - l_, "wood", "#e8362f", .015)
    q = q0(PI / 2 + .02, 3.6)
    for s in (-1, 1):                                      # two posts with lanterns where the stair begins
        c = M + np.array([s * .95 - .1, 4.0])
        paal(p, c[0], c[1], -.3, 1.5, .11)
        lampion(p, c[0], c[1], 1.78, "#ffcf7a", .19, 0.)
    r = 1.65
    for k in range(7):                                     # what he runs into
        t = k * PI / 7
        b_ = r * math.cos(t)
    g.doos(-1.2, 1.2, M[1] - 1.55, M[1] + 1.55, 18.)
    g.doos(-1.6, 1.6, M[1] - 1.1, M[1] + 1.1, 18.)
    g.lamp(M[0], M[1] + 4.4, 2.2, 220., "#ffcf8a")
    c = q0(th + PI, 2.6)
    g.lamp(h1[0], h1[1], z1 + 1.8, 200., "#ffcf8a")
    g.lamp(M[0] + 2.4, M[1] + 1.8, z2 + 2.3, 180., "#ffcf8a")
    g.top = (float(q0(e2 + 1., 3.)[0]), float(q0(e2 + 1., 3.)[1]), z2, 0.)
    stoep(g, -2.4, 1.4, M[1] + 1.55, M[1] + 4.3, "hout")
    g.deuren = [(-.4, M[1] + 4.3, 2.4, 0.)]
    return g.klaar()


# ------------------------------------------------------------------ 3: a house of snow
def iglo():
    """Blocks of snow with light in the seams; inside a fire, furs, and penguins who play a game of cards."""
    w, d = 8.4, 9.6
    g = Gebouw("Iglo", w, d, 903)
    g.voet = None
    p, rng = g.p, g.rng
    R, cy = 3.7, -5.6
    C = np.array([0., cy])
    # a low hill of snow under it
    t = np.linspace(0, 2 * PI, 41)
    p.sheet(np.array([[((R + a) * math.cos(u) * (1 + .03 * math.sin(3 * u)), cy + (R + a) * math.sin(u), zz) for u in t] for a, zz in ((.55, -3.8), (.55, -.05), (.30, .12), (-.3, .16))]), "stuc", SNEEUW, None, flip=True)
    rijen_, H = 9, 3.55
    bol = lambda u, v, r=R: (C[0] + r * math.cos(v) * math.cos(u), C[1] + r * math.cos(v) * math.sin(u), .05 + r * (H / R) * math.sin(v))
    deur = PI / 2
    half = math.asin(1.12 / R)
    for k in range(rijen_):
        v0, v1 = PI / 2 * k / rijen_, PI / 2 * (k + 1) / rijen_
        n = max(4, int(round(2 * PI * math.cos((v0 + v1) / 2) * R / .95)))
        for j in range(n):
            u0, u1 = 2 * PI * (j + .5 * (k % 2)) / n, 2 * PI * (j + 1 + .5 * (k % 2)) / n
            m = ((u0 + u1) / 2 - deur + PI) % (2 * PI) - PI
            if abs(m) < half + .05 and k < 5:
                continue
            e, f = .018, .012
            gx, gy = np.linspace(u0 + e, u1 - e, 5), np.linspace(v0 + f, v1 - f, 4)
            bult = lambda a, b: .055 * (1 - abs(2 * a - 1) ** 6) * (1 - abs(2 * b - 1) ** 6)
            tint = tone(SNEEUW, rng.uniform(.94, 1.02))
            P = np.array([[bol(a, b, R - .06 + bult(i / 4, h / 3)) for i, a in enumerate(gx)] for h, b in enumerate(gy)])
            p.sheet(P, "stuc", tint, None, flip=True)
            for q in (P[0], P[-1], P[:, 0], P[:, -1]):     # the sides of the block
                mid = np.array([C[0], C[1], .05])
                p.sheet(np.array([q, mid + (q - mid) * .965]), "stuc", tone(SNEEUW_D, .97), None, two=True)
    v = np.linspace(0, PI / 2 - .02, 12)
    u = np.linspace(deur + half, deur - half + 2 * PI, 40)
    p.sheet(np.array([[bol(a, b, R - .16) for a in u] for b in v]), "glowpaint", rgb("#ffd9a0", .55), None, flip=True)
    binnen = np.array([[bol(a, b, R - .30) for a in u] for b in v])
    p.sheet(binnen, "glowpaint", rgb("#dcecff", .16), None, flip=False)
    for k in range(1, 8):                                  # rows of blocks inside
        b = PI / 2 * k / 9
        p.pipe([bol(a, b, R - .31) for a in u], .012, "glowpaint", rgb("#a8c4e4", .1), 4)
    # the tunnel
    r1, L = 1.12, 2.6
    y0 = cy + math.sqrt(R * R - r1 * r1) - .35
    nb = 6
    for k in range(nb):
        a, b = y0 + (0 - y0) * k / nb + .015, y0 + (0 - y0) * (k + 1) / nb - .015
        for j in range(7):
            s0, s1 = PI * j / 7 + .02, PI * (j + 1) / 7 - .02
            S = np.linspace(s0, s1, 4)
            uit = np.array([[(r * math.cos(s), yy, .02 + (r + .10) * 1.12 * math.sin(s)) for s in S] for yy, r in ((a, r1 + .32), (a + .05, r1 + .38), (b - .05, r1 + .38), (b, r1 + .32))])
            p.sheet(uit, "stuc", tone(SNEEUW, rng.uniform(.95, 1.02)), None, flip=False)
    S = np.linspace(0, PI, 17)
    p.sheet(np.array([[((r1 + .30) * math.cos(s), yy, .02 + (r1 + .40) * 1.1 * math.sin(s)) for s in S] for yy in (y0, -.02)]), "glowpaint", rgb("#ffd9a0", .5), None, flip=False)
    p.sheet(np.array([[(r1 * math.cos(s), yy, .02 + (r1 + .10) * 1.1 * math.sin(s)) for s in S] for yy in (y0, -.02)]), "glowpaint", rgb("#e4f0ff", .14), None, flip=True)
    p.sheet(np.array([[(r * math.cos(s), -.0, .02 + (r + .10) * 1.1 * math.sin(s)) for s in S] for r in (r1, r1 + .36)]), "stuc", SNEEUW, None, two=True)
    # its floor
    p.quad((0, y0 / 2, .055), RIGHT, (0, -1, 0), 2 * r1, -y0 + .4, "stuc", (0, 0, 2.2, 2.6), "#e6eef8")
    p.plate(cirkel(0, cy, R - .32, 30), (), .06, 0., "stuc", "#e6eef8")
    vacht(p, 0, -1.25, .03, .8, "#c9a27a")
    vacht(p, -1.2, cy - .3, .04, 1.25, "#efe6d6", .4), vacht(p, 1.35, cy + .3, .04, 1.1, "#8a6a52", 1.2)
    vuurpot(p, 0, cy, .06, .9)
    # a bench of ice along the back, with skins and a lamp
    for k in range(7):
        t0, t1 = PI + .35 + k * .35, PI + .35 + (k + 1) * .35 - .02
        a = np.linspace(t0, t1, 4)
        o = np.array([(C[0] + 3.25 * math.cos(q), C[1] + 3.25 * math.sin(q)) for q in a] + [(C[0] + 2.45 * math.cos(q), C[1] + 2.45 * math.sin(q)) for q in a[::-1]])
        p.plate(o, (), .48, .44, "gloss", tone("#a8d8f0", 1. + .05 * (k % 2)))
        m = (t0 + t1) / 2
        zitkussen(p, C[0] + 2.8 * math.cos(m), C[1] + 2.8 * math.sin(m), .47, ("#e8362f", "#ffc52e", "#2f7fd0", "#4fb86a")[k % 4], .30)
    # penguins at cards
    q = pinguin()
    q = q[1] if isinstance(q, tuple) else q
    q = q.p if isinstance(q, Gebouw) else q
    for x, y, s in ((-1.75, cy + 1.05, .62), (-1.95, cy - .75, .62), (-.75, cy - 1.75, .5)):
        yaw = math.atan2(cy - .35 - y, -1.05 - x) - PI / 2
        p.put(q, [(x, y, .06)], yaw, s)
    p.lathe([(0, .30), (.42, .30), (.46, .34), (.42, .40), (0, .40)], "gloss", "#bfe4f6", 14, (-1.15, cy - .30, .06))
    p.lathe([(.2, 0), (.16, .32)], "gloss", "#a8d8f0", 10, (-1.15, cy - .30, .06))
    for k in range(5):
        a = k * 1.25
        p.box(-1.15 + .2 * math.cos(a) - .05, -1.15 + .2 * math.cos(a) + .05, cy - .30 + .2 * math.sin(a) - .07, cy - .30 + .2 * math.sin(a) + .07, .463, .468, "paint", ("#ffffff", "#e8362f", "#ffc52e")[k % 3], 0)
    p.box(1.5, 2.3, cy + 1.2, cy + 1.75, .06, .5, "wood", "#a8703c", .02)            # a chest, fish hung to dry
    touw(p, (1.2, cy + 2.4, 1.7), (2.9, cy + .4, 1.6), .15)
    for k in range(4):
        u_ = (k + .5) / 4
        x, y = 1.2 + 1.7 * u_, cy + 2.4 - 2.0 * u_
        ell(p, (x, y, 1.36), (.03, .07, .15), ("#8fb8c8", "#ff9a5a")[k % 2], "gloss", 8, 6)
    # outside: a sledge, skis in the snow, a snowman with a scarf, lanterns
    for x, c in ((-1.95, "#e8362f"), (-2.18, "#e8362f"), (2.05, "#2f7fd0")):
        p.sweep(curve([(x, -.95, -.2), (x, -.98, 1.2), (x, -1.02, 1.75), (x, -.92, 1.98)], 12), rect(-.045, .045, -.012, .012), "gloss", c, up=(0, 1, 0))
    sx, sy = 2.9, -.95
    for zz, r in ((.38, .46), (.98, .34), (1.45, .25)):
        p.ball((sx, sy, zz), r, "stuc", SNEEUW, 18, 11)
    p.lathe([(.05, 0), (0, .34)], "gloss", "#ff8a2e", 9, (sx, sy + .22, 1.46), R=None) if False else p.cyl((sx, sy + .20, 1.46), (sx, sy + .52, 1.43), .05, "gloss", "#ff8a2e", 9, .005)
    for e in (-1, 1):
        p.ball((sx + e * .09, sy + .215, 1.54), .032, "gloss", "#1c1c20", 7, 5)
        p.pipe(curve([(sx + e * .28, sy, 1.05), (sx + e * .55, sy + .05, 1.25), (sx + e * .72, sy + .02, 1.5)], 6), .022, "bark", "#5a3f2a", 5)
    p.lathe([(.27, 0), (.30, .06), (.27, .13)], "fabric", "#e8362f", 16, (sx, sy, 1.20), 80)
    p.box(sx + .12, sx + .24, sy + .24, sy + .29, .78, 1.24, "fabric", "#e8362f", .01)
    p.lathe([(.30, 0), (.30, .03), (.20, .03), (.18, .30), (0, .31)], "fabric", "#2b2b34", 16, (sx, sy, 1.66))
    for s in (-1, 1):
        p.lathe([(.16, 0), (.16, .30), (.10, .40), (0, .42)], "glow", rgb("#ffd9a0", .15), 12, (s * 1.62, -.28, .05))
        p.lathe([(.20, 0), (.18, .10), (.13, .10)], "stuc", SNEEUW, 12, (s * 1.62, -.28, .0))
    p.cyl((-.9, cy - .4, H - .15), (-.9, cy - .4, H + .55), .11, "steel", "#7a828a", 10)
    p.lathe([(.17, 0), (.05, .14), (0, .14)], "steel", "#6a7278", 10, (-.9, cy - .4, H + .58))
    vlaggetje(p, 1.2, cy - .6, H - .3, 1.9, ("#e8362f", "#ffffff", "#e8362f"), .9)
    # what holds him: rings of boxes, getting smaller; inside it is hollow
    n = 11
    for k in range(n):
        x0, x1 = -R + 2 * R * k / n, -R + 2 * R * (k + 1) / n
        xm = min(abs(x0), abs(x1))
        yo = math.sqrt(max(.2, R * R - xm * xm)) - .05
        yi = math.sqrt(max(0., (R - .34) ** 2 - max(abs(x0), abs(x1)) ** 2)) if max(abs(x0), abs(x1)) < R - .34 else 0.
        for s in (-1, 1):
            if s > 0 and xm < r1 - .1:
                continue
            a, b = sorted((cy + s * yi, cy + s * yo))
            g.doos(x0, x1, a, b, 2.3)
    g.doos(-2.6, 2.6, cy - 2.6, cy + 2.6, 3.3, 2.35)
    for s in (-1, 1):
        g.doos(*sorted((s * (r1 - .02), s * (r1 + .38))), y0 - .2, 0., 1.5)
    g.doos(-r1 - .3, r1 + .3, y0 - .2, 0., 1.65, 1.35)
    g.zalen.append((0., -.05, .06, 0., 2.0, 2.6, 1.3, 2.0, 1)) if False else None
    g.binnen += [(-.45, .45, cy - .45, cy + .45, 0., .42, False), (-R + .3, R - .3, cy - R + .3, cy + R - .3, -.7, .06, True), (-r1, r1, y0 - .3, .02, -.7, .06, True)]
    g.doos(sx - .4, sx + .4, sy - .4, sy + .4, 1.7)
    g.lamp(0, cy + .1, 1.35, 260., "#ffb060")
    g.lamp(0, -.9, 1.1, 70., "#ffc88a")
    g.deuren = [(0., 0., 2.2, 0.)]
    return g.klaar()


# ------------------------------------------------------------------ 4: the log cabin
def balkenmuur(p, a, b, z0, z1, gaten, rng, r=.15, col="#a8703c", kop=.32):
    """A wall of round logs from a to b (seen from outside, left to right); gaten: (x0, x1, z0, z1) along it."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    L = float(np.linalg.norm(b - a))
    e = (b - a) / L
    n = max(1, int(round((z1 - z0) / (2 * r * .93))))
    for k in range(n):
        z = z0 + (z1 - z0) * (k + .5) / n
        x = [(-kop, L + kop)]
        for g0, g1, h0, h1 in gaten:
            if h0 - r * .4 < z < h1 + r * .4:
                x = [s for u, v in x for s in ((u, min(v, g0)), (max(u, g1), v)) if s[1] - s[0] > .05]
        for u, v in x:
            q0, q1 = a + e * u, a + e * v
            p.cyl((*q0, z), (*q1, z), r, "wood", tone(col, rng.uniform(.90, 1.08)), 9)
            for q, s in ((q0, -1), (q1, 1)):
                p.cyl((*q, z), (*(q + e * s * .012), z), r * .93, "wood", "#e0b880", 9)


def sneeuwdak(p, x0, x1, y0, y1, z, h, rng, uit=.55, dik=.42, seed=1, langs_="x"):
    """A blanket of snow over a gabled roof (its ridge along x), rounded at its edges and hanging over them."""
    f = Part()
    X, Y = (x1 - x0) / 2 + uit, (y1 - y0) / 2 + uit
    nx, ny = 29, 25
    s = h / ((y1 - y0) / 2)
    rs = np.random.default_rng(seed)
    fa = rs.uniform(0, 6.28, 6)
    P = np.zeros((nx, ny, 3))
    for i, u in enumerate(np.linspace(-1, 1, nx)):
        for j, v in enumerate(np.linspace(-1, 1, ny)):
            x, y = u * X, v * (Y + .10 + .05 * math.sin(u * 7 + fa[0]))
            rand = min(1., (1 - abs(u)) * X / .38, (1 - abs(v)) * Y / .45)
            top = dik * math.sqrt(max(0., 1 - (1 - rand) ** 2)) * (1 + .22 * math.sin(u * 5 + fa[1]) * math.sin(v * 4 + fa[2]))
            nok = .22 * math.exp(-(y / .5) ** 2)
            P[i, j] = (x, y, h + (0 - s * abs(y)) - nok + top + .02 - (.12 if abs(v) == 1 else 0))
    f.sheet(P, "stuc", SNEEUW, None, flip=False)
    n = 0
    for v in (-1, 1):                                      # icicles
        for k in range(int(X * 2 / .42)):
            x = -X + .3 + k * .42 + rs.uniform(-.1, .1)
            if rs.random() < .72 and abs(x) < X - .15:
                l = rs.uniform(.12, .46)
                f.cyl((x, v * (Y + .02), h - s * Y + .05), (x, v * (Y + .02), h - s * Y + .02 - l), .035, "gloss", "#cfe8f8", 6, .004)
    p.put(f, [((x0 + x1) / 2, (y0 + y1) / 2, z)], 0. if langs_ == "x" else PI / 2)


def sneeuwhoop(p, x, y, r, h, z=0., sq=1.):
    p.lathe([(r, -.06), (r * .92, h * .28), (r * .66, h * .72), (r * .3, h * .96), (0, h)], "stuc", SNEEUW, 18, (x, y, z), 80, squash=sq)


def sneeuw1():
    """A cabin of round logs under half a metre of snow, a tub that steams, and beside it a hill of snow with a slide of ice."""
    w, d = 12.6, 9.4
    g = Gebouw("Sneeuw1", w, d, 904)
    p, rng = g.p, g.rng
    X0, X1, y0, y1, H = -2.3, 5.5, -8.8, -2.3, 2.75
    rood = "#c8302f"
    # logs, and behind them a lining, so that nothing shines through
    fr = [(1.1, 2.3, 0., 2.2), (3.6, 6.2, .75, 2.0)]        # along the front, from its left end: the door, a broad window
    balkenmuur(p, (X0, y1), (X1, y1), .12, H, fr, rng)
    zij = [(1.7, 3.3, .8, 2.0), (4.0, 5.2, .8, 2.0)]
    for a, b in (((X1, y1), (X1, y0)), ((X0, y0), (X0, y1))):
        balkenmuur(p, a, b, .12, H, zij[:1], rng)
    balkenmuur(p, (X1, y0), (X0, y0), .12, H, [(1.4, 2.8, .8, 2.0), (5.0, 6.4, .8, 2.0)], rng)
    q = Part()
    W = X1 - X0
    slab(q, W, H, "wood", "#6f4a2c", [gat(a - W / 2, b - W / 2, c, e) for a, b, c, e in fr], dik=.12, y=-.02)
    voordeur(q, 1.7 - W / 2, 1.2, .0, 2.2, rood, -.10, licht=False, dubbel=False, trim="#fff3e0")
    a, b, c, e = fr[1]
    raam(q, a - W / 2, b - W / 2, c, e, -.12, "#fff3e0", "roeden", 0, "#8a5a34", None, rng, kans=1.)
    for s in (a - W / 2 - .30, b - W / 2 + .30):           # shutters with a heart
        q.box(s - .27, s + .27, .10, .17, c - .05, e + .05, "wood", rood, .015)
        for t in (-1, 1):
            ell(q, (s + t * .055, .178, 1.50), (.075, .012, .075), "#fff3e0", "paint", 10, 4)
        q.plate(np.array([(-.12, 0), (0, -.17), (.12, 0)]), (), 0, 0, "paint", "#fff3e0") if False else upright(q, np.array([(s - .125, 1.48), (s, 1.28), (s + .125, 1.48)]), (), .185, .01, "paint", "#fff3e0")
    p.put(bak(q), [((X0 + X1) / 2, y1, 0)])
    for (a, b), yaw, gt in ((((X1, y1), (X1, y0)), -PI / 2, zij[:1]), (((X0, y0), (X0, y1)), PI / 2, zij[:1]), (((X1, y0), (X0, y0)), PI, [(1.4, 2.8, .8, 2.0), (5.0, 6.4, .8, 2.0)])):
        a, b = np.array(a), np.array(b)
        L = float(np.linalg.norm(b - a))
        q = Part()
        slab(q, L, H, "wood", "#6f4a2c", [gat(k - L / 2, l - L / 2, m, n) for k, l, m, n in gt], dik=.12, y=-.02)
        for k, l, m, n in gt:
            raam(q, k - L / 2, l - L / 2, m, n, -.12, "#fff3e0", "kruis", 0, "#8a5a34", None, rng, kans=1.)
        m_ = (a + b) / 2
        p.put(bak(q), [(m_[0], m_[1], 0)], yaw)
    # the roof: planks, snow on them, gables of logs at both ends
    h = 2.6
    kapdak(p, X0, X1, y0, y1, H, h, "x", "wood", "#7a5434", "wood", "#8a5a34", .55, .45, "#fff3e0", None, rng, False)
    sneeuwdak(p, X0, X1, y0, y1, H + .12, h + .06, rng, .60, .46, 3)
    # the porch: a roof on two posts with skis on it, a bench with a fur, logs for the stove
    planken(p, X0 - .1, X1 + .1, y1 + .1, -.55, .13, rng, "x")
    g.doos(X0 - .1, X1 + .1, y1, -.55, .13, 0, True)
    p.box(X0 - .1, X1 + .1, -.62, -.52, -.05, .12, "wood", "#7a5434", .01)
    for k in range(4):                                     # stacked logs under the window
        for j in range(7 - k % 2):
            p.cyl((1.55 + j * .24 + (k % 2) * .12, y1 + .20, .24 + k * .205), (1.55 + j * .24 + (k % 2) * .12, y1 + .62, .24 + k * .205), .115, "wood", ("#c89a64", "#b98a5a", "#d6a873")[(j + k) % 3], 9)
    laarzen(p, .15, y1 + .45, .13), laarzen(p, .45, y1 + .5, .13, "#2f7fd0")
    # the tub: staves, hoops, water that glows, a duck
    tx, ty, R = 4.1, -1.15, 1.02
    for k in range(26):
        t = 2 * PI * k / 26
        q = Part()
        q.box(-.115, .115, -.05, .05, 0, .92, "wood", tone(HOUT[k % 4], 1.05), .012)
        p.put(q, [(tx + R * math.cos(t), ty + R * math.sin(t), .13)], t + PI / 2)
    for zz in (.25, .72):
        p.lathe([(R + .055, 0), (R + .065, .03), (R + .055, .06)], "steel", "#9aa2a8", 30, (tx, ty, .13 + zz))
    p.lathe([(R - .04, .80), (0, .80)], "glow", rgb("#58d0ee", .42), 28, (tx, ty, .13))
    for x, y in ((tx - .45, ty + .3), (tx + .4, ty - .35)):
        p.lathe([(.16, 0), (.17, .03), (.05, .09), (0, .1)], "stuc", "#ffffff", 10, (x, y, .92))
    ell(p, (tx + .1, ty + .25, 1.0), (.11, .15, .09), "#ffd23f", "gloss", 12, 8)
    p.ball((tx + .1, ty + .37, 1.12), .075, "gloss", "#ffd23f", 10, 7)
    p.cyl((tx + .1, ty + .43, 1.11), (tx + .1, ty + .50, 1.10), .025, "gloss", "#ff8a2e", 7, .012)
    g.doos(tx - R, tx + R, ty - R, ty + R, 1.05)
    g.plek["Damp0"] = (tx, ty, 1.0)
    # chimney of field stones with a cap of snow
    schoorsteen(p, 3.6, (y0 + y1) / 2 - .5, H + 1.4, H + h + 1.2, "blok", "#a8a29a", .95, .8, 1)
    p.lathe([(.52, 0), (.50, .10), (.25, .20), (0, .22)], "stuc", SNEEUW, 14, (3.6, (y0 + y1) / 2 - .5, H + h + 1.24), 80)
    # the hill of snow with its steps and the slide of ice
    bx0, bx1 = -w / 2, X0 - .35
    n, z1, yb = 9, 3.2, -8.6
    T = .56
    ys = -.9
    for k in range(n):                                     # steps cut into the snow, on the left
        z = z1 * (k + 1) / n
        a, b = ys - T * (k + 1), ys - T * k
        p.box(bx0, bx0 + 1.45, a - .02, b, -DIEP if k else -.4, z, "stuc", tone(SNEEUW, 1. - .03 * (k % 2)), .06)
        p.box(bx0 + .15, bx0 + 1.30, a + .06, b - .06, z, z + .04, "wood", HOUT[k % 4], .012)
        g.doos(bx0, bx0 + 1.45, a, b, z + .04, 0, True)
    yt = ys - T * n
    p.box(bx0, bx1, yb, yt + .02, -DIEP, z1, "stuc", SNEEUW, .10)
    planken(p, bx0 + .1, bx1 - .1, yb + .15, yt - .05, z1 + .06, rng, "x")
    g.doos(bx0, bx1, yb, yt, z1 + .06, 0, True)
    gx = bx1 - .72
    q_ = [(gx, yt - .55, z1 + .42), (gx, yt + .4, z1 + .10), (gx, yt + 1.9, 1.95), (gx, yt + 3.3, 1.0), (gx, -1.6, .42), (gx, -.6, .22), (gx, .3, .16)]
    l = buig(q_, 60)
    goot(p, l, .58, "#8fd4f4", SNEEUW)
    glij(g, l, 20)
    Y = np.linspace(yt, -.35, 14)
    Z = np.interp(Y, l[:, 1], l[:, 2]) - .06
    for a, b, za, zb in zip(Y[:-1], Y[1:], Z[:-1], Z[1:]):
        p.box(gx - .62, bx1, a, b + .02, -DIEP if a < -1.2 else -.3, min(za, zb), "stuc", SNEEUW, 0)
        g.doos(gx - .62, bx1, a, b, min(za, zb), 0, True)
    p.box(bx1 - .05, X0 - .02, y0 - .1, y1 + .05, -DIEP, 2.3, "stuc", SNEEUW, .10)
    for y, r_ in ((y1 - .1, .55), (y1 - 1.5, .5), (y0 + .3, .6)):
        ell(p, (X0 - .22, y, 2.2), (.30, r_, .28), SNEEUW, "stuc", 12, 7)
    g.doos(bx1 - .02, X0 + .02, y0 - .1, y1 + .05, H + .5)
    rail = [(bx0 + .08, yt + .1), (bx0 + .08, yb + .1), (bx1 - .08, yb + .1), (bx1 - .08, yt - .1)]
    touwleuning(p, rail, z1 + .06, rng, .95, 1.4, g)
    for x, y, r, hh in ((bx0 + .4, -.35, .55, .35), (bx1 - .1, -.35, .6, .4), (X1 + .3, -1.3, .8, .5), (X1 + .2, y0 + .3, 1.0, .7), (.9, -.35, .5, .25), (X0 - .2, y1 + .6, .5, .5)):
        sneeuwhoop(p, x, y, r, hh, 0., .8)
    vlaggetje(p, bx0 + .15, yb + .25, z1 + .9, 1.9, ("#e8362f", "#ffffff", "#2f64c0"), .9)
    # a sledge against the wall, a lantern, lights along the edge of the roof
    q = Part()
    for s in (-.24, .24):
        q.pipe(curve([(s, -.55, .04), (s, .45, .04), (s, .66, .14), (s, .70, .30)], 10), .028, "gloss", rood, 6)
        for y in (-.4, .0, .35):
            q.cyl((s, y, .04), (s, y, .24), .018, "gloss", rood, 5)
    for k in range(4):
        q.box(-.30 + k * .155, -.30 + k * .155 + .135, -.55, .52, .24, .27, "wood", "#d8a868", .006)
    p.put(q, [(-1.55, y1 + .42, .30)], R=rotx(1.25))
    looplicht(p, punten([(X0 - .5, y1 + .62, H - .12), (X1 + .5, y1 + .62, H - .12)], .34), .05, ("#ffcf7a", "#ff6f6f", "#8fe0a0", "#8fc8ff"), 6)
    for x in (X0 + .15, X1 - .15):
        p.box(x - .10, x + .10, -.80, -.60, .13, H - .2, "wood", "#7a5434", .02)
    p.box(X0 - .1, X1 + .1, -.80, -.60, H - .24, H - .04, "wood", "#7a5434", .02)
    q = Part()                                             # the snow on the porch roof
    q.box(X0 - .4, X1 + .4, y1 + .1, -.35, H - .04, H + .06, "wood", "#7a5434", .02)
    q.box(X0 - .45, X1 + .45, y1 + .1, -.28, H + .06, H + .40, "stuc", SNEEUW, .14)
    p.put(q)
    g.doos(X0 - .4, X1 + .4, y1, -.35, H + .40, H - .1, True)
    lampion(p, 1.0, -1.5, 2.15, "#ffcf7a", .18, .25)
    g.doos(X0, X1, y0, y1, H + .5)
    g.doos(X0, X1, (y0 + y1) / 2 - 1.8, (y0 + y1) / 2 + 1.8, H + 1.7)
    g.lamp(-.6, -1.4, 2.2, 190., "#ffc070")
    g.lamp(tx, ty, 1.7, 90., "#8fe0ff")
    stoep(g, bx0 - .2, -2.35, ys - .02, ys + 1.3)
    p.box(-4.9, -3.9, -6.0, ys, -1.9, .1, "stuc", SNEEUW, .03), g.doos(-4.9, -3.9, -6.0, ys, .1, 0., True)       # the slot between the steps and the slide
    g.deuren = [(X0 + 1.7, -.55, 1.8, 0.), (bx0 + .77, ys + 1.3, 1.6, 0.), (gx, .3, 1.2, 0.)]
    return g.klaar()


def zomers(maak, naam):
    """The same house where no snow lies: what was snow is grass with flowers, on the roof and on the steps; the icicles are gone. Same boxes, same doors."""
    g = maak()
    g.naam = naam
    p = g.p.pack()
    lum = lambda C: C[:, :3] if C.ndim == 2 else C[:, :, :3].mean(1)
    oud, p.mats["stuc"] = p.mats.get("stuc", []), []
    groen_ = np.array([rgb(c) for c in GRAS])
    rs = np.random.default_rng(77)
    for P, T, N, U, C in oud:
        c = lum(C)
        wit = (c.min(1) > .55) & (c[:, 2] >= c[:, 0])
        if (~wit).any():
            p.mats["stuc"].append([P, T[~wit], N[~wit], None if U is None else U[~wit], C[~wit]])
        if wit.any():
            m = P[T[wit]].mean(1)
            k = ((np.floor(m[:, 0] * 1.7) * 7 + np.floor(m[:, 1] * 1.7) * 3 + np.floor(m[:, 2] * 2.3) * 5).astype(int)) % len(GRAS)
            k = groen_[k].copy()
            k[:, :3] *= (1 + .10 * np.sin(m[:, :1] * 2.1 + m[:, 1:2] * 1.3))
            p.add("turf", P, T[wit], N[wit], None, k)
            A = np.linalg.norm(np.cross(P[T[wit]][:, 1] - P[T[wit]][:, 0], P[T[wit]][:, 2] - P[T[wit]][:, 0]), axis=1) / 2
            op = A * (N[wit].mean(1)[:, 2] > .35) * (m[:, 2] > .5)
            if op.sum() > .5:                              # tufts and flowers where it lies open to the sky
                for q in m[rs.choice(len(m), int(min(90, op.sum() * 1.5)), p=op / op.sum())]:
                    groen(p, (q[0] - .20, q[1] - .20, q[2] - .02), (q[0] + .20, q[1] + .20, q[2] + .14), 5, rs, .13)
                    bloesem(p, (q[0] - .2, q[1] - .2, q[2] + .05), (q[0] + .2, q[1] + .2, q[2] + .18), 2, rs, ("#ffffff", "#ffd23f", "#ff8fc0", "#e8402f"), 1.2)
    if not p.mats["stuc"]:
        del p.mats["stuc"]
    ijs = rgb("#cfe8f8")[:3]
    p.mats["gloss"] = [list(l) for l in p.mats.get("gloss", [])]
    for l in p.mats["gloss"]:
        weg = np.abs(lum(l[4]) - ijs).max(1) < .02
        for i in (1, 2, 3, 4):
            if l[i] is not None:
                l[i] = l[i][~weg]
    return g


def lijst():
    import verre4
    return [("Paal1", paal1), ("Boom1", boom1), ("Iglo", iglo), ("Sneeuw1", sneeuw1), ("Gras1", lambda: zomers(sneeuw1, "Gras1")), ("Gras2", lambda: zomers(verre4.sneeuw2, "Gras2"))]
