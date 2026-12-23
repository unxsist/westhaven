"""What every beast of the farm shares: a skeleton with four (or two) legs whose feet stay where they are put, the gaits, wool, and the writing of the files.

Metres; a beast looks at -Y, its left is +X, the ground is z = 0 (for a duck: the surface of the water). Angles in degrees, about x: plus is nose down.
"""
import json
import math
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path[:0] = [os.path.join(os.path.dirname(HERE), "hero"), os.path.join(os.path.dirname(HERE), "pet"), HERE]

import asset  # noqa: E402
import clips as K  # noqa: E402
import geo  # noqa: E402
import paint  # noqa: E402
from geo import ramp, rot, rx, ry, rz, unit  # noqa: E402
from paint import Mat, lin  # noqa: E402
from sea import Critter, ball, mixc  # noqa: E402

TAU = 2 * math.pi
SIDES = (("l", 1), ("r", -1))


def s1(p, ph=0.0):
    return math.sin(TAU * (p + ph))


def bump(p, a, b, soft=.06):
    """0, between a and b 1, 0 again."""
    return float(geo.sm(np.clip((p - a) / soft, 0, 1)) * (1 - geo.sm(np.clip((p - b) / soft, 0, 1))))


def ang(v):
    return math.degrees(math.atan2(v[2], v[1]))


class Beast(Critter):
    """joints: (name, parent, joint). flesh: (bone, from, to, radius), which stretch of flesh belongs to which bone. legs: {name: (upper, lower, cannon, foot, x)}."""

    def __init__(self, joints, flesh, soft, legs):
        super().__init__()
        for n, p, j in joints:
            self.bone(n, p, j)
        self.flesh, self.soft, self.legs = flesh, soft, legs

    def weights(self, P, only=None):
        ix = self.i
        P = np.asarray(P, float)
        D = np.full((len(P), len(self.names)), 9.0)
        for b, a, c, r in self.flesh:
            if only and b not in only:
                continue
            d = geo.capsule(P.astype(np.float32), a, c, r)
            if b[-2:] in ("_l", "_r"):
                s = 1 if b.endswith("l") else -1
                d = d + 1.4 * np.maximum(self.soft * .35 - P[:, 0] * s, 0)
            D[:, ix[b]] = np.minimum(D[:, ix[b]], d)
        m = D.min(1, keepdims=True)
        W = np.maximum(0, 1 - (D - m) / self.soft) ** 2
        return W / np.maximum(W.sum(1, keepdims=True), 1e-9)

    # ------------------------------------------------------------ legs
    def step(self, T, pos, feet):
        """feet: {leg: (y, z, tilt of the foot, bend of the knee)}: where the middle of the sole goes, from where it stands at rest."""
        M = self.pose(T, pos)
        ix = self.i
        for leg, (dy, dz, tilt, fold) in feet.items():
            up, lo, can, ft = self.legs[leg][:4]
            A = M[ix[self.parent[up]]]
            R, t = A[:, :3], A[:, 3]
            th = math.degrees(math.atan2(R[2, 1] - R[1, 2], R[1, 1] + R[2, 2]))
            o, e0, k0, f0 = (self.J[b] for b in (up, lo, can, ft))
            g0 = np.array([f0[0], self.legs[leg][4], 0.0])
            G = R.T @ (g0 + [0, dy, dz] - t)
            h = tilt - th
            F = G - rx(h) @ (g0 - f0)
            v = (k0 - e0) + rx(fold) @ (f0 - k0)                                  # from the elbow to the fetlock, with the knee bent as wished
            u = e0 - o
            l1, l2 = math.hypot(u[1], u[2]), math.hypot(v[1], v[2])
            w = F - o
            d = min(max(math.hypot(w[1], w[2]), abs(l1 - l2) + 1e-3), (l1 + l2) * .9995)
            side = 1.0 if (u[1] * (k0 - e0)[2] - u[2] * (k0 - e0)[1]) >= 0 else -1.0
            a = math.degrees(math.acos(np.clip((l1 * l1 + d * d - l2 * l2) / (2 * l1 * d), -1, 1)))
            a1 = ang(w) - side * a                                                   # the direction of the upper bone
            e = np.array([0, l1 * math.cos(math.radians(a1)), l1 * math.sin(math.radians(a1))])
            q = w * d / max(math.hypot(w[1], w[2]), 1e-9) - e
            a = a1 - ang(u)
            b = ang(q) - ang(v)
            T[up], T[lo], T[can], T[ft] = (a, 0, 0), (b - a, 0, 0), (fold, 0, 0), (h - b - fold, 0, 0)
        return self.pose(T, pos)

    def reach(self, T, names, share, point, bone, z, pos=(0, 0, 0), top=130.0):
        """Bends the neck (names, share of the angle each) until a point of the head is at height z."""
        lo, hi = 0.0, top
        for _ in range(22):
            a = (lo + hi) / 2
            Q = dict(T)
            for n, k in zip(names, share):
                was = Q.get(n, (0, 0, 0))
                Q[n] = (was[0] + a * k, was[1], was[2])
            M = self.pose(Q, pos)[self.i[bone]]
            if (M[:, :3] @ point + M[:, 3])[2] > z:
                lo = a
            else:
                hi = a
        for n, k in zip(names, share):
            was = T.get(n, (0, 0, 0))
            T[n] = (was[0] + lo * k, was[1], was[2])
        return lo


