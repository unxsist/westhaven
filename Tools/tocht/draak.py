"""Grandmother Dragon. She is modelled straight, u from her nose to the tip of her tail, w to the wall of the hall, z up from the ring, and then bent
along the lake (IslandTochtHol.h: DraakR, DraakH0, Lijf). Her skin is stone that lived for a thousand years: scales, moss on what lies up, warmth between
the scales of her throat and belly. Eyelids and eyes are parts of their own, so the game can open them."""
from basis import *
R0, H0 = 61.5, math.radians(257.)
S = 10.                            # metres in one unit of the clay
GROND = 14.
STEEN, DIEP, MOS, MOS2, BUIK, WARM = "#7d8f86", "#46554f", "#6d9a3a", "#a3b94a", "#c9b48a", "#ff7a26"
LIJF = np.array(MAAT["draak"])


def dik(u):
    return np.interp(u, LIJF[:, 0], LIJF[:, 1]), np.interp(u, LIJF[:, 0], LIJF[:, 2])


def buig(P):
    """Straight to round the lake: (u, w, z) to the game's axes round the middle of the crater."""
    a = H0 + P[:, 0] / R0
    r = R0 + P[:, 1]
    return np.stack([r * np.cos(a), r * np.sin(a), P[:, 2] + GROND], 1)


def buign(N, P):
    a = H0 + P[:, 0] / R0
    du, dw = np.stack([-np.sin(a), np.cos(a), 0 * a], 1), np.stack([np.cos(a), np.sin(a), 0 * a], 1)
    return unit(N[:, :1] * du + N[:, 1:2] * dw + N[:, 2:] * np.array([0, 0, 1.]))


def m(*v):
    return np.array(v, float) / S


def ell(f, c, r, k=.0, R=None, **kw):
    return f.ell(m(*c), m(*r), R=R, k=k / S, **kw)


def spiegel(maak):
    for s in (-1, 1):
        maak(s)


OOG = np.array([7.5, 2.45, 5.05]); OOGR = 1.36      # where an eye lies (w mirrored) and how big


def schubben(P, N, u, omtrek, maat, hoogte):
    """Scales: rows that lap over each other towards the tail. Returns how far each corner goes out, and how deep it lies in a seam (0..1)."""
    a = u / maat
    b = omtrek / maat
    best, naad = np.full(len(P), -9., np.float32), np.full(len(P), 9., np.float32)
    for rij in (0, 1):
        ra = np.round(a - .5 * rij) + .5 * rij
        rb = np.round(b - .5 * rij) + .5 * rij
        for da in (-1, 0, 1):
            x, y = a - (ra + da), b - rb
            d = np.sqrt((x * .82) ** 2 + (y * 1.0) ** 2)
            hoog = 1. - (d / .78) ** 2 + .34 * x             # lifted at the back edge
            b_ = (d < .78) & (hoog > best)
            naad = np.where(b_, .78 - d, naad)
            best = np.where(b_, hoog, best)
    best = np.clip(best, -.2, 1.3)
    return hoogte * best, np.clip(1 - naad / .16, 0, 1)


def verf(V, N, op, n, warmte, seed, mos=1.):
    """Stone, darker in the seams, moss and little flowers on what lies up, sand-coloured underneath; the fourth number is the warmth."""
    r = Ruis(seed)
    g, h, fijn = r(V, 5., 3), r(V + 31., 1.3, 2), r(V + 77., .35)
    c = meng(kleur(STEEN), kleur("#94a08a"), np.clip(.5 + .8 * g, 0, 1))
    c = meng(c, kleur("#6b7f8c"), np.clip(.8 * r(V + 9., 11., 2), 0, .6))
    onder = ramp(-N[:, 2], -.05, .6)
    c = meng(c, kleur(BUIK), onder * .85)
    c = c * (1 + .13 * fijn + .10 * h)[:, None]
    c = meng(c, kleur(DIEP) * .75, np.clip(n * .75 + (1 - op) * .55, 0, .9))
    top = ramp(N[:, 2] + .30 * g + .22 * h, .52, .86) * mos * (1 - .5 * n)
    groen = meng(kleur(MOS), kleur(MOS2), np.clip(.5 + .9 * h + .4 * fijn, 0, 1)) * (1 + .20 * fijn)[:, None]
    c = meng(c, groen, top)
    bloem = (r(V + 200., .42) > .62) & (top > .75)
    c[bloem] = kleur("#f2d7f0") if seed % 2 else kleur("#fbe27a")
    w = np.clip(warmte * n * (1 - top), 0, 1)
    c = meng(c, kleur(WARM), w)
    return np.column_stack([np.clip(c, 0, 1), 1 - w * .9]).astype(np.float32)


