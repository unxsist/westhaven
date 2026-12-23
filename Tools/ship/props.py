"""Things that stand in more than one place: palms, loungers, parasols, railings, planters, lights, arrows.
Everything looks along +x at yaw 0."""
import functools
import math
from pathlib import Path
import numpy as np
from kit import *
import atlas

WOOD, TEAKC, STEELC = "#f3cf9b", "#f0cd98", "#dfe5e8"
CHEER = ["#fbc41a", "#f2f5f6", "#35b6d4", "#f4703c", "#e8468f", "#57b947"]
_plants = None


def curve(q, n):
    """A smooth line through a few points."""
    q = np.asarray(q, float)
    p = np.vstack([q[:1] * 2 - q[1:2], q, q[-1:] * 2 - q[-2:-1]])
    m = max(1, int(round(n / (len(q) - 1))))
    out = []
    for i in range(1, len(p) - 2):
        a, b, c, d = p[i - 1:i + 3]
        for k in range(m):
            t = k / m
            out.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    out.append(q[-1])
    return np.array(out)


def tone(c, k, glow=0.):
    """A colour, lighter or darker."""
    v = rgb(c, glow).copy()
    v[:3] = np.clip(v[:3] * k, 0, 1)
    return v


# ---------------------------------------------------------------- plants
@functools.lru_cache(None)
def plant(kind, i=0):
    """One of the photographed plants, standing in the origin."""
    global _plants
    if _plants is None:
        _plants = np.load(Path(__file__).resolve().parent / "plants.npz")
    d = _plants
    P, N, U, T = (d["%s%d_%s" % (kind, i, s)] for s in "PNUT")
    p = Part()
    if kind == "pachira":
        P = P - [0, 0, .22]
    p.add("flora", P, T, N[T], U[T], rgb("#ffffff"))
    return p


@functools.lru_cache(None)
def light_plant(kind, i, want=900):
    """The same plant with about `want` triangles."""
    import bpy
    p = plant(kind, i)
    n = p.tris()
    if n < want * 1.1:
        return p
    P, T, N, U, C = p.mats["flora"][0]
    me = bpy.data.meshes.new("plant")
    me.from_pydata(P.tolist(), [], T.tolist())
    uv = me.uv_layers.new(name="uv")
    uv.data.foreach_set("uv", np.asarray(U, F).reshape(-1))
    ob = bpy.data.objects.new("plant", me)
    bpy.context.scene.collection.objects.link(ob)
    m = ob.modifiers.new("d", "DECIMATE")
    m.ratio = want / n
    ev = ob.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()
    ev.calc_loop_triangles()
    k = len(ev.loop_triangles)
    V, L_, T2 = np.empty(len(ev.vertices) * 3, F), np.empty(k * 3, np.int32), np.empty(k * 3, np.int32)
    ev.vertices.foreach_get("co", V)
    ev.loop_triangles.foreach_get("loops", L_)
    ev.loop_triangles.foreach_get("vertices", T2)
    W = np.empty(len(ev.loops) * 2, F)
    ev.uv_layers[0].data.foreach_get("uv", W)
    V, T2 = V.reshape(-1, 3), T2.reshape(-1, 3)
    q = Part()
    q.add("flora", V, T2, vertex_normals(V, T2)[T2], W.reshape(-1, 2)[L_].reshape(-1, 3, 2), rgb("#ffffff"))
    bpy.data.objects.remove(ob)
    return q


LEAN = dict(fern=((2, 1.65), (3, 1.7)), calathea=((1, 1.0), (4, 1.8), (3, 2.1)), anthurium=((4, 1.6), (5, 1.6)), pachira=((1, 1.5),))


