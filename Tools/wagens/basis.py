"""What every ride of round six is built with (Tools/wagens/*.py): smooth bodies, bevelled plates, tyres, lamps, handlebars.
On top of the kit of the ship (Tools/ship/kit.py) and the export of the railway (Tools/rail/maker.py), so they wear its materials and
bring no textures of their own. Game axes, metres: +x is the nose, +y the right-hand side, z=0 the ground between the wheels.

A ride is a function with the name of its id that gets a Ride and fills its parts:
    p = r.part("Trim")                                       fixed to the body
    p = r.part("Hull", coat=True)                            wears the paint of the garage (one material, no colours of its own)
    p = r.part("Prop", at=(3, 0, 1.6), move="spin", axis=(1, 0, 0), amount=.., rate=..)     modelled where it is; it moves about `at`
    r.wheels(part, [(x, y), ...])                            a wheel is modelled round the middle, its outside at +y
    r.seat(x, y, z, back), r.grasp(...), r.guest(...), r.dog(...)
build.py writes all of that into Source/Eiland/IslandWagensParts.inl."""
import math
import sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "rail"))
import bmesh
import maker
from maker import *
import look
if not look.TEX.exists():
    for up in HERE.parents:
        if (up / "Art" / "Ship" / "textures").exists():
            look.TEX = up / "Art" / "Ship" / "textures"
            break

INK, SOOT, STEEL, CHROME, SILVER, WHITE_, CREAM = "#1c1f23", "#2b2e32", "#8d949b", "#e2e6ea", "#b9bfc4", "#f7f5ef", "#fff3d6"
RED, SUN, LEATHER, WOODY = "#d8262c", "#ffc531", "#8a4a26", "#a9713a"
AX = np.array([[1., 0, 0], [0, 0, 1.], [0, -1., 0]])                 # what was turned round z now turns round y; its top looks to the right
FW = np.array([[0, 0, 1.], [0, 1., 0], [-1., 0, 0]])                 # its top looks ahead
BW = np.array([[0, 0, -1.], [0, 1., 0], [1., 0, 0]])                 # its top looks back


class Ride:
    MOVES = ("fixed", "steer", "wheel", "spin", "drive", "sway", "act", "slide", "boom", "bob", "gas", "wind", "arm", "wagon", "clip", "grow", "fold", "bellows", "skate", "blok")

    def __init__(s, id, paint):
        s.id, s.paint, s.parts, s.info, s.places = id, paint, Parts(), {}, {}
        s.hubs = []

    def part(s, name, at=(0, 0, 0), coat=False, move="fixed", axis=(0, 0, 1), amount=0., rate=0., phase=0., on="", clear=False, more=()):
        """axis: ahead, right, up. amount: radians (or metres for slide and bob). rate: how fast, or how much with speed. on: the part it hangs on.
        more: other places (x, y, z, phase, mirrored) where the same part stands."""
        assert move in s.MOVES, move
        if name not in s.info:
            s.info[name] = dict(at=tuple(map(float, at)), coat=coat, move=move, axis=tuple(map(float, axis)), amount=float(amount), rate=float(rate), phase=float(phase), on=on, clear=clear, more=list(more))
        return s.parts[name]

    def wheels(s, q, places, name="Wiel", turns=True):
        """q: the wheel round the middle, outside +y. places: (x, y, z) of each, in the order front left, front right, rear left, rear right."""
        s.parts[name] = q
        s.info[name] = dict(at=(0., 0., 0.), coat=False, move="wheel", axis=(0., 1., 0.), amount=1. if turns else 0., rate=0., phase=0., on="", clear=False, more=[], hubs=places)

    def seat(s, x, y, z, back=0., wheel=False, stands=False, side=0., clip=""):
        s.places["seat"] = (x, y, z, back, wheel, stands, side)

    def grasp(s, kind, x, y, z, r, tilt=0., fx=0., fy=0., fz=0., out=0.):
        s.places["grasp"] = (kind, x, y, z, r, tilt, fx, fy, fz, out)

    def guest(s, x, y, z, back=0., how="Sits", yaw=0.):
        s.places.setdefault("guests", []).append((x, y, z, back, how, yaw))

    def dog(s, x, y, z, yaw=0., how="Stand"):
        s.places["dog"] = (x, y, z, yaw, how)


# ------------------------------------------------------------------ curves and smooth bodies
def cr(points, n=24, loop=False):
    """A smooth line through the points."""
    P = np.asarray(points, float)
    m = len(P)
    seg = m if loop else m - 1
    out = []
    for t in np.linspace(0, seg, n, endpoint=not loop):
        i = min(int(t), seg - 1)
        u = t - i
        a, b, c, d = (P[(i + k) % m] if loop else P[min(max(i + k, 0), m - 1)] for k in (-1, 0, 1, 2))
        out.append(.5 * ((2 * b) + (c - a) * u + (2 * a - 5 * b + 4 * c - d) * u * u + (3 * b - a - 3 * c + d) * u ** 3))
    return np.array(out)


def lerp(xs, table):
    """Rows of (x, a, b, ...) read at xs, smoothly."""
    T = np.asarray(table, float)
    order = T[:, 0]
    out = []
    for x in xs:
        i = int(np.clip(np.searchsorted(order, x) - 1, 0, len(T) - 2))
        u = np.clip((x - order[i]) / max(1e-9, order[i + 1] - order[i]), 0, 1)
        a, b, c, d = T[max(i - 1, 0)], T[i], T[i + 1], T[min(i + 2, len(T) - 1)]
        # slopes that never overshoot
        def slope(p, q, r):
            l, h = (q[1:] - p[1:]) / max(1e-9, q[0] - p[0]), (r[1:] - q[1:]) / max(1e-9, r[0] - q[0])
            return np.where(l * h <= 0, 0, 2 * l * h / np.where(np.abs(l + h) < 1e-12, 1, l + h))
        s0 = slope(a, b, c) if i > 0 else (c[1:] - b[1:]) / (c[0] - b[0])
        s1 = slope(b, c, d) if i + 2 < len(T) else (c[1:] - b[1:]) / (c[0] - b[0])
        w = c[0] - b[0]
        out.append((2 * u ** 3 - 3 * u * u + 1) * b[1:] + (u ** 3 - 2 * u * u + u) * w * s0 + (3 * u * u - 2 * u ** 3) * c[1:] + (u ** 3 - u * u) * w * s1)
    return np.array(out)


def oval(w, h, power=2., n=32, power2=None):
    """A ring in (right, up): power 2 round, 4 nearly square. power2: another one for the lower half."""
    a = np.arange(n) / n * 2 * PI
    c, s = np.cos(a), np.sin(a)
    q = np.where(s >= 0, 2. / power, 2. / (power2 or power))
    return np.stack([w * np.sign(c) * np.abs(c) ** q, h * np.sign(s) * np.abs(s) ** q], 1)


_sign = None


def _out(P, T):
    """True when the triangles look outwards, as those of a plain box do."""
    global _sign
    if _sign is None:
        b = Part().box(0, 1, 0, 1, 0, 1, "paint", WHITE, 0).pack()
        _sign = np.sign(maker._volume(np.concatenate([c[0][c[1]] for l in b.mats.values() for c in l]).astype(np.float64)))
    return maker._volume(np.asarray(P, np.float64)[T] - np.asarray(P, np.float64).mean(0)) * _sign > 0


