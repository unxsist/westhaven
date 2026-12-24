"""The hull: plating, portholes, name, anchors, marks, foredeck with the helicopter deck."""
import math
import numpy as np
import layout as L
from kit import *
import atlas
import mural

FONT = atlas.FONT
BLUE_HULL, RED_HULL, LINE = "#8fc6dd", "#7c2f28", "#1b4f86"


def band(y):
    """Upper edge of the blue: higher towards bow and stern, like a wave."""
    s = L._sm(-96, -176, y) if y < 0 else L._sm(96, 178, y)
    return 7.6 + (5.4 if y < 0 else 4.6) * s


def point(y, z, side):
    """Point on the hull, its outward normal and the direction that reads as 'right' for someone outside."""
    b = L.half(y, z)
    e = .05
    dy = (L.half(y + e, z) - L.half(y - e, z)) / (2 * e)
    dz = (L.half(y, z + e) - L.half(y, z - e)) / (2 * e)
    n = unit([1, -dy, -dz]) * [side, 1, 1]
    right = unit(np.cross(n, [0, 0, 1.0]))          # out = up x right  ->  right = out x up
    return np.array([side * b, y, z]), n, right


def stations(a, b, step):
    n = max(1, int(round((b - a) / step)))
    return [a + (b - a) * i / n for i in range(n + 1)]


def hull_sheets(part, side, rows, ys, cut=None):
    """All rows in one grid so that the normals run on, coloured per row."""
    hs = [r[0] for r in rows]
    P = np.zeros((len(hs), len(ys), 3))
    for i, f in enumerate(hs):
        for j, y in enumerate(ys):
            if isinstance(y, tuple):
                z = f(-178)
                for _ in range(2):
                    y0 = L.stem(z)
                    yy = y0 + (y[1] - y0) * y[0]
                    z = f(yy)
                y0 = L.stem(z)
                yy = y0 + (y[1] - y0) * y[0]
            else:
                yy, z = y, f(y)
            P[i, j] = (side * L.half(yy, z), yy, z)
    a, b = P.shape[:2]
    V = P.reshape(-1, 3)
    i, j = np.meshgrid(np.arange(a - 1), np.arange(b - 1), indexing="ij")
    i, j = i.ravel(), j.ravel()
    q = np.stack([i * b + j, i * b + j + 1, (i + 1) * b + j + 1, (i + 1) * b + j], 1)
    keep = np.ones(len(q), bool)
    if cut:
        ylo, yhi, zlo, zhi = cut
        c = V[q].mean(1)
        keep = ~((c[:, 1] > ylo) & (c[:, 1] < yhi) & (c[:, 2] > zlo) & (c[:, 2] < zhi))
    T = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])
    row = np.concatenate([i, i])
    ok = np.concatenate([keep, keep])
    s = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]])
    ok &= np.linalg.norm(s, axis=1) > 1e-7
    if (s[ok, 0] * side).sum() < 0:
        T = T[:, ::-1]
    N = vertex_normals(V, T[ok])
    rng = np.random.default_rng(5)
    for r in range(a - 1):
        m = ok & (row == r)
        mat, col = rows[r + 1][1], rows[r + 1][2]
        part.add(mat, V, T[m], N[T[m]], None, rgb(col))


def rows_low():
    k = lambda v: (lambda y: L.keel(y) * (1 - v) + -0.4 * v)
    r = [(k(v), "wet", RED_HULL) for v in (0, .03, .08, .16, .27, .4, .6, .8, 1)]
    c = lambda z: (lambda y: z)
    return r + [(c(.80), "wet", RED_HULL), (c(Z_PAINT), "wet", "#eef2f3")]


Z_PAINT = 1.12                    # from here up the paintwork of mural.py


def cut_out(faces, points, colours, within):
    """Cuts all shapes (loops in one plane) into one sheet of triangles without overlaps. Shape 0 is the sheet itself, a colour None is a hole.
    Returns the points, the triangles and the number of the shape on top of each triangle."""
    from mathutils.geometry import delaunay_2d_cdt
    V, F_ = [], []
    for f in faces:
        F_.append(list(range(len(V), len(V) + len(f))))
        V += [(float(a), float(b)) for a, b in f]
    V += [(float(a), float(b)) for a, b in points]
    v, _, t, _, _, of = delaunay_2d_cdt(V, [], F_, 1, 1e-4)
    T, top = [], []
    for tri, inside in zip(t, of):
        inside = set(inside)
        if 0 not in inside:
            continue
        best = 0
        for i in sorted(inside, reverse=True):
            w = within[i]
            while w is not None and w in inside:
                w = within[w]
            if w is None:
                best = i
                break
        if colours[best] is None:
            continue
        for k in range(1, len(tri) - 1):
            T.append((tri[0], tri[k], tri[k + 1]))
            top.append(best)
    return np.array([tuple(q) for q in v]), np.array(T), np.array(top)


