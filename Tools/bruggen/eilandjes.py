"""The eight bridges from islet to islet, low over turquoise water. Each has its own colour and its own figure at the head.
Gates are made as whoever comes sees them (x to the right across the road, y towards him, z up from the deck) and turned at the end."""
from basis import *
from fjord import dwars, HOUT, HOUT2, WIT

RAND = 7.9                    # half the deck of the road along the islets (its asphalt is 7.0); the road to the rocket is narrower (5.75)
SMAL = 6.65


def oog():
    """An eye that looks along +x, radius 1. Glossy, with a light in it, so that it is alive."""
    p = Part()
    ell(p, (0, 0, 0), (1, 1, 1), "#fffdf6", "gloss", 32, 20)
    def kap(r, uit, col, mat="gloss"):
        a = math.asin(r)
        q = Part().lathe([(math.sin(t) * (1 + uit), math.cos(t) * (1 + uit)) for t in np.linspace(a, .001, 9)], mat, col, 28)
        p.put(q, R=roty(PI / 2))
    kap(.66, .012, "#1f7fae")
    kap(.60, .022, "#35a8d6")
    kap(.40, .032, "#0d1216")
    for (y, z, r) in ((-.24, .30, .15), (.20, -.20, .075)):
        x = math.sqrt(1.0 - y * y - z * z) * 1.03
        ell(p, (x, y, z), (.05, r, r), "#ffffff", "gloss", 12, 8)
    return p


def ooglid(col):
    """The upper lid: half a shell just round the eye. Pitch 0: open (at the back and on top), pitch 75: shut."""
    p = Part()
    n, m = 24, 10
    a = np.linspace(-PI / 2, PI / 2, n + 1)
    b = np.linspace(0, PI * .56, m + 1)
    A, B_ = np.meshgrid(a, b, indexing="ij")
    P = np.stack([-np.sin(B_) * np.cos(A), np.sin(A), np.cos(B_) * np.cos(A)], 2)
    p.sheet(P * 1.10, "klei", rgb(col), None, True, two=True)
    p.pipe(P[:, 0] * 1.10, .05, "klei", rgb(col), 8)
    return p


def lach(k, x0, z0, w, h, r=.22, col="#7a1f1a", kant=1):
    """A smile cut into the clay, along whatever skin is there."""
    t = np.linspace(-1, 1, 11)
    pad = [(x0 + w * a, k.voor(x0 + w * a, z0 + h * a * a, kant) - kant * .12 * r, z0 + h * a * a) for a in t]
    k.buis(pad, [r * (.5 + .5 * (1 - a * a)) for a in t], col, .05, cut=True, fine=4)


# ------------------------------------------------------------------ the crab over the road
ROOD, ROOD2, BUIK = "#e23a26", "#c42a1c", "#ffd9b0"


def krab():
    k = Klei(.7)
    k.bol((0, 0, 10.7), (7.4, 4.7, 2.5), ROOD)
    k.bol((0, .3, 9.5), (6.4, 4.1, 1.35), BUIK, .5)
    k.bol((0, -1.2, 12.0), (5.0, 3.0, 1.5), ROOD, .8)
    for x, y, r in ((-3.2, -.8, .55), (0, -1.9, .7), (3.2, -.8, .55), (-1.6, .8, .4), (1.7, .7, .4), (-4.8, .3, .4), (4.8, .3, .4)):
        k.bol((x, y, 13.35 - .055 * (x * x + 1.6 * y * y)), (r, r, r * .6), "#ff7a4d", .25)
    for s in (-1, 1):
        for i, (y0, y1) in enumerate(((1.4, 2.6), (-.9, -1.6), (-3.0, -5.6))):          # three legs on each side, down to the bottom of the sea
            k.buis([(s * 5.8, y0, 10.1), (s * 9.3, (y0 + y1) / 2, 12.4 - .3 * i), (s * 12.3, y1, 9.2)], [1.0, .85, .72], ROOD, .5)
            k.buis([(s * 12.3, y1, 9.2), (s * 13.6, y1 * 1.12, 3.0), (s * 13.2, y1 * 1.2, -4.5), (s * 12.7, y1 * 1.2, -9.5)], [.74, .66, .5, .2], ROOD2, .25)
            k.bol((s * 12.3, y1, 9.25), .92, "#ff7a4d", .3)
        # the arm and the hand; the thumb is a part of its own and snaps
        k.buis([(s * 5.6, 3.0, 10.2), (s * 9.4, 5.6, 10.9), (s * 10.6, 8.4, 8.6)], [1.05, .95, .85], ROOD, .5)
        k.bol((s * 10.6, 8.5, 8.6), 1.05, "#ff7a4d", .3)
        k.buis([(s * 10.6, 8.5, 8.5), (s * 10.1, 10.6, 6.6), (s * 9.7, 12.4, 5.2)], [.9, 1.9, 1.75], ROOD, .5)
        k.buis([(s * 9.7, 12.2, 5.0), (s * 9.2, 14.6, 3.7), (s * 8.5, 16.6, 3.9)], [1.45, 1.0, .22], ROOD, .4)
        for i in range(4):
            t = i / 3
            k.bol((s * (9.35 - .55 * t), 13.9 + 2.1 * t, 4.75 - .25 * t), (.24, .28, .30), BUIK, .08)
        k.buis([(s * 1.9, 3.4, 12.2), (s * 2.15, 4.4, 14.3)], [.62, .5], ROOD, .4)              # stalks of the eyes
        k.bol((s * 4.0, 4.15, 10.75), (.95, .5, .6), "#ff9a86", .3, only=True)                    # cheeks
        k.buis([(s * 1.0, 4.4, 12.5), (s * 2.6, 6.4, 13.4), (s * 4.6, 7.4, 13.1)], [.16, .10, .03], ROOD2, .1)   # feelers
    print("MEET krab lach", [round(k.voor(x, 10.2 + 1.15 * (x / 3.1) ** 2), 2) for x in (-3, 0, 3)])
    lach(k, 0, 10.2, 3.1, 1.15, .46)
    p = Part()
    k.af(p, .13, ruw=.05, grof=1.0, kleur=.07, shine=.35)
    return dwars(p)


