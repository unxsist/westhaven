"""The airliner of Westhaven Air: a small jet with a real cabin he can walk into. Nose at +x, z 0 is the ground, metres.
Jet (hull), JetGlas, JetBinnen, JetDeur (origin at its hinge line), JetWielen, JetFan (origin in the hub, axis x), JetStuur (movable tail fin)."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *
loose("JetGlas")

LONG, FLOOR, MIDZ, R = 12.4, 2.40, 3.22, 1.66
DOOR = (6.15, 7.10, 4.36)                     # x from, to, top
RIDE_ = "#ff8a1e"
WAVE, TEAL2, HULL = "#ff8a1e", "#0f8f9c", "#f6f7f5"


def station(x):
    """Radius and height of the middle of the hull at x."""
    if x > 6.9:
        t = min(1.0, (x - 6.9) / (LONG - 6.9))
        r = R * math.sqrt(max(0.0, 1 - t ** 2.15))
        return r, MIDZ - .52 * t ** 1.7
    if x < -4.2:
        t = min(1.0, (-4.2 - x) / (LONG - 4.2))
        return R * (1 - .90 * t ** 1.35), MIDZ + 1.02 * t ** 1.25
    return R, MIDZ


WINDOWS = [x for x in np.arange(-5.0, 5.61, .92)]


def hull_grid():
    xs = set(np.round(np.linspace(-LONG, -4.2, 19), 3)) | set(np.round(6.9 + (LONG - 6.9) * (1 - np.linspace(1, 0, 17) ** 1.7), 3)) | {DOOR[0], DOOR[1]}
    for x in WINDOWS:
        xs |= {round(x - .17, 3), round(x + .17, 3)}
    xs |= set(np.round(np.arange(-4.2, 6.9, .92) + .3, 3))
    return np.array(sorted(x for x in xs if -LONG <= x <= LONG))


# angle round the hull: 0 on the right (+y), up to PI/2 on top, PI on the left
def angles():
    a = set(np.round(np.linspace(-PI / 2, 1.5 * PI, 49)[:-1], 4))
    for z in (FLOOR + .92, FLOOR + 1.38, FLOOR, DOOR[2]):
        t = math.asin((z - MIDZ) / R)
        a = {q for q in a if min(abs(q - t), abs(q - (PI - t))) > .045}
        a |= {round(t, 4), round(PI - t, 4)}
    return np.array(sorted(a))


def holes(X, A, inner=False):
    """Which cells of the hull are open: windows, the front windows, the door."""
    xm, am = (X[:-1] + X[1:]) / 2, np.append((A[:-1] + A[1:]) / 2, (A[-1] + A[0] + 2 * PI) / 2)
    out = np.zeros((len(xm), len(am)), bool)
    t0, t1 = math.asin((FLOOR + .92 - MIDZ) / R), math.asin((FLOOR + 1.38 - MIDZ) / R)
    for i, x in enumerate(xm):
        w = any(abs(x - q) < .1699 for q in WINDOWS)
        for j, a in enumerate(am):
            side = t0 < a < t1 or t0 < PI - a < t1
            if w and side:
                out[i, j] = True
            if DOOR[0] < x < DOOR[1] and a > PI / 2 and math.asin((FLOOR - MIDZ) / R) < PI - a < math.asin((DOOR[2] - MIDZ) / R):
                out[i, j] = True
    return out


def crest(x):
    return MIDZ - 1.02 + 2.7 * max(0, (-x - 1.0) / 11.4) ** 1.6 + .10 * math.sin(x * .9)


def cell_colours(X, A):
    C = np.zeros((len(X) - 1, len(A), 4), F)
    C[:] = rgb(HULL)
    return C


def golf(part):
    """The livery: a wave of turquoise with an orange rim that climbs to the tail, laid on the hull."""
    X = np.linspace(-LONG + .02, LONG - .25, 150)
    for s in (-1, 1):
        for lo, hi, col in ((None, -.30, TEAL2), (-.30, 0., WAVE), (.07, .13, WAVE)):
            rows = []
            for x in X:
                r, z = station(x)
                a0 = -PI / 2 if lo is None else math.asin(max(-1, min(1, (crest(x) + lo - z) / r)))
                a1 = math.asin(max(-1, min(1, (crest(x) + hi - z) / r)))
                aa = np.linspace(a0, a1, 12 if lo is None else 5)
                rows.append([point(x, a if s > 0 else PI - a, .007) for a in aa])
            P = np.array(rows)
            q = Part().sheet(P, "laknieuw", col, None, True)
            V, T = q.mats["laknieuw"][0][:2]
            c = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]).sum(0)
            part.sheet(P, "laknieuw", col, None, True, flip=bool(c[1] * s < 0))


def shell(part, X, A, r_off, mat, C, inside=False, skip=None, xr=None):
    P = np.zeros((len(X), len(A), 3))
    for i, x in enumerate(X):
        r, z = station(x)
        r = max(.03, r + r_off)
        P[i] = np.column_stack([np.full(len(A), x), r * np.cos(A), z + r * np.sin(A)])
    keep = ~skip if skip is not None else np.ones((len(X) - 1, len(A)), bool)
    n = len(A)
    V = P.reshape(-1, 3)
    ang = np.broadcast_to(np.column_stack([A * 0, np.cos(A), np.sin(A)])[None], P.shape).copy()
    # normals from the profile
    rs = np.array([station(x)[0] for x in X])
    zs = np.array([station(x)[1] for x in X])
    dr, dz = np.gradient(rs, X), np.gradient(zs, X)
    ang[:, :, 0] = -(dr[:, None] + dz[:, None] * np.sin(A)[None])
    N = unit(ang).reshape(-1, 3) * (-1 if inside else 1)
    T, CC = [], []
    for i in range(len(X) - 1):
        for j in range(n):
            if not keep[i, j]:
                continue
            a, b, c, d = i * n + j, (i + 1) * n + j, (i + 1) * n + (j + 1) % n, i * n + (j + 1) % n
            q = [(a, b, c), (a, c, d)] if inside else [(a, c, b), (a, d, c)]
            T += q
            CC += [C[i, j] if isinstance(C, np.ndarray) and C.ndim == 3 else rgb(C)] * 2
    T = np.array(T)
    f = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]])
    if (np.einsum("ij,ij->i", f, N[T[:, 0]]) < 0).mean() > .5:
        T = T[:, ::-1]
    part.add(mat, V, T, N[T], None, np.array(CC))


def point(x, a, off=0.0):
    r, z = station(x)
    return np.array([x, (r + off) * math.cos(a), z + (r + off) * math.sin(a)])


def vleugel(part, root, tip, chord0, chord1, sweep, t0, t1, z0, z1, side, mat, col, n=2, front=0.0):
    """A wing: sections of a simple aerofoil from the root to the tip."""
    prof = np.array([(0, 0), (.02, .32), (.10, .62), (.30, .95), (.55, .80), (.80, .38), (1, .03), (1, -.03), (.80, -.18), (.55, -.36), (.30, -.50), (.10, -.38), (.02, -.20)])
    k = np.linspace(0, 1, n + 1)
    P = []
    for q in k:
        c, t = chord0 + (chord1 - chord0) * q, t0 + (t1 - t0) * q
        y = root + (tip - root) * q
        x = front - sweep * q
        z = z0 + (z1 - z0) * q
        P.append(np.column_stack([x - prof[:, 0] * c, np.full(len(prof), y * side), z + prof[:, 1] * t * c]))
    P = np.array(P)
    part.sheet(P, mat, col, None, True, False, True, flip=side > 0)
    end = P[-1]
    m = len(prof)
    t = [(0, i, i + 1) for i in range(1, m - 1)]
    part.add(mat, end, np.array(t)[:, ::-1] if side > 0 else np.array(t), None, None, col)
    return P


def jet():
    p = Part()
    X, A = hull_grid(), angles()
    H = holes(X, A)
    shell(p, X, A, 0, "laknieuw", cell_colours(X, A), skip=H)
    golf(p)
    # frames of the windows, the door and the front windows
    for x in WINDOWS:
        for s in (0, 1):
            t0, t1 = math.asin((FLOOR + .92 - MIDZ) / R), math.asin((FLOOR + 1.38 - MIDZ) / R)
            a = [t0, t1] if s == 0 else [PI - t0, PI - t1]
            q = [point(x - .17, a[0], .004), point(x + .17, a[0], .004), point(x + .17, a[1], .004), point(x - .17, a[1], .004)]
            p.pipe(np.array(q), .026, "laknieuw", "#c3c9cd", 6, True)
    t0, t1 = math.asin((FLOOR - MIDZ) / R), math.asin((DOOR[2] - MIDZ) / R)
    al = PI - np.linspace(t0, t1, 9)
    ring = [point(DOOR[0], a, .003) for a in al] + [point(DOOR[1], a, .003) for a in al[::-1]]
    p.pipe(np.array(ring), .034, "steel", "#aeb6bb", 6, True)
    # the cockpit windows: dark panes that lie on the nose, two on each side of a post
    for s in (-1, 1):
        for x0, x1, a0, a1 in ((9.55, 10.62, .42, .98), (8.62, 9.42, .34, .86)):
            g = np.linspace(0, 1, 7)
            P = np.array([[point(x0 + (x1 - x0) * u - .30 * v * (x1 - x0), (PI / 2 - s * (PI / 2 - (a0 + (a1 - a0) * v))) if s > 0 else PI - (a0 + (a1 - a0) * v), .012) for v in g] for u in g])
            q = Part()
            q.sheet(P, "darkglass", "#10181f", None, True)
            T = q.mats["darkglass"][0]
            c = np.cross(T[0][T[1][:, 1]] - T[0][T[1][:, 0]], T[0][T[1][:, 2]] - T[0][T[1][:, 0]]).mean(0)
            out = P.mean((0, 1)) - np.array([P[..., 0].mean(), 0, station(P[..., 0].mean())[1]])
            p.sheet(P, "darkglass", "#10181f", None, True, flip=bool(c @ out < 0))
            e = np.concatenate([P[:, 0], P[-1, 1:], P[-2::-1, -1], P[0, -2:0:-1]])
            p.pipe(e, .022, "laknieuw", "#d9dde0", 5, True)
    # wings with a belly fairing, flap tracks and tips that turn up
    b = Part().ball((0, 0, 0), 1, "laknieuw", TEAL2, 28, 12)
    p.put(b, [(-.6, 0, 1.84)], R=np.diag([4.2, 1.62, .50]))
    for s in (-1, 1):
        P = vleugel(p, .9, 10.6, 3.9, 1.45, 3.1, .13, .10, 1.95, 2.72, s, "laknieuw", "#e8ebec", 6)
        q = Part()
        vleugel(q, 0, 1.45, 1.40, .62, .95, .10, .08, 0, 0, 1, "laknieuw", WAVE, 3)
        M = np.array([[1.0, 0, 0], [0, .30 * s, -.954], [0, .954, .30 * s]]) if s > 0 else np.array([[1.0, 0, 0], [0, -.30, .954], [0, .954, .30]])
        tip = P[-1, 0]
        p.put(q, [tip + [0, 0, .02]], R=M if np.linalg.det(M) > 0 else M @ np.diag([1, 1, -1]))
        for yy in (3.2, 5.4, 7.6):
            k = (yy - .9) / 9.7
            x1 = -3.1 * k - (3.9 + (1.45 - 3.9) * k)
            p.put(Part().ball((0, 0, 0), 1, "laknieuw", "#dfe3e5", 10, 6), [(x1 + .55, yy * s, 1.95 + .77 * k - .10)], R=np.diag([.85, .09, .13]))
        # lamps at the tips
        p.ball(tuple(P[-1, 1] + [-.1, .06 * s, 0]), .07, "bordlicht", "#29ff6a" if s > 0 else "#ff2a1c", 10, 6)
        # engines
        e = Part().lathe([(.42, -1.5), (.60, -.9), (.76, .1), (.80, .9), (.77, 1.32), (.69, 1.42), (.62, 1.34), (.60, .7), (.05, .66)], "laknieuw", HULL, 40)
        e.lathe([(.001, -2.25), (.10, -2.0), (.27, -1.45), (.34, -1.2), (.41, -1.5)][::1], "steel", "#8d969c", 28)
        e.lathe([(.775, 1.30), (.80, 1.06)][::-1], "steel", "#d3d8db", 40) if False else None
        RX = np.stack([[0, 0, -1.0], [0, 1.0, 0], [1.0, 0, 0]], 1).T
        RX = along((0, 0, 0), (1, 0, 0))
        p.put(e, [(-6.6, 2.62 * s, 3.72)], R=RX)
        lip = Part().lathe([(.805, .98), (.782, 1.33), (.69, 1.435)], "steel", "#dfe4e7", 40, hard=80)
        lip.lathe([(.69, 1.435), (.612, 1.33), (.60, .98)], "steel", "#c7cdd1", 40, hard=80)
        p.put(lip, [(-6.6, 2.62 * s, 3.72)], R=RX, scale=1.004)
        p.box(-7.6, -5.6, min(1.2 * s, 2.0 * s), max(1.2 * s, 2.0 * s), 3.60, 3.86, "laknieuw", HULL, .06)
        # tail plane, on top of the fin
        vleugel(p, 0, 3.7, 1.85, .95, 1.25, .10, .08, 7.62, 7.72, s, "laknieuw", "#eef0f0", 3, -10.4)
    # fin
    prof = [(-8.1, 4.55), (-9.2, 5.6), (-10.5, 7.55), (-12.55, 7.55), (-12.05, 5.2), (-11.9, 4.1)]
    fin = Part()
    fin.plate(np.array(prof), (), 0, .26, "laknieuw", WAVE)
    p.put(fin, [(0, .13, 0)], R=np.array([[1.0, 0, 0], [0, 0, -1.0], [0, 1.0, 0]]))
    p.put(Part().ball((0, 0, 0), 1, "laknieuw", WAVE, 16, 8), [(-11.5, 0, 7.64)], R=np.diag([1.35, .17, .20]))
    for s in (-1, 1):            # a sun on both sides of the fin
        q = Part()
        q.plate(circle(0, 0, .74, 28), (), .0, .02, "laknieuw", "#ffd23c")
        for k in range(12):
            a = k * PI / 6
            q.plate(np.array([(.84 * math.cos(a - .1), .84 * math.sin(a - .1)), (1.14 * math.cos(a), 1.14 * math.sin(a)), (.84 * math.cos(a + .1), .84 * math.sin(a + .1))]), (), 0, .02, "laknieuw", "#ffd23c")
        RR = np.array([[1.0, 0, 0], [0, 0, 1.0], [0, 1.0, 0]]) if s > 0 else np.array([[-1.0, 0, 0], [0, 0, -1.0], [0, 1.0, 0]])
        p.put(q, [(-11.05, .14 * s, 6.35)], R=RR)
    # the name on both sides, over the windows
    for s in (-1, 1):
        q = Part()
        words(q, "WESTHAVEN AIR", 0, 0, 0, .62, "#12406b", .02, "laknieuw", 0)
        t = math.asin((FLOOR + 1.80 - MIDZ) / R)
        c, sn = math.cos(t), math.sin(t)
        # right, up, out of the hull
        if s > 0:
            M = np.stack([[1.0, 0, 0], [0, c, sn], [0, -sn, c]], 1)          # local x, y (towards the reader), z (up)
        else:
            M = np.stack([[-1.0, 0, 0], [0, -c, sn], [0, sn, c]], 1)
        p.put(q, [(.9, s * (R + .004) * c, MIDZ + (R + .004) * sn)], R=M)
    # bay doors, aerials, the beacon
    p.box(-2.6, -.6, 1.05, 1.5, 1.50, 1.60, "laknieuw", "#b9c0c4", .03)
    p.box(4.3, 4.34, -.02, .02, 4.8, 5.25, "laknieuw", "#e8ebec", .005)
    p.lathe([(.12, 0), (.11, .06), (.06, .12), (.001, .14)], "knipper", "#ff2a1c", 14, (.4, 0, MIDZ + R - .01))
    p.lathe([(.001, -.14), (.06, -.12), (.11, -.06), (.12, 0)], "knipper", "#ff2a1c", 14, (2.4, 0, MIDZ - R + .02))
    for s in (-1, 1):
        p.lathe([(.13, 0), (.12, .05), (.001, .07)], "bordlicht", "#fff4d8", 14)if False else None
    # hold on the right behind the wing: a dark opening with a lit inside, where the belt puts the cases
    return p


def glas():
    p = Part()
    t0, t1 = math.asin((FLOOR + .92 - MIDZ) / R), math.asin((FLOOR + 1.38 - MIDZ) / R)
    for x in WINDOWS:
        for a, b in ((t0, t1), (PI - t0, PI - t1)):
            m = (a + b) / 2
            c = point(x, m, -.03)
            up = unit(point(x, b) - point(x, a))
            out = np.array([0, math.cos(m), math.sin(m)])
            p.quad(c, np.array([1.0, 0, 0]) * (1 if out[1] > 0 else -1), up, .34, .47, "glass", col="#dfeef2")
    return p


def binnen():
    """The cabin: carpet, eight rows of bright seats, bins with a line of light, the flight deck with its lamps."""
    p = Part()
    rng = np.random.default_rng(4)
    X, A = hull_grid(), angles()
    H = holes(X, A)
    sel = (X >= -5.62) & (X <= 9.1)
    i0, i1 = np.where(sel)[0][[0, -1]]
    X2, H2 = X[i0:i1 + 1], H[i0:i1]
    am = np.append((A[:-1] + A[1:]) / 2, (A[-1] + A[0] + 2 * PI) / 2)
    C = np.zeros((len(X2) - 1, len(A), 4), F)
    C[:] = rgb("#f2efe8")
    low = np.array([math.sin(a) * R + MIDZ < FLOOR + .8 for a in am])
    C[:, low] = rgb("#cfe3e6")
    under = np.array([math.sin(a) * R + MIDZ < FLOOR - .2 for a in am])
    H3 = H2 | under[None]
    shell(p, X2, A, -.09, "paint", C, inside=True, skip=H3)
    half = lambda z, off=.10: math.sqrt(max(0, (R - off) ** 2 - (z - MIDZ) ** 2))
    y = half(FLOOR)
    p.box(-5.6, 9.0, -y, y, FLOOR - .10, FLOOR, "fabric", "#3a5f86", 0)
    p.box(-5.6, 9.0, -.24, .24, FLOOR - .02, FLOOR + .006, "fabric", "#ff9d3b", 0)
    # end walls: the back one with a picture of the island, the front one with an open door to the flight deck
    for x, d in ((-5.62, 1), (7.55, -1)):
        o = np.array([(math.cos(a) * (R - .1), MIDZ + math.sin(a) * (R - .1)) for a in np.linspace(math.asin((FLOOR - MIDZ) / (R - .1)), PI - math.asin((FLOOR - MIDZ) / (R - .1)), 26)])
        q = Part()
        hole = [np.array([(-.36, FLOOR + .02), (.36, FLOOR + .02), (.36, FLOOR + 1.92), (-.36, FLOOR + 1.92)])] if d < 0 else []
        q.plate(o, hole, 0, .06, "paint", "#e9e4d8")
        p.put(q, [(x + .03 * d, 0, 0)], R=np.array([[0, 0, 1.0], [1.0, 0, 0], [0, 1.0, 0]]) if d > 0 else np.array([[0, 0, 1.0], [1.0, 0, 0], [0, 1.0, 0]]))
    q = Part().plate(circle(0, 0, .34, 24), (), 0, .02, "paint", "#ffd23c")
    p.put(q, [(-5.5, 0, FLOOR + 1.5)], R=np.array([[0, 0, 1.0], [1.0, 0, 0], [0, 1.0, 0]]))
    cols = ["#e4572e", "#17a2b8", "#f3b61f", "#5b9a3c", "#8a4fbf", "#e8559a"]
    for r in range(8):
        x = -4.75 + r * 1.22
        if x > 5.2:
            continue
        for yy in (-.92, .52, 1.02):
            c = cols[(r + (yy > 0)) % len(cols)]
            s = Part()
            s.box(-.23, .25, -.22, .22, .34, .50, "fabric", c, .06)
            s.boxes([[-.32, -.20, -.22, .22, .44, 1.10]], "fabric", c, .05, roty(-.12))
            s.box(-.335, -.29, -.15, .15, .86, 1.08, "fabric", "#f7f5ef", .02)
            for k in (-1, 1):
                s.box(-.22, .16, k * .235 - .025, k * .235 + .025, .56, .62, "rubber", "#2a2e33", .015)
            s.box(-.18, -.12, -.18, .18, 0, .36, "steel", "#8f989e", .01)
            s.box(.10, .16, -.18, .18, 0, .36, "steel", "#8f989e", .01)
            p.put(s, [(x, yy, FLOOR)])
    for s in (-1, 1):                              # bins, with light below them
        yb = [half(FLOOR + 1.99), .62]
        a, b = sorted((s * yb[0], s * yb[1]))
        p.box(-5.5, 6.0, a, b, FLOOR + 1.62, FLOOR + 1.95, "paint", "#f7f6f1", .05)
        p.box(-5.5, 6.0, s * .64 - .02, s * .64 + .02, FLOOR + 1.60, FLOOR + 1.625, "lamp", "#ffe9c4", 0)
        for k in range(10):
            p.box(-5.4 + k * 1.15 - .008, -5.4 + k * 1.15 + .008, s * .615 - .012, s * .615 + .012, FLOOR + 1.64, FLOOR + 1.93, "paint", "#c2c6c4", 0)
    # flight deck: panel with screens, two wheels, two seats, the lamps overhead
    p.boxes([[8.62, 8.86, -1.02, 1.02, FLOOR + .55, FLOOR + 1.02]], "rubber", "#2b3036", .03, roty(.28))
    for k, yy in enumerate((-.72, -.36, 0, .36, .72)):
        c = ("#2fb0ff", "#54e08a", "#ffb12e", "#54e08a", "#2fb0ff")[k]
        p.boxes([[8.60, 8.62, yy - .15, yy + .15, FLOOR + .68, FLOOR + .92]], "bordlicht", "#0c2230", 0, roty(.28))
        for j in range(3):
            p.boxes([[8.585, 8.60, yy - .12 + j * .02, yy + .02 + .1 * rng.random(), FLOOR + .72 + j * .065, FLOOR + .74 + j * .065]], "bordlicht", c, 0, roty(.28))
    for s in (-1, 1):
        st = Part()
        st.box(-.24, .24, -.24, .24, .30, .44, "fabric", "#4b5560", .05)
        st.boxes([[-.34, -.22, -.24, .24, .40, 1.12]], "fabric", "#4b5560", .05, roty(-.10))
        st.box(-.1, .1, -.1, .1, 0, .3, "steel", "#8f989e", .01)
        p.put(st, [(7.98, .56 * s, FLOOR)])
        p.cyl((8.52, .56 * s, FLOOR + .1), (8.40, .56 * s, FLOOR + .70), .03, "rubber", "#22262b", 10)
        a = np.linspace(.35 * PI, 2.65 * PI, 15)[:-1]
        p.pipe(np.column_stack([a * 0 + 8.38, .56 * s + .17 * np.sin(a), FLOOR + .74 + .12 * np.cos(a)]), .018, "rubber", "#22262b", 7, True)
    for j in range(24):
        p.box(8.0 + .07 * (j % 6), 8.03 + .07 * (j % 6), -.25 + .13 * (j // 6), -.20 + .13 * (j // 6), FLOOR + 1.93, FLOOR + 1.955, "bordlicht", ("#ffb12e", "#54e08a", "#ff4a3a", "#ffffff")[j % 4], 0)
    return p


def deur():
    """The door in the left side; origin at the front edge, the leaf runs back (-x) from it. It slides out and forward."""
    p = Part()
    t0, t1 = math.asin((FLOOR + .02 - MIDZ) / R), math.asin((DOOR[2] - .02 - MIDZ) / R)
    al = PI - np.linspace(t0, t1, 11)
    for off, mat, col, fl in ((.012, "laknieuw", HULL, False), (-.09, "paint", "#e9e4d8", True)):
        P = np.array([[point(x, a, off) - [DOOR[1], 0, 0] for a in al] for x in (DOOR[1] - .02, DOOR[0] + .02)])
        q = Part().sheet(P, mat, col, None, True)
        V, T = q.mats[mat][0][:2]
        c = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]).mean(0)
        p.sheet(P, mat, col, None, True, flip=bool((c[1] > 0) != fl))
    e = [point(DOOR[1] - .02, a, -.04) - [DOOR[1], 0, 0] for a in al] + [point(DOOR[0] + .02, a, -.04) - [DOOR[1], 0, 0] for a in al[::-1]]
    p.pipe(np.array(e), .055, "laknieuw", "#d5dadd", 6, True)
    p.box(-.55, -.40, -R - .02, -R + .02, FLOOR + .92, FLOOR + 1.02, "steel", "#8d969c", .01)
    return p


def wielen():
    p = Part()
    p.cyl((8.7, 0, .42), (8.55, 0, 2.0), .085, "steel", "#c3cacf", 14)
    p.cyl((8.62, 0, 1.0), (7.9, 0, 1.9), .045, "steel", "#c3cacf", 10)
    for s in (-1, 1):
        wiel(p, 8.7, .19 * s, .36, .20, "#dfe3e5")
        p.box(8.2, 9.0, s * .42 - .02, s * .42 + .02, 1.35, 1.85, "laknieuw", HULL, .01)
        p.cyl((-1.6, 1.95 * s, .5), (-1.55, 1.75 * s, 2.0), .12, "steel", "#c3cacf", 14)
        p.cyl((-1.6, 1.9 * s, .9), (-1.55, .7 * s, 1.75), .06, "steel", "#c3cacf", 10)
        for k in (-1, 1):
            wiel(p, -1.6, 1.95 * s + .25 * k, .50, .30, "#dfe3e5")
    p.box(8.72, 8.80, -.12, .12, 1.15, 1.32, "bordlicht", "#fff6df", .02)
    return p


def waaier():
    """The fan of an engine, axis along x."""
    p = Part()
    q = Part().lathe([(.60, -.02), (.10, .0)], "rubber", "#15181b", 28)
    p.put(q, [(0, 0, 0)], R=along((0, 0, 0), (1, 0, 0)))
    c = Part().lathe([(.17, 0), (.15, .12), (.08, .24), (.001, .30)], "steel", "#cfd5d9", 20, hard=80)
    p.put(c, [(0, 0, 0)], R=along((0, 0, 0), (1, 0, 0)))
    a = np.linspace(0, 1, 9)
    p.pipe(np.column_stack([.30 * (1 - a) + .03, .16 * (1 - a) * np.cos(a * 7), .16 * (1 - a) * np.sin(a * 7)]), .012, "paint", "#ffffff", 5)
    for k in range(20):
        t = k * PI / 10
        d = np.array([0, math.cos(t), math.sin(t)])
        s = np.array([0, -math.sin(t), math.cos(t)])
        r = np.linspace(.15, .585, 5)
        tw = np.linspace(.5, 1.15, 5)
        P = np.array([[d * rr + (s * math.sin(w) + np.array([1.0, 0, 0]) * math.cos(w)) * h * (.05 + .06 * rr) + [.05, 0, 0] for h in (-1, 1)] for rr, w in zip(r, tw)])
        p.sheet(P, "steel", "#aab2b8", None, True, two=True)
    return p


PARTS = dict(Jet=jet, JetGlas=glas, JetBinnen=binnen, JetDeur=deur, JetWielen=wielen, JetFan=waaier)
loose("JetFan", "Jet", "JetBinnen", "JetDeur")


def foto(obs, out, put):
    for n in ("Jet", "JetGlas", "JetBinnen", "JetWielen"):
        put(n, 0, 0)
    put("JetDeur", DOOR[1] + .95, -.12, 0)
    for s in (-1, 1):
        put("JetFan", -5.85, 2.62 * s, 3.72)
    to_blender(Part().box(-80, 80, -80, 80, -.2, 0, "stone", "#a9adaf", 0), "grond", material)
    stage(0)
    beeld(out / "jet1.png", (21, -17, 4.5), (0, 0, 3.0), 34)
    beeld(out / "jet2.png", (-19, -16, 7), (-2, 0, 3.4), 34)
    beeld(out / "jet3.png", (-3.6, 0, FLOOR + 1.45), (8, 0, FLOOR + 1.1), 20)
    beeld(out / "jet4.png", (11, -9, 2.0), (7, 0, 3.2), 34)


if __name__ == "__main__":
    go(PARTS, foto)
