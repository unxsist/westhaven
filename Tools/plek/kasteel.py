"""The castle in the bay: walls and towers, the gate with its drawbridge, the keep with the hall and the throne, the high tower with
the stair round it, the slide, the yard with its market. All measures come from burcht.py, which also writes the plan for the game."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *
import burcht as B

SAND, PALE, DUSK = "#ffffff", "#fff6e6", "#d8cdbc"
BLUE, RED, STARGOLD, DARKWOOD = "#2f5fa8", "#c8322c", "#f2c230", "#5b3d26"
NORTH = np.array([-1.0, 0, 0])                                 # the right hand of who comes from the gate
rng = np.random.default_rng(1200)


def mossy(c, m):
    """Colour with so much moss (alpha 1: none)."""
    v = rgb(c).copy()
    v[3] = 1 - m
    return v


def fijn(prof, moss, step=.42):
    """The same profile in small steps, so that the moss grows thinner upwards instead of ending in a line."""
    prof = np.asarray(prof, float)
    node = [moss[0]] + [(a + b) / 2 for a, b in zip(moss, moss[1:])] + [moss[-1]]
    pts, m = [prof[0]], []
    for i in range(len(prof) - 1):
        n = max(1, int(np.ceil(np.linalg.norm(prof[i + 1] - prof[i]) / step))) if max(node[i], node[i + 1]) > .02 else 1
        for k in range(n):
            pts.append(prof[i] + (prof[i + 1] - prof[i]) * (k + 1) / n)
            m.append(node[i] + (node[i + 1] - node[i]) * (k + .5) / n)
    return np.array(pts), m


def rond(p, prof, mat="steenrond", col=SAND, seg=48, at=(0, 0), span=5.2, turn=(0, 2 * PI), moss=None, tiles=None):
    """A lathe with a picture that runs round it once or more, without a seam."""
    prof = np.asarray(prof, float)
    if moss is not None:
        prof, moss = fijn(prof, moss)
    r = prof[:, 0].max()
    n = tiles or max(1, round((turn[1] - turn[0]) * r / span))
    a = np.linspace(turn[0], turn[1], seg + 1)
    L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(prof, axis=0), axis=1))])
    for i in range(len(prof) - 1):
        q = prof[i:i + 2]
        P = np.stack([at[0] + q[:, :1] * np.cos(a)[None], at[1] + q[:, :1] * np.sin(a)[None], np.broadcast_to(q[:, 1:], (2, seg + 1))], 2)
        U = np.stack(np.broadcast_arrays(n * (a[None] - turn[0]) / (turn[1] - turn[0]), -L[i:i + 2, None] / span), 2)
        N = None
        c = mossy(col, moss[i]) if moss is not None else col
        V = P.reshape(-1, 3)
        k = seg + 1
        j = np.arange(seg)
        T = np.concatenate([np.stack([j, j + 1, j + 1 + k], 1), np.stack([j, j + 1 + k, j + k], 1)])
        d = np.array([q[1, 1] - q[0, 1], -(q[1, 0] - q[0, 0])])
        d = d / max(1e-9, np.linalg.norm(d))
        n3 = np.stack([np.cos(a) * d[0], np.sin(a) * d[0], np.full(k, d[1])], 1)
        N = np.concatenate([n3, n3])[T]
        good = np.linalg.norm(np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]), axis=1) > 1e-9
        p.add(mat, V, T[good], N[good], U.reshape(-1, 2)[T][good], c)
    return p


def kring(p, at, r, n, w, d, z0, z1, mat, col, bevel=.04, start=0., skip=lambda a: False, lift=None):
    """n blocks round a circle, their faces outwards: w wide, from r to r+d."""
    a = start + np.arange(n) * 2 * PI / n
    a = np.array([x for x in a if not skip(math.degrees(x) % 360)])
    if len(a) == 0:
        return p
    q = Part().box(r, r + d, -w / 2, w / 2, z0, z1, mat, col, bevel)
    p.put(q, np.column_stack([np.full(len(a), at[0]), np.full(len(a), at[1]), np.zeros(len(a)) if lift is None else [lift(x) for x in a]]), a)
    return p


def reliëf(p, at, r, z0, z1, n, col="#f4ead8"):
    """Single stones that stand out a little from a round wall."""
    a, z = rng.uniform(0, 2 * PI, n), rng.uniform(z0, z1, n)
    w, h, d = rng.uniform(.35, .8, n), rng.uniform(.22, .4, n), rng.uniform(.04, .09, n)
    R = np.zeros((n, 3, 3))
    R[:, 0, 0], R[:, 0, 1], R[:, 1, 0], R[:, 1, 1], R[:, 2, 2] = np.cos(a), -np.sin(a), np.sin(a), np.cos(a), 1
    c = np.column_stack([at[0] + (r + d / 2 - .1) * np.cos(a), at[1] + (r + d / 2 - .1) * np.sin(a), z])
    b = np.column_stack([c[:, 0] - (d + .2) / 2, c[:, 0] + (d + .2) / 2, c[:, 1] - w / 2, c[:, 1] + w / 2, z - h / 2, z + h / 2])
    tint = np.array([rgb(tone(col, k)) for k in rng.uniform(.82, 1.08, n)])
    tint[:, 3] = 1
    p.boxes(b, "steenblok", tint, .03, R)
    return p


def spleet(p, at, r, a, z, h=1.5, lit=False):
    """A narrow window in a round wall."""
    q = Part()
    q.boxes([[r - .3, r + .10, -.42, -.17, z - h / 2 - .1, z + h / 2 + .1], [r - .3, r + .10, .17, .42, z - h / 2 - .1, z + h / 2 + .1]], "steenblok", PALE, .03)
    q.boxes([[r - .3, r + .13, -.5, .5, z + h / 2, z + h / 2 + .28], [r - .3, r + .16, -.52, .52, z - h / 2 - .26, z - h / 2]], "steenblok", PALE, .03)
    q.box(r - .25, r + .02, -.17, .17, z - h / 2, z + h / 2, "glowpaint" if lit else "paint", rgb("#ffcf7a", .8) if lit else "#17150f", 0)
    p.put(q, [(at[0], at[1], 0)], a)
    return p


def kegel(p, at, r, z, h, slot, col=WHITE, seg=40, vane=True):
    """A pointed roof of slates that flares out at the foot, with a golden ball on top."""
    t = np.linspace(0, 1, 9)
    prof = np.column_stack([r * ((1 - t) ** 1.12 * .82 + .18 * (1 - t) ** 5) + .05, z + h * (t ** .94)])
    rond(p, prof, slot, col, seg, at, 2.6, tiles=max(3, round(2 * PI * r / 3.1)))
    rond(p, [(r - .5, z - .05), (r + .05, z)], "plankdonker", WHITE, seg, at)
    rond(p, [(r + .05, z - .14), (r + .09, z + .02)], "goud", WHITE, seg, at)
    p.ball((at[0], at[1], z + h + .25), .3, "goud", WHITE, 16, 10)
    if vane:
        p.cyl((at[0], at[1], z + h), (at[0], at[1], z + h + 1.6), .05, "goud", WHITE, 8, r2=.02)
    return p


def toren(p, x, y, r, h, roof, foot=-2.8, high=None, ramps=True, lit=(0,)):
    """A round tower: a wide foot, bands, a gallery on brackets with battlements, a pointed roof."""
    at = (x, y)
    rond(p, [(r + .75, foot), (r + .55, .1), (r + .16, 2.6), (r, 3.0), (r, h - 1.3)], "steenrond", SAND, 56, at, moss=(1, .75, .12, .0))
    for z in (3.0, h * .55):
        rond(p, [(r, z - .02), (r + .17, z + .04), (r + .17, z + .3), (r, z + .42)], "steenblok", PALE, 56, at)
    reliëf(p, at, r, 3.6, h - 2, int(5 * r * h / 5.5))
    out = r + .72
    n = int(2 * PI * out / .95)
    kring(p, at, r - .1, n, .42, .55, h - 1.0, h - .55, "steenblok", PALE)
    kring(p, at, r - .1, n, .42, .82, h - .55, h - .1, "steenblok", PALE)
    rond(p, [(r - .1, h - .1), (out + .12, h - .1), (out + .12, h + .12), (out, h + .16), (out, h + 1.0), (out - .42, h + 1.0), (out - .42, h + .15), (0.01, h + .15)], "steenrond", PALE, 56, at)
    m = max(8, int(2 * PI * out / 1.9))
    kring(p, at, out - .42, m, 1.05, .42, h + 1.0, h + 1.75, "steen", SAND, .05)
    kring(p, at, out - .48, m, 1.17, .54, h + 1.75, h + 1.92, "steenblok", PALE, .05)
    if roof is not None:
        H = high or r * 2.1
        rond(p, [(r - .55, h), (r - .55, h + 2.3)], "steenrond", PALE, 48, at)
        for k in range(8):
            spleet(p, at, r - .55, k * PI / 4 + .2, h + 1.45, .8, k % 2 == 0)
        kegel(p, at, r + .55, h + 2.3, H, ("dak", "leien")[roof])
    for k in range(5):
        spleet(p, at, r, k * 2 * PI / 5 + r, 5 + (k * 2.7) % (h - 8), 1.5, k in lit)
    return p


def strook(p, x0, x1, prof, mat, col=SAND, moss=None):
    """A profile (y, z) drawn along x, seen from the left of its direction."""
    prof = np.asarray(prof, float)
    if moss is not None:
        prof, moss = fijn(prof, moss)
    for i in range(len(prof) - 1):
        (a, b), (c, d) = prof[i], prof[i + 1]
        n = max(1, int(round((x1 - x0) / 6)))
        xs = np.linspace(x0, x1, n + 1)
        P = np.array([[(x, a, b) for x in xs], [(x, c, d) for x in xs]])
        p.sheet(P, mat, mossy(col, moss[i]) if moss is not None else col, None, False, flip=False)
    return p


def muur(L, seed):
    """A piece of the wall, x 0..L, the outside at y -1.5."""
    r = np.random.default_rng(seed)
    p = Part()
    strook(p, 0, L, [(1.5, -.1), (1.5, 9.0)], "steen", SAND, (.1,))
    strook(p, 0, L, [(-1.5, 8.2), (-1.5, 3.0), (-1.95, .2), (-2.3, -2.8)], "steen", SAND, (.05, .45, 1))
    strook(p, 0, L, [(1.5, 9.0), (-1.7, 9.0)], "kei", PALE)
    n = int(L / .95)
    x = (np.arange(n) + .5) * L / n
    f = np.full(n, 1.0)
    p.boxes(np.column_stack([x - .2, x + .2, -1.95 * f, -1.4 * f, 8.2 * f, 8.62 * f]), "steenblok", PALE, .03)
    p.boxes(np.column_stack([x - .2, x + .2, -2.2 * f, -1.4 * f, 8.62 * f, 8.98 * f]), "steenblok", PALE, .03)
    p.box(0, L, -2.28, -1.4, 8.96, 9.14, "steenblok", PALE, .03)
    p.box(0, L, -2.2, -1.78, 9.1, 10.0, "steen", SAND, 0)
    m = max(2, int(round(L / 2.05)))
    x = (np.arange(m) + .5) * L / m
    f = np.full(m, 1.0)
    p.boxes(np.column_stack([x - .58, x + .58, -2.2 * f, -1.78 * f, 9.95 * f, 10.75 * f]), "steen", SAND, .04)
    p.boxes(np.column_stack([x - .65, x + .65, -2.27 * f, -1.71 * f, 10.75 * f, 10.93 * f]), "steenblok", PALE, .05)
    p.box(0, L, 1.18, 1.52, 8.95, 9.3, "steenblok", PALE, .04)
    p.box(0, L, -1.62, -1.45, 7.0, 7.22, "steenblok", PALE, .03)
    # buttresses, windows, loose stones
    for x in np.arange(L / max(1, round(L / 9)) / 2, L, L / max(1, round(L / 9))):
        p.boxes([[x - .75, x + .75, -2.5, -1.4, -2.8, 4.6], [x - .75, x + .75, -2.1, -1.4, 4.5, 6.5]], "steen", SAND, .06)
        p.boxes([[x - .85, x + .85, -2.62, -1.4, 4.5, 4.72], [x - .85, x + .85, -2.22, -1.4, 6.4, 6.62]], "steenblok", PALE, .05)
        for s in (-3, 3):
            if .8 < x + s < L - .8:
                q = Part()
                q.boxes([[-.42, -.17, -.1, .1, -.85, .85], [.17, .42, -.1, .1, -.85, .85], [-.5, .5, -.13, .1, .75, 1.05], [-.52, .52, -.16, .1, -1.05, -.75]], "steenblok", PALE, .03)
                q.box(-.17, .17, -.02, .1, -.75, .75, "paint", "#17150f", 0)
                p.put(q, [(x + s, -1.5, 5.0)])
    n = int(L * 2.4)
    for side, y in ((-1, -1.5), (1, 1.5)):
        x, z, w, h = r.uniform(.4, L - .4, n), r.uniform(3.2 if side < 0 else .4, 6.8 if side < 0 else 8.4, n), r.uniform(.35, .8, n), r.uniform(.22, .4, n)
        c = np.array([rgb(tone("#f4ead8", k)) for k in r.uniform(.8, 1.08, n)])
        c[:, 3] = 1
        p.boxes(np.column_stack([x - w / 2, x + w / 2, np.full(n, y - .07), np.full(n, y + .07), z - h / 2, z + h / 2]), "steenblok", c, .03)
    return p


def klimop(p, a, b, z0, z1, out, r, dens=1.0):
    """Ivy on a wall from a to b (x, y); `out`: the way the wall looks. Thick below, in tongues above."""
    a, b, out = np.asarray(a, float), np.asarray(b, float), np.asarray(out, float)
    L = np.linalg.norm(b - a)
    for k in range(int(L * 5 * dens)):
        u = r.uniform(0, 1)
        top = z0 + (z1 - z0) * (.35 + .65 * abs(math.sin(u * 7.3 + z1)) * (1 - (2 * u - 1) ** 4))
        q = a + (b - a) * u
        z = z0 + (top - z0) * r.uniform(0, 1) ** .8
        s = .5 + .3 * r.uniform()
        c = np.array([q[0] + out[0] * .06, q[1] + out[1] * .06, z])
        h = np.array([s if abs(out[1]) > .5 else .13, s if abs(out[0]) > .5 else .13, s * .8])
        groen(p, c - h, c + h, 9, r, .26, ("#2f6a24", "#4c8a30", "#6fae3c"))
    return p


def muren():
    p = Part()
    S = B.SIDE
    for (x, y), yaw, L, seed in (((-28.2, -S), 0, 18.6, 1), ((9.6, -S), 0, 18.6, 2), ((S, -28.2), PI / 2, 56.4, 3), ((28.2, S), PI, 56.4, 4), ((-S, 28.2), -PI / 2, 56.4, 5)):
        p.put(muur(L, seed), [(x, y, 0)], yaw)
    for x, y, r, h, roof in B.CORNERS:
        toren(p, x, y, r, h, roof, lit=(0, 3))
    r = np.random.default_rng(8)
    klimop(p, (-26, -34.65), (-14, -34.65), -.4, 6.5, (0, -1), r)
    klimop(p, (20, -34.65), (27.5, -34.65), -.4, 7.6, (0, -1), r)
    klimop(p, (34.65, -20), (34.65, -6), -.4, 6.8, (1, 0), r)
    klimop(p, (-34.65, 4), (-34.65, 18), -.4, 7.2, (-1, 0), r)
    klimop(p, (31.4, 8), (31.4, 24), 0, 7.0, (-1, 0), r)
    klimop(p, (-28, -31.4), (-20, -31.4), 0, 6.2, (0, 1), r)
    return p


def boogpunten(a, z, b, n=18):
    t = np.linspace(PI, 0, n + 1)
    return np.column_stack([a * np.cos(t), z + b * np.sin(t)])


def boogstenen(p, a, z, b, y0, y1, n=17, deep=.55, col=PALE, jamb=None):
    """The stones round an arch, the middle one bigger."""
    t = np.linspace(PI, 0, n + 1)
    for i in range(n):
        m = (t[i] + t[i + 1]) / 2
        x, zz = (a + deep / 2) * math.cos(m), z + (b + deep / 2) * math.sin(m)
        nrm = unit(np.array([math.cos(m) / a, 0, math.sin(m) / b]))
        tan = np.array([nrm[2], 0, -nrm[0]])
        w = math.hypot(a * math.sin(m), b * math.cos(m)) * PI / n * 1.12
        big = i == n // 2
        R = np.stack([tan, np.array([0, 1.0, 0]), nrm], 1)
        q = Part().box(-w / 2 * (1.15 if big else 1), w / 2 * (1.15 if big else 1), min(y0, y1) - .06 * big, max(y0, y1) + .06 * big, -deep / 2, deep / 2 * (1.7 if big else 1), "steenblok", tone(col, .9 + .12 * (i % 2)), .035)
        p.put(q, [(x, 0, zz)], R=R[None])
    if jamb is not None:
        k = max(2, int((z - jamb) / .6))
        for i in range(k):
            z0 = jamb + (z - jamb) * i / k
            w = .75 if i % 2 else .5
            for s in (-1, 1):
                p.box(s * a, s * (a + w), y0, y1, z0, z0 + (z - jamb) / k - .015, "steenblok", tone(col, .9 + .12 * ((i + (s > 0)) % 2)), .035)
    return p


def raamlicht(p, x, z, w, h, y, face, lit=.75, col="#ffcf7a"):
    """A pointed window with a stone frame in a wall across y; face -1: it looks north."""
    t = np.linspace(0, 1, 7)
    half = np.column_stack([w / 2 * np.cos(t * PI / 2) ** .8, h * .62 + h * .38 * np.sin(t * PI / 2)])
    o = np.vstack([[(-w / 2, 0), (w / 2, 0)], half, half[::-1] * [-1, 1]])
    keep = [0]
    for i in range(1, len(o)):
        if np.linalg.norm(o[i] - o[keep[-1]]) > 1e-3:
            keep.append(i)
    o = o[keep]
    q = Part()
    upright(q, o * [1.36, 1.14] + [0, -.18], [], .10, .3, "steenblok", PALE)
    upright(q, o, [], .13, .1, "glowpaint", rgb(col, lit))
    for dx in (-w / 6, w / 6):
        q.box(dx - .03, dx + .03, .12, .17, 0, h * .8, "paint", "#2a211a", 0)
    for k in range(1, 5):
        q.box(-w / 2, w / 2, .12, .165, h * k / 6 - .025, h * k / 6 + .025, "paint", "#2a211a", 0)
    p.put(q, [(x, y, z)], PI if face < 0 else 0)
    return p


def fakkel(p, at, yaw):
    q = Part()
    q.cyl((0, 0, -.5), (.42, 0, 0), .035, "paint", "#2b2724", 8)
    q.lathe([(.05, -.35), (.09, -.1), (.17, .05), (.17, .12), (.1, .12)], "plankdonker", WHITE, 12, (.42, 0, 0))
    q.lathe([(.14, .1), (.17, .22), (.10, .48), (.01, .74)], "vlam", rgb("#ffb040", .95), 12, (.42, 0, 0))
    p.put(q, [at], yaw)


def poort():
    """The gatehouse. The origin lies at (0, -34)."""
    p = Part()
    for s in (-1, 1):
        toren(p, s * B.GATE, 0, 3.0, 14, 1, high=8.0, lit=(1, 3))
    a, z, b = 3.7, 3.4, 2.9
    arch = boogpunten(a, z, b)
    outer = np.vstack([[(-4.9, -2.8), (-a, -2.8)], arch, [(a, -2.8), (4.9, -2.8), (4.9, 12.2), (-4.9, 12.2)]])
    upright(p, outer, [], 2.4, 4.8, "steen", SAND)
    boogstenen(p, a, z, b, -2.52, -2.3, 19, .62, jamb=.0)
    boogstenen(p, a, z, b, 2.3, 2.52, 19, .62, jamb=.0)
    for y0, y1, f in ((-2.85, -2.3, -1), (2.3, 2.85, 1)):
        p.box(-4.9, 4.9, y0, y1, 11.9, 12.2, "steenblok", PALE, .04)
        x = np.arange(-4.05, 4.2, .9)
        o = np.full(len(x), 1.0)
        p.boxes(np.column_stack([x - .2, x + .2, (y0 + .1) * o if f < 0 else 2.2 * o, -2.2 * o if f < 0 else (y1 - .1) * o, 11.35 * o, 11.95 * o]), "steenblok", PALE, .03)
        yy = (y0, y0 + .42) if f < 0 else (y1 - .42, y1)
        p.box(-4.9, 4.9, *yy, 12.2, 13.0, "steen", SAND, 0)
        x = np.arange(-4, 4.2, 2.0)
        o = np.full(len(x), 1.0)
        p.boxes(np.column_stack([x - .55, x + .55, yy[0] * o, yy[1] * o, 12.95 * o, 13.75 * o]), "steen", SAND, .04)
        p.boxes(np.column_stack([x - .62, x + .62, (yy[0] - .06) * o, (yy[1] + .06) * o, 13.75 * o, 13.93 * o]), "steenblok", PALE, .05)
    strook(p, -4.9, 4.9, [(2.4, 12.22), (-2.4, 12.22)], "kei", PALE)
    # the name in gold on a board of wood, with a crown above it
    p.box(-3.9, 3.9, -2.62, -2.42, 9.7, 11.2, "plankdonker", WHITE, .04)
    for q in ((-3.98, 3.98, 11.16, 11.3), (-3.98, 3.98, 9.6, 9.74)):
        p.box(q[0], q[1], -2.7, -2.42, q[2], q[3], "goud", WHITE, .03)
    words(p, "KASTEEL", 0, -2.63, 10.45, 1.25, "#ffd24a", .08, "glowpaint", .55, 7.1, right=NORTH)
    raamlicht(p, -2.0, 7.35, 1.0, 1.9, -2.42, -1)
    raamlicht(p, 2.0, 7.35, 1.0, 1.9, -2.42, -1)
    # the shield with the star
    sh = np.array([(-.85, 1.0), (-.85, .1), (-.62, -.55), (0, -1.15), (.62, -.55), (.85, .1), (.85, 1.0)])
    q = Part()
    upright(q, sh * 1.12, [], .02, .08, "goud", WHITE)
    upright(q, sh, [], .07, .06, "gloss", BLUE)
    upright(q, ster(.62), [], .13, .08, "goud", WHITE)
    p.put(q, [(0, -2.42, 8.35)], PI)
    for s in (-1, 1):
        fakkel(p, (s * 4.62, -2.6, 3.7), -PI / 2)
        fakkel(p, (s * 4.62, 2.6, 3.7), PI / 2)
        p.boxes([[s * 3.0 - .22, s * 3.0 + .22, -2.7, -2.3, 8.8, 9.2]], "paint", "#2b2724", .04)
    return p


def baanvlag(w=1.7, h=6.0, col=BLUE):
    """A long banner that hangs, one sheet, its middle at the top in the origin, seen from -y."""
    p = Part()
    u, v = np.linspace(-.5, .5, 9), np.linspace(0, 1, 25)
    X, V = np.meshgrid(u * w, v, indexing="ij")
    cut = np.maximum(0, V - .86) / .14
    Z = -V * h + cut * .14 * h * (1 - np.abs(X) / (w / 2)) * .8
    P = np.stack([X, np.zeros_like(X), Z], 2)
    U = np.stack([X / w + .5, V], 2)
    p.sheet(P, "banier", col, U, True)
    p.add("banier", np.column_stack([(s := ster(.52))[:, 0], np.full(10, -.03), s[:, 1] - h * .30]).tolist() + [(0, -.03, -h * .30)],
          [(i, (i + 1) % 10, 10) for i in range(10)], None, [[(.5, .3)] * 3] * 10, rgb(STARGOLD))
    p.cyl((-w / 2 - .15, 0, .05), (w / 2 + .15, 0, .05), .05, "goud", WHITE, 8)
    for s in (-1, 1):
        p.ball((s * (w / 2 + .18), 0, .05), .09, "goud", WHITE, 10, 6)
    return p


def hek():
    """The portcullis, its lower edge in the origin."""
    p = Part()
    x = np.arange(-3.6, 3.61, .6)
    f = np.ones(len(x))
    p.boxes(np.column_stack([x - .07, x + .07, -.07 * f, .07 * f, .35 * f, 6.8 * f]), "plankdonker", WHITE, .02)
    p.cyls(np.column_stack([x, 0 * f, .38 * f]), np.column_stack([x, 0 * f, 0 * f]), .09, "paint", "#33302d", 8, r2=.015)
    for z in np.arange(.6, 6.8, .75):
        p.box(-3.68, 3.68, -.1, .1, z - .06, z + .06, "paint", "#33302d", .015)
    return p


def klep():
    """The drawbridge: it turns round its origin at the gate and lies towards -y."""
    p = Part()
    n = 22
    for i in range(n):
        y = -.1 - i * 8.6 / n
        c = tone("#ffffff", .86 + .16 * ((i * 7) % 5) / 4)
        q = [(-3.2, y - 8.6 / n + .03, .06), (3.2, y - 8.6 / n + .03, .06), (3.2, y, .06), (-3.2, y, .06)]
        p.box(-3.2, 3.2, y - 8.6 / n + .02, y, -.12, .05, "plankdonker", c, .015)
        o = (i * .37) % 1
        p.add("plank", q, [(0, 1, 2), (0, 2, 3)], None, [[(o, 0), (o, 2.4), (o + .15, 2.4)], [(o, 0), (o + .15, 2.4), (o + .15, 0)]], c)
    for x in (-2.6, 0, 2.6):
        p.box(x - .16, x + .16, -8.7, 0, -.34, -.1, "plankdonker", WHITE, .02)
        p.box(x - .09, x + .09, -8.72, 0, .045, .085, "paint", "#3a3632", .01)
    p.box(-3.25, 3.25, -8.75, -8.58, -.34, .1, "paint", "#3a3632", .02)
    for s in (-1, 1):
        p.pipe([(s * 3.0 + .16 * math.cos(t), -8.3, .12 + .16 * math.sin(t)) for t in np.linspace(0, 2 * PI, 13)], .035, "paint", "#3a3632", 6)
    return p


def ketting():
    """A chain along +x, 10 metres."""
    p = Part()
    link = lambda flat: [((.14 * math.cos(t)), 0 if flat else .075 * math.sin(t), .075 * math.sin(t) if flat else 0) for t in np.linspace(0, 2 * PI, 11)[:-1]]
    for flat in (True, False):
        q = Part().pipe(link(flat), .026, "paint", "#4a4641", 5, loop=True)
        x = np.arange(0 if flat else .2, 10.01, .4)
        p.put(q, np.column_stack([x, 0 * x, 0 * x]))
    return p


def brug():
    """The stone bridge from the bank to where the drawbridge comes down."""
    p = Part()
    a, z, b = 2.7, -1.75, 1.35
    # the span goes along y: build it across x and turn it
    q = Part()
    arch = boogpunten(a, z, b)
    outer = np.vstack([[(-3.6, -2.8), (-a, -2.8)], arch, [(a, -2.8), (3.9, -2.8), (3.9, .04), (-3.6, .04)]])
    upright(q, outer, [], 3.7, 7.4, "steen", SAND)
    for y0, y1 in ((-3.78, -3.6), (3.6, 3.78)):
        boogstenen(q, a, z, b, y0, y1, 13, .4)
    p.put(q, [(0, -48.8, 0)], PI / 2)
    p.box(-3.2, 3.2, -52.8, -45.2, -.2, .06, "kei", PALE, 0)
    for s in (-1, 1):
        p.box(s * 3.2, s * 3.62, -52.6, -45.5, -.1, .82, "steen", SAND, 0)
        p.box(s * 3.14, s * 3.7, -52.7, -45.4, .8, .97, "steenblok", PALE, .05)
        for y in (-52.6, -45.6):
            p.box(s * 3.42 - .42, s * 3.42 + .42, y - .42, y + .42, -2.6, 1.35, "steen", SAND, .05)
            p.box(s * 3.42 - .5, s * 3.42 + .5, y - .5, y + .5, 1.35, 1.52, "steenblok", PALE, .05)
            p.ball((s * 3.42, y, 1.86), .36, "steenblok", PALE, 18, 12)
    return p


def ruit(p, pts, face, y, seed):
    """Coloured glass in a pointed window: many small panes, all with some light of their own."""


def glas(p, x, z, w, h, y, face, seed):
    r = np.random.default_rng(seed)
    q = Part()
    nx, nz = 5, 13
    cols = ["#d8342c", "#2f6fd0", "#f2c230", "#2e9e4c", "#8c3fb0", "#ff8a30", "#7cc8ee"]
    inside = lambda u, v: v < .62 or abs(u) < .5 * math.cos((v - .62) / .38 * PI / 2) ** .8
    for i in range(nx):
        for k in range(nz):
            u0, u1, v0, v1 = i / nx - .5, (i + 1) / nx - .5, k / nz, (k + 1) / nz
            if not inside((u0 + u1) / 2, (v0 + v1) / 2):
                continue
            c = cols[(abs(i - 2) * 2 + k + seed) % 7] if (i + k) % 2 else cols[(abs(i - 2) + k * 3 + seed) % 7]
            q.box(u0 * w + .025, u1 * w - .025, -.03, .03, v0 * h + .025, v1 * h - .025, "glowpaint", rgb(c, .62), 0)
    t = np.linspace(0, 1, 9)
    half = np.column_stack([w / 2 * np.cos(t * PI / 2) ** .8, h * .62 + h * .38 * np.sin(t * PI / 2)])
    line = np.vstack([[(w / 2, 0)], half, (half[::-1] * [-1, 1])[1:], [(-w / 2, 0)]])
    q.pipe([(a, 0, b) for a, b in line], .14, "steenblok", PALE, 8)
    q.box(-w / 2 - .3, w / 2 + .3, -.3, .3, -.3, 0, "steenblok", PALE, .05)
    upright(q, np.vstack([line, line[:1]])[:-1], [], .012, .02, "paint", "#1a1715")
    p.put(q, [(x, y, z)], face)
    return p


def burcht_():
    """The keep from outside: walls, buttresses, the portal, coloured windows, the flat roof with its edge and four little turrets."""
    p = Part()
    x0, x1, y0, y1, top = B.KEEP
    a, z, b = 3.0, 3.6, 3.0
    arch = boogpunten(a, z, b)
    outer = np.vstack([[(x0, -.5), (-a, -.5)], arch, [(a, -.5), (x1, -.5), (x1, 19.2), (x0, 19.2)]])
    upright(p, outer, [], y0 + 1.6, 1.6, "steen", SAND)
    for (xa, ya), (xb, yb) in (((x1, y0), (x1, y1)), ((x1, y1), (x0, y1)), ((x0, y1), (x0, y0))):
        n = 4
        for i in range(n):
            u, v = i / n, (i + 1) / n
            P = np.array([(xa + (xb - xa) * u, ya + (yb - ya) * u, -.5), (xa + (xb - xa) * v, ya + (yb - ya) * v, -.5), (xa + (xb - xa) * v, ya + (yb - ya) * v, 19.2), (xa + (xb - xa) * u, ya + (yb - ya) * u, 19.2)])
            p.add("steen", P, [(0, 1, 2), (0, 2, 3)], None, None, mossy(SAND, .08))
    c, m = (x0 + x1) / 2, (y0 + y1) / 2
    ring = lambda o, z0, z1, mat, col, bev=.05, t=.5: p.boxes([[x0 - o, x1 + o, y0 - o, y0 - o + t, z0, z1], [x0 - o, x1 + o, y1 + o - t, y1 + o, z0, z1], [x0 - o, x0 - o + t, y0, y1, z0, z1], [x1 + o - t, x1 + o, y0, y1, z0, z1]], mat, col, bev)
    # a foot (not in front of the door), bands, brackets, battlements
    for s in (-1, 1):
        p.box(s * 3.9, s * 11.3, y0 - .3, y0 + .1, -.5, 1.0, "steenblok", mossy(PALE, .3), .06)
    p.boxes([[x0 - .3, x1 + .3, y1 - .1, y1 + .3, -.5, 1.0], [x1 - .1, x1 + .3, y0, y1, -.5, 1.0], [x0 - .3, x0 + .1, y0, y1, -.5, 1.0]], "steenblok", mossy(PALE, .3), .06)
    ring(.16, 12.2, 12.55, "steenblok", PALE)
    n = 22
    for (ax, ay), (bx, by), yaw in (((x0, y0), (x1, y0), 0), ((x1, y0), (x1, y1), PI / 2), ((x1, y1), (x0, y1), PI), ((x0, y1), (x0, y0), -PI / 2)):
        q = Part().boxes([[-.2, .2, -.42, .1, 18.2, 18.75], [-.2, .2, -.66, .1, 18.75, 19.2]], "steenblok", PALE, .03)
        u = (np.arange(n) + .5) / n
        p.put(q, np.column_stack([ax + (bx - ax) * u, ay + (by - ay) * u, 0 * u]), yaw)
    ring(.78, 19.18, 19.4, "steenblok", PALE)
    p.plate(rect(x0 - .7, x1 + .7, y0 - .7, y1 + .7), (), 20.0, .7, "steen", SAND)
    p.plate(rect(x0 - .2, x1 + .2, y0 - .2, y1 + .2), (), 20.012, 0, "kei", PALE)
    gate = lambda x, y: x < x0 and 11.9 < y < 20.1
    for (ax, ay), (bx, by), yaw in (((x0 - .5, y0 - .5), (x1 + .5, y0 - .5), 0), ((x1 + .5, y0 - .5), (x1 + .5, y1 + .5), PI / 2), ((x1 + .5, y1 + .5), (x0 - .5, y1 + .5), PI), ((x0 - .5, y1 + .5), (x0 - .5, y0 - .5), -PI / 2)):
        L = 23
        for i in range(int(L / 1.0)):
            q = np.array([ax, ay]) + (np.array([bx, by]) - [ax, ay]) * (i + .5) / L
            if gate(q[0], q[1]):
                continue
            k = Part().box(-.5, .5, -.2, .22, 20, 20.85, "steen", SAND, 0)
            if i % 2 == 0:
                k.box(-.52, .52, -.2, .22, 20.8, 21.6, "steen", SAND, .04).box(-.6, .6, -.27, .29, 21.6, 21.78, "steenblok", PALE, .05)
            p.put(k, [(q[0], q[1], 0)], yaw)
    for y in (11.75, 20.25):
        p.box(x0 - .75, x0 - .2, y - .3, y + .3, 20, 21.9, "steenblok", PALE, .06)
        p.ball((x0 - .48, y, 22.2), .3, "goud", WHITE, 14, 9)
    # turrets on the corners
    for i, (x, y) in enumerate(((x0, y0), (x1, y0), (x1, y1), (x0, y1))):
        r = 2.0
        rond(p, [(.05, 13.2), (.6, 13.6), (1.1, 14.6), (r - .1, 15.6), (r, 16.0), (r, 23.4)], "steenrond", SAND, 32, (x, y), 4.2)
        for z in (16.0, 19.9):
            rond(p, [(r, z), (r + .14, z + .05), (r + .14, z + .25), (r, z + .32)], "steenblok", PALE, 32, (x, y))
        kring(p, (x, y), r - .1, 14, .3, .4, 23.0, 23.45, "steenblok", PALE)
        rond(p, [(r - .1, 23.42), (r + .36, 23.42), (r + .36, 23.7), (r - .2, 23.7)], "steenblok", PALE, 32, (x, y))
        kegel(p, (x, y), r + .42, 23.7, 5.4, "leien", WHITE, 32)
        for k in range(4):
            spleet(p, (x, y), r, k * PI / 2 + PI / 4, 21.6, 1.2, k % 2 == 0)
    # buttresses beside the portal and along the sides
    for x in (-8.4, -4.7, 4.7, 8.4):
        p.boxes([[x - .5, x + .5, y0 - .9, y0 + .1, -.5, 9.6], [x - .5, x + .5, y0 - .55, y0 + .1, 9.5, 14.4]], "steen", SAND, .06)
        p.boxes([[x - .6, x + .6, y0 - 1.02, y0 + .1, 9.5, 9.75], [x - .6, x + .6, y0 - .67, y0 + .1, 14.3, 14.55]], "steenblok", PALE, .05)
    for s in (-1, 1):
        for y in (6.0, 10.3, 14.9, 19.4, 22.6):
            if s < 0 and 10 < y < 20:
                continue
            X = x1 if s > 0 else x0
            p.boxes([[min(X, X + s * .9), max(X, X + s * .9), y - .5, y + .5, -.5, 9.6], [min(X, X + s * .55), max(X, X + s * .55), y - .5, y + .5, 9.5, 14.4]], "steen", SAND, .06)
            p.boxes([[min(X, X + s * 1.02), max(X, X + s * 1.02), y - .6, y + .6, 9.5, 9.75], [min(X, X + s * .67), max(X, X + s * .67), y - .6, y + .6, 14.3, 14.55]], "steenblok", PALE, .05)
    # the portal
    for k, d in enumerate((0, .28, .56)):
        boogstenen(p, a + d * .9, z, b + d * .9, y0 - .5 + k * .16 - .02, y0 + .1, 21, .5 - k * .06, tone(PALE, 1 - .05 * k), jamb=.45)
    p.boxes([[-5, 5, y0 - 2.8, y0 + .2, -.5, .15], [-5, 5, y0 - 1.6, y0 + .2, .1, .30]], "steenblok", PALE, .05)
    p.box(-3.6, 3.6, y0 - .55, y0 + 1.7, .2, .45, "steenblok", PALE, .04)
    # the big round window, the name of the hall, long banners
    q = Part()
    for i in range(12):
        t = i * PI / 6
        for r0, r1, col in ((.42, 1.0, "#f2c230" if i % 2 else "#d8342c"), (1.08, 1.75, "#2f6fd0" if i % 2 else "#7cc8ee")):
            o = np.array([(r * math.cos(u), r * math.sin(u)) for r, u in ((r0, t + .05), (r1, t + .035), (r1, t + PI / 12), (r1, t + PI / 6 - .035), (r0, t + PI / 6 - .05))])
            upright(q, o, [], .1, .06, "glowpaint", rgb(col, .62))
    upright(q, circle(0, 0, .36, 20), [], .12, .06, "glowpaint", rgb("#fff0b0", .7))
    upright(q, circle(0, 0, 1.85, 40), [], .06, .1, "paint", "#1a1715")
    q.pipe([(1.98 * math.cos(t), .1, 1.98 * math.sin(t)) for t in np.linspace(0, 2 * PI, 41)[:-1]], .2, "steenblok", PALE, 10, loop=True)
    p.put(q, [(0, y0, 10.1)], PI)
    for s in (-1, 1):
        raamlicht(p, s * 6.55, 4.0, 1.5, 4.4, y0 - .02, -1, .6)
        raamlicht(p, s * 6.55, 13.4, 1.1, 2.6, y0 - .02, -1, .6)
        raamlicht(p, s * 2.2, 14.2, 1.1, 2.6, y0 - .02, -1, .6)
        fakkel(p, (s * 4.7, y0 - .95, 3.4), -PI / 2)
        for y in (8.2, 12.6, 17.2, 21.0):
            if s < 0 and (y < 9 or 10 < y < 20):
                continue
            glas(p, (x1 if s > 0 else x0) + s * .06, 4.4, 1.7, 4.6, y, PI / 2, int(y) + s)
    for x in (-6, 0, 6):
        raamlicht(p, x, 5.0, 1.5, 4.0, y1 + .02, 1, .6)
        raamlicht(p, x, 13.4, 1.1, 2.6, y1 + .02, 1, .6)
    return p


def appel(p, at, r, col):
    p.ball(at, r, "gloss", col, 10, 7)


def harnas():
    """A suit of armour that holds a flag, looking along +x. No weapon in sight."""
    p = Part()
    c, d = "#c9d0d6", "#8d969e"
    p.box(-.42, .42, -.42, .42, 0, .22, "steenblok", PALE, .04)
    for s in (-1, 1):
        p.lathe([(.10, .22), (.085, .5), (.075, .66), (.11, .72), (.12, 1.05), (.10, 1.12)], "steel", c, 14, (0, s * .14, 0))
        ell(p, (.07, s * .14, .28), (.17, .085, .07), d, "steel")
        ell(p, (0, s * .34, 1.58), (.15, .13, .12), c, "steel")
        p.cyl((0, s * .37, 1.55), (.10, s * .40, 1.24), .062, "steel", d, 10)
        p.cyl((.10, s * .40, 1.24), (.34, s * .30, 1.22), .055, "steel", c, 10)
        ell(p, (.37, s * .29, 1.22), (.07, .06, .06), d, "steel")
    p.lathe([(.17, 1.05), (.22, 1.12), (.19, 1.22), (.25, 1.42), (.24, 1.56), (.12, 1.66), (.08, 1.70)], "steel", c, 20)
    p.lathe([(.09, 1.68), (.155, 1.74), (.165, 1.86), (.13, 1.98), (.01, 2.05)], "steel", c, 18)
    p.box(.10, .172, -.10, .10, 1.83, 1.865, "paint", "#15171a", 0)
    p.boxes([[.13, .18, y - .008, y + .008, 1.72, 1.80] for y in (-.05, 0, .05)], "paint", "#15171a", 0)
    groen(p, (-.08, -.05, 2.02), (.06, .05, 2.24), 30, np.random.default_rng(5), .16, ("#c8322c", "#e8473c"), .4)
    p.cyl((.37, -.29, .22), (.37, -.29, 3.1), .025, "plankdonker", WHITE, 8)
    p.ball((.37, -.29, 3.14), .06, "goud", WHITE, 10, 6)
    return p


def zaal():
    """The hall: tiles, a red carpet, pillars, beams, tables that are laid, and the throne. Its walls are what the keep has inside."""
    p = Part()
    x0, x1, y0, y1, _ = B.KEEP
    w, f, h = 1.6, B.HALL, B.CEIL
    X0, X1, Y0, Y1 = x0 + w, x1 - w, y0 + w, y1 - w
    # walls inside
    a, z, b = 3.0, 3.6, 3.0
    for A, C in (((X1, Y1), (X1, Y0)), ((X0, Y1), (X1, Y1)), ((X0, Y0), (X0, Y1))):
        A, C = np.array(A), np.array(C)
        P = np.array([(*A, f), (*C, f), (*C, h), (*A, h)])
        p.add("steen", P, [(0, 1, 2), (0, 2, 3)], None, None, rgb("#fff6ea"))
    outer = np.vstack([[(X0, f), (-a, f)], boogpunten(a, z, b), [(a, f), (X1, f), (X1, h), (X0, h)]])
    upright(p, outer, [], Y0 + .01, .02, "steen", "#fff6ea")
    boogstenen(p, a, z, b, Y0 - .05, Y0 + .18, 21, .5, jamb=f)
    # the floor
    nx, ny = 12, 12
    for c in (0, 1):
        cells = [[X0 + (X1 - X0) * i / nx + .012, X0 + (X1 - X0) * (i + 1) / nx - .012, Y0 + (Y1 - Y0) * j / ny + .012, Y0 + (Y1 - Y0) * (j + 1) / ny - .012, f - .1, f + .004] for i in range(nx) for j in range(ny) if (i + j) % 2 == c]
        p.boxes(cells, "stone", ("#d9c9a8", "#8f6f55")[c], .01)
    p.box(X0, X1, Y0, Y1, f - .2, f - .02, "paint", "#5a4a3c", 0)
    # steps under the throne, the carpet
    for x, y, zt in ((5.0, 17.9, .75), (4.4, 18.8, 1.05)):
        p.box(-x, x, y, Y1, f, zt, "steenblok", PALE, .04)
    for q in ((-1.35, 1.35, y0 - 1.0, 17.9, f + .004, f + .03), (-1.35, 1.35, 17.87, 18.8, .75, .78), (-1.35, 1.35, 18.77, 22.4, 1.05, 1.08), (-1.35, 1.35, 17.86, 17.9, f, .78), (-1.35, 1.35, 18.76, 18.8, .75, 1.08)):
        p.box(*q, "fabric", "#b51f22", 0)
        for s in (-1, 1):
            p.box(s * 1.2 - .06, s * 1.2 + .06, q[2] - .004, q[3], q[4], q[5] + .006, "fabric", "#e8b53a", 0)
    # pillars and the ceiling of wood
    for s in (-1, 1):
        for y in (8, 12.6, 17.2):
            rond(p, [(.62, f), (.62, f + .3), (.5, f + .5), (.42, f + .62), (.42, 8.6), (.5, 8.7), (.72, 9.2), (.72, 9.5)], "steenrond", PALE, 24, (s * 5.6, y), 2.6)
            for d, e in (((1, 0), 5.2), ((-1, 0), 3.4), ((0, 1), 2.3), ((0, -1), 2.3)):
                t = np.linspace(0, PI / 2, 9)
                path = [(s * 5.6 + s * d[0] * -e * (1 - math.cos(u)), y + d[1] * e * (1 - math.cos(u)), 9.4 + 2.2 * math.sin(u)) for u in t]
                p.sweep(path, rect(-.16, .16, -.22, .22), "plankdonker", WHITE, up=(0, 0, 1.0))
    p.box(X0, X1, Y0, Y1, h - .12, h - .02, "wood", "#7a5232", 0)
    for y in np.arange(5.6, 23, 1.53):
        p.box(X0, X1, y - .13, y + .13, h - .5, h - .1, "plankdonker", WHITE, .02)
    for x in (-5.6, 0, 5.6):
        p.box(x - .2, x + .2, Y0, Y1, h - .75, h - .3, "plankdonker", WHITE, .02)
    # windows, banners and shields
    for s in (-1, 1):
        X = X1 if s > 0 else X0
        for i, y in enumerate((8.2, 12.6, 17.2, 21.0)):
            glas(p, X - s * .04, 4.4, 1.7, 4.6, y, PI / 2, int(y) + s)
            q = Part()
            sh = np.array([(-.5, .6), (-.5, .05), (-.36, -.34), (0, -.68), (.36, -.34), (.5, .05), (.5, .6)])
            two = (RED, BLUE, "#2e7d46", "#e0a21c")[(i + (s > 0) * 2) % 4]
            upright(q, sh * 1.13, [], .03, .05, "goud", WHITE)
            upright(q, sh, [], .07, .05, "gloss", two)
            upright(q, [ster(.36), circle(0, 0, .3, 20), np.array([(-.5, .18), (.5, .18), (.5, -.12), (-.42, -.12)]) * .9, ster(.36, .5, 6)][i], [], .11, .05, "gloss", "#fff3d8")
            p.put(q, [(X, 10.4 if i % 2 else 10.4, 0)] if False else [(X - s * .02, y + 2.2, 3.4)], s * PI / 2)
        for y in (8, 12.6, 17.2):
            p.put(baanvlag(1.15, 3.6, (RED, BLUE)[int(y) % 2]), [(s * 5.0, y, 8.3)], s * PI / 2)
    # two long tables, laid for a feast
    r = np.random.default_rng(3)
    for s in (-1, 1):
        X = s * 7.8
        p.box(X - .78, X + .78, 7.0, 16.6, f + .80, f + .90, "wood", "#9a6638", .02)
        p.box(X - .42, X + .42, 6.96, 16.64, f + .895, f + .915, "fabric", "#f4efe2", 0)
        for y in (7.6, 11.8, 16.0):
            p.boxes([[X - .6, X + .6, y - .08, y + .08, f, f + .8]], "plankdonker", WHITE, .03)
        for e in (-1, 1):
            p.box(X + e * 1.22 - .19, X + e * 1.22 + .19, 7.2, 16.4, f + .42, f + .48, "wood", "#8a5a32", .02)
            for y in (7.7, 11.8, 15.9):
                p.box(X + e * 1.22 - .15, X + e * 1.22 + .15, y - .06, y + .06, f, f + .42, "plankdonker", WHITE, .02)
        for i, y in enumerate(np.arange(7.7, 16.4, 1.08)):
            zt = f + .915
            k = (i + (s > 0) * 3) % 5
            if k == 0:                                    # a cake with candles
                p.lathe([(.32, zt), (.32, zt + .16), (.23, zt + .17), (.23, zt + .30), (.01, zt + .31)], "gloss", "#ff9fc0", 24, (X, y, 0))
                p.lathe([(.36, zt), (.37, zt + .02), (.01, zt + .02)], "gloss", WHITE, 24, (X, y, 0))
                for t in np.arange(7) * 2 * PI / 7:
                    appel(p, (X + .27 * math.cos(t), y + .27 * math.sin(t), zt + .2), .035, "#e8202c")
                for t in np.arange(5) * 2 * PI / 5:
                    p.cyl((X + .13 * math.cos(t), y + .13 * math.sin(t), zt + .3), (X + .13 * math.cos(t), y + .13 * math.sin(t), zt + .42), .012, "gloss", "#7cc8ee", 6)
                    ell(p, (X + .13 * math.cos(t), y + .13 * math.sin(t), zt + .45), (.014, .014, .03), rgb("#ffcf60", .95), "glowpaint", 6, 4)
            elif k in (1, 3):                             # a bowl of fruit
                p.lathe([(.12, zt), (.10, zt + .05), (.28, zt + .12), (.30, zt + .15), (.26, zt + .14), (.01, zt + .07)], "goud", WHITE, 20, (X, y, 0))
                for j in range(12):
                    t, q = r.uniform(0, 2 * PI), r.uniform(0, .18)
                    appel(p, (X + q * math.cos(t), y + q * math.sin(t), zt + .19 + (.18 - q) * .6), .062, ("#d8281f", "#f29a1a", "#7fb52c", "#f2d21a")[j % 4])
            elif k == 2:                                  # bread
                for j in range(3):
                    ell(p, (X + (j - 1) * .17, y + (j % 2) * .06, zt + .08), (.15, .28, .09), "#c98a3c", "paint", 12, 8)
            else:                                         # a candlestick
                p.lathe([(.12, zt), (.03, zt + .05), (.03, zt + .3), (.1, zt + .33), (.01, zt + .34)], "goud", WHITE, 14, (X, y, 0))
                p.cyl((X, y, zt + .33), (X, y, zt + .52), .028, "gloss", "#fff6e0", 8)
                ell(p, (X, y, zt + .57), (.022, .022, .05), rgb("#ffcf60", .95), "glowpaint", 8, 5)
            for e in (-1, 1):
                p.lathe([(.15, zt), (.17, zt + .02), (.01, zt + .015)], "goud", "#f4e2b0", 16, (X + e * .56, y + .1, 0))
                p.lathe([(.05, zt), (.015, zt + .02), (.015, zt + .08), (.05, zt + .12), (.055, zt + .2), (.04, zt + .19), (.01, zt + .13)], "goud", WHITE, 12, (X + e * .45, y + .42, 0))
    # two crowns of light
    for y in (8.5, 15.5):
        p.pipe([(1.5 * math.cos(t), y + 1.5 * math.sin(t), 7.6) for t in np.linspace(0, 2 * PI, 33)[:-1]], .09, "plankdonker", WHITE, 8, loop=True)
        for t in np.arange(3) * 2 * PI / 3:
            p.cyl((1.5 * math.cos(t), y + 1.5 * math.sin(t), 7.65), (0, y, 10.2), .025, "paint", "#2b2724", 6)
        p.cyl((0, y, 10.2), (0, y, h - .3), .03, "paint", "#2b2724", 6)
        for t in np.arange(10) * 2 * PI / 10:
            c = (1.5 * math.cos(t), y + 1.5 * math.sin(t))
            p.cyl((*c, 7.68), (*c, 7.98), .045, "gloss", "#fff6e0", 8)
            ell(p, (*c, 8.07), (.04, .04, .09), rgb("#ffcf60", .98), "glowpaint", 8, 6)
    # the throne
    q = Part()
    q.box(-.95, .95, -.35, .75, 0, .16, "steenblok", PALE, .04)
    q.boxes([[-.72, .72, -.30, .55, .16, .58]], "goud", WHITE, .05)
    q.box(-.62, .62, -.36, .45, .55, .72, "fabric", "#b51f22", .06)
    back = np.array([(-.8, .16), (.8, .16), (.8, 2.5), (.62, 2.75), (.35, 2.85), (0, 3.25), (-.35, 2.85), (-.62, 2.75), (-.8, 2.5)])
    upright(q, back, [], .78, .26, "goud", WHITE)
    upright(q, back * [.78, .86] + [0, .2], [], .53, .06, "fabric", "#b51f22")
    n = Part()
    upright(n, ster(.26), [], .05, .05, "goud", WHITE)
    q.put(n, [(0, .46, 2.35)], PI)
    for s in (-1, 1):
        q.box(s * .72 - .13, s * .72 + .13, -.42, .5, .95, 1.09, "goud", WHITE, .05)
        q.cyl((s * .72, -.34, .16), (s * .72, -.34, .98), .09, "goud", WHITE, 14)
        q.ball((s * .72, -.42, 1.08), .16, "goud", WHITE, 16, 10)
        q.ball((s * .8, .64, 2.64), .15, "gloss", "#c8322c", 16, 10)
        q.ball((s * .4, .64, 2.98), .10, "gloss", "#2f6fd0", 14, 9)
    q.ball((0, .64, 3.4), .16, "gloss", "#2e9e4c", 16, 10)
    p.put(q, [(0, 22.45, 1.05)])
    for s in (-1, 1):
        c = (s * 2.6, 22.3)
        p.lathe([(.3, 1.05), (.08, 1.15), (.045, 1.3), (.045, 2.7), (.16, 2.8), (.01, 2.82)], "goud", WHITE, 16, (*c, 0))
        for t in np.arange(5) * 2 * PI / 5:
            e = (c[0] + .32 * math.cos(t), c[1] + .32 * math.sin(t))
            p.pipe([(*c, 2.5), (c[0] + .2 * math.cos(t), c[1] + .2 * math.sin(t), 2.42), (*e, 2.7)], .02, "goud", WHITE, 6)
            p.cyl((*e, 2.7), (*e, 2.95), .03, "gloss", "#fff6e0", 8)
            ell(p, (*e, 3.03), (.028, .028, .07), rgb("#ffcf60", .98), "glowpaint", 8, 5)
        p.put(baanvlag(1.7, 6.2, (RED, BLUE)[s > 0]), [(s * 3.6, Y1 - .2, 9.8)])
        # an open chest full of gold beside it
        for y, yaw in ((6.4, -s * PI / 2), (10.3, -s * PI / 2), (14.9, -s * PI / 2)):
            p.put(harnas(), [(s * 3.9, y, f)], PI if s > 0 else 0)
    # the doors, folded back against the wall
    for s in (-1, 1):
        t = np.linspace(0, PI / 2, 9)
        o = np.vstack([[(0, 0), (2.9, 0)], np.column_stack([2.9 * np.cos(t), 3.15 + 2.9 * np.sin(t)])])
        q = Part()
        upright(q, o, [], .08, .16, "plankdonker", WHITE)
        for k in range(5):
            q.box(.05 + k * .57, .05 + k * .57 + .54, .075, .11, .05, 3.2, "wood", "#8a5a32", .01)
        for zz in (.7, 2.9):
            q.box(0, 2.6, .10, .15, zz - .08, zz + .08, "paint", "#33302d", .015)
        p.put(q, [(s * 3.12, Y0 + .1, f)], s * PI / 2 if s > 0 else PI / 2)
    return p


def hoog():
    """The high tower with the stair that winds round it. The origin is its foot."""
    p = Part()
    tx, ty, r, top = B.TOWER
    seg = 72
    rond(p, [(r + .5, -.4), (r + .3, .6), (r, 1.8), (r, top - 1.0)], "steenrond", SAND, seg, (0, 0), moss=(.7, .4, .03))
    reliëf(p, (0, 0), r, 2, top - 2, 210)
    height = lambda a: B.rise(math.degrees(a))
    # the steps, each a block with a rounded front
    n = 178
    a = np.linspace(0, math.radians(606), n + 1)
    I, O = r - .1, B.OUT + .06
    flat = [(math.radians(B.DOOR0), math.radians(B.DOOR1)), (math.radians(585), 9)]
    for i in range(n):
        u, v = a[i], a[i + 1]
        z = height((u + v) / 2) + .035
        low = height(u) - .5
        t = np.linspace(u, v + .012, 3)
        c, s = np.cos(t), np.sin(t)
        P = np.array([[(I * c[k], I * s[k], z), (O * c[k], O * s[k], z)] for k in range(3)])
        U = np.array([[(I * t[k] / 3.6, I / 3.6), (I * t[k] / 3.6, O / 3.6)] for k in range(3)])
        p.sheet(P, "steentrap", tone(PALE, .92 + .1 * ((i * 5) % 3) / 2), U, False, flip=False)
        q = np.array([(I * c[0], I * s[0], low), (O * c[0], O * s[0], low), (O * c[0], O * s[0], z), (I * c[0], I * s[0], z)])
        p.add("steentrap", q, [(0, 2, 1), (0, 3, 2)], None, None, rgb(tone(PALE, .86)))
    # what carries it, and the wall on the outside
    m = 150
    a = np.linspace(0, math.radians(606), m + 1)
    z = np.array([height(x) for x in a])
    ring = lambda R, dz: np.column_stack([R * np.cos(a), R * np.sin(a), z + dz])
    def band(R0, d0, R1, d1, mat, col, flip, own=True):
        A, C = ring(R0, d0), ring(R1, d1)
        w = math.hypot(R1 - R0, d1 - d0)
        U = np.stack([np.column_stack([a * max(R0, R1) / 5.2, np.zeros(m + 1)]), np.column_stack([a * max(R0, R1) / 5.2, np.full(m + 1, -w / 5.2)])])
        p.sheet(np.stack([A, C]), mat, col, U, True, flip=flip)
    band(I, -1.0, O + .3, -.75, "steenrond", tone(SAND, .85), False)
    inside = lambda x: any(q0 < x < q1 for q0, q1 in ((math.radians(B.DOOR0) + .02, math.radians(B.DOOR1) - .02),)) or x > math.radians(603)
    W0, W1 = B.OUT + .02, B.OUT + .36
    k0 = [i for i in range(m) if not inside((a[i] + a[i + 1]) / 2)]
    runs, cur = [], [k0[0]]
    for i in k0[1:]:
        if i != cur[-1] + 1:
            runs.append(cur)
            cur = []
        cur.append(i)
    runs.append(cur)
    full = (a, z)
    for run in runs:
        a, z = full[0][run[0]:run[-1] + 2], full[1][run[0]:run[-1] + 2]
        m = len(a) - 1
        band(W1, -.75, W1, .95, "steenrond", SAND, False)
        band(W0, 0, W0, .95, "steentrap", tone(PALE, .9), True)
        band(W1 + .07, .93, W1 + .07, 1.10, "steenblok", PALE, False)
        band(W0 - .07, .93, W0 - .07, 1.10, "steenblok", PALE, True)
        band(W0 - .07, 1.10, W1 + .07, 1.10, "steenblok", PALE, True)
        band(W0 - .07, .93, W1 + .07, .93, "steenblok", PALE, False)
        for e in (0, -1):
            c, s = math.cos(a[e]), math.sin(a[e])
            R = (W0 + W1) / 2
            q = Part().box(-.3, .3, -.3, .3, -.75, 1.35, "steenblok", PALE, .05).box(-.37, .37, -.37, .37, 1.35, 1.5, "steenblok", PALE, .05).ball((0, 0, 1.75), .28, "goud", WHITE, 16, 10)
            if run[0] or e:
                p.put(q, [(R * c, R * s, z[e])], a[e])
    a, z = full
    m = len(a) - 1
    # the edge where it lies open: a stone kerb
    for u in np.arange(math.radians(B.DOOR0), math.radians(B.DOOR1), .09):
        p.put(Part().box(B.OUT - .3, B.OUT + .36, -.36, .36, -.75, .035, "steenblok", PALE, .03), [(0, 0, 20)], u)
    # brackets under the stair
    for u in np.arange(math.radians(30), math.radians(606), math.radians(11)):
        h = height(u)
        q = Part()
        q.boxes([[r - .2, O + .15, -.24, .24, h - 1.35, h - .85], [r - .2, r + 1.9, -.22, .22, h - 1.9, h - 1.3], [r - .2, r + .8, -.2, .2, h - 2.5, h - 1.85]], "steenblok", PALE, .05)
        p.put(q, [(0, 0, 0)], u)
    # the straight flight beside the keep, on a solid foot
    x = B.MID
    y0, y1 = 5.6 - ty, 0
    n = 26
    f = lambda y: .06 + 3.94 * (y - y0) / (y1 - y0)
    for i in range(n):
        ya, yb = y0 + (y1 - y0) * i / n, y0 + (y1 - y0) * (i + 1) / n
        p.box(x - 1.56, x + 1.56, ya, yb + .05, -.4, f((ya + yb) / 2) + .035, "steentreden", PALE, .0)
        p.box(x - 1.56, x + 1.56, ya - .03, ya + .07, f((ya + yb) / 2) - .05, f((ya + yb) / 2) + .037, "steentreden", tone(PALE, .92), .01)
    for s in (-1, 1):
        A, C = x + s * 1.48, x + s * 1.78
        A, C = min(A, C), max(A, C)
        for q0, q1, d0, d1, mat in ((A, C, -9, .95, "steen"), (A - .07, C + .07, .93, 1.1, "steenblok")):
            V = [(xx, y, (-.4 if d0 < -5 else f(y) + d0) if k == 0 else f(y) + d1) for y in (y0 + .3, y1) for k in (0, 1) for xx in (q0, q1)]
            p.add(mat, V, [(0, 2, 3), (0, 3, 1), (4, 7, 6), (4, 5, 7), (0, 6, 2), (0, 4, 6), (1, 3, 7), (1, 7, 5), (2, 6, 7), (2, 7, 3), (0, 1, 5), (0, 5, 4)], None, None, rgb(PALE if mat == "steenblok" else SAND))
    # an arch over its foot with a golden star: this is the way up
    for s in (-1, 1):
        p.box(x + s * 1.75 - .34, x + s * 1.75 + .34, y0 - .2, y0 + .5, -.4, 3.3, "steen", SAND, .05)
        p.box(x + s * 1.75 - .42, x + s * 1.75 + .42, y0 - .28, y0 + .58, 3.3, 3.5, "steenblok", PALE, .05)
        fakkel(p, (x + s * 1.75, y0 - .25, 2.3), -PI / 2)
    q = Part()
    boogstenen(q, 1.42, 3.5, 1.3, y0 - .15, y0 + .45, 13, .55)
    st = Part()
    upright(st, ster(.62), [], .12, .16, "goud", WHITE)
    q.put(st, [(0, y0 - .2, 5.75)], PI)
    p.put(q, [(x, 0, 0)])
    # the landing to the roof
    p.box(20 - 13.3, 20 - 10.6, -4.0, 4.0, 19.3, 20.012, "steenblok", PALE, .03)
    # ---- the top
    arc = [(7.2 * math.cos(math.radians(t)), 7.2 * math.sin(math.radians(t))) for t in range(-66, 169, 6)]
    end = math.radians(246)
    o = np.array(arc + [(5.1 * math.cos(math.radians(t)), 5.1 * math.sin(math.radians(t))) for t in range(168, 247, 6)] + [(-4.35, -7.45), (-4.35, -8.4), (3.2, -8.4)])
    p.plate(o, (), top + .012, 0, "kei", PALE)
    p.plate(o, (), top + .005, .9, "steen", PALE)
    kring(p, (0, 0), r - .1, 40, .44, 1.5, top - 1.5, top - .85, "steenblok", PALE, skip=lambda d: 160 < d < 250)
    kring(p, (0, 0), r - .1, 40, .44, .9, top - 2.1, top - 1.45, "steenblok", PALE, skip=lambda d: 100 < d < 250)
    p.boxes([[-4.2, 3.1, -8.3, -4.5, top - 1.5, top - .85]], "steenblok", PALE, .05)
    p.boxes([[x - .22, x + .22, -7.4, -3.9, top - 2.3, top - 1.45] for x in (-2.6, -1.1, .4, 1.9)], "steenblok", PALE, .05)
    gap = lambda d: abs(((d + 180) % 360) - 180 - 36) < 9 or 168 < d < 291
    kring(p, (0, 0), 6.8, 46, .97, .42, top, top + .95, "steen", SAND, 0, skip=gap)
    kring(p, (0, 0), 6.8, 23, 1.05, .42, top + .9, top + 1.65, "steen", SAND, .04, skip=gap)
    kring(p, (0, 0), 6.74, 23, 1.18, .54, top + 1.65, top + 1.83, "steenblok", PALE, .05, skip=gap)
    p.box(-4.6, 3.3, -8.62, -8.2, top - .3, top + .95, "steen", SAND, 0)
    p.box(2.9, 3.32, -8.6, -6.4, top - .3, top + .95, "steen", SAND, 0)
    for x_ in (-4.1, -2.1, -.1, 1.9):
        p.box(x_ - .52, x_ + .52, -8.62, -8.2, top + .9, top + 1.65, "steen", SAND, .04).box(x_ - .6, x_ + .6, -8.68, -8.14, top + 1.65, top + 1.83, "steenblok", PALE, .05)
    # the foot of the flagpole, the pole with a golden ball, and a looking glass on the wall
    p.lathe([(.8, top), (.8, top + .25), (.55, top + .3), (.5, top + .75), (.62, top + .82), (.62, top + .95), (.01, top + .95)], "steenblok", PALE, 8)
    p.cyl((0, 0, top + .9), (0, 0, top + 10.4), .09, "paint", "#f3f4f2", 14, r2=.055)
    p.ball((0, 0, top + 10.55), .24, "goud", WHITE, 18, 12)
    t = math.radians(-34)
    c = np.array([5.6 * math.cos(t), 5.6 * math.sin(t), top])
    d = np.array([math.cos(t), math.sin(t), .05])
    for k in range(3):
        w = t + k * 2 * PI / 3 + .5
        p.cyl(c + [0, 0, 1.15], c + [.42 * math.cos(w), .42 * math.sin(w), 0], .03, "plankdonker", WHITE, 8)
    p.cyl(c + [0, 0, 1.28] - d * .5, c + [0, 0, 1.28] + d * .15, .055, "goud", WHITE, 16)
    p.cyl(c + [0, 0, 1.28] + d * .12, c + [0, 0, 1.28] + d * .6, .08, "gloss", "#2f5fa8", 16)
    for k in range(9):
        spleet(p, (0, 0), r, k * 1.91 + .5, 4.5 + k * 2.75, 1.5, k % 2 == 0)
    return p


def glijbaan():
    """The slide: a smooth trough of red and yellow on wooden posts, from the tower to the moat."""
    p = Part()
    q = np.array(B.smooth(B.SLIDE, 7))
    d = unit(np.gradient(q, axis=0))
    side = unit(np.column_stack([-d[:, 1], d[:, 0], 0 * d[:, 0]]))
    bend = np.gradient(np.unwrap(np.arctan2(d[:, 1], d[:, 0]))) / np.maximum(.2, np.linalg.norm(np.gradient(q, axis=0), axis=1))
    k = np.ones(9) / 9
    lean = np.convolve(np.pad(np.clip(bend * 3.2, -.6, .6), 4, mode="edge"), k, "valid")
    up = unit(np.cross(d, side) * 1.0)
    up = np.where(up[:, 2:] < 0, -up, up)
    # in a bend the outside comes up
    c, s = np.cos(lean)[:, None], np.sin(lean)[:, None]
    S, U = side * c - up * s, up * c + side * s
    # the trough: the inside, the round rims, the outside
    t = np.linspace(-1.18, 1.18, 15)
    R = .86
    inn = np.column_stack([R * np.sin(t), R * (1 - np.cos(t)) - .06])
    ring = lambda pr: q[:, None] + S[:, None] * pr[None, :, :1] + U[:, None] * pr[None, :, 1:]
    n = len(q)
    a, b = ring(inn), ring(np.column_stack([(R + .09) * np.sin(t), R - (R + .09) * np.cos(t) - .06]))
    stripe = np.array([rgb("#ffd23f") if abs(x) < .42 else rgb("#ff7a2a") for x in (t[1:] + t[:-1]) / 2])
    col = np.broadcast_to(stripe[None], (n - 1, len(t) - 1, 4)).copy()
    p.sheet(a, "gloss", col, None, True, flip=False)
    p.sheet(b, "gloss", "#d8322c", None, True, flip=True)
    for e in (0, -1):
        path = (a[:, e] + b[:, e]) / 2
        p.pipe(path, .085, "gloss", "#fff3d8", 10)
    for e in (0, -1):
        r = np.vstack([a[e], b[e][::-1]])
        m = len(t)
        V = r
        T = [(i, i + 1, 2 * m - 2 - i) for i in range(m - 1)] + [(i, 2 * m - 2 - i, 2 * m - 1 - i) for i in range(m - 1)]
        T = np.array(T)
        p.add("gloss", V, T if e == 0 else T[:, ::-1], None, None, rgb("#d8322c"))
    # hoops under it and posts to what stands below
    L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))])
    for at in np.arange(5, L[-1] - 3, 7.2):
        i = int(np.searchsorted(L, at))
        x, y, z = q[i]
        if z > 26 and x > -12:
            base = 20
        elif B.KEEP[0] < x < B.KEEP[1] and B.KEEP[2] < y < B.KEEP[3]:
            base = 20
        elif abs(abs(x) - 33) < 2 or max(abs(x), abs(y)) < 31.5:
            base = 9 if abs(abs(x) - 33) < 2 else 0
        else:
            base = -2.2
        for s_ in (-1, 1):
            f = q[i] + S[i] * s_ * .72 + U[i] * .05
            g = np.array([x + S[i][0] * s_ * (1.0 + .05 * (z - base)), y + S[i][1] * s_ * (1.0 + .05 * (z - base)), base])
            p.cyl(g, f, .13, "plankdonker", WHITE, 10, r2=.10)
        for h in np.arange(base + 2.2, z - 1.6, 4.4):
            w = lambda hh: 1.0 + .05 * (z - hh)
            for s_ in (-1, 1):
                p.cyl((x + S[i][0] * s_ * w(h), y + S[i][1] * s_ * w(h), h), (x - S[i][0] * s_ * w(h + 2.4), y - S[i][1] * s_ * w(h + 2.4), min(z - .6, h + 2.4)), .055, "plankdonker", WHITE, 7)
        p.pipe(q[i] + S[i] * np.linspace(-.86, .86, 9)[:, None] + U[i] * (R - np.sqrt(np.maximum(0, (R + .13) ** 2 - np.linspace(-.86, .86, 9)[:, None] ** 2)) - .06), .06, "plankdonker", WHITE, 7)
    # the way in: two posts with a star
    i = 1
    for s_ in (-1, 1):
        c = q[0] + S[0] * s_ * 1.05
        p.cyl((c[0], c[1], 30), (c[0], c[1], 33), .09, "gloss", "#d8322c", 12)
        p.ball((c[0], c[1], 33.1), .17, "goud", WHITE, 14, 9)
    A, C = q[0] + S[0] * 1.05, q[0] - S[0] * 1.05
    t = np.linspace(0, 1, 13)[:, None]
    p.pipe(np.column_stack([(A + (C - A) * t)[:, :2], 32.7 + .8 * np.sin(PI * t[:, 0])]), .08, "gloss", "#ffd23f", 10)
    return p


def kraam(kind):
    """A market stall: the seller stands at -x, who buys comes from +x. 3.8 long along y, the counter in the middle."""
    p = Part()
    a, b = [("#d8322c", "#fff3d8"), ("#2f6fd0", "#fff3d8"), ("#2e9e4c", "#fff3d8"), ("#f29a1a", "#fff3d8")][kind]
    r = np.random.default_rng(kind)
    p.box(-1.1, .9, -1.85, 1.85, .86, .95, "wood", "#a87444", .02)
    for i in range(14):
        y = -1.82 + i * .265
        p.box(.80, .87, y, y + .24, .02, .86, "wood", tone("#96633a", .85 + .25 * r.uniform()), .015)
    for x in (-1.15, 1.35):
        for y in (-1.85, 1.85):
            p.cyl((x, y, 0), (x, y, 2.55 if x > 0 else 3.0), .055, "plankdonker", WHITE, 8)
    n = 10
    for i in range(n):
        y0, y1 = -2.1 + 4.2 * i / n, -2.1 + 4.2 * (i + 1) / n
        t = np.linspace(0, 1, 7)
        X, Z = -1.35 + 3.1 * t, 3.05 - .55 * t - .22 * np.sin(PI * t)
        P = np.array([[(X[k], y0, Z[k]) for k in range(7)], [(X[k], y1, Z[k]) for k in range(7)]])
        p.sheet(P, "fabric", (a, b)[i % 2], None, True, two=True, flip=False)
        e = [(1.75, y0, 2.5), (1.75, y1, 2.5), (1.77, y1, 2.28), (1.78, (y0 + y1) / 2, 2.18), (1.77, y0, 2.28)]
        T = [(0, 1, 2), (0, 2, 3), (0, 3, 4)]
        p.add("fabric", e, T, None, None, rgb((a, b)[i % 2]))
        p.add("fabric", e, [t_[::-1] for t_ in T], None, None, rgb((a, b)[i % 2]))
    # what is for sale: in crates on the counter, leaning to the buyer
    for i in range(4):
        y = -1.35 + i * .9
        p.boxes([[-.45, .72, y - .4, y + .4, .95, .99], [-.45, -.41, y - .4, y + .4, .95, 1.2], [.68, .72, y - .4, y + .4, .95, 1.08], [-.45, .72, y - .4, y - .37, .95, 1.12], [-.45, .72, y + .37, y + .4, .95, 1.12]], "wood", "#c49a62", .008)
        if kind == 0:
            c = ("#d8281f", "#f29a1a", "#7fb52c", "#f2d21a")[i]
            for u in range(7):
                for v in range(5):
                    p.ball((-.34 + u * .155, y - .30 + v * .15, 1.07 + .02 * ((u + v) % 2)), .078, "gloss", tone(c, r.uniform(.88, 1.1)), 8, 6)
        elif kind == 1:
            if i % 2:
                for u in range(3):
                    voetbal(p, (-.2 + u * .32, y + (u % 2) * .1, 1.13), .15, 14, 8) if i == 1 else ell(p, (-.2 + u * .32, y, 1.12), (.14, .14, .14), ("#ff5f8f", "#2f9fe0", "#ffd23f")[u])
            else:
                for u in range(3):
                    x = -.25 + u * .36
                    ell(p, (x, y, 1.10), (.12, .10, .13), ("#b07a44", "#e8b06a", "#8a5a3a")[u], "fabric", 12, 8)
                    ell(p, (x, y, 1.28), (.09, .09, .085), ("#b07a44", "#e8b06a", "#8a5a3a")[u], "fabric", 12, 8)
                    for s in (-1, 1):
                        ell(p, (x, y + s * .07, 1.35), (.03, .035, .035), ("#b07a44", "#e8b06a", "#8a5a3a")[u], "fabric", 8, 6)
                        ell(p, (x + .08, y + s * .032, 1.30), (.012, .012, .012), "#17191c", "gloss", 6, 4)
        elif kind == 2:
            for u in range(16):
                x, v = r.uniform(-.35, .6), r.uniform(-.3, .3)
                groen(p, (x - .1, y + v - .1, 1.0), (x + .1, y + v + .1, 1.25), 10, r, .14)
            bloesem(p, (-.38, y - .32, 1.15), (.62, y + .32, 1.38), 60, r, (("#ff5f8f", "#ffffff"), ("#ffd23f", "#ff8a30"), ("#8c5fd0", "#c89aee"), ("#e8362f", "#ff9a9a"))[i], 1.4)
        else:
            for u in range(4):
                for v in range(2):
                    ell(p, (-.25 + u * .26, y - .17 + v * .34, 1.08), (.12, .17, .08), tone("#c98a3c", r.uniform(.85, 1.15)), "paint", 12, 8)
    if kind == 1:                                              # balloons
        for i in range(9):
            c = ("#e8202c", "#2f9fe0", "#ffd23f", "#2eae5c", "#ff5f8f", "#8c5fd0")[i % 6]
            at = np.array([-.6 + r.uniform(-.5, .5), 1.75 + r.uniform(-.55, .55), 3.9 + r.uniform(-.4, .6)])
            ell(p, at, (.24, .24, .29), c, "gloss", 16, 10)
            p.cyl(at - [0, 0, .28], (-.6, 1.8, 1.0), .006, "paint", "#e8ecee", 3)
    return p


def put_():
    """The well: a round wall, a little roof of slates, a bucket on a rope."""
    p = Part()
    rond(p, [(1.55, 0), (1.5, .85), (1.62, .88), (1.62, 1.05), (1.15, 1.05), (1.15, .3)], "steenrond", PALE, 32, (0, 0), 3.0, moss=(.5, .2, .1, .1, .6))
    p.plate(circle(0, 0, 1.2, 32), (), .45, 0, "gloss", rgb("#2b7f9e"))
    for s in (-1, 1):
        p.box(s * 1.38 - .1, s * 1.38 + .1, -.1, .1, .9, 3.0, "plankdonker", WHITE, .02)
    p.cyl((-1.5, 0, 2.35), (1.5, 0, 2.35), .11, "plankdonker", WHITE, 12)
    for s in (-1, 1):
        P = np.array([[(-1.9, s * 1.35, 2.75), (1.9, s * 1.35, 2.75)], [(-1.9, 0, 3.85), (1.9, 0, 3.85)]])
        U = np.array([[(0, 0), (1.5, 0)], [(0, .7), (1.5, .7)]])
        p.sheet(P, "dak", WHITE, U, False, flip=s > 0)
        p.sheet(P - [0, 0, .07], "plankdonker", WHITE, None, False, flip=s < 0)
        p.boxes([[-1.95, -1.83, min(0, s * 1.4), max(0, s * 1.4), 2.66, 2.70]], "plankdonker", WHITE, 0)
    for s in (-1, 1):
        V = [(s * 1.8, -1.3, 2.75), (s * 1.8, 1.3, 2.75), (s * 1.8, 0, 3.8)]
        p.add("wood", V, [(0, 1, 2)] if s > 0 else [(0, 2, 1)], None, None, rgb("#9a6638"))
        p.add("wood", [(v[0] - s * .04, v[1], v[2]) for v in V], [(0, 2, 1)] if s > 0 else [(0, 1, 2)], None, None, rgb("#9a6638"))
    p.cyl((0, 0, 2.3), (0, 0, 1.5), .02, "touw", WHITE, 6)
    p.lathe([(.16, 1.12), (.21, 1.5), (.19, 1.5), (.145, 1.16), (.01, 1.16)], "wood", "#a87444", 16)
    for z in (1.2, 1.42):
        p.lathe([(.18, z), (.21, z + .01), (.21, z + .05), (.18, z + .06)], "paint", "#33302d", 16)
    return p


def ton(p, x, y, z=0, s=1.0, col="#a87444"):
    q = Part()
    q.lathe([(.30, 0), (.36, .25), (.38, .48), (.36, .71), (.30, .96), (.27, .96), (.27, .92), (.01, .92)], "wood", col, 20)
    for h in (.12, .33, .62, .82):
        r = .30 + .08 * math.sin(PI * h / .96)
        q.lathe([(r, h), (r + .018, h + .005), (r + .018, h + .06), (r, h + .065)], "paint", "#3a3632", 20)
    p.put(q, [(x, y, z)], x * 3.1, s)


def lantaarn(p, x, y):
    p.cyl((x, y, 0), (x, y, 2.9), .07, "plankdonker", WHITE, 10)
    p.box(x - .22, x + .22, y - .22, y + .22, 0, .3, "steenblok", PALE, .04)
    p.box(x - .16, x + .16, y - .16, y + .16, 2.9, 3.3, "lamp", rgb("#ffd890"), .02)
    p.boxes([[x + a * .16 - .02, x + a * .16 + .02, y + b * .16 - .02, y + b * .16 + .02, 2.88, 3.34] for a in (-1, 1) for b in (-1, 1)], "paint", "#2b2724", 0)
    p.lathe([(.27, 3.32), (.04, 3.55), (.01, 3.62)], "paint", "#2b2724", 4, (x, y, 0))


def boom(p, x, y, h, r, fruit, seed):
    q = np.random.default_rng(seed)
    p.sweep(curve([(x, y, -.1), (x + .08, y, h * .25), (x - .05, y + .06, h * .5)], 8), circle(0, 0, .24, 10), "bark", "#8a6a4a", scale=np.linspace(1.2, .7, 9))
    for k in range(5):
        a = k * 1.26 + seed
        p.pipe([(x, y, h * .45), (x + .5 * r * math.cos(a), y + .5 * r * math.sin(a), h * .62), (x + .8 * r * math.cos(a), y + .8 * r * math.sin(a), h * .74)], .08, "bark", "#8a6a4a", 6)
        c = np.array([x + .62 * r * math.cos(a), y + .62 * r * math.sin(a), h * .74])
        groen(p, c - [r * .62, r * .62, r * .5], c + [r * .62, r * .62, r * .55], 420, q, .30, ("#3f8a2c", "#5ca838", "#86c048"))
    groen(p, (x - r * .7, y - r * .7, h * .66), (x + r * .7, y + r * .7, h * 1.02), 620, q, .30, ("#4a962f", "#6cb63e", "#96cc52"))
    if fruit:
        t = unit(q.normal(size=(46, 3)))
        for v in t:
            appel(p, (x + v[0] * r * .98, y + v[1] * r * .98, h * .80 + v[2] * h * .2), .1, fruit)


def plein():
    """The yard: cobbles with a road of big stones from the gate to the door, grass with fruit trees, the market, the well."""
    p = Part()
    e = 31.6
    lawns = [(14.6, 30.4, 7.6, 30.2, 1.6), (-30.2, -23.8, -29.8, -11.5, 1.2)]
    holes = [rrect(a, b, c, d, r, 6) for a, b, c, d, r in lawns]
    path = rect(-3.4, 3.4, -36.4, .25)
    p.plate(np.array([(-e, -e), (-4.4, -e), (-4.4, -36.4), (4.4, -36.4), (4.4, -e), (e, -e), (e, e), (-e, e)]), holes + [path], .055, 0, "kei", PALE)
    p.plate(path, (), .058, 0, "steenblok", "#fff3e2")
    for s in (-1, 1):
        p.box(s * 3.4 - .14, s * 3.4 + .14, -36.4, .2, -.1, .1, "steenblok", PALE, .03)
    r = np.random.default_rng(12)
    for h, (a, b, c, d, q) in zip(holes, lawns):
        p.plate(h, (), .09, 0, "turf", "#8fc04a")
        o = np.vstack([h, h[:1]])
        p.sweep([(x, y, .08) for x, y in h], rect(-.14, .14, -.12, .08), "steenblok", PALE, loop=True)
    # roses and lavender along the edges of the grass
    for a, b, c, d, cols in ((15.2, 16.2, 9.5, 28.5, ("#e8362f", "#ff5f8f", "#ffffff")), (-24.9, -24.1, -28.5, -13, ("#8c5fd0", "#c89aee", "#ff9fc0"))):
        for y in np.arange(c, d, 1.15):
            groen(p, (a, y - .5, .05), (b, y + .5, .62), 70, r, .19)
            bloesem(p, (a, y - .5, .45), (b, y + .5, .74), 26, r, cols, 1.5)
    boom(p, 20.5, 13.0, 5.6, 2.5, "#d8281f", 1)
    boom(p, 26.0, 20.5, 6.2, 2.8, "#d8281f", 2)
    boom(p, 20.0, 26.5, 5.4, 2.4, "#f29a1a", 3)
    boom(p, -27.2, -15.5, 5.8, 2.3, "#f29a1a", 4)
    for x, y, yaw in ((23.4, 14.8, 2.6), (-22.6, -20, 0.), (13.6, 12, 0.)):
        p.put(bench(2.2), [(x, y, .06)], yaw)
    # the market
    for y, k in ((-22.0, 0), (-14.6, 1), (-7.2, 2)):
        p.put(kraam(k), [(26.3, y, .06)], PI)
    p.put(kraam(3), [(10.3, -26.9, .06)], PI / 2)
    for x, y in ((28.9, -18.3), (29.6, -17.7), (28.8, -10.9), (6.6, -28.6), (29.5, -3.6), (29.0, -2.9)):
        ton(p, x, y, .06)
    p.put(put_(), [(-14, -10, .06)])
    for x, y in ((-5.4, -26), (5.4, -26), (-5.4, -10.5), (5.4, -10.5), (22, -26), (22, -2.5), (-20, -26), (13, 5), (13, 27)):
        lantaarn(p, x, y)
    # flags on lines across the yard
    cols = ("#e8362f", "#ffd23f", "#2f9fe0", "#ffffff", "#2eae5c")
    for a, b in (((-5.4, -26, 3.3), (-31, -20, 7.5)), ((5.4, -26, 3.3), (31, -24, 7.6)), ((5.4, -10.5, 3.3), (22, -2.5, 3.3)), ((22, -26, 3.3), (31, -10, 7.4))):
        bunting(p, a, b, .9, cols, .7, (.42, .5))
    # hay and a cart
    for x, y, z, w in ((-28.6, -26.5, .09, .2), (-27.2, -27.6, .09, .9), (-28, -27, .8, .5)):
        q = Part().box(-.6, .6, -.42, .42, 0, .72, "paint", "#e2bf62", .08)
        for k in range(60):
            a = r.uniform(-1, 1, 3) * [.6, .42, .36] + [0, 0, .36]
            q.cyl(a, a + r.normal(size=3) * .12, .008, "paint", tone("#f2d684", r.uniform(.8, 1.1)), 3)
        q.boxes([[-.61, .61, y_ - .02, y_ + .02, -.0, .73] for y_ in (-.2, .2)], "touw", WHITE, .01)
        p.put(q, [(x, y, z)], w)
    return p


def water():
    """The water of the moat: a ring, fine enough to move."""
    p = Part()
    a, b = 33.6, 49.4
    xs = np.unique(np.r_[np.linspace(-b, -a, 9), np.linspace(-a, a, 34), np.linspace(a, b, 9)])
    X, Y = np.meshgrid(xs, xs, indexing="ij")
    P = np.stack([X, Y, np.zeros_like(X)], 2).reshape(-1, 3)
    n = len(xs)
    T = []
    for i in range(n - 1):
        for j in range(n - 1):
            m = max(abs(xs[i] + xs[i + 1]) / 2, abs(xs[j] + xs[j + 1]) / 2)
            if m < a:
                continue
            q = [i * n + j, (i + 1) * n + j, (i + 1) * n + j + 1, i * n + j + 1]
            T += [(q[0], q[1], q[2]), (q[0], q[2], q[3])]
    T = np.array(T)
    p.add("water", P, T, np.broadcast_to([0, 0, 1.0], (len(T), 3, 3)), P[:, :2][T] / 4, WHITE)
    return p


def oever():
    """What grows in and beside the moat: water lilies, reeds, stones on the bank."""
    p = Part()
    r = np.random.default_rng(77)
    lev = B.LEVEL
    clear = lambda x, y: abs(x) < 6 and y < 0 or (y < -35 and -34 < x < -12)
    n = 0
    while n < 150:
        s, u, q = r.integers(0, 4), r.uniform(-44, 44), r.uniform(37.5, 46.5)
        x, y = [(u, -q), (q, u), (u, q), (-q, u)][s]
        if clear(x, y) or math.sin(x * .21 + 1) + math.sin(y * .17) < .2:
            continue
        n += 1
        R = r.uniform(.25, .55)
        t = np.linspace(.18, 2 * PI - .18, 14) + r.uniform(0, 6)
        V = np.vstack([[(x, y, lev + .03)], np.column_stack([x + R * np.cos(t), y + R * np.sin(t), np.full(14, lev + .035 + r.uniform(0, .01))])])
        p.add("gloss", V, [(0, i, i + 1) for i in range(1, 14)], None, None, rgb(tone("#4f9a3a", r.uniform(.8, 1.15))))
        if n % 5 == 0:
            for ring_, m, c in ((.17, 8, "#ffb3cf"), (.11, 6, "#ffd9e8")):
                for i in range(m):
                    a = i * 2 * PI / m
                    d = np.array([math.cos(a), math.sin(a), 0])
                    e = np.array([-d[1], d[0], 0])
                    c0 = np.array([x, y, lev + .05])
                    p.add("leaf", [c0, c0 + d * ring_ * .55 + e * .05 + [0, 0, .06], c0 + d * ring_ + [0, 0, .13], c0 + d * ring_ * .55 - e * .05 + [0, 0, .06]], [(0, 1, 2), (0, 2, 3)], None, None, rgb(c))
            p.ball((x, y, lev + .1), .04, "paint", "#ffd23f", 8, 5)
    n = 0
    while n < 130:
        s, u, q = r.integers(0, 4), r.uniform(-49, 49), r.uniform(46.4, 48.9)
        x, y = [(u, -q), (q, u), (u, q), (-q, u)][s]
        if abs(x) < 6 and y < 0 or math.sin(x * .13 + 2) + math.sin(y * .11 + 1) < .1:
            continue
        n += 1
        z = -2.1 + .382 * (q - 44.5)
        for i in range(9):
            a, h = r.uniform(0, 2 * PI), r.uniform(1.1, 2.0)
            c0 = np.array([x + r.normal() * .22, y + r.normal() * .22, z - .1])
            d = np.array([math.cos(a), math.sin(a), 0])
            e = np.array([-d[1], d[0], 0]) * .035
            tip = c0 + d * h * .22 + [0, 0, h]
            mid = c0 + d * h * .05 + [0, 0, h * .6]
            p.add("leaf", [c0 - e, c0 + e, mid + e * .8, mid - e * .8, tip], [(0, 1, 2), (0, 2, 3), (3, 2, 4)], None, None, rgb(tone("#6a9a3a", r.uniform(.75, 1.2))))
            if i % 4 == 0:
                p.cyl(tip - d * h * .1 + [0, 0, -.05], tip - d * h * .1 + [0, 0, .2], .035, "paint", "#6b4426", 7)
    n = 0
    while n < 110:
        s, u, q = r.integers(0, 4), r.uniform(-50, 50), r.uniform(47.6, 50.6)
        x, y = [(u, -q), (q, u), (u, q), (-q, u)][s]
        if abs(x) < 4.4 and y < 0:
            continue
        n += 1
        k = r.uniform(.16, .42)
        ell(p, (x, y, -2.1 + .382 * (min(q, 50) - 44.5) + k * .2), (k * r.uniform(.9, 1.5), k * r.uniform(.8, 1.2), k * .7), tone("#a8a294", r.uniform(.75, 1.1)), "rock", 10, 7, rotz(r.uniform(0, 6)))
    return p


def grootvlag():
    """The flag he hoists: royal blue with a golden star and golden edges, one sheet, its upper corner at the pole in the origin.
    The outline of the star is cut into the sheet, so that the cloth waves as one piece and the points of the star stay sharp."""
    from mathutils import Vector
    from mathutils.geometry import delaunay_2d_cdt
    p = Part()
    w, h, n, m, e = 4.2, 2.7, 60, 38, .17
    s = np.asarray(ster(.85))[:, :2] + [w / 2, -h / 2]
    rim = np.vstack([s[i] + (s[(i + 1) % len(s)] - s[i]) * np.linspace(0, 1, 9)[:-1, None] for i in range(len(s))])
    zs = np.unique(np.round(np.concatenate([-np.linspace(0, h, m + 1), [-e, -h + e]]), 4))
    grid = np.array([(x, z) for x in np.linspace(0, w, n + 1) for z in zs])
    grid = grid[np.min(np.hypot(grid[:, None, 0] - rim[None, :, 0], grid[:, None, 1] - rim[None, :, 1]), 1) > .022]
    pts = np.vstack([rim, grid])
    k = len(rim)
    V, _, T, *_ = delaunay_2d_cdt([Vector(q) for q in pts], [(i, (i + 1) % k) for i in range(k)], [], 0, 1e-6)
    V, T = np.array([tuple(q) for q in V]), np.array([t for t in T if len(t) == 3])
    mid = V[T].mean(1)
    inside = np.zeros(len(T), bool)
    for i in range(len(s)):
        (x0, z0), (x1, z1) = s[i], s[(i + 1) % len(s)]
        inside ^= ((z0 > mid[:, 1]) != (z1 > mid[:, 1])) & (mid[:, 0] < (x1 - x0) * (mid[:, 1] - z0) / (z1 - z0 + 1e-12) + x0)
    gold = inside | (mid[:, 1] > -e) | (mid[:, 1] < -h + e)
    T3 = np.column_stack([V[:, 0], np.zeros(len(V)), V[:, 1]])
    d = np.cross(T3[T[:, 1]] - T3[T[:, 0]], T3[T[:, 2]] - T3[T[:, 0]])[:, 1]
    T = np.where((d > 0)[:, None], T[:, ::-1], T)                       # every triangle looks towards -y
    uv = np.column_stack([V[:, 0] / w, -V[:, 1] / h])
    for on, col in ((gold, STARGOLD), (~gold, BLUE)):
        p.add("vlagdoek", T3, T[on], np.tile([0., -1., 0.], (int(on.sum()), 3, 1)), uv[T[on]], rgb(col))
    return p


def kroon():
    """A crown, for who sits on the throne."""
    p = Part()
    p.lathe([(.135, 0), (.14, .05), (.13, .055), (.125, 0)], "goud", WHITE, 24)
    n = 6
    for i in range(n):
        a0, a1, a = (i - .5) * 2 * PI / n, (i + .5) * 2 * PI / n, i * 2 * PI / n
        f = lambda t, r, z: (r * math.cos(t), r * math.sin(t), z)
        for s in (1, -1):
            r = .135 if s > 0 else .128
            V = [f(a0, r, .04), f(a, r + .0, .04), f(a1, r, .04), f(a, r + .022, .155), f(a0, r + .004, .075), f(a1, r + .004, .075)]
            T = [(0, 1, 4), (1, 3, 4), (1, 2, 5), (1, 5, 3)]
            p.add("goud", V, T if s > 0 else [t[::-1] for t in T], None, None, rgb(WHITE))
        p.ball(f(a, .158, .165), .018, "goud", WHITE, 10, 7)
        p.ball(f(a, .142, .03), .014, "gloss", ("#e8202c", "#2f6fd0")[i % 2], 8, 6)
    return p


LOOSE = ("KBanier", "KVlag", "KWater", "KZaal", "KOever", "KPlein", "KMuren", "KPoort", "KBurcht", "KHoog", "KKroon", "KHek")


def alle(parts):
    make = dict(KMuren=muren, KPoort=poort, KBurcht=burcht_, KZaal=zaal, KHoog=hoog, KGlij=glijbaan, KPlein=plein, KBrug=brug, KKlep=klep, KHek=hek, KKetting=ketting,
                KBanier=baanvlag, KWater=water, KOever=oever, KVlag=grootvlag, KKroon=kroon)
    for name, f in make.items():
        if WANT and name not in WANT:
            continue
        parts[name] = f()


WANT = [a for a in sys.argv[sys.argv.index("--") + 1:] if a.startswith("K") and ":" not in a] if "--" in sys.argv else []
if __name__ == "__main__":
    parts = Parts()
    alle(parts)
    export(parts, "--kijk" not in sys.argv, LOOSE)