def krabduim(s):
    """The thumb of a claw: turns about its origin (roll across the road)."""
    k = Klei(.3)
    k.buis([(0, -.4, .2), (-s * .1, 1.4, 1.55), (-s * .55, 3.3, 1.5), (-s * 1.1, 4.7, .55)], [1.15, .95, .7, .16], ROOD2)
    for i in range(4):
        t = i / 3
        k.bol((-s * (.30 + .5 * t), 1.7 + 2.3 * t, .72 - .15 * t), (.24, .28, .28), BUIK, .08)
    p = Part()
    k.af(p, .11, ruw=.04, grof=.8, kleur=.07, shine=.35)
    return dwars(p)


# ------------------------------------------------------------------ the shell with the pearl
def schelpvlak(ri, ro, n=306, m=72, a0=-9., a1=189., ribben=17, diep=2.7):
    a = np.radians(np.linspace(a0, a1, n + 1))
    t = np.linspace(0, 1, m + 1)
    A, T = np.meshgrid(a, t, indexing="ij")
    f = (A - a[0]) / (a[-1] - a[0]) * ribben
    golf = np.abs(np.sin(PI * f))
    # an oval opening, a rim with a wave for every rib
    ex, ez = ri[0] * np.cos(A), ri[1] * np.sin(A)
    ox, oz = ro[0] * np.cos(A) * (.95 + .05 * golf), ro[1] * np.sin(A) * (.93 + .07 * golf)
    y = diep * T ** 1.7 + .55 * golf * T ** .8
    return np.stack([ex + (ox - ex) * T, y, ez + (oz - ez) * T], 2), T, golf


def schelppoort():
    p = Part()
    for kant in (1, -1):
        P, T, golf = schelpvlak((7.35, 8.0), (13.6, 15.2))
        mid = lambda q: (q[:-1, :-1] + q[1:, 1:] + q[1:, :-1] + q[:-1, 1:]) / 4
        t, g = mid(T)[..., None], mid(golf)[..., None]
        c0, c1, c2, c3 = (np.array(rgb(c)[:3]) for c in ("#fff1df", "#ffc2b4", "#ff8fa0", "#e9617f"))
        kleur = np.where(t < .35, c0 + (c1 - c0) * (t / .35), np.where(t < .75, c1 + (c2 - c1) * ((t - .35) / .4), c2 + (c3 - c2) * ((t - .75) / .25)))
        kleur = kleur * (.80 + .20 * g) + .06 * np.sin(t * 46.) * (t > .2)
        C = np.ones((*kleur.shape[:2], 4))
        C[..., :3] = np.clip(kleur, 0, 1)
        C[..., 3] = .45
        q = Part()
        q.sheet(P + [0, .12, 0], "klei", C.astype(F), None, True, flip=False)
        q.sheet(P * [1, 1, 1] + [0, -.16, 0], "klei", rgb("#f7cdbf"), None, True, flip=True)
        for e in (P[:, -1], P[:, 0], P[0], P[-1]):
            q.pipe(e, .2, "klei", rgb("#fff4e6", .3), 8)
        p.put(q, yaw=0 if kant > 0 else PI)
    for s in (-1, 1):                                      # the two ears at the foot, on a rock with coral
        k = Klei(.35)
        k.bol((s * 10.6, 0, -1.6), (3.9, 3.4, 2.1), "#cfc4b2").bol((s * 12.4, 1.4, -2.4), (2.4, 2.2, 1.9), "#bdb2a2").bol((s * 9.2, -1.8, -2.6), (2.1, 2.0, 1.8), "#c6bbaa").bol((s * 10.8, 0, -6.0), (4.2, 3.8, 4.6), "#a9a08f")
        for x, y, h, c in ((12.6, 1.6, 2.5, "#ff7a59"), (11.9, 2.4, 1.7, "#ffb13d"), (13.2, -.4, 1.9, "#ff5f8a"), (8.7, 2.6, 1.2, "#b45fd0")):
            for i in range(5):
                a = i * 1.26 + x
                k.buis([(s * x, y, -.9), (s * (x + .2 * math.cos(a)), y + .2 * math.sin(a), h * .45 - .4), (s * (x + .75 * math.cos(a)), y + .75 * math.sin(a), h * (.8 + .06 * i))], [.22, .17, .13], c, .12)
        k.af(p, .12, ruw=.10, grof=.9, kleur=.09)
    # the cushion the pearl lies on
    k = Klei(.3)
    k.bol((0, 0, 8.5), (2.1, 1.9, .75), "#ff8fa0").bol((-1.3, 0, 8.9), (.9, 1.5, .6), "#ffb3bd").bol((1.3, 0, 8.9), (.9, 1.5, .6), "#ffb3bd")
    k.af(p, .09, kleur=.04, shine=.4)
    return dwars(p)


def parel():
    p = Part()
    ell(p, (0, 0, 0), (1.45, 1.45, 1.45), rgb("#fff3ea", .8), "bol", 64, 40)
    return p