def gait(p, n, speed, stance, lift, fold, push=20, lean=0.0):
    """One foot in a gait of n frames at a speed: (y, z, tilt, knee)."""
    p %= 1.0
    A = speed * n / K.FPS * stance / 2
    if p < stance:
        s = p / stance
        return (-A + 2 * A * s + lean, 0.0, push * float(ramp(s, .80, 1.0)), 0.0)
    s = (p - stance) / (1 - stance)
    y = A - 2 * A * float(geo.sm(s))
    k = math.sin(math.pi * min(1.0, s * 1.08)) if s < .926 else 0.0
    return (y + lean, lift * math.sin(math.pi * s) ** .85, push * (1 - float(ramp(s, .0, .30))) * (1.0) + 46 * math.sin(math.pi * s) * (1 - .55 * s), fold * k)


# ================================================================ parts
def eyeball(A, C, c, look, r, iris, coat, lids=("lid_l", "lid_r"), pupil=.70, irisr=1.17, lash=None, open_=56, up=(0, 0, 1.0), head="head", density=3.0, white=(.90, .88, .84)):
    """A shiny eye and the lid over it. coat: the colour of the lid (sRGB). lash: how long the lashes are."""
    c, look, up = np.asarray(c, float), unit(look), np.asarray(up, float)
    up = unit(up - look * (look @ up))
    sd = np.cross(up, look)
    V, Q = ball(c, r, 28, 18)

    def det(P, N, o):
        d = (P - np.float32(c)) / r
        a = np.arccos(np.clip(d @ np.float32(look), -1, 1))
        o["rgb"][:] = lin(white)
        X, Z = d @ np.float32(sd), d @ np.float32(up)
        k = np.clip((irisr - a) / .05, 0, 1)
        ring = lin(iris) * (.55 + 1.0 * ramp(-Z, -.4, .8))[:, None]
        o["rgb"][:] = o["rgb"] * (1 - k[:, None]) + ring * k[:, None]
        mixc(o, (.02, .015, .015), np.clip((a - irisr + .15) / .06, 0, 1) * np.clip((irisr + .06 - a) / .05, 0, 1))
        mixc(o, (.006, .006, .008), np.clip((pupil - a) / .05, 0, 1))
        mixc(o, (1, 1, 1), np.clip((.21 - np.hypot(X + .25, Z - .32)) / .05, 0, 1))
        mixc(o, (.75, .85, .95), .7 * np.clip((.10 - np.hypot(X - .25, Z + .27)) / .05, 0, 1))
        o["rough"][:] = .05
    A.skin(V, Q, C.one(V, head), Mat((1, 1, 1), .05, detail=det, grain=0.0, wash=0.0), density=density)
    lid = lids[0] if c[0] > 0 else lids[1]
    n1, n2 = 20, 7
    az, v = np.meshgrid(np.linspace(-math.pi / 2, math.pi / 2, n1), np.linspace(0, 1, n2))
    el = math.radians(open_) + v * math.radians(100)
    L = np.stack([np.sin(az), -np.cos(az) * np.cos(el), np.cos(az) * np.sin(el)], 2).reshape(-1, 3)
    turn = np.stack([sd, -look, up], 1)
    V = c + (L @ turn.T) * r * 1.07
    i = np.arange(n1 * n2).reshape(n2, n1)
    Q = np.stack([i[:-1, :-1].ravel(), i[:-1, 1:].ravel(), i[1:, 1:].ravel(), i[1:, :-1].ravel()], 1)
    if np.einsum("ij,ij->i", np.cross(V[Q[:, 1]] - V[Q[:, 0]], V[Q[:, 3]] - V[Q[:, 0]]), V[Q].mean(1) - c).mean() < 0:
        Q = Q[:, ::-1]

    def lidpaint(P, N, o):
        o["rgb"][:] = lin(coat)
        d = (P - np.float32(c)) / (r * 1.07)
        el_ = np.degrees(np.arctan2(d @ np.float32(up), d @ np.float32(look)))
        mixc(o, (.030, .026, .028), (1 - ramp(el_, open_ + 6, open_ + 16)) * (d @ np.float32(look) > -.2))
        o["rough"][:] = .6
    A.skin(V, Q, C.one(V, lid), Mat((1, 1, 1), .6, detail=lidpaint, grain=0.0, wash=0.0), density=1.2)
    if lash:
        # a soft row of lashes along the edge of the lid
        a = np.linspace(-1.15, 1.15, 15)
        e = math.radians(open_)
        root = np.stack([np.sin(a), -np.cos(a) * math.cos(e), np.cos(a) * math.sin(e)], 1) @ turn.T * r * 1.07 + c
        zig = np.where(np.arange(15) % 2 == 0, 1.0, .45)[:, None]
        tip = root + (unit(look) * 1.0 + up * .55 + sd * np.sin(a)[:, None] * .8) * lash * zig
        V = np.concatenate([root, tip])
        T = []
        for j in range(14):
            T += [(j, j + 1, j + 16), (j, j + 16, j + 15), (j + 16, j + 1, j), (j + 15, j + 16, j)]
        A.skin(V, np.array(T), C.one(V, lid), Mat((.03, .025, .025), .5, grain=0.0, wash=0.0), density=.5)
    axis = -sd if (rot(sd, 10) @ look)[2] > 0 else sd
    return lid, axis                                                                # turning the lid about `axis` closes it