def greenery(t, at, rng, kinds=("fern", "calathea", "fern", "anthurium"), size=1.6, spread=.3, fine=False, want=900):
    """A handful of plants around every point; outside they are the ones with few triangles."""
    for a in at:
        for j, k in enumerate(kinds):
            i = int(rng.integers(0, dict(fern=3, calathea=3, anthurium=4, pachira=2)[k])) + (2 if k == "anthurium" else 0)
            w = rng.uniform(0, 2 * PI)
            r = spread * (j / max(1, len(kinds) - 1)) ** .5
            s = size * rng.uniform(.85, 1.2) * (1.5 if k == "anthurium" else 1.0)
            if not fine:
                i, f = LEAN[k][int(rng.integers(0, len(LEAN[k])))]
                s = size * rng.uniform(.85, 1.2) * f
            c = rng.uniform(1.15, 1.5)
            t.put(plant(k, min(i, 5)) if fine else light_plant(k, i, want), [np.asarray(a, float) + [r * math.cos(w), r * math.sin(w), 0]], rng.uniform(0, 2 * PI), s, tint={"flora": [[c, c * 1.04, c * .9]]})


@functools.lru_cache(None)
def palm(h=4.6, seed=0, fronds=17, lights=True, length=2.5):
    rng = np.random.default_rng(100 + seed)
    p = Part()
    a = rng.uniform(0, 2 * PI)
    lean = rng.uniform(.15, .5)
    path = curve([(0, 0, 0), (lean * .25 * math.cos(a), lean * .25 * math.sin(a), h * .35), (lean * .7 * math.cos(a), lean * .7 * math.sin(a), h * .72),
                  (lean * math.cos(a), lean * math.sin(a), h)], 18)
    n = len(path)
    sc = np.array([1.45 - .5 * min(1, i / 4) - .25 * i / n + (.06 if i % 2 else 0) for i in range(n)])
    an = np.arange(11) / 11 * 2 * PI
    p.sweep(path, np.stack([np.cos(an), np.sin(an)], 1) * .16, "bark", "#d9cdbb", scale=sc, hard=80, uv=True)
    top = path[-1]
    p.ball(top + [0, 0, .05], .26, "bark", "#7f8a4d", 10, 6)
    for k in range(4):
        b = rng.uniform(0, 2 * PI)
        p.ball(top + [.24 * math.cos(b), .24 * math.sin(b), -.14], .11, "paint", "#6d4a2a", 8, 6)
    P, T, C = [], [], []
    for f in range(fronds):
        az = f * 2.39996 + rng.uniform(-.2, .2)
        e0 = 1.25 - 1.35 * (f / fronds) + rng.uniform(-.1, .1)
        Lf = length * rng.uniform(.85, 1.1)
        droop = rng.uniform(.75, 1.1) + .35 * f / fronds
        s = np.linspace(0, 1, 9)
        hor = np.array([math.cos(az), math.sin(az), 0])
        side = np.array([-math.sin(az), math.cos(az), 0])
        ang = e0 - droop * 1.35 * s
        dl = Lf / 8
        rr = np.concatenate([[0], np.cumsum(np.cos((ang[1:] + ang[:-1]) / 2) * dl)])
        zz = np.concatenate([[0], np.cumsum(np.sin((ang[1:] + ang[:-1]) / 2) * dl)])
        spine = top + [0, 0, .12] + hor * rr[:, None] + np.array([0, 0, 1.0]) * zz[:, None]
        p.sweep(spine, np.array([(-.024, .004), (0, -.022), (.024, .004)]), "leaf", "#8f9f4a", scale=np.linspace(1.3, .25, 9), caps=False)
        g = rng.uniform(.82, 1.12)
        nl = 14
        for i in range(nl):
            t = .10 + .90 * i / (nl - 1)
            u = t * 8
            j = min(7, int(u))
            c = spine[j] + (spine[j + 1] - spine[j]) * (u - j)
            d = unit(spine[j + 1] - spine[j])
            ll = .66 * math.sin(PI * min(.97, .16 + .80 * t)) ** .7 * (length / 2.5) + .05
            upv = np.cross(side, d)
            upv = upv if upv[2] > 0 else -upv
            for sg in (-1, 1):
                q = unit(side * sg + d * (.55 + .5 * t) + upv * .25)
                w = d * .026
                tip = c + q * ll + np.array([0, 0, -1.0]) * ll * (.28 + .2 * rng.random())
                mid = c + q * ll * .52 - np.array([0, 0, 1.0]) * ll * .05
                o = len(P)
                P += [c - w * .7, c + w * .7, mid + w, mid - w, tip]
                T += [(o, o + 1, o + 2), (o, o + 2, o + 3), (o + 3, o + 2, o + 4)]
                k = g * rng.uniform(.85, 1.12)
                base = np.array([.30, .50, .16, 1.0]) * [k, k, k, 1]
                tipc = np.array([.52, .64, .24, 1.0]) * [k, k, k, 1]
                C += [(base, base, base), (base, base, base), (base, base, tipc)]
    P, T, C = np.array(P), np.array(T), np.clip(np.array(C), 0, 1)
    # leaves shine from above whichever way they hang
    N = flat(P, T)
    down = N[:, 0, 2] < 0
    T[down] = T[down][:, ::-1]
    C[down] = C[down][:, ::-1]
    p.add("leaf", P, T, flat(P, T), None, C)
    if lights:
        q = []
        for i in range(44):
            u = i / 43 * (n - 1) * .97
            j = min(n - 2, int(u))
            c = path[j] + (path[j + 1] - path[j]) * (u - j)
            r = .165 * np.interp(u, range(n), sc) + .015
            q.append(c + [r * math.cos(i * .98), r * math.sin(i * .98), 0])
        p.pipe(np.array(q), .016, "glow", rgb("#ffd89a"), 4)
    return p


