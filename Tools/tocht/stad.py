"""The sunken city (IslandTochtDiep.cpp): its houses, towers and columns, the stone octopus, half a ship, the palace front with the gate of pearl; the lantern fish; the dry
treasure hall under it with its gold; the great jellyfish. What stands in the streets has x along itself and z 0 on the sea floor; the game scales it to its height.
Sizes as in IslandTochtStad.inl: 0 house 9.2 x 8 x 8.5, 1 tower 6.2 x 6.2 x 15, 2 leg of the arch 2.2 x 3.2 x 9, 3 column 1.6 x 1.6 x 8.6, 4 octopus 6.8 x 6.8 x 8, 5 ship 19 x 6.8 x 7.5, 6 fallen column 8.4 x 1.6 x 1.6, 7 palace 5.2 x 4.4 x 12."""
from basis import *
ZAND, ROZE, MINT, GOUD, PAREL = "#d9c39a", "#e8a99a", "#8fd0c0", "#e8b23a", "#f6ecdf"
KORAAL = ("#ff6f61", "#ff9a4a", "#f7559a", "#a56bff", "#ffd24a", "#4fd6c0")
RAAM = np.array([1., .78, .34, .12], np.float32); ZEELICHT = np.array([.25, .95, .90, .22], np.float32)


def koraal(p, at, op, h, g, soort=None, kl=None):
    """Coral: 0 a branching bush, 1 a fan, 2 tubes, 3 a brain, 4 an anemone that glows a little."""
    s = int(g.integers(5)) if soort is None else soort; c = kl or KORAAL[int(g.integers(6))]; q = Part(); k = np.array([*kleur(c), .90], np.float32)
    if s == 0:
        def groei(a, d, l, r, n):
            b = a + d * l; q.cyl(a, b, r, "rots", k, 6, r2=r * .75, caps=n == 0)
            if n == 0: q.ball(b, r * .95, "rots", np.array([*np.clip(kleur(c) * 1.2 + .1, 0, 1), .75], np.float32), 6, 4); return
            for _ in range(2 + (n > 1)): groei(b, unit(d + g.normal(size=3) * .55 + (0, 0, .25)), l * g.uniform(.62, .85), r * .72, n - 1)
        groei(np.zeros(3), np.array([0, 0, 1.]), h * .34, h * .075, 3)
    elif s == 1:
        n = 9; a = np.linspace(-1.05, 1.05, n)
        for i in a: t = np.linspace(0, 1, 6); q.pipe(np.column_stack([.04 * np.sin(t * 4 + i), np.sin(i * t ** .7) * h * .85 * t, np.cos(i * .9) * h * t]), h * .018, "rots", k, 5)
        for r in np.linspace(.3, .95, 6): q.pipe(np.array([[.02, math.sin(i * r ** .7) * h * .85 * r, math.cos(i * .9) * h * r] for i in a]), h * .012, "rots", k, 4)
    elif s == 2:
        for _ in range(6): x, y = g.normal(size=2) * h * .22; l = h * g.uniform(.4, 1.); r = h * g.uniform(.07, .12); q.lathe([(r * .8, -.1), (r, l * .8), (r * 1.15, l), (r * .8, l), (r * .6, l * .6), (0, l * .55)], "rots", k, 10, (x, y, 0), hard=60)
    elif s == 3:
        t = np.linspace(.0, 1.45, 8); q.lathe([(math.cos(a) * h * .75 * (1 + .04 * (i % 2)), math.sin(a) * h * .55) for i, a in enumerate(t)] + [(0, h * .55)], "rots", k, 18, hard=80)
    else:
        q.lathe([(h * .25, -.1), (h * .20, h * .25), (h * .26, h * .34), (0, h * .32)], "rots", k, 12, hard=80)
        for i in range(16): a = i * 2.4; r = h * (.06 + .013 * i); d = np.array([math.cos(a), math.sin(a), 0]); t = np.linspace(0, 1, 5)[:, None]; q.pipe(d * r + np.array([0, 0, h * .32]) + d * t * h * .22 + np.array([0, 0, 1.]) * (h * .55 * np.sin(t * 1.9)), h * .022, "rots", np.array([*np.clip(kleur(c) * 1.1 + .15, 0, 1), .55], np.float32), 5)
    p.put(q, [at], R=along((0, 0, 0), op) @ rotz(g.uniform(0, 6))); return p


def begroeid(p, plekken, g, maat=.8):
    for at, op in plekken: koraal(p, at, op, maat * g.uniform(.5, 1.3), g)
    return p


def steen(V, N, op, basis_, seed, dak=None):
    """Old stone under water: light where it lies open, green in the joints, sand on what looks up."""
    n = Ruis(seed); c = kleur(basis_) * (.90 + .16 * n(V, 1.2, 3))[:, None]; c = meng(c, kleur("#4f8f7c"), .55 * ramp(n(V, .9, 3), .1, .6) * ramp(2.6 - V[:, 2], 0, 2.4)); c = meng(c, kleur("#e8dcb8"), .5 * ramp(N[:, 2], .75, .95)); return np.column_stack([np.clip(c * (.55 + .45 * op)[:, None], 0, 1), np.ones(len(V))])


def lijst(p, hx, hy, z, h, uit, kl, mat="rots"): p.boxes([[-hx - uit, hx + uit, -hy - uit, hy + uit, z, z + h]], mat, rgb(kl), .05)


def raamboog(p, at, R, b, h, kl=PAREL, licht=RAAM):
    """A window or door with a round top, on a wall whose outside is +x: a frame and the light behind it."""
    q = Part(); t = np.linspace(0, PI, 13); rand = np.concatenate([[[b, 0]], np.column_stack([np.cos(t) * b, h - b + np.sin(t) * b]), [[-b, 0]]]); q.pipe(np.column_stack([0 * rand[:, 0] + .05, rand]), .11, "rots", rgb(kl), 8); P = np.column_stack([0 * rand[:, 0] + .03, rand]); m = np.array([[.03, 0, h * .5]]); P = np.concatenate([m, P]); T = np.array([[0, i, i + 1] for i in range(1, len(rand))] + [[0, len(rand), 1]]); n = np.cross(P[T[0, 1]] - P[0], P[T[0, 2]] - P[0]); q.add("rots", P, T if n[0] > 0 else T[:, ::-1], None, None, licht)
    q.cyl((.07, 0, .05), (.07, 0, h - .05), .035, "rots", rgb(kl), 6); q.cyl((.07, -b, h * .45), (.07, b, h * .45), .035, "rots", rgb(kl), 6); p.put(q, [at], R=R); return p


def schelpdak(p, at, r, h, kl, n=14):
    """A roof like a scallop: ribs that run together at the top, a pearl on it."""
    a = np.linspace(0, 2 * PI, n * 6 + 1)[:-1]; t = np.linspace(0, 1, 12); rib = 1 + .055 * np.cos(a * n); P = np.stack([np.outer(np.cos(t * PI / 2) ** .8 * r, np.cos(a) * rib), np.outer(np.cos(t * PI / 2) ** .8 * r, np.sin(a) * rib), np.repeat((np.sin(t * PI / 2) ** 1.15 * h)[:, None], len(a), 1)], 2); C = np.zeros((11, len(a), 4), np.float32); w = (.5 + .5 * np.cos(a * n))[None, :, None]; C[..., :3] = np.clip(kleur(kl) * (.62 + .45 * w), 0, 1); C[..., 3] = 1
    p.sheet(P + np.asarray(at, float), "gladsteen", C, None, True, False, True, flip=True); p.ball(np.asarray(at, float) + (0, 0, h + .16), .30, "kristal", np.array([*kleur(PAREL), .55], np.float32), 16, 10); p.lathe([(r * .9, -.02), (r * 1.10, .0), (r * 1.12, .14), (r * .96, .2)], "rots", rgb(PAREL), 36, at); return p


def huis():
    g = np.random.default_rng(81); p = Part(); hx, hy = 4.2, 3.6; q = lambda *v: np.array(v, float); f = geo.Field(); f.box(q(0, 0, 1.9), q(hx, hy, 2.7), .25, k=.02); f.box(q(-.8, 0, 5.2), q(hx - 1.4, hy - .5, 1.3), .25, k=.04); V, T, N, op = klei(f, .16, 5000, 1.); n = Ruis(82); V = V + N * (.05 * n(V, .6, 3))[:, None]; huid(p, "rots", V, T, N, steen(V, N, op, ZAND, 83))
    lijst(p, hx, hy, 4.48, .26, .18, PAREL); lijst(p, hx, hy, -.05, .5, .22, "#b9a27a"); p.put(Part().boxes([[-hx + .6, hx - 2.2, -hy + .35, hy - .35, 6.35, 6.55]], "rots", rgb(PAREL), .05), [(0, 0, 0)]); schelpdak(p, (-.8, 0, 6.5), 2.35, 1.75, "#e8806a")
    for e in (-1, 1):
        for y in (-1.9, 1.9): raamboog(p, (e * hx + e * .02, y, 1.6), np.eye(3) if e > 0 else rotz(PI), .55, 1.8)
        raamboog(p, (e * hx + e * .02, 0, .15), np.eye(3) if e > 0 else rotz(PI), .85, 3.0, "#8fd0c0", ZEELICHT)
        for x in (-2.4, 0, 2.4): raamboog(p, (x, e * (hy + .02), 1.6), rotz(e * PI / 2), .55, 1.8)
        for x in (-2.3, .7): raamboog(p, (x, e * (hy - .48), 4.95), rotz(e * PI / 2), .40, 1.1)
        for y in (-3.45, 3.45): p.lathe([(.34, 0), (.30, .2), (.24, .4), (.21, 3.9), (.32, 4.2), (.36, 4.45)], "gladsteen", rgb(PAREL), 14, (e * (hx + .15), y, 0))
    begroeid(p, [((hx + .1, -2.9, .3), (1, 0, .6)), ((-hx, 2.6, .4), (-1, 0, .7)), ((1.6, hy + .1, .3), (0, 1, .8)), ((-3., -hy - .1, .4), (0, -1, .8)), ((3.2, 2.2, 4.7), (0, 0, 1)), ((2.7, -2.4, 4.7), (0, 0, 1)), ((3.6, .4, 4.7), (.2, 0, 1)), ((.9, 1.6, 6.5), (.4, .4, 1))], g, .95); return p


