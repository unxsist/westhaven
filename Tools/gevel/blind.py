"""Where is a wall of a building flat and bare? Every side is looked at straight from outside on a grid of 25 cm; what is one flat piece of wall of at least
2.4 x 2.6 m comes out as a rectangle. The game dresses it (IslandFlank) when no neighbour stands against it. Only numpy."""
import math
import numpy as np

S = .25
MUUR = ("baksteen", "steenlicht", "blok", "stuc", "concrete", "stone", "paint", "wood", "leisteen", "steel", "gloss", "teak")
# outward direction of a side: (name, axis across, its sign for "to the right of who looks at it", axis outward, sign)
KANT = ((0, 0, 1, 1, 1), (1, 1, -1, 0, 1), (2, 0, -1, 1, -1), (3, 1, 1, 0, -1))       # front, right (+x), back, left (-x)


def diepte(p, over, os, uit, us):
    """Per cell: how far out the outermost surface lies, and whether it is wall."""
    L = [(m, c[0], c[1], c[4]) for m, l in p.mats.items() for c in l if len(c[1])]
    alle = np.concatenate([P[np.unique(T)] for _, P, T, _ in L])
    u0, u1, z1 = (alle[:, over] * os).min(), (alle[:, over] * os).max(), alle[:, 2].max()
    nu, nz = int(math.ceil((u1 - u0) / S)), int(math.ceil(z1 / S))
    if nu < 4 or nz < 4:
        return None
    D, M = np.full((nu, nz), -1e9), np.zeros((nu, nz), bool)
    K = np.zeros((nu, nz, 3))
    for m, P, T, C in L:
        muur = m in MUUR
        A = P[T]                                                # (t, 3, 3)
        u, z, d = (A[:, :, over] * os - u0) / S, A[:, :, 2] / S, A[:, :, uit] * us
        n = np.cross(A[:, 1] - A[:, 0], A[:, 2] - A[:, 0])
        plat = np.abs(n[:, uit]) > .999 * np.linalg.norm(n, axis=1).clip(1e-12)
        col = C if C.ndim == 2 else C.mean(1)
        lu, hu, lz, hz = u.min(1), u.max(1), z.min(1), z.max(1)
        klein = (hu - lu < 1.) & (hz - lz < 1.)
        # what is smaller than a cell: every corner counts for the cell it lies in, and is never a flat wall
        q = np.nonzero(klein & (hz > 0))[0]
        if len(q):
            i, j = np.clip(u[q].reshape(-1), 0, nu - 1).astype(int), np.clip(z[q].reshape(-1), 0, nz - 1).astype(int)
            np.maximum.at(D, (i, j), d[q].reshape(-1) + .0005)
            raak = D[i, j] <= d[q].reshape(-1) + .0006
            M[i[raak], j[raak]] = False
        for t in np.nonzero(~klein & (hz > 0))[0]:
            a, b, c, e = max(0, int(lu[t])), min(nu, int(hu[t]) + 1), max(0, int(lz[t])), min(nz, int(hz[t]) + 1)
            if a >= b or c >= e:
                continue
            x, y = np.meshgrid(np.arange(a, b) + .5, np.arange(c, e) + .5, indexing="ij")
            (x0, x1, x2), (y0, y1, y2) = u[t], z[t]
            det = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0)
            if abs(det) < 1e-9:                                 # seen from its edge: it only stands out
                vak = (slice(a, b), slice(c, e))
                hoog = d[t].max() > D[vak] + .02
                D[vak] = np.where(hoog, d[t].max(), D[vak])
                M[vak] &= ~hoog
                continue
            w1, w2 = ((x - x0) * (y2 - y0) - (x2 - x0) * (y - y0)) / det, ((x1 - x0) * (y - y0) - (x - x0) * (y1 - y0)) / det
            in_ = (w1 >= -.001) & (w2 >= -.001) & (w1 + w2 <= 1.001)
            dd = d[t][0] + w1 * (d[t][1] - d[t][0]) + w2 * (d[t][2] - d[t][0])
            vak = (slice(a, b), slice(c, e))
            beter = in_ & (dd > D[vak] + .0004)
            D[vak] = np.where(beter, dd, D[vak])
            M[vak] = np.where(beter, muur and plat[t], M[vak])
            K[vak] = np.where(beter[..., None], col[t][:3], K[vak])
    return D, M, K, u0


def grootste(V):
    """The largest rectangle of true cells: (cells, i0, i1, j0, j1)."""
    best, h = (0, 0, 0, 0, 0), np.zeros(V.shape[1] + 1, int)
    for i in range(V.shape[0]):
        h[:-1] = np.where(V[i], h[:-1] + 1, 0)
        st = []
        for j in range(len(h)):
            a = j
            while st and st[-1][1] >= h[j]:
                a, k = st.pop()
                if k * (j - a) > best[0]:
                    best = (k * (j - a), i + 1 - k, i + 1, a, j)
            st.append((a, h[j]))
    return best


def blind(p, vloer=0.):
    """[[side, u0, u1, z0, z1, out, r, g, b], ...]: u to the right of who looks at that side, metres along its axis; out: where the wall lies."""
    uit = []
    for naam, over, os, naar, us in KANT:
        r = diepte(p, over, os, naar, us)
        if r is None:
            continue
        D, M, K, u0 = r
        q = np.where(M, np.round(D / .05), -99999).astype(int)
        for vlak in sorted(set(q[M].tolist())):
            V = np.abs(D - vlak * .05) < .045
            V &= M
            if V.sum() * S * S < 6.2:
                continue
            for _ in range(8):
                n, a, b, c, e = grootste(V)
                if n * S * S < 6.2:
                    break
                V[a:b, c:e] = False
                if (b - a) * S >= 2.2 and (e - c) * S >= 2.4:
                    k = K[a:b, c:e].reshape(-1, 3).mean(0)
                    uit.append([naam, round(float(u0 + a * S), 2), round(float(u0 + b * S), 2), round(float(c * S), 2), round(float(e * S), 2), round(float(vlak * .05), 2), *[round(float(v), 3) for v in k]])
                else:
                    break
    return uit


if __name__ == "__main__":
    V = np.zeros((10, 8), bool)
    V[2:9, 1:6] = True
    V[4, 3] = False
    print(grootste(V))                                         # 4 x 5 = 20: 5..8, 1..5
