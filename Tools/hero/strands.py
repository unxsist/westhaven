"""Hair you can see hairs in: narrow cards along every sculpted lock, cut out by one picture of strands. The sculpt under them gives the
volume, the cards the loose ends, the shine and the edge against the sky.

Atlas (hair_strands.png): eight cards side by side, root at the top. R: hair or not, G: how light the hair is, B: how high it lies in the bunch.
A card's vertices carry the bones of its lock, its direction as the tangent and a number of its own in TEXCOORD_3.y.
"""
import math
import os

import numpy as np

import geo
from rig import BI, NB

TYPES = 8
W_, H_ = 256, 1024
STRAIGHT, LOOSE, WAVE, FUZZ = (0, 1, 2, 3), (4,), (5,), (6, 7)


def atlas(path):
    """Draws the strands."""
    import asset
    r = np.random.RandomState(4)
    img = np.zeros((H_, W_ * TYPES, 3), np.float32)
    t = (np.arange(H_) + 0.5) / H_
    X = np.arange(W_) + 0.5
    for k in range(TYPES):
        a = np.zeros((H_, W_, 3), np.float32)
        n = {0: 40, 1: 34, 2: 30, 3: 36, 4: 13, 5: 30, 6: 34, 7: 24}[k]
        for i in range(n):
            u0 = r.uniform(-0.92, 0.92)
            pull = {0: 0.55, 1: 0.35, 2: 0.75, 3: 0.5, 4: 1.1, 5: 0.7, 6: 1.35, 7: 1.6}[k]
            clump = round(u0 * 2.2) / 2.2 * 0.8
            u1 = clump * pull * 0.9 + r.normal(0, 0.10 if k < 4 else 0.22) + (u0 * 0.3 if k >= 6 else 0)
            sw = t ** r.uniform(1.2, 2.2)
            c = u0 * (1 - sw) + u1 * sw
            wave = {5: 0.17, 6: 0.16, 7: 0.22}.get(k, 0.03)
            c = c + wave * np.sin(t * r.uniform(9, 13 if k < 6 else 20) + (1.0 if k == 5 else r.uniform(0, 6))) * geo.sm(t / 0.3)
            end = r.uniform(0.70, 0.995) if k < 4 else r.uniform(0.5, 0.99)
            th = r.uniform(0.024, 0.042) * (1.25 if k in (2, 5) else 0.8 if k in (4, 6, 7) else 1.0)
            w = th * np.clip(1 - (t / end) ** 4, 0, 1) ** 0.7 * (t < end) * geo.sm((t + 0.01) / 0.04 + 0.35)
            start = r.uniform(0, 0.10) if k >= 4 else 0
            w = w * (t >= start)
            px, pw = (c * 0.94 * 0.5 + 0.5) * W_, w * W_ * 0.5
            d = np.abs(X[None] - px[:, None]) / np.maximum(pw[:, None], 1e-3)
            on = (d < 1) & (pw[:, None] > 0.35)
            hgt = 0.25 + 0.75 * i / n
            lum = (r.uniform(0.62, 1.0)) * (0.62 + 0.38 * np.sqrt(np.clip(1 - d * d, 0, 1)))
            a[..., 0][on] = 1
            a[..., 1][on] = np.broadcast_to(lum, d.shape)[on]
            a[..., 2][on] = hgt
        # what is empty takes the colour of its neighbours, so far away no dark edge appears
        cov = a[..., 0] > 0
        import paint
        g = paint.bleed(a, cov, steps=10)
        a[..., 1:] = np.where(cov[..., None], a[..., 1:], g[..., 1:])
        img[:, k * W_:(k + 1) * W_] = a
    asset.save_image(path, img)


