"""The hall under the crater: walls and vault in eight pieces, the ring round the lake, the island, the bridge, the chimney, the little cone in the crater.
What one can touch (Wand, Oever, Eiland, Gewelf in IslandTochtHol.h) lies inside what is drawn: the rock only ever goes outwards from there."""
from basis import *
VLOER, LAVA, HOOG = MAAT["vloer"], MAAT["lava"], MAAT["hoog"]
KRATER = 242.
PIJP = 7.6
DELEN = 8
ROTS, ROTS2, DONKER, GLOED, ROEST = "#4a4246", "#655b5c", "#1b181d", "#ff6a1c", "#74412f"
POORT = math.degrees(MAAT["poort"])


def gewelf(part):
    p = np.clip(part, 0, 1)
    return VLOER + HOOG * (.36 + .64 * np.sqrt(1 - p * p))


def aders(P, maat, breed, seed):
    """Cracks: 1 in the middle of one, 0 beside it."""
    r = Ruis(seed)
    Q = P / maat + .22 * np.stack([r(P + 5., maat * .5), r(P + 60., maat * .5), r(P + 130., maat * .5)], 1)
    a, b, _ = cellen(Q, seed)
    return 1 - ramp(b - a, 0., breed / maat)


def rotskleur(P, N, op, seed, warm):
    r = Ruis(seed)
    laag = .5 + .5 * np.sin(P[:, 2] * .55 + 2.2 * r(P, 26., 2) + .8 * r(P + 9., 6.))
    c = meng(kleur(ROTS), kleur(ROTS2), laag * .7 + .3 * np.clip(.5 + r(P, 3., 3), 0, 1))
    c = meng(c, kleur(ROEST), np.clip(r(P + 40., 17., 2) * 1.3 - .30, 0, .42))
    c = meng(c, kleur("#4b5a66"), np.clip(r(P + 90., 22., 2) * 1.5 - .3, 0, .6))
    c = c * (1 + .16 * r(P, .9, 2) + .10 * r(P + 3., .3))[:, None]
    c = meng(c, kleur(DONKER), np.clip((1 - op) * .85, 0, .85))
    as_ = ramp(N[:, 2], .45, .9)
    c = meng(c, kleur("#6f6764"), as_ * .45)
    c = meng(c, kleur(GLOED), np.clip(warm, 0, 1))
    return np.column_stack([np.clip(c, 0, 1), 1 - np.clip(warm, 0, 1) * .95]).astype(np.float32)


# The openings of the two tunnels in the wall: angle, height of the floor, half the width, how high.
def monden():
    uit = []
    for naam in ("gang", "klim"):
        t = np.asarray(MAAT[naam]); r, w, z, half, high = t[-1]; r0, w0 = t[-2][:2]
        c, s = math.cos(MAAT["poort"]), math.sin(MAAT["poort"])
        f = (81. - r0) / (r - r0) if r != r0 else 0.
        ww = w0 + (w - w0) * f
        x, y = c * 81. + s * ww, s * 81. - c * ww
        uit.append((math.degrees(math.atan2(y, x)), z, half, high))
    return uit


MOND = monden()


def schil(g0, g1, stap=.62):
    """Points of the wall and the vault between two angles: grid (angle, along the profile)."""
    n = int(round(math.radians(g1 - g0) * 82. / stap))
    G = np.linspace(g0, g1, n + 1)
    # The profile: from below the floor straight up, then the dome to the chimney. t in metres along it for a wall of 81 m.
    pr = [(1.0, LAVA - 1.5)] + [(1.0, z) for z in np.arange(LAVA, VLOER + HOOG * .36, stap)]
    hoek = np.linspace(0, PI / 2, int(PI / 2 * 78 / stap))[1:]
    top = [(math.cos(a), float(gewelf(math.cos(a)))) for a in hoek if math.cos(a) * 81. > PIJP]
    pr = np.array(pr + top + [(PIJP / 81., float(gewelf(PIJP / 81.)) + 3.)])
    R = tabel("wand", G)
    d = R[:, None] * pr[None, :, 0]
    d[:, -1] = PIJP
    A = np.radians(G)[:, None]
    P = np.stack([d * np.cos(A), d * np.sin(A), np.broadcast_to(pr[None, :, 1], d.shape)], 2)
    dr = np.gradient(pr[:, 0] * 81.); dz = np.gradient(pr[:, 1])
    l = np.hypot(dr, dz); nr, nz = dz / l, -dr / l                       # outwards: away from the middle
    Nu = np.stack([nr[None] * np.cos(A), nr[None] * np.sin(A), np.broadcast_to(nz[None], d.shape)], 2)
    return G, pr, P, Nu