def toren():
    g = np.random.default_rng(84); p = Part(); prof = [(2.9, -.3), (2.9, .5), (2.55, .8), (2.35, 5.0), (2.30, 9.6), (2.85, 10.2), (2.95, 10.7), (2.6, 10.9)]; a = np.linspace(0, 2 * PI, 49)[:-1]; n = Ruis(85); z = np.concatenate([np.linspace(u[1], v[1], 6)[:-1] for u, v in zip(prof[:-1], prof[1:])] + [[prof[-1][1]]]); r = np.interp(z, [q[1] for q in prof], [q[0] for q in prof]); P = np.stack([np.outer(r, np.cos(a)), np.outer(r, np.sin(a)), np.repeat(z[:, None], 48, 1)], 2); b = .05 * n(P.reshape(-1, 3), .8, 3).reshape(P.shape[:2]); P[..., :2] *= (1 + b / 2.4)[..., None]; C = np.zeros((len(z) - 1, 48, 4), np.float32); M = .5 * (P[:-1] + P[1:]); C[...] = steen(M.reshape(-1, 3), np.zeros((M[..., 0].size, 3)), np.ones(M[..., 0].size), ROZE, 86).reshape(len(z) - 1, 48, 4); p.sheet(P, "rots", C, None, True, False, True, flip=True)
    for z0 in (3.4, 6.6): p.lathe([(2.36, z0), (2.60, z0 + .05), (2.60, z0 + .28), (2.33, z0 + .33)], "rots", rgb(PAREL), 48)
    for k in range(10): a = k * PI / 5; p.lathe([(.16, 0), (.12, .15), (.11, 1.15), (.17, 1.35)], "gladsteen", rgb(PAREL), 10, (2.55 * math.cos(a), 2.55 * math.sin(a), 10.85))
    p.lathe([(2.0, 10.7), (2.0, 12.2)], "rots", np.array([1., .74, .32, .18], np.float32), 40); schelpdak(p, (0, 0, 12.2), 2.75, 2.35, "#6fb7e0", 16)
    for k in range(9): a = k * 2 * PI / 9 + .3 * (k // 3); z = (1.6, 4.2, 7.4)[k % 3]; raamboog(p, ((2.42 - .02 * z) * math.cos(a), (2.42 - .02 * z) * math.sin(a), z), rotz(a), .45, 1.6)
    begroeid(p, [((2.7 * math.cos(a), 2.7 * math.sin(a), .5), (math.cos(a), math.sin(a), .8)) for a in (.5, 1.9, 3.3, 4.6)] + [((2.5 * math.cos(a), 2.5 * math.sin(a), 3.75), (math.cos(a), math.sin(a), 1.2)) for a in (1.1, 4.)], g, .9); return p


def boogpoot():
    g = np.random.default_rng(87); p = Part(); p.boxes([[-1.1, 1.1, -1.6, 1.6, -.3, .7], [-.95, .95, -1.4, 1.4, .7, 7.9], [-1.15, 1.15, -1.65, 1.65, 7.9, 8.35], [-1.0, 1.0, -1.5, 1.5, 8.35, 9.]], "rots", np.stack([rgb("#b9a27a"), rgb(ZAND), rgb(PAREL), rgb(ZAND)]), .08)
    for e in (-1, 1):
        for x in (-.62, .62): p.lathe([(.26, .7), (.20, .95), (.18, 7.3), (.28, 7.7), (.30, 7.9)], "gladsteen", rgb(ROZE), 14, (x, e * 1.5, 0))
        q = Part(); schelp(q, .62); p.put(q, [(0, e * 1.43, 4.6)], R=rotz(e * PI / 2)); p.box(-.35, .35, e * 1.38, e * 1.46, 2.0, 2.9, "rots", ZEELICHT, .02)
    begroeid(p, [((1.1, .6, .7), (1, 0, .8)), ((-1.1, -.7, .7), (-1, 0, .8)), ((.4, 1.7, .4), (0, 1, .9)), ((-.6, -1.6, 8.35), (0, -1, 1))], g, .8); return p


def schelp(p, r, kl=PAREL, n=9, diep=.28, mat="gladsteen"):
    """A scallop against a wall, open side to +x."""
    a = np.linspace(-1.35, 1.35, n * 4 + 1); t = np.linspace(.08, 1, 9); rib = .5 + .5 * np.cos(np.linspace(0, n * 2 * PI, len(a))); P = np.stack([np.outer(np.sin(t * PI * .55), np.ones(len(a))) * diep * r + np.outer(t, rib) * .07 * r, np.outer(t, np.sin(a)) * r * (1 + .04 * rib), np.outer(t, np.cos(a)) * r * (1 + .04 * rib) - .35 * r], 2); C = np.zeros((8, len(a) - 1, 4), np.float32); C[..., :3] = np.clip(kleur(kl) * (.72 + .30 * .5 * (rib[1:] + rib[:-1]))[None, :, None], 0, 1); C[..., 3] = 1; p.sheet(P, mat, C, two=True); return p


def boogtop():
    """What lies over the two legs: an arch of 11.6 m from middle to middle with the great shell on it; its foot at z 9 of the legs is z 0 here."""
    g = np.random.default_rng(88); p = Part(); t = np.linspace(0, PI, 25); bin_, uit = 4.7, 6.5; B = np.column_stack([np.cos(t) * bin_, np.sin(t) * 3.4]); U = np.column_stack([np.cos(t) * uit, np.sin(t) * 5.0]); k = rgb(ZAND)
    for i in range(24):
        kl = rgb((ZAND, ROZE)[i % 2]); P = np.array([[*q[:1], y, q[1]] for y in (-1.35, 1.35) for q in (B[i], B[i + 1], U[i + 1], U[i])]); p.add("rots", P, [[0, 2, 1], [0, 3, 2], [4, 5, 6], [4, 6, 7], [0, 1, 5], [0, 5, 4], [3, 7, 6], [3, 6, 2]], None, None, kl); p.add("rots", P, [[0, 1, 2], [0, 2, 3], [4, 6, 5], [4, 7, 6], [0, 5, 1], [0, 4, 5], [3, 6, 7], [3, 2, 6]], None, None, kl) if False else None
    for e in (-1, 1): s = Part(); schelp(s, 1.9, "#f7c9a8", 11); p.put(s, [(0, e * 1.35, 4.9)], R=rotz(e * PI / 2)); p.ball((0, e * 1.75, 4.75), .42, "kristal", np.array([*kleur(PAREL), .45], np.float32), 18, 12)
    p.pipe(np.column_stack([np.cos(t) * (uit + .1), 0 * t, np.sin(t) * 5.1]), .22, "gladsteen", rgb(PAREL), 10); begroeid(p, [((uit * math.cos(a), 0, 5. * math.sin(a)), (math.cos(a), .3, math.sin(a))) for a in (.35, .8, 2.2, 2.7)], g, 1.); return p


def zuil(stuk=False):
    g = np.random.default_rng(90 + stuk); p = Part(); H = 8.6; p.boxes([[-.8, .8, -.8, .8, -.3, .35]], "rots", rgb("#b9a27a"), .06); a = np.linspace(0, 2 * PI, 73)[:-1]; cann = 1 - .055 * np.abs(np.sin(a * 6)); z = np.linspace(.35, H - 1.0 if not stuk else H * .93, 14); r = .56 - .10 * (z / H) + .03 * np.sin(z / H * PI); P = np.stack([np.outer(r, np.cos(a) * cann), np.outer(r, np.sin(a) * cann), np.repeat(z[:, None], 72, 1)], 2)
    if stuk: P[-1, :, 2] += .35 * np.sin(a * 2 + 1) + .22 * np.sin(a * 5) + .3 * np.cos(a)
    M = .5 * (P[:-1] + P[1:]).reshape(-1, 3); C = steen(M, np.zeros((len(M), 3)), np.ones(len(M)), PAREL, 91).reshape(13, 72, 4).astype(np.float32); p.sheet(P, "rots", C, None, True, False, True, flip=True); p.lathe([(.74, .35), (.76, .5), (.66, .62), (.58, .66)], "rots", rgb(PAREL), 30)
    if not stuk:
        p.lathe([(.47, H - 1.02), (.56, H - .92), (.52, H - .8), (.78, H - .36)], "gladsteen", rgb(PAREL), 30); p.boxes([[-.8, .8, -.8, .8, H - .38, H]], "rots", rgb(ZAND), .05)
        for k in range(4): s = Part(); schelp(s, .42); p.put(s, [(.62 * math.cos(k * PI / 2), .62 * math.sin(k * PI / 2), H - .62)], R=rotz(k * PI / 2))
    else: q = Part(); q.add("rots", np.concatenate([[P[-1].mean(0) - (0, 0, .1)], P[-1]]), [[0, 1 + i, 1 + (i + 1) % 72] for i in range(72)], None, None, rgb(ZAND)); p.merge(q); koraal(p, (.0, 0, H * .93), (0, 0, 1), 1.2, g, 0)
    begroeid(p, [((.7, .5, .3), (1, .6, .8)), ((-.7, -.6, .3), (-1, -.6, .8)), ((.1, .55, 3.2), (.1, 1, .5))], g, .7); return p


def zuillangs(): p = Part(); p.put(zuil(), [(-4.2, 0, .55)], R=np.array([[0, 0, 1.], [0, 1., 0], [-1., 0, 0]]), scale=.977); return p


def inktvis():
    """The stone octopus in the square: it holds up a shell with a pearl that shines; friendly, with big eyes. Children swim through its arms."""
    q = lambda *v: np.array(v, float); f = geo.Field(); f.lathe = None; f.ell(q(-.2, 0, 4.9), q(1.55, 1.5, 1.75), k=.2); f.ell(q(.15, 0, 3.5), q(1.25, 1.3, .95), k=.4); g = np.random.default_rng(92)
    for i in range(8):
        a = i * PI / 4 + .2; c, s = math.cos(a), math.sin(a); r = 2.9 + .3 * (i % 2); f.tube([q(c * .7, s * .7, 3.2), q(c * 1.7, s * 1.7, 2.6 + .5 * (i % 2)), q(c * r, s * r, 1.3), q(c * (r + .15) - s * .5, s * (r + .15) + c * .5, .45), q(c * (r - .5) - s * 1.2, s * (r - .5) + c * 1.2, .35)], [.55, .46, .36, .26, .13], k=.25)
    for e in (-1, 1): f.tube([q(.4, e * .9, 3.6), q(1.2, e * 1.5, 4.6), q(1.35, e * 1.1, 6.0), q(1.0, e * .55, 6.9)], [.40, .32, .24, .15], k=.25); f.ell(q(1.02, e * .62, 4.15), q(.42, .40, .44), k=.12)
    f.tube([q(1.42, -.42, 3.28), q(1.56, 0, 3.14), q(1.42, .42, 3.28)], [.06, .07, .06], k=.05, cut=True)
    V, T, N, op = klei(f, .09, 15000, 1.); n = Ruis(93); V = V + N * (.035 * n(V, .5, 3))[:, None]; p = Part(); huid(p, "rots", V, T, N, steen(V, N, op, "#c98a7c", 94))
    for e in (-1, 1): p.ball((1.28, e * .66, 4.22), .30, "gladsteen", rgb("#fff6e4"), 20, 12); p.ball((1.46, e * .68, 4.24), .17, "gladsteen", rgb("#2b2320"), 16, 10); p.ball((1.60, e * .72, 4.32), .05, "kristal", np.array([1, 1, 1, .5], np.float32), 8, 6)
    s = Part(); t = np.linspace(0, 1, 9); s.lathe([(0, 6.75), (.5, 6.8), (.95, 7.05), (1.15, 7.4), (1.05, 7.4), (.8, 7.15), (0, 6.95)], "gladsteen", rgb("#f7c9a8"), 30); p.put(s, [(.9, 0, 0)]); p.ball((.9, 0, 7.45), .55, "kristal", np.array([1., .93, .80, .15], np.float32), 24, 16)
    begroeid(p, [((2.6, 1.2, .2), (.4, .2, 1)), ((-2.4, -1.4, .2), (-.3, -.2, 1)), ((-1.0, 2.6, .2), (0, .4, 1)), ((-.6, .3, 6.55), (-.2, 0, 1))], g, .9); return p


def schip():
    """The front half of an old ship, tipped on its side, with a figurehead; one can look in where the planks are gone."""
    p = Part(); g = np.random.default_rng(95); hout = ("#6e543c", "#7d6146", "#5f4833", "#86694c"); n = 12; L = np.linspace(0, 1, 16); al = rotx(.26)
    def spant(x, h): b = 2.75 * (1 - max(0., (x - .35) / .65) ** 2.2) * (.42 + .58 * math.sin(min(1., h * 1.25) * PI / 2)); return np.array([-9. + 17.4 * x + 1.4 * h * max(0, x - .5), b, .25 + 5.3 * h + 1.3 * max(0, x - .45) ** 2 * 3])
    for e in (-1, 1):
        for i in range(n):
            h0, h1 = i / n, (i + .9) / n; q = Part(); x0, x1 = (.04 + .10 * g.random(), 1.) if not (e > 0 and i in (6, 7, 8)) else (.52, 1.)
            for a, b in ([(x0, x1)] if not (e > 0 and i in (6, 7, 8)) else [(.05, .24), (.52, 1.)]):
                xs = np.linspace(a, b, 14); A, B = np.array([spant(x, h0) for x in xs]), np.array([spant(x, h1) for x in xs]); A[:, 1] *= e; B[:, 1] *= e; q.sheet(np.stack([A, B], 1), "hout", rgb(hout[int(g.integers(4))]) * (*[g.uniform(.85, 1.1)] * 3, 1.), two=True)
            p.put(q, [(0, 0, 0)], R=al)
        for x in np.linspace(.08, .92, 9): P = np.array([spant(x, h) * (1, e * .95, 1) for h in np.linspace(0, 1.1, 9)]); q = Part(); q.pipe(P, .12, "hout", rgb("#4f3b29"), 7); p.put(q, [(0, 0, 0)], R=al)
        P = np.array([spant(x, 1.) * (1, e * 1.03, 1) for x in L]); q = Part(); q.pipe(P, .17, "verf", rgb("#c9a24a"), 9); p.put(q, [(0, 0, 0)], R=al)
    q = Part(); P = np.array([spant(1., h) * (1, 0, 1) for h in np.linspace(0, 1.15, 9)]); q.pipe(P, .22, "hout", rgb("#4f3b29"), 9); K = P[-1]; q.cyl(K, K + (3.2, 0, 1.5), .17, "hout", rgb("#6e543c"), 10, r2=.08); q.cyl((-2.5, 0, .5), (-2.9, 0, 8.6), .27, "hout", rgb("#6e543c"), 12, r2=.2); q.cyl((-2.8, -2.6, 6.4), (-2.8, 2.6, 6.9), .13, "hout", rgb("#5f4833"), 9); q.lathe([(.75, 7.4), (.85, 8.1), (.80, 8.1), (.70, 7.5), (0, 7.5)], "hout", rgb("#7d6146"), 16, (-2.86, 0, 0))
    for i in range(14): x = .06 + .058 * i; a, b = spant(x, .72), spant(x, .72); q.box(a[0] - .42, a[0] + .42, -a[1] * .95, a[1] * .95, a[2] - .1, a[2], "hout", rgb(hout[i % 4]), .02) if i not in (4, 5, 9) else None
    m = geo.Field(); w = lambda *v: np.array(v, float); m.tube([w(0, 0, 0), w(.35, 0, .55), w(.40, 0, 1.15)], [.20, .24, .20], k=.1); m.ell(w(.48, 0, 1.55), w(.24, .21, .27), k=.06); m.tube([w(.0, 0, 0), w(-.35, 0, -.5), w(-.2, 0, -1.0)], [.20, .15, .06], k=.1); V, T, N, op = klei(m, .035, 2400, 1.); huid(q, "verf", V + K - (.1, 0, 1.2), T, N, np.column_stack([np.tile(kleur("#d9b45a"), (len(V), 1)) * (.6 + .4 * op)[:, None], np.ones(len(V))]))
    p.put(q, [(0, 0, 0)], R=al); begroeid(p, [((-6, -2.2, 1.), (0, -1, .8)), ((-1, -2.9, 3.6), (0, -1, .9)), ((4., -1.9, 2.), (.2, -1, .8)), ((-7.6, 0, .4), (-.4, 0, 1)), ((2., 1.2, 5.2), (0, .4, 1)), ((-4, 3.4, .4), (0, .6, 1))], g, 1.1); return p


def paleis():
    """One side of the palace front, the gate lies at its +x side (the other side is this one turned)."""
    g = np.random.default_rng(97); p = Part(); p.boxes([[-2.6, 2.6, -2.2, 2.2, -.5, .8], [-2.3, 2.3, -1.9, 1.9, .8, 8.2], [-2.6, 2.6, -2.2, 2.2, 8.2, 8.7]], "rots", np.stack([rgb("#b9a27a"), rgb("#cfe0d2"), rgb(PAREL)]), .10)
    for e in (-1, 1):
        for x in (-1.85, 0., 1.85): p.lathe([(.36, .8), (.28, 1.05), (.25, 7.4), (.38, 7.9), (.42, 8.2)], "gladsteen", rgb(PAREL), 16, (x, e * 1.98, 0))
        for x in (-.92, .92): raamboog(p, (x, e * 1.92, 1.5), rotz(e * PI / 2), .5, 2.3, GOUD, ZEELICHT); raamboog(p, (x, e * 1.92, 4.7), rotz(e * PI / 2), .5, 2.1, GOUD)
    schelpdak(p, (0, 0, 8.7), 2.2, 2.6, "#4fb8b0", 14); begroeid(p, [((-2.5, 1.4, .8), (-1, .4, .8)), ((-1.2, -2.2, .8), (0, -1, .9)), ((1.1, 2.2, .8), (0, 1, .9)), ((2.2, -1.9, 8.7), (.3, -.3, 1))], g, .85); return p


def parelpoort():
    """The gate: a giant oyster that stands open, five metres; its light is the bubble's. The opening looks along x and lies round z 0."""
    p = Part()
    for e, k in ((-1, .62), (1, .62)): s = Part(); schelp(s, 3.6, "#f7c9d8" if e > 0 else "#d8c9f7", 13, .30); p.put(s, [(-1.5, e * 2.0, .1)], R=rotz(-e * k * .5) @ rotx(-e * .62)) 
    t = np.linspace(0, 2 * PI, 41)[:-1]; ring = np.column_stack([0 * t, np.cos(t) * 2.35, np.sin(t) * 2.35]); p.pipe(ring, .16, "gladsteen", rgb(GOUD), 10, loop=True)
    for i in range(20): a = i * PI / 10; p.ball((0.05, 2.35 * math.cos(a), 2.35 * math.sin(a)), .24 if i % 2 else .17, "kristal", np.array([1., .92, .84, .25 if i % 2 else .6], np.float32), 16, 10)
    p.boxes([[-1.2, 1.2, -2.2, 2.2, -3.4, -2.45]], "rots", rgb(PAREL), .1); return p


def lichtvis():
    """The lantern fish: round, orange, with a lamp on a stalk and a smile; x ahead, .9 m."""
    q = lambda *v: np.array(v, float); f = geo.Field(); f.ell(q(0, 0, 0), q(.40, .25, .31), k=.04); f.ell(q(-.36, 0, 0), q(.14, .08, .12), k=.08); f.tube([q(.44, -.12, -.10), q(.41, 0, -.15), q(.44, .12, -.10)], [.018, .022, .018], k=.02, cut=True); V, T, N, op = klei(f, .016, 7000, 1.); n = Ruis(98); str_ = ramp(np.sin(V[:, 0] * 17 + .5), .35, .6) * ramp(.22 - V[:, 0], 0, .05); c = meng(meng(kleur("#ff8a2a"), kleur("#ffd27a"), ramp(-V[:, 2], .02, .2)), kleur("#fff4dc"), str_) * (.6 + .4 * op)[:, None]; p = Part(); huid(p, "vacht", V, T, N, np.column_stack([np.clip(c, 0, 1), np.full(len(V), .88)]))
    for e in (-1, 1): p.ball((.24, e * .20, .10), .092, "oogwit", rgb("#ffffff"), 18, 12); p.ball((.285, e * .245, .108), .058, "oogwit", rgb("#1c1a2c"), 14, 10); p.ball((.315, e * .285, .135), .017, "kristal", np.array([1, 1, 1, .3], np.float32), 8, 6); a = np.linspace(-.7, .7, 7); P = np.array([[(-.02, e * .235, -.06), (-.02 - .24 * math.cos(b), e * (.235 + .16), -.06 + .22 * math.sin(b))] for b in a]); p.sheet(P, "vacht", np.array([1., .62, .25, .7], np.float32), two=True)
    for lo, hi, s in ((.6, 2.54, 1),): b = np.linspace(-1.0, 1.0, 9); P = np.array([[(-.44, 0, .0), (-.44 - .32 * math.cos(x) * (1 - .35 * math.cos(x * 2.4)), 0, .34 * math.sin(x))] for x in b]); p.sheet(P, "vacht", np.array([1., .62, .25, .7], np.float32), two=True)
    b = np.linspace(-.9, 1.1, 8); P = np.array([[(-.20 * x, 0, .27 - .06 * x * x), (-.24 * x - .12, 0, .27 + .19 * math.cos(x))] for x in b]); p.sheet(P, "vacht", np.array([1., .62, .25, .7], np.float32), two=True)
    p.pipe(np.array([[.20, 0, .28], [.30, 0, .46], [.46, 0, .52], [.58, 0, .44]]), .014, "vacht", rgb("#d9661c"), 6); p.ball((.60, 0, .37), .085, "kristal", np.array([1., .95, .55, 0.], np.float32), 16, 10); return p


# ---- The treasure hall: dry, round, of mother-of-pearl. Its middle at the origin on the floor, y as in the world (the shaft of the bubble is at y 27).
# y, half the width, how high, and the floor there: the same list as Schacht in IslandTochtHol.h. From y 20 on it is the shaft that climbs to the gate in the sea floor.
GROT = [(46., 2.9, 5.6, 20.4), (37., 2.9, 5.6, 20.3), (31., 2.9, 7., 15.), (25., 3.2, 8.2, 5.5), (20., 5.5, 9., 0.), (15., 12.5, 12., 0.), (0., 14.5, 13.5, 0.), (-15., 12.5, 12., 0.), (-25., 3.6, 6., 0.)]
KWALGAT = (9., 3., 3.3)                                  # where the jellyfish goes up through the vault: x, y, radius
BERG = [(-8., 6., 6.4, 3.4), (-7., -7., 5.2, 2.6), (8., -9., 5.6, 3.)]


def grot(y):
    k = np.array(GROT); fijn = np.concatenate([np.column_stack([a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * sm(t), a[2] + (b[2] - a[2]) * sm(t), a[3] + (b[3] - a[3]) * sm(t)]) for a, b in zip(k[:-1], k[1:]) for t in [np.linspace(0, 1, 24)]]); y = np.atleast_1d(y); d2 = fijn[None, :, 1] ** 2 - (y[:, None] - fijn[None, :, 0]) ** 2; half = np.sqrt(np.maximum(d2.max(1), .0)); return half, np.interp(-y, -fijn[:, 0], fijn[:, 2])


def grond(y):
    """The floor at y: level in the hall, and up the shaft."""
    k = np.array(GROT)[::-1]; y = np.atleast_1d(y); i = np.clip(np.searchsorted(k[:, 0], y) - 1, 0, len(k) - 2); return k[i, 3] + (k[i + 1, 3] - k[i, 3]) * sm(np.clip((y - k[i, 0]) / (k[i + 1, 0] - k[i, 0]), 0, 1))


RIBBEN = (19., 9.5, 0., -9.5, -18.)                        # where the columns stand, and the ribs of the vault on them


def gewelfzaal(p):
    """Walls and vault: rock that broke in planes, hollow between the ribs, dark in its joints, with veins of mother of pearl. Gives a function that says where the drawn rock is (y, along the section 0..1) and which way is into the hall."""
    n = Ruis(102); m = 168; fijn = np.concatenate([np.linspace(20., -27.6, 1200), np.linspace(-27.61, -28.5985, 800)]); weg = np.concatenate([[0.], np.cumsum(np.hypot(np.diff(fijn), np.diff(grot(fijn)[0])))]); ys = np.concatenate([np.linspace(39.6, 20.4, 60), np.interp(np.linspace(0, weg[-1], 214), weg, fijn)]); half, hoog = grot(ys); onder = grond(ys); t = np.linspace(0, 1, m); wa = .24; u = np.clip((t - wa) / (1 - 2 * wa), 0, 1) * PI
    x = np.where(t < wa, -1., np.where(t > 1 - wa, 1., -np.cos(u))); z = np.where(t < wa, .5 * t / wa, np.where(t > 1 - wa, .5 * (1 - t) / wa, .5 + .5 * np.sin(u)))
    V = np.stack([half[:, None] * x[None], np.repeat(ys[:, None], m, 1), onder[:, None] + hoog[:, None] * z[None] - .4 * (z[None] < .01)], 2); mid = np.stack([0 * V[..., 0], np.where(V[..., 1] > 15, V[..., 1], V[..., 1] * .8), onder[:, None] + 0 * V[..., 2] + np.minimum(4., hoog[:, None] * .5)], 2); N = unit(V - mid).reshape(-1, 3); S = V.reshape(-1, 3); y = S[:, 1]
    rib = np.array(sorted(RIBBEN)); k = np.clip(np.searchsorted(rib, y) - 1, 0, len(rib) - 2); f = np.clip((y - rib[k]) / (rib[k + 1] - rib[k]), 0, 1); holte = np.sin(f * PI) ** .7 + .8 * ramp(y, -18.5, -23.) + .0 * y
    schuin = .16 * np.stack([n(S, 3.), n(S + 50., 3.), n(S + 90., 3.)], 1); a, b, wie, scheef = cellen(S / (3.4, 3.4, 2.7) + schuin, 7, True); a2, b2, wie2, scheef2 = cellen(S / (1.25, 1.25, 1.) + schuin, 8, True); naad = 1 - ramp(b - a, 0, .08); naad2 = 1 - ramp(b2 - a2, 0, .10)
    uit = np.clip(.30 + .85 * holte + .50 * scheef + .30 * (wie % 5) / 5. + .20 * scheef2 + .22 * n(S, 1.6, 3) - .30 * naad - .12 * naad2, .05, 2.3); uit = uit * (1 - .72 * ramp(y, 17., 23.)) * (1 - .6 * ramp(S[:, 2], .9, 0.) * (y < 19.)); V2 = (S + N * uit[:, None]).reshape(-1, m, 3)
    V2[-1, :, 0] = 0.; V2 = V2.reshape(-1, 3)      # shut at the far end; the other end is the gate
    k = len(ys); i, j = np.meshgrid(np.arange(k - 1), np.arange(m - 1), indexing="ij"); i, j = i.ravel(), j.ravel(); q = np.stack([i * m + j, i * m + j + 1, (i + 1) * m + j + 1, (i + 1) * m + j], 1); T = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]]); vlak = lambda T: np.cross(V2[T[:, 1]] - V2[T[:, 0]], V2[T[:, 2]] - V2[T[:, 0]])
    T = T[np.linalg.norm(vlak(T), axis=1) > 1e-6]; T = T[:, ::-1] if (vlak(T) * -N[T[:, 0]]).sum() < 0 else T; N2 = geo.vertex_normals(V2, T); T = T[~((np.hypot(V2[:, 0] - KWALGAT[0], V2[:, 1] - KWALGAT[1]) < KWALGAT[2] + .7) & (V2[:, 2] > 7.))[T].any(1)]
    # Slate of the deep sea, blue and violet in beds; paler where it sticks out, nearly black in the joints; veins of mother of pearl, green weed low on the wall.
    h = .5 + .5 * np.sin(S[:, 2] * .8 + 2.6 * n(S, 6., 2) + .3 * y); c = meng(kleur("#33535f"), kleur("#5b4a70"), h); c = meng(c, kleur("#7d9aa0"), np.clip(.15 + .35 * scheef + .45 * n(S, 2.2, 3), 0, .75)) * (.95 - .60 * np.maximum(naad, .55 * naad2))[:, None]
    ad = (1 - ramp(np.abs(n(S, 3.4, 2)), 0, .035)) * np.clip(.3 + 2. * n(S + 30., 7.), 0, 1); c = meng(c, meng(kleur("#e8d3ea"), kleur("#bff0e6"), h), .30 * ad); c = meng(c, kleur("#2f6a4e"), np.clip(ramp(S[:, 2], 2.2, .3) * (.3 + 1.2 * n(S, 1.3, 2)), 0, .7) * (y < 19.)); c = np.where((y > 21.)[:, None], meng(c, kleur("#e9c6e6"), .45), c)
    huid(p, "grotrots", V2, T, N2, np.column_stack([np.clip(c, 0, 1), np.ones(len(S))])); W, NN = V2.reshape(-1, m, 3), N2.reshape(-1, m, 3)
    def plek(y, s): i, j = int(np.argmin(np.abs(ys - y))), int(np.clip(round(s * (m - 1)), 0, m - 1)); return W[i, j], unit(np.array(NN[max(0, i - 3):i + 4, max(0, j - 3):j + 4].reshape(-1, 3).sum(0)))
    return plek


