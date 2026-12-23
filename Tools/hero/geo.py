"""Sculpting with distance fields in numpy: primitives, a field of painted parts, meshing (OpenVDB, bundled with Blender) and decimation.

A part's function fn(P) takes (n, 3) float32 points in metres and returns distances (negative inside). Parts know their box, so a
sculpt of a hundred parts stays quick. Every part carries what it is made of (a Mat, see paint.py) and which bones it follows.
"""
import math

import numpy as np


# ---------------------------------------------------------------- vectors and rotations
def v3(*a):
    return np.array(a, np.float64)


def unit(a):
    a = np.asarray(a, np.float64)
    return a / max(np.linalg.norm(a), 1e-12)


def rot(axis, deg):
    x, y, z = unit(axis)
    t = math.radians(deg)
    c, s = math.cos(t), math.sin(t)
    C = 1 - c
    return np.array([[c + x * x * C, x * y * C - z * s, x * z * C + y * s], [y * x * C + z * s, c + y * y * C, y * z * C - x * s], [z * x * C - y * s, z * y * C + x * s, c + z * z * C]])


def rx(d):
    return rot((1, 0, 0), d)


def ry(d):
    return rot((0, 1, 0), d)


def rz(d):
    return rot((0, 0, 1), d)


def align(a, b):
    """The smallest rotation from direction a to direction b."""
    a, b = unit(a), unit(b)
    v = np.cross(a, b)
    s, c = np.linalg.norm(v), float(a @ b)
    if s < 1e-9:
        if c > 0:
            return np.eye(3)
        p = np.cross(a, (1.0, 0, 0))
        if np.linalg.norm(p) < 1e-6:
            p = np.cross(a, (0, 1.0, 0))
        return rot(p, 180.0)
    return rot(v, math.degrees(math.atan2(s, c)))


def frame(x, z):
    """A rotation whose columns are x, y, z from an x direction and a rough z."""
    x = unit(x)
    y = unit(np.cross(z, x))
    return np.stack([x, y, np.cross(x, y)], 1)


def sm(x):
    x = np.clip(x, 0.0, 1.0)
    return x * x * (3 - 2 * x)


def ramp(x, a, b):
    """0 at a, 1 at b, smooth."""
    return sm((x - a) / (b - a))


# ---------------------------------------------------------------- operators
def smin(a, b, k):
    if k <= 0:
        return np.minimum(a, b)
    h = np.maximum(k - np.abs(a - b), 0.0) / k
    return np.minimum(a, b) - h * h * k * 0.25


def smax(a, b, k):
    return -smin(-a, -b, k)


def length(v):
    return np.sqrt(np.einsum("ij,ij->i", v, v))


# ---------------------------------------------------------------- primitives
def sphere(P, c, r):
    return length(P - np.asarray(c, np.float32)) - r


def ellipsoid(P, c, r, R=None):
    q = P - np.asarray(c, np.float32)
    if R is not None:
        q = q @ np.asarray(R, np.float32)
    r = np.asarray(r, np.float32)
    k0 = length(q / r)
    k1 = length(q / (r * r))
    return np.where(k0 < 1e-6, -float(r.min()), k0 * (k0 - 1.0) / np.maximum(k1, 1e-9)).astype(np.float32)


def capsule(P, a, b, ra, rb=None):
    """Two spheres and the straight skin between them."""
    rb = ra if rb is None else rb
    a = np.asarray(a, np.float32)
    ba = np.asarray(b, np.float32) - a
    pa = P - a
    h = np.clip(pa @ ba / max(float(ba @ ba), 1e-12), 0.0, 1.0)
    return length(pa - h[:, None] * ba) - (ra + (rb - ra) * h)


def box(P, c, half, r=0.0, R=None):
    q = P - np.asarray(c, np.float32)
    if R is not None:
        q = q @ np.asarray(R, np.float32)
    q = np.abs(q) - (np.asarray(half, np.float32) - r)
    return length(np.maximum(q, 0.0)) + np.minimum(q.max(1), 0.0) - r


