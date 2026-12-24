"""Mesh kit for the house: plain numpy, so the layout can be computed without Blender.

Everything is in game coordinates (metres): x east, y south, z up, yaw clockwise seen from
above. `Mesh.arrays()` turns it into Blender's right-handed frame (y flipped) in one place.
UVs are metres on the surface; the material divides by the size of its texture.
"""
import math, random
from contextlib import contextmanager
import numpy as np

WHITE = (1., 1., 1.)
GRAIN = {"Wood", "WoodGloss"}                    # textures with a direction: run it along the longest side


def lin(c):
    """'#rrggbb' or a linear triple -> linear triple."""
    if isinstance(c, str):
        c = c.lstrip("#"); c = c if len(c) == 6 else "".join(q * 2 for q in c)
        v = [int(c[i:i + 2], 16) / 255. for i in (0, 2, 4)]
        return tuple(a / 12.92 if a <= .04045 else ((a + .055) / 1.055) ** 2.4 for a in v)
    return tuple(c)


def shade(c, f):
    c = lin(c)
    return tuple(min(1., v * f) for v in c)


def mix(a, b, t):
    a, b = lin(a), lin(b)
    return tuple(x + (y - x) * t for x, y in zip(a, b))


def rot(yaw=0., pitch=0., roll=0.):
    """yaw clockwise from above (x to y), pitch nose up, roll to the right."""
    cy, sy, cp, sp, cr, sr = math.cos(yaw), math.sin(yaw), math.cos(pitch), math.sin(pitch), math.cos(roll), math.sin(roll)
    Y = np.array([[cy, -sy, 0], [sy, cy, 0], [0, 0, 1.]])
    P = np.array([[cp, 0, -sp], [0, 1, 0], [sp, 0, cp]])
    R = np.array([[1, 0, 0], [0, cr, -sr], [0, sr, cr]])
    return Y @ P @ R


# ---------------------------------------------------------------- bevelled box template
def _template():
    """Positions as (sx,sy,sz, shrink flags), normals, uv face per corner; quads and triangles."""
    quads, tris = [], []

    def vert(s, face):
        # on `face` (0,1,2) the two other axes are pulled in by the bevel
        return (s[0], s[1], s[2], face)
    for f in range(3):
        u, v = [a for a in range(3) if a != f]
        for sg in (-1, 1):
            q = []
            for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
                s = [0, 0, 0]; s[f] = sg; s[u] = a; s[v] = b
                q.append((vert(s, f), f))
            quads.append(q)
    n_face = len(quads)
    for e in range(3):                                   # edges along axis e
        f, g = [a for a in range(3) if a != e]
        for a in (-1, 1):
            for b in (-1, 1):
                s0 = [0, 0, 0]; s0[f] = a; s0[g] = b; s0[e] = -1
                s1 = list(s0); s1[e] = 1
                quads.append([(vert(s0, f), f), (vert(s0, g), f), (vert(s1, g), f), (vert(s1, f), f)])
    for a in (-1, 1):
        for b in (-1, 1):
            for c in (-1, 1):
                tris.append([(vert((a, b, c), f), 0) for f in range(3)])
    return quads, tris, n_face


_Q, _T, _NF = _template()
_C = [c for q in _Q for c in q] + [c for t in _T for c in t]
_S = np.array([c[0][:3] for c in _C], float)             # corner signs
_F = np.array([c[0][3] for c in _C])                     # the face this vertex lies on
_U = np.array([c[1] for c in _C])                        # the face whose projection its uv uses
_N = np.zeros((len(_C), 3)); _N[np.arange(len(_C)), _F] = _S[np.arange(len(_C)), _F]
_PULL = 1. - np.eye(3)[_F]
_ALL = (_S, _U, _N, _PULL)
_nq = len(_Q) * 4


