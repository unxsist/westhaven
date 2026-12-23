"""The four tunnels. A front (portal) in gate axes: x to the right, y out of the mountain towards who comes, z up from the road; it stands at the end of
the tunnel and its wall 5.6 m inside. A lining (ring) lies along x, y to the right, z up, its middle at 0. The opening is that of the land itself:
half the road + 1.7 wide on each side, 7.2 high in the middle, 3.6 at the walls."""
from basis import *
from fjord import dwars, HOUT, HOUT2, WIT

HOOG = 7.2
BERG, HAVIK, WALVIS = 8.7, 7.45, 7.2             # half the width; the troll's is as wide as the hawk's


def boog(H, n=28, uit=0., hoog=HOOG, voet=0.):
    """The outline of the opening, from the left foot over the top to the right; uit: that much larger."""
    a = np.linspace(PI, 0, n + 1)
    q = np.column_stack([np.cos(a) * (H + uit), hoog * .5 + np.sin(a) * (hoog * .5 + uit)])
    return np.vstack([[(-H - uit, voet)], q, [(H + uit, voet)]])


def mos(k, plekken, rng, kleuren, r=(.34, .74), n=7, wijd=1.0):
    """Cushions of moss on a skin of clay, with a clean edge: round every (x, z) a few small ones that stand a hand's breadth out of it.
    Gives back where they are and which way is out, for `pollen`."""
    uit = []
    for x, z in plekken:
        for i in range(n):
            a, d = rng.uniform(0, 2 * PI), wijd * math.sqrt(rng.random())
            u, w = x + d * math.cos(a), z + d * math.sin(a) * .7
            y = k.voor(u, w)
            e = .08
            q = np.array([[u, y, w]] * 3)
            s = np.array([k.veld(q[j] + e * np.eye(3)[j]) - k.veld(q[j] - e * np.eye(3)[j]) for j in range(3)], float)
            m = np.linalg.norm(s)
            if y == 0. or m < 1e-6:
                continue
            uit.append((np.array([u, y, w]), s / m, rng.uniform(*r) * (1. - .45 * d / wijd), kleuren[rng.integers(len(kleuren))]))
    for at, om, straal, kleur in uit:
        k.bol(tuple(at - om * straal * .58), (straal,) * 3, kleur, .07)
    return uit


def pollen(p, uit, rng, kleuren, h=.55, deel=.5):
    """Tufts of grass on those cushions: blades that grow out of the skin and then bend up and over."""
    for at, om, straal, _ in uit:
        if rng.random() > deel or om[2] < -.35:
            continue
        for j in range(7):
            b = rng.uniform(0, 2 * PI)
            zij = np.array([math.cos(b), math.sin(b), 0.])
            op = om * .55 + np.array([0, 0, .75])
            hh = h * rng.uniform(.7, 1.35)
            q = np.array([at + om * straal * .30, at + om * straal * .42 + op * hh * .75 + zij * hh * .22, at + om * straal * .42 + op * hh * 1.0 + zij * hh * .75])
            w = np.array([-math.sin(b), math.cos(b), 0]) * .062
            p.sheet(np.stack([q - w * [[1], [.8], [.05]], q + w * [[1], [.8], [.05]]], 1), "verf", rgb(kleuren[j % len(kleuren)]), None, True, two=True)


def front(p, H, mat, kleur, rand, randkleur, blok=1.3, top=5.2, breed=11., seed=1, rechts=None, voet=-3.):
    """The wall that closes the hill round the opening: blocks, each a little different, a crown that steps down to both sides.
    rechts: how wide the right wing is when something passes there. voet: how deep the wings go where the land falls away beside the road."""
    rng = np.random.default_rng(seed)
    W = H + breed
    n = 44
    WR = W if rechts is None else H + rechts
    u = np.linspace(-W, WR, n + 1)
    u[np.abs(u + H).argmin()], u[np.abs(u - H).argmin()] = -H, H
    kroon = lambda x: np.where(np.abs(x) < H + 3, HOOG + top, HOOG + top - 1.2 + (3.2 - HOOG - top + 1.2) * np.clip((np.abs(x) - H - 3) / 8., 0, 1))
    gat = lambda x: HOOG * (.5 + .5 * math.sqrt(max(0., 1 - (x / H) ** 2)))
    for i in range(n):
        a, b = u[i], u[i + 1]
        open_ = abs((a + b) / 2) < H
        la, lb = (gat(a), gat(b)) if open_ else (voet, voet)
        ta, tb = float(kroon(a)), float(kroon(b))
        k = max(1, int((min(ta, tb) - max(la, lb)) / blok))
        for j in range(k):                                 # laid in courses, every other one shifted half a block
            f0, f1 = j / k, (j + 1) / k
            q = np.array([(a, la + (ta - la) * f0), (b, lb + (tb - lb) * f0), (b, lb + (tb - lb) * f1), (a, la + (ta - la) * f1)])
            y = -5.6 + rng.uniform(-.10, .10)
            c = q.mean(0)
            q = c + (q - c) * .965
            col = tone(kleur, float(rng.uniform(.84, 1.12)))
            p.sheet(np.array([[(q[0][0], y, q[0][1]), (q[1][0], y, q[1][1])], [(q[3][0], y, q[3][1]), (q[2][0], y, q[2][1])]]), mat, rgb(col) if isinstance(col, str) else col, None, False, two=True)
        # behind the joints, on top and under the arch
        p.sheet(np.array([[(a, -5.74, la), (b, -5.74, lb)], [(a, -5.74, ta), (b, -5.74, tb)]]), mat, rgb(tone(kleur, .55)) if isinstance(tone(kleur, .55), str) else tone(kleur, .55), None, False, two=True)
        p.sheet(np.array([[(a, -5.5, ta), (b, -5.5, tb)], [(a, -10.6, ta), (b, -10.6, tb)]]), mat, kleur if not isinstance(kleur, str) else rgb(kleur), None, False, two=True)
        if open_:
            p.sheet(np.array([[(a, -5.5, la), (b, -5.5, lb)], [(a, -10.8, la), (b, -10.8, lb)]]), mat, rgb(kleur), None, True, two=True)
    for s in (-1, 1):
        p.box(s * H, s * (H + .14), -10.8, -5.5, -1, HOOG * .5, mat, rgb(kleur), 0)
        w = W if s < 0 else WR
        p.box(s * w - .1, s * w + .1, -10.6, -5.5, voet, float(kroon(w)) + .2, mat, rgb(kleur), 0)
    p.box(-H - .3, H + .3, -5.8, .3, -.4, .02, "concrete", "#8f897d", 0)           # the first metres of the floor
    if rand:                                               # the stones round the opening
        q = boog(H, 20, .62)
        for i in range(len(q) - 1):
            a, b = q[i], q[i + 1]
            m = max(1, int(np.linalg.norm(b - a) / 1.0))
            for j in range(m):
                c0, c1 = a + (b - a) * j / m, a + (b - a) * (j + 1) / m
                d = unit(c1 - c0)
                nn = np.array([-d[1], d[0]])
                L = np.linalg.norm(c1 - c0) * .47
                M = np.stack([np.array([d[0], 0, d[1]]), np.array([0, 1, 0]), np.array([nn[0], 0, nn[1]])], 1)
                c = (c0 + c1) / 2
                p.boxes([[c[0] - L, c[0] + L, -5.95, -5.25, c[1] - .62, c[1] + .62]], rand, tone(randkleur, float(rng.uniform(.9, 1.08))), .07, M)
    return p