_g = [(-.20, 0, 1.30), (.02, 1.25, 1.28), (.75, 2.35, 1.27), (2.1, 3.10, 1.27), (4.1, 3.48, 1.30), (6.2, 3.72, 1.42), (7.9, 4.28, 1.82), (8.9, 4.74, 2.45), (9.15, 4.92, 3.0)]
GLIMLACH = [(a, -b, c) for a, b, c in _g[:0:-1]] + _g


def kop():
    f = geo.Field()
    # A broad flat head like a friendly crocodile: skull, cheeks, and a wide soft muzzle with her chin on the ground.
    ell(f, (11.2, 0, 3.5), (4.6, 4.1, 3.0))
    ell(f, (5.6, 0, 1.95), (5.2, 3.35, 1.75), 1.8)
    ell(f, (2.3, 0, 2.00), (2.5, 3.05, 1.65), 1.2)
    ell(f, (5.0, 0, .75), (5.6, 3.20, .95), .7)                       # the lower jaw
    ell(f, (14.2, 0, 3.4), (4.4, 3.7, 3.1), 1.8)
    spiegel(lambda s: ell(f, (9.2, s * 3.35, 2.3), (2.5, 1.45, 1.6), 1.0))
    # Eyes that look forwards over her nose: bulges, a brow above, the hollow in front.
    spiegel(lambda s: ell(f, (OOG[0] + .55, s * OOG[1], OOG[2] + .1), (1.75, 1.65, 1.65), .7))
    spiegel(lambda s: ell(f, (OOG[0] + .15, s * (OOG[1] + .10), OOG[2] + 1.42), (1.75, 1.55, .55), .45, R=np.array(roty(.22) @ rotx(s * .16))))
    spiegel(lambda s: f.ell(m(OOG[0] - .62, s * (OOG[1] + .14), OOG[2] - .02), m(1.62, 1.42, 1.34), k=.35 / S, cut=True))
    spiegel(lambda s: f.tube([m(5.9, s * 1.9, 3.75), m(5.75, s * 3.0, 3.52), m(6.6, s * 4.1, 3.45), m(8.0, s * 4.55, 3.7)], [.014, .034, .034, .012], k=.03))
    # Bridge of the nose with three folds; nostrils high on the muzzle, with a thick rim.
    ell(f, (4.6, 0, 3.35), (3.2, 1.0, .45), 1.1)
    for i in range(3):
        f.tube([m(4.0 + i * .75, -1.15, 3.30 + i * .12), m(3.8 + i * .75, 0, 3.72 + i * .10), m(4.0 + i * .75, 1.15, 3.30 + i * .12)], [.010, .022, .010], k=.025)
    spiegel(lambda s: ell(f, (1.35, s * 1.55, 3.20), (1.15, .85, .72), .55))
    spiegel(lambda s: f.tube([m(-.35, s * 1.86, 3.42), m(.55, s * 1.66, 3.32), m(1.7, s * 1.35, 2.9)], [.040, .036, .016], k=.018, cut=True))
    # Her mouth: one long smile right round the muzzle, that curls up in her cheeks.
    f.tube([m(*q) for q in GLIMLACH], [.013] + [.019] * (len(GLIMLACH) - 2) + [.013], k=.016, cut=True)
    f.tube([m(a, b * 1.012, c - .24) for a, b, c in GLIMLACH[2:-2]], .016, k=.03)                  # her lower lip
    spiegel(lambda s: ell(f, (9.05, s * 4.72, 3.05), (.62, .42, .55), .4))
    spiegel(lambda s: f.cap(m(1.35, s * 2.62, 1.42), m(1.05, s * 2.86, 2.15), .026, .006, k=.004, tag="tand"))
    # Horns that curl back, a fringe of small ones, ears like leaves.
    for s in (-1, 1):
        f.tube([m(12.6, s * 2.0, 6.4), m(14.4, s * 2.7, 8.1), m(17.0, s * 3.4, 8.9), m(19.4, s * 3.7, 8.3), m(20.8, s * 3.6, 7.2)], [.105, .092, .070, .044, .012], k=.05, tag="hoorn")
        for i, (a, b, c, l) in enumerate(((11.0, 3.5, 5.6, 1.0), (12.4, 3.95, 4.9, 1.25), (13.8, 4.05, 4.0, 1.4), (14.9, 3.9, 3.0, 1.2))):
            f.cap(m(a, s * b, c), m(a + l * 1.5, s * (b + l * .55), c + l * .25), .040 + .004 * i, .008, k=.03, tag="hoorn")
        f.ribbon([m(12.9, s * 3.2, 5.9), m(14.2, s * 4.5, 6.9), m(15.8, s * 5.5, 6.9), m(17.3, s * 6.0, 6.1)], np.array([.035, .115, .110, .015]), .016, (0, s * -.45, 1.), k=.035, tag="oor")
    # The neck she shares with her body.
    f.tube([m(14., 0, 3.0), m(18., 0, 2.7), m(22.5, 0, 2.45)], [.33, .29, .27], k=.12)
    f.add(lambda P: P[:, 2] + 0. * P[:, 0], m(-3, -9, -4), m(24, 9, 0), k=.0, cut=True) if False else None
    V, T, N, op = klei(f, .095, 170000, S, keer=2)
    kies = V[:, 0] < 21.2
    T = T[kies[T].all(1)]
    used = np.unique(T); back = np.full(len(V), -1); back[used] = np.arange(len(used)); V, N, op, T = V[used], N[used], op[used], back[T]
    d_mond = np.min([geo.capsule(V.astype(np.float32), GLIMLACH[i], GLIMLACH[i + 1], .16) for i in range(len(GLIMLACH) - 1)], 0)
    # Scales on the back of her head and neck, smaller towards the muzzle; none round the eyes and on the lips.
    d_oog = np.minimum(*[np.linalg.norm(V - OOG * (1, s, 1), axis=1) for s in (-1, 1)])
    hoek = np.arctan2(V[:, 1], V[:, 2] - 2.6)
    uit, naad = schubben(V, N, V[:, 0] + .9, hoek * 3.6, .82, .15)
    waar = ramp(V[:, 0], 3.2, 8.5) * ramp(d_oog, 1.8, 2.8) * ramp(d_mond, .1, .7) * ramp(V[:, 2], .3, 1.2) * ramp(np.abs(hoek), 2.6, 2.1)
    hoorn = ramp(V[:, 2], 7.2, 7.9) * ramp(V[:, 0], 12.6, 13.4)
    waar = waar * (1 - hoorn)
    r = Ruis(3)
    V2 = V + N * (uit * waar + .05 * r(V, .8, 2) + .018 * r(V, .22))[:, None]
    N2 = geo.vertex_normals(V2, T)
    C = verf(V2, N2, op, naad * waar, .15 * ramp(V[:, 2], 2.5, .8), 1, mos=.9 * ramp(V[:, 0], 5.5, 9.5) * ramp(d_oog, 1.6, 2.6))
    # A softer, rosier muzzle; horns of old ivory; the mouth dark, its corners warm.
    snuit = (1 - ramp(V[:, 0], 3., 7.5)) * .55
    C[:, :3] = meng(C[:, :3], kleur("#a9a58e"), snuit)
    blos = np.exp(-((V[:, 0] - 8.9) ** 2 / 3.0 + (np.abs(V[:, 1]) - 4.7) ** 2 / 1.6 + (V[:, 2] - 2.7) ** 2 / 1.4))
    d_tand = np.minimum(*[geo.capsule(V.astype(np.float32), (1.35, s * 2.62, 1.42), (1.05, s * 2.86, 2.15), .26, .06) for s in (-1, 1)])
    C[:, :3] = meng(C[:, :3], kleur("#e08c72"), .75 * blos)
    ribbel = .5 + .5 * np.sin((V[:, 0] * 1.0 + V[:, 2] * .4) * 7.)
    C[:, :3] = meng(C[:, :3], kleur("#e9dcb6") * (1 - .22 * ribbel)[:, None], hoorn)
    fr = np.zeros(len(V))
    for s in (-1, 1):
        for a, b, c, l in ((11.0, 3.5, 5.6, 1.0), (12.4, 3.95, 4.9, 1.25), (13.8, 4.05, 4.0, 1.4), (14.9, 3.9, 3.0, 1.2)):
            d = geo.capsule(V.astype(np.float32), (a + l * .45, s * (b + l * .18), c + .07), (a + l * 1.6, s * (b + l * .58), c + l * .26), .42, .10)
            fr = np.maximum(fr, ramp(-d, -.16, .10))
    C[:, :3] = meng(C[:, :3], kleur("#e3d2a4") * (1 - .15 * ribbel)[:, None], fr)
    C[:, :3] = meng(C[:, :3], kleur('#3a2320'), ramp(-d_mond, -.10, .05)); C[:, :3] = meng(C[:, :3], kleur('#f4ecd6'), ramp(-d_tand, -.12, -.04))
    d_neus = np.minimum(*[geo.capsule(V.astype(np.float32), (-.35, s * 1.86, 3.42), (1.7, s * 1.35, 2.9), .30, .14) for s in (-1, 1)])
    binnen = ramp(-d_neus, -.16, .02)
    C[:, :3] = meng(C[:, :3], kleur("#5a2216"), binnen); C[:, 3] = np.minimum(C[:, 3], 1 - .30 * binnen)
    p = Part()
    huid(p, "huid", buig(V2), T, buign(N2, V2), C, om=True)
    # Moss that hangs from her chin and brows like a beard; whiskers.
    g = np.random.default_rng(4)
    for s in (-1, 1):
        # Her beard: locks of moss along her jaw, thick at the root, curling forwards on the ground.
        for i in range(170):
            u = -.35 + 7.4 * ((i + g.uniform(0, 1)) / 170) ** .9; w = float(np.interp(u, (-.4, .1, .9, 2.4, 4.4, 7.), (.55, 1.55, 2.45, 3.08, 3.34, 3.55))) + g.uniform(-.12, .04); z = g.uniform(.45, 1.0); l = g.uniform(.6, 1.7) * (1.25 - .08 * u)
            uit = np.array([-.8 if u < .6 else -.25, .55 if u > .1 else .2]) * l; q = np.linspace(0, 1, 7); kr = g.uniform(-.5, .5)
            Q = np.column_stack([u + uit[0] * q ** 1.5 + kr * np.sin(q * 5.) * .25, s * (w + uit[1] * np.sin(q * 1.7) + kr * np.cos(q * 4.) * .1), np.maximum(.05 + .10 * q, z - l * np.sin(np.minimum(q * 1.35, 1.35)) * .85)])
            zes = np.arange(5) / 5 * 2 * PI; c = meng(kleur("#4f6b34"), kleur("#93a35c"), g.uniform(0, 1) ** 1.5)
            p.sweep(buig(Q), np.stack([np.cos(zes) * .75, np.sin(zes)], 1), "huid", np.array([*np.clip(c * g.uniform(.75, 1.1), 0, 1), 1.], np.float32), True, False, True, hard=80, scale=np.array([.9, 1.1, 1.05, .9, .7, .42, .08]) * g.uniform(.035, .075))
        for i, (du, dz, l) in enumerate(((0, 0, 4.4), (.7, -.35, 3.6), (1.3, -.6, 2.9))):
            t = np.linspace(0, 1, 9)
            Q = np.column_stack([2.0 + du + t * l * .55, s * (2.85 + t * l * .80), 2.30 + dz + np.sin(t * 2.6) * .55 - t * t * .9])
            a = np.linspace(.085, .012, 9)
            pad = buig(Q)
            p.sweep(pad, np.stack([np.cos(np.arange(6) / 6 * 2 * PI), np.sin(np.arange(6) / 6 * 2 * PI)], 1), "huid", rgb("#e9dcb6"), True, False, True, hard=80, scale=a)
    return p