# ------------------------------------------------------------------ the starfish that stands over the road
def zeester():
    O, L = "#ff8b22", "#ffd07a"
    k = Klei(1.3)
    k.bol((0, 0, 13.6), (4.3, 1.9, 4.0), O)
    k.buis([(0, 0, 14.5), (.1, 0, 19.0), (.5, 0, 22.8)], [2.7, 1.75, .75], O)
    for s in (-1, 1):
        k.buis([(s * 1.5, 0, 12.2), (s * 6.2, 0, 8.8), (s * 8.7, 0, 4.0), (s * 9.7, 0, -1.0), (s * 9.9, 0, -9.0)], [2.6, 2.0, 1.65, 1.5, 1.2], O)
    k.buis([(-2.0, 0, 14.4), (-6.4, .2, 15.6), (-9.3, .4, 18.4)], [2.5, 1.65, .75], O)
    def noppen(a, b, n, r0, r1, dik):
        for i in range(n):
            t = i / max(1, n - 1)
            q = np.asarray(a, float) + (np.asarray(b, float) - np.asarray(a, float)) * t
            r = r0 + (r1 - r0) * t
            for y in (-1, 1):
                k.bol((q[0], y * (dik[0] + (dik[1] - dik[0]) * t), q[1]), (r, r * .55, r), L, .10)
    noppen((.05, 17.6), (.45, 22.2), 6, .36, .18, (2.05, .8))
    noppen((-4.2, 15.0), (-8.9, 17.9), 7, .36, .18, (1.95, .8))
    for s in (-1, 1):
        noppen((s * 4.9, 9.8), (s * 8.6, 4.2), 7, .38, .32, (2.05, 1.65))
        noppen((s * 8.9, 3.2), (s * 9.8, -1.4), 5, .32, .28, (1.62, 1.45))
        k.bol((s * 2.35, 1.95, 13.1), (.85, .4, .5), "#ff7f6a", .3, only=True).bol((s * 2.35, -1.95, 13.1), (.85, .4, .5), "#ff7f6a", .3, only=True)
    print("MEET ster oog", [round(k.voor(x, 15.2, q), 2) for q in (1, -1) for x in (-1.4, 1.4)])
    for kant in (-1, 1):                                   # a face for who comes and one for who leaves
        lach(k, 0, 11.9, 1.75, .85, .40, kant=kant)
    p = Part()
    k.af(p, .13, ruw=.05, grof=.7, kleur=.08, shine=.15)
    return dwars(p)


def zeesterarm():
    """The arm it waves with: from its shoulder at the origin."""
    k = Klei(.6)
    k.buis([(-1.2, 0, -.3), (2.6, 0, 1.5), (5.4, 0, 4.6), (6.6, 0, 7.4)], [2.3, 1.85, 1.35, .7], "#ff8b22")
    for i in range(8):
        t = i / 7
        q = np.array([(1.6, .8), (2.6, 1.5), (3.5, 2.25), (4.3, 3.1), (4.95, 3.95), (5.5, 4.9), (6.0, 5.9), (6.4, 6.8)][i])
        for y in (-1, 1):
            k.bol((q[0], y * (1.95 - 1.15 * t), q[1]), (.36 - .17 * t, .2, .36 - .17 * t), "#ffd07a", .1)
    p = Part()
    k.af(p, .12, ruw=.05, grof=.7, kleur=.08, shine=.15)
    return dwars(p)


# ------------------------------------------------------------------ jellyfish
def kwal(r, tint, tint2, seg=48, slierten=10, lang=2.6, fijn=False):
    """A bell with a frilled edge and ribbons below it; hangs from (or floats at) its origin at the top."""
    p = Part()
    n = 18
    t = np.linspace(0, 1, n + 1)
    a = np.arange(seg + 1) / seg * 2 * PI
    A, T = np.meshgrid(a, t, indexing="ij")
    R_ = r * np.sin(np.minimum(1., T * 1.12) * PI * .56) * (1 - .10 * np.clip((T - .8) / .2, 0, 1)) * (1 + .05 * np.cos(A * 12) * T ** 4)
    Z = -r * (1 - np.cos(T * PI * .52)) * .95 - .10 * r * np.abs(np.sin(A * 6)) * T ** 6
    P = np.stack([R_ * np.cos(A), R_ * np.sin(A), Z], 2)
    c0, c1 = np.array(rgb(tint)[:3]), np.array(rgb(tint2)[:3])
    m = (T[:-1, :-1] + T[1:, 1:])[..., None] / 2
    streep = (np.abs(np.cos((A[:-1, :-1] + A[1:, 1:]) * 6)) ** 6)[..., None] * (m > .25)
    C = np.ones((seg, n, 4))
    C[..., :3] = np.clip(c0 * (1 - m) + c1 * m + .25 * streep, 0, 1)
    C[..., 3] = .25
    p.sheet(P, "kwal", C.astype(F), np.stack([A / 2 / PI, 0 * T], 2), True, two=True)
    rng = np.random.default_rng(int(r * 100))
    for i in range(slierten):                              # ribbons: v runs down, the material lets them sway
        w = i / slierten * 2 * PI
        q = .72 * r if i % 2 else .42 * r
        b = ((.022 if i % 2 else .055) if fijn else (.05 if i % 2 else .16)) * r
        L = r * lang * rng.uniform(.75, 1.1)
        k = 56 if fijn else 14
        v = np.linspace(0, 1, k + 1)
        golf = .10 * r * np.sin(v * 11 + i) * v
        x = np.stack([np.full(k + 1, q) + golf, np.zeros(k + 1), -.72 * r - v * L], 1)
        breed = b * (1 - .6 * v) * (1 + .3 * np.sin(v * 30)) * (np.sqrt(np.clip((1 - v) * 9, 0, 1)) if fijn else 1)
        S = np.stack([x + np.column_stack([0 * v, breed, 0 * v]), x - np.column_stack([0 * v, breed, 0 * v])], 1)
        S = S @ rotz(w).T
        p.sheet(S, "kwal", np.array([*(c1 * .6 + .4), .35], F), np.stack([np.tile([[0., 1.]], (k + 1, 1)), np.tile(v[:, None], (1, 2))], 2), True, two=True)
    return p


def kwalkoord():
    """One metre of the cord that holds the great jellyfish: two colours twisted round each other. The game makes it as long as it has to be."""
    p = Part()
    t = np.linspace(-.5, .5, 25)
    for i, c in enumerate(("#f6f2ff", "#b79bff")):
        a = (t + .5) * 2 * PI + i * PI
        p.pipe(np.column_stack([t, .022 * np.cos(a), .022 * np.sin(a)]), .024, "verf", c, 8, caps=False)
    return p


def kwalpaal():
    """The bent white pole beside the deck from which a lantern hangs. Its foot at 0, the hook at y = 1.0 (over the water), z = 5.6."""
    p = Part()
    t = np.linspace(0, 1, 20)
    a = np.linspace(0, PI, 14)
    pad = np.vstack([[(0, 0, z) for z in np.linspace(-.6, 4.9, 6)], np.column_stack([0 * a[1:], .5 - .5 * np.cos(a[1:]), 4.9 + .75 * np.sin(a[1:])])])
    p.pipe(pad, .075, "paint", "#f6f2ff", 10)
    p.lathe([(.2, 0), (.2, .1), (.12, .25), (.09, .5)], "paint", "#8f6fe0", 14)
    p.pipe([(0, .5 + .35 * math.cos(w), 4.35 + .35 * math.sin(w)) for w in np.linspace(-1.2, 4.2, 14)], .035, "paint", "#8f6fe0", 8)
    return p


