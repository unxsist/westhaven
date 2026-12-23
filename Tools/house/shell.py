"""The building itself: slabs, walls, roofs, glass. Everything seen from afar."""
import math
import numpy as np
from kit import minus, lin, mix, shade, circle, rounded
from plan import *

# The places other files need ------------------------------------------------
POOL = (20., 28., -8., 10.)                      # x0 x1 y0 y1
BUBBLE = (20.5, 25.5, -17., -12.)
LIFT_A, LIFT_B, TUBE = (-3.9, -1.9), (1.2, -.9), 1.12
POLE = (-9.6, -17.7)
STAIR1 = (-10.9, 5.3, 0., -2.4, 5.3, Z1, 1.7)
STAIR2 = (5.15, 6.3, Z1, 5.15, -1.8, Z2, 1.2)
PAD = (-11.45, 5.05, -24.1, -7.6, Z2 + .25)
SLIDE_GAP = (18.9, 21.1)                          # in the balcony railing
BAYS = (-20.2, -15.2, -10.2)


def boards(k, x0, x1, y0, y1, z, along="x", w=.14, L=2.4, col=OAK, mat="Wood", up=False, gap=.004, th=.02, var=.16, b=.003, holes=()):
    """Planks with their own colour each. z is the face you see."""
    n = max(1, round(((y1 - y0) if along == "x" else (x1 - x0)) / w)); ww = ((y1 - y0) if along == "x" else (x1 - x0)) / n
    C, S, K = [], [], []
    a0, a1 = (x0, x1) if along == "x" else (y0, y1)
    for i in range(n):
        a = a0 - k.rng.random() * L
        while a < a1 - .01:
            l = L * k.rng.uniform(.75, 1.2); s, e = max(a, a0), min(a + l, a1); a += l
            if e - s < .03:
                continue
            m = (y0 if along == "x" else x0) + (i + .5) * ww
            zc = z - th / 2 if up else z + th / 2
            f = 1 + (k.rng.random() - .5) * 2 * var; h = (k.rng.random() - .5) * .06; c = lin(col)
            for r in minus((s, e, m - ww / 2, m + ww / 2), [h_ if along == "x" else (h_[2], h_[3], h_[0], h_[1]) for h_ in holes]) if holes else [(s, e, m - ww / 2, m + ww / 2)]:
                lx, ly = r[1] - r[0] - gap, r[3] - r[2] - gap; a_, b_ = (r[0] + r[1]) / 2, (r[2] + r[3]) / 2
                if lx < .02 or ly < .02:
                    continue
                C.append((a_, b_, zc) if along == "x" else (b_, a_, zc)); S.append((lx, ly, th) if along == "x" else (ly, lx, th)); K.append((c[0] * f * (1 + h), c[1] * f, c[2] * f * (1 - h)))
    if C:
        k.boxes(C, S, mat, np.array(K), b, uvoff=True)


def tiles(k, x0, x1, y0, y1, z, tx, ty, mat="Trav", col=LIME, gap=.006, th=.03, var=.07, holes=(), off=0., b=.003, bed="#8d877c", shape=None):
    """Stone floor, one slab at a time; holes are left out. off shifts every other row."""
    C, S, K = [], [], []
    ny = max(1, round((y1 - y0) / ty)); dy = (y1 - y0) / ny; nx = max(1, round((x1 - x0) / tx)); dx = (x1 - x0) / nx
    for j in range(ny):
        o = off * dx * (j % 2)
        for i in range(-1 if o else 0, nx):
            a0, a1 = max(x0, x0 + i * dx + o), min(x1, x0 + (i + 1) * dx + o)
            if a1 - a0 < .02:
                continue
            for r in minus((a0, a1, y0 + j * dy, y0 + (j + 1) * dy), holes):
                if r[1] - r[0] < .03 or r[3] - r[2] < .03:
                    continue
                cx, cy = (r[0] + r[1]) / 2, (r[2] + r[3]) / 2
                if shape and not shape(cx, cy):
                    continue
                C.append((cx, cy, z - th / 2)); S.append((r[1] - r[0] - gap, r[3] - r[2] - gap, th))
                f = 1 + (k.rng.random() - .5) * 2 * var; c = lin(col); h = (k.rng.random() - .5) * .04
                K.append((c[0] * f * (1 + h), c[1] * f, c[2] * f * (1 - h)))
    if C:
        k.boxes(C, S, mat, np.array(K), b, uvoff=True)
        if bed:
            for r in minus((x0, x1, y0, y1), holes):
                k.plane(*r, z - .006, "Concrete", bed)


