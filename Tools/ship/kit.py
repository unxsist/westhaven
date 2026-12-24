"""Geometry with numpy, for a ship that is mostly thousands of copies of the same things.

Everything is built in the game's axes (x east, y south, z up) with plain vector algebra: a face whose
corners run counter-clockwise in that algebra looks along cross(b-a, c-a). `to_blender` mirrors y once,
for the positions, the normals and the order of the corners. Unreal's FBX import mirrors y back.
"""
import math
import numpy as np

PI = math.pi
F = np.float32
TILE = dict(paint=3.0, plate=12.0, hull=8.0, wet=12.0, teak=2.4, rubber=2.0, mosaic=2.0, stone=3.0, fabric=1.0, wood=2.0, steel=2.0, turf=2.0,
            rock=5.0, bark=1.6, paving=3.0, concrete=4.0, asphalt=4.0, leaf=1.0, glow=1.0, lamp=1.0, glass=3.0, net=1.0, gloss=3.0, glowpaint=3.0)


def rgb(c, glow=0.0):
    """'#rrggbb' or three numbers (as they look on a screen, 0 to 1). `glow`: how much it shines at night."""
    if isinstance(c, str):
        c = c.lstrip("#")
        c = tuple(int(c[i:i + 2], 16) / 255. for i in (0, 2, 4))
    return np.array([c[0], c[1], c[2], 1.0 - glow], F)


WHITE, OFF, GREY, DARK, NAVY = "#f4f6f7", "#e6e9ea", "#9aa1a6", "#33383d", "#14305c"
SKY, AQUA, TEAL = "#9fd0e6", "#3fb4d8", "#168aa8"
RED, ORANGE, YELLOW, GREEN, PURPLE, PINK, BLUE = "#d8242b", "#f07818", "#fbc41a", "#35a84a", "#6f3fa8", "#e8468f", "#1f6fd0"


def unit(v):
    v = np.asarray(v, np.float64)
    return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-12)


def rotz(a):
    c, s = math.cos(a), math.sin(a)
    return np.array([[c, -s, 0], [s, c, 0], [0, 0, 1.0]])


def rotx(a):
    c, s = math.cos(a), math.sin(a)
    return np.array([[1.0, 0, 0], [0, c, -s], [0, s, c]])


def roty(a):
    c, s = math.cos(a), math.sin(a)
    return np.array([[c, 0, s], [0, 1.0, 0], [-s, 0, c]])


def along(a, b):
    """Rotation that puts z along b-a."""
    d = unit(np.asarray(b, float) - np.asarray(a, float))
    h = np.array([1.0, 0, 0]) if abs(d[2]) > .95 else np.array([0, 0, 1.0])
    x = unit(np.cross(h, d))
    return np.stack([x, np.cross(d, x), d], 1)


