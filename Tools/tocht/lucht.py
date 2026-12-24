"""The air: wings on his back, the paraglider, the geese that lead the way, the great bird, the cannons that shoot softly.
Wings: the origin between his shoulders, x ahead, y to the right. The canopy: the origin where he sits. A goose: x ahead, its wings turn at their own origin (the shoulder).
The great bird: who rides it sits at the origin. The cannon: x where it shoots, z 0 the ground, its barrel turns at 1.2 m."""
from basis import *
from water import wikkel, stam, TOUW
REGEN = ("#e5352d", "#f58a25", "#f9cf2e", "#4fb84a", "#2aa4dc", "#3a62c9", "#8a4fc0")


def vlies(p, R0, R1, mat, col, dik=.012, om=False):
    """Cloth between two edges (n,3 each): both sides, with a little thickness. col (n-1,4) or one."""
    n = len(R0); P = np.stack([R0, R1], 1); C = col if not (isinstance(col, np.ndarray) and col.ndim == 2) else col[:, None]
    p.sheet(P, mat, C, two=True, flip=om)


def vleugel(e):
    """One wing of the suit: a dragon's wing of cloth, 2.5 m, four fingers with a curved seam between them. e: 1 right, -1 left."""
    p = Part(); schouder = np.array([.02, .10, .06]); pols = np.array([.34, 1.05, .42]); top = [np.array(q, float) for q in ((.12, 2.55, .34), (-.62, 2.12, .16), (-1.02, 1.42, .04), (-1.12, .66, -.02), (-.98, .10, -.04))]
    kl = ("#e5352d", "#f58a25", "#f9cf2e", "#f58a25")
    def boog(a, b, k, zak): t = np.linspace(0, 1, k)[:, None]; return a + (b - a) * t + np.array([0, 0, zak]) * 4 * t * (1 - t)
    for i in range(4):
        A, B = top[i], top[i + 1]; m = 9; rijen = []
        for j in range(m + 1):                                                            # from the wrist outwards; the rim hangs in like that of an umbrella
            s = j / m; r = []
            for k in range(8): t = k / 7; Q = (A + (B - A) * t); naar = pols * (1 - s) + Q * s; bol = .11 * math.sin(s * PI * .9) * 4 * t * (1 - t) * (.4 + s); hol_ = .20 * s ** 5 * 4 * t * (1 - t); naar = naar + np.array([0, 0, bol]) + (pols - Q) * hol_ * .6; r.append(naar)
            rijen.append(r)
        rij = np.array(rijen); C = np.zeros((m, 7, 4), np.float32); C[..., 3] = 1
        for j in range(m): C[j, :, :3] = kleur(kl[i]) if j < m - 1 else kleur("#fff4dc")
        p.sheet(rij, "stof", C, two=True)
    # Between the wrist and the body.
    rij = np.array([[schouder * (1 - t) + pols * t, *(np.array([schouder * (1 - t) + pols * t]) * (1 - s) + (top[4] * (1 - t) + pols * t) * s for s in (.33, .66, 1.))] for t in np.linspace(0, 1, 9)], object); rij = np.array([[np.asarray(q, float).reshape(3) for q in r] for r in rij]); p.sheet(rij, "stof", rgb("#e5352d"), two=True)
    for q, r in [(schouder, .034)]: p.pipe(np.concatenate([boog(schouder, pols, 6, .06)]), .034, "stof", rgb("#7a2b1e"), 8)
    for Q in top[:4]: L = boog(pols, Q, 9, .05); p.sweep(L, np.stack([np.cos(np.arange(8) * PI / 4), np.sin(np.arange(8) * PI / 4)], 1) * .024, "stof", rgb("#7a2b1e"), True, False, True, hard=80, scale=np.linspace(1.1, .45, 9)); p.ball(Q, .028, "metaal", rgb("#e8b23a"), 8, 5)
    p.ball(pols, .055, "metaal", rgb("#e8b23a"), 12, 8); p.cyl(pols + (0.02, 0, .03), pols + (.13, .02, .13), .03, "verf", rgb("#fff4dc"), 8, r2=.004)
    if e < 0: q = Part(); q.put(p, [(0, 0, 0)], scale=np.array([[1., -1., 1.]])); return q
    return p


