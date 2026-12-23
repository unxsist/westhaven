"""What the animals he rides on and meets are made with: the trunk, the head and the scales of Tools/dino/kit.py, and what those do not have: legs on hooves and
paws, ears, fur (shells and loose locks, as on his dog) and cloths with fringes. Units and axes as in kit.py: it looks at -Y, its left is +X, `S` metres to a unit.
Everything is written to Art/Dieren/dier_<name>.*; the joints go to Source/Eiland/IslandDierenRig.inl (table.py)."""
import json
import math
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.join(os.path.dirname(HERE), "dino")]
from kit import *  # noqa: F401,F403,E402
from kit import asset, geo, paint, studio, NOISE, ramp, smax, smin, Mat, lin, ball, mixc, Head, Mouth, Trunk, Beast, F, SIDES, v, horn, socket, pillar, CELLS  # noqa: E402

class Dier(Beast):
    """A beast whose skin is sculpted before its eyes are made: the fur grows on the first piece."""

    def bone(self, name, parent, at):
        if name not in self.C.names:
            super().bone(name, parent, at)

    def sight(self, x, s, z):
        for e, q in SIDES:
            self.bone(f"eye_{e}", "head", self.head.world(q * x, s, z))
            self.bone(f"lid_{e}", "head", self.head.world(q * x, s, z))


ROOT = os.path.dirname(os.path.dirname(HERE))
unit = geo.unit


def place(B, P):
    """The place along the trunk (0 at the tail, 1 at the neck) and the height above its line, as a part of its own half."""
    T = B.trunk
    t, h, _ = T.flat(P)
    ix = np.arange(T.n)
    k = h / np.where(h > 0, np.interp(t, ix, T.up), np.interp(t, ix, T.dn)).astype(F)
    return t / T.n, np.clip(k, -1.6, 1.6)


# ================================================================ legs
def leg(B, fld, m, limb, r, kind="hoof", flesh=(), k=.05):
    """A leg on its toes: hip, knee, hock, fetlock, sole (x, y, z of the left one). r: a radius for each."""
    for e, q in SIDES:
        L = [np.array(p, float) * (q, 1, 1) for p in limb]
        for i in range(len(L) - 2):
            fld.cap(L[i], L[i + 1], r[i], r[i + 1], m, k=k * (.9 if i == 0 else .5))
        for c, s, turn in flesh:
            fld.ell(np.array(c) * (q, 1, 1), s, m, R=geo.rx(turn), k=k * 1.2)
        f = L[-1]
        if kind == "hoof":
            fld.cap(L[-2], f + (0, 0, r[-1] * 1.3), r[-2], r[-1] * .95, m, k=k * .4)
        else:                                             # a paw: a soft cushion and four toes
            w = r[-1]
            fld.add(lambda P, f=f, w=w: np.maximum(geo.ellipsoid(P, f + (0, -w * .25, w * .55), (w * 1.05, w * 1.45, w * .80)), .002 - P[:, 2]), f - w * 1.9, f + w * 1.9, m, k=k * .35)
            fld.cap(L[-2], f + (0, 0, w * .7), r[-2], w * .85, m, k=k * .35)
            for i in range(4):
                dx = (i - 1.5) * w * .50
                fld.add(lambda P, c=f + (dx, -w * (1.28 if i in (1, 2) else 1.06), w * .40): np.maximum(geo.ellipsoid(P, c, (w * .33, w * .55, w * .46)), .002 - P[:, 2]), f - w * 2.4, f + w * 2.4, m, k=k * .10)


def column(fld, m, limb, r, foot, bulge=None, k=.05):
    """A leg like a pillar without nails (kit.pillar has them)."""
    for e, q in SIDES:
        L = [np.array(p, float) * (q, 1, 1) for p in limb]
        for i in range(len(L) - 2):
            fld.cap(L[i], L[i + 1], r[i], r[i + 1], m, k=k)
        if bulge:
            c, s, turn = bulge
            fld.ell(np.array(c) * (q, 1, 1), s, m, R=geo.rx(turn), k=k * 1.2)
        f = L[-1]
        fld.cap(L[-2], f + (0, 0, foot * .30), r[-2], foot * .92, m, k=k * .6)
        fld.add(lambda P, f=f: np.maximum(geo.ellipsoid(P, f + (0, -foot * .18, foot * .10), (foot * 1.10, foot * 1.28, foot * 1.00)), .004 - P[:, 2]), f - foot * 1.5, f + foot * 1.6, m, k=k * .5)