MUTS = [(10.7, .0, 5.7), (10.75, .15, 6.9), (11.0, .75, 8.2), (11.5, 1.9, 8.95), (11.9, 3.3, 8.75), (12.0, 4.5, 7.7), (11.8, 5.2, 6.4)]


def muts():
    """Her nightcap: striped wool with a border of fluff, folded over to the side where the train comes by, and a pompon at its end."""
    f = geo.Field(); f.tube([m(*q) for q in MUTS], [.178, .165, .135, .105, .078, .054, .034], k=.03); V, T, N, op = klei(f, .052, 60000, S); r = Ruis(27)
    L = np.array(MUTS); best, s_ = np.full(len(V), 99.), np.zeros(len(V)); run = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(L, axis=0), axis=1))])
    for i in range(len(L) - 1):
        d = L[i + 1] - L[i]; h = np.clip(((V - L[i]) @ d) / (d @ d), 0, 1); q = np.linalg.norm(V - L[i] - h[:, None] * d, axis=1); k = q < best; best = np.where(k, q, best); s_ = np.where(k, run[i] + h * np.linalg.norm(d), s_)
    plooi = .10 * np.sin(s_ * 4.6 + 1.6 * r(V, 1.6)) * ramp(s_, 1., 3.) + .07 * r(V, .7, 2); brei = .022 * np.sin(s_ * 34.); V2 = V + N * (plooi + brei)[:, None]; N2 = geo.vertex_normals(V2, T)
    streep = ramp(np.sin(s_ * 2 * PI / 1.9 + .35 * r(V, 2.)), -.12, .12); C = meng(kleur("#c5322e"), kleur("#f3ead8"), streep) * (.72 + .28 * op)[:, None] * (1 + .06 * np.sin(s_ * 34.))[:, None]
    p = Part(); huid(p, "stof", buig(V2), T, buign(N2, V2), np.column_stack([np.clip(C, 0, 1), np.ones(len(V))]), om=True)
    # Fluff: the border and the pompon.
    f = geo.Field(); as_ = unit(np.array([.02, .10, 1.])); x = unit(np.cross([0, 1., 0], as_)); y = np.cross(as_, x); c0 = np.array([10.72, .02, 6.05])
    ring = [c0 + (x * math.cos(a) * 1.80 + y * math.sin(a) * 1.86) for a in np.arange(25) / 24 * 2 * PI]; f.tube([m(*q) for q in ring], .046, k=.01); f.ball(m(11.72, 5.42, 5.85), .088, k=.01) if hasattr(f, "ball") else f.ell(m(11.72, 5.42, 5.85), m(.88, .88, .88), k=.001)
    V, T, N, op = klei(f, .075, 26000, S); a, b, wie = cellen(V / .24, 8); pl = .16 * (1 - a) + .05 * r(V, .2, 2); V2 = V + N * pl[:, None]; N2 = geo.vertex_normals(V2, T); C = kleur("#fbf6ea") * (.70 + .30 * np.clip(1.25 - a, 0, 1))[:, None] * (.8 + .2 * op)[:, None]
    huid(p, "stof", buig(V2), T, buign(N2, V2), np.column_stack([np.clip(C, 0, 1), np.ones(len(V))]), om=True); return p