def basalt(P, G, z):
    """Columns of basalt, as in an organ: how far their front stands out, and the joint between them."""
    a = np.radians(G) * 81.
    b = 1.75
    n = np.round(a / b)
    h = np.abs(np.sin(n * 12.9898) * 43758.5453) % 1.
    d = np.abs(a / b - n)
    return h, d, 14. + 26. * (np.abs(np.sin(np.round(n / 3) * 4.1 + 1.7)) ** 1.5) + 4. * h


def wand(k):
    g0, g1 = k * 360. / DELEN, (k + 1) * 360. / DELEN
    G, pr, P, Nu = schil(g0, g1)
    V, N = P.reshape(-1, 3), Nu.reshape(-1, 3)
    gg = np.repeat(G, len(pr)); z = V[:, 2]
    r = Ruis(31)
    # Buttresses and hollows, faces as rock breaks, here and there a bed that sticks out, then what is small. Low down all of it goes outwards; above reach it may lean over the hall.
    ruim = ramp(z, 27., 40.) * (1 - .6 * ramp(z, 92., 112.))                  # how much may come inwards here
    rug = np.abs(np.sin(np.radians(gg) * 5.5 + 1.1 * r(V * (1, 1, .35), 40., 2))) ** .7                      # great pillars of rock from the floor into the vault
    a, b, wie, scheef = cellen(V / (8.5, 8.5, 12.) + .16 * np.stack([r(V, 9.), r(V + 50., 9.), r(V + 90., 9.)], 1), 3, True)
    a2, b2, wie2, scheef2 = cellen(V / (2.9, 2.9, 3.8) + .14 * np.stack([r(V, 3.), r(V + 50., 3.), r(V + 90., 3.)], 1), 4, True)
    laag = z * .13 + 1.5 * r(V, 44., 2) + .25 * r(V, 7.); trap = laag - np.floor(laag); trap = np.where(trap < .86, trap * .25, .215 + (trap - .86) * 5.6) * np.clip(.4 + 1.5 * r(V + 200., 26.), 0, 1)
    uit = 4.4 - 4.6 * rug + 3.4 * r(V, 27., 2) + 1.35 * scheef + .8 * (wie % 7) / 7. + .55 * scheef2 + .25 * (wie2 % 5) / 5. + 1.2 * trap + .16 * r(V, 1.1, 2) - .45 * (1 - ramp(b - a, 0, .07)) - .16 * (1 - ramp(b2 - a2, 0, .09))
    # Three organs of basalt in the lower wall.
    h, d, top = basalt(V, gg, z)
    orgel = np.clip(.25 + 2.6 * r(np.stack([np.cos(np.radians(gg)) * 81, np.sin(np.radians(gg)) * 81, 0 * gg], 1) + 400., 38.), 0, 1) * ramp(z, top + .8, top)
    zuil = .30 + 1.9 * h + 1.0 * ramp(d, .30, .5)
    uit = uit * (1 - orgel) + zuil * orgel
    uit = np.where(uit < .12, .12 + (uit - .12) * ruim * .9, uit); uit = np.clip(uit, -3.4, 8.5)
    dak = ramp(z, 96., 118.)
    uit = uit * (1 - .55 * dak)
    # At the mouths of the tunnels the wall draws back into an arch; triangles inside it are left out.
    gat = np.zeros(len(V), bool)
    for hoek, zv, half, high in MOND:
        zij = np.radians((gg - hoek + 180.) % 360. - 180.) * 81.
        q = np.sqrt((zij / (half + .5)) ** 2 + (np.maximum(z - zv - high * .42, 0) / (high * .62)) ** 2)
        m = np.where(z < zv - .4, 9., q)
        gat |= m < 1.
        uit = np.where(m < 1.9, np.minimum(uit, .15 + np.clip(m - 1., 0, 1) * 6.), uit)
    V2 = V + N * uit[:, None]
    m_, n_ = len(G), len(pr)
    i, j = np.meshgrid(np.arange(m_ - 1), np.arange(n_ - 1), indexing="ij"); i, j = i.ravel(), j.ravel()
    q = np.stack([i * n_ + j, (i + 1) * n_ + j, (i + 1) * n_ + j + 1, i * n_ + j + 1], 1)
    T = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])
    fn = np.cross(V2[T[:, 1]] - V2[T[:, 0]], V2[T[:, 2]] - V2[T[:, 0]])
    if (fn * -N[T[:, 0]]).sum() < 0:
        T = T[:, ::-1]
    T = T[~gat[T].any(1)]
    Nn = geo.vertex_normals(V2, T)
    # Cavities: lower than their neighbourhood.
    U = uit.reshape(m_, n_)
    zacht = U.copy()
    for _ in range(5):
        zacht[1:-1] = (zacht[:-2] + zacht[2:] + 2 * zacht[1:-1]) / 4; zacht[:, 1:-1] = (zacht[:, :-2] + zacht[:, 2:] + 2 * zacht[:, 1:-1]) / 4
    op = np.clip(1 - (U - zacht).ravel() * .9, 0, 1)
    warm = aders(V, 12., .80, 5) * ramp(z, 46., 15.) * np.clip(.05 + 1.7 * r(V + 300., 21., 2), 0, 1) * (1 - orgel * .7)      # few cracks, and only low: the vault is for the dark
    p = Part()
    huid(p, "rots", V2, T, Nn, rotskleur(V2, Nn, op, 32, warm))
    # Stalactites and crystals that hang from the vault and stick out of the wall.
    g = np.random.default_rng(100 + k)
    for _ in range(17):
        rr = 81. * math.sqrt(g.uniform(.03, .72)); h_ = g.uniform(g0, g1)
        if rr < 15.: continue
        top_ = float(gewelf(rr / float(tabel("wand", h_)))); l = g.uniform(3.5, 13.) * (1.15 - rr / 110.)
        bas = pool(rr, h_, top_ + 1.8); t = np.linspace(0, 1, 9)
        Q = bas[None] - np.array([0, 0, 1.])[None] * (t * (l + 1.8))[:, None] + np.column_stack([r(np.column_stack([t * 3 + k, t * 0 + _, t * 0]), 1.) * .35, r(np.column_stack([t * 3 + k, t * 0 + _, t * 0 + 9]), 1.) * .35, 0 * t])
        s_ = l * .16 * (1 - t) ** 1.25 + .06 + .10 * np.sin(t * 21. + _) * (1 - t)
        a_ = np.arange(10) / 10 * 2 * PI; prof = np.stack([np.cos(a_) * (1 + .12 * np.sin(3 * a_ + _)), np.sin(a_)], 1)
        p.sweep(Q, prof, "rots", np.array([*(kleur(ROTS2) * g.uniform(.75, 1.05)), 1.], np.float32), True, False, True, hard=80, scale=s_)
    # Crystals grow in families: a big bunch with smaller ones round it, on a ledge, in a hollow or under the vault.
    kl = ["#35d6e8", "#5aa8ff", "#a46bff", "#ff6fc6", "#48e8a8"]
    def rots_(h_, z_):
        """Where the drawn wall is at this angle and height (as far as the profile goes straight up)."""
        i_ = int(np.argmin(np.abs(G - h_))); j_ = int(np.argmin(np.abs(pr[:, 1] - z_) + 9 * (pr[:, 0] < .30))); return V2[i_ * len(pr) + j_]
    for _ in range(4):
        h_ = g.uniform(g0 + 3, g1 - 3); z_ = (g.uniform(17., 26.), g.uniform(30., 50.), g.uniform(52., 80.), g.uniform(84., 104.))[_]; c_ = kl[(k + 2 * _) % 5]; c2 = kl[(k + 2 * _ + 1) % 5]
        if any(abs((h_ - hh + 180) % 360 - 180) < 11 and abs(z_ - zz - 3) < 13 for hh, zz, _a, _b in MOND): h_ = g0 + g1 - h_
        for n_ in range(int(g.integers(4, 7))):
            hh, zz = h_ + (0 if n_ == 0 else g.uniform(-7., 7.)), z_ + (0 if n_ == 0 else g.uniform(-6., 6.))
            if zz < 15.5: continue
            at = rots_(np.clip(hh, g0, g1), zz); op_ = unit(np.array([*(-at[:2] / 81.), g.uniform(.2, .9) if zz < 60. else g.uniform(-1.2, -.2)]))
            tros(p, at - op_ * .5, op_, (g.uniform(7., 11.) if n_ == 0 else g.uniform(2., 5.)) * (.8 + .2 * min(1., zz / 60.)), int(g.integers(9, 14) if n_ == 0 else g.integers(4, 8)), [c_, c_, c2], int(g.integers(1 << 30)), .75, "kristal", .55, .13)
    return p