def rotsring(H, L, kleuren, ruw, grof, seed, mat="rots", n=30, m=22, ribbel=0.):
    """A lining of bare rock, L metres long, that fits on itself at both ends."""
    p = Part()
    x = np.linspace(-L / 2, L / 2, m + 1)
    b = boog(H, n - 2, .15, voet=-.6)
    m0 = np.array([0., HOOG * .42])
    X, K = np.meshgrid(x, np.arange(len(b)), indexing="ij")
    P = np.stack([X, b[K, 0], b[K, 1]], 2)
    uit = unit(b - m0)
    def bult(Q):
        return ruis(Q, grof, seed)
    w = (x + L / 2)[:, None] / L
    d = bult(P) * (1 - w) + bult(P - [L, 0, 0]) * w
    vast = np.clip((b[K, 1] - .2) / 1.4, .25, 1)
    D = (.18 + ruw * np.maximum(-.25, d)) * vast
    P[..., 1] += uit[K, 0] * D
    P[..., 2] += uit[K, 1] * D
    k = np.array([rgb(c)[:3] for c in kleuren])
    t = np.clip(.5 + .8 * d, 0, .999) * (len(k) - 1)
    i = t.astype(int)
    C = k[i] + (k[np.minimum(i + 1, len(k) - 1)] - k[i]) * (t - i)[..., None]
    C = np.concatenate([C, np.full((*C.shape[:2], 1), .85)], 2)
    C = (C[:-1, :-1] + C[1:, 1:]) / 2
    p.sheet(P, mat, C.astype(F), None, True, flip=False, two=True)
    # Two pieces that meet in a bend open a little: behind the slit there is dark rock and not the sky.
    x = np.array([-L / 2 - 1.6, L / 2 + 1.6])
    b = boog(H, 20, .15 + .18 + ruw * .9 + .5, voet=-1.2)
    p.sheet(np.stack([np.repeat(x[:, None], len(b), 1), np.repeat(b[None, :, 0], 2, 0), np.repeat(b[None, :, 1], 2, 0)], 2), mat, rgb("#15171a"), None, True, two=True)
    return p


def vloer(p, H, L, kleur="#8f897d", stoep="#bdb6a6", band=("#e8e4d8", "#c0392b")):
    """The strips beside the road, and the bumper along both walls."""
    p.box(-L / 2, L / 2, -H - .3, H + .3, -.3, .02, "concrete", kleur, 0)
    for s in (-1, 1):
        p.box(-L / 2, L / 2, s * (H - .70), s * H, 0, .25, "steenrond", stoep, .03)
        n = max(2, int(round(L / 2.5)))
        for i in range(n):
            p.box(-L / 2 + L * i / n, -L / 2 + L * (i + 1) / n, s * (H - .12), s * (H + .05), .84, 1.16, "paint", band[i % 2], .02)


# ------------------------------------------------------------------ the mountain tunnel: a crown of ice crystals, crystals that glow inside
IJS = ("#d9f4ff", "#9fdcff", "#5fb8f5", "#8f9cff")


def kristal(p, at, richting, lang, dik, kleur, mat="ijs", zijden=6, seed=0):
    """One crystal: a six-sided spike with a cut tip."""
    d = unit(np.asarray(richting, float))
    s = unit(np.cross(d, (0.31, .2, .93)))
    u = np.cross(d, s)
    rng = np.random.default_rng(seed)
    a = np.arange(zijden) / zijden * 2 * PI + rng.uniform(0, 1)
    r = dik * rng.uniform(.8, 1.15, zijden)
    ring = lambda t, f: np.asarray(at) + d * lang * t + (np.cos(a)[:, None] * s + np.sin(a)[:, None] * u) * (r * f)[:, None]
    R = [ring(-.08, .75), ring(.18, 1.), ring(.72, .86), ring(1., .06)]
    for i in range(3):
        for k in range(zijden):
            q = np.array([[R[i][k], R[i][(k + 1) % zijden]], [R[i + 1][k], R[i + 1][(k + 1) % zijden]]])
            p.sheet(q, mat, rgb(tone(kleur, float(rng.uniform(.86, 1.14)))) if isinstance(tone(kleur, 1.), str) else tone(kleur, float(rng.uniform(.86, 1.14))), None, False, two=True)


def bergpoort(smal=False):
    """smal: the railway comes past close to its right: a short wing on a deep foot there, and a shoulder of rock behind it where the hill falls away."""
    p = Part()
    H = BERG
    front(p, H, "steenblok", "#a9b0b8", "steenrond", "#dfe7ee", seed=3, **(dict(rechts=4.6, voet=-7.4) if smal else {}))
    if smal:
        r = Klei(1.6)
        for at, maat, kl in (((10.0, -13.0, 1.0), (3.1, 4.6, 9.6), "#7f8a94"), ((10.2, -17.4, 2.4), (3.1, 4.6, 8.4), "#8d97a1"), ((9.8, -22.0, 4.0), (3.0, 4.8, 6.9), "#7a848e"),
                             ((11.6, -11.6, -4.6), (2.3, 3.6, 5.0), "#6d7781"), ((11.9, -16.2, -2.6), (2.2, 3.8, 5.2), "#7c8791"), ((6.6, -13.6, 9.6), (5.4, 3.4, 2.4), "#98a2ab"), ((11.4, -20.6, 1.0), (2.3, 3.6, 4.6), "#87919b")):
            r.bol(at, maat, kl)
        for at, maat in (((13.0, -12.6, 5.4), (2.0, 1.4, 1.9)), ((12.6, -15.2, 7.4), (1.8, 1.5, 1.6)), ((12.9, -18.6, 4.9), (1.7, 1.6, 2.0)), ((12.8, -14.2, 1.2), (1.9, 1.6, 2.2)), ((12.4, -19.8, 1.0), (1.6, 1.5, 1.8))):
            r.blok(at, maat, "#848f99", .35, .5, R=rotz(at[1] * .7) @ np.array([[1, 0, 0], [0, math.cos(at[2]), -math.sin(at[2])], [0, math.sin(at[2]), math.cos(at[2])]]))      # broken edges, no ball of dough
        r.blok((0, -18., 0), (H + .35, 30., HOOG * .5), None, .1, .3, cut=True).bol((0, -18., HOOG * .5), (H + .4, 90., HOOG * .5 + .45), None, .3, cut=True)   # and never into the tunnel
        r.af(p, .30, mat="rots", ruw=.55, grof=1.7, kleur=.16)
        w = Klei(.5)
        for at, maat in (((9.6, -13.4, 10.5), (2.9, 3.4, .9)), ((10.2, -18.0, 10.5), (2.7, 3.2, 1.0)), ((6.2, -13.8, 11.9), (4.4, 2.8, .9)), ((12.9, -13.6, 7.6), (1.5, 1.7, .5)), ((12.6, -17.9, 6.9), (1.3, 1.5, .45)), ((13.0, -15.0, 3.4), (1.4, 1.7, .4))):
            w.bol(at, maat, "#f6fbff", .5)                 # snow on its ledges
        w.af(p, .22, mat="sneeuw", ruw=.10, grof=1.2, kleur=.03, shine=.3)
    rng = np.random.default_rng(12)
    q = boog(H, 40, 1.5)
    n = len(q)
    for i in range(46):                                    # the crown: a fan of spikes round the arch, longest at the top
        t = .05 + .90 * (i + .5) / 46
        s = t * (n - 1)
        a = int(s)
        c = q[a] + (q[a + 1] - q[a]) * (s - a)
        weg = unit(c - np.array([0, 2.6]))
        L = (1.6 + 3.4 * math.sin(PI * t) ** 1.5) * rng.uniform(.65, 1.2)
        kristal(p, (c[0], -5.3 + rng.uniform(-.2, .5), c[1]), (weg[0] + rng.uniform(-.2, .2), rng.uniform(.10, .75), weg[1] + rng.uniform(-.2, .2)), L, rng.uniform(.26, .52), IJS[i % 4], seed=i)
    for s in ((-1,) if smal else (-1, 1)):                 # two great clusters at the foot (where the hill falls away there is no ground for one)
        for i in range(9):
            a = rng.uniform(-.7, .7)
            kristal(p, (s * (H + 2.6 + rng.uniform(-.9, .9)), -4.6 + rng.uniform(-.5, .9), -.5), (s * .25 + a * .6, .35 + rng.uniform(-.3, .3), 1.), rng.uniform(1.8, 5.0), rng.uniform(.30, .62), IJS[(i + 1) % 4], seed=70 + i)
    # snow on the crown and icicles from it
    k = Klei(.6)
    for i in range(23):
        x = -H - 10 + (2 * H + 20) * i / 22
        if smal and x > H + 4.2:
            continue
        z = HOOG + 5.2 if abs(x) < H + 3 else HOOG + 4. + (3.2 - HOOG - 4.) * min(1, (abs(x) - H - 3) / 8)
        k.bol((x, -7.4, z + .25), (1.15, 2.7, .62 + .16 * math.sin(i * 2.3)), "#f6fbff")
    k.af(p, .17, mat="sneeuw", ruw=.05, grof=1.2, kleur=.03, shine=.3)
    for i in range(40):
        x = rng.uniform(-H - 2.8, H + 2.8)
        L = rng.uniform(.35, 1.3)
        p.cyl((x, -4.95, HOOG + 5.1), (x, -4.95, HOOG + 5.1 - L), .085, "ijs", IJS[0], 7, .008)
    return dwars(p)


