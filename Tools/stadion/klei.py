"""Clay for whoever has to look alive (the monster trucks with a face, the wrecks, the football cars): round shapes that flow into each other,
worked out as one distance field and turned into a mesh with a vertex per cell (surface nets). Metres; colours per point. Pure numpy."""
import numpy as np
from kit import rgb, unit


def _v(a):
    return np.asarray(a, float)


class Klei:
    """Every shape: a function of points (n,3) to distance, a colour, how softly it joins (k), and whether it is taken away."""

    def __init__(self, h=.045):
        self.h, self.parts, self.paints = h, [], []

    def put(self, f, col, k=.10, lo=(0, 0, 0), hi=(0, 0, 0), cut=False):
        self.parts.append((f, rgb(col)[:3] if isinstance(col, str) else _v(col), k, _v(lo), _v(hi), cut))
        return self

    def bol(self, at, r, col, k=.10, R=None, cut=False, mirror=False):
        """An egg; `r` one or three radii; R turns it. mirror: also on the other side (y)."""
        at, r = _v(at), np.broadcast_to(_v(r), (3,)).astype(float)
        for s in ((1, -1) if mirror else (1,)):
            c = at * [1, s, 1]
            M = np.eye(3) if R is None else _v(R) if s > 0 else np.diag([1., -1, 1]) @ _v(R) @ np.diag([1., -1, 1])

            def f(P, c=c, M=M):
                q = (P - c) @ M
                a, b = np.linalg.norm(q / r, axis=1), np.linalg.norm(q / (r * r), axis=1)
                return a * (a - 1.) / np.maximum(b, 1e-9)
            m = r.max()
            self.put(f, col, k, c - m, c + m, cut)
        return self

    def been(self, a, b, ra, rb, col, k=.10, flat=1., mirror=False, cut=False):
        """A round bar that gets thinner from a to b; flat < 1 makes it thin in y."""
        for s in ((1, -1) if mirror else (1,)):
            A, B = _v(a) * [1, s, 1], _v(b) * [1, s, 1]

            def f(P, A=A, B=B):
                S = np.array([1., 1. / flat, 1.])
                p, u, v = P * S, A * S, B * S
                d = v - u
                t = np.clip((p - u) @ d / (d @ d), 0, 1)
                return (np.linalg.norm(p - u - t[:, None] * d, axis=1) - (ra + (rb - ra) * t)) * min(1., flat ** .5)
            m = max(ra, rb)
            self.put(f, col, k, np.minimum(A, B) - m, np.maximum(A, B) + m, cut)
        return self

    def blok(self, at, half, rond, col, k=.06, R=None, cut=False, mirror=False):
        at, half = _v(at), _v(half)
        for s in ((1, -1) if mirror else (1,)):
            c = at * [1, s, 1]
            M = np.eye(3) if R is None else _v(R) if s > 0 else np.diag([1., -1, 1]) @ _v(R) @ np.diag([1., -1, 1])

            def f(P, c=c, M=M):
                q = np.abs((P - c) @ M) - (half - rond)
                return np.linalg.norm(np.maximum(q, 0), axis=1) + np.minimum(q.max(1), 0) - rond
            m = np.linalg.norm(half)
            self.put(f, col, k, c - m, c + m, cut)
        return self

    def vin(self, line, at, dik, col, k=.06, plane="xz", R=None, mirror=False):
        """A fin: an outline (n,2) in a plane, `dik` thick, rounded. at: where it stands across that plane."""
        L = _v(line)
        for s in ((1, -1) if mirror else (1,)):
            def f(P, s=s):
                q = P * [1, s, 1]
                if R is not None:
                    q = (q - _v(at)) @ _v(R) + _v(at)
                u, v, w = (q[:, 0], q[:, 2], q[:, 1] - at[1]) if plane == "xz" else (q[:, 0], q[:, 1], q[:, 2] - at[2])
                p = np.stack([u, v], 1)
                d, inside = np.full(len(p), 1e9), np.zeros(len(p), bool)
                for i in range(len(L)):
                    a, b = L[i], L[(i + 1) % len(L)]
                    e = b - a
                    t = np.clip((p - a) @ e / (e @ e), 0, 1)
                    d = np.minimum(d, np.linalg.norm(p - a - t[:, None] * e, axis=1))
                    c = ((a[1] > p[:, 1]) != (b[1] > p[:, 1]))
                    with np.errstate(divide="ignore", invalid="ignore"):
                        x = a[0] + (p[:, 1] - a[1]) / np.where(b[1] == a[1], 1e-9, b[1] - a[1]) * (b[0] - a[0])
                    inside ^= c & (p[:, 0] < x)
                d = np.where(inside, -d, d)
                # thinner towards the edge
                thick = dik * np.clip(.35 + np.clip(-d, 0, .4) / .4, .35, 1.)
                e = np.stack([d + dik * .5, np.abs(w) - thick * .5], 1)
                return np.linalg.norm(np.maximum(e, 0), axis=1) + np.minimum(e.max(1), 0) - dik * .30
            a = _v(at) * [1, s, 1]
            lo, hi = L.min(0), L.max(0)
            m = max(dik, .3) if R is None else 1.4
            box = (np.array([lo[0], a[1], lo[1]]), np.array([hi[0], a[1], hi[1]])) if plane == "xz" else (np.array([lo[0], min(s * lo[1], s * hi[1]), a[2]]), np.array([hi[0], max(s * lo[1], s * hi[1]), a[2]]))
            self.put(f, col, k, box[0] - m, box[1] + m)
        return self

    def verf(self, f, col):
        """Paint over it: f(points, normals) gives 0 to 1."""
        self.paints.append((f, rgb(col)[:3] if isinstance(col, str) else _v(col)))
        return self

    def scherp(self, f, col):
        """The same with an edge as sharp as a knife: the mesh is cut along it. f gives yes or no."""
        self.paints.append((f, rgb(col)[:3] if isinstance(col, str) else _v(col), True))
        return self

    def rand(self, van, weg, zin, rust=0., ver=2.):
        """Where a tooth stands: from `van` along `weg` to the last flesh there is (a lip), `rust` back from it, and then along `zin` to its edge."""
        van, weg, zin = _v(van), unit(_v(weg)), unit(_v(zin))
        r = np.arange(0., ver, .01)
        flesh = np.flatnonzero(self.field(van + r[:, None] * weg) < 0)
        if not len(flesh):
            return None
        at = van + max(0., r[flesh[-1]] - rust) * weg
        z = np.arange(0., .6, .005)
        out = np.flatnonzero(self.field(at + z[:, None] * zin) > 0)
        return at + (z[out[0]] - .02 if len(out) else 0.) * zin

    def field(self, P, colour=False):
        d = np.full(len(P), 1e3)
        C = np.zeros((len(P), 3)) if colour else None
        for f, col, k, lo, hi, cut in self.parts:
            m = k * 2.5 + .25
            near = np.all((P > lo - m) & (P < hi + m), axis=1)
            if not near.any():
                continue
            q = f(P[near])
            if cut:
                a = d[near]
                h = np.clip(.5 - .5 * (a + q) / max(k, 1e-6), 0, 1)
                d[near] = a + (-q - a) * h + k * h * (1 - h)
            else:
                a = d[near]
                h = np.clip(.5 + .5 * (a - q) / max(k, 1e-6), 0, 1)          # 1: all of the new one
                d[near] = a * (1 - h) + q * h - k * h * (1 - h)
            if colour:
                C[near] = C[near] * (1 - h[:, None]) + col * h[:, None]
        return (d, C) if colour else d

    def mesh(self):
        """Points, triangles, normals, a colour for every corner."""
        h = self.h
        lo = np.min([p[3] for p in self.parts if not p[5]], 0) - .25
        hi = np.max([p[4] for p in self.parts if not p[5]], 0) + .25
        n = np.ceil((hi - lo) / h).astype(int) + 1
        ax = [lo[i] + h * np.arange(n[i]) for i in range(3)]
        D = np.empty(n)
        for i in range(0, n[0], 24):
            G = np.stack(np.meshgrid(ax[0][i:i + 24], ax[1], ax[2], indexing="ij"), 3).reshape(-1, 3)
            D[i:i + 24] = self.field(G).reshape(-1, n[1], n[2])
        S = D < 0
        # the cells through which the surface goes
        acc, cnt = np.zeros((*(n - 1), 3)), np.zeros(n - 1)
        for a in range(3):
            e = np.eye(3, dtype=int)[a]
            A, B = D[:n[0] - e[0], :n[1] - e[1], :n[2] - e[2]], D[e[0]:, e[1]:, e[2]:]
            hit = (A < 0) != (B < 0)
            I = np.argwhere(hit)
            t = A[hit] / (A[hit] - B[hit])
            p = I.astype(float)
            p[:, a] += t
            o = [b for b in range(3) if b != a]
            for u in (0, 1):
                for v in (0, 1):
                    c = I.copy()
                    c[:, o[0]] -= u
                    c[:, o[1]] -= v
                    ok = np.all((c >= 0) & (c < n - 1), 1)
                    np.add.at(acc, tuple(c[ok].T), p[ok])
                    np.add.at(cnt, tuple(c[ok].T), 1)
        used = cnt > 0
        idx = np.full(n - 1, -1)
        idx[used] = np.arange(used.sum())
        V = lo + h * acc[used] / cnt[used][:, None]
        Q = []
        for a in range(3):
            e = np.eye(3, dtype=int)[a]
            A, B = S[:n[0] - e[0], :n[1] - e[1], :n[2] - e[2]], S[e[0]:, e[1]:, e[2]:]
            I = np.argwhere(A != B)
            o1, o2 = (a + 1) % 3, (a + 2) % 3
            ok = (I[:, o1] > 0) & (I[:, o2] > 0) & np.all(I < n - 1, 1)
            I = I[ok]
            inside = S[tuple(I.T)]

            def cell(u, v):
                c = I.copy()
                c[:, o1] -= u
                c[:, o2] -= v
                return idx[tuple(c.T)]
            q = np.stack([cell(1, 1), cell(0, 1), cell(0, 0), cell(1, 0)], 1)
            q[~inside] = q[~inside][:, ::-1]
            Q.append(q)
        Q = np.concatenate(Q)
        # a few steps onto the surface itself, and the direction of its normal
        eps = h * .35

        def grad(P):
            return unit(np.stack([self.field(P + np.eye(3)[i] * eps) - self.field(P - np.eye(3)[i] * eps) for i in range(3)], 1))
        for _ in range(2):
            N = grad(V)
            V = V - N * np.clip(self.field(V), -h * .5, h * .5)[:, None]
        N = grad(V)
        T = np.concatenate([Q[:, [0, 1, 2]], Q[:, [0, 2, 3]]])
        a = np.linalg.norm(np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]), axis=1)
        T = T[a > 1e-9]
        marks = []                                             # of every sharp paint: which triangles wear it
        for paint in self.paints:
            if len(paint) < 3:
                marks.append(None)
                continue
            f = lambda P, M: np.asarray(paint[0](P, M)) > .5
            on = f(V, N)
            E = np.concatenate([T[:, [0, 1]], T[:, [1, 2]], T[:, [2, 0]]])
            E = E[on[E[:, 0]] != on[E[:, 1]]]
            if len(E):
                E = np.unique(np.sort(E, 1), axis=0)
                lo_, hi_ = np.zeros(len(E)), np.ones(len(E))
                pa, pb, na, nb = V[E[:, 0]], V[E[:, 1]], N[E[:, 0]], N[E[:, 1]]
                for _ in range(9):
                    t = (lo_ + hi_) / 2
                    m = f(pa + (pb - pa) * t[:, None], unit(na + (nb - na) * t[:, None])) == on[E[:, 0]]
                    lo_, hi_ = np.where(m, t, lo_), np.where(m, hi_, t)
                t = np.clip((lo_ + hi_) / 2, .02, .98)[:, None]
                at = len(V) + np.arange(len(E))
                key = {(int(u), int(v)): int(i) for (u, v), i in zip(E, at)}
                V, N = np.concatenate([V, pa + (pb - pa) * t]), np.concatenate([N, unit(na + (nb - na) * t)])
                o = on[T]
                mixed = o.any(1) & ~o.all(1)
                new, lab, src = [], [], []
                for i in np.flatnonzero(mixed):
                    k = int(np.flatnonzero(o[i] != (o[i].sum() == 2))[0])          # the corner that is by itself
                    x, y, z = int(T[i, k]), int(T[i, (k + 1) % 3]), int(T[i, (k + 2) % 3])
                    u, v = key[(min(x, y), max(x, y))], key[(min(x, z), max(x, z))]
                    new += [(x, u, v), (u, y, z), (u, z, v)]
                    lab += [o[i, k], not o[i, k], not o[i, k]]
                    src += [i, i, i]
                rest = ~mixed
                marks = [None if q is None else np.concatenate([q[rest], q[src]]) for q in marks]
                marks.append(np.concatenate([o[rest, 0], np.array(lab, bool)]))
                T = np.concatenate([T[rest], np.array(new).reshape(-1, 3)])
            else:
                marks.append(on[T[:, 0]])
        _, base = self.field(V, True)
        C = base[T]
        for paint, m in zip(self.paints, marks):
            w = np.clip(paint[0](V, N), 0, 1)[T][..., None] if m is None else m[:, None, None].astype(float)
            C = C * (1 - w) + paint[1] * w
        return V, T, N, C

    def into(self, part, slot="gloss"):
        V, T, N, C = self.mesh()
        CC = np.concatenate([C, np.ones((*T.shape, 1))], 2)
        part.add(slot, V, T, N[T], None, CC)
        return part


def ruis(P, s, seed=0):
    """Soft noise, -1 to 1."""
    P = np.asarray(P) * s + seed * 13.7
    return (np.sin(P[:, 0] * 1.7 + 1.3 * np.sin(P[:, 1] * 2.1 + seed)) + np.sin(P[:, 1] * 1.9 + 1.1 * np.sin(P[:, 2] * 1.7 + 2.)) + np.sin(P[:, 2] * 2.3 + 1.2 * np.sin(P[:, 0] * 1.3 + 4.))) / 3.


def trap(x, a, b):
    return np.clip((x - a) / (b - a), 0, 1) ** 2 * (3 - 2 * np.clip((x - a) / (b - a), 0, 1))