def tuft(A, C, roots, normals, ways, length, half, bone, n, dye, seed=0, kinds=None, droop=.35, curl=.25, seg=5):
    """Loose hair: cards from the roots along the ways. dye: a point (rest pose) on the skin where the texture has the colour of the hair."""
    import strands
    if not hasattr(A, "cards"):
        A.cards, A.dyes = strands.Cards(None, seed=5), []
    X, r = A.cards, np.random.RandomState(seed + 3)
    kinds = kinds or (strands.STRAIGHT + strands.STRAIGHT + strands.LOOSE)
    roots, normals, ways = (np.asarray(q, float).reshape(-1, 3) for q in (roots, normals, ways))
    for _ in range(n):
        k = r.uniform(0, len(roots) - 1) if len(roots) > 1 else 0.0
        i, f = int(k), k - int(k)
        j = min(i + 1, len(roots) - 1)
        p, nn, g = (q[i] * (1 - f) + q[j] * f for q in (roots, normals, ways))
        nn = unit(nn + r.normal(0, .25, 3))
        g = unit(g + r.normal(0, .16, 3))
        L = length * r.uniform(.72, 1.18)
        side = np.cross(g, nn)
        s = np.linspace(0, 1, seg + 1)[:, None]
        w = curl * math.sin(r.uniform(0, 6.28))
        pts = p + r.normal(0, half * .8, 3) * [1, 1, .4] + g * L * s + nn * (half * 1.5 * np.sin(np.pi * .5 * s) + .02 * L) + np.array([0, 0, -1.0]) * L * droop * s * s + side * L * .22 * w * np.sin(np.pi * s)
        hw = half * r.uniform(.8, 1.25) * np.interp(s[:, 0], [0, .25, .75, 1], [.7, 1, .9, .55])
        X.ribbon(lambda q: q, pts, np.repeat((nn + side * r.uniform(-.5, .5))[None], seg + 1, 0), hw, r.choice(kinds), bone if callable(bone) else (lambda q: C.one(q, bone)), u0=.03, arch=.30)
        A.dyes.append((np.asarray(dye, float), r.randint(0, 16), 3 * (seg + 1)))