def mond(x, y):
    """Before the mouth of the tunnel the ring is level: path and rails run out over it (hol::Vloer)."""
    c, s = math.cos(math.radians(POORT)), math.sin(math.radians(POORT)); u, w = x * c + y * s, x * s - y * c
    return np.where(u > 0, sm((np.abs(w) - 6.) / 8.), 1.)


def vloer(V):
    """The floor as the rules know it (hol::Vloer), without the bridge."""
    r = np.hypot(V[:, 0], V[:, 1]); g = np.degrees(np.arctan2(V[:, 1], V[:, 0]))
    o, e = tabel("oever", g), tabel("eiland", g)
    z = np.full(len(V), LAVA - 6.)
    ring = VLOER - 3.8 * sm((o + 1.7 - r) / 3.2) + .045 * np.maximum(0, r - o - 4.) * mond(V[:, 0], V[:, 1])
    eil = VLOER + .45 - 4.2 * sm((r - e + 1.6) / 3.1)
    return np.where(r > o - 6., ring, np.where(r < e + 6., eil, z)), o, e, r, g


def ring():
    """The ground round the lake: crust of old lava, ash, warm cracks towards the shore, loose stones."""
    G = np.linspace(0, 360, 1021)[:-1]
    t = np.linspace(0, 1, 86) ** 1.15
    o = tabel("oever", G) - 2.6; w = tabel("wand", G) + 7.6
    R_ = o[:, None] + (w - o)[:, None] * t[None]
    A = np.radians(G)[:, None]
    V = np.stack([R_ * np.cos(A), R_ * np.sin(A), 0 * R_], 2).reshape(-1, 3)
    z, ov, ev, r, g = vloer(V)
    n = Ruis(41)
    a, b, wie = cellen(V / (2.7, 2.7, 1.) + .25 * np.stack([n(V, 2.), n(V + 50., 2.), 0 * r], 1) * (1, 1, 0), 9)
    naad = 1 - ramp(b - a, .02, .13)
    droog = ramp(r - ov, .8, 4.)
    V[:, 2] = z + (.05 * n(V, 3., 2) + .035 * ((wie % 5) / 5. - .4) - .10 * naad) * np.clip(.4 + droog, 0, 1) - .05
    n_, m_ = len(G), len(t)
    i, j = np.meshgrid(np.arange(n_), np.arange(m_ - 1), indexing="ij"); i, j = i.ravel(), j.ravel(); i1 = (i + 1) % n_
    q = np.stack([i * m_ + j, i * m_ + j + 1, i1 * m_ + j + 1, i1 * m_ + j], 1)
    T = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])
    N = geo.vertex_normals(V, T)
    if N[:, 2].sum() < 0: T, N = T[:, ::-1], -N
    warm = naad * ramp(r - ov, 7.5, 1.5) * np.clip(.5 + 1.3 * n(V + 80., 7., 2), 0, 1) + ramp(z, LAVA + .70, LAVA + .15) * .8
    C = rotskleur(V, N, 1 - .75 * naad, 42, np.clip(warm, 0, 1))
    C[:, :3] = np.clip(meng(C[:, :3], kleur("#5d5453") * (1 + .14 * n(V, 1.4, 2))[:, None], .45 * droog), 0, 1)
    p = Part(); huid(p, "grond", V, T, N, C)
    # The pad where most feet go: trodden sand from the tunnel to the bridge and round to her nose.
    g_ = np.random.default_rng(5)
    keien(p, g_, 520, lambda: (g_.uniform(0, 360), g_.uniform(0, 1)))
    return p


