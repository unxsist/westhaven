"""The ground of the places (grond.py) and the lines over it: the gutter of the sledge run with its banks of snow and trestles, the rails of the mine train.
Everything that lies along a line is cut into pieces of about ninety metres, each a model of its own with its middle as origin (Art/Dorp/ruw/stukken.json)."""
from basis import *
import re
RUW = UIT / "ruw"
INL = DORP / "Source/Eiland/IslandDorpLijn.inl"


def grondvlak(naam):
    f = RUW / (naam + ".npz")
    if not f.exists():
        return {}
    d = np.load(f)
    P, T, C = d["P"].astype(float), d["T"].astype(np.int64), d["C"].astype(float)
    Q = P                                                  # the axes of a model are those of the game: these models are put down unturned
    fn = np.cross(Q[T[:, 1]] - Q[T[:, 0]], Q[T[:, 2]] - Q[T[:, 0]])
    T[fn[:, 2] < 0] = T[fn[:, 2] < 0][:, [0, 2, 1]]
    fn = np.cross(Q[T[:, 1]] - Q[T[:, 0]], Q[T[:, 2]] - Q[T[:, 0]])
    N = np.zeros_like(Q)
    # points that lie on each other (the edge of the floor and the first line of the bank) share their normal
    _, zelf = np.unique(np.round(Q, 3), axis=0, return_inverse=True)
    zelf = zelf.ravel()
    M = np.zeros((zelf.max() + 1, 3))
    for k in range(3):
        np.add.at(M, zelf[T[:, k]], fn)
    N = M[zelf]
    N /= np.linalg.norm(N, axis=1)[:, None] + 1e-12
    p = Part()
    U = Q[:, :2] / 1.0
    p.add("padwinter" if naam == "top" else "pad" + naam, Q, T, N[T], U[T], C[T])
    return {"Grond" + naam.capitalize(): p}


def grondwinter():
    return grondvlak("winter")


def grondgoud():
    return grondvlak("goud")


def grondboer():
    return grondvlak("boer")


def grondrace():
    return grondvlak("race")


def grondkart():
    return grondvlak("kart")


def grondzon():
    return grondvlak("zon")


# ------------------------------------------------------------------ along a line
def lijn(naam):
    t = INL.read_text()
    b = [float(v) for v in re.search(naam + r"Begin\{([-\d.]+),([-\d.]+)\}", t).groups()]
    s = float(re.search(naam + r"Stap=([\d.]+)", t).group(1))
    r = re.search(naam + r"Punten\[\]\[4\]=\{(.*?)\};", t, re.S).group(1)
    v = np.array([[float(x.rstrip("f")) for x in q.split(",")] for q in re.findall(r"\{([^{}]*)\}", r)])
    return b, s, v


def aarde(kaart):
    b = open(DORP / "tmp" / (kaart + ".bin"), "rb").read()
    nx, ny = np.frombuffer(b, np.int32, 2)
    x0, y0, s = np.frombuffer(b, np.float64, 3, 8)
    z = np.frombuffer(b, np.float32, nx * ny, 32).reshape(ny, nx).astype(float)

    def H(x, y):
        u, v = np.clip((np.asarray(x) - x0) / s, 0, nx - 1.001), np.clip((np.asarray(y) - y0) / s, 0, ny - 1.001)
        i, j = u.astype(int), v.astype(int)
        a, c = u - i, v - j
        return (z[j, i] * (1 - a) + z[j, i + 1] * a) * (1 - c) + (z[j + 1, i] * (1 - a) + z[j + 1, i + 1] * a) * c
    return H


