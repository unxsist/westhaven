"""Shared by the scripts of the Christmas kit (Tools/kerst), inside Blender. The geometry comes from the kit of the cruise ship
(Tools/ship/kit.py) and of the town (Tools/stad/gereed.py): metres, game axes, z up; what hangs on a wall has its front towards +y.
Every part becomes Art/Kerst/SM_Kerst<Name>.fbx; Tools/KerstArt.py brings them into /Game/Kerst."""
import math
import sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent / "stad"), str(HERE.parent / "rail"), str(HERE.parent / "ship")]
import numpy as np
import gereed
from gereed import *                                                # the kit, look, props, upright, ell, words, STAND ...
import kit
HERE = Path(__file__).resolve().parent

# Slots of our own: the materials are made by Tools/KerstArt.py.
look.TABLE.setdefault("needle", dict(kind="leaf"))                  # spruce: soft, two-sided, white on top when there is snow
look.TABLE.setdefault("bulb", dict(kind="light", day=1.6, dark=7.0))   # little lights that twinkle
look.TABLE.setdefault("snow", dict(kind="solid", tex="Paint"))      # real snow: a snowman, a snow heap
look.TABLE.setdefault("dek", dict(kind="solid", tex="Paint"))       # a cover that is only there when it has snowed
kit.TILE.update(needle=1.0, bulb=1.0, snow=1.0, dek=1.0)

RED, DEEP, GOLD, GREEN, WHITE_, BLUE, SILVER = "#d3202a", "#8f1219", "#f3b52c", "#1f7a3a", "#fbfaf5", "#2467c9", "#d9e2ec"
WARM, LIGHTS = "#ffca7a", ("#ff3b2e", "#ffc53a", "#3ddc6a", "#4a93ff", "#ff6ec0")
WOOD, DARKWOOD, LIGHTWOOD, IRON = "#9a6236", "#5f3b20", "#c48a52", "#2b2f36"
SNOW = "#f4f8ff"


def rng(seed): return np.random.default_rng(seed)


# ---------------------------------------------------------------- spruce
_fronds = {}


def frond(seed, twigs=11, teeth=6):
    """One branch, 1 long along +x and .7 wide: a stem with twigs to both sides, every twig a comb of needles."""
    key = (seed, twigs, teeth)
    if key in _fronds: return _fronds[key]
    r, p = rng(seed * 77 + 5), Part()
    line = lambda t: np.array([t, .012 * math.sin(t * 9 + seed), .11 * t - .30 * t * t + .15 * t ** 4])
    pts = np.array([line(t) for t in np.linspace(0, .98, 7)])
    p.cyls(pts[:-1], pts[1:], np.linspace(.016, .005, 6), "bark", "#5b4028", 4, r2=np.linspace(.014, .004, 6), caps=False)
    V, T, N, C = [], [], [], []

    def twig(at, d, l, w):
        d = unit(d)
        side = unit(np.cross([0, 0, 1.0], d))
        shade = r.uniform(.82, 1.18)
        for s in (-1, 1):
            for j in range(teeth):
                a, b = at + d * l * j / teeth, at + d * l * (j + 1.02) / teeth
                f = 1 - .55 * j / teeth
                tip = at + d * (l * (j + .5) / teeth + w * 1.05 * f) + s * side * w * f + np.array([0, 0, -.10 * w + r.uniform(-.35, .25) * w])
                i = len(V)
                V.extend((a, b, tip))
                T.append((i, i + 1, i + 2) if s > 0 else (i, i + 2, i + 1))
                up = unit(np.array([0, 0, 1.0]) + .55 * s * side + .35 * d + .45 * np.array([at[0], at[1], 0]))
                N.append((up, up, up))
                k = (j + .5) / teeth
                lo, hi = np.array([.018, .075, .030]), np.array([.060, .190, .060])
                c0, c1 = (lo + (hi - lo) * .35 * at[0]) * shade, (lo + (hi - lo) * (.35 + .65 * k * (.4 + .6 * at[0]))) * shade
                C.append(((*c0, 1), (*c0, 1), (*(c1 * 1.35), 1)))
    for k in range(twigs):
        t = .14 + .80 * (k + .3) / twigs
        for s in (-1, 1):
            q = t + r.uniform(-.02, .02)
            l = .40 * (1.02 - q * .78) * r.uniform(.84, 1.14)
            twig(line(q), np.array([.62, s * .78, -.16 + r.uniform(-.10, .08)]), l, .062)
        if k % 2: twig(line(t), np.array([.7, r.uniform(-.3, .3), -.62]), .20, .055)
    twig(line(.86), np.array([1, r.uniform(-.1, .1), .10]), .22, .062)
    C = np.array(C); C[:, :, :3] = np.clip(C[:, :, :3], 0, 1) ** (1 / 2.2)        # kept as it looks on a screen, like everything in the kit
    p.add("needle", np.array(V), np.array(T), np.array(N), None, C)
    _fronds[key] = p.pack()
    return _fronds[key]