def holed(k, x0, x1, y0, y1, cx, cy, r, z0, z1, mat, col, inner=None, n=48):
    """Slab with a round hole: top, underside and the wall of the hole."""
    an = sorted(set([math.tau * i / n for i in range(n)] + [math.atan2(y - cy, x - cx) % math.tau for x in (x0, x1) for y in (y0, y1)])); an.append(an[0] + math.tau); I, O = [], []
    for a in an:
        c, s = math.cos(a), math.sin(a); t = min([(x - cx) / c for x in (x0, x1) if c and (x - cx) / c > 0] + [(y - cy) / s for y in (y0, y1) if s and (y - cy) / s > 0]); I.append((cx + r * c, cy + r * s)); O.append((cx + t * c, cy + t * s))
    for z, up in ((z1, 1.), (z0, -1.)):
        P = np.array([[(*p, z) for p in I], [(*p, z) for p in O]]); k.grid(P, np.broadcast_to((0, 0, up), P.shape), P[..., :2], mat, col)
    k.lathe([(r, z1), (r, z0)], inner or mat, col, n, x=cx, y=cy)


def ledgestone(k, axis, n, side, a0, a1, z0, z1, col=ROCKC, holes=()):
    """Natural stone cladding: real strips of different length, height and depth. side: +1 faces +n."""
    C, S, K = [], [], []
    z = z0
    while z < z1 - .02:
        h = min(k.rng.choice((.09, .12, .15, .2)), z1 - z)
        if z1 - z - h < .05:
            h = z1 - z
        a = a0 - k.rng.random() * .5
        while a < a1 - .005:
            l = k.rng.uniform(.25, .95); s, e = max(a, a0), min(a + l, a1); a += l
            if e - s < .05:
                continue
            for r in minus((s, e, z, z + h), holes):
                if r[1] - r[0] < .03 or r[3] - r[2] < .03:
                    continue
                d = k.rng.uniform(.045, .085)
                m = n + side * d / 2
                C.append(((r[0] + r[1]) / 2, m, (r[2] + r[3]) / 2) if axis == "x" else (m, (r[0] + r[1]) / 2, (r[2] + r[3]) / 2))
                S.append((r[1] - r[0] - .004, d, r[3] - r[2] - .004) if axis == "x" else (d, r[1] - r[0] - .004, r[3] - r[2] - .004))
                f = k.rng.uniform(.72, 1.2); w = k.rng.uniform(-.08, .1); c = lin(col)
                K.append((c[0] * f * (1 + w), c[1] * f, c[2] * f * (1 - w)))
        z += h
    k.boxes(C, S, "Rock", np.array(K), .008, uvoff=True)


def slats(k, axis, n, side, a0, a1, z0, z1, pitch=.11, w=.055, d=.06, col=TEAK, back="#2a2622", holes=()):
    """Upright wooden battens in front of a dark backing."""
    m = round((a1 - a0) / pitch); p = (a1 - a0) / m
    C, S, K = [], [], []
    for i in range(m):
        a = a0 + (i + .5) * p
        for r in minus((a - w / 2, a + w / 2, z0, z1), [(h[0], h[1], h[2], h[3]) for h in holes]):
            if r[1] - r[0] < w * .6 or r[3] - r[2] < .05:
                continue
            c = n + side * d / 2
            C.append((a, c, (r[2] + r[3]) / 2) if axis == "x" else (c, a, (r[2] + r[3]) / 2))
            S.append((w, d, r[3] - r[2]) if axis == "x" else (d, w, r[3] - r[2]))
            f = k.rng.uniform(.82, 1.16); t = lin(col); K.append((t[0] * f, t[1] * f, t[2] * f))
    if C:
        k.boxes(C, S, "Wood", np.array(K), 0, uvoff=True)
    if back:
        for r in minus((a0, a1, z0, z1), holes):
            k.ax(axis, r[0], r[1], min(n, n + side * .006), max(n, n + side * .006), r[2], r[3], "Plain", back, 0)


def band(k, pts, z0, z1, out=.0, col=WALL):
    """Closed fascia along a floor edge; pts is a polygon."""
    k.prism(pts, z0, z1, "Plaster", col, b=.02, side_mat="Plaster")