class Part:
    """Triangles per material: P (n,3), T (m,3), N (m,3,3) corner normals, U (m,3,2) or None, C (m,4) or (m,3,4)."""

    def __init__(self):
        self.mats = {}

    def add(self, mat, P, T, N=None, U=None, C=None):
        P = np.asarray(P, F).reshape(-1, 3)
        T = np.asarray(T, np.int64).reshape(-1, 3)
        if len(T) == 0:
            return
        if N is None:
            N = flat(P, T)
        C = rgb(WHITE) if C is None else C
        C = np.asarray(C if not isinstance(C, str) else rgb(C), F)
        if C.ndim == 1:
            C = np.broadcast_to(C, (len(T), 4))
        self.mats.setdefault(mat, []).append([P, T, np.asarray(N, F), None if U is None else np.asarray(U, F), np.array(C, F)])

    def tris(self):
        return sum(len(c[1]) for l in self.mats.values() for c in l)

    def pack(self):
        """One chunk per material."""
        for mat, l in self.mats.items():
            if len(l) < 2:
                continue
            groups = {}
            for c in l:
                groups.setdefault((c[3] is None, c[4].ndim), []).append(c)
            out = []
            for g in groups.values():
                off = np.cumsum([0] + [len(c[0]) for c in g])
                out.append([np.concatenate([c[0] for c in g]), np.concatenate([c[1] + o for c, o in zip(g, off)]),
                            np.concatenate([c[2] for c in g]), None if g[0][3] is None else np.concatenate([c[3] for c in g]),
                            np.concatenate([c[4] for c in g])])
            self.mats[mat] = out
        return self

    def put(self, other, at=((0, 0, 0),), yaw=0.0, scale=1.0, R=None, tint=None):
        """Copies of another part. at (k,3); yaw, scale: one or k values; R: one (3,3) or (k,3,3) instead of yaw.
        tint: {material: (k,3) colours} multiplies the colours of that material."""
        at = np.asarray(at, np.float64).reshape(-1, 3)
        k = len(at)
        if R is None:
            yaw = np.broadcast_to(np.asarray(yaw, float), (k,))
            c, s = np.cos(yaw), np.sin(yaw)
            R = np.zeros((k, 3, 3))
            R[:, 0, 0], R[:, 0, 1], R[:, 1, 0], R[:, 1, 1], R[:, 2, 2] = c, -s, s, c, 1
        R = np.broadcast_to(np.asarray(R, float), (k, 3, 3))
        sc = np.asarray(scale, float)
        sc = np.broadcast_to(sc if sc.ndim == 2 else np.broadcast_to(sc, (k,))[:, None], (k, 3))
        flip = np.prod(sc, 1) * np.linalg.det(R) < 0
        other.pack()
        for mat, l in other.mats.items():
            for P, T, N, U, C in l:
                n, m = len(P), len(T)
                Q = np.einsum("kij,knj->kni", R, P[None] * sc[:, None, :]) + at[:, None, :]
                M = np.einsum("kij,kmcj->kmci", R, N[None] / sc[:, None, None, :]) if not np.allclose(np.abs(sc), np.abs(sc[:, :1])) else \
                    np.einsum("kij,kmcj->kmci", R, N[None] * np.sign(sc)[:, None, None, :])
                M = unit(M)
                TT = T[None] + (np.arange(k) * n)[:, None, None]
                UU = None if U is None else np.broadcast_to(U, (k,) + U.shape).copy()
                CC = np.broadcast_to(C, (k,) + C.shape).copy()
                if tint is not None and mat in tint:
                    t = np.asarray(tint[mat], F).reshape(k, -1)
                    CC[..., :3] *= t[:, None, :3] if C.ndim == 2 else t[:, None, None, :3]
                    if t.shape[1] > 3:
                        CC[..., 3] = t[:, None, 3] if C.ndim == 2 else t[:, None, None, 3]
                if flip.any():
                    TT, M = TT.copy(), M.copy()
                    TT[flip] = TT[flip][..., [0, 2, 1]]
                    M[flip] = M[flip][:, :, [0, 2, 1]]
                    if UU is not None:
                        UU[flip] = UU[flip][:, :, [0, 2, 1]]
                    if C.ndim == 3:
                        CC[flip] = CC[flip][:, :, [0, 2, 1]]
                self.add(mat, Q.reshape(-1, 3), TT.reshape(-1, 3), M.reshape(-1, 3, 3), None if UU is None else UU.reshape(-1, 3, 2),
                         CC.reshape((-1, 4) if C.ndim == 2 else (-1, 3, 4)))
        return self

    def merge(self, other):
        for mat, l in other.mats.items():
            self.mats.setdefault(mat, []).extend(l)
        return self

    # ------------------------------------------------------------ simple shapes
    def boxes(self, b, mat="paint", col=WHITE, bevel=.015, R=None, uv=None):
        """b (k,6): x0,x1,y0,y1,z0,z1. Bevelled edges with the normals of the large faces."""
        b = np.asarray(b, np.float64).reshape(-1, 6)
        k = len(b)
        c = np.stack([(b[:, 0] + b[:, 1]) / 2, (b[:, 2] + b[:, 3]) / 2, (b[:, 4] + b[:, 5]) / 2], 1)
        h = np.stack([(b[:, 1] - b[:, 0]) / 2, (b[:, 3] - b[:, 2]) / 2, (b[:, 5] - b[:, 4]) / 2], 1)
        if bevel:
            w = np.minimum(bevel, h.min(1) * .7)[:, None]
            S, Nn, T = _BEVEL
            P = c[:, None] + S[None, :, :3] * h[:, None] - S[None, :, 3:] * w[:, None]
        else:
            S, Nn, T = _SHARP
            P = c[:, None] + S[None, :, :3] * h[:, None]
        n = P.shape[1]
        N = np.broadcast_to(Nn[T], (k,) + T.shape + (3,))
        if R is not None:
            R = np.asarray(R, float)
            R = np.broadcast_to(R, (k, 3, 3))
            P = np.einsum("kij,knj->kni", R, P - c[:, None]) + c[:, None]
            N = np.einsum("kij,kmcj->kmci", R, N)
        C = col
        if not isinstance(col, (str, tuple)) and np.asarray(col).ndim == 2:
            C = np.repeat(np.asarray(col, F), len(T), 0)
        else:
            C = rgb(col) if not isinstance(col, np.ndarray) else col
        self.add(mat, P.reshape(-1, 3), (T[None] + (np.arange(k) * n)[:, None, None]).reshape(-1, 3), N.reshape(-1, 3, 3), None, C)
        return self

    def box(self, x0, x1, y0, y1, z0, z1, mat="paint", col=WHITE, bevel=.015, R=None):
        return self.boxes([[min(x0, x1), max(x0, x1), min(y0, y1), max(y0, y1), min(z0, z1), max(z0, z1)]], mat, col, bevel, R)

    def cyls(self, A, B, r, mat="paint", col=WHITE, seg=12, r2=None, caps=True):
        """Round bars from A to B (k,3)."""
        A, B = np.asarray(A, float).reshape(-1, 3), np.asarray(B, float).reshape(-1, 3)
        k = len(A)
        r = np.broadcast_to(np.asarray(r, float), (k,))
        r2 = r if r2 is None else np.broadcast_to(np.asarray(r2, float), (k,))
        d = unit(B - A)
        h = np.where(np.abs(d[:, 2:]) > .95, np.array([[1.0, 0, 0]]), np.array([[0, 0, 1.0]]))
        X = unit(np.cross(h, d))
        Y = np.cross(d, X)
        a = np.arange(seg) / seg * 2 * PI
        ring = np.cos(a)[None, :, None] * X[:, None] + np.sin(a)[None, :, None] * Y[:, None]
        P = np.concatenate([A[:, None] + ring * r[:, None, None], B[:, None] + ring * r2[:, None, None]], 1)
        i = np.arange(seg)
        j = (i + 1) % seg
        T = np.concatenate([np.stack([i, j, j + seg], 1), np.stack([i, j + seg, i + seg], 1)])
        VN = np.concatenate([ring, ring], 1)
        N = VN[:, T]
        if caps:
            f = np.stack([np.zeros(seg - 2, int), i[2:], i[1:-1]], 1)
            T2 = np.concatenate([f, f[:, ::-1] + seg])
            N2 = np.concatenate([np.broadcast_to(-d[:, None, None], (k, seg - 2, 3, 3)), np.broadcast_to(d[:, None, None], (k, seg - 2, 3, 3))], 1)
            T = np.concatenate([T, T2])
            N = np.concatenate([N, N2], 1)
        n = 2 * seg
        self.add(mat, P.reshape(-1, 3), (T[None] + (np.arange(k) * n)[:, None, None]).reshape(-1, 3), N.reshape(-1, 3, 3), None,
                 np.repeat(np.asarray(col, F), len(T), 0) if isinstance(col, np.ndarray) and col.ndim == 2 else col)
        return self

    def cyl(self, a, b, r, mat="paint", col=WHITE, seg=16, r2=None, caps=True):
        return self.cyls([a], [b], r, mat, col, seg, r2, caps)

    def sheet(self, P, mat="paint", col=WHITE, uv=None, smooth=True, closed_u=False, closed_v=False, flip=False, two=False):
        """A grid of points P (a,b,3). Seen from the side where u x v points at you (or the other with flip)."""
        P = np.asarray(P, np.float64)
        a, b = P.shape[:2]
        i, j = np.meshgrid(np.arange(a if closed_u else a - 1), np.arange(b if closed_v else b - 1), indexing="ij")
        i, j = i.ravel(), j.ravel()
        i1, j1 = (i + 1) % a, (j + 1) % b
        q = np.stack([i * b + j, i1 * b + j, i1 * b + j1, i * b + j1], 1)
        T = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])
        if flip:
            T = T[:, ::-1]
        V = P.reshape(-1, 3)
        good = np.linalg.norm(np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]), axis=1) > 1e-9
        Tq = np.concatenate([np.arange(len(q)), np.arange(len(q))])[good]
        T = T[good]
        N = vertex_normals(V, T)[T] if smooth else None
        U = None if uv is None else np.asarray(uv, F).reshape(-1, 2)[T]
        C = col
        if isinstance(col, np.ndarray) and col.ndim == 3:            # a colour per cell
            C = col.reshape(-1, 4)[Tq]
        self.add(mat, V, T, N, U, C)
        if two:
            self.add(mat, V, T[:, ::-1], None if N is None else -N[:, ::-1], None if U is None else U[:, ::-1], C)
        return self

    def sweep(self, path, prof, mat="paint", col=WHITE, closed=True, loop=False, caps=True, up=None, hard=38., frames=None, uv=False, scale=None):
        """Profile (n,2: right, up) along a path (m,3). Corners sharper than `hard` degrees stay sharp."""
        path = np.asarray(path, float)
        prof = np.asarray(prof, float)
        if frames is None:
            R_, U_ = make_frames(path, loop, up)
        else:
            R_, U_ = frames
        m, n = len(path), len(prof)
        sc = np.ones(m) if scale is None else np.asarray(scale, float)
        # split the profile where it has corners
        segs = n if closed else n - 1
        d = unit(np.roll(prof, -1, 0) - prof)[:segs]
        runs, cur = [], [0]
        for s in range(segs):
            if s:
                if math.degrees(math.acos(max(-1, min(1, float(d[s - 1] @ d[s]))))) > hard:
                    runs.append(cur)
                    cur = [s]
                cur = cur if cur[-1] == s else cur + [s]
            cur = cur + [s + 1]
        runs.append(cur)
        smoothwrap = closed and len(runs) == 1 and math.degrees(math.acos(max(-1, min(1, float(d[-1] @ d[0]))))) <= hard
        L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(path, axis=0), axis=1))])
        for r in runs:
            idx = [q % n for q in r]
            if smoothwrap:
                idx = idx[:-1]
            p = prof[idx]
            P = path[:, None] + (R_[:, None] * p[None, :, :1] + U_[:, None] * p[None, :, 1:]) * sc[:, None, None]
            UV = None
            if uv:
                w = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))])
                UV = np.stack(np.broadcast_arrays(w[None], L[:, None]), 2)
            C = col[:, [q % n for q in r[:-1]]] if isinstance(col, np.ndarray) and col.ndim == 3 else col
            self.sheet(P, mat, C, UV, True, loop, smoothwrap, flip=True)
        if caps and closed and not loop:
            from mathutils.geometry import tessellate_polygon
            from mathutils import Vector
            t = np.array(tessellate_polygon([[Vector((x, y, 0)) for x, y in prof]]))
            q = prof[t]
            s = np.cross(q[:, 1] - q[:, 0], q[:, 2] - q[:, 0])
            t[s < 0] = t[s < 0][:, ::-1]
            for e, fl in ((0, True), (-1, False)):
                P = path[e] + (R_[e] * prof[:, :1] + U_[e] * prof[:, 1:]) * sc[e]
                self.add(mat, P, t if not fl else t[:, ::-1], None, None, col if not (isinstance(col, np.ndarray) and col.ndim == 3) else col[e, 0])
        return self

    def pipe(self, path, r, mat="paint", col=WHITE, seg=10, loop=False, caps=True):
        a = np.arange(seg) / seg * 2 * PI
        return self.sweep(path, np.stack([np.cos(a), np.sin(a)], 1) * r, mat, col, True, loop, caps, hard=80)

    def lathe(self, prof, mat="paint", col=WHITE, seg=24, at=(0, 0, 0), hard=38., turn=(0, 2 * PI), squash=1.0):
        """Profile (n,2: radius, height) from the bottom up, turned around z."""
        prof = np.asarray(prof, float)
        full = abs(turn[1] - turn[0] - 2 * PI) < 1e-6
        a = turn[0] + (turn[1] - turn[0]) * np.arange(seg if full else seg + 1) / seg
        d = unit(np.diff(prof, axis=0))
        runs, cur = [], [0]
        for s in range(len(d)):
            if s and math.degrees(math.acos(max(-1, min(1, float(d[s - 1] @ d[s]))))) > hard:
                runs.append(cur)
                cur = [s]
            cur.append(s + 1)
        runs.append(cur)
        for r in runs:
            p = prof[r]
            P = np.stack([p[:, 0][:, None] * np.cos(a)[None], p[:, 0][:, None] * np.sin(a)[None] * squash, np.broadcast_to(p[:, 1][:, None], (len(p), len(a)))], 2)
            C = col
            if isinstance(col, np.ndarray) and col.ndim == 2:
                C = np.broadcast_to(col[r[:-1]][:, None], (len(r) - 1, seg if full else seg, 4)).copy()
            self.sheet(P + np.asarray(at, float), mat, C, None, True, False, full, flip=True)
        return self

    def ball(self, at, r, mat="paint", col=WHITE, seg=16, rows=8):
        t = np.linspace(-PI / 2, PI / 2, rows + 1)
        return self.lathe(np.stack([np.maximum(1e-4, np.cos(t)) * r, np.sin(t) * r], 1), mat, col, seg, at, hard=80)

    def plate(self, outer, holes=(), z=0.0, thick=0.0, mat="paint", col=WHITE, side=None, sidecol=None, under=True, down=False):
        """A flat floor with holes. outer/holes: (n,2) outlines, either way round. Sides and underside when `thick`. down: a ceiling or a lamp, seen from below only."""
        from mathutils.geometry import tessellate_polygon
        from mathutils import Vector
        outer = np.asarray(outer, float)
        if area(outer) < 0:
            outer = outer[::-1]
        hs = [np.asarray(h, float) for h in holes]
        hs = [h if area(h) < 0 else h[::-1] for h in hs]
        ring = [outer] + hs
        t = np.array(tessellate_polygon([[Vector((x, y, 0)) for x, y in r] for r in ring]))
        V = np.concatenate(ring)
        q = V[t]
        s = np.cross(q[:, 1] - q[:, 0], q[:, 2] - q[:, 0])
        t[s < 0] = t[s < 0][:, ::-1]
        t = t[np.abs(s) > 1e-9]
        n = len(V)
        P = np.column_stack([V, np.full(n, z)])
        if down:
            self.add(mat, P, t[:, ::-1], np.broadcast_to(np.array([0, 0, -1.0]), (len(t), 3, 3)), None, col)
            return self
        self.add(mat, P, t, np.broadcast_to(np.array([0, 0, 1.0]), (len(t), 3, 3)), None, col)
        if thick:
            side = side or mat
            sc = sidecol if sidecol is not None else col
            if under:
                self.add(side, P - [0, 0, thick], t[:, ::-1], np.broadcast_to(np.array([0, 0, -1.0]), (len(t), 3, 3)), None, sc)
            for r in ring:
                self.wall(r, z - thick, z, side, sc)
        return self

    def wall(self, line, z0, z1, mat="paint", col=WHITE, closed=True, hard=30., flip=False):
        """A vertical band along an outline; counter-clockwise outlines look outwards."""
        r = np.asarray(line, float)
        m = len(r)
        e = unit((np.roll(r, -1, 0) - r))
        segs = range(m if closed else m - 1)
        nn = np.column_stack([e[:, 1], -e[:, 0], np.zeros(m)])
        P, T, N = [], [], []
        z0_, z1_ = np.broadcast_to(z0, (m,)), np.broadcast_to(z1, (m,))
        ch = math.cos(math.radians(hard))
        for i in segs:
            j = (i + 1) % m
            na = nn[i - 1] if (closed or i > 0) and nn[i - 1] @ nn[i] > ch else nn[i]
            nb = nn[j] if (closed or j < m - 1) and nn[j] @ nn[i] > ch else nn[i]
            na, nb = unit(na + nn[i]), unit(nb + nn[i])
            o = len(P)
            P += [(*r[i], z0_[i]), (*r[j], z0_[j]), (*r[j], z1_[j]), (*r[i], z1_[i])]
            T += [(o, o + 1, o + 2), (o, o + 2, o + 3)]
            N += [(na, nb, nb), (na, nb, na)]
        T, N = np.array(T), np.array(N)
        if flip:
            T, N = T[:, ::-1], -N[:, ::-1]
        return self.add(mat, np.array(P), T, N, None, col) or self

    def prism(self, outline, z0, z1, mat="paint", col=WHITE, top=None):
        self.plate(outline, (), z1, z1 - z0, mat, col)
        return self

    def quad(self, p, right, up, w, h, mat, uv=(0, 0, 1, 1), col=WHITE):
        """A picture: centre p, seen with `right` to the right. uv: u0,v0,u1,v1 with v up."""
        p, right, up = np.asarray(p, float), unit(right), unit(up)
        P = np.array([p - right * w / 2 - up * h / 2, p + right * w / 2 - up * h / 2, p + right * w / 2 + up * h / 2, p - right * w / 2 + up * h / 2])
        u0, v0, u1, v1 = uv
        U = np.array([(u0, v0), (u1, v0), (u1, v1), (u0, v1)])
        # the one looking at it sees `right` on the right: in these left-handed axes the order turns around
        T = np.array([(0, 2, 1), (0, 3, 2)])
        self.add(mat, P, T, None, U[T], col)
        return self

    def moved(self, at=(0, 0, 0), yaw=0.0, scale=1.0, R=None):
        return Part().put(self, [at], yaw, scale, R)