def tuig():
    """What the wings hang on: a round pack with a little propeller that turns nothing, two straps, a tail with a tuft."""
    p = Part(); f = geo.Field(); q = lambda *v: np.array(v, float); f.ell(q(-.10, 0, .0), q(.12, .19, .24), k=.03); f.ell(q(-.19, 0, -.05), q(.06, .12, .13), k=.03); V, T, N, op = klei(f, .013, 3000, 1.); huid(p, "stof", V, T, N, np.column_stack([meng(kleur("#2a8fd0"), kleur("#1c5c94"), 1 - op), np.ones(len(V))]))
    for e in (-1, 1): p.pipe(np.array([[-.06, e * .12, .20], [.06, e * .14, .24], [.13, e * .14, .10], [.11, e * .15, -.10], [-.04, e * .16, -.18]]), .020, "stof", rgb("#f9cf2e"), 7); p.ball((-.02, e * .12, .07), .045, "metaal", rgb("#e8b23a"), 10, 6)
    t = np.linspace(0, 1, 12); L = np.column_stack([-.16 - 1.05 * t, .05 * np.sin(t * 5), -.16 + .10 * np.sin(t * 3.4) + .16 * t ** 2]); p.sweep(L, np.stack([np.cos(np.arange(8) * PI / 4), np.sin(np.arange(8) * PI / 4)], 1) * .05, "stof", rgb("#e5352d"), True, False, True, hard=80, scale=np.linspace(1.1, .3, 12))
    for i in range(6): a = L[2 + i]; p.sheet(np.array([[a + (.07, 0, .03), a + (.02, 0, .13)], [a + (-.07, 0, .03), a + (-.05, 0, .12)]]), "stof", rgb("#f9cf2e"), two=True)
    a = np.linspace(0, 2 * PI, 9)[:-1]; e = L[-1]; ster = np.array([[-.05 + .16 * math.cos(q) * (1 if i % 2 == 0 else .55), 0, .16 * math.sin(q) * (1 if i % 2 == 0 else .55)] for i, q in enumerate(a)]); P = np.concatenate([[[-.05, 0, 0]], ster]) + e; T = np.array([[0, 1 + i, 1 + (i + 1) % 8] for i in range(8)]); p.add("stof", P, T, None, None, rgb("#f9cf2e")); p.add("stof", P, T[:, ::-1], None, None, rgb("#f9cf2e")); return p


def scherm():
    """The paraglider: a bow of 21 cells in the colours of the rainbow, nine metres wide, six above him; lines, two handles, a seat."""
    p = Part(); n = 21; B, H = 4.6, 6.3
    def plek(u, v, dik):                                                                  # u -1..1 across, v 0 front to 1 back, dik 0 under to 1 top
        a = u * 1.12; koorde = 2.05 * (1 - .55 * abs(u) ** 2.4); y = B * math.sin(a) / math.sin(1.12); z = H - 2.35 * (1 - math.cos(a)) / (1 - math.cos(1.12)) * .82
        prof = .30 * (1 - .5 * u * u) * (2.969 * math.sqrt(v) - 1.26 * v - 3.516 * v * v + 2.843 * v ** 3 - 1.036 * v ** 4) / 1.0
        nz = np.array([0, math.sin(a) * .62, math.cos(a) * .9 + .1]); return np.array([.95 - koorde * v - .15 * u * u, y, z]) + nz * (prof * (1. if dik else -.22)) + np.array([0, 0, -.05 * v])
    vs = np.array([0, .015, .05, .12, .24, .40, .58, .78, 1.])
    for i in range(n):
        u0, u1 = -1 + 2 * i / n, -1 + 2 * (i + 1) / n; um = (u0 + u1) / 2; k = REGEN[min(6, int(abs(um) * 7.4))]
        for dik in (1, 0):
            R = np.array([[plek(u0 + (u1 - u0) * s, v, dik) + np.array([0, math.sin(um * 1.12) * .6, 1.]) * (.075 if dik else -.02) * math.sin(s * PI) * min(1., v * 9) * (1 - .6 * v) for s in (0, .25, .5, .75, 1.)] for v in vs]); C = np.zeros((8, 4, 4), np.float32); C[...] = rgb(k) if dik else rgb(k) * (.86, .86, .86, 1); C[5 if dik else 6, :] = rgb("#fff8ea"); C[..., 3] = .93; p.sheet(R, "stof", C, flip=not dik)
        L = [plek(u0 + (u1 - u0) * s, 0, 1) for s in (0, .5, 1)]
    def lijn(a, b, r=.006): p.cyl(a, b, r, "stof", rgb("#f3efe4"), 4, caps=False)
    for e in (-1, 1):
        hand = np.array([.05, e * .30, .98]); knoop = np.array([.02, e * .42, 2.5]); lijn(hand, knoop, .011)
        for u in (.10, .28, .46, .64, .80, .95):
            for v in (.10, .62): lijn(knoop, plek(u * e, v, 0))
        p.cyl(hand + (0, 0, -.08), hand + (0, 0, .08), .022, "verf", rgb("#e5352d"), 8); lijn(np.array([-.05, e * .24, .05]), hand + (0, 0, .08), .012)
    q = lambda *v: np.array(v, float); f = geo.Field(); f.box(q(-.04, 0, -.05), q(.21, .25, .035), .04, k=.02); f.box(q(-.24, 0, .16), q(.04, .24, .22), .04, k=.04); V, T, N, op = klei(f, .016, 1800, 1.); huid(p, "stof", V, T, N, np.column_stack([np.tile(kleur("#2aa4dc"), (len(V), 1)) * (.7 + .3 * op)[:, None], np.ones(len(V))])); return p


