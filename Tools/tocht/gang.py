"""The two tunnels and the cave behind the gate, as skins of rock (IslandTochtHol.h: Gang, Klim), with frames of timber, lamps of crystal and drawings
in light on the walls. In the game's axes round the middle of the crater. The rock only goes outwards from what one can touch."""
from basis import *
from hal import rotskleur, aders, ROTS, ROTS2
CO, SI = math.cos(MAAT["poort"]), math.sin(MAAT["poort"])


def voor(r, w):
    return np.stack([CO * r + SI * w, SI * r - CO * w], -1)


# The floor of the climb, thirty centimetres under the rails (the same list as Klimvloer in IslandShape.cpp): r, w, z, half, high.
KLIM = [(470,11.2,5,3.4,5.6), (463,11.6,5.27,3.3,5.5), (456,12,5.6,3.2,5.4), (448,12.44,6.3,3.2,5.4), (434,13.22,8.05,3.2,5.4), (420,14,9.63,3.2,5.4), (406,14.73,11.52,3.2,5.4), (392,15.47,13.96,3.2,5.4), (378,16.2,16.67,3.2,5.4), (364,16.94,19.33,3.2,5.4), (350,17.68,21.65,3.2,5.4), (336,18.41,23.49,3.2,5.4), (322,19.16,25.6,3.2,5.4), (308,19.91,28.18,3.2,5.4), (294,20.65,30.98,3.2,5.4), (280,21.4,33.77,3.2,5.4), (266,22.15,36.29,3.2,5.4), (252,22.89,38.31,3.2,5.4), (238,23.64,40,3.2,5.4), (224,24.39,42.06,3.2,5.4), (210,25.13,44.41,3.2,5.4), (196,25.88,46.84,3.2,5.4), (182,26.63,49.13,3.2,5.4), (168,27.37,51.07,3.2,5.4), (154,28.12,52.46,3.22,5.45), (140,28.88,53.91,3.28,5.56), (126,29.64,55.5,3.34,5.67), (112,30.39,56.75,3.39,5.78), (98,31.16,57.27,3.78,6.31), (84,31.94,57.75,4.22,6.89), (72,32.6,58,4.6,7.4)]


def lijn(naam):
    """The same smooth line as IslandShape.cpp makes of it, a ring every .7 m: x, y, z, half, high."""
    t = np.asarray(KLIM if naam == "klim" else MAAT[naam], float); q = voor(t[:, 0], t[:, 1]); c = np.column_stack([q, t[:, 2:]]); n = len(c); uit = []
    for i in range(n - 1):
        for k in range(8):
            e, u, v, w = c[max(0, i - 1)], c[i], c[i + 1], c[min(n - 1, i + 2)]; s = k / 8.
            f = .5 * (2 * u + (v - e) * s + (2 * e - 5 * u + 4 * v - w) * s * s + (3 * u - e - 3 * v + w) * s ** 3)
            g = np.full(3, float(sm(s))); g[0] = s if naam == "klim" else g[0]          # the climb does not go in waves: as the rails do
            uit.append([f[0], f[1], *(u[2:] + (v[2:] - u[2:]) * g)])
    uit.append(c[-1]); L = np.array(uit)
    run = np.concatenate([[0], np.cumsum(np.hypot(*np.diff(L[:, :2], axis=0).T))]); s = np.arange(0, run[-1], .7)
    return s, np.column_stack([np.interp(s, run, L[:, k]) for k in range(5)]), L


LIJNEN = {k: lijn(k) for k in ("gang", "klim")}


def ruimte(P, naam):
    """Metres to the wall of a tunnel in the plane (above zero inside), its floor and its vault there."""
    L = LIJNEN[naam][2]; best = np.full(len(P), -99.); vl, top = np.zeros(len(P)), np.zeros(len(P))
    for a, b in zip(L[:-1], L[1:]):
        d = b[:2] - a[:2]; t = np.clip(((P[:, :2] - a[:2]) @ d) / max(1e-9, d @ d), 0, 1); q = np.hypot(*(P[:, :2] - a[:2] - t[:, None] * d).T); half = a[3] + (b[3] - a[3]) * t
        m = half - q > best; best = np.where(m, half - q, best); z = a[2] + (b[2] - a[2]) * t; h = a[4] + (b[4] - a[4]) * t
        vl = np.where(m, z, vl); top = np.where(m, z + h * (.5 + .5 * np.sqrt(np.clip(1 - np.minimum(1, q / half) ** 2, 0, 1))), top)
    return best, vl, top


def assen(L):
    d = np.gradient(L[:, :2], axis=0); d /= np.hypot(*d.T)[:, None]; return d, np.column_stack([-d[:, 1], d[:, 0]])          # ahead, and to the right in the game