def spruce(p, H, R, seed=1, z0=.1, gap=.52, power=.86, twigs=11, teeth=6, trunk=None, lift=0.):
    """A spruce of H high and R wide at the bottom. Returns the ends of the branches: (n,3), and how long each branch is."""
    r = rng(seed)
    trunk = trunk or H * .016
    p.cyl((0, 0, 0), (0, 0, H * .985), trunk, "bark", "#5b4028", 10, r2=trunk * .12)
    at, yaw, size, tilt, ends = [], [], [], [], []
    z, k = z0, 0
    while z < H * .985:
        f = (z - z0) / (H - z0)
        l = max(.10 * R, R * (1 - f) ** power * (1 + .05 * math.sin(k * 2.3)))
        n = max(4, int(round(2 * PI * l / (.50 * max(l, .30 * R) ** .55 * R ** .45 * .74))))
        for i in range(n):
            at.append((0, 0, z + r.uniform(-.25, .25) * gap))
            yaw.append(2 * PI * (i + .5 * (k % 2) + r.uniform(-.2, .2)) / n)
            size.append(l * r.uniform(.90, 1.06))
            tilt.append(math.radians(lift + 24 * f - 6 + r.uniform(-4, 4)))
        z += gap * (.42 + .58 * (1 - f) ** .8)
        k += 1
    at, yaw, size, tilt = map(np.array, (at, yaw, size, tilt))
    cy, sy, ct, st = np.cos(yaw), np.sin(yaw), np.cos(tilt), np.sin(tilt)
    M = np.zeros((len(at), 3, 3))
    M[:, 0, 0], M[:, 1, 0], M[:, 2, 0] = cy * ct, sy * ct, st                   # along the branch
    M[:, 0, 1], M[:, 1, 1] = -sy, cy
    M[:, 0, 2], M[:, 1, 2], M[:, 2, 2] = -cy * st, -sy * st, ct
    pick = r.integers(0, 4, len(at))
    for v in range(4):
        q = pick == v
        if q.any(): p.put(frond(v, twigs, teeth), at[q], R=M[q], scale=np.stack([size[q], size[q] ** .8 * R ** .2 * .95, size[q]], 1))
    ends = at + np.einsum("kij,j->ki", M, np.array([.93, 0, -.07])) * size[:, None]
    return ends, size


def bulbrow(p, pts, r=.045, cols=(WARM,), seed=0):
    """Little lights at these points."""
    pts = np.asarray(pts, float)
    for k, c in enumerate(cols):
        q = pts[k::len(cols)]
        if len(q): p.put(Part().ball((0, 0, 0), r, "bulb", rgb(c), 7, 4), q)


def bauble(p, at, r, col, mat="gloss"):
    p.ball(at, r, mat, col, 16, 10)
    p.cyl((at[0], at[1], at[2] + r * .94), (at[0], at[1], at[2] + r * 1.16), r * .22, "steel", GOLD, 8)


def star3(p, at, r, thick, mat="lamp", col="#ffd64a", points=5, inner=.42, turn=0., R=None):
    """A star with a ridge, standing in the plane x-z."""
    q = Part()
    o = [(r * (1 if k % 2 == 0 else inner) * math.sin(PI * k / points + turn), 0, r * (1 if k % 2 == 0 else inner) * math.cos(PI * k / points + turn)) for k in range(2 * points)]
    n = len(o)
    P = np.array(o + [(0, thick, 0), (0, -thick, 0)], float)
    T = [(k, (k + 1) % n, n) for k in range(n)] + [((k + 1) % n, k, n + 1) for k in range(n)]
    v = float(np.cross(P[T[0][1]] - P[T[0][0]], P[T[0][2]] - P[T[0][0]])[1])
    T = np.array(T) if v > 0 else np.array(T)[:, ::-1]
    q.add(mat, P, T, None, None, rgb(col))
    p.put(q, [at], R=np.eye(3) if R is None else R)


def bow(p, at, s=.3, col=RED, mat="fabric", R=None):
    """A bow of ribbon with two loops and two ends, front towards +y."""
    q = Part()
    w = .30
    for e in (-1, 1):
        a = np.linspace(0, 1, 15)
        x = e * 1.0 * np.sin(PI * a) * (.55 + .45 * np.sin(PI * a))
        z = .34 * np.sin(2 * PI * a) + .10 * np.sin(PI * a)
        P = np.stack([np.stack([x, np.full(15, y) + .10 * np.sin(PI * a), z * (1 + .1 * j)], 1) for j, y in enumerate((-w / 2, 0, w / 2))])
        q.sheet(P, mat, col, two=True)
        t = np.linspace(0, 1, 8)
        L = np.stack([np.stack([e * (.10 + .55 * t) + o * .8, .10 * np.sin(t * 5), -.05 - 1.0 * t + e * o * .4], 1) for o in (-w / 2, w / 2)])
        q.sheet(L, mat, tone(col, .88), two=True)
    ell(q, (0, .06, .02), (.17, .16, .15), tone(col, .9), "fabric", 12, 8)
    p.put(q, [at], scale=s, R=np.eye(3) if R is None else R)


