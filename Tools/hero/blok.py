"""He as a figure of blocks, for the island of blocks (IslandBlokMens.cpp): the same nine heads, nine sets of clothes and ten hats as in his wardrobe, cut out of blocks.
Everything here is our own drawing: he keeps his own bones and his own size, so he bends his elbows and his knees, has hands with a thumb, shoes with a toe, a nose, ears and hair in lumps.

    blender -b --factory-startup --python Tools/hero/blok.py -- [--only head_short,hat_cap] [--look] [--out Art/Hero]      writes blok<part>_* and blok.json, the list for Tools/ImportHero.py

A piece is a box with soft edges that follows one bone. The dyes are those of his own clothes (paint.py): a head has skin A and hair B, clothes A, B, shoes C and skin D, a hat A and B.
Its pattern is made of little squares of a thirty-second of a metre, half as big as those of the blocks he walks on."""
import json
import math
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
from geo import rx, ry, rz, unit  # noqa: E402
from paint import Mat, dab  # noqa: E402
from rig import BI, NB, SIDES  # noqa: E402

PX = 1 / 32
VOOR, ACHTER, LINKS, RECHTS, BOVEN, ONDER = range(6)         # the sides of a box: front (he looks at -y), back, his left (+x), his right, top, bottom
KIN, MIDY, RAND = 0.955, 0.009, 8.7                                       # the underside of his head, its middle from front to back, and how high his hair reaches under a hat
DONKER, WIT = (.13, .12, .14), (.97, .97, .95)


def huts(*k):
    """A number between 0 and 1 for a little square, always the same."""
    h = np.zeros(np.broadcast(*k).shape, np.uint64) + np.uint64(1469598103934665603)
    for a in k:
        h = (h ^ (np.asarray(a).astype(np.int64).astype(np.uint64) + np.uint64(0x9E3779B9))) * np.uint64(1099511628211)
        h ^= h >> np.uint64(29)
    return (h >> np.uint64(11)).astype(np.float64) / float(1 << 53)


class Verf:
    """How a box is painted. gebied: the dye. extra: a list of (where, colour, dye); where(k, i, j, n, m) says which squares: side, column from the left as you look at it, row from below, how many of both."""

    def __init__(self, gebied=None, rgb=(1, 1, 1), ruis=.055, extra=(), rough=.82, metal=0., rand=.05, vacht=None):
        self.vacht = vacht
        self.gebied, self.rgb, self.ruis, self.extra, self.rough, self.metal, self.rand = gebied, rgb, ruis, tuple(extra), rough, metal, rand

    def met(self, *extra, **k):
        v = Verf(self.gebied, self.rgb, self.ruis, self.extra + extra, self.rough, self.metal, self.rand, self.vacht)
        for a, b in k.items():
            setattr(v, a, b)
        return v


class Blokker:
    BI, NB = BI, NB

    def __init__(self, A, rig):
        self.A, self.rig, self.n, self.hoed = A, rig, 0, False      # hoed: he wears something on his head; what would stick out above its rim is left out

    def doos(self, c, maat, bot, verf, R=None, rand=.010, vlag=0., taps=0.):
        """A box: its middle, its size (to his left, from front to back, up), the bone, the paint, how it is turned. taps: how much narrower it is at the top."""
        c, h, R = np.asarray(c, float), np.asarray(maat, float) / 2, np.eye(3) if R is None else np.asarray(R, float)
        b = min(rand, h.min() * .8)
        self.n += 1
        V, N, at = [], [], {}
        for a in range(3):
            for s in (-1, 1):
                for t in (-1, 1):
                    for u in (-1, 1):
                        g = [0, 0, 0]
                        g[a], g[(a + 1) % 3], g[(a + 2) % 3] = s, t, u
                        p = np.array(g) * (h - b)
                        p[a] = s * h[a]
                        n = np.zeros(3)
                        n[a] = s
                        at[(a, tuple(g))] = len(V)
                        V.append(p)
                        N.append(n)
        V, N = np.array(V), np.array(N)
        T = []

        def vlak(*p):
            """A face, turned outward."""
            q = V[list(p)]
            n = np.cross(q[1] - q[0], q[2] - q[0])
            if np.dot(n, N[list(p)].sum(0)) < 0:
                p = p[::-1]
            T.extend([(p[0], p[i], p[i + 1]) for i in range(1, len(p) - 1)])
        for a in range(3):
            e, f = (a + 1) % 3, (a + 2) % 3

            def g_(s, t, u, a=a, e=e, f=f):
                g = [0, 0, 0]
                g[a], g[e], g[f] = s, t, u
                return tuple(g)
            for s in (-1, 1):
                vlak(*[at[(a, g_(s, t, u))] for t, u in ((-1, -1), (1, -1), (1, 1), (-1, 1))])
            for t in (-1, 1):                               # the edges along the third axis f, between a side of a and one of e
                for s in (-1, 1):
                    vlak(at[(a, g_(s, t, -1))], at[(a, g_(s, t, 1))], at[(e, g_(s, t, 1))], at[(e, g_(s, t, -1))])
        for x in (-1, 1):
            for y in (-1, 1):
                for z in (-1, 1):
                    vlak(*[at[(a, (x, y, z))] for a in range(3)])
        if taps:
            k = 1 - taps * (V[:, 2] / h[2] * .5 + .5)
            V[:, :2] *= k[:, None]
        W = np.zeros((len(V), self.NB))
        W[:, self.BI[bot]] = 1
        self.A.skin(V @ R.T + c, np.array(T), W, self.mat(c, h, R, verf, self.n), N=N @ R.T, flag=vlag)
        self.A.pieces[-1]["R"] = R
        return self.A.pieces[-1]

    def doos2(self, c, maat, gewicht, verf, **k):
        """The same for a box that hangs on more than one bone: gewicht(V) gives a list of (bone, how much per point)."""
        p = self.doos(c, maat, "head", verf, **k)
        p["W"][:] = 0
        for b, w in gewicht(p["V"]):
            p["W"][:, BI[b]] += w
        return p

    @staticmethod
    def mat(c, h, R, verf, nr):
        n = np.maximum(1, np.round(2 * h / PX)).astype(int)
        c32, R32 = np.float32(c), np.float32(R)

        def detail(P, N, o):
            q = (P - c32) @ R32
            ver = np.stack([h[a] - np.abs(q[:, a]) for a in range(3)], 1)
            as_ = np.argmin(ver - 1e-4 * np.abs(N @ R32), 1)
            t = q[np.arange(len(q)), as_] > 0
            kant = np.choose(as_, [np.where(t, LINKS, RECHTS), np.where(t, ACHTER, VOOR), np.where(t, BOVEN, ONDER)])
            v = [np.clip(np.floor((q[:, a] / (2 * h[a]) + .5) * n[a]), 0, n[a] - 1).astype(int) for a in range(3)]
            i = np.choose(kant, [v[0], n[0] - 1 - v[0], v[1], n[1] - 1 - v[1], v[0], v[0]])          # column from the left as somebody sees it who stands before that side (his right hand is at our left)
            j = np.choose(kant, [v[2], v[2], v[2], v[2], v[1], v[1]])
            nn, mm = np.array([n[0], n[0], n[1], n[1], n[0], n[0]])[kant], np.array([n[2], n[2], n[2], n[2], n[1], n[1]])[kant]
            o["rough"][:], o["metal"][:] = verf.rough, verf.metal
            if verf.vacht is not None:                       # the colour of a real coat, asked once for every little square
                m = np.stack([((v[a] + .5) / n[a] - .5) * 2 * h[a] for a in range(3)], 1)
                m[np.arange(len(q)), as_] = np.where(t, 1, -1) * h[as_]
                o["rgb"][:] = verf.vacht(np.float32(m @ R32.T + c32))
            for waar, rgb, gebied in verf.extra:
                m = np.broadcast_to(waar(kant, i, j, nn, mm), (len(q),))
                dab(o, np.flatnonzero(m), rgb, region=gebied)
            # Every square a little lighter or darker, the lowest row darker and the top one lighter: so a block is drawn.
            l = 1 + verf.ruis * (2 * huts(kant, i, j, np.full(len(q), nr)) - 1)
            l = l * np.where((kant < 4) & (j == 0) & (mm > 2), 1 - verf.rand, 1) * np.where((kant < 4) & (j == mm - 1) & (mm > 2), 1 + verf.rand * .6, 1)
            o["rgb"] *= l[:, None]
        return Mat(verf.rgb, verf.rough, verf.metal, verf.gebied, detail=detail, grain=0., wash=0.)

    # ------------------------------------------------ places on him
    def kop(self, x0, x1, y0, y1, z0, z1, verf, bot="head", R=None, rand=.010, vlag=0., taps=0.):
        """On his head, in little squares: to his left, from front to back (his face is at -4.8), up from his chin (0 to 10)."""
        if vlag and self.hoed:
            if z0 > RAND - .4 or (R is not None and z1 > RAND + .6):
                return None
            z1 = min(z1, RAND)
        a, b = np.array([x0, y0, z0]) * PX, np.array([x1, y1, z1]) * PX
        return self.doos((a + b) / 2 + [0, MIDY, KIN], b - a, bot, verf, R, rand, vlag, taps)

    def beide(self, x0, x1, y0, y1, z0, z1, verf, R=None, **k):
        for s in (1, -1):
            r = None if R is None else (R if s > 0 else np.diag([-1, 1, 1]) @ R @ np.diag([-1, 1, 1]))
            self.kop(min(s * x0, s * x1), max(s * x0, s * x1), y0, y1, z0, z1, verf, R=r, **k)

    def lid(self, deel, e, c, maat, verf, bot=None, **k):
        """On an arm or a leg that hangs straight down: from its joint, in metres (to his left, back, up)."""
        J = {"uarm": "shoulder", "farm": "elbow", "hand": "wrist", "thigh": "hip", "shin": "knee"}[deel]
        F = np.asarray(self.rig.F[deel + "_" + e], float)
        s = 1 if e == "l" else -1
        c = np.array([c[0] * s, c[1], c[2]])
        return self.doos(self.rig.J[J + "_" + e] + F @ c, maat, bot or deel + "_" + e, verf, F, **k)