def bergring(L=10.):
    p = rotsring(BERG, L, ("#5d6873", "#8794a0", "#b3c0cb"), .85, 2.6, 5)
    vloer(p, BERG, L, band=("#e8f4ff", "#3f8fd8"))
    # a rib of snow-white stone over the vault every ten metres
    for i, (a, b) in enumerate(zip(boog(BERG, 18, -.05)[:-1], boog(BERG, 18, -.05)[1:])):
        d = unit(b - a)
        M = np.stack([np.array([0, d[0], d[1]]), np.array([1., 0, 0]), np.array([0, -d[1], d[0]])], 1)
        c = (a + b) / 2
        h = np.linalg.norm(b - a) * .5
        p.put(Part().box(-h, h, -.34, .34, -.05, .42, "steenrond", tone("#dfe7ee", 1 - .06 * (i % 2)), .05), [(0, c[0], c[1])], R=M)
    return p


def kristallen(seed, kleur):
    """A cluster of glowing crystals for the wall: grows from the origin along y+ (out of the wall) and up."""
    p = Part()
    rng = np.random.default_rng(seed)
    for i in range(11):
        d = (rng.uniform(-.9, .9), rng.uniform(.25, 1.), rng.uniform(-.2, 1.1))
        kristal(p, (rng.uniform(-.5, .5), -.1, rng.uniform(-.35, .35)), d, rng.uniform(.6, 1.9), rng.uniform(.13, .30), kleur if i % 3 else "#ffffff", "straal", seed=seed * 20 + i)
    return p


# ------------------------------------------------------------------ the hawk tunnel: a hawk with its wings round the arch; painted birds that fly when he drives
VEER = ("#7a4526", "#9c5c30", "#c98a4a", "#efd2a0")


def havikpoort():
    p = Part()
    H = HAVIK
    front(p, H, "steenblok", "#d9a066", None, None, seed=5, voet=-7.4)            # the land falls away on its right
    k = Klei(.8)
    # the wings follow the arch down to the ground: three rows of feathers
    q = boog(H, 40, 0)
    def langs(t, uit):
        r = boog(H, 40, uit)
        s = t * (len(r) - 1)
        a = min(int(s), len(r) - 2)
        return r[a] + (r[a + 1] - r[a]) * (s - a)
    for s in (-1, 1):
        pad = [langs(.5 + s * t, 1.7) for t in (.06, .16, .28, .40, .47)]
        k.buis([(c[0], -4.9, c[1]) for c in pad], [1.35, 1.3, 1.1, .8, .5], VEER[0], .6)
        for r, (n, d0, d1, y, kl) in enumerate(((13, .9, 3.2, -5.0, VEER[1]), (13, 1.6, 4.6, -5.25, VEER[2]), (12, 2.4, 6.1, -5.45, VEER[0]))):
            for i in range(n):
                t = .07 + .42 * (i + .5) / n
                a, b = langs(.5 + s * t, d0), langs(.5 + s * min(.499, t + .035), d1 * (1.05 - .35 * (i / n)))
                k.buis([(a[0], y + .25, a[1]), (b[0], y - .05, b[1])], [.40, .20], kl, .07)
    # the breast over the arch, light with dark drops
    k.bol((0, -4.6, HOOG + 1.9), (2.5, 1.7, 2.5), VEER[3], .8)
    rng = np.random.default_rng(3)
    for i in range(26):
        k.bol((rng.uniform(-2.0, 2.0), -3.0, HOOG + .4 + rng.uniform(0, 3.0)), (.13, 1.2, .26), VEER[0], .06, only=True)
    k.bol((0, -4.7, HOOG + 4.2), (1.9, 1.7, 1.6), VEER[1], .7)
    for s in (-1, 1):                                      # claws that hold the edge of the arch
        k.buis([(s * 1.5, -4.2, HOOG + .7), (s * 1.6, -3.5, HOOG + .25)], [.62, .46], VEER[3], .4)
        for i in (-1, 0, 1):
            k.buis([(s * 1.6 + i * .30, -3.5, HOOG + .25), (s * 1.6 + i * .42, -2.9, HOOG + .15), (s * 1.6 + i * .42, -2.85, HOOG - .45)], [.23, .19, .05], "#ffc23a", .08)
    k.af(p, .12, ruw=.05, grof=.5, kleur=.10, shine=.08)
    return dwars(p)


def havikkop():
    """Its head: turns about the neck at the origin, looks along +x."""
    k = Klei(.4)
    k.bol((.1, 0, .7), (1.55, 1.35, 1.35), VEER[1])
    k.buis([(-.3, 0, -.6), (0, 0, .4)], [1.45, 1.3], VEER[1])
    for s in (-1, 1):
        k.bol((.95, s * .55, .35), (.75, .60, .55), VEER[3], .25)
        k.buis([(1.45, s * .30, 1.28), (.75, s * 1.05, 1.42), (-.4, s * 1.25, 1.35)], [.20, .26, .10], VEER[0], .12)     # the stern brow
    k.buis([(1.35, 0, .80), (2.05, 0, .72), (2.42, 0, .25), (2.32, 0, -.22)], [.46, .38, .22, .04], "#ffc23a", .10)
    k.buis([(2.18, 0, .30), (2.42, 0, -.05), (2.34, 0, -.30)], [.17, .15, .04], "#3a2a20", .08)
    p = Part()
    k.af(p, .075, ruw=.03, grof=.3, kleur=.09, shine=.12)
    return p


def havikring(L=5.):
    """Smooth plaster, warm as sand below and going over into evening sky above."""
    p = Part()
    b = boog(HAVIK, 34, .12, voet=-.6)
    x = np.linspace(-L / 2, L / 2, 3)
    P = np.stack([np.repeat(x[:, None], len(b), 1), np.repeat(b[None, :, 0], 3, 0), np.repeat(b[None, :, 1], 3, 0)], 2)
    z = (b[:-1, 1] + b[1:, 1]) / 2
    ks = [(0., "#c9743f"), (1.2, "#e8a45a"), (2.6, "#ffd48a"), (4.2, "#ffe9b8"), (5.4, "#bfe3f2"), (7.4, "#6fb7e8")]
    C = np.array([[np.interp(v, [q[0] for q in ks], [rgb(q[1])[c] for q in ks]) for c in range(3)] + [.7] for v in z])
    p.sheet(P, "verf", np.repeat(C[None], 2, 0).astype(F), None, True, two=True)
    vloer(p, HAVIK, L, kleur="#a98a68", stoep="#d9b98a", band=("#fff1d8", "#b5452f"))
    for q in (-1, 1):                                      # hills painted along the foot
        for i in range(5):
            u = -L / 2 + L * (i + .5) / 5
            zz = 1.35 + .5 * math.sin(i * 2 * PI / 5) + .25
            p.sheet(np.array([[(u - L / 10, q * (HAVIK + .06), 1.1), (u + L / 10, q * (HAVIK + .06), 1.1)], [(u - L / 10, q * (HAVIK + .06), 1.35 + .5 * math.sin((i - .5) * 2 * PI / 5) + .25), (u + L / 10, q * (HAVIK + .06), 1.35 + .5 * math.sin((i + .5) * 2 * PI / 5) + .25)]]), "verf", rgb("#a8552f"), None, False, two=True)
    return p