# ------------------------------------------------------------------ the turtle that carries the road
def schild_():
    """The shell: plates like honeycomb. x: the way the turtle looks, z = 0 the water."""
    rng = np.random.default_rng(5)
    a, b = 184, 60
    u = np.linspace(0, 2 * PI, a + 1)
    v = np.linspace(0, 1, b + 1)
    U, V = np.meshgrid(u, v, indexing="ij")
    rx, ry, rz = 21.5, 17.5, 7.3
    f = np.sin(V * PI * .5) ** .82
    X, Y, Z = rx * f * np.cos(U), ry * f * np.sin(U), -.9 + rz * np.maximum(0., 1 - f ** 2.5) ** .62
    zaad = [(x * 6.4 + (3.2 if j % 2 else 0), j * 5.7) for j in range(-4, 5) for x in range(-5, 6)]
    zaad = np.array(zaad) + rng.uniform(-.35, .35, (len(zaad), 2))
    P2 = np.stack([X, Y], 2)
    D = np.linalg.norm(P2[:, :, None] - zaad[None, None], axis=3)
    I = np.argsort(D, 2)[:, :, :2]
    d0, d1 = np.take_along_axis(D, I[:, :, :1], 2)[..., 0], np.take_along_axis(D, I[:, :, 1:], 2)[..., 0]
    naad = np.clip((d1 - d0) / 1.5, 0, 1)
    rand = np.clip((1 - f) / .10, 0, 1)
    bult = .55 * naad ** .6 * rand
    Z = Z + bult
    rib = np.abs(np.sin(U * 17)) * (1 - rand)
    Z = Z + .35 * rib
    P = np.stack([X * (1 + .02 * rib), Y * (1 + .02 * rib), Z], 2)
    kl = np.array([rgb(c)[:3] for c in ("#5f8a3a", "#74a044", "#4f7a3a", "#86ad4c", "#5a7f34")])[(I[..., 0] * 7) % 5]
    ring = .86 + .14 * np.cos(d0 * 4.2)
    kleur = kl * ring[..., None]
    goud = np.array(rgb("#e8c76a")[:3])
    w = np.clip(1 - naad * 2.4, 0, 1)[..., None]
    kleur = kleur * (1 - w) + goud * w
    rk = np.array(rgb("#a8894a")[:3]) * (.8 + .2 * rib[..., None])
    kleur = kleur * rand[..., None] + rk * (1 - rand[..., None])
    C = np.ones((a, b, 4))
    C[..., :3] = np.clip((kleur[:-1, :-1] + kleur[1:, 1:]) / 2, 0, 1)
    C[..., 3] = .8
    p = Part()
    p.sheet(P, "klei", C.astype(F), None, True, flip=True)
    onder = P[:, -1].copy()
    p.sheet(np.stack([onder, onder * [.86, .86, 0] + [0, 0, -3.6]], 1), "klei", rgb("#e9d9a0"), None, True, flip=True)
    k = Klei(1.)
    for x, y, r in ((17., 0, 4.6), (-20.5, 0, 1.6)):
        k.bol((x, y, -1.6), (r, r * .9, r * .55), HUID)
    k.af(p, .35, kleur=.06)
    return p


HUID, VLEK = "#9fbf6a", "#5d8a42"


def vlekken(k, pts, r, uit=.1):
    for q in pts:
        k.bol(q, (r, r, r), VLEK, .12, only=True)


def schildpadkop():
    """The head on its neck; turns about its origin, where the neck comes out of the shell (17, 0, 1). Looks along +x."""
    k = Klei(1.1)
    k.buis([(-2.5, 0, -1.6), (2.0, 0, -.2), (5.6, 0, 3.2), (8.0, 0, 6.6)], [3.1, 2.7, 2.35, 2.2], HUID)
    k.bol((10.2, 0, 8.7), (3.9, 2.9, 2.75), HUID, 1.0)
    k.bol((13.0, 0, 8.0), (1.8, 2.1, 1.6), "#b8d184", .9)
    k.bol((11.4, 0, 6.9), (2.8, 2.2, 1.3), "#d9e6a8", .7)
    for s in (-1, 1):
        k.bol((14.55, s * .62, 8.55), (.2, .17, .15), "#3a4a28", .05, cut=True)
        k.bol((11.9, s * 1.95, 9.6), (1.25, .95, 1.2), HUID, .5)
        k.bol((12.7, s * 2.05, 7.6), (.7, .5, .45), "#f2a98a", .3, only=True)
    t = np.linspace(-1, 1, 9)
    k.buis([(14.7 - 2.9 * abs(a) ** 1.7, 2.25 * a, 7.15 + .75 * a * a) for a in t], [.17] * 9, "#4a5a2c", .05, cut=True)
    rng = np.random.default_rng(2)
    for x, y, z, r in ((9.4, 0, 11.4, .95), (7.6, 0, 9.4, .85), (8.7, 1.5, 10.7, .7), (8.7, -1.5, 10.7, .7), (10.9, .9, 11.2, .6), (10.9, -.9, 11.2, .6), (7.6, 2.2, 8.4, .7), (7.6, -2.2, 8.4, .7),
                       (5.6, 1.7, 5.0, .7), (5.6, -1.7, 5.0, .7), (4.0, 0, 4.9, .8), (3.6, 2.2, 2.6, .7), (3.6, -2.2, 2.6, .7), (1.5, 1.2, 2.3, .8), (1.5, -1.4, 2.2, .7), (6.2, 0, 7.0, .8), (12.6, 0, 10.4, .5)):
        k.bol((x, y, z), r, VLEK, .16, only=True)
    p = Part()
    k.af(p, .15, ruw=.05, grof=.9, kleur=.07, shine=.2)
    return p