def torus(P, c, major, minor, R=None, sx=1.0, sy=1.0):
    """A ring in the xy plane of R (its z is the axis); sx, sy stretch it to an ellipse."""
    q = P - np.asarray(c, np.float32)
    if R is not None:
        q = q @ np.asarray(R, np.float32)
    x, y = q[:, 0] / sx, q[:, 1] / sy
    rr = np.sqrt(x * x + y * y)
    return np.sqrt((rr - major) ** 2 * (0.5 * (sx + sy)) ** 2 + q[:, 2] ** 2) - minor


def tube(P, pts, radii, flat=None):
    """A bent tube along a polyline with a radius per point. Returns (distance, t along 0..1, nearest centre, tangent)."""
    pts = np.asarray(pts, np.float32)
    radii = np.asarray(radii, np.float32)
    seg = np.linalg.norm(pts[1:] - pts[:-1], axis=1)
    cum = np.concatenate([[0], np.cumsum(seg)])
    best = np.full(len(P), 1e9, np.float32)
    T = np.zeros(len(P), np.float32)
    S = np.zeros(len(P), np.int32)
    for i in range(len(seg)):
        a, ba = pts[i], pts[i + 1] - pts[i]
        pa = P - a
        h = np.clip(pa @ ba / max(float(ba @ ba), 1e-12), 0.0, 1.0)
        d = length(pa - h[:, None] * ba) - (radii[i] + (radii[i + 1] - radii[i]) * h)
        m = d < best
        best = np.where(m, d, best)
        T = np.where(m, (cum[i] + h * seg[i]) / max(cum[-1], 1e-9), T)
        S = np.where(m, i, S)
    return best, T, S


def ribbon(P, pts, width, thick, up):
    """A flat band along a polyline: width across, thickness along `up` (a vector, or one per point)."""
    pts = np.asarray(pts, np.float32)
    n = len(pts)
    width = np.broadcast_to(np.asarray(width, np.float32), (n,))
    ups = np.asarray(up, np.float32)
    if ups.ndim == 1:
        ups = np.repeat(ups[None], n, 0)
    best = np.full(len(P), 1e9, np.float32)
    for i in range(n - 1):
        a, ba = pts[i], pts[i + 1] - pts[i]
        L = float(np.linalg.norm(ba))
        t = ba / max(L, 1e-9)
        u = ups[i] + ups[i + 1]
        u = u - (u @ t) * t
        u = u / max(np.linalg.norm(u), 1e-9)
        s = np.cross(u, t)
        q = P - a
        h = np.clip(q @ t, 0.0, L)
        w = width[i] + (width[i + 1] - width[i]) * h / max(L, 1e-9)
        dx = np.maximum(np.abs(q @ s) - w + thick, 0.0)
        dt = q @ t - h
        best = np.minimum(best, np.sqrt(dx * dx + (q @ u) ** 2 + dt * dt) - thick)
    return best


# ---------------------------------------------------------------- noise
class Noise:
    """Value noise with a smooth fade, periodic over 64 cells."""

    def __init__(self, seed=0):
        self.t = np.random.RandomState(seed).uniform(-1, 1, (64, 64, 64)).astype(np.float32)

    def __call__(self, P):
        P = np.asarray(P, np.float32)
        i = np.floor(P).astype(np.int32)
        f = P - i
        f = f * f * (3 - 2 * f)
        i0, i1 = i & 63, (i + 1) & 63
        x0, y0, z0 = i0[:, 0], i0[:, 1], i0[:, 2]
        x1, y1, z1 = i1[:, 0], i1[:, 1], i1[:, 2]
        fx, fy, fz = f[:, 0], f[:, 1], f[:, 2]
        t = self.t
        a = t[x0, y0, z0] * (1 - fx) + t[x1, y0, z0] * fx
        b = t[x0, y1, z0] * (1 - fx) + t[x1, y1, z0] * fx
        c = t[x0, y0, z1] * (1 - fx) + t[x1, y0, z1] * fx
        d = t[x0, y1, z1] * (1 - fx) + t[x1, y1, z1] * fx
        return (a * (1 - fy) + b * fy) * (1 - fz) + (c * (1 - fy) + d * fy) * fz

    def fbm(self, P, o=3):
        out, a, s = 0.0, 1.0, 0.0
        for k in range(o):
            out = out + a * self(P * (2.03 ** k) + 17.3 * k)
            s += a
            a *= 0.5
        return out / s