def vliegbeeld(f, n=8):
    """One picture of the bird in flight, painted flat on the wall: 3.6 m long along x, its middle at the origin, facing y+. f of n: how the wings stand."""
    p = Part()
    w = math.cos(f / n * 2 * PI)                           # 1: up, -1: down
    lift = .16 * -math.sin(f / n * 2 * PI)
    lijf = [(1.75, .06), (1.45, .22), (1.05, .28), (.3, .30), (-.7, .20), (-1.3, .14), (-1.95, .38), (-1.80, 0), (-1.95, -.30), (-1.3, -.10), (-.6, -.24), (.3, -.32), (1.0, -.22), (1.4, -.06)]
    up = lambda pts, col, y: p.put(upright(Part(), [(a, b + lift) for a, b in pts], (), y, .02, "verf", col))
    def vleugel(schaal, dx, col, col2, y):
        h = 1.75 * w * schaal
        tip = (-.75 + dx, .1 + h)
        pts = [(.75 + dx, .12), (.55 + dx, .10 + h * .55), (.05 + dx, .12 + h * .92), tip, (-1.0 + dx, .02 + h * .80), (-.85 + dx, .06 + h * .55), (-.75 + dx, .06 + h * .3), (-.45 + dx, .04)]
        if w * schaal < 0:
            pts = pts[::-1]
        up(pts, col, y)
        pts2 = [(a * .80 + dx * .2 + .02, .06 + (b - .06) * .70) for a, b in pts]
        up(pts2, col2, y + .015)
    vleugel(.86, .25, "#6a3a20", "#8a5230", .02)
    up(lijf, "#8a4f2a", .05)
    up([(1.0, .02), (.3, -.02), (-.6, -.06), (-.6, -.20), (.3, -.28), (.95, -.18)], "#f3dcb0", .07)
    up([(1.75, .10), (2.02, -.02), (1.70, -.06)][::-1], "#ffc23a", .07)
    p.put(Part().ball((1.42, .085, .10 + lift), (.075, .02, .075), "verf", "#fff6e0", 10, 6)).put(Part().ball((1.44, .10, .10 + lift), (.04, .02, .04), "verf", "#14181c", 8, 6))
    vleugel(1., 0., "#9c5c30", "#c98a4a", .09)
    return p


# ------------------------------------------------------------------ the troll tunnel: a troll as big as a hill holds its mouth open
MOSSEN = ("#6b7a38", "#7f8c45", "#586b33", "#8d9a55")
MOS, HUID, HUID2 = "#5f8a3f", "#8f8b78", "#a9a48c"


def trolpoort():
    p = Part()
    H = HAVIK
    front(p, H, "kei", "#8d857a", None, None, seed=8)
    k = Klei(1.1)
    lip = boog(H, 30, 1.25)
    k.buis([(x, -4.4, z) for x, z in lip[1:-1]], 1.55, HUID, 1.1)                                     # the lips are the arch
    k.buis([(x * .985, -3.35, z) for x, z in boog(H, 30, .75)[1:-1]], .62, "#a5705c", .35)
    k.bol((0, -5.6, 13.4), (10.6, 4.2, 6.4), HUID, 1.4)                                                 # the head
    for s in (-1, 1):
        k.bol((s * 9.2, -4.8, 7.6), (3.6, 3.2, 3.8), HUID, 1.3)                                          # cheeks
        k.bol((s * 9.4, -2.6, 7.4), (1.9, .9, 1.5), "#b5776a", .7, only=True)
        k.bol((s * 10.6, -5.6, 1.5), (3.0, 2.8, 4.2), HUID, 1.2)
        # ears like shovels, with hair in them
        k.buis([(s * 9.6, -5.6, 14.0), (s * 13.4, -5.2, 15.6), (s * 16.2, -4.8, 18.6)], [2.3, 1.75, .35], HUID, .8)
        k.buis([(s * 11.2, -3.9, 14.7), (s * 13.6, -3.6, 15.9), (s * 15.2, -3.7, 17.6)], [1.05, .85, .2], "#a5705c", .4)
        # sockets, brows
        k.bol((s * 3.7, -1.5, 14.5), (1.9, 1.5, 1.8), None, .6, cut=True)
        k.buis([(s * 1.4, -1.2, 16.4), (s * 3.9, -.9, 17.3), (s * 6.6, -1.9, 16.3)], [.75, .95, .5], MOS, .5)
        k.buis([(s * 5.6, -2.4, HOOG - 1.0), (s * 5.5, -2.0, HOOG - 2.6)], [.62, .16], "#f3ead0", .15)       # two teeth that stick out; the lowest at 4.6 beside the lanes
    # the nose: a great potato, with a wart
    k.buis([(0, -2.2, 15.4), (0, .6, 13.2), (0, 1.8, 11.6)], [1.2, 1.7, 2.15], HUID2, .9)
    for s in (-1, 1):
        k.bol((s * 1.65, 1.1, 11.2), (1.15, 1.2, 1.0), HUID2, .5).bol((s * 1.0, 2.0, 10.1), (.5, .5, .5), "#4a4238", .2, cut=True)
    k.bol((1.3, 3.0, 12.7), .42, "#a5705c", .15).buis([(1.3, 3.3, 13.0), (1.5, 3.9, 13.6)], [.05, .03], "#3a3a30", .02)
    rng = np.random.default_rng(4)
    plek = []                                              # moss in the folds of its skin: not on its nose, its eyes or its mouth
    while len(plek) < 24:
        a = rng.uniform(.12, PI - .12)
        x, z = math.cos(a) * rng.uniform(7.4, 10.6), 8.6 + math.sin(a) * rng.uniform(4.6, 10.2)
        if math.hypot(abs(x) - 3.7, z - 14.5) > 2.9 and not (abs(x) < 3.2 and 8.5 < z < 16.5):
            plek.append((x, z))
    kussens = mos(k, plek, rng, MOSSEN)
    k.af(p, .19, ruw=.16, grof=1.4, kleur=.12, shine=.05)
    pollen(p, kussens, rng, ("#6d8a3c", "#8aa04c", "#55703a"), .42, .35)
    # its hair: grass and small firs
    for i in range(70):
        a = PI * (.08 + .84 * rng.random())
        r = rng.uniform(.80, 1.0)
        x, z = math.cos(a) * 10.4 * r, 13.4 + math.sin(a) * 6.3 * r
        y = -5.6 + rng.uniform(-2.8, 2.2) * math.sin(a)
        if math.sin(a) < .3 or (abs(x) < 7 and z < 17.5):
            continue
        for j in range(5):
            b = rng.uniform(0, 2 * PI)
            q = np.array([(x, y, z - .3), (x + .35 * math.cos(b), y + .35 * math.sin(b), z + .9), (x + .95 * math.cos(b), y + .95 * math.sin(b), z + 1.3)])
            w = np.array([-math.sin(b), math.cos(b), 0]) * .10
            p.sheet(np.stack([q - w * [[1], [.8], [.05]], q + w * [[1], [.8], [.05]]], 1), "verf", rgb(("#5f8a3f", "#7fa24d", "#4a7434")[j % 3]), None, True, two=True)
    for i, (x, y, h) in enumerate(((-4.6, -6.4, 4.6), (-1.6, -7.2, 6.0), (2.2, -6.6, 5.0), (5.2, -7.0, 3.6), (-7.2, -6.6, 3.0))):
        z = 13.4 + 6.4 * math.sqrt(max(0, 1 - (x / 10.6) ** 2)) - .8
        p.cyl((x, y, z - .5), (x, y, z + h * .4), .16, "bark", "#6b4a30", 8)
        for j in range(5):
            f = j / 5
            p.lathe([(h * .28 * (1 - f) + .1, 0), (h * .16 * (1 - f), h * .16), (.02, h * .30)], "verf", tone("#3f6b3a", .85 + .08 * j), 12, (x, y, z + h * (.22 + .62 * f)))
    return dwars(p)