def schildpadvin(s, voor=True):
    """A flipper: from its shoulder at the origin outwards along y."""
    k = Klei(.7)
    L = 13.5 if voor else 7.0
    pts = [(0, 0, 0), (1.2, s * L * .35, .3), (-.6, s * L * .7, .0), (-4.2 if voor else -2.6, s * L, -.4)]
    def f(X):
        # flattened: distances along z count three times
        q = X * [1, 1, 2.6]
        best = np.full(X.shape[:-1], 1e9)
        pr = np.array(pts) * [1, 1, 2.6]
        r = np.array([2.2, 2.7, 2.0, .5]) * (1 if voor else .72)
        for a, b, ra, rb in zip(pr[:-1], pr[1:], r[:-1], r[1:]):
            ab = b - a
            t = np.clip(((q - a) @ ab) / (ab @ ab), 0, 1)
            best = np.minimum(best, np.linalg.norm(q - a - t[..., None] * ab, axis=-1) - (ra + (rb - ra) * t))
        return best / 2.0
    P = np.array(pts)
    k.vorm(f, P.min(0) - [3, 3, 1.3], P.max(0) + [3, 3, 1.3], HUID)
    rng = np.random.default_rng(3 if voor else 4)
    for i in range(16 if voor else 8):
        t = rng.uniform(.05, .95)
        q = P[0] + 0
        s_ = t * 3
        j = min(2, int(s_))
        q = P[j] + (P[j + 1] - P[j]) * (s_ - j)
        k.bol(q + [rng.uniform(-1.5, 1.5), rng.uniform(-.8, .8), .9], (rng.uniform(.4, .8),) * 3, VLEK, .15, only=True)
    p = Part()
    k.af(p, .15, ruw=.04, grof=.8, kleur=.06, shine=.2)
    return p


# ------------------------------------------------------------------ dolphins
def dolfijn():
    """A leaping dolphin, 4.4 m long, bent like a bow. Looks along +x, its middle at 0."""
    k = Klei(.16)
    B_, W = "#3f7fae", "#e8f1f4"
    k.buis([(-1.75, 0, -.52), (-1.1, 0, -.10), (-.2, 0, .12), (.7, 0, .06), (1.35, 0, -.26)], [.13, .34, .50, .47, .34], B_)
    k.bol((1.42, 0, -.28), (.42, .33, .33), B_, .15)
    k.buis([(1.65, 0, -.45), (2.15, 0, -.74)], [.17, .085], B_, .1)
    k.buis([(-1.0, 0, -.32), (-.2, 0, -.13), (.7, 0, -.20), (1.3, 0, -.46)], [.20, .36, .34, .20], W, .10)
    k.buis([(1.6, 0, -.56), (2.1, 0, -.82)], [.12, .06], W, .05)
    for s in (-1, 1):
        k.buis([(.75, s * .36, -.22), (.45, s * .78, -.55), (.12, s * .98, -.82)], [.17, .12, .03], B_, .08)
        k.buis([(-1.75, 0, -.55), (-2.05, s * .36, -.86), (-2.40, s * .70, -1.02)], [.13, .13, .03], B_, .06)
        k.bol((1.50, s * .30, -.28), .052, "#0d1216", .01)
        k.bol((1.53, s * .325, -.262), .018, "#ffffff", .004)
        k.buis([(2.08, s * .07, -.755), (1.72, s * .17, -.58), (1.52, s * .27, -.44)], [.018, .02, .012], "#1f3c50", .01, cut=True)
    k.buis([(-.05, 0, .52), (-.32, 0, .92), (-.66, 0, 1.08)], [.24, .13, .03], B_, .10)
    p = Part()
    k.af(p, .035, ruw=.004, grof=.4, kleur=.04, shine=.85)
    return p


def golfvoet():
    """The wave of stone from which the statues leap, on either side of a road. Its foot at 0, x along the road."""
    k = Klei(.6)
    for x, r, h in ((-2.4, 1.6, .8), (-.9, 1.8, 1.5), (.9, 1.7, 2.3), (2.5, 1.3, 1.6)):
        k.bol((x, 0, h - 1.5), (r, 1.5, 1.7), "#3fb4d8")
    k.buis([(1.2, 0, 1.6), (2.5, 0, 3.0), (3.9, 0, 2.9), (4.2, 0, 2.0)], [.95, .75, .5, .14], "#7fd6ea", .4)
    for x, y, z, r in ((2.6, .5, 3.65, .42), (3.4, -.4, 3.6, .4), (4.1, .3, 3.0, .36), (3.0, .1, 3.8, .45), (-2.9, .5, .2, .5), (-1.7, -.8, .9, .45), (-.2, .9, 1.5, .4)):
        k.bol((x, y, z), r, "#f4fbfd", .2)
    k.bol((0, 0, -3.4), (3.6, 1.7, 2.6), "#2f8fb8", .6)
    p = Part()
    k.af(p, .11, ruw=.03, grof=.8, kleur=.06, shine=.6)
    return p