@functools.lru_cache(None)
def tub(w=1.6, h=.75, round_=True, col="#eef2f4", band=TEAKC):
    """Planter with a wooden band and a line of light below it; the soil is at h-.08."""
    p = Part()
    r = w / 2
    o = (lambda s: rrect(-r * s, r * s, -r * s, r * s, r * .42 * s, 4)) if not round_ else (lambda s: circle(0, 0, r * s, 24))
    rows = [(.90, .0), (.90, .07), (1.0, .08), (1.0, h - .02), (.985, h), (.90, h), (.89, h - .1)]
    for (a, z0), (b, z1) in zip(rows, rows[1:]):
        A, B = o(a), o(b)
        p.sheet([np.column_stack([A, np.full(len(A), z0)]), np.column_stack([B, np.full(len(B), z1)])], "glow" if z0 == 0 else "paint",
                rgb("#bfe9ff") if z0 == 0 else col, closed_v=True, flip=True)
    p.plate(o(.9), (), h - .08, 0, "bark", "#5a4636")
    n = 30
    q = o(1.0)
    q = q[np.linspace(0, len(q), n, endpoint=False).astype(int)]
    d = unit(np.roll(q, -1, 0) - np.roll(q, 1, 0))
    R = np.zeros((n, 3, 3))
    R[:, 0, 0], R[:, 1, 0], R[:, 0, 1], R[:, 1, 1], R[:, 2, 2] = d[:, 1], -d[:, 0], d[:, 0], d[:, 1], 1
    sl = Part()
    sl.box(-.005, .035, -PI * r / n * .8, PI * r / n * .8, .16, h - .14, "wood", band, 0)
    p.put(sl, np.column_stack([q, np.zeros(n)]), R=R)
    return p


def planter(t, x, y, z, rng, w=1.6, h=.75, tree=None, small=True, round_=True, seed=0):
    t.put(tub(w, h, round_), [(x, y, z)])
    if tree:
        t.put(palm(tree, seed % 3), [(x, y, z + h - .1)], rng.uniform(0, 2 * PI), rng.uniform(.92, 1.1))
    if small:
        n = 5 if w > 1.4 else 3
        a = np.arange(n) / n * 2 * PI + rng.uniform(0, 2)
        greenery(t, np.column_stack([x + w * .31 * np.cos(a), y + w * .31 * np.sin(a), np.full(n, z + h - .1)]), rng, ("fern",) if tree else ("fern", "calathea"), 1.15 if tree else 1.3, .12, want=450)