def trolring(L=10.):
    p = rotsring(HAVIK, L, ("#4a443c", "#6d655a", "#8d857a"), 1.15, 3.1, 9)
    vloer(p, HAVIK, L, kleur="#6d675c", stoep="#8d857a", band=("#d9d0b8", "#5f8a3f"))
    # beams that hold the roof
    for s in (-1, 1):
        lat(p, (0, s * (HAVIK - .12), -.2), (0, s * (HAVIK - .30), 4.9), .5, .42, "bark", "#8a6a48")
        lat(p, (0, s * (HAVIK - .3), 4.2), (0, s * (HAVIK - 2.3), 6.0), .34, .34, "bark", "#8a6a48")
    lat(p, (0, -HAVIK + 1.4, 6.05), (0, HAVIK - 1.4, 6.05), .5, .5, "bark", "#8a6a48")
    for s in (-1, 1):                                      # a lantern on every post
        p.box(-.16, .16, s * (HAVIK - .75) - .16, s * (HAVIK - .75) + .16, 3.45, 3.95, "lamp", rgb("#ffb85a", .9), .03).box(-.2, .2, s * (HAVIK - .75) - .2, s * (HAVIK - .75) + .2, 3.95, 4.05, "staal", "#3a3a38", .02).box(-.2, .2, s * (HAVIK - .75) - .2, s * (HAVIK - .75) + .2, 3.35, 3.45, "staal", "#3a3a38", .02)
        p.cyl((0, s * (HAVIK - .35), 4.2), (0, s * (HAVIK - .78), 4.2), .03, "staal", "#3a3a38", 6)
    return p


def paddenstoelen(seed, kleur):
    """Mushrooms that glow, for the foot of the wall: grow up from the origin."""
    rng = np.random.default_rng(seed)
    p = Part()
    for i in range(8):
        x, y, h = rng.uniform(-1.4, 1.4), rng.uniform(-.35, .35), rng.uniform(.35, 1.5)
        r = h * rng.uniform(.34, .5)
        p.pipe([(x, y, -.1), (x + .06, y + .03, h * .6), (x, y, h)], .055 + .05 * h, "klei", "#f0e6d0", 10)
        p.lathe([(.001, r * .75), (r * .5, r * .62), (r * .88, r * .28), (r, 0), (r * .8, .02), (.06, .10)], "straal", kleur, 20, (x, y, h))
        for j in range(5):
            a = rng.uniform(0, 2 * PI)
            p.ball((x + math.cos(a) * r * .55, y + math.sin(a) * r * .55, h + r * .56), (r * .13, r * .13, r * .08), "klei", "#fff8e8", 8, 5)
    return p


def trol():
    """The troll in the hall: sits on the rock beside the road with its knees up, looks along +x, 11 m high. Its head is a part of its own."""
    k = Klei(.9)
    k.bol((-1.2, 0, 3.4), (3.4, 3.9, 3.7), "#6d5a42")                                                   # belly in a coat of hides
    k.bol((-1.4, 0, 6.2), (2.7, 3.3, 2.3), "#6d5a42")
    k.bol((1.5, 0, 3.0), (1.7, 2.4, 2.2), "#8a7452", .6)
    for s in (-1, 1):
        k.buis([(-.2, s * 2.2, 1.6), (3.4, s * 2.7, 4.6), (4.2, s * 2.8, .6)], [1.7, 1.35, 1.05], "#5a6b3f", .6)     # knees
        k.buis([(4.0, s * 2.8, .7), (5.6, s * 3.0, .45), (6.5, s * 3.1, .4)], [1.0, .95, .6], HUID, .4)
        for i in range(4):
            k.bol((6.8, s * 3.1 + (i - 1.5) * .42, .35), (.42, .27, .30), HUID2, .12)
        k.buis([(-1.2, s * 2.9, 7.2), (.4, s * 4.4, 5.2), (3.2, s * 3.2, 5.0)] if s > 0 else [(-1.2, s * 2.9, 7.2), (-.4, s * 4.6, 4.6), (1.6, s * 4.2, 2.6)], [1.15, .95, .75], HUID, .5)
        e = np.array((3.6, 3.0, 5.1) if s > 0 else (1.9, -4.1, 2.2))
        k.bol(e, (.85, .8, .7), HUID, .4)
        for i in range(4):
            k.buis([e + [.2, (i - 1.5) * .36, .2], e + [.85, (i - 1.5) * .40, .15], e + [1.0, (i - 1.5) * .40, -.35]], [.27, .24, .16], HUID2, .12)
    for i in range(7):                                     # buttons of stone, a belt of rope
        a = -1.2 + .4 * i
        k.bol((2.2, a * 1.6, 1.9 + .1 * abs(a)), (.6, .30, .26), "#c9b48a", .1, only=True)
    # a tail with a tuft
    k.buis([(-3.6, -1.2, .8), (-4.2, -4.0, .5), (-2.0, -6.0, .5), (.6, -6.4, .6)], [.5, .38, .28, .22], HUID, .3)
    k.bol((1.1, -6.5, .65), (.8, .42, .42), "#4a3a28", .2)
    rng = np.random.default_rng(5)
    for i in range(26):
        k.bol((rng.uniform(-4, 1), rng.uniform(-4, 4), rng.uniform(5, 8.4)), (rng.uniform(.4, .9),) * 3, MOS, .4, only=True)
    k.bol((-1., 0, -.2), (4.6, 4.8, 1.0), "#6d655a", .8)
    p = Part()
    k.af(p, .12, ruw=.08, grof=.8, kleur=.12, shine=.05)
    return p


def trolkop():
    """Turns about its neck at the origin, looks along +x; 5 m high."""
    k = Klei(.6)
    k.bol((.4, 0, 2.0), (2.5, 2.5, 2.3), HUID)
    k.bol((1.4, 0, .7), (1.9, 2.0, 1.1), HUID, .7)
    k.buis([(-.4, 0, -1.0), (0, 0, .8)], [1.7, 1.7], HUID)
    k.buis([(2.2, 0, 2.4), (3.6, 0, 2.0), (4.4, 0, 1.4)], [.62, .85, 1.05], HUID2, .4)
    k.bol((4.6, .5, 2.3), .20, "#a5705c", .08)
    for s in (-1, 1):
        k.bol((3.9, s * .8, 1.2), (.62, .55, .5), HUID2, .25)
        k.buis([(0, s * 2.1, 2.4), (-.2, s * 3.9, 3.2), (-.5, s * 5.0, 4.6)], [1.05, .8, .15], HUID, .4)
        k.buis([(.45, s * 2.7, 2.6), (.3, s * 3.9, 3.3), (0, s * 4.6, 4.1)], [.5, .42, .1], "#a5705c", .2)
        k.bol((2.65, s * 1.15, 2.95), (.72, .72, .70), None, .2, cut=True)
        k.buis([(2.95, s * .3, 3.75), (2.9, s * 1.3, 4.0), (2.0, s * 2.2, 3.7)], [.30, .36, .2], "#4a3a28", .15)
        k.bol((2.2, s * 1.9, 1.7), (.7, .5, .6), "#b5776a", .3, only=True)
        k.buis([(2.95, s * .85, .55), (3.05, s * .85, 1.05)], [.22, .10], "#f3ead0", .06)
    t = np.linspace(-1, 1, 11)
    k.buis([(3.25 - .75 * a * a, 1.75 * a, .45 + .35 * a * a) for a in t], [.24 * (.5 + .5 * (1 - a * a)) for a in t], "#5a2a20", .05, cut=True)
    k.buis([(2.95, .85, .45), (3.1, .85, 1.0)], [.20, .09], "#f3ead0", .05)
    p = Part()
    k.af(p, .10, ruw=.05, grof=.6, kleur=.10, shine=.06)
    rng = np.random.default_rng(9)
    for i in range(170):                                   # a mop of grass
        a, b = rng.uniform(0, 2 * PI), rng.uniform(.35, 1.45)
        d = np.array([math.cos(a) * math.cos(b), math.sin(a) * math.cos(b), math.sin(b)])
        if d[0] > .45 and b < 1.05:
            continue
        o = np.array([.4, 0, 2.0]) + d * [2.45, 2.45, 2.25]
        e = np.array([d[0] * .8 - .2, d[1], d[2] * .5 + .25])
        q = np.array([o - d * .15, o + e * .8, o + e * 1.35 + [0, 0, -.5]])
        w = unit(np.cross(e, (0, 0, 1.))) * .11
        p.sheet(np.stack([q - w * [[1], [.8], [.05]], q + w * [[1], [.8], [.05]]], 1), "verf", rgb(("#5f8a3f", "#7fa24d", "#4a7434")[i % 3]), None, True, two=True)
    return p


