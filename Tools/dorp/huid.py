"""Rock and bone out of distance functions: a surface through a field (naive surface nets, numpy only) and the walls that fit it.
Runs on a Linux PC with tmp/venv; writes Art/Dorp/ruw/<name>.npz, which the models read."""
import json
from pathlib import Path
import numpy as np

HIER = Path(__file__).resolve().parents[2]
RUW = HIER / "Art/Dorp/ruw"


def smin(a, b, k):
    h = np.clip(.5 + .5 * (b - a) / k, 0, 1)
    return b * (1 - h) + a * h - k * h * (1 - h)


def smax(a, b, k):
    return -smin(-a, -b, k)


def ei(P, c, r):
    """Distance to an ellipsoid, near enough."""
    q = (P - np.asarray(c)) / np.asarray(r)
    k0 = np.linalg.norm(q, axis=-1)
    k1 = np.linalg.norm(q / np.asarray(r), axis=-1)
    return k0 * (k0 - 1.) / np.maximum(k1, 1e-9)


def doos(P, c, h, r=0.):
    q = np.abs(P - np.asarray(c)) - (np.asarray(h) - r)
    return np.linalg.norm(np.maximum(q, 0), axis=-1) + np.minimum(q.max(-1), 0) - r


def buis(P, a, b, r):
    a, b = np.asarray(a, float), np.asarray(b, float)
    u = b - a
    t = np.clip(((P - a) @ u) / (u @ u), 0, 1)
    return np.linalg.norm(P - a - t[..., None] * u, axis=-1) - r


def ruis3(P, schaal, seed, n=9):
    r = np.random.default_rng(seed)
    v = 0.
    for k in range(n):
        d = r.normal(size=3)
        d /= np.linalg.norm(d)
        f = 6.2832 / (schaal * r.uniform(.6, 1.7))
        v = v + np.sin(P @ d * f + r.uniform(0, 6.28) + 1.6 * np.sin(P @ np.roll(d, 1) * f * .57 + r.uniform(0, 6.28)))
    return v / np.sqrt(n * .5)


def net(F, lo, hi, stap):
    """Points, triangles (outwards) and normals of F = 0 between lo and hi."""
    ax = [np.arange(a, b + stap, stap) for a, b in zip(lo, hi)]
    nx, ny, nz = map(len, ax)
    V = np.empty((nx, ny, nz), np.float32)
    X, Y = np.meshgrid(ax[0], ax[1], indexing="ij")
    for k, z in enumerate(ax[2]):
        V[:, :, k] = F(np.stack([X, Y, np.full_like(X, z)], -1))
    cel = np.zeros((nx - 1, ny - 1, nz - 1), int)
    for d in np.ndindex(2, 2, 2):
        cel += (V[d[0]:nx - 1 + d[0], d[1]:ny - 1 + d[1], d[2]:nz - 1 + d[2]] < 0)
    I = np.argwhere((cel > 0) & (cel < 8))
    nr = np.full(cel.shape, -1)
    nr[tuple(I.T)] = np.arange(len(I))
    som, tel = np.zeros((len(I), 3)), np.zeros(len(I))
    hoek = [np.array(d) for d in np.ndindex(2, 2, 2)]
    for a in hoek:
        for as_ in range(3):
            if a[as_]:
                continue
            b = a.copy()
            b[as_] = 1
            va, vb = V[tuple((I + a).T)], V[tuple((I + b).T)]
            m = (va < 0) != (vb < 0)
            t = np.where(m, va / np.where(np.abs(va - vb) < 1e-12, 1, va - vb), 0)
            q = a + t[:, None] * (b - a)
            som[m] += q[m]
            tel[m] += 1
    P = np.asarray(lo) + (I + som / tel[:, None]) * stap
    T = []
    for as_ in range(3):
        u, w = (as_ + 1) % 3, (as_ + 2) % 3
        sh = [nx, ny, nz]
        s0 = [slice(1, n - 1) for n in sh]
        s0[as_] = slice(0, sh[as_] - 1)
        s1 = list(s0)
        s1[as_] = slice(1, sh[as_])
        a, b = V[tuple(s0)], V[tuple(s1)]
        J = np.argwhere((a < 0) != (b < 0))
        neer = a[tuple(J.T)] < 0                            # inside first: the face looks along +as_
        off = np.ones(3, int)
        off[as_] = 0
        J = J + off
        def c(du, dw):
            k = J.copy()
            k[:, u] -= du
            k[:, w] -= dw
            return nr[tuple(k.T)]
        q = np.column_stack([c(1, 1), c(0, 1), c(0, 0), c(1, 0)])
        q[~neer] = q[~neer][:, ::-1]
        T += [q[:, [0, 1, 2]], q[:, [0, 2, 3]]]
    T = np.concatenate(T)
    T = T[(T >= 0).all(1)]
    e = stap * .5
    N = np.stack([F(P + np.eye(3)[k] * e) - F(P - np.eye(3)[k] * e) for k in range(3)], -1)
    N /= np.linalg.norm(N, axis=1)[:, None] + 1e-12
    return P, T, N


def blokken(F, lo, hi, stap, hoog, laag, extra=.1):
    """Boxes [x0, x1, y0, y1, top, low] that fill F < 0: columns of `stap`, heights in steps of `hoog`, equal neighbours taken together."""
    xs, ys, zs = np.arange(lo[0], hi[0], stap) + stap / 2, np.arange(lo[1], hi[1], stap) + stap / 2, np.arange(lo[2], hi[2], hoog) + hoog / 2
    X, Y = np.meshgrid(xs, ys, indexing="ij")
    V = np.stack([F(np.stack([X, Y, np.full_like(X, z)], -1)) < extra for z in zs], -1)
    kol = {}
    for i, j in np.ndindex(len(xs), len(ys)):
        v, k = V[i, j], 0
        while k < len(zs):
            if v[k]:
                e = k
                while e < len(zs) and v[e]:
                    e += 1
                kol.setdefault((k, e), set()).add((i, j))
                k = e
            else:
                k += 1
    uit = []
    # first what stands together with almost the same top and foot becomes one layer
    for (k, e), cellen in sorted(kol.items(), key=lambda t: -len(t[1])):
        over = set(cellen)
        while over:
            i, j = min(over)
            b = 1
            while (i, j + b) in over:
                b += 1
            a = 1
            while all((i + a, j + q) in over for q in range(b)):
                a += 1
            for p in range(a):
                for q in range(b):
                    over.discard((i + p, j + q))
            uit.append([round(float(xs[i] - stap / 2), 2), round(float(xs[i + a - 1] + stap / 2), 2), round(float(ys[j] - stap / 2), 2), round(float(ys[j + b - 1] + stap / 2), 2), round(float(zs[e - 1] + hoog / 2), 2), round(float(laag if k == 0 else zs[k] - hoog / 2), 2)])
    return uit