def stroke(p, path, r, stripe=(RED, WHITE_), turns=2.2, seg=20, mat="gloss"):
    """A pipe with stripes that wind round it, like a sugar stick."""
    path = np.asarray(path, float)
    m = len(path)
    L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(path, axis=0), axis=1))])
    a = np.arange(seg) / seg * 2 * PI
    c0, c1 = rgb(stripe[0]), rgb(stripe[1])
    # The rings turn along with the stripe, so that its edge is an edge of the mesh: smooth, also when he stands right before it.
    R, U = kit.make_frames(path, False, None)
    f = (-2 * PI * turns * L)[:, None]
    col = np.zeros((m, seg, 4), np.float32)
    for j in range(seg): col[:, j] = c0 if (j + .5) / seg < .46 else c1
    p.sweep(path, np.stack([np.cos(a), np.sin(a)], 1) * r, mat, col, True, False, False, hard=80, frames=(np.cos(f) * R + np.sin(f) * U, np.cos(f) * U - np.sin(f) * R))
    for e in (0, -1): p.ball(path[e], r * .998, mat, c1, seg, 8)


def pakje(w, d, h, col, lint, pattern=0, seed=0):
    """A present: box, lid, ribbon and a bow; its bottom in the middle at 0."""
    p, r = Part(), rng(seed + 900)
    p.box(-w / 2, w / 2, -d / 2, d / 2, 0, h * .80, "gloss", col, .012 * (w + d))
    p.box(-w * .53, w * .53, -d * .53, d * .53, h * .78, h, "gloss", tone(col, 1.08), .012 * (w + d))
    t = .085 * (w + d)
    p.box(-t / 2, t / 2, -d * .505, d * .505, .004, h * .79, "fabric", lint, .003); p.box(-w * .505, w * .505, -t / 2, t / 2, .004, h * .79, "fabric", lint, .003)
    p.box(-t / 2, t / 2, -d * .536, d * .536, h * .775, h * 1.012, "fabric", lint, .003); p.box(-w * .536, w * .536, -t / 2, t / 2, h * .775, h * 1.012, "fabric", lint, .003)
    light = WHITE_ if pattern == 1 else GOLD
    if pattern:
        for s in range(4):
            for i in range(9):
                u, v = (i % 3 - 1) * .31 + (.155 if (i // 3) % 2 else 0) * (1 if i % 3 < 2 else -2), .14 + (i // 3) * .24
                a = (w if s % 2 == 0 else d) * u
                if abs(a) < t * .75: continue
                y = (d if s % 2 == 0 else w) / 2
                e = 1 if s < 2 else -1
                A, B = np.array([a, e * (y - .004), v * h]), np.array([a, e * (y + .004), v * h])
                if s % 2: A, B = A[[1, 0, 2]], B[[1, 0, 2]]
                p.cyl(A, B, .042 * (w + d) / 2 * (1 if pattern == 1 else .8), "gloss", light, 10)
    bow(p, (0, 0, h * 1.03 + .22 * .30 * (w + d)), .30 * (w + d) * .9, lint, R=np.array([[1.0, 0, 0], [0, 1, 0], [0, 0, 1]]))
    bow(p, (0, 0, h * 1.03 + .22 * .30 * (w + d)), .30 * (w + d) * .8, lint, R=np.array([[0.0, -1, 0], [1, 0, 0], [0, 0, 1]]))
    return p


def snowlump(p, lo, hi, seed=0, mat="dek", h=.10, n=14):
    """A cushion of snow on a flat top: rounded at its edges, a little uneven."""
    x0, x1, y0, y1, z = lo[0], hi[0], lo[1], hi[1], lo[2]
    r = rng(seed + 40)
    u = np.linspace(0, 1, n)
    X, Y = np.meshgrid(u, u, indexing="ij")
    edge = np.minimum(np.minimum(X, 1 - X) * (x1 - x0), np.minimum(Y, 1 - Y) * (y1 - y0))
    k = h * np.sqrt(np.clip(1 - (1 - np.clip(edge / (h * 1.2), 0, 1)) ** 2, 0, 1)) * (1 + .22 * np.sin(X * 7 + seed) * np.sin(Y * 5 + seed * 2)) + r.uniform(-.06, .06, X.shape) * h * (edge > .01)
    P = np.stack([x0 + (x1 - x0) * X, y0 + (y1 - y0) * Y, z + k], 2)
    n_ = np.cross(P[1, 0] - P[0, 0], P[0, 1] - P[0, 0])[2]
    p.sheet(P, mat, SNOW, flip=n_ < 0)