def ribben(p, plek):
    """The ribs: from column to column through the vault, carved like the edge of a shell; thin ones between them, a spine along the top, pearls that shine where they meet."""
    prof = np.array([(-.36, 1.5), (-.36, .02), (-.27, -.14), (-.20, -.10), (-.13, -.27), (0, -.34), (.13, -.27), (.20, -.10), (.27, -.14), (.36, .02), (.36, 1.5)])[::-1]
    for y in RIBBEN:
        h_, H = grot(y); w, hh = float(h_[0]) - 1.0, float(H[0]); s = min(1.15, hh * .062 + .2); z0 = 6.45 * s; u = np.linspace(0, PI, 61); boog = np.column_stack([-np.cos(u) * (w + .55 * np.sin(u)), 0 * u + y, z0 + np.sin(u) ** .92 * (hh - .12 - z0)])
        if y == 0.: boog[:, 1] -= np.maximum(0, np.sqrt(np.maximum(0, 4.3 ** 2 - (boog[:, 0] - KWALGAT[0]) ** 2)) - KWALGAT[1])      # it goes round the gold ring where the jellyfish rises
        # The rib as a skin of its own: across (along y) by radial.
        d = np.gradient(boog, axis=0); r_ = np.stack([d[:, 2], 0 * d[:, 0], -d[:, 0]], 1); r_ = unit(r_ * np.sign((r_ * (boog - (0, y, z0 - 3.))).sum(1))[:, None]); P = boog[:, None] + prof[None, :, 0:1] * np.array([0, 1., 0]) + r_[:, None] * prof[None, :, 1:2]
        C = np.zeros((60, len(prof) - 1, 4), np.float32); C[..., :3] = kleur("#efe0dc") * (np.array([.62, .8, .7, .72, 1., 1., .72, .7, .8, .62]))[None, :, None]; C[..., 3] = 1.; p.sheet(P, "parel", C, None, True, two=True)
        for q in (6, 14, 22, 38, 46, 54): p.ball(tuple(boog[q] - r_[q] * .36), .15, "kristal", np.array([1., .92, .80, .15], np.float32), 12, 8)
        p.ball((0, y, hh - .85), .48, "kristal", np.array([1., .90, .76, .10], np.float32), 20, 14); p.lathe([(.10, .0), (.40, .10), (.62, .34), (.70, .60), (.30, .62)], "parel", rgb(GOUD), 24, (0, y, hh - .95))
    for y in (14.3, -4.75, -13.75):                                          # these follow the rock itself, from the great shell on one side to that on the other
        boog = np.array([plek(y, q)[0] + plek(y, q)[1] * .04 for q in np.linspace(.215, .785, 64)])
        for _ in range(4): boog[1:-1] = (boog[:-2] + 2 * boog[1:-1] + boog[2:]) / 4
        p.pipe(boog, .19, "parel", rgb("#d9b8cf"), 10)
    yy = np.linspace(19.4, -24., 70); p.pipe(np.array([[0, y, float(grot(y)[1][0]) - .10] for y in yy]), .20, "parel", rgb("#efe0dc"), 12)


