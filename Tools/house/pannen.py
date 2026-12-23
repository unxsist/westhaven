"""Pancakes (IslandPanShow.cpp): the pan in his hand, the pancake with a face on one side, the plate, and the butter with syrup on top of the stack.
The pan: his fist is about the origin, the handle runs along +x, the middle of the pan is at x .34 and its floor at z 0. The pancake: its underside at z 0, the face on top."""
import math
import numpy as np
from kit import lin, mix, shade
from plan import *

PI = math.pi
GOLD, EDGE, BURNT = "#e8a94a", "#f8dfa0", "#8a4d1c"
R, HIGH = .118, .019


def smooth(a, b, v):
    k = np.clip((v - a) / (b - a), 0, 1); return k * k * (3 - 2 * k)


def frying(k):
    k.lathe([(0, -.006), (.112, -.006), (.128, .002), (.150, .036), (.153, .038), (.150, .040), (.146, .037), (.124, .004), (.108, .0), (0, .0)], "Gloss", "#23272d", 48, 40, x=.34)
    k.lathe([(.1535, .034), (.1560, .0375), (.1535, .041)], "Chrome", STEEL, 48, x=.34)
    k.tube([(.196, 0, .026), (.16, 0, .024), (.10, 0, .012), (.05, 0, .004)], [.010, .010, .012, .012], "Chrome", STEEL, 12)
    k.tube([(.075, 0, .008), (.045, 0, .003), (0, 0, 0), (-.045, 0, -.002), (-.075, 0, -.001)], [.0135, .0175, .0165, .0175, .013], "Gloss", RED, 18)
    k.tube([(-.079 + .012 * math.cos(a), .0, -.001 + .012 * math.sin(a)) for a in np.linspace(0, math.tau, 17)[:-1]], .003, "Chrome", STEEL, 6, closed=True)


def cake(k):
    """Round as a child draws it, not as a compass does."""
    n, th = 56, np.linspace(0, math.tau, 57); wob = 1 + .030 * np.sin(2 * th + .6) + .018 * np.sin(3 * th + 2.) + .010 * np.sin(5 * th)
    prof = [(0, HIGH * .90), (.25, HIGH * .93), (.5, HIGH * .97), (.72, HIGH), (.86, HIGH * .97), (.95, HIGH * .84), (1., HIGH * .52), (.965, HIGH * .20), (.88, .0008), (.7, .0), (.4, .0), (0, .0)]
    P = np.array([[(r * R * w * math.cos(a), r * R * w * math.sin(a), z) for a, w in zip(th, wob)] for r, z in prof]); g = np.random.default_rng(3)
    N = np.zeros_like(P); dr = np.gradient(np.array(prof), axis=0)
    for i in range(len(prof)):
        nr, nz = -dr[i, 1], dr[i, 0] * R; s = -1 if True else 1; v = np.stack([s * nr * np.cos(th), s * nr * np.sin(th), np.full(n + 1, s * nz)], -1); N[i] = v / np.maximum(1e-9, np.linalg.norm(v, axis=1))[:, None]
    X, Y, rr = P[..., 0], P[..., 1], np.array([p[0] for p in prof])[:, None]
    ring = smooth(.60, .86, rr) * (1 - smooth(.90, .99, rr)); spots = sum(np.exp(-((X - g.uniform(-.08, .08)) ** 2 + (Y - g.uniform(-.08, .08)) ** 2) / g.uniform(.0002, .0007)) for _ in range(14))
    C = np.asarray(lin(GOLD), float)[None, None] * np.ones(X.shape + (1,)); C = C + (np.asarray(lin("#b9702a"), float) - C) * np.clip(.75 * ring + .35 * spots, 0, .9)[..., None]
    side = smooth(.92, .985, rr) * np.ones(X.shape); C = C + (np.asarray(lin(EDGE), float) - C) * side[..., None]
    k.grid(P, N, np.stack([X, Y], -1), "Satin", C)
    # the face
    z = HIGH * .985
    for s in (-1, 1):
        k.ball(.034, s * .036, z - .002, .017, .0125, .0055, "Satin", BURNT, 18, 8)
    k.tube([(.002 - .062 * math.sin(a), .062 * math.cos(a), z - .0005) for a in np.linspace(.30, PI - .30, 19)], [.0032 + .0026 * math.sin(PI * i / 18) for i in range(19)], "Satin", BURNT, 8)
    for s in (-1, 1):
        k.ball(-.006, s * .074, z - .0035, .013, .013, .005, "Satin", "#e07a4a", 16, 6)


