"""The gate: a head of stone in the rock above the beach. One walks in between its teeth. X outwards (towards the beach), Y to the left of whoever
walks in, Z up, from the threshold (IslandTochtHol.h: PoortR). Teeth above and below are parts of their own: the game pulls them apart."""
from basis import *
import draak
S = 10.
HALF, HOOG = 4.8, 9.5
STEEN, LICHT, DIEP = "#57504f", "#8b7f78", "#2b2628"


def m(*v):
    return np.array(v, float) / S


def poort():
    f = geo.Field()
    ell = lambda c, r, k=1.5, R=None, **kw: f.ell(m(*c), m(*r), R=R, k=k / S, **kw)
    # Forehead and cheeks, half in the mountain; the upper jaw stands out over the way in.
    ell((-6., 0, 11.), (11.5, 11.5, 11.0))
    ell((3.8, 0, 13.0), (9.2, 7.4, 3.7), 2.5)
    ell((9.4, 0, 13.3), (3.7, 5.6, 2.9), 1.6)
    for s in (-1, 1):
        ell((1.0, s * 7.7, 6.0), (7.5, 3.4, 6.4), 2.5)
        ell((5.5, s * 7.3, 1.6), (6.5, 2.6, 2.4), 1.6)                                          # the corners of the lower jaw run out as walls beside the way
        ell((11.0, s * 6.5, .8), (4.0, 1.9, 1.5), 1.2)
        ell((11.4, s * 2.7, 15.9), (1.7, 1.4, 1.15), .9)                                         # nostrils
        f.tube([m(14.0, s * 3.1, 16.0), m(12.2, s * 2.8, 15.9), m(10.2, s * 2.5, 15.2)], [.075, .065, .03], k=.03, cut=True)
        ell((2.2, s * 5.3, 18.6), (3.1, 2.8, 2.5), 1.0)                                          # over the eyes a heavy brow
        ell((3.6, s * 5.6, 20.4), (3.6, 2.9, 1.0), .7, R=np.array(roty(.30) @ rotx(s * -.30)))
        ell((5.1, s * 5.7, 18.1), (2.2, 1.95, 1.75), .25, cut=True)
        f.tube([m(-1.5, s * 5.0, 21.), m(-4.5, s * 8.0, 26.), m(-9.5, s * 10.6, 28.6), m(-15., s * 11.4, 27.4)], [.20, .165, .11, .03], k=.08)
        for i, (x, y, z, l) in enumerate(((0., 10.0, 15.5, 4.6), (-1.2, 11.0, 11.6, 4.2), (-1.6, 11.2, 7.6, 3.6))):
            f.cap(m(x, s * y, z), m(x - l * .55, s * (y + l * .85), z + l * .45), .125, .018, k=.06)
        f.tube([m(12.4, s * 4.4, 12.1), m(8., s * 6.2, 11.3), m(3., s * 7.6, 10.6), m(-.5, s * 8.7, 11.6)], [.03, .045, .045, .02], k=.04)          # the lip curls up: it smiles
    ell((6.5, 0, 16.2), (6.5, 1.5, 1.0), 1.4)
    for i in range(4): f.cap(m(-2.5 - i * 2.4, 0, 21.4 - i * .1), m(-3.8 - i * 2.5, 0, 24.4 - i * .5), .10, .012, k=.05)
    # The way in: as wide and high as the tunnel, right through.
    def gang(P):
        y, z = np.abs(P[:, 1]) * S, P[:, 2] * S
        q = np.where(z > HOOG * .5, np.sqrt((y / HALF) ** 2 + ((z - HOOG * .5) / (HOOG * .5)) ** 2), y / HALF)
        return ((q - 1.045) * 4.6 / S).astype(np.float32)
    f.add(gang, m(-20, -6, -5), m(17, 6, 11.5), k=.05, cut=True)
    V, T, N, op = klei(f, .20, 230000, S)
    V, T, N, op = weg(V, T, N, op, V[:, 2] > -3.5)
    r = Ruis(91)
    laag = V[:, 2] * .52 + .8 * r(V, 9., 2); trap = laag - np.floor(laag)
    a, b, wie = cellen(V / 2.3, 23); naad = 1 - ramp(b - a, 0, .10)
    glad_ = np.zeros(len(V))
    for s in (-1, 1): glad_ = np.maximum(glad_, ramp(3.4 - np.linalg.norm(V - np.array([4.6, s * 5.6, 18.4]), axis=1), 0, 1.))
    d = (.20 * np.where(trap < .8, trap, 4 * (1 - trap)) + .16 * r(V, 1.6, 3) + .05 * r(V, .5) - .15 * naad) * (1 - .85 * glad_)
    y, z = np.abs(V[:, 1]), V[:, 2]
    binnen = (y < HALF * 1.2) & (z < HOOG * 1.12)
    d = np.where(binnen, np.minimum(d, .05), d)
    V2 = V + N * d[:, None]; N2 = geo.vertex_normals(V2, T)
    c = meng(kleur(STEEN), kleur(LICHT), np.clip(.45 + .55 * r(V, 4., 3) + .3 * (trap - .4), 0, 1))
    c = c * (1 + .14 * r(V, .7, 2))[:, None]
    c = meng(c, kleur(DIEP), np.clip((1 - op) * .6 + naad * .4, 0, .85))
    mos = ramp(N2[:, 2] + .35 * r(V, 2.5, 3), .55, .9) * .85
    c = meng(c, meng(kleur("#5f8a34"), kleur("#a9b648"), np.clip(.5 + r(V, .8, 2), 0, 1)), mos)
    warm = ramp(-V[:, 0], 0., 9.) * binnen * naad * .9
    c = meng(c, kleur("#ff7a26"), warm)
    p = Part(); huid(p, "rots", V2, T, N2, np.column_stack([np.clip(c, 0, 1), 1 - warm * .9]))
    # Her eyes, open: they can be seen from the sea.
    for s in (-1, 1): p.put(draak.oog(), [(4.35, s * 5.55, 18.25)], scale=1.74 / draak.OOGR, R=rotz(s * .30) @ roty(.10))
    # The tongue: a way of flat stones, a little red, out to the sand.
    g = np.random.default_rng(3)
    for i in range(26):
        x = -3. + i * .92; w = 2.5 + .35 * math.sin(i * .5) - max(0, i - 21) * .42; yk = .9 * math.sin(x * .16)
        y0 = -w
        while y0 < w - .05:
            y1 = min(w, y0 + g.uniform(.8, 1.5)); y1 = w if w - y1 < .5 else y1
            p.boxes([[x + .03, x + .89, yk + y0 + .03, yk + y1 - .03, -.35, .05 + g.uniform(-.015, .02)]], "rots", np.array([*np.clip(kleur("#a9584c") * g.uniform(.8, 1.12), 0, 1), 1.], np.float32), .05); y0 = y1
    # Fires on both sides of it.
    for s in (-1, 1):
        for x in (13.8, 20.4):
            yk = .9 * math.sin(x * .16); at = (x, yk + s * 4.3, 0)
            p.lathe([(.62, -.4), (.58, .15), (.30, .35), (.26, 1.25), (.42, 1.45), (.78, 1.72), (.80, 1.95), (.66, 1.95), (.55, 1.78), (0, 1.74)], "rots", np.array([*kleur("#6b605c"), 1.], np.float32), 12, at)
            tros(p, (at[0], at[1], 1.72), (0, 0, 1), 1.5, 7, ["#ffb03c", "#ff7a2a"], int(g.integers(1 << 30)), .42, "kristal", .9, .20)
    return p