def mozaiek(p, R=6.5):
    """The floor in the middle: small stones in rings, a star with eight points in the sea, waves round it."""
    g = np.random.default_rng(105); st = .235; P, C = [], []; schuin = .02; ring = 0; r0 = .34
    a = np.linspace(0, 2 * PI, 33)[:-1]; p.lathe([(0.34, -.05), (.32, .012), (0, .02)], "parel", rgb(PAREL), 32)
    while r0 + st <= R:
        k = max(8, int(round(2 * PI * (r0 + st / 2) / st))); da = 2 * PI / k; h = np.arange(k) * da + ring * .37; rm = r0 + st / 2; hm = h + da / 2; ster = rm < 2.6 + 2.5 * np.abs(np.cos(hm * 4)) ** 5; kern = rm < 1.35 + .45 * np.abs(np.cos(hm * 4 + PI / 2)) ** 3; golf = rm > R - 4 * st; rand_ = rm > R - 1.4 * st
        half = (np.floor((hm * 4 / PI * 1.) + .0) % 2 == 0); licht = g.uniform(.82, 1.12, k)[:, None]
        c = np.tile(meng(kleur("#0f5f86"), kleur("#27a7b4"), ramp(rm, 5.6, 1.5)), (k, 1)); c = np.where((g.random(k) < .10)[:, None], kleur("#7fd6d0"), c); c = np.where((ster & half)[:, None], kleur("#f2b52c"), c); c = np.where((ster & ~half)[:, None], kleur("#d8842a"), c); c = np.where(kern[:, None], kleur("#fff0d6"), c)
        c = np.where((golf & (np.sin(hm * 24) * 1.2 > (rm - (R - 2.4 * st)) / st))[:, None], kleur("#f6ecdf"), c); c = np.where(rand_, 1, 0)[:, None] * (np.where((np.arange(k) % 6 < 3)[:, None], kleur("#e8705a"), kleur("#f6ecdf"))) + np.where(rand_, 0, 1)[:, None] * c if np.ndim(rand_) else (np.where((np.arange(k) % 6 < 3)[:, None], kleur("#e8705a"), kleur("#f6ecdf")) if rand_ else c)
        kier = .012; ra, rb = r0 + kier, r0 + st - kier; ha, hb = h + kier / rm, h + da - kier / rm; top = .004 + g.uniform(-.004, .006, k); vert = lambda r, a, z: np.stack([r * np.cos(a), r * np.sin(a), z], 1)
        onder = [vert(q, b, 0 * a_ - .03) for q, b, a_ in ((ra, ha, ha), (rb, ha, ha), (rb, hb, hb), (ra, hb, hb))]; boven = [vert(q, b, top) for q, b in ((ra + schuin, ha + schuin / rm), (rb - schuin, ha + schuin / rm), (rb - schuin, hb - schuin / rm), (ra + schuin, hb - schuin / rm))]
        P.append(np.stack(onder + boven, 1)); C.append(np.clip(c * licht, 0, 1)); r0 += st; ring += 1
    P, C = np.concatenate(P), np.concatenate(C); F_ = np.array([[4, 5, 6], [4, 6, 7]] + [q for i in range(4) for q in ([i, (i + 1) % 4, 4 + (i + 1) % 4], [i, 4 + (i + 1) % 4, 4 + i])]); T = (F_[None] + 8 * np.arange(len(P))[:, None, None]).reshape(-1, 3); Q = P.reshape(-1, 3)
    fn = np.cross(Q[T[0, 1]] - Q[T[0, 0]], Q[T[0, 2]] - Q[T[0, 0]]); T = T if fn[2] > 0 else T[:, ::-1]; p.add("parel", Q, T, None, None, np.column_stack([np.repeat(C, 8, 0), np.ones(8 * len(C))]).astype(np.float32)[T])
    p.lathe([(R + .02, -.012), (0, -.012)], "parel", rgb("#123b44"), 64); p.lathe([(R - .02, -.05), (R, .025), (R + .10, .04), (R + .26, .035), (R + .32, -.06)][::-1], "parel", rgb("#f6ecdf"), 96)