def hal(H, L, R, top, kleuren, seed, mat="rots", n=56, m=60, ruw=2.2, grof=7.):
    """A hall round the road: L long, R wide on each side, `top` high. At its ends it closes down to the opening of the tunnel."""
    p = Part()
    x = np.linspace(-1, 1, m + 1)
    f = np.maximum(0, 1 - np.abs(x) ** 3.2) ** .55
    a = np.linspace(PI, 0, n + 1)
    rijen = []
    for u, g in zip(x, f):
        hh, ww = HOOG + (top - HOOG) * g, H + .2 + (R - H) * g
        q = np.column_stack([np.cos(a) * ww, hh * .5 * (1 - g * .75) + np.sin(a) * hh * (.5 + .375 * g)])
        q = np.vstack([[(-ww, -.8)], q, [(ww, -.8)]])
        rijen.append(np.column_stack([np.full(len(q), u * L / 2), q]))
    P = np.array(rijen)
    d = ruis(P, grof, seed) * .7 + ruis(P, grof * .34, seed + 3) * .3
    naar = unit(P - np.stack([P[..., 0], 0 * P[..., 0], np.full(P.shape[:2], 3.)], 2))
    rand = np.minimum(1, (1 - np.abs(x)) * m / 6)[:, None] * np.clip((P[..., 2] + .3) / 2., 0, 1)
    P = P + naar * (d * ruw * rand)[..., None]
    k = np.array([rgb(c)[:3] for c in kleuren])
    t = np.clip(.5 + .9 * d, 0, .999) * (len(k) - 1)
    i = t.astype(int)
    C = k[i] + (k[np.minimum(i + 1, len(k) - 1)] - k[i]) * (t - i)[..., None]
    C = np.concatenate([C, np.full((*C.shape[:2], 1), .85)], 2)
    p.sheet(P, mat, ((C[:-1, :-1] + C[1:, 1:]) / 2).astype(F), None, True, two=True)
    # the ground beside the road, a little lower and uneven
    y = np.linspace(-1, 1, 41)
    X, Y = np.meshgrid(x * L / 2, y, indexing="ij")
    W = (H + .2 + (R - H) * f)[:, None]
    YY = Y * W
    weg = np.clip((np.abs(YY) - H - .3) / 3., 0, 1)
    Z = .0 - .35 * weg + .55 * weg * ruis(np.stack([X, YY, 0 * X], 2), 4., seed + 5)
    G = np.stack([X, YY, Z], 2)
    p.sheet(G, mat, rgb(kleuren[0]), None, True, two=True)
    return p


def trolhal():
    p = hal(HAVIK, 64., 21., 19., ("#5d564b", "#877d6f", "#b3a998"), 21)

    def dak(x, y):                                          # how high the vault is there (the same line as in hal)
        g = max(0., 1 - abs(x / 32.) ** 3.2) ** .55
        hh, ww = HOOG + (19. - HOOG) * g, HAVIK + .2 + (21. - HAVIK) * g
        return hh * .5 * (1 - g * .75) + math.sqrt(max(0., 1 - (y / ww) ** 2)) * hh * (.5 + .375 * g)
    rng = np.random.default_rng(31)
    k = Klei(.5)
    for i in range(26):                                    # drip stones from the vault and up from the ground
        x, s = rng.uniform(-24, 24), rng.choice((-1, 1))
        y = s * rng.uniform(10.5, 16)
        h = rng.uniform(1., 3.6)
        k.buis([(x, y, -.6), (x + .1, y, h)], [.55 + .1 * h, .10], "#a59c8c")
        y = s * rng.uniform(3, 15)
        z = dak(x, y)
        L = min(rng.uniform(1.6, 5.0), max(.8, z - 7.6))     # never lower than the roof of a bus
        k.buis([(x, y, z + 2.6), (x + .1, y, z - L * .45), (x, y, z - L)], [1.15, .55, .07], ("#9c9182", "#b3a998")[i % 2])
    k.af(p, .2, ruw=.08, grof=.7, kleur=.10)
    for s in (-1, 1):                                      # the fence along the road: posts of tree with a rope
        for i in range(27):
            x = -28.6 + 2.2 * i
            p.cyl((x, s * (HAVIK - .1), -.3), (x, s * (HAVIK - .1), 1.12), .13, "bark", "#8a6a48", 10).ball((x, s * (HAVIK - .1), 1.14), .15, "bark", "#8a6a48", 10, 6)
            if i:
                t = np.linspace(0, 1, 7)
                for z in (.55, .98):
                    p.pipe(np.column_stack([x - 2.2 + 2.2 * t, np.full(7, s * (HAVIK - .1)), z - .16 * 4 * t * (1 - t)]), .03, "touw", WHITE, 6)
    p.box(-32, 32, -HAVIK, HAVIK, -.3, .02, "concrete", "#6d675c", 0)
    # its hearth: a pot over a fire, a heap of cheese, a bed of straw
    for i in range(9):
        a = i * 2 * PI / 9
        p.ball((-9 + math.cos(a) * 1.25, 12.2 + math.sin(a) * 1.25, 0), (.42, .36, .32), "kei", "#8d857a", 10, 6)
    for i in range(5):
        a = i * 2 * PI / 5
        p.cyl((-9 + math.cos(a) * .9, 12.2 + math.sin(a) * .9, -.1), (-9 - math.cos(a) * .15, 12.2 - math.sin(a) * .15, .8), .13, "bark", "#6b4a30", 8)
    for a in (0, 2.1, 4.2):
        p.cyl((-9 + math.cos(a) * 1.7, 12.2 + math.sin(a) * 1.7, -.2), (-9, 12.2, 3.9), .09, "bark", "#8a6a48", 8)
    p.cyl((-9, 12.2, 3.8), (-9, 12.2, 2.4), .03, "staal", "#3a3a38", 6)
    p.lathe([(.001, 0), (.7, .05), (1.0, .5), (.95, 1.0), (.8, 1.25), (.9, 1.35), (.78, 1.35), (.7, 1.2)], "staal", "#3a3a40", 26, (-9, 12.2, 1.1)).cyl((-9, 12.2, 2.2), (-9, 12.2, 2.28), .76, "verf", "#8fbf4a", 24)
    for i, (x, z) in enumerate(((0, 0), (1.7, 0), (.85, .72))):
        p.cyl((-15 + x, 12.5, .35 + z - .1), (-15 + x, 11.7, .35 + z - .1), .8 if i < 2 else .7, "verf", "#ffc93a", 26)
    return p


# ------------------------------------------------------------------ the whale tunnel: in through its mouth, past the windows, out under its tail
BLAUW, BLAUW2, KEEL = "#3f6f9f", "#2f567f", "#e8eef2"