def kei(p, at, s, g, c, mat="rots"):
    """One stone: a dented ball."""
    n, m_ = 9, 6
    th = np.linspace(0, PI, m_ + 1); ph = np.arange(n) / n * 2 * PI
    P = np.stack([np.sin(th)[:, None] * np.cos(ph), np.sin(th)[:, None] * np.sin(ph), np.cos(th)[:, None] * np.ones(n)], 2)
    d = g.uniform(.72, 1.12, (m_ + 1, n)); d[0] = d[0].mean(); d[-1] = d[-1].mean()
    P = P * d[..., None] * np.array([1, g.uniform(.7, 1.), g.uniform(.5, .8)]) * s @ rotz(g.uniform(0, 6.28)).T
    p.sheet(P + np.asarray(at, float) + (0, 0, s * .28), mat, np.array([*np.clip(kleur(c) * g.uniform(.75, 1.15), 0, 1), 1.], np.float32), None, False, False, True)


def keien(p, g, n, waar):
    for _ in range(n):
        h, f = waar()
        o, w = float(tabel("oever", h)), float(tabel("wand", h))
        r = o + 1.8 + (w - o - 1.) * (f ** .35)
        s = g.uniform(.10, .42) if g.random() < .85 else g.uniform(.5, 1.5)
        if s > .45 and r < w - 3.5: s *= .4
        zij = (h - POORT + 180) % 360 - 180
        if abs(zij) < 6 and s > .15: continue
        q_ = pool(r, h, 0.); kei(p, pool(r, h, VLOER + .045 * max(0, r - o - 4.) * float(mond(q_[0], q_[1]))), s, g, ROTS if g.random() < .6 else ROTS2)