def skin(p, rows, mat="gloss", col=WHITE, caps=True, paint=None, two=False, hard=None):
    """A closed body through rings: rows (m, n, 3). paint(centre of a cell) -> colour or None. Ends are closed flat; let the last rings shrink for a round end."""
    P = np.asarray(rows, float)
    m, n = P.shape[:2]
    i, j = np.meshgrid(np.arange(m - 1), np.arange(n), indexing="ij")
    i, j = i.ravel(), j.ravel()
    k = (j + 1) % n
    q = np.stack([i * n + j, (i + 1) * n + j, (i + 1) * n + k, i * n + k], 1)
    T = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])
    V = P.reshape(-1, 3)
    ends = []
    for e in (0, m - 1):
        c = V[e * n:(e + 1) * n].mean(0)
        ends.append(c)
    # orientation, with fans on both ends
    a, b = np.arange(n), (np.arange(n) + 1) % n
    F0 = np.stack([np.full(n, m * n), a, b], 1)
    F1 = np.stack([np.full(n, m * n + 1), (m - 1) * n + b, (m - 1) * n + a], 1)
    W = np.concatenate([V, np.array(ends)])
    A = np.concatenate([T, F0, F1])
    if not _out(W, A):
        T, F0, F1 = T[:, ::-1], F0[:, ::-1], F1[:, ::-1]
    size = np.linalg.norm(np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]), axis=1)
    N = vertex_normals(V, T)
    C = col
    if hard is not None:
        creased(p, V, T, mat, col, hard, paint)
    if paint is not None and hard is None:
        mid = V[T].mean(1)
        base = rgb(col) if isinstance(col, str) else np.asarray(col)
        cell = np.concatenate([np.arange(len(q)), np.arange(len(q))])
        mid2 = np.array([V[r].mean(0) for r in q])
        cols = [paint(c) for c in mid2]
        C = np.array([base if c is None else (rgb(c) if isinstance(c, str) else c) for c in cols])[cell]
    good = size > 1e-10
    NN = N[T]
    if hard is None:
        p.add(mat, V, T[good], NN[good], None, C if not isinstance(C, np.ndarray) or C.ndim == 1 else C[good])
    if two and hard is None:
        p.add(mat, V, T[good][:, ::-1], -NN[good][:, ::-1], None, C if not isinstance(C, np.ndarray) or C.ndim == 1 else C[good])
    if caps:
        for F_, e in ((F0, 0), (F1, 1)):
            ring_ = V[(0 if e == 0 else (m - 1) * n):][:n]
            if np.linalg.norm(ring_ - ring_.mean(0), axis=1).max() > 2e-3:
                p.add(mat, W, F_, None, None, col)
    return p


def hull(p, xs, table, mat="gloss", col=WHITE, n=36, paint=None, caps=True, lift=None, two=False):
    """A body along x. table rows: (x, half width, bottom, top, power above, power below). lift(x): moves the ring sideways or up, (y, z)."""
    rows = []
    for x, (w, lo, hi, a, b) in zip(xs, lerp(xs, table)):
        o = oval(max(w, 1e-3), max((hi - lo) / 2, 1e-3), a, n, b)
        dy, dz = lift(x) if lift else (0, 0)
        rows.append(np.stack([np.full(n, x), o[:, 0] + dy, o[:, 1] + (hi + lo) / 2 + dz], 1))
    return skin(p, rows, mat, col, caps, paint, two)


def limb(p, line, radii, mat="gloss", col=WHITE, seg=14, n=None, squash=1., paint=None, up=None, caps=True):
    """A round body along a line, with a radius at every point given: necks, arms, exhausts, bananas."""
    line = np.asarray(line, float)
    radii = np.asarray(radii, float)
    if n:
        t = np.linspace(0, 1, len(line))
        line2 = cr(line, n)
        radii = np.array([v[0] for v in lerp(np.linspace(0, 1, n), np.stack([t, radii], 1))])
        line = line2
    R_, U_ = make_frames(line, False, up)
    a = np.arange(seg) / seg * 2 * PI
    rows = [c + r * (np.cos(a)[:, None] * x * squash + np.sin(a)[:, None] * u) for c, r, x, u in zip(line, radii, R_, U_)]
    return skin(p, rows, mat, col, caps, paint)


def dome(p, at, size, mat="gloss", col=WHITE, R=None, seg=28, rows=16, power=2., paint=None):
    """An egg: size (ahead, right, up)."""
    a = np.arange(seg) / seg * 2 * PI
    out = []
    for t in np.linspace(-PI / 2, PI / 2, rows + 1):
        c, s = max(1e-4, abs(math.cos(t)) ** (2 / power)), math.copysign(abs(math.sin(t)) ** (2 / power), t)
        P = np.stack([np.cos(a) * c * size[0], np.sin(a) * c * size[1], np.full(seg, s * size[2])], 1)
        out.append((P if R is None else P @ np.asarray(R).T) + np.asarray(at, float))
    return skin(p, out, mat, col, False, paint)


def solid(part, outline, a, b, bevel, mat="gloss", col=WHITE, shape=None, seg=3, axis="y", holes=()):
    """An outline pushed out and rounded off on every edge. axis y: outline in (x, z), from y=a to b. x: in (y, z). z: in (x, y). shape(P) bends it afterwards."""
    me = bpy.data.meshes.new("s")
    bm = bmesh.new()
    n = len(outline)
    make = (lambda u, v, d: (u, d, v)) if axis == "y" else (lambda u, v, d: (d, u, v)) if axis == "x" else (lambda u, v, d: (u, v, d))
    A, B = [bm.verts.new(make(*p, a)) for p in outline], [bm.verts.new(make(*p, b)) for p in outline]
    bm.faces.new(A)
    bm.faces.new(B[::-1])
    for i in range(n):
        bm.faces.new((A[i], B[i], B[(i + 1) % n], A[(i + 1) % n]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    if bm.calc_volume(signed=True) < 0:
        bmesh.ops.reverse_faces(bm, faces=bm.faces)
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new("s", me)
    bpy.context.scene.collection.objects.link(ob)
    if bevel > 0:
        m = ob.modifiers.new("b", "BEVEL")
        m.width, m.segments, m.limit_method, m.angle_limit, m.harden_normals = bevel, seg, "ANGLE", math.radians(28), False
    ev = ob.evaluated_get(bpy.context.evaluated_depsgraph_get())
    em = ev.to_mesh()
    em.calc_loop_triangles()
    P = np.array([v.co[:] for v in em.vertices], float)
    T = np.array([t.vertices[:] for t in em.loop_triangles], int)
    big = np.zeros((len(P), 3))
    for q in em.polygons:                                           # normals that follow the large faces
        for v in q.vertices:
            big[v] += np.array(q.normal[:]) * q.area
    ev.to_mesh_clear()
    bpy.data.objects.remove(ob)
    bpy.data.meshes.remove(me)
    if shape is not None:
        # The normals come along: a bent plate keeps its smooth edges.
        e = 1e-4
        L = np.maximum(1e-12, np.linalg.norm(big, axis=1))[:, None]
        big = big / L
        t1 = np.cross(big, np.where(np.abs(big[:, :1]) > .8, np.array([[0, 1., 0]]), np.array([[1., 0, 0]])))
        t1 /= np.linalg.norm(t1, axis=1)[:, None]
        t2 = np.cross(big, t1)
        Q = np.asarray(shape(P), float)
        big = np.cross(np.asarray(shape(P + e * t1)) - Q, np.asarray(shape(P + e * t2)) - Q) / e / e
        P = Q
    flip = not _out(P, T)
    if flip:
        T = T[:, ::-1]
    fn = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]])
    fn /= np.maximum(1e-12, np.linalg.norm(fn, axis=1))[:, None]
    big /= np.maximum(1e-12, np.linalg.norm(big, axis=1))[:, None]
    N = big[T]
    d = np.einsum("kci,ki->kc", N, fn)
    N = np.where((d < 0)[..., None], -N, N)
    bad = np.abs(d) < .5
    N[bad] = np.repeat(fn[:, None], 3, 1)[bad]
    part.add(mat, P, T, N, None, col)
    return part


def pad(p, x0, x1, y0, y1, z0, z1, r=.04, mat="fabric", col=WHITE_, seg=4, shape=None):
    """A cushion: a box with round edges."""
    r = min(r, .49 * min(abs(x1 - x0), abs(y1 - y0), abs(z1 - z0)))
    return solid(p, [(x0, z0), (x0, z1), (x1, z1), (x1, z0)], min(y0, y1), max(y0, y1), r, mat, col, shape, seg)


def bent(p, line, prof, mat="gloss", col=WHITE, up=None, caps=True, loop=False):
    return p.sweep(np.asarray(line, float), np.asarray(prof, float), mat, col, True, loop, caps, up)