def walvispoort():
    p = Part()
    H = WALVIS
    front(p, H, "rots", "#7d8792", None, None, seed=11)
    k = Klei(1.3)
    # the upper jaw: a broad vault over the road, forward to a rounded nose
    k.bol((0, -4.5, 11.6), (11.4, 7.6, 5.6), BLAUW, 1.6)
    k.bol((0, -9.5, 10.4), (12.4, 6.5, 7.6), BLAUW, 1.6)
    k.buis([(x, -1.8 + .0 * x, z) for x, z in boog(H, 30, 1.15)[1:-1]], 1.15, BLAUW2, .7)                 # the lip
    for s in (-1, 1):
        k.buis([(s * (H + 1.3), -2.0, 3.6), (s * (H + 1.6), -1.0, 1.0), (s * (H + 1.7), -1.4, -2.4)], [1.25, 1.5, 1.7], KEEL, .9)    # the lower jaw comes up on both sides
        k.bol((s * (H + 3.0), -5.4, 1.5), (3.4, 4.2, 4.6), KEEL, 1.2)
        k.bol((s * 9.3, -.9, 9.3), (1.35, 1.0, 1.2), None, .5, cut=True)
        k.buis([(s * 7.6, -.2, 10.9), (s * 9.3, .1, 11.2), (s * 11.0, -.9, 10.4)], [.34, .46, .26], BLAUW2, .3)
        k.buis([(s * 12.0, -6.5, 4.5), (s * 16.4, -4.6, 2.6), (s * 19.0, -3.2, .9)], [1.9, 1.35, .35], BLAUW2, .8)       # flippers
    for i in range(7):                                     # folds in the throat
        for s in (-1, 1):
            k.buis([(s * (H + 1.2 + .62 * i), -.4 - .55 * i, 3.4 - .12 * i), (s * (H + 1.4 + .62 * i), -.2 - .55 * i, -2.)], .10, "#a9bccb", .10, only=True)
    k.bol((0, -8.5, 17.2), (1.3, 1.6, .5), BLAUW2, .4)
    k.bol((0, -8.5, 17.7), (.55, .8, .6), None, .2, cut=True)
    rng = np.random.default_rng(6)
    for i in range(46):                                    # barnacles and light spots on the nose
        a = rng.uniform(.25, PI - .25)
        k.bol((math.cos(a) * 9.5, 1.6 + rng.uniform(-1, 1), 10.5 + math.sin(a) * rng.uniform(1, 5.2)), (rng.uniform(.16, .42),) * 3, "#c9d6df", .12, only=True)
    k.af(p, .19, ruw=.06, grof=1.6, kleur=.07, shine=.45)
    # baleen: a comb along the upper lip, short over the lanes
    q = boog(H, 60, -.02)
    for i in range(2, len(q) - 2):
        c = q[i]
        if c[1] < HOOG * .55:
            continue
        L = .75 + .35 * abs(c[0]) / H
        d = unit(np.array([0, 3.0]) - c)
        a, b = np.array([c[0], -2.6, c[1] + .3]), np.array([c[0] + d[0] * L * .3, -2.9, c[1] - L])
        p.sheet(np.array([[a - [.10, 0, 0], a + [.10, 0, 0]], [b - [.02, 0, 0], b + [.02, 0, 0]]]), "verf", rgb("#efe2c0"), None, False, two=True)
        p.sheet(np.array([[a - [0, .7, 0], a], [b - [0, .4, 0], b]]), "verf", rgb("#d9c89a"), None, False, two=True)
    return dwars(p)


def staartpoort():
    p = Part()
    H = WALVIS
    front(p, H, "rots", "#7d8792", "steenrond", "#c9d3da", seed=12)
    k = Klei(1.0)
    k.buis([(0, -10.5, 12.0), (0, -8.2, 15.4), (0, -5.6, 18.4)], [3.6, 2.4, 1.5], BLAUW, 1.)
    for s in (-1, 1):                                      # the flukes, high over the road
        k.buis([(0, -5.2, 18.8), (s * 4.2, -3.6, 21.2), (s * 8.8, -3.4, 22.0), (s * 11.4, -4.2, 20.8)], [1.45, 1.35, .95, .25], BLAUW, .6)
        k.buis([(0, -4.6, 18.6), (s * 4.0, -2.9, 20.4), (s * 8.2, -2.8, 21.2)], [.9, .8, .4], KEEL, .4)
        k.bol((s * 11.5, -7.5, 9.8), (3.4, 3.0, 2.6), "#8fd0ea", .8)                                       # the water it dives into
        k.bol((s * 6.6, -7.5, 12.4), (3.6, 3.2, 1.7), "#8fd0ea", .8)
        for i in range(7):
            a = i * .9
            k.bol((s * (4.4 + 1.5 * i * .8), -5.4 + math.sin(a), 13.6 - .35 * i + .5 * math.cos(a)), .55 + .2 * math.sin(a * 1.7), "#f4fbfd", .3)
    k.af(p, .17, ruw=.05, grof=1.4, kleur=.06, shine=.45)
    return dwars(p)


def walvisring(L=5.):
    """Between the window halls: dark blue tiles with a white wave."""
    p = Part()
    b = boog(WALVIS, 34, .12, voet=-.6)
    x = np.linspace(-L / 2, L / 2, 9)
    P = np.stack([np.repeat(x[:, None], len(b), 1), np.repeat(b[None, :, 0], 9, 0), np.repeat(b[None, :, 1], 9, 0)], 2)
    C = np.zeros((8, len(b) - 1, 4))
    for i in range(8):
        golf = 1.7 + .45 * math.sin((i + .5) / 8 * 2 * PI)
        for j in range(len(b) - 1):
            z = (b[j, 1] + b[j + 1, 1]) / 2
            c = "#f4fbfd" if abs(z - golf) < .16 else "#5fc0e8" if z < golf else "#2f7fb8" if z < golf + 1.4 else "#1f5a94"
            C[i, j] = (*rgb(tone(c, .94 + .08 * ((i + j) % 2)) if isinstance(tone(c, 1.), str) else c)[:3], .25)
    p.sheet(P, "gloss", C.astype(F), None, True, two=True)
    vloer(p, WALVIS, L, kleur="#7d8a94", stoep="#c9d3da", band=("#f4fbfd", "#2f7fb8"))
    return p


def glasring(L=5.):
    """A piece of the glass tube: ribs of white steel and the bars between them. What one sees as glass is a shine on the bars."""
    p = Part()
    q = boog(WALVIS, 26, .10)
    for x in (-L / 2 + .12,):
        p.pipe([(x, a, b) for a, b in q], .13, "paint", "#eef4f7", 10)
        p.pipe([(x, a, b) for a, b in boog(WALVIS, 26, .32)], .07, "paint", "#b9c7d0", 8)
    for i in (1, 6, 10, 14, 18, 22, 27):
        a = q[min(i, len(q) - 1)]
        p.cyl((-L / 2, a[0], a[1]), (L / 2, a[0], a[1]), .045, "paint", "#dfe8ee", 8)
    for i, (a, b) in enumerate(((3, 5), (8, 9), (16, 17), (23, 25))):      # streaks of light in the panes
        for s0, s1 in ((-.42, -.30), (-.24, -.21)):
            w = [np.array([L * u, q[c][0] * .998, q[c][1]]) for u, c in ((s0, a), (s1, a), (s0 + .22, b), (s1 + .22, b))]
            p.sheet(np.array([[w[0], w[1]], [w[2], w[3]]]), "glasvloer", rgb("#eafcff"), None, False, two=True)
    vloer(p, WALVIS, L, kleur="#7d8a94", stoep="#c9d3da", band=("#f4fbfd", "#2f7fb8"))
    return p