# ------------------------------------------------------------------ counting down to the rocket
def aftelpoort():
    """A gate over the narrow road: two little rockets as posts, a beam of tubes, a round board for the figure (at z = 7.3)."""
    p = Part()
    for s in (-1, 1):
        x = s * 6.15
        p.lathe([(.62, -.6), (.62, .1), (.52, .2), (.52, 5.4), (.50, 5.9), (.40, 6.6), (.22, 7.3), (.06, 7.8), (.001, 7.9)], "gloss", "#f4f6f7", 26, (x, 0, 0))
        p.lathe([(.53, 3.4), (.545, 3.4), (.545, 4.1), (.53, 4.1)], "gloss", "#e5322b", 26, (x, 0, 0)).lathe([(.515, 5.75), (.53, 5.72), (.42, 6.6), (.24, 7.32), (.08, 7.84), (.001, 7.94)], "gloss", "#e5322b", 26, (x, 0, 0))
        p.lathe([(.53, 1.0), (.545, 1.0), (.545, 1.25), (.53, 1.25)], "gloss", "#1f6fd0", 26, (x, 0, 0))
        for i in range(4):
            a = PI / 4 + i * PI / 2
            q = Part()
            upright(q, [(.45, 0), (1.02, -.55), (1.02, .35), (.5, 1.7)], (), .06, .12, "gloss", "#e5322b")
            p.put(q, [(x, 0, 0)], yaw=a)
        for f in (-1, 1):
            q = Part().lathe([(.26, 0), (.26, .08), (.2, .12), (.2, .06), (.001, .06)], "staal", "#c9ced2", 20)
            q.plate(circle(0, 0, .2, 20), (), .075, 0, "glowpaint", rgb("#8fe0ff", .8))
            p.put(q, [(x, f * .49, 4.9)], R=STAND if f > 0 else rotz(PI) @ STAND)
    truss(p, (-5.7, -.35, 5.4), (5.7, -.35, 5.4), (0, 0, 1), .8, 14, .05, "paint", "#ff8a2b")
    truss(p, (-5.7, .35, 5.4), (5.7, .35, 5.4), (0, 0, 1), .8, 14, .05, "paint", "#ff8a2b")
    x = np.linspace(-5.7, 5.7, 15)
    for z in (5.4, 6.2):
        p.cyls(np.column_stack([x, 0 * x - .35, 0 * x + z]), np.column_stack([x, 0 * x + .35, 0 * x + z]), .035, "paint", "#ff8a2b", 6)
    for f in (-1, 1):
        b = Part().lathe([(1.95, .02), (2.12, .02), (2.12, .20), (1.95, .20), (1.95, .10), (.001, .10)], "gloss", "#20345c", 44)
        for i in range(22):
            a = i / 22 * 2 * PI
            b.ball((math.cos(a) * 2.035, math.sin(a) * 2.035, .22), .075, "lamp", rgb("#ffe08a", .8), 8, 5)
        p.put(b, [(0, 0, 7.45)], R=STAND if f > 0 else rotz(PI) @ STAND)
    return dwars(p)


def cijfer(n):
    """The figure on the board, seen from both sides; glows when he comes (custom data)."""
    p = Part()
    q = Part()
    words(q, str(n), 0, .10, 0, 3.1, "#ffffff", .10, "gloei", .3)
    p.put(q)
    p.put(q, yaw=PI)
    return dwars(p)


# ------------------------------------------------------------------ the decks: six metres, each bridge with its own railing
def dek(rand, kant, leuning, hoofd, motief, dun=False):
    """kant: the colour of the side, leuning: of the posts, hoofd: of the hand rail; motief(part, x, y, s) fills the field between two posts.
    dun: a thin plate without beams underneath (.35 deep instead of 1.0), for where a train passes close under it."""
    p = Part()
    H = 3.
    laag, zoom, lijst = (-.32, -.35, -.24) if dun else (-.55, -.72, -.30)
    p.box(-H, H, -rand, rand, laag, .02, "paint", "#ece6da", 0)
    for s in (-1, 1):
        p.box(-H, H, s * (rand - .78), s * rand, 0, .16, "steenrond", "#fbf6ea", .03)
        p.box(-H, H, s * rand, s * (rand + .16), zoom, .24, "paint", kant, .05)
        p.box(-H, H, s * rand, s * (rand + .19), lijst, lijst + .12, "paint", "#ffffff", .02)
        y = s * (rand - .26)
        for x in (-H, 0):
            p.lathe([(.13, .1), (.13, .2), (.085, .3), (.075, .7), (.085, 1.02), (.14, 1.08), (.15, 1.2), (.08, 1.3), (.001, 1.33)], "paint", leuning, 14, (x + .13, y, 0))
            motief(p, x + 1.63, y, s)
        p.cyl((-H, y, 1.06), (H, y, 1.06), .062, "paint", hoofd, 10)
        p.cyl((-H, y, .24), (H, y, .24), .035, "paint", hoofd, 8)
    for x in () if dun else (-1.5, 1.5):
        p.box(x - .25, x + .25, -rand + .4, rand - .4, -1.0, -.5, "paint", "#d8d0c0", .05)
    return p


def staand(p, x, y, z, q):
    """A flat figure in the railing, seen from both sides."""
    p.put(q, [(x, y, z)], R=STAND)


def m_schelp(p, x, y, s):
    for dx in (-.72, .72):
        a = np.linspace(-.25, PI + .25, 23)
        r = .40 * (.92 + .08 * np.abs(np.sin((a + .25) / (PI + .5) * 7 * PI)))
        q = Part().plate(np.vstack([np.stack([np.cos(a) * r * 1.35, np.sin(a) * r * 1.3], 1), [(-.16, -.22), (.16, -.22)]]), (), .035, .07, "paint", "#ff9fb0")
        for i in range(6):
            w = (i + .5) / 6 * PI
            q.cyls([(0, -.12, .03), (0, -.12, -.03)], [(math.cos(w) * .47, math.sin(w) * .45, .045), (math.cos(w) * .47, math.sin(w) * .45, -.045)], .02, "paint", "#fff0ea", 5)
        staand(p, x + dx, y, .50, q)


def m_krab(p, x, y, s):
    for dx in (-.72, .72):
        q = Part().plate(circle(0, 0, .30, 24, .2), (), .04, .08, "paint", "#ff5a3c")
        for k in (-1, 1):
            q.plate(circle(k * .44, .22, .13, 14), [circle(k * .44, .27, .055, 10)], .03, .06, "paint", "#ff5a3c")
            q.cyls([(k * .22, .08, 0), (k * .24, -.06, 0), (k * .2, -.12, 0)], [(k * .38, .16, 0), (k * .46, -.16, 0), (k * .34, -.27, 0)], .028, "paint", "#ff5a3c", 6)
            q.cyl((k * .09, .16, 0), (k * .11, .29, 0), .02, "paint", "#ff5a3c", 6).ball((k * .11, .31, 0), .05, "paint", "#ffffff", 8, 6)
        staand(p, x + dx, y, .60, q)


def m_ster(p, x, y, s):
    for i, dx in enumerate((-.95, 0, .95)):
        q = Part().plate(ster(.36, .5, 5, PI / 2 + .2 * (i - 1)), (), .035, .07, "paint", ("#ff9a2e", "#ffc23d", "#ff7f3a")[i])
        staand(p, x + dx, y, .62, q)