class Mesh:
    def __init__(self, name):
        self.name = name
        self.parts = {}
        self.stack = [(np.eye(3), np.zeros(3), 1.)]
        self.rng = random.Random(name)
        self.plain = False

    # ---------------------------------------------------------------- placing
    @contextmanager
    def at(self, x=0., y=0., z=0., yaw=0., pitch=0., roll=0., scale=1.):
        R, T, S = self.stack[-1]
        self.stack.append((R @ rot(yaw, pitch, roll), T + R @ (np.array([x, y, z], float) * S), S * scale))
        try:
            yield self
        finally:
            self.stack.pop()

    def _push(self, mat, P, N, UV, C, q, t, aux=None):
        """P,N (n,3), UV (n,2), C (n,3) or colour; q (k,4), t (k,3) corner indices."""
        R, T, S = self.stack[-1]
        P = np.asarray(P, float) @ R.T * S + T
        N = np.asarray(N, float) @ R.T
        n = len(P)
        C = np.asarray(C, float)
        if C.ndim == 1:
            C = np.broadcast_to(C, (n, 3))
        d = self.parts.setdefault(mat, dict(P=[], N=[], UV=[], C=[], q=[], t=[], A=[], n=0))
        UV = np.asarray(UV, np.float32)
        if mat in GRAIN and not self.plain:             # the kit lays u along the grain, the texture has it along v
            UV = UV[:, ::-1]
        d["P"].append(P.astype(np.float32)); d["N"].append(N.astype(np.float32)); d["UV"].append(UV * S)
        d["C"].append(C.astype(np.float32))
        if q is not None and len(q):
            d["q"].append(np.asarray(q, np.int64) + d["n"])
        if t is not None and len(t):
            d["t"].append(np.asarray(t, np.int64) + d["n"])
        d["A"].append(np.zeros((n, 4), np.float32) if aux is None else np.broadcast_to(np.asarray(aux, np.float32), (n, 4)))
        d["n"] += n

    # ---------------------------------------------------------------- boxes
    def boxes(self, centre, size, mat, col=WHITE, b=.004, Rm=None, uvoff=None, grain=None):
        """Many bevelled boxes at once. centre, size (n,3); col one colour or (n,3)."""
        c = np.atleast_2d(np.asarray(centre, float)); s = np.abs(np.atleast_2d(np.asarray(size, float)))
        n = max(len(c), len(s)); c = np.broadcast_to(c, (n, 3)); h = np.broadcast_to(s, (n, 3)) * .5
        b = np.minimum(np.broadcast_to(np.asarray(b, float), (n,)), h.min(axis=1) * .49)[:, None, None]
        m = len(_C); nq = _nq
        if not b.any():                                        # sharp box: the six faces are enough
            m = nq = 24
        _S, _U, _N, _PULL = [x[:m] for x in _ALL]; L = _S[None] * h[:, None, :] - _S[None] * _PULL[None] * b
        # uv: the two other axes of the face; along the grain when the texture has one
        W = L if uvoff is not None else L + (c[:, None, :] if Rm is None else 0.)
        uv = np.empty((n, m, 2))
        A = np.array([[1, 2], [0, 2], [0, 1]])
        uv[..., 0] = np.take_along_axis(W, np.broadcast_to(A[_U, 0][None, :, None], (n, m, 1)), 2)[..., 0]
        uv[..., 1] = np.take_along_axis(W, np.broadcast_to(A[_U, 1][None, :, None], (n, m, 1)), 2)[..., 0]
        if grain is None:
            grain = mat in GRAIN
        if grain:
            swap = np.take_along_axis(h, np.broadcast_to(A[_U, 1][None], (n, m)), 1) > np.take_along_axis(h, np.broadcast_to(A[_U, 0][None], (n, m)), 1)
            uv = np.where(swap[..., None], uv[..., ::-1], uv)
        if uvoff is not None:
            if isinstance(uvoff, bool):
                uvoff = np.array([[self.rng.random() * 7, self.rng.random() * 7] for _ in range(n)])
            uv = uv + np.asarray(uvoff)[:, None, :]
        N = np.broadcast_to(_N[None], (n, m, 3))
        if Rm is not None:
            Rm = np.asarray(Rm); Rm = Rm[None] if Rm.ndim == 2 else Rm
            L = np.einsum("nij,nmj->nmi", np.broadcast_to(Rm, (n, 3, 3)), L); N = np.einsum("nij,nmj->nmi", np.broadcast_to(Rm, (n, 3, 3)), N)
        P = L + c[:, None, :]
        col = np.asarray(lin(col) if isinstance(col, str) else col, float)
        if col.ndim == 2:
            col = np.repeat(col, m, 0)
        base = (np.arange(n) * m)[:, None, None]
        q = np.arange(nq).reshape(-1, 4)[None] + base
        t = (np.arange(nq, m).reshape(-1, 3))[None] + base
        self._push(mat, P.reshape(-1, 3), N.reshape(-1, 3), uv.reshape(-1, 2), col, q.reshape(-1, 4), t.reshape(-1, 3))

    def box(self, x0, x1, y0, y1, z0, z1, mat, col=WHITE, b=.004, rnd=False, grain=None):
        self.boxes([((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2)], [(x1 - x0, y1 - y0, z1 - z0)], mat, col, b, uvoff=True if rnd else None, grain=grain)

    def cbox(self, x, y, z, sx, sy, sz, mat, col=WHITE, b=.004, yaw=0., pitch=0., roll=0., rnd=True, grain=None):
        """Box by its middle, turned around it."""
        turned = yaw or pitch or roll
        self.boxes([(x, y, z)], [(sx, sy, sz)], mat, col, b, Rm=rot(yaw, pitch, roll) if turned else None, uvoff=True if rnd else None, grain=grain)

    def ax(self, axis, a0, a1, n0, n1, z0, z1, mat, col=WHITE, b=.004, **kw):
        """Box along a wall: axis 'x' runs along x (n is y), axis 'y' runs along y (n is x)."""
        if axis == "x":
            self.box(a0, a1, n0, n1, z0, z1, mat, col, b, **kw)
        else:
            self.box(n0, n1, a0, a1, z0, z1, mat, col, b, **kw)

    # ---------------------------------------------------------------- flat faces
    def quad(self, p, mat, col=WHITE, uv=None, normal=None, both=False):
        """Four corners in game coordinates: left bottom, right bottom, right top, left top as the viewer sees them."""
        p = np.asarray(p, float)
        u, v = p[1] - p[0], p[3] - p[0]
        n = np.cross(v, u)                      # left-handed frame: towards the viewer
        n = n / max(1e-9, np.linalg.norm(n)) if normal is None else np.asarray(normal, float)
        if uv is None:
            uv = [(0, 0), (np.linalg.norm(u), 0), (np.linalg.norm(u), np.linalg.norm(v)), (0, np.linalg.norm(v))]
        self._push(mat, p, np.broadcast_to(n, (4, 3)), uv, lin(col), [(0, 1, 2, 3)], None)
        if both:
            self._push(mat, p, np.broadcast_to(-n, (4, 3)), uv, lin(col), [(0, 1, 2, 3)], None)

    def plane(self, x0, x1, y0, y1, z, mat, col=WHITE, up=True, uv=None):
        """Horizontal face. With uv (u0,v0,u1,v1) the picture's top is at y0 (north)."""
        if uv is None:
            w = [(x0, -y1), (x1, -y1), (x1, -y0), (x0, -y0)]
        else:
            w = [(uv[0], uv[1]), (uv[2], uv[1]), (uv[2], uv[3]), (uv[0], uv[3])]
        self._push(mat, [(x0, y1, z), (x1, y1, z), (x1, y0, z), (x0, y0, z)], np.broadcast_to((0, 0, 1. if up else -1.), (4, 3)), w, lin(col), [(0, 1, 2, 3)], None)

    def picture(self, w, h, mat, uv, x=0., col=WHITE):
        """Upright picture in the local frame, centred, seen from +x looking along -x."""
        # standing at +x and looking to -x, the viewer's right is -y
        a = [(x, w / 2, -h / 2), (x, -w / 2, -h / 2), (x, -w / 2, h / 2), (x, w / 2, h / 2)]
        u0, v0, u1, v1 = uv
        self.quad(a, mat, col, [(u0, v0), (u1, v0), (u1, v1), (u0, v1)], normal=(1, 0, 0))

    # ---------------------------------------------------------------- round things
    def grid(self, P, N, UV, mat, col=WHITE, loop_u=False, aux=None):
        """Surface from (r,c,3) points."""
        P = np.asarray(P, float); r, c = P.shape[:2]
        i = np.arange(r * c).reshape(r, c)
        q = np.stack([i[:-1, :-1], i[:-1, 1:], i[1:, 1:], i[1:, :-1]], -1).reshape(-1, 4)
        C = np.asarray(lin(col) if isinstance(col, str) else col, float)
        if C.ndim == 3:
            C = C.reshape(-1, 3)
        self._push(mat, P.reshape(-1, 3), np.asarray(N).reshape(-1, 3), np.asarray(UV).reshape(-1, 2), C, q, None, aux)

    def lathe(self, prof, mat, col=WHITE, n=24, crease=35., x=0., y=0., z=0., a0=0., a1=math.tau, sx=1., sy=1.):
        """Turn a profile [(r,z),...] (bottom to top, outside) around the local z axis."""
        prof = [np.array(p, float) for p in prof]
        runs, run = [], [prof[0]]
        for i in range(1, len(prof)):
            run.append(prof[i])
            if i < len(prof) - 1:
                d0, d1 = prof[i] - prof[i - 1], prof[i + 1] - prof[i]
                l0, l1 = np.linalg.norm(d0), np.linalg.norm(d1)
                if l0 > 1e-9 and l1 > 1e-9 and np.degrees(np.arccos(np.clip(d0 @ d1 / l0 / l1, -1, 1))) > crease:
                    runs.append(run); run = [prof[i]]
        runs.append(run)
        ang = np.linspace(a0, a1, n + 1); ca, sa = np.cos(ang), np.sin(ang)
        for run in runs:
            R = np.array(run); d = np.diff(R, axis=0); ln = np.maximum(1e-9, np.linalg.norm(d, axis=1))[:, None]
            fn = np.stack([d[:, 1], -d[:, 0]], 1) / ln
            vn = np.empty_like(R); vn[0] = fn[0]; vn[-1] = fn[-1]; vn[1:-1] = fn[:-1] + fn[1:]
            vn /= np.maximum(1e-9, np.linalg.norm(vn, axis=1))[:, None]
            s = np.concatenate([[0], np.cumsum(ln[:, 0])])
            rr = max(.02, float(np.abs(R[:, 0]).max()))
            P = np.stack([x + np.outer(R[:, 0], ca) * sx, y + np.outer(R[:, 0], sa) * sy, z + np.repeat(R[:, 1:2], n + 1, 1)], -1)
            N = np.stack([np.outer(vn[:, 0], ca) / sx, np.outer(vn[:, 0], sa) / sy, np.repeat(vn[:, 1:2], n + 1, 1)], -1)
            N /= np.maximum(1e-9, np.linalg.norm(N, axis=-1))[..., None]
            if np.ptp(R[:, 1]) < 1e-6:          # a flat disc: straight projection
                UV = P[..., :2]
            else:
                UV = np.stack([np.repeat((ang * rr)[None], len(R), 0), np.repeat(s[:, None], n + 1, 1)], -1)
            self.grid(P, N, UV, mat, col)

    def cyl(self, x, y, z0, z1, r, mat, col=WHITE, n=24, b=.006, r1=None, caps=True):
        r1 = r if r1 is None else r1
        b = min(b, (z1 - z0) * .4, r * .4, r1 * .4)
        p = ([(0, z0)] if caps else []) + [(r - b, z0), (r, z0 + b), (r1, z1 - b), (r1 - b, z1)] + ([(0, z1)] if caps else [])
        self.lathe(p, mat, col, n, x=x, y=y, crease=50.)

    def rod(self, a, b, r, mat, col=WHITE, n=12, r1=None):
        self.tube([a, b], r, mat, col, n, r1=r1)

    def tube(self, pts, r, mat, col=WHITE, n=12, closed=False, caps=True, r1=None, smooth=0):
        """Round bar along points. r may be a list."""
        p = np.asarray(pts, float)
        if smooth:
            p = spline(p, smooth, closed)
        k = len(p)
        r = np.interp(np.linspace(0, 1, k), np.linspace(0, 1, len(r)), r) if np.ndim(r) and len(r) != k else r
        rad = np.broadcast_to(np.asarray(r, float), (k,)) if r1 is None else np.linspace(r, r1, k)
        if closed:
            tan = np.roll(p, -1, 0) - np.roll(p, 1, 0)
        else:
            tan = np.gradient(p, axis=0)
        tan /= np.maximum(1e-9, np.linalg.norm(tan, axis=1))[:, None]
        U, V = frames(tan, closed)
        ang = np.linspace(0, math.tau, n + 1)
        if closed:
            p, tan, U, V, rad = [np.concatenate([q, q[:1]]) for q in (p, tan, U, V, rad)]
            k += 1
        N = np.cos(ang)[None, :, None] * U[:, None] + np.sin(ang)[None, :, None] * V[:, None]
        P = p[:, None] + N * rad[:, None, None]
        s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))])
        UV = np.stack([np.repeat(s[:, None], n + 1, 1), np.repeat((ang * float(rad.mean()))[None], k, 0)], -1)
        self.grid(P, N, UV, mat, col)
        if caps and not closed:
            for e, sg in ((0, -1.), (-1, 1.)):
                if rad[e] > .0015:
                    i = np.arange(n)
                    PP = np.concatenate([p[e][None], P[e, :n]])
                    self._push(mat, PP, np.broadcast_to(tan[e] * sg, (n + 1, 3)), np.concatenate([[(0, 0)], np.stack([np.cos(ang[:n]), np.sin(ang[:n])], 1) * rad[e]]),
                               lin(col), None, np.stack([np.zeros(n, int), 1 + i, 1 + (i + 1) % n], 1))

    def sweep(self, prof, path, mat, col=WHITE, closed_prof=False, up=(0, 0, 1), crease=35., flip=False):
        """Drag a profile [(side, height)...] along a path, kept upright. side is to the right of travel."""
        p = np.asarray(path, float)
        tan = np.gradient(p, axis=0); tan /= np.linalg.norm(tan, axis=1)[:, None]
        up = np.asarray(up, float)
        side = np.cross(up, tan); side /= np.maximum(1e-9, np.linalg.norm(side, axis=1))[:, None]   # left-handed: up x fwd = right
        ups = np.cross(tan, side)
        q = [np.array(a, float) for a in prof]
        if closed_prof:
            q.append(q[0])
        s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))])
        runs, run = [], [q[0]]
        for i in range(1, len(q)):
            run.append(q[i])
            if i < len(q) - 1:
                a, b = q[i] - q[i - 1], q[i + 1] - q[i]
                if np.degrees(np.arccos(np.clip(a @ b / max(1e-9, np.linalg.norm(a) * np.linalg.norm(b)), -1, 1))) > crease:
                    runs.append(run); run = [q[i]]
        runs.append(run)
        v0 = 0.
        for run in runs:
            R = np.array(run); d = np.diff(R, axis=0); ln = np.maximum(1e-9, np.linalg.norm(d, axis=1))
            fn = np.stack([-d[:, 1], d[:, 0]], 1) / ln[:, None] * (-1. if flip else 1.)
            vn = np.empty_like(R); vn[0] = fn[0]; vn[-1] = fn[-1]; vn[1:-1] = fn[:-1] + fn[1:]
            vn /= np.maximum(1e-9, np.linalg.norm(vn, axis=1))[:, None]
            v = v0 + np.concatenate([[0], np.cumsum(ln)]); v0 = v[-1]
            P = p[:, None] + side[:, None] * R[None, :, :1] + ups[:, None] * R[None, :, 1:]
            N = side[:, None] * vn[None, :, :1] + ups[:, None] * vn[None, :, 1:]
            UV = np.stack([np.repeat(s[:, None], len(R), 1), np.repeat(v[None], len(p), 0)], -1)
            self.grid(P, N, UV, mat, col)

    def ball(self, x, y, z, rx, ry=None, rz=None, mat="Plain", col=WHITE, n=20, m=12, e=1., yaw=0., pitch=0., roll=0., z0=-1., aux=None, uvs=1.):
        """Ellipsoid, or with e<1 a puffy box (cushion). z0 -1..1 cuts the bottom off."""
        ry = rx if ry is None else ry; rz = rx if rz is None else rz
        ph = np.linspace(math.asin(max(-1., z0)), math.pi / 2, m + 1); th = np.linspace(0, math.tau, n + 1)

        def pw(v, k):
            return np.sign(v) * np.abs(v) ** k
        cp, sp = np.cos(ph)[:, None], np.sin(ph)[:, None]; ct, st = np.cos(th)[None], np.sin(th)[None]
        e1, e2 = (e, e) if not isinstance(e, tuple) else e
        X = pw(cp, e1) * pw(ct, e2); Y = pw(cp, e1) * pw(st, e2); Z = np.repeat(pw(sp, e1), n + 1, 1)
        P = np.stack([X * rx, Y * ry, Z * rz], -1)
        NN = np.stack([pw(cp, 2 - e1) * pw(ct, 2 - e2) / rx, pw(cp, 2 - e1) * pw(st, 2 - e2) / ry, np.repeat(pw(sp, 2 - e1), n + 1, 1) / rz], -1)
        NN /= np.maximum(1e-9, np.linalg.norm(NN, axis=-1))[..., None]
        big = np.abs(NN).argmax(-1)
        UV = np.where((big == 2)[..., None], P[..., :2], np.where((big == 1)[..., None], P[..., [0, 2]], P[..., [1, 2]])) * uvs
        # one projection per row of faces would tear: use a plain wrap when it is round
        if e1 > .7:
            UV = np.stack([np.repeat((th * (rx + ry) / 2)[None], m + 1, 0), np.repeat((ph * (rx + rz) / 2)[:, None], n + 1, 1)], -1) * uvs
        M = rot(yaw, pitch, roll)
        self.grid(P @ M.T + np.array([x, y, z]), NN @ M.T, UV, mat, col, aux=aux)

    def cushion(self, x, y, z, sx, sy, sz, mat="Fabric", col=WHITE, r=.05, puff=.02, yaw=0., pitch=0., roll=0., piping=None, n=3):
        """Upholstery: a rounded box with slightly blown faces and, when asked, piping along the edges. (x,y,z) is its middle."""
        h = np.array([sx, sy, sz]) / 2; r = min(r, h.min() * .98)
        M = rot(yaw, pitch, roll); off = np.array([self.rng.random() * 5, self.rng.random() * 5])
        t = [np.concatenate([-h[a] + r * (1 - np.cos(np.linspace(0, math.pi / 2, n + 1)[:-1])), np.linspace(-h[a] + r, h[a] - r, 5), h[a] - r * (1 - np.cos(np.linspace(0, math.pi / 2, n + 1)[:-1]))[::-1]]) for a in range(3)]
        for f in range(3):
            u, v = [a for a in range(3) if a != f]
            g, w = np.meshgrid(t[u], t[v], indexing="ij")
            for sg in (-1., 1.):
                Q = np.zeros(g.shape + (3,)); Q[..., u] = g; Q[..., v] = w; Q[..., f] = sg * h[f]
                core = np.clip(Q, -(h - r), h - r); d = Q - core
                L = np.linalg.norm(d, axis=-1); Nn = d / np.maximum(1e-9, L)[..., None]
                P = core + Nn * r
                bl = np.clip(1 - (g / h[u]) ** 2, 0, 1) * np.clip(1 - (w / h[v]) ** 2, 0, 1)
                P[..., f] += sg * puff * bl ** .6
                # normals: tilt with the puff
                Nn[..., u] += puff * 2 * g / h[u] ** 2 * np.clip(1 - (w / h[v]) ** 2, 0, 1)
                Nn[..., v] += puff * 2 * w / h[v] ** 2 * np.clip(1 - (g / h[u]) ** 2, 0, 1)
                Nn /= np.linalg.norm(Nn, axis=-1)[..., None]
                # keep only this face's share: up to the 45 degree line
                self.grid(P @ M.T + np.array([x, y, z]), Nn @ M.T, np.stack([g, w], -1) + off, mat, col)
        if piping:
            for s in (-1, 1):
                e = h - r * .3
                ring = [(-e[0] + r, -e[1]), (e[0] - r, -e[1]), (e[0], -e[1] + r), (e[0], e[1] - r), (e[0] - r, e[1]), (-e[0] + r, e[1]), (-e[0], e[1] - r), (-e[0], -e[1] + r)]
                pts = np.array([(a, b2, s * (h[2] - r * .3)) for a, b2 in ring]) @ M.T + np.array([x, y, z])
                self.tube(pts, .007, mat, piping, 6, closed=True, smooth=2)

    def prism(self, poly, z0, z1, mat, col=WHITE, b=.0, top=True, bottom=True, side_mat=None, side_col=None):
        """Upright extrusion of a simple polygon [(x,y)...]."""
        p = np.asarray(poly, float)
        if area(p) < 0:
            p = p[::-1]
        k = len(p); e = np.roll(p, -1, 0) - p; ln = np.linalg.norm(e, axis=1)
        n = np.stack([e[:, 1], -e[:, 0]], 1) / np.maximum(1e-9, ln)[:, None]
        q = p
        if b:
            m = n + np.roll(n, 1, 0); m /= np.maximum(.35, (m * n).sum(1))[:, None]
            q = p - m * b
        s = 0.
        sm, sc = side_mat or mat, side_col or col
        for i in range(k):
            j = (i + 1) % k
            self._push(sm, [(*p[i], z0), (*p[j], z0), (*p[j], z1 - b), (*p[i], z1 - b)], np.broadcast_to((*n[i], 0), (4, 3)), [(s, z0), (s + ln[i], z0), (s + ln[i], z1), (s, z1)], lin(sc), [(0, 1, 2, 3)], None)
            if b:
                self._push(sm, [(*p[i], z1 - b), (*p[j], z1 - b), (*q[j], z1), (*q[i], z1)], [(*n[i], 0), (*n[i], 0), (0, 0, 1), (0, 0, 1)], [(s, z1 - b), (s + ln[i], z1 - b), (s + ln[i], z1), (s, z1)], lin(sc), [(0, 1, 2, 3)], None)
            s += ln[i]
        tri = earclip(q)
        if top:
            self._push(mat, [(*a, z1) for a in q], np.broadcast_to((0, 0, 1.), (k, 3)), q * (1, -1), lin(col), None, tri)
        if bottom:
            self._push(mat, [(*a, z0) for a in p], np.broadcast_to((0, 0, -1.), (k, 3)), p * (1, -1), lin(col), None, tri)

    def plate(self, poly, th, mat, col=WHITE, x=0., b=.003, uv=None):
        """Flat shape in the local y-z plane (polygon of (y,z)), th thick along x, centred."""
        with self.at(x, 0, 0):
            R, T, S = self.stack[-1]
            M = np.array([[0, 0, 1.], [1, 0, 0], [0, 1, 0]])    # prism's (x,y,z) -> local (y,z,x)
            self.stack.append((R @ M, T, S))
            self.prism(poly, -th / 2, th / 2, mat, col, b=min(b, th * .4))
            self.stack.pop()

    def many(self, other, places, cols=None):
        """Copies of another mesh: places (x,y,z,yaw[,scale[,pitch,roll]])."""
        for i, pl in enumerate(places):
            x, y, z, yaw, *r = pl
            with self.at(x, y, z, yaw, scale=r[0] if r else 1., pitch=r[1] if len(r) > 1 else 0., roll=r[2] if len(r) > 2 else 0.):
                self.add(other, None if cols is None else cols[i])

    def add(self, other, col=None, remap=None):
        self.plain = True
        for mat, d in other.parts.items():
            P, N, UV, C, A = [np.concatenate(d[k]) for k in ("P", "N", "UV", "C", "A")]
            if col is not None:
                C = C * np.asarray(lin(col))
            q = np.concatenate(d["q"]) if d["q"] else None; t = np.concatenate(d["t"]) if d["t"] else None
            S = self.stack[-1][2]
            self._push((remap or {}).get(mat, mat), P, N, UV / S if mat.startswith("P_") or mat in ("Pics", "PicsGlow", "RoadRug") else UV, C, q, t, A)
        self.plain = False

    # ---------------------------------------------------------------- out
    def tris(self):
        return sum(sum(len(a) for a in d["q"]) * 2 + sum(len(a) for a in d["t"]) for d in self.parts.values())

    def arrays(self):
        """Blender frame: per material P (n,3), N, UV, C, quads, tris with outward winding."""
        out = {}
        for mat, d in self.parts.items():
            P, N, UV, C, A = [np.concatenate(d[k]) for k in ("P", "N", "UV", "C", "A")]
            P = P * (1, -1, 1); N = N * (1, -1, 1)
            ln = np.linalg.norm(N, axis=1); N = N / np.maximum(1e-9, ln)[:, None]
            faces = {}
            for key, k in (("q", 4), ("t", 3)):
                F = np.concatenate(d[key]) if d[key] else np.zeros((0, k), np.int64)
                if len(F):
                    a, b, c = P[F[:, 0]], P[F[:, 1]], P[F[:, 2]]
                    g = np.cross(b - a, c - a)
                    if k == 4:
                        g = g + np.cross(c - a, P[F[:, 3]] - a)
                    size = np.linalg.norm(g, axis=1)
                    keep = size > 1e-10
                    flip = (g * N[F].mean(1)).sum(1) < 0
                    F = np.where(flip[:, None], F[:, ::-1], F)[keep]
                faces[key] = F
            out[mat] = (P, N, UV, C, A, faces["q"], faces["t"])
        return out