def schatzaal():
    p = Part(); g = np.random.default_rng(101); n = Ruis(102); plek = gewelfzaal(p); ribben(p, plek); mozaiek(p)
    # The floor round the mosaic: sand in ripples, as the sea left it.
    nx, ny = 104, 236; gx = np.linspace(-16.2, 16.2, nx); gy = np.linspace(-30.2, 39.6, ny); X, Y = np.meshgrid(gx, gy, indexing="ij"); G = np.stack([X, Y, 0 * X], 2).reshape(-1, 3); rr = np.hypot(G[:, 0], G[:, 1]); ver = ramp(rr, 6.7, 8.2); golf = np.sin(G[:, 1] * 4.6 + 2.2 * n(G, 3.4, 2) + .8 * np.sin(G[:, 0] * .5))
    G[:, 2] = -.035 + (.022 * golf + .035 * n(G, 2.2, 2)) * ver * (1 - ramp(G[:, 1], 17., 20.)) - .05 * (rr < 6.6); hf, _ = grot(G[:, 1]); G[:, 2] += grond(G[:, 1]) + .22 * ramp(np.abs(G[:, 0]) - hf, -1.3, .8) * (G[:, 1] < 17.); c = meng(kleur("#f0dfb4"), kleur("#d9c391"), np.clip(.5 + .5 * n(G, 1.3, 3) - .25 * golf, 0, 1))
    i, j = np.meshgrid(np.arange(nx - 1), np.arange(ny - 1), indexing="ij"); i, j = i.ravel(), j.ravel(); q = np.stack([i * ny + j, (i + 1) * ny + j, (i + 1) * ny + j + 1, i * ny + j + 1], 1); T = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]]); binnen = np.abs(G[:, 0]) < hf + np.where(G[:, 1] > 18, .5, 2.4); T = T[binnen[T].any(1)]; T = T[(rr > 6.35)[T].any(1)]; huid(p, "zand", G, T, geo.vertex_normals(G, T), np.column_stack([np.clip(c, 0, 1), np.ones(len(G))]))
    # Round the wall: columns that carry the ribs, coral that shines, great shells in the rock between them, small ones up in the vault.
    for y, e in [(y, e) for y in RIBBEN for e in (-1, 1)]:
        h_, H = grot(y); w = float(h_[0]) - 1.0; q = Part(); k = 18; a = np.linspace(0, 2 * PI, k * 6 + 1)[:-1]; zz = np.linspace(.42, 5.7, 34); rib = 1 + .075 * np.abs(np.cos(a * k / 2)) - .05; dik = (.44 - .06 * (zz - .42) / 5.3)[:, None] * rib[None]; draai = a[None] + zz[:, None] * .30
        P = np.stack([dik * np.cos(draai), dik * np.sin(draai), np.repeat(zz[:, None], len(a), 1)], 2); q.sheet(P, "parel", rgb(PAREL), None, True, False, True); q.lathe([(.74, 0), (.74, .16), (.60, .24), (.62, .34), (.44, .46)], "parel", rgb("#f3cfd6"), 32); q.lathe([(.37, 5.6), (.48, 5.72), (.42, 5.84), (.60, 6.15), (.84, 6.34), (.84, 6.6), (0, 6.6)], "parel", rgb("#f3cfd6"), 32); p.put(q, [(e * w, y, 0)], scale=min(1.15, float(H[0]) * .062 + .2))
    kl = ("#f3a7a0", "#f7d8a8", "#c9a6e0", "#8fd8d2", "#f7c3d6")
    def zet(y, s, r, kleurtje, n_=11, diep_=.30, dr=0., los=-.10):
        at, naar = plek(y, s); op = unit(np.array([0, 0, 1.]) - naar * naar[2]) if abs(naar[2]) < .93 else np.array([0, 1., 0]); zij = np.cross(op, naar); q = Part(); schelp(q, r, kleurtje, n_, diep_, "parel"); R = np.column_stack([naar, zij, op]) @ rotx(dr); p.put(q, [at + naar * los * r], R=R); return at, naar
    for b, y in enumerate((14.3, 4.75, -4.75, -13.75)):
        for e in (0, 1):
            at, naar = zet(y, .135 if e == 0 else .865, 1.55, kl[(b + 2 * e) % 5], 13, .34, 0., .14); p.ball(tuple(at + naar * .72 + (0, 0, -.42)), .27, "kristal", np.array([1., .93, .82, .12], np.float32), 16, 11)
    for k in range(44):
        s = g.uniform(.20, .80); y = g.uniform(-24., 17.)
        if min(abs(y - q) for q in RIBBEN) < .9 or (y > -1.5 and y < 7.5 and s > .58): continue
        zet(y, s, g.uniform(.30, .72), kl[int(g.integers(5))], int(g.integers(7, 12)), g.uniform(.22, .4), g.uniform(-.7, .7))
    for _ in range(50):
        y = g.uniform(-24, 18); h_, H = grot(y); e = 1 if g.random() < .5 else -1; koraal(p, (e * (float(h_[0]) - g.uniform(-.2, .7)), y, g.uniform(-.05, .0)), (-e * .25, 0, 1), g.uniform(.6, 1.9), g)
    for y, s in ((13.2, .34), (4.2, .42), (-5.6, .36), (-14.6, .62), (15.4, .60), (-12.6, .40), (-3.6, .64), (-21., .5)): at, naar = plek(y, s); tros(p, at - naar * .3, unit(naar + (0, 0, -.6)), g.uniform(1.6, 2.8), 7, ["#7ff0ff", "#ff9ad8", "#ffe08a"], int(g.integers(9999)), .5, "kristal", .75, .13)
    # The way of the bubble: rings of gold with pearls that show it down, a broad shell round the gate on the sea floor, and the shaft of the jellyfish.
    for y in (37.4, 34.6, 32., 29.6, 27.2, 24.6):
        h_, H = grot(y); z0 = float(grond(y)[0]); r_ = float(h_[0]) - .16; a = np.linspace(0, PI, 27); hh = float(H[0]); boog = np.column_stack([np.cos(a) * r_, 0 * a + y, z0 - .1 + np.sin(a) ** .8 * (hh - .35)]); p.pipe(boog, .10, "parel", rgb(GOUD), 8)
        for q in boog[4:-3:3]: p.ball(tuple(q * (.965, 1, 1) + (0, 0, -.06)), .17, "kristal", np.array([1., .90, .80, .12], np.float32), 12, 8)
    # Its door frame: a thick arch of mother of pearl that shuts the gap between the two shells, one of gold with big pearls inside it, and a round sill over the ragged end of the floor.
    h_, H = grot(39.7); z0 = float(grond(39.7)[0]); w0, hh = float(h_[0]), float(H[0]); a = np.linspace(-.10, PI + .10, 45)
    for r_, y, dik, soort in ((w0 + .62, 39.86, .62, PAREL), (w0 + .02, 40.05, .26, GOUD)):
        boog = np.column_stack([np.cos(a) * r_, 0 * a + y, z0 + np.sign(np.sin(a)) * np.abs(np.sin(a)) ** .8 * (hh + r_ - w0)]); p.pipe(boog, dik, "parel", rgb(soort), 14)
        if soort == GOUD:
            for q in boog[3:-2:5]: p.ball((q[0], q[1] + .22, q[2]), .30, "kristal", np.array([1., .92, .84, .15], np.float32), 16, 11)
    p.box(-w0 - .1, w0 + .1, 38.25, 39.80, 20.2, 21.0, "parel", rgb(PAREL), .14)
    ro = np.linspace(0, 1, 14); a = np.linspace(0, 2 * PI, 97)[:-1]; W = np.stack([4.2 + (13. - 4.2) * ro[:, None] * (1 + .035 * np.cos(a * 16)[None]), np.broadcast_to(a, (14, 96))], 2); X = W[..., 0] * np.sin(W[..., 1]); Y = 34.6 + W[..., 0] * np.cos(W[..., 1])
    Z = 20.62 + .06 * X + .34 * np.sin(np.minimum(1, ro * 1.6) * PI / 2)[:, None] - 1.5 * ramp(ro, .72, 1.)[:, None] + .07 * np.cos(a * 32)[None] * ro[:, None]; P = np.stack([X, Y, Z], 2); vrij = (np.abs(X) < 3.05) & (Y > 28.2) & (Y < 39.3); c = np.concatenate([meng(kleur("#f7d3dc"), kleur("#bfe6e2"), .5 + .5 * np.cos(a * 16 + 3 * q)) [None] for q in ro]).reshape(-1, 3)
    i, j = np.meshgrid(np.arange(13), np.arange(96), indexing="ij"); i, j = i.ravel(), j.ravel(); q = np.stack([i * 96 + j, (i + 1) * 96 + j, (i + 1) * 96 + (j + 1) % 96, i * 96 + (j + 1) % 96], 1); T = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]]); Q = P.reshape(-1, 3); T = T[~vrij.reshape(-1)[T].all(1)]; Nq = geo.vertex_normals(Q, T)
    if Nq[:, 2].sum() < 0: T, Nq = T[:, ::-1], -Nq
    huid(p, "parel", Q, T, Nq, np.column_stack([c, np.ones(len(Q))]))
    # Between the plate and the shaft: two strips along it, and over the shaft its back, a ribbed shell, for who swims past.
    for e in (-1, 1): yy = np.linspace(28., 40.2, 26); xx = np.linspace(3.35, 5.6, 5); Q = np.array([[e * u, v, 20.66 + .06 * e * u] for v in yy for u in xx]); i, j = np.meshgrid(np.arange(25), np.arange(4), indexing="ij"); i, j = i.ravel(), j.ravel(); q = np.stack([i * 5 + j, i * 5 + j + 1, (i + 1) * 5 + j + 1, (i + 1) * 5 + j], 1); T = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]]); T = T if e > 0 else T[:, ::-1]; fn = np.cross(Q[T[:, 1]] - Q[T[:, 0]], Q[T[:, 2]] - Q[T[:, 0]]); T = T[:, ::-1] if fn[:, 2].sum() < 0 else T; huid(p, "parel", Q, T, np.tile([0, 0, 1.], (len(Q), 1)), np.tile([*kleur("#dcd8e2"), 1.], (len(Q), 1)))
    yy = np.linspace(26.5, 39.9, 40); hf, hg = grot(yy); z0 = grond(yy); a = np.linspace(-.12, PI + .12, 49); rib = 1 + .045 * np.cos(yy * 5.2); Q = np.stack([np.cos(a)[None] * (hf * rib + 1.05)[:, None], np.repeat(yy[:, None], 49, 1), z0[:, None] + np.sign(np.sin(a))[None] * np.abs(np.sin(a))[None] ** .8 * (hg * rib + 1.0)[:, None]], 2).reshape(-1, 3); i, j = np.meshgrid(np.arange(39), np.arange(48), indexing="ij"); i, j = i.ravel(), j.ravel(); q = np.stack([i * 49 + j, i * 49 + j + 1, (i + 1) * 49 + j + 1, (i + 1) * 49 + j], 1); T = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])
    buiten = Q - np.stack([0 * Q[:, 0], Q[:, 1], np.repeat(z0 + 2., 49)], 1); fn = np.cross(Q[T[:, 1]] - Q[T[:, 0]], Q[T[:, 2]] - Q[T[:, 0]]); T = T[:, ::-1] if (fn * buiten[T[:, 0]]).sum() < 0 else T; h = .5 + .5 * np.cos(yy * 5.2); c = np.repeat(meng(kleur("#e79ab8"), kleur("#fbeadc"), h), 49, 0); huid(p, "parel", Q, T, geo.vertex_normals(Q, T), np.column_stack([c, np.ones(len(Q))]))
    kx, ky, kr = KWALGAT; a = np.linspace(0, 2 * PI, 49)[:-1]; kap = lambda x, y: float(grot(y)[1][0]) * (.5 + .5 * math.sqrt(max(0, 1 - (x / float(grot(y)[0][0])) ** 2)))
    voet = np.array([[kx + kr * math.cos(b), ky + kr * math.sin(b), kap(kx + kr * math.cos(b), ky + kr * math.sin(b)) + .1] for b in a]); p.pipe(voet, .17, "parel", rgb(GOUD), 8, loop=True)
    for k in range(0, 48, 2): p.ball(tuple(voet[k] + (0, 0, -.12)), .26 if k % 4 else .2, "kristal", np.array([1., .92, .84, .15], np.float32), 14, 10)
    ro = np.linspace(0, 1, 5); Q = np.array([[x, y, kap(x, y) - .03 - .10 * math.sin(q * PI)] for q in ro for b in a for x, y in [(kx + (kr - .1 + 1.9 * q) * math.cos(b), ky + (kr - .1 + 1.9 * q) * math.sin(b))]]); i, j = np.meshgrid(np.arange(4), np.arange(48), indexing="ij"); i, j = i.ravel(), j.ravel(); q = np.stack([i * 48 + j, i * 48 + (j + 1) % 48, (i + 1) * 48 + (j + 1) % 48, (i + 1) * 48 + j], 1); T = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]]); fn = np.cross(Q[T[:, 1]] - Q[T[:, 0]], Q[T[:, 2]] - Q[T[:, 0]]); T = T[:, ::-1] if fn[:, 2].sum() > 0 else T; huid(p, "parel", Q, T, np.tile([0, 0, -1.], (len(Q), 1)), np.tile([*kleur("#f4e2ea"), 1.], (len(Q), 1)))
    u = np.linspace(0, 1, 15); S2 = np.stack([np.stack([kx + (kr + .12 * np.sin(q * 30 + a * 5)) * np.cos(a), ky + (kr + .12 * np.sin(q * 30 + a * 5)) * np.sin(a), voet[:, 2] - .15 + (20.75 - voet[:, 2]) * q], 1) for q in u]).reshape(-1, 3); i, j = np.meshgrid(np.arange(14), np.arange(48), indexing="ij"); i, j = i.ravel(), j.ravel(); q = np.stack([i * 48 + j, i * 48 + (j + 1) % 48, (i + 1) * 48 + (j + 1) % 48, (i + 1) * 48 + j], 1); T = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])
    naar = np.column_stack([kx - S2[:, 0], ky - S2[:, 1], 0 * S2[:, 0]]); fn = np.cross(S2[T[:, 1]] - S2[T[:, 0]], S2[T[:, 2]] - S2[T[:, 0]]); T = T[:, ::-1] if (fn * naar[T[:, 0]]).sum() < 0 else T
    h = .5 + .5 * np.sin(S2[:, 2] * 1.6 + np.arctan2(S2[:, 1] - ky, S2[:, 0] - kx) * 3); huid(p, "parel", S2, T, unit(naar), np.column_stack([meng(meng(kleur("#bfe6e2"), kleur("#e9c6e6"), h), kleur("#fff1d8"), .3), np.full(len(S2), .75)]))
    for q in (.33, .66, 1.): rng = np.array([[kx + (kr - .1) * math.cos(b), ky + (kr - .1) * math.sin(b), v + (20.8 - v) * q] for b, v in zip(a, voet[:, 2])]); p.pipe(rng, .10, "kristal", np.array([.45, .95, 1., .2], np.float32), 8, loop=True)
    # The throne of the sea king, empty: anybody may sit there. Its shell is behind the chest.
    q = Part(); schelp(q, 2.3, "#f7c9d8", 13, .30, "parel"); p.put(q, [(0, -14.9, 1.3)], R=rotz(PI / 2)); p.lathe([(3.2, 0), (3.2, .35), (3.0, .42), (0, .42)], "parel", rgb(PAREL), 40, (0, -13.6, 0)); p.lathe([(2.3, .42), (2.3, .78), (2.1, .85), (0, .85)], "parel", rgb("#f7c9a8"), 40, (0, -13.8, 0)); return p