def veren(p, wortel, naar, breed, kl, dik=.008, z=0., kromt=.0, n=6):
    """One big feather: from its root to its tip, `breed` wide in the middle."""
    a, b = np.asarray(wortel, float), np.asarray(naar, float); d = unit(b - a); x = unit(np.cross(np.array([0, 0, 1.]), d)); t = np.linspace(0, 1, n); w = breed * np.sin(np.clip(t * .93 + .12, 0, 1) * PI) ** .5; M = a + (b - a) * t[:, None] + np.array([0, 0, 1.]) * (z + kromt * 4 * t * (1 - t))[:, None]
    R = np.stack([M - x * w[:, None] * .5, M + np.array([0, 0, dik]), M + x * w[:, None] * .5], 1); p.sheet(R, "vacht", kl, two=True)


def ganslijf():
    """A wild goose, a little rounder than real: 1.1 m; a leather cap with goggles on the first of them would be the finish."""
    q = lambda *v: np.array(v, float); f = geo.Field(); f.ell(q(-.05, 0, 0), q(.36, .155, .150), k=.04); f.tube([q(.18, 0, .02), q(.40, 0, .07), q(.60, 0, .10)], [.115, .062, .052], k=.06); f.ell(q(.665, 0, .115), q(.085, .062, .062), k=.03); f.tube([q(-.34, 0, .02), q(-.52, 0, .03)], [.09, .04], k=.05)
    V, T, N, op = klei(f, .013, 4200, 1.); n = Ruis(4); c = meng(kleur("#a08a74"), kleur("#f4efe6"), ramp(-V[:, 2] + .02, 0, .07)); c = meng(c, kleur("#2b2624"), ramp(V[:, 0], .24, .30)); c = meng(c, kleur("#ffffff"), (np.abs(V[:, 0] - .60) < .035) * (V[:, 2] < .12) * 1.); c = c * (.92 + .12 * n(V, .07, 2))[:, None] * (.6 + .4 * op)[:, None]; p = Part(); huid(p, "vacht", V, T, N, np.column_stack([np.clip(c, 0, 1), np.ones(len(V))]))
    f = geo.Field(); f.ell(q(.765, 0, .100), q(.070, .032, .022), k=.01); f.ell(q(.72, 0, .108), q(.045, .040, .034), k=.02); V, T, N, op = klei(f, .008, 500, 1.); huid(p, "verf", V, T, N, np.column_stack([np.tile(kleur("#f0912c"), (len(V), 1)), np.ones(len(V))]))
    for e in (-1, 1): p.ball((.685, e * .050, .142), .017, "oogwit", rgb("#17110d"), 10, 7); p.ball((.694, e * .058, .149), .005, "verf", rgb("#ffffff"), 6, 4); p.pipe(np.array([[-.26, e * .06, -.09], [-.42, e * .06, -.075]]), .014, "verf", rgb("#f0912c"), 6); p.ell = None
    for i in range(7): a = (i - 3) * .17; veren(p, (-.44, .02 * (i - 3), .03), (-.44 - .30 * math.cos(a), .30 * math.sin(a), .03), .085, rgb("#efe8dc" if i % 2 else "#4a3f38"), z=.002 * i)
    return p