def area(r):
    x, y = r[:, 0], r[:, 1]
    return .5 * float(np.sum(x * np.roll(y, -1) - np.roll(x, -1) * y))


def flat(P, T):
    n = unit(np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]))
    return np.repeat(n[:, None], 3, 1)


def vertex_normals(V, T):
    f = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]])
    N = np.zeros_like(V)
    for k in range(3):
        np.add.at(N, T[:, k], f)
    return unit(N)


def make_frames(path, loop=False, up=None):
    """(right, up) at every point of the path, for someone who travels along it: right is on his right hand."""
    path = np.asarray(path, float)
    if loop:
        t = np.roll(path, -1, 0) - np.roll(path, 1, 0)
    else:
        t = np.gradient(path, axis=0)
    t = unit(t)
    if up is None:
        up = np.array([0, 0, 1.0])
        if np.any(np.abs(t @ up) > .97):                     # carry the frame along instead
            h = np.array([1.0, 0, 0]) if abs(t[0][2]) > .8 else np.array([0, 0, 1.0])
            R = [unit(np.cross(t[0], h))]
            for i in range(1, len(t)):
                r = R[-1] - t[i] * float(R[-1] @ t[i])
                R.append(unit(r))
            R = -np.array(R)
            return R, np.cross(R, t) * -1
    up = np.broadcast_to(np.asarray(up, float), path.shape)
    r = unit(np.cross(up, t))               # left-handed axes: this is his right hand
    return r, np.cross(t, r)