def coil(p, a, b, r, wire, turns=6, mat="steel", col=RED, seg=8):
    """A spring from a to b."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    d = b - a
    L = np.linalg.norm(d)
    d = d / L
    x = np.cross(d, [0, 1., 0] if abs(d[1]) < .9 else [1., 0, 0])
    x /= np.linalg.norm(x)
    y = np.cross(d, x)
    t = np.linspace(0, turns * 2 * PI, int(turns * 14))
    k = t / t[-1]
    P = a + d * (k * L)[:, None] + r * (np.cos(t)[:, None] * x + np.sin(t)[:, None] * y)
    return p.pipe(P, wire, mat, col, seg)


# ------------------------------------------------------------------ parts of vehicles
def tyre(q, r, w, inner, tread="road", col=SOOT, seg=48, wall=None):
    """A tyre round y, w wide. tread: road (grooves), knob (blocks), balloon (round and soft), slick."""
    h = w / 2
    if tread == "balloon":
        prof = [(inner, -h * .55)] + [(inner + (r - inner) * (.5 - .5 * math.cos(t)) if False else (r + inner) / 2 + (r - inner) / 2 * math.cos(t), h * math.sin(t)) for t in np.linspace(-2.2, 2.2, 17)] + [(inner, h * .55)]
    else:
        s = min(.35 * w, .4 * (r - inner))
        prof = [(inner, -h * .82), (inner + (r - inner) * .45, -h), (r - s * .75, -h * .96), (r - s * .2, -h * .80), (r, -h * .55), (r + .004 * (tread != "slick"), 0), (r, h * .55), (r - s * .2, h * .80), (r - s * .75, h * .96), (inner + (r - inner) * .45, h), (inner, h * .82)]
    prof = prof + [(inner - .004, 0), prof[0]]
    o = Part()
    o.lathe(prof, "rubber", col, seg, hard=50)
    if wall:
        for s in (-1, 1):
            o.lathe([(inner + (r - inner) * .30, s * (h * 1.00)), (inner + (r - inner) * .38, s * (h * 1.02 + .002)), (inner + (r - inner) * .52, s * (h * 1.02 + .002)), (inner + (r - inner) * .60, s * (h * .99))][::s], "rubber", wall, seg)
    if tread in ("knob", "balloon") and tread == "knob":
        k = max(14, int(2 * PI * r / .13))
        b = Part()
        a = 2 * PI * r / k
        for s in (-1, 1):
            b.box(-a * .30, a * .30, *sorted((s * h * .06, s * h * .84)), r - .012, r + .020, "rubber", col, .006)
        for i in range(k):
            for s in (-1, 1):
                b2 = Part()
                b2.box(-a * .30, a * .30, *sorted((s * h * .06, s * h * .84)), r - .012, r + .020, "rubber", col, .006)
                t = 2 * PI * (i + (.5 if s > 0 else 0)) / k
                c, d = math.cos(t), math.sin(t)
                o.put(b2, ((0, 0, 0),), R=np.array([[-d, 0, c], [c, 0, d], [0, 1., 0]]))
    elif tread == "road":
        for y in (-.42, 0, .42):
            o.lathe([(r + .0005, y * h - .006 * w / .2), (r - .010, y * h), (r + .0005, y * h + .006 * w / .2)], "rubber", "#17191b", seg)
    q.put(o, ((0, 0, 0),), R=AX)
    return q


def rim(q, r, w, style="disc", col=CHROME, col2=None, seg=48, mat="gloss", spokes=5, hub=.18, mat2="steel"):
    """What the tyre sits on, outside +y. style: disc, spoke (thick spokes), wire (thin ones), moon (a smooth cap), solid."""
    h, o = w / 2, Part()
    c2 = col2 or col
    o.lathe([(r * .93, -h * .9), (r * 1.01, -h * .95), (r * 1.01, -h * .80), (r * .90, -h * .55), (r * .90, h * .55), (r * 1.01, h * .80), (r * 1.01, h * .95), (r * .93, h * .9), (r * .86, h * .5), (r * .86, -h * .5), (r * .93, -h * .9)], mat, col, seg)
    if style == "disc":
        o.lathe([(r * .87, h * .45), (r * .70, h * .25), (r * .42, h * .32), (r * .30, h * .55), (r * hub, h * .60), (.002, h * .62)], mat, col, seg)
        o.lathe([(.002, -h * .3), (r * .87, -h * .35)], mat, c2, seg)
        for k in range(6):
            a = 2 * PI * k / 6
            o.cyl((r * .56 * math.cos(a), r * .56 * math.sin(a), h * .24), (r * .56 * math.cos(a), r * .56 * math.sin(a), h * .33), r * .10, "rubber", "#15171a", 14)
    elif style == "moon":
        o.lathe([(r * .88, h * .60), (r * .74, h * .86), (r * .45, h * 1.02), (r * .16, h * 1.08), (.002, h * 1.09)], mat, col, seg)
        o.lathe([(.002, -h * .3), (r * .87, -h * .35)], mat, c2, seg)
    elif style == "spoke":
        for k in range(spokes):
            a = 2 * PI * k / spokes
            s = Part()
            solid(s, [(-.085 * r, r * .10), (-.13 * r, r * .5), (-.17 * r, r * .92), (.17 * r, r * .92), (.13 * r, r * .5), (.085 * r, r * .10)], h * .05, h * .62, .012 * (r / .3), mat, col, axis="z")
            c, d = math.cos(a), math.sin(a)
            o.put(s, ((0, 0, 0),), R=np.array([[c, -d, 0], [d, c, 0], [0, 0, 1.]]))
        o.lathe([(r * .24, -h * .2), (r * .24, h * .62), (r * .18, h * .74), (.002, h * .78)], mat, c2, 24)
        o.lathe([(.002, -h * .4), (r * .55, -h * .4), (r * .55, -h * .25), (.002, -h * .25)], "steel", STEEL, 32)
    elif style == "wire":
        n = 18
        for k in range(n):
            a = 2 * PI * k / n
            for s in (-1, 1):
                b = a + (.35 if k % 2 else -.35)
                o.cyl((r * hub * .8 * math.cos(a), r * hub * .8 * math.sin(a), s * h * .75), (r * .88 * math.cos(b), r * .88 * math.sin(b), s * h * .12), max(.0022, r * .007), "steel", CHROME, 5, caps=False)
        o.cyl((0, 0, -h * .95), (0, 0, h * .95), r * hub * .55, mat2, c2, 20)
        for s in (-1, 1):
            o.cyl((0, 0, s * h * .66), (0, 0, s * h * .86), r * hub * .95, mat2, c2, 24)
    else:
        o.lathe([(.002, -h * .5), (r * .88, -h * .5), (r * .88, h * .5), (.002, h * .5)], mat, c2, seg)
        o.lathe([(r * .30, h * .48), (r * .28, h * .8), (.002, h * .85)], mat2, CHROME, 24)
    q.put(o, ((0, 0, 0),), R=AX)
    return q


def aim(d):
    """Turns what looks up (z) to the way d looks."""
    d = np.asarray(d, float)
    d = d / np.linalg.norm(d)
    x = np.cross([0, 1., 0] if abs(d[1]) < .9 else [1., 0, 0], d)
    x /= np.linalg.norm(x)
    return np.stack([x, np.cross(d, x), d], 1)


def sign(col, what):
    """The colour of a lamp that listens (MI_signal): head, tail (and brake), left or right. Which one stands in the alpha."""
    return np.array([*rgb(col)[:3], {"head": .1, "tail": .3, "left": .5, "right": .7}[what]])


def lamp(p, at, way, r, lens="#fff2c0", ring=CHROME, deep=None, mat="signal", shell=None):
    """A round lamp. way: where it shines. shell: a housing behind it in this colour."""
    if mat == "signal":
        lens = sign(lens, "head")
    q = Part()
    k = r / .15
    if shell:
        q.lathe([(.002, -1.15 * r), (r * .45, -1.05 * r), (r * .82, -.66 * r), (r * 1.0, -.18 * r), (r * 1.02, .05 * r), (r * .9, .08 * r)], "gloss" if shell != ring else "steel", shell, 28)
    else:
        q.lathe([(.01 * k, -.01), (r, -.01), (r, .02 * k)], "steel", ring, 28)
    q.lathe([(r * 1.0, .0), (r * 1.06, .10 * r), (r * 1.0, .28 * r), (r * .86, .32 * r), (r * .82, .20 * r)], "steel", ring, 32)
    q.lathe([(r * .84, .16 * r), (r * .78, .32 * r), (r * .57, .46 * r), (r * .30, .54 * r), (.002, .57 * r)], mat, lens, 28)
    p.put(q, (at,), R=aim(way))
    return p


def glowdot(p, at, way, r, col, mat=None, ring=CHROME):
    """A small lamp. Red behind is a tail lamp, orange beside the middle an indicator, anything else simply burns."""
    q = Part()
    if mat is None:
        c, mat = rgb(col)[:3], "glow"
        if col.lower() in ("#ff2a1c",) and way[0] < .05:
            mat, col = "signal", sign(col, "tail")
        elif col.lower() in ("#ff9a1c", "#ff8a1f", "#ffb02e") and abs(at[1]) > .05 and way[2] < .5:
            mat, col = "signal", sign(col, "right" if at[1] > 0 else "left")
    q.lathe([(r * 1.25, -.004), (r * 1.25, r * .30), (r * 1.0, r * .38)], "steel", ring, 20)
    q.lathe([(r, r * .3), (r * .8, r * .62), (r * .4, r * .82), (.002, r * .88)], mat, col, 20)
    p.put(q, (at,), R=aim(way))
    return p


def bars(p, x, z, half, rise=.05, back=.12, r=.013, col=CHROME, grip=INK, long=.12, y=0., lever=True, mat="steel"):
    """Handlebars round (x, y, z): the grips `half` out to either side, `rise` higher and `back` further back. Returns where the hands are."""
    pts = [(x - back, y - half, z + rise), (x - back * .72, y - half * .62, z + rise), (x - .01, y - half * .30, z + rise * .25), (x, y - half * .12, z), (x, y + half * .12, z), (x - .01, y + half * .30, z + rise * .25), (x - back * .72, y + half * .62, z + rise), (x - back, y + half, z + rise)]
    L = cr(pts, 41)
    p.pipe(L, r, mat, col, 12)
    out = []
    for s in (-1, 1):
        a = L[0] if s < 0 else L[-1]
        b = L[5] if s < 0 else L[-6]
        d = (b - a) / np.linalg.norm(b - a)
        p.cyl(a - d * .012, a + d * long, r * 1.7, "rubber", grip, 14)
        for k in range(4):
            p.cyl(a + d * (.015 + k * long / 4.4), a + d * (.022 + k * long / 4.4), r * 1.95, "rubber", grip, 14)
        p.cyl(a - d * .016, a - d * .010, r * 2.1, "steel", CHROME, 14)
        if lever:
            q0 = a + d * (long + .025)
            f = np.array([1., 0, 0])
            p.cyl(q0 - d * .012, q0 + d * .012, r * 1.6, "steel", INK, 12)
            p.pipe([q0, q0 + f * .035 - d * .01, a + d * long * .55 + f * .050, a + d * .005 + f * .052], r * .42, "steel", SILVER, 8)
        out.append(a + d * long * .5)
    return out


def mudguard(p, at, r, w, a0, a1, mat="gloss", col=WHITE, thick=.006, n=20, crown=.35, coat=False):
    """A guard over a wheel at `at` (x, y, z), from angle a0 to a1 (0 ahead, 90 up), domed across."""
    rows = []
    m = 9
    for t in np.radians(np.linspace(a0, a1, n)):
        row = []
        for u in np.linspace(-1, 1, m):
            rr = r - crown * w * .5 * abs(u) ** 2.4
            row.append((at[0] + rr * math.cos(t), at[1] + u * w / 2, at[2] + rr * math.sin(t)))
        for u in np.linspace(1, -1, m):
            rr = r - thick - crown * w * .5 * abs(u) ** 2.4
            row.append((at[0] + rr * math.cos(t), at[1] + u * (w / 2 - thick), at[2] + rr * math.sin(t)))
        rows.append(row)
    return skin(p, rows, mat, col)


def steering(p, r=.17, thick=.016, col=INK, spokes=3, boss=RED, tilt=.0, mat="rubber", at=(0, 0, 0)):
    """A steering wheel round `at`, leaning back `tilt` radians from upright (0: he looks straight at it)."""
    q = Part()
    q.pipe([(r * math.cos(t), r * math.sin(t), 0) for t in np.linspace(0, 2 * PI, 37)[:-1]], thick, mat, col, 10, loop=True)
    for k in range(spokes):
        a = -PI / 2 + 2 * PI * k / spokes
        q.pipe([(0, 0, -.02), (r * .5 * math.cos(a), r * .5 * math.sin(a), -.012), (r * .97 * math.cos(a), r * .97 * math.sin(a), 0)], thick * .7, "steel", CHROME, 8)
    q.lathe([(.002, -.03), (r * .26, -.03), (r * .26, -.004), (r * .18, .010), (.002, .013)], "gloss", boss, 24)
    # Its face looks back and up: to him.
    c, s = math.cos(tilt), math.sin(tilt)
    R = np.stack([np.array([s, 0, c]), np.array([0, 1., 0]), np.array([-c, 0, s])], 1)       # up on the wheel, right, towards him
    p.put(q, (at,), R=R)
    return p


def stripe(p, line, w, lift, normal, mat="gloss", col=SUN):
    """A band along the line (n,3), pointed at both ends, lying `lift` above what is under it."""
    L = np.array(line, float)
    n = len(L)
    t = np.gradient(L, axis=0)
    nn = np.array([normal(q) for q in L], float)
    side = np.cross(nn, t)
    side /= np.linalg.norm(side, axis=1)[:, None]
    u = np.linspace(0, 1, n)
    h = w * np.sin(PI * np.clip(u * .93 + .07, 0, 1)) ** .75
    rows = np.stack([L - side * h[:, None] + nn * .0005, L - side * (h * .8)[:, None] + nn * lift, L + side * (h * .8)[:, None] + nn * lift, L + side * h[:, None] + nn * .0005], 1)
    p.sheet(rows, mat, col)
    return p


def star(r, ri=.42, n=5):
    return np.array([((r if k % 2 == 0 else r * ri) * math.sin(PI * k / n), (r if k % 2 == 0 else r * ri) * math.cos(PI * k / n)) for k in range(2 * n)])


def badge(p, outline, at, way, thick=.006, mat="gloss", col=SUN, up=(0, 0, 1)):
    """A flat sign with this outline (right, up) lying on a wall that looks `way`."""
    w = np.asarray(way, float) / np.linalg.norm(way)
    u = np.asarray(up, float) - w * float(np.dot(up, w))
    u /= np.linalg.norm(u)
    r = np.cross(u, w) * -1                                  # his right hand when he looks at it, in the left-handed axes
    q = Part()
    q.prism(np.asarray(outline), 0, thick, mat, col)
    R = np.stack([r, u, w], 1)
    if np.linalg.det(R) < 0:
        R[:, 0] *= -1
    p.put(q, (at,), R=R)
    return p


def corner_normals(V, T, hard=40.):
    """Normals per corner: smooth over what bends less than `hard` degrees, sharp over the rest."""
    F = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]])
    size = np.linalg.norm(F, axis=1)
    U = F / np.maximum(1e-14, size)[:, None]
    _, same = np.unique(np.round(V, 5), axis=0, return_inverse=True)
    v = same.ravel()[T].ravel()
    f = np.repeat(np.arange(len(T)), 3)
    order = np.argsort(v, kind="stable")
    v, f = v[order], f[order]
    start = np.flatnonzero(np.r_[True, v[1:] != v[:-1]])
    count = np.diff(np.r_[start, len(v)])
    out = np.zeros((len(v), 3))
    c = math.cos(math.radians(hard))
    for n in np.unique(count):
        s = start[count == n]
        idx = s[:, None] + np.arange(n)
        g = f[idx]                                                          # (k, n) faces round one point
        u = U[g]
        on = np.einsum("kic,kjc->kij", u, u) > c
        out[idx.ravel()] = np.einsum("kij,kjc->kic", on * 1., F[g]).reshape(-1, 3)
    back = np.empty_like(out)
    back[order] = out
    L = np.linalg.norm(back, axis=1)[:, None]
    back = np.where(L > 1e-14, back / np.maximum(L, 1e-14), np.repeat(U, 3, 0))
    return back.reshape(-1, 3, 3)


def creased(p, V, T, mat="gloss", col=WHITE, hard=40., paint=None, only=None, N=None):
    """Triangles with sharp edges where they are sharp. paint(middle of a triangle) -> colour or None. only: which triangles."""
    V, T = np.asarray(V, float), np.asarray(T, int)
    N = corner_normals(V, T, hard) if N is None else N
    ok = np.linalg.norm(np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]), axis=1) > 1e-10
    if only is not None:
        ok &= only
    if not ok.any():
        return p
    C = col
    if paint is not None:
        base = rgb(col) if isinstance(col, str) else np.asarray(col)
        C = np.array([base if c is None else rgb(c) if isinstance(c, str) else c for c in (paint(m) for m in V[T[ok]].mean(1))])
    p.add(mat, V, T[ok], N[ok], None, C)
    return p


def carve(out, inn, xs, table, x0, x1, half, floor, col=WHITE, inner=INK, inmat="fabric", mat="gloss", n=40, hard=44., power=2.6, paint=None, lift=None, end=1., caps=True):
    """A body as hull(), with a hole in its top that one can sit in: from x0 to x1, `half` wide to either side, down to `floor` (a number, or a function of x).
    out: the part for the skin, inn: the part for the inside."""
    k = 14
    xs = np.unique(np.round(np.concatenate([np.asarray(xs, float), x0 + (x1 - x0) * (.5 - .5 * np.cos(np.linspace(0, PI, 25)))]), 6))
    xm, xl = (x0 + x1) / 2, (x1 - x0) / 2
    flo = floor if callable(floor) else (lambda x: floor)
    rows, open_ = [], []
    for x, (w, lo, hi, a, b) in zip(xs, lerp(xs, table)):
        u = abs(x - xm) / xl
        o = x0 < x < x1 and u < 1
        hw = half(x) if callable(half) else half
        h = min(hw * (1 - u ** power) ** (1 / power) if o else 0., w * .97)
        h = max(h, min(.012, w * .3))
        mz, rz = (hi + lo) / 2, (hi - lo) / 2
        top = lambda y: mz + rz * max(0., 1 - abs(y / w) ** a) ** (1 / a)
        # From the edge on his right, down round the bottom, to the edge on his left.
        th0 = math.acos(min(1., (h / w)) ** (a / 2.)) if h < w else 0.
        th = np.linspace(th0, -PI - th0, n)
        c, s = np.cos(th), np.sin(th)
        e = np.where(s >= 0, 2. / a, 2. / b)
        P = np.stack([w * np.sign(c) * np.abs(c) ** e, mz + rz * np.sign(s) * np.abs(s) ** e], 1)
        P[0], P[-1] = (h, top(h)), (-h, top(h))
        z1 = top(h)
        f = min(flo(x), z1 - .002) if o else None
        if o:
            d = [0, .12, .45, .8, 1., 1., 1.]
            y = [1, 1., .985, .96, .90, .55, .18]
            I = [(-h * yy, z1 + (f - z1) * dd) for yy, dd in zip(y, d)]
            I = I + [(-a_, b_) for a_, b_ in I[::-1]]
        else:
            I = [(yy, top(yy)) for yy in np.linspace(-h, h, k)]
        dy, dz = lift(x) if lift else (0, 0)
        ring = np.concatenate([P, np.array(I)[1:-1]])
        rows.append(np.column_stack([np.full(len(ring), x), ring[:, 0] + dy, ring[:, 1] + dz]))
        open_.append(o)
    R = np.array(rows)
    m, q = R.shape[:2]
    i, j = np.meshgrid(np.arange(m - 1), np.arange(q), indexing="ij")
    i, j = i.ravel(), j.ravel()
    l = (j + 1) % q
    Q = np.stack([i * q + j, (i + 1) * q + j, (i + 1) * q + l, i * q + l], 1)
    O = np.array(open_)
    inside = (j >= n - 1) & (O[i] | O[np.minimum(i + 1, m - 1)])
    T = np.concatenate([Q[:, [0, 1, 2]], Q[:, [0, 2, 3]]])
    I = np.concatenate([inside, inside])
    V = R.reshape(-1, 3)
    if caps:
        c = np.array([V[:q].mean(0), V[-q:].mean(0)])
        a, b = np.arange(q), (np.arange(q) + 1) % q
        V = np.concatenate([V, c])
        T = np.concatenate([T, np.stack([np.full(q, m * q), a, b], 1), np.stack([np.full(q, m * q + 1), (m - 1) * q + b, (m - 1) * q + a], 1)])
        I = np.concatenate([I, np.zeros(2 * q, bool)])
    if not _out(V, T):
        T = T[:, ::-1]
    N = corner_normals(V, T, hard)
    creased(out, V, T, mat, col, hard, paint, ~I, N)
    creased(inn, V, T, inmat, inner, hard, None, I, N)
    # Where its edge runs, for a rim: (x, y, z) all round.
    rim_ = [R[t][0] for t in range(m) if O[t]] + [R[t][n - 1] for t in range(m) if O[t]][::-1]
    return np.array(rim_)


def walls(out, inn, rows, hole, thick=.03, col=WHITE, inner=CREAM, mat="gloss", inmat="gloss", paint=None, hard=38., closed=True, split_=None):
    """A thin-walled body from rings above each other or behind each other (m, n, 3), with windows cut out: hole(middle of a cell) -> True.
    split_(middle) -> True: that cell goes to the inner part in the colour that paint gives, for two-tone bodies."""
    P = np.asarray(rows, float)
    m, n = P.shape[:2]
    c = n if closed else n - 1
    quads = [(i * n + j, (i + 1) * n + j, (i + 1) * n + (j + 1) % n, i * n + (j + 1) % n) for i in range(m - 1) for j in range(c)]
    V = P.reshape(-1, 3)
    Q = np.array(quads)
    keep = np.array([not hole(V[list(q)].mean(0)) for q in quads])
    T = np.concatenate([Q[:, [0, 1, 2]], Q[:, [0, 2, 3]]])
    mid = V.mean(0)
    # outwards: away from the middle, on the whole
    fn = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]])
    one = Part().box(0, 1, 0, 1, 0, 1, "paint", WHITE, 0).pack()
    B = [x for l in one.mats.values() for x in l][0]
    bn = np.cross(B[0][B[1][:, 1]] - B[0][B[1][:, 0]], B[0][B[1][:, 2]] - B[0][B[1][:, 0]])
    handed = np.sign(np.einsum("ij,ij->", bn, B[0][B[1]].mean(1) - .5))
    if np.sign(np.einsum("ij,ij->", fn, V[T].mean(1) - mid)) != handed:
        T = T[:, ::-1]
        fn = -fn
    K = np.concatenate([keep, keep])
    vn = np.zeros_like(V)
    for k in range(3):
        np.add.at(vn, T[:, k], fn * handed)
    vn /= np.maximum(1e-12, np.linalg.norm(vn, axis=1))[:, None]
    W = V - vn * thick
    NO = corner_normals(V, T, hard)
    midq = V[T].mean(1)
    other = np.array([bool(split_(c_)) for c_ in midq]) if split_ else np.zeros(len(T), bool)
    creased(out, V, T, mat, col, hard, None if split_ else paint, K & ~other, NO)
    if split_:
        creased(inn, V, T, mat, WHITE_, hard, paint, K & other, NO)
    Ti = T[:, ::-1]
    creased(inn, W, Ti, inmat, inner, hard, None, K)
    # The reveals round every opening and along the open edges.
    grid = keep.reshape(m - 1, c)
    E = []
    for i in range(m - 1):
        for j in range(c):
            if not grid[i, j]:
                continue
            a, b, d, e = Q[i * c + j]
            for (u, v, ni, nj) in ((a, b, i, j - 1), (b, d, i + 1, j), (d, e, i, j + 1), (e, a, i - 1, j)):
                if closed:
                    nj %= c
                if not (0 <= ni < m - 1 and 0 <= nj < c) or not grid[ni, nj]:
                    E.append((u, v))
    if E:
        E = np.array(E)
        S = np.stack([V[E[:, 0]], V[E[:, 1]], W[E[:, 1]], W[E[:, 0]]], 1)
        k = len(S)
        VV = S.reshape(-1, 3)
        base = np.arange(k)[:, None] * 4
        TT = np.concatenate([base + [0, 1, 2], base + [0, 2, 3]])
        for t in (TT, TT[:, ::-1]):
            fnn = np.cross(VV[t[:, 1]] - VV[t[:, 0]], VV[t[:, 2]] - VV[t[:, 0]])
            fnn /= np.maximum(1e-12, np.linalg.norm(fnn, axis=1))[:, None]
            inn.add(inmat, VV, t, np.repeat(fnn[:, None], 3, 1), None, rgb(inner))
    return out


def pane(p, corners, col="#a9d4e4", mat="glass", bulge=0., n=6):
    """A window between four corners (left low, right low, right high, left high), seen from both sides."""
    a, b, c, d = (np.asarray(v, float) for v in corners)
    nn = np.cross(b - a, d - a)
    nn /= np.linalg.norm(nn)
    G = np.array([[(a * (1 - u) + b * u) * (1 - v) + (d * (1 - u) + c * u) * v + nn * bulge * (1 - (2 * u - 1) ** 2) * (1 - (2 * v - 1) ** 2) for u in np.linspace(0, 1, n if bulge else 2)] for v in np.linspace(0, 1, n if bulge else 2)])
    p.sheet(G, mat, col, two=True)
    return p


def plan(front, rear, half, nose=.35, tail=.15, n=8, power=2.6):
    """The outline of a car seen from above, front right corner first: (k, 2), with round corners. nose, tail: how long the rounding is."""
    a = np.linspace(0, PI / 2, n)
    e = 2 / power
    fr = [(front - nose + nose * math.cos(t) ** e, half - nose * .8 + nose * .8 * math.sin(t) ** e) for t in a]
    rr = [(rear + tail - tail * math.sin(t) ** e, half - tail + tail * math.cos(t) ** e) for t in a]
    side = fr + rr
    return np.array(side + [(x, -y) for x, y in side[::-1]])


def rounded(q4, rad, n=5):
    """The outline of a window through its corners, with round corners."""
    P = np.asarray(q4, float)
    out = []
    for i in range(len(P)):
        a, b, c = P[i - 1], P[i], P[(i + 1) % len(P)]
        u, v = (a - b) / np.linalg.norm(a - b), (c - b) / np.linalg.norm(c - b)
        for t in np.linspace(0, 1, n):
            out.append(b + u * rad * (1 - t) ** 2 + v * rad * t ** 2)
    return np.array(out)


def cabin(out, inn, glass, LV, zw, side=(), front=(), back=(), thick=.04, inner=CREAM, col=WHITE, seal=INK, sealr=.013, tint="#a9ccd4", two=None, doors=()):
    """A cab round x with real windows. LV: (z, front, back, half width, how long the rounding is in front, and behind). zw: windows from this height to that.
    side: (x0, x1) of the windows on both sides, or (x0, x1, s) for one. front, back: (y0, y1). two: height above which it is white. Returns front(z), back(z), half(z)."""
    T = [(v[0], *v[1:]) for v in LV]
    at_ = lambda z: [float(v) for v in lerp([z], T)[0]]
    zs = sorted(set([round(v[0], 4) for v in LV] + list(zw) + ([two] if two else [])))
    cuts = sorted({x for w in side for x in w[:2]}, reverse=True)
    ya, yb = sorted({y for w in front for y in w}, reverse=True), sorted({y for w in back for y in w}, reverse=True)

    def ring(z):
        f, b, w, no, ta = at_(z)
        c = lambda t: math.cos(t) ** .75 if t < PI / 2 - 1e-9 else 0.
        s = lambda t: math.sin(t) ** .75 if t > 1e-9 else 0.
        S = [(f - no + no * c(t), w - no * .9 + no * .9 * s(t)) for t in np.linspace(0, PI / 2, 8)]
        S += [(min(max(x, b + ta + .004 * (len(cuts) - k)), f - no - .004 * (k + 1)), w) for k, x in enumerate(cuts)]
        S += [(b + ta - ta * s(t), w - ta + ta * c(t)) for t in np.linspace(0, PI / 2, 6)]
        P = S + [(b, min(max(y, -(w - ta - .01)), w - ta - .01)) for y in yb]
        P += [(x, -y) for x, y in S[::-1]] + [(f, min(max(y, -(w - no * .9 - .01)), w - no * .9 - .01)) for y in ya[::-1]]
        return np.array([(x, y, z) for x, y in P])
    rows = [ring(z) for z in zs]

    def hole(c):
        x, y, z = c
        if not zw[0] < z < zw[1]:
            return False
        f, b, w, no, ta = at_(z)
        if abs(y) > w - .09 and any(q[0] < x < q[1] and (len(q) < 3 or q[2] * y > 0) for q in side):
            return True
        return x > f - .12 and any(q[0] < y < q[1] for q in front) or x < b + .12 and any(q[0] < y < q[1] for q in back)
    walls(out, inn, rows, hole, thick, col, inner, split_=(lambda c: c[2] > two) if two else None, paint=(lambda c: WHITE_) if two else None)

    def window(q4, n):
        q4, n = np.array(q4, float), np.asarray(n, float)
        pane(glass, q4 - n * thick * .5, tint)
        inn.pipe(rounded(q4 + n * .003, .055), sealr, "rubber", seal, 7, loop=True)
    a, b = at_(zw[0]), at_(zw[1])
    for q in side:
        for s in ((-1, 1) if len(q) < 3 else (q[2],)):
            window([(q[0], s * a[2], zw[0]), (q[1], s * a[2], zw[0]), (q[1], s * b[2], zw[1]), (q[0], s * b[2], zw[1])], (0, s, 0))
    for q in front:
        window([(a[0], q[0], zw[0]), (a[0], q[1], zw[0]), (b[0], q[1], zw[1]), (b[0], q[0], zw[1])], (1, 0, 0))
    for q in back:
        window([(a[1], q[0], zw[0]), (a[1], q[1], zw[0]), (b[1], q[1], zw[1]), (b[1], q[0], zw[1])], (-1, 0, 0))
    for x, z0, z1 in doors:
        for s in (-1, 1):
            inn.pipe([(x, s * (at_(z)[2] + .001), z) for z in np.linspace(z0, z1, 5)], .005, "rubber", "#3a3f45", 5)
    return (lambda z: at_(z)[0]), (lambda z: at_(z)[1]), (lambda z: at_(z)[2])


def lid(p, LV, k=(1., .985, .94, .86), dz=(0., .05, .085, .105), mat="gloss", col=WHITE, inner=CREAM, over=0.):
    """A roof on such a cab: LV is its last row."""
    z, f, b, w, no, ta = LV
    f, b, w = f + over, b - over, w + over
    S = [(f - no + no * math.cos(t) ** .75 if t < 1.57 else f - no, w - no * .9 + no * .9 * math.sin(t) ** .75) for t in np.linspace(0, PI / 2, 8)]
    S += [(b + ta - ta * math.sin(t) ** .75, w - ta + ta * (math.cos(t) ** .75 if t < 1.57 else 0)) for t in np.linspace(0, PI / 2, 6)]
    P = np.array(S + [(x, -y) for x, y in S[::-1]])
    m = P.mean(0)
    skin(p, [np.column_stack([(P - m) * q + m, np.full(len(P), z + d)]) for q, d in zip(k, dz)], mat, col, True, hard=45)
    skin(p, [np.column_stack([(P - m) * q + m, np.full(len(P), z + d)]) for q, d in ((.97, -.012), (.97, -.002))], mat, inner, True, hard=45)


def seatchair(p, x, y, z, w=.46, deep=.46, high=.52, lean=10., col=LEATHER, piping=None, mat="fabric", head=True, thick=.09):
    """A car seat with its cushion's top at z, its back at x - deep/2."""
    pad(p, x - deep / 2, x + deep / 2, y - w / 2, y + w / 2, z - thick, z, thick * .45, mat, col)
    a = math.radians(lean)
    b = np.array([-math.sin(a), math.cos(a)])
    f = np.array([math.cos(a), math.sin(a)])
    o = np.array([x - deep / 2 + .02, z - .03])
    P = [o, o + b * high, o + b * high - f * thick, o - f * thick]
    solid(p, P, y - w / 2, y + w / 2, thick * .42, mat, col)
    if head:
        q = o + b * (high + .05)
        solid(p, [q + f * -.01, q + b * .14 - f * .01, q + b * .14 - f * thick * .8, q - f * thick * .8], y - w * .28, y + w * .28, thick * .32, mat, col)
        for s in (-1, 1):
            p.cyl((o[0] + b[0] * high * .9 - f[0] * thick * .5, y + s * w * .12, o[1] + b[1] * high * .9), (q[0] - f[0] * thick * .4, y + s * w * .12, q[1] + .03), .008, "steel", CHROME, 8)
    if piping:
        for k in (-.28, 0, .28):
            u = [(x + deep / 2 - .03, y + k * w, z + .003), (x - deep / 2 + .06, y + k * w, z + .003)]
            p.pipe(u, .005, "gloss", piping, 6)
            p.pipe([(o[0] + .003 * f[0] + b[0] * t, y + k * w, o[1] + b[1] * t) for t in (.07, high - .05)], .005, "gloss", piping, 6)