def sample_waves(ya, yb, bow, n):
    """The wave lines as loops (y, z), closed below the sheet."""
    out = []
    for f, col in mural.waves():
        if bow:                                   # closer together where the hull turns round the stem
            pts = []
            for u in np.linspace(0, 1, n):
                z = f(-170.0)
                for _ in range(3):
                    y0 = L.stem(float(z))
                    y = y0 + (yb - y0) * u ** 2
                    z = f(y)
                pts.append((y, float(z)))
            pts = [(pts[0][0] - 2, pts[0][1])] + pts + [(yb + 1, float(f(yb + 1)))]
        else:
            ys = np.arange(ya - 1, yb + 1.01, .5)
            pts = [(y, float(f(y))) for y in ys]
        out.append((pts + [(pts[-1][0], 0.), (pts[0][0], 0.)], col))
    return out


def paintwork(part, side, ya, yb, top, grid, holes=(), stem=False):
    """The painted part of the hull between two stations, from Z_PAINT to `top`."""
    zs = np.linspace(Z_PAINT, top, int((top - Z_PAINT) / .7) + 2)
    if stem:
        edge = [(L.stem(z), z) for z in zs] + [(yb, z) for z in zs[::-1]]
        low, high = [y for y in grid(Z_PAINT)][1:-1], [y for y in grid(top)][1:-1]
        loop = [(y, Z_PAINT) for y in low[::-1]]
        dom = [(yb, z) for z in zs] + [(y, top) for y in high[::-1]] + [(L.stem(z), z) for z in zs[::-1]] + [(y, Z_PAINT) for y in low]
    else:
        inner = grid(0)[1:-1]
        dom = [(yb, z) for z in zs] + [(y, top) for y in inner[::-1]] + [(ya, z) for z in zs[::-1]] + [(y, Z_PAINT) for y in inner]
    pts = [(y, z) for z in zs[1:-1] for y in grid(z)[1:-1]]
    faces, cols, within = [dom], ["#f1f4f5"], [None]
    for f, c in sample_waves(ya, yb, stem, 150):
        faces.append(f); cols.append(c); within.append(None)
    for shapes in mural.animals():
        lo, hi = min(-p[:, 0].max() for p, _, _ in shapes), max(-p[:, 0].min() for p, _, _ in shapes)
        if hi < ya or lo > yb:
            continue
        k = len(faces)
        for p, c, w in shapes:
            q = np.stack([-p[:, 0], p[:, 1]], 1)
            faces.append(q if area(q) > 0 else q[::-1]); cols.append(c); within.append(None if w is None else k + w)
    for y0, y1, z0, z1 in holes:
        faces.append([(y0, z0), (y1, z0), (y1, z1), (y0, z1)]); cols.append(None); within.append(None)
    V, T, on = cut_out(faces, pts, cols, within)
    P, N = np.zeros((len(V), 3)), np.zeros((len(V), 3))
    for i, (y, z) in enumerate(V):
        yy = max(y, L.stem(z) + .02) if stem else y
        P[i], N[i], _ = point(yy, z, side)
        if stem and y < L.stem(z) + .004:             # a cut on the straight line between two points of the round stem: a millimetre there is a hand's breadth of gap
            P[i] = (0, L.stem(z), z)
        else:
            P[i] = (side * L.half(y, z), y, z)
    s = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]])
    ok = np.linalg.norm(s, axis=1) > 1e-8
    if (s[:, 0] * side).sum() < 0:
        T = T[:, ::-1]
    table = np.array([rgb(c) if c else (0, 0, 0, 0) for c in cols])
    part.add("hull", P, T[ok], N[T[ok]], None, table[on[ok]])