# ---------------------------------------------------------------- furniture of the decks
@functools.lru_cache(None)
def lounger():
    """The feet point along +x. The mattress is white and takes the tint."""
    p = Part()
    for s in (-.31, .31):
        p.pipe(curve([(.98, s, .30), (0, s, .33), (-.35, s, .33), (-.62, s, .50), (-.95, s, .78)], 8), .022, "steel", WHITE, 6)
        p.cyls([(.8, s, .31), (-.35, s, .33)], [(.86, s, 0), (-.42, s, 0)], .02, "steel", WHITE, 6)
    path = curve([(.98, 0, .37), (.5, 0, .375), (0, 0, .38), (-.32, 0, .39), (-.6, 0, .55), (-.95, 0, .84)], 10)
    p.sweep(path, rrect(-.28, .28, -.035, .04, .03, 2), "fabric", "#f4f2ea", up=(0, 0, 1))
    p.sweep(curve([(-.70, -.0, .70), (-.80, 0, .785), (-.90, 0, .865)], 4), rrect(-.22, .22, -.02, .05, .025, 2), "fabric", "#ffffff", up=(0, 0, 1))
    return p


@functools.lru_cache(None)
def towel(col):
    p = Part()
    p.sweep(curve([(.60, 0, .420), (.3, 0, .424), (0, 0, .43), (-.30, 0, .44)], 6), np.array([(-.25, 0), (.25, 0), (.25, .012), (-.25, .012)]), "fabric", col, up=(0, 0, 1))
    p.sweep(curve([(.60, 0, .423), (.52, 0, .423)], 1), np.array([(-.251, 0), (.251, 0), (.251, .012), (-.251, .012)]), "fabric", WHITE, up=(0, 0, 1))
    return p


@functools.lru_cache(None)
def parasol(c0, c1, r=1.55, h=2.55):
    p = Part()
    n = 8
    a = np.arange(n + 1) / n * 2 * PI
    rows = []
    for k, u in enumerate((0.02, .35, .7, 1.0)):
        rows.append([(r * u * math.cos(b), r * u * math.sin(b), h - .62 * u ** 1.35) for b in a])
    cols = np.array([[rgb(c0 if j % 2 else c1) for j in range(n)] for _ in range(3)])
    p.sheet(rows, "fabric", cols, smooth=False, flip=True, two=True)
    z = h - .62
    v = [[(r * math.cos(b), r * math.sin(b), z) for b in a], [(r * 1.01 * math.cos(b), r * 1.01 * math.sin(b), z - .18) for b in a]]
    p.sheet(v, "fabric", np.array([[rgb(c1 if j % 2 else c0) for j in range(n)]]), smooth=False, two=True)
    p.cyl((0, 0, 0), (0, 0, h + .05), .03, "paint", "#f2efe6", 8)
    p.ball((0, 0, h + .08), .06, "paint", WHITE, 8, 6)
    p.lathe([(.0, 0), (.30, 0), (.30, .06), (.06, .10), (.06, .3)], "paint", WHITE, 14)
    q = np.array([(r * .98 * math.cos(b), r * .98 * math.sin(b), z + .02) for b in a[:-1]])
    p.cyls(np.repeat([[0, 0, h - .06]], n, 0), q, .012, "steel", WHITE, 4, caps=False)
    q = np.array([(r * .5 * math.cos(b), r * .5 * math.sin(b), h - .62 * .5 ** 1.35 - .07) for b in a[:-1] + .39])
    p.cyls(q, q - [0, 0, .05], .035, "glow", rgb("#ffe3ae"), 6)
    return p


