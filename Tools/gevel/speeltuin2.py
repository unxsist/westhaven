"""Five more play gardens (see speeltuin.py): the boot of a giant, a snail, a kitchen garden with a watering can to climb, a train of blocks, a castle of sand."""
from speeltuin import *
from bouw import words
from blokken import bij


# ------------------------------------------------------------------ what they share
def schijf(g, cx, cy, r, top, low=0., deck=True, n=7):
    """A round floor or a round block as strips."""
    for k in range(n):
        a, b = -r + 2 * r * k / n, -r + 2 * r * (k + 1) / n
        h = math.sqrt(max(.01, r * r - ((a + b) / 2) ** 2))
        g.doos(float(cx - h), float(cx + h), float(cy + a), float(cy + b), top, low, deck)


def ring(g, cx, cy, r, top, low=0., open_=(), n=24, dik=.13, deck=False):
    """A round wall as boxes; open_: (from, to) in radians, where one can go through."""
    L = 2 * PI * r / n
    for k in range(n):
        a = (k + .5) / n * 2 * PI
        if any((a - a0) % (2 * PI) <= (a1 - a0) % (2 * PI) for a0, a1 in open_):
            continue
        hx, hy = abs(math.sin(a)) * L / 2 + abs(math.cos(a)) * dik, abs(math.cos(a)) * L / 2 + abs(math.sin(a)) * dik
        x, y = cx + r * math.cos(a), cy + r * math.sin(a)
        g.doos(float(x - hx), float(x + hx), float(y - hy), float(y + hy), top, low, deck)


def rondtrap(g, cx, cy, r, a0, a1, z0, z1, n, breed, col=("#ffc52e", "#ff9a3f"), rail=ROOD, paal_=WIT, kant=1, mat="gloss", vloer=0.):
    """Stairs that go round something, on brackets, with a railing on the outside (kant 1) and posts to the ground (or to vloer)."""
    p = g.p
    A = np.linspace(a0, a1, 40)
    P = np.column_stack([cx + r * np.cos(A), cy + r * np.sin(A), np.linspace(z0, z1, 40)])
    T = treetjes(g, P, n, breed, col, .09, mat, False)
    R_ = r + kant * (breed / 2 - .04)
    B = np.linspace(a0, a1, n * 2)
    Z = np.linspace(z0, z1, n * 2)
    p.pipe([(cx + R_ * math.cos(a), cy + R_ * math.sin(a), z + .92) for a, z in zip(B, Z)], .05, "gloss", rail, 8)
    p.pipe([(cx + R_ * math.cos(a), cy + R_ * math.sin(a), z + .48) for a, z in zip(B, Z)], .03, "gloss", rail, 6)
    p.pipe([(cx + (r + kant * breed * .28) * math.cos(a), cy + (r + kant * breed * .28) * math.sin(a), z - .20) for a, z in zip(B, Z)], .07, "gloss", rail, 8)
    for k, (x, y, z, yaw) in enumerate(T):
        a = a0 + (a1 - a0) * (k + .5) / n
        x, y = cx + R_ * math.cos(a), cy + R_ * math.sin(a)
        p.cyl((x, y, z - .08 if k % 4 else vloer + .04), (x, y, z + .90), .042 if k % 4 else .06, "gloss", paal_, 8)
        if k % 4 == 0:
            p.ball((x, y, z + .98), .085, "gloss", rail, 10, 7)
        g.doos(float(x - .07), float(x + .07), float(y - .07), float(y + .07), z + .92, vloer if k % 4 == 0 else z - .1)
        if .5 < z - T[0][2] < 1.9:                          # nobody creeps in where he cannot stand
            xx, yy = float(cx + (r - .1 * kant) * math.cos(a)), float(cy + (r - .1 * kant) * math.sin(a))
            g.doos(xx - .42, xx + .42, yy - .42, yy + .42, z - .30, vloer)
    return T


def rondraam(p, c, a, z, r, wit=WIT, licht=.45):
    """A round window in a round wall: c the middle of the tower, a which way, r the window."""
    q = Part()
    t = np.linspace(0, 2 * PI, 25)[:-1]
    upright(q, np.column_stack([r * np.cos(t), r * np.sin(t)]), (), .02, .02, "glowpaint", rgb("#ffdc98", .5))
    q.pipe([(r * math.cos(v), .04, r * math.sin(v)) for v in t], .07, "gloss", wit, 8, loop=True)
    q.box(-r, r, .02, .06, -.025, .025, "gloss", wit, 0), q.box(-.025, .025, .02, .06, -r, r, "gloss", wit, 0)
    p.put(q, [(*c, z)], a - PI / 2)


def deurtje(p, g, x, y, w, h, col, yaw=0.):
    """A small round-topped door that is always shut, with a lamp beside it."""
    q = Part()
    b = [(w / 2 * math.cos(t), h - w / 2 + w / 2 * math.sin(t)) for t in np.linspace(0, PI, 13)]
    o = np.array([(w / 2, 0)] + b + [(-w / 2, 0)])
    upright(q, o * [1.18, 1.] + [0, .0], (), .0, .10, "gloss", WIT), upright(q, o * [.98, .96], (), .06, .08, "wood", col)
    for k in range(-1, 2):
        q.box(k * w * .28 - .012, k * w * .28 + .012, .055, .07, .05, h - w * .28, "wood", tone(col, .7), 0)
    q.ball((w * .32, .11, h * .45), .06, "gloss", GEEL, 10, 7), q.pipe([(.15 * math.cos(t), .075, h * .74 + .15 * math.sin(t)) for t in np.arange(16) * PI / 8], .03, "gloss", WIT, 6, loop=True)
    p.put(q, [(x, y, .05)], yaw)


def plas(p, x, y, rx, ry, seed=0.):
    a = np.arange(28) * PI / 14
    r = 1 + .10 * np.sin(3 * a + seed) + .06 * np.sin(5 * a)
    p.plate(np.column_stack([x + rx * r * np.cos(a), y + ry * r * np.sin(a)]), (), .062, .012, "gloss", "#6fc4ea")