def flag(p, at, long=.4, high=.25, cols=(RED, WHITE_), way=(-1, 0, 0), waves=12, pattern=None):
    """A flag that blows in the wind from its pole at `at` (the upper corner)."""
    w = np.asarray(way, float)
    G = np.array([[np.asarray(at, float) + w * long * u + [0, .03 * math.sin(u * 7) * u, -high * (v + .06 * u)] for v in np.linspace(0, 1, 5)] for u in np.linspace(0, 1, waves + 1)])
    pick = pattern or (lambda u, v: cols[int(v * len(cols)) % len(cols)])
    C = np.array([[np.append(rgb(pick((i + .5) / waves, (j + .5) / 4))[:3], 1 - .8 * (i + .5) / waves) for j in range(4)] for i in range(waves)])
    p.sheet(G, "cloth", C, two=True)


def crank(r, name, x, z, arm=.13, half=.13, on="", geared=1.6, col=CHROME, ringr=.075, side=1, phase=0., ringcol=None):
    """Pedals that go round with the road."""
    q = r.part(name, at=(x, 0, z), move="drive", axis=(0, 1, 0), amount=geared, on=on)
    c, s_ = math.cos(phase), math.sin(phase)
    for s in (-1, 1):
        dx, dz = arm * c * s, arm * s_ * s
        solid(q, [(x + dx * 0 - .014, z - .014), (x - .014, z + .014), (x + .014, z + .014), (x + .014, z - .014)], *sorted((s * half * .42, s * half * .56)), .004, "steel", col)
        q.pipe([(x, s * half * .50, z), (x + dx, s * half * .56, z + dz)], .011, "steel", col, 8)
        q.cyl((x + dx, s * half * .56, z + dz), (x + dx, s * (half * .56 + .09), z + dz), .007, "steel", STEEL, 8)
        q.box(x + dx - .035, x + dx + .035, *sorted((s * (half * .56 + .015), s * (half * .56 + .09))), z + dz - .010, z + dz + .010, "rubber", INK, .004)
    q.cyl((x, -half * .5, z), (x, half * .5, z), .018, "steel", STEEL, 12)
    o = Part()
    o.lathe([(ringr * .82, -.003), (ringr, -.003), (ringr, .003), (ringr * .82, .003), (ringr * .82, -.003)], "steel", ringcol or col, 36)
    for k in range(5):
        a = 2 * PI * k / 5
        o.cyl((0, 0, 0), (ringr * .84 * math.cos(a), ringr * .84 * math.sin(a), 0), .006, "steel", ringcol or col, 6)
    for k in range(24):
        a = 2 * PI * k / 24
        o.cyl((ringr * math.cos(a), ringr * math.sin(a), 0), ((ringr + .008) * math.cos(a), (ringr + .008) * math.sin(a), 0), .004, "steel", ringcol or col, 4)
    q.put(o, ((x, side * half * .40, z),), R=AX)
    return q