@functools.lru_cache(None)
def stool(col="#f2f5f6", h=.68):
    p = Part()
    p.lathe([(0, 0), (.20, 0), (.20, .03), (.04, .06)], "steel", WHITE, 14)
    p.cyl((0, 0, .05), (0, 0, h - .05), .03, "steel", WHITE, 8)
    p.lathe([(0, h - .07), (.16, h - .06), (.19, h - .02), (.18, h + .02), (0, h + .03)], "fabric", col, 14)
    p.pipe([(.15 * math.cos(b), .15 * math.sin(b), .24) for b in np.arange(10) / 10 * 2 * PI], .012, "steel", WHITE, 5, True)
    return p


@functools.lru_cache(None)
def chair(col="#f2f5f6", legs=WOOD):
    """Small terrace chair; the sitter looks along +x."""
    p = Part()
    p.sweep(curve([(.23, 0, .44), (0, 0, .42), (-.17, 0, .45), (-.24, 0, .62), (-.28, 0, .86)], 8), rrect(-.22, .22, -.018, .018, .015, 1), "gloss", col, up=(0, 0, 1))
    for s in (-.17, .17):
        p.cyls([(.17, s, .42), (-.15, s, .43)], [(.22, s * 1.15, 0), (-.23, s * 1.15, 0)], .018, "wood", legs, 6)
    return p


@functools.lru_cache(None)
def table(r=.42, h=.74, col="#f4f6f7"):
    p = Part()
    p.lathe([(0, h - .035), (r - .01, h - .035), (r, h - .02), (r, h - .008), (r - .012, h), (0, h)], "gloss", col, 24)
    p.cyl((0, 0, .03), (0, 0, h - .03), .035, "steel", WHITE, 8)
    p.lathe([(0, 0), (r * .6, 0), (r * .58, .02), (.05, .05)], "steel", WHITE, 18)
    return p


def glass_drink(p, x, y, z, col, s=1.0):
    """Juice with a straw and a slice of orange."""
    p.lathe([(.0, 0), (.03 * s, 0), (.042 * s, .12 * s), (.04 * s, .12 * s), (0, .115 * s)], "gloss", rgb(col, .7), 10, (x, y, z))
    p.cyl((x, y, z + .05 * s), (x + .03 * s, y + .02 * s, z + .19 * s), .005 * s, "paint", WHITE, 5)
    p.cyl((x + .03 * s, y - .02 * s, z + .10 * s), (x + .035 * s, y - .025 * s, z + .155 * s), .03 * s, "gloss", "#f59a1c", 10)


def cone(p, at, s=1.0, scoops=("#ffd9e6", "#fff3cf", "#7a4a2e")):
    """Ice cream, 1 m high at s=1."""
    x, y, z = at
    p.lathe([(0, 0), (.02 * s, .0), (.20 * s, .56 * s), (.22 * s, .58 * s), (.21 * s, .62 * s), (0, .62 * s)], "wood", "#e8b25e", 14, at, hard=50)
    h = .66
    for i, c in enumerate(scoops):
        r = .21 - .025 * i
        p.ball((x, y, z + (h + .04) * s), r * s, "gloss", c, 16, 10)
        p.lathe([(r * .98, -.05), (r * 1.12, -.08), (r * 1.1, -.02), (r * .9, .03)], "gloss", c, 16, (x, y, z + (h + .02) * s))
        h += r * 1.25
    return z + h * s