def eiland():
    """The island: a drum of basalt in the lava with steps to a round place."""
    n = Ruis(51)
    G = np.linspace(0, 360, 241)[:-1]; t = np.concatenate([[0.], np.linspace(.10, 1, 40)])
    e = tabel("eiland", G) + 2.4
    A = np.radians(G)[:, None]; R_ = e[:, None] * t[None]
    V = np.stack([R_ * np.cos(A), R_ * np.sin(A), 0 * R_], 2).reshape(-1, 3)
    z, ov, ev, r, g = vloer(V)
    z = np.where(r < ev + 6., VLOER + .45 - 4.2 * sm((r - ev + 1.6) / 3.1), z)
    a, b, wie = cellen(V / (1.5, 1.5, 1.), 12); naad = 1 - ramp(b - a, .02, .10)
    V[:, 2] = z - .05 + .06 * ((wie % 5) / 5. - .4) * ramp(r, 4.6, 6.) - .07 * naad
    n_, m_ = len(G), len(t)
    i, j = np.meshgrid(np.arange(n_), np.arange(m_ - 1), indexing="ij"); i, j = i.ravel(), j.ravel(); i1 = (i + 1) % n_
    q = np.stack([i * m_ + j, i * m_ + j + 1, i1 * m_ + j + 1, i1 * m_ + j], 1)
    T = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])
    N = geo.vertex_normals(V, T)
    if N[:, 2].sum() < 0: T, N = T[:, ::-1], -N
    C = rotskleur(V, N, 1 - .8 * naad, 52, np.clip(naad * ramp(r, 8.5, 12.) + ramp(z, LAVA + .70, LAVA + .15), 0, 1))
    p = Part(); huid(p, "grond", V, T, N, C)
    g_ = np.random.default_rng(6)
    # A ring of carved stones round the lift, with runes that glow, and crystals between them.
    for k in range(10):
        h = 18. + k * 36.; zij = (h - POORT + 180) % 360 - 180
        if abs(zij) < 19: continue
        at = pool(9.2, h, VLOER + .35); R = rotz(math.radians(h))
        if k % 2:
            q_ = Part(); q_.box(-.42, .42, -.75, .75, -.4, 2.1 + .5 * g_.random(), "rots", np.array([*kleur("#7c6c66"), 1.], np.float32), .12)
            for z_ in (.55, 1.05, 1.55): q_.box(-.47, -.40, -.32 + g_.uniform(-.1, .1), .32 + g_.uniform(-.1, .1), z_, z_ + .13, "rots", np.array([1., .55, .18, .05], np.float32), .0)
            p.put(q_, [at], R=R @ rotx(g_.uniform(-.06, .06)))
        else: tros(p, at - (0, 0, .2), (g_.uniform(-.1, .1), g_.uniform(-.1, .1), 1), g_.uniform(1.8, 3.), 6, ["#35d6e8", "#a46bff"], int(g_.integers(1 << 30)), .6, "kristal", .6, .16)
    return p


