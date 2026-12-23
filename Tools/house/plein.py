"""The court in front of the house as a young child would lay it out: a play road round the fountain with kerbs in red and white,
rainbow keys that sound on the way to the front door, lawns with flowers and dinosaurs clipped out of hedge."""
import math
import numpy as np
from kit import lin, mix, area, rot
from plan import *
from green import leaves, bloom, grass

CX, CY = -35., 0.                     # the fountain
R0, R1 = 8.35, 13.4                   # the play road round it
TAR, PAINT, SUN, RED = "#3d434d", "#f3f1ea", "#ffc928", "#d8352c"
KEYS = ["#e8402f", "#f5821f", "#ffcf2e", "#53b848", "#1fa7a0", "#2f7fd6", "#6a55c8", "#d9549f"]
KEY0, KEYW = -21.5, .74               # west edge of the first key, and how broad one is


def arc(x, y, r, a, b, n=24):
    return [(x + r * math.cos(t), y + r * math.sin(t)) for t in np.linspace(a, b, n)]


def oval(x, y, rx, ry, e=2.6, n=56):
    c, s = np.cos(np.linspace(0, math.tau, n, endpoint=False)), np.sin(np.linspace(0, math.tau, n, endpoint=False))
    return [(x + rx * math.copysign(abs(a) ** (2 / e), a), y + ry * math.copysign(abs(b) ** (2 / e), b)) for a, b in zip(c, s)]


def fillet(xl, side, r=3.4):
    """The round corner between the drive (edge at x = xl) and the play road; side -1 is its west edge."""
    fx = xl + side * r; fy = CY - math.sqrt((R1 + r) ** 2 - (fx - CX) ** 2)
    t = np.array([CX - fx, CY - fy]) / (R1 + r) * r; b = math.atan2(t[1], t[0]); a = 0. if side < 0 else math.pi
    if b - a > math.pi:
        b -= math.tau
    if a - b > math.pi:
        b += math.tau
    return [(xl, fy)] + arc(fx, fy, r, a, b, 12) + [(xl, fy + 5.)]


LAWNS = [oval(-22.6, 20.6, 6.3, 5.6, 3.2), oval(-47.9, 18.9, 5.7, 5.7, 2.2), oval(-47.9, -18.9, 5.7, 5.7, 2.2), oval(-36., 21.6, 4.6, 4.1, 2.4), oval(-52.6, 0., 2.1, 6.4, 2.4), oval(-25.9, -17.4, 2.2, 4.2, 2.6)]