def goud(i):
    """A heap of treasure: a soft hill of coins, exactly the one he walks on, with things that stick out of it."""
    r, H = BERG[i][2], BERG[i][3]; g = np.random.default_rng(110 + i); p = Part(); n = Ruis(111 + i); a = np.linspace(0, 2 * PI, 65)[:-1]; t = np.linspace(0, 1, 26); z = H * (1 - sm(t)); P = np.stack([np.outer(t * r, np.cos(a)), np.outer(t * r, np.sin(a)), np.repeat(z[:, None], 64, 1)], 2); C = np.zeros((25, 64, 4), np.float32); C[...] = rgb("#d99a22"); C[..., :3] *= g.uniform(.90, 1.04, (25, 64, 1)); p.sheet(P + (0, 0, -.03), "goud", C, None, True, False, True, flip=False)
    m = 900; tt = np.sqrt(g.uniform(0, 1., m)) * .99; aa = g.uniform(0, 2 * PI, m); zz = H * (1 - sm(tt)); dz = -H * 6 * tt * (1 - tt) / r; nn = unit(np.column_stack([-dz * np.cos(aa), -dz * np.sin(aa), np.ones(m)]) + g.normal(size=(m, 3)) * .32); at = np.column_stack([tt * r * np.cos(aa), tt * r * np.sin(aa), zz + .012]); rr = g.uniform(.085, .14, m); d = nn * .022; kl = np.array([rgb(q) for q in ("#f7c23a", "#ffd75e", "#e8a82a", "#f1e6cc")])[g.choice(4, m, p=(.45, .3, .18, .07))]; p.cyls(at - d * .5, at + d * .5, rr, "goud", kl, 10)
    kl = ("#e5203a", "#2a6df0", "#18a862", "#a53cf0", "#ffffff")
    for _ in range(26): tt = g.uniform(.05, .9); a_ = g.uniform(0, 6.28); z_ = H * (1 - float(sm(tt))); kristal(p, (tt * r * math.cos(a_), tt * r * math.sin(a_), z_ - .02), unit(g.normal(size=3) + (0, 0, 1.6)), g.uniform(.12, .26), g.uniform(.06, .11), kl[int(g.integers(5))], "kristal", 6, int(g.integers(9999)), .25, .5)
    def bij(f, tt, a_, kant=.35, s=1.): q = Part(); f(q); z_ = H * (1 - float(sm(tt))); p.put(q, [(tt * r * math.cos(a_), tt * r * math.sin(a_), z_ - .04)], R=rotz(g.uniform(0, 6)) @ rotx(kant), scale=s)
    G = rgb("#f7c23a")
    def kroon(q): q.lathe([(.30, 0), (.32, .02), (.32, .14), (.30, .16)], "goud", G, 28); [q.cyl((.31 * math.cos(b), .31 * math.sin(b), .14), (.35 * math.cos(b), .35 * math.sin(b), .36), .05, "goud", G, 6, r2=.012) or q.ball((.355 * math.cos(b), .355 * math.sin(b), .38), .035, "kristal", np.array([*kleur(kl[k % 4]), .7], np.float32), 8, 6) for k, b in enumerate(np.arange(8) * PI / 4)]
    def beker(q): q.lathe([(.16, 0), (.17, .02), (.04, .06), (.035, .24), (.07, .28), (.16, .38), (.18, .54), (.165, .54), (.14, .40), (0, .31)], "goud", G, 22)
    def kan(q): q.lathe([(.13, 0), (.24, .16), (.27, .34), (.19, .54), (.09, .66), (.09, .78), (.14, .86), (.12, .86), (.07, .78)], "goud", G, 22); q.pipe(np.array([[.09, 0, .76], [.28, 0, .74], [.33, 0, .55], [.24, 0, .40]]), .022, "goud", G, 7)
    def zwaard(q): q.box(-.03, .03, -.008, .008, .10, 1.05, "metaal", rgb("#e6ecef"), .004); q.box(-.16, .16, -.025, .025, .06, .10, "goud", G, .01); q.cyl((0, 0, -.12), (0, 0, .06), .024, "stof", rgb("#a02a2a"), 8); q.ball((0, 0, -.15), .04, "kristal", np.array([.9, .1, .2, .7], np.float32), 8, 6)
    def eend(q): f = geo.Field(); w = lambda *v: np.array(v, float); f.ell(w(0, 0, .16), w(.24, .17, .15), k=.03); f.ell(w(.14, 0, .36), w(.12, .11, .11), k=.04); f.tube([w(-.2, 0, .2), w(-.29, 0, .30)], [.07, .02], k=.04); V, T, N, o = klei(f, .02, 900, 1.); huid(q, "verf", V, T, N, np.column_stack([np.tile(kleur("#ffd21f"), (len(V), 1)), np.ones(len(V))])); q.ball((.27, 0, .34), .05, "verf", rgb("#f0812a"), 10, 6); [q.ball((.22, e * .075, .40), .018, "verf", rgb("#1c1310"), 8, 5) for e in (-1, 1)]
    for f, tt, b, kant in (((kroon, .12, 0., .3), (beker, .5, 1., 1.2), (kan, .62, 2.6, .5), (zwaard, .3, 4., .35), (eend, .05, 0, .1)), ((kan, .15, .4, .3), (kroon, .55, 2.2, .7), (beker, .4, 4.2, .4), (beker, .7, 5.2, 1.4)), ((zwaard, .1, .2, .2), (beker, .35, 1.6, .3), (kroon, .45, 3.6, .5), (kan, .6, 5., 1.3), (beker, .72, 2.6, 1.3)))[i]: bij(f, tt, b, kant, 1.25)
    return p


