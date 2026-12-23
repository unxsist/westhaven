"""Hair, sculpted lock by lock: every lock is combed over the skull from its root and carries its own strands.

All points here are in head space (see face.py); the field the parts go into is in world space.
"""
import math

import numpy as np

import geo
from geo import NOISE, ramp, rx, ry, rz, smax, smin, unit
from paint import Mat, dab

C = np.array([0.0, -0.020, 0.250])          # the middle of the skull


class Skull:
    """The distance to a head without hair (head space), from its mesh."""

    def __init__(self, face, voxel=0.0025, band=0.07):
        V = face["V"]
        counts, flat = face["counts"], face["flat"]
        st = np.concatenate([[0], np.cumsum(counts)[:-1]])
        tri = np.concatenate([np.stack([flat[st[counts >= k + 2]], flat[st[counts >= k + 2] + k], flat[st[counts >= k + 2] + k + 1]], 1) for k in range(1, counts.max() - 1)])
        g = geo.vdb()
        t = g.createLinearTransform(voxelSize=voxel)
        G = g.FloatGrid.createLevelSetFromPolygons(V.astype(np.float32), triangles=tri.astype(np.uint32), transform=t, halfWidth=band / voxel)
        self.lo = np.floor((V.min(0) - band) / voxel).astype(int)
        hi = np.ceil((V.max(0) + band) / voxel).astype(int)
        A = np.zeros(tuple(hi - self.lo + 1), np.float32)
        G.copyToArray(A, ijk=tuple(int(x) for x in self.lo))
        self.D, self.v, self.origin = A, voxel, self.lo * voxel
        self.band = band

    def d(self, P):
        from paint import trilinear
        P = np.atleast_2d(np.asarray(P, np.float32))
        out = trilinear(self.D, self.origin.astype(np.float32), self.v, P)
        # outside the grid: at least as far as the edge of it
        lo, hi = self.origin + self.v, self.origin + (np.array(self.D.shape) - 2) * self.v
        q = np.linalg.norm(np.maximum(np.maximum(lo - P, P - hi), 0), axis=1)
        return (out + q).astype(np.float32)

    def n(self, p, e=0.004):
        p = np.asarray(p, float)
        g = np.array([self.d(p + np.eye(3)[a] * e)[0] - self.d(p - np.eye(3)[a] * e)[0] for a in range(3)])
        return unit(g) if np.linalg.norm(g) > 1e-6 else unit(p - C)

    def onto(self, p, lift):
        p = np.asarray(p, float).copy()
        for _ in range(4):
            p = p - self.n(p) * (self.d(p)[0] - lift)
        return p

    def at(self, az, el, lift=0.004):
        """The point of the scalp in a direction: az 0 = front, 90 = the figure's left; el up."""
        a, e = math.radians(az), math.radians(el)
        u = np.array([math.sin(a) * math.cos(e), -math.cos(a) * math.cos(e), math.sin(e)])
        s = 0.25
        for _ in range(40):
            s -= (self.d(C + u * s)[0] - lift) * 0.9
        return C + u * s


def hairline(phi, front=0.328, temple=0.296, burn=0.212, ear=0.222, nape=0.135):
    """Height of the edge of the hair at an azimuth (degrees, 0 front, 180 back)."""
    return np.interp(np.abs(phi), [0, 28, 48, 62, 72, 84, 100, 122, 150, 180], [front, front - 0.002, temple, temple - 0.030, burn + 0.004, burn, ear, ear - 0.040, nape + 0.012, nape]).astype(np.float32)


def strands(a, seed):
    """Fine lines across a lock; a runs from -1 to 1."""
    f = seed * 1.7
    return 0.5 * np.sin(a * 9.0 + f) + 0.32 * np.sin(a * 17.0 + 2.1 * f) + 0.25 * np.sin(a * 31.0 + 0.7 * f)