def zones():
    """Loops from the bottom up: (points, sort, colour). Sort 1 is road, 2 paint on it, 3 lawn, 0 nothing."""
    Z = [(arc(CX, CY, R1, 0, math.tau * 71 / 72, 72), 1, TAR),
         ([(-38.6, -27.12), (-29.4, -27.12), (-29.4, -8), (-38.6, -8)], 1, TAR),                                       # from the gate
         ([(-38., -53.), (-30., -53.), (-30., -27.), (-38., -27.)], 1, TAR), (fillet(-38.6, -1), 1, TAR),
         ([(-30., -25.6), (-13.42, -25.6), (-13.42, -7.3), (-18.4, -7.3), (-22.3, -4.4), (-24., -4.), (-30., -8.)], 1, TAR),        # to the garages
         (arc(CX, CY, R0, 0, math.tau * 59 / 60, 60), 0, None)]
    p = lambda pts, c=PAINT: Z.append((pts, 2, c))
    band = lambda r, w, a, b, c=PAINT, n=8: p(arc(CX, CY, r + w / 2, a, b, n) + arc(CX, CY, r - w / 2, b, a, n), c)
    mid = (R0 + R1) / 2
    for i in range(18):                                                         # the broken line in the middle
        a = math.tau * (i + .5) / 18
        if min(abs(a), math.tau - a) < .28 or abs(a - math.pi / 2) < .14:
            continue
        band(mid, .17, a - .085, a + .085)
    for i in range(7):                                                          # the crossing between the door and the fountain
        x = R0 + CX + .42 + i * .70
        p([(x, -1.9), (x + .38, -1.9), (x + .38, 1.9), (x, 1.9)])
    n = 10; w = (R1 - R0) / n                                                   # start and finish
    for i in range(n):
        for j in range(4):
            y0 = CY + R0 + i * w; x0 = CX - 2 * w + j * w
            p([(x0, y0), (x0 + w, y0), (x0 + w, y0 + w), (x0, y0 + w)], PAINT if (i + j) % 2 else "#16181c")
    arrow = np.array([(-.22, -1.5), (.22, -1.5), (.22, .3), (.75, .3), (0, 1.5), (-.75, .3), (-.22, .3)])
    def put(shape, x, y, yaw, c=PAINT, s=1.):
        q = np.asarray(shape) * s; co, si = math.cos(yaw), math.sin(yaw)
        p([(x + co * a - si * b, y + si * a + co * b) for a, b in q], c)
    for a in (math.pi * .80, math.pi * 1.22):                                   # everybody drives the same way round
        for r in (mid - 1.25, mid + 1.25):
            put(arrow, CX + r * math.cos(a), CY + r * math.sin(a), a, SUN, .8)
    for x, yaw in ((-36., 0.), (-32., math.pi)):
        put(arrow, x, -33., yaw); put(arrow, x, -44., yaw)
    for y in np.arange(-52., -28., 3.2):
        p([(-34.09, y), (-33.91, y), (-33.91, y + 1.7), (-34.09, y + 1.7)])
    star = [(math.sin(i * math.pi / 5) * (1. if i % 2 == 0 else .42), math.cos(i * math.pi / 5) * (1. if i % 2 == 0 else .42)) for i in range(10)]
    put([(math.cos(t) * 1.75, math.sin(t) * 1.75) for t in np.linspace(0, math.tau, 40, endpoint=False)], -34., -22.4, 0., "#2f7fd6"); put(star, -34., -22.4, math.pi, SUN, 1.5)
    for y in (-24.9, -19.5, -14.2, -8.6):                                       # a bay for every garage door
        p([(-19.4, y - .07), (-13.6, y - .07), (-13.6, y + .07), (-19.4, y + .07)])
    for (y, c) in ((-22.2, RED), (-16.8, SUN), (-11.4, "#53b848")):              # with a car on it, seen from above
        car = [(-1.5, -.52), (-1.3, -.72), (1.1, -.72), (1.5, -.5), (1.5, .5), (1.1, .72), (-1.3, .72), (-1.5, .52)]
        put(car, -16.4, y, math.pi, c)
        put([(.45, -.55), (.9, -.46), (.9, .46), (.45, .55)], -16.4, y, math.pi, TAR); put([(-.95, -.5), (-.65, -.55), (-.65, .55), (-.95, .5)], -16.4, y, math.pi, TAR)
        for s in (-1, 1):
            for x in (-.95, .85):
                put([(x - .28, s * .70), (x + .28, s * .70), (x + .28, s * .90), (x - .28, s * .90)], -16.4, y, math.pi, PAINT)
    for l in LAWNS:
        Z.append((l, 3, None))
    return Z


def cut(Z, extra=()):
    """One flat partition of the plane out of overlapping loops: points, triangles and the loop on top of each."""
    from mathutils.geometry import delaunay_2d_cdt
    V, F = [], []
    for pts, *_ in Z:
        q = np.asarray(pts, float); q = q if area(q) > 0 else q[::-1]
        F.append(list(range(len(V), len(V) + len(q)))); V += [(float(a), float(b)) for a, b in q]
    V += [(float(a), float(b)) for a, b in extra]
    v, _, t, _, _, of = delaunay_2d_cdt(V, [], F, 1, 1e-4)
    keep = [(x, max(i)) for x, i in zip(t, of) if i]
    return np.array([tuple(q) for q in v]), np.array([list(x) for x, _ in keep]), np.array([i for _, i in keep])


