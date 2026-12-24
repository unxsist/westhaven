"""The launch centre by the sea from the outside: the platform with its flame trench, the table, the tower, the gate, mission control, the assembly hall,
the tanks (one is a globe, one the moon), the water tower that is a whale, the masts, the great cushion, the dish, the rocket garden, the landing circles
and all the ground between them. Local metres of lanceerplan.py: x east, y south from the middle of the pad, z above the sea, the ground at 3."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *
import lanceerplan as L
from kade import smooth
from vlucht import snij, oprond, vorm, plaatje, letters, band, lint, poot, WIT, ZWART, neusvorm
from lanceerplan import G, F as VLOER, DECK, TABLE, SEAT
ROOD, BLAUW, ZEE, ZON = "#d5452b", "#17386b", "#2f7fc4", "#f3b61f"
OWN_ = OWNPAINT


def opvlak(part, outline, p, right, up, mat, col, lift=.0):
    """A flat shape (u to the right, v up) on a wall at p, as whoever stands before it sees it."""
    V, T = vorm(outline)
    right, up = unit(np.asarray(right, float)), unit(np.asarray(up, float))
    out = np.cross(up, right)
    P = np.asarray(p, float) + V[:, :1] * right + V[:, 1:2] * up + out * lift
    n = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]])
    bad = (n @ out) < 0
    T = T.copy()
    T[bad] = T[bad][:, ::-1]
    T = T[np.linalg.norm(n, axis=1) > 1e-9]
    part.add(mat, P, T, np.broadcast_to(out, (len(T), 3, 3)), None, col)
    return part


def rand(o, w):
    """A closed outline made wider by w."""
    o = np.asarray(o, float)
    d = unit(np.roll(o, -1, 0) - np.roll(o, 1, 0))
    s = 1 if area(o) > 0 else -1
    return o + np.column_stack([d[:, 1], -d[:, 0]]) * w * s


def lampje(p, x, y, z, col="#ffb01e", r=.12):
    p.ball((x, y, z), r, "knipper", col, 10, 5)


def schijnwerper(p, at, yaw, tilt=.5, s=1.):
    q = Part()
    q.box(-.05, .45, -.55, .55, -.40, .40, "lak", "#3c4349", .05)
    q.box(.45, .47, -.48, .48, -.33, .33, "bordlicht", "#fff2d6", 0)
    q.pipe([(.2, -.66, 0), (.2, -.66, -.7), (.2, .66, -.7), (.2, .66, 0)], .04, "lak", "#3c4349", 6)
    w = Part().put(q, R=roty(tilt))
    p.put(w, [at], yaw, s)


# ------------------------------------------------------------ the platform
def berg():
    p = Part()
    x0, x1, y0, y1 = L.PAD
    t0, t1, h = L.TRENCH
    sx, sy, sr = L.SHAFT
    # the floor, with the trench and the shaft cut out
    out = [(x0, y0), (x1, y0), (x1, -h), (L.RAMP[0], -h), (L.RAMP[1], -h), (L.RAMP[1], h), (L.RAMP[0], h), (x1, h), (x1, y1), (x0, y1)]
    hole = circle(sx, sy, sr, 48)
    p.plate(out, [hole], DECK, 0, "grondhof")
    p.lathe([(sr, DECK), (sr, DECK - .3)], "staal", "#6d7378", 48, (sx, sy, 0))
    a = np.linspace(0, 2 * PI, 49)[:-1]
    ring = np.stack([np.column_stack([sx + (sr + .02) * np.cos(a), sy + (sr + .02) * np.sin(a), a * 0 + DECK - 28.0]), np.column_stack([sx + (sr + .02) * np.cos(a), sy + (sr + .02) * np.sin(a), a * 0 + DECK])], 0)
    p.sheet(ring, "beton", "#8d8a82", None, True, False, True)                       # the shaft from the inside
    for z in np.arange(DECK - 24, DECK - 1, 3.2):
        p.pipe(np.column_stack([sx + (sr - .02) * np.cos(a), sy + (sr - .02) * np.sin(a), a * 0 + z]), .06, "bordlicht", "#ffd9a0", 6, loop=True)
    # walls: concrete with pillars, a dark foot, an edge that stands out
    line = [(x0, y0), (x1, y0), (x1, -h)]
    def muur(a_, b_, z0=1.0, z1=DECK):
        a_, b_ = np.array(a_, float), np.array(b_, float)
        p.wall([a_, b_], z0, z1, "beton", "#d8d5cc", False)
        d = unit(b_ - a_)
        o = np.array([d[1], -d[0]])
        n = max(1, int(round(np.linalg.norm(b_ - a_) / 6.)))
        for k in range(n + 1):
            c = a_ + (b_ - a_) * k / n
            q = Part().box(-.45, .45, -.02, .42, z0, z1 - .9, "beton", "#c9c6bc", .06)
            p.put(q, [(c[0], c[1], 0)], math.atan2(-d[1], -d[0]))
        q0, q1 = a_ + o * .0, b_ + o * .0
        p.sweep([(*q0, z1 - .42), (*q1, z1 - .42)], [(-.05, -.42), (.55, -.42), (.55, .42), (-.05, .42)] if False else [(-.55, -.42), (.05, -.42), (.05, .42), (-.55, .42)], "beton", "#e2dfd6", up=(0, 0, 1))
    muur((x0, y0), (x1, y0))
    muur((x1, y0), (x1, -h))
    muur((x1, h), (x1, y1))
    muur((x1, y1), (x0, y1))
    muur((x0, y1), (x0, L.STAIRS[2]))
    muur((x0, -L.STAIRS[2]), (x0, y0))
    # the trench: soot on its walls, a floor of bricks that climbs, pipes that spray water
    for s in (-1, 1):
        a_, b_ = ((L.RAMP[1], s * h), (x1, s * h)) if s < 0 else ((x1, s * h), (L.RAMP[1], s * h))
        xs = np.linspace(a_[0], b_[0], 15)
        P = np.stack([np.column_stack([xs, xs * 0 + s * h, xs * 0 + 1.0]), np.column_stack([xs, xs * 0 + s * h, xs * 0 + DECK])], 1)
        col = np.zeros((14, 1, 4), F)
        for k in range(14):
            d = abs((xs[k] + xs[k + 1]) / 2 - 0.)
            col[k, 0] = rgb("#d0ccc2") * np.array([1, 1, 1, 1], F)
            col[k, 0, :3] *= .26 + .5 * min(1, d / 30.)
        p.sheet(P, "beton", col, None, False, flip=True)
        p.cyl((-4.0, s * (h - .5), DECK - 1.0), (x1 - 1, s * (h - .5), DECK - 1.0), .32, "lakroest", "#3f79ad", 16)
        for x in np.arange(-2., x1 - 2, 3.2):
            p.cyl((x, s * (h - .5), DECK - 1.0), (x, s * (h - 1.5), DECK - 1.7), .13, "lakroest", "#3f79ad", 10, .22)
        for x in (4., 16., 27.):
            p.box(x - .1, x + .1, s * h - .35, s * h + .02, DECK - 1.5, DECK - .5, "staal", "#53585d", .02)
    xs = np.linspace(L.RAMP[1], L.RAMP[0], 9)
    P = np.stack([np.column_stack([xs, xs * 0 - h, np.interp(xs, [L.RAMP[1], L.RAMP[0]], [DECK, VLOER])]), np.column_stack([xs, xs * 0 + h, np.interp(xs, [L.RAMP[1], L.RAMP[0]], [DECK, VLOER])])], 1)
    p.sheet(P, "beton", "#5f5a53", None, False)
    p.plate([(L.RAMP[0], -h), (x1 + 6, -h), (x1 + 6, h), (L.RAMP[0], h)], (), VLOER, 0, "grondhof")
    for k in range(10):                                                   # ribs on the slope that split the fire
        x = L.RAMP[1] + 1.2 + 1.4 * k
        z = np.interp(x, [L.RAMP[1], L.RAMP[0]], [DECK, VLOER])
        p.boxes([[x - .10, x + .10, -h + .1, h - .1, z - .1, z + .07]], "staal", "#5a4a40", .02)
    # the stairs of eight metres wide, with cheeks, a rail in the middle and lights in the steps
    sx0, sx1, half = L.STAIRS
    n = 32
    i = np.arange(n)
    going = (sx1 - sx0) / n
    rise = (DECK - G) / n
    p.boxes(np.column_stack([sx0 + i * going, i * 0 + sx1, i * 0 - half + .2, i * 0 + half - .2, G + i * rise - .02, G + (i + 1) * rise]), "beton", "#dedbd2", .012)
    p.boxes(np.column_stack([sx0 + i * going, sx0 + i * going + .05, i * 0 - half + .2, i * 0 + half - .2, G + (i + 1) * rise - .001, G + (i + 1) * rise + .006]), "lijnhof", SAFETY, 0)
    for s in (-1, 1):
        q = Part().prism([(sx0 - .6, 0.), (sx0 - .6, 1.1), (sx1, DECK - G + 1.1), (sx1, 0.)], -.28, .28, "beton", "#e2dfd6")
        R = np.array([[1.0, 0, 0], [0, 0, 1.0], [0, 1.0, 0]])
        w = Part()
        for P_, T_, N_, U_, C_ in [c for l in q.pack().mats.values() for c in l]:
            PP = P_[:, [0, 2, 1]] + [0, s * half, G]
            NN = None if N_ is None else N_[..., [0, 2, 1]]
            w.add("beton", PP, T_[:, ::-1], None if NN is None else NN[:, ::-1], None, C_)
        p.merge(w)
        for k in range(1, 8):
            x = sx0 + k * 1.5
            zz = G + (x - sx0) / (sx1 - sx0) * (DECK - G)
            p.box(x - .16, x + .16, s * half - s * .30 - .012, s * half - s * .30 + .012, zz + .22, zz + .38, "glow", rgb("#ffdf9e", 1.), 0)
    p.cyl((sx0 + .1, 0, G + 1.05), (sx1, 0, DECK + 1.0), .045, "staal", "#c9ced2", 12)
    for k in range(9):
        x = sx0 + .1 + k * (sx1 - sx0 - .2) / 8
        zz = G + (x - sx0) / (sx1 - sx0) * (DECK - G)
        p.cyl((x, 0, zz), (x, 0, zz + 1.0), .035, "staal", "#c9ced2", 10)
    # railings all round, along the trench too, and round the shaft
    c = .12
    reling(p, [(x0 + c, -half, DECK), (x0 + c, y0 + c, DECK), (x1 - c, y0 + c, DECK), (x1 - c, -h - c, DECK), (L.RAMP[0] - 6, -h - c, DECK)], 1.1, 2.0, "lak", SAFETY)
    reling(p, [(x0 + c, half, DECK), (x0 + c, y1 - c, DECK), (x1 - c, y1 - c, DECK), (x1 - c, h + c, DECK), (L.RAMP[0] - 6, h + c, DECK)], 1.1, 2.0, "lak", SAFETY)
    r = L.RING
    reling(p, [(sx - r, sy - r, DECK), (sx + r, sy - r, DECK), (sx + r, sy + r, DECK), (sx - r, sy + r, DECK)], 1.15, 1.7, "lak", ROOD, loop=True)
    for qx in (-1, 1):
        for qy in (-1, 1):
            lampje(p, sx + qx * r, sy + qy * r, DECK + 1.32, "#ff6a1e")
    # paint: a circle round the rocket, stripes at the shaft, arrows, the great number
    z = DECK + .012
    lijn(p, circle(0, 0, 16.5, 72)[8:29], .45, z, "lijnhof", SAFETY)
    lijn(p, circle(0, 0, 16.5, 72)[44:65], .45, z, "lijnhof", SAFETY)
    lijn(p, circle(0, 0, 17.3, 72)[8:29], .15, z, "lijnhof", ROOD)
    lijn(p, circle(0, 0, 17.3, 72)[44:65], .15, z, "lijnhof", ROOD)
    for k in range(24):
        a0 = k * PI / 12
        strip = [(sx + rr * math.cos(t), sy + rr * math.sin(t)) for rr, t in ((sr + .1, a0), (sr + .75, a0 + .05), (sr + .75, a0 + .05 + PI / 24), (sr + .1, a0 + PI / 24))]
        flatten(p, strip, z, "lijnhof", SAFETY if k % 1 == 0 else ZWART)
    cijfers(p, "1", -22.0, 18.0, z, 9.0, "lijnhof", "#f4f4ee", PI / 2)
    cijfers(p, "WESTHAVEN", -22.0, -20.0, z, 3.0, "lijnhof", "#f4f4ee", PI / 2)
    lijn(p, [(-28.0, 0), (-11.5, 0)], .18, z, "lijnhof", "#f4f4ee", (1.2, .8))
    for s in (-1, 1):
        lijn(p, [(-28.5, s * 1.8), (-10.0, s * 1.8), (-7.0, -21.0 if s < 0 else s * 1.8)] if s < 0 else [(-28.5, 1.8), (-10.0, 1.8)], .12, z, "lijnhof", SAFETY)
    cijfers(p, "TOREN", -12.4, -24.0, z, 1.0, "lijnhof", "#f4f4ee", PI / 2)
    # at the walls: doors, great numbers, pipes to the tanks, boxes with cables, extinguishers
    for y in (-14.0, 14.0):
        p.box(x0 - .10, x0 + .02, y - 1.3, y + 1.3, G, G + 2.9, "lak", ZEE, .03)
        p.box(x0 - .13, x0 - .08, y - .02, y + .02, G, G + 2.9, "lak", "#1d2a3c", 0)
        p.box(x0 - .16, x0 + .02, y - 1.5, y + 1.5, G + 2.9, G + 3.15, "lak", "#dfe3e3", .03)
        p.box(x0 - .22, x0 - .14, y - .5, y + .5, G + 3.4, G + 3.6, "glow", rgb("#ffe7bb", 1.), 0)
    for k, y in enumerate((-29.0, 21.0)):
        write_on(p, "LANCEERPLATFORM", (x0 - .06, y - (7. if k == 0 else 3.4) + 5.0, G + 4.6), (0, 1, 0), (0, 0, 1), .85, .04, "laknieuw", BLAUW, FONT)
    for y in (y0 + 5, y1 - 5):
        p.pipe([(x1 + 40, y, G + .8), (x1 + 2.2, y, G + .8), (x1 + 1.2, y, G + 1.8), (x1 + 1.2, y, DECK + 1.2), (x1 - 3.0, y, DECK + 1.6)] if False else [(x0 + 6, y, DECK + .5), (x0 + 6, y, DECK + .5001)], .01, "staal", "#aeb4b8", 6) if False else None
    for x, y in ((-26., 22.), (-10., 22.5), (22., 21.), (-26., -33.), (24., -33.)):
        q = Part().box(-1.3, 1.3, -.5, .5, .1, 1.9, "lak", "#dfe3e3", .05)
        for k in range(3):
            q.box(-1.2 + .8 * k, -.5 + .8 * k, .49, .53, .25, 1.75, "lak", "#c9cfd1", .02)
            q.ball((-.85 + .8 * k, .54, 1.5), .04, "bordlicht", ["#46d36a", "#ffc02e", "#ff4a2e"][k], 8, 4)
        q.box(-1.4, 1.4, -.6, .6, 0, .12, "beton", "#c9c6bc", .02)
        p.put(q, [(x, y, DECK)], 0. if y < 0 else PI)
    for x, y in ((-15., 24.4), (6., 24.4), (-18., -36.4), (15., -36.4)):
        p.cyl((x, y, DECK), (x, y, DECK + .8), .16, "laknieuw", ROOD, 12)
        p.ball((x, y, DECK + .85), .17, "laknieuw", ROOD, 12, 6)
        for s in (-1, 1):
            p.cyl((x + s * .14, y, DECK + .55), (x + s * .30, y, DECK + .55), .08, "laknieuw", "#e6e2d8", 10)
    for x, y, w in ((-28.5, -36.5, .8), (28.5, -36.5, 2.4), (-28.5, 24.5, -.7), (28.5, 24.5, -2.4)):
        p.cyl((x, y, DECK), (x, y, DECK + 7.5), .13, "lak", "#53585d", 12, .09)
        schijnwerper(p, (x, y, DECK + 7.7), w, -.5, 1.2)
        schijnwerper(p, (x, y, DECK + 6.6), w + .3, -.55, 1.2)
    return p


def tafel():
    """The launch table: four legs, a frame with a hole for the engines, four claws that hold the rocket until it may go."""
    p = Part()
    lx, ly, r = L.LEGS
    K = "#5b6670"
    for sx_ in (-1, 1):
        for sy_ in (-1, 1):
            x, y = sx_ * lx, sy_ * ly
            p.box(x - r, x + r, y - r, y + r, DECK, DECK + .8, "beton", "#c9c6bc", .08)
            p.box(x - r * .78, x + r * .78, y - r * .78, y + r * .78, DECK + .8, TABLE - 1.9, "lak", K, .10)
            for z in (DECK + 1.6, DECK + 3.6, DECK + 5.6):
                p.box(x - r * .82, x + r * .82, y - r * .82, y + r * .82, z - .12, z + .12, "lak", "#48525b", .03)
            for k in range(4):
                p.boxes([[x - r * .80, x + r * .80, y - r * .80, y + r * .80, DECK + .82 + .3 * k, DECK + .82 + .3 * k + .15]], "lak", SAFETY if k % 2 else ZWART, 0)
    z0, z1 = TABLE - 1.9, TABLE - .9
    for x0, x1, y0, y1 in ((-10.5, 10.5, -11.2, -4.7), (-10.5, 10.5, 4.7, 11.2), (-10.5, -9.1, -4.7, 4.7), (9.1, 10.5, -4.7, 4.7)):
        p.box(x0, x1, y0, y1, z0, z1, "lak", K, .05)
    p.box(-10.3, 10.3, -11.0, -4.8, z1, z1 + .012, "traanplaat", "#9aa2a8", 0)
    p.box(-10.3, 10.3, 4.8, 11.0, z1, z1 + .012, "traanplaat", "#9aa2a8", 0)
    # a collar of heat-proof steel in the hole, soot-black, and the claws
    o = rrect(-9.1, 9.1, -4.7, 4.7, 1.2)
    p.wall(o[::-1], z0 - 1.2, z1 + .1, "staal", "#4a3f38", True)
    p.wall(rand(o, .12), z0 - 1.2, z0, "staal", "#3a322d", True)
    reling(p, [(-10.4, -11.1, z1), (10.4, -11.1, z1)], 1.1, 1.7, "lak", SAFETY)
    reling(p, [(-10.4, 11.1, z1), (10.4, 11.1, z1)], 1.1, 1.7, "lak", SAFETY)
    for s in (-1, 1):
        reling(p, [(s * 10.4, -11.1, z1), (s * 10.4, 11.1, z1)], 1.1, 1.7, "lak", SAFETY)
        ladder(p, s * 10.75, 7.0, DECK, z1 + 1.0, 0. if s < 0 else PI, cage=False)
        for x in (-6.0, 6.0):                                                   # tail masts with thick hoses
            q = Part().box(-.7, .7, -.6, .6, 0, 4.4, "lak", "#e8e6dd", .12)
            q.box(-.72, .72, -.62, .62, 3.2, 3.6, "lak", OWN_, .02)
            q.pipe([(-.3, -.5, 3.8), (-.3, -1.3, 4.0), (-.3, -2.0, 3.3)], .16, "rubber", "#25282b", 10)
            q.pipe([(.3, -.5, 3.4), (.3, -1.2, 3.5), (.3, -1.9, 2.9)], .12, "staal", "#c9ced2", 10)
            p.put(q, [(x, s * 7.0, z1)], 0. if s > 0 else PI)
    for k in range(4):
        a = PI / 4 + k * PI / 2
        q = Part().box(3.9, 5.3, -.5, .5, -1.2, .0, "lak", "#48525b", .06)
        q.pipe([(5.0, 0, 0), (5.0, 0, 1.6), (4.35, 0, 2.6)], .22, "lak", SAFETY, 12)
        p.put(q, [(0, 0, TABLE)], a)
        p.cyl((3.9 * math.cos(a), 3.9 * math.sin(a), TABLE - .3), (8.6 * math.cos(a) , 5.6 * math.sin(a), z1 - .2), .30, "lak", K, 12)
    for x in (-9.6, 9.6):
        for y in (-10.4, 10.4):
            schijnwerper(p, (x, y, z1 + .9), math.atan2(-y, -x), -.9, .9)
    return p


def toren():
    p = Part()
    x, y, h = L.TOWER
    top = SEAT
    e = h - .35
    cs = np.array([(-e, -e), (e, -e), (e, e), (-e, e)]) + [x, y]
    H = L.TOWER_TOP
    p.boxes(np.column_stack([cs[:, 0] - .35, cs[:, 0] + .35, cs[:, 1] - .35, cs[:, 1] + .35, cs[:, 0] * 0 + DECK, cs[:, 0] * 0 + H]), "lak", ROOD, .05)
    zs = np.r_[DECK, np.linspace(DECK + 6.5, SEAT, 11), H]
    for k in range(len(zs) - 1):
        z0, z1 = zs[k], zs[k + 1]
        for i in range(4):
            a, b = cs[i], cs[(i + 1) % 4]
            d = unit(b - a)
            if z1 <= SEAT + .1:
                p.boxes([[min(a[0], b[0]) - (.18 if d[0] == 0 else 0), max(a[0], b[0]) + (.18 if d[0] == 0 else 0), min(a[1], b[1]) - (.18 if d[1] == 0 else 0), max(a[1], b[1]) + (.18 if d[1] == 0 else 0), z1 - .5, z1 - .1]], "lak", ROOD, .02)
                if not (k == 0 and i == 3):
                    p.cyls([(*a, z0), (*b, z0)], [(*b, z1 - .3), (*a, z1 - .3)], .13, "lak", ROOD, 10)
                    m = (a + b) / 2
                    p.box(m[0] - .30, m[0] + .30, m[1] - .30, m[1] + .30, (z0 + z1) / 2 - .35, (z0 + z1) / 2 + .35, "lak", "#b83a24", .04) if False else None
    # wire on all sides, so that nobody falls out and the wind blows through; the door in the west
    for i in range(4):
        a, b = cs[i], cs[(i + 1) % 4]
        d = unit(b - a)
        o = np.array([d[1], -d[0]]) * .20
        z0 = DECK if i != 3 else DECK + 3.2
        g = lambda a_, b_, z0_, z1_: p.sheet(np.array([[(*(a_ + o), z0_), (*(a_ + o), z1_)], [(*(b_ + o), z0_), (*(b_ + o), z1_)]], float), "gaas", "#c98a7c", np.array([[(0, 0), (0, z1_ - z0_)], [(np.linalg.norm(b_ - a_), 0), (np.linalg.norm(b_ - a_), z1_ - z0_)]]), False)
        g(a, b, z0, SEAT - .6)
        if i == 3:                                                            # beside the door
            mid = (a + b) / 2
            g(a, mid - d * 1.8, DECK, DECK + 3.2)
            g(mid + d * 1.8, b, DECK, DECK + 3.2)
    # floors of grating with a hole for the lift, a stair that zigzags along the north side
    for z in zs[1:-2]:
        rooster(p, x - e, x - .7, y - e, y + e, z, "lak", "#7d8388", .24)
        rooster(p, x + 2.7, x + e, y - e, y + e, z, "lak", "#7d8388", .24)
        p.cyl((x - 2.5, y - e + .4, z - .6), (x - 2.5, y - e + .8, z - .7), .05, "glow", rgb("#ffe7bb", 1.), 8)
    # rails of the lift
    for xx in (-.75, 2.75):
        p.box(x + xx - .08, x + xx + .08, y - .12, y + .12, DECK, SEAT + 3.4, "staal", "#8a9095", 0)
    p.box(x + .95, x + 1.05, y + 1.55, y + 1.65, DECK, SEAT + 3.6, "staal", "#53585d", 0)
    p.box(x - .9, x + 2.9, y - .3, y + .3, SEAT + 3.4, SEAT + 3.8, "lak", "#e8b21e", .03)
    p.cyl((x + 1.0, y - .22, SEAT + 4.2), (x + 1.0, y + .22, SEAT + 4.2), .55, "staal", "#6d7378", 24)
    # the door: a frame with a name over it
    for s in (-1, 1):
        p.box(x - h - .12, x - h + .5, y + s * 1.95 - .18, y + s * 1.95 + .18, DECK, DECK + 3.3, "lak", SAFETY, .03)
    p.box(x - h - .12, x - h + .5, y - 2.1, y + 2.1, DECK + 3.2, DECK + 4.3, "lak", SAFETY, .03)
    write_on(p, "NAAR BOVEN", (x - h - .13, y, DECK + 3.75), (0, 1, 0), (0, 0, 1), .62, .04, "laknieuw", BLAUW, FONT)
    p.box(x - h - .16, x - h - .11, y - 1.7, y + 1.7, DECK + 4.40, DECK + 4.52, "bordlicht", "#46d36a", 0)
    # the top floor: plates, railings with the gap for the arm, a roof with a lamp, a bench to look from
    p.box(x - h, x - .75, y - h, y + h, SEAT - .5, SEAT, "traanplaat", "#aab1b6", .02)
    p.box(x + 2.75, x + h, y - h, y + h, SEAT - .5, SEAT, "traanplaat", "#aab1b6", .02)
    p.box(x - .75, x + 2.75, y - h, y - 1.6, SEAT - .5, SEAT, "traanplaat", "#aab1b6", .02)
    p.box(x - .75, x + 2.75, y + 1.7, y + h, SEAT - .5, SEAT, "traanplaat", "#aab1b6", .02)
    c = h - .08
    reling(p, [(x - 1.65, y + c, SEAT), (x - c, y + c, SEAT), (x - c, y - c, SEAT), (x + c, y - c, SEAT), (x + c, y + c, SEAT), (x + 1.65, y + c, SEAT)], 1.1, 1.5, "lak", SAFETY)
    p.box(x - h - .2, x + h + .2, y - h - .2, y + h + .2, H, H + .8, "lak", "#c23c25", .08)
    p.box(x - 3.0, x + 4.4, y - 2.4, y + 4.4, H - .12, H, "lak", "#e9ebe8", 0)
    for sx_ in (-3.4, 3.4):
        p.box(x + sx_ - .9, x + sx_ + .9, y + 1.9, y + 2.2, H - .22, H - .10, "glow", rgb("#fff2d6", 1.), 0)
    for k in range(3):                                                        # braces of the upper part
        pass
    p.cyls(np.column_stack([cs, [SEAT + 2.6] * 4]), np.column_stack([np.roll(cs, -1, 0), [H - .3] * 4]), .10, "lak", ROOD, 8)
    p.cyls(np.column_stack([np.roll(cs, -1, 0), [SEAT + 2.6] * 4]), np.column_stack([cs, [H - .3] * 4]), .10, "lak", ROOD, 8)
    # the rails for the arms on the front, tall and yellow, with a toothed rack
    for s in (-1, 1):
        ibeam(p, (x + s * 5.6, y + h + .1, 40.0), (x + s * 5.6, y + h + .1, H), .5, .36, .05, "lak", "#e8b21e", up=(0, 1, 0))
        for z in np.arange(42, H, 8.):
            p.box(x + s * 4.9, x + s * 5.6, y + h - .5, y + h, z - .15, z + .15, "lak", "#e8b21e", .02)
    # the name on the back and the sides, in letters of lamps, and a star on top of the word
    for right, at in (((0, -1, 0), (x + h + .28, y, 0)), ((-1, 0, 0), (x, y - h - .28, 0))):
        for i, ch in enumerate("WESTHAVEN"):
            zz = 74.0 - i * 5.0
            o = np.cross((0, 0, 1), right)
            p_ = np.array([at[0], at[1], zz])
            opvlak(p, rrect(-2.0, 2.0, -2.25, 2.25, .5), p_, right, (0, 0, 1), "laknieuw", "#1b2430", .02)
            write_on(p, ch, p_ + o * .06 - np.array([0, 0, 1.25]), right, (0, 0, 1), 3.6, .12, "bordlicht", "#ffe9b8", FONT)
    # pipes and cables that climb along the corner
    for k, (dx, col, r) in enumerate(((-3.9, "#c9ced2", .20), (-3.3, "#3f79ad", .16), (-2.8, "#e8e6dd", .13), (3.6, "#c9ced2", .18))):
        p.cyl((x + dx, y + h + .32, DECK), (x + dx, y + h + .32, 74.0), r, "lak", col, 12)
        for z in np.arange(DECK + 3, 74, 6.):
            p.box(x + dx - r - .06, x + dx + r + .06, y + h - .1, y + h + .36, z - .08, z + .08, "staal", "#7d8489", 0)
    for z in (30.0, 54.0, H + .9):
        for sx_, sy_ in ((-1, -1), (1, -1)):
            p.ball((x + sx_ * (h + .1), y + sy_ * (h + .1), z), .24, "knipper", "#ff3b22", 12, 6)
    return p


def poort():
    """The gate where he may come along: two little rockets that carry a bow of lamps, on a painted circle."""
    p = Part()
    x = L.GATE
    for s in (-1, 1):
        q = Part()
        q.lathe([(1.0, 0), (1.0, .3), (.8, .5)], "beton", "#c9c6bc", 32)
        q.lathe([(.62, .5), (.62, 5.6), (.60, 6.2), (.52, 6.9), (.36, 7.6), (.14, 8.15), (.01, 8.3)], "laknieuw", WIT, 40, hard=30)
        band(q, .62, 1.6, 2.6, "laknieuw", OWN_, lift=.012, seg=40)
        band(q, .62, 4.6, 4.9, "laknieuw", ZWART, lift=.012, seg=40)
        band(q, .62, 5.0, 5.6, "laknieuw", OWN_, lift=.012, seg=40)
        for k in range(4):
            a = PI / 4 + k * PI / 2
            f = Part().prism([(.55, 0), (1.35, 0), (1.35, .55), (.55, 2.1)], -.05, .05, "laknieuw", ROOD)
            w = Part()
            for P_, T_, N_, U_, C_ in [c for l in f.pack().mats.values() for c in l]:
                w.add("laknieuw", P_[:, [0, 2, 1]], T_[:, ::-1], None if N_ is None else N_[..., [0, 2, 1]][:, ::-1], None, C_)
            q.put(w, [(0, 0, .5)], a)
        for h_ in (3.4,):
            for t in (0, PI / 2, PI, -PI / 2):
                plaatje(q, circle(0, 0, .30, 20), .62, t, h_, "laknieuw", rgb("#40464c"), .12, .012)
                plaatje(q, circle(0, 0, .22, 20), .62, t, h_, "glowpaint", rgb("#ffdf9e", .9), .12, .024)
        p.put(q, [(x, s * 5.6, G)])
    a = np.linspace(0, PI, 33)
    bow = np.column_stack([a * 0 + x, 5.0 * np.cos(a), G + 6.2 + 2.5 * np.sin(a)])
    p.sweep(bow, [(-.55, -.28), (.55, -.28), (.55, .28), (-.55, .28)], "laknieuw", BLAUW, up=(1, 0, 0)) if False else None
    p.pipe(bow, .20, "laknieuw", BLAUW, 14)
    for k in range(1, 32, 2):
        for dx in (-.21, .21):
            p.ball(bow[k] + [dx, 0, 0], .085, "bordlicht", ["#ffd24a", "#ff6a4a", "#58d0ff"][(k // 2) % 3], 10, 5)
    p.box(x - .14, x + .14, -3.4, 3.4, G + 6.35, G + 7.75, "laknieuw", WIT, .08)
    for right, dx in (((0, 1, 0), -.15), ((0, -1, 0), .15)):
        write_on(p, "INSTAPPEN", (x + dx, 0, G + 6.72), right, (0, 0, 1), 1.02, .05, "laknieuw", BLAUW, FONT)
    for s in (-1, 1):
        p.cyl((x, s * 2.8, G + 7.7), (x, s * 2.8, G + 8.4), .05, "laknieuw", BLAUW, 8)
    # the circle on the ground: a sun with rays, and two pairs of footprints
    z = G + .016
    lijn(p, circle(x, 0, 3.4, 48), .30, z, "lijnhof", SAFETY, loop=True)
    lijn(p, circle(x, 0, 2.7, 48), .12, z, "lijnhof", ROOD, loop=True)
    for k in range(16):
        a_ = k * PI / 8
        flatten(p, [(x + 3.75 * math.cos(a_ - .05), 3.75 * math.sin(a_ - .05)), (x + 4.5 * math.cos(a_), 4.5 * math.sin(a_)), (x + 3.75 * math.cos(a_ + .05), 3.75 * math.sin(a_ + .05))], z, "lijnhof", SAFETY)
    for dy in (-1.0, 1.0):
        for s in (-1, 1):
            flatten(p, rrect(x - .36, x + .10, dy + s * .22 - .13, dy + s * .22 + .13, .12), z, "lijnhof", "#f4f4ee")
            flatten(p, rrect(x + .14, x + .42, dy + s * .22 - .15, dy + s * .22 + .15, .13), z, "lijnhof", "#f4f4ee")
    return p


# ------------------------------------------------------------ mission control
def huis():
    p = Part()
    x0, x1 = L.MC_X
    y0, y1 = L.MC_Y
    zr, te = L.MC_ROOF, L.TERRACE
    W = "#e9ebe8"
    # outer skin, a hand thick: the wall itself is part of the inside (LanceerZaal)
    def gevel(a_, b_, gaten, mat="laknieuw", col=W):
        a_, b_ = np.array(a_, float), np.array(b_, float)
        d = unit(b_ - a_)
        Lng = np.linalg.norm(b_ - a_)
        V = [(0, 0), (Lng, 0), (Lng, te + .9 - G), (0, te + .9 - G)]
        q = Part().plate(V, [np.array(rect(u0, u1, v0, v1)) for u0, u1, v0, v1 in gaten], 0, 0, mat, col)
        o = np.array([d[1], -d[0]])
        w = Part()
        for P_, T_, N_, U_, C_ in [c for l in q.pack().mats.values() for c in l]:
            PP = np.column_stack([a_[0] + d[0] * P_[:, 0] + o[0] * .06, a_[1] + d[1] * P_[:, 0] + o[1] * .06, G + P_[:, 1]])
            n = np.cross(PP[T_[0, 1]] - PP[T_[0, 0]], PP[T_[0, 2]] - PP[T_[0, 0]])
            T2 = T_ if n[0] * o[0] + n[1] * o[1] > 0 else T_[:, ::-1]
            w.add(mat, PP, T2, np.broadcast_to(np.array([o[0], o[1], 0.]), (len(T2), 3, 3)), None, C_)
        p.merge(w)
        for u0, u1, v0, v1 in gaten:                                          # frames in the holes
            for u in (u0, u1):
                c = a_ + d * u + o * .03
                q2 = Part().box(-.07, .07, -.10, .30, G + v0, G + v1, "laknieuw", "#40464c", .02)
                p.put(q2, [(c[0], c[1], 0)], math.atan2(-d[1], -d[0]))
            if u1 - u0 > 1:
                for v in (v0, v1):
                    c = a_ + d * (u0 + u1) / 2 + o * .03
                    q2 = Part().box(-(u1 - u0) / 2, (u1 - u0) / 2, -.10, .30, G + v - .07, G + v + .07, "laknieuw", "#40464c", .02)
                    p.put(q2, [(c[0], c[1], 0)], math.atan2(-d[1], -d[0]))
    ramen = [(12.0 - 9 + 5 * k, 12.0 - 9 + 5 * k + 4.6, 1.0, 6.6) for k in range(11)]
    gevel((x0, y0), (x1, y0), ramen)
    gevel((x1, y0), (x1, y1), [(6, 14, 2.2, 5.4), (20, 28, 2.2, 5.4)])
    sd, md = L.SUIT_DOOR, L.MC_DOOR
    gevel((x1, y1), (x0, y1), [(x1 - md[1], x1 - md[0], 1.4, 1.4 + 3.0), (x1 - sd[1], x1 - sd[0], .05, 3.05), (22, 30, 3.4, 5.8), (34, 42, 3.4, 5.8)])
    wd = L.WEST_DOOR
    gevel((x0, y1), (x0, y0), [(y1 - wd[1], y1 - wd[0], .05, 3.05)])
    # a band in the colour of the rocket under the edge of the roof, the name in tall letters
    for (a_, b_) in (((x0, y0), (x1, y0)), ((x1, y0), (x1, y1)), ((x1, y1), (x0, y1)), ((x0, y1), (x0, y0))):
        a3, b3 = np.array([*a_, te + .30]), np.array([*b_, te + .30])
        p.sweep([a3, b3], [(-.16, -.55), (.02, -.55), (.02, .55), (-.16, .55)], "laknieuw", OWN_, up=(0, 0, 1))
    write_on(p, "VLUCHTLEIDING", (x0 - .10, 146.0 + 0., G + 6.2), (0, 1, 0), (0, 0, 1), 1.7, .10, "bordlicht", "#ffe9b8", FONT)
    write_on(p, "VLUCHTLEIDING", (8.0, y1 + .10, G + 6.2), (1, 0, 0), (0, 0, 1), 1.6, .10, "bordlicht", "#ffe9b8", FONT)
    # lamellae against the sun over the great windows, on slender arms
    for k in range(5):
        p.box(x0 + 2, x1 - 2, y0 - .55 - .42 * k, y0 - .40 - .42 * k, G + 7.2 - .02 * k, G + 7.45 - .02 * k, "laknieuw", "#dfe3e3", .02)
    for x in np.arange(x0 + 2.5, x1 - 1, 5.0):
        p.box(x - .06, x + .06, y0 - 2.4, y0, G + 7.18, G + 7.34, "laknieuw", "#40464c", .01)
    # the terrace: planks, railing with glass, the stand, telescope, flags, tubs with plants
    p.plate(rect(x0, x1, y0, y1), (), te + .012, 0, "plank", "#c9a47c")
    c = .14
    sx, sy0, sy1, sh = L.ROOF_STAIR
    path = [(x1 - c, y1 - c, te), (x0 + c, y1 - c, te), (x0 + c, y0 + c, te), (x1 - c, y0 + c, te), (x1 - c, sy1 - 3.0, te), (sx + sh, sy1 - 3.0, te), (sx + sh, sy1, te)]
    reling(p, path, 1.1, 1.6, "laknieuw", "#c9ced2", mid=False)
    reling(p, [(x1 - c, y1 - c, te), (x1 - c, sy1, te)], 1.1, 1.6, "laknieuw", "#c9ced2", mid=False)
    for a_, b_ in zip(path[:-1], path[1:]):
        a_, b_ = np.array(a_), np.array(b_)
        P = np.array([[a_ + [0, 0, .12], a_ + [0, 0, 1.02]], [b_ + [0, 0, .12], b_ + [0, 0, 1.02]]])
        p.sheet(P, "gaas", "#c9ced2", np.array([[(0, 0), (0, .9)], [(np.linalg.norm(b_ - a_), 0), (np.linalg.norm(b_ - a_), .9)]]), False)
    for k in range(3):
        z1 = te + .45 * (k + 1)
        p.box(-24.0, 14.0, 146.0 + 2.2 * k, 148.2 + 2.2 * k, te, z1 - .06, "laknieuw", "#c9cfd1", .02)
        p.box(-24.0, 14.0, 146.0 + 2.2 * k, 148.2 + 2.2 * k, z1 - .06, z1, "plank", "#b98d62", .01)
        for i in range(24):                                                   # round cushions in all colours
            x = -23.2 + 1.58 * i
            p.lathe([(.01, 0), (.26, 0), (.30, .05), (.26, .11), (.01, .12)], "fabric", ["#e4572e", "#f3b61f", "#35a84a", "#2f7fc4", "#e8468f", "#6f3fa8"][(i + 2 * k) % 6], 14, (x, 147.3 + 2.2 * k, z1))
    for k in range(5):
        x = -24 + 8.4 * k
        p.cyl((x, 153.0, te), (x, 153.0, te + 7.0), .06, "laknieuw", WIT, 10, .04)
    # telescope for him at (22, 132): a brass one on a foot
    q = Part()
    q.lathe([(.36, 0), (.36, .06), (.10, .14), (.07, 1.0)], "laknieuw", ROOD, 24)
    q.cyl((-.55, 0, 1.12), (.45, 0, 1.42), .10, "goud", "#ffffff", 18, .13)
    q.cyl((.45, 0, 1.42), (.60, 0, 1.465), .16, "goud", "#ffffff", 18)
    q.cyl((-.70, 0, 1.075), (-.55, 0, 1.12), .05, "rubber", "#202326", 14)
    p.put(q, [(22.0, y0 + .9, te)], -PI / 2)
    # little antennas, a dome with a camera, machines for the air behind a screen
    for x, r in ((25.0, 1.5), (20.5, 1.0)):
        p.cyl((x, 157.5, te), (x, 157.5, te + 1.6), .10, "laknieuw", "#8a9095", 10)
        a = np.linspace(0, 1, 7)
        q = Part().lathe(np.column_stack([np.maximum(a * r, .01), .35 * r * a * a]), "laknieuw", WIT, 28, hard=80)
        q.lathe(np.column_stack([np.maximum(a * r, .01), .35 * r * a * a - .03])[::-1], "laknieuw", "#c9cfd1", 28, hard=80)
        q.cyl((0, 0, .05), (0, 0, r * .8), .03, "staal", "#53585d", 8)
        q.ball((0, 0, r * .8), .08, "laknieuw", ROOD, 10, 5)
        p.put(q, [(x, 157.5, te + 1.8)], R=rotz(-PI / 2) @ roty(.9))
    for x in (18.0, 21.0):
        p.box(x - 1.1, x + 1.1, 153.0, 155.4, te, te + 1.5, "laknieuw", "#c9cfd1", .06)
        p.lathe([(.75, te + 1.5), (.75, te + 1.62), (.60, te + 1.62), (.60, te + 1.54), (.01, te + 1.54)], "staal", "#3c4146", 24, (x, 154.2, 0))
        for k in range(5):
            p.boxes([[x - .58, x + .58, 154.16, 154.24, te + 1.55, te + 1.57]], "staal", "#6d7378", 0) if k == 0 else None
    # the stair outside
    n = 48
    i = np.arange(n)
    going = (sy0 - sy1) / n
    rise = (te - G) / n
    p.boxes(np.column_stack([i * 0 + sx - sh + .08, i * 0 + sx + sh - .08, sy0 - (i + 1) * going - .02, sy0 - i * going, G + (i + 1) * rise - .05, G + (i + 1) * rise]), "traanplaat", "#c9ced2", 0)
    for s in (-1, 1):
        a_, b_ = np.array([sx + s * sh, sy0, G]), np.array([sx + s * sh, sy1, te])
        p.sweep([a_ + [0, 0, -.10], b_ + [0, 0, -.10]], [(-.05, -.22), (.05, -.22), (.05, .22), (-.05, .22)], "laknieuw", "#40464c", up=(0, 0, 1))
        p.cyl(a_ + [0, 0, 1.0], b_ + [0, 0, 1.0], .03, "laknieuw", SAFETY, 10)
        t = np.linspace(0, 1, 15)[:, None]
        p.cyls(a_ + (b_ - a_) * t, a_ + (b_ - a_) * t + [0, 0, 1.0], .022, "laknieuw", SAFETY, 8)
    p.box(x1, sx + sh, sy1 - 3.0, sy1, te - .20, te, "traanplaat", "#c9ced2", .02)
    for y in (sy1 - 2.6, sy1 + 8.0):
        zz = te - .3 if y < sy1 else np.interp(y, [sy1, sy0], [te, G]) - .3
        p.box(sx - sh - .02, sx - sh + .16, y - .1, y + .1, G, zz, "laknieuw", "#40464c", .02)
        p.box(sx + sh - .16, sx + sh + .02, y - .1, y + .1, G, zz, "laknieuw", "#40464c", .02)
    write_on(p, "DAKTERRAS", (sx - 1.2, sy0 + .3, G + 2.9), (1, 0, 0), (0, 0, 1), .5, .05, "laknieuw", BLAUW, FONT) if False else None
    # canopies over the doors, tubs, a bench, bins
    p.box(x0 - 3.0, x0, wd[0] - 1.0, wd[1] + 1.0, G + 3.5, G + 3.75, "laknieuw", OWN_, .06)
    for y in (wd[0] - .7, wd[1] + .7):
        p.cyl((x0 - 2.7, y, G), (x0 - 2.7, y, G + 3.5), .08, "laknieuw", "#40464c", 12)
    p.box(x0 - 2.4, x0 - .3, wd[0], wd[1], G + 3.44, G + 3.50, "glow", rgb("#fff2d6", 1.), 0)
    for d in (sd, md):
        zz = G + 3.4 if d is sd else G + 4.8
        p.box(d[0] - .8, d[1] + .8, y1, y1 + 2.4, zz, zz + .22, "laknieuw", OWN_, .06)
        p.box(d[0], d[1], y1 + .3, y1 + 2.0, zz - .05, zz, "glow", rgb("#fff2d6", 1.), 0)
    mid = sum(md) / 2
    n = 8
    i = np.arange(n)
    zt = L.TIERS[-1][2]
    p.boxes(np.column_stack([i * 0 + mid - 1.6, i * 0 + mid + 1.6, i * 0 + y1, y1 + 6.0 - i * .75, i * 0 + G, G + (i + 1) * (zt - G) / n]), "beton", "#dedbd2", .02)
    for s in (-1, 1):
        p.cyl((mid + s * 1.7, y1 + 6.0, G + .95), (mid + s * 1.7, y1 + .2, zt + .95), .035, "laknieuw", SAFETY, 10)
        for t in (0, .5, 1):
            y = y1 + 6.0 - 5.8 * t
            zz = G + (zt - G) * t
            p.cyl((mid + s * 1.7, y, G), (mid + s * 1.7, y, zz + .95), .03, "laknieuw", SAFETY, 8)
    return p


def huisglas():
    p = Part()
    x0, x1 = L.MC_X
    y0, y1 = L.MC_Y
    for k in range(11):
        a = x0 + 3.0 + 5 * k
        p.box(a, a + 4.6, y0 + .10, y0 + .14, G + 1.0, G + 6.6, "glass", "#cfe4ec", 0)
    for u in ((6, 14), (20, 28)):
        p.box(x1 - .14, x1 - .10, y0 + u[0], y0 + u[1], G + 2.2, G + 5.4, "glass", "#cfe4ec", 0)
    for u in ((22, 30), (34, 42)):
        p.box(x1 - u[1], x1 - u[0], y1 - .14, y1 - .10, G + 3.4, G + 5.8, "glass", "#cfe4ec", 0)
    return p


# ------------------------------------------------------------ the assembly hall from outside: 70 m high
def hal():
    p = Part()
    x0, x1 = L.AH_X
    y0, y1 = L.AH_Y
    z1 = L.AH_ROOF + 1.0
    a, b, high = L.AH_DOOR
    W, D = "#e4e6e2", "#33424f"
    # skins of ribbed steel; ribs that are seen from afar too
    prof = lambda la, lb, zz0, zz1, col: profielplaat(p, [la, lb], zz0, zz1, "laknieuw", col, 1.5, .16)
    zt = 14.0
    for la, lb in (((x0, y0), (x1, y0)), ((x1, y0), (x1, y1)), ((x0, y1), (x0, y0))):
        prof(la, lb, 2.0, zt, D)
        prof(la, lb, zt, z1, W)
    for u0, u1, zz0 in ((b, x1, 2.0), (x0, a, 2.0)):
        prof((u1, y1), (u0, y1), zz0, zt, D)
        prof((u1, y1), (u0, y1), zt, z1, W)
    prof((b, y1), (a, y1), high, z1, W)
    p.plate(rect(x0, x1, y0, y1), (), z1, 0, "beton", "#b9b6ae")
    # edges, a parapet, corner columns
    for la, lb in (((x0, y0), (x1, y0)), ((x1, y0), (x1, y1)), ((x1, y1), (x0, y1)), ((x0, y1), (x0, y0))):
        p.sweep([(*la, z1 + .3), (*lb, z1 + .3)], [(-.30, -.8), (.35, -.8), (.35, .8), (-.30, .8)], "laknieuw", D, up=(0, 0, 1))
        p.sweep([(*la, zt), (*lb, zt)], [(-.26, -.25), (.02, -.25), (.02, .25), (-.26, .25)], "laknieuw", OWN_, up=(0, 0, 1)) if la != (x1, y1) else None
    for u0, u1 in ((x1, b), (a, x0)):
        p.sweep([(u0, y1, zt), (u1, y1, zt)], [(-.26, -.25), (.02, -.25), (.02, .25), (-.26, .25)], "laknieuw", OWN_, up=(0, 0, 1))
    for x, y in ((x0, y0), (x1, y0), (x1, y1), (x0, y1)):
        p.box(x - .5, x + .5, y - .5, y + .5, 2.0, z1 + 1.1, "laknieuw", D, .08)
    # round the door: a thick frame with lamps and stripes
    for x, s in ((a, -1), (b, 1)):
        p.box(x - .9 if s < 0 else x - .1, x + .1 if s < 0 else x + .9, y1 - .4, y1 + .7, G, high + 1.2, "laknieuw", SAFETY, .05)
        for k in range(18):
            z = G + 1 + 3.0 * k
            q = [(x + s * .4 - .5, z), (x + s * .4 + .5, z + 1.0), (x + s * .4 + .5, z + 2.2), (x + s * .4 - .5, z + 1.2)]
            opvlak(p, [(u - (x + s * .4), v) for u, v in q], (x + s * .4, y1 + .7, 0), (1, 0, 0), (0, 0, 1), "laknieuw", ZWART, .012)
        for z in (G + 6, G + 24, G + 42):
            lampje(p, x + s * .4, y1 + .9, z, "#ffb01e", .20)
    p.box(a - .9, b + .9, y1 - .4, y1 + .7, high, high + 1.2, "laknieuw", SAFETY, .05)
    # the great painting on the front, left of the door: a dog in a space suit who looks up at the moon; the name over the door; a flag at the right
    e = .20
    at = lambda u, v: (u, y1 + e, v)
    R_, U_ = (1, 0, 0), (0, 0, 1)
    cx, cz = -45.0, 42.0
    disc_ = lambda ox, oz, r, col, lift, rz=None, n=48: opvlak(p, circle(0, 0, r, n, rz), at(cx + ox, cz + oz), R_, U_, "laknieuw", col, lift)
    disc_(0, 0, 13.0, BLAUW, .02, 18.5, 72)
    rng = np.random.default_rng(8)
    for k in range(34):
        u, v = rng.uniform(-1, 1, 2)
        if u * u + v * v < .86:
            opvlak(p, ster(.22 + .3 * rng.random(), .4), at(cx + u * 12.6, cz + v * 18), R_, U_, "bordlicht", "#fff4d2", .035)
    disc_(5.2, 10.6, 4.0, "#f6e7b4", .04)
    for ox, oz, r in ((3.9, 11.6, .8), (6.4, 9.0, 1.0), (6.6, 12.2, .5), (4.4, 8.8, .5)):
        disc_(ox, oz, r, "#e6d08a", .05)
    # the dog: helmet, ears, muzzle, suit
    disc_(-2.0, -2.2, 6.6, "#cfe6f2", .05)
    disc_(-2.0, -2.2, 6.0, "#7fb4d6", .055)
    B, BD, BL = "#b9783c", "#7a4a22", "#e9cfa8"
    disc_(-2.0, -2.8, 4.3, B, .07, 4.0)
    for s in (-1, 1):
        o = smooth([(s * 2.4, 2.6), (s * 4.6, 2.0), (s * 5.2, -1.2), (s * 4.0, -3.4), (s * 3.0, -1.0)])
        opvlak(p, o if area(o) > 0 else o[::-1], at(cx - 2.0, cz - 2.8), R_, U_, "laknieuw", BD, .085)
        disc_(-2.0 + s * 1.5, -1.8, .62, "#1d1a18", .10, .74)
        disc_(-2.0 + s * 1.5 + .2, -1.5, .20, "#ffffff", .115)
    disc_(-2.0, -4.6, 2.2, BL, .09, 1.7)
    disc_(-2.0, -3.7, .78, "#1d1a18", .105, .55)
    opvlak(p, smooth([(-1.3, -5.0), (0, -5.75), (1.3, -5.0), (0, -5.35)]), at(cx - 2.0, cz), R_, U_, "laknieuw", "#8a3b2c", .105)
    body = smooth([(-7.4, -18.2 + 2.4), (-6.6, -11.6), (-3.6, -9.0), (3.6, -9.0), (6.6, -11.6), (7.4, -15.8), (0, -18.3)])
    opvlak(p, body if area(body) > 0 else body[::-1], at(cx - 0., cz), R_, U_, "laknieuw", "#f2f3f0", .045)
    opvlak(p, rrect(-3.4, 2.4, -14.6, -11.2, .5), at(cx - 1.0, cz), R_, U_, "laknieuw", "#c9cfd1", .06)
    for k, c in enumerate((ROOD, ZON, "#35a84a")):
        disc_(-3.2 + 1.7 * k, -12.4, .55, c, .075)
    for q in poot(0, 0, 1.0):
        opvlak(p, q, at(cx + 3.9, cz - 12.6), R_, U_, "laknieuw", BLAUW, .07)
    write_on(p, "WESTHAVEN", (-15.0, y1 + .18, 64.2), R_, U_, 4.4, .16, "bordlicht", "#ffe9b8", FONT)
    write_on(p, "RUIMTEVAART", (-15.0, y1 + .18, 60.2), R_, U_, 2.6, .14, "bordlicht", "#ffe9b8", FONT)
    # right of the door: a rocket that climbs on a ribbon in the colour of today
    path = [(3.4, 22), (9.0, 26), (13.0, 34), (14.4, 46), (16.6, 55)]
    s = smooth(path) if False else np.array(path, float)
    t = np.linspace(0, 1, 30)
    from numpy import interp
    k5 = np.linspace(0, 1, 5)
    cs = np.column_stack([np.polyval(np.polyfit(k5, s[:, 0], 3), t), np.polyval(np.polyfit(k5, s[:, 1], 3), t)])
    d = unit(np.gradient(cs, axis=0))
    nrm = np.column_stack([-d[:, 1], d[:, 0]])
    w = np.interp(t, [0, 1], [3.2, .8])[:, None]
    rib = np.r_[cs + nrm * w, (cs - nrm * w)[::-1]]
    opvlak(p, rib if area(rib) > 0 else rib[::-1], at(0, 0), R_, U_, "laknieuw", OWN_, .03)
    ang = math.atan2(d[-1][1], d[-1][0])
    M = np.array([[math.cos(ang), -math.sin(ang)], [math.sin(ang), math.cos(ang)]])
    tip = cs[-1]
    for o, col, lf in (([(-3.0, -1.5), (3.2, -1.5), (5.2, -.9), (6.6, 0), (5.2, .9), (3.2, 1.5), (-3.0, 1.5)], "#f2f3f0", .06), ([(-3.6, -3.2), (-1.0, -1.5), (-1.0, 1.5), (-3.6, 3.2), (-2.6, 0)], ROOD, .045), ([(4.1, -1.2), (5.2, -.9), (6.6, 0), (5.2, .9), (4.1, 1.2)], ROOD, .075), (circle(1.6, 0, .75, 24), "#7fb4d6", .08)):
        q = np.asarray(o, float) @ M.T
        opvlak(p, q if area(q) > 0 else q[::-1], at(*tip), R_, U_, "laknieuw", col, lf)
    # windows in bands, warm at night; ladders and a stair tower on the west side, ducts, fans on the roof
    for z in (22, 32, 42, 52, 62):
        for k in range(7):
            y = y0 + 6 + 8 * k
            for x, s in ((x1 + .17, 1), (x0 - .17, -1)):
                p.box(x - .05, x + .05, y - 2.4, y + 2.4, z - .9, z + .9, "darkglass", "#6f8ea3", 0)
                p.box(x - .10, x + .10, y - 2.6, y + 2.6, z - 1.10, z - .9, "laknieuw", D, .02)
                p.box(x - .07, x + .07, y - 1.9, y - .4, z - .7, z + .7, "glow", rgb("#ffdf9e", .8), 0) if (k * 7 + z) % 3 == 0 else None
    ladder(p, x0 - .6, y0 + 3.0, G, z1 + 1.2, 0., cage=True)
    for y in (-215., -190.):
        p.cyl((x1 + .9, y, G), (x1 + .9, y, z1 + 1.6), .55, "lakroest", "#aab1b6", 18)
        p.pipe([(x1 + .9, y, z1 + 1.5), (x1 + .4, y, z1 + 2.4), (x1 - 1.4, y, z1 + 2.6)], .55, "lakroest", "#aab1b6", 16)
    for x in (-48., -30., -12., 6., 20.):
        p.box(x - 2.4, x + 2.4, -214., -208., z1, z1 + 2.4, "lakroest", "#c9cfd1", .10)
        for y in (-212.5, -209.5):
            p.lathe([(1.1, z1 + 2.4), (1.1, z1 + 2.7), (.9, z1 + 2.7), (.9, z1 + 2.5), (.01, z1 + 2.5)], "staal", "#3c4146", 24, (x, y, 0))
    for x, y in ((x0, y0), (x1, y0), (x1, y1), (x0, y1)):
        p.cyl((x, y, z1 + 1), (x, y, z1 + 6), .08, "staal", "#aeb4b8", 8)
        p.ball((x, y, z1 + 6.1), .3, "knipper", "#ff3b22", 12, 6)
    for x in (-52., -38., 8., 22.):
        schijnwerper(p, (x, y1 + 3.2, G + .7), -PI / 2, 1.1, 1.2)
        p.box(x - .6, x + .6, y1 + 2.8, y1 + 3.6, G, G + .25, "beton", "#c9c6bc", .03)
    return p


# ------------------------------------------------------------ tanks: a globe, the moon, and three that lie down
def tanks():
    p = Part()
    rng = np.random.default_rng(21)
    for nth, (x, y, r) in enumerate(L.TANKS):
        cz = G + r + 2.2
        q = Part()
        base = "#2f7fc4" if nth == 0 else "#d9d6cb"
        q.ball((0, 0, 0), r, "laknieuw", base, 72, 36)
        rad = lambda h: np.sqrt(np.clip(r * r - np.asarray(h, float) ** 2, .01, None))
        if nth == 0:                                                        # the world: his own islands on the west side, great lands on the others
            lands = [(PI, 1.0, 3.6, 1), (PI + .72, -1.4, 1.5, 2), (PI - .66, 2.6, 1.2, 3), (PI + .35, 4.0, .8, 4), (PI - .5, -2.6, 1.0, 5), (.2, .6, 4.4, 6), (1.35, 1.6, 3.0, 7), (-1.3, -1.0, 3.4, 8)]
            for a, h, s, seed in lands:
                g = np.random.default_rng(seed)
                t = np.linspace(0, 2 * PI, 56)[:-1]          # 40, 56 pass shell_check; much finer gives slivers
                rr = s * (1 + .22 * np.sin(2 * t + seed) + .16 * np.sin(3 * t + 2 * seed) + .09 * np.sin(5 * t + seed * 3))
                plaatje(q, np.column_stack([rr * np.cos(t), rr * np.sin(t) * .8]), rad, a, h, "laknieuw", rgb("#e9d9a2"), .6, .03)
                plaatje(q, np.column_stack([rr * .88 * np.cos(t), rr * .88 * np.sin(t) * .8]), rad, a, h, "laknieuw", rgb("#5aa84a"), .6, .05)
            for a, h, s in ((PI + .25, 5.4, 1.6), (PI - 1.1, -.4, 1.9), (.9, 4.6, 1.8), (-.6, 4.9, 1.7), (2.1, -3.0, 1.8)):
                for k in range(4):
                    plaatje(q, circle((k - 1.5) * s * .55, .25 * s * (k % 2), s * (.42 + .1 * (k % 2)), 20, s * .30), rad, a, h, "laknieuw", rgb("#ffffff"), .5, .08 + .006 * k)
        else:                                                               # the moon, with a sleepy face towards the avenue
            for k in range(26):
                s = .35 + 1.1 * rng.random() ** 2
                a, h = rng.random() * 2 * PI, rng.uniform(-.7, .75) * r
                if abs((a - PI + PI) % (2 * PI) - PI) < .62 and abs(h) < 3.8:
                    continue
                plaatje(q, circle(0, 0, s, 22), rad, a, h, "laknieuw", rgb("#c2beb0"), .5, .02)
                plaatje(q, circle(.08 * s, -.10 * s, s * .74, 22), rad, a, h, "laknieuw", rgb("#b2ad9d"), .5, .035)
            for s in (-1, 1):
                t = np.linspace(PI * 1.12, PI * 1.88, 12)
                e = np.r_[np.column_stack([1.9 * s + .95 * np.cos(t), 1.2 + .75 * np.sin(t)]), np.column_stack([1.9 * s + .95 * np.cos(t[::-1]), 1.42 + .55 * np.sin(t[::-1])])]
                plaatje(q, e if area(e) > 0 else e[::-1], rad, PI, 0, "laknieuw", rgb("#4b4a47"), .4, .05)
                plaatje(q, circle(3.3 * s, -.9, .75, 20, .5), rad, PI, 0, "laknieuw", rgb("#e8b0a4"), .4, .05)
            t = np.linspace(PI * 1.15, PI * 1.85, 14)
            e = np.r_[np.column_stack([1.5 * np.cos(t), -.9 + 1.1 * np.sin(t)]), np.column_stack([1.5 * np.cos(t[::-1]), -.66 + .9 * np.sin(t[::-1])])]
            plaatje(q, e if area(e) > 0 else e[::-1], rad, PI, 0, "laknieuw", rgb("#4b4a47"), .4, .05)
        p.put(q, [(x, y, cz)])
        for k in range(8):
            a = PI / 8 + k * PI / 4
            c, s = math.cos(a), math.sin(a)
            p.cyl((x + r * .99 * c, y + r * .99 * s, G), (x + r * .99 * c, y + r * .99 * s, cz), .34, "lak", WIT, 14)
            a2 = a + PI / 4
            p.cyl((x + r * .99 * c, y + r * .99 * s, G + .4), (x + r * .99 * math.cos(a2), y + r * .99 * math.sin(a2), cz - 2.6), .06, "staal", "#aeb4b8", 6)      # ends so low that it stays outside the ball
            p.ball((x + r * .99 * c, y + r * .99 * s, cz), .34, "lak", WIT, 14, 8)                                                                        # a round head on every leg
            p.lathe([(.7, 0), (.7, .35), (.34, .5)], "beton", "#c9c6bc", 14, (x + r * .99 * c, y + r * .99 * s, G))
        t = np.linspace(-PI * .55, PI * .15, 40)
        out = r + L.BALL_OUT
        P = np.column_stack([x + out * np.cos(t), y + out * np.sin(t), np.linspace(G + .2, cz + .2, 40)])
        p.put(Part().box(-.60, .60, -.30, .30, -.05, 0, "traanplaat", "#c9ced2", .01).box(-.60, .60, -.31, -.25, -.06, .004, "lak", SAFETY, 0), P, t)
        for o in (-.60, .60):                                                       # its two strings, and a hand rail outside
            p.sweep(P + [0, 0, -.10] + np.column_stack([o * np.cos(t), o * np.sin(t), t * 0]), [(-.03, -.13), (.03, -.13), (.03, .13), (-.03, .13)], "lak", WIT)
        p.pipe(P + [0, 0, 1.0] + np.column_stack([.60 * np.cos(t), .60 * np.sin(t), t * 0]), .035, "lak", SAFETY, 8)
        for k in range(0, 40, 3):
            o = P[k] + [.60 * math.cos(t[k]), .60 * math.sin(t[k]), 0]
            p.cyl(o - [0, 0, .1], o + [0, 0, 1.0], .025, "lak", SAFETY, 6)
        p.cyl((x, y, cz + r - .1), (x, y, cz + r + .9), .25, "staal", "#8a9095", 12)
        for k in range(1, 40, 6):                                                  # arms that hold the steps
            c, s = math.cos(t[k]), math.sin(t[k])
            p.cyl((x + (r - .3) * c, y + (r - .3) * s, P[k][2] - .3) if P[k][2] > cz - 5 else (P[k][0], P[k][1], G), P[k] - [0, 0, .04], .05, "staal", "#aeb4b8", 6)
        bx, by = L.ball_deck(x, y, r)                                               # and where they end: a place to stand at its waist
        p.box(bx - 1.3, bx + 1.3, by - 1.3, by + 1.3, cz + .08, cz + .2, "traanplaat", "#c9ced2", .02)
        p.box(bx - 1.36, bx + 1.36, by - 1.36, by + 1.36, cz - .06, cz + .08, "lak", SAFETY, .03)
        reling(p, [(bx + 1.26, by - 1.26, cz + .2), (bx + 1.26, by + 1.26, cz + .2), (bx - .9, by + 1.26, cz + .2)], 1.1, 1.3, "lak", SAFETY)
        for s in (-1, 1):
            p.cyl((bx + s * .9, by, cz - .02), (x + (r - .2) * .92, y + (r - .2) * .28, cz - 2.6), .07, "staal", "#aeb4b8", 8)
    for x, a, b in L.LONG:
        r = 2.4
        zc = G + 3.6
        t = np.linspace(0, PI / 2, 7)
        prof = np.r_[np.column_stack([r * np.sin(t), -1.3 * np.cos(t)]), np.column_stack([r * np.sin(t[::-1]), (b - a) - 2.6 + 1.3 * np.cos(t[::-1])])]
        q = Part().lathe(np.maximum(prof, [[.01, -9]]), "laknieuw", WIT, 40, hard=70)
        band(q, r, 6.0, 9.0, "laknieuw", OWN_, lift=.015, seg=40)
        p.put(q, [(x, a + 1.3, zc)], R=np.array([[1.0, 0, 0], [0, 0, 1.0], [0, -1.0, 0]]))
        for y in (a + 7, b - 7):
            p.box(x - 2.0, x + 2.0, y - .5, y + .5, G, zc - 1.2, "beton", "#c9c6bc", .05)
        write_on(p, "KOUD!", (x - 2.42, (a + b) / 2 + 6, zc - .5), (0, 1, 0), (0, 0, 1), 1.6, .05, "laknieuw", BLAUW, FONT) if x == L.LONG[0][0] else None
    # pipes on low trestles from the tanks to the platform, with bends and wheels
    for k, (y, r, col) in enumerate(((-28.0, .36, "#dfe3e3"), (-29.2, .24, "#3f79ad"), (-30.1, .18, ROOD))):
        path = [(88.0 - 8 + k, -56.0 + k, G + 1.0), (88.0 - 8 + k, y, G + 1.0), (32.4 - .3 * k, y, G + 1.0), (31.4, y, G + 2.0), (31.2, y, DECK - 1.0)]
        p.pipe(path, r, "lak", col, 14)
        for x in np.arange(36, 78, 7.):
            p.lathe([(r, -.14), (r + .10, -.14), (r + .10, .14), (r, .14)], "staal", "#8a9095", 16, (0, 0, 0)) if False else None
    for x in np.arange(36, 80, 7.):
        p.box(x - .12, x + .12, -30.6, -27.3, G + .5, G + .66, "lak", "#53585d", .02)
        for y in (-30.4, -27.5):
            p.box(x - .10, x + .10, y - .10, y + .10, G, G + .5, "lak", "#53585d", .02)
    a, b = L.OVER                                                                   # one place where he steps over them
    for s in (-1, 1):
        for k in range(6):
            y = -29.2 + s * (4.8 - .5 * k)
            z = G + 1.62 * (k + 1) / 6
            p.box(a, b, min(y, y - s * .54), max(y, y - s * .54), z - .07, z, "traanplaat", "#c9ced2", .01)
            p.box(a, b, y - .02, y + .03, z - .08, z + .004, "lak", SAFETY, 0)
        for q_ in (a, b):
            u0, u1 = np.array([q_, -29.2 + s * 4.8, G]), np.array([q_, -29.2 + s * 1.8, G + 1.62])
            p.sweep([u0 - [0, 0, .02], u1 - [0, 0, .12]], [(-.04, -.12), (.04, -.12), (.04, .12), (-.04, .12)], "lak", SAFETY)
            p.pipe([u0, u0 + [0, 0, 1.0], u1 + [0, 0, .95]], .03, "lak", SAFETY, 8)
            p.cyl((q_, -29.2 + s * 1.6, G), (q_, -29.2 + s * 1.6, G + 2.57), .05, "lak", SAFETY, 8)
    p.box(a, b, -31.1, -27.3, G + 1.54, G + 1.62, "traanplaat", "#c9ced2", .01)
    for q_ in (a, b):
        p.box(q_ - .04, q_ + .04, -31.1, -27.3, G + 1.46, G + 1.66, "lak", SAFETY, .01)
        p.cyl((q_, -30.9, G + 2.57), (q_, -27.5, G + 2.57), .03, "lak", SAFETY, 8)
    q = Part().pipe(np.column_stack([circle(0, 0, .42, 24), np.full(24, 0.)]), .04, "lak", ROOD, 8, loop=True)
    for t in (0, PI / 3, 2 * PI / 3):
        q.cyl((-.42 * math.cos(t), -.42 * math.sin(t), 0), (.42 * math.cos(t), .42 * math.sin(t), 0), .025, "lak", ROOD, 6)
    q.cyl((0, 0, -.5), (0, 0, 0), .05, "staal", "#8a9095", 8)
    for x in (40., 61.):
        p.put(q, [(x, -28.0, G + 1.9)])
    return p


# ------------------------------------------------------------ the whale: twelve hundred tubs of water on legs, that cools the fire and spouts
def walvis():
    p = Part()
    x, y = L.WATER
    B, BB = "#3f7fb8", "#e8f0f0"
    for k in range(6):
        a = k * PI / 3
        c, s = math.cos(a), math.sin(a)
        p.cyl((x + 6.5 * c, y + 6.5 * s, G), (x + 4.9 * c, y + 4.9 * s, G + 31.0), .38, "lak", WIT, 16)
        p.lathe([(1.1, 0), (1.1, .4), (.5, .7)], "beton", "#c9c6bc", 20, (x + 6.5 * c, y + 6.5 * s, G))
        a2 = a + PI / 3
        for z0, z1 in ((1., 11.), (11., 21.), (21., 30.)):
            r0, r1 = 6.5 - 1.6 * z0 / 31, 6.5 - 1.6 * z1 / 31
            p.cyl((x + r0 * c, y + r0 * s, G + z0), (x + r1 * math.cos(a2), y + r1 * math.sin(a2), G + z1), .09, "lak", WIT, 8)
            p.cyl((x + r0 * math.cos(a2), y + r0 * math.sin(a2), G + z0), (x + r1 * c, y + r1 * s, G + z1), .09, "lak", WIT, 8)
            p.cyl((x + r1 * c, y + r1 * s, G + z1), (x + r1 * math.cos(a2), y + r1 * math.sin(a2), G + z1), .13, "lak", WIT, 8)
    p.cyl((x, y, G), (x, y, G + 32.0), 1.05, "lak", "#3f79ad", 28)
    p.pipe([(x + .9, y, G + 1.0), (x + 9, y, G + 1.0), (x + 12.0, y + 3, G + 1.0), (x + 13.2, y + 14, G + 1.0), (x + 13.2, y + 21.5, G + 1.0)], .5, "lak", "#3f79ad", 18)
    # the body: its head looks west down the avenue; sections along x
    n, m = 34, 48
    u = np.linspace(0, 1, n)
    X = -11.0 + 25.0 * u
    top = np.interp(u, [0, .02, .08, .2, .4, .6, .8, .93, 1.], [.02, 1.5, 3.2, 4.7, 5.3, 4.4, 2.4, 1.0, .5])
    bot = np.interp(u, [0, .02, .08, .2, .4, .6, .8, .93, 1.], [.02, 1.6, 3.4, 4.6, 4.7, 3.3, 1.4, .55, .3])
    wid = np.interp(u, [0, .02, .08, .2, .4, .6, .8, .93, 1.], [.02, 1.8, 3.9, 5.4, 5.8, 4.5, 2.3, .9, .4])
    lift = np.interp(u, [0, .5, .75, 1.], [0, 0, 1.4, 4.6])
    for w_ in (top, bot, wid, lift):
        k = np.array([.25, .5, .25])
        w_[2:-2] = np.convolve(np.convolve(w_, k, "same"), k, "same")[2:-2]
    a = np.linspace(0, 2 * PI, m + 1)[:-1]
    ca, sa = np.cos(a), np.sin(a)
    P = np.stack([np.broadcast_to(X[:, None], (n, m)), wid[:, None] * ca, lift[:, None] + np.where(sa > 0, top[:, None], bot[:, None]) * sa], 2)
    col = np.zeros((n - 1, m, 4), F)
    for j in range(m):
        s = math.sin((a[j] + PI / m))
        for i in range(n - 1):
            col[i, j] = rgb(BB if s < -.28 + .15 * u[i] else B)
    q = Part().sheet(P, "laknieuw", col, None, True, False, True)
    # grooves under the chin, a long smile, eyes with a light in them
    side = lambda i_, s_: P[i_]
    for j in range(m):
        s = sa[j]
        if s < -.45 and j % 2 == 0:
            q.pipe(P[3:16, j] + [0, 0, -.02], .07, "laknieuw", "#bcd0d6", 6)
    for s_ in (-1, 1):
        aa = lambda t: 0. + t if s_ > 0 else PI - t
        pts = []
        for i_, t in zip(range(2, 15), np.linspace(-.30, .06, 13)):
            w_, tp, bt, lf = wid[i_], top[i_], bot[i_], lift[i_]
            t2 = t + (.22 if i_ > 12 else 0) * (i_ - 12) / 2.
            pts.append((X[i_], s_ * (w_ + .02) * math.cos(t2), lf + (tp if t2 > 0 else bt) * math.sin(t2)))
        q.pipe(pts, .11, "laknieuw", "#1f3c5c", 8)
        i_ = 12
        t = .33
        e = np.array([X[i_], s_ * wid[i_] * math.cos(t), top[i_] * math.sin(t)])
        q.ball(e, .75, "laknieuw", "#f6f8f8", 20, 10)
        q.ball(e + [-.12, s_ * .32, .02], .52, "gloss", "#15202c", 18, 9)
        q.ball(e + [-.32, s_ * .72, .28], .14, "glowpaint", rgb("#ffffff", .8), 10, 5)
        # fins
        fin = np.array([(0, 0), (2.0, .2), (4.6, 2.6), (5.4, 4.6), (4.2, 4.4), (1.6, 2.6), (-.4, 1.6)])
        o = smooth(fin)
        f = Part().prism(o if area(o) > 0 else o[::-1], -.16, .16, "laknieuw", "#356fa3")
        q.put(f, [(-2.0, s_ * 4.6, -1.6)], R=np.array([[1.0, 0, 0], [0, s_ * 1.0, 0], [0, 0, 1.0]]) @ rotx(-.55) if s_ > 0 else rotx(PI + .55))
    tail = smooth([(0, 0), (1.4, .9), (2.6, 3.6), (3.9, 4.4), (3.0, 1.6), (2.7, 0), (3.0, -1.6), (3.9, -4.4), (2.6, -3.6), (1.4, -.9)])
    f = Part().prism(tail if area(tail) > 0 else tail[::-1], -.18, .18, "laknieuw", "#356fa3")
    q.put(f, [(13.4, 0, 4.9)], R=roty(-.55))
    q.lathe([(.55, 0), (.62, .25), (.45, .32), (.40, .05)], "laknieuw", "#1f3c5c", 20, (-1.0, 0, 5.15))
    p.put(q, [(x, y, G + 35.0)])
    # a saddle on which it lies, a ladder, a ring to walk on
    p.lathe([(1.0, G + 28.5), (3.0, G + 30.4), (3.2, G + 31.2), (.5, G + 31.4)], "lak", WIT, 36, (x, y, 0))
    p.lathe([(5.3, G + 29.4), (6.6, G + 29.4), (6.6, G + 29.55), (5.3, G + 29.55)], "traanplaat", "#c9ced2", 48, (x, y, 0))
    reling(p, np.column_stack([circle(x, y, 6.55, 24), np.full(24, G + 29.55)]), 1.0, 2.0, "lak", SAFETY, loop=True)
    ladder(p, x + 6.2, y, G + 1, G + 30.4, PI, cage=True)
    return p


def mast():
    p = Part()
    for x, y in L.MASTS:
        H = 66.0
        cs = np.array([(-1, -1), (1, -1), (1, 1), (-1, 1)], float)
        w = lambda z: 1.35 - 1.0 * z / H
        for i in range(4):
            a, b = cs[i], cs[(i + 1) % 4]
            p.cyl((x + a[0] * w(0), y + a[1] * w(0), G), (x + a[0] * w(H), y + a[1] * w(H), G + H), .11, "lak", WIT, 10)
            for k in range(16):
                z0, z1 = H * k / 16, H * (k + 1) / 16
                c0, c1 = (a, b) if (k + i) % 2 else (b, a)
                col = ROOD if (k // 2) % 2 else WIT
                p.cyl((x + c0[0] * w(z0), y + c0[1] * w(z0), G + z0), (x + c1[0] * w(z1), y + c1[1] * w(z1), G + z1), .06, "lak", col, 8)
                p.cyl((x + a[0] * w(z1), y + a[1] * w(z1), G + z1), (x + b[0] * w(z1), y + b[1] * w(z1), G + z1), .06, "lak", col, 8)
        p.box(x - 1.7, x + 1.7, y - 1.7, y + 1.7, G, G + .5, "beton", "#c9c6bc", .06)
        p.cyl((x, y, G + H - 1), (x, y, G + H + 12), .14, "staal", "#d8dcde", 10, .03)
        p.ball((x, y, G + H + .3), .30, "knipper", "#ff3b22", 12, 6)
        w0 = math.atan2(-y, -x)
        for z in (25.0, 27.0):
            for k in (-1, 0, 1):
                schijnwerper(p, (x + .9 * math.cos(w0) - k * 1.3 * math.sin(w0), y + .9 * math.sin(w0) + k * 1.3 * math.cos(w0), G + z), w0 + k * .1, .05, 1.35)
            p.cyl((x + 1.0 * math.cos(w0) + 2.0 * math.sin(w0), y + 1.0 * math.sin(w0) - 2.0 * math.cos(w0), G + z - .8), (x + 1.0 * math.cos(w0) - 2.0 * math.sin(w0), y + 1.0 * math.sin(w0) + 2.0 * math.cos(w0), G + z - .8), .07, "lak", "#3c4349", 8)
    return p


# ------------------------------------------------------------ the biggest cushion in the world. Its own part, with its middle on the origin: it gives way
def kussen():
    p = Part()
    r, h = L.CUSHION[2], L.CUSHION[3]
    n, seg = 12, 96
    a = np.linspace(0, 2 * PI, seg + 1)
    # from the ground outwards, up over the thick edge, and quilted to the middle: every sector and every ring bulges
    s = np.r_[np.linspace(0, 1, 9), np.linspace(1, 2, 25)[1:]]
    rr, zz = [], []
    for k in s:
        if k <= 1:
            t = -PI / 2 + PI * k
            rr.append(r - .6 + 1.25 * math.cos(t)); zz.append(1.2 + 1.2 * math.sin(t))
        else:
            rr.append((r - .6) * (2 - k)); zz.append(h)
    rr, zz = np.maximum(np.array(rr), .02), np.array(zz)
    pocket = np.abs(np.sin(a * n / 2)) ** .35
    P = np.zeros((len(s), seg + 1, 3))
    for i, k in enumerate(s):
        q = abs(math.sin(PI * (k - 1) * 4)) ** .4 if k > 1 else 1.
        dz = .22 * (pocket * q - 1) * (1 if k > 1 else k ** 2) if k < 1.98 else 0
        rad = rr[i] * (1 + (.012 * (pocket - 1) if k <= 1 else 0))
        P[i] = np.column_stack([rad * np.cos(a), rad * np.sin(a), np.full(seg + 1, zz[i]) + dz])
    kl = [rgb(c) for c in ("#e4572e", "#f6efdf", "#2f7fc4", "#f3b61f", "#e4572e", "#f6efdf", "#35a84a", "#f3b61f", "#e4572e", "#f6efdf", "#6f3fa8", "#f3b61f")]
    col = np.zeros((len(s) - 1, seg, 4), F)
    for i in range(len(s) - 1):
        k = (s[i] + s[i + 1]) / 2
        for j in range(seg):
            sec = int(j / (seg / n)) % n
            col[i, j] = kl[sec] if k < 1.75 else rgb("#f6efdf") if k < 1.875 else rgb("#d8242b")
    p.sheet(P, "fabric", col, None, True, flip=True)                       # not "doek": that waves like a flag
    # soft steps all round, a row of smaller tubes, each lower than the one before
    for k in range(4):
        hh = h - .55 * (k + 1)
        if hh <= .2:
            continue
        rs = r + .95 + .55 * k
        t = np.linspace(0, 2 * PI, 73)[:-1]
        p.pipe(np.column_stack([rs * np.cos(t), rs * np.sin(t), t * 0 + hh - .30]), .33, "fabric", ["#f6efdf", "#e4572e", "#f3b61f"][k % 3], 12, loop=True)
        p.wall(circle(0, 0, rs + .24, 72), 0, hh - .3, "fabric", "#d9cfb8")
    # two blowers with striped hoses keep it full
    for t in (.7, 3.6):
        q = Part().box(-.7, .7, -.55, .55, 0, 1.1, "laknieuw", ZON, .10)
        q.lathe([(.42, 0), (.42, .16), (.34, .16), (.34, .04), (.01, .04)], "staal", "#3c4146", 20, (0, 0, 1.1))
        q.pipe([(-.7, 0, .5), (-1.6, 0, .45), (-2.6, 0, .6)], .30, "fabric", "#f6efdf", 14)
        p.put(q, [((r + 4.6) * math.cos(t), (r + 4.6) * math.sin(t), 0)], t)
    return p


def schotel():
    p = Part()
    x, y = L.DISH
    p.lathe([(6.0, G), (6.0, G + .5), (4.6, G + .8), (3.4, G + 3.4), (3.0, G + 6.0), (3.4, G + 6.4), (3.4, G + 7.2), (2.2, G + 7.4)], "beton", "#dedbd2", 48, (x, y, 0))
    p.lathe([(2.4, G + 7.2), (2.4, G + 8.6), (1.4, G + 9.0)], "laknieuw", WIT, 40, (x, y, 0))
    p.box(x + 3.0, x + 4.6, y - .9, y + .9, G + .5, G + 3.0, "laknieuw", ZEE, .05)
    a = np.linspace(-1.1, 1.1, 20)
    write_on(p, "LUISTER!", (x + 4.62, y, G + 3.4), (0, -1, 0), (0, 0, 1), .7, .05, "laknieuw", BLAUW, FONT)
    # the horn into which he calls: a brass funnel at his height
    q = Part().lathe([(.05, 0), (.10, .5), (.22, .9), (.50, 1.15)], "goud", "#ffffff", 28)
    q.lathe([(.48, 1.15), (.20, .88), (.08, .5), (.01, .4)], "goud", "#c98f2a", 28)
    p.put(q, [(x + 6.4, y, G + 1.3)], R=roty(PI / 2 - .25))
    p.cyl((x + 6.5, y, G), (x + 6.5, y, G + 1.35), .07, "laknieuw", ROOD, 12)
    return p


def schoteltop():
    """The dish itself: 22 m wide, turns on its foot. Origin: the axle; it looks up along +z; the game leans it."""
    p = Part()
    r = 11.0
    t = np.linspace(0, 1, 13)
    prof = np.column_stack([np.maximum(t * r, .01), .30 * r * t * t + 1.6])
    p.lathe(prof[::-1], "laknieuw", WIT, 72, hard=80)
    p.lathe(prof - [0, .12], "laknieuw", "#c9cfd1", 72, hard=80)
    p.lathe([(r, prof[-1, 1] - .12), (r + .1, prof[-1, 1] - .06), (r, prof[-1, 1])], "laknieuw", OWN_, 72)
    for k in range(12):
        a = k * PI / 6
        c, s = math.cos(a), math.sin(a)
        q = [(rr * c, rr * s, .30 * r * (rr / r) ** 2 + 1.5) for rr in np.linspace(1.4, r, 7)]
        p.cyls(q[:-1], q[1:], .07, "lak", "#8a9095", 8)
        p.cyl((1.2 * c, 1.2 * s, .2), q[4], .07, "lak", "#8a9095", 8)
        p.cyl((r * .5 * c, r * .5 * s, .0), (r * .5 * c, r * .5 * s, .01), .01, "lak", "#8a9095", 6) if False else None
    for q_ in poot(0, 0, 3.0):
        V, T = vorm(q_)
        tri = snij(V, T, (.8, .8))
        P = np.concatenate([tri, (.30 * r * ((tri ** 2).sum(-1) / r ** 2) + 1.625)[..., None]], -1)
        n = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0])
        P[n[:, 2] < 0] = P[n[:, 2] < 0][:, ::-1]
        p.add("laknieuw", P.reshape(-1, 3), np.arange(len(P) * 3).reshape(-1, 3), None, None, BLAUW)
    for k in range(3):
        a = k * 2 * PI / 3 + .5
        p.cyl((r * .80 * math.cos(a), r * .80 * math.sin(a), .30 * r * .64 + 1.6), (.3 * math.cos(a), .3 * math.sin(a), 8.8), .08, "lak", WIT, 8)
    p.lathe([(.01, 8.3), (.7, 8.5), (.75, 9.2), (.3, 9.7), (.01, 9.8)], "laknieuw", ROOD, 24)
    p.ball((0, 0, 9.95), .14, "knipper", "#ff3b22", 10, 5)
    p.box(-1.1, 1.1, -1.6, 1.6, -1.0, 1.7, "lak", "#8a9095", .10)
    p.cyl((0, -2.3, 0), (0, 2.3, 0), .7, "staal", "#6d7378", 24)
    for s in (-1, 1):
        p.prism([(-1.0, 1.7), (1.0, 1.7), (1.0, 2.3), (-1.0, 2.3)], -1.6, .5, "lak", "#8a9095") if s > 0 else p.prism([(-1.0, -2.3), (1.0, -2.3), (1.0, -1.7), (-1.0, -1.7)], -1.6, .5, "lak", "#8a9095")
    return p


# ------------------------------------------------------------ the rocket garden: five old ones, each with a name of its own
def tuin():
    p = Part()
    names = ["BLAFNIK", "KWISPEL 2", "SNUFFEL 5", "POOTJE", "WOLKENBIJTER"]
    for k, (x, y, r, high) in enumerate(L.GARDEN):
        z0 = G + .5
        p.lathe([(r + 1.6, G - .3), (r + 1.6, G + .35), (r + 1.45, G + .5), (.01, G + .5)], "beton", "#d8d5cc", 40, (x, y, 0))
        q = Part()
        H = high - .5
        if k == 0:      # a cigar with red and white squares
            t = np.linspace(0, 1, 40)
            rad = lambda h: r * np.interp(np.asarray(h) / H, [0, .08, .3, .45, .7, .9, 1.], [.45, .62, .95, 1., .80, .35, .02])
            hs = np.linspace(1.8, H, 41)
            a = np.linspace(0, 2 * PI, 49)
            rr = rad(hs)
            P = np.stack([rr[:, None] * np.cos(a), rr[:, None] * np.sin(a), np.broadcast_to(hs[:, None], (41, 49))], 2)
            col = np.zeros((40, 48, 4), F)
            for i in range(40):
                for j in range(48):
                    col[i, j] = rgb("#d8242b" if ((i // 5) + (j // 6)) % 2 or i > 34 else "#f6f3ea")
            q.sheet(P, "laknieuw", col, None, True, flip=True)
            for j in range(3):
                aa = j * 2 * PI / 3
                f = np.array([(r * .55, 3.5), (r + 1.6, 1.2), (r + 2.0, 0), (r + 1.5, 0), (r * .9, 1.8), (r * .5, 1.9)])
                w = Part().prism(f, -.14, .14, "laknieuw", "#d8242b")
                v = Part()
                for P_, T_, N_, U_, C_ in [c for l in w.pack().mats.values() for c in l]:
                    v.add("laknieuw", P_[:, [0, 2, 1]], T_[:, ::-1], None if N_ is None else N_[..., [0, 2, 1]][:, ::-1], None, C_)
                q.put(v, [(0, 0, 0)], aa)
                q.ball(((r + 1.75) * math.cos(aa), (r + 1.75) * math.sin(aa), .1), .32, "laknieuw", "#f6f3ea", 12, 6)
        elif k == 1:    # a thin one with a satellite on top and four cones round its foot
            q.lathe([(r, 1.5), (r, H * .62), (r * .8, H * .66), (r * .8, H * .84), (r * .4, H * .95), (.02, H)], "laknieuw", "#4d6b45", 40, hard=25)
            for j in range(4):
                aa = PI / 4 + j * PI / 2
                q.lathe([(.9, .8), (.9, 3.0), (.25, H * .52), (.02, H * .54)], "laknieuw", "#e6e2d2", 28, (r * 1.5 * math.cos(aa), r * 1.5 * math.sin(aa), 0), hard=25)
                q.lathe([(.5, 0.), (.3, .8)], "staal", "#53585d", 18, (r * 1.5 * math.cos(aa), r * 1.5 * math.sin(aa), 0))
            band(q, r, H * .40, H * .46, "laknieuw", "#f6f3ea", seg=40)
            letters(q, "2", 1.5, r, PI / 2, H * .30, "laknieuw", rgb("#f6f3ea"), .02)
        elif k == 2:    # the tall white one with black blocks
            q.lathe([(r, 1.6), (r, H * .45), (r * .72, H * .50), (r * .72, H * .76), (r * .45, H * .80), (r * .45, H * .88), (.12, H * .94), (.05, H), (.01, H)], "laknieuw", "#f4f4f0", 48, hard=25)
            for j in range(4):
                band(q, r, H * .08 + (j % 2) * 2.4, H * .08 + (j % 2) * 2.4 + 2.4, "laknieuw", ZWART, j * PI / 2, (j + 1) * PI / 2, .02, 48)
                band(q, r, H * .34, H * .42, "laknieuw", ZWART, j * PI / 2, j * PI / 2 + PI / 4, .02, 48)
                aa = PI / 4 + j * PI / 2
                f = Part().box(r, r + 1.3, -.08, .08, 1.0, 3.6, "laknieuw", "#f4f4f0", .03)
                q.put(f, [(0, 0, 0)], aa)
                q.lathe([(.75, 0), (.45, 1.7)], "staal", "#53585d", 20, (r * .55 * math.cos(aa), r * .55 * math.sin(aa), 0))
            letters(q, "SNUFFEL", 1.4, r, PI / 2, H * .28, "laknieuw", rgb("#d8242b"), .02)
        elif k == 3:    # the smallest: a round belly with a window through which a toy mouse looks out
            hs = np.linspace(0, 1, 24)
            q.lathe(np.column_stack([np.maximum(r * 1.5 * np.sin(PI * np.power(.06 + .94 * hs, .8)) ** .8, .02), 1.6 + (H - 1.6) * hs]), "laknieuw", "#58b09c", 48, hard=80)
            rad = lambda h: r * 1.5 * np.sin(PI * np.power(.06 + .94 * np.clip((np.asarray(h, float) - 1.6) / (H - 1.6), 0, 1), .8)) ** .8
            plaatje(q, circle(0, 0, .95, 28), rad, PI / 2, H * .58, "laknieuw", rgb("#f3b61f"), .3, .04)
            plaatje(q, circle(0, 0, .75, 28), rad, PI / 2, H * .58, "glowpaint", rgb("#ffe7b0", .7), .3, .06)
            for s_ in (-1, 1):
                plaatje(q, circle(.36 * s_, .30, .20, 16), rad, PI / 2, H * .58, "laknieuw", rgb("#8b8f94"), .3, .08)
                plaatje(q, circle(.14 * s_, -.02, .05, 10), rad, PI / 2, H * .58, "laknieuw", rgb("#1d1a18"), .3, .12)
            plaatje(q, circle(0, -.08, .36, 20), rad, PI / 2, H * .58, "laknieuw", rgb("#8b8f94"), .3, .10)
            plaatje(q, circle(0, -.18, .06, 10), rad, PI / 2, H * .58, "laknieuw", rgb("#e58a94"), .3, .13)
            for j in range(4):
                aa = PI / 4 + j * PI / 2
                q.pipe([(r * .9 * math.cos(aa), r * .9 * math.sin(aa), 2.6), (r * 1.7 * math.cos(aa), r * 1.7 * math.sin(aa), 1.2), (r * 1.75 * math.cos(aa), r * 1.75 * math.sin(aa), .0)], .16, "laknieuw", "#e4572e", 10)
        else:           # a plane that lands on its wings, on the back of its tank
            q.lathe([(1.35, 1.2), (1.35, H * .80), (.9, H * .92), (.02, H)], "laknieuw", "#e8862e", 40, (0, 1.2, 0), hard=25)
            for s_ in (-1, 1):
                q.lathe([(.62, .4), (.62, H * .70), (.02, H * .80)], "laknieuw", "#f4f4f0", 28, (s_ * 2.0, 1.2, 0), hard=25)
            q.lathe([(1.0, 1.2), (1.05, H * .50), (.8, H * .60), (.35, H * .68), (.02, H * .70)], "laknieuw", "#f4f4f0", 36, (0, -1.0, 0), hard=25)
            for s_ in (-1, 1):
                w = Part().prism([(.6, 1.4), (4.0, 1.4), (4.1, 2.2), (1.9, H * .30), (.8, H * .48)], -.12, .12, "laknieuw", "#f4f4f0")
                v = Part()
                for P_, T_, N_, U_, C_ in [c for l in w.pack().mats.values() for c in l]:
                    v.add("laknieuw", P_[:, [0, 2, 1]] * [s_, 1, 1], T_[:, ::-1] if s_ > 0 else T_, None if N_ is None else (N_[..., [0, 2, 1]] * [s_, 1, 1])[:, ::-1] if s_ > 0 else N_[..., [0, 2, 1]] * [s_, 1, 1], None, C_)
                q.put(v, [(0, -.9, 0)])
            q.box(-.08, .08, -3.6, -1.6, 1.4, 5.0, "laknieuw", "#d8242b", .03)
        p.put(q, [(x, y, z0)])
        # a board with its name on two posts, on the south side
        by = y + r + 2.6
        p.box(x - 2.1, x + 2.1, by - .06, by + .06, G + .7, G + 1.6, "laknieuw", BLAUW, .04)
        write_on(p, names[k], (x, by + .07, G + .96), (1, 0, 0), (0, 0, 1), .46 if len(names[k]) > 9 else .56, .03, "laknieuw", "#ffe9b8", FONT)
        for s_ in (-1.7, 1.7):
            p.cyl((x + s_, by, G), (x + s_, by, G + .8), .05, "laknieuw", "#8a9095", 8)
        schijnwerper(p, (x + r + 2.4, y + 1.5, G + .5), PI, .9, .6)
    return p


# ------------------------------------------------------------ the two landing circles and all the ground
def cirkels():
    """Two round islands of concrete. The shore runs away under them: the first stands with its back in the beach, the second in the sea, so they have sides down to
    the sand, a thick rim in the colours of a lifebuoy, tyres, a walkway from the one to the other and steps out of the water (solids: lanceerplan.py, landen)."""
    p = Part()
    R = L.CIRCLE_R
    for k, (x, y) in enumerate(L.CIRCLES):
        z = G + .014
        p.plate(circle(x, y, R, 72), (), z, 0, "grondhof")
        foot = L.CIRCLE_FOOT[k]
        p.lathe([(R, foot), (R, -.15)], "beton", "#4f5845", 72, (x, y, 0))                          # always wet, green
        p.lathe([(R, -.15), (R, .30)], "beton", "#77796a", 72, (x, y, 0))                           # where the waves come
        p.lathe([(R, .30), (R, 2.2)], "beton", "#cbc6ba", 72, (x, y, 0))
        p.lathe([(R + .06, 1.18), (R + .06, 1.42)], "laknieuw", BLAUW if k else ZON, 72, (x, y, 0))
        for i in range(16):                                                                          # the rim: a lifebuoy
            t = np.linspace(i, i + 1, 6) / 16 * 2 * PI
            a = np.arange(14) / 14 * 2 * PI
            p.sweep(np.column_stack([x + (R + .02) * np.cos(t), y + (R + .02) * np.sin(t), t * 0 + G - .43]), np.stack([np.cos(a), np.sin(a)], 1) * .44, "laknieuw",
                    "#f4f4ee" if i % 2 else SIGNAL, caps=False, hard=80)
        for i in range(12):                                                                          # old tyres, for the boats
            t = 2 * PI * (i + .5) / 12
            if k == 0 and math.cos(t) < .1:
                continue                                                                             # that side is in the sand
            if k and (abs(math.sin(t)) < .3 and math.cos(t) < 0):
                continue                                                                             # there are the steps
            c, s_ = math.cos(t), math.sin(t)
            q = np.arange(20) / 20 * 2 * PI
            at = np.array([x + (R + .30) * c, y + (R + .30) * s_, .95])
            p.pipe(at + np.column_stack([-s_ * np.cos(q) * .62, c * np.cos(q) * .62, np.sin(q) * .62]), .24, "lak", "#24282c", 10, loop=True)
            p.cyl(at + [0, 0, .6], (x + (R + .1) * c, y + (R + .1) * s_, 2.2), .03, "staal", "#53585d", 6)
        z += .010
        flatten(p, circle(x, y, 13.4, 72), z, "lijnhof", BLAUW)
        z += .006
        lijn(p, circle(x, y, 13.0, 72), .7, z, "lijnhof", "#f4f4ee", loop=True)
        lijn(p, circle(x, y, 16.0, 72), .45, z, "lijnhof", SAFETY, loop=True)
        for q in poot(x, y + .8, 5.6):
            flatten(p, np.column_stack([q[:, 0], 2 * y - q[:, 1]])[::-1], z, "lijnhof", "#f4f4ee")
        cijfers(p, str(k + 1), x - 10.2, y + 9.6, z, 3.4, "lijnhof", SAFETY, PI / 2)
        a = np.arange(24) / 24 * 2 * PI
        for t in a:
            if abs(math.cos(t)) < .19 and math.sin(t) * (1 - 2 * k) > 0:
                continue                                                                             # the walkway begins there
            p.lathe([(.22, 0), (.22, .05), (.13, .10), (.01, .11)], "bordlicht", "#58d0ff" if k else "#ffd24a", 12, (x + 16.6 * math.cos(t), y + 16.6 * math.sin(t), G + .02))
    # the apron from the end of the path to the first circle
    x0, x1, y0, y1 = L.APRON
    xw, xe, ys = 92.0, 98.0, 190.0                                                                   # the sides and the end of the path (grond); it opens in two bends to the circle
    cx, cy = L.CIRCLES[0]
    r = 3.0                                                                                          # the bend on the side of the sea touches the path and the circle
    fx, fy = xe + r, cy - math.sqrt((R + r) ** 2 - (cx - xe - r) ** 2)
    t = np.linspace(0, 1, 15)[:, None]
    west = (1 - t) ** 3 * [xw, ys] + 3 * t * (1 - t) ** 2 * [xw, ys + 8] + 3 * t * t * (1 - t) * [cx - R, cy - 6] + t ** 3 * [cx - R, cy]
    end = math.atan2(cy - fy, cx - fx)                                                               # from the path (PI) to where it touches the circle
    a = np.linspace(PI, end, 12)
    east = np.column_stack([fx + r * np.cos(a), fy + r * np.sin(a)])
    b = np.linspace(PI, math.atan2(east[-1][1] - cy, east[-1][0] - cx) + 2 * PI, 16)[1:-1]
    rim = np.column_stack([cx + (R - .01) * np.cos(b), cy + (R - .01) * np.sin(b)])
    mond = np.vstack([west, rim, east[::-1], [[xe, ys]]] if fy < ys - .01 else [west, rim, east[::-1]])
    p.prism(mond, -1.6, G + .006, "beton", "#cbc6ba")
    p.plate(mond, (), G + .013, 0, "grondhof")
    lijn(p, [q + [.25, 0] for q in west[:-1]], .16, G + .022, "lijnhof", SAFETY)
    lijn(p, np.column_stack([fx + (r + .25) * np.cos(a), fy + (r + .25) * np.sin(a)]), .16, G + .022, "lijnhof", SAFETY)
    # the walkway over the water: a deck on three pairs of legs, railings with lifebuoys, a dashed line and small lights
    x0, x1, y0, y1 = L.WALKWAY
    mid = (x0 + x1) / 2
    p.box(x0, x1, y0 - .3, y1 + .3, G - .55, G + .004, "beton", "#cbc6ba", 0)
    p.plate(rect(x0, x1, y0 - .3, y1 + .3), (), G + .010, 0, "grondhof")
    lijn(p, [(mid, y0 + .4), (mid, y1 - .4)], .16, G + .020, "lijnhof", "#f4f4ee", (1.6, 1.4))
    for s_ in (-1, 1):
        e = mid + s_ * (x1 - x0) / 2
        p.box(e - .12, e + .12, y0, y1, G - .62, G + .16, "laknieuw", SIGNAL, .03)
        reling(p, [(e, y0 + .1, G), (e, y1 - .1, G)], 1.1, 2.35, "laknieuw", "#f4f4ee", .034)
        for i, yy in enumerate(np.linspace(y0 + 4, y1 - 4, 5)):
            q = np.arange(24) / 24 * 2 * PI
            for h_ in range(4):                                                                       # a lifebuoy in four colours of two
                w = np.linspace(h_, h_ + 1, 7) / 4 * 2 * PI
                p.pipe(np.column_stack([w * 0 + e - s_ * .13, yy + .30 * np.cos(w), G + .66 + .30 * np.sin(w)]), .085, "laknieuw", SIGNAL if h_ % 2 else "#f4f4ee", 10, caps=False)
        for yy in np.arange(y0 + 1.5, y1 - 1, 4.):
            p.lathe([(.12, 0), (.12, .05), (.02, .09)], "bordlicht", "#ffd24a", 10, (e - s_ * .36, yy, G + .012))
    for yy in L.LEGS_AT:
        for s_ in (-1, 1):
            e = mid + s_ * 2.1
            p.lathe([(.62, -4.6), (.62, -.15)], "beton", "#4f5845", 24, (e, yy, 0))
            p.lathe([(.62, -.15), (.62, .30)], "beton", "#77796a", 24, (e, yy, 0))
            p.lathe([(.62, .30), (.62, G - .95)], "beton", "#cbc6ba", 24, (e, yy, 0))
        p.box(x0 + .25, x1 - .25, yy - .7, yy + .7, G - .98, G - .54, "beton", "#c3beb2", .06)
    # the steps out of the sea, on the side of the beach
    xa, xb, yy, w, za, zb, n = L.SEA_STEPS
    for i in range(n):                                                                                # from the water up; every step stands on the sand
        q0, q1 = xa + (xb - xa) * i / n, xa + (xb - xa) * (i + 1) / n
        top = za + (zb - za) * (i + 1) / n
        p.box(q0, xb + .5, yy - w, yy + w, top - (zb - za) / n - .02, top, "beton", "#77796a" if top < .35 else "#dedbd2", .015)
        if top > .3:
            p.box(q0 - .004, q0 + .10, yy - w + .1, yy + w - .1, top - .02, top + .004, "laknieuw", SAFETY, 0)
    for s_ in (-1, 1):                                                                                # their cheeks, that go down into the sand
        q = Part()
        P = np.array([(xa - .1, za - 1.6), (xb + .3, za - 1.6), (xb + .3, zb - .02), (xb, zb - .02), (xa - .1, za - .02)])
        for f_ in (-1, 1):
            opvlak(p, np.column_stack([P[:, 0] * f_, P[:, 1]]) if f_ > 0 else np.column_stack([-P[:, 0], P[:, 1]])[::-1], (0, yy + s_ * w + f_ * .16, 0), (f_, 0, 0), (0, 0, 1), "beton", "#c3beb2")
        p.box(xa - .1, xa - .08, yy + s_ * w - .16, yy + s_ * w + .16, za - 1.6, za - .02, "beton", "#77796a", 0)
        d = np.array([xb - xa, 0, zb - za]); nrm = np.array([-(zb - za), 0, xb - xa]) / np.hypot(xb - xa, zb - za)
        A = np.array([xa - .1, yy + s_ * w, za - .02])
        B = np.array([xb + .05, yy + s_ * w, zb - .02])
        p.sheet([[A + [0, -.16, 0], B + [0, -.16, 0]], [A + [0, .16, 0], B + [0, .16, 0]]], "beton", "#dedbd2", None, False, two=True)
        p.pipe([A + [.3, 0, 0], A + [.3, 0, 1.0], B + [0, 0, .95], B + [0, 0, 0]], .045, "laknieuw", SIGNAL, 10)
        for t in (.35, .68):
            p.cyl(A + (B - A) * t, A + (B - A) * t + [0, 0, .97], .035, "laknieuw", SIGNAL, 8)
    return p


def grond():
    """The yards and ways: the avenue with its planets, the plaza, the way of the caterpillar from the hall to the platform, the apron of the hall, the yard of the tanks,
    paths to mission control and the garden. Lies on the grass of the cape as one sheet; the paint is on top."""
    p = Part()
    z = G + .012
    A = lambda pts, zz=z, mat="grondhof", col=WHITE: p.plate(pts, (), zz, 0, mat, col)
    A([(-272, -7.5), (-43, -7.5), (-43, 7.5), (-272, 7.5)])                                         # the avenue
    A(rrect(-70, -30.02, -42, -7.5, 4)); A(rrect(-70, -30.02, 7.5, 32, 4))                          # the foot of the platform, on both sides of the stairs
    A([(-42.0, -7.5), (-30.02, -7.5), (-30.02, 7.5), (-42.0, 7.5)])
    A([(-31, -168), (1, -168), (1, -38.02), (-31, -38.02)])                                          # the way of the caterpillar
    A([(-62, -168), (32, -168), (32, -140), (-62, -140)])                                            # before the hall
    A([(30.02, -38), (62, -38), (62, 26), (30.02, 26), (30.02, 7), (36, 7), (36, -7), (30.02, -7)])
    A(rrect(66, 140, -116, -48, 6))
    A([(62, -36), (78, -36), (78, -48), (92, -48), (92, -26), (62, -26)])
    A(rrect(-36, 38, 118, 174, 6))                                                                   # round mission control
    A([(-50, 32), (-36, 32), (-36, 168), (-50, 168)])
    A(rrect(-118, -58, 28, 88, 14))                                                                  # under the cushion
    A(rrect(-222, -186, 186, 214, 6)); A(rrect(-232, -130, 160, 190, 8))
    A([(-186, 192), (-50, 168), (-50, 156), (-186, 180)])
    A([(94, 190), (100, 190), (100, 300), (94, 300)] if False else [(38, 150), (98, 150), (98, 190), (92, 190), (92, 156), (38, 156)])
    A(rrect(-128, -96, -48, -20, 5))                                                                 # before the board that counts
    # paint: the middle of the avenue, stars, the way of the caterpillar, walkways
    z += .008
    lijn(p, [(-268, 0), (-140, 0)], .16, z, "lijnhof", "#f4f4ee", (3., 3.))
    for s in (-1, 1):
        lijn(p, [(-270, s * 6.9), (-72, s * 6.9)], .14, z, "lijnhof", "#f4f4ee")
    for k in range(7):
        flatten(p, ster(1.5) @ np.array([[0, 1.0], [-1.0, 0]]) + [-126 + 5 * k, 0], z, "lijnhof", ZON)
    for x in (-29, -1):
        lijn(p, [(x, -166), (x, -39)], .3, z, "lijnhof", SAFETY)
    lijn(p, [(-15, -166), (-15, -39)], .4, z, "lijnhof", ROOD, (4., 2.))
    for k in range(5):                                                                               # the prints of a caterpillar: small rounds, in pairs
        pass
    for y in np.arange(-160, -44, 9.):
        for s in (-1, 1):
            flatten(p, rrect(-15 + s * 9 - 1.6, -15 + s * 9 + 1.6, y - 2.6, y + 2.6, .8), z, "lijnhof", "#6b6a64")
    cijfers(p, "LANGZAAM", -15, -100, z, 3.0, "lijnhof", "#f4f4ee", PI, 1.6)
    cijfers(p, "RUPS", -15, -108, z, 4.0, "lijnhof", ZON, PI, 1.4)
    for x in (-60, -56):
        lijn(p, [(x, -166), (x, -142)], .14, z, "lijnhof", "#f4f4ee")
    lijn(p, [(-43, 34), (-43, 142), (-31, 145)], .30, z, "lijnhof", ZEE)                              # a blue line: follow it to the control room
    for y in range(40, 140, 14):
        for q in poot(-43, y, .8):
            flatten(p, np.column_stack([q[:, 0], 2 * y - q[:, 1]])[::-1], z + .005, "lijnhof", "#f4f4ee")
    lijn(p, rrect(-112.5, -63.5, 33.5, 82.5, 12), .3, z, "lijnhof", SAFETY, loop=True)
    for k in range(6):
        strook(p, 70 + 11 * k, 70.16 + 11 * k, -114, -108, z, "lijnhof", "#f4f4ee")
    # white lines round the pictures of tulips in the lawn (RocketGarden in IslandLanceer.inl plants them)
    ei = lambda c, x, y, rx, ry, m=40: np.column_stack([c[0] + x + rx * np.cos(np.linspace(0, 2 * PI, m + 1)[:-1]), c[1] + y + ry * np.sin(np.linspace(0, 2 * PI, m + 1)[:-1])])
    wit = lambda o: lijn(p, o, .28, z, "lijnhof", "#f4f4ee", loop=True)
    wit(ei(L.PAW, 5, 0, 8.7, 10.7))
    for s in (-1, 1):
        wit(ei(L.PAW, -6, s * 12.5, 5.0, 4.3, 28)); wit(ei(L.PAW, -12.4, s * 4.8, 5.0, 4.3, 28))
    wit(ei(L.SUN, 0, 0, 11.1, 11.1))
    t = np.linspace(0, 1, 41)
    a0 = math.acos(np.clip((6 ** 2 + 13.6 ** 2 - 10.8 ** 2) / (2 * 6 * 13.6), -1, 1))
    a1 = math.acos(np.clip((6 ** 2 + 10.8 ** 2 - 13.6 ** 2) / (2 * 6 * 10.8), -1, 1))
    bu = PI / 2 + a0 + (2 * PI - 2 * a0) * t                              # the outside of the moon, from horn to horn, and back along its inside
    bi = -PI / 2 + a1 - 2 * a1 * t
    wit(np.vstack([np.column_stack([13.6 * np.cos(bu), 13.6 * np.sin(bu)]), np.column_stack([10.8 * np.cos(bi), 6 + 10.8 * np.sin(bi)])[1:-1]]) + L.MOON)
    wit(np.asarray(ster(9.4)) + [L.MOON[0], L.MOON[1] + 12.5])
    # kerbs along the avenue, drains
    for s in (-1, 1):
        p.box(-272, -72, s * 7.5 - .12, s * 7.5 + .12, G - .1, G + .11, "beton", "#d8d5cc", .02)
    return p


def zoeklicht():
    """A searchlight: the drum with its bow of ribs and the lens. Its axle lies along x through the origin, it shines along +z."""
    p = Part()
    p.lathe([(.001, -.62), (.34, -.60), (.62, -.40), (.74, -.10), (.76, .50), (.82, .52), (.82, .64), (.70, .64), (.68, .42)], "laknieuw", ZEE, 40)
    p.lathe([(.69, .50), (.35, .56), (.001, .58)], "bordlicht", "#fff6df", 36)
    for z in (-.02, .16, .34):
        p.lathe([(.755, z - .03), (.80, z - .02), (.80, z + .02), (.755, z + .03)], "laknieuw", "#17386b", 40)
    for a in np.arange(4) * PI / 2:                                          # bars before the glass
        p.cyl((.10 * math.cos(a), .10 * math.sin(a), .62), (.72 * math.cos(a), .72 * math.sin(a), .62), .018, "laknieuw", "#17386b", 6)
    p.ball((0, 0, .62), .11, "goud", "#ffffff", 14, 7)
    for s in (-1, 1):
        p.cyl((s * .74, 0, 0), (s * .98, 0, 0), .12, "staal", "#b8bec2", 16)
    p.cyl((-.30, -.74, .10), (.30, -.74, .10), .03, "staal", "#b8bec2", 8)      # the handle
    return p


def zoeklichtvoet():
    """Its fork on a turntable: turns about z; the axle at 1.35 m, along x."""
    p = Part()
    p.lathe([(1.02, 0), (1.0, .10), (.86, .14), (.001, .14)], "steenrond", "#a9a497", 36)
    p.lathe([(.72, .14), (.72, .26), (.001, .26)], "laknieuw", "#17386b", 32)
    p.box(-1.06, 1.06, -.20, .20, .24, .38, "laknieuw", ZEE, .04)
    for s in (-1, 1):
        p.box(s * .98 - .07, s * .98 + .07, -.20, .20, .34, 1.30, "laknieuw", ZEE, .03).cyl((s * .90, 0, 1.35), (s * 1.08, 0, 1.35), .20, "laknieuw", ZEE, 24)
        p.cyl((s * 1.08, 0, 1.35), (s * 1.13, 0, 1.35), .09, "goud", "#ffffff", 16)
    return p


def vaan(k):
    """A banner on a white mast along the avenue: a rocket, a paw, a star; a lamp on top. It hangs along +x and waves."""
    p = Part()
    p.lathe([(.20, 0), (.20, .10), (.11, .22), (.075, .5), (.055, 7.1), (.075, 7.12), (.075, 7.2)], "laknieuw", "#f4f4ee", 16)
    p.lathe([(.02, 7.2), (.20, 7.3), (.26, 7.52), (.18, 7.74), (.01, 7.8)], "bordlicht", "#ffd9a0", 18)
    for z in (6.55, 2.75):
        p.cyl((.05, 0, z), (1.52, 0, z), .025, "laknieuw", "#f4f4ee", 8)
        p.ball((1.54, 0, z), .05, "goud", "#ffffff", 10, 5)
    nu, nv = 44, 114
    u, v = np.linspace(0, 1, nu + 1), np.linspace(0, 1, nv + 1)
    P = np.stack(np.broadcast_arrays(.10 + 1.36 * u[:, None], 0., 6.50 - 3.70 * v[None]), 2)
    c = np.stack(np.meshgrid(1.36 * (u[1:] + u[:-1]) / 2 - .68, 1.85 - 3.70 * (v[1:] + v[:-1]) / 2, indexing="ij"), 2)       # metres from its middle, up is up
    col = np.zeros((nu, nv, 4), F)
    col[...] = rgb([ROOD, ZEE, "#17386b"][k])

    def verf(o, kleur):
        o = np.asarray(o, float)
        x, y, q = c[..., 0], c[..., 1], np.zeros(c.shape[:2], bool)
        for (x0, y0), (x1, y1) in zip(o, np.roll(o, -1, 0)):
            q ^= ((y0 > y) != (y1 > y)) & (x < (x1 - x0) * (y - y0) / np.where(abs(y1 - y0) < 1e-9, 1e-9, y1 - y0) + x0)
        col[q] = rgb(kleur)
    st = lambda x, y, r: np.asarray(ster(r)) + [x, y]
    if k == 0:
        verf([(-.50, -.72), (-.24, -.30), (-.24, .20)], ZON); verf([(.50, -.72), (.24, -.30), (.24, .20)], ZON)
        verf([(-.16, -.56), (0, -1.20), (.16, -.56)], "#ffb01e")
        verf([(-.27, -.56), (.27, -.56), (.27, .45), (.20, .82), (.0, 1.18), (-.20, .82), (-.27, .45)], "#f4f4ee")
        verf([(.20, .82), (.0, 1.18), (-.20, .82)], ZEE); verf(circle(0, .32, .15, 24), ZEE)
    elif k == 1:
        for q in poot(0, .05, .46):
            verf(q, "#f4f4ee")
    else:
        verf(st(0, .10, .56), ZON)
    for x, y, r in ((-.42, 1.50, .11), (.40, 1.30, .08), (.44, -1.40, .12), (-.38, -1.55, .08), (.05, 1.62, .06)):
        verf(st(x, y, r), "#f4f4ee" if k != 1 else ZON)
    col[:, :3] = col[:, -3:] = rgb("#f4f4ee")
    p.sheet(P, "doek", col, np.stack(np.broadcast_arrays(u[:, None] * .55, v[None]), 2), True)
    return p


def tribune():
    """The stand: eight broad steps of wood with cushions on them, a terrace behind, over it a sail in stripes on four masts; he may sit where he likes."""
    p = Part()
    a, b, y, h, high = L.STAND
    kl = [ROOD, ZON, ZEE, "#f4f4ee", "#35a84a"]
    p.box(b - 4.8, a + .1, y - h - .25, y - h, G, G + .2, "beton", "#c9c6bc", .02)
    p.box(b - 4.8, a + .1, y + h, y + h + .25, G, G + .2, "beton", "#c9c6bc", .02)
    for k in range(8):
        x1, x0 = a - 1.6 * k, a - 1.6 * (k + 1)
        z = G + .45 * (k + 1)
        p.box(x0, x1, y - h, y + h, z - .45 if k else G, z - .07, "beton", "#dedbd2", .02)
        p.box(x0 - .02, x1 + .05, y - h, y + h, z - .07, z, "plank", "#c49a6c", .015)
        p.box(x1 + .005, x1 + .03, y - h, y + h, z - .30, z - .22, "glow", rgb("#ffd9a0", .9), 0) if k % 2 == 0 else None
        n = 26
        for i in range(n):
            yy = y - h + 1.2 + (2 * h - 2.4) * i / (n - 1)
            if abs(yy - y) < 1.3 or abs(abs(yy - y) - h * .62) < 1.1 or (i * 7 + k * 3) % 5 == 0:
                continue                                                    # the ways up, and a free place here and there
            p.box(x0 + .25, x0 + .85, yy - .32, yy + .32, z, z + .07, "fabric", kl[(i * 3 + k) % 5], .03)
        for yy in (y, y - h * .62, y + h * .62):                          # half steps in the three ways up
            p.box(x1 - .02, x1 + .75, yy - 1.1, yy + 1.1, z - .45, z - .225, "beton", "#dedbd2", .02)
            p.box(x1 + .70, x1 + .76, yy - 1.1, yy + 1.1, z - .24, z - .22, "laknieuw", SAFETY, 0)
    zt = G + high
    for s_ in (-1, 1):                                                     # the sides under the steps, closed with boards
        P = [(a, G), (a, G + .4)] + [q for k in range(8) for q in ((a - 1.6 * k, G + .45 * (k + 1) - .02), (a - 1.6 * (k + 1), G + .45 * (k + 1) - .02))] + [(b, zt), (b, G)]
        P = np.array(P)
        opvlak(p, np.column_stack([(P[:, 0] - b) * s_, P[:, 1]]), (b, y + s_ * h, 0), (s_, 0, 0), (0, 0, 1), "laknieuw", ZEE, .02)
        for k in range(1, 7):                                              # a star under every step, bigger towards the back
            r_ = .12 + .085 * k
            opvlak(p, ster(r_), (a - 1.6 * (k + .5), y + s_ * (h + .024), G + .225 * (k + 1) + .02), (s_, 0, 0), (0, 0, 1), "laknieuw", ZON if k % 2 else "#f4f4ee", .012)
        opvlak(p, np.array([(-4.45 * .5, .12), (4.45 * .5, .12), (4.45 * .5, high - .2), (-4.45 * .5, high - .2)]), (b - 2.3, y + s_ * h, G), (s_, 0, 0), (0, 0, 1), "laknieuw", ROOD, .02)
        q = np.array([(-.42, 0), (.42, 0), (.42, 1.15), (.30, 1.62), (.0, 2.05), (-.30, 1.62), (-.42, 1.15)])     # a rocket on each end
        for o, c in ((np.array([(-.95, -.25), (-.42, .20), (-.42, .85)])[::-1], ZON), (np.array([(.95, -.25), (.42, .20), (.42, .85)]), ZON), (q, "#f4f4ee"), (circle(0, 1.15, .22, 20), ZEE)):
            opvlak(p, o, (b - 2.3, y + s_ * (h + (.024 if c != ZEE else .036)), G + .75), (s_, 0, 0), (0, 0, 1), "laknieuw", c, .012)
    p.box(b - 4.6, b, y - h, y + h, G, zt - .08, "beton", "#cfccc2", .03)
    # its back, which he sees first when he drives in: the counting down, and the word that comes after it
    opvlak(p, np.array([(-h + .3, .25), (h - .3, .25), (h - .3, high - .25), (-h + .3, high - .25)]), (b - 4.6, y, G), (0, 1, 0), (0, 0, 1), "laknieuw", ZEE, .02)
    for k, (t_, c) in enumerate((("5", "#f4f4ee"), ("4", ZON), ("3", "#f4f4ee"), ("2", ZON), ("1", ROOD))):
        yy = y - h + 3.2 + 4.6 * k
        opvlak(p, circle(0, 0, 1.38, 36), (b - 4.62, yy, G + 1.78), (0, 1, 0), (0, 0, 1), "laknieuw", c, .012)
        write_on(p, t_, (b - 4.635, yy, G + 1.02), (0, 1, 0), (0, 0, 1), 1.55, .03, "laknieuw", "#17386b" if c != ROOD else "#f4f4ee")
    write_on(p, "ZOEF!", (b - 4.62, y + h - 9.6, G + .72), (0, 1, 0), (0, 0, 1), 2.2, .05, "laknieuw", ZON)
    p.box(b - 4.6, b, y - h, y + h, zt - .08, zt, "plank", "#c49a6c", .02)
    reling(p, [(b, y - h + .06, zt), (b - 4.54, y - h + .06, zt), (b - 4.54, y + h - .06, zt), (b, y + h - .06, zt)], 1.1, 2.2, "laknieuw", ZEE)
    # four masts that lean back, between them the sail: a wave of stripes, with a string of lamps along its front
    ys = [y - h + 1.0, y - 7.4, y + 7.4, y + h - 1.0]
    for yy in ys:
        p.cyl((b - 4.1, yy, zt), (b - 3.0, yy, zt + 8.4), .17, "laknieuw", "#f4f4ee", 14)
        p.lathe([(.34, 0), (.34, .12), (.18, .2)], "staal", "#6d7378", 16, (b - 4.1, yy, zt))
        p.cyl((b - 3.0, yy, zt + 8.4), (b - 4.9, yy, zt + .1), .03, "staal", "#53585d", 6)
        p.cyl((b - 3.0, yy, zt + 8.4), (a - 4.0, yy, zt + 5.2), .03, "staal", "#53585d", 6)
        p.ball((b - 3.0, yy, zt + 8.5), .24, "goud", "#ffffff", 14, 7)
    u, v = np.linspace(0, 1, 61), np.linspace(0, 1, 13)
    Yv = y - h + .4 + (2 * h - .8) * u
    dip = -.9 * np.sin(PI * np.clip((Yv[:, None] - np.interp(Yv, ys, ys)[:, None]), 0, 1)) * 0 - .55 * np.abs(np.sin(PI * (Yv - ys[0]) / 14.7))[:, None] * np.sin(PI * v)[None]
    xs = b - 3.4 + (a - 4.0 - b + 3.4) * v
    P = np.stack(np.broadcast_arrays(xs[None], Yv[:, None], zt + 5.9 - .9 * v[None] + 1.1 * np.sin(PI * v)[None] * .4 + dip), 2)
    col = np.zeros((60, 12, 4), F)
    for i in range(60):
        col[i, :] = rgb(["#f4f4ee", ROOD, "#f4f4ee", ZON, "#f4f4ee", ZEE][(i // 2) % 6])
    p.sheet(P, "fabric", col, None, True, flip=True)
    p.sheet(P - [0, 0, .03], "fabric", col, None, True)
    for i in range(0, 61, 2):
        c = P[i, -1] + [0, 0, -.12]
        p.ball(c, .09, "bordlicht", ["#ffd24a", "#ff6a4a", "#58d0ff"][(i // 2) % 3], 8, 4)
    p.pipe(P[:, -1], .05, "laknieuw", "#f4f4ee", 8)
    p.pipe(P[:, 0], .05, "laknieuw", "#f4f4ee", 8)
    # two telescopes for whoever cannot wait, on the terrace
    for yy in (y - 13.0, y + 13.0):
        p.cyl((b - .8, yy, zt), (b - .8, yy, zt + 1.05), .06, "laknieuw", ZEE, 12)
        p.cyl((b - 1.2, yy, zt + 1.10), (b - .3, yy, zt + 1.28), .10, "laknieuw", ZON, 14)
    return p


loose("gaas", "glass", "LanceerHuisGlas", "LanceerGrond", "LanceerCirkels")
bouw = lambda: dict(LanceerBerg=berg, LanceerTafel=tafel, LanceerToren=toren, LanceerPoort=poort, LanceerHuis=huis, LanceerHuisGlas=huisglas, LanceerHal=hal, LanceerTanks=tanks, LanceerWalvis=walvis,
                    LanceerMast=mast, LanceerKussen=kussen, LanceerSchotel=schotel, LanceerSchotelTop=schoteltop, LanceerTuin=tuin, LanceerCirkels=cirkels, LanceerGrond=grond, LanceerTribune=tribune, Zoeklicht=zoeklicht, ZoeklichtVoet=zoeklichtvoet, LanceerVaan0=lambda: vaan(0), LanceerVaan1=lambda: vaan(1), LanceerVaan2=lambda: vaan(2))


def foto(obs, out, put):
    to_blender(Part().box(-330, 180, -340, 186, 2.4, G - .0, "turf", "#ffffff", 0).box(-330, 40, 186, 390, 2.4, G - .0, "turf", "#ffffff", 0), "gras", material)
    X, Y = np.meshgrid(np.linspace(40, 180, 71), np.linspace(186, 390, 103), indexing="ij")          # the shore as it runs there (IslandFormer.cpp, Land)
    x_, y_ = X + 3560, Y + 10
    e_ = np.sqrt((x_ / 4030) ** 2 + (y_ / 3350) ** 2)
    r_ = np.clip((1.002 - e_ + .052 * np.sin(x_ * .0041 + y_ * .005) + .024 * np.cos(.013 * y_ - .007 * x_) + .016 * np.cos(.009 * x_)) * 14, 0, 1)
    to_blender(Part().sheet(np.stack([X, Y, -4 + 7 * r_ * r_ * (3 - 2 * r_)], 2), "stone", "#d9c596", two=True), "strand", material)
    to_blender(Part().box(-900, 900, -900, 900, -.5, -.2, "stone", "#2f6f80", 0), "zee", material)
    for n in obs:
        if n in ("LanceerKussen", "LanceerSchotelTop") or n.startswith(("LanceerVaan", "Zoeklicht")):
            continue
        put(n, 0, 0)
    if "LanceerKussen" in obs:
        put("LanceerKussen", L.CUSHION[0], L.CUSHION[1], G)
    if "LanceerVaan0" in obs:
        for i in range(8):
            put("LanceerVaan%d" % (i // 2 % 3), -253 + 33 * (i // 2), -9.1 if i % 2 else 9.1, G, PI / 2 * (-1 if i % 2 else 1))
    if "Zoeklicht" in obs:
        from mathutils import Matrix
        put("ZoeklichtVoet", 24, -66, G)
        o = put("Zoeklicht", 24, -66, G + 1.35)
        o.matrix_world = o.matrix_world @ Matrix.Rotation(-.9, 4, "X")
    if "LanceerSchotelTop" in obs:
        from mathutils import Matrix
        o = put("LanceerSchotelTop", L.DISH[0], L.DISH[1], G + 10.4)
        o.matrix_world = o.matrix_world @ Matrix.Rotation(-.8, 4, "Y")
    import vlucht as V
    raket = {"RaketRomp": V.romp, "RaketZij": V.zijkant, "RaketNeus": V.neus, "LanceerArm": V.arm, "LanceerKraanTop": V.kraan, "LanceerSlede": V.slede, "LanceerVang": V.vangarm, "LanceerDeksel": V.deksel}
    ex = export({k: v for k, v in raket.items()}, False)
    obs.update(ex)
    put("RaketRomp", 0, 0, TABLE); put("RaketZij", -6.1, 0, TABLE); put("RaketZij", 6.1, 0, TABLE, PI); put("RaketNeus", 0, 0, TABLE + 44, PI)
    put("LanceerArm", 0, 0, SEAT); put("LanceerKraanTop", 0, -24, L.TOWER_TOP + .8, .36); put("LanceerSlede", 0, -18.6, 66.0); put("LanceerVang", 5.6, -18.6, 66.0, -2.9)
    d = put("LanceerDeksel", L.SHAFT[0], L.SHAFT[1], DECK - .05); d = put("LanceerDeksel", L.SHAFT[0], L.SHAFT[1], DECK - .05, PI)
    stage(0)
    beeld(out / "lm1.png", (56, -14, 4.8), (53, -29, 3.6), 24)
    beeld(out / "lm2.png", (104, -46, 6), (92, -62, 8), 20)
    beeld(out / "lm3.png", (112, -56, 14), (97, -58, 13), 26)
    beeld(out / "lk1.png", (95, 172, 4.7), (112, 222, 3), 22)
    beeld(out / "lk2.png", (70, 262, 3.6), (112, 244, 2), 20)
    beeld(out / "lk3.png", (162, 250, 3.5), (108, 246, 1.5), 22)
    beeld(out / "lk4.png", (80, 291, 1.6), (100, 283, 2.4), 24)
    beeld(out / "lk5.png", (112, 218, 4.7), (112, 285, 3), 24)
    beeld(out / "lk6.png", (150, 160, 26), (108, 250, 2), 24)
    beeld(out / "lz.png", (28, -72, 5.2), (24, -66, 4.2), 24)
    beeld(out / "lg.png", (-196, -10, 5.5), (-226, -36, 6), 22)
    beeld(out / "lh.png", (-231, -40, 8.2), (0, -6, 34), 20)
    beeld(out / "l1.png", (-190, 60, 14), (-20, -10, 40), 24, (1200, 800))
    beeld(out / "l2.png", (-68, 9, 4.6), (0, -8, 30), 20, (1000, 1000))
    beeld(out / "l3.png", (-26, 20, 10.7), (4, -6, 16), 20)
    beeld(out / "l4.png", (58, 14, 5), (0, 0, 14), 24)
    beeld(out / "l5.png", (-60, 100, 5), (0, 146, 9), 22)
    beeld(out / "l6.png", (-40, -80, 5), (-20, -168, 36), 18, (1000, 900))
    beeld(out / "l7.png", (40, -40, 6), (92, -78, 11), 24)
    beeld(out / "l8.png", (-82, -40, 5), (-44, -58, 32), 24)
    beeld(out / "l9.png", (-128, 30, 8), (-88, 58, 4), 24)
    beeld(out / "la.png", (-150, 200, 5), (-190, 170, 14), 22)
    beeld(out / "lb.png", (-176, 214, 5), (-200, 200, 14), 24)
    beeld(out / "lc.png", (-4, 150, 14.3), (0, 0, 44), 24)
    beeld(out / "ld.png", (80, 170, 26), (112, 240, 3), 24)
    beeld(out / "le.png", (-260, -260, 190), (-10, 0, 0), 26, (1200, 800))
    beeld(out / "lf.png", (3.4, -28, SEAT + 1.7), (0, -6, SEAT + 1), 18)


if __name__ == "__main__":
    go(bouw(), foto)