def brug():
    """The bridge of stone from the ring to the island: an arch of blocks with a low edge on both sides and lanterns of crystal."""
    p = Part(); g = np.random.default_rng(7); c, s = math.cos(MAAT["poort"]), math.sin(MAAT["poort"])
    R = np.array([[c, s, 0], [s, -c, 0], [0, 0, 1.]])                      # x along (r), y to the right of whoever walks in (w)
    top = lambda r: VLOER + .35 + 3.1 * 4 * ((r - 12.5) / 40.) * (1 - (r - 12.5) / 40.)
    q = Part(); rs = np.linspace(11.6, 53.6, 43)
    def z_(r): return top(min(max(r, 12.5), 52.5)) - (.25 if r < 12.5 or r > 52.5 else 0)
    for a, b in zip(rs[:-1], rs[1:]):
        za, zb = z_(a), z_(b)
        w = -2.3
        while w < 2.29:
            w1 = min(2.3, w + g.uniform(.75, 1.3)); w1 = 2.3 if 2.3 - w1 < .4 else w1
            e = .022
            P = np.array([[a + e, w + e, za], [b - e, w + e, zb], [b - e, w1 - e, zb], [a + e, w1 - e, za]]) + (0, 0, g.uniform(-.02, .02))
            L = P - (0, 0, .55)
            k = np.array([*np.clip(kleur("#7d726e") * g.uniform(.78, 1.12), 0, 1), 1.], np.float32)
            F_ = [[0, 1, 2], [0, 2, 3]]; q.add("rots", np.concatenate([P, L]), F_ + [[4, 6, 5], [4, 7, 6]] + [t for i in range(4) for t in ([i, i + 4, (i + 1) % 4], [(i + 1) % 4, i + 4, (i + 1) % 4 + 4])], None, None, k)
            w = w1
        for zij in (-1, 1):
            w0 = zij * 2.32; h = .55 + .10 * math.sin(a * 2.2)
            q.boxes([[a + .02, b - .02, min(w0, w0 + zij * .5), max(w0, w0 + zij * .5), (za + zb) / 2 - 1.0, (za + zb) / 2 + h]], "rots", np.array([*np.clip(kleur("#665b59") * g.uniform(.8, 1.12), 0, 1), 1.], np.float32), .07)
        # The arch below.
        th = lambda r: min(z_(r) - .55, LAVA + 4.6 * math.sin(PI * min(1, max(0, (r - 15) / 35.))) + 0.) if 15 < r < 50 else LAVA - 1.
        za2, zb2 = th(a), th(b)
        P = np.array([[a, -2.6, za - .5], [b, -2.6, zb - .5], [b, 2.6, zb - .5], [a, 2.6, za - .5], [a, -2.6, za2], [b, -2.6, zb2], [b, 2.6, zb2], [a, 2.6, za2]])
        q.add("rots", P, [[4, 6, 5], [4, 7, 6], [0, 4, 1], [1, 4, 5], [2, 6, 3], [3, 6, 7]], None, None, np.array([*np.clip(kleur(ROTS) * g.uniform(.85, 1.1), 0, 1), 1.], np.float32))
    for r_ in (13.6, 23., 32.5, 42., 51.4):
        for zij in (-1, 1):
            z0 = z_(r_) + .5
            q.box(r_ - .34, r_ + .34, zij * 2.57 - .34, zij * 2.57 + .34, z0 - .6, z0 + .45, "rots", np.array([*kleur("#94847a"), 1.], np.float32), .08)
            tros(q, (r_, zij * 2.57, z0 + .38), (0, 0, 1), .95, 4, ["#ffb648", "#ff8a3c"], int(g.integers(1 << 30)), .45, "kristal", .8, .20)
    p.put(q, R=R)
    return p


def lava():
    """The lake itself, a flat net; the material makes it move. The fourth number: how near the shore (there it glows most)."""
    G = np.linspace(0, 360, 181)[:-1]; A = np.radians(G)
    t = np.linspace(0, 1, 22)
    e, o = tabel("eiland", G) - 2.2, tabel("oever", G) + 2.4
    R_ = e[:, None] + (o - e)[:, None] * t[None]
    V = np.stack([R_ * np.cos(A)[:, None], R_ * np.sin(A)[:, None], np.full(R_.shape, LAVA)], 2).reshape(-1, 3)
    n_, m_ = len(G), len(t)
    i, j = np.meshgrid(np.arange(n_), np.arange(m_ - 1), indexing="ij"); i, j = i.ravel(), j.ravel(); i1 = (i + 1) % n_
    q = np.stack([i * m_ + j, i * m_ + j + 1, i1 * m_ + j + 1, i1 * m_ + j], 1)
    T = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])
    N = np.broadcast_to([0, 0, 1.], V.shape)
    if np.cross(V[T[0, 1]] - V[T[0, 0]], V[T[0, 2]] - V[T[0, 0]])[2] < 0: T = T[:, ::-1]
    r = R_.ravel(); rand = np.maximum(ramp(np.repeat(e, m_) + 6.5 - r, 0, 4.), ramp(r - np.repeat(o, m_) + 6.5, 0, 4.))
    p = Part(); huid(p, "lava", V, T, N, np.column_stack([np.ones((len(V), 3)) * kleur("#ff7a22"), 1 - rand]))
    return p