NOISE = Noise(5)


# ---------------------------------------------------------------- the field
class Field:
    def __init__(self):
        self.parts = []
        self.W = None          # what the parts added from now on follow: None (the rig's own weights), a bone name, or fn(P) -> {bone: weight}
        self.mat = None

    def add(self, fn, lo, hi, mat=None, k=0.0, W=None, cut=False, bias=0.0, tag=None, group=0, bump=None):
        lo, hi = np.asarray(lo, np.float32), np.asarray(hi, np.float32)
        p = dict(fn=fn, lo=np.minimum(lo, hi), hi=np.maximum(lo, hi), mat=mat or self.mat, k=float(k), W=W if W is not None else self.W, cut=cut, bias=float(bias), tag=tag, group=group,
                 bump=bump)
        self.parts.append(p)
        return p

    def cap(self, a, b, ra, rb=None, mat=None, disp=None, pad=0.0, **kw):
        rb = ra if rb is None else rb
        a, b = np.asarray(a, float), np.asarray(b, float)
        r = max(ra, rb) + pad
        fn = (lambda P: capsule(P, a, b, ra, rb)) if disp is None else (lambda P: capsule(P, a, b, ra, rb) - disp(P))
        return self.add(fn, np.minimum(a, b) - r, np.maximum(a, b) + r, mat, **kw)

    def ell(self, c, r, mat=None, R=None, disp=None, pad=0.0, **kw):
        c = np.asarray(c, float)
        e = np.full(3, max(r)) if R is not None else np.asarray(r, float)
        fn = (lambda P: ellipsoid(P, c, r, R)) if disp is None else (lambda P: ellipsoid(P, c, r, R) - disp(P))
        return self.add(fn, c - e - pad, c + e + pad, mat, **kw)

    def box(self, c, half, r=0.0, mat=None, R=None, **kw):
        c = np.asarray(c, float)
        e = np.full(3, float(np.linalg.norm(half))) if R is not None else np.asarray(half, float)
        return self.add(lambda P: box(P, c, half, r, R), c - e, c + e, mat, **kw)

    def ring(self, c, major, minor, mat=None, R=None, sx=1.0, sy=1.0, **kw):
        e = major * max(sx, sy) + minor
        return self.add(lambda P: torus(P, c, major, minor, R, sx, sy), np.asarray(c, float) - e, np.asarray(c, float) + e, mat, **kw)

    def tube(self, pts, radii, mat=None, **kw):
        pts = np.asarray(pts, float)
        radii = np.broadcast_to(np.asarray(radii, float), (len(pts),))
        r = float(max(radii))
        return self.add(lambda P: tube(P, pts, radii)[0], pts.min(0) - r, pts.max(0) + r, mat, **kw)

    def ribbon(self, pts, width, thick, up, mat=None, **kw):
        pts = np.asarray(pts, float)
        r = float(np.max(width)) + thick
        return self.add(lambda P: ribbon(P, pts, width, thick, up), pts.min(0) - r, pts.max(0) + r, mat, **kw)

    def bounds(self, pad=0.012):
        ps = [p for p in self.parts if not p["cut"]]
        return np.min([p["lo"] for p in ps], 0) - pad, np.max([p["hi"] for p in ps], 0) + pad

    # ---- evaluation
    def _order(self):
        return self.parts

    def grid(self, voxel, band=0.05, lo=None, hi=None):
        """The field on a dense grid (float32). Returns (array, origin)."""
        if lo is None:
            lo, hi = self.bounds()
        lo = np.floor(np.asarray(lo) / voxel) * voxel
        n = np.ceil((np.asarray(hi) - lo) / voxel).astype(int) + 1
        D = np.full(tuple(n), 1.0, np.float32)          # far away: must not take part in the blending
        ax = [lo[i] + np.arange(n[i]) * voxel for i in range(3)]
        for p in self.parts:
            pad = p["k"] + band * 0.6
            i0 = np.maximum(np.floor((p["lo"] - pad - lo) / voxel).astype(int), 0)
            i1 = np.minimum(np.ceil((p["hi"] + pad - lo) / voxel).astype(int) + 1, n)
            if (i1 <= i0).any():
                continue
            for x0 in range(i0[0], i1[0], 48):         # slabs: the memory stays small
                x1 = min(x0 + 48, i1[0])
                X, Y, Z = np.meshgrid(ax[0][x0:x1], ax[1][i0[1]:i1[1]], ax[2][i0[2]:i1[2]], indexing="ij")
                P = np.stack([X.ravel(), Y.ravel(), Z.ravel()], 1).astype(np.float32)
                d = np.asarray(p["fn"](P), np.float32).reshape(X.shape)
                S = D[x0:x1, i0[1]:i1[1], i0[2]:i1[2]]
                D[x0:x1, i0[1]:i1[1], i0[2]:i1[2]] = smax(S, -d, p["k"]) if p["cut"] else smin(S, d, p["k"])
        return np.clip(D, -band, band, out=D), lo

    def eval(self, P, want_owner=False):
        """The field at scattered points (band 0.05). With want_owner also the index of the part each point belongs to."""
        P = np.asarray(P, np.float32)
        d = np.full(len(P), 1.0, np.float32)
        best = np.full(len(P), 1e9, np.float32)
        own = np.zeros(len(P), np.int32)
        if not len(P):
            return (d, own) if want_owner else d
        plo, phi = P.min(0), P.max(0)
        for i, p in enumerate(self.parts):
            pad = p["k"] + 0.03
            lo, hi = p["lo"] - pad, p["hi"] + pad
            if (phi < lo).any() or (plo > hi).any():
                continue
            m = ((P >= lo) & (P <= hi)).all(1)
            if not m.any():
                continue
            full = m.all()
            Q = P if full else P[m]
            dd = np.asarray(p["fn"](Q), np.float32)
            if full:
                d = smax(d, -dd, p["k"]) if p["cut"] else smin(d, dd, p["k"])
            else:
                d[m] = smax(d[m], -dd, p["k"]) if p["cut"] else smin(d[m], dd, p["k"])
            if want_owner and not p["cut"]:
                e = dd - p["bias"]
                idx = np.arange(len(P)) if full else np.flatnonzero(m)
                b = e < best[idx]
                best[idx[b]] = e[b]
                own[idx[b]] = i
        np.minimum(d, 0.05, out=d)
        return (d, own) if want_owner else d