def glowline(k, axis, n, a0, a1, z, w=.03, mat="Strip", col=WARMLAMP):
    """LED strip that looks down."""
    k.ax(axis, a0, a1, n - w / 2, n + w / 2, z - .012, z, mat, col, .002)


def spots(k, P, pts, z, lamps=(), power=70., reach=8., r=.045):
    """Recessed downlights: a ring and a glowing disc."""
    for x, y in pts:
        k.lathe([(r + .016, z), (r + .016, z - .006), (r, z - .008), (r - .004, z - .002)], "Plain", "#d8d6d0", 16, x=x, y=y)
        k.lathe([(r, z - .003), (0, z - .003)], "Lamp", WARMLAMP, 12, x=x, y=y)
    for x, y in lamps:
        P.lamp(x, y, z - .25, reach, power)


def lining(k, axis, n0, n1, a0, a1, z, h, col=WARM, w=.09, mat="Plain", t=.022):
    """Door lining and architraves on both faces of a wall."""
    k.ax(axis, a0 - .001, a0 + .025, n0 - .01, n1 + .01, z, z + h, mat, col, .003); k.ax(axis, a1 - .025, a1 + .001, n0 - .01, n1 + .01, z, z + h, mat, col, .003)
    k.ax(axis, a0, a1, n0 - .01, n1 + .01, z + h - .025, z + h + .001, mat, col, .003)
    for lo, hi in ((n0 - t, n0), (n1, n1 + t)):
        k.ax(axis, a0 - w, a0 + .012, lo, hi, z, z + h + w, mat, col, .005); k.ax(axis, a1 - .012, a1 + w, lo, hi, z, z + h + w, mat, col, .005)
        k.ax(axis, a0 + .012, a1 - .012, lo, hi, z + h - .012, z + h + w, mat, col, .005)