def hooves(B, A, limb, r, bone, rgb=(.27, .235, .20), top=(.45, .40, .33), split=True, voxel=.006, tris=360):
    """The hoof itself, dark and shiny. split: two toes, as deer and llamas have."""
    def horny(P, N, o):
        o["rgb"][:] = lin(rgb)
        o["rgb"] *= (1 + .22 * NOISE.fbm(P * F((20, 20, 140)), 2))[:, None]
        mixc(o, top, ramp(P[:, 2], r * 1.0, r * 1.7))
        o["rough"][:] = .36
    m = Mat((1, 1, 1), .4, detail=horny, grain=0., wash=.6)
    for e, q in SIDES:
        f = np.array(limb[-1], float) * (q, 1, 1)
        h = geo.Field()
        for dx in ((-r * .52, r * .52) if split else (0,)):
            w = r * (.62 if split else 1.12)

            def one(P, c=np.float32(f + (dx, 0, 0)), w=w):
                a = P - c
                k = np.interp(a[:, 2], [0, r * 1.7], [1., .66]).astype(F)
                d = np.hypot(a[:, 0] / (w * k), (a[:, 1] + r * .20 - a[:, 2] * .32) / (r * 1.32 * k)) - 1
                return np.maximum(np.maximum(d * w * .8, a[:, 2] - F(r * 1.7)), F(.001) - a[:, 2]).astype(F)
            h.add(one, f - r * 2, f + (r * 2, r * 2, r * 2.2), m, k=.002)
        B.hard(A, h, f"{bone}_{e}", voxel, tris)


def claws(B, A, limb, r, bone, rgb=(.16, .13, .11), tip=(.05, .04, .04), long=.55, voxel=.004, tris=300):
    for e, q in SIDES:
        f = np.array(limb[-1], float) * (q, 1, 1)
        h = geo.Field()
        for i in range(4):
            c = f + ((i - 1.5) * r * .50, -r * (1.62 if i in (1, 2) else 1.40), r * .42)
            d = v(0, -.85, -.35)
            h.tube([c, c + d * r * long * .6, c + d * r * long + (0, 0, -r * .10)], [r * .15, r * .11, r * .04], horn(rgb, tip, d, c, r * long))
        B.hard(A, h, f"{bone}_{e}", voxel, tris)


# ================================================================ ears, seams
def ear(B, fld, m, foot, tip, wide, thick, out=(.42, -1., .18), bone=True, hollow=.62, k=.014, round_=1.7, point=.5):
    """A pricked ear: a leaf from foot to tip, hollow at the side `out`. Its bone sits at the foot and takes it along."""
    for e, q in SIDES:
        a, b, o = np.array(foot, float) * (q, 1, 1), np.array(tip, float) * (q, 1, 1), np.array(out, float) * (q, 1, 1)
        ax, LL = unit(b - a), float(np.linalg.norm(b - a))
        fw = unit(o - ax * (o @ ax))
        sd = np.cross(ax, fw)

        def leaf(P, a=a, ax=ax, LL=LL, fw=fw, sd=sd):
            p = P - np.float32(a)
            t = p @ np.float32(ax)
            u = np.clip(t / LL, 0, 1)
            x, y = p @ np.float32(sd), p @ np.float32(fw)
            w = wide * np.clip(1 - u ** round_, 0, 1) ** point * (.72 + .28 * np.minimum(u * 4, 1)) + .004
            d = np.hypot(x / w, y / thick + hollow * (x / w) ** 2 - .15) - 1
            return np.maximum(d * thick * .85, np.maximum(t - LL, -t - thick * 1.6)).astype(F)
        r = wide + thick
        fld.add(leaf, np.minimum(a, b) - r, np.maximum(a, b) + r, m, k=k, tag="ear")
        if bone:
            B.bone(f"ear_{e}", "head", a)
            B.special.append((lambda P, a=a, ax=ax, LL=LL, q=q: ramp((P - np.float32(a)) @ np.float32(ax), LL * .02, LL * .22) * (np.linalg.norm(P - np.float32(a) - np.float32(ax) * np.clip((P - np.float32(a)) @ np.float32(ax), 0, LL)[:, None], axis=1) < wide * 1.35), f"ear_{e}"))