def painted_transom(part):
    y = 183.0
    zs = np.linspace(Z_PAINT, 21.0, 30)
    dom = [(L.half(y, z), z) for z in zs] + [(-L.half(y, z), z) for z in zs[::-1]]
    faces, cols = [dom], ["#f1f4f5"]
    for f, c in mural.waves():
        xs = np.arange(-26, 26.1, .5)
        b = L.half(y, 6.0)
        faces.append([(x, float(f(y + b - abs(x)))) for x in xs] + [(27, 0.), (-27, 0.)]); cols.append(c)
    V, T, on = cut_out(faces, [], cols, [None] * len(faces))
    P = np.column_stack([V[:, 0], np.full(len(V), y), V[:, 1]])
    if np.cross(P[T[0, 1]] - P[T[0, 0]], P[T[0, 2]] - P[T[0, 0]])[1] < 0:
        T = T[:, ::-1]
    part.add("hull", P, T, np.broadcast_to(np.array([0, 1.0, 0]), (len(T), 3, 3)), None, np.array([rgb(c) for c in cols])[on])


def belts(parts):
    """Two steel mouldings along the whole side: depth where the light can catch, and an edge to the paint."""
    for side in (-1, 1):
        for z, r, col, a, b in ((2.0, .17, "#0f3264", -150, 176), (13.05, .13, "#1d66b8", -128, 181)):
            for name, y0, y1 in (("HullBow", a, -100), ("HullMid", -100, 100), ("HullStern", 100, b)):
                q = [point(y, z, side)[0] for y in np.linspace(y0, y1, int((y1 - y0) / 2) + 1)]
                parts[name].pipe(q, r, "plate", col, 10)


def build(parts):
    bow, mid, stern, fore = parts["HullBow"], parts["HullMid"], parts["HullStern"], parts["Fore"]
    W = "#f1f4f5"
    up = lambda t: (lambda y: band(y) - .18 + (L.Z_BOAT - band(y) + .18) * t)
    c = lambda z: (lambda y: z)
    U = np.linspace(0, 1, 46)
    for side in (-1, 1):
        low = rows_low()
        ys = sorted(set(stations(-100, -21.5, 4) + [-21.5, -16.5] + stations(-16.5, 100, 4)))
        yt = stations(100, 176, 4) + [177, 178, 178.6, 179.2, 180, 180.8, 181.5, 182.1, 182.6, 182.9, 183]
        hull_sheets(bow, side, low, [(u ** 2, -100.0) for u in U])
        hull_sheets(mid, side, low, ys)
        hull_sheets(stern, side, low, yt)
        paintwork(bow, side, -184, -100, 22.15, lambda z: [L.stem(z) + (-100 - L.stem(z)) * u ** 2 for u in U], stem=True)
        paintwork(mid, side, -100, 100, L.Z_BOAT, lambda z: ys, [(-21.5, -16.5, 9.0, 12.5), (L.SHELLDOOR[0], L.SHELLDOOR[1], L.ZQ, L.Z_SHELL)] if side > 0 else [L.HUTWIN])
        paintwork(stern, side, 100, 183, 21.0, lambda z: yt)
        # step of the recess at its two ends
        for y, s in ((-100, 1), (100, -1)):
            q = [[(side * L.X_REC, y, z), (side * L.HB, y, z)] for z in (L.Z_BOAT, L.Z_REC + .6)]
            (bow if y < 0 else stern).sheet(q, "plate", W, flip=(side * s < 0))
    # transom
    painted_transom(stern)
    rows = rows_low()
    for (f0, *_), (f1, mat, col) in zip(rows[:-1], rows[1:]):           # the same heights as the sides, so that the edge closes
        (a, z0), (b, z1) = ((L.half(183, f(183)), f(183)) for f in (f0, f1))
        if z1 - z0 > 1e-4:
            stern.sheet([[(-a, 183, z0), (a, 183, z0)], [(-b, 183, z1), (b, 183, z1)]], mat, col, flip=False)
    belts(parts)
    # flat bottom
    for side in (-1, 1):
        ys = stations(-178, 183, 8)
        q = [[(0, y, L.keel(y)) for y in ys], [(side * max(.0, L.half(y, L.keel(y) + .02)), y, L.keel(y)) for y in ys]]
        mid.sheet(q, "wet", RED_HULL, flip=side > 0)
    # rudderless: three pods under the stern
    for x in (-11, 0, 11):
        stern.cyl((x, 166, -5.6), (x, 173, -5.6), 1.5, "wet", RED_HULL, 20)
        stern.ball((x, 166, -5.6), 1.5, "wet", RED_HULL, 20, 10)
        stern.box(x - .35, x + .35, 167, 171.5, -4.4, -.6, "wet", RED_HULL, .1)
        for k in range(5):
            b = Part()
            b.box(-.07, .07, -.42, .42, .45, 2.9, "steel", "#b08a4a", .05)
            stern.put(b, [(x, 173.4, -5.6)], R=roty(k * 2 * PI / 5) @ rotz(PI / 2 + .5))
        stern.ball((x, 173.3, -5.6), .6, "steel", "#b08a4a", 14, 8)
    windows(parts)
    marks(parts)
    foredeck(fore)