def cards(A):
    """The loose hair with the place of its colour in the texture: TEXCOORD3 as M_PetLock wants it (Tools/pet/dog.py, locks)."""
    if not hasattr(A, "cards"):
        return None
    k = A.cards.done()
    m = A.mesh
    C3 = m["V"][m["tri"]].mean(1)
    flag, rnd, seen = [], [], {}
    for at, num, each in A.dyes:
        key = tuple(at)
        if key not in seen:
            t = int(((C3 - at) ** 2).sum(1).argmin())
            seen[key] = m["UV"][t].mean(0)
        u, v = seen[key]
        flag.append(np.full(each, u))
        rnd.append(np.full(each, .02 + .96 * (1 - v) + num))
    k["flag"], k["rnd"] = np.concatenate(flag), np.concatenate(rnd)
    return k


def shells(A, count, groom, tris, layers, lay=.35):
    """The first `count` pieces again and again, each time a little further out along the wool (see dog.shells)."""
    n = sum(len(A.pieces[i]["tri"]) for i in count)
    assert list(count) == list(range(len(count)))
    m = dict(V=A.mesh["V"], N=A.mesh["N"], W=A.mesh["W"], flag=A.mesh["flag"], tri=A.mesh["tri"][:n], UV=A.mesh["UV"][:n])
    used = np.unique(m["tri"])
    back = np.full(len(m["V"]), -1)
    back[used] = np.arange(len(used))
    m = dict(V=m["V"][used], N=m["N"][used], W=m["W"][used], flag=m["flag"][used], tri=back[m["tri"]], UV=m["UV"])
    if tris < len(m["tri"]):
        m = asset.lod(m, tris)
    V, N, tri = m["V"], m["N"], m["tri"]
    G, L, one = groom(V, N)
    keep = L[tri].max(1) > .0015
    tri, UV = tri[keep], m["UV"][keep]
    out = dict(V=[], N=[], W=[], flag=[], tri=[], UV=[], long=[])
    for k in range(1, layers + 1):
        h = k / layers
        Q = V + N * (h * L)[:, None] * (1.05 - .35 * lay) + G * (L * lay * h * h)[:, None]
        nn = N + G * .35 * h
        nn /= np.linalg.norm(nn, axis=1, keepdims=True)
        for a, b in (("tri", tri + len(V) * (k - 1)), ("V", Q), ("N", nn), ("W", m["W"]), ("UV", UV), ("flag", np.full(len(V), h)), ("long", np.minimum(L / one, 1.0))):
            out[a].append(b)
    o = {k: np.concatenate(v) for k, v in out.items()}
    T = np.zeros((len(o["tri"]), 3, 4))
    T[..., 0] = T[..., 3] = 1
    o["T"] = T
    return o