def m_kwal(p, x, y, s):
    for i, dx in enumerate((-.95, 0, .95)):
        c = ("#a98bff", "#ff9fe0", "#7fd0ff")[i]
        a = np.linspace(0, PI, 14)
        q = Part().plate(np.vstack([np.stack([np.cos(a) * .28, np.sin(a) * .26], 1), [(-.14, -.05), (0, .0), (.14, -.05)]]), (), .035, .07, "paint", c)
        for k in (-.18, -.06, .06, .18):
            q.pipe([(k, 0, 0), (k + .04, -.13, 0), (k - .03, -.26, 0), (k + .02, -.38, 0)], .018, "paint", c, 5)
        staand(p, x + dx, y, .68, q)


def m_bamboe(p, x, y, s):
    for i in range(8):
        u = x - 1.3 + 2.6 * (i + .5) / 8
        p.cyl((u, y, .22), (u, y, 1.03), .04, "paint", tone("#d9b45c", 1. - .08 * (i % 3)), 8)
        p.cyls([(u, y, .5), (u, y, .8)], [(u, y, .53), (u, y, .83)], .05, "paint", "#b98f3c", 8)
    p.cyl((x - 1.35, y, .3), (x + 1.35, y, .98), .035, "paint", "#3f9a4a", 8)


def m_schild(p, x, y, s):
    for i, dx in enumerate((-.98, -.33, .33, .98)):
        a = np.arange(6) * PI / 3
        o = np.stack([np.cos(a), np.sin(a)], 1)
        q = Part().plate(o * .34, [o * .22], .035, .07, "paint", "#5fae4a").plate(o * .2, (), .03, .06, "paint", "#e8c76a")
        staand(p, x + dx, y, .63, q)


def m_golf(p, x, y, s):
    t = np.linspace(-1.36, 1.36, 34)
    for z, c, f in ((.46, "#2f8fd0", 0.), (.64, "#5fc0e8", 1.0), (.82, "#ffffff", 2.0)):
        p.pipe(np.column_stack([x + t, 0 * t + y, z + .09 * np.sin(t * 4.62 + f)]), .032, "paint", c, 6)


def m_ruimte(p, x, y, s):
    q = Part().plate(ster(.26, .42, 5), (), .035, .07, "paint", "#ffd23f")
    staand(p, x - .85, y, .64, q)
    q = Part().plate(np.array([(.42, 0), (.18, .13), (-.25, .13), (-.40, .24), (-.36, 0), (-.40, -.24), (-.25, -.13), (.18, -.13)]) @ np.array([[.8, .6], [-.6, .8]]), (), .035, .07, "paint", "#f4f6f7").ball((.04, .05, 0), .07, "paint", "#1f6fd0", 10, 6)
    staand(p, x + .1, y, .64, q)
    q = Part().plate(circle(0, 0, .2, 20), (), .035, .07, "paint", "#ff7a3a").plate(circle(0, 0, .34, 26, .09) @ np.array([[.95, .3], [-.3, .95]]), [circle(0, 0, .26, 26, .05) @ np.array([[.95, .3], [-.3, .95]])], .02, .04, "paint", "#ffd9a0")
    staand(p, x + .95, y, .64, q)


def pijlers(rand, kleur):
    """Two round piles with a beam on them. The piles are one metre long and are made as long as the water is deep: a part of its own."""
    p = Part()
    p.box(-.45, .45, -rand + .1, rand - .1, -1.5, -.95, "paint", "#efe8da", .08)
    for s in (-1, 1):
        p.lathe([(.62, -1.75), (.66, -1.5)], "paint", kleur, 18, (0, s * (rand - 1.5), 0))
    return p


def paal_(rand, kleur):
    p = Part()
    for s in (-1, 1):
        p.cyl((0, s * (rand - 1.5), -1), (0, s * (rand - 1.5), 0), .5, "paint", "#efe8da", 18)
    return p


def kopstuk(kleur, kleur2, top):
    """The pillar at the end of a railing: 1.9 m, with a little figure on it."""
    p = Part()
    paal(p, [(0, 0, -.6, .42, .42, .06), (0, 0, 1.35, .38, .38, .06)], "steenrond", WHITE)
    paal(p, [(0, 0, 1.35, .5, .5, .06), (0, 0, 1.5, .5, .5, .06)], "paint", kleur)
    top(p)
    return p


def _krabje(p):
    k = Klei(.05)
    k.bol((0, 0, 1.74), (.36, .26, .20), ROOD)
    for s in (-1, 1):
        k.buis([(s * .28, .1, 1.72), (s * .5, .22, 1.86)], [.07, .06], ROOD).bol((s * .54, .26, 1.98), (.13, .10, .15), ROOD, .04).bol((s * .54, .30, 2.08), (.05, .12, .07), None, .02, cut=True)
        k.buis([(s * .1, .14, 1.88), (s * .12, .18, 2.06)], [.045, .035], ROOD).bol((s * .12, .19, 2.09), .07, "#ffffff", .01).bol((s * .12, .25, 2.10), .035, "#101418", .005)
        for y in (-.12, .02):
            k.buis([(s * .28, y, 1.70), (s * .46, y * 1.6, 1.74), (s * .50, y * 1.9, 1.52)], [.05, .045, .03], ROOD2)
    k.af(p, .022, kleur=.05, shine=.3)


def _slak(p):
    k = Klei(.03)
    for i in range(26):
        t = i / 25
        a = t * 5.2 * PI
        r = .30 * (1 - t) ** .9
        k.bol((r * math.cos(a), r * math.sin(a), 1.62 + .62 * t), .17 * (1 - t) + .02, "#ffb3bd" if i % 2 else "#fff1e4")
    k.af(p, .025, kleur=.04, shine=.4)


def _sterretje(p):
    k = Klei(.10)
    for i in range(5):
        a = PI / 2 + i * 2 * PI / 5
        k.buis([(0, 0, 1.98), (math.cos(a) * .42, 0, 1.98 + math.sin(a) * .42)], [.17, .06], "#ff8b22")
    for s in (-1, 1):
        k.bol((s * .07, .15, 2.03), .045, "#101418", .005).bol((s * .07, -.15, 2.03), .045, "#101418", .005)
    k.af(p, .024, kleur=.05)