def chunks(P, cell=0.06, most=60000):
    """Indices of P in groups that lie close together, so a field only looks at the parts nearby."""
    c = np.floor(P / cell).astype(np.int64)
    key = (c[:, 0] + 512) * 1048576 + (c[:, 1] + 512) * 1024 + (c[:, 2] + 512)
    o = np.argsort(key, kind="stable")
    k = key[o]
    cut = np.flatnonzero(np.diff(k)) + 1
    for g in np.split(o, cut):
        for i in range(0, len(g), most):
            yield g[i:i + most]


# ---------------------------------------------------------------- meshes out of fields
def vdb():
    try:
        import openvdb
        return openvdb
    except ImportError:
        import pyopenvdb
        return pyopenvdb


def to_mesh(D, lo, voxel):
    g = vdb().FloatGrid(float(D.max()))
    g.copyFromArray(D)
    r = g.convertToPolygons(isovalue=0.0, adaptivity=0.0)
    V, T, Q = r
    V = np.asarray(V, np.float64) * voxel + lo
    F = np.asarray(Q, np.int32)
    T = np.asarray(T, np.int32)
    tri = np.concatenate([F[:, [0, 1, 2]], F[:, [0, 2, 3]], T.reshape(-1, 3)]) if len(F) else T
    return V, tri[:, ::-1]


