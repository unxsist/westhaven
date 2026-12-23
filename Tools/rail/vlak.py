"""Two skins of a different colour in one plane flicker in the game: the card cannot choose. Here the smaller of the two is lifted
a few millimetres out of the plane, along the way it looks. A box with a stripe on it that lies flush simply gets a stripe that stands
2.5 mm proud. Called by build.py for every model, after it is made."""
import numpy as np

W = np.array([(a, b, 1 - a - b) for a in (.08, .3, .52, .74) for b in (.08, .3, .52, .74) if a + b < .97] + [(1 / 3, 1 / 3, 1 / 3)])


def clashes(Q, K, eps, G=None):
    """Pairs of triangles (i, j) that look the same way in one plane (within eps), overlap, and differ in K."""
    n = np.cross(Q[:, 1] - Q[:, 0], Q[:, 2] - Q[:, 0]); a = np.linalg.norm(n, axis=1); n = n / np.maximum(a, 1e-12)[:, None]
    d = (n * Q[:, 0]).sum(1)
    lo, hi = Q.min(1), Q.max(1)
    groups = {}
    for i, k in enumerate(map(tuple, np.round(n * 200).astype(int))):
        if a[i] > 1e-5:
            groups.setdefault(k, []).append(i)
    out = []
    for g in groups.values():
        g = np.array(g)
        if len(g) < 2 or (K[g] == K[g[0]]).all():
            continue
        g = g[np.argsort(d[g])]; dd = d[g]
        end = np.searchsorted(dd, dd + eps, side="right")
        for x, i in enumerate(g):
            J = g[x + 1:end[x]]
            if not len(J):
                continue
            J = J[(K[J] != K[i]) & (lo[J] <= hi[i] + 1e-3).all(1) & (hi[J] >= lo[i] - 1e-3).all(1)]
            for j in J:
                for s, t in ((i, j), (j, i)):
                    P = W @ Q[s]; A, B, C = Q[t]; N = n[t]
                    if np.logical_and.reduce([(np.cross(v - u, P - u) @ N) > 2e-5 for u, v in ((A, B), (B, C), (C, A))]).any():
                        out.append((i, j)); break
    return out, n, a


def lift(part, name="", step=.0025, eps=.0012, rounds=5):
    """Works on the part itself. Returns how many faces had to move, and how many clashes are left."""
    refs, Q, K, kinds = [], [], [], {}
    for mat, l in part.mats.items():
        for ci, c in enumerate(l):
            c[0] = np.array(c[0], float)
            for i in range(len(c[1])):
                refs.append((mat, ci, i)); K.append(kinds.setdefault((mat,) + tuple(np.round(np.asarray(c[4][i]).reshape(-1)[:3], 2)), len(kinds)))
            Q.append(c[0][c[1]])
    if not Q:
        return 0, 0
    Q = np.concatenate(Q); K = np.array(K); chunk = {}; of = np.array([chunk.setdefault((m, c, k), len(chunk)) for (m, c, _), k in zip(refs, K)])      # one piece in one colour
    moved = 0; left = 0
    for r in range(rounds):
        pairs, n, a = clashes(Q, K, eps)
        left = len(pairs)
        if not left:
            break
        d = (n * Q[:, 0]).sum(1); done = set()
        # what lies in this plane of one piece belongs together: it moves as a whole
        def patch(i):
            m = (of == of[i]) & (np.abs(d - d[i]) < 4e-4) & ((n @ n[i]) > .99996)
            return np.nonzero(m)[0]
        weigh = {}
        for i, j in pairs:
            for t in (i, j):
                k = (of[t], tuple(np.round(n[t] * 200).astype(int)), int(round(d[t] * 1250)))
                if k not in weigh:
                    p = patch(t); weigh[k] = (a[p].sum(), p, k)
            ki, kj = [(of[t], tuple(np.round(n[t] * 200).astype(int)), int(round(d[t] * 1250))) for t in (i, j)]
            low = min(weigh[ki], weigh[kj], key=lambda w: (w[0], w[2]))
            if low[2] in done:
                continue
            done.add(low[2]); p = low[1]; moved += len(p)
            mat, ci, _ = refs[p[0]]; c = part.mats[mat][ci]; v = np.unique(c[1][[refs[q][2] for q in p]])
            # a corner that other faces share by place, not by number, goes along: no gap at the edge
            here = {tuple(x) for x in np.round(c[0][v] * 1e5).astype(np.int64)}
            own = np.unique(c[1][[refs[q][2] for q in np.nonzero(of == of[p[0]])[0]]]); at = np.round(c[0][own] * 1e5).astype(np.int64)
            v = [q for q, x in zip(own, map(tuple, at)) if x in here]
            c[0][v] += n[p[0]] * step * (1 + .3 * r)
        Q = np.concatenate([c[0][c[1]] for l in part.mats.values() for c in l])
    return moved, left