def porthole():
    p = Part()
    # in local axes: x out, y right, z up
    ring = []
    for a in np.arange(20) / 20 * 2 * PI:
        ring.append((math.cos(a), math.sin(a)))
    ring = np.array(ring)
    prof = [(.41, -.03), (.41, .06), (.34, .06), (.32, .0)]
    for (r0, o0), (r1, o1) in zip(prof, prof[1:]):
        P = [[(o0, r0 * c_, r0 * s_) for c_, s_ in ring], [(o1, r1 * c_, r1 * s_) for c_, s_ in ring]]
        p.sheet(P, "paint", "#dfe6ea", None, True, False, True, flip=True)
    return p


def windows(parts):
    """Two rows of portholes low in the hull, large windows at the height of the promenade, openings of the mooring decks."""
    ring = porthole()
    rng = np.random.default_rng(2)
    for side in (-1, 1):
        for z, a, b in ((4.0, -152, 150), (6.6, -156, 154)):
            for y in np.arange(a, b, 2.9):
                if side > 0 and L.SHELLDOOR[0] - 1.4 < y < L.SHELLDOOR[1] + 1.4:
                    continue                                 # the hatch of the engine room
                target = parts["HullBow" if y < -100 else "HullMid" if y < 100 else "HullStern"]
                p, n, r = point(y, z, side)
                up = np.cross(r, n) * 1.0
                up = np.array([0, 0, 1.0]) - n * n[2]
                up = unit(up)
                R = np.stack([n, r, up], 1)
                target.put(ring, [p], R=R)
                atlas.disc(target, p + n * .02, r, up, .34, rng.integers(0, atlas.CABINS), rng.random() < .55, rng)
        # public rooms: high windows between the frames
        for y in np.arange(-96.5, 97, 3.0):
            if side > 0 and -25.5 < y < -12.5 or side < 0 and L.HUTWIN[0] - 1.1 < y < L.HUTWIN[1] + 1.1:
                continue                                 # the way in, and the window of his cabin (speel.py)
            x = side * L.HB
            t = parts["HullMid"]
            lit = rng.random() < .8
            atlas.window(t, (x + side * .012, y, 11.05), (0, -side, 0), 2.1, 2.1, rng.integers(0, 4), lit, rng, kind="hall")
            frame(t, x, y, 11.05, 2.1, 2.1, side)
        for y in np.arange(-128, -103, 3.0):
            p, n, r = point(y, 11.05, side)
            atlas.window(parts["HullBow"], p + n * .02, r, 2.0, 1.5, rng.integers(0, 4), rng.random() < .7, rng, kind="hall")
        for y in np.arange(103.5, 150, 3.0):
            for z in (11.05, 15.2, 18.0):
                p, n, r = point(y, z, side)
                atlas.window(parts["HullStern"], p + n * .02, r, 2.1, 1.7, rng.integers(0, 4) if z < 12 else rng.integers(0, atlas.CABINS), rng.random() < .6, rng,
                             kind="hall" if z < 12 else "cabin")
        # mooring decks: dark openings with a rounded frame
        for where, ys in (("HullBow", (-172.0, -168.2)), ("HullStern", (158, 164, 170, 175.4))):
            for y in ys:
                p, n, r = point(y, 17.2 if where == "HullBow" else 13.2, side)
                up = unit(np.array([0, 0, 1.0]) - n * n[2])
                o = rrect(-1.35, 1.35, -.8, .8, .45, 4)
                q = p + o[:, :1] * r + o[:, 1:] * up
                t = parts[where]
                t.pipe(q + n * .02, .09, "plate", "#dfe5e8", 8, True)
                mid = p + n * .03
                k = len(q)
                t.add("paint", np.vstack([mid[None], q + n * .03]), [(0, 1 + (i + 1) % k, 1 + i) for i in range(k)], None, None, rgb("#0c1014"))