def build(P):
    k = P.mesh("Shell"); f = P.mesh("Frames"); g = P.mesh("Glass"); w = P.mesh("Cladding")
    HOLE2 = (3.9, 6.4, -1.8, 5.4)
    SKY_L = (-10.6, -5.4, -2.6, 2.2)
    # ------------------------------------------------------------ what he stands on
    P.slab(-13.3, 13.3, -23.3, 23.3, -.5, 0., "ground floor")
    P.slab(-56., -13.3, -28., 28., -.5, 0., "court")
    P.slab(13.3, 36., -24., 30., -.5, 0., "terrace")
    P.slab(-15.5, 10.5, -21.2, -7.4, C0, Z1, "first north")
    P.slab(-13., 6.6, -12., -3.4, C0, Z1, "gallery")
    P.slab(-5.4, 6.6, -6.4, -.4, C0, Z1, "lift corner")
    P.slab(-2.4, 6.6, -6.4, 7.4, C0, Z1, "landing")
    P.slab(-1.2, 13.6, -7.6, 7.4, C0, Z1, "bay deck")
    P.slab(9., 13.6, -21.4, -7.6, C0, Z1, "kitchen roof")
    P.slab(-13.4, -2.4, -23.4, -18., C0, Z1, "garage roof")
    P.slab(-5.9, 18.6, 7.1, 23., C0, Z1, "first south")
    P.slab(-15.9, 10.9, -25., -7.4, C1, Z2, "roof north")
    for r in ((-15., 3.9, -7.6, 7.6), (3.9, 8.4, -7.6, -1.8), (3.9, 8.4, 5.4, 10.), (6.4, 8.2, -1.8, 5.4)):      # strips narrower than 4.5 m would not carry him
        P.slab(*r, C1, Z2, "roof middle")
    for y in (-4.3, 7.3):                                  # the narrow strip behind the pavilion stays shut
        P.slab(7.1, 8.1, y - .1, y + .1, Z2, Z2 + 1.1, "rail")
    P.slab(-6.6, 19.2, 7.4, 23.7, C1, Z2, "roof south")
    # ------------------------------------------------------------ floors and roofs, drawn
    e = .0
    floors = [(-15.5, 10.5, -21.2, -7.4), (-13.1, -2.4, -7.4, -3.4), (-5.4, -2.4, -3.4, -.4), (-2.4, 6.6, -7.4, 7.4), (6.6, 13.6, -7.4, 7.4),
              (10.5, 13.6, -21.4, -7.4), (-13.4, 10.5, -23.4, -21.2), (-5.9, 18.6, 7.4, 23.)]
    hole = [(POLE[0] - .6, POLE[0] + .6, POLE[1] - .6, POLE[1] + .6)]
    LA, LB = [(p[0] - 1.1, p[0] + 1.1, p[1] - 1.1, p[1] + 1.1) for p in (LIFT_A, LIFT_B)]
    holed(k, *LA, *LIFT_A, 1.0, C0 + .012, Z1 - .03, "Plaster", WALL); holed(k, *LB, *LIFT_B, 1.0, C1, Z2 - .03, "Plaster", WALL)
    for r in floors:
        for q in minus(r, hole + [LA]):
            k.box(*q, C0 + .012, Z1 - .03, "Plaster", WALL, 0.)
    roofs = [((-15.9, 10.9, -25., -7.4), []), ((-15., 8.2, -7.4, 7.4), [HOLE2, SKY_L, LB]), ((-6.6, 19.2, 7.4, 23.7), [])]
    for r, hs in roofs:
        for q in minus(r, hs):
            k.box(*q, C1, Z2 - .03, "Plaster", WALL, 0.)
    # fascias: a crisp white edge with a shadow gap and a drip, all around every slab
    def edge(x0, x1, y0, y1, z0, z1, sides="NESW", t=.05, col=WALL):
        for s, (ax, n, a, b2, sg) in dict(N=("x", y0, x0, x1, -1), S=("x", y1, x0, x1, 1), W=("y", x0, y0, y1, -1), E=("y", x1, y0, y1, 1)).items():
            if s in sides:
                lo, hi = (n - t, n) if sg < 0 else (n, n + t)
                k.ax(ax, a - (t if ax == "x" else 0), b2 + (t if ax == "x" else 0), lo, hi, z0, z1, "Plaster", col, .012)
                k.ax(ax, a, b2, lo + .012 if sg > 0 else lo + .012, hi - .012 if sg > 0 else hi - .012, z0 - .025, z0, "Metal", "#5a5d60", .002)
    edge(-15.5, 10.5, -21.2, -7.4, C0 - .1, Z1 + .06, "NW"); edge(10.5, 13.6, -21.4, -7.4, C0 - .06, Z1 + .18, "NE")
    edge(-13.4, 10.5, -23.4, -21.2, C0 - .06, Z1 + .18, "NWE")
    edge(6.6, 13.6, -7.4, 7.4, C0 - .06, Z1 + .04, "E")
    edge(-5.9, 18.6, 7.4, 23., C0 - .14, Z1 + .06, "SEW")
    edge(-15.9, 10.9, -25., -7.4, C1 - .04, Z2 + .14, "NESW"); edge(-15., 8.2, -7.4, 7.4, C1 - .04, Z2 + .14, "EW")
    edge(-6.6, 19.2, 7.4, 23.7, C1 - .04, Z2 + .14, "NESW")
    # ------------------------------------------------------------ ground floor walls
    W = lambda *a, **q: P.wall(k, *a, **q)
    D = "door"; V = "window"
    W("y", -13., -12.7, -22.7, -7.7, 0, C0, [(c - 2.2, c + 2.2, 0, 3.2, D) for c in BAYS])
    W("x", -23., -22.7, -13., -2.4, 0, C0, [(-11.5, -4., 2.9, 3.9, V)])
    W("x", -7.7, -7.4, -13., -2.7, 0, C0, [(-10.55, -8.25, 0, 2.9, D)])
    W("y", -2.7, -2.4, -22.7, -7.4, 0, C0)
    W("x", -21., -20.7, -2.4, 12.7, 0, C0, [(1.2, 9.2, 1.12, 2.7, V)])
    W("x", -7.4, -7.1, -2.4, 12.7, 0, C0, [(1.8, 9.8, 0, 3.5, D)])
    W("x", 7.1, 7.4, -13., -2.4, 0, C1); W("x", 7.1, 7.4, -2.4, -1., 0, C0)
    W("y", -1.2, -1., -7.1, 7.1, 0, C0, [(-3., 2.2, 0, 3.5, D)])
    W("x", 7.1, 7.4, -1., 12.7, 0, C0, [(-.2, 2.6, 0, 3., D), (4.4, 10.4, .62, 3.3, V)])
    W("y", -1.3, -1., 7.4, 20.7, 0, C0, [(9.2, 18.8, .06, 3.7, V)])
    W("x", 20.7, 21., -1.3, 12.7, 0, C0)
    # the corners of the glass fronts
    for y0, y1 in ((-21., -20.2), (-7.9, -6.6), (6.6, 7.9), (20.2, 21.)):
        W("y", 12.7, 13., y0, y1, 0, C0)
    # toilet
    W("y", -8.2, -8., -7.4, -3.6, 0, C0); W("x", -3.6, -3.4, -8.2, -3.4, 0, C0, [(-5.75, -3.6, 0, 2.9, D)]); W("y", -3.6, -3.4, -7.4, -3.6, 0, C0)
    # ------------------------------------------------------------ first floor walls
    W("y", -15.5, -15.2, -20.9, -7.7, Z1, C1)
    W("x", -21.2, -20.9, -15.5, 10.5, Z1, C1, [(-4.6, .1, 5.9, 8.3, V), (4.2, 8.6, 5.9, 8.3, V)])
    W("x", -7.7, -7.4, -15.5, 10.5, Z1, C1, [(-10.4, -8., Z1, Z1 + 2.9, D), (-4.6, -2.3, Z1, Z1 + 2.9, D), (3.4, 5.7, Z1, Z1 + 2.9, D)])
    W("y", 10.2, 10.5, -20.9, -19.6, Z1, C1); W("y", 10.2, 10.5, -9.4, -7.7, Z1, C1)
    W("y", -12.5, -12.3, -20.9, -7.7, Z1, C1); W("y", -5.6, -5.4, -20.9, -7.7, Z1, C1); W("y", 2.4, 2.6, -20.9, -7.7, Z1, C1)
    W("x", 7.1, 7.4, -2.4, 15., Z1, C1, [(-1.3, 1., Z1, Z1 + 2.9, D), (1.75, 4.05, Z1, Z1 + 2.9, D)])
    W("y", -5.9, -5.6, 7.4, 22.7, Z1, C1, [(9., 12.8, 7.1, 8.5, V), (16.2, 21.2, 7.1, 8.5, V)])
    W("x", 22.7, 23., -5.9, 18.6, Z1, C1, [(5., 12., 5.9, 8.4, V)])
    W("x", 7.1, 7.4, 15., 18.6, Z1, C1)
    W("y", 1.4, 1.6, 7.4, 22.7, Z1, C1, [(9.5, 11.8, Z1, Z1 + 2.9, D), (17.45, 19.75, Z1, Z1 + 2.9, D)])
    W("x", 14.4, 14.6, -5.6, 1.4, Z1, C1)
    for y0, y1 in ((7.4, 8.), (22.1, 22.7)):
        W("y", 14.7, 15., y0, y1, Z1, C1)
    # the tall stone wall that holds the front together
    W("y", -13.5, -12.95, 3.4, 7.9, 0, 11.6, col="#c9beac")
    ledgestone(w, "y", -13.5, -1, 3.36, 7.94, 0, 11.6); ledgestone(w, "y", -12.95, 1, 3.4, 7.1, 0, C1)
    ledgestone(w, "x", 3.4, -1, -13.55, -12.9, 0, 11.6); ledgestone(w, "x", 7.9, 1, -13.55, -12.9, 0, 11.6)
    k.box(-13.7, -12.75, 3.2, 8.1, 11.6, 11.72, "Stone", LIME, .012)
    # stone on the garage and the kitchen
    gar = [(c - 2.3, c + 2.3, 0, 3.3) for c in BAYS]
    ledgestone(w, "y", -13., -1, -23.07, -7.4, 0, C0 - .1, holes=gar)
    ledgestone(w, "x", -23., -1, -13.07, -2.4, 0, C0 - .06, holes=[(-11.6, -3.9, 2.8, 4.)])
    ledgestone(w, "x", 21., 1, -1.35, 13.05, 0, C0 - .14)
    # wooden battens
    slats(w, "y", -15.5, -1, -21.2, -7.4, Z1 + .08, C1 - .05)
    slats(w, "x", -21.2, -1, -15.5, 10.5, Z1 + .08, C1 - .05, holes=[(-4.7, .2, 5.8, 8.4), (4.1, 8.7, 5.8, 8.4)])
    slats(w, "x", -7.4, 1, -15.5, -13.1, Z1 + .08, C1 - .05); slats(w, "x", -7.4, 1, 6.7, 10.5, Z1 + .08, C1 - .05)
    slats(w, "y", -5.9, -1, 14.2, 23., Z1 + .08, C1 - .05, holes=[(16.1, 21.3, 7., 8.6)])
    slats(w, "x", 7.1, -1, 6.7, 14.9, Z1 + .08, C1 - .05)
    slats(w, "x", -21., -1, -2.3, 13., 0.05, C0 - .1, holes=[(1.1, 9.3, 1.02, 2.8)])
    # ------------------------------------------------------------ glass
    G = lambda *a, **q: P.glazing(f, g, *a, **q)
    G("y", -13., -7.4, -1.25, 0, C1 - .04, mull=[-5.4, -3.3], trans=(3., 5.)); G("y", -13., 1.25, 3.4, 0, C1 - .04, trans=(3., 5.))
    G("y", -13., -1.25, 1.25, 4.1, C1 - .04, trans=(5.,)); f.box(-13.07, -12.93, -1.3, 1.3, 3., 3.07, "Frame", FRAME, .005)
    G("x", -22.85, -11.5, -4., 2.9, 3.9, mull=5)
    G("x", -20.85, 1.2, 9.2, 1.12, 2.7, mull=4)
    G("y", 12.86, -20.2, -7.9, 0, C0, mull=[-17.2, -14.5, -11.7, -9.], skip=(2,))
    G("y", 12.86, -6.6, 6.6, 0, C0, mull=[-4., -1.4, 1.4, 4.], skip=(2,))
    G("y", 12.86, 7.9, 20.2, 0, C0, mull=[10.4, 12.9, 15.4, 18.2], skip=(3,))
    G("y", -1.15, 9.2, 18.8, .06, 3.7, mull=4)
    G("x", -21.05, -4.6, .1, 5.9, 8.3, mull=3); G("x", -21.05, 4.2, 8.6, 5.9, 8.3, mull=3)
    G("y", 10.36, -19.6, -9.4, Z1, C1, mull=4)
    G("y", 6.52, -7.4, 7.1, Z1, C1, mull=[-6.9, -4.1, -1.3, 1.5, 4.3], skip=(1,))
    G("y", -5.75, 9., 12.8, 7.1, 8.5, mull=3, glass="Frost"); G("y", -5.75, 16.2, 21.2, 7.1, 8.5, mull=4)
    G("x", 22.85, 5., 12., 5.9, 8.4, mull=3)
    G("y", 14.86, 8., 22.1, Z1, C1, mull=[10.6, 13.2, 15.8, 18.4, 21.2], skip=(4,))
    for s in ((12.8, 12.95, -20.2, -14.5), (12.8, 12.95, -11.7, -7.9), (12.8, 12.95, -6.6, -1.4), (12.8, 12.95, 1.4, 6.6), (12.8, 12.95, 7.9, 15.4), (12.8, 12.95, 18.2, 20.2)):
        P.slab(*s, 0, C0, "glass")
    for s in ((-13.06, -12.94, -7.4, -1.25), (-13.06, -12.94, 1.25, 3.4)):
        P.slab(*s, 0, C1, "glass")
    P.slab(-13.06, -12.94, -1.25, 1.25, 3., C1, "glass")
    for x, y0, y1, z in ((12.86, -14.5, -11.7, 0.), (12.86, -1.4, 1.4, 0.), (12.86, 15.4, 18.2, 0.), (6.52, -6.9, -4.1, Z1), (14.86, 18.4, 21.2, Z1)):
        top = C0 if z == 0 else C1
        P.slab(x - .06, x + .06, y0, y1, z + 3., top, "glass"); pane(g, "y", x, y0, y1, z + 3.04, top)
        f.box(x - .06, x + .06, y0, y1, z + 3., z + 3.07, "Frame", FRAME, .004); f.box(x - .08, x + .08, y0, y1, z - .004, z + .012, "Metal", "#55585b", .003)
        P.door("DoorGlass", x + .075, (y0 + y1) / 2, z, 0, 2.8, 1)
    for s in ((6.45, 6.6, -7.4, -6.9), (6.45, 6.6, -4.1, 7.1), (10.3, 10.45, -19.6, -9.4), (14.8, 14.95, 8., 18.4), (14.8, 14.95, 21.2, 22.1)):
        P.slab(*s, Z1, C1, "glass")
    # ------------------------------------------------------------ canopy over the front door, and the lit edges
    k.box(-16.6, -13.02, -3.3, 3.3, 4.2, 4.46, "Plaster", WALL, .015)
    k.box(-16.66, -16.6, -3.36, 3.36, 4.16, 4.5, "Metal", "#3c3f42", .006)
    boards(w, -16.6, -13.1, -3.3, 3.3, 4.18, "y", .12, col=TEAK)
    k.box(-12.98, -12.86, -1.5, 1.5, 3.06, 4.1, "Wood", WALNUT, .01)          # the board above the door, for his name
    k.box(-13.16, -13.04, -1.42, 1.42, 3.12, 4.06, "Wood", WALNUT, .01)
    # soffits in warm wood with a line of light
    boards(w, -15.45, -13.05, -21.1, -7.45, C0 - .1, "y", .14, col=TEAK)
    boards(w, -5.85, -1.35, 7.45, 22.95, C0 - .14, "x", .14, col=TEAK)
    boards(w, 13.05, 18.55, 7.45, 22.95, C0 - .14, "x", .14, col=TEAK)
    boards(w, -15.85, -15.55, -24.9, -7.45, C1 - .04, "y", .15, col=TEAK); boards(w, -15.5, 10.8, -24.95, -21.28, C1 - .04, "x", .14, col=TEAK)
    boards(w, -14.95, -13.05, -7.35, 7.35, C1 - .04, "y", .14, col=TEAK); boards(w, 6.6, 8.15, -7.35, 7.05, C1 - .04, "y", .14, col=TEAK)
    boards(w, 15.02, 18.6, 7.45, 22.65, C1 - .04, "x", .14, col=TEAK)
    for a in (("y", -15.35, -21., -7.6, C0 - .1), ("y", -5.75, 7.6, 22.8, C0 - .14), ("y", 18.4, 7.6, 22.8, C0 - .14), ("y", -15.7, -24.8, -7.5, C1 - .04), ("x", -24.8, -15.7, 10.7, C1 - .04),
              ("y", -14.8, -7.3, 7.3, C1 - .04), ("y", 18.45, 7.6, 22.6, C1 - .04), ("y", 13.5, -21.3, -7.5, C0 - .07), ("y", 13.5, -7.3, 7.3, C0 - .07), ("y", -16.45, -3.2, 3.2, 4.18)):
        glowline(k, *a)
    spots(k, P, [(-14.2, y) for y in (-22., -17.7, -12.7, -8.2)], C0 - .1, [(-14.3, -15.2)], 90., 12.)
    spots(k, P, [(-14.9, -2.), (-14.9, 0.), (-14.9, 2.)], 4.18, [(-14.9, 0.)], 60., 8.)
    spots(k, P, [(x, y) for x in (14.6, 16.8) for y in (9.5, 13., 16.5, 20.)], C0 - .14, [(15.6, 15.)], 70., 11.)
    spots(k, P, [(-3.6, y) for y in (9.5, 13., 16.5, 20.)], C0 - .14)
    spots(k, P, [(16.8, y) for y in (9.5, 13., 16.5, 20.)], C1 - .04)
    # round columns under the balcony
    for y in (7.9, 22.5):
        k.cyl(18.1, y, 0., C0 - .14, .16, "Plaster", WALL, 28); k.cyl(18.1, y, 0., .05, .22, "Metal", "#6a6d70", 28)
        P.slab(17.95, 18.25, y - .15, y + .15, 0, C0, "column")
    # ------------------------------------------------------------ railings
    R = lambda *a, **q: P.railing(f, g, *a, **q)
    R("x", -3.4, -12.9, -5.4, Z1); R("y", -5.4, -3.4, -.4, Z1); R("x", -.4, -5.4, -2.4, Z1); R("y", -2.4, -.4, 3.5, Z1)
    R("y", 13.45, -7.3, 7.1, Z1); R("x", -7.3, 10.55, 13.45, Z1)
    R("y", 18.45, 7.45, SLIDE_GAP[0], Z1); R("y", 18.45, SLIDE_GAP[1], 22.65, Z1)
    # roof
    R("x", -24.8, -15.7, 10.7, Z2); R("y", -15.7, -24.8, -7.5, Z2); R("y", 10.7, -24.8, -7.5, Z2)
    R("x", -7.5, -15.7, -14.85, Z2); R("y", -14.85, -7.5, 3.3, Z2); R("x", 7.45, -12.9, -6.45, Z2)
    R("x", -7.5, 8.05, 10.7, Z2); R("y", 8.05, -7.5, 7.5, Z2); R("x", 7.5, 8.05, 19., Z2)
    R("y", 19., 7.5, 23.5, Z2); R("x", 23.5, -6.45, 19., Z2); R("y", -6.45, 7.45, 23.5, Z2)
    P.slab(-14.95, -13.4, 3.3, 3.5, Z2, Z2 + 1.1, "rail"); P.slab(-13.5, -12.95, 7.9, 7.5, Z2, Z2 + 1.1)
    R("x", 3.35, -14.85, -13.5, Z2, solid=False)
    # skylight above the hall
    x0, x1, y0, y1 = SKY_L
    for r in minus((x0 - .25, x1 + .25, y0 - .25, y1 + .25), [SKY_L]):
        k.box(*r, Z2 - .05, Z2 + .5, "Plaster", WALL, .01)
    for i in range(4):
        f.box(x0 + (x1 - x0) * i / 3 - .04, x0 + (x1 - x0) * i / 3 + .04, y0, y1, Z2 + .42, Z2 + .54, "Frame", FRAME, .005)
    for y in (y0, y1):
        f.box(x0, x1, y - .04, y + .04, Z2 + .42, Z2 + .54, "Frame", FRAME, .005)
    g.plane(x0, x1, y0, y1, Z2 + .5, "Glass")
    P.slab(x0 - .25, x1 + .25, y0 - .25, y1 + .25, Z2 - .2, Z2 + .9, "skylight")
    pavilion(P, k, f, g, w, HOLE2)
    return HOLE2