def gansvleugel(e):
    p = Part()
    for i in range(12):                                                                   # arm feathers, then the fingers
        s = i / 11; w = np.array([.13 - .02 * i * .5 + .10 * math.sin(s * 2.4), .02 + .062 * i, 0.]); L = .30 + .16 * s; a = .10 + 1.05 * max(0, s - .35) / .65; veren(p, w, w + L * np.array([-math.cos(a), math.sin(a), -.02]), .095, rgb("#5b4b40" if i > 5 else "#7a6655") * (1 + .10 * (i % 2)), z=.0015 * i, kromt=.012)
    q = lambda *v: np.array(v, float); f = geo.Field(); f.tube([q(.02, 0, 0), q(.13, .28, .01), q(.16, .52, .005), q(.05, .72, 0)], [.050, .042, .030, .014], k=.03); f.ell(q(.02, .22, 0), q(.13, .24, .022), k=.03); V, T, N, op = klei(f, .011, 1500, 1.); huid(p, "vacht", V, T, N, np.column_stack([meng(kleur("#a08a74"), kleur("#c9b8a4"), ramp(V[:, 0], .06, .14)), np.ones(len(V))]))
    if e < 0: r = Part(); r.put(p, [(0, 0, 0)], scale=np.array([[1., -1., 1.]])); return r
    return p