# ---------------------------------------------------------------- lines
def rail(t, g, x0, y0, x1, y1, z, style="glass", h=1.1, net=None):
    """A railing: t posts and rail, g the panes."""
    a, b = np.array([x0, y0, z], float), np.array([x1, y1, z], float)
    L = np.linalg.norm(b - a)
    if L < .12:
        return
    d = (b - a) / L
    n = max(1, int(round(L / (1.6 if style in ("glass", "screen") else 1.8 if style == "bars" else 2.6))))
    q = a + d * (np.arange(n + 1) * L / n)[:, None]
    up = np.array([0, 0, 1.0])
    if style in ("glass", "screen"):
        s = np.cross(up, d)
        for e in (-.028, .028):
            t.cyls(q + s * e, q + s * e + up * (h - .03), .014, "steel", WHITE, 6, caps=False)
        t.boxes([[p[0] - .05, p[0] + .05, p[1] - .05, p[1] + .05, z, z + .02] for p in q], "steel", WHITE, 0)
        t.cyl(a - d * .02 + up * h, b + d * .02 + up * h, .036, "wood", WOOD, 10)
        tint = "#dff3fa" if style == "glass" else "#a9dcf0"
        g.sheet([[a + up * .09, b + up * .09], [a + up * (h - .06), b + up * (h - .06)]], "glass", tint, two=False)
        t.cyl(a + up * .07, b + up * .07, .016, "steel", WHITE, 6, caps=False)
    elif style == "bars":
        t.cyls(q, q + up * h, .026, "steel", WHITE, 8)
        for k in range(1, 5):
            t.cyl(a + up * h * k / 5, b + up * h * k / 5, .011, "steel", WHITE, 5, caps=False)
        t.cyl(a + up * h, b + up * h, .034, "steel", WHITE, 8)
    elif style == "net":
        t.cyls(q, q + up * (h + .05), .05, "paint", "#1f6fd0", 10)
        t.cyl(a + up * h, b + up * h, .03, "paint", "#1f6fd0", 8)
        t.cyl(a + up * .12, b + up * .12, .02, "paint", "#1f6fd0", 6)
        P = np.array([a + up * .1, b + up * .1, b + up * h, a + up * h])
        U = np.array([(0, 0), (L, 0), (L, h), (0, h)]) / 1.0
        T = np.array([(0, 1, 2), (0, 2, 3)])
        g.add("net", P, T, None, U[T], rgb("#f2f6f8"))


def garland(t, a, b, sag=.6, step=.55, cols=("#ffdca0",), r=.045):
    """String lights between two points."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    L = np.linalg.norm(b - a)
    n = max(3, int(L / step))
    u = np.linspace(0, 1, n + 1)
    q = a + (b - a) * u[:, None] - np.array([0, 0, 1.0]) * (sag * 4 * u * (1 - u))[:, None]
    t.cyls(q[:-1], q[1:], .008, "paint", "#2a3036", 3, caps=False)
    for k, c in enumerate(cols):
        s = q[1:-1][k::len(cols)]
        if len(s):
            t.put(bulb(c, r), s - [0, 0, r + .02])


@functools.lru_cache(None)
def bulb(col, r):
    p = Part()
    p.ball((0, 0, 0), r, "glow", rgb(col), 6, 3)
    p.cyl((0, 0, r * .8), (0, 0, r + .03), r * .45, "paint", "#2a3036", 4, caps=False)
    return p


def bunting(t, a, b, sag, cols, step=.9, size=(.6, .75)):
    """Flags on a line."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    L = np.linalg.norm(b - a)
    n = max(3, int(L / step))
    u = (np.arange(n) + .5) / n
    f = lambda v: a + (b - a) * np.asarray(v)[:, None] - np.array([0, 0, 1.0]) * (sag * 4 * np.asarray(v) * (1 - np.asarray(v)))[:, None]
    m = f(np.linspace(0, 1, 25))
    t.cyls(m[:-1], m[1:], .02, "paint", "#e8ecee", 4, caps=False)
    d = unit(b - a)
    for i in range(n):
        c0, c1 = f([u[i] - size[0] / 2 / L])[0], f([u[i] + size[0] / 2 / L])[0]
        w = np.cross([0, 0, 1.0], d) * (.10 * math.sin(i * 2.1))
        P = np.array([[c0, c1], [c0 - [0, 0, size[1] * .5] + w, c1 - [0, 0, size[1] * .5] - w], [c0 - [0, 0, size[1]] - w, c1 - [0, 0, size[1]] + w]])
        t.sheet(P, "fabric", cols[i % len(cols)], two=True)


