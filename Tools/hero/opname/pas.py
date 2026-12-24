"""The steps in a recording that has been put on his body (lijf.py): when a foot stands, where, and how it goes from one place to the next."""
import glob
import os

import numpy as np

import lijf as L

HEEL, BALL = .040, .074                                           # his shoe, as IslandTred.cpp has it
BRON = os.path.join(L.HERE, "..", "..", "..", "bron")
_cal = {}


def one(n): return sorted(glob.glob(os.path.join(BRON, "**", n), recursive=True))[0]


def stand(path):
    """The picture in which this actor stands straight."""
    k = "S" if "100STYLE" in path else os.path.basename(path).split("_")[0]
    if k not in _cal:
        w = dict(Female1=("Female1_A01_Stand.bvh", 5, 40), S=("Neutral_ID.bvh", 700, 760)).get(k); _cal[k] = None
        if w: p = one(w[0]); _cal[k] = L.upright(L.load(p, L.names(p)), slice(w[1], w[2]))
    return _cal[k]


def tipped(tip, high):
    """The ankle above its flat place with the heel up (tip > 0) or the toes up: (ahead, up)."""
    py, pz = np.where(tip > 0, BALL, -HEEL), np.where(tip > 0, .012, .004); y, z = -py, high - pz; c, s = np.cos(-tip), np.sin(-tip); return py + y * c - z * s, pz + y * s + z * c


class Take:
    """A recording at 120 pictures a second, walking along -y through the middle, with the flat place, the tip and the heading of each foot."""
    def __init__(self, F, name, t0=0., t1=None, fps=120., turn=True):
        path = one(name + ".bvh"); S = L.load(path, L.names(path), int(t0 * 200) * 0, None); a = int(t0 * S["fps"]); b = S["n"] if t1 is None else min(S["n"], int(t1 * S["fps"]) + 1)
        for d in (S["G"], S["P"]):
            for k in d: d[k] = d[k][a:b]
        if "eric" in name:
            for e in "lr": S["G"]["clav_" + e] = S["G"]["chest"].copy()
        S["n"] = b - a; G, hips = L.dress(F, S, stand(path)); n = S["n"]; t = np.arange(0, (n - 1) / S["fps"], 1 / fps); at = t * S["fps"]
        self.G = {k: L.mat(L.unit(L.spline(L.smooth(L.quat(g)), at))) for k, g in G.items()}; self.hips = L.spline(hips, at); self.t = t + a / S["fps"]; self.fps = fps; self.F = F; self.k = S["k"]; self.n = len(t)
        if turn: way = self.hips[-1, :2] - self.hips[0, :2]; self.rotate(-np.degrees(np.arctan2(way[0], -way[1])))
        self.feet()

    def rotate(self, deg):
        T = L.axisturn("z", deg); self.G = {k: T @ g for k, g in self.G.items()}; self.hips = self.hips @ T.T; self.hips[:, :2] -= self.hips[0, :2]

    def feet(self):
        F, r = self.F, self.F.rest; self.ank, self.flat, self.tip, self.yaw = [], [], [], []
        for e in "lr":
            hip = self.hips + np.einsum("nij,j->ni", self.G["pelvis"], r["thigh_" + e] - F.mid); kn = hip + np.einsum("nij,j->ni", self.G["thigh_" + e], r["shin_" + e] - r["thigh_" + e]); an = kn + np.einsum("nij,j->ni", self.G["shin_" + e], r["foot_" + e] - r["shin_" + e])
            fore = np.einsum("nij,j->ni", self.G["foot_" + e], np.array([0, -1., 0])); aside = np.einsum("nij,j->ni", self.G["foot_" + e], np.array([1., 0, 0])); yaw = np.unwrap(np.arctan2(aside[:, 1], aside[:, 0])); d = np.stack([np.sin(yaw), -np.cos(yaw)], 1)       # from the side of the shoe: also with the toes straight down one knows which way it points
            tip = np.arctan2(-fore[:, 2], np.sum(fore[:, :2] * d, 1)); ah, up = tipped(tip, F.ankle)
            flat = an.copy(); flat[:, :2] -= d * ah[:, None]; flat[:, 2] -= up; self.ank.append(an); self.flat.append(flat); self.tip.append(tip); self.yaw.append(yaw)

    def contacts(self, slow=.55, low=.035):
        """[(foot, first, last)] in pictures: the ball or the heel of the shoe lies still on the ground."""
        out = []
        for e in range(2):
            f = self.flat[e]; v = np.linalg.norm(np.gradient(f[:, :2], axis=0), axis=1) * self.fps; pace = max(.4, float(np.median(np.linalg.norm(np.gradient(self.hips[:, :2], axis=0), axis=1)) * self.fps))
            on = (v < max(.35, slow * pace)) & (f[:, 2] < low); i = 0
            while i < len(on):
                if on[i]:
                    j = i
                    while j + 1 < len(on) and on[j + 1]: j += 1
                    if (j - i) / self.fps > .05: out.append((e, i, j))
                    i = j
                i += 1
        return sorted(out, key=lambda c: c[1])


if __name__ == "__main__":
    import sys
    import hero
    F = L.Figure(hero.rig()[0])
    for a in sys.argv[1:]:
        p = a.split(":"); T = Take(F, p[0], float(p[1]) if len(p) > 1 else 0., float(p[2]) if len(p) > 2 else None); v = np.linalg.norm(np.gradient(T.hips[:, :2], axis=0), axis=1) * T.fps
        print(a, f"n {T.n} k {T.k:.3f} v {np.linalg.norm(T.hips[-1,:2]-T.hips[0,:2])/(T.t[-1]-T.t[0]):.2f} child m/s, hips {T.hips[:,2].min():.3f}..{T.hips[:,2].max():.3f}")
        print("   ", "  ".join(f"{'LR'[e]} {T.t[i]:.2f}-{T.t[j]:.2f} z{T.flat[e][i:j+1,2].mean()*100:.1f} slid{np.linalg.norm(T.flat[e][j,:2]-T.flat[e][i,:2])*100:.0f}" for e, i, j in T.contacts()))