def schil(naam, s0, s1, seed):
    s, L, _ = LIJNEN[naam]; k = (s >= s0 - .01) & (s <= s1 + .71); s, L = s[k], L[k]; d, zij = assen(L)
    # A cave is made of circles: where it widens quickly the wall lies further out than half its width there.
    alles, A = LIJNEN[naam][0], LIJNEN[naam][1]
    half = np.array([np.sqrt(np.max(np.where(np.abs(alles - q) < A[:, 3], A[:, 3] ** 2 - (alles - q) ** 2, 0))) for q in s]); half = np.maximum(half, L[:, 3])
    n = int(max(30, 2 * (half.max() + L[:, 4].max()) / .62)); t = np.linspace(0, 1, n)
    # From the floor on the left up, over and down: walls to half the height, an arch over them.
    wa = .28; x = np.where(t < wa, -1., np.where(t > 1 - wa, 1., -np.cos(np.clip((t - wa) / (1 - 2 * wa), 0, 1) * PI)))
    y = np.where(t < wa, .5 * t / wa, np.where(t > 1 - wa, .5 * (1 - t) / wa, .5 + .5 * np.sin(np.clip((t - wa) / (1 - 2 * wa), 0, 1) * PI)))
    nx = np.where(t < wa, -1., np.where(t > 1 - wa, 1., x)); nz = np.where((t < wa) | (t > 1 - wa), 0., np.sin(np.clip((t - wa) / (1 - 2 * wa), 0, 1) * PI))
    P = L[:, None, :2] + zij[:, None] * (half[:, None] * x[None])[..., None]; Z = L[:, 2, None] + L[:, 4, None] * y[None] - .5 * (y[None] < .02)
    V = np.concatenate([P, Z[..., None]], 2).reshape(-1, 3); N = np.concatenate([zij[:, None] * nx[None, :, None], np.broadcast_to(nz[None, :, None], P.shape[:2] + (1,))], 2).reshape(-1, 3); N = unit(N)
    r = Ruis(seed); hoog = np.repeat(np.clip(half / 5., .8, 2.2), n)
    a, b, wie = cellen(V / 1.7, seed); uit = (.42 + .40 * r(V, 3.4, 3) + .16 * r(V, .8, 2) + .22 * ((wie % 7) / 7. - .4) - .22 * (1 - ramp(b - a, 0, .14))) * hoog
    uit = np.clip(uit, .06, 2.6); V2 = V + N * uit[:, None]
    m_ = len(s); i, j = np.meshgrid(np.arange(m_ - 1), np.arange(n - 1), indexing="ij"); i, j = i.ravel(), j.ravel()
    q = np.stack([i * n + j, i * n + j + 1, (i + 1) * n + j + 1, (i + 1) * n + j], 1); T = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])
    fn = np.cross(V2[T[:, 1]] - V2[T[:, 0]], V2[T[:, 2]] - V2[T[:, 0]])
    if (fn * -N[T[:, 0]]).sum() < 0: T = T[:, ::-1]
    # What would stand in the other tunnel or in the hall is left out.
    andere = "klim" if naam == "gang" else "gang"; ru, vl, top = ruimte(V, andere)
    dicht = (ru > .05) & (V[:, 2] > vl - .6) & (V[:, 2] < top + .1); rr = np.hypot(V[:, 0], V[:, 1]); dicht |= rr < tabel("wand", np.degrees(np.arctan2(V[:, 1], V[:, 0]))) + .2
    T = T[~dicht[T].any(1)]; N2 = geo.vertex_normals(V2, T)
    warm = aders(V, 3.6, .30, seed + 1) * np.clip(1.5 * r(V + 70., 12., 2) - .1, 0, 1) * ramp(rr, 430., 130.)
    p = Part(); huid(p, "rots", V2, T, N2, rotskleur(V2, N2, np.clip(1.25 - (.42 * hoog - uit) * .8, .2, 1), seed + 2, warm))
    # The floor.
    B = np.linspace(-1, 1, max(12, int(2 * half.max() / .55))); W = L[:, None, :2] + zij[:, None] * ((half[:, None] + .8 * hoog.reshape(m_, n)[:, :1]) * B[None])[..., None]
    Vv = np.concatenate([W, np.broadcast_to(L[:, 2, None, None], W.shape[:2] + (1,))], 2).reshape(-1, 3); k_ = len(B)
    a, b, wie = cellen(Vv * (1, 1, .0) / 1.1, seed + 5); na = 1 - ramp(b - a, 0, .12); Vv[:, 2] += -.04 + .035 * r(Vv, 1.4, 2) + .03 * (wie % 5) / 5. - .04 * na
    i, j = np.meshgrid(np.arange(m_ - 1), np.arange(k_ - 1), indexing="ij"); i, j = i.ravel(), j.ravel(); q = np.stack([i * k_ + j, i * k_ + j + 1, (i + 1) * k_ + j + 1, (i + 1) * k_ + j], 1); T = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])
    ru, vl, top = ruimte(Vv, andere); rr = np.hypot(Vv[:, 0], Vv[:, 1]); dicht = (rr < tabel("wand", np.degrees(np.arctan2(Vv[:, 1], Vv[:, 0]))) - 1.) | ((ru > .4) & (Vv[:, 2] > vl + .10) if naam == "klim" else np.zeros(len(Vv), bool)); T = T[~dicht[T].any(1)]
    Nv = geo.vertex_normals(Vv, T)
    if Nv[:, 2].sum() < 0: T, Nv = T[:, ::-1], -Nv
    C = rotskleur(Vv, Nv, 1 - .7 * na, seed + 7, np.zeros(len(Vv))); C[:, :3] = meng(C[:, :3], kleur("#8a7460") * (1 + .15 * r(Vv, 1.1, 2))[:, None], .5 * np.ones(len(Vv))); huid(p, "grond", Vv, T, Nv, C)
    # Frames of timber, with a lamp of crystal on every other one.
    g = np.random.default_rng(seed + 11); hout = ("#8a5a34", "#7a4e2c", "#9a6a40"); lampkl = ("#ffb648", "#35d6e8", "#ff8a3c", "#a46bff")
    for q in np.arange(math.ceil(s0 / 8.) * 8., s1 - .5, 8.):
        i = int(np.argmin(np.abs(s - q))); h_, H = half[i], L[i, 4]
        if h_ > 5.6 or H > 9.: continue
        ru, vl, top = ruimte(np.array([[*L[i, :2], L[i, 2]]]), andere)
        if ru[0] > -4. or np.hypot(*L[i, :2]) < 86.: continue
        R = np.column_stack([zij[i], d[i]]); R = np.array([[R[0, 0], R[0, 1], 0], [R[1, 0], R[1, 1], 0], [0, 0, 1.]]); fr = Part(); k1 = lambda: np.array([*np.clip(kleur(hout[g.integers(0, 3)]) * g.uniform(.85, 1.12), 0, 1), 1.], np.float32)
        z1 = H * .5 + .5 * H * math.sqrt(max(0., 1 - ((h_ - .5) / h_) ** 2)) - .02
        for e in (-1, 1): fr.box(e * (h_ - .20) - .19, e * (h_ - .20) + .19, -.19, .19, -.2, z1, "hout", k1(), .03); fr.box(e * (h_ - .62) - .55, e * (h_ - .62) + .55, -.12, .12, z1 - .62, z1 - .40, "hout", k1(), .03, R=roty(e * .75))
        fr.box(-h_ - .05, h_ + .05, -.21, .21, z1 - .05, z1 + .36, "hout", k1(), .04)
        for e in (-1, 1): fr.cyl((e * (h_ - .2), -.22, z1 + .15), (e * (h_ - .2), .22, z1 + .15), .06, "metaal", rgb("#3a3f42"), 8)
        if int(round(q / 8.)) % 2 == 0:
            e = 1 if int(round(q / 16.)) % 2 else -1; kl = lampkl[int(round(q / 16.)) % 4]
            tros(fr, (e * (h_ - .46), 0, z1 * .58), (-e * .7, 0, .7), .75, 5, kl, int(g.integers(1 << 30)), .5, "kristal", .85, .20); fr.box(e * (h_ - .42) - .12, e * (h_ - .42) + .12, -.2, .2, z1 * .58 - .22, z1 * .58 - .05, "metaal", rgb("#3a3f42"), .02)
        p.put(fr, [(*L[i, :2], L[i, 2])], R=R)
    return p