def zeehal():
    """The sea behind the glass: a hall of 150 m filled with light, sand, weed, corals and a wreck. Unlit skin (slot diepte): blue, lighter above."""
    L, R, T = 150., 44., 34.
    p = Part()
    m, n = 60, 40
    x = np.linspace(-1, 1, m + 1)
    a = np.linspace(PI, 0, n + 1)
    g = np.maximum(0, 1 - np.abs(x) ** 6) ** .5
    P = np.array([[(u * L / 2, math.cos(w) * (WALVIS + .4 + (R - WALVIS) * h), -9 + math.sin(w) * (17 + (T + 9 - 17) * h)) for w in a] for u, h in zip(x, g)])
    p.sheet(P, "diepte", WHITE, None, True, two=True)
    y = np.linspace(-1, 1, 49)
    X, Y = np.meshgrid(x * L / 2, y, indexing="ij")
    YY = Y * (WALVIS + .4 + (R - WALVIS) * g)[:, None]
    Z = -5.2 + 2.6 * ruis(np.stack([X, YY, 0 * X], 2), 14., 3) + .02 * np.abs(YY) + 1.4 * np.clip((np.abs(YY) - 26) / 16, 0, 1) - 0
    p.sheet(np.stack([X, YY, Z], 2), "zeezand", rgb("#e8dcb0"), None, True, two=True)
    rng = np.random.default_rng(17)
    def grond(x_, y_): return -5.2 + 2.6 * float(ruis(np.array([[x_, y_, 0.]]), 14., 3)[0]) + .02 * abs(y_)
    k = Klei(.35)
    for i in range(20):                                    # rocks
        x_, y_ = rng.uniform(-64, 64), rng.choice((-1, 1)) * rng.uniform(11, 32)
        r = rng.uniform(1.2, 3.4)
        k.bol((x_, y_, grond(x_, y_) + .2 * r), (r * 1.2, r, r * .8), ("#7d8792", "#8f7f9a", "#6f8a94")[i % 3])
    k.af(p, .30, mat="zeedier", ruw=.18, grof=1.6, kleur=.14)
    for i in range(90):                                    # weed: ribbons that sway (slot kwal: v runs down from the fixed end)
        x_, y_ = rng.uniform(-68, 68), rng.choice((-1, 1)) * rng.uniform(9.5, 30)
        z0, h = grond(x_, y_), rng.uniform(3, 10)
        t = np.linspace(0, 1, 13)
        b, w = rng.uniform(0, PI), rng.uniform(.18, .36)
        q = np.stack([x_ + .5 * np.sin(t * 5 + i), y_ + .5 * np.cos(t * 4 + i), z0 + h * t], 1)
        d = np.array([math.cos(b), math.sin(b), 0]) * w
        S = np.stack([q - d * (1 - .8 * t)[:, None], q + d * (1 - .8 * t)[:, None]], 1)
        p.sheet(S, "wier", rgb(("#3f9a5a", "#5fb84a", "#2f8a7a", "#8fb03a")[i % 4]), np.stack([np.tile([[0., 1.]], (13, 1)), np.tile(t[:, None], (1, 2))], 2), True, two=True)
    k = Klei(.10)
    for i in range(34):                                    # corals like fans, fingers and brains
        x_, y_ = rng.uniform(-60, 60), rng.choice((-1, 1)) * rng.uniform(9.5, 20)
        z0 = grond(x_, y_)
        c = ("#ff6f7d", "#ffb13d", "#c77fe0", "#ff8f5a", "#ffd84a")[i % 5]
        if i % 3 == 0:
            r = rng.uniform(.8, 1.7)
            k.bol((x_, y_, z0 + .3 * r), (r, r, r * .75), c)
        else:
            for j in range(6):
                a = j * 1.05 + i
                h = rng.uniform(1.2, 2.8)
                k.buis([(x_, y_, z0 - .2), (x_ + .3 * math.cos(a), y_ + .3 * math.sin(a), z0 + h * .5), (x_ + .9 * math.cos(a), y_ + .9 * math.sin(a), z0 + h)], [.26, .20, .13], c)
    k.af(p, .14, mat="zeedier", ruw=.04, grof=.3, kleur=.12)
    return p


def walvis(kleur, buik, seed=1):
    """A whale of 17 m, looks along +x. Slot zeewezen: it bends as it swims (along x)."""
    k = Klei(.9)
    k.buis([(7.6, 0, .2), (4.5, 0, .3), (0, 0, .3), (-4.2, 0, .2), (-7.6, 0, .3), (-9.0, 0, .4)], [1.5, 2.35, 2.55, 1.6, .62, .4], kleur)
    k.bol((5.4, 0, -.5), (3.4, 2.15, 1.9), buik, .8).bol((1.6, 0, -1.0), (4.4, 2.0, 1.6), buik, .8)
    for s in (-1, 1):
        k.buis([(3.0, s * 2.0, -.9), (1.6, s * 4.2, -1.8), (-.4, s * 5.6, -2.2)], [.75, .62, .18], kleur, .4)
        k.buis([(-8.8, 0, .4), (-9.8, s * 1.7, .5), (-10.9, s * 3.0, .6)], [.5, .55, .12], kleur, .3)
        k.bol((5.9, s * 2.0, .35), (.26, .2, .26), "#10161c", .04).bol((5.98, s * 2.12, .45), (.08, .06, .08), "#ffffff", .02)
        k.buis([(8.4, s * .5, -.35), (6.8, s * 1.75, -.55), (5.4, s * 2.15, -.35)], .10, "#24425f", .05, cut=True)
        for i in range(6):
            k.buis([(7.4 - .2 * i, s * (.25 + .28 * i), -1.75 + .09 * i), (.6, s * (.3 + .30 * i), -2.45 + .10 * i)], .07, "#a9bccb", .06, only=True)
    k.buis([(-3.2, 0, 1.6), (-4.0, 0, 2.6)], [.5, .14], kleur, .3)
    p = Part()
    k.af(p, .13, mat="zeewezen", ruw=.03, grof=1.2, kleur=.07, shine=.3)
    return p


def school(kleur, seed, n=46):
    """A shoal of small fish, 9 m long, all looking along +x."""
    rng = np.random.default_rng(seed)
    p = Part()
    for i in range(n):
        a, r = rng.uniform(0, 2 * PI), rng.uniform(0, 1) ** .5
        at = np.array([rng.uniform(-4.5, 4.5), math.cos(a) * r * 1.9, math.sin(a) * r * 1.3])
        L = rng.uniform(.30, .46)
        ell(p, at, (L, L * .16, L * .36), tone(kleur, float(rng.uniform(.85, 1.15))), "zeewezen", 10, 6)
        p.sheet(np.array([[at + [-L * .8, 0, 0], at + [-L * .8, 0, .01]], [at + [-L * 1.5, 0, -L * .4], at + [-L * 1.5, 0, L * .4]]]), "zeewezen", rgb("#ffd84a"), None, False, two=True)
    return p


def rog():
    """A manta: flat and wide, its wings beat (slot zeewezen bends along x; the step rolls it)."""
    k = Klei(.4)
    k.bol((0, 0, 0), (2.0, 1.3, .55), "#38506b")
    for s in (-1, 1):
        k.buis([(.6, s * .9, 0), (0, s * 2.6, .15), (-1.1, s * 4.3, .3)], [.62, .42, .08], "#38506b", .4)
        k.buis([(1.7, s * .55, 0), (2.5, s * .75, -.1)], [.24, .10], "#38506b", .1).bol((1.45, s * 1.0, .08), .12, "#0d1216", .03)
    k.bol((0, 0, -.35), (1.7, 1.6, .35), "#eef3f5", .2, only=True)
    k.buis([(-1.7, 0, 0), (-4.6, 0, .1)], [.14, .03], "#38506b", .1)
    p = Part()
    k.af(p, .09, mat="zeewezen", kleur=.05, shine=.3)
    return p


SCHETS = ()
DELEN = dict(BergPoort=bergpoort, BergPoortSmal=lambda: bergpoort(True), BergRing=bergring, KristalBlauw=lambda: kristallen(1, "#8fdcff"), KristalPaars=lambda: kristallen(2, "#b99fff"), KristalGroen=lambda: kristallen(3, "#8fffd8"),
             HavikPoort=havikpoort, HavikKop=havikkop, HavikRing=havikring, **{"Vlieg%d" % i: (lambda i=i: vliegbeeld(i)) for i in range(8)},
             TrolPoort=trolpoort, TrolRing=trolring, TrolHal=trolhal, Trol=trol, TrolKop=trolkop, PadBlauw=lambda: paddenstoelen(1, "#7fe0ff"), PadGroen=lambda: paddenstoelen(2, "#b4ff7a"),
             WalvisPoort=walvispoort, StaartPoort=staartpoort, WalvisRing=walvisring, GlasRing=glasring, ZeeHal=zeehal, WalvisBlauw=lambda: walvis("#3f6f9f", "#dfe8ee"), WalvisGrijs=lambda: walvis("#6d7f94", "#eef3f5", 2),
             SchoolGeel=lambda: school("#ffb13d", 1), SchoolZilver=lambda: school("#cfe0ea", 2), Rog=rog)
LOOSE = tuple(DELEN)