# -------------------------------------------------------------------- helpers
def area(p):
    x, y = p[:, 0], p[:, 1]
    return .5 * float(np.dot(x, np.roll(y, -1)) - np.dot(y, np.roll(x, -1)))


def earclip(p):
    p = np.asarray(p, float); idx = list(range(len(p)))
    if area(p) < 0:
        idx = idx[::-1]
    out = []

    def cross(a, b, c):
        return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
    guard = 0
    while len(idx) > 3 and guard < 10000:
        guard += 1
        for i in range(len(idx)):
            a, b, c = idx[i - 1], idx[i], idx[(i + 1) % len(idx)]
            if cross(p[a], p[b], p[c]) <= 1e-12:
                continue
            if any(j not in (a, b, c) and cross(p[a], p[b], p[j]) >= -1e-12 and cross(p[b], p[c], p[j]) >= -1e-12 and cross(p[c], p[a], p[j]) >= -1e-12 for j in idx):
                continue
            out.append((a, b, c)); idx.pop(i); break
        else:
            idx.pop(0)
    if len(idx) == 3:
        out.append(tuple(idx))
    return np.array(out)


def frames(tan, closed=False):
    t0 = tan[0]
    u = np.cross(t0, (0, 0, 1.)) if abs(t0[2]) < .95 else np.cross(t0, (0, 1., 0))
    u /= np.linalg.norm(u); U = [u]
    for i in range(1, len(tan)):
        v = U[-1] - tan[i] * (U[-1] @ tan[i]); l = np.linalg.norm(v)
        U.append(v / l if l > 1e-6 else U[-1])
    U = np.array(U)
    return U, np.cross(tan, U)