class Hair:
    def __init__(self, F, rig, skull, region="B", seed=0):
        self.F, self.S = F, skull
        self.H0, self.k = rig.H0, rig.head_k
        self.R = getattr(rig, "head_R", None)         # a hat in the hand: head space turned (columns: its axes)
        self.r = np.random.RandomState(seed)
        self.mat = Mat((1, 1, 1), 0.58, 0.0, region, grain=0.0, wash=1.25)
        self.n = 0
        self.paths = []                                # every lock as a line: strands.py lays hairs along them

    def h(self, P):
        q = P - self.H0.astype(np.float32)
        return ((q if self.R is None else q @ np.float32(self.R)) / self.k).astype(np.float32)

    def w(self, q):
        q = np.asarray(q, float) * self.k
        return self.H0 + (q if self.R is None else q @ self.R.T)

    def add(self, fn, lo, hi, mat=None, bump=None, **kw):
        """A part given in head space."""
        k = self.k
        b = None if bump is None else (lambda P: bump(self.h(P)) * k)
        kk = kw.pop("k", 0.0)
        lo, hi = np.minimum(lo, hi), np.maximum(lo, hi)
        c = self.w([[x, y, z] for x in (lo[0], hi[0]) for y in (lo[1], hi[1]) for z in (lo[2], hi[2])])
        return self.F.add(lambda P: fn(self.h(P)) * k, c.min(0), c.max(0), mat or self.mat, k=kk * k, bump=b, **kw)

    def detail(self, fn):
        """A Mat.detail in head space."""
        return lambda P, N, o: fn(self.h(P), N if self.R is None else N @ np.float32(self.R), o)

    # ---- the hair close to the skin
    def cap(self, thick, line=None, flow=None, soft=0.010, ears=True, tone=0.80, groove=0.0006, k=0.0, freq=1.0, mat=None, tag="cap"):
        """thick: metres, or fn(P). line: fn(azimuth) -> height of the hairline. flow: fn(P) -> a coordinate across the strands (radians)."""
        S = self.S
        line = line or hairline
        flow = flow or (lambda P: 60 * np.arctan2(P[:, 0], P[:, 1] - 0.045))

        def fn(P):
            t = thick(P) if callable(thick) else thick
            phi = np.degrees(np.arctan2(P[:, 0], -(P[:, 1] + 0.02)))
            edge = P[:, 2] - line(phi)
            d = S.d(P) - 0.0012 - (t - 0.0012) * ramp(edge, -0.002, 0.034)          # the edge lies flat on the skin
            d = smax(d, -edge, soft)
            if ears:
                for s in (1, -1):
                    d = smax(d, -geo.ellipsoid(P, (s * 0.118, -0.014, 0.202), (0.040, 0.030, 0.042)), 0.006)
            return d

        def det(P, N, o):
            f = flow(P) * freq
            l = tone * (1 + 0.10 * np.sin(f) + 0.07 * np.sin(f * 2.3 + 1) + 0.05 * np.sin(f * 5.1 + 2))
            o["rgb"] *= l[:, None]

        def bump(P):
            f = flow(P) * freq
            return (groove * (0.5 * np.sin(f) + 0.35 * np.sin(f * 2.3 + 1) + 0.2 * np.sin(f * 5.1 + 2))).astype(np.float32)
        m = (mat or self.mat)
        return self.add(fn, (-0.17, -0.22, 0.10), (0.17, 0.17, 0.46), m.but(detail=self.detail(det)), bump=bump, k=k, tag=tag, bias=-0.0005)

    # ---- combing
    def comb(self, p, flow, length, lift, n=9, follow=1.0):
        """A path over the head. flow(p, t) -> direction; lift(t) -> height above the skin; follow(t): 1 = stays on the head, 0 = hangs free."""
        S = self.S
        p = np.asarray(p, float)
        ds = length / (n - 1)
        pts, nor = [], []
        for i in range(n):
            t = i / (n - 1)
            L = lift(t) if callable(lift) else lift
            w = follow(t) if callable(follow) else follow
            d = S.d(p)[0]
            m = S.n(p)
            if w > 0 or d < L:
                w2 = 1.0 if d < L else w
                p = p - m * (d - L) * w2
            pts.append(p.copy())
            nor.append(m)
            v = unit(flow(p, t))
            if d < L + 0.02:
                v = unit(v - m * (v @ m) * (w if v @ m > 0 else 1.0))
            p = p + v * ds
        return np.array(pts), np.array(nor)

    def lock(self, pts, nor, width, thick, tip=0.12, root=0.75, tone=(0.62, 0.92), k=0.0035, W=None, twist=0.0, seed=None, mat=None, fat=0.45, tag="lock", gr=0.10, cuts=1.5):
        """One flat, tapering lock along a path."""
        self.n += 1
        seed = self.n if seed is None else seed
        pts, nor = np.asarray(pts, np.float32), np.asarray(nor, np.float32)
        m = len(pts)
        u = np.linspace(0, 1, m)
        prof = np.where(u < fat, root + (1 - root) * geo.sm(u / fat), tip + (1 - tip) * np.clip(1 - np.clip((u - fat) / (1 - fat), 0, 1) ** 1.9, 0, 1) ** 0.8).astype(np.float32)
        w, h = width * prof, thick * np.maximum(prof, 0.30)
        self.paths.append(dict(kind="lock", pts=pts, nor=nor, w=float(width), h=float(thick), u=u, prof=prof, W=W))
        T = np.gradient(pts, axis=0)
        T /= np.maximum(np.linalg.norm(T, axis=1, keepdims=True), 1e-9)
        nn = nor - T * np.einsum("ij,ij->i", nor, T)[:, None]
        nn /= np.maximum(np.linalg.norm(nn, axis=1, keepdims=True), 1e-9)
        sd = np.cross(T, nn)
        seg = np.linalg.norm(pts[1:] - pts[:-1], axis=1)
        cum = np.concatenate([[0], np.cumsum(seg)])

        def parts(P):
            sel = np.full(len(P), 1e9, np.float32)           # which stretch of the lock a point belongs to
            best, U, Ac = np.full(len(P), 1e9, np.float32), np.zeros(len(P), np.float32), np.zeros(len(P), np.float32)
            for i in range(m - 1):
                a, ba = pts[i], pts[i + 1] - pts[i]
                L2 = max(float(ba @ ba), 1e-12)
                q = P - a
                t0 = q @ ba / L2
                t = np.clip(t0, 0, 1)
                c = q - t[:, None] * ba
                s_ = sd[i] + (sd[i + 1] - sd[i]) * t[:, None]
                n_ = nn[i] + (nn[i + 1] - nn[i]) * t[:, None]
                ww = w[i] + (w[i + 1] - w[i]) * t
                hh = h[i] + (h[i + 1] - h[i]) * t
                x, y = np.einsum("ij,ij->i", c, s_), np.einsum("ij,ij->i", c, n_)
                # a lock falls apart in strands: shallow valleys along it
                hg = hh * (1 - gr * (1 - np.abs(np.cos(np.clip(x / np.maximum(ww, 1e-6), -1, 1) * np.pi * cuts + seed))))
                over = (t0 - t) * math.sqrt(L2)
                k0 = np.sqrt((x / ww) ** 2 + (y / hg) ** 2)
                k1 = np.sqrt((x / ww ** 2) ** 2 + (y / hg ** 2) ** 2)
                d = np.where(k0 < 1e-5, -np.minimum(ww, hg), k0 * (k0 - 1) / np.maximum(k1, 1e-6))
                z = np.abs(over)
                v = np.abs(d) * 0.2 + np.sqrt(np.maximum(d, 0) ** 2 + z * z)
                if i == 0 or i == m - 2:                       # only the two real ends close the lock; at the joints it runs on
                    e = np.where(over < 0, i == 0, i == m - 2) * z
                    d = np.where(d > 0, np.sqrt(d * d + e * e), np.maximum(d, e - np.minimum(ww, hg) * 0.6))
                b = v < sel
                sel = np.where(b, v, sel).astype(np.float32)
                best = np.where(b, d, best).astype(np.float32)
                U = np.where(b, (cum[i] + t * seg[i]) / max(cum[-1], 1e-9), U)
                Ac = np.where(b, x / np.maximum(ww, 1e-6), Ac)
            return best, U, Ac

        def det(P, N, o):
            _, U, A = parts(P)
            s_ = strands(A + twist * U, seed)
            l = (tone[0] + (tone[1] - tone[0]) * geo.sm(U * 1.25)) * (1 + 0.13 * s_) * (1 + 0.05 * math.sin(seed * 2.4))
            o["rgb"] *= l[:, None]
            o["rough"][:] = 0.57 + 0.06 * s_

        def bump(P):
            _, U, A = parts(P)
            return 0.00042 * strands(A + twist * U, seed)
        r = float(max(w.max(), h.max()))
        mt = (mat or self.mat)
        return self.add(lambda P: parts(P)[0], pts.min(0) - r, pts.max(0) + r, mt.but(detail=self.detail(det)), bump=bump, k=k, W=W, tag=tag)

    def curl(self, c, axis, rad, tube_r, turns=1.5, pitch=None, W=None, tone=(0.66, 0.92), phase=0.0, taper=0.6, k=0.0015):
        """A corkscrew."""
        self.n += 1
        seed = self.n
        R = geo.align((0, 0, 1), axis)
        pitch = pitch or tube_r * 1.7
        n = int(7 * turns) + 2
        t = np.linspace(0, 1, n)
        a = phase + t * turns * 2 * np.pi
        rr = rad * (1 - taper * np.abs(t - 0.4) ** 1.5)
        pts = np.stack([rr * np.cos(a), rr * np.sin(a), (t - 0.5) * turns * pitch], 1) @ R.T + c
        radii = tube_r * (1 - 0.45 * np.abs(2 * t - 1) ** 2)
        pts32, rad32 = pts.astype(np.float32), radii.astype(np.float32)
        ctr = np.asarray(c, np.float32)
        self.paths.append(dict(kind="curl", pts=pts, c=c, axis=R[:, 2], r=tube_r, W=W))

        ax = np.float32(R[:, 2])

        def around(P):
            """Where on the round of the tube: the strands run along it."""
            q = P - ctr
            h_ = q @ ax
            rd = q - h_[:, None] * ax
            r_ = np.linalg.norm(rd, axis=1)
            u = np.arctan2(rd @ np.float32(R[:, 1]), rd @ np.float32(R[:, 0]))
            best = np.full(len(P), 1e9, np.float32)
            lift = np.zeros(len(P), np.float32)
            for m in range(-1, int(turns) + 2):                       # the winding it belongs to
                tt = (u + 2 * np.pi * m - phase) / (turns * 2 * np.pi)
                z = (np.clip(tt, 0, 1) - 0.5) * turns * pitch
                d = np.abs(h_ - z) + 10 * np.maximum(np.maximum(-tt, tt - 1), 0)
                on = d < best
                best[on], lift[on] = d[on], (h_ - z)[on]
            return np.arctan2(lift, r_ - rad * 0.92), r_

        def det(P, N, o):
            ang, r_ = around(P)
            l = tone[0] + (tone[1] - tone[0]) * ramp(r_ / (rad + tube_r), 0.35, 1.0)
            o["rgb"] *= (l * (1 + 0.15 * np.sin(ang * 4 + seed) + 0.12 * np.sin(ang * 9 + 2 * seed) + 0.08 * np.sin(ang * 17)) * (1 + 0.10 * math.sin(seed * 1.9)))[:, None]

        def ridge(P):
            ang = around(self.h(P))[0]
            return (0.00042 * np.sin(ang * 6 + seed) + 0.00022 * np.sin(ang * 13)).astype(np.float32)
        return self.add(lambda P: geo.tube(P, pts32, rad32)[0], pts.min(0) - tube_r, pts.max(0) + tube_r, self.mat.but(detail=self.detail(det), rough=0.40), k=k, W=W, tag="curl", bump=ridge)

    def roll(self, c, axis, rad, wide, thick, turns=1.4, pitch=None, phase=0.0, tone=(0.45, 1.08), inner=0.60, k=0.0012, W=None):
        """A fat curl: a flat bundle of hair rolled up, with the hairs running round in it."""
        self.n += 1
        seed = self.n
        R = geo.align((0, 0, 1), axis)
        pitch = 0.85 * wide if pitch is None else pitch
        ctr, Rf = np.asarray(c, np.float32), np.float32(R)
        span = turns * 2 * np.pi

        def winding(P):
            """Across the bundle (-1 .. 1), out of it (-1 .. 1), how far along (0 .. 1), and its size there."""
            q = (P - ctr) @ Rf
            r_, u = np.hypot(q[:, 0], q[:, 1]), np.arctan2(q[:, 1], q[:, 0])
            best = np.full(len(P), 1e9, np.float32)
            A, B, T = (np.zeros(len(P), np.float32) for _ in range(3))
            for m in range(-1, int(turns) + 2):
                t = (u + 2 * np.pi * m - phase) / span
                tc = np.clip(t, 0, 1)
                rr = rad * (inner + (1 - inner) * (1 - tc) ** 0.8)
                size = np.clip(1.06 - np.abs(2 * tc - 0.9) ** 3.2 * 0.80, 0.18, 1)
                a, b = (q[:, 2] - (tc - 0.5) * turns * pitch) / (wide * size), (r_ - rr) / (thick * size)
                far = np.maximum(np.maximum(-t, t - 1), 0) * span * rad / (thick * size)
                d = np.sqrt(a * a + b * b + far * far)
                on = d < best
                best[on], A[on], B[on], T[on] = d[on], a[on], b[on], tc[on]
            return best, A, B, T

        def fn(P):
            k0, a, b, t = winding(P)
            size = np.clip(1.06 - np.abs(2 * t - 0.9) ** 3.2 * 0.80, 0.18, 1)
            k1 = np.sqrt((a / wide) ** 2 + (b / thick) ** 2 + 1e-9) / size + 1e-3
            d = np.where(k0 < 0.05, -0.8 * thick * size, k0 * (k0 - 1) / np.maximum(k1, 0.35 * k0 / thick))
            g = np.arctan2(b, a)
            return (np.minimum(d, 0.03) + 0.00055 * np.cos(g * 7 + seed) * (np.abs(d) < 0.004)).astype(np.float32)

        def det(P, N, o):
            _, a, b, t = winding(P)
            g = np.arctan2(b, a)
            l = tone[0] + (tone[1] - tone[0]) * ramp(b, -1.0, 0.7) * (0.80 + 0.20 * ramp(1 - np.abs(a), 0.0, 0.5))
            hairs = 0.16 * np.sin(g * 7 + seed + np.pi / 2) + 0.12 * np.sin(g * 17 + 2 * seed + 2 * t) + 0.10 * np.sin(g * 31 + 5 * t)
            o["rgb"] *= (l * (1 + hairs) * (1 + 0.12 * math.sin(seed * 1.9)))[:, None]

        def ridge(P):
            _, a, b, t = winding(self.h(P))
            g = np.arctan2(b, a)
            return (0.00030 * np.sin(g * 17 + 2 * seed + 2 * t) + 0.00020 * np.sin(g * 31 + 5 * t)).astype(np.float32)
        e = float(np.hypot(rad + thick, wide + turns * pitch * 0.5)) + 0.002
        tt = np.linspace(0, 1, 14)
        an = phase + tt * span
        rr = rad * (inner + (1 - inner) * (1 - tt) ** 0.8)
        pts = np.stack([rr * np.cos(an), rr * np.sin(an), (tt - 0.5) * turns * pitch], 1) @ R.T + ctr
        self.paths.append(dict(kind="curl", pts=pts, c=np.asarray(c, float), axis=R[:, 2], r=thick, W=W))
        return self.add(fn, ctr - e, ctr + e, self.mat.but(detail=self.detail(det), rough=0.36), k=k, W=W, tag="curl", bump=ridge)

    def band(self, c, major, minor, R, mat, W=None, sx=1.0, sy=1.0):
        c = np.asarray(c, float)
        e = major * max(sx, sy) + minor
        return self.add(lambda P: geo.torus(P, c, major, minor, R, sx, sy), c - e, c + e, mat, W=W, tag="band", k=0.001)