class Spoor:
    """Places along a line, in the axes of the world."""

    def __init__(s, naam, kaart):
        (bx, by), s.stap, v = lijn(naam)
        s.H, s.rond = aarde(kaart), naam == "Mijn"
        s.p = np.column_stack([v[:, 0] + bx, v[:, 1] + by, v[:, 2]])
        s.scheef = v[:, 3]
        s.n = len(v)
        s.lang = s.stap * (s.n - 1)

    def op(s, a):
        """At `a` metres: place, ahead, right, up (world axes)."""
        a = np.asarray(a, float)
        a = a % s.lang if s.rond else np.clip(a, 0, s.lang)
        def P(a):
            a = a % s.lang if s.rond else np.clip(a, 0, s.lang)
            u = a / s.stap
            i = np.minimum(u.astype(int), s.n - 2)
            t = (u - i)[..., None]
            k = (lambda j: s.p[j % (s.n - 1)]) if s.rond else (lambda j: s.p[np.clip(j, 0, s.n - 1)])
            A, B, C, D = k(i - 1), k(i), k(i + 1), k(i + 2)
            return .5 * (2 * B + (C - A) * t + (2 * A - 5 * B + 4 * C - D) * t * t + (3 * B - A - 3 * C + D) * t ** 3)
        c = P(a)
        f = P(a + .6) - P(a - .6)
        f /= np.linalg.norm(f, axis=-1)[..., None]
        r = np.stack([-f[..., 1], f[..., 0], 0 * f[..., 0]], -1)
        r /= np.linalg.norm(r, axis=-1)[..., None]
        u = np.cross(f, r)
        l = np.interp(a, np.arange(s.n) * s.stap, s.scheef)[..., None]
        up = u * np.cos(l) + r * np.sin(l)
        return c, f, np.cross(up, f), up


def naar(W, m):
    """World to model: moved, not turned."""
    return np.asarray(W, float) - m


def vel(p, mat, R, col, uv=None, dicht=False, om=False):
    """A skin over rows of points R (n, k, 3); smooth normals. col (4,) or (n, k, 4)."""
    n, k = R.shape[:2]
    i, j = np.meshgrid(np.arange(n - 1), np.arange(k if dicht else k - 1), indexing="ij")
    i, j = i.ravel(), j.ravel()
    j1 = (j + 1) % k
    a, b, c, d = i * k + j, i * k + j1, (i + 1) * k + j1, (i + 1) * k + j
    T = np.concatenate([np.column_stack([a, b, c]), np.column_stack([a, c, d])])
    if om:
        T = T[:, [0, 2, 1]]
    P = R.reshape(-1, 3)
    fn = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]])
    N = np.zeros_like(P)
    for q in range(3):
        np.add.at(N, T[:, q], fn)
    N /= np.linalg.norm(N, axis=1)[:, None] + 1e-12
    C = np.broadcast_to(np.asarray(rgb(col) if isinstance(col, str) else col, float), R.shape[:2] + (4,)).reshape(-1, 4)
    p.add(mat, P, T, N[T], None if uv is None else uv.reshape(-1, 2)[T], C[T])


STUKKEN = {}
GOOT, RAND, STUT, HELLING = 1.70, 1.12, 2.2, 1.6
HOUTK = "#8a5a34"


def balk_(p, A, B, d, col, rng, mat="wood"):
    """Square timbers from A to B (k, 3), thickness d."""
    A, B = np.asarray(A, float).reshape(-1, 3), np.asarray(B, float).reshape(-1, 3)
    k = len(A)
    if not k:
        return
    L = np.linalg.norm(B - A, axis=1)
    f = (B - A) / L[:, None]
    h = np.where(np.abs(f[:, 2:]) > .92, np.array([[1., 0, 0]]), np.array([[0, 0, 1.]]))
    r = np.cross(f, h)
    r /= np.linalg.norm(r, axis=1)[:, None]
    u = np.cross(r, f)
    R = np.stack([r, f, u], 2)
    m = (A + B) / 2
    d = np.broadcast_to(np.asarray(d, float), (k, 2)) if np.ndim(d) else np.full((k, 2), d)
    b = np.column_stack([m[:, 0] - d[:, 0] / 2, m[:, 0] + d[:, 0] / 2, m[:, 1] - L / 2, m[:, 1] + L / 2, m[:, 2] - d[:, 1] / 2, m[:, 2] + d[:, 1] / 2])
    c = np.array([rgb(col)[:4] * np.array([*(3 * [rng.uniform(.82, 1.12)]), 1.]) for _ in range(k)])
    p.boxes(b, mat, c, .02, R)


def sleebaan():
    return gootbaan("Slee", "slee", "Slee", "Bok")


def asbaan():
    """The run down the volcano: black iron worn smooth by ash, an edge that glows like lava, banks of ash instead of snow."""
    return gootbaan("As", "vuur", "As", "Asbok", True)