def bike_wheel(r_, w=.045, wall=None, col=SOOT, rimcol=CHROME, wire=28, hub=.026, beads=()):
    """A thin wheel with wire spokes."""
    q = Part()
    inner = r_ - w * .95
    tyre(q, r_, w, inner, "slick", col, 56, wall)
    o = Part()
    o.lathe([(inner + .004, -w * .36), (inner + .004, w * .36), (inner - .014, w * .30), (inner - .018, 0), (inner - .014, -w * .30), (inner + .004, -w * .36)], "steel", rimcol, 56)
    for k in range(wire):
        a = 2 * PI * k / wire
        s = 1 if k % 2 else -1
        b = a + (.42 if k % 4 < 2 else -.42)
        o.cyl((hub * math.cos(a), hub * math.sin(a), s * .030), ((inner - .012) * math.cos(b), (inner - .012) * math.sin(b), 0), .0016, "steel", SILVER, 4, caps=False)
    o.lathe([(.002, -.045), (hub * .5, -.045), (hub * .55, -.034), (hub * 1.2, -.032), (hub * 1.2, -.027), (hub * .6, -.022), (hub * .6, .022), (hub * 1.2, .027), (hub * 1.2, .032), (hub * .55, .034), (hub * .5, .045), (.002, .045)], "steel", rimcol, 20)
    for k, c in enumerate(beads):
        a = 2 * PI * k / len(beads) + .11
        rr = hub + (inner - hub) * (.35 + .5 * ((k * 7) % 5) / 5)
        o.ball((rr * math.cos(a), rr * math.sin(a), .010 if k % 2 else -.010), .011, "gloss", c, 8, 6)
    q.put(o, ((0, 0, 0),), R=AX)
    return q


