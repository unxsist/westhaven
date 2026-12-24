"""Which side of a face does he see? In the game a face is there from one side only: a roof laid the wrong way up is a hole, and in the renders
nobody notices, because Blender shows both sides. kant(part) looks from every patch of a model to both sides, the way he could stand there:
a patch he only sees from behind is turned round, an open sheet he sees from both sides (a roof with a room under it, a hull with a deck in it)
gets a second one that looks the other way. Runs in Blender, at every export and photograph (basis.export)."""
import math
import numpy as np
TWEE = ("glass", "leaf", "flora", "doek")      # materials that show both sides by themselves (GevelArt.py), and panes
PLAAT = ("kamer", "kantoor", "ruit", "affiche")            # painted depth or a picture: it has one right side, the maker knows which; never touched
RUIM = 3                                                       # so many of the 26 ways out must lead into the open before a place counts: a closed attic with a crack is not one
RAND = ((.95, .025, .025), (.025, .95, .025), (.025, .025, .95), (.485, .485, .03), (.03, .485, .485), (.485, .03, .485))   # just inside the corners and the edges
GA = math.pi * (3 - math.sqrt(5))


def bol(n):
    k = np.arange(n) + .5
    z = 1 - 2 * k / n
    r = np.sqrt(1 - z * z)
    return np.column_stack([r * np.cos(GA * k), r * np.sin(GA * k), z])


def lappen(P, T):
    """Patches: triangles that hang together along an edge and look to the same side. Also: which triangles have a twin that looks back, and which patches are open."""
    K = np.round(np.asarray(P, float), 4)
    _, inv = np.unique(K, axis=0, return_inverse=True)
    W = inv.reshape(-1)[T]
    n = len(W)
    good = (W[:, 0] != W[:, 1]) & (W[:, 1] != W[:, 2]) & (W[:, 0] != W[:, 2])
    big = int(W.max()) + 1 if n else 1
    a, b = W[:, [0, 1, 2]].ravel(), W[:, [1, 2, 0]].ravel()
    own = np.repeat(np.arange(n), 3)
    ok = np.repeat(good, 3)
    a, b, own = a[ok], b[ok], own[ok]
    here, there = a * big + b, b * big + a
    order = np.argsort(here, kind="stable")
    at = np.searchsorted(here[order], there)
    at = np.minimum(at, len(order) - 1)
    hit = here[order][at] == there if len(order) else np.zeros(0, bool)
    x, y = own[hit], own[order][at][hit]
    label = np.arange(n)
    while True:                                                            # the smallest number wins, by leaps
        new = label.copy()
        np.minimum.at(new, x, label[y])
        np.minimum.at(new, y, label[x])
        new = new[new]
        if (new == label).all():
            break
        label = new
    open_ = np.zeros(n, bool)
    np.logical_or.at(open_, label[own[~hit]], True)
    # a twin: the same three corners, going round the other way
    rol = np.argmin(W, 1)
    R = np.column_stack([W[np.arange(n), rol], W[np.arange(n), (rol + 1) % 3], W[np.arange(n), (rol + 2) % 3]]).astype(np.int64)
    code = R[:, 0] * big * big + R[:, 1] * big + R[:, 2]
    back = R[:, 0] * big * big + R[:, 2] * big + R[:, 1]
    return label, open_, np.isin(back, code), good


