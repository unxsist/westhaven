"""Shared by the scripts of the crossings (Tools/bruggen), inside Blender. The geometry comes from the kits of the ship and the town
(Tools/ship/kit.py, Tools/stad/gereed.py) and the great buildings (Tools/plek/basis.py): metres in the game's axes, x along the road,
y to the right of it, z up. Every part becomes Art/Bruggen/SM_Bruggen<Name>.fbx; Tools/BruggenArt.py brings them into /Game/Bruggen."""
import hashlib
import json
import sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent / "plek"), str(HERE.parent / "stad")]
import basis_plek as plek                      # Tools/plek/basis.py under another name (see bouw.py): both are called basis
from basis_plek import *
from kant import kant

HERE = Path(__file__).resolve().parent          # the star brought that of the great buildings
ROOT = HERE.parents[1]
ART = ROOT / "Art" / "Bruggen"
# The slots that Tools/BruggenArt.py makes itself, with the colour they have in the renders. None: the colour of the model.
plek.OWN.update(vleugel=None, zee="#3f8fa8", kwal=None, gloei="#ffffff", verf=None, klei=None, schub=None, vacht=None, rots="#8b8a84", bol=None, ijs="#cfeaf6", glasvloer="#a9dcea", muurbeeld=None, diepte="#1b6f9a", lint=None, straal=None, neon=None, sneeuw=None, zeezand=None, zeedier=None, zeewezen=None, wier=None, mos="#6f8a3a", nacht=None)


def export(parts, fbx=True, loose=(), only=None):
    """Unchanged parts keep their file. `loose`: parts that are single sheets on purpose."""
    fout = {n for n in sorted(parts) if shell_check({n: parts[n]}, loose)}                  # faces turned inside out: that part gets no file, the others do
    # One small file for every part (Art/Bruggen/maat/<name>.json): several Blenders may be at work beside each other.
    maat = ART / "maat"
    stats = {f.stem: json.loads(f.read_text()) for f in maat.glob("*.json")} if maat.exists() else {}
    obs = {}
    for name in sorted(parts):
        p = parts[name].pack()
        if not p.mats:
            continue
        if name != "Tij":                                   # (that sheet is made by the game itself)
            kant(p, name)                                   # what he would only see from behind is turned round, what he sees from both sides gets a back
        ob = to_blender(p, "SM_Bruggen" + name, material)
        obs[name] = ob
        P = np.concatenate([c[0][np.unique(c[1])] for l in p.mats.values() for c in l])
        h = hashlib.sha1()
        for m in sorted(p.mats):
            for c in p.mats[m]:
                h.update(m.encode())
                for a in c:
                    if a is not None:
                        h.update(np.ascontiguousarray(a).tobytes())
        old = stats.get(name, {}).get("digest")
        stats[name] = dict(tris=p.tris(), slots=sorted(p.mats), box=[round(float(v), 3) for v in (*P.min(0), *P.max(0))], digest=h.hexdigest())
        print("PART %-18s %8d tris  %s  %s" % (name, p.tris(), " ".join(sorted(p.mats)), stats[name]["box"]), flush=True)
        if name in fout:
            print("SHELL-WRONG %s: no file" % name, flush=True)
            continue
        path = ART / ("SM_Bruggen%s.fbx" % name)
        if fbx and (old != stats[name]["digest"] or not path.exists()):
            ART.mkdir(parents=True, exist_ok=True)
            bpy.ops.object.select_all(action="DESELECT")
            ob.select_set(True)
            bpy.context.view_layer.objects.active = ob
            bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, add_leaf_bones=False, object_types={"MESH"},
                                     bake_anim=False, path_mode="STRIP", mesh_smooth_type="OFF", colors_type="SRGB", use_custom_props=False)
        if fbx:
            maat.mkdir(parents=True, exist_ok=True)
            (maat / (name + ".json")).write_text(json.dumps(stats[name]))
    return obs


# ------------------------------------------------------------------ clay: soft shapes that run into each other
_bal = Part.ball


def _ball(self, at, r, mat, col=WHITE, seg=14, rows=9):
    """A ball, or with three radii an egg."""
    if np.ndim(r):
        ell(self, at, r, col, mat, seg, rows)
        return self
    return _bal(self, at, r, mat, col, seg, rows)