def boy(p, x, y, z, back=0., stands=False, yaw=0., arms=None):
    """A rough child of 1.30 m, only for the photographs: sitting with the top of the seat at z, or standing on it."""
    q = Part()
    SK, SH, BL = "#e8b48c", "#e23b3b", "#2b4f9e"
    if stands:
        for s in (-1, 1):
            limb(q, [(0, s * .07, .62), (.01, s * .08, .33), (-.01, s * .08, .06)], [.065, .05, .04], "fabric", BL, 10)
            dome(q, (.04, s * .08, .035), (.10, .04, .035), "rubber", WHITE_, seg=14, rows=6)
        base = .60
    else:
        for s in (-1, 1):
            limb(q, [(.02, s * .07, .07), (.33, s * .09, .10), (.36, s * .09, -.22)], [.07, .055, .04], "fabric", BL, 10)
            dome(q, (.40, s * .09, -.25), (.10, .04, .035), "rubber", WHITE_, seg=14, rows=6)
        base = .04
    limb(q, [(0, 0, base), (0, 0, base + .20), (0, 0, base + .38)], [.11, .115, .06], "fabric", SH, 14, squash=1.2)
    limb(q, [(0, 0, base + .36), (0, 0, base + .47)], [.045, .042], "paint", SK, 12)
    dome(q, (.01, 0, base + .56), (.115, .10, .13), "paint", SK, seg=18, rows=10)
    dome(q, (-.015, 0, base + .60), (.12, .108, .11), "fabric", "#5a3820", seg=18, rows=10)
    for s in (-1, 1):
        hand = arms[(s + 1) // 2] if arms else (.28, s * .16, base + .16)
        limb(q, [(0, s * .13, base + .33), (.06, s * .19, base + .16), hand], [.045, .038, .03], "paint", SK, 10, n=9)
    a = math.radians(back)
    B = np.array([[math.cos(a), 0, -math.sin(a)], [0, 1., 0], [math.sin(a), 0, math.cos(a)]])
    c, s_ = math.cos(yaw), math.sin(yaw)
    Y = np.array([[c, -s_, 0], [s_, c, 0], [0, 0, 1.]])
    p.put(q, ((x, y, z),), R=Y @ B)


look.TABLE["signal"] = dict(kind="light", day=1.6, dark=9.0)          # lamps that listen to the car (/Game/Wagens/MI_signal)
look.TABLE["cloth"] = dict(kind="solid", tex="Fabric")                 # moves in the wind: alpha 1 = fast, 0 = flutters (/Game/Wagens/MI_cloth)
TILE_CLOTH = True


DIALS = []                                                           # where the dials of the ride being built are: for the view from his seat


def gauge(p, at, way, r, needle=.6, face="#fff3d6", col=CHROME):
    """A round dial with ticks and a red needle."""
    DIALS.append(([float(v) for v in at], [float(v) for v in way], float(r)))
    q = Part()
    q.lathe([(r * 1.12, -.012), (r * 1.16, .004), (r * 1.06, .010), (r * .98, .004)], "steel", col, 28)
    q.lathe([(r, .002), (.002, .002)][::-1], "glow", face, 28)
    for k in range(9):
        a = math.radians(-120 + 30 * k)
        q.box(-.004 * r / .05, .004 * r / .05, r * .72, r * .90, .003, .0045, "rubber", INK, 0, R=np.array([[math.cos(a), math.sin(a), 0], [-math.sin(a), math.cos(a), 0], [0, 0, 1.]])) if False else None
        c, s = math.sin(a), math.cos(a)
        q.cyl((c * r * .74, s * r * .74, .0035), (c * r * .90, s * r * .90, .0035), r * .035, "rubber", INK, 5)
    c, s = math.sin(needle), math.cos(needle)
    q.cyl((-c * r * .12, -s * r * .12, .006), (c * r * .74, s * r * .74, .006), r * .035, "gloss", RED, 6, r2=r * .012)
    q.cyl((0, 0, .003), (0, 0, .010), r * .10, "rubber", INK, 12)
    # up on the dial is up for him
    w = np.asarray(way, float) / np.linalg.norm(way)
    u = np.array([0, 0, 1.]) - w * w[2]
    u = u / np.linalg.norm(u) if np.linalg.norm(u) > .05 else np.array([1., 0, 0])
    x = np.cross(u, w)
    if np.linalg.det(np.stack([x, u, w], 1)) < 0:
        x = -x
    p.put(q, (at,), R=np.stack([x, u, w], 1))
    return p


def mirror(p, root, at, w=.07, h=.045, col=INK):
    """A mirror on a stalk; its glass looks back at him."""
    root, at = np.asarray(root, float), np.asarray(at, float)
    p.pipe(cr([root, (root + at) / 2 + [.015, 0, .02], at], 9), .0065, "steel", SOOT, 8)
    q = Part()
    q.lathe([(.002, .026), (.55, .022), (.9, .008), (1.0, -.004), (.94, -.010)], "gloss", col, 24)
    q.lathe([(.94, -.0098), (.002, -.0098)], "darkglass", "#b7d7ea", 24)
    p.put(q, (at,), R=FW, scale=np.array([[h, w, 1.]]))
    return p


def fins(p, at, way, r, high, n=7, col="#9aa1a8", dark="#3a3f45"):
    """An air-cooled cylinder: a stack of thin plates and a head."""
    q = Part()
    q.cyl((0, 0, 0), (0, 0, high), r * .72, "steel", dark, 20)
    for k in range(n):
        z = high * (.10 + .74 * k / (n - 1))
        q.lathe([(r * .70, z - high * .020), (r, z - high * .020), (r, z + high * .020), (r * .70, z + high * .020)], "steel", col, 22)
    q.lathe([(r * .92, high * .90), (r * .98, high * .93), (r * .98, high * 1.06), (r * .70, high * 1.16), (.002, high * 1.17)], "steel", col, 22)
    q.cyl((0, 0, high * 1.1), (0, 0, high * 1.30), r * .16, "rubber", INK, 10)
    p.put(q, (at,), R=aim(way))
    return p


def cut(V, T, N, f):
    """Triangles cut along the line where f (one number a corner point) is zero: (inside, outside), each (V, T, N). So a pattern has clean edges on any mesh."""
    V, T, N, f = np.asarray(V, float), np.asarray(T), np.asarray(N, float), np.asarray(f, float)
    f = np.where(np.abs(f) < 1e-9, 1e-9, f)
    s = f[T] > 0
    k = s.sum(1)
    P, F = V[T], f[T]
    res = []
    for want in (True, False):
        whole = k == (3 if want else 0)
        PP, NN = [P[whole]], [N[whole]]
        for lone in (True, False):                                       # one corner on its own side, turned to the front
            sel = np.flatnonzero(k == (1 if lone else 2))
            if not len(sel):
                continue
            o = np.argmax(s[sel] == lone, 1)
            r = (o[:, None] + np.arange(3)) % 3
            p, n, g = P[sel[:, None], r], N[sel[:, None], r], F[sel[:, None], r]
            u, v = (g[:, 0] / (g[:, 0] - g[:, 1]))[:, None], (g[:, 0] / (g[:, 0] - g[:, 2]))[:, None]
            a, b = p[:, 0] + (p[:, 1] - p[:, 0]) * u, p[:, 0] + (p[:, 2] - p[:, 0]) * v
            na, nb = n[:, 0] + (n[:, 1] - n[:, 0]) * u, n[:, 0] + (n[:, 2] - n[:, 0]) * v
            if lone == want:
                PP.append(np.stack([p[:, 0], a, b], 1)); NN.append(np.stack([n[:, 0], na, nb], 1))
            else:
                PP += [np.stack([a, p[:, 1], p[:, 2]], 1), np.stack([a, p[:, 2], b], 1)]
                NN += [np.stack([na, n[:, 1], n[:, 2]], 1), np.stack([na, n[:, 2], nb], 1)]
        Q, M = np.concatenate(PP), np.concatenate(NN)
        ok = np.linalg.norm(np.cross(Q[:, 1] - Q[:, 0], Q[:, 2] - Q[:, 0]), axis=1) > 1e-10
        Q, M = Q[ok], M[ok]
        M = M / np.maximum(1e-12, np.linalg.norm(M, axis=2))[..., None]
        res.append((Q.reshape(-1, 3), np.arange(len(Q) * 3).reshape(-1, 3), M))
    return res


def split(a, b, rows, field, mat="gloss", col=WHITE_):
    """One skin over two parts, cut along field(point) = 0: where it is above zero goes to b in colour col, the rest to a (the lacquer of the garage)."""
    whole = Part()
    skin(whole, np.asarray(rows, float), mat, WHITE, False)
    paintwork(a, b, whole, field, [(None, col)], mat)


def paintwork(a, b, whole, field, bands, mat="gloss"):
    """The skin of `whole` over two parts. bands: [(from this value of field, colour), ...] rising, the first from zero; below zero is the lacquer (a)."""
    for V, T, N, U, C in whole.mats[mat]:
        V = np.asarray(V, float)
        f = np.array([float(field(p)) for p in V])
        def put(p, g, col):
            if len(g[1]):
                p.add(mat, g[0], g[1], g[2], None, rgb(col))
        on, off = cut(V, T, N, f)
        put(a, off, WHITE)
        for k, (low, col) in enumerate(bands):
            if k + 1 < len(bands):
                f = np.array([float(field(p)) for p in on[0]])
                over, under = cut(*on, f - bands[k + 1][0])
                put(b, under, col)
                on = over
            else:
                put(b, on, col)


def number(p, text, at, way, size, col=INK, disc=WHITE_, up=(0, 0, 1)):
    """A number on a round plate."""
    w = np.asarray(way, float) / np.linalg.norm(way)
    badge(p, circle(0, 0, size * .78, 36), at, w, .004, "gloss", disc, up)
    u = np.asarray(up, float) - w * float(np.dot(up, w))
    u /= np.linalg.norm(u)
    right = np.cross(w, u)
    # In these left-handed axes his right hand is the other way round.
    out = np.cross(u, right)
    if float(np.dot(out, w)) < 0:
        right = -right
    write_on(p, text, np.asarray(at, float) + w * .004 - u * size * .36, right, u, size, .004, "gloss", col)
    return p