# ---------------------------------------------------------------- wayfinding
def floor_sign(t, name, x, y, z, yaw, size=1.6):
    """Pictogram on the floor for someone who walks along yaw."""
    d = np.array([math.cos(yaw), math.sin(yaw), 0])
    r = np.array([-d[1], d[0], 0])
    t.plate(rrect(-size / 2 - .06, size / 2 + .06, -size / 2 - .06, size / 2 + .06, .16, 4) + [x, y], (), z + .008, 0, "rubber", WHITE) if abs(math.sin(2 * yaw)) < .01 else None
    atlas.sign(t, name, (x, y, z + .016), r, w=size, up=d)


def floor_arrow(t, x, y, z, yaw, size=1.5, col="#f5f5f2", mat="rubber"):
    """Broad arrow painted on the floor: white, because yellow arrows on the ground are the ones that show him the way."""
    o = np.array([(-.5, -.17), (.05, -.17), (.05, -.42), (.5, 0), (.05, .42), (.05, .17), (-.5, .17)]) * size
    c, s = math.cos(yaw), math.sin(yaw)
    t.plate(o @ np.array([[c, s], [-s, c]]) + [x, y], (), z + .012, 0, mat, col)


def totem(t, x, y, z, yaw, names, h=3.5, col="#14457f"):
    """Post with pictograms on two sides; names from the top down."""
    p = Part()
    p.boxes([[-.11, .11, -.42, .42, .12, h]], "gloss", col, .05)
    p.boxes([[-.2, .2, -.5, .5, 0, .12]], "steel", WHITE, .02)
    p.boxes([[-.13, .13, -.44, .44, h - .02, h + .05]], "glow", rgb("#9fe4ff"), .02)
    n = len(names)
    s = min(.72, (h - .5) / n - .06)
    for i, nm in enumerate(names):
        zc = h - .12 - (s + .06) * (i + .5)
        for e in (-1, 1):
            atlas.sign(p, nm, (e * .118, 0, zc), (0, -e, 0), w=s)
    t.put(p, [(x, y, z)], yaw)