Part.ball = _ball


class Klei:
    """Lumps that melt together into one smooth skin. Each lump has a colour; `k`: how softly it runs into its neighbours."""

    def __init__(self, k=.25):
        self.k, self.lumps = k, []

    def _add(self, f, lo, hi, col, k, cut=False, only=None):
        self.lumps.append((f, np.asarray(lo, float), np.asarray(hi, float), rgb(col)[:3] if col is not None else None, self.k if k is None else k, cut, only))
        return self

    def bol(self, at, r, col, k=None, R=None, cut=False, only=False):
        """An ellipsoid: r one number or three. R: turned. cut: taken away. only: colours the skin that is there and adds nothing."""
        at = np.asarray(at, float)
        r = np.broadcast_to(np.asarray(r, float), (3,)).copy()
        M = np.eye(3) if R is None else np.asarray(R, float)

        def f(P):
            q = (P - at) @ M
            a = np.linalg.norm(q / r, axis=-1)
            b = np.linalg.norm(q / (r * r), axis=-1)
            return a * (a - 1) / np.maximum(b, 1e-9)
        e = np.abs(M) @ r
        return self._add(f, at - e, at + e, col, k, cut, only)

    def buis(self, pts, r, col, k=None, cut=False, only=False, fine=8):
        """A tube through points with a radius at each: an arm, a tail, a horn."""
        pts = np.asarray(pts, float)
        r = np.broadcast_to(np.asarray(r, float), (len(pts),)).astype(float)
        if len(pts) > 2:                                   # smooth in between
            n = len(pts)
            P = np.vstack([2 * pts[0] - pts[1], pts, 2 * pts[-1] - pts[-2]])
            q, s = [], []
            for i in range(n - 1):
                for t in np.arange(fine) / fine:
                    a, b, c, d = P[i], P[i + 1], P[i + 2], P[i + 3]
                    q.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
                    s.append(r[i] + (r[i + 1] - r[i]) * t)
            pts, r = np.array(q + [pts[-1]]), np.array(s + [r[-1]])

        def f(X):
            best = np.full(X.shape[:-1], 1e9)
            for a, b, ra, rb in zip(pts[:-1], pts[1:], r[:-1], r[1:]):
                ab = b - a
                t = np.clip(((X - a) @ ab) / max(1e-9, ab @ ab), 0, 1)
                best = np.minimum(best, np.linalg.norm(X - a - t[..., None] * ab, axis=-1) - (ra + (rb - ra) * t))
            return best
        m = r.max()
        return self._add(f, pts.min(0) - m, pts.max(0) + m, col, k, cut, only)

    def blok(self, at, half, col, round_=.1, k=None, R=None, cut=False, only=False):
        """A box with round edges."""
        at, half = np.asarray(at, float), np.asarray(half, float)
        M = np.eye(3) if R is None else np.asarray(R, float)

        def f(P):
            q = np.abs((P - at) @ M) - (half - round_)
            return np.linalg.norm(np.maximum(q, 0), axis=-1) + np.minimum(q.max(-1), 0) - round_
        e = np.abs(M) @ half
        return self._add(f, at - e, at + e, col, k, cut, only)

    def vorm(self, f, lo, hi, col, k=None, cut=False, only=False):
        """Any distance function."""
        return self._add(f, lo, hi, col, k, cut, only)

    def veld(self, P):
        """How far each point is from the skin (as `af` will make it, without the roughness)."""
        P = np.asarray(P, float)
        D = np.full(P.shape[:-1], 1e3)
        for f, a, b, col, k, cut, only in self.lumps:
            if only:
                continue
            d = f(P)
            h = np.clip(.5 - .5 * (D + d) / max(k, 1e-4), 0, 1) if cut else np.clip(.5 + .5 * (D - d) / max(k, 1e-4), 0, 1)
            D = D + (-d - D) * h + k * h * (1 - h) if cut else D + (d - D) * h - k * h * (1 - h)
        return D

    def voor(self, x, z, kant=1, ver=20.):
        """The outermost y of the skin at (x, z), seen from the side `kant`: to put a face on it."""
        y = np.arange(ver, -ver, -.02) * kant
        d = self.veld(np.stack([np.full(len(y), float(x)), y, np.full(len(y), float(z))], 1))
        i = np.nonzero(d < 0)[0]
        return float(y[i[0]]) if len(i) else 0.

    def af(self, part, cell, mat="klei", ruw=0., seed=1, grof=1., kleur=.05, shine=0.):
        """Into a Part: a grid of `cell` metres. ruw: how rough the skin is, in metres, with lumps of `grof` metres."""
        lo = np.min([l[1] for l in self.lumps if not l[5] and not l[6]], 0) - 3 * cell - ruw * 2 - .3 * self.k
        hi = np.max([l[2] for l in self.lumps if not l[5] and not l[6]], 0) + 3 * cell + ruw * 2 + .3 * self.k
        n = np.ceil((hi - lo) / cell).astype(int) + 1
        ax = [lo[i] + np.arange(n[i]) * cell for i in range(3)]
        D = np.full(n, 1e3, np.float32)
        C = np.zeros((*n, 3), np.float32)
        far = 5 * cell
        for f, a, b, col, k, cut, only in self.lumps:
            w = 1.5 * k + far
            i0 = np.clip(np.floor((a - w - lo) / cell).astype(int), 0, n)
            i1 = np.clip(np.ceil((b + w - lo) / cell).astype(int) + 1, 0, n)
            if (i1 <= i0).any():
                continue
            s = tuple(slice(x, y) for x, y in zip(i0, i1))
            G = np.stack(np.meshgrid(*[ax[i][s[i]] for i in range(3)], indexing="ij"), -1)
            d = f(G).astype(np.float32)
            old = D[s]
            if only:
                m = np.clip(.5 - d / max(k, 1e-3), 0, 1)[..., None]
                C[s] = C[s] * (1 - m) + col * m
            elif cut:
                h = np.clip(.5 - .5 * (old + d) / max(k, 1e-4), 0, 1)
                D[s] = old + (-d - old) * h + k * h * (1 - h)
                if col is not None:
                    C[s] = C[s] * (1 - h[..., None]) + col * h[..., None]
            else:
                h = np.clip(.5 + .5 * (old - d) / max(k, 1e-4), 0, 1)
                D[s] = old + (d - old) * h - k * h * (1 - h)
                q = np.clip(.5 + .5 * (old - d) / max(k * .45, 1e-4), 0, 1)[..., None]
                C[s] = C[s] * (1 - q) + col * q
        if ruw:
            G = np.stack(np.meshgrid(*ax, indexing="ij"), -1)
            near = np.abs(D) < 3 * ruw + 3 * cell
            D[near] += (ruis(G[near], grof, seed) * ruw).astype(np.float32)
        V, T = huid(D, lo, cell)
        lab = np.arange(len(V))                            # crumbs that hang loose are left out
        for _ in range(400):
            m = lab[T].min(1)
            new = lab.copy()
            for q in range(3):
                np.minimum.at(new, T[:, q], m)
            new = new[new]
            if (new == lab).all():
                break
            lab = new
        big = np.bincount(lab[T[:, 0]], minlength=len(V))
        T = T[big[lab[T[:, 0]]] > 60]
        E = np.sort(np.concatenate([T[:, [0, 1]], T[:, [1, 2]], T[:, [2, 0]]]), 1)          # and those that hang on by a single point or edge
        _, rand, keer = np.unique(E, axis=0, return_inverse=True, return_counts=True)
        rand = rand.ravel()
        los = keer[rand] != 2                                                                 # an edge of four faces joins nothing
        rand[los] = len(keer) + np.arange(los.sum())
        rand = rand.reshape(3, -1)
        lab = np.arange(len(T))
        for _ in range(2000):
            laagste = np.full(rand.max() + 1, len(T))
            for q in range(3):
                np.minimum.at(laagste, rand[q], lab)
            new = np.minimum(lab, np.minimum(np.minimum(laagste[rand[0]], laagste[rand[1]]), laagste[rand[2]]))
            new = new[new]
            if (new == lab).all():
                break
            lab = new
        T = T[np.bincount(lab, minlength=len(T))[lab] > 60]
        # the way out follows from the field itself
        g = np.stack([veld(D, V, lo, cell, np.eye(3)[i] * cell * .8) - veld(D, V, lo, cell, -np.eye(3)[i] * cell * .8) for i in range(3)], 1)
        N = unit(g)
        idx = np.clip(np.round((V - lo) / cell).astype(int), 0, n - 1)
        col = C[idx[:, 0], idx[:, 1], idx[:, 2]]
        # softer between neighbours, and a little cloudier than plain paint
        s = np.zeros_like(col)
        w = np.zeros(len(col))
        for a, b in ((0, 1), (1, 2), (2, 0)):
            for p, q in ((a, b), (b, a)):
                np.add.at(s, T[:, p], col[T[:, q]])
                np.add.at(w, T[:, p], 1)
        col = (col * 2 + s / np.maximum(w, 1)[:, None] * 1.) / 3
        col = np.clip(col * (1 + kleur * ruis(V, 1.3 * grof, seed + 9)[:, None]), 0, 1)
        A = np.full((len(V), 1), 1 - shine)
        part.add(mat, V, T, N[T], None, np.concatenate([col, A], 1)[T].astype(F))
        return part


