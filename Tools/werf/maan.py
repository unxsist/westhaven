"""The moon: a whole ball of dust and craters (the piece where he can walk lies where ruimteplan.ground has it), the crater of cheese with its mouse holes, the lander
"Adelaar", the flag that he plants, the moon mice with their little helmets, and the print of a boot. Metres; the ball from the middle of the walking ground."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *
import ruimteplan as M
from vlucht import opvlak, poot, ster, plaatje, letters
ROOD, BLAUW, ZEE, ZON = "#e4452b", "#17386b", "#3f7fb8", "#f3b61f"
R = M.ROUND
KAAS = np.array([-52., 38.])


def ruis(P, f, seed):
    """Soft noise from a few waves in random directions; P (n,3)."""
    g = np.random.default_rng(seed)
    s = np.zeros(len(P))
    for k in range(9):
        d = unit(g.normal(size=3))
        s += np.sin(P @ d * f * (.6 + 1.1 * g.random()) + g.random() * 6.3)
    return s / 4.2


# craters all over the ball besides those of the plan: direction, radius as an angle, depth in metres
_g = np.random.default_rng(31)
VER = []
while len(VER) < 150:
    d = unit(_g.normal(size=3))
    a = min(.30, .035 / (_g.random() + .06) ** .62)
    if d[2] > .62 + a or any(np.arccos(np.clip(d @ q[0], -1, 1)) < (a + q[1]) * .85 for q in VER):
        continue
    VER.append((d, a, 420 * a * .20))


def bolhoogte(D):
    """Height above the ball in a direction, for the parts where nobody walks."""
    h = 2.2 * ruis(D * 420, 1 / 60., 5) + .8 * ruis(D * 420, 1 / 17., 6)
    for d, a, z in VER:
        q = np.arccos(np.clip(D @ d, -1, 1)) / a
        m = q < 1.9
        h[m] += np.where(q[m] < 1, -z * np.maximum(0, 1 - q[m] ** 2) ** 1.35, 0) + z * .30 * np.exp(-((q[m] - 1.06) / .20) ** 2)
    return h


def kleur(P, D):
    """The dust: seas a little darker, bowls darker, rims and rays lighter. P points from the middle of the walking ground."""
    c = .50 + .075 * ruis(D * 420, 1 / 95., 11) - .10 * np.clip(ruis(D * 420, 1 / 150., 12) - .15, 0, 1) + .03 * ruis(D * 420, 1 / 14., 13)
    top = D[:, 2] > .66
    x, y = P[:, 0], P[:, 1]
    for a, b, r, d in M.CRATERS:
        q = np.hypot(x - a, y - b) / r
        w = np.arctan2(y - b, x - a)
        k = (q < 3.6) & top
        big = min(1., r / 20.)
        c = c + k * (-.075 * big * np.exp(-(q / .62) ** 4) + .10 * big * np.exp(-((q - 1.02) / .17) ** 2) + .07 * big * np.clip(np.sin(w * 7 + a) * np.sin(w * 11 + b), 0, 1) * np.exp(-np.maximum(q - 1, 0) / .9) * (q > 1))
    for d, a, z in VER:
        q = np.arccos(np.clip(D @ d, -1, 1)) / a
        k = q < 3.2
        big = min(1., a / .09)
        e = unit(np.cross(d, (.3, .5, .8)))
        w = np.arctan2(D @ np.cross(d, e), D @ e)
        c = c + k * (-.075 * big * np.exp(-(q / .62) ** 4) + .10 * big * np.exp(-((q - 1.02) / .17) ** 2) + .07 * big * np.clip(np.sin(w * 7 + z) * np.sin(w * 11), 0, 1) * np.exp(-np.maximum(q - 1, 0) / .9) * (q > 1))
    c = np.clip(c, .24, .82)
    return np.column_stack([c * 1.0, c * .985, c * .955, np.ones(len(c))]).astype(F)


def bol():
    p = Part()
    n = 512
    # rings: close together where he walks, wider further on
    r = [0.001]
    while r[-1] < 318.:
        r.append(r[-1] + max(.55, min(r[-1] * .0125, 1.25) if r[-1] < 200 else 1.25 + (r[-1] - 200) * .02))
    t = np.arcsin(np.array(r) / R)
    t = np.r_[t, np.linspace(t[-1], PI - 1e-4, 190)[1:]]
    a = np.linspace(0, 2 * PI, n + 1)
    m = len(t)
    D = np.stack([np.sin(t)[:, None] * np.cos(a), np.sin(t)[:, None] * np.sin(a), np.broadcast_to(np.cos(t)[:, None], (m, n + 1))], 2).reshape(-1, 3)
    tt = np.repeat(t, n + 1)
    low = np.array([0, 0, -R]) + D * (R + bolhoogte(D))[:, None]
    hi = D * R - [0, 0, R]
    g = M.ground_(hi[:, 0], hi[:, 1])
    hi = np.column_stack([hi[:, 0], hi[:, 1], g])
    w = np.clip((tt - math.asin(236 / R)) / (math.asin(310 / R) - math.asin(236 / R)), 0, 1)
    w = (w * w * (3 - 2 * w))[:, None]
    P = hi * (1 - w) + low * w
    P[tt < 1e-4] = [0, 0, float(M.ground_(np.zeros(1), np.zeros(1))[0])]
    q = np.hypot(P[:, 0] - KAAS[0], P[:, 1] - KAAS[1])
    P[:, 2] -= np.where(P[:, 2] > -200, 1.9 * np.clip((23.3 - q) / 1.8, 0, 1), 0)      # room for the cheese and its holes
    i, j = np.meshgrid(np.arange(m - 1), np.arange(n), indexing="ij")
    i, j = i.ravel(), j.ravel()
    Q = np.stack([i * (n + 1) + j, (i + 1) * (n + 1) + j, (i + 1) * (n + 1) + j + 1, i * (n + 1) + j + 1], 1)
    T = np.concatenate([Q[:, [0, 1, 2]], Q[:, [0, 2, 3]]])
    G = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]])
    ok = np.linalg.norm(G, axis=1) > 1e-7
    T, G = T[ok], G[ok]
    c0 = np.array([0, 0, -R])
    if np.einsum("ij,ij->i", G, P[T].mean(1) - c0).mean() < 0:
        T, G = T[:, ::-1], -G
    N = np.zeros_like(P)
    for k in range(3):
        np.add.at(N, T[:, k], G)
    N = N.reshape(m, n + 1, 3)
    N[:, 0] += N[:, n]
    N[:, n] = N[:, 0]
    N[0] = N[0].sum(0)
    N = unit(N.reshape(-1, 3))
    # coordinates for the dust: as on a map where he walks, along the ball elsewhere
    c = P[T].mean(1) - c0
    ax = np.abs(c).argmax(1)
    ax[(c[:, 2] > .66 * np.linalg.norm(c, axis=1))] = 2
    U = np.where(ax[:, None, None] == 2, P[T][:, :, [0, 1]], np.where(ax[:, None, None] == 0, P[T][:, :, [1, 2]], P[T][:, :, [0, 2]])) / 3.2
    C = kleur(P, D)
    p.add("maan", P, T, N[T], U, C[T].mean(1))
    # stones: small ones where he walks (none higher than his ankle), great ones beyond the edge
    g = np.random.default_rng(8)
    def steen(r_, seed):
        s = Part()
        h = np.random.default_rng(seed)
        nn, mm = (9, 5) if r_ < .4 else (18, 9)
        aa, tt_ = np.linspace(0, 2 * PI, nn + 1), np.linspace(-PI / 2, PI / 2, mm + 1)
        V = np.stack([np.cos(tt_)[:, None] * np.cos(aa), np.cos(tt_)[:, None] * np.sin(aa), np.broadcast_to(np.sin(tt_)[:, None], (mm + 1, nn + 1))], 2)
        W_ = V.reshape(-1, 3)
        for k in range(7):
            dd = unit(h.normal(size=3))
            x = W_ @ dd
            W_ = W_ - np.maximum(0, x - (.55 + .3 * h.random()))[:, None] * dd * .85
        s.sheet(W_.reshape(V.shape) * [1, .8 + .3 * h.random(), .62] * r_, "maan", rgb("#8d8983") * [1, 1, 1, 1], V[..., :2] * r_ / 3.2 * 2, True, flip=True)
        return s
    vorm_ = [steen(.10, k) for k in range(5)] + [steen(2.0, 20 + k) for k in range(5)]
    plek = [[] for _ in vorm_]
    while sum(map(len, plek[:5])) < 1500:
        x, y = g.normal(0, 75, 2)
        if math.hypot(x, y) > 190 or math.hypot(x - KAAS[0], y - KAAS[1]) < 25:
            continue
        plek[g.integers(5)].append((x, y, 1. + .9 * g.random() ** 3, g.random() * 6.3))
    while sum(map(len, plek[5:])) < 70:
        w_, q_ = g.random() * 2 * PI, 196 + 50 * g.random()
        plek[5 + g.integers(5)].append((q_ * math.cos(w_), q_ * math.sin(w_), .35 + 1.3 * g.random() ** 2, g.random() * 6.3))
    for s, l in zip(vorm_, plek):
        for x, y, k, w_ in l:
            p.put(s, [(x, y, float(M.ground_(np.array([x]), np.array([y]))[0]) + .012 * k)], w_, k)
    return p


def kaas():
    p = Part()
    # a square grid cut round, dense enough for round holes; the rim runs out under the dust with a frayed edge
    s = .25
    k = int(26 / s)
    x = np.arange(-k, k + 1) * s
    X, Y = np.meshgrid(x, x, indexing="ij")
    P = np.stack([X.ravel(), Y.ravel()], 1)
    H = np.array(M.HOLES, float) - KAAS
    # snap the points near the edge of a hole onto its circle
    r_ = .96
    for h in H:
        d = P - h
        l = np.hypot(d[:, 0], d[:, 1])
        m = np.abs(l - r_) < s * .56
        P[m] = h + d[m] / l[m][:, None] * r_
    q = np.hypot(P[:, 0], P[:, 1])
    w = np.arctan2(P[:, 1], P[:, 0])
    rand = 24.1 + .5 * np.sin(w * 9 + 1) + .35 * np.sin(w * 23) + .2 * np.sin(w * 41 + 2)
    z = M.ground_(P[:, 0] + KAAS[0], P[:, 1] + KAAS[1]) + .015 - .5 * np.clip((q - rand + .55) / .9, 0, 1) ** 2
    g = np.random.default_rng(4)
    # smaller bubbles: shallow dishes in the cheese
    bel = []
    while len(bel) < 170:
        b = g.uniform(-23, 23, 2)
        r_ = .16 + .34 * g.random() ** 2
        if np.hypot(*b) > 23 or np.min(np.hypot(*(H - b).T)) < 1.5 + r_ or any(math.hypot(b[0] - c[0], b[1] - c[1]) < r_ + c[2] + .06 for c in bel):
            continue
        bel.append((*b, r_))
    dish = np.zeros(len(P))
    for bx, by, r_ in bel:
        o = np.hypot(P[:, 0] - bx, P[:, 1] - by) / r_
        dish = np.maximum(dish, np.where(o < 1, r_ * .42 * np.sqrt(np.maximum(0, 1 - o * o)), 0))
    z = z - np.minimum(dish, .14)
    V = np.column_stack([P + KAAS, z])
    n = 2 * k + 1
    i, j = np.meshgrid(np.arange(n - 1), np.arange(n - 1), indexing="ij")
    i, j = i.ravel(), j.ravel()
    Q = np.stack([i * n + j, (i + 1) * n + j, (i + 1) * n + j + 1, i * n + j + 1], 1)
    T = np.concatenate([Q[:, [0, 1, 2]], Q[:, [0, 2, 3]]])
    T = T[(q[T] < 25.2).all(1)]
    mid = P[T].mean(1)
    T = T[np.min(np.hypot(mid[:, None, 0] - H[None, :, 0], mid[:, None, 1] - H[None, :, 1]), 1) > r_ - 1e-3]
    a_ = P[T]
    T = T[np.abs((a_[:, 1, 0] - a_[:, 0, 0]) * (a_[:, 2, 1] - a_[:, 0, 1]) - (a_[:, 2, 0] - a_[:, 0, 0]) * (a_[:, 1, 1] - a_[:, 0, 1])) > 1e-6]
    G = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]])
    T = np.where(G[:, 2:3] < 0, T[:, ::-1], T)
    G = np.where(G[:, 2:3] < 0, -G, G)
    N = np.zeros_like(V)
    for c in range(3):
        np.add.at(N, T[:, c], G)
    N = unit(N)
    c = V[T].mean(1)
    bb = dish[T].mean(1)
    base = np.array(rgb("#f6c338"))[:3]
    f = 1 + .06 * ruis(np.column_stack([c[:, :2], c[:, 0] * 0]), .5, 3) + .04 * ruis(np.column_stack([c[:, :2], c[:, 0] * 0]), 2.2, 9)
    col = np.clip(base * f[:, None], 0, 1)
    col = col * (1 - .22 * np.clip(bb / .14, 0, 1))[:, None] * np.where(bb[:, None] > .01, [1, .93, .8], 1)
    q_ = np.hypot(c[:, 0] - KAAS[0], c[:, 1] - KAAS[1])
    stof = np.clip((q_ - 20.5 + 1.2 * ruis(np.column_stack([c[:, :2], c[:, 0] * 0]), .9, 17)) / 2.6, 0, 1)[:, None]      # dust blown over the edge
    col = col * (1 - stof) + np.array([.52, .51, .49]) * stof
    p.add("maan", V, T, N[T], V[T][:, :, :2] / 3.2, np.column_stack([col, np.ones(len(col))]))
    # the holes themselves: round walls of cheese that go down into the dark, with a bend, so nobody sees a bottom
    for n_, h in enumerate(H):
        a = np.linspace(0, 2 * PI, 49)
        rr, dz = np.array([.962, .93, .86, .80, .78, .80, .70, .001]), np.array([0, -.06, -.22, -.5, -.85, -1.2, -1.55, -1.6])
        x_, y_ = h[0] + KAAS[0] + .962 * np.cos(a), h[1] + KAAS[1] + .962 * np.sin(a)
        rand_ = M.ground_(x_, y_) + .015
        w_ = n_ * 1.3
        P_ = np.stack([np.stack([h[0] + KAAS[0] + r1 * np.cos(a) + .22 * (-z1 / 1.6) ** 2 * math.cos(w_), h[1] + KAAS[1] + r1 * np.sin(a) + .22 * (-z1 / 1.6) ** 2 * math.sin(w_), rand_ * (1 - min(1, -z1 * 3)) + rand_.mean() * min(1, -z1 * 3) + z1], 1) for r1, z1 in zip(rr, dz)])
        c_ = np.zeros((7, 48, 4), F)
        for k_ in range(7):
            c_[k_] = np.append(np.array(rgb("#f0b830"))[:3] * [1., .86, .60, .36, .20, .10, .05][k_], 1)
        g_ = np.cross(P_[2, 0] - P_[1, 0], P_[1, 1] - P_[1, 0])
        p.sheet(P_, "maan", c_, None, True, flip=bool(g_ @ np.array([math.cos(0), 0, 0]) > 0))
    # loose pieces and a wedge with a bite out of it, as large as a table: it lies where the bites are taken from
    for x, y, r_, w_ in ((-47.6, 42.2, .16, .4), (-55.5, 35., .13, 2.), (-49., 29.8, .19, 4.), (-60.5, 46., .15, 1.), (-43., 46., .14, 3.), (-63, 27., .18, 5.)):
        z0 = float(M.ground_(np.array([x]), np.array([y]))[0])
        s_ = Part()
        s_.prism([(-r_, -r_ * .7), (r_, 0), (-r_, r_ * .7)], 0, r_ * .9, "maan", "#f8cb4a")
        p.put(s_, [(x, y, z0)], w_)
    return p


def adelaar():
    """The lander: gold legs, a body in foil, a white cabin with a round face of windows, a ladder, a ramp of light. Origin on the ground."""
    p = Part()
    for k in range(4):
        a = PI / 4 + k * PI / 2
        c, s = math.cos(a), math.sin(a)
        voet = np.array([3.0 * c, 3.0 * s, .06])
        for w_ in (-.34, .34):
            p.cyl((2.0 * math.cos(a + w_), 2.0 * math.sin(a + w_), 1.35), voet + [0, 0, .5], .045, "goud", "#ffffff", 10)
        p.cyl((1.9 * c, 1.9 * s, 2.55), voet + [0, 0, .3], .085, "goud", "#ffffff", 14)
        p.cyl(voet + [0, 0, .30], voet + [0, 0, .1], .05, "staal", "#c8ccd0", 10)
        p.lathe([(.001, .0), (.34, .02), (.46, .10), (.47, .13), (.34, .06), (.001, .05)], "goud", "#ffffff", 24, (voet[0], voet[1], -.02))
    acht = lambda r: np.array([(r * math.cos(PI / 8 + k * PI / 4), r * math.sin(PI / 8 + k * PI / 4)) for k in range(8)])
    p.prism(acht(2.15), 1.20, 2.55, "goud", "#ffffff")
    p.prism(acht(2.22), 2.50, 2.66, "laknieuw", "#e9ece9")
    p.prism(acht(2.22), 1.12, 1.24, "laknieuw", "#e9ece9")
    p.lathe([(.55, .45), (.40, .85), (.30, 1.15)], "staal", "#53585d", 28)
    p.lathe([(.27, 1.15), (.37, .85), (.51, .46)], "staal", "#2b2f33", 28)
    for k in range(8):                                                       # quilted foil: bands and boxes
        a = k * PI / 4
        p.cyl((2.18 * math.cos(a + PI / 8), 2.18 * math.sin(a + PI / 8), 1.2), (2.18 * math.cos(a + PI / 8), 2.18 * math.sin(a + PI / 8), 2.55), .04, "laknieuw", "#e9ece9", 8)
    # the cabin
    t = np.linspace(-PI / 2, PI / 2, 21)
    p.put(Part().lathe(np.column_stack([np.maximum(.002, 1.75 * np.cos(t) ** .7), 1.35 * np.sin(t)]), "laknieuw", "#f1f3f1", 40, hard=80), [(0, 0, 3.95)])
    r_ = lambda z: 1.75 * np.maximum(.02, np.cos(np.arcsin(np.clip((np.asarray(z, float) - 3.95) / 1.35, -1, 1)))) ** .7
    ring = np.linspace(0, 2 * PI, 41)[:-1]
    p.pipe(np.column_stack([1.77 * np.cos(ring), 1.77 * np.sin(ring), ring * 0 + 3.95]), .06, "laknieuw", ROOD, 10, loop=True)
    # its face looks at where he comes from (the west)
    for s in (-1, 1):
        plaatje(p, circle(s * .55, 4.32, .30, 26), r_, PI, 0., "darkglass", rgb("#20405e"), .1, .012)
        plaatje(p, circle(s * .55, 4.32, .37, 26), r_, PI, 0., "laknieuw", rgb(ZON), .1, .004)
        for q in (-1, 1):                                                   # small jets on the corners
            p.cyl((q * 1.45, s * 1.45, 4.1), (q * 1.62, s * 1.62, 4.1), .05, "staal", "#7d8489", 8)
            for dz in (-1, 1):
                p.lathe([(.05, 0), (.10, .17)] if dz > 0 else [(.10, -.17), (.05, 0)], "staal", "#53585d", 12, (q * 1.62, s * 1.62, 4.1 + dz * .05))
    plaatje(p, rrect(-.42, .42, 2.95, 3.95, .14), r_, PI, 0., "laknieuw", rgb(BLAUW), .1, .010)
    plaatje(p, rrect(-.34, .34, 3.02, 3.88, .12), r_, PI, 0., "glowpaint", rgb("#ffe2a8", .8), .1, .016)
    # porch and ladder towards the west
    p.box(-2.75, -1.7, -.48, .48, 2.60, 2.68, "laknieuw", "#c9d1d4", .02)
    for s in (-1, 1):
        p.pipe([(-1.75, s * .48, 3.55), (-2.72, s * .48, 3.45), (-2.72, s * .48, 2.68)], .03, "laknieuw", SAFETY, 8)
        p.cyl((-2.72, s * .30, 2.66), (-3.12, s * .30, .15), .035, "laknieuw", SAFETY, 8)
    for k in range(8):
        z = .42 + k * .29
        x = -3.12 + .40 * (z - .15) / 2.51
        p.cyl((x, -.30, z), (x, .30, z), .024, "laknieuw", SAFETY, 8)
    # on top: a dish, a lamp, the name on the body
    p.cyl((.3, .5, 5.2), (.45, .75, 5.75), .035, "staal", "#c3c9cc", 8)
    tt = np.linspace(0, 1, 7)
    q = Part().lathe(np.column_stack([np.maximum(.004, .55 * tt), .20 * tt * tt])[::-1], "goud", "#ffffff", 28, hard=80)
    q.lathe(np.column_stack([np.maximum(.004, .55 * tt), .20 * tt * tt - .02]), "laknieuw", "#e9ece9", 28, hard=80)
    p.put(q, [(.45, .75, 5.75)], R=rotx(-.6))
    p.cyl((-.3, 0, 5.25), (-.3, 0, 5.6), .04, "staal", "#7d8489", 8)
    p.ball((-.3, 0, 5.68), .11, "knipper", "#ff4a2e", 14, 7)
    for (nx, ny) in ((0, -1), (0, 1)):
        right = (-ny, 0, 0) if False else ((1, 0, 0) if ny > 0 else (-1, 0, 0))
        write_on(p, "ADELAAR", (0, ny * 1.995, 1.88), right, (0, 0, 1), .40, .012, "laknieuw", BLAUW, FONT)
    for o in poot(0, 0, .30):
        plaatje(p, o + np.array([0, 3.85]), r_, 0., 0., "laknieuw", rgb(ROOD), .1, .01)
    return p


def vlag():
    """The flag that he plants: stiff with a rod along its top, as a flag must be where no wind blows. Origin at the foot; it flies along +x."""
    p = Part()
    p.cyl((0, 0, -.35), (0, 0, 2.55), .028, "laknieuw", "#e9ece9", 12)
    p.ball((0, 0, 2.58), .06, "goud", "#ffffff", 14, 7)
    p.cyl((0, 0, 2.48), (1.42, 0, 2.48), .014, "laknieuw", "#e9ece9", 8)
    u, v = np.linspace(0, 1, 25), np.linspace(0, 1, 13)
    y = lambda a, b: (.05 * np.sin(a * 17) * (.3 + b) + .03 * np.sin(a * 9 + 2 * b)) * np.minimum(1, a * 6)
    P = np.stack([np.broadcast_to(1.38 * u[:, None] + .02, (25, 13)), y(u[:, None], v[None]), np.broadcast_to(2.46 - .90 * v[None], (25, 13)) + .012 * np.sin(u[:, None] * 13) * v[None]], 2)
    col = np.zeros((24, 12, 4), F)
    for j in range(12):
        col[:, j] = rgb((ZEE, "#fbf7ea", ZEE)[j // 4])
    p.sheet(P, "fabric", col, None, True, two=True)
    f = lambda o, c, lift: [q_vlak(p, o, s, y, c, lift) for s in (-1, 1)]
    f(circle(0, 0, .27, 30), ZON, .006)
    for o in poot(0, -.015, .20):
        f(o, "#5f3a1c", .012)
    return p


def q_vlak(p, o, s, y, c, lift):
    """An outline on the cloth, on both sides; it follows the folds."""
    o = np.asarray(o, float)
    m = o.mean(0)
    rij = np.array([m + (o - m) * k for k in (1e-3, .34, .67, 1.)])
    a, b = (rij[..., 0] + .71) / 1.38, .5 - rij[..., 1] / .90
    P = np.stack([1.38 * a + .02, y(a, b) + s * lift, 2.46 - .90 * b + .012 * np.sin(a * 13) * b], 2)
    P = np.concatenate([P, P[:, :1]], 1)
    g = np.cross(P[2, 0] - P[1, 0], P[1, 1] - P[1, 0])
    p.sheet(P, "fabric", c, None, True, flip=bool(g[1] * s < 0))


def muis():
    """A moon mouse: round and grey-white, pink ears inside a glass helmet, a red scarf. .55 m high; it looks along +x; origin at its feet."""
    p = Part()
    V, B = "#e9e2da", "#f6b9c0"
    p.put(Part().ball((0, 0, 0), .19, "fabric", V, 20, 10), [(0, 0, .19)], scale=1.)
    p.ball((.07, 0, .17), .145, "fabric", "#fbf7f0", 16, 8)
    p.ball((.03, 0, .43), .135, "fabric", V, 20, 10)
    p.ball((.14, 0, .40), .065, "fabric", "#fbf7f0", 14, 7)
    p.ball((.20, 0, .415), .024, "gloss", "#e87a8a", 10, 5)
    for s in (-1, 1):
        p.ball((.125, s * .055, .47), .024, "gloss", "#15110f", 10, 5)
        p.ball((.143, s * .050, .478), .008, "gloss", "#ffffff", 6, 3)
        p.put(Part().lathe([(.001, .0), (.075, .012), (.085, .03), (.078, .045), (.001, .035)], "fabric", V, 18), [(.01, s * .115, .545)], R=roty(PI / 2) @ rotz(0))
        p.put(Part().lathe([(.001, .046), (.062, .046)][::-1], "fabric", B, 16), [(.012, s * .115, .545)], R=roty(PI / 2))
        p.ball((.10, s * .13, .24), .045, "fabric", V, 10, 5)
        p.ball((.09, s * .09, .03), .05, "fabric", B, 12, 6)
    t = np.linspace(0, 2 * PI, 25)[:-1]
    p.pipe(np.column_stack([.02 + .115 * np.cos(t), .115 * np.sin(t), t * 0 + .315]), .032, "fabric", ROOD, 8, loop=True)
    p.pipe([(-.16, 0, .10), (-.30, .05, .08), (-.40, -.03, .16), (-.46, .02, .28)], .016, "fabric", B, 8)
    t = np.linspace(-1.15, PI / 2, 15)
    p.put(Part().lathe(np.column_stack([np.maximum(.002, .235 * np.cos(t)), .235 * np.sin(t)]), "glass", "#dff0fa", 30, hard=80), [(.04, 0, .485)])
    a = np.linspace(0, 2 * PI, 33)[:-1]
    r_ = .235 * math.cos(-1.15)
    p.pipe(np.column_stack([.04 + r_ * np.cos(a), r_ * np.sin(a), a * 0 + .485 + .235 * math.sin(-1.15)]), .018, "goud", "#ffffff", 8, loop=True)
    return p


def stap():
    """The print of a boot in the dust: a pressed sole with ribs, .3 m long, along +x. It lies a finger above the ground."""
    p = Part()
    o = np.array([(-.15, -.035), (-.13, -.052), (-.05, -.045), (.05, -.062), (.12, -.055), (.155, -.02), (.155, .015), (.12, .048), (.05, .055), (-.05, .042), (-.13, .050), (-.15, .035)])
    flatten(p, o * 1.12, .006, "maan", "#6f6c67")
    flatten(p, o, .009, "maan", "#565450")
    for x in np.arange(-.12, .14, .037):
        b = .040 if abs(x + .03) > .03 else .032
        strook(p, x - .008, x + .008, -b, b, .012, "maan", "#8a8781")
    return p


def hap():
    """A bite out of the cheese: a shallow dish with the scallops of his teeth, .5 m wide; it lies on the ground."""
    p = Part()
    o = []
    for k in range(7):
        a = k * 2 * PI / 7
        for t in np.linspace(-.42, .42, 6):
            o.append((.19 * math.cos(a) + .10 * math.cos(a + t * 3.2), .19 * math.sin(a) + .10 * math.sin(a + t * 3.2)))
    o = np.array(o)
    flatten(p, o * 1.10, .008, "maan", "#ffdc6a")
    flatten(p, o, .012, "maan", "#d99a22")
    flatten(p, o * .72, .016, "maan", "#b97c16")
    return p


def helm():
    """The glass helmet of his dog: a bowl with a ring at the neck, a little lamp and an aerial. Origin in the middle of its head, its nose along +x."""
    p = Part()
    t = np.linspace(-1.02, PI / 2, 17)
    r = .245
    p.put(Part().lathe(np.column_stack([np.maximum(.002, r * np.cos(t)), r * np.sin(t)]), "glass", "#dff0fa", 36, hard=80), [(0, 0, 0)])
    a = np.linspace(0, 2 * PI, 41)[:-1]
    q, z = r * math.cos(-1.02), r * math.sin(-1.02)
    p.pipe(np.column_stack([q * np.cos(a), q * np.sin(a), a * 0 + z]), .022, "goud", "#ffffff", 10, loop=True)
    p.pipe(np.column_stack([(q - .008) * np.cos(a), (q - .008) * np.sin(a), a * 0 + z - .028]), .018, "laknieuw", ROOD, 8, loop=True)
    p.cyl((-.10, .16, .15), (-.13, .20, .30), .006, "staal", "#c8ccd0", 6)
    p.ball((-.13, .20, .31), .016, "knipper", "#ff4a2e", 10, 5)
    return p


bouw = lambda: dict(MaanHelm=helm, MaanHap=hap, MaanBol=bol, MaanKaas=kaas, MaanAdelaar=adelaar, MaanVlag=vlag, MaanMuis=muis, MaanStap=stap)
loose("MaanBol", "MaanKaas", "MaanStap", "MaanMuis", "MaanHap", "MaanHelm")


def foto(obs, out, put):
    h = lambda x, y: float(M.ground_(np.array([float(x)]), np.array([float(y)]))[0])
    for n in ("MaanBol", "MaanKaas"):
        if n in obs:
            put(n, 0, 0)
    if "MaanAdelaar" in obs:
        put("MaanAdelaar", M_EAGLE[0], M_EAGLE[1], h(*M_EAGLE))
    if "MaanVlag" in obs:
        put("MaanVlag", 9, -7, h(9, -7))
    if "MaanMuis" in obs:
        for k, (x, y) in enumerate(M.HOLES[:5]):
            put("MaanMuis", x, y, h(x, y) + .1, k * 1.3)
        put("MaanMuis", 2.0, .8, h(2, .8), PI)
    if "MaanStap" in obs:
        for k in range(14):
            put("MaanStap", -4 + k * .55, -1.2 + (k % 2) * .28, h(-4 + k * .55, -1.2 + (k % 2) * .28))
    stage(-1000)
    kijk_ = lambda n, x, y, dz, x1, y1, dz1, f, wh=(1100, 720): beeld(out / n, (x, y, h(x, y) + dz), (x1, y1, h(x1, y1) + dz1), f, wh)
    beeld(out / "m1.png", (900, 700, -100), (0, 0, -R), 34)
    kijk_("m2.png", -9, -9, 2.2, 14, 6, 2, 20)
    kijk_("m3.png", -30, 22, 2.4, -52, 38, 0, 18)
    kijk_("m4.png", 0, 3.2, 1.0, 2.0, .8, .3, 40)
    kijk_("m5.png", 4.5, 1.0, 1.6, 14, 6, 2.6, 24)
    kijk_("m6.png", -45.8, 35.2, 1.4, -44, 33, .2, 22)
    kijk_("m7.png", 8.4, -11.5, 1.6, 9.5, -7, 1.6, 26)
    beeld(out / "m8.png", (70, -120, 60), (-30, 20, -10), 20)
    beeld(out / "m9.png", (-500, -200, -900), (0, 0, -R), 26)


M_EAGLE = (14, 6)
if __name__ == "__main__":
    go(bouw(), foto)