def kist(deksel=False):
    """The chest before the throne: x away from the wall is y+ in the hall, so it is built looking along y. Its lid turns at the origin of the lid (behind, z .82)."""
    p = Part(); hout = ("#8a5630", "#7a4a28", "#96603a")
    if not deksel:
        for k in range(4): p.boxes([[-.95, .95, y0, y1, .02 + .20 * k, .21 + .20 * k] for y0, y1 in ((-.55, -.48), (.48, .55))] + [[x0, x1, -.5, .5, .02 + .20 * k, .21 + .20 * k] for x0, x1 in ((-.95, -.88), (.88, .95))], "hout", rgb(hout[k % 3]), .012)
        p.box(-.9, .9, -.5, .5, .0, .06, "hout", rgb(hout[0]), .01)
        for x in (-.80, 0, .80): p.boxes([[x - .07, x + .07, y - .02, y + .02, 0, .84] for y in (-.56, .56)], "goud", rgb("#e8b23a"), .01)
        p.box(-.14, .14, .55, .61, .50, .84, "goud", rgb("#f7c23a"), .02); p.ball((0, .61, .68), .04, "metaal", rgb("#33383d"), 8, 6); g = np.random.default_rng(120); m = 170; at = np.column_stack([g.uniform(-.82, .82, m), g.uniform(-.42, .42, m), np.zeros(m)]); at[:, 2] = .70 + .16 * np.cos(at[:, 0] * 1.7) * np.cos(at[:, 1] * 3.2); nn = unit(g.normal(size=(m, 3)) * .5 + (0, 0, 1.)); p.cyls(at - nn * .011, at + nn * .011, g.uniform(.07, .11, m), "goud", rgb("#ffcf45"), 10); p.box(-.86, .86, -.46, .46, .4, .72, "goud", rgb("#d99a22"), .02)
        for k in range(12): kristal(p, (g.uniform(-.7, .7), g.uniform(-.35, .35), .84), unit(g.normal(size=3) + (0, 0, 2)), .2, .08, ("#e5203a", "#2a6df0", "#18a862", "#a53cf0")[k % 4], "kristal", 6, k, .2, .5)
    else:
        t = np.linspace(0, PI, 11); R = np.array([[math.cos(a) * .55 + .55, math.sin(a) * .42] for a in t])
        for i in range(10): a, b = R[i], R[i + 1]; P = np.array([[x, q[0], q[1]] for x in (-.95, .95) for q in (a, b)]); k = rgb(hout[i % 3]); p.add("hout", P, [[0, 1, 3], [0, 3, 2]], None, None, k); p.add("hout", P * (.96, 1, 1) - (0, 0, .05), [[0, 3, 1], [0, 2, 3]], None, None, k)
        for e in (-1, 1): P = np.concatenate([[[e * .95, .55, 0]], [[e * .95, q[0], q[1]] for q in R]]); T = np.array([[0, i, i + 1] for i in range(1, 11)]); p.add("hout", P, T, None, None, rgb(hout[1])); p.add("hout", P, T[:, ::-1], None, None, rgb(hout[1]))
        for x in (-.80, 0, .80): p.sweep(np.array([[x, q[0], q[1] + .012] for q in R]), np.array([(-.07, -.01), (.07, -.01), (.07, .025), (-.07, .025)]), "goud", rgb("#e8b23a"), up=np.tile([0, 0, 1.], (11, 1))) if False else p.pipe(np.array([[x, q[0], q[1]] for q in R]), .06, "goud", rgb("#e8b23a"), 6)
        p.box(-.10, .10, 1.10, 1.15, -.18, .10, "goud", rgb("#f7c23a"), .02)
    return p