def topping(k):
    """Syrup that runs over the edge, and a pat of butter."""
    th = np.linspace(0, math.tau, 65); w = .080 + .012 * np.sin(3 * th + .4) + .007 * np.sin(5 * th + 2.)
    k.grid(np.array([[(r * a * math.cos(t), r * a * math.sin(t), z) for t, a in zip(th, w)] for r, z in ((0, .0045), (.6, .0045), (.88, .0038), (.98, .0018), (1., -.002))]), np.array([[(q * math.cos(t), q * math.sin(t), math.sqrt(1 - q * q)) for t in th] for q in (0, 0, .35, .8, .98)]), np.zeros((5, 65, 2)), "Gloss", "#a3480f")
    for a, l in ((.3, .062), (1.7, .038), (2.75, .085), (3.9, .05), (5.2, .072)):
        c, s = math.cos(a), math.sin(a); k.tube([(.06 * c, .06 * s, .001), (.100 * c, .100 * s, .003), (.119 * c, .119 * s, -.004), (.1245 * c, .1245 * s, -.022), (.1245 * c, .1245 * s, -l)], [.010, .010, .0085, .0068, .0085], "Gloss", "#a3480f", 12); k.ball(.1245 * c, .1245 * s, -l, .0088, .0088, .011, "Gloss", "#a3480f", 14, 8)
    k.cbox(.004, .0, .0135, .046, .046, .019, "Gloss", "#ffe98a", .006, yaw=.5, rnd=False)


def hat(k):
    """The hat of a cook. In the space of his head: the origin is where it turns on his neck (1.033 m up), y ahead; his hair is .29 wide and .33 long there and ends .29 above it."""
    n = 97; th = np.linspace(0, math.tau, n); cy = .004
    def ring(r, z, pleat=0.):
        w = r + pleat * np.cos(16 * th); return np.stack([w * .161 * np.cos(th), cy + w * .180 * np.sin(th), np.broadcast_to(z, th.shape)], -1)
    def skin(rows, mat, col, back=False):
        Q = np.array(rows); N = np.cross(np.gradient(Q, axis=1), np.gradient(Q, axis=0)); L = np.linalg.norm(N, axis=-1, keepdims=True); N = N / np.maximum(L, 1e-9); out = Q - np.array([0, cy, .32]); N = np.where((N * out).sum(-1, keepdims=True) < 0, -N, N)
        N[:, -1] = N[:, 0] = (N[:, 0] + N[:, -1]) / np.maximum(1e-9, np.linalg.norm(N[:, 0] + N[:, -1], axis=-1, keepdims=True)); k.grid(Q, N, np.stack([np.broadcast_to(th, Q.shape[:2]), Q[..., 2]], -1), mat, col)
    skin([ring(.985, .158), ring(1., .150), ring(1.015, .152), ring(1.02, .158), ring(1.03, .20), ring(1.035, .242), ring(1.02, .250)], "Fabric", "#ffffff")
    puff = [(1.0, .246, .0), (1.06, .262, .03), (1.20, .30, .050), (1.33, .345, .055), (1.40, .395, .050), (1.38, .440, .045), (1.24, .478, .040), (.98, .502, .030), (.62, .512, .018), (.28, .511, .006), (.02, .508, 0.)]
    t = np.linspace(0, len(puff) - 1, 34); a = np.array(puff); i = np.arange(len(puff)); skin([ring(np.interp(u, i, a[:, 0]), np.interp(u, i, a[:, 1]), np.interp(u, i, a[:, 2])) for u in t], "Fabric", "#fbfaf6")
    k.tube([(1.045 * .161 * math.cos(q), cy + 1.045 * .180 * math.sin(q), .160) for q in np.linspace(0, math.tau, 49)[:-1]], .0045, "Fabric", SEA, 8, closed=True)


def build(P):
    hat(P.part("Koksmuts"))
    frying(P.part("Koekenpan")); cake(P.part("Pannenkoek")); topping(P.part("Koekboter"))
    k = P.part("Koekbord"); k.lathe([(0, 0), (.10, 0), (.104, .003), (.165, .016), (.169, .019), (.165, .0205), (.104, .0085), (0, .0075)], "Gloss", "#ffffff", 56, 50); k.lathe([(.1655, .0155), (.1705, .019), (.1655, .0225)], "Gloss", SEA, 56)