def spline(p, k=6, closed=False):
    """Catmull-Rom through the points."""
    p = np.asarray(p, float); n = len(p)
    g = (lambda i: p[i % n]) if closed else (lambda i: p[min(max(i, 0), n - 1)] if 0 <= i < n else (2 * p[0] - p[1] if i < 0 else 2 * p[-1] - p[-2]))
    out = []
    for i in range(n if closed else n - 1):
        a, b, c, d = g(i - 1), g(i), g(i + 1), g(i + 2)
        for j in range(k):
            t = j / k
            out.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    if not closed:
        out.append(p[-1])
    return np.array(out)


def minus(rect, holes):
    """Rectangle (x0,x1,y0,y1) without the holes, as rectangles."""
    x0, x1, y0, y1 = rect
    hs = [(max(x0, a), min(x1, b), max(y0, c), min(y1, d)) for a, b, c, d in holes]
    hs = [h for h in hs if h[1] - h[0] > 1e-6 and h[3] - h[2] > 1e-6]
    if not hs:
        return [rect]
    ys = sorted({y0, y1, *[h[2] for h in hs], *[h[3] for h in hs]})
    rows = []
    for a, b in zip(ys, ys[1:]):
        cut = sorted((h[0], h[1]) for h in hs if h[2] < b - 1e-9 and h[3] > a + 1e-9)
        x, spans = x0, []
        for c, d in cut:
            if c > x + 1e-9:
                spans.append((x, c))
            x = max(x, d)
        if x < x1 - 1e-9:
            spans.append((x, x1))
        rows.append((a, b, spans))
    out = []
    for a, b, spans in rows:
        for s in spans:
            for r in out:
                if abs(r[0] - s[0]) < 1e-9 and abs(r[1] - s[1]) < 1e-9 and abs(r[3] - a) < 1e-9:
                    r[3] = b
                    break
            else:
                out.append([s[0], s[1], a, b])
    return [tuple(r) for r in out]