def lijf():
    f = geo.Field()
    us = np.concatenate([np.arange(18., 60., 3.), np.arange(60., 160.1, 4.)])
    ha, ho = dik(us)
    # A tube with the width and height of `Lijf`, as the rules know it.
    def romp(P):
        u = P[:, 0] * S
        a, h = dik(u)
        q = np.sqrt((P[:, 1] * S / a) ** 2 + (np.maximum(P[:, 2] * S, -.35 * h) / h) ** 2)
        return ((q - 1.) * np.minimum(a, h) * .82 / S).astype(np.float32)
    f.add(romp, m(18.0, -7.6, -1.2), m(160.5, 7.6, 10.8))
    f.box(m(12., 0, 2), m(6.0, 9, 9), cut=True)
    def poot(s):
        # Folded front leg, the paw beside her neck; the thigh behind and its foot.
        ell(f, (49., s * 5.6, 4.3), (4.6, 1.9, 3.6), 1.4, R=np.array(roty(.35)))
        f.tube([m(51., s * 6.7, 3.2), m(48.5, s * 7.0, 1.6), m(43., s * 6.3, 1.25), m(38.4, s * 5.6, 1.15)], [.15, .135, .115, .125], k=.05)
        for i in range(4):
            w = s * (5.6 + (i - 1.5) * .74)
            f.cap(m(38.6, w, 1.0), m(36.1, w + s * (i - 1.5) * .22, .72), .064, .052, k=.025)
            f.cap(m(36.2, w + s * (i - 1.5) * .22, .75), m(34.7, w + s * (i - 1.5) * .30, .22), .040, .008, k=.008, tag="klauw")
        ell(f, (80., s * 5.4, 4.0), (6.6, 2.1, 4.1), 1.5, R=np.array(roty(-.25)))
        f.tube([m(85., s * 6.6, 2.0), m(79., s * 7.3, 1.2), m(73., s * 7.0, 1.0)], [.13, .125, .11], k=.05)
        for i in range(4):
            w = s * (7.0 + (i - 1.5) * .66)
            f.cap(m(73., w, .9), m(70.6, w, .66), .058, .046, k=.025)
            f.cap(m(70.7, w, .68), m(69.3, w, .20), .036, .008, k=.008, tag="klauw")
    spiegel(poot)
    # Wings, folded along her flanks: three fingers and the skin between them, in folds.
    for s in (-1, 1):
        f.tube([m(46.5, s * 4.3, 7.6), m(50., s * 5.6, 8.9), m(55., s * 6.3, 9.2), m(57.5, s * 6.5, 8.4)], [.085, .078, .066, .055], k=.05)
        for i, (z0, z1, w1, u1) in enumerate(((8.5, 7.9, 5.5, 88.), (7.4, 5.7, 7.0, 90.), (6.2, 3.8, 7.6, 86.))):
            f.tube([m(57., s * 6.6, 8.4 - i * .7), m(66., s * (6.9 + .25 * i), z0 - .1), m(78., s * (w1 + .5), (z0 + z1) / 2), m(u1, s * w1, z1)], [.052, .046, .036, .012], k=.02)
        for i in range(3):
            f.ribbon([m(56.5, s * 6.55, 7.9 - i * .8), m(66., s * (6.85 + .22 * i), 7.6 - i * 1.15), m(77., s * (6.6 + .35 * i), 7.2 - i * 1.35), m(86., s * (5.9 + .7 * i), 7.0 - i * 1.5)], np.array([.045, .085, .080, .02]), .012, (0, s * .92, .40), k=.03)
    f.box(m(90., 0, -5.), m(80., 12, 5.3), cut=True)
    V, T, N, op = klei(f, .19, 330000, S, keer=2)
    u = V[:, 0]
    a, h = dik(u)
    hoek = np.arctan2(V[:, 1] / a, V[:, 2] / h)
    op_romp = np.abs(np.sqrt((V[:, 1] / a) ** 2 + (V[:, 2] / h) ** 2) - 1.) < .16
    maat = np.interp(u, [18, 45, 95, 130, 160], [1.05, 1.7, 1.6, 1.0, .5])
    # Steps in the size of the scales would tear the rows: the metres along her are stretched instead.
    us = np.linspace(0, 160, 641); rij = np.concatenate([[0], np.cumsum(.25 / np.interp((us[1:] + us[:-1]) / 2, [18, 45, 95, 130, 160], [1.05, 1.7, 1.6, 1.0, .5]))])
    uit, naad = schubben(V, N, np.interp(u, us, rij), np.round(np.interp(u, [18, 45, 95, 130, 160], [14, 18, 18, 14, 8]) * 0 + 16) * hoek / PI, 1., 1.)
    waar = op_romp * ramp(np.abs(hoek), 1.75, 1.45) * ramp(np.abs(V[:, 1]), .55, 1.25)          # along the middle of her back lies a path
    r = Ruis(8)
    V2 = V + N * (uit * waar * maat * .115 + .09 * r(V, 1.6, 2) + .03 * r(V, .5))[:, None]
    V2[:, 2] = np.where(np.abs(V[:, 1]) < 1.1, np.minimum(V2[:, 2], V[:, 2] + .05), V2[:, 2])
    N2 = geo.vertex_normals(V2, T)
    warm = .95 * ramp(V[:, 2] / h, .62, .12) * ramp(u, 26, 44) * ramp(u, 104, 84)
    pad = ramp(1.35 - np.abs(V[:, 1]), 0, .5) * ramp(V[:, 2] / h, .8, .95)
    C = verf(V2, N2, op, np.maximum(naad * waar, .0), warm, 2, mos=1.)
    C[:, :3] = meng(C[:, :3], kleur("#93a65a") * (1 + .16 * r(V, .6))[:, None], pad * .8)
    vlies = ramp(np.abs(V[:, 1]), 6.2, 6.6) * ramp(V[:, 2], 2.6, 3.4) * ramp(u, 55, 58) * ramp(u, 91, 88)
    C[:, :3] = meng(C[:, :3], kleur("#b0674a") * (1 + .2 * r(V, 1.2, 2))[:, None], vlies * .72); C[:, 3] = np.where(vlies > .5, 1., C[:, 3])
    kl = np.zeros(len(V))
    for s in (-1, 1):
        for i in range(4):
            for u0, w0, t in ((36.2, 5.6 + (i - 1.5) * .96, 0), (70.7, 7.0 + (i - 1.5) * .66, 0)):
                kl = np.maximum(kl, ramp(-(V[:, 0] - u0 - .1), 0, .35) * (np.abs(V[:, 1] - s * w0) < .55) * (V[:, 0] > u0 - 2.4) * (V[:, 2] < 1.4))
    C[:, :3] = meng(C[:, :3], kleur("#e9dcb6"), kl)
    kop_, staart = Part(), Part()
    p = Part()
    huid(p, "huid", buig(V2), T, buign(N2, V2), C, om=True)
    return p