def keep_big(V, tri, least=0.02):
    """Drops loose crumbs (pieces with less than `least` of the largest piece's triangles)."""
    n = len(V)
    lab = np.arange(n)
    e = np.concatenate([tri[:, [0, 1]], tri[:, [1, 2]]])
    for _ in range(200):
        m = np.minimum(lab[e[:, 0]], lab[e[:, 1]])
        new = lab.copy()
        np.minimum.at(new, e[:, 0], m)
        np.minimum.at(new, e[:, 1], m)
        new = new[new]
        if (new == lab).all():
            break
        lab = new
    cnt = np.bincount(lab[tri[:, 0]], minlength=n)
    keep = cnt[lab[tri[:, 0]]] >= max(least * cnt.max(), 30)
    tri = tri[keep]
    used = np.unique(tri)
    back = np.full(n, -1)
    back[used] = np.arange(len(used))
    return V[used], back[tri]


def decimate(V, tri, target, name="dec", symmetry=False):
    """Collapse decimation (Blender). Pieces that need more detail than the rest are sculpted as their own piece with their own budget: weighting the collapse ruins the mesh."""
    import bpy
    import studio
    ob = studio.mesh(name, V, tri)
    bpy.context.view_layer.objects.active = ob
    for _ in range(4):
        ob.data.calc_loop_triangles()
        t = len(ob.data.loop_triangles)
        if t <= target * 1.02:
            break
        m = ob.modifiers.new("d", "DECIMATE")
        m.ratio = target / t
        m.use_collapse_triangulate = True
        if symmetry:
            m.use_symmetry = True
            m.symmetry_axis = "X"
        with bpy.context.temp_override(object=ob, active_object=ob, selected_objects=[ob]):
            bpy.ops.object.modifier_apply(modifier=m.name)
    import bmesh
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=2e-5)
    bmesh.ops.dissolve_degenerate(bm, edges=bm.edges, dist=1e-5)
    bmesh.ops.triangulate(bm, faces=bm.faces)
    for _ in range(4):
        fins = [f for f in bm.faces if sum(1 for e in f.edges if len(e.link_faces) == 1) >= 2]
        if not fins:
            break
        bmesh.ops.delete(bm, geom=fins, context="FACES")
    e = [x for x in bm.edges if len(x.link_faces) == 1]
    if e:
        bmesh.ops.holes_fill(bm, edges=e, sides=6)
        bmesh.ops.triangulate(bm, faces=bm.faces)
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context="VERTS")
    bm.verts.index_update()
    V2 = np.array([v.co[:] for v in bm.verts], np.float64)
    T2 = np.array([[v.index for v in f.verts] for f in bm.faces], np.int32)
    bm.free()
    me = ob.data
    bpy.data.objects.remove(ob, do_unlink=True)
    bpy.data.meshes.remove(me)
    return V2, T2


def vertex_normals(V, tri):
    fn = np.cross(V[tri[:, 1]] - V[tri[:, 0]], V[tri[:, 2]] - V[tri[:, 0]])
    n = np.zeros_like(V)
    for i in range(3):
        for k in range(3):
            n[:, k] += np.bincount(tri[:, i], fn[:, k], len(V))
    return n / np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-12)