def kwal():
    """The bell of the great jellyfish, 5 m across, its rim at z 0: shines from inside, thin at the edge, four rings of light in it. He rides on top, at z 2.1."""
    p = Part(); a = np.linspace(0, 2 * PI, 73)[:-1]; t = np.linspace(0, 1, 15); lob = 1 + .035 * np.cos(a * 12); r = 2.5 * np.sin(t * PI / 2) ** .8; z = 2.1 * np.cos(t * PI / 2) ** .75; P = np.stack([np.outer(r, np.cos(a)) * (1 + (lob - 1) * t[:, None] ** 3), np.outer(r, np.sin(a)) * (1 + (lob - 1) * t[:, None] ** 3), z[:, None] - .18 * (np.cos(a * 12) * .5 + .5)[None] * t[:, None] ** 6], 2); C = np.zeros((14, 72, 4), np.float32); s = (t[:-1, None] + t[1:, None]) / 2; kl = meng(kleur("#ff9ae0"), kleur("#7fb6ff"), np.repeat(s, 72, 1).ravel()).reshape(14, 72, 3); str_ = (np.cos(a * 12) > .55)[None] * (s > .35); kl = np.where(str_[..., None], np.clip(kl * 1.25 + .12, 0, 1), kl); C[..., :3] = kl; C[..., 3] = np.clip(.40 - .28 * str_, 0, 1); p.sheet(P, "kwal", C, None, True, False, True, flip=False)
    for k in range(4): b = k * PI / 2 + .5; q = np.linspace(0, 2 * PI, 17)[:-1]; p.pipe(np.column_stack([.95 * math.cos(b) + .42 * np.cos(q), .95 * math.sin(b) + .42 * np.sin(q), 1.35 + 0 * q]), .10, "kwal", np.array([1., .85, .5, .0], np.float32), 8, loop=True)
    p.lathe([(0, 2.02), (.44, 2.05), (.50, 2.10), (.44, 2.14), (0, 2.12)], "kwal", np.array([1., .75, .9, .3], np.float32), 24); return p


def kwalarm(i):
    """Its arms, hanging from the rim (z 0) down: 0 four broad ones in the middle that curl like ribbons, 1 the thin threads at the edge."""
    p = Part(); g = np.random.default_rng(130 + i)
    if i == 0:
        for k in range(4):
            b = k * PI / 2 + .3; t = np.linspace(0, 1, 26); m = np.column_stack([math.cos(b) * .6 + .28 * np.sin(t * 9 + k) * t, math.sin(b) * .6 + .28 * np.cos(t * 8 + k) * t, .9 - 5.6 * t]); w = .34 * (1 - t) + .06; d = np.column_stack([np.cos(b + t * 6), np.sin(b + t * 6), 0 * t]); P = np.stack([m - d * w[:, None], m, m + d * w[:, None]], 1); P[:, 0, 2] += .10 * np.sin(t * 60); P[:, 2, 2] -= .10 * np.sin(t * 60); C = np.zeros((25, 2, 4), np.float32); C[..., :3] = meng(kleur("#ffb0e6"), kleur("#ffffff"), np.repeat(t[:-1, None], 2, 1).ravel()).reshape(25, 2, 3); C[..., 3] = .4; p.sheet(P, "kwal", C, two=True)
    else:
        for k in range(24): b = k * PI / 12; l = g.uniform(4.2, 8.5); t = np.linspace(0, 1, 16); r = 2.42 - .35 * t; p.sweep(np.column_stack([np.cos(b + .12 * np.sin(t * 7 + k)) * r, np.sin(b + .12 * np.sin(t * 7 + k)) * r, -l * t]), np.stack([np.cos(np.arange(5) * 1.2566), np.sin(np.arange(5) * 1.2566)], 1) * .035, "kwal", np.array([.62, .82, 1., .30], np.float32), True, False, False, hard=90, scale=1 - .75 * t)
    return p


def bel():
    """The bubble, radius 1."""
    p = Part(); p.ball((0, 0, 0), 1., "bel", rgb("#ffffff"), 40, 24); return p


def maak():
    return dict(Stad0=huis, Stad1=toren, Stad2=boogpoot, Stad3=zuil, Stad4=inktvis, Stad5=schip, Stad6=zuillangs, Stad7=paleis, ZuilStuk=lambda: zuil(True), Boogtop=boogtop, Parelpoort=parelpoort, Lichtvis=lichtvis, SchatZaal=schatzaal, Goud0=lambda: goud(0), Goud1=lambda: goud(1), Goud2=lambda: goud(2), Kist=kist, KistDeksel=lambda: kist(True), Kwal=kwal, KwalArm0=lambda: kwalarm(0), KwalArm1=lambda: kwalarm(1), Bel=bel)