# ------------------------------------------------------------------ 8: the boot of a giant (a small garden)
def hoflaars():
    R = 8.6
    g = perk("HofLaars", R, 1511, "#79b848", steen="#c9bfae", bloemen=("#ffffff", "#ffd23f", "#ff6f8f"))
    p, rng = g.p, g.rng
    S, zt, geel, dg = np.array([-1.9, -9.3]), 4.30, "#ffc52e", "#e09a1c"
    # the shaft, with a lining and a floor below its edge
    p.lathe([(1.74, .30), (1.70, 1.2), (1.64, 2.5), (1.72, 3.7), (1.86, 4.30), (2.0, 4.50), (2.02, 4.62), (1.92, 4.68), (1.80, 4.62), (1.78, zt)], "gloss", geel, 48, (*S, 0), 50)
    p.lathe([(1.80, zt + .01), (0, zt + .01)], "wood", "#d8a868", 40, (*S, 0)), p.lathe([(1.79, 3.62), (1.83, 3.66), (1.90, 3.98), (1.86, 4.04)], "gloss", ROOD, 48, (*S, 0), 50)
    schijf(g, *S, 1.80, zt, 0.)
    # the foot runs to the right: sections across it
    X = np.linspace(-1.72, 5.05, 44)
    U = [-1.72, -1.2, 0, 1.4, 2.2, 3.2, 4.1, 4.75, 5.05]
    H = np.interp(X, U, [1.6, 2.2, 2.6, 2.55, 2.05, 1.72, 1.62, 1.05, .42])
    H = np.convolve(np.pad(H, 2, mode="edge"), [.1, .2, .4, .2, .1], "valid")
    W = np.interp(X, U, [.35, 1.25, 1.66, 1.45, 1.36, 1.62, 1.62, 1.05, .25])
    W = np.convolve(np.pad(W, 2, mode="edge"), [.1, .2, .4, .2, .1], "valid")
    X, H, W = np.append(X, [X[-1] + .10, X[-1] + .14]), np.append(H, [.36, .27]), np.append(W, [.62 * W[-1], .01])      # the toe is closed
    T = np.linspace(0, PI, 25)
    s = lambda v, e: np.sign(v) * np.abs(v) ** e
    G = np.array([np.column_stack([np.full(len(T), S[0] + x), S[1] + w * s(np.cos(T), .78), .26 + (h - .26) * s(np.sin(T), .80)]) for x, h, w in zip(X, H, W)])
    p.sheet(G, "gloss", geel, flip=True)
    zool = np.vstack([np.column_stack([S[0] + X, S[1] - W - .10]), np.column_stack([S[0] + X, S[1] + W + .10])[::-1]])
    p.plate(zool, (), .34, .30, "rubber", "#5a3a28")
    for x in np.arange(-1.3, 4.9, .42):                    # the ribs of the sole
        w = float(np.interp(x, X, W)) + .13
        p.box(S[0] + x - .09, S[0] + x + .09, S[1] - w, S[1] + w, .04, .26, "rubber", "#4a2f20", .02)
    p.pipe(curve([(S[0] + 3.35, S[1] - 1.55, .40), (S[0] + 3.0, S[1] - 1.1, 1.52), (S[0] + 2.9, S[1], 1.86), (S[0] + 3.0, S[1] + 1.1, 1.52), (S[0] + 3.35, S[1] + 1.55, .40)], 30), .07, "gloss", dg, 8)
    for a, b in zip(range(8), range(1, 9)):                # what of it carries or stops him
        x0, x1 = -1.75 + a * .85, -1.75 + b * .85
        m = (x0 + x1) / 2
        w, h = float(np.interp(m, X, W)), float(np.interp(m, X, H))
        if m > 1.7:
            g.doos(S[0] + x0, S[0] + x1, S[1] - w * .86, S[1] + w * .86, h * .96, 0., True)
    # a patch with a smile, loops at the top, round windows, the door
    q = Part()
    q.plate(cirkel(0, 0, .46, 26), (), .05, .06, "gloss", ROOD), q.plate(cirkel(0, 0, .38, 26), (), .07, .05, "gloss", "#ffe27a")
    for e in (-1, 1):
        ell(q, (e * .13, .10, .08), (.05, .075, .03), "#3a2a20", "gloss", 10, 6)
    q.pipe([(.20 * math.cos(t), -.02 + .20 * math.sin(t), .085) for t in np.linspace(PI * 1.15, PI * 1.85, 10)], .026, "gloss", "#3a2a20", 6)
    p.put(q, [(S[0] + 4.0, S[1] + 1.36, 1.02)], R=rotx(-PI / 2 + .42))
    for e in (-1, 1):
        p.pipe(curve([(S[0] - .1 + e * .26, S[1] - 1.98, 4.45), (S[0] - .1 + e * .24, S[1] - 2.18, 5.0), (S[0] - .1, S[1] - 2.22, 5.22)], 10), .06, "gloss", ROOD, 8)
    deurtje(p, g, S[0], S[1] + 1.70, 1.05, 2.05, ROOD), g.lamp(S[0] + .9, S[1] + 2.2, 2.0, 120., "#ffd9a0")
    p.ball((S[0] + .92, S[1] + 1.78, 2.02), .13, "glow", rgb("#ffd9a0", .4), 12, 8), p.cyl((S[0] + .9, S[1] + 1.45, 2.02), (S[0] + .92, S[1] + 1.78, 2.02), .03, "gloss", "#5a4a3a", 6)
    p.box(S[0] - .75, S[0] + .75, S[1] + 1.70, S[1] + 2.45, .0, .10, "stone", "#c9bfae", .03)
    for a, z, r in ((PI * .5, 2.86, .30), (PI * .84, 2.2, .34), (PI * 1.2, 2.5, .34), (PI * .62, 1.25, .0)):
        if r:
            rondraam(p, (S[0] + 1.64 * math.cos(a), S[1] + 1.64 * math.sin(a)), a, z, r)
    # the stairs go round behind it, over the door, to the edge
    rondtrap(g, *S, 2.62, math.radians(-38), math.radians(-38 - 288), .05, 4.52, 28, 1.24, (GEEL, ORANJE), ROOD, WIT)
    a_ = math.radians(-332)
    c = S + 2.06 * np.array([math.cos(a_), math.sin(a_)])
    p.put(Part().box(-.62, .62, -.55, .55, -.10, 0, "gloss", ORANJE, .03), [(*c, 4.60)], a_ - PI / 2), g.doos(c[0] - .55, c[0] + .55, c[1] - .52, c[1] + .52, 4.60, 4.3, True)
    # a railing on the edge, open at the stairs and at the slide
    for a0, a1 in ((56, 330),):
        A = np.radians(np.linspace(a0, a1, 40))
        for h, r in ((.98, .05), (.55, .03)):
            p.pipe([(S[0] + 1.90 * math.cos(a), S[1] + 1.90 * math.sin(a), 4.55 + h) for a in A], r, "gloss", ROOD, 8)
        for a in np.radians(np.linspace(a0, a1, 12)):
            p.cyl((S[0] + 1.90 * math.cos(a), S[1] + 1.90 * math.sin(a), 4.6), (S[0] + 1.90 * math.cos(a), S[1] + 1.90 * math.sin(a), 5.55), .05, "gloss", WIT, 8), p.ball((S[0] + 1.90 * math.cos(a), S[1] + 1.90 * math.sin(a), 5.60), .085, "gloss", ROOD, 10, 7)
    ring(g, *S, 1.84, 5.5, 4.72, [(math.radians(-34), math.radians(60))], 40, .07)
    # the slide: over the instep and the toes
    l = np.array(buig([(S[0] + 1.30, S[1] - .25, 4.70), (S[0] + 2.0, S[1] - .25, 4.66), (S[0] + 3.0, S[1] - .15, 3.72), (S[0] + 4.1, S[1] + .1, 2.62), (S[0] + 5.2, S[1] + .8, 1.68), (S[0] + 6.05, S[1] + 2.1, .92), (S[0] + 6.25, S[1] + 3.6, .46), (S[0] + 6.05, S[1] + 4.7, .36)], 100))
    l[:, 2] = np.minimum.accumulate(l[:, 2] - np.arange(100) * 1e-4)
    goot(p, l, .56, "#2f9fd8", WIT, grond=lambda x, y: .05 if x > S[0] + 5.2 else 9.), glij(g, l, 26)
    # puddles, an umbrella that blew over, a frog that jumps, ducklings
    plas(p, 4.6, -2.7, 1.3, .8, .4), plas(p, -4.9, -3.6, 1.1, .75, 2.), plas(p, 2.6, -14.7, 1.35, .85, 1.)
    q = Part()
    A = np.linspace(0, 2 * PI, 17)
    for k in range(8):
        P = np.array([[(r * math.cos(t), r * math.sin(t), z) for t in np.linspace(A[2 * k], A[2 * k + 2], 4)] for r, z in ((1.35, 0), (1.05, .42), (.55, .68), (.02, .78))])
        q.sheet(P, "fabric", (ROOD, WIT)[k % 2], None, True, two=True)
    q.cyl((0, 0, -.75), (0, 0, .92), .035, "gloss", "#5a4a3a", 8), q.pipe(curve([(0, 0, -.75), (0, .02, -.95), (.12, .02, -1.02), (.22, .02, -.9)], 9), .045, "gloss", GEEL, 8)
    p.put(q, [(-5.2, -13.2, .95)], R=rotx(1.05) @ rotz(.5)), g.doos(-6.2, -4.3, -14.0, -12.5, 1.3)
    from bezoek import eend
    try:
        e_ = eend()
        e_ = e_[0] if isinstance(e_, tuple) else e_
        p.put(e_, [(4.2, -2.5, .06), (4.9, -3.0, .06), (5.3, -2.4, .06)], np.array([.6, 1.4, -.4]), np.array([1., .7, .7]))
    except Exception:
        pass
    g.speel("Pump", 5.4, -13.2, .05, -.6, .9, 0), g.speel("Honk", 2.2, -3.6, .05, 0., 1., 4)
    padje(p, [(0, -.6), (-.9, -3.4), (-1.6, -6.4)], 2, "#e8dcc8", rng)
    lantaarn(g, -2.6, -2.2, col="#2f7fd0"), lantaarn(g, 4.9, -15.2, col="#2f7fd0")
    g.lamp(S[0], S[1], 6.2, 200., "#ffd9a0"), g.lamp(4.0, -6.0, 2.2, 120., "#ffe0b0")
    g.top = (float(S[0]) - .3, float(S[1]), zt, 0.)
    g.mens(1, 4.1, -3.9, (4.6, -2.7), "Hop"), g.mens(0, 1.0, -2.2, (-1.9, -9.), "Photo")
    g.bek("Frogs", 4.6, -2.7, .10), g.bek("Frogs", -4.9, -3.6, .10), g.bek("Frogs", 2.6, -14.7, .10)
    return g.klaar()