@functools.lru_cache(None)
def lifebuoy():
    """Against a wall or railing that looks along +x."""
    p = Part()
    n, m = 24, 8
    a, b = np.arange(n) / n * 2 * PI, np.arange(m) / m * 2 * PI
    P = [[(.05 + .07 * math.sin(v), (.30 + .075 * math.cos(v)) * math.cos(u), (.30 + .075 * math.cos(v)) * math.sin(u)) for v in b] for u in a]
    cols = np.array([[rgb("#f2f4f5" if (i // 3) % 2 else "#e2361f") for _ in range(m)] for i in range(n)])
    p.sheet(P, "gloss", cols, closed_u=True, closed_v=True, flip=False)
    return p


@functools.lru_cache(None)
def bench(L=2.0):
    """Wooden bench, the sitter looks along +x."""
    p = Part()
    for s in (-L / 2 + .25, L / 2 - .25):
        p.sweep([(.22, s, 0), (.20, s, .40), (-.20, s, .42), (-.32, s, .84)], rrect(-.03, .03, -.03, .03, .012, 1), "paint", "#2a3036")
        p.cyl((-.16, s, .40), (-.26, s, 0), .03, "paint", "#2a3036", 8)
    p.boxes([[x, x + .105, -L / 2, L / 2, .42, .455] for x in (-.20, -.08, .04, .16)], "wood", TEAKC, .012)
    for z, x in ((.56, -.245), (.71, -.285)):
        p.boxes([[x - .02, x + .02, -L / 2, L / 2, z - .05, z + .05]], "wood", TEAKC, .012)
    return p


@functools.lru_cache(None)
def lamppost(h=4.6, two=True):
    p = Part()
    p.lathe([(.0, 0), (.17, 0), (.16, .25), (.07, .40), (.05, h - .4), (.04, h)], "paint", "#f0f4f6", 12)
    for s in ((-1, 1) if two else (1,)):
        q = curve([(0, 0, h - .6), (s * .25, 0, h - .05), (s * .8, 0, h + .05)], 8)
        p.pipe(q, .03, "paint", "#f0f4f6", 8)
        p.lathe([(0, -.02), (.20, -.02), (.22, .02), (.12, .08), (0, .10)], "paint", "#f0f4f6", 16, (s * .85, 0, h))
        p.lathe([(.0, -.04), (.17, -.04), (.17, -.015)], "glow", rgb("#fff0cf"), 16, (s * .85, 0, h), hard=20)
    return p


def steps(t, s, mat="teak"):
    """A flight of the layout: treads, stringers, hand rails and a strip of light in every step."""
    x0, y0, z0, x1, y1, z1, hw, style, fill = s
    a, b = np.array([x0, y0, z0]), np.array([x1, y1, z1])
    run = math.hypot(x1 - x0, y1 - y0)
    d = np.array([x1 - x0, y1 - y0, 0]) / run
    r = np.array([-d[1], d[0], 0])
    n = int(round((z1 - z0) / .175))
    R = np.stack([d, r, [0, 0, 1.0]], 1)
    p = Part()
    g, h = run / n, (z1 - z0) / n
    m = "teak" if style == "teak" else "steel"
    if style == "steel":
        p.boxes([[i * g - .02, i * g + g + .02, -hw + .05, hw - .05, (i + 1) * h - .05, (i + 1) * h] for i in range(n)], "rubber", "#3c6f8f", .01)
        p.boxes([[i * g - .03, i * g + .03, -hw + .05, hw - .05, (i + 1) * h - .055, (i + 1) * h + .005] for i in range(n)], "paint", "#fbc41a", .006)
    else:
        p.boxes([[i * g - .03, i * g + g + .01, -hw, hw, (i + 1) * h - .06, (i + 1) * h] for i in range(n)], "teak", WHITE, .012)
        p.boxes([[i * g, i * g + .03, -hw, hw, i * h, (i + 1) * h - .05] for i in range(n)], "paint", "#eef2f4", 0)
        p.boxes([[i * g - .012, i * g + .002, -hw + .1, hw - .1, (i + 1) * h - .085, (i + 1) * h - .06] for i in range(n)], "glow", rgb("#ffe0a8"), 0)
    for e in (-hw, hw):
        q = [(0, e, .02), (run, e, z1 - z0 + .02)]
        p.sweep(q, rrect(-.05, .05, -.28, .10, .02, 1), "paint", "#f2f5f6", up=(0, 0, 1))
    t.put(p, [a], R=R)
    return R


def steprail(t, s, sides=(-1, 1), h=1.0):
    x0, y0, z0, x1, y1, z1, hw, style, fill = s
    a, b = np.array([x0, y0, z0], float), np.array([x1, y1, z1], float)
    r = unit(np.cross([0, 0, 1.0], [x1 - x0, y1 - y0, 0]))
    for e in sides:
        p, q = a + r * e * hw, b + r * e * hw
        n = max(2, int(np.linalg.norm(q - p) / 1.3))
        k = p + (q - p) * (np.arange(n + 1) / n)[:, None]
        t.cyls(k, k + [0, 0, h], .022, "steel", WHITE, 7)
        t.cyl(p + [0, 0, h], q + [0, 0, h], .034, "wood", WOOD, 9)
        for z in (.35, .68):
            t.cyl(p + [0, 0, z], q + [0, 0, z], .012, "steel", WHITE, 5, caps=False)


def slats(t, x0, x1, y0, y1, z, mat="wood", col=WOOD, step=.14, axis="y", h=.05, w=.07):
    """Lattice ceiling."""
    if axis == "y":
        t.boxes([[x, x + w, y0, y1, z, z + h] for x in np.arange(x0, x1 - w, step)], mat, col, 0)
    else:
        t.boxes([[x0, x1, y, y + w, z, z + h] for y in np.arange(y0, y1 - w, step)], mat, col, 0)