def gootbaan(spoor, kaart, deel, bok, as_=False):
    """The gutter: polished ice in the middle, packed snow up the sides, a rim of planks on the outside of the bends and on the bridges."""
    S, uit = Spoor(spoor, kaart), {}
    HOUTK, SNEEUW, WIT = ("#4a3a34", "grond", (.155, .140, .140, 1.)) if as_ else (globals()["HOUTK"], "sneeuw", (1., 1., 1., 1.))
    n = int(round(S.lang / 92.))
    grenzen = np.linspace(0, S.lang, n + 1)
    rng = np.random.default_rng(4)
    for k in range(n):
        a0, a1 = grenzen[k], grenzen[k + 1]
        a = np.linspace(a0, a1, int(round((a1 - a0) / 1.15)) + 1)
        c, f, r, u = S.op(a)
        mid = np.array([*c[len(c) // 2][:2], c[:, 2].min()]).round(2)
        p = Part()
        over = c[:, 2] - S.H(c[:, 0], c[:, 1])
        # --- the pipe
        w = np.linspace(-RAND, RAND, 15)
        G = c[:, None] + r[:, None] * (GOOT * np.sin(w))[None, :, None] + u[:, None] * (GOOT * (1 - np.cos(w)))[None, :, None]
        e = np.clip(1 - (np.abs(w) / .62) ** 3, 0, 1)
        col = np.ones((len(a), len(w), 4)) * np.array([1., 1., 1., 1.])
        streep = .5 + .5 * np.sin(a[:, None] * .7 + 3 * np.sin(a[:, None] * .13) + w * 4)
        col[..., :3] = np.array([.93, .965, 1.]) - (e[None] * (.55 + .45 * streep))[..., None] * np.array([.42, .17, .03])
        if as_:
            # iron plates, darker in the seams, bright where the boards run; every nine metres an arrow of glowing paint that points down
            glad = (.17 + .15 * e[None] * (.6 + .4 * streep)) * (1 - .45 * (np.abs(np.modf(a / 4.6)[0]) < .06)[:, None])
            col[..., :3] = glad[..., None] * np.array([1.04, .98, .96])
            vel(p, "steel", naar(G, mid), col, om=True)
            for s_ in np.arange(np.ceil(a0 / 13.) * 13., a1 - 1.6, 13.):
                for q0, q1 in (((-.62, 0.), (0., .85)), ((.62, 0.), (0., .85))):
                    rij_ = []
                    for t in np.linspace(0, 1, 5):
                        w_, d_ = q0[0] + (q1[0] - q0[0]) * t, q0[1] + (q1[1] - q0[1]) * t
                        k_ = []
                        for dik in (0., .42):
                            C_, F_, R_, U_ = S.op(s_ + d_ + dik)
                            k_.append(C_ + R_ * (GOOT - .012) * np.sin(w_) + U_ * (GOOT - (GOOT - .012) * np.cos(w_)))
                        rij_.append(k_)
                    vel(p, "glowpaint", naar(np.array(rij_), mid), (1., .42, .08, 1.), om=q0[0] > 0)
        else:
            vel(p, "ijs", naar(G, mid), col, om=True)
        # --- its back, and the rim
        diep = .16
        for zij in (-1, 1):
            x0, z0 = zij * GOOT * np.sin(RAND), GOOT * (1 - np.cos(RAND))
            x1 = x0 + zij * .20
            ring = [(x0, z0), (x0 + zij * .03, z0 + .07), (x1 - zij * .05, z0 + .09), (x1, z0 + .02)]
            K = np.stack([c + r * x + u * z for x, z in ring], 1)
            laag = over < STUT
            vel(p, "glowpaint" if as_ else "sneeuw", naar(K, mid), (1., .36, .06, 1.) if as_ else (.99, .99, 1., 1.), om=zij > 0)
            # a bank of snow down to the ground, or nothing where it is a bridge
            top = c + r * x1 + u * (z0 + .02)
            uitw = r * zij * np.array([1, 1, 0])
            uitw /= np.linalg.norm(uitw, axis=1)[:, None]
            B = [top]
            los = np.clip((STUT + .5 - over) / .9, 0, 1)
            for q in (.25, .55, 1.0):
                h0 = top[:, 2] - S.H(top[:, 0], top[:, 1])
                breed = np.clip(h0, .1, 4.) * HELLING * q + .3 * q
                b = top + uitw * breed[:, None]
                b[:, 2] = np.minimum(top[:, 2] - .02, top[:, 2] + (S.H(b[:, 0], b[:, 1]) - .12 - top[:, 2]) * (q ** .8 if q < 1 else 1))
                onder = top.copy()
                onder[:, 2] -= .5 * q
                B.append(onder * (1 - los[:, None]) + b * los[:, None])
            zoom = b + uitw * .55                          # a skirt that goes on under the land, whose triangles are larger than ours
            zoom[:, 2] = np.minimum(b[:, 2], S.H(zoom[:, 0], zoom[:, 1])) - .95
            B.append(onder * (1 - los[:, None]) + zoom * los[:, None])
            vel(p, SNEEUW, naar(np.stack(B, 1), mid), WIT, om=zij > 0)
        # --- the bridges: beams under the gutter, planks up its sides, a rope on posts, lights
        hoog = over > STUT - .3
        W = np.linspace(-RAND - .05, RAND + .05, 11)
        buik = c[:, None] + r[:, None] * ((GOOT + diep) * np.sin(W))[None, :, None] + u[:, None] * (GOOT - (GOOT + diep) * np.cos(W))[None, :, None]
        i = 0
        while i < len(a):
            if not hoog[i]:
                i += 1
                continue
            j = i
            while j + 1 < len(a) and hoog[j + 1]:
                j += 1
            if j > i:
                d = buik[i:j + 1]
                cc = np.ones(d.shape[:2] + (4,)) * np.array(rgb(HOUTK)[:4])
                cc[..., :3] *= np.where(np.arange(d.shape[1]) % 2, .82, 1.06)[None, :, None]
                vel(p, "wood", naar(d, mid), cc)
                for zij in (-1, 1):
                    A = c[i:j] + r[i:j] * zij * .75 - u[i:j] * .42
                    Bb = c[i + 1:j + 1] + r[i + 1:j + 1] * zij * .75 - u[i + 1:j + 1] * .42
                    balk_(p, naar(A[::1], mid), naar(Bb[::1], mid), (.22, .42), HOUTK, rng)
                    # posts with a rope, two metres apart
                    q = np.arange(i, j + 1, 2)
                    voet = c[q] + r[q] * zij * 1.66 + u[q] * .72
                    kop = voet + np.array([0, 0, 1.12]) + r[q] * zij * .10
                    balk_(p, naar(voet - u[q] * .5, mid), naar(kop, mid), .10, "#c8431e" if as_ else "#a8703c", rng)
                    for h in (.98, .52):
                        t = voet * (1 - h / 1.12) + kop * h / 1.12
                        for s0, s1 in zip(t[:-1], t[1:]):
                            m_ = (s0 + s1) / 2 - np.array([0, 0, .07])
                            p.cyls(naar([s0, m_], mid), naar([m_, s1], mid), .018, "fabric", "#d8c08a", 5, caps=False)
                    lamp = kop[::3] + np.array([0, 0, .10])
                    if len(lamp):
                        p.boxes([[x - .06, x + .06, y - .06, y + .06, z - .07, z + .07] for x, y, z in naar(lamp, mid)], "glow", (1., .72, .34, 1.), .015)
            i = j + 1
        # --- where it lies on the snow: little lanterns on sticks, and red and white posts outside the bends
        for s_ in np.arange(np.ceil(a0 / 11.5) * 11.5, a1, 11.5):
            i = int(np.argmin(abs(a - s_)))
            if hoog[i]:
                continue
            zij = 1 if int(round(s_ / 11.5)) % 2 else -1
            v = c[i] + r[i] * zij * 1.95 + u[i] * .55
            q = naar(v, mid)
            p.box(q[0] - .04, q[0] + .04, q[1] - .04, q[1] + .04, q[2] - .5, q[2] + 1.25, "wood", "#7a4a28", .01)
            p.box(q[0] - .10, q[0] + .10, q[1] - .10, q[1] + .10, q[2] + 1.25, q[2] + 1.29, "steel", "#33383d", .01)
            p.box(q[0] - .07, q[0] + .07, q[1] - .07, q[1] + .07, q[2] + 1.29, q[2] + 1.50, "glow", (1., .70, .32, 1.), .01)
            p.box(q[0] - .12, q[0] + .12, q[1] - .12, q[1] + .12, q[2] + 1.50, q[2] + 1.55, "steel", "#33383d", .02)
        naam = "%s%02d" % (deel, k)
        uit[naam] = p
        STUKKEN[naam] = [float(v) for v in mid]
    # --- the trestles, the same rule as dorp::Bokken()
    volgende, bokken = 0., []
    for s_ in np.arange(2., S.lang - 2., 1.):
        c, f, r, u = S.op(s_)
        g = float(S.H(c[0], c[1]))
        if c[2] - g < STUT or s_ < volgende:
            continue
        bokken.append((s_, c, f, g))
        volgende = s_ + (24. if c[2] - g > 30 else 12.)
    groep = [[]]
    for b in bokken:
        if groep[-1] and (len(groep[-1]) == 7 or b[0] - groep[-1][-1][0] > 60):
            groep.append([])
        groep[-1].append(b)
    for k, l in enumerate(groep):
        p = Part()
        mid = np.array([l[len(l) // 2][1][0], l[len(l) // 2][1][1], min(b[3] for b in l)]).round(2)
        for s_, c, f, g in l:
            fh = np.array([f[0], f[1], 0.]) / np.hypot(f[0], f[1])
            r = np.array([-fh[1], fh[0], 0.])
            H_ = c[2] - g
            top = c[2] - .62
            uitst = 1.5 + min(3.4, H_ * .045)
            steil = H_ > 30
            langs = (1.5 + H_ * .03) if steil else 0.
            poten = [(z, l_) for z in (-1, 1) for l_ in ((-1, 1) if steil else (0,))]
            voet, kop = {}, {}
            for z, l_ in poten:
                v = c + r * z * uitst + fh * l_ * langs
                v[2] = float(S.H(v[0], v[1])) - .4
                voet[z, l_] = v
                kop[z, l_] = np.array([*(c + r * z * .95 + fh * l_ * .5)[:2], top])
            dik = .26 + min(.22, H_ * .004)
            balk_(p, naar(list(voet.values()), mid), naar(list(kop.values()), mid), dik, HOUTK, rng)
            balk_(p, naar([c + r * -1.7 - np.array([0, 0, .70])], mid), naar([c + r * 1.7 - np.array([0, 0, .70])], mid), (.30, .34), HOUTK, rng)
            for v in voet.values():
                q = naar(v, mid)
                p.box(q[0] - dik * 1.7, q[0] + dik * 1.7, q[1] - dik * 1.7, q[1] + dik * 1.7, q[2] - 1.2, q[2] + .75, "stone", "#9a958c", .06)
            # storeys: a beam across, and a cross of two planks
            m = max(1, int(round((top - g) / (7.5 if steil else 4.6))))
            for e in range(m):
                t0, t1 = e / m, (e + 1) / m
                at = lambda q, t: voet[q] + (kop[q] - voet[q]) * t
                zijden = [((-1, l_), (1, l_)) for l_ in ((-1, 1) if steil else (0,))] + ([((z, -1), (z, 1)) for z in (-1, 1)] if steil else [])
                for q0, q1 in zijden:
                    if e:
                        balk_(p, naar([at(q0, t0)], mid), naar([at(q1, t0)], mid), dik * .8, HOUTK, rng)
                    if (top - g) * (t1 - t0) > 1.6:
                        balk_(p, naar([at(q0, t0), at(q1, t0)], mid), naar([at(q1, t1), at(q0, t1)], mid), (.07, .20), "#5a463e" if as_ else "#9a6a3c", rng)
            # snow lies on the cap
            q = naar(c + np.array([0, 0, -.52]), mid)
        naam = "%s%02d" % (bok, k)
        uit[naam] = p
        STUKKEN[naam] = [float(v) for v in mid]
    oud = json.loads((RUW / "stukken.json").read_text()) if (RUW / "stukken.json").exists() else {}
    (RUW / "stukken.json").write_text(json.dumps({**oud, **STUKKEN}))
    return uit


DINGEN = (grondwinter, grondgoud, grondboer, grondrace, grondkart, grondzon, sleebaan, asbaan)