def _bevel():
    S, N, T = [], [], []
    idx = {}
    for ax in range(3):
        for s in (-1, 1):
            for a in (-1, 1):
                for b in (-1, 1):
                    c = [0, 0, 0]
                    o = [(ax + 1) % 3, (ax + 2) % 3]
                    c[ax], c[o[0]], c[o[1]] = s, a, b
                    inset = [0, 0, 0]
                    inset[o[0]], inset[o[1]] = a, b
                    idx[(ax, tuple(c))] = len(S)
                    S.append(c + inset)
                    n = [0, 0, 0]
                    n[ax] = s
                    N.append(n)
    S, N = np.array(S, float), np.array(N, float)

    def tri(a, b, c):
        T.append((a, b, c))
    for ax in range(3):
        o = [(ax + 1) % 3, (ax + 2) % 3]
        for s in (-1, 1):
            v = []
            for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
                c = [0, 0, 0]
                c[ax], c[o[0]], c[o[1]] = s, a, b
                v.append(idx[(ax, tuple(c))])
            if s < 0:
                v = v[::-1]
            tri(v[0], v[1], v[2])
            tri(v[0], v[2], v[3])
    for e in range(3):                                      # the twelve edges
        p, q = (e + 1) % 3, (e + 2) % 3
        for a in (-1, 1):
            for b in (-1, 1):
                c0, c1 = [0, 0, 0], [0, 0, 0]
                c0[p], c0[q], c0[e] = a, b, -1
                c1[p], c1[q], c1[e] = a, b, 1
                v = [idx[(p, tuple(c0))], idx[(q, tuple(c0))], idx[(q, tuple(c1))], idx[(p, tuple(c1))]]
                if a * b < 0:
                    v = v[::-1]
                tri(v[0], v[1], v[2])
                tri(v[0], v[2], v[3])
    for c in ((x, y, z) for x in (-1, 1) for y in (-1, 1) for z in (-1, 1)):
        v = [idx[(k, c)] for k in range(3)]
        if c[0] * c[1] * c[2] < 0:
            v = v[::-1]
        tri(*v)
    return S, N, np.array(T)