# ---- Drawings in light: children made them long ago, and she let them. Lines in metres, x along the wall, y up.
def boog(x, y, r, a0, a1, n=14, ry=None):
    a = np.radians(np.linspace(a0, a1, n)); return np.column_stack([x + np.cos(a) * r, y + np.sin(a) * (ry or r)])


def tekening(k):
    kind = lambda x, h=1., arm=1: [boog(x, 1.05 * h, .15 * h, 0, 360), np.array([[x, .9 * h], [x, .45 * h]]), np.array([[x - .18 * h, 0], [x, .45 * h], [x + .18 * h, 0]]), np.array([[x - .26 * h, (.95 if arm else .55) * h], [x, .75 * h], [x + .26 * h, .95 * h]])]
    zon_ = lambda x, y: [boog(x, y, .22, 0, 360)] + [np.array([[x + math.cos(a) * .30, y + math.sin(a) * .30], [x + math.cos(a) * .46, y + math.sin(a) * .46]]) for a in np.linspace(0, 2 * PI, 9)[:-1]]
    berg_ = lambda x: [np.array([[x - .9, 0], [x - .25, 1.15], [x + .25, 1.15], [x + .9, 0]]), boog(x - .12, 1.5, .16, 0, 300), boog(x + .16, 1.85, .22, -40, 260)]
    dr = lambda x: [np.array([[x - 1.4, .10], [x - .9, .28], [x - .4, .62], [x + .2, .72], [x + .7, .5], [x + .95, .62], [x + 1.25, .60], [x + 1.45, .42], [x + 1.2, .30], [x + .8, .22], [x - .5, .08], [x - 1.4, .10]]), np.array([[x - .3, .66], [x - .15, 1.25], [x + .15, .95], [x + .45, 1.2], [x + .35, .66]]), boog(x + 1.12, .50, .035, 0, 360, 7), boog(x + 1.75, .62, .12, 0, 300), boog(x + 2.05, .85, .18, 0, 300)]
    vis_ = lambda x, y: [boog(x, y, .30, 20, 340, 14, .16), np.array([[x + .28, y + .06], [x + .50, y + .18], [x + .50, y - .18], [x + .28, y - .06]]), boog(x - .16, y + .04, .025, 0, 360, 7)]
    trein_ = lambda x: [np.array([[x + i * .75 - .3, .22], [x + i * .75 - .36, .62], [x + i * .75 + .36, .62], [x + i * .75 + .3, .22], [x + i * .75 - .3, .22]]) for i in range(3)] + [boog(x + i * .75 + e, .12, .10, 0, 360, 9) for i in range(3) for e in (-.18, .18)] + [np.array([[x - .6, 0], [x + 2.1, 0]])]
    hand = lambda x, y: [np.array([[x - .12, y - .15], [x - .14, y + .08], [x - .17, y + .26], [x - .09, y + .10], [x - .05, y + .32], [x - .01, y + .10], [x + .05, y + .31], [x + .07, y + .08], [x + .15, y + .22], [x + .13, y + .0], [x + .23, y + .06], [x + .12, y - .15], [x - .12, y - .15]])]
    return [berg_(0) + kind(1.4) + kind(1.95, .8) + zon_(-1.5, 1.5), dr(0) + kind(-2.1, .8), trein_(-.7) + kind(-1.9) + zon_(1.9, 1.4), dr(-.3) + kind(2.7, 1.0) + kind(3.2, .8), hand(-1.2, .9) + hand(-.5, 1.2) + hand(.3, .85) + hand(1.0, 1.25), vis_(-.9, .8) + vis_(.4, 1.3) + vis_(1.1, .55), kind(-1.0) + kind(-.35, .8) + kind(.4, .9) + kind(1.1, 1.05) + zon_(2.0, 1.4)][k % 7]