def pijp():
    """The chimney: from the top of the vault up to the crater, ribbed by the steam, with rings of crystal that light up as he comes by."""
    z0, z1 = float(gewelf(PIJP / 81.)) + 1., MAAT["cone"] if "cone" in MAAT else 251.
    G = np.linspace(0, 360, 97)[:-1]; Z = np.linspace(z0, z1, int((z1 - z0) / .9))
    A, ZZ = np.meshgrid(np.radians(G), Z, indexing="ij"); n = Ruis(61)
    D = np.stack([np.cos(A), np.sin(A), 0 * A], 2).reshape(-1, 3); V0 = D * PIJP + np.stack([0 * A, 0 * A, ZZ], 2).reshape(-1, 3)
    uit = .25 + 1.0 * np.clip(n(V0, 7., 2) + .3, 0, 2) + .35 * n(V0, 1.8, 2) + .35 * (.5 + .5 * np.sin(np.degrees(A).ravel() * .35 + V0[:, 2] * .10))
    uit = np.clip(uit, .1, 3.) * ramp(V0[:, 2], z1 + 1., z1 - 9.) * ramp(V0[:, 2], z0 - 2., z0 + 6.)
    V = V0 + D * uit[:, None] * (1, 1, 0)
    n_, m_ = len(G), len(Z)
    i, j = np.meshgrid(np.arange(n_), np.arange(m_ - 1), indexing="ij"); i, j = i.ravel(), j.ravel(); i1 = (i + 1) % n_
    q = np.stack([i * m_ + j, i * m_ + j + 1, i1 * m_ + j + 1, i1 * m_ + j], 1)
    T = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])
    if (np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]) * -D[T[:, 0]]).sum() < 0: T = T[:, ::-1]
    N = geo.vertex_normals(V, T)
    warm = aders(V, 5., .5, 15) * (.35 + .65 * ramp(V[:, 2], 205., 120.))
    p = Part(); huid(p, "rots", V, T, N, rotskleur(V, N, np.clip(1.2 - uit * .5, 0, 1), 62, warm)); g = np.random.default_rng(8)
    kl = ["#35d6e8", "#5aa8ff", "#a46bff", "#ff6fc6", "#ffb648"]
    for k, z in enumerate(np.arange(z0 + 9., z1 - 12., 12.5)):
        for i in range(7):
            h = i * 360 / 7 + k * 17.; at = pool(PIJP + .7, h, z + g.uniform(-.8, .8)); tros(p, at, (*(-at[:2] / PIJP), g.uniform(0, .6)), g.uniform(.9, 1.7), 4, kl[k % 5], int(g.integers(1 << 30)), .5, "kristal", .7, .17)
    return p


def kegel():
    """The little cone in the crater lake, out of which the stone comes up: black crust in broken plates, with six threads of fire that run down it between banks of their own making."""
    n = Ruis(71); G = np.linspace(0, 360, 541)[:-1]; A = np.radians(G); t = np.linspace(0, 1, 118)[1:]
    pr = np.array([(25., 237.6), (22., 242.1)] + [(22. - 13.8 * q, KRATER + .35 + (251.6 - KRATER - .35) * (.72 * q + .28 * q * q * (3 - 2 * q))) for q in t] + [(7.9, 251.62), (7.6, 251.55), (7.1, 251.2), (6.8, 250.4), (6.6, 249.)])
    R_ = pr[None, :, 0] * np.ones((len(G), 1)); V = np.stack([R_ * np.cos(A)[:, None], R_ * np.sin(A)[:, None], np.broadcast_to(pr[None, :, 1], R_.shape)], 2).reshape(-1, 3)
    AA = np.repeat(A, len(pr)); D = np.stack([np.cos(AA), np.sin(AA), 0 * AA], 1); r = np.hypot(V[:, 0], V[:, 1]); z = V[:, 2]; buiten = ramp(r, 7.5, 8.6)
    a, b, wie, scheef = cellen(V / (2.7, 2.7, 2.) + .16 * np.stack([n(V, 2.4), n(V + 50., 2.4), n(V + 90., 2.4)], 1), 5, True); a2, b2, _ = cellen(V / (.9, .9, .8), 6); naad = 1 - ramp(b - a, 0, .09)
    stroom, bank = np.zeros(len(V)), np.zeros(len(V))
    for k in range(6):
        h = k * 1.047 + .35 * math.sin(k * 2.3); eind = (241., 241., 245.4, 241., 243.8, 241.)[k]; loop = h + .13 * np.sin(z * .75 + k * 1.9) + .05 * np.sin(z * 2.1 + k); d = np.abs((AA - loop + PI) % (2 * PI) - PI) * r + .10 * n(V, .9, 2)
        w = (.34 + .42 * ramp(z, 251., 242.5)) * ramp(z, eind, eind + 1.6); stroom = np.maximum(stroom, ramp(d, w, w * .30) * (w > .05)); bank = np.maximum(bank, np.exp(-((d - w * 1.5) / .30) ** 2) * (w > .05))
    uit = (.62 * scheef + .28 * n(V, 1.1, 2) + .10 * n(V, .4, 2) - .30 * naad - .10 * (1 - ramp(b2 - a2, 0, .12))) * (1 - .8 * stroom) + .22 * bank - .22 * stroom
    V = V + (D * .75 + np.array([0, 0, .6])) * (uit * buiten)[:, None]
    n_, m_ = len(G), len(pr); i, j = np.meshgrid(np.arange(n_), np.arange(m_ - 1), indexing="ij"); i, j = i.ravel(), j.ravel(); i1 = (i + 1) % n_
    q = np.stack([i * m_ + j, i * m_ + j + 1, i1 * m_ + j + 1, i1 * m_ + j], 1); T = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])
    N = geo.vertex_normals(V, T)
    if (N[:, 2] * (r > 7.8)).sum() < 0: T, N = T[:, ::-1], -N
    warm = np.maximum(stroom, .75 * naad * ramp(z, 245.5, 242.2) * np.clip(.3 + 1.4 * n(V + 20., 4.), 0, 1)); warm = np.maximum(warm, np.maximum(ramp(z, 242.75, 242.3) * ramp(z, 241.2, 241.9) * .8, ramp(7.35 - r, 0, .4) * .8))
    c = meng(kleur("#2b272b"), kleur("#4b4446"), np.clip(.5 + .7 * n(V, 2.2, 3) + .25 * scheef, 0, 1)) * (1 - .55 * naad)[:, None]; c = meng(c, kleur("#5f3a2c"), np.clip(n(V + 70., 5., 2) * 1.2 - .25, 0, .5)); c = meng(c, kleur(GLOED), np.clip(warm, 0, 1))
    p = Part(); huid(p, "grond", V, T, N, np.column_stack([np.clip(c, 0, 1), 1 - np.clip(warm, 0, 1) * .97])); return p