def pavilion(P, k, f, g, w, hole):
    """The third volume: stair, lift and shade on the roof."""
    z0, z1 = Z2, Z2 + 3.5
    x0, x1, y0, y1 = -2.6, 7.2, -3.9, 7.2
    k.box(x0 - 1.3, x1 + .9, y0 - 1., y1 + 1.3, z1, z1 + .34, "Plaster", WALL, .02)
    boards(w, x0 - 1.25, x1 + .85, y0 - .95, y1 + 1.25, z1 - .02, "y", .14, col=TEAK)
    P.slab(x0 - 1.3, x1 + .9, y0 - 1., y1 + 1.3, z1, z1 + .34, "pavilion roof")
    P.wall(k, "y", x1 - .3, x1, y0, y1, z0, z1); slats(w, "y", x1, 1, y0, y1, z0 + .03, z1 - .03)
    P.wall(k, "x", y0, y0 + .3, 2.8, x1, z0, z1); slats(w, "x", y0, -1, 2.8, x1, z0 + .03, z1 - .03)
    P.glazing(f, g, "x", y0 + .14, x0, 2.8, z0, z1, mull=2)
    P.slab(x0, 2.8, y0 + .08, y0 + .2, z0, z1, "glass")
    P.glazing(f, g, "y", x0 + .14, y0, y1, z0, z1, mull=[-1., 1.6, 4.4], skip=(1,))
    P.slab(x0 + .08, x0 + .2, y0, -1., z0, z1, "glass"); P.slab(x0 + .08, x0 + .2, 1.6, y1, z0, z1, "glass")
    P.glazing(f, g, "x", y1 - .14, x0, x1 - .3, z0, z1, mull=[-.2, 2.6], skip=(1,))
    P.slab(x0, -.2, y1 - .2, y1 - .08, z0, z1, "glass"); P.slab(2.6, x1, y1 - .2, y1 - .08, z0, z1, "glass")
    # around the stairwell
    P.railing(f, g, "y", hole[0] - .06, hole[2], hole[3], z0); P.railing(f, g, "x", hole[3] + .06, hole[0] - .06, x1 - .3, z0)
    P.slab(hole[1], hole[1] + .5, hole[2], hole[3], z0, z0 + 1.1, "rail")
    glowline(k, "x", y1 + 1.15, x0 - 1.1, x1 + .7, z1 - .02); glowline(k, "y", x0 - 1.15, y0 - .9, y1 + 1.15, z1 - .02)
    spots(k, P, [(0., 2.), (0., 5.), (2.5, 2.), (2.5, 5.), (5., 0.)], z1 - .02, [(1.2, 3.4)], 80., 10.)