def kam():
    """Crystals along her back, in two rows with a path between them; they glow with her breath."""
    p = Part(); g = np.random.default_rng(12)
    u = 24.
    while u < 152.:
        a, h = dik(u)
        groot = np.interp(u, [20, 34, 50, 68, 100, 135, 155], [1.1, 1.7, 3.4, 3.1, 2.1, 1.2, .5])
        for s in (-1, 1):
            w = s * (np.interp(u, [20, 45, 100, 150], [1.25, 1.75, 1.45, .7]) + g.uniform(-.1, .15))
            if abs(w) > a * .8:
                continue
            z = h * math.sqrt(max(0., 1 - (w / a) ** 2)) - .15
            at = np.array([[u + g.uniform(-.4, .4), w, z]])
            op = np.array([[.42 + g.uniform(-.12, .12), s * .30, 1.]])
            warm = float(np.interp(u, [20, 70, 155], [0, .55, 1.]))
            cols = [meng(kleur("#ffb03c"), kleur("#ff5a3c"), np.array(warm)), meng(kleur("#ffd87a"), kleur("#ff8a5a"), np.array(warm)), kleur("#ffc05a")]
            tros(p, buig(at)[0], buign(op, at)[0], groot * g.uniform(.8, 1.15), int(g.integers(3, 6)), cols, int(g.integers(1 << 30)), .5, "kam", .75, .17)
        u += groot * .78 + .55
    return p