def rounded(x0, x1, y0, y1, r, n=8):
    """Rounded rectangle as a polygon."""
    out = []
    for cx, cy, a in ((x1 - r, y1 - r, 0), (x0 + r, y1 - r, 90), (x0 + r, y0 + r, 180), (x1 - r, y0 + r, 270)):
        for i in range(n + 1):
            t = math.radians(a + 90 * i / n)
            out.append((cx + r * math.cos(t), cy + r * math.sin(t)))
    return out


def circle(x, y, r, n=48, r2=None):
    r2 = r if r2 is None else r2
    return [(x + r * math.cos(math.tau * i / n), y + r2 * math.sin(math.tau * i / n)) for i in range(n)]


# -------------------------------------------------------------------- finished models
_props, _table = {}, None


def prop(name):
    """A CC0 model or toy vehicle from Art/House/Props as a Mesh: front +x, right +y, standing on z 0."""
    global _table
    import json
    from pathlib import Path
    art = Path(__file__).resolve().parents[2] / "Art" / "House"
    if _table is None:
        _table = json.loads((art / "props.json").read_text())["props"]
        if (art / "minis.json").exists():
            _table.update(json.loads((art / "minis.json").read_text()))
    if name not in _props:
        z = np.load(art / "Props" / (name + ".npz")); m = Mesh(name)
        for i, slot in enumerate(_table[name]["slots"]):
            P = z["P%d" % i]; C = z["C%d" % i] if "C%d" % i in z.files else WHITE
            # The corners of a glTF run so that its outside is the front; the kit's frame is a mirror, so there the two must point apart. Where they do not, the light
            # directions were read inside out (45 of the models: cabinet, arm chairs, bowls, ducks, apples, trunks), and the export, which goes by them, turned those faces inwards too.
            N = z["N%d" % i].astype(np.float32); K = P.reshape(-1, 3, 3); g = np.cross(K[:, 1] - K[:, 0], K[:, 2] - K[:, 0])
            N[np.repeat((g * N.reshape(-1, 3, 3).sum(1)).sum(1) > 0, 3)] *= -1
            m._push(slot, P, N, z["U%d" % i], C, None, np.arange(len(P)).reshape(-1, 3))
        m.size = _table[name]["size"]; _props[name] = m
    return _props[name]


def put(k, name, x, y, z=0., yaw=0., scale=1., col=None, pitch=0., roll=0.):
    m = prop(name)
    with k.at(x, y, z, yaw, pitch, roll, scale):
        k.add(m, col)
    return m.size