def border(V, T, inside):
    """The outlines of the marked triangles as chains of points, with the marked side on the left."""
    e = {}
    for t in T[inside]:
        for a, b in ((t[0], t[1]), (t[1], t[2]), (t[2], t[0])):
            if (b, a) in e:
                del e[(b, a)]
            else:
                e[(a, b)] = 1
    nxt = {}
    for a, b in e:
        nxt.setdefault(a, []).append(b)
    out = []
    while nxt:
        a = next(iter(nxt)); run = [a]
        while run[-1] in nxt:
            b = nxt[run[-1]].pop()
            if not nxt[run[-1]]:
                del nxt[run[-1]]
            run.append(b)
            if b == a:
                break
        out.append(V[run])
    return out


def along(line, step):
    """Pieces of about one step along a chain: middle, direction, length."""
    d = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(line, axis=0), axis=1))])
    if d[-1] < .2:
        return []
    n = max(1, round(d[-1] / step)); s = np.linspace(0, d[-1], n + 1)
    p = np.stack([np.interp(s, d, line[:, i]) for i in (0, 1)], 1); v = np.diff(p, axis=0); l = np.linalg.norm(v, axis=1)
    return [((p[i] + p[i + 1]) / 2, v[i] / max(l[i], 1e-6), l[i], i) for i in range(n)]


def within(poly, X, Y):
    """Which points lie in the loop."""
    p = np.asarray(poly, float); q = np.roll(p, -1, 0); r = np.zeros(X.shape, bool)
    for (ax, ay), (bx, by) in zip(p, q):
        if ay == by:
            continue
        r ^= ((ay > Y) != (by > Y)) & (X < (bx - ax) * (Y - ay) / (by - ay) + ax)
    return r


def inner(poly, d):
    """The same loop, d smaller; good enough for the round shapes here."""
    p = np.asarray(poly, float); p = p if area(p) > 0 else p[::-1]
    e = np.roll(p, -1, 0) - np.roll(p, 1, 0); n = np.stack([-e[:, 1], e[:, 0]], 1) / np.maximum(1e-9, np.linalg.norm(e, axis=1))[:, None]
    return p + n * d


def court_floor(P, k, court, rng):
    """Bricks everywhere the court is, then the road and the lawns over them."""
    Z = zones(); V, T, on = cut(Z)
    sort = np.array([z[1] for z in Z])[on]
    # ---- bricks in four warm tones, laid in running bond
    L, B, nx, ny = .43, .215, None, None
    xs, ys = np.arange(-56.2, -13.35, L), np.arange(-27., 27., B)
    X = (xs[None, :] + (np.arange(len(ys)) % 2)[:, None] * L / 2 + L / 2).ravel(); Y = np.repeat(ys + B / 2, len(xs))
    ok = court(X, Y) & (X < -13.36 - L / 2 + .2) & ~(np.hypot(X - CX, Y - CY) < 9.0)
    ok &= ~(within(Z[1][0], X, Y) & (Y < -11.5)) & ~((np.hypot(X - CX, Y - CY) < R1 - .4)) & ~(within(inner(Z[4][0], .35), X, Y))
    for l in LAWNS:
        ok &= ~within(inner(l, .4), X, Y)
    ok &= ~((X > KEY0 + .1) & (X < KEY0 + 8 * KEYW) & (np.abs(Y) < 1.95))
    X, Y = X[ok], Y[ok]; n = len(X)
    tone = np.array([lin(c) for c in ("#c4825a", "#b5714c", "#d39c70", "#a8634a", "#c98f69")])[rng.choice(5, n, p=(.32, .24, .2, .1, .14))]
    cloud = 1 + .10 * np.sin(X * .31 + 1.3 * np.sin(Y * .23)) * np.cos(Y * .27 + X * .11)
    k.boxes(np.stack([X, Y, -.04 + rng.uniform(-.0025, .0025, n)], 1), np.tile([L - .012, B - .012, .08], (n, 1)), "Stone", tone * (cloud * rng.uniform(.88, 1.12, n))[:, None], .006, uvoff=True)
    # ---- road and paint: one sheet, so that nothing lies on anything
    up = np.broadcast_to((0, 0, 1.), (3, 3))
    for i, (pts, s, c) in enumerate(Z):
        t = T[(on == i)]
        if s in (1, 2) and len(t):
            q = V[t].reshape(-1, 2); k._push("Concrete", np.column_stack([q, np.full(len(q), .014)]), np.broadcast_to((0, 0, 1.), (len(q), 3)), q * (1, -1), lin(c), None, np.arange(len(q)).reshape(-1, 3))
    # ---- kerbs along the road, in red and white; not where he drives in or out of the garages
    C, S, K, A = [], [], [], []
    road = (sort == 1) | (sort == 2)
    for line in border(V, T, road):
        for (m, d, l, i) in along(line, .62):
            if m[0] > -13.6 or m[1] < -27.3 and abs(m[0] + 34) < 4.4 or m[1] < -52.8:
                continue
            nrm = np.array([d[1], -d[0]])                                        # away from the road
            C.append((*(m + nrm * .13), -.015)); S.append((l - .006, .30, .10)); K.append(lin(RED if i % 2 else PAINT)); A.append(rot(math.atan2(d[1], d[0])))
    f = rng.uniform(.9, 1.06, len(C))[:, None]
    k.boxes(C, S, "Concrete", np.array(K) * f, .018, Rm=np.array(A), uvoff=True)
    # ---- lawns: a stone edge, short grass in two greens as if just mown, tufts and daisies
    for j, l in enumerate(LAWNS):
        q = np.asarray(l); c = q.mean(0); t = T[on == [i for i, z in enumerate(Z) if z[1] == 3][j]]
        lawn(k, V, t, q, rng, j)
        C, S, A = [], [], []
        for (m, d, l_, i) in along(np.vstack([q, q[:1]]), .5):
            C.append((*m, .0)); S.append((l_ - .008, .16, .16)); A.append(rot(math.atan2(d[1], d[0])))
        k.boxes(C, S, "Stone", np.array([lin("#efe6d6")]) * rng.uniform(.88, 1.05, len(C))[:, None], .02, Rm=np.array(A), uvoff=True)
    # ---- the frame round the rainbow keys
    x0, x1 = KEY0, KEY0 + 8 * KEYW
    k.box(x0 - .02, x1 + .02, -2.02, 2.02, -.1, -.052, "Plain", "#22262c", 0)
    for s in (-1, 1):
        k.box(x0 - .1, x1 + .1, s * 2.02 - .06 + s * .06, s * 2.02 + .06 + s * .06, -.1, .02, "Stone", "#efe6d6", .012)
    for x in (x0 - .07, x1 + .07):
        k.box(x - .06, x + .06, -2.02, 2.02, -.1, .012, "Stone", "#efe6d6", .012)


def lawn(k, V, t, q, rng, j):
    p = V[t].reshape(-1, 2); z = .02
    k._push("Turf", np.column_stack([p, np.full(len(p), z)]), np.broadcast_to((0, 0, 1.), (len(p), 3)), p * (1, -1), lin("#5d9c38"), None, np.arange(len(p)).reshape(-1, 3))
    lo, hi = q.min(0), q.max(0); m = int((hi - lo).prod() * 74)
    X, Y = rng.uniform(lo[0], hi[0], m), rng.uniform(lo[1], hi[1], m); ok = within(inner(q, .1), X, Y); X, Y = X[ok], Y[ok]; m = len(X)
    # blades: three-cornered, two at a place, stripes from the mower
    stripe = (np.floor((X * .6 + Y * .8) / 1.15) % 2) * 2 - 1
    for r in range(3):
        a = rng.uniform(0, math.tau, m); w = rng.uniform(.012, .022, m); h = rng.uniform(.07, .15, m); lean = rng.uniform(-.05, .05, (m, 2)) + np.stack([stripe * .03, 0 * stripe], 1)
        x, y = X + rng.uniform(-.05, .05, m), Y + rng.uniform(-.05, .05, m); d = np.stack([np.cos(a), np.sin(a)], 1) * w[:, None]
        A = np.column_stack([x - d[:, 0], y - d[:, 1], np.full(m, z)]); B = np.column_stack([x + d[:, 0], y + d[:, 1], np.full(m, z)]); C = np.column_stack([x + lean[:, 0], y + lean[:, 1], z + h])
        col = np.array(lin("#6fae3e")) * (1 + stripe * .14 + rng.uniform(-.18, .18, m))[:, None]
        K = np.stack([col * .62, col * .62, col * 1.2], 1).reshape(-1, 3)
        k._push("Leaf", np.stack([A, B, C], 1).reshape(-1, 3), np.broadcast_to((0, 0, 1.), (3 * m, 3)), np.zeros((3 * m, 2)), np.clip(K, 0, 1), None, np.arange(3 * m).reshape(-1, 3))
    n = int((hi - lo).prod() * 1.3); X, Y = rng.uniform(lo[0], hi[0], n), rng.uniform(lo[1], hi[1], n); ok = within(inner(q, .4), X, Y)
    for i, (x, y) in enumerate(zip(X[ok], Y[ok])):                                # daisies and buttercups
        c = ("#ffffff", "#ffe14a", "#ffffff", "#ff9ec4")[i % 4]; h = rng.uniform(.10, .19); r = rng.uniform(.035, .055)
        k.lathe([(0, h - .006), (r * .6, h), (r, h + .012)], "Leaf", c, 8, x=x, y=y); k.ball(x, y, h + .008, r * .34, mat="Leaf", col="#e8a21c", n=6, m=4)


def keys(P):
    """Eight mats of coloured glass; the game lights the one he stands on and plays its note."""
    for i, c in enumerate(KEYS):
        k = P.part("Toets%d" % (i + 1))
        k.box(-KEYW / 2 + .012, KEYW / 2 - .012, -1.95, 1.95, -.05, .012, "Gloss", c, .012)


# ---------------------------------------------------------------- dinosaurs of hedge
def clipped(k, balls, col, seed, dens=300, size=.075):
    """One bush out of many balls (x, y, z, radius): leaves only where the outside is."""
    g = np.random.default_rng(seed); B = np.asarray(balls, float); Pn, Nn = [], []
    for i, (x, y, z, r) in enumerate(B):
        n = int(4 * math.pi * r * r * dens) + 12; v = g.normal(0, 1, (n, 3)); v /= np.linalg.norm(v, axis=1)[:, None]
        p = B[i, :3] + v * r * g.uniform(.97, 1.05, n)[:, None]
        d = np.linalg.norm(p[:, None] - B[None, :, :3], axis=2) - B[None, :, 3] * .985; d[:, i] = 1.
        ok = (d.min(1) > 0) & (p[:, 2] > .02); Pn.append(p[ok]); Nn.append(v[ok])
        k.ball(x, y, z, r * .94, mat="Turf", col=mix(col, "#16240e", .4), n=16, m=9)
    leaves(k, np.concatenate(Pn), np.concatenate(Nn), size, col, seed=seed)


def chain(pts, n=9):
    """Balls along a bent line of (x, y, z, r)."""
    p = np.asarray(pts, float); s = np.linspace(0, len(p) - 1, n); return [tuple(np.interp(s_, range(len(p)), p[:, i]) for i in range(4)) for s_ in s]


def face(k, at, look, side, r, gap):
    """Two big eyes on a head at `at` that looks along `look`."""
    for s in (-1, 1):
        e = np.array(at) + np.array(side) * s * gap
        k.ball(*e, r, mat="Gloss", col="#ffffff", n=18, m=10); q = e + np.array(look) * r * .55 + np.array(side) * s * r * .38 + np.array([0, 0, r * .10]); k.ball(*q, r * .62, mat="Gloss", col="#14181f", n=16, m=9)
        q = q + np.array(look) * r * .42 + np.array(side) * s * r * .15 + np.array([0, 0, r * .28]); k.ball(*q, r * .19, mat="Gloss", col="#ffffff", n=8, m=5)