def oog():
    """One eye, round its own middle; it looks along x. Amber, with a tall pupil and a spark of light."""
    p = Part(); n, m_ = 48, 32
    th = np.linspace(0, PI, m_ + 1); ph = np.arange(n) / n * 2 * PI
    P = np.stack([np.cos(th)[:, None] * np.ones(n), np.sin(th)[:, None] * np.cos(ph), np.sin(th)[:, None] * np.sin(ph)], 2) * OOGR
    V = P.reshape(-1, 3)
    i, j = np.meshgrid(np.arange(m_), np.arange(n), indexing="ij"); i, j = i.ravel(), j.ravel(); j1 = (j + 1) % n
    q = np.stack([i * n + j, i * n + j1, (i + 1) * n + j1, (i + 1) * n + j], 1)
    T = np.concatenate([q[:, [0, 2, 1]], q[:, [0, 3, 2]]])
    N = unit(V); f = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]); om = (f * N[T[:, 0]]).sum(1) < 0
    T[om] = T[om][:, ::-1]
    p.add("oog", V, T, N[T], np.stack([.5 + V[:, 1] / OOGR * .5, .5 - V[:, 2] / OOGR * .5], 1)[T], rgb("#ffb52e"))
    return p


def lid():
    """Her eyelid: half a shell a little wider than the eye; at rest (as it is modelled) it covers the front, the game turns it back round y."""
    p = Part(); r = Ruis(21); n, m_ = 56, 30
    a = np.linspace(-PI / 2 - .12, PI / 2 + .12, n); b = np.linspace(-.62, 1.62, m_)       # from below the middle up over the top
    A, B = np.meshgrid(a, b, indexing="ij")
    for R_, om, mat in ((OOGR * 1.10, False, "huid"), (OOGR * 1.02, True, "huid")):
        V = np.stack([np.cos(A) * np.cos(B), np.sin(A), np.cos(A) * np.sin(B)], 2).reshape(-1, 3)
        plooi = .022 * np.sin(B * 15.).ravel() * ramp(B.ravel(), .1, .8)
        V = V * (R_ + (plooi if not om else 0) + .012 * r(V * 1.2, .3))[:, None] if not om else V * R_
        i, j = np.meshgrid(np.arange(n - 1), np.arange(m_ - 1), indexing="ij"); i, j = i.ravel(), j.ravel()
        q = np.stack([i * m_ + j, (i + 1) * m_ + j, (i + 1) * m_ + j + 1, i * m_ + j + 1], 1)
        T = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])
        N = geo.vertex_normals(V, T)
        if (N * V).sum() < 0:
            T, N = T[:, ::-1], -N
        if om:
            T, N = T[:, ::-1], -N
        c = meng(kleur("#8c9a86"), kleur("#6f8078"), np.clip(.5 + r(V, .5, 2) + .5 * np.sin(B * 15.).ravel(), 0, 1))
        rand = ramp(-B.ravel(), .42, .58)
        c = meng(c, kleur("#39433f"), rand)
        huid(p, mat, V, T, N, np.column_stack([c, np.ones(len(V))]))
    # Lashes, long ones: she is a grandmother.
    for a in np.linspace(-1.05, 1.05, 11):
        b0 = -.60
        d = lambda b_, R_: np.array([math.cos(a) * math.cos(b_), math.sin(a), math.cos(a) * math.sin(b_)]) * R_
        l = .62 + .20 * abs(a)
        p.sweep(np.array([d(b0, OOGR * 1.09), d(b0 - .10, OOGR * (1.12 + l * .28)), d(b0 - .06, OOGR * (1.14 + l * .52)) + [0, a * .10, .06], d(b0 + .06, OOGR * (1.16 + l * .70)) + [0, a * .16, .16]]),
                np.stack([np.cos(np.arange(5) / 5 * 2 * PI), np.sin(np.arange(5) / 5 * 2 * PI)], 1), "huid", rgb("#2c3330"), True, False, True, hard=80, scale=np.array([.040, .034, .022, .006]))
    return p


def maak():
    # The eyes and lids stand by themselves: the game puts them where OOG says.
    return dict(DraakKop=kop, DraakLijf=lijf, DraakKam=kam, DraakOog=oog, DraakLid=lid, DraakMuts=muts)


def oogplaats(s):
    P = np.array([OOG * (1, s, 1)])
    return buig(P)[0]