def _kwalletje(p):
    p.put(kwal(.36, "#c9b0ff", "#ff9fe0", 24, 6, .7), [(0, 0, 2.15)])


def _palmblad(p):
    k = Klei(.04)
    k.bol((0, 0, 1.72), (.25, .25, .27), "#7a4a24")
    k.bol((.18, 0, 1.80), .03, "#2a1a0e", .01).bol((.16, .09, 1.74), .03, "#2a1a0e", .01).bol((.16, -.09, 1.74), .03, "#2a1a0e", .01)
    k.af(p, .024, ruw=.012, grof=.1, kleur=.12)


def _schildpadje(p):
    k = Klei(.05)
    k.bol((0, 0, 1.66), (.34, .27, .20), "#6b9a40").bol((.40, 0, 1.76), (.13, .11, .11), HUID)
    for s in (-1, 1):
        k.bol((.22, s * .27, 1.55), (.13, .10, .06), HUID).bol((-.24, s * .24, 1.55), (.10, .08, .06), HUID).bol((.46, s * .08, 1.81), .028, "#101418", .004)
    for x, y in ((0, 0), (.17, .1), (.17, -.1), (-.17, .1), (-.17, -.1)):
        k.bol((x, y, 1.87 - 1.2 * (x * x + y * y)), (.075, .075, .03), "#c9d97a", .02)
    k.af(p, .022, kleur=.06)


def _dolfijntje(p):
    p.put(dolfijn(), [(0, 0, 1.98)], scale=.24)
    p.lathe([(.05, 1.5), (.05, 1.9)], "paint", "#5fc0e8", 10)


def _raketje(p):
    p.lathe([(.10, 1.5), (.15, 1.62), (.17, 1.9), (.13, 2.2), (.05, 2.42), (.001, 2.5)], "gloss", "#f4f6f7", 18).lathe([(.135, 2.18), (.06, 2.42), (.001, 2.52)], "gloss", "#e5322b", 18)
    for i in range(3):
        q = Part()
        upright(q, [(.12, 1.5), (.32, 1.46), (.30, 1.66), (.15, 1.86)], (), .02, .04, "gloss", "#e5322b")
        p.put(q, yaw=i * 2 * PI / 3)


# name: (half the deck, colour of the side, posts, hand rail, figure in the railing, on the pillar)
STIJL = dict(Schelp=(RAND, "#ff9fb0", "#fff4ea", "#ff7f98", m_schelp, _slak), Krab=(RAND, "#f0563a", "#fff1dc", "#d8321f", m_krab, _krabje),
             Ster=(RAND, "#ffb03a", "#fff6e0", "#f08020", m_ster, _sterretje), Kwal=(RAND, "#9a7fe8", "#f6f0ff", "#7a5fd8", m_kwal, _kwalletje),
             Palm=(RAND, "#4fae5a", "#e0be6a", "#b98f3c", m_bamboe, _palmblad), Schild=(SMAL, "#57a052", "#f2ecc8", "#3f8a44", m_schild, _schildpadje),
             Dolf=(SMAL, "#3f9ad8", "#f0f9fd", "#2676b4", m_golf, _dolfijntje), Raket=(SMAL, "#e5482f", "#f4f6f7", "#2a4f9a", m_ruimte, _raketje))
DELEN = dict(Oog=oog, OoglidRood=lambda: ooglid(ROOD2), OoglidWit=lambda: ooglid("#f3f7fb"), OoglidSteen=lambda: ooglid("#8f918c"), OoglidZwart=lambda: ooglid("#26272b"), OoglidOranje=lambda: ooglid("#f07a18"), OoglidGroen=lambda: ooglid("#8fb05c"), OoglidBlauw=lambda: ooglid("#2f567f"),
             Krab=krab, KrabDuimL=lambda: krabduim(-1), KrabDuimR=lambda: krabduim(1), Schelppoort=schelppoort, Parel=parel, Zeester=zeester, ZeesterArm=zeesterarm,
             KwalGroot=lambda: kwal(4.6, "#d9c4ff", "#ff8fdc", 96, 34, 1.35, True), KwalKoord=kwalkoord, KwalA=lambda: kwal(.62, "#d9c4ff", "#a98bff", 28, 8, 1.7), KwalB=lambda: kwal(.62, "#ffd6f2", "#ff8fdc", 28, 8, 1.7),
             KwalC=lambda: kwal(.62, "#c9f0ff", "#5fc0f0", 28, 8, 1.7), KwalPaal=kwalpaal, Schildpad=schild_, SchildpadKop=schildpadkop,
             SchildpadVinL=lambda: schildpadvin(-1), SchildpadVinR=lambda: schildpadvin(1), SchildpadPootL=lambda: schildpadvin(-1, False), SchildpadPootR=lambda: schildpadvin(1, False),
             Dolfijn=dolfijn, Golfvoet=golfvoet, Aftelpoort=aftelpoort, **{"Cijfer%d" % n: (lambda n=n: cijfer(n)) for n in range(6)})
for _n, (_r, _a, _b, _c, _m, _t) in STIJL.items():
    DELEN["Dek" + _n] = lambda r=_r, a=_a, b=_b, c=_c, m=_m: dek(r, a, b, c, m)
    DELEN["Kop" + _n] = lambda a=_a, c=_c, t=_t: kopstuk(a, c, t)
_r, _a, _b, _c, _m, _t = STIJL["Raket"]
DELEN["DekRaketDun"] = lambda r=_r, a=_a, b=_b, c=_c, m=_m: dek(r, a, b, c, m, True)
DELEN.update(JukBreed=lambda: pijlers(RAND, "#ffffff"), JukSmal=lambda: pijlers(SMAL, "#ffffff"), PaalBreed=lambda: paal_(RAND, 0), PaalSmal=lambda: paal_(SMAL, 0))
LOOSE = ("Schelppoort", "Schildpad", "OoglidZwart", "OoglidRood", "OoglidOranje", "OoglidGroen", "OoglidBlauw", "KwalGroot", "KwalA", "KwalB", "KwalC", "KopKwal", "Oog")