def weg(V, T, N, op, houd):
    T = T[houd[T].all(1)]; u = np.unique(T); b = np.full(len(V), -1); b[u] = np.arange(len(u)); return V[u], b[T], N[u], op[u]


def tand(p, x, y, z, l, r, om, g):
    """One tooth: a bent cone, 14 sides; om: -1 it hangs."""
    t = np.linspace(0, 1, 9); Q = np.column_stack([x + .10 * l * t ** 2, y + 0 * t, z + om * l * t])
    a = np.arange(14) / 14 * 2 * PI; k = np.array([*np.clip(kleur("#e9dfc4") * g.uniform(.88, 1.04), 0, 1), 1.], np.float32)
    p.sweep(Q, np.stack([np.cos(a) * .82, np.sin(a)], 1), "gladsteen", k, True, False, True, hard=80, scale=r * (1 - t ** 1.7) + .03)


def boventanden():
    p = Part(); g = np.random.default_rng(1)
    for i, y in enumerate(np.linspace(-4.2, 4.2, 7)): tand(p, 10.6 - abs(y) * .55, y, 11.0, (6.6, 5.2, 4.2, 4.6, 4.2, 5.2, 6.6)[i], (.74, .62, .60, .62, .60, .62, .74)[i], -1, g)
    return p


def ondertanden():
    p = Part(); g = np.random.default_rng(2)
    for i, y in enumerate(np.linspace(-3.6, 3.6, 6)): tand(p, 9.6 - abs(y) * .4, y, -.4, (5.6, 4.4, 3.9, 3.9, 4.4, 5.6)[i], (.68, .60, .58, .58, .60, .68)[i], 1, g)
    return p


def maak():
    return dict(Poort=poort, PoortBoven=boventanden, PoortOnder=ondertanden)