def ears(B, P):
    """0 to 1: this belongs to an ear (from a little above its foot on), however far it sticks out of the head."""
    P = np.asarray(P, F)
    return np.max([f(P) for f, n in B.special if n.startswith("ear_")] or [np.zeros(len(P))], 0).astype(F)


def snout(fld, B, m, x, s, z, r, nostril, spread, black=None):
    """A nose of its own colour at the tip of the head, with two nostrils. x: how wide, r: (wide, long, high)."""
    H = B.head
    fld.ell(H.world(0, s, z), r, black or m, k=r[1] * .35, bias=.004, tag="nose")
    for q in (1, -1):
        fld.ell(H.world(q * spread, s + r[1] * .80, z + r[2] * .10), nostril, black or m, k=nostril[0] * .6, cut=True)


# ================================================================ fur
def shells(A, groom, tris, layers, S, pieces=1, lay=.5, droop=.16):
    """The skin again and again, each time a little further out along the hair (Tools/pet/dog.py). TEXCOORD3: how far out, and how long the hair is there."""
    n = sum(len(A.pieces[i]["tri"]) for i in range(pieces))
    m = dict(V=A.mesh["V"], N=A.mesh["N"], W=A.mesh["W"], flag=A.mesh["flag"], tri=A.mesh["tri"][:n], UV=A.mesh["UV"][:n])
    used = np.unique(m["tri"])
    back = np.full(len(m["V"]), -1)
    back[used] = np.arange(len(used))
    m = dict(V=m["V"][used], N=m["N"][used], W=m["W"][used], flag=m["flag"][used], tri=back[m["tri"]], UV=m["UV"])
    if tris < len(m["tri"]):
        m = asset.lod(m, tris)
    V, N, tri = m["V"], m["N"], m["tri"]
    G, L = groom(V, N)
    keep = L[tri].max(1) > .0012 / S
    tri, UV = tri[keep], m["UV"][keep]
    out = dict(V=[], N=[], W=[], flag=[], tri=[], UV=[], long=[])
    for k in range(1, layers + 1):
        h = k / layers
        Q = V + N * (L * h * (1 - .45 * h) * (1.05 - .35 * lay))[:, None] + G * (L * lay * (.35 * h + .65 * h * h))[:, None] + np.array([0, 0, -1.]) * (L * droop * h * h)[:, None]
        nn = N + G * .55 * h
        nn /= np.linalg.norm(nn, axis=1, keepdims=True)
        for a, b in (("tri", tri + len(V) * (k - 1)), ("V", Q), ("N", nn), ("W", m["W"]), ("UV", UV), ("flag", np.full(len(V), h)), ("long", np.minimum(L * S / .03, 1.0))):
            out[a].append(b)
    o = {k: np.concatenate(x) for k, x in out.items()}
    T = np.zeros((len(o["tri"]), 3, 4))
    T[..., 0] = T[..., 3] = 1
    o["T"] = T
    return o