def frame(t, x, y, z, w, h, side, d=.07, e=.09, col="#e3e9ec"):
    """Four bars around a window in a wall that looks along x."""
    a, b = (x, x + d) if side > 0 else (x - d, x)
    t.boxes([[a, b, y - w / 2 - e, y + w / 2 + e, z + h / 2, z + h / 2 + e], [a, b, y - w / 2 - e, y + w / 2 + e, z - h / 2 - e, z - h / 2],
             [a, b, y - w / 2 - e, y - w / 2, z - h / 2, z + h / 2], [a, b, y + w / 2, y + w / 2 + e, z - h / 2, z + h / 2]], "paint", col, .012)


def wrap(part, text, y_mid, z_base, side, size, mat, col, depth=.07, spacing=1.0):
    """Letters that follow the curve of the hull."""
    import bmesh
    import bpy
    V, T = lettering(text, size, depth, FONT, "CENTER", spacing, 4)
    me = bpy.data.meshes.new("w")
    me.from_pydata([tuple(v) for v in V], [], [tuple(t) for t in T.tolist()])
    bm = bmesh.new()
    bm.from_mesh(me)
    x0, x1 = V[:, 0].min(), V[:, 0].max()
    for x in np.arange(math.ceil(x0), x1, 1.0):
        bmesh.ops.bisect_plane(bm, geom=bm.verts[:] + bm.edges[:] + bm.faces[:], plane_co=(x, 0, 0), plane_no=(1, 0, 0))
    bmesh.ops.triangulate(bm, faces=bm.faces[:])
    bm.verts.ensure_lookup_table()
    V = np.array([v.co[:] for v in bm.verts])
    T = np.array([[v.index for v in f.verts] for f in bm.faces])
    bm.free()
    bpy.data.meshes.remove(me)
    P = np.zeros_like(V)
    for i, (u, v, w) in enumerate(V):
        y = y_mid - side * u * .985                    # reads towards the bow on the quay side, towards the stern on the other
        p, n, _ = point(y, z_base + v, side)
        P[i] = p + n * (w + .015)
    f = flat(P, T)
    part.add(mat, P, T[:, ::-1], None, None, rgb(col) if isinstance(col, str) else col)
    return y_mid - abs(x1), y_mid + abs(x1)


def anchor():
    """Stockless anchor, 3.4 m, hanging flat against the hull: x out, y right, z up."""
    p = Part()
    c = "#20262b"
    p.box(-.16, .16, -.16, .16, -.4, 2.5, "paint", c, .05)
    p.box(-.35, .4, -1.15, 1.15, -.75, -.3, "paint", c, .1)
    for s in (-1, 1):
        p.sweep([(.0, s * .85, -.6), (.12, s * 1.05, .2), (.16, s * .98, .95), (.1, s * .80, 1.5)], rrect(-.17, .17, -.22, .22, .06, 2), "paint", c,
                up=(1, 0, 0), scale=[1.1, 1.1, .8, .25])
    p.pipe([(0, .22 * math.cos(a), 2.75 + .26 * math.sin(a)) for a in np.arange(12) / 12 * 2 * PI], .07, "paint", c, 8, True)
    return p