_BEVEL = _bevel()
_SHARP = (_BEVEL[0], _BEVEL[1], _BEVEL[2][:12])


# ---------------------------------------------------------------- outlines
def rect(x0, x1, y0, y1):
    return np.array([(x0, y0), (x1, y0), (x1, y1), (x0, y1)], float)


def rrect(x0, x1, y0, y1, r, n=6):
    """Rectangle with round corners."""
    out = []
    for cx, cy, a in ((x1 - r, y0 + r, -PI / 2), (x1 - r, y1 - r, 0), (x0 + r, y1 - r, PI / 2), (x0 + r, y0 + r, PI)):
        for i in range(n + 1):
            t = a + PI / 2 * i / n
            out.append((cx + r * math.cos(t), cy + r * math.sin(t)))
    return np.array(out)


def circle(x, y, r, n=32, r2=None):
    a = np.arange(n) / n * 2 * PI
    return np.stack([x + r * np.cos(a), y + (r2 or r) * np.sin(a)], 1)


# ---------------------------------------------------------------- lettering
_fonts = {}


def lettering(text, size, depth=.05, font=None, align="CENTER", spacing=1.0, fine=3):
    """Letters as triangles in (right, up, out). Returns vertices, triangles; the front looks along +out."""
    import bpy
    cu = bpy.data.curves.new("t", "FONT")
    cu.body, cu.size, cu.extrude, cu.align_x, cu.space_character = text, size, depth / 2, align, spacing
    cu.resolution_u = fine
    if font:
        if font not in _fonts:
            _fonts[font] = bpy.data.fonts.load(str(font))
        cu.font = _fonts[font]
    ob = bpy.data.objects.new("t", cu)
    me = ob.to_mesh()
    me.calc_loop_triangles()
    V = np.empty(len(me.vertices) * 3, F)
    me.vertices.foreach_get("co", V)
    T = np.empty(len(me.loop_triangles) * 3, np.int32)
    me.loop_triangles.foreach_get("vertices", T)
    V, T = V.reshape(-1, 3).astype(float), T.reshape(-1, 3)
    ob.to_mesh_clear()
    bpy.data.objects.remove(ob)
    bpy.data.curves.remove(cu)
    V[:, 2] += depth / 2
    return V, T