# ------------------------------------------------------------------ 9: a snail with a painted shell (a small garden)
def hofslak():
    R = 8.6
    g = perk("HofSlak", R, 1512, "#8ac452", steen="#d8cab0", bloemen=("#b07ae0", "#ffffff", "#ffd23f"))
    p, rng = g.p, g.rng
    C, huid_, zd = np.array([.9, -9.4]), "#ffb58a", 3.72
    # its foot: along the ground, up into the neck, the head to the left with its eyes on stalks
    pts = [(C[0] + 5.6, C[1] - .1, .12), (C[0] + 4.0, C[1] - .05, .34), (C[0] + 2.2, C[1], .62), (C[0], C[1], .80), (C[0] - 2.2, C[1] + .10, .86), (C[0] - 3.5, C[1] + .75, 1.10), (C[0] - 4.1, C[1] + 1.65, 1.80)]
    l, r, zij, _ = lijf(p, pts, [.12, .42, .74, .95, .95, .86, .84], huid_, n=70, seg=26, buik="#ffe3c8", plat=.92)
    K, kop = np.zeros(3), Part()
    ell(kop, tuple(K), (.98, .92, .88), huid_, "gloss", 28, 16)
    for e in (-1, 1):
        a = K + [-.10, e * .45, .60]
        b = K + [-.45, e * .80, 1.65]
        kop.pipe(curve([tuple(a), tuple((a + b) / 2 + [.10, 0, 0]), tuple(b)], 12), .13, "gloss", huid_, 12), oog(kop, *(b + [0, 0, .20]), .30, PI / 2 + e * -.35, (0, .0), "#3f9f5a")
        ell(kop, tuple(K + [-.62, e * .58, .04]), (.18, .16, .13), "#ff7f7a", "gloss", 12, 7)
        c = K + [-.78, e * .34, -.38]
        kop.pipe(curve([tuple(c), tuple(c + [-.28, e * .12, -.12])], 5), .07, "gloss", huid_, 8), kop.ball(tuple(c + [-.30, e * .13, -.13]), .10, "gloss", "#ff9a7a", 10, 7)
    kop.pipe([tuple(K + [-.55 - .43 * math.cos(t), .52 * math.sin(t), -.14 - .16 * math.cos(t)]) for t in np.linspace(-1.1, 1.1, 14)], .045, "gloss", "#b0503a", 8)
    p.put(kop, [tuple(np.array(l[-1]) + [-.12, .22, .30])], -.80)
    for x0, x1, h, w in ((1.9, 3.2, .95, .55), (3.2, 4.6, .55, .4), (-3.1, -1.9, 1.75, .75)):
        g.doos(C[0] + x0, C[0] + x1, C[1] - w, C[1] + w, h, 0., True)
    for x0, x1, y0, y1, h in ((-4.2, -2.9, -.2, 1.3, 2.0), (-5.0, -3.3, .9, 2.7, 2.85)):
        g.doos(C[0] + x0, C[0] + x1, C[1] + y0, C[1] + y1, h, 0., True)
    # the shell: a thick snake rolled up, painted in rings, standing on its edge
    n = 130
    u = np.linspace(0, 1, n)
    th = -PI * .62 + u * 2.35 * 2 * PI
    ro = 1.62 * (1 - u) ** .92 + .05
    dk = .98 * (1 - u) ** .80 + .16
    kleuren = [ROOD, ORANJE, GEEL, GROEN, "#2fa8d8", "#8f5fd0", ROZE]
    for e, f in ((0, 1.),):
        P = np.column_stack([C[0] + ro * np.cos(th), np.full(n, C[1]) + 0 * u, 2.12 + ro * np.sin(th)])
        t = unit(np.gradient(P, axis=0))
        zj = np.tile([0., 1., 0.], (n, 1))
        op = np.cross(t, zj)
        a = np.arange(26) / 26 * 2 * PI
        br = 1.0 + .55 * np.minimum(1, u * 3)              # thicker across than along: the inner turns bulge out to both sides
        G = P[:, None] + op[:, None] * (np.cos(a)[None, :, None] * dk[:, None, None]) + zj[:, None] * (np.sin(a)[None, :, None] * (dk * br)[:, None, None])
        Cc = np.array([[rgb(tone(kleuren[(i // 6) % 7], 1.06 if j % 2 else 1.)) for j in range(26)] for i in range(n - 1)])
        p.sheet(G, "gloss", Cc, None, True, False, True)
    ell(p, tuple(P[-1]), (.26, .62, .26), WIT, "gloss", 16, 10)
    g.doos(C[0] - 2.0, C[0] + 2.0, C[1] - 1.0, C[1] + 1.0, 3.35, 0., True)
    # the platform on top, with a parasol of a leaf
    planken(p, C[0] - 1.45, C[0] + 1.45, C[1] - 1.2, C[1] + 1.2, zd, rng, "x"), p.box(C[0] - 1.47, C[0] + 1.47, C[1] - 1.22, C[1] + 1.22, zd - .24, zd - .07, "wood", "#8f5fd0", .03)
    g.doos(C[0] - 1.47, C[0] + 1.47, C[1] - 1.22, C[1] + 1.22, zd, zd - .4, True)
    for sx in (-1.3, 1.3):
        for sy in (-1.05, 1.05):
            p.cyl((C[0] + sx, C[1] + sy, zd - .3), (C[0] + sx * .7, C[1] + sy * .7, 2.9), .07, "gloss", GEEL, 8)
    m = np.array([C[0], C[1] - 1.05, zd])
    p.pipe(curve([tuple(m), tuple(m + [.05, 0, 1.2]), tuple(m + [.0, .4, 2.15]), tuple(m + [0, 1.05, 2.55])], 16), .07, "gloss", "#3f8f3a", 9)
    blad = [(0, -1.75), (.62, -1.35), (1.25, -.55), (1.35, .30), (.85, 1.05), (0, 1.55), (-.85, 1.05), (-1.35, .30), (-1.25, -.55), (-.62, -1.35)]
    from mural import curve as vloei
    o = np.asarray(vloei([tuple(v) for v in blad], True, 5))[:, :2]
    B_ = np.array([[(x * f, y * f, .34 - .55 * ((x * f) ** 2 + (y * f) ** 2) / 3.2) for x, y in np.vstack([o, o[:1]])] for f in (.02, .35, .7, 1.)])
    p.sheet(B_ + (m + [0, 1.05, 2.35]), "gloss", "#58b548", None, True, two=True)
    for k in range(-3, 4):
        if k:
            y0 = .28 * k
            p.pipe([tuple(m + [0, 1.05 + y0, 2.72 - .55 * y0 ** 2 / 3.2]), tuple(m + [.9 * (1 if k > 0 else 1), 1.05 + y0 + .35, 2.72 - .55 * (.81 + (y0 + .35) ** 2) / 3.2])], .025, "gloss", "#8fdc6a", 6)
            p.pipe([tuple(m + [0, 1.05 + y0, 2.72 - .55 * y0 ** 2 / 3.2]), tuple(m + [-.9, 1.05 + y0 + .35, 2.72 - .55 * (.81 + (y0 + .35) ** 2) / 3.2])], .025, "gloss", "#8fdc6a", 6)
    g.doos(m[0] - .12, m[0] + .12, m[1] - .12, m[1] + .12, zd + 2., zd)
    hekje(g, [(C[0] - 1.36, C[1] + .62), (C[0] - 1.36, C[1] + 1.12), (C[0] + 1.36, C[1] + 1.12), (C[0] + 1.36, C[1] + .72)], zd, .85, WIT, GEEL, .9), hekje(g, [(C[0] - 1.36, C[1] - .62), (C[0] - 1.36, C[1] - 1.12), (C[0] + 1.36, C[1] - 1.12), (C[0] + 1.36, C[1] - .72)], zd, .85, WIT, GEEL, .9)
    # steps over its tail
    n = 21
    x0, x1 = C[0] + 6.25, C[0] + 1.44
    for k in range(n):
        x = x0 + (x1 - x0) * (k + .5) / n
        z = .05 + (zd - .05) * (k + 1) / n
        p.box(x - .125, x + .125, C[1] - .62, C[1] + .62, z - .08, z, "gloss", kleuren[k % 7], .02), g.doos(x - .13, x + .13, C[1] - .66, C[1] + .66, z, z - .3 if z > 1.9 else 0., True)
    for e in (-.66, .66):
        p.cyl((x0, C[1] + e, .05), (x1, C[1] + e, zd - .12), .06, "gloss", WIT, 8), p.cyl((x0, C[1] + e, .98), (x1, C[1] + e, zd + .86), .045, "gloss", GEEL, 8)
        for k in (0, 7, 14, 21):
            x, z = x0 + (x1 - x0) * k / n, .05 + (zd - .05) * k / n
            p.cyl((x, C[1] + e, .05), (x, C[1] + e, z + .92), .045, "gloss", WIT, 8)
    # the slide: along its neck, between its eyes would be too narrow: beside its cheek and round to the street
    l = np.array(buig([(C[0] - 1.25, C[1] - .1, zd + .03), (C[0] - 1.9, C[1] - .15, zd - .02), (C[0] - 2.9, C[1] - .85, 3.02), (C[0] - 3.7, C[1] - 2.0, 2.16), (C[0] - 3.6, C[1] - 3.5, 1.36), (C[0] - 2.4, C[1] - 4.6, .78), (C[0] - .9, C[1] - 5.0, .42), (C[0] + .3, C[1] - 5.0, .36)], 100))
    l[:, 2] = np.minimum.accumulate(l[:, 2] - np.arange(100) * 1e-4)
    goot(p, l, .55, "#8f5fd0", GEEL, grond=lambda x, y: .05 if y < C[1] - 1.9 else 9.), glij(g, l, 26)
    # silver of its trail, lettuce, a ladybird
    for k in range(26):
        a = k / 25
        ell(p, (C[0] + 5.9 + .9 * a, C[1] - .3 - 3.9 * a + .5 * math.sin(a * 9), .058), (.20, .16, .012), "#dff4ff", "gloss", 12, 4)
    for x, y, s_ in ((-6.2, -6.6, 1.), (-5.0, -5.2, .8), (-6.6, -5.0, .7)):
        for k in range(16):
            a, h = k * 2.4, .16 + .05 * (k % 4)
            ell(p, (x + (.12 + .035 * k) * s_ * math.cos(a), y + (.12 + .035 * k) * s_ * math.sin(a), .05 + h * s_ * (1.9 - k * .06)), (.34 * s_, .27 * s_, .10), ("#8fd85a", "#6fc24a", "#b4e87a")[k % 3], "gloss", 12, 6, R=rotz(a) @ rotx(.0) @ np.array([[math.cos(.7), 0, -math.sin(.7)], [0, 1, 0], [math.sin(.7), 0, math.cos(.7)]]))
        g.doos(x - .6 * s_, x + .6 * s_, y - .6 * s_, y + .6 * s_, .7 * s_)
    q = Part()
    ell(q, (0, 0, .30), (.52, .62, .42), ROOD, "gloss", 22, 12), ell(q, (0, .58, .28), (.26, .22, .22), "#2a2a30", "gloss", 14, 8)
    for k in range(7):
        a, b = k * 2.4, .16 + .05 * k
        ell(q, (.42 * math.cos(a) * min(1., b * 2.2), .50 * math.sin(a) * min(1., b * 2.2), .30 + .40 * math.sqrt(max(.05, 1 - (min(1., b * 2.2) * .82) ** 2))), (.10, .10, .035), "#2a2a30", "gloss", 10, 5)
    for e in (-1, 1):
        oog(q, e * .11, .74, .38, .075), q.pipe(curve([(e * .08, .66, .46), (e * .16, .78, .66)], 5), .02, "gloss", "#2a2a30", 5), q.ball((e * .16, .79, .68), .045, "gloss", "#2a2a30", 8, 5)
    p.put(q, [(4.4, -4.0, .06)], .7, 1.15), g.doos(3.7, 5.1, -4.8, -3.3, .8)
    g.speel("Mushroom", 3.6, -12.4, .05, 0., .8, 0), g.speel("Mushroom", 5.0, -13.4, .05, 0., 1., 4), g.speel("Mushroom", 3.9, -14.6, .05, 0., .9, 7)
    padje(p, [(0, -.6), (2.4, -4.2), (6.0, -7.2)], 2, "#e0d0b0", rng)
    lantaarn(g, -2.6, -2.0, col="#8f5fd0"), lantaarn(g, 6.9, -11.9, col="#8f5fd0")
    g.lamp(C[0], C[1], zd + 2.0, 200., "#ffd9a0"), g.lamp(C[0] - 3.4, C[1] + 3.8, 2.6, 120., "#ffe0b0")
    g.top = (float(C[0]) + .4, float(C[1]), zd, 0.)
    g.mens(1, 3.0, -3.0, (4.4, -4.0), "Point"), g.mens(0, .6, -1.6, (0, -8.), "Photo")
    g.bek("Rainbow", C[0], C[1], 2.2, (0., 1., 0.))
    return g.klaar()


# ------------------------------------------------------------------ 10: a train of building blocks (a large garden)
def wiel_(p, x, y, r, e, col, yaw=0., hub=GEEL):
    """A fat wooden wheel, its face to y * e."""
    q = Part()
    q.cyl((0, -.13, r), (0, .13, r), r, "gloss", col, 28), q.cyl((0, .10, r), (0, .17, r), r * .74, "gloss", tone(col, 1.18), 24), q.cyl((0, .12, r), (0, .24, r), r * .26, "gloss", hub, 14)
    for k in range(5):
        a = k * 2 * PI / 5 + .3
        q.cyl((r * .50 * math.cos(a), .12, r + r * .50 * math.sin(a)), (r * .50 * math.cos(a), .19, r + r * .50 * math.sin(a)), r * .13, "gloss", WIT, 12)
    p.put(q, [(x, y, .10)], yaw + (0 if e > 0 else PI))


def letterblok(p, x, y, z, s, col, wat, yaw=0., rand=WIT):
    """A block with a coloured border and on every side something raised: a letter or a shape."""
    q = Part()
    q.box(-s / 2, s / 2, -s / 2, s / 2, 0, s, "gloss", rand, s * .06)
    for k in range(4):
        r = Part()
        r.box(-s * .40, s * .40, 0, .02, s * .10, s * .90, "gloss", col, .01)
        words(r, wat[k % len(wat)], 0, .02, s * .5, s * .62, WIT, .035, "gloss", 0.)
        q.put(r, [(math.sin(k * PI / 2) * s / 2, math.cos(k * PI / 2) * s / 2, 0)], -k * PI / 2)
    q.box(-s * .40, s * .40, -s * .40, s * .40, s, s + .012, "gloss", col, 0)
    p.put(q, [(x, y, z)], yaw)


def hoftrein():
    R = 11.6
    g = perk("HofTrein", R, 1513, "#8cc458", steen="#d8cab0", bloemen=("#ffd23f", "#ffffff", "#5fb8ff"))
    p, rng = g.p, g.rng
    CY, zv = -12.6, 1.30
    hout, donker = "#e2b67a", "#b98a4e"
    # the track: from the right straight on, then a bend to the street
    spoor = np.array(buig([(9.6, CY, 0), (5., CY, 0), (0., CY, 0), (-3.4, CY + .15, 0), (-6.2, CY + 1.75, 0), (-8.4, CY + 4.3, 0)], 60))
    d = unit(np.gradient(spoor, axis=0))
    nn = np.column_stack([-d[:, 1], d[:, 0], 0 * d[:, 0]])
    for e in (-1.3, 1.3):
        p.sweep(spoor + nn * e + [0, 0, .12], rect(-.09, .09, -.07, .07), "wood", donker, up=(0, 0, 1))
    for k in range(0, 60, 2):
        q = Part().box(-.16, .16, -1.75, 1.75, .045, .10, "wood", hout, .02)
        p.put(q, [tuple(spoor[k])], math.atan2(d[k][1], d[k][0]))
    # two wagons, floors at one height
    def bak(x0, x1, col, rand, wiel):
        p.box(x0, x1, CY - 1.6, CY + 1.6, zv - .34, zv - .02, "gloss", col, .06), planken(p, x0 + .06, x1 - .06, CY - 1.52, CY + 1.52, zv, rng, "x")
        g.doos(x0, x1, CY - 1.6, CY + 1.6, zv, 0., True)
        p.box(x0 + .3, x1 - .3, CY - .9, CY + .9, .55, zv - .30, "gloss", tone(col, .6), .03)
        for x in (x0 + .85, x1 - .85):
            for e in (-1, 1):
                wiel_(p, x, CY + e * 1.56, .52, e, wiel)
        for e in (-1, 1):
            for x in np.arange(x0 + .5, x1 - .3, .62):
                p.ball((x, CY + e * 1.61, zv - .18), .07, "gloss", rand, 8, 5)
    bak(-2.55, 1.75, GROEN, GEEL, ROOD), bak(2.15, 6.55, "#2f8fd8", WIT, ORANJE)
    for x0, x1 in ((-3.2, -2.5), (1.7, 2.2)):              # the plates between them
        p.box(x0, x1, CY - .1, CY + 1.4, zv - .10, zv + .015, "gloss", GEEL, .02), g.doos(x0, x1, CY - .2, CY + 1.45, zv + .015, zv - .2, True)
        p.cyl((x0 - .1, CY, zv - .25), (x1 + .1, CY, zv - .25), .10, "gloss", "#5a6268", 10)
    # the first one is open and full of blocks, that are stairs to the roof of the second
    for a, b, y in ((-2.55, 1.75, CY - 1.55), (-2.55, 1.75, CY + 1.55)):
        p.box(a, b, y - .06, y + .06, zv, zv + .80, "gloss", GROEN, .03), p.box(a - .02, b + .02, y - .09, y + .09, zv + .78, zv + .90, "gloss", GEEL, .03), g.doos(a, b, y - .1, y + .1, zv + .90, 0.)
    p.box(-2.55, -2.43, CY - 1.55, CY - .15, zv, zv + .85, "gloss", GROEN, .03), g.doos(-2.6, -2.4, CY - 1.55, CY - .2, zv + .90, 0.)
    n, zd = 5, 3.86
    tekens = (("A", "1"), ("B", "2"), ("C", "3"), ("D", "4"), ("E", "5"))
    kl = (ROOD, "#2fa8d8", ORANJE, "#8f5fd0", ROZE)
    for k in range(n):
        z = zv + (zd - zv) * (k + 1) / (n + 0)
        x = -1.68 + .80 * k
        h = z - zv
        q = Part()
        q.box(x - .40, x + .40, CY - 1.46, CY - .24, zv, z, "gloss", kl[k], .05), q.box(x - .33, x + .33, CY - 1.40, CY - .30, z, z + .006, "gloss", tone(kl[k], 1.2), 0)
        p.put(q, [(0, 0, 0)])
        r = Part()
        r.box(-.32, .32, 0, .025, .06, min(h, .80) - .02, "gloss", WIT, .01), words(r, tekens[k][0], 0, .025, (min(h, .80) + .04) / 2, min(h, .80) * .66, kl[k], .035, "gloss", 0.)
        p.put(r, [(x, CY - .24, z - min(h, .80))])
        g.doos(x - .41, x + .41, CY - 1.5, CY - .22, z, zv, True)
    # the second one has a house on it: windows, a door at both ends, a lookout on the roof
    hx0, hx1 = 2.15, 6.55
    geel_ = "#ffd34a"
    for e in (-1, 1):
        q = Part()
        o = np.array([(-2.2, zv), (2.2, zv), (2.2, zd - .16), (-2.2, zd - .16)])
        gat = [np.array([(c - .52, 1.98), (c + .52, 1.98), (c + .52, 2.82)] + [(c + .52 * math.cos(t), 2.82 + .40 * math.sin(t)) for t in np.linspace(0, PI, 11)[1:-1]] + [(c - .52, 2.82)]) for c in (-1.25, 1.25)]
        upright(q, o, gat, .0, .12, "gloss", geel_)
        for c in (-1.25, 1.25):
            q.pipe([(c - .52, .14, 1.98), (c + .52, .14, 1.98), (c + .52, .14, 2.82)] + [(c + .52 * math.cos(t), .14, 2.82 + .40 * math.sin(t)) for t in np.linspace(0, PI, 11)[1:-1]] + [(c - .52, .14, 2.82)], .055, "gloss", ROOD, 8, loop=True)
        rondje = Part()
        ster(rondje, 0, .15, 2.45, .34, ROOD, .05)
        q.put(rondje, [(0, 0, 0)])
        p.put(q, [((hx0 + hx1) / 2, CY + e * 1.45, 0)], 0 if e > 0 else PI), g.doos(hx0, hx1, CY + e * 1.5 - .12, CY + e * 1.5 + .12, zd, 0., False)
    for x, e in ((hx0 + .06, -1), (hx1 - .06, 1)):         # the ends, open in the middle of the lane
        for y0, y1 in ((CY - 1.45, CY - .02), (CY + 1.18, CY + 1.45)):
            p.box(x - .06, x + .06, y0, y1, zv, zd - .16, "gloss", geel_, .02), g.doos(x - .12, x + .12, y0, y1, zd - .2, zv, False)
        p.box(x - .06, x + .06, CY - .05, CY + 1.2, 3.30, zd - .16, "gloss", geel_, .02), p.box(x - .09, x + .09, CY - .10, CY + .0, zv, 3.36, "gloss", ROOD, .02), p.box(x - .09, x + .09, CY + 1.16, CY + 1.26, zv, 3.36, "gloss", ROOD, .02), p.box(x - .09, x + .09, CY - .10, CY + 1.26, 3.28, 3.40, "gloss", ROOD, .02)
    p.box(hx0 - .22, hx1 + .22, CY - 1.78, CY + 1.78, zd - .17, zd - .02, "gloss", ROOD, .05), planken(p, hx0 - .16, hx1 + .16, CY - 1.72, CY + 1.72, zd, rng, "x"), g.doos(hx0 - .22, hx1 + .22, CY - 1.78, CY + 1.78, zd, zd - .2, True)
    p.ball((4.35, CY, zd - .42), .20, "glow", rgb("#ffd9a0", .5), 14, 9), g.lamp(4.35, CY, zd - .6, 160., "#ffd9a0")
    hekje(g, [(hx0 - .12, CY - .15), (hx0 - .12, CY + 1.68), (4.1, CY + 1.68)], zd, .9, WIT, GROEN, .8), hekje(g, [(5.35, CY + 1.68), (hx1 + .12, CY + 1.68), (hx1 + .12, CY - 1.68), (hx0 - .12, CY - 1.68), (hx0 - .12, CY - 1.45)], zd, .9, WIT, GROEN, .8)
    vlaggetje(p, hx1, CY - 1.55, zd, 2.6, (BLAUW, WIT, ROOD), 1.1)
    l = np.array(buig([(4.72, CY + 1.45, zd + .04), (4.72, CY + 2.2, zd - .02), (4.5, CY + 3.7, 2.86), (3.4, CY + 5.3, 1.86), (1.6, CY + 6.1, 1.04), (-.4, CY + 6.2, .50), (-1.6, CY + 6.1, .36)], 110))
    l[:, 2] = np.minimum.accumulate(l[:, 2] - np.arange(110) * 1e-4)
    goot(p, l, .56, ROOD, GEEL, grond=lambda x, y: .05 if y > CY + 2.4 else 9.), glij(g, l, 28)
    # up into the train: three blocks at its tail
    for k in range(4):
        z, x = .05 + (zv - .05) * (4 - k) / 4, 6.82 + .46 * k
        if k:
            p.box(x - .24, x + .24, CY - .35, CY + 1.5, .05, z, "gloss", kl[k], .04), g.doos(x - .26, x + .26, CY - .35, CY + 1.5, z, 0., True)
        else:
            p.box(x - .24, x + .24, CY - .35, CY + 1.5, .05, zv, "gloss", kl[0], .04), g.doos(x - .30, x + .26, CY - .35, CY + 1.5, zv, 0., True)
    # the engine, in its own frame: its nose is to -x, turned to the street
    B, yw = np.array([-5.75, CY + 1.62]), -.72
    ca, sa = math.cos(yw), math.sin(yw)
    naar = lambda x, y: (float(B[0] + x * ca - y * sa), float(B[1] + x * sa + y * ca))
    def blok_(x0, x1, y0, y1, top, low, b=.35):
        stroken(g, np.array([naar(x0, y0), naar(x1, y0), naar(x1, y1), naar(x0, y1)]), top, low, b)
    q, rood_ = Part(), "#e8433a"
    q.box(-3.0, 2.2, -1.25, 1.25, .62, zv - .02, "gloss", "#2f4f9a", .06), q.box(.10, 2.1, -1.22, 1.22, zv - .03, zv, "wood", hout, .01)
    K = np.array([(-2.9, 1.0), (-2.9, 1.18), (-2.7, 1.24), (.1, 1.24)])
    ket = Part()
    ket.lathe([(1.24, 0), (1.24, 2.75), (1.20, 2.92), (1.05, 3.0)], "gloss", rood_, 40), ket.lathe([(1.05, 3.0), (0, 3.04)], "gloss", "#ffe7b8", 40)
    for h in (.5, 1.35, 2.2):
        ket.lathe([(1.255, h - .09), (1.285, h - .07), (1.285, h + .07), (1.255, h + .09)], "gloss", GEEL, 40)
    q.put(ket, [(.10, 0, zv + 1.02)], R=np.array([[0, 0, -1.], [0, 1., 0], [1., 0, 0]]))
    gz = zv + 1.02                                       # the face: eyes, cheeks, a grin
    face = Part()
    for e in (-1, 1):
        oog(face, e * .42, .03, .26, .27, 0, (0, .0), "#3f7fd0"), ell(face, (e * .70, .02, -.18), (.17, .05, .13), "#ff9a8a", "gloss", 12, 7)
    ell(face, (0, .08, .02), (.17, .17, .16), rood_, "gloss", 14, 9), face.pipe([(.52 * math.cos(t), .05, -.10 + .50 * math.sin(t)) for t in np.linspace(PI * 1.14, PI * 1.86, 18)], .045, "gloss", "#5a2a20", 8)
    q.put(face, [(-2.94, 0, gz)], PI / 2)
    q.lathe([(.30, 0), (.28, .75), (.46, 1.05), (.50, 1.10), (.50, 1.24), (.40, 1.26), (.38, 1.06), (0, 1.0)], "gloss", "#2f4f9a", 26, (-2.1, 0, gz + 1.16)), q.lathe([(.505, 1.12), (.53, 1.14), (.53, 1.21), (.505, 1.23)], "gloss", GEEL, 26, (-2.1, 0, gz + 1.16))
    q.lathe([(.36, 0), (.36, .24), (.26, .42), (0, .52)], "gloss", GEEL, 22, (-.85, 0, gz + 1.18)), q.ball((-.85, 0, gz + 1.74), .09, "gloss", ROOD, 10, 6)
    for k, (x, z, r) in enumerate(((-2.1, 2.75, .34), (-1.75, 3.2, .44), (-1.15, 3.65, .52))):
        for m in range(5):
            a = m * 2.4 + k
            ell(q, (x + r * .55 * math.cos(a), r * .55 * math.sin(a), gz + z + .12 * (m % 3)), (r * .62, r * .62, r * .55), "#ffffff", "gloss", 14, 9)
    q.box(-3.12, -2.98, -1.3, 1.3, .55, 1.0, "gloss", GEEL, .05)
    for e in (-1, 1):
        q.cyl((-3.3, e * .8, .80), (-3.1, e * .8, .80), .20, "gloss", ROOD, 16), q.cyl((-2.98, e * .92, zv + .06), (-2.98 - .16, e * .92, zv + .06), .15, "glow", rgb("#ffe6a0", .5), 14)
        g.lamp(*naar(-3.4, e * .9), zv + .1, 90., "#ffe0a0")
        for x, r, c in ((-2.3, .44, GEEL), (-1.2, .44, GEEL), (1.05, .74, GEEL)):
            wiel_(q, x, e * 1.32, r, e, c, 0., ROOD)
        q.pipe([(-2.3, e * 1.62, .54 + .1), (-1.2, e * 1.62, .54 + .1), (1.05, e * 1.62, .84 + .1)], .055, "gloss", "#e8e8ee", 8)
    # the cab: posts, half walls, a round roof
    for x in (.18, 2.08):
        for e in (-1, 1):
            q.box(x - .08, x + .08, e * 1.16 - .08, e * 1.16 + .08, zv, 3.62, "gloss", "#2f4f9a", .02)
    for e in (-1, 1):
        q.box(.18, 2.08, e * 1.16 - .05, e * 1.16 + .05, zv, zv + .85, "gloss", rood_, .03), q.box(.14, 2.12, e * 1.16 - .08, e * 1.16 + .08, zv + .83, zv + .93, "gloss", GEEL, .02)
        blok_(.1, 2.15, e * 1.16 - .12, e * 1.16 + .12, zv + .93, 0., .3)
    q.box(.10, .20, -1.16, 1.16, zv, 3.6, "gloss", "#ffe7b8", .02)
    for e, r in ((-.62, .20), (0, .26), (.62, .20)):
        q.cyl((.20, e, 2.62), (.25, e, 2.62), r, "gloss", GEEL, 18), q.cyl((.24, e, 2.62), (.262, e, 2.62), r * .82, "gloss", WIT, 18), q.box(.262, .275, e - .012, e + r * .55, 2.61, 2.635, "gloss", ROOD, 0)
    G = np.array([[(x, 1.42 * t, 3.60 + .42 * math.cos(t * PI / 2)) for t in np.linspace(-1, 1, 15)] for x in (-.10, 2.36)])
    q.sheet(G, "gloss", GEEL), q.sheet(G - [0, 0, .06], "gloss", "#e0a820", flip=True)
    for x, f in ((-.10, True), (2.36, False)):
        o = np.array([(x, 1.42 * t, 3.60 + .42 * math.cos(t * PI / 2)) for t in np.linspace(-1, 1, 15)])
        q.pipe(o - [0, 0, .03], .06, "gloss", ROOD, 7)
        q.sheet(np.stack([o * [1, 1, 0] + [0, 0, 3.54], o]), "gloss", "#ffe7b8", two=True)
    p.put(q, [(*B, 0.)], yw)
    blok_(-3.05, .15, -1.22, 1.22, gz + 1.15, 0., .45), blok_(.12, 2.55, -1.24, 1.24, zv, 0., .45), blok_(-.1, 2.36, -1.42, 1.42, 4.0, 3.55, .5)
    blok_(-2.5, -1.7, -.45, .45, gz + 2.3, gz + 1.1, .4)
    p.box(-3.95, -3.0, CY - .1, CY + 1.45, zv - .10, zv + .012, "gloss", GEEL, .02), g.doos(-4.2, -3.0, CY - .1, CY + 1.45, zv + .012, zv - .3, True)
    g.speel("Honk", *naar(.95, 0.), zv, float(yw), .8, 4), g.speel("Wheel", -4.4, -4.0, .05, .3, 1., 0)
    # blocks that fell off, a tower of them, a giraffe with its feet on a wagon of its own
    for x, y, z, s, c, w, a in ((7.6, -5.3, .05, 1.0, ROOD, "A1", .4), (8.6, -6.3, .05, 1.0, "#2fa8d8", "B2", -.2), (8.05, -5.8, 1.05, .85, GEEL, "C3", .9), (-1.4, -18.8, .05, 1.1, "#8f5fd0", "X8", .3), (-2.7, -19.3, .05, .9, ORANJE, "Z5", -.5)):
        letterblok(p, x, y, z, s, c, w, a), g.doos(x - s * .58, x + s * .58, y - s * .58, y + s * .58, z + s, max(0., z - .05))
    gi = Part()
    vl = "#f7b838"
    for x in (-.55, .55):
        for y in (-.30, .30):
            gi.cyl((x, y, 0), (x * .9, y * .8, 1.75), .13, "gloss", vl, 12, .11), gi.cyl((x, y, 0), (x, y, .16), .15, "gloss", "#7a4a2a", 12)
    ell(gi, (0, 0, 1.95), (.85, .46, .52), vl, "gloss", 22, 12), gi.pipe(curve([(-.62, 0, 2.1), (-.95, 0, 3.0), (-1.05, 0, 3.9)], 14), .19, "gloss", vl, 14), ell(gi, (-1.25, 0, 4.1), (.42, .22, .24), vl, "gloss", 18, 10), ell(gi, (-1.55, 0, 4.0), (.19, .19, .17), "#fbe0a0", "gloss", 14, 8)
    for e in (-1, 1):
        gi.cyl((-1.05, e * .10, 4.25), (-1.02, e * .13, 4.58), .035, "gloss", "#7a4a2a", 7), gi.ball((-1.02, e * .13, 4.62), .08, "gloss", "#7a4a2a", 9, 6), ell(gi, (-.98, e * .28, 4.20), (.07, .17, .08), vl, "gloss", 9, 6), oog(gi, -1.36, e * .185, 4.18, .075, 0 if e > 0 else PI)
    for k in range(22):
        a, b = k * 2.4, -.8 + 1.6 * ((k * .618) % 1)
        s = math.sqrt(1 - min(.96, b * b))
        n_ = np.array([.85 * b, .46 * s * math.cos(a), .52 * s * math.sin(a)])
        if n_[2] > -.35:
            ell(gi, tuple(n_ * .985 + [0, 0, 1.95]), (.12, .09, .10), "#c9772a", "gloss", 9, 6)
    gi.pipe(curve([(.80, 0, 2.1), (1.05, 0, 1.8), (1.02, 0, 1.4)], 8), .035, "gloss", vl, 6), gi.ball((1.02, 0, 1.36), .08, "gloss", "#7a4a2a", 8, 6)
    p.put(gi, [(7.4, -18.4, .05)], -.5), g.doos(6.4, 8.4, -19.2, -17.6, 2.4)
    g.speel("Drum", -5.6, -18.3, .05, 0., .9, 0), g.speel("Drum", -4.3, -19.4, .05, 0., .7, 4), g.speel("Seesaw", 2.9, -18.4, .05, .15, 1., 0)
    padje(p, [(0, -.6), (.6, -3.6), (3.2, -5.0)], 2, "#e8dcc8", rng), bank(p, 6.0, -3.6, .05, -.5, ROOD), g.doos(5.2, 6.8, -4.2, -3.1, .5)
    lantaarn(g, -2.8, -2.4, col="#2f4f9a"), lantaarn(g, 9.2, -9.0, col="#2f4f9a"), lantaarn(g, -7.6, -16.6, col="#2f4f9a")
    g.lamp(-.4, CY + .5, zv + 2.2, 160., "#ffd9a0"), g.lamp(4.4, CY, zd + 2.0, 160., "#ffd9a0")
    g.top = (3.4, float(CY) + .6, zd, 0.)
    g.mens(0, 1.0, -4.6, (-5, -9.), "Photo"), g.mens(1, 2.2, -3.4, (-5., -8.), "Hop")
    g.bek("Whistle", *naar(-2.1, 0.), gz + 2.45)
    return g.klaar()


# ------------------------------------------------------------------ 11: a castle of sand (a large garden)
def schelp(p, x, y, z, r, col, yaw=0., kantel=0.):
    q = Part()
    A = np.linspace(-1.15, 1.15, 23)
    G = np.array([[(f * r * math.sin(a) * (1 + .03 * (j % 2)), .10 * r * math.sin(PI * f) + .05 * r * (j % 2) * f, f * r * math.cos(a) * (1 + .04 * (j % 2))) for j, a in enumerate(A)] for f in np.linspace(.04, 1., 8)])
    q.sheet(G, "gloss", np.array([[rgb(tone(col, 1.12 if j % 4 < 2 else .92)) for j in range(22)] for i in range(7)]), None, True, two=True)
    q.box(-.22 * r, .22 * r, 0, .08 * r, -.05 * r, .12 * r, "gloss", tone(col, .9), .02)
    p.put(q, [(x, y, z)], R=rotz(yaw) @ rotx(kantel))


def krab(p, x, y, yaw, s=1., col="#ff6a3a"):
    q = Part()
    ell(q, (0, 0, .26), (.42, .30, .22), col, "gloss", 20, 10)
    for e in (-1, 1):
        for k in range(3):
            q.pipe(curve([(e * .30, -.12 + .13 * k, .22), (e * .58, -.18 + .18 * k, .34), (e * .72, -.22 + .22 * k, .03)], 7), .04, "gloss", tone(col, .88), 6)
        q.pipe(curve([(e * .32, .16, .26), (e * .58, .36, .34), (e * .52, .56, .40)], 7), .055, "gloss", col, 7), ell(q, (e * .44, .68, .44), (.17, .19, .12), col, "gloss", 12, 7), ell(q, (e * .36, .86, .47), (.05, .10, .05), col, "gloss", 8, 5), ell(q, (e * .53, .84, .47), (.05, .10, .05), col, "gloss", 8, 5)
        q.cyl((e * .13, .20, .38), (e * .15, .24, .60), .03, "gloss", col, 6), oog(q, e * .15, .25, .66, .095)
    q.pipe([(.13 * math.cos(t), .305, .24 + .09 * math.sin(t)) for t in np.linspace(PI * 1.1, PI * 1.9, 9)], .018, "gloss", "#7a2f1a", 6)
    p.put(q, [(x, y, .06)], yaw, s)


def zandtoren(p, g, x, y, z0, r, h, rng, dak=1.5, vlag=ROOD, open_=False):
    """A tower as it comes out of a bucket: wider at the top, with teeth."""
    z = z0 + h
    prof = [(r * 1.10, z0), (r * 1.0, z0 + .25), (r * .90, z - .55), (r * .93, z - .42), (r * 1.07, z - .32), (r * 1.09, z)]
    p.lathe(prof + ([(0, z + .001)] if not open_ else [(r * .93, z), (r * .93, z - .02)]), "stone", ZAND, 30, (x, y, 0), 40)
    m = max(8, int(r * 6))
    for k in range(m):
        a = k * 2 * PI / m
        q = Part().box(-r * 2.2 / m, r * 2.2 / m, -.12, .12, 0, .36, "stone", tone(ZAND, 1.05), .05)
        p.put(q, [(x + r * .98 * math.cos(a), y + r * .98 * math.sin(a), z)], a - PI / 2)
    for k in range(3):
        a = PI / 2 + (k - 1) * 1.15
        schelp(p, x + r * .955 * math.cos(a), y + r * .955 * math.sin(a), z0 + h * .60, r * .30, (ROZE, "#fff0d8", "#8fdcf0")[k], a - PI / 2)
    if dak:
        p.lathe([(r * .86, z), (r * .80, z + .10), (r * .30, z + dak * .72), (.04, z + dak)], "stone", tone(ZAND, .96), 26, (x, y, 0), 50), vlaggetje(p, x, y, z + dak - .15, 1.5, (vlag, vlag, vlag), .75)


ZAND = "#f0cf8a"


def hofzand():
    R = 11.6
    g = perk("HofZand", R, 1514, "#f4dca4", "stone", steen="#fff2d8", bloemen=("#ff8fc0", "#ffffff", "#ffd23f"))
    p, rng = g.p, g.rng
    C = np.array([0., -12.3])
    zt, zk = .92, 3.95
    # a moat with foam, the mound, ripples of the rake
    p.lathe([(7.15, .066), (5.5, .066)], "gloss", "#58bfe6", 64, (*C, 0))
    for r, c in ((7.15, "#ffffff"), (6.55, "#a8e2f4")):
        p.pipe([(C[0] + r * (1 + .012 * math.sin(9 * a)) * math.cos(a), C[1] + r * (1 + .012 * math.sin(9 * a)) * math.sin(a), .07) for a in np.arange(80) / 80 * 2 * PI], .055, "gloss", c, 6, loop=True)
    p.lathe([(5.95, .03), (5.55, .55), (5.42, zt - .06), (5.36, zt), (0, zt)], "stone", ZAND, 64, (*C, 0), 40), schijf(g, *C, 5.45, zt, 0., True, 13)
    # the bridge of ice-lolly sticks over the moat, and steps in the mound
    for k in range(13):
        y = C[1] + 7.55 - .19 * k
        zb = .34
        p.box(-.92, .92, y - .085, y + .085, zb - .06, zb, "wood", ("#f0d8a8", "#e8c890", "#ffb0a0", "#a8e0c8")[(k * 3) % 4 if k % 3 == 0 else k % 2], .03)
    g.doos(-.92, .92, C[1] + 5.2, C[1] + 7.65, .34, 0., True)
    for e in (-.98, .98):
        p.cyl((e, C[1] + 7.6, .28), (e, C[1] + 5.2, .28), .06, "wood", "#c8a068", 8)
        for y in (C[1] + 7.5, C[1] + 5.6):
            p.cyl((e, y, .05), (e, y, 1.05), .06, "wood", "#e8c890", 8), p.ball((e, y, 1.10), .10, "gloss", ROOD, 10, 7)
        p.pipe(curve([(e, C[1] + 7.5, .98), (e, C[1] + 6.55, .78), (e, C[1] + 5.6, .98)], 10), .03, "fabric", WIT, 6)
    p.box(-1.0, 1.0, C[1] + 5.1, C[1] + 5.88, .1, .63, "stone", tone(ZAND, 1.04), .05), g.doos(-1.0, 1.0, C[1] + 5.1, C[1] + 5.90, .63, 0., True)
    # the keep: a bucket turned over, a walk round it, a slide off it
    r0 = 2.05
    p.lathe([(r0 * 1.10, zt), (r0 * 1.04, zt + .3), (r0 * .98, zk - .7), (r0 * 1.0, zk - .55), (r0 * 1.16, zk - .40), (r0 * 1.18, zk + .0), (0, zk + .001)], "stone", ZAND, 48, (*C, 0), 40), schijf(g, *C, r0 * 1.12, zk, zt)
    for k in range(12):
        for m in range(4):                                 # the pattern of the bucket on it
            a, z = (k + .5 * (m % 2)) * 2 * PI / 12, zt + .5 + .52 * m
            ell(p, (C[0] + r0 * 1.02 * math.cos(a), C[1] + r0 * 1.02 * math.sin(a), z), (.13, .13, .08), tone(ZAND, 1.08), "stone", 10, 6)
    rondtrap(g, *C, r0 + .92, math.radians(66), math.radians(66 + 292), zt, zk + .02, 17, 1.22, (tone(ZAND, 1.07), tone(ZAND, .96)), WIT, "#ffb0a0", mat="stone")
    a_ = math.radians(66 + 292)
    for a0, a1 in ((14, 100), (150, 340)):
        A = np.radians(np.linspace(a0, a1, 24))
        m = int((a1 - a0) / 17)
        for a in np.radians(np.linspace(a0, a1, m)):
            q = Part().box(-.24, .24, -.13, .13, 0, .78, "stone", tone(ZAND, 1.05), .06)
            p.put(q, [(C[0] + (r0 * 1.18 - .14) * math.cos(a), C[1] + (r0 * 1.18 - .14) * math.sin(a), zk)], a - PI / 2)
    ring(g, *C, r0 * 1.18 - .16, zk + .80, zk + .42, [(math.radians(342), math.radians(372)), (math.radians(103), math.radians(147))], 40, .09)
    p.lathe([(.10, zk), (.07, zk + 3.6)], "gloss", WIT, 12, (*C, 0)), g.doos(C[0] - .15, C[0] + .15, C[1] - .15, C[1] + .15, zk + 2., zk)
    q = Part()                                             # a parasol over the top
    A = np.linspace(0, 2 * PI, 41)
    for k in range(8):
        P = np.array([[(r * math.cos(t), r * math.sin(t), z) for t in np.linspace(A[5 * k], A[5 * k + 5], 6)] for r, z in ((2.1, 0), (1.6, .42), (.9, .72), (.02, .86))])
        q.sheet(P, "fabric", (ROOD, WIT)[k % 2], None, True, two=True)
    p.put(q, [(*C, zk + 2.75)], R=rotx(.10)), p.ball((*C, zk + 3.66), .12, "gloss", GEEL, 10, 7)
    sa_ = math.radians(125)
    s0, sd = C + (r0 * 1.0) * np.array([math.cos(sa_), math.sin(sa_)]), np.array([math.cos(sa_), math.sin(sa_)])
    l = np.array(buig([(*s0, zk + .05), (*(s0 + sd * .8), zk), (*(s0 + sd * 2.2), 2.98), (C[0] - 4.6, C[1] + 4.6, 2.05), (C[0] - 6.2, C[1] + 5.6, 1.35), (C[0] - 6.6, C[1] + 7.2, .78), (C[0] - 5.4, C[1] + 8.5, .44), (C[0] - 4.3, C[1] + 8.9, .36)], 110))
    l[:, 2] = np.minimum.accumulate(l[:, 2] - np.arange(110) * 1e-4)
    goot(p, l, .56, "#2fb5d8", WIT, grond=lambda x, y: .05 if math.hypot(x - C[0], y - C[1]) > 7.3 else (zt if math.hypot(x - C[0], y - C[1]) > 3.8 else 9.)), glij(g, l, 28)
    # four towers, walls between them, a gate with a face of shells
    T = [(4.25, 3.2 - .2, 1.02, 2.5, ROOD), (-4.4, 2.35, .86, 1.9, GEEL), (-3.4, -3.9, 1.02, 2.7, "#2f8fd8"), (3.7, -3.7, .92, 2.2, "#8f5fd0")]
    for k, (x, y, r, h, c) in enumerate(T):
        zandtoren(p, g, C[0] + x, C[1] + y, zt - .05, r, h, rng, 1.5 + .2 * (k % 2), c), g.doos(C[0] + x - r * .9, C[0] + x + r * .9, C[1] + y - r * .9, C[1] + y + r * .9, zt + h + .2, 0., True)
    for e in (-1, 1):                                      # the gate
        p.box(e * 1.45 - .42, e * 1.45 + .42, C[1] + 4.35, C[1] + 5.0, zt - .1, zt + 2.35, "stone", ZAND, .10), g.doos(e * 1.45 - .42, e * 1.45 + .42, C[1] + 4.35, C[1] + 5.0, zt + 2.35, 0., True)
        schelp(p, e * 1.45, C[1] + 5.02, zt + 1.25, .34, ROZE if e > 0 else "#8fdcf0")
        for x in (-.26, .26):
            p.box(e * 1.45 + x - .15, e * 1.45 + x + .15, C[1] + 4.42, C[1] + 4.94, zt + 2.33, zt + 2.68, "stone", tone(ZAND, 1.05), .05)
    boog = [(1.05 * math.cos(t), zt + 2.1 + .95 * math.sin(t)) for t in np.linspace(0, PI, 15)]
    o = np.array([(1.55, zt + 2.05), (1.55, zt + 2.6), (.95, zt + 3.35), (-.95, zt + 3.35), (-1.55, zt + 2.6), (-1.55, zt + 2.05)] + [(x, z) for x, z in boog[::-1]])
    q = Part()
    upright(q, o if area(o) > 0 else o[::-1], (), .0, .60, "stone", ZAND), ster(q, 0, .62, zt + 3.14, .22, ORANJE, .07)
    p.put(q, [(0, C[1] + 4.38, 0)]), g.doos(-1.5, 1.5, C[1] + 4.4, C[1] + 4.95, zt + 3.35, zt + 2.6, False)
    g.lamp(0, C[1] + 5.2, zt + 2.4, 140., "#ffd9a0")
    # a red bucket, a spade as tall as a house, a sieve, a ball, a star, crabs, footprints of a gull
    q = Part()
    q.lathe([(.86, 0), (1.22, 1.75), (1.32, 1.78), (1.32, 1.92), (1.22, 1.94), (1.16, 1.86), (.84, .12), (0, .10)], "gloss", ROOD, 40)
    q.pipe([(1.30 * math.cos(t), .85 * math.sin(t) * .55, 1.86 + 1.15 * math.sin(t)) for t in np.linspace(0, PI, 24)], .055, "gloss", WIT, 8)
    f_ = Part()
    ster(f_, 0, .02, .95, .42, GEEL, .06)
    q.put(f_, [(0, 1.03, 0)], R=rotx(-.20))
    p.put(q, [(7.6, -5.0, .06)], .25), g.doos(6.5, 8.7, -6.1, -3.9, 1.9)
    q = Part()
    blad = np.array([(-.95, 0), (-.80, -.9), (0, -1.45), (.80, -.9), (.95, 0), (.88, .55), (-.88, .55)])
    upright(q, blad if area(blad) > 0 else blad[::-1], (), -.06, .06, "gloss", "#2f8fd8"), q.cyl((0, 0, .4), (0, 0, 4.0), .13, "gloss", "#2f8fd8", 14), q.box(-.55, .55, -.12, .12, 3.95, 4.18, "gloss", GEEL, .08), q.pipe(curve([(-.45, 0, 4.1), (-.5, 0, 4.7), (0, 0, 4.95), (.5, 0, 4.7), (.45, 0, 4.1)], 16), .11, "gloss", GEEL, 10)
    p.put(q, [(-8.2, -16.2, .85)], R=rotz(-.9) @ roty(.16)), g.doos(-8.9, -7.4, -16.8, -15.5, 1.4)
    p.lathe([(1.6, .05), (1.1, .42), (.5, .66), (0, .72)], "stone", ZAND, 26, (-8.2, -16.2, 0))
    q = Part()                                             # the ball
    for k in range(6):
        a = np.linspace(k * PI / 3, (k + 1) * PI / 3, 6)
        q.sheet(np.array([[(.85 * math.sin(v) * math.cos(t), .85 * math.sin(v) * math.sin(t), .85 * math.cos(v)) for v in np.linspace(0, PI, 15)] for t in a]), "gloss", (ROOD, WIT, "#2f8fd8", WIT, GEEL, WIT)[k], None, True, flip=True)
    p.put(q, [(7.9, -18.3, .88)], R=rotx(.5) @ roty(.4)), g.doos(7.2, 8.6, -19.0, -17.6, 1.7)
    krab(p, 3.2, -3.0, .5, 1.25), krab(p, -7.9, -7.6, 1.0, 1.0, "#ff8a5a"), krab(p, 2.2, -20.9, -2.6, 1.1)
    q = Part()
    ster(q, 0, 0, 0, .55, ORANJE, .12)
    p.put(q, [(-2.6, -3.0, .10)], R=rotz(.4) @ rotx(-PI / 2)), schelp(p, 5.4, -20.4, .08, .5, ROZE, .4, .9), schelp(p, -4.6, -21.0, .08, .45, "#fff0d8", -.6, .9)
    for r_, a0, a1 in ((8.3, -2.6, -1.9), (8.75, -2.6, -1.9), (9.2, -2.6, -1.9), (8.3, -.75, -.2), (8.75, -.75, -.2), (9.2, -.75, -.2)):
        p.pipe([(C[0] + r_ * math.cos(a), C[1] + r_ * math.sin(a), .045) for a in np.linspace(a0, a1, 14)], .06, "stone", tone(ZAND, .93), 6)
    g.speel("Shell", -6.9, -4.0, .05, .3, 1., 0), g.speel("Buoy", 6.6, -21.0 + 1.2, .05, 0., .8, 4), g.speel("Pump", 5.2, -2.9, .05, -.4, .9, 0)
    lantaarn(g, -2.9, -1.9, col=ORANJE), lantaarn(g, 9.4, -9.6, col=ORANJE), lantaarn(g, -9.3, -11.4, col=ORANJE)
    g.lamp(C[0], C[1], zk + 2.4, 220., "#ffd9a0"), g.lamp(C[0] + 4., C[1] - .5, zt + 2.2, 120., "#ffe0b0"), g.lamp(C[0] - 4.4, C[1] - .8, zt + 2.2, 120., "#ffe0b0")
    g.top = (float(C[0]) + .9, float(C[1]) - .6, zk, 0.)
    g.mens(0, 1.6, -1.9, (0, -10.), "Photo"), g.mens(1, 2.4, -4.0, (3.2, -3.0), "Point")
    g.bek("Fanfare", C[0], C[1], zk + 3.8)
    return g.klaar()


# ------------------------------------------------------------------ 12: a kitchen garden for giants (a large garden)
def peen(p, x, y, r, h, rng, col="#ff8a2e", loof="#4f9f3a"):
    p.lathe([(r * 1.5, .05), (r * 1.15, .17), (r * .95, .18)], "stone", "#7a5236", 20, (x, y, 0), 60)
    p.lathe([(r * .86, .05), (r * .97, h * .55), (r, h * .78), (r * .86, h * .94), (r * .35, h), (0, h * .97)], "gloss", col, 26, (x, y, 0), 60)
    for k in range(5):
        z, a = h * (.22 + .13 * k), k * 2.1
        p.pipe([(x + r * (.90 + .1 * k / 5) * math.cos(t), y + r * (.90 + .1 * k / 5) * math.sin(t), z) for t in np.linspace(a, a + 1.0, 7)], .022, "gloss", tone(col, .82), 5)
    for k in range(9):
        a, l = k * 2.4, h * rng.uniform(.65, .95)
        u = np.array([math.cos(a), math.sin(a)])
        c = curve([(x, y, h * .95), (x + u[0] * .22 * l, y + u[1] * .22 * l, h + l * .6), (x + u[0] * .62 * l, y + u[1] * .62 * l, h + l * .92)], 9)
        p.pipe(c, .04, "gloss", loof, 6)
        for m in range(3, 9):
            for e in (-1, 1):
                w = .11 + .02 * m
                ell(p, (c[m][0] - e * u[1] * w, c[m][1] + e * u[0] * w, c[m][2] + .02), (w, .07, .03), tone(loof, 1. + .12 * ((m + k) % 3)), "gloss", 7, 4, R=rotz(math.atan2(e * u[0], -e * u[1])))


def pompoen(p, g, x, y, r, h, yaw):
    """A pumpkin one can go into: two skins with ribs, a door, round windows, a lamp."""
    n, m = 96, 22
    A = np.linspace(0, 2 * PI, n + 1)
    dw, dh = .62, 1.95                                    # half a door, its height
    v = np.linspace(0, 1, m + 1)
    def huid_(f, r_):
        return np.array([[(lambda q: (q * math.cos(a), q * math.sin(a), .04 + (h * f) * (.5 - .5 * math.cos(PI * (.16 + .84 * b)))))(r_ * (math.sin(PI * (.16 + .84 * b)) ** .62) * (1 - .055 * abs(math.cos(6 * a)) ** 6)) for b in v] for a in A])
    for f, r_, c, keer in ((1., r, "#ff8f2a", True), (.95, r - .14, "#ffc070", False)):
        G = huid_(f, r_)
        M = (G[:-1, :-1] + G[1:, 1:]) / 2
        deur = (np.abs(M[..., 0]) < dw * np.sqrt(np.clip(1 - np.clip((M[..., 2] - 1.35) / .62, 0, 1) ** 2, 0, 1))) & (M[..., 1] > 0) & (M[..., 2] < dh)
        P, i, j = G.reshape(-1, 3), *np.nonzero(~deur)
        a_, b_, c_, d_ = i * (m + 1) + j, (i + 1) * (m + 1) + j, (i + 1) * (m + 1) + j + 1, i * (m + 1) + j + 1
        T = np.concatenate([np.column_stack([a_, b_, c_]), np.column_stack([a_, c_, d_])])
        if not keer:
            T = T[:, ::-1]
        N = vertex_normals(P, T)
        s = Part()
        s.add("gloss", P, T, N[T], None, c), p.put(s, [(x, y, 0)], yaw)
    q = Part()
    yd = float(math.sqrt(max(.1, r * r - dw * dw))) - .10
    b = [(dw * 1.06 * math.cos(t), 1.36 + .66 * math.sin(t)) for t in np.linspace(0, PI, 15)]
    q.sweep(np.array([(dw * 1.06, yd + .02, .04)] + [(u, yd + .02 - .10 * max(0, (w - 1.3)) , w) for u, w in b] + [(-dw * 1.06, yd + .02, .04)]), rect(-.17, .17, -.08, .08), "wood", "#7a5236", up=(0, 1, 0))
    for e in (-1, 1):                                      # round windows that shine
        a = PI / 2 + e * .85
        w = Part()
        w.cyl((0, 0, 0), (0, .10, 0), .30, "glowpaint", rgb("#ffe08a", .6), 22), w.pipe([(.31 * math.cos(t), .08, .31 * math.sin(t)) for t in np.arange(20) * PI / 10], .06, "wood", "#7a5236", 7, loop=True), w.box(-.02, .02, .10, .13, -.3, .3, "wood", "#7a5236", 0), w.box(-.3, .3, .10, .13, -.02, .02, "wood", "#7a5236", 0)
        q.put(w, [((r - .06) * math.cos(a), (r - .06) * math.sin(a), 1.62)], a - PI / 2)
    q.pipe(curve([(0, 0, h * .97), (.05, .02, h + .35), (.35, .05, h + .62)], 9), .17, "gloss", "#5f8f3a", 10), q.lathe([(.55, h * .90), (.34, h + .0), (.16, h + .06)], "gloss", "#5f8f3a", 12, (0, 0, 0), 60)
    q.cyl((0, 0, h * .70), (0, 0, h * .93), .015, "gloss", "#5a4a3a", 5), q.ball((0, 0, h * .66), .17, "glow", rgb("#ffd890", .5), 12, 8), q.lathe([(r * .94, .066), (0, .07)], "wood", "#c8935a", 36)
    q.cyl((-.55, -.75, .06), (-.55, -.75, .46), .30, "gloss", ROOD, 18), q.cyl((.6, -.7, .06), (.6, -.7, .46), .30, "gloss", GEEL, 18)
    p.put(q, [(x, y, 0)], yaw)
    g.lamp(x, y, h * .62, 160., "#ffcf80")
    d = yaw + PI / 2
    b_ = math.asin(min(.95, (dw + .12) / r))
    ring(g, x, y, r - .10, h * .9, 0., [((d - b_) % (2 * PI), (d + b_) % (2 * PI))], 28, .10)
    schijf(g, x, y, r * .85, h, h - .3, True, 5)


def hofgroente():
    R = 11.6
    g = perk("HofGroente", R, 1515, "#7cbc48", steen="#c9bfae", bloemen=("#ffffff", "#ffd23f", "#ff8a2e"))
    p, rng = g.p, g.rng
    zd = 3.95
    # beds of dark earth with a low board round them
    def bed(x0, x1, y0, y1):
        p.box(x0, x1, y0, y1, .04, .16, "stone", "#6f4a30", .04)
        for a, b, c, d in ((x0 - .1, x1 + .1, y0 - .1, y0), (x0 - .1, x1 + .1, y1, y1 + .1), (x0 - .1, x0, y0, y1), (x1, x1 + .1, y0, y1)):
            p.box(a, b, c, d, .04, .28, "wood", "#b98a5a", .02)
        g.doos(x0 - .1, x1 + .1, y0 - .1, y1 + .1, .18, 0., True)
        for y in np.arange(y0 + .3, y1 - .1, .5):
            p.pipe([(x0 + .1, y, .16), (x1 - .1, y, .16)], .09, "stone", "#7d5638", 6)
    # the watering can: body, collar, handle, a rose that is the end of the slide
    W, rb, blik, rnd = np.array([2.7, -13.6]), 2.05, "#2fa8c8", "#1f7f9a"
    p.lathe([(rb * 1.03, .04), (rb * 1.05, .22), (rb, .26), (rb * .985, 1.9), (rb, 1.95), (rb * .98, zd - .35), (rb * 1.03, zd - .30), (rb * 1.04, zd - .02), (rb * .99, zd), (0, zd + .001)], "gloss", blik, 56, (*W, 0), 40), schijf(g, *W, rb, zd, 0.)
    for z in (.95, 2.95):
        p.lathe([(rb * .985, z - .10), (rb * 1.03, z - .06), (rb * 1.03, z + .06), (rb * .985, z + .10)], "gloss", rnd, 56, (*W, 0), 50)
    for k in range(3):                                     # painted flowers on it
        a = PI / 2 + (k - 1) * .75
        q = Part()
        for m in range(6):
            b = m * PI / 3
            ell(q, (.26 * math.cos(b), .02, .26 * math.sin(b)), (.17, .03, .17), (WIT, "#ffd23f", ROZE)[k], "gloss", 12, 6)
        ell(q, (0, .04, 0), (.14, .04, .14), (GEEL, ORANJE, WIT)[k], "gloss", 12, 6)
        p.put(q, [(W[0] + rb * math.cos(a), W[1] + rb * math.sin(a), 1.95 + .18 * (k % 2))], a - PI / 2)
    p.pipe(curve([(W[0] + .3, W[1] - 1.7, zd), (W[0] + .3, W[1] - 1.75, zd + 2.1), (W[0] + .3, W[1] - .2, zd + 3.0), (W[0] + .3, W[1] + 1.35, zd + 2.2), (W[0] + .3, W[1] + 1.7, zd)], 34), .15, "gloss", rnd, 14)
    for y in (-1.7, 1.7):
        g.doos(W[0] + .12, W[0] + .48, W[1] + y - .18, W[1] + y + .18, zd + 2.1, zd)
    # the railing, open for the stairs (right) and the spout (left)
    for a0, a1 in ((24, 158), (202, 336)):
        A = np.radians(np.linspace(a0, a1, 26))
        for h, r in ((.95, .05), (.52, .03)):
            p.pipe([(W[0] + (rb - .10) * math.cos(a), W[1] + (rb - .10) * math.sin(a), zd + h) for a in A], r, "gloss", GEEL, 8)
        for a in A[::4]:
            p.cyl((W[0] + (rb - .10) * math.cos(a), W[1] + (rb - .10) * math.sin(a), zd), (W[0] + (rb - .10) * math.cos(a), W[1] + (rb - .10) * math.sin(a), zd + .97), .045, "gloss", WIT, 8)
    ring(g, *W, rb - .06, zd + .95, zd - .2, [(math.radians(337), math.radians(383)), (math.radians(158), math.radians(202))], 32, .08)
    # stairs of crates to the top: from the back gate along the right
    P = [(4.0, -20.2, .05), (6.6, -19.3, 1.1), (7.6, -16.8, 2.2), (6.9, -14.6, 3.2), (W[0] + rb + .15, W[1], zd + .02)]
    T = treetjes(g, P, 21, 1.15, ("#e2b67a", "#d8a464"), .09, "wood", False)
    for e in (-1, 1):
        rl = [(x - e * .54 * math.cos(yaw), y - e * .54 * math.sin(yaw), z) for x, y, z, yaw in T]
        p.pipe([(x, y, z + .92) for x, y, z in rl], .05, "gloss", GROEN, 8), p.pipe([(x, y, z - .16) for x, y, z in rl], .07, "wood", "#a87a48", 7)
        for k, (x, y, z) in enumerate(rl):
            if k % 3 == 0:
                p.cyl((x, y, .04), (x, y, z + .94), .055, "gloss", WIT, 8), p.ball((x, y, z + 1.0), .085, "gloss", ROOD, 10, 6)
            g.doos(x - .06, x + .06, y - .06, y + .06, z + .92, z - .1)
    # the spout
    l = np.array(buig([(W[0] - rb + .25, W[1], zd + .04), (W[0] - rb - .5, W[1] + .05, zd), (W[0] - rb - 2.2, W[1] + .7, 3.02), (W[0] - rb - 4.0, W[1] + 2.2, 2.15), (W[0] - rb - 5.0, W[1] + 4.2, 1.38), (W[0] - rb - 4.6, W[1] + 6.2, .80), (W[0] - rb - 3.2, W[1] + 7.2, .46), (W[0] - rb - 2.2, W[1] + 7.4, .36)], 110))
    l[:, 2] = np.minimum.accumulate(l[:, 2] - np.arange(110) * 1e-4)
    goot(p, l, .56, blik, WIT, grond=lambda x, y: .05 if x < W[0] - rb - 1.0 else 9.), glij(g, l, 28)
    e_ = l[-1]                                             # drops and a puddle where the water would come out
    p.lathe([(1.7, .058), (0, .06)], "gloss", "#8fd6f0", 34, (e_[0] + 1.7, e_[1] + .1, 0))
    for k in range(9):
        a = k * 2.4
        ell(p, (e_[0] + 1.7 + 1.5 * math.cos(a) * ((k % 3) + 1) / 3, e_[1] + .1 + 1.3 * math.sin(a) * ((k % 3) + 1) / 3, .07), (.16, .16, .03), "#d8f4ff", "gloss", 12, 4)
    # the pumpkin house, carrots, cabbages, tomatoes, radishes
    pompoen(p, g, -7.0, -15.6, 1.95, 2.75, -.95)
    bed(-3.6, .1, -20.6, -18.4), bed(5.4, 9.0, -8.6, -6.2)
    for k, x in enumerate((-2.9, -1.75, -.6)):
        peen(p, x, -19.5, .46, 1.45 + .2 * (k % 2), rng), g.doos(x - .46, x + .46, -19.96, -19.04, 1.6)
    for k, (x, y) in enumerate(((6.2, -7.4), (8.1, -7.5))):
        for m in range(18):
            a, z = m * 2.4, .20 + .05 * m
            ell(p, (x + (.70 - .035 * m) * math.cos(a), y + (.70 - .035 * m) * math.sin(a), z), (.44, .36, .10), ("#9fdc6a", "#7fc850", "#c0ec8a")[m % 3], "gloss", 12, 6, R=rotz(a) @ roty(-.75))
        p.ball((x, y, .85), .46, "gloss", "#c8f09a", 16, 10), g.doos(x - .8, x + .8, y - .8, y + .8, 1.2)
    for k, (x, y) in enumerate(((8.6, -12.2), (9.0, -14.2), (-9.2, -11.0))):
        p.cyl((x, y, .04), (x, y, 3.3), .05, "wood", "#c8935a", 8), g.doos(x - .15, x + .15, y - .15, y + .15, 3.2)
        c = [(x + .16 * math.cos(t * 2.2 + k), y + .16 * math.sin(t * 2.2 + k), .05 + .42 * t) for t in np.linspace(0, 7, 34)]
        p.pipe(c, .045, "gloss", "#4f9f3a", 7)
        for m in range(6):
            a, z = m * 2.4 + k, .75 + .42 * m
            q = (x + .42 * math.cos(a), y + .42 * math.sin(a), z)
            p.ball(q, .25 - .012 * m, "gloss", ROOD if (m + k) % 4 else "#ffb03a", 16, 10), p.lathe([(.14, 0), (.03, .06)], "gloss", "#4f9f3a", 6, (q[0], q[1], z + .20 - .01 * m)), ell(p, (x - .40 * math.cos(a), y - .40 * math.sin(a), z + .2), (.34, .17, .03), "#5fb048", "gloss", 10, 5, R=rotz(a + PI) @ roty(.4))
    for k, (x, y) in enumerate(((-5.6, -3.7), (-4.5, -3.2), (-6.6, -4.6))):
        p.ball((x, y, .22), .34, "gloss", "#ff4f7f", 16, 10)
        for m in range(4):
            a = m * PI / 2 + k
            ell(p, (x + .16 * math.cos(a), y + .16 * math.sin(a), .80), (.09, .17, .36), "#5fb048", "gloss", 10, 6, R=rotz(a - PI / 2) @ rotx(-.35))
        g.doos(x - .3, x + .3, y - .3, y + .3, .5)
    # the tunnel of peas from the street side to the can
    Y = np.linspace(-3.4, -8.2, 7)
    for k, y in enumerate(Y):
        o = [(1.15 * math.cos(t) * (1 if abs(math.cos(t)) < 1 else 1), y, .04 + 2.55 * max(0., math.sin(t)) ** .8) for t in np.linspace(0, PI, 22)]
        p.pipe([(2.0 + u, y, w) for u, y, w in o], .06, "wood", "#c8935a", 8)
        for e in (-1, 1):
            g.doos(2.0 + e * 1.15 - .10, 2.0 + e * 1.15 + .10, y - .10, y + .10, 1.8)
        for m in range(11):
            t = PI * (m + .5) / 11
            u, w = 2.0 + 1.22 * math.cos(t), .06 + 2.62 * math.sin(t) ** .8
            for s in (-1, 1):
                ell(p, (u + .06 * s, y + .20 * s, w + .03), (.17, .26, .05), ("#6fc24a", "#4f9f3a", "#8fd85a")[(m + k + s) % 3], "gloss", 9, 5, R=roty(PI / 2 - t) @ rotz(.6 * s + m))
        for m in (3, 7) if k % 2 else (5,):
            t = PI * (m + .5) / 11
            u, w = 2.0 + 1.02 * math.cos(t), -.10 + 2.40 * math.sin(t) ** .8
            q = Part()
            ell(q, (0, 0, 0), (.09, .09, .42), "#7fcf50", "gloss", 10, 9)
            for b in range(4):
                q.ball((0, .065, -.24 + .16 * b), .075, "gloss", "#b4f07a", 9, 6)
            p.put(q, [(u, y, w - .25)], k)
    for e in (-1, 1):
        for h in (.55, 1.25, 1.9):
            u = 1.15 * math.sqrt(max(.05, 1 - (h / 2.55) ** 2.5))
            p.cyl((2.0 + e * u, Y[0], h), (2.0 + e * u, Y[-1], h), .03, "wood", "#c8935a", 6)
    # a giant butterfly, a bee, a snail of a scarecrow: a friendly man of straw
    q = Part()
    q.cyl((0, 0, 0), (0, 0, 2.2), .06, "wood", "#9a6a3c", 8), q.cyl((-1.0, 0, 1.75), (1.0, 0, 1.75), .05, "wood", "#9a6a3c", 8)
    q.lathe([(.44, .85), (.40, 1.3), (.30, 1.82), (.12, 1.95)], "fabric", "#e8433a", 18, (0, 0, 0), 60), q.lathe([(0, .84), (.44, .85)], "fabric", "#b8332a", 18)
    for e in (-1, 1):
        q.cyl((e * .25, 0, 1.75), (e * .95, 0, 1.75), .15, "fabric", "#e8433a", 12, .13)
        for k in range(7):
            a = k * .9
            q.cyl((e * .93, 0, 1.75), (e * 1.18, .10 * math.cos(a), 1.75 + .10 * math.sin(a)), .018, "wood", "#f0d070", 5)
        q.ball((e * .10, .235, 2.32), .035, "gloss", "#2a2a30", 8, 5), ell(q, (e * .17, .20, 2.18), (.06, .03, .045), "#ff9a8a", "gloss", 8, 5)
    q.ball((0, 0, 2.24), .28, "fabric", "#f0d8a0", 18, 12), q.pipe([(.13 * math.cos(t), .262, 2.20 + .10 * math.sin(t)) for t in np.linspace(PI * 1.1, PI * 1.9, 9)], .015, "gloss", "#7a2f1a", 6)
    q.lathe([(.60, 2.40), (.56, 2.43), (.27, 2.45), (.24, 2.78), (0, 2.86)], "wood", "#e8c060", 20, (0, 0, 0), 40), q.lathe([(.27, 2.43), (.60, 2.40)], "wood", "#c8a048", 20), q.lathe([(.275, 2.46), (.27, 2.56)], "gloss", ROOD, 20)
    p.put(q, [(-2.0, -17.3, .05)], .2, 1.15), g.doos(-2.3, -1.7, -17.6, -17.0, 2.6)
    bij(p, (7.2, -4.4, 1.75), .62)
    p.pipe(curve([(7.2, -4.4, .05), (7.25, -4.5, .8), (7.2, -4.4, 1.5)], 8), .025, "gloss", "#8a9aa2", 5)
    for x, y, h, c in ((9.6, -10.2, 2.6, "#ffd23f"), (-9.7, -13.2, 2.9, "#ffd23f"), (-8.8, -8.6, 2.3, "#ffb03a")):
        reuzenbloem(p, x, y, .05, h, .62, c, "#8a5a2a", rng), g.doos(x - .15, x + .15, y - .15, y + .15, 2.)
    g.speel("Tulip", 5.6, -3.2, .05, 0., .9, 0), g.speel("Tulip", 8.0, -4.9 - .6, .05, 0., .8, 4), g.speel("Pump", -9.0, -6.9, .05, .8, .9, 0), g.speel("Mushroom", -4.6, -17.9, .05, 0., .9, 4)
    padje(p, [(0, -.6), (1.4, -2.2), (2.0, -4.0)], 2, "#e0d0b0", rng)
    lantaarn(g, -2.6, -1.9, col="#4f9f3a"), lantaarn(g, 9.7, -16.6, col="#4f9f3a"), lantaarn(g, -5.6, -19.4, col="#4f9f3a")
    g.lamp(W[0], W[1], zd + 2.2, 220., "#ffd9a0"), g.lamp(2.0, -5.8, 2.2, 120., "#ffe0b0")
    g.top = (float(W[0]) - .5, float(W[1]), zd, 0.)
    g.mens(1, .4, -3.2, (-2.0, -9.), "Hop"), g.mens(0, -1.0, -2.4, (2.7, -13.6), "Photo")
    g.bek("Rain", W[0] - 3.4, W[1] + 3.6, 6.6)
    return g.klaar()


def lijst():
    return [("HofLaars", hoflaars), ("HofSlak", hofslak), ("HofTrein", hoftrein), ("HofZand", hofzand), ("HofGroente", hofgroente)]