def marks(parts):
    let = parts["Letters"]
    for side in (-1, 1):
        wrap(let, "ICOON VAN DE ZEE", -139.0, 14.2, side, 4.6, "glowpaint", rgb("#fff3d2", .9), .10, 1.04)
        # draught marks at the bow, amidships and at the stern
        for y in (-174.5, -6, 168):
            for d in range(8, 13):
                z = (d - 9.2)
                p, n, r = point(y, z + .1, side)
                write_on(let, "%dM" % d, p + n * .01, r, unit(np.array([0, 0, 1.0]) - n * n[2]), .42, .015, "paint", "#f3f5f5", FONT, "CENTER", 1.0, 1)
        # signs of the bow thrusters and the bulb
        for k, y in enumerate((-150.0, -145.4, -140.8)):
            p, n, r = point(y, 2.4, side)
            up = unit(np.array([0, 0, 1.0]) - n * n[2])
            a = np.arange(28) / 28 * 2 * PI
            q = p + n * .02 + .62 * np.cos(a)[:, None] * r + .62 * np.sin(a)[:, None] * up
            let.pipe(q, .05, "paint", WHITE, 6, True)
            for b in (PI / 4, -PI / 4):
                d = (math.cos(b) * r + math.sin(b) * up) * .6
                let.cyl(p - d + n * .02, p + d + n * .02, .05, "paint", WHITE, 6)
        # anchor in its pocket
        bow = parts["HullBow"]
        y, z = -171.5, 9.8
        p, n, r = point(y, z, side)
        up = unit(np.array([0, 0, 1.0]) - n * n[2])
        o = rrect(-1.7, 1.7, -1.6, 2.1, .6, 5)
        q = p + o[:, :1] * r + o[:, 1:] * up
        for i in range(len(q)):
            pp, nn, _ = point(q[i][1], q[i][2], side)
            q[i] = pp
        bow.pipe(q + n * .02, .13, "plate", "#cfd8dc", 8, True)
        k = len(q)
        bow.add("wet", np.vstack([(p + n * .03)[None], q + n * .04]), [(0, 1 + i, 1 + (i + 1) % k) if side > 0 else (0, 1 + (i + 1) % k, 1 + i) for i in range(k)], None, None, rgb("#5d6b73"))
        bow.put(anchor(), [p + n * .25 - up * .5], R=np.stack([n, r, up], 1))
        bow.cyl(p + n * .12 + up * 2.2, p + n * .05 + up * 2.9, .3, "paint", "#20262b", 12)
        # outline of doors in the side: pilots, stores, bunkers
        for y, z, w, h in ((-60, 3.0, 2.4, 2.4), (44, 3.0, 5.0, 3.0), (62, 3.0, 5.0, 3.0), (95, 2.6, 2.4, 2.2)) + (((-96, 2.8, 2.2, 2.2),) if side > 0 else ((-20, 10.9, 4.6, 3.2),)):
            if side > 0 and abs(y - 62) < 1:                 # there is the hatch of the engine room
                continue
            frame(parts["HullMid"], side * L.HB, y, z, w, h, side, .03, .05, "#b9d3de" if z < 7 else "#dde4e7")
    # the stern
    write_on(let, "ICOON VAN DE ZEE", (0, 183.0, 15.9), (1, 0, 0), (0, 0, 1), 3.3, .10, "glowpaint", rgb("#0f3f78", .9), FONT, "CENTER", 1.04)
    write_on(let, "WESTHAVEN", (0, 183.0, 13.5), (1, 0, 0), (0, 0, 1), 1.9, .08, "glowpaint", rgb("#0f3f78", .9), FONT, "CENTER", 1.1)
    # windows in the transom, the restaurant with a view
    rng = np.random.default_rng(8)
    for x in np.arange(-15, 15.1, 2.5):
        atlas.window(parts["HullStern"], (x, 183.02, 10.2), (1, 0, 0), 2.2, 2.0, rng.integers(0, 4), True, rng, kind="hall")