def locks(A, groom, count, S, pieces=1, least=.0085, wide=(.0035, .0105), long_=(1.4, 2.2), keep=None, seed=41, seg=4, curl=False):
    """Loose locks over the coat, lying the way the hair lies (Tools/pet/dog.py). least, wide: metres."""
    import strands
    n = sum(len(A.pieces[i]["tri"]) for i in range(pieces))
    V, N, W, tri, UV = A.mesh["V"], A.mesh["N"], A.mesh["W"], A.mesh["tri"][:n], A.mesh["UV"][:n]
    r = np.random.RandomState(seed)
    C3 = V[tri].mean(1)
    fn = np.cross(V[tri[:, 1]] - V[tri[:, 0]], V[tri[:, 2]] - V[tri[:, 0]])
    area = np.linalg.norm(fn, axis=1) / 2
    G, L = groom(C3, fn / np.maximum(area[:, None] * 2, 1e-12))
    want = area * np.clip((L * S - least) / .012, 0, 1) * (1 + 1.5 * np.clip((L * S - .034) / .03, 0, 1))
    if keep is not None:
        want *= keep(C3)
    if want.sum() < 1e-6:
        return None
    pick = r.choice(len(tri), count, p=want / want.sum())
    used = np.unique(tri)
    KV, KN = V[used].astype(np.float32), N[used].astype(np.float32)
    b = r.dirichlet((1, 1, 1), count)
    P0 = np.einsum("ij,ijk->ik", b, V[tri[pick]])
    big = np.clip(.5 + .9 * NOISE.fbm(P0.astype(np.float32) * np.float32(26 * S), 2), 0, 1)
    c = P0.copy()
    pts, nor = [], []
    for k in range(seg + 1):
        s = k / seg
        i = np.concatenate([((q[:, None].astype(np.float32) - KV[None]) ** 2).sum(-1).argmin(1) for q in np.array_split(c, max(1, count // 200))])
        nn = KN[i].astype(float)
        g, l = groom(KV[i], nn)
        l = np.maximum(l, L[pick] * .6)
        if k == 0:
            long = L[pick] * r.uniform(*long_, count) * (.75 + .60 * big)
            sway = np.cross(nn, g) * r.normal(0, .22, count)[:, None]
        h = l * (.30 + .75 * s * (1 - .30 * s)) * (.85 + .45 * big)
        base = c - nn * np.einsum("ij,ij->i", c - KV[i], nn)[:, None]
        pts.append(base + nn * h[:, None] + np.array([0, 0, -1.0]) * (l * .30 * s * s)[:, None] - g * (.0 if k else .004))
        nor.append(nn + g * .45 * s)
        g2 = g + sway
        c = base + g2 / np.linalg.norm(g2, axis=1, keepdims=True) * (long / seg)[:, None]
    pts, nor = np.stack(pts, 1), np.stack(nor, 1)
    X = strands.Cards(None, seed=5)
    t = np.linspace(0, 1, seg + 1)
    puv = np.einsum("ij,ijk->ik", b, UV[pick])
    w0 = np.einsum("ij,ijk->ik", b, W[tri[pick]])
    kinds = strands.WAVE + strands.WAVE + strands.LOOSE if curl else strands.STRAIGHT + strands.STRAIGHT + strands.WAVE + strands.LOOSE
    for i in range(count):
        half = np.interp(t, [0, .25, .7, 1], [.7, 1, .9, .55]) * np.clip(long[i] * S * .17, *wide) / S * r.uniform(.8, 1.25)
        X.ribbon(lambda q: q, pts[i], nor[i], half, r.choice(kinds), lambda q, i=i: np.repeat(w0[i][None], len(q), 0), u0=.03, arch=.30)
    k = X.done()
    each = 3 * (seg + 1)
    k["flag"] = np.repeat(puv[:, 0], each)
    pic = A.img["rgb"]
    k["col"] = np.repeat(pic[np.clip(((1 - puv[:, 1]) * pic.shape[0]).astype(int), 0, pic.shape[0] - 1), np.clip((puv[:, 0] * pic.shape[1]).astype(int), 0, pic.shape[1] - 1)], each, 0)
    k["rnd"] = np.repeat(.02 + .96 * (1 - puv[:, 1]) + np.floor(r.uniform(0, 16, count)), each)
    return k


def tufts(A, B, jobs):
    """Loose hair from points along lines, as the manes of the horses (Tools/farm/beast.py). jobs: (roots, normals, ways, length, half, bone or fn, number, dye, more)."""
    sys.path.insert(0, os.path.join(os.path.dirname(HERE), "farm"))
    import beast
    for roots, normals, ways, length, half, bone, n, dye, kw in jobs:
        beast.tuft(A, B.C, roots, normals, ways, length, half, bone, n, dye, **kw)


def together(a, b):
    """Two sets of loose hair as one."""
    if a is None or b is None:
        return b if a is None else a
    n = len(a["V"])
    o = {k: np.concatenate([a[k], b[k]]) for k in a if k != "tri" and k in b}
    o["tri"] = np.concatenate([a["tri"], b["tri"] + n])
    return o


_prim = asset.prim


def put(path, m, fur, lock):
    """Skin, fur and locks in one file; the names of the slots are those of the dogs: glass is fur."""
    def both(x, glass=False):
        o = _prim(x, False)
        if "long" in x:
            o["TEXCOORD_3"][:, 1] = _prim(dict(x, flag=x["long"]), False)["TEXCOORD_3"][:, 0]
        return o
    asset.prim = both
    try:
        asset.write_glb(path, m, fur, lock)
    finally:
        asset.prim = _prim


def write(B, A, out, groom=None, shell=((5200, 14), (2600, 8), (1000, 4)), lock=0, lock_kw=None, shell_kw=None, lods=(.42, .15, .05), fine=8., deep=.50, kind="dier"):
    """Textures, the mesh with its levels, the fur and the sidecar. fine: how often the picture of the hairs repeats over the texture."""
    import strands
    S = B.S
    os.makedirs(out, exist_ok=True)
    f = lambda s: os.path.join(out, A.name + s)  # noqa: E731
    asset.save_image(f("_col.jpg"), paint.srgb(A.img["rgb"]), q=93)
    asset.save_image(f("_orm.jpg"), A.img["orm"], q=92)
    asset.save_image(f("_nrm.png"), A.img["nrm"])
    asset.save_image(f("_mask.png"), np.zeros((16, 16, 4), F))
    m = A.mesh
    sk = shell_kw or {}
    FF = [shells(A, groom, t, n, S, **sk) for t, n in shell] if groom else []
    K = locks(A, groom, lock, S, **(lock_kw or {})) if groom and lock else None
    if hasattr(A, "cards"):
        import beast
        c = beast.cards(A)
        v_ = 1 - (c["rnd"] - np.floor(c["rnd"]) - .02) / .96
        pic = A.img["rgb"]
        c["col"] = pic[np.clip(((1 - v_) * pic.shape[0]).astype(int), 0, pic.shape[0] - 1), np.clip((c["flag"] * pic.shape[1]).astype(int), 0, pic.shape[1] - 1)]
        K = together(K, c)
    for x in [m] + FF + ([K] if K is not None else []):
        x["V"] = x["V"] * S
    put(f(".glb"), m, FF[0] if FF else None, K) if FF or K is not None else asset.write_glb(f(".glb"), m, None)
    files = []
    for i, k in enumerate(lods, 1):
        d = asset.lod(m, int(len(m["tri"]) * k))
        fur = FF[min(i, len(FF) - 1)] if FF else None
        kk = None if K is None else strands.lighter(K, (.45, .16, .06)[i - 1], (1.4, 2.2, 3.4)[i - 1])
        put(f(f"_lod{i}.glb"), d, fur, kk) if FF or K is not None else asset.write_glb(f(f"_lod{i}.glb"), d, None)
        files.append(A.name + f"_lod{i}.glb")
    lo, hi = m["V"].min(0), m["V"].max(0)
    C = B.C
    side = dict(id=A.name, kind=kind, tris=len(m["tri"]), fur=len(FF[0]["tri"]) if FF else 0, strands=0 if K is None else len(K["tri"]), fine=fine, deep=deep, size=A.size, lods=files, low=lo.round(4).tolist(), high=hi.round(4).tolist(),
                bones=[[n, -1 if C.parent[n] is None else C.i[C.parent[n]], *[round(float(q) * S, 5) for q in C.J[n]]] for n in C.names], soles={k: [round(float(q) * S, 5) for q in w] for k, w in B.info.get("soles", {}).items()},
                info={k: w for k, w in B.info.items() if k != "soles"})
    with open(f(".json"), "w") as fh:
        json.dump(side, fh, indent=1)
    keep = dict(V=m["V"], tri=m["tri"], UV=m["UV"], N=m["N"], W=m["W"])
    if FF:
        keep.update({"f" + k: FF[0][k] for k in ("V", "tri", "UV", "N", "W", "flag")})
    if K is not None:
        keep.update({"k" + k: K[k] for k in ("V", "tri", "UV", "N", "W", "col")})
    np.savez_compressed(os.path.join(asset.work(out), A.name + "_mesh.npz"), **keep)
    print(f"DIER {A.name}: {len(m['tri'])} triangles, fur {side['fur']}, locks {side['strands']}, {len(C.names)} bones, {(hi - lo).round(2)} m", flush=True)


def fringe(B, A, y0, y1, down, lift, cols, n=22, long=.05, r=.006, bone=("chest", "back", "hips")):
    """Tassels along the lower edge of the blanket, on both sides."""
    T = B.trunk
    for e, q in SIDES:
        fld = geo.Field()
        for i in range(n):
            y = y0 + (y1 - y0) * (i + .5) / n
            t = T.place(y, float(np.interp(y, T.y[::-1], T.z[::-1])) if T.y[0] > T.y[-1] else 1.)
            # out from the middle until the cloth is reached at that height
            x = np.linspace(0, T.a.max() + .2, 240)
            P = np.stack([q * x, np.full(240, y), np.full(240, down + .01)], 1).astype(F)
            d = T(P, lift)
            k = np.flatnonzero(d < .012)
            if not len(k):
                continue
            c = np.array([q * x[k[-1]], y, down + .006])
            m = Mat(cols[i % len(cols)], .85, grain=.08)
            fld.tube([c, c + (q * .010, 0, -long * .6), c + (q * .008, 0, -long)], [r, r * 1.15, r * 1.5], m, k=.0)
        names = [b for b in bone if b in B.C.i]

        def w(P):
            W = B.weights(np.asarray(P, F) * F((0, 1, 0)) + F((0, 0, down + .25)))
            K = np.zeros_like(W)
            for b in names:
                K[:, B.C.i[b]] = W[:, B.C.i[b]]
            s_ = K.sum(1, keepdims=True)
            K = np.where(s_ > 1e-4, K / np.maximum(s_, 1e-9), 0)
            K[s_[:, 0] <= 1e-4, B.C.i[names[0]]] = 1
            return K
        A.sculpt(fld, r * .7, 40 * n, weights=w, keep=0.)


def lash(B, A, ex, look, long, n=9):
    """Lashes on the edge of the upper lid."""
    H = B.head
    for e, q in SIDES:
        c = H.world(q * ex[0], ex[1], ex[2])
        g = math.radians(look)
        d = H.way(q * math.sin(g), math.cos(g), .05)
        side = unit(np.cross(d, H.u))
        top = np.cross(side, d)
        R = ex[3] * 1.10
        V, T_ = [], []
        for i in range(n):
            a = -1.15 + 2.3 * i / (n - 1)
            el = math.radians(50)
            root = c + R * (math.cos(el) * (math.cos(a) * d + math.sin(a) * side) + math.sin(el) * top)
            way = unit(d * math.cos(a) + side * math.sin(a) * 1.2 + top * .35)
            s_ = np.cross(way, top) * long * .10
            k = len(V)
            V += [root - s_, root + s_, root + way * long * (.75 + .25 * math.cos(a))]
            T_ += [(k, k + 1, k + 2), (k + 2, k + 1, k)]
        A.skin(np.array(V), np.array(T_), B.C.one(np.array(V), f"lid_{e}"), Mat((.04, .03, .03), .5, grain=0., wash=0.), density=.3)


# ================================================================ pictures
def show(out, name, V, FV, KV, z, first=False):
    """The animal in the scene: skin, fur, locks."""
    import dog
    import proof
    side = json.load(open(os.path.join(out, name + ".json")))
    ob = studio.mesh("a", V, z["tri"], uv=z["UV"].reshape(-1, 2), mats=[proof.material(out, name, [(.5, .5, .5)] * 4)])
    if first:
        ob.data.normals_split_custom_set_from_vertices([tuple(x) for x in z["N"].tolist()])
    if FV is not None:
        mat = dog.furmat(out, name)
        for n in mat.node_tree.nodes:
            if n.type == "VECT_MATH" and abs(n.inputs[3].default_value - 8.) < 1e-6:
                n.inputs[3].default_value = side.get("fine", 8.)
            if n.type == "MATH" and n.operation == "MULTIPLY_ADD":                    # how dark it is between the hairs
                n.inputs[1].default_value, n.inputs[2].default_value = 1.05 - side.get("deep", .5), side.get("deep", .5)
        f = studio.mesh("f", FV, z["ftri"], uv=z["fUV"].reshape(-1, 2), mats=[mat])
        a = f.data.attributes.new("h", "FLOAT", "POINT")
        a.data.foreach_set("value", z["fflag"].astype(np.float32))
        if first:
            f.data.normals_split_custom_set_from_vertices([tuple(x) for x in z["fN"].tolist()])
    if KV is not None:
        f = studio.mesh("k", KV, z["ktri"], uv=(z["kUV"] * [1, -1] + [0, 1])[z["ktri"]].reshape(-1, 2), mats=[dog.lockmat(out)])
        a = f.data.attributes.new("col", "FLOAT_COLOR", "POINT")
        a.data.foreach_set("color", np.concatenate([z["kcol"], np.ones((len(KV), 1))], 1).astype(np.float32).ravel())


def look(out, name, shots, res=(900, 620), samples=20, boy=None, tag="", frames=None):
    """Pictures of the finished animal; frames: poses out of the game's own mover (Tests/Lijven.cpp), one picture for each."""
    sys.path.insert(0, os.path.join(os.path.dirname(HERE), "pet"))
    import proof
    if not os.path.exists(os.path.join(out, "fur_noise.png")):
        import dog
        dog.noise(out)
    z = np.load(os.path.join(out, "work", name + "_mesh.npz"))
    files = []
    for j, M in enumerate(frames if frames is not None else [None]):
        studio.reset()
        proof._parts.clear()

        def bent(V, W):
            if M is None:
                return V
            return np.einsum("nk,kij,nj->ni", W.astype(np.float32), M[:W.shape[1]], np.concatenate([V, np.ones((len(V), 1))], 1).astype(np.float32))
        show(out, name, bent(z["V"], z["W"]), bent(z["fV"], z["fW"]) if "fV" in z.files else None, bent(z["kV"], z["kW"]) if "kV" in z.files else None, z, M is None)
        if boy is not None:
            for c, r, col in (((0, 0, .35), (.12, .10, .35), (.1, .2, .5)), ((0, 0, .82), (.16, .11, .24), (.8, .1, .08)), ((0, 0, 1.17), (.12, .13, .14), (.8, .55, .4))):
                BV, Q = ball(np.zeros(3), 1., 20, 14)
                studio.mesh("b", BV * r + c + np.asarray(boy), Q, mats=[studio.clay(col)])
        import bpy
        bpy.context.scene.cycles.transparent_max_bounces = 96            # through all the layers of fur and on to the lamp: with fewer it draws black cracks that are not there
        for i, (target, dist, az, el) in enumerate(shots):
            p = os.path.join(out, "work", f"look_{name}{tag}_{j:02d}_{i}.jpg" if frames is not None else f"look_{name}{tag}_{i}.jpg")
            studio.shoot(p, target, dist, az=az, el=el, lens=50, res=res, samples=samples, bg=(.62, .76, .95))
            files.append(p)
    return files


# ================================================================ cloth on its back
def blanket(B, A, y0, y1, down, rows, m, thick=.014, lift=.02, bone=("chest", "back", "hips"), tris=2400, voxel=.010, fringe=None):
    """A cloth over the back: the trunk a little larger, from y0 to y1, down to `down` on the flanks."""
    T = B.trunk

    def cloth(P):
        d = T(P, lift)
        y, z = P[:, 1], P[:, 2]
        wave = F(.012) * np.sin(y * F(26)) * ramp(-z, -F(down) - .12, -F(down))
        edge = np.maximum(np.maximum(F(y0) - y, y - F(y1)), F(down) + F(.05) * (np.abs(P[:, 0]) * 0) - z)
        return smax(np.abs(d - F(thick) - wave) - F(thick) * F(.55), edge, .010)
    f = geo.Field()
    lo = np.array([-T.a.max() - .12, y0 - .03, down - .03])
    hi = np.array([T.a.max() + .12, y1 + .03, (T.z + T.up).max() + .12])
    f.add(cloth, lo, hi, m)
    names = [n for n in bone if n in B.C.i]

    def w(P):
        W = B.weights(np.asarray(P, F) * F((.0, 1, 1)) + F((0, 0, .0)))
        K = np.zeros_like(W)
        for n in names:
            K[:, B.C.i[n]] = W[:, B.C.i[n]]
        s = K.sum(1, keepdims=True)
        K = np.where(s > 1e-4, K / np.maximum(s, 1e-9), 0)
        K[s[:, 0] <= 1e-4, B.C.i[names[0]]] = 1
        return K
    A.sculpt(f, voxel, tris, weights=w, keep=.02)