# The great bird: white, blue and gold, eighteen metres from tip to tip.
BLAUW = ("#1f6fc4", "#2f8fdc", "#58b4ec", "#8fd4f4")
def vogellijf():
    q = lambda *v: np.array(v, float); f = geo.Field(); f.ell(q(-.3, 0, -1.02), q(2.35, 1.02, .98), k=.3); f.ell(q(.9, 0, -.95), q(1.2, .98, .92), k=.3); f.tube([q(1.5, 0, -.72), q(2.35, 0, -.12), q(2.95, 0, .22)], [.66, .48, .46], k=.3); f.ell(q(3.10, 0, .34), q(.60, .50, .50), k=.12); f.tube([q(-2.2, 0, -.85), q(-3.2, 0, -.62)], [.62, .22], k=.3)
    for e in (-1, 1): f.ell(q(.55, e * .80, -.72), q(.75, .34, .42), k=.2)
    V, T, N, op = klei(f, .055, 22000, 1.); n = Ruis(6); schub = np.sin(V[:, 0] * 11 + 2.2 * n(V, .5)) * np.cos(np.arctan2(V[:, 1], V[:, 2]) * 13); rug = ramp(V[:, 2] + .85 + .10 * n(V, .4, 2), -.1, .35)
    c = meng(kleur("#fff9ee"), kleur(BLAUW[1]), rug); c = meng(c, kleur("#fff9ee"), ramp(V[:, 0], 1.9, 2.5)); c = c * (1 + .07 * schub)[:, None] * (.58 + .42 * op)[:, None]; V = V + N * (.012 * schub)[:, None]; p = Part(); huid(p, "vacht", V, T, N, np.column_stack([np.clip(c, 0, 1), np.ones(len(V))]))
    f = geo.Field(); f.tube([q(3.52, 0, .34), q(3.95, 0, .26), q(4.18, 0, .02)], [.24, .16, .04], k=.05); f.tube([q(4.2, .3, .16), q(3.9, 0, .17), q(4.2, -.3, .16)], [.012, .016, .012], k=.01, cut=True); V, T, N, op = klei(f, .022, 1800, 1.); huid(p, "verf", V, T, N, np.column_stack([meng(kleur("#f7b22c"), kleur("#e07a1c"), ramp(V[:, 0], 3.9, 4.15)), np.ones(len(V))]))
    for e in (-1, 1):
        p.ball((3.36, e * .40, .50), .125, "oogwit", rgb("#ffffff"), 18, 12); p.ball((3.41, e * .455, .505), .088, "oogwit", rgb("#3a2413"), 16, 10); p.ball((3.455, e * .515, .545), .024, "verf", rgb("#ffffff"), 8, 6)
        p.pipe(np.array([[-1.2, e * .42, -1.80], [-2.1, e * .42, -1.62], [-2.7, e * .40, -1.44]]), .085, "verf", rgb("#f0a02c"), 9)
        for k in (-1, 0, 1): p.pipe(np.array([[-2.66, e * .40, -1.44], [-3.05, e * .40 + k * .14, -1.38 - .05 * abs(k)]]), .045, "verf", rgb("#f0a02c"), 7)
    for i in range(7): a = (i - 3) * .30; veren(p, (2.92 - .04 * abs(i - 3), .05 * (i - 3), .74), (2.35 - .10 * abs(i - 3), .20 * (i - 3), 1.42 - .10 * abs(i - 3)), .17, rgb(("#f7c93a", "#f58a25")[i % 2]))      # its crest
    for i in range(11): a = (i - 5) * .125; L = 2.7 - .10 * abs(i - 5); veren(p, (-2.8, .10 * (i - 5), -.66), (-2.8 - L * math.cos(a), L * math.sin(a), -.62 - .02 * abs(i - 5)), .52, rgb(BLAUW[i % 3] if abs(i - 5) < 4 else "#f7c93a"), dik=.03, z=.012 * i, kromt=.05, n=8)
    # A saddle: a red blanket with gold tassels, two cushions behind each other, a grip.
    U, W = np.meshgrid(np.linspace(-1.15, .75, 12), np.linspace(-1.35, 1.35, 21), indexing="ij"); R = np.stack([U, .99 * np.sin(W) * 1.05, -1.02 + 1.02 * np.cos(W) * (1 - .06 * U ** 2)], 2); C = np.zeros((11, 20, 4), np.float32); C[...] = rgb("#c8302a"); C[[0, -1], :] = rgb("#f7c93a"); C[:, [0, 1, -1, -2]] = rgb("#f7c93a"); p.sheet(R, "stof", C, two=True, flip=False)
    for u in np.linspace(-1.05, .65, 8):
        for e in (-1, 1): y, z = e * .99 * math.sin(1.35) * 1.05, -1.02 + 1.02 * math.cos(1.35); p.cyl((u, y, z), (u, y * 1.02, z - .20), .02, "stof", rgb("#f7c93a"), 6, r2=.05)
    for x in (0., -.75): p.lathe([(0, -.16), (.30, -.14), (.36, -.07), (.33, -.01), (0, .01)], "stof", rgb("#f7c93a" if x else "#2aa4dc"), 24, (x, 0, 0), hard=80)
    p.pipe(np.array([[.48, -.26, -.06], [.50, -.24, .22], [.50, .24, .22], [.48, .26, -.06]]), .035, "metaal", rgb("#e8b23a"), 10); return p