def foredeck(p):
    z = L.Z_PARK
    # the deck itself: cut to the hull, green around the landing circle
    ys = [L.stem(z) + .02 + (u ** 2) * (-136 - L.stem(z)) for u in np.linspace(0, 1, 30)]
    o = [(L.half(y, z) - .06, y) for y in ys] + [(-L.half(y, z) + .06, y) for y in ys[::-1]]
    p.plate(np.array(o[1:-1]), (), z, 0, "rubber", "#2f5f58")
    # where the round front of the superstructure meets the bulwark
    import super as sup
    ye = -136.0
    while sup.front_y(L.half(ye, z) - .12, z) > ye + .02:
        ye += .05
    # the strip of deck between the plate above and that front
    xs = np.linspace(15.0, L.half(ye, z) - .06, 16)
    for side in (-1, 1):
        q = [(L.half(y, z) - .06, y) for y in np.linspace(-136.0, ye, 8)] + [(x, min(sup.front_y(x, z) + .05, ye - .01)) for x in xs[::-1][1:]]
        q = np.array(q) * [side, 1]
        p.plate(q if area(q) > 0 else q[::-1], (), z, 0, "rubber", "#2f5f58")
    # inside of the bulwark with its stiffeners and the cap
    y0 = L.stem(22.1) + .05 + .0016 * (ye - L.stem(22.1))          # and across the blunt stem, between the two sides
    p.sheet([[(-L.half(y0, h) + e, y0, h), (L.half(y0, h) - e, y0, h)] for h, e in ((21.0, .10), (22.15, .08))], "paint", "#e8edef", flip=True)
    p.sweep([(-L.half(y0, 22.15) + .05, y0, 22.17), (L.half(y0, 22.15) - .05, y0, 22.17)], rrect(-.13, .13, -.04, .05, .03, 2), "wood", "#f3cf9b")
    for side in (-1, 1):
        y_ = [L.stem(22.1) + .05 + (u ** 2) * (ye - L.stem(22.1)) for u in np.linspace(.04, 1, 40)]
        q = [[(side * (L.half(y, 21) - .12), y, 21.0) for y in y_], [(side * (L.half(y, 22.15) - .10), y, 22.15) for y in y_]]
        p.sheet(q, "paint", "#e8edef", flip=side < 0)
        cap = [(side * (L.half(y, 22.15) - .05), y, 22.17) for y in y_]
        if side < 0:
            cap = cap[::-1]
        p.sweep(cap, rrect(-.13, .13, -.04, .05, .03, 2), "wood", "#f3cf9b")
        for y in np.arange(-175, ye - .5, 1.5):
            b = min(L.half(y, 21), L.half(y, 22.15)) - .12
            p.boxes([[min(side * b, side * (b - .32)), max(side * b, side * (b - .32)), y - .03, y + .03, 21, 22.05]], "paint", "#dfe5e8", .008)
    cx, cy, r = L.HELI
    zz = z + .012

    def ring(r0, r1, col, n=72, mat="rubber", a0=0., a1=2 * PI, zz=zz):
        a = a0 + (a1 - a0) * np.arange(n + 1) / n
        P = np.stack([np.stack([cx + rr * np.cos(a), cy + rr * np.sin(a), np.full(n + 1, zz)], 1) for rr in (r0, r1)])
        p.sheet(P, mat, col)
    p.plate(circle(cx, cy, 12.0, 72), (), z + .006, 0, "rubber", "#24514a")
    ring(11.5, 12.0, "#f4f6f6")
    ring(6.0, 6.9, "#f6c21c")
    for s in (-1, 1):
        p.plate(rect(cx - s * 1.9 - .42, cx - s * 1.9 + .42, cy - 2.6, cy + 2.6), (), zz, 0, "rubber", "#f4f6f6")
    p.plate(rect(cx - 1.5, cx + 1.5, cy - .42, cy + .42), (), zz, 0, "rubber", "#f4f6f6")
    write_on(p, "WESTHAVEN", (cx, cy + 9.6, zz - .004), (1, 0, 0), (0, -1, 0), 1.7, .004, "rubber", "#f4f6f6", FONT, "CENTER", 1.05, 2)
    # lights around the circle, flush with the deck, and the net frames outside it
    a = np.arange(24) / 24 * 2 * PI
    q = np.stack([cx + 12.35 * np.cos(a), cy + 12.35 * np.sin(a), np.full(24, z)], 1)
    p.cyls(q, q + [0, 0, .06], .16, "paint", "#3a4247", 12)
    p.cyls(q + [0, 0, .06], q + [0, 0, .12], .10, "lamp", rgb("#7dffb0"), 12)
    # mooring gear and a little crane in front of it, out of the way
    for s in (-1, 1):
        for y in (-172.2, -170.2):
            x = s * (L.half(y, 21) - 1.6)
            p.cyl((x - .5, y, z), (x + .5, y, z), .05, "paint", GREY, 8)
            for k in (-.45, .45):
                p.cyl((x + k, y, z), (x + k, y, z + .62), .17, "paint", "#39444b", 14)
                p.cyl((x + k, y, z + .62), (x + k, y, z + .68), .22, "paint", "#39444b", 14)
            p.box(x - .9, x + .9, y - .25, y + .25, z, z + .05, "paint", "#39444b", .01)
    # jackstaff with its light and the flag of the harbour
    p.cyl((0, -177.6, z), (0, -177.6, z + 6.2), .07, "paint", WHITE, 10, .04)
    p.ball((0, -177.6, z + 6.25), .12, "glow", rgb("#fff2d0"), 10, 6)


DONE = {"hull", "foredeck", "bulwark", "core"}


def make(parts, origins):
    build(parts)