# ================================================================ files
def finish(A, C, out, table, info=None, wool=None, lods=(.40, .14)):
    """The picture, the mesh with its levels, the rows of its clips. table: (name, frames, loop, speed, pose). wool: (pieces, groom, (triangles, layers) per level, lay)."""
    import dog
    os.makedirs(out, exist_ok=True)
    f = lambda s: os.path.join(out, A.name + s)  # noqa: E731
    asset.save_image(f("_col.jpg"), paint.srgb(A.img["rgb"]), q=94)
    asset.save_image(f("_orm.jpg"), A.img["orm"], q=93)
    asset.save_image(f("_nrm.png"), A.img["nrm"])
    h = A.size // 2
    asset.save_image(f("_mask.png"), A.img["mask"].reshape(h, 2, h, 2, 4).mean((1, 3)))
    m, loose = A.mesh, cards(A)
    import strands
    F = None

    def put(path, mesh, level):
        nonlocal F
        fur = None
        if wool and level < len(wool[2]):
            fur = shells(A, wool[0], wool[1], *wool[2][level], wool[3])
            F = F or fur
        hair = loose if loose is None or level == 0 else strands.lighter(loose, .5 if level == 1 else .22, 1.35 if level == 1 else 2.0)
        if fur is not None:
            dog.two(path, mesh, fur, hair)
        elif hair is not None:                                                       # a slot for wool there must be on every level that has one on the first: the names of the slots count
            asset.write_glb(path, mesh, None, hair)
        else:
            asset.write_glb(path, mesh, None)
    put(f(".glb"), m, 0)
    files = []
    for i, k in enumerate(lods, 1):
        put(f(f"_lod{i}.glb"), asset.lod(m, int(len(m["tri"]) * k)), i)
        files.append(A.name + f"_lod{i}.glb")
    rows, clips, at = [], [], 0
    for name, nf, loop, v, pose in table:
        M = np.stack([pose(t) for t in range(nf)])
        M = np.concatenate([M, M[:1] if loop else M[-1:]])
        clips.append(dict(name=name, row=at, frames=nf, loop=loop, speed_mps=v))
        at += len(M)
        rows.append(M)
    M = np.concatenate(rows)
    e = K.write_exr(f("_bones.exr"), K.to_unreal(M))
    # the bounds over every row
    import rig
    V, W = m["V"], m["W"]
    ix = np.union1d(np.arange(0, len(V), max(1, len(V) // 1500)), np.unique(np.concatenate([V.argmin(0), V.argmax(0)])))
    P = np.concatenate([rig.skin(V[ix], W[ix], q).reshape(-1, 3) for q in np.array_split(M[::2], max(1, len(M) // 120))])
    pad = .09 if wool or loose is not None else .03
    lo, hi = P.min(0) - pad, P.max(0) + pad
    side = dict(id=A.name, tris=len(m["tri"]), fur=0 if F is None else len(F["tri"]), strands=0 if loose is None else len(loose["tri"]), size=A.size, lods=files,
                low=[round(float(x), 1) for x in (lo[0] * 100, -hi[1] * 100, lo[2] * 100)], high=[round(float(x), 1) for x in (hi[0] * 100, -lo[1] * 100, hi[2] * 100)], rows=len(M), fps=K.FPS, clips=clips, **(info or {}))
    with open(f(".json"), "w") as fh:
        json.dump(side, fh, indent=1)
    keep = dict(V=V, tri=m["tri"], UV=m["UV"], N=m["N"], W=W, M=M.astype(np.float32))
    if F is not None:
        keep.update({"f" + k: F[k] for k in ("V", "tri", "UV", "N", "W", "flag")})
    if loose is not None:
        pic = A.img["rgb"]
        v = 1 - (loose["rnd"] - np.floor(loose["rnd"]) - .02) / .96
        col = pic[np.clip(((1 - v) * pic.shape[0]).astype(int), 0, pic.shape[0] - 1), np.clip((loose["flag"] * pic.shape[1]).astype(int), 0, pic.shape[1] - 1)]
        keep.update({"k" + k: loose[k] for k in ("V", "tri", "UV", "N", "W", "T")}, kcol=col)
    np.savez_compressed(os.path.join(asset.work(out), A.name + "_mesh.npz"), **keep)
    print(f"FARM {A.name}: {len(m['tri'])} triangles, wool {side['fur']}, hair {side['strands']}, {len(M)} rows, {len(C.names)} bones, off by {e:.2g}", flush=True)
    return side


def look(out, name, shots, res=(900, 640)):
    """Pictures of the finished beast in a row of its clips. shots: (row, target, distance, azimuth, elevation)."""
    import dog
    import proof
    import rig
    import studio
    z = np.load(os.path.join(out, "work", name + "_mesh.npz"))
    files = []
    for i, (row, target, dist, az, el) in enumerate(shots):
        studio.reset()
        proof._parts.clear()
        M = z["M"][row]
        q = lambda V, W: rig.skin(V, W, M)  # noqa: E731
        studio.mesh("a", q(z["V"], z["W"]), z["tri"], uv=z["UV"].reshape(-1, 2), mats=[proof.material(out, name, [(.5, .5, .5)] * 4)])
        if "fV" in z.files:
            g = studio.mesh("f", q(z["fV"], z["fW"]), z["ftri"], uv=z["fUV"].reshape(-1, 2), mats=[dog.furmat(out, name)])
            g.data.attributes.new("h", "FLOAT", "POINT").data.foreach_set("value", z["fflag"].astype(np.float32))
        if "kV" in z.files:
            V = q(z["kV"], z["kW"])
            g = studio.mesh("k", V, z["ktri"], uv=(z["kUV"] * [1, -1] + [0, 1])[z["ktri"]].reshape(-1, 2), mats=[dog.lockmat(out)])
            g.data.attributes.new("col", "FLOAT_COLOR", "POINT").data.foreach_set("color", np.concatenate([z["kcol"], np.ones((len(V), 1))], 1).astype(np.float32).ravel())
        p = os.path.join(out, "work", f"look_{name}_{i}.jpg")
        studio.shoot(p, target, dist, az=az, el=el, lens=70, res=res, samples=20)
        files.append(p)
    return files