def vogelvleugel(e, deel):
    """A wing in two parts: 0 from the shoulder to the elbow (4.4 m), 1 from there to the tip (4.8 m). Each turns at its own origin."""
    p = Part(); q = lambda *v: np.array(v, float)
    if deel == 0:
        for i in range(11): s = i / 10; w = q(.35 + .25 * s, .1 + .43 * i, 0); L = 2.3 + .35 * s; veren(p, w, w + L * q(-1, .05 + .05 * s, -.03), .60, rgb(BLAUW[0]) * (1 + .12 * (i % 2)), dik=.03, z=.010 * (i % 3), kromt=.09, n=7)
        for i in range(12): w = q(.42 + .02 * i, .05 + .39 * i, .06); veren(p, w, w + q(-1.25, .05, .0), .52, rgb(BLAUW[2]), dik=.03, z=.012 * (i % 2), kromt=.05)
        for i in range(17): w = q(.84 - .018 * abs(i - 8), -.05 + .275 * i, .17 - .006 * i); veren(p, w, w + q(-.95, .06, .05), .40, rgb(BLAUW[1] if i % 2 else BLAUW[2]), dik=.03, z=.010 * (i % 2), kromt=.06)
        f = geo.Field(); f.tube([q(.1, -.35, -.05), q(.55, 1.6, .02), q(.66, 4.45, 0)], [.36, .22, .17], k=.15); f.ell(q(.12, 1.9, .03), q(.55, 2.3, .11), k=.15)
    else:
        for i in range(12): s = i / 11; w = q(.10 - .10 * s + .42 * math.sin(s * 2.6), .12 + .30 * i, 0); a = .08 + 1.12 * s; L = 2.6 + .5 * math.sin(s * 2.7); veren(p, w, w + L * q(-math.cos(a), math.sin(a), -.02), .50 - .10 * s, rgb("#f7c93a" if i > 9 else BLAUW[0] if i % 2 else BLAUW[1]), dik=.03, z=.010 * i, kromt=.09, n=7)
        for i in range(10): w = q(.30 + .2 * math.sin(i * .3), .05 + .30 * i, .06); a = .05 + .055 * i; veren(p, w, w + 1.15 * q(-math.cos(a), math.sin(a), 0), .44, rgb(BLAUW[3]), dik=.03, z=.012 * (i % 2), kromt=.05)
        for i in range(14): w = q(.30 + .34 * math.sin(.35 + i * .19), -.12 + .27 * i, .14 - .004 * i); a = .03 * i; veren(p, w, w + .80 * q(-math.cos(a), math.sin(a), .04), .38, rgb(BLAUW[1] if i % 2 else BLAUW[2]), dik=.03, z=.010 * (i % 2), kromt=.05)
        f = geo.Field(); f.tube([q(.30, -.05, 0), q(.52, 1.5, .02), q(.42, 2.9, 0), q(-.1, 3.7, 0)], [.17, .15, .11, .04], k=.1); f.ell(q(.15, 1.4, .02), q(.42, 1.6, .08), k=.12)
    V, T, N, op = klei(f, .05, 3600, 1.); n = Ruis(7); huid(p, "vacht", V, T, N, np.column_stack([meng(kleur(BLAUW[2]), kleur("#fff9ee"), ramp(-V[:, 2] + .04 * n(V, .3, 2), -.02, .08)), np.ones(len(V))]))
    if e < 0: r = Part(); r.put(p, [(0, 0, 0)], scale=np.array([[1., -1., 1.]])); return r
    return p


def kanonvoet():
    """The carriage: two big wheels with stars, a red cheek on each side, a step to climb in."""
    p = Part()
    for e in (-1, 1):
        w = Part(); w.lathe([(.70, -.09), (.88, -.09), (.92, -.06), (.92, .06), (.88, .09), (.70, .09), (.68, .05), (.68, -.05), (.70, -.09)], "verf", rgb("#f7c93a"), 40); w.lathe([(0, -.13), (.17, -.13), (.20, -.08), (.20, .08), (.17, .13), (0, .13)], "verf", rgb("#f7c93a"), 20)
        for i in range(10): a = i * PI / 5; w.cyl((.15 * math.cos(a), .15 * math.sin(a), 0), (.72 * math.cos(a), .72 * math.sin(a), 0), .045, "verf", rgb("#e5352d"), 10)
        w.ball((0, 0, .13), .08, "metaal", rgb("#d8dadb"), 14, 8); p.put(w, [(0, e * .92, .92)], R=rotx(-e * PI / 2))
        wang = np.array([(-1.9, .10), (-1.55, .06), (-.2, .62), (.52, .66), (.62, .92), (.34, 1.42), (.0, 1.50), (-.32, 1.36), (-.55, .98), (-1.75, .42), (-1.98, .34)]); q = Part(); q.plate(wang, (), .07, .14, "verf", rgb("#2a62c9"), under=True); p.put(q, [(0, e * .64, 0)], R=np.array([[1., 0, 0], [0, 0, -1.], [0, 1., 0]]))
        for x, z in ((-1.62, .24), (-1.0, .52), (-.4, .82), (.3, .86)): p.ball((x, e * .72, z), .05, "metaal", rgb("#e8b23a"), 10, 6)
    p.cyl((0, -1.0, .92), (0, 1.0, .92), .09, "metaal", rgb("#6a7074"), 14); p.cyl((0, -.62, 1.2), (0, .62, 1.2), .15, "metaal", rgb("#e8b23a"), 18); p.box(-1.75, -1.45, -.62, .62, .10, .30, "verf", rgb("#2a62c9"), .03)
    for i in range(3): p.box(-1.25 - .36 * i, -.93 - .36 * i, -.40, .40, .62 - .24 * i, .70 - .24 * i, "hout", rgb("#c59a63"), .015)
    return p