def kant(part, name="", ver=1.5, stil=False):
    """Turns and doubles, in place. Says what it did."""
    from mathutils.bvhtree import BVHTree
    from mathutils import Vector
    part.pack()
    bits = [(m, i) for m, l in part.mats.items() for i in range(len(l))]
    if not bits:
        return part
    Ps, Ts, off = [], [], 0
    for m, i in bits:
        P, T = part.mats[m][i][:2]
        Ps.append(P)
        Ts.append(T + off)
        off += len(P)
    allP, allT = np.concatenate(Ps).astype(float), np.concatenate(Ts)
    used = allP[np.unique(allT)]
    foot = used[:, 2].min()
    tree = BVHTree.FromPolygons(allP.tolist(), allT.tolist(), all_triangles=True)
    near, wide = bol(28), bol(26)
    wide = [Vector(w) for w in wide[wide[:, 2] > -.02]]
    sky = {}

    def frei(q):
        """Can one get from here out into the open?"""
        key = (round(q.x * 1.25), round(q.y * 1.25), round(q.z * 1.25))
        if key not in sky:
            open_ = 0
            for w in wide:
                open_ += tree.ray_cast(q, w)[0] is None
                if open_ >= RUIM:
                    break
            sky[key] = open_ >= RUIM
        return sky[key]

    def ziet(points, n):
        """How much of what lies on this side of a patch is a place from where he could look at it."""
        seen = all_ = 0
        for p, d in zip(points, n):
            o = Vector(p + d * .004)
            for r in near:
                c = float(r @ d)
                if c < .12:
                    continue
                all_ += 1
                v = Vector(r)
                far = tree.ray_cast(o, v)[3]
                far = 1e9 if far is None else far
                if r[2] < -.02:
                    far = min(far, (foot - o.z) / r[2])
                if far > ver and frei(o + v * min(1.2, far * .8)):
                    seen += 1
        return seen / max(1, all_)
    keer = dubbel = 0
    ak = ad = 0.
    waar = []
    for m, i in bits:
        if m in TWEE or m.startswith(PLAAT):
            continue
        P, T, N, U, C = part.mats[m][i]
        label, open_, twin, good = lappen(P, T)
        n = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]).astype(float)
        area = np.linalg.norm(n, axis=1) / 2
        n = n / np.maximum(area[:, None] * 2, 1e-12)
        mid = P[T].mean(1).astype(float)
        order = np.argsort(label, kind="stable")
        cut = np.flatnonzero(np.diff(label[order])) + 1
        flip, twee = np.zeros(len(T), bool), np.zeros(len(T), bool)
        for w in np.split(order, cut):
            w = w[good[w] & (area[w] > 1e-7)]
            if not len(w) or twin[w].mean() > .5:
                continue
            A = area[w].sum()
            if A < .0015 or not open_[label[w[0]]]:
                continue                                                   # closed shells are watched by shell_check
            if (n[w, 2] > .97).all() and mid[w, 2].max() < foot + .30:
                continue                                                   # lies on the ground
            pick = w[np.searchsorted(np.cumsum(area[w]) / A, (np.arange(7) + .5) / 7).clip(0, len(w) - 1)]
            pick = np.unique(pick)
            voor, achter = ziet(mid[pick], n[pick]), ziet(mid[pick], -n[pick])
            if achter > .06 and voor < .45 * achter:
                flip[w] = True
                keer += 1
                ak += A
                waar.append((A, m, "gekeerd", mid[w].mean(0).round(2)))
                voor, achter = achter, voor
                achter = max(achter, .06)                                      # what was turned keeps its old side as well: a wrong turn can then never make a hole
            if not flip[w[0]] and achter <= .05 and A > .5:                 # a big sheet of a few triangles: only its rim may stick out (the eaves), and there the middle says nothing
                groot = w[np.argsort(-area[w])[:6]]
                groot = groot[area[groot] > .25]
                rand = [(P[T[t]].T @ np.array(b), n[t]) for t in groot for b in RAND]
                achter = max((ziet([q], [-v]) for q, v in rand), default=0.)
                achter = achter if achter > .12 else 0.
            if achter > .05 and A > .02:
                twee[w] = True
                dubbel += 1
                ad += A
                waar.append((A, m, "dubbel", mid[w].mean(0).round(2)))
        if flip.any():
            T, N, C = T.copy(), np.array(N), np.array(C)
            T[flip] = T[flip][:, ::-1]
            N[flip] = -N[flip][:, ::-1]
            if U is not None:
                U = np.array(U)
                U[flip] = U[flip][:, ::-1]
            if C.ndim == 3:
                C[flip] = C[flip][:, ::-1]
            part.mats[m][i] = [P, T, N, U, C]
        if twee.any():
            part.mats[m].append([P, T[twee][:, ::-1], -N[twee][:, ::-1], None if U is None else U[twee][:, ::-1], C[twee][:, ::-1] if C.ndim == 3 else C[twee]])
    if keer or dubbel:
        waar.sort(key=lambda x: -x[0])
        print("KANT %-18s turned %d (%.1f m2), doubled %d (%.1f m2): %s" % (name, keer, ak, dubbel, ad, "; ".join("%s %s %.2f m2 at %s" % (m, w, A, tuple(float(v) for v in c)) for A, m, w, c in waar[:8])), flush=True)
    return part.pack()