class Cards:
    def __init__(self, rig, flag=1.0, seed=0):
        self.rig, self.flag = rig, flag
        self.r = np.random.RandomState(seed + 77)
        self.V, self.N, self.T, self.UV, self.W, self.rnd, self.tri, self.card = [], [], [], [], [], [], [], []
        self.n = self.count = 0

    def ribbon(self, world, pts, nor, half, kind, W, u0=0.0, arch=0.35):
        """pts, nor in head space; half: half the width per point."""
        m = len(pts)
        T = np.gradient(pts, axis=0)
        T /= np.maximum(np.linalg.norm(T, axis=1, keepdims=True), 1e-9)
        nn = nor - T * np.einsum("ij,ij->i", nor, T)[:, None]
        nn /= np.maximum(np.linalg.norm(nn, axis=1, keepdims=True), 1e-9)
        sd = np.cross(T, nn)
        half = np.broadcast_to(half, (m,))[:, None]
        L, R_ = pts - sd * half - nn * half * arch, pts + sd * half - nn * half * arch
        P = np.stack([L, pts, R_], 1).reshape(-1, 3)
        side = np.stack([nn * 0.8 - sd * 0.6, nn, nn * 0.8 + sd * 0.6], 1).reshape(-1, 3)
        V = world(P)
        T3 = np.repeat(T[:, None], 3, 1).reshape(-1, 3)
        v = np.linspace(u0, 1, m)
        flip = -1 if self.r.rand() < 0.5 else 1
        uv = np.stack([np.stack([np.full(m, (kind + 0.5 + 0.485 * s * flip) / TYPES), v], 1) for s in (-1, 0, 1)], 1).reshape(-1, 2)
        q = []
        for i in range(m - 1):
            a = 3 * i
            for s in (0, 1):
                q += [(a + s, a + s + 3, a + s + 4), (a + s, a + s + 4, a + s + 1)]
        self.V.append(V)
        self.N.append(side / np.linalg.norm(side, axis=1, keepdims=True))
        self.T.append(T3)
        self.UV.append(uv)
        self.W.append(W(V))
        self.rnd.append(np.full(len(V), self.r.rand()))
        self.tri.append(np.array(q) + self.n)
        self.card.append(np.full(len(q), self.count))
        self.n += len(V)
        self.count += 1

    def done(self):
        if not self.count:
            return None
        k = {a: np.concatenate(getattr(self, a)) for a in ("V", "N", "T", "UV", "W", "rnd", "tri", "card")}
        k["flag"] = np.full(self.n, self.flag)
        return k


def follow(rig, W, default="head"):
    """The bones of a lock, for its cards."""
    W = W if W is not None else default

    def fn(P):
        if isinstance(W, str):
            return rig.one(P, W)
        r = W(P)
        if isinstance(r, dict):
            Q = np.zeros((len(P), NB))
            for b, v in r.items():
                Q[:, BI[b]] += v
            return Q
        return r
    return fn


def along(pts, n):
    """n points at even steps along a line."""
    s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(pts, axis=0), axis=1))])
    u = np.linspace(0, s[-1], n)
    return np.stack([np.interp(u, s, pts[:, i]) for i in range(3)], 1), u / max(s[-1], 1e-9)