def kanonloop():
    """The barrel: x where it shoots, turns at its origin; wide enough for two, stripes, stars, a soft rim and a fuse behind."""
    p = Part(); R = np.array([[0, 0, 1.], [0, 1., 0], [-1., 0, 0]]); q = Part(); prof = [(0, -1.35), (.22, -1.33), (.46, -1.20), (.60, -.95), (.64, -.6)]; q.lathe(prof, "verf", rgb("#e5352d"), 36, hard=80)
    z = np.linspace(-.6, 1.75, 8); r = lambda t: .64 + .10 * ((t + .6) / 2.35) ** 1.5
    for i in range(7): q.lathe([(r(z[i]), z[i]), (r(z[i + 1]), z[i + 1])], "verf", rgb("#fff8ea" if i % 2 == 0 else "#e5352d"), 36)
    for t in (-.6, .55): q.lathe([(r(t) - .01, t - .06), (r(t) + .045, t - .05), (r(t) + .045, t + .05), (r(t) - .01, t + .06)], "metaal", rgb("#e8b23a"), 36)
    q.lathe([(.60, .35), (.62, 1.7), (.70, 1.82), (.82, 1.86), (.90, 1.80), (.86, 1.70), (r(1.75), 1.66)][::-1], "stof", rgb("#f7c93a"), 36, hard=80); q.lathe([(0, .3), (.60, .35)][::-1], "stof", rgb("#2a62c9"), 36)
    q.ball((0, 0, -1.42), .16, "metaal", rgb("#e8b23a"), 18, 10); p.put(q, [(0, 0, 0)], R=R.T if False else np.array([[0, 0, 1.], [0, 1., 0], [-1., 0, 0]]))
    p.pipe(np.array([[-1.0, 0, .52], [-1.10, 0, .70], [-1.25, .03, .78], [-1.42, -.02, .74]]), .028, "stof", rgb(TOUW), 8)
    for e in (-1, 1):
        for x, s in ((-.25, .20), (.95, .15)):
            a = np.arange(10) * PI / 5 + PI / 2; rr = np.where(np.arange(10) % 2 == 0, s, s * .42); y = r(x) + .012; P = np.concatenate([[[x, e * (y + .025), 0]], np.stack([x + np.cos(a) * rr, np.full(10, e * y) - e * .5 * (np.sin(a) * rr) ** 2 / y, np.sin(a) * rr], 1)]); T = np.array([[0, 1 + i, 1 + (i + 1) % 10] for i in range(10)]); n = np.cross(P[T[0, 1]] - P[0], P[T[0, 2]] - P[0]); p.add("verf", P, T if n[1] * e > 0 else T[:, ::-1], None, None, rgb("#f7c93a"))
    return p


def maak():
    return dict(VleugelR=lambda: vleugel(1), VleugelL=lambda: vleugel(-1), Tuig=tuig, Scherm=scherm, GansLijf=ganslijf, GansR=lambda: gansvleugel(1), GansL=lambda: gansvleugel(-1), VogelLijf=vogellijf, VogelR=lambda: vogelvleugel(1, 0), VogelL=lambda: vogelvleugel(-1, 0), VogelR2=lambda: vogelvleugel(1, 1), VogelL2=lambda: vogelvleugel(-1, 1), KanonVoet=kanonvoet, KanonLoop=kanonloop)