def krater():
    """The lake in the crater: a ring round the cone, moving like the one below."""
    z = KRATER + .35; G = np.linspace(0, 360, 145)[:-1]; A = np.radians(G); t = np.linspace(0, 1, 20); R_ = 20.6 + 41.4 * t[None] * np.ones((len(G), 1))
    V = np.stack([R_ * np.cos(A)[:, None], R_ * np.sin(A)[:, None], np.full(R_.shape, z)], 2).reshape(-1, 3); n_, m_ = len(G), len(t)
    i, j = np.meshgrid(np.arange(n_), np.arange(m_ - 1), indexing="ij"); i, j = i.ravel(), j.ravel(); i1 = (i + 1) % n_
    q = np.stack([i * m_ + j, i * m_ + j + 1, i1 * m_ + j + 1, i1 * m_ + j], 1); T = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])
    if np.cross(V[T[0, 1]] - V[T[0, 0]], V[T[0, 2]] - V[T[0, 0]])[2] < 0: T = T[:, ::-1]
    r = R_.ravel(); rand = np.maximum(ramp(r, 25.5, 22.), ramp(r, 38., 45.))
    p = Part(); huid(p, "lava", V, T, np.broadcast_to([0, 0, 1.], V.shape), np.column_stack([np.ones((len(V), 3)) * kleur("#ff7a22"), 1 - rand])); return p


def gordijn():
    """Half of the curtain of lava: strands from a ledge under the vault down to the bay. It stands round its own axis (x along the rails); the game slides it aside."""
    p = Part(); g = np.random.default_rng(9); n = Ruis(81)
    H = 78.; X = np.linspace(0, 9.5, 40); Z = np.linspace(0, H, 90); XX, ZZ = np.meshgrid(X, Z, indexing="ij")
    Y = .55 * n(np.stack([XX.ravel(), 0 * XX.ravel(), ZZ.ravel() * .10], 1), .9, 2).reshape(XX.shape) + .35 * np.sin(XX * 3.1)
    V = np.stack([XX + .25 * np.sin(ZZ * .12 + XX), Y, ZZ], 2)
    dun = ramp(n(np.stack([XX.ravel(), 0 * XX.ravel(), ZZ.ravel() * .05], 1) + 30., .8, 2), -.75, .1).reshape(XX.shape)
    C = np.ones((len(X) - 1, len(Z) - 1, 4), np.float32); C[..., :3] = kleur("#ff7a22"); C[..., 3] = np.clip(1 - dun[:-1, :-1], 0, 1)
    p.sheet(V, "val", C, np.stack([XX / 9.5, ZZ / H], 2), True, two=True)
    return p


def maak():
    uit = {"HalWand%d" % k: (lambda k=k: wand(k)) for k in range(DELEN)}
    uit.update(HalRing=ring, HalEiland=eiland, HalBrug=brug, HalLava=lava, HalPijp=pijp, HalKegel=kegel, HalKrater=krater, HalGordijn=gordijn)
    return uit