def veld(D, P, lo, cell, off):
    q = (P + off - lo) / cell
    i = np.clip(np.floor(q).astype(int), 0, np.array(D.shape) - 2)
    t = q - i
    out = 0
    for a in (0, 1):
        for b in (0, 1):
            for c in (0, 1):
                out = out + D[i[:, 0] + a, i[:, 1] + b, i[:, 2] + c] * (t[:, 0] if a else 1 - t[:, 0]) * (t[:, 1] if b else 1 - t[:, 1]) * (t[:, 2] if c else 1 - t[:, 2])
    return out


def ruis(P, size, seed=1):
    """Smooth noise, -1 to 1, three layers."""
    P = np.asarray(P, float)
    out = np.zeros(P.shape[:-1])
    for o, a in ((1., .6), (2.1, .27), (4.3, .13)):
        q = P / size * o + seed * 17.13
        i = np.floor(q).astype(np.int64)
        t = q - i
        t = t * t * (3 - 2 * t)
        v = 0
        for x in (0, 1):
            for y in (0, 1):
                for z in (0, 1):
                    h = (i[..., 0] + x) * 73856093 ^ (i[..., 1] + y) * 19349663 ^ (i[..., 2] + z) * 83492791 ^ seed * 2654435
                    h = ((h ^ (h >> 13)) * 1274126177) & 0x7fffffff
                    r = (h % 100003) / 50001.5 - 1
                    v = v + r * (t[..., 0] if x else 1 - t[..., 0]) * (t[..., 1] if y else 1 - t[..., 1]) * (t[..., 2] if z else 1 - t[..., 2])
        out += a * v
    return out


def huid(D, lo, cell):
    """Surface nets: a point in every cell where the field changes sign, a square across every edge that does."""
    S = D < 0
    n = np.array(D.shape)
    acc = np.zeros((*(n - 1), 3), np.float32)
    cnt = np.zeros(tuple(n - 1), np.int32)
    grid = [np.arange(k) for k in n]
    for ax in range(3):
        a = [slice(None)] * 3
        b = [slice(None)] * 3
        a[ax], b[ax] = slice(0, -1), slice(1, None)
        da, db = D[tuple(a)], D[tuple(b)]
        hit = S[tuple(a)] != S[tuple(b)]
        I = np.argwhere(hit)
        t = (da[hit] / (da[hit] - db[hit]))
        pos = I.astype(np.float32)
        pos[:, ax] += t
        o = [k for k in range(3) if k != ax]
        for u in (0, 1):
            for v in (0, 1):
                J = I.copy()
                J[:, o[0]] -= u
                J[:, o[1]] -= v
                ok = (J >= 0).all(1) & (J < n - 1).all(1)
                np.add.at(acc, tuple(J[ok].T), pos[ok])
                np.add.at(cnt, tuple(J[ok].T), 1)
    used = cnt > 0
    ids = np.full(cnt.shape, -1, np.int64)
    ids[used] = np.arange(used.sum())
    V = lo + acc[used] / cnt[used][:, None] * cell
    T = []
    for ax in range(3):
        a = [slice(None)] * 3
        b = [slice(None)] * 3
        a[ax], b[ax] = slice(0, -1), slice(1, None)
        I = np.argwhere(S[tuple(a)] != S[tuple(b)])
        inside = S[tuple(a)][tuple(I.T)]
        o0, o1 = (ax + 1) % 3, (ax + 2) % 3
        ok = (I[:, o0] > 0) & (I[:, o1] > 0) & (I[:, o0] < n[o0] - 1) & (I[:, o1] < n[o1] - 1)
        I, inside = I[ok], inside[ok]
        q = []
        for u, v in ((1, 1), (0, 1), (0, 0), (1, 0)):
            J = I.copy()
            J[:, o0] -= u
            J[:, o1] -= v
            q.append(ids[tuple(J.T)])
        q = np.stack(q, 1)
        q[~inside] = q[~inside][:, ::-1]
        T += [q[:, [0, 1, 2]], q[:, [0, 2, 3]]]
    return V.astype(np.float64), np.concatenate(T)


# ------------------------------------------------------------------ small helpers
def draai(yaw=0., pitch=0., roll=0.):
    """A turn in degrees: roll round x, then nose up, then yaw (clockwise from above, as in the game)."""
    y, p, r = (math.radians(a) for a in (yaw, pitch, roll))
    Rx = np.array([[1, 0, 0], [0, math.cos(r), math.sin(r)], [0, -math.sin(r), math.cos(r)]])        # as in Unreal: right side down
    Ry = np.array([[math.cos(p), 0, -math.sin(p)], [0, 1, 0], [math.sin(p), 0, math.cos(p)]])
    Rz = np.array([[math.cos(y), -math.sin(y), 0], [math.sin(y), math.cos(y), 0], [0, 0, 1]])
    return Rz @ Ry @ Rx


def lat(p, a, b, w, h, mat, col, up=(0, 0, 1), bevel=.02):
    """A beam from a to b, w wide and h high."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    d = unit(b - a)
    s = unit(np.cross(up, d))
    u = np.cross(d, s)
    L = np.linalg.norm(b - a)
    p.boxes([[m - x for m, x in zip(((a + b) / 2)[:1], [L / 2])] + [((a + b) / 2)[0] + L / 2, ((a + b) / 2)[1] - w / 2, ((a + b) / 2)[1] + w / 2, ((a + b) / 2)[2] - h / 2, ((a + b) / 2)[2] + h / 2]], mat, col, bevel, np.stack([d, s, u], 1))
    return p


def boogpunten(half, rise, n=24, k=2.):
    """Half an ellipse (or squarer, k>2) from (-half,0) over (0,rise) to (half,0)."""
    a = np.linspace(PI, 0, n + 1)
    c, s = np.cos(a), np.sin(a)
    return np.stack([np.sign(c) * np.abs(c) ** (2 / k) * half, np.abs(s) ** (2 / k) * rise], 1)


def loft(p, rings, mat, col=WHITE, caps=True, smooth=False):
    """A skin through convex outlines one above the other (m,n,3), counter-clockwise seen from the end it goes to."""
    R = np.asarray(rings, float)
    n = R.shape[1]
    if smooth:
        p.sheet(np.concatenate([R, R[:, :1]], 1), mat, col, None, True, flip=True)
    else:
        for k in range(n):
            p.sheet(np.stack([R[:, k], R[:, (k + 1) % n]], 1), mat, col, None, False, flip=True)
    if caps:
        f = np.array([(0, i, i + 1) for i in range(1, n - 1)])
        p.add(mat, R[-1], f, None, None, col)
        p.add(mat, R[0], f[:, ::-1], None, None, col)
    return p


def vierkant(x, y, z, hx, hy, c=0.):
    """A square outline with its corners cut off by c."""
    if c <= 0:
        return np.array([(x + hx, y - hy, z), (x + hx, y + hy, z), (x - hx, y + hy, z), (x - hx, y - hy, z)])
    return np.array([(x + hx, y - hy + c, z), (x + hx, y + hy - c, z), (x + hx - c, y + hy, z), (x - hx + c, y + hy, z),
                     (x - hx, y + hy - c, z), (x - hx, y - hy + c, z), (x - hx + c, y - hy, z), (x + hx - c, y - hy, z)])


def paal(p, secties, mat, col=WHITE, caps=True):
    """A square column: rows of (x, y, z, half x, half y, corner)."""
    return loft(p, [vierkant(*s) for s in secties], mat, col, caps)


def boogplaat(p, half, foot, rise, wide, y, thick, mat, col, n=28, k=2.):
    """A standing arch as a band: opening 2*half wide from height `foot`, `wide` deep, front at y."""
    a, b = boogpunten(half, rise, n, k), boogpunten(half + wide, rise + wide, n, k)
    for q in (a, b):
        q[:, 1] += foot
    return upright(p, np.vstack([a, b[::-1]]), (), y, thick, mat, col)


def dakvlak(p, a, b, c, d, dik, mat="leien", col=WHITE):
    """A slab of roof with corners a b (eaves), c d (ridge, above b and a), seen from outside counter-clockwise."""
    q = np.array([a, b, c, d], float)
    n = unit(np.cross(q[1] - q[0], q[2] - q[0]))
    return loft(p, [q - n * dik, q], mat, col)


def zadeldak(p, at, hx, hy, h, over, dik=.16, mat="leien", col=WHITE, rand="plankdonker", randkleur=WHITE, bocht=.18):
    """A steep roof with its ridge along x and eaves that sweep outwards; hx, hy: half the house, h: the ridge above the wall."""
    x, y, z = at
    n = 6
    t = np.linspace(0, 1, n + 1)
    Y = hy + over - (hy + over) * t                        # from the eaves to the ridge
    Z = -over * .55 + (h + over * .55) * (t - bocht * np.sin(PI * t))
    L = hx + over * .8
    for s in (-1, 1):
        for i in range(n):
            a = (x - L, y + s * Y[i], z + Z[i])
            b = (x + L, y + s * Y[i], z + Z[i])
            c = (x + L, y + s * Y[i + 1], z + Z[i + 1])
            d = (x - L, y + s * Y[i + 1], z + Z[i + 1])
            dakvlak(p, *((b, a, d, c) if s > 0 else (a, b, c, d)), dik, mat, col)
        for e in (-1, 1):                                  # the boards along the gable
            q = np.column_stack([np.full(n + 1, x + e * (L + .04)), y + s * Y, z + Z + .02])
            for i in range(n):
                lat(p, q[i], q[i + 1] + (q[i + 1] - q[i]) * .02, .14, .42, rand, randkleur, (0, 0, 1), .02)
    p.box(x - L - .1, x + L + .1, y - .14, y + .14, z + h - .1, z + h + .22, rand, randkleur, .03)
    return p


def schilddak(p, at, hx, hy, h, over, top=.0, dik=.14, mat="leien", col=WHITE, bocht=.14):
    """A roof with four slopes that sweep outwards at the foot, up to a flat top of `top` times its size."""
    x, y, z = at
    n = 6
    t = np.linspace(0, 1, n + 1)
    f = 1 - (1 - top) * t
    Z = -over * .5 + (h + over * .5) * (t - bocht * np.sin(PI * t))
    rings = [vierkant(x, y, z + Z[i], (hx + over) * f[i] + .001, (hy + over) * f[i] + .001) for i in range(n + 1)]
    loft(p, rings, mat, col, False)
    loft(p, [r - [0, 0, dik] for r in rings], mat, col, False)
    q = Part()                                            # the lower skin seen from below
    for l in p.mats[mat][-4:]:
        l[1], l[2] = l[1][:, ::-1], -l[2][:, ::-1]
    del q
    for k in range(4):                                    # the edge of the eaves
        a, b = rings[0][k], rings[0][(k + 1) % 4]
        lat(p, a - [0, 0, dik * .5], b - [0, 0, dik * .5], .12, dik + .1, "plankdonker", WHITE)
    return p