def dress(h, rig, name="", per=5, loose=0.35, curls=1, longer=(0.0, 0.20), wide=1.0):
    """Cards over all locks (and curls) of a Hair."""
    C = Cards(rig, seed=len(name) * 7)
    r = C.r
    dflt = h.F.W if isinstance(h.F.W, str) else "head"
    for L in getattr(h, "paths", []):
        W = follow(rig, L["W"], dflt)
        if L["kind"] == "lock":
            p0, n0 = np.asarray(L["pts"], float), np.asarray(L["nor"], float)
            length = float(np.linalg.norm(np.diff(p0, axis=0), axis=1).sum())
            seg = int(np.clip(length / 0.012, 5, 16))
            for j in range(per + (1 if r.rand() < loose else 0)):
                fly = j >= per
                e = r.uniform(*longer) * (1.6 if fly else 1.0)
                pts, u = along(p0, 24)
                nor = np.stack([np.interp(u, np.linspace(0, 1, len(n0)), n0[:, i]) for i in range(3)], 1)
                nor /= np.maximum(np.linalg.norm(nor, axis=1, keepdims=True), 1e-9)
                T = np.gradient(pts, axis=0)
                T /= np.maximum(np.linalg.norm(T, axis=1, keepdims=True), 1e-9)
                sd = np.cross(T, nor)
                prof = np.interp(u, L["u"], L["prof"])
                lat = (j - (per - 1) / 2) / max(per - 1, 1) * 1.15 + r.uniform(-0.12, 0.12) if not fly else r.uniform(-0.8, 0.8)
                lift = L["h"] * (0.88 + 0.14 * r.rand() + 0.12 * (1 - abs(lat))) * (1.0 if not fly else 1.5)
                grow = np.clip(u / r.uniform(0.16, 0.34), 0, 1)                 # it comes out of the skin of the head: no cut-off root to be seen
                grow = grow * grow * (3 - 2 * grow)
                P = pts + sd * (lat * L["w"] * np.maximum(prof, 0.30))[:, None] + nor * ((lift * np.maximum(prof, 0.34) + 0.0010 + 0.0006 * (j % 3)) * grow - 0.0035 * (1 - grow))[:, None]
                if e > 0.01:                                      # beyond the end of the lock
                    d = T[-1] + nor[-1] * r.uniform(-0.15, 0.45 if fly else 0.25) + sd[-1] * r.uniform(-0.3, 0.3)
                    d /= np.linalg.norm(d)
                    x = P[-1] + d * length * e * np.linspace(0.33, 1, 3)[:, None]
                    P, nor = np.concatenate([P, x]), np.concatenate([nor, np.repeat(nor[-1:], 3, 0)])
                Q, v = along(P, seg + 1)
                nn = np.stack([np.interp(v, np.linspace(0, 1, len(nor)), nor[:, i]) for i in range(3)], 1)
                a = math.radians(r.uniform(-24, 24))
                T = np.gradient(Q, axis=0)
                T /= np.maximum(np.linalg.norm(T, axis=1, keepdims=True), 1e-9)
                nn = nn * math.cos(a) + np.cross(T, nn) * math.sin(a)
                half = L["w"] * wide * min(1.0, 3.6 / per) * r.uniform(0.58, 0.85) * (0.8 if fly else 1.0) * np.interp(v, [0, 0.15, 0.7, 1], [0.75, 1.0, 1.0, 0.85])
                C.ribbon(h.w, Q, nn, half, r.choice(LOOSE if fly else STRAIGHT), W, u0=0.02)
        elif L["kind"] == "curl" and curls:
            pts, ctr = np.asarray(L["pts"], float), np.asarray(L["c"], float)
            Q, v = along(pts, max(len(pts), 10))
            out = Q - ctr
            ax = np.asarray(L["axis"], float)
            out = out - (out @ ax)[:, None] * ax
            out /= np.maximum(np.linalg.norm(out, axis=1, keepdims=True), 1e-9)
            C.ribbon(h.w, Q + out * L["r"] * 0.95, out, L["r"] * np.interp(v, [0, 0.2, 0.8, 1], [0.8, 1.25, 1.2, 0.7]), r.choice(STRAIGHT), W, arch=0.5)
    return C


def fuzz(C, h, rig, roots, normals, length, width, W="head", spread=0.6, kinds=FUZZ, lie=0.0, down=0.0, seg=3):
    """Short hairs standing out of a surface: a cloud of curls, a beard, a fleece."""
    r = C.r
    W = follow(rig, W)
    for p, n in zip(roots, normals):
        d = n + r.normal(0, spread, 3) + np.array([0, 0, -down])
        d /= np.linalg.norm(d)
        s = np.cross(d, r.normal(size=3))
        s /= np.linalg.norm(s)
        L = length * r.uniform(0.7, 1.25)
        t = np.linspace(0, 1, seg + 1)[:, None]
        Q = p - n * 0.003 + d * L * t + np.array([0, 0, -1.0]) * L * 0.18 * t * t
        C.ribbon(h.w, Q, np.repeat(np.cross(s, d)[None], seg + 1, 0), width * r.uniform(0.8, 1.2) * 0.5, r.choice(kinds), W, u0=0.10)
    return C


def lighter(k, share, widen):
    """A lower level: fewer cards, each a little wider."""
    ids = np.unique(k["card"])
    r = np.random.RandomState(3)
    keep = np.isin(k["card"], r.choice(ids, max(1, int(len(ids) * share)), replace=False))
    tri = k["tri"][keep]
    V = k["V"].copy()
    m = V[1::3].copy()
    V[0::3], V[2::3] = m + (V[0::3] - m) * widen, m + (V[2::3] - m) * widen
    used = np.unique(tri)
    back = np.full(len(V), -1)
    back[used] = np.arange(len(used))
    return dict({a: k[a][used] for a in ("N", "T", "UV", "W", "rnd", "flag")}, V=V[used], tri=back[tri], card=k["card"][keep])


def main(out, root=None):
    atlas(os.path.join(out, "hair_strands.png"))
    print("HERO strands: hair_strands.png")