def write_on(part, text, p, right, up, size, depth=.06, mat="paint", col=NAVY, font=None, align="CENTER", spacing=1.0, fine=3):
    """Letters on a flat wall at p, read with `right` to the right."""
    V, T = lettering(text, size, depth, font, align, spacing, fine)
    right, up = unit(right), unit(up)
    out = np.cross(up, right)               # towards the reader, in the left-handed axes of the game
    P = np.asarray(p, float) + V[:, :1] * right + V[:, 1:2] * up + V[:, 2:] * out
    part.add(mat, P, T[:, ::-1], None, None, col if not isinstance(col, str) else rgb(col))
    return V[:, 0].min(), V[:, 0].max()


# ---------------------------------------------------------------- to Blender
def project(P, T, Nf, size):
    """World-scale coordinates from the side a face looks to. Planks run along y on floors."""
    q = P[T]
    a = np.abs(Nf).argmax(1)
    u = np.where((a == 0)[:, None], q[..., 1], q[..., 0])
    v = np.where((a == 2)[:, None], q[..., 1], q[..., 2])
    return np.stack([u, v], 2) / size


def to_blender(part, name, materials, origin=(0, 0, 0)):
    """One mesh object. materials(slot) gives the Blender material."""
    import bpy
    part.pack()
    Ps, Ts, Ns, Us, Cs, Ms = [], [], [], [], [], []
    off, slots = 0, []
    for mat in sorted(part.mats):
        slot = len(slots)
        slots.append(mat)
        for P, T, N, U, C in part.mats[mat]:
            if U is None:
                f = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]])
                U = project(P, T, f, TILE.get(mat, 1.0))
            Ps.append(P)
            Ts.append(T + off)
            Ns.append(N)
            Us.append(U)
            Cs.append(C if C.ndim == 3 else np.repeat(C[:, None], 3, 1))
            Ms.append(np.full(len(T), slot, np.int32))
            off += len(P)
    P = np.concatenate(Ps) - np.asarray(origin, F)
    T = np.concatenate(Ts)
    flip = np.array([1, -1, 1], F)
    P = P * flip
    N = (np.concatenate(Ns) * flip)[:, ::-1]
    U = np.concatenate(Us)[:, ::-1]
    C = np.concatenate(Cs)[:, ::-1]
    T = T[:, ::-1]
    m = len(T)
    me = bpy.data.meshes.new(name)
    me.vertices.add(len(P))
    me.vertices.foreach_set("co", P.astype(F).ravel())
    me.loops.add(3 * m)
    me.loops.foreach_set("vertex_index", T.astype(np.int32).ravel())
    me.polygons.add(m)
    me.polygons.foreach_set("loop_start", np.arange(0, 3 * m, 3, dtype=np.int32))
    me.polygons.foreach_set("material_index", np.concatenate(Ms))
    uv = me.uv_layers.new(name="uv")
    uv.data.foreach_set("uv", U.astype(F).ravel())
    me.update(calc_edges=True)
    me.polygons.foreach_set("use_smooth", np.ones(m, bool))
    col = me.color_attributes.new("col", "BYTE_COLOR", "CORNER")
    col.data.foreach_set("color_srgb", np.ascontiguousarray(np.clip(C, 0, 1), F).ravel())
    me.color_attributes.active_color = col
    for s in slots:
        me.materials.append(materials(s))
    me.normals_split_custom_set(np.ascontiguousarray(N, F).reshape(-1, 3))
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob
