"""Hats for the rocket, and the stand where he chooses one. Metres; every hat stands as the nose of the rocket does (vlucht.neus): z 0 at the foot of the nose, the
great window looks along +x, the hatch is at +y. The stand: origin on the ground, he stands at x -2.6 and looks along +x at it and at the rocket behind it.
  blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P muts.py -- [--only A,B] [--foto DIR]
Order of the hats, as in Spaceport::hat: 1 shark, 2 unicorn, 3 crown, 4 propeller cap, 5 cat, 6 Christmas hat."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *
import vlucht as V

M = "laknieuw"
WIT, ROOD, GEEL, BLAUW, GROEN, ORANJE, ROZE, PAARS, DONKER, GOUD = "#f7f5ef", "#e2362b", "#ffc62b", "#2f7fd0", "#3aa655", "#ff8a24", "#ff8fc0", "#9a6be0", "#1d2226", "#f5b52e"
VEE = [ROOD, ORANJE, GEEL, GROEN, BLAUW, PAARS]
PET_HUB, MINI, PEG = 29.35, .10, .07                             # the hub of the propeller; the scale of the little rocket on the stand and of the hats on their pegs


def nr(h):
    return float(V.neusvorm(h))


def op(a, h, r=0.):
    """A place on the skin of the nose: angle, height, so much outside it."""
    q = nr(h) + r
    return np.array([q * math.cos(a), q * math.sin(a), h])


def loft(p, loops, mat, col, dicht=(True, True)):
    """Closed loops one after another, with a point at the ends."""
    P = np.asarray(loops, float)
    m = P.shape[0] // 2 if P.shape[0] > 2 else 0
    c, a = P[m].mean(0), P[m, 0]
    n = np.cross(P[m + 1, 0] - a if m + 1 < len(P) else a - P[m - 1, 0], P[m, 1] - a)
    flip = bool(np.dot(n, a - c) < 0)
    if dicht[0]:
        P = np.concatenate([np.repeat(P[:1].mean(1, keepdims=True), P.shape[1], 1) + 1e-5 * (P[:1] - P[:1].mean(1, keepdims=True)), P])
    if dicht[1]:
        P = np.concatenate([P, np.repeat(P[-1:].mean(1, keepdims=True), P.shape[1], 1) + 1e-5 * (P[-1:] - P[-1:].mean(1, keepdims=True))])
    p.sheet(P, mat, col, None, True, False, True, flip)


def vin(p, voor, achter, dik, zij, mat, col, n=12, m=20):
    """A fin: its front edge and its back edge from the root to the tip (points), how thick it is there, and the way of its thickness."""
    s = np.linspace(0, 1, n)
    k = np.linspace(0, 1, len(voor))
    A = np.column_stack([np.interp(s, k, np.asarray(voor, float)[:, i]) for i in range(3)])
    B = np.column_stack([np.interp(s, k, np.asarray(achter, float)[:, i]) for i in range(3)])
    t = np.interp(s, np.linspace(0, 1, len(dik)), dik)
    q = np.linspace(0, 2 * PI, m + 1)[:-1]
    w = np.asarray(zij, float) / np.linalg.norm(zij)
    loft(p, [(A[i] + B[i]) / 2 + np.outer(np.cos(q), (A[i] - B[i]) / 2) + np.outer(np.sin(q) * np.sqrt(np.maximum(.03, .5 + .5 * np.cos(q) * .6)), w) * t[i] / 2 for i in range(n)], mat, col)


def vel(p, h0, col, lift=.10, top=27.12, n=18):
    """A second skin over the nose, from this height to its tip."""
    hs = np.linspace(h0, 26.9, n)
    p.lathe([(nr(h0) - .03, h0), (nr(h0) + lift, h0)] + [(nr(h) + lift, h) for h in hs[1:]] + [(.16, top), (.01, top + .02)], M, col, 72)


def oog(p, a, h, r, iris=None, lid=None, kijk=(.5, .12)):
    """A round eye on the skin that looks ahead."""
    c = op(a, h, -.18 * r)
    p.ball(c, r, M, WIT, 28, 16)
    d = unit(np.array([math.cos(a * .55), math.sin(a * .55), kijk[1]]))
    if iris:
        p.ball(c + d * r * .34, r * .74, M, iris, 24, 14)
    p.ball(c + d * r * .58, r * .56, M, DONKER, 22, 12)
    p.ball(c + d * r * 1.02 + np.array([0, .16 * r, .24 * r]), r * .16, M, WIT, 12, 8)
    if lid:
        t = np.linspace(-1.15, 1.15, 13)
        side = unit(np.cross([0, 0, 1.0], d))
        p.pipe([c + side * math.sin(x) * r * 1.06 + np.array([0, 0, 1.]) * math.cos(x) * r * 1.02 + d * r * .25 for x in t], r * .17, M, lid, 8)


def mond(p, h=16.35, breed=.95, diep=.75, col=DONKER, r=.10):
    """A smile under the window."""
    a = np.linspace(-breed, breed, 21)
    p.pipe([op(x, h - diep * math.cos(x / breed * PI / 2), .05) for x in a], r, M, col, 8)
    for s in (-1, 1):
        p.ball(op(s * breed, h, .05), r * 1.35, M, col, 10, 6)


def haai():
    """The window is its mouth: he looks out between its teeth."""
    p = Part()
    HUID, BUIK, TAND, VLEES = "#4d86ad", "#eef3f4", "#fffdf6", "#d8404a"
    vel(p, 19.25, HUID, .12)
    V.band(p, nr_v, 12.6, 16.62, M, BUIK, -1.32, 1.32, .035, 96, 6)
    V.band(p, nr_v, 16.6, 16.99, M, VLEES, -1.32, 1.32, .04)
    V.band(p, nr_v, 18.63, 19.27, M, VLEES, -1.32, 1.32, .04)
    for s in (-1, 1):
        V.band(p, nr_v, 16.6, 19.27, M, VLEES, min(s * 1.13, s * 1.34), max(s * 1.13, s * 1.34), .042, 96, 4)
    a = np.linspace(-1.34, 1.34, 25)
    p.pipe([op(x, 19.25, .10) for x in a], .16, M, HUID, 10)
    p.pipe([op(-1.34, h, .08) for h in np.linspace(19.25, 16.6, 6)] + [op(x, 16.6, .08) for x in a[1:-1]] + [op(1.34, h, .08) for h in np.linspace(16.6, 19.25, 6)], .13, M, BUIK, 10)
    for x in np.linspace(-1.2, 1.2, 11):
        b, e = op(x, 19.2, .10), op(x * .99, 18.38, .16)
        p.cyl(b, e, .30, M, TAND, 10, .015)
    for x in np.linspace(-1.08, 1.08, 10):
        b, e = op(x, 16.62, .10), op(x * .99, 17.30, .15)
        p.cyl(b, e, .26, M, TAND, 10, .015)
    for s in (-1, 1):
        oog(p, s * .80, 20.9, .86, None, HUID)
        for k in range(3):
            V.band(p, nr_v, 13.4 + .25 * k, 15.6 - .1 * k, M, "#35627f", s * (2.42 + .17 * k) - .028, s * (2.42 + .17 * k) + .028, .035)
        V.band(p, nr_v, 12.6, 19.27, M, HUID, *sorted((s * 2.32, s * PI)), .03, 96, 6)
        # its breast fins, below the arm of the tower
        A = [np.array([.55, s * (nr(12) - .3), 12.9]), np.array([.35, s * 5.4, 12.2]), np.array([-.1, s * 7.0, 10.7]), np.array([-.5, s * 7.7, 9.4])]
        B = [np.array([-.55, s * (nr(12) - .3), 10.2]), np.array([-.55, s * 5.0, 10.3]), np.array([-.6, s * 6.6, 9.7]), np.array([-.55, s * 7.65, 9.3])]
        vin(p, A, B, (.75, .55, .36, .10), (1, 0, .25), M, HUID)
    # the fin on its back
    x = lambda r, h: np.array([-r, 0, h])
    vin(p, [x(nr(23.4) - .35, 23.6), x(4.3, 22.3), x(5.9, 20.2), x(7.0, 17.7)], [x(nr(18.2) - .35, 18.3), x(4.6, 18.4), x(5.8, 18.0), x(6.95, 17.5)], (.95, .75, .45, .10), (0, 1, 0), M, HUID, 14)
    return p


def nr_v(h):
    return V.neusvorm(h)


def eenhoorn():
    p = Part()
    TINT = ["#ff9ab8", "#ffc38a", "#ffe58c", "#a8e6a0", "#93d0ff", "#c9a8ff"]
    vel(p, 20.6, "#fffafd", .05)
    p.lathe([(1.18, 26.0), (1.30, 26.05), (1.22, 26.4), (.95, 28.6), (.62, 31.6), (.28, 34.6), (.07, 36.6), (.005, 36.75)], M, GOUD, 28)
    s = np.linspace(0, 1, 150)
    p.pipe([np.array([(1.22 - 1.10 * u) * math.cos(2 * PI * 6.5 * u), (1.22 - 1.10 * u) * math.sin(2 * PI * 6.5 * u), 26.4 + 9.6 * u]) for u in s], .11, M, "#ffe9a6", 8)
    for k in range(6):
        p.ball((1.28 * math.cos(k * PI / 3), 1.28 * math.sin(k * PI / 3), 26.1), .34, M, "#ffd9e8", 12, 7)
    for t in (-1, 1):
        # an ear, white outside and pink inside
        c = op(t * 1.18, 24.0, -.25)
        up = unit(np.array([.10, t * .55, 1.0]))
        side = unit(np.cross(up, [1.0, 0, 0]))
        front = np.cross(side, up)
        front = front if front[0] > 0 else -front
        for r, d, w, col, ln in ((1.0, .34, 0., "#fffafd", 3.4), (.62, .20, .24, "#ff9ec4", 2.7)):
            q = np.linspace(0, 2 * PI, 21)[:-1]
            loft(p, [c + up * (w * .9 + ln * u) + front * w + np.outer(np.cos(q), side) * r * math.sin(PI * min(.999, .28 + .72 * u)) ** .8 + np.outer(np.sin(q), front) * d * math.sin(PI * min(.999, .28 + .72 * u)) ** .8 for u in np.linspace(0, .985, 10)], M, col)
        # closed eyes that smile, with lashes
        a = np.linspace(-.34, .34, 13)
        arc = [op(t * .80 + x, 20.95 - .62 * math.cos(x / .34 * PI / 2), .09) for x in a]
        p.pipe(arc, .115, M, "#4a3a56", 8)
        for k in (0, 2, 4, 6) if t < 0 else (6, 8, 10, 12):
            b = arc[k]
            p.cyl(b, b + np.array([.12, t * .30, -.30]) + (b * np.array([1, 1, 0]) / max(.1, np.linalg.norm(b[:2]))) * .16, .07, M, "#4a3a56", 8, .02)
        V.plaatje(p, circle(0, 0, .52, 28), nr_v, t * 1.12, 19.35, M, rgb("#ffb3d0"), .2, .035)
    mond(p, 16.5, .55, .62, "#e0608f", .095)
    rng = np.random.default_rng(5)
    # the mane: it falls down its back in clouds of colour
    for k in range(15):
        h = 26.4 - .80 * k
        for j, da in enumerate((-.34, 0., .34)):
            r = .98 + .26 * rng.random() + (.18 if j == 1 else 0)
            p.ball(op(PI + da * (1.0 + .5 * (k < 4)) + .05 * rng.normal(), h + .3 * rng.normal() * .5, .10 + (.38 if j == 1 else .05)), r, M, TINT[(k // 2 + j) % 6], 18, 11)
    for k, (a, h, r) in enumerate(((-.30, 25.6, .62), (.02, 25.25, .74), (.36, 25.5, .60))):
        p.ball(op(a, h, .12), r, M, TINT[(k * 2 + 1) % 6], 18, 11)
    return p


def kroon():
    p = Part()
    p.lathe([(2.55, 21.55), (3.42, 21.50), (3.52, 21.62), (3.46, 21.95), (3.62, 23.95), (3.70, 24.10), (3.58, 24.22), (3.42, 24.12), (3.28, 21.95), (2.60, 21.75)], M, GOUD, 72)
    t = np.linspace(0, 2 * PI, 61)[:-1]
    p.pipe(np.column_stack([3.46 * np.cos(t), 3.46 * np.sin(t), np.full(60, 21.5)]), .42, M, WIT, 12, loop=True)
    for k in range(20):
        a = 2 * PI * (k + .5) / 20
        for dz, da in ((.26, 0), (-.05, .06)):
            p.ball((3.80 * math.cos(a + da), 3.80 * math.sin(a + da), 21.5 + dz), .10, M, DONKER, 8, 5)
    p.lathe([(3.40, 23.6), (3.36, 24.6), (3.05, 25.9), (2.35, 27.0), (1.30, 27.75), (.30, 28.0), (.01, 28.0)], M, "#b81f38", 56)
    for k in range(8):
        a = 2 * PI * k / 8
        d = np.array([math.cos(a), math.sin(a), 0])
        q = np.linspace(0, 2 * PI, 17)[:-1]
        w = np.array([-d[1], d[0], 0])
        big = 1.0 if k % 2 == 0 else .72
        loft(p, [d * (3.58 + .42 * u) + np.array([0, 0, 24.0 + 2.5 * big * u]) + np.outer(np.cos(q), w) * 1.10 * (1 - u) ** .85 + np.outer(np.sin(q), d) * .20 * (1 - .6 * u) for u in np.linspace(0, .97, 8)], M, GOUD)
        p.ball(d * 4.02 + np.array([0, 0, 24.0 + 2.6 * big]), .42 if k % 2 == 0 else .32, M, VEE[(k // 2) % 6] if k % 2 == 0 else WIT, 18, 11)
        p.ball(d * 3.55 + np.array([0, 0, 23.0]), .40, M, VEE[(k + 3) % 6], 6 if k % 2 else 18, 4 if k % 2 else 11)
        # the bows over the velvet
        if k % 2 == 0:
            p.pipe([d * r + np.array([0, 0, z]) for r, z in ((3.45, 24.2), (3.38, 25.2), (3.02, 26.3), (2.25, 27.3), (1.2, 28.05), (.3, 28.35))], .17, M, GOUD, 8)
    p.ball((0, 0, 28.8), .62, M, GOUD, 22, 13)
    st = np.array(basis_plek.ster(1.0))
    q = Part().prism(st, -.16, .16, M, GEEL)
    p.put(q, [(0, 0, 30.2)], R=np.array([[0, 0, 1.0], [1.0, 0, 0], [0, 1.0, 0]]))
    return p


def pet():
    """A cap in four colours with a visor over the window; its propeller (petmolen) goes round by itself."""
    p = Part()
    for k in range(8):
        V.band(p, nr_v, 20.9, 26.95, M, (ROOD, GEEL, BLAUW, GROEN)[k % 4], k * PI / 4 + PI / 8, (k + 1) * PI / 4 + PI / 8, .20, 96, 14)
    t = np.linspace(0, 2 * PI, 73)[:-1]
    r0 = nr(20.9) + .12
    p.pipe(np.column_stack([r0 * np.cos(t), r0 * np.sin(t), np.full(72, 20.9)]), .20, M, WIT, 10, loop=True)
    for k in range(8):
        a = k * PI / 4 + PI / 8
        p.pipe([op(a, h, .20) for h in np.linspace(20.9, 26.9, 12)], .055, M, WIT, 6)
    a = np.linspace(-1.05, 1.05, 25)
    for lift, flip in ((.10, False), (-.10, True)):
        P = [[np.array([(r0 + (2.9 * math.cos(x / 1.05 * PI / 2) ** .55) * u) * math.cos(x * (1 - .25 * u)), (r0 + (2.9 * max(1e-4, math.cos(x / 1.05 * PI / 2)) ** .55) * u) * math.sin(x * (1 - .25 * u)), 20.95 + lift - 1.0 * u ** 1.4]) for x in np.clip(a, -1.0499, 1.0499)] for u in np.linspace(0, 1, 8)]
        P = np.array(P)
        n = np.cross(P[4, 12] - P[3, 12], P[3, 13] - P[3, 12])
        p.sheet(P, M, ROOD if not flip else "#a8231c", None, True, False, False, bool((n[2] < 0) != flip))
    rand = [np.array([(r0 + 2.9 * max(1e-4, math.cos(x / 1.05 * PI / 2)) ** .55) * math.cos(x * .75), (r0 + 2.9 * max(1e-4, math.cos(x / 1.05 * PI / 2)) ** .55) * math.sin(x * .75), 19.95]) for x in np.clip(a, -1.0499, 1.0499)]
    p.pipe(rand, .11, M, WIT, 8)
    p.lathe([(.95, 26.55), (.98, 26.9), (.62, 27.25), (.24, 27.4), (.19, PET_HUB - .1), (.01, PET_HUB - .1)], M, GEEL, 28)
    return p


def petmolen():
    p = Part()
    p.lathe([(.01, -.42), (.36, -.40), (.44, -.05), (.36, .22), (.01, .34)], M, ROOD, 24)
    for s in (0, 1):
        q = Part()
        u = np.linspace(0, 1, 14)
        c = np.linspace(0, 2 * PI, 21)[:-1]
        L = []
        for x in u:
            w = .18 + 1.0 * math.sin(PI * min(1, x * .86 + .04)) ** .8
            tw = .62 - .30 * x
            L.append(np.column_stack([np.full(20, .25 + 5.3 * x), w * np.cos(c) * math.cos(tw) - .10 * np.sin(c) * math.sin(tw), w * np.cos(c) * math.sin(tw) + .10 * np.sin(c) * math.cos(tw)]))
        loft(q, L, M, GEEL if s else BLAUW)
        q.ball((5.5, 0, 0), .20, M, WIT, 12, 7)
        p.put(q, [(0, 0, 0)], yaw=s * PI)
    return p


def kat():
    p = Part()
    VACHT, STREEP = "#f59a3c", "#d9701c"
    vel(p, 19.25, VACHT, .10)
    V.band(p, nr_v, 13.0, 19.27, M, VACHT, 1.36, 2 * PI - 1.36 - .70, .03, 96, 6) if False else None
    V.band(p, nr_v, 18.62, 19.30, M, WIT, -.85, .85, .115)
    for k, (a, h0, h1) in enumerate(((0., 22.6, 25.4), (-.42, 22.9, 24.7), (.42, 22.9, 24.7))):
        V.band(p, nr_v, h0, h1, M, STREEP, a - .10, a + .10, .125, 96, 6)
    for s in (-1, 1):
        for k in range(3):
            V.band(p, nr_v, 19.7 + .95 * k, 20.15 + .95 * k, M, STREEP, *sorted((s * (1.75 - .06 * k), s * 2.65)), .125, 96, 2)
        c = op(s * .98, 23.6, -.55)
        up = unit(np.array([.12, s * .42, 1.0]))
        side = unit(np.cross(up, [1.0, 0, 0]))
        front = np.cross(side, up)
        front = front if front[0] > 0 else -front
        q = np.linspace(0, 2 * PI, 25)[:-1]
        for w, ln, d, f, col in ((1.55, 4.6, .50, 0., VACHT), (1.0, 3.3, .22, .40, "#ffb0b8")):
            loft(p, [c + up * (.35 * (f > 0) + ln * u) + front * f * (1 - .6 * u) + np.outer(np.cos(q), side) * w * (1 - u) ** .8 + np.outer(np.sin(q), front) * d * (1 - u) ** .6 for u in np.linspace(0, .97, 9)], M, col)
        oog(p, s * .72, 21.05, .92, "#63c04a", VACHT)
        for k in (-1, 0, 1):
            b = op(s * .50, 19.55 + .20 * k, .15)
            p.pipe([b, b + np.array([.9, s * 1.5, .18 * k + .05]), b + np.array([.7, s * 3.0, .46 * k - .08]), b + np.array([.2, s * 4.2, .78 * k - .32])], .05, M, WIT, 6)
        t = np.linspace(0, 1, 11)
        p.pipe([op(s * .52 * u, 19.28 - .42 * math.sin(PI * u), .14) for u in t], .075, M, DONKER, 8)
    p.ball(op(0, 19.72, .10), .40, M, "#ff7f9c", 18, 10)
    # its tail comes round from behind
    s = np.linspace(0, 1, 40)
    pad = [np.array([-(nr(11.5) - .3 + 3.4 * math.sin(min(1, u * 1.6) * PI / 2) - 1.0 * max(0, u - .7) * 3.3), 1.3 * math.sin(u * 5.0), 11.2 - 1.0 * math.sin(u * PI) * (u < .5) + 9.0 * u ** 1.35]) for u in s]
    for k in range(5):
        i0, i1 = k * 8, min(39, (k + 1) * 8)
        p.pipe(pad[i0:i1 + 1], .52, M, VACHT if k % 2 == 0 else STREEP, 14)
    p.ball(pad[-1], .56, M, WIT, 16, 10)
    mond(p, 16.4, .5, .0, DONKER, .001) if False else None
    return p


def kerst():
    p = Part()
    r0 = nr(21.3)
    d, b = np.array([.80, .60, 0.]), np.array([-.60, .80, 0.])
    line = [(0, 21.3, r0 + .22), (0, 22.8, 2.98), (0, 24.4, 2.62), (.05, 26.0, 2.18), (.30, 27.6, 1.76), (.95, 29.0, 1.42), (2.0, 29.9, 1.14), (3.2, 29.9, .92), (4.2, 29.0, .72), (4.75, 27.6, .55), (4.95, 26.3, .42)]
    k = np.linspace(0, 1, len(line))
    u = np.linspace(0, 1, 44)
    from numpy.polynomial import polynomial  # noqa: F401
    L = np.array(line, float)

    def zacht(c):
        y = np.interp(u, k, c)
        for _ in range(3):
            y = np.r_[y[0], (y[:-2] + 2 * y[1:-1] + y[2:]) / 4, y[-1]]
        return y
    s, z, r = zacht(L[:, 0]), zacht(L[:, 1]), zacht(L[:, 2])
    C = np.outer(s, d) + np.outer(z, [0, 0, 1.0])
    T = unit(np.gradient(C, axis=0))
    q = np.linspace(0, 2 * PI, 49)[:-1]
    loops = []
    for i in range(len(u)):
        n = np.cross(T[i], b)
        kreuk = 1 + .035 * np.sin(q * 5 + 9 * u[i]) * math.sin(PI * u[i])
        loops.append(C[i] + np.outer(np.cos(q) * kreuk, b) * r[i] + np.outer(np.sin(q) * kreuk, n) * r[i])
    loft(p, loops, M, "#cf2230", (False, True))
    rng = np.random.default_rng(3)
    for j in range(34):
        a = 2 * PI * j / 34
        p.ball(((r0 + .38) * math.cos(a), (r0 + .38) * math.sin(a), 21.25 + .10 * rng.normal()), .60 + .07 * rng.random(), M, WIT, 14, 9)
    e = C[-1]
    p.ball(e + np.array([0, 0, -.55]), 1.02, M, WIT, 24, 14)
    for j in range(26):
        v = unit(rng.normal(size=3))
        p.ball(e + np.array([0, 0, -.55]) + v * .80, .40, M, WIT, 10, 6)
    return p


def pegs():
    """Where the little hats lie: angle round the stand, left and right of him and behind."""
    return [(PI + s * (.92 + .62 * k)) % (2 * PI) for k in range(3) for s in (-1, 1)]


def tafel():
    p = Part()
    p.lathe([(2.30, 0), (2.32, .02), (2.30, .045), (2.18, .06), (.90, .06)], M, BLAUW, 64)
    p.lathe([(2.10, .061), (2.10, .070), (1.98, .072), (1.96, .061)], M, GEEL, 64)
    p.lathe([(.92, .06), (.92, .18), (.80, .24), (.74, .68), (.86, .78), (.86, .86), (.80, .88), (.01, .88)], M, WIT, 48)
    for k in range(12):
        V.band(p, .775, .28, .66, M, VEE[k % 6], k * PI / 6, (k + 1) * PI / 6 - .10, .02, 60)
    for k in range(16):
        a = 2 * PI * k / 16
        p.ball((.88 * math.cos(a), .88 * math.sin(a), .82), .045, "bordlicht", "#fff0c0", 8, 5)
    for k, a in enumerate(pegs()):
        c = np.array([1.62 * math.cos(a), 1.62 * math.sin(a), 0])
        p.lathe([(.16, .06), (.17, .10), (.055, .16), (.05, .90), (.20, .94), (.21, .98), (.05, 1.0)], M, VEE[k], 20, c)
        p.lathe([(.05, 1.0)] + [(nr(h) * PEG, 1.0 + (h - 20.0) * PEG) for h in np.linspace(20.0, 26.9, 10)] + [(.001, 1.0 + 7.0 * PEG)], M, WIT, 24, c)
    # the button, at the height of his hand
    p.box(-1.62, -1.02, -.34, .34, .06, .74, M, BLAUW, .05)
    q = Part().lathe([(.27, 0), (.27, .04), (.22, .06)], M, GEEL, 32).lathe([(.21, .05), (.21, .11), (.16, .15), (.001, .16)], M, ROOD, 32)
    t = .55
    p.put(q, [(-1.32, 0, .755)], R=np.array([[math.cos(t), 0, -math.sin(t)], [0, 1, 0], [math.sin(t), 0, math.cos(t)]]))
    q = Part().box(-.30, .30, -.34, .34, -.06, 0, M, WIT, .02)
    p.put(q, [(-1.32, 0, .76)], R=np.array([[math.cos(t), 0, -math.sin(t)], [0, 1, 0], [math.sin(t), 0, math.cos(t)]]))
    # what he sees when he comes along the avenue: a high-hat on a pole, with a ribbon of lamps
    for s in (-1, 1):
        p.pipe([(1.45, s * 1.45, .06), (1.45, s * 1.45, 5.0)], .07, M, ROOD, 10)
    boog = [(1.45, 1.45 * math.cos(x), 5.0 + .85 * math.sin(x)) for x in np.linspace(0, PI, 19)]
    p.pipe(boog, .10, M, ROOD, 10)
    for x in np.linspace(.08, PI - .08, 11):
        p.ball((1.33, 1.45 * math.cos(x), 5.0 + .85 * math.sin(x)), .085, "bordlicht", "#ffe39a", 10, 6)
    h = Part().lathe([(.001, 0), (.86, 0), (.90, .05), (.86, .09), (.50, .10), (.47, .50), (.54, .98), (.50, 1.02), (.001, 1.0)], M, "#2a3140", 40)
    h.lathe([(.505, .10), (.512, .13), (.500, .30), (.49, .30)], M, ROOD, 40)
    p.put(h, [(1.45, 0, 5.90)], R=np.array([[1.0, 0, 0], [0, math.cos(.16), -math.sin(.16)], [0, math.sin(.16), math.cos(.16)]]))
    return p


def bouw():
    return dict(MutsHaai=haai, MutsEenhoorn=eenhoorn, MutsKroon=kroon, MutsPet=pet, MutsPetMolen=petmolen, MutsKat=kat, MutsKerst=kerst, MutsTafel=tafel)


loose("MutsHaai", "MutsEenhoorn", "MutsPet", "MutsKat", "MutsKerst", "MutsTafel")


def foto(obs, out, put):
    ex = export(dict(RaketNeus=V.neus), False)
    obs.update(ex)
    names = ["MutsHaai", "MutsEenhoorn", "MutsKroon", "MutsPet", "MutsKat", "MutsKerst"]
    seen = [n for n in names if n in obs]
    for k, n in enumerate(names):
        y = -60 + 24 * k
        if n not in obs:
            continue
        put("RaketNeus", 0, y, 0)
        put(n, 0, y, 0)
        if n == "MutsPet" and "MutsPetMolen" in obs:
            put("MutsPetMolen", 0, y, PET_HUB, .7)
    if "MutsTafel" in obs:
        put("MutsTafel", 200, 0, 0)
        o = put("RaketNeus", 200, 0, .88, PI)
        o.scale = (MINI,) * 3
        o = put("MutsHaai", 200, 0, .88, PI) if "MutsHaai" in obs else None
        if o:
            o.scale = (MINI,) * 3
        for k, n in enumerate(names):
            if n in obs:
                a = pegs()[k]
                o = put(n, 200 + 1.62 * math.cos(a), 1.62 * math.sin(a), 1.0 - 20.0 * PEG, PI)
                o.scale = (PEG,) * 3
    stage(0)
    for k, n in enumerate(names):
        if n in obs:
            y = -60 + 24 * k
            beeld(out / ("m%d.png" % (k + 1)), (30, y - 17, 15), (0, y, 21.5), 32, (900, 1000), 32)
            if n in ("MutsHaai", "MutsEenhoorn", "MutsKat"):
                beeld(out / ("m%db.png" % (k + 1)), (-26, y - 22, 17), (0, y, 20), 32, (900, 1000), 32)
    if "MutsTafel" in obs:
        beeld(out / "t1.png", (195.4, -2.0, 2.0), (200, 0, 2.5), 22, (1000, 1000), 40)
        beeld(out / "t2.png", (191, 5, 2.4), (200, 0, 3.0), 26, (1000, 1000), 40)


if __name__ == "__main__":
    go(bouw(), foto)