def uitslaan(pieces, margin):
    """The six sides of every box side by side on one sheet: all at the same scale, in rows. (In the place of asset.unwrap: that takes half a minute to fit hundreds of little boxes.)"""
    vlak = []
    for n, p in enumerate(pieces):
        q = p["V"] @ p.get("R", np.eye(3))
        t = q[p["tri"]]
        k = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0])
        a = np.argmax(np.abs(k), 1)
        kant = a * 2 + (k[np.arange(len(k)), a] > 0)
        for s in range(6):
            i = np.flatnonzero(kant == s)
            if len(i):
                uv = np.delete(t[i], s // 2, 2)
                if s % 2:
                    uv = uv * [-1, 1]
                lo = uv.reshape(-1, 2).min(0)
                vlak.append((n, i, uv - lo, uv.reshape(-1, 2).max(0) - lo))
    vlak = [(n, i, uv[:, :, ::-1], m[::-1]) if m[1] > m[0] else (n, i, uv, m) for n, i, uv, m in vlak]
    vlak.sort(key=lambda v: -v[3][1])

    def leg(schaal):
        at, x, y, hoog = [], margin, margin, 0.
        for _, _, _, m in vlak:
            w, h = m[0] * schaal, m[1] * schaal
            if x + w + margin > 1:
                x, y, hoog = margin, y + hoog + margin, 0.
            if x + w + margin > 1 or y + h + margin > 1:
                return None
            at.append((x, y))
            x, hoog = x + w + margin, max(hoog, h)
        return at
    lo, hi = .01, 40.
    for _ in range(40):
        mid = (lo + hi) / 2
        lo, hi = (mid, hi) if leg(mid) else (lo, mid)
    uit = [np.zeros((len(p["tri"]), 3, 2)) for p in pieces]
    for (n, i, uv, _), at in zip(vlak, leg(lo)):
        uit[n][i] = uv * lo + at
    return uit


# ================================================================ heads
HUID = Verf("A", ruis=.022, rough=.62, rand=.025)
HAAR = Verf("B", ruis=.13, rough=.60, rand=.08)
STREEP = HAAR.met((lambda k, i, j, n, m: (k < 4) & (i % 3 == 1), (.90, .90, .92), "B"), (lambda k, i, j, n, m: (k == 4) & (huts(i, j, i * 0) > .72), (1., 1., 1.), "B"))


def gezicht(B, ogen):
    """The head itself: skin, ears, nose, mouth, and eyes that look and blink."""
    k, d = B.kop, B.doos
    blos = lambda s, i, j, n, m: (s == VOOR) & ((i <= 1) | (i >= n - 2)) & (j == 2)  # noqa: E731
    k(-5.05, 5.05, -4.8, 5.0, 0, 9.85, HUID.met((blos, (1., .80, .77), "A")), rand=.030)
    d((0, .014, .943), (.092, .092, .060), "neckmid", HUID)
    B.beide(4.85, 5.85, -.7, 1.4, 3.7, 6.1, HUID.met((lambda s, i, j, n, m: (s < 4) & (j == 1), (1., .82, .78), "A")), rand=.007)
    voor = MIDY - 4.8 * PX
    d((0, voor - .009, 1.083), (.036, .026, .028), "head", HUID.met(rgb=(1., .93, .90)), rand=.006)
    c = B.rig.eyes
    for e, s in SIDES:
        x, z = s * .058, 1.129
        mid = c[0] if s > 0 else c[1]
        d((x, voor + .001, z), (.058, .006, .058), "head", Verf(None, WIT, .0, rough=.25, rand=0.), rand=.002)
        # The iris goes along with his eye for a good half: so it slides over the white and never off it.
        kijk = lambda V, e=e: [("eye_" + e, np.full(len(V), .55)), ("head", np.full(len(V), .45))]  # noqa: E731
        B.doos2((x, voor - .0030, z - .003), (.037, .006, .046), kijk, Verf(None, ogen, .0, rough=.18, rand=0., extra=[(lambda k_, i, j, n, m: (k_ == VOOR) & (j == 0), tuple(min(1, a * 1.9 + .08) for a in ogen), None)]), rand=.002)
        B.doos2((x, voor - .0052, z - .001), (.021, .005, .027), kijk, Verf(None, (.03, .03, .04), .0, rough=.15, rand=0.), rand=.0015)
        B.doos2((x - .010, voor - .0068, z + .011), (.012, .004, .012), kijk, Verf(None, (1, 1, 1), .0, rough=.1, rand=0.), rand=.001)
        # The lids: pieces of a barrel round the middle of his eye, folded away inside his head until he blinks.
        op, neer = B.rig.lid
        for bot, van, tot, r in (("lidu_" + e, -13. + op, 62. + op, .0700), ("lidd_" + e, -62. - neer, -11. - neer, .0695)):
            hoek = np.radians(np.linspace(van, tot, 9))
            P = np.array([(x + sx * .0315, mid[1] - r * math.cos(a), mid[2] + .003 + r * math.sin(a)) for a in hoek for sx in (-1, 1)])
            Nn = np.array([(0, -math.cos(a), math.sin(a)) for a in hoek for sx in (-1, 1)])
            q = np.arange(8) * 2
            T = np.concatenate([np.stack([q, q + 1, q + 3], 1), np.stack([q, q + 3, q + 2], 1)])
            W = np.zeros((len(P), NB))
            W[:, BI[bot]] = 1
            rand = van if bot[3] == "u" else None

            def wimper(P_, N_, o, rand=rand, mid=mid):
                if rand is not None:
                    a = np.degrees(np.arctan2(P_[:, 2] - mid[2] - .003, mid[1] - P_[:, 1]))
                    dab(o, np.flatnonzero(a < rand + 6), DONKER, region=None)
            B.A.skin(P, T, W, Mat((1., .93, .90), .62, 0., "A", detail=wimper, grain=0., wash=0.), N=Nn)
        d((s * .052, voor - .005, 1.190), (.038, .012, .015), "brow_" + e, HAAR.met(rgb=(.78, .78, .80), rand=0.), rand=.004)
        d((s * .080, voor - .005, 1.183), (.024, .012, .015), "brow_" + e, HAAR.met(rgb=(.78, .78, .80), rand=0.), rand=.004)
    lach = Verf(None, (.50, .13, .12), .0, rand=0., rough=.45)
    # His smile in steps: low in the middle, and the corners up; the middle goes down with his jaw when he talks or laughs.
    B.doos2((0, voor - .003, 1.033), (.050, .010, .014), lambda V: [("jaw", .8 * (V[:, 2] < 1.033)), ("head", 1 - .8 * (V[:, 2] < 1.033))], lach, rand=.003)
    for e, s in SIDES:
        B.doos2((s * .033, voor - .003, 1.040), (.020, .010, .014), lambda V, e=e: [("smile_" + e, np.full(len(V), 1.))], lach, rand=.003)
        d((s * .047, voor - .003, 1.050), (.014, .010, .016), "smile_" + e, lach, rand=.003)


def h_short(B):
    k = lambda *a, **q: B.kop(*a, STREEP, vlag=1., **q)  # noqa: E731
    k(-5.4, 5.4, -4.3, 5.5, 9.0, 11.0)
    k(-3.4, 3.8, -1.8, 3.4, 10.4, 12.0)
    k(-5.4, 5.4, 3.7, 6.0, 3.2, 9.6)
    k(-4.2, 4.2, 4.0, 5.7, 1.7, 3.6)
    B.beide(4.4, 5.8, -1.4, 4.4, 5.6, 9.6, STREEP, vlag=1.)
    B.beide(4.6, 5.6, -3.4, -1.2, 7.2, 9.6, STREEP, vlag=1.)
    k(-5.6, -2.2, -5.9, -3.6, 8.0, 10.9)
    k(-2.4, 1.0, -6.4, -3.6, 8.7, 11.7)
    k(.8, 3.5, -6.0, -3.6, 8.3, 11.3)
    k(3.3, 5.6, -5.6, -3.6, 7.8, 10.7)
    k(.6, 2.4, 1.0, 2.8, 11.4, 13.0, R=ry(14) @ rx(-12))


def h_curly(B):
    r = np.random.RandomState(7)
    k = lambda *a, **q: B.kop(*a, HAAR, vlag=1., **q)  # noqa: E731
    k(-5.3, 5.3, -4.4, 5.6, 8.8, 10.6)
    k(-5.3, 5.3, 3.8, 5.8, 3.0, 9.6)
    B.beide(4.4, 5.7, -1.4, 4.4, 5.6, 9.6, HAAR, vlag=1.)

    def krul(x, y, z, m):
        B.kop(x - m, x + m, y - m, y + m, z - m, z + m, HAAR, vlag=1., R=rz(r.uniform(-24, 24)) @ rx(r.uniform(-18, 18)), rand=.016)
    for x in np.arange(-4.6, 4.8, 2.3):
        for y in np.arange(-4.2, 5.4, 2.4):
            krul(x + r.uniform(-.4, .4), y + r.uniform(-.4, .4), 10.9 + r.uniform(-.3, .9) - .05 * (x * x + (y - .5) ** 2) * .5, r.uniform(1.15, 1.55))
    for x in np.arange(-4.8, 5, 2.4):
        krul(x, -5.0 + r.uniform(-.3, .3), 9.4 + r.uniform(-.5, .5), r.uniform(1.0, 1.35))
        for z in (3.6, 6.0, 8.4):
            krul(x + r.uniform(-.3, .3), 5.8 + r.uniform(-.2, .4), z + r.uniform(-.4, .4), r.uniform(1.1, 1.45))
    for s in (-1, 1):
        for y in (-1.4, 1.0, 3.6):
            for z in (6.2, 8.5):
                krul(s * (5.7 + r.uniform(-.1, .4)), y + r.uniform(-.3, .3), z + r.uniform(-.4, .4), r.uniform(1.0, 1.35))


def h_spiky(B):
    k = lambda *a, **q: B.kop(*a, STREEP, vlag=1., **q)  # noqa: E731
    k(-5.3, 5.3, -4.9, 5.5, 8.8, 10.4)
    k(-5.3, 5.3, 4.0, 5.7, 3.4, 9.4)
    B.beide(4.5, 5.5, -1.6, 4.4, 5.8, 9.4, STREEP, vlag=1.)
    r = np.random.RandomState(3)
    for a, x in enumerate((-4.2, -1.45, 1.3, 4.05)):
        for b, y in enumerate((-4.2, -1.6, 1.2, 4.0)):
            hoog = 2.6 + 1.1 * ((a + b) % 2) + r.uniform(-.2, .5) - .10 * abs(x) - .18 * max(0, y)
            B.kop(x - 1.1, x + 1.1, y - 1.1, y + 1.1, 9.6, 9.6 + hoog, STREEP, vlag=1., R=ry(x * 5.5) @ rx(16 - y * 3.), taps=.42)


def h_wavy(B):
    k = lambda *a, **q: B.kop(*a, STREEP, vlag=1., **q)  # noqa: E731
    k(-5.4, 5.4, -4.4, 5.6, 9.0, 11.0)
    k(-3.6, 4.4, -2.0, 3.8, 10.6, 11.8)
    k(-5.7, .4, -6.0, -3.8, 8.6, 11.1)
    k(.2, 5.7, -5.6, -3.8, 8.0, 10.7)
    k(-5.4, 5.4, 4.2, 6.6, 2.6, 9.6)
    for s in (1, -1):
        for y0, y1, z0, x1 in ((-3.4, -1.0, 1.4, 6.1), (-1.2, 1.8, -.8, 6.5), (1.6, 5.0, -1.8, 6.2)):
            B.kop(min(s * 4.7, s * x1), max(s * 4.7, s * x1), y0, y1, z0, 9.9, STREEP, vlag=1.)
    B.kop(-5.0, 5.0, 3.6, 6.3, -2.4, 3.2, STREEP, bot="back1", vlag=1.)
    for x0, x1, z0 in ((-4.4, -1.6, -5.4), (-1.8, 1.6, -6.4), (1.4, 4.4, -5.0)):
        B.kop(x0, x1, 3.5, 5.7, z0, -1.8, STREEP, bot="back2", vlag=1.)


def strak(B):
    """Combed back, close to the head."""
    k = lambda *a, **q: B.kop(*a, STREEP, vlag=1., **q)  # noqa: E731
    k(-5.35, 5.35, -4.9, 5.5, 9.0, 10.8)
    k(-5.35, 5.35, 3.6, 5.7, 3.4, 9.4)
    B.beide(4.5, 5.6, -2.0, 4.4, 5.6, 9.4, STREEP, vlag=1.)


def keten(B, punten, botten, dik, verf=STREEP, om=None):
    """Lumps along a string of points: a tail, a plait."""
    for n, (a, b) in enumerate(zip(punten[:-1], punten[1:])):
        d = unit(b - a)
        y = unit(np.cross(d, (1., 0, 0)))
        R = np.stack([np.cross(y, -d), y, -d], 1)
        R[:, 0] = np.cross(R[:, 1], R[:, 2])
        B.doos((a + b) / 2, (dik[n], dik[n], np.linalg.norm(b - a) * 1.12), botten[n], verf, R, vlag=1., rand=.012)


def h_ponytail(B):
    strak(B)
    k = lambda *a, **q: B.kop(*a, STREEP, vlag=1., **q)  # noqa: E731
    k(-5.5, -1.6, -5.7, -3.9, 8.3, 10.6)
    k(-1.8, 2.4, -6.1, -3.9, 8.9, 11.2)
    k(2.2, 5.5, -5.6, -3.9, 8.1, 10.4)
    T = [np.asarray(p, float) for p in B.rig.chains["tail"]]
    B.doos(T[0] + [0, .012, .006], (.074, .040, .074), "tail1", Verf("D", ruis=.03), R=rx(-24), vlag=1.)
    P = [T[0] + [0, .02, .01], T[1] + [0, .012, .008], T[2] + [0, .012, 0], T[3], T[3] + [0, -.012, -.075]]
    keten(B, P, ["tail1", "tail2", "tail3", "tail3"], (.100, .124, .108, .074))


def h_plaits(B):
    strak(B)
    B.kop(-5.5, -.2, -5.7, -3.9, 8.4, 10.7, STREEP, vlag=1.)
    B.kop(.2, 5.5, -5.7, -3.9, 8.4, 10.7, STREEP, vlag=1.)
    for e, s in SIDES:
        q = [np.asarray(p, float) for p in B.rig.chains["plait_" + e]]
        q[0] = np.array([s * .178, .050, 1.105])
        a, b, c = q[0], (q[0] + q[1]) / 2 + [s * .012, 0, 0], q[1] + [s * .016, 0, 0]
        dd, ee = (c + q[2]) / 2, np.asarray(q[2]) + [0, 0, .008]
        keten(B, [a, b, c, dd, ee], ["plait1_" + e, "plait1_" + e, "plait2_" + e, "plait2_" + e], (.078, .066, .074, .060))
        B.doos(ee + [0, 0, -.004], (.050, .050, .026), "plait2_" + e, Verf("D", ruis=.03), vlag=1.)
        B.doos(ee + [0, 0, -.036], (.062, .062, .046), "plait2_" + e, STREEP, vlag=1.)


def h_afro(B):
    v = HAAR.met(ruis=.24)
    k = lambda *a, **q: B.kop(*a, v, vlag=1., **q)  # noqa: E731
    k(-6.4, 6.4, -5.8, 6.6, 8.6, 13.4, rand=.040)
    k(-7.2, 7.2, -3.6, 7.2, 5.4, 12.2, rand=.045)
    k(-5.0, 5.0, -4.6, 5.4, 12.0, 14.6, rand=.040)
    k(-5.8, 5.8, 3.6, 7.8, 3.0, 10.4, rand=.040)
    k(-6.8, 6.8, -5.2, 0, 9.4, 12.4, rand=.040)


def h_buzz(B):
    v = HAAR.met(ruis=.20, rough=.85)
    k = lambda *a, **q: B.kop(*a, v, vlag=1., rand=.016, **q)  # noqa: E731
    k(-5.25, 5.25, -5.0, 5.2, 8.6, 10.25)
    k(-5.25, 5.25, 3.0, 5.25, 3.8, 9.0)
    B.beide(4.4, 5.25, -1.4, 4.0, 6.2, 9.0, v, vlag=1., rand=.010)
    B.beide(4.4, 5.25, -3.2, -1.2, 7.6, 9.0, v, vlag=1., rand=.010)


def h_bob(B):
    k = lambda *a, **q: B.kop(*a, STREEP, vlag=1., **q)  # noqa: E731
    k(-5.7, 5.7, -4.4, 5.8, 9.0, 11.2, rand=.016)
    for n, x in enumerate((-4.45, -2.2, 0., 2.2, 4.45)):
        k(x - 1.2, x + 1.2, -6.0, -3.8, 7.7 + .25 * (n % 2), 10.6)
    k(-5.8, 5.8, 3.8, 6.4, .4, 9.9)
    B.beide(4.7, 6.3, -3.8, -.6, 1.6, 9.9, STREEP, vlag=1.)
    B.beide(4.7, 6.5, -.8, 5.2, .2, 9.9, STREEP, vlag=1.)


HAREN = dict(short=h_short, curly=h_curly, spiky=h_spiky, wavy=h_wavy, ponytail=h_ponytail, plaits=h_plaits, afro=h_afro, buzz=h_buzz, bob=h_bob)


def maak_kop(B, n, bron):
    gezicht(B, bron[2] if len(bron) > 2 else (.25, .15, .08))
    HAREN[n](B)


# ================================================================ clothes
A_, B_, C_, D_ = Verf("A"), Verf("B"), Verf("C", ruis=.04), Verf("D", ruis=.022, rough=.62, rand=.025)
ZOOL = Verf(None, WIT, .03)


def ring(rij, rgb, gebied, van=None):
    """Whole rows round a limb."""
    rij = (rij,) if isinstance(rij, int) else rij
    return (lambda k, i, j, n, m: (k < 4) & np.isin(j, [r % 64 if r >= 0 else -1 for r in rij] + ([] if van is None else [])), rgb, gebied)


def bovenrij(q, rgb, gebied):
    """The q rows at the top."""
    return (lambda k, i, j, n, m: ((k < 4) & (j >= m - q)) | (k == BOVEN), rgb, gebied)


def onderrij(q, rgb, gebied):
    return (lambda k, i, j, n, m: ((k < 4) & (j < q)) | (k == ONDER), rgb, gebied)


def plaat(kant, x, y, rijen, kleuren):
    """A little drawing on one side: rows of characters from the top down, with its lower left square at x (counted from the middle) and y."""
    out = []
    for teken, (rgb, gebied) in kleuren.items():
        vakjes = {(c, len(rijen) - 1 - r) for r, rij in enumerate(rijen) for c, t in enumerate(rij) if t == teken}
        w = max(len(r) for r in rijen)

        def waar(k, i, j, n, m, vakjes=vakjes, w=w):
            u, v = i - (n - w) // 2 - x, j - y
            raak = np.zeros(np.shape(i), bool)
            for a, b in vakjes:
                raak |= (u == a) & (v == b)
            return (k == kant) & raak
        out.append((waar, rgb, gebied))
    return out


def romp(B, borst, buik, heup, dik=0.):
    """Chest, belly and hips."""
    d = B.doos
    d((0, .012, .846), (.214 + dik, .164 + dik, .168 + dik * .5), "chest", borst, rand=.014)
    d((0, .009, .722), (.204 + dik, .156 + dik, .118), "spine", buik, rand=.012)
    d((0, .006, .620), (.226 + dik, .162 + dik, .118), "pelvis", heup, rand=.014)


def armen(B, mouw, onder, hand, dik=0., halve=None, handschoen=None):
    """mouw: the upper arm; onder: the forearm; halve: a short sleeve ends here (metres from the shoulder), below it is skin."""
    for e, s in SIDES:
        lid = B.lid
        if halve:
            lid("uarm", e, (0, 0, -.090), (.070, .074, .196), D_, rand=.010)
            lid("uarm", e, (0, 0, .026 - (halve + .026) / 2 - .000), (.092 + dik, .098 + dik, halve + .026), mouw, rand=.012)
        else:
            lid("uarm", e, (0, 0, -.077), (.092 + dik, .098 + dik, .206), mouw, rand=.012)
        lid("farm", e, (0, 0, -.074), (.074 + (0 if onder is D_ else .006 + dik), .078 + (0 if onder is D_ else .006 + dik), .164), onder, rand=.011)
        g = 0. if handschoen is None else .006
        lid("hand", e, (0, -.002, -.036), (.054 + g, .084 + g, .082 + g), hand, rand=.010)
        lid("hand", e, (0, .002, -.088), (.050 + g, .080 + g, .040), hand, bot="mi1_" + e, rand=.008)
        lid("hand", e, (-.002, .002, -.116), (.046 + g, .076 + g, .034), hand, bot="mi2_" + e, rand=.010)
        lid("hand", e, (-.012, -.050, -.052), (.034 + g, .036 + g, .062 + g), hand, bot="th1_" + e, rand=.009)


def benen(B, dij, scheen, dik=0., korte=None, bloot=False):
    for e, s in SIDES:
        if korte:                                            # short trousers: bare from here on
            B.lid("thigh", e, (0, 0, -.140), (.082, .088, .256), D_, rand=.010)
            B.lid("thigh", e, (0, 0, .020 - (korte + .020) / 2), (.110 + dik, .124 + dik, korte + .020), dij, rand=.012)
        else:
            B.lid("thigh", e, (0, 0, -.122), (.110 + dik, .120 + dik, .286), dij, rand=.012)
        w = .082 if bloot else .104 + dik
        B.lid("shin", e, (0, .002, -.104), (w, w + .006, .226), scheen, rand=.011)


def schoen(B, verf, zool=ZOOL, hoog=None, neus=None, blote=False):
    """A shoe: heel and instep on the foot, the toe on its own bone; hoog: a boot, so far up his shin."""
    J = B.rig.J
    for e, s in SIDES:
        x = J["ankle_" + e][0] + s * .002
        w = .110 if not blote else .092
        B.doos((x, .006, .052), (w, .126, .072), "foot_" + e, verf, rand=.012)
        B.doos((x, -.092, .043), (w + .004, .082, .054), "toe_" + e, neus or verf, rand=.014)
        if zool is not None:
            B.doos((x, .006, .010), (w + .008, .134, .020), "foot_" + e, zool, rand=.005)
            B.doos((x, -.093, .010), (w + .012, .090, .020), "toe_" + e, zool, rand=.005)
        if hoog:
            B.lid("shin", e, (0, .002, -.215 + hoog / 2 - .012), (.108, .114, hoog), verf, rand=.012)


VETER = (lambda k, i, j, n, m: (k == BOVEN) & (i > 0) & (i < n - 1) & (j % 2 == 0), WIT, None)
STER = ["..#..", "#####", ".###.", ".#.#."]


def hoodie(B):
    zak = (lambda k, i, j, n, m: (k == VOOR) & (i > 0) & (i < n - 1) & (j < 2), (.84, .84, .84), "A")
    koord = (lambda k, i, j, n, m: (k == VOOR) & ((i == 2) | (i == n - 3)) & (j >= m - 3), WIT, None)
    rits = (lambda k, i, j, n, m: (k == VOOR) & (i == n // 2) & (j < m - 1), (.80, .80, .80), "A")
    romp(B, A_.met(koord, rits), A_.met(zak), A_.met(onderrij(2, (1, 1, 1), "B")))
    B.doos((0, .090, .925), (.186, .066, .086), "chest", A_.met(ruis=.08), rand=.022)
    B.doos((0, .020, .936), (.172, .150, .034), "chest", A_, rand=.012)
    manchet = onderrij(1, (.80, .80, .80), "A")
    armen(B, A_, A_.met(manchet), D_)
    knie = (lambda k, i, j, n, m: (k == VOOR) & (i > 0) & (i < n - 1) & (j >= m - 3), (1.12, 1.12, 1.12), "B")
    naad = (lambda k, i, j, n, m: ((k == LINKS) | (k == RECHTS)) & (i == n // 2), (.82, .82, .84), "B")
    benen(B, B_.met(naad), B_.met(naad, knie, onderrij(1, (1.25, 1.25, 1.25), "B")))
    schoen(B, C_.met(VETER), neus=C_.met((lambda k, i, j, n, m: k == VOOR, WIT, None)))


def tee(B):
    zon = plaat(VOOR, 0, 1, [".#.#.", "#####", ".###.", "#####", ".#.#."], {"#": ((1., .80, .16), None)})
    romp(B, A_.met(*zon), A_, B_)
    armen(B, A_.met(onderrij(1, WIT, None)), D_, D_, halve=.096)
    benen(B, B_.met((lambda k, i, j, n, m: ((k == LINKS) | (k == RECHTS)) & (i == n // 2), WIT, None)), D_.met(onderrij(3, WIT, None), ring(1, (1, 1, 1), "A")), korte=.196, bloot=True)
    schoen(B, C_.met(VETER))


def racing(B):
    blokjes = (lambda k, i, j, n, m: (k < 4) & (j >= m - 2) & ((i + j) % 2 == 0), DONKER, None)
    band = (lambda k, i, j, n, m: (k < 4) & (j >= m - 2), WIT, "B")
    streep = (lambda k, i, j, n, m: ((k == LINKS) | (k == RECHTS)) & (np.abs(2 * i + 1 - n) <= 1), (1, 1, 1), "B")
    romp(B, A_.met((lambda k, i, j, n, m: (k == VOOR) & (i == n // 2), (.86, .86, .86), "A"), *plaat(ACHTER, 0, 1, STER, {"#": ((1, 1, 1), "B")})), A_.met(band, blokjes), A_)
    B.doos((0, .016, .936), (.146, .136, .034), "chest", B_, rand=.010)
    zwart = Verf(None, DONKER, .06)
    armen(B, A_.met(streep), A_.met(streep), zwart, handschoen=1)
    benen(B, A_.met(streep), A_.met(streep, (lambda k, i, j, n, m: (k == VOOR) & (j >= m - 2), DONKER, None)))
    schoen(B, C_.met(VETER), hoog=.060)


def pilot(B):
    rits = (lambda k, i, j, n, m: (k == VOOR) & (i == n // 2), (.86, .80, .62), None)
    zak = (lambda k, i, j, n, m: (k == VOOR) & ((i == 1) | (i == 2) | (i == n - 2) | (i == n - 3)) & (j == 1), (.74, .74, .74), "A")
    romp(B, A_.met(rits, zak, *plaat(LINKS, 0, 1, ["##", "##"], {"#": ((.95, .72, .16), None)})), A_.met(rits, onderrij(1, (.74, .74, .74), "A")), B_.met(bovenrij(1, (.24, .15, .09), None)), dik=.010)
    bont = Verf(None, (.93, .87, .74), .14)
    B.doos((0, .080, .934), (.206, .062, .062), "chest", bont, rand=.018)
    for s in (1, -1):
        B.doos((s * .072, -.022, .930), (.066, .150, .050), "chest", bont, rand=.018)
    armen(B, A_, A_.met(onderrij(1, (.93, .87, .74), None)), Verf(None, (.33, .20, .12), .06), dik=.008, handschoen=1)
    benen(B, B_, B_)
    schoen(B, C_, zool=Verf(None, (.20, .14, .10), .05), hoog=.110)


def swim(B):
    golf = (lambda k, i, j, n, m: (k < 4) & (j == 2 + (i % 4 == 0) + (i % 4 == 1) * 1), (1, 1, 1), "B")
    romp(B, A_.met((lambda k, i, j, n, m: (k == LINKS) | (k == RECHTS), (1, 1, 1), "B"), golf), A_.met((lambda k, i, j, n, m: (k == LINKS) | (k == RECHTS), (1, 1, 1), "B")), A_)
    armen(B, B_.met(onderrij(1, (1, 1, 1), "C")), D_, D_, halve=.120)
    benen(B, A_.met(onderrij(1, (1, 1, 1), "C")), D_, korte=.170, bloot=True)
    schoen(B, C_, zool=None, blote=True)


def superhero(B):
    romp(B, A_.met(*plaat(VOOR, 0, 0, ["..#..", ".###.", "#####", ".###.", "..#.."], {"#": ((1, 1, 1), "B")})), A_, B_.met(bovenrij(1, (.98, .80, .22), None)))
    armen(B, A_, C_.met(bovenrij(1, (1.2, 1.2, 1.2), "C")), C_, handschoen=1)
    benen(B, A_, A_)
    schoen(B, C_, zool=Verf(None, (.16, .13, .16), .04), hoog=.140)
    # The cape: three strips of four pieces, each on its own bone, and a clasp on both shoulders.
    Q = B.rig.cape
    for c in "lmr":
        for r in range(4):
            a, b = np.asarray(Q[c][r], float), np.asarray(Q[c][r + 1], float)
            s = {"l": 1, "m": 0, "r": -1}[c]
            m = (a + b) / 2 * [0 if c == "m" else .80, 1, 1] + [0, .012, 0]
            w = (.118 + .010 * r) if c == "m" else (.092 + .012 * r)
            B.doos(m, (w, .018, np.linalg.norm(b - a) * 1.10), f"cape{r + 1}{c}", B_.met(ruis=.05), R=rz(s * 16) @ rx(math.degrees(math.atan2(b[1] - a[1], a[2] - b[2]))), rand=.006)
    for s in (1, -1):
        B.doos((s * .078, -.030, .930), (.052, .070, .040), "chest", Verf(None, (.98, .80, .22), .03, rough=.35), rand=.010)
    B.doos((0, .070, .934), (.190, .070, .036), "chest", B_, rand=.012)


def firefighter(B):
    zilver, geel = (.86, .88, .88), (1, 1, 1)
    band = lambda j0: [(lambda k, i, j, n, m: (k < 4) & (j >= j0) & (j <= j0 + 1), geel, "B"), (lambda k, i, j, n, m: (k < 4) & (j == j0), zilver, None)]  # noqa: E731
    gesp = (lambda k, i, j, n, m: (k == VOOR) & (i == n // 2), (.70, .70, .72), None)
    romp(B, A_.met(*band(1), gesp), A_.met(gesp), A_.met(*band(1)), dik=.014)
    B.doos((0, .016, .938), (.158, .146, .040), "chest", A_, rand=.010)
    armen(B, A_, A_.met(*band(1)), Verf(None, (.80, .62, .30), .06), dik=.010, handschoen=1)
    benen(B, A_, A_.met(*band(3)), dik=.008)
    schoen(B, C_, zool=Verf(None, (.90, .72, .18), .04), hoog=.080)


def astronaut(B):
    lampjes = plaat(VOOR, 0, 1, ["#####", "#rgb#", "#####"], {"#": ((.40, .43, .48), None), "r": ((.95, .25, .20), None), "g": ((.35, .90, .40), None), "b": ((.30, .65, 1.), None)})
    romp(B, A_.met(*lampjes), A_.met(ring(1, (1, 1, 1), "B")), A_, dik=.030)
    B.doos((0, .132, .834), (.196, .090, .216), "chest", A_.met(onderrij(1, (.62, .64, .68), None), *plaat(ACHTER, 0, 2, ["##", "##"], {"#": ((1, 1, 1), "B")})), rand=.018)
    B.doos((0, .014, .940), (.190, .180, .036), "chest", Verf(None, (.62, .64, .68), .03, rough=.4), rand=.010)
    armen(B, A_.met(ring(2, (1, 1, 1), "B")), A_.met(onderrij(1, (.62, .64, .68), None)), C_, dik=.018, handschoen=1)
    benen(B, A_.met(ring(3, (1, 1, 1), "B")), A_, dik=.014)
    schoen(B, C_, zool=Verf(None, (.30, .31, .34), .04), hoog=.070)


def football(B):
    zeven = plaat(ACHTER, 0, 0, ["###", "..#", ".#.", ".#."], {"#": (WIT, None)})
    streep = (lambda k, i, j, n, m: ((k == LINKS) | (k == RECHTS)) & (i == n // 2), WIT, None)
    romp(B, A_.met((lambda k, i, j, n, m: (k == VOOR) & ((i - j) % 5 == 0), (1.18, 1.18, 1.18), "A"), *zeven), A_, B_)
    B.doos((0, .016, .934), (.140, .134, .024), "chest", ZOOL, rand=.008)
    armen(B, A_.met(onderrij(1, WIT, None)), D_, D_, halve=.104)
    benen(B, B_.met(streep), A_.met(bovenrij(2, WIT, None)), korte=.190, bloot=False)
    schoen(B, C_.met(VETER), zool=Verf(None, (.92, .92, .92), .03))


KLEREN = dict(hoodie=hoodie, tee=tee, racing=racing, pilot=pilot, swim=swim, superhero=superhero, firefighter=firefighter, astronaut=astronaut, football=football)


# ================================================================ hats
def cap(B):
    k = B.kop
    k(-5.9, 5.9, -5.4, 6.3, 8.2, 10.6, A_, rand=.018)
    k(-5.2, 5.2, -4.6, 5.4, 10.2, 12.3, A_.met(*plaat(VOOR, 0, 0, ["#"], {"#": ((1, 1, 1), "B")})), rand=.030)
    k(-.8, .8, -.4, 1.2, 12.0, 12.9, B_)
    k(-4.8, 4.8, -9.6, -5.0, 8.1, 9.0, B_, rand=.010)
    k(-1.8, 1.8, -5.9, -5.0, 9.2, 11.2, B_, rand=.008)


def helm(B, schil, rand_, dicht=False):
    """A helmet of thick plates with an open window."""
    k = B.kop
    k(-6.6, 6.6, -5.6, 6.6, 8.4, 12.2, schil, rand=.034)
    k(-6.6, 6.6, 3.4, 6.9, .2, 9.4, schil, rand=.030)
    B.beide(5.2, 6.8, -3.2, 4.4, -.2, 9.4, schil, rand=.024)
    B.beide(4.9, 6.6, -6.2, -2.6, -.4, 3.2, schil, rand=.020)
    k(-5.2, 5.2, -7.0, -4.9, -.8, 2.0, rand_, rand=.020)


def h_racing(B):
    streep = (lambda k, i, j, n, m: (k == BOVEN) & (np.abs(2 * i + 1 - n) <= 3), WIT, None)
    helm(B, A_.met(streep, rough=.28), A_.met(rough=.28))
    k = B.kop
    k(-6.3, 6.3, -7.6, -5.0, 8.6, 10.6, Verf("B", rough=.12, ruis=.02), rand=.016)
    B.beide(6.4, 7.2, -1.6, .6, 7.4, 9.6, B_, rand=.008)


def h_pilot(B):
    k = B.kop
    k(-5.9, 5.9, -5.4, 6.0, 8.8, 11.4, A_, rand=.026)
    k(-5.9, 5.9, 3.8, 6.4, 2.6, 9.6, A_, rand=.018)
    B.beide(4.9, 6.5, -2.0, 4.4, 1.2, 9.6, A_, rand=.014)
    k(-5.8, 5.8, -6.2, -4.8, 8.4, 9.4, Verf(None, (.93, .87, .74), .14), rand=.010)
    glas = Verf(None, (.42, .72, .82), .05, rough=.10)
    for s in (1, -1):
        k(min(s * .5, s * 4.3), max(s * .5, s * 4.3), -6.9, -5.2, 9.6, 12.2, B_, rand=.012)
        k(min(s * 1.1, s * 3.7), max(s * 1.1, s * 3.7), -7.3, -6.5, 10.1, 11.7, glas, rand=.006)
    k(-6.1, 6.1, -5.3, 6.2, 10.2, 11.2, B_, rand=.008)


def snorkel(B):
    k = B.kop
    glas = Verf(None, (.42, .78, .88), .04, rough=.08)
    k(-5.0, 5.0, -6.6, -4.9, 9.4, 12.8, A_, rand=.018)
    k(-4.1, 4.1, -7.1, -6.2, 10.1, 12.1, glas, rand=.008)
    k(-6.1, 6.1, -5.2, 6.4, 10.0, 11.0, B_, rand=.008)
    B.doos((6.7 * PX, MIDY - .4 * PX, KIN + 9.0 * PX), (1.1 * PX, 1.1 * PX, 12.0 * PX), "head", A_.met(bovenrij(2, (.95, .30, .14), None)), rand=.010)
    B.doos((6.0 * PX, MIDY - 2.0 * PX, KIN + 3.4 * PX), (1.1 * PX, 3.6 * PX, 1.1 * PX), "head", B_, rand=.008)


def crown(B):
    k = B.kop
    goud = Verf(None, (1., .78, .20), .06, rough=.26, metal=.85)
    steen = Verf("B", rough=.12, ruis=.03)
    k(-5.0, 5.0, -4.4, 5.2, 9.6, 11.8, A_, rand=.030)
    for a, b, c, d in ((-6, 6, -5.9, -4.9), (-6, 6, 5.4, 6.4), (-6, -5, -5.4, 6), (5, 6, -5.4, 6)):
        k(a, b, c, d, 9.0, 11.2, goud, rand=.006)
    for n, x in enumerate((-5.1, -2.55, 0, 2.55, 5.1)):
        h = 13.4 + (n % 2 == 0) * 1.0
        for y in (-5.4, 5.9):
            k(x - .9, x + .9, y - .5, y + .5, 11.0, h, goud, rand=.006)
        if n % 2 == 0:
            k(x - .5, x + .5, -6.4, -5.8, 11.6, 12.6, steen, rand=.005)
    for y in (-2.0, 1.4, 3.8):
        B.beide(5.0, 6.0, y - .8, y + .8, 11.0, 13.4, goud, rand=.006)


def beanie(B):
    k = B.kop
    rib = (lambda k_, i, j, n, m: (k_ < 4) & (i % 2 == 0), (.84, .84, .84), "B")
    k(-5.9, 5.9, -5.6, 6.2, 7.9, 9.9, B_.met(rib), rand=.014)
    brei = (lambda k_, i, j, n, m: (k_ < 4) & ((i + 2 * j) % 4 == 0), (1, 1, 1), "B")
    k(-5.5, 5.5, -5.1, 5.8, 9.6, 11.8, A_.met(brei), rand=.018)
    k(-4.0, 4.0, -3.6, 4.4, 11.5, 13.0, A_, rand=.022)
    k(-1.6, 1.6, -1.2, 2.0, 12.8, 15.4, B_.met(ruis=.20), rand=.022)


def h_fire(B):
    k = B.kop
    k(-7.2, 7.2, -7.2, 8.6, 8.4, 9.3, A_, rand=.012)
    k(-5.7, 5.7, -5.2, 6.0, 9.0, 11.6, A_, rand=.026)
    k(-4.4, 4.4, -4.0, 4.8, 11.3, 13.0, A_, rand=.026)
    k(-.8, .8, -4.6, 5.6, 11.4, 14.0, B_, rand=.012)
    k(-2.2, 2.2, -6.6, -5.0, 9.2, 12.8, B_.met(*plaat(VOOR, 0, 1, ["##", "##"], {"#": ((1, 1, 1), "A")})), rand=.012)


def h_astronaut(B):
    grijs = Verf(None, (.62, .64, .68), .03, rough=.4)
    helm(B, A_.met(rough=.34), grijs)
    k = B.kop
    k(-6.5, 6.5, -6.6, -5.2, 8.8, 10.2, B_, rand=.012)
    B.beide(6.6, 7.8, -1.4, 1.8, 3.6, 7.4, B_, rand=.014)
    k(5.6, 6.4, 1.4, 2.4, 11.6, 15.4, grijs, rand=.006)
    k(5.3, 6.7, 1.1, 2.7, 15.0, 16.4, Verf(None, (.98, .30, .22), .0, rough=.2), rand=.010)
    k(-6.4, 6.4, -4.6, 6.0, -1.6, .2, grijs, rand=.012)


def pirate(B):
    k = B.kop
    k(-5.6, 5.6, -5.2, 5.8, 8.9, 11.4, A_, rand=.022)
    k(-5.7, 5.7, -5.4, 6.0, 8.5, 9.5, B_, rand=.010)
    goud = (lambda k_, i, j, n, m: (k_ < 4) & (j == m - 1), (.98, .78, .22), None)
    anker = plaat(VOOR, 0, 0, ["..#..", ".###.", "#.#.#", ".###."], {"#": (WIT, None)})
    k(-7.4, 7.4, -7.0, -5.6, 9.2, 13.2, A_.met(goud, *anker), rand=.012, R=rx(-8))
    for s in (1, -1):
        B.kop(min(s * 5.8, s * 7.6), max(s * 5.8, s * 7.6), -5.8, 6.4, 9.2, 12.4, A_.met(goud), rand=.012, R=ry(-s * 10))
    k(-6.4, 6.4, 5.8, 7.4, 9.2, 12.0, A_.met(goud), rand=.012)


def santa(B):
    k = B.kop
    bont = B_.met(ruis=.12)
    k(-6.1, 6.1, -5.9, 6.4, 8.0, 10.0, bont, rand=.020)
    k(-5.4, 5.4, -5.0, 5.6, 9.8, 11.9, A_, rand=.022)
    k(-4.0, 4.6, -3.4, 4.4, 11.6, 13.7, A_, rand=.022)
    k(-1.6, 4.9, -1.8, 3.6, 13.2, 15.2, A_, rand=.020)
    k(2.4, 7.4, -.9, 2.7, 13.0, 15.0, A_, rand=.020, R=ry(24))
    k(6.0, 8.6, -.4, 2.2, 10.0, 12.8, bont, rand=.022)


HOEDEN = dict(cap=cap, racing=h_racing, pilot=h_pilot, snorkel=snorkel, crown=crown, beanie=beanie, fire=h_fire, astronaut=h_astronaut, pirate=pirate, santa=santa)
BLOK = ["head_" + n for n in HAREN] + ["headh_" + n for n in HAREN] + ["outfit_" + n for n in KLEREN] + ["hat_" + n for n in HOEDEN]


# ================================================================ making them
def make(naam, OUT):
    import asset
    import hats
    import heads
    import hero
    import outfits
    import studio
    studio.reset()
    asset.unwrap = uitslaan
    rig, _ = hero.rig()
    soort, n = naam.split("_", 1)
    A = asset.Asset("blok" + naam, rig, 512)
    B = Blokker(A, rig)
    if soort in ("head", "headh"):
        bron = heads.HEADS[n][3]
        B.hoed = soort == "headh"
        maak_kop(B, n, bron)
        info = dict(tints=bron)
    elif soort == "outfit":
        KLEREN[n](B)
        info = dict(tints=outfits.OUTFITS[n][1])
    else:
        HOEDEN[n](B)
        info = dict(tints=hats.HATS[n]["tints"], hide=hats.HATS[n]["hide"])
    return A.build(margin=.006).write(OUT, (), info)


def lijst(OUT):
    """blok.json: the same rows as hero.json, for ImportHero.py. The room they need while they move is that of the ones they stand in for."""
    with open(os.path.join(OUT, "blok.json"), "w") as f:
        ouder = {p["id"]: p for p in json.load(open(os.path.join(OUT, "hero.json")))["parts"]}
        out = []
        for n in BLOK:
            p = os.path.join(OUT, f"blok{n}.json")
            if not os.path.exists(p):
                print("BLOK MISSING", n)
                continue
            own, oud = json.load(open(p)), ouder[n.replace("headh_", "head_")]
            out.append(dict(id="blok" + n, bones=oud["bones"], lods=[], tints=own["tints"], glass=False, low=[a - 8 for a in oud["low"]], high=[a + 10 for a in oud["high"]], **({"neck": oud["neck"]} if oud.get("neck") else {})))
        json.dump(dict(parts=out), f, indent=1)


def kijk(OUT, namen, pad, clips=None, az=-28, res=(1500, 620)):
    """A row of figures with their clothes: namen = [(head, outfit, hat, tints per part or None, frame)]."""
    import hero
    import proof
    import studio
    studio.reset()
    rig, _ = hero.rig()
    M = np.load(os.path.join(OUT, "work", "hero_bones.npy")) if clips is not None else None
    x = -.62 * (len(namen) - 1)
    for k, (h, o, m, t, fr) in enumerate(namen):
        for d, naam in enumerate((h, o, m)):
            if not naam:
                continue
            tint = (t or {}).get(d) or proof.tints_of(OUT, "blok" + naam)
            hide = 3 if m == "hat_astronaut" and d == 0 else 0
            proof.show(OUT, "blok" + naam, tint, M[fr] if M is not None else None, at=(x + 1.24 * k, 0, 0), hide=hide, rig=rig)
    studio.shoot(pad, (0, 0, .66), 5.0 + 2.3 * len(namen), az=az, el=9, lens=95, res=res, samples=24)


if __name__ == "__main__":
    av = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    arg = lambda a, d=None: av[av.index(a) + 1] if a in av else d  # noqa: E731
    OUT = os.path.abspath(arg("--out", os.path.join(os.path.dirname(os.path.dirname(HERE)), "Art", "Hero")))
    only = [x for x in (arg("--only") or "").split(",") if x]
    if "--list" not in av:
        for n in BLOK:
            if not only or n in only or n.split("_")[0] in only:
                make(n, OUT)
    if os.path.exists(os.path.join(OUT, "hero.json")):
        lijst(OUT)
    print("BLOK READY", flush=True)