def tekeningen():
    p = Part(); s, L, _ = LIJNEN["klim"]; d, zij = assen(L); kl = ("#7ff0ff", "#ffd36a", "#ff9ad8", "#9dff9a")
    for k, q in enumerate(list(np.arange(22., 62., 8.)) + list(np.arange(68., 384., 16.))):
        i = int(np.argmin(np.abs(s - q))); e = 1 if k % 2 else -1; w = e * (L[i, 3] - .07); o = np.array([*(L[i, :2] + zij[i] * w), L[i, 2] + .95]); maat = 1.05
        for n_, l in enumerate(tekening(k)):
            helling = (L[min(i + 3, len(L) - 1), 2] - L[max(0, i - 3), 2]) / 4.2
            x = l[:, 0] * maat; Q = np.column_stack([o[0] + d[i, 0] * x, o[1] + d[i, 1] * x, o[2] + l[:, 1] * maat + x * helling])
            if len(Q) < 2: continue
            c = rgb(kl[(k + n_ // 4) % 4]); c = np.array([*c[:3], .12], np.float32); p.pipe(Q, .026, "kristal", c, 5)
    return p


def maak():
    uit = {}
    for naam, n in (("gang", 5), ("klim", 5)):
        einde = LIJNEN[naam][0][-1]; k = [0., 62.] + [62. + (einde - 62.) * i / (n - 1) for i in range(1, n)] if naam == "gang" else [einde * i / n for i in range(n + 1)]
        for i in range(n): uit["%s%d" % (naam.capitalize(), i)] = lambda naam=naam, a=k[i], b=k[i + 1], i=i: schil(naam, a, b, 200 + 20 * i + (0 if naam == "gang" else 9))
    uit["Tekening"] = tekeningen
    return uit