def turned(balls, x, y, yaw):
    c, s = math.cos(yaw), math.sin(yaw); return [(x + c * a - s * b, y + s * a + c * b, z, r) for a, b, z, r in balls]


def dinosaurs(P, h):
    # the long neck, south-west: he can walk between its legs
    x, y, yaw = -47.6, 19.2, -.75
    B = chain([(-1.5, 0, 2.15, .95), (-.4, 0, 2.35, 1.15), (.8, 0, 2.3, 1.02)], 5) + chain([(1.3, 0, 2.6, .78), (2.1, 0, 3.6, .55), (2.5, 0, 4.7, .44), (2.75, 0, 5.6, .40)], 9) + [(3.0, 0, 5.95, .52), (3.45, 0, 5.85, .42), (3.75, 0, 5.78, .32)]
    B += chain([(-2.0, 0, 1.95, .75), (-3.0, .15, 1.45, .48), (-3.9, .45, 1.05, .30), (-4.6, .85, .95, .16)], 10)
    for a, b in ((.95, .62), (.95, -.62), (-1.35, .66), (-1.35, -.66)):
        B += chain([(a, b, 1.6, .48), (a, b, .9, .40), (a, b, .3, .40)], 5)
    clipped(h, turned(B, x, y, yaw), "#4f8a35", 31); c, s = math.cos(yaw), math.sin(yaw); w = lambda a, b, z: (x + c * a - s * b, y + s * a + c * b, z)
    face(h, w(3.22, 0, 6.18), (c, s, 0), (-s, c, 0), .19, .36)
    for a, b in ((.95, .62), (.95, -.62), (-1.35, .66), (-1.35, -.66)):
        q = w(a, b, 0); P.slab(q[0] - .36, q[0] + .36, q[1] - .36, q[1] + .36, 0, 1.5, "topiary")
    # the tyrannosaur, north-west: cheerful, small arms, looks at the gate
    x, y, yaw = -47.6, -18.6, .18
    B = chain([(-.6, 0, 1.75, .85), (.1, 0, 2.2, .98), (.55, 0, 2.95, .82)], 6) + chain([(.7, 0, 3.4, .62), (.95, 0, 3.9, .60)], 3) + [(1.1, 0, 4.25, .74), (1.6, 0, 4.2, .62), (2.05, 0, 4.12, .52), (2.4, 0, 4.05, .42), (1.7, 0, 3.72, .40), (2.1, 0, 3.66, .32)]
    B += chain([(-1.1, 0, 1.55, .70), (-2.1, 0, 1.15, .50), (-3.1, .2, .95, .32), (-3.9, .55, 1.1, .17)], 10)
    for b in (-.62, .62):
        B += chain([(.0, b, 1.45, .58), (.25, b, .85, .40), (.05, b, .32, .32)], 5) + [(.42, b, .2, .30), (.75, b, .16, .22)] + chain([(1.05, b * .95, 2.7, .24), (1.45, b * .95, 2.5, .18), (1.62, b * .9, 2.72, .14)], 4)
    clipped(h, turned(B, x, y, yaw), "#5c9a3a", 32); c, s = math.cos(yaw), math.sin(yaw); w = lambda a, b, z: (x + c * a - s * b, y + s * a + c * b, z)
    face(h, w(1.42, 0, 4.72), (c, s, 0), (-s, c, 0), .23, .40)
    for i in range(6):                                                           # teeth
        for b in (-1, 1):
            q = w(1.55 + i * .17, b * (.36 - i * .035), 3.93); h.lathe([(0, -.13), (.05, 0)], "Gloss", "#fff8e6", 8, x=q[0], y=q[1], z=q[2])
    q = w(0, 0, 0); P.slab(q[0] - .9, q[0] + .9, q[1] - .95, q[1] + .95, 0, 2.2, "topiary")
    # three horns, in the south
    x, y, yaw = -36., 21.8, -1.35
    B = chain([(-1.5, 0, 1.15, .75), (-.5, 0, 1.35, .95), (.5, 0, 1.3, .88)], 5) + [(1.2, 0, 1.35, .72), (1.75, 0, 1.2, .60), (2.2, 0, 1.0, .42)] + chain([(-2.0, 0, .95, .5), (-2.8, 0, .65, .3), (-3.4, 0, .5, .15)], 7)
    for t in np.linspace(-.5, math.pi + .5, 11):
        B.append((.95, 1.02 * math.cos(t), 1.62 + .98 * math.sin(t), .30))
    for a in (.55, -1.25):
        for b in (-.52, .52):
            B += chain([(a, b, .8, .42), (a, b, .28, .34)], 3)
    clipped(h, turned(B, x, y, yaw), "#468238", 33); c, s = math.cos(yaw), math.sin(yaw); w = lambda a, b, z: (x + c * a - s * b, y + s * a + c * b, z)
    face(h, w(1.62, 0, 1.72), (c, s, 0), (-s, c, 0), .17, .38)
    for a, b, z, l, r in ((1.5, .34, 1.95, 1.05, .13), (1.5, -.34, 1.95, 1.05, .13), (2.42, 0, 1.3, .5, .11)):
        h.tube([w(a, b, z), w(a + l * .5, b, z + l * .30), w(a + l * .8, b, z + l * .78)], [r, r * .7, .012], "Gloss", "#fff3d4", 12)
    q = w(-.2, 0, 0); P.slab(q[0] - .95, q[0] + .95, q[1] - 1.6, q[1] + 1.6, 0, 1.6, "topiary")
    # beds of flowers at their feet and on the islands
    g = np.random.default_rng(8)
    cols = ("#ff5a4a", "#ffc53a", "#ff8fc0", "#ffffff", "#8a6ae0", "#ff8a2a")
    for cx, cy, rx, ry, n in ((-52.6, 0., 1.5, 5.6, 46), (-25.9, -17.4, 1.5, 3.2, 26)):
        for i in range(n):
            a, r = g.uniform(0, math.tau), math.sqrt(g.uniform(0, 1)); bloom(h, cx + rx * r * math.cos(a), cy + ry * r * math.sin(a), .02, g.uniform(.34, .52), cols[i % 6], i + 3, 8)
    for l in LAWNS[:4]:
        q = inner(l, .55)
        for i in range(0, len(q), 2):
            if g.random() < .55:
                bloom(h, q[i][0], q[i][1], .02, g.uniform(.24, .36), cols[int(g.integers(6))], i + 11, 6)


def climber(k, x0, x1, y, side, z1, seed, col="#e0529c"):
    """A flowering climber over a wall that runs along x."""
    g = np.random.default_rng(seed); n = int((x1 - x0) * z1 * 150)
    X, Z = g.uniform(x0, x1, n), z1 * g.uniform(0, 1.12, n); f = .5 + .5 * np.sin(X * 1.7 + seed) * np.cos(X * .8 + 2 * seed); ok = Z > z1 * (1.02 - .85 * f)
    X, Z = X[ok], Z[ok]; Pn = np.stack([X, np.full(len(X), y) + side * (.05 + .16 * g.uniform(0, 1, len(X))), Z], 1); N = np.broadcast_to((0, side, .3), (len(X), 3))
    leaves(k, Pn, N, .10, "#4c8436", seed); m = g.random(len(X)) < .45; leaves(k, Pn[m] + [0, side * .06, 0], N[m], .085, col, seed + 1, .25)


def build(P, k, h, court):
    rng = np.random.default_rng(66)
    court_floor(P, k, court, rng); keys(P); dinosaurs(P, h)
