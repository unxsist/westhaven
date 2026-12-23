"""The animals of the sea: each with its own little skeleton, its colours and its swimming.

Metres, real size; they look at -Y like the people, the pivot is the middle of the body. Cetaceans and the seal beat up and down, fish from
side to side, the manta and the turtle fly.
"""
import json
import math
import os

import numpy as np

import geo
from geo import NOISE, capsule, ramp, rot, rx, ry, rz, smax, smin, unit
from paint import Mat, dab, lin

TAU = 2 * math.pi
SIDES = (("l", 1), ("r", -1))


# ================================================================ skeletons
class Critter:
    """Bones that each turn about one joint in the rest pose. All rest frames are the world's: x pitch (+ = nose down), y roll, z yaw."""

    def __init__(self):
        self.names, self.parent, self.J = [], {}, {}
        self.kind, self.k, self.head_k, self.H0 = "sea", 1.0, 1.0, np.zeros(3)

    def bone(self, name, parent, joint):
        self.names.append(name)
        self.parent[name] = parent
        self.J[name] = np.asarray(joint, float)
        return name

    def chain(self, names, cuts, root, z=0.0):
        """A spine from nose to tail; cuts: the joints (y) between one bone and the next; root: index of the middle bone."""
        self.spine, self.cuts = list(names), np.asarray(cuts, float)
        zf = z if callable(z) else (lambda y: z)
        self.bone(names[root], None, (0, 0, 0))
        for i in range(root - 1, -1, -1):
            self.bone(names[i], names[i + 1], (0, cuts[i], zf(cuts[i])))
        for i in range(root + 1, len(names)):
            self.bone(names[i], names[i - 1], (0, cuts[i - 1], zf(cuts[i - 1])))

    @property
    def i(self):
        return {b: n for n, b in enumerate(self.names)}

    def along(self, P, soft=0.5):
        """Weights along the spine. soft: half the width of a joint, as a part of the distance to the next one."""
        y, c = np.asarray(P, float)[:, 1], self.cuts
        W = np.zeros((len(y), len(self.names)))
        gap = np.diff(c).mean() if len(c) > 1 else 0.2
        cum = [geo.ramp(y, q - gap * soft, q + gap * soft) for q in c]
        ix = self.i
        for j, b in enumerate(self.spine):
            a = 1.0 if j == 0 else cum[j - 1]
            W[:, ix[b]] = a - (cum[j] if j < len(c) else 0.0)
        return W / np.maximum(W.sum(1, keepdims=True), 1e-9)

    def limb(self, names, cuts, o, d, soft=0.03, base=None):
        """Weights of a fin: base (the spine's own) at its root, then bone after bone along direction d; cuts: metres from o."""
        ix = self.i
        d = unit(d)

        def w(P):
            P = np.asarray(P, float)
            s = (P - o) @ d
            W = np.zeros((len(P), len(self.names)))
            cum = [geo.ramp(s, c - soft, c + soft) for c in cuts]
            B = self.along(P) if base is None else base(P)
            W += B * (1 - cum[0])[:, None]
            for j, b in enumerate(names):
                W[:, ix[b]] += cum[j] - (cum[j + 1] if j + 1 < len(names) else 0.0)
            return W
        return w

    def one(self, P, name):
        W = np.zeros((len(P), len(self.names)))
        W[:, self.i[name]] = 1
        return W

    weights = along

    def pose(self, turn, pos=(0, 0, 0)):
        """turn: {bone: (pitch, roll, yaw) degrees or a matrix}. Returns (bones, 3, 4)."""
        M, ix = np.zeros((len(self.names), 3, 4)), self.i
        for b in self.names:
            t = turn.get(b)
            R_ = np.eye(3) if t is None else np.asarray(t) if np.shape(t) == (3, 3) else rz(t[2]) @ rx(t[0]) @ ry(t[1])
            p, j = self.parent[b], self.J[b]
            if p is None:
                M[ix[b], :, :3], M[ix[b], :, 3] = R_, j - R_ @ j + np.asarray(pos, float)
            else:
                A = M[ix[p]]
                Rn = A[:, :3] @ R_
                M[ix[b], :, :3], M[ix[b], :, 3] = Rn, A[:, :3] @ j + A[:, 3] - Rn @ j
        return M


# ================================================================ shapes
class Loft:
    """A body as rings along y: rows of (y, half width, half height, middle height), smoothed."""

    def __init__(self, rows, n=140, smooth=3):
        t = np.asarray(rows, float)
        self.y = np.linspace(t[0, 0], t[-1, 0], n)
        tab = [np.interp(self.y, t[:, 0], t[:, i]) for i in (1, 2, 3)]
        for _ in range(smooth):
            for a in tab:
                a[1:-1] = 0.25 * a[:-2] + 0.5 * a[1:-1] + 0.25 * a[2:]
        self.a, self.b, self.c = tab
        s = np.maximum(np.abs(np.gradient(self.a, self.y)), np.abs(np.gradient(self.b, self.y)))
        self.s = 1 / np.sqrt(1 + np.minimum(s, 2.5) ** 2)

    def at(self, y):
        return [np.interp(y, self.y, q).astype(np.float32) for q in (self.a, self.b, self.c)]

    def __call__(self, P, grow=0.0):
        y = P[:, 1]
        a, b, c = self.at(y)
        a, b = a + grow, b + grow
        x, z = P[:, 0] / a, (P[:, 2] - c) / b
        k0 = np.sqrt(x * x + z * z)
        k1 = np.sqrt((x / a) ** 2 + (z / b) ** 2)
        d = np.where(k0 < 1e-4, -np.minimum(a, b), k0 * (k0 - 1) / np.maximum(k1, 1e-6)) * np.interp(y, self.y, self.s)
        e = np.maximum(self.y[0] - grow - y, y - self.y[-1] - grow)
        return np.where(e > 0, np.hypot(np.maximum(d, 0), e), np.maximum(d, e)).astype(np.float32)

    def skin(self, y, ang, lift=0.0):
        """A point on the surface: angle from straight up (degrees), to the left positive."""
        a, b, c = self.at(y)
        t = math.radians(ang)
        n = unit((math.sin(t) / a, 0, math.cos(t) / b))
        return np.array([a * math.sin(t), y, c + b * math.cos(t)]) + n * lift, n


def foil(P, o, span, chord, S, lead, trail, thick, least=0.004, tipk=0.35, round_=0.006):
    """A fin: from o along `span` (length S); its front and back edge (along `chord`) as tables over the span."""
    span, chord = unit(span), unit(chord)
    chord = unit(chord - span * (chord @ span))
    nrm = np.cross(span, chord)
    q = P - np.float32(o)
    s, c, n = q @ np.float32(span), q @ np.float32(chord), q @ np.float32(nrm)
    t = np.clip(s / S, 0, 1)
    u = np.linspace(0, 1, len(lead))
    L, T = np.interp(t, u, lead), np.interp(t, u, trail)
    v = np.clip((c - L) / np.maximum(T - L, 1e-5), 0, 1)
    h = np.maximum(thick * (1 + (tipk - 1) * t) * 2.1 * np.sqrt(v) * (1 - v) ** 0.9 * 1.0, least * (1 - 0.35 * t))
    e = np.maximum(np.maximum(L - c, c - T), np.maximum(s - S, -s - S * 0.2))
    return smax(np.abs(n) - h, e, round_).astype(np.float32)


def curve(pts, n=24):
    """A table over the span, smooth through a few values."""
    pts = np.asarray(pts, float)
    x = np.linspace(0, 1, len(pts)) if pts.ndim == 1 else pts[:, 0]
    y = pts if pts.ndim == 1 else pts[:, 1]
    u = np.linspace(0, 1, n)
    v = np.interp(u, x, y)
    for _ in range(2):
        v[1:-1] = 0.25 * v[:-2] + 0.5 * v[1:-1] + 0.25 * v[2:]
    return v


def worley(P, f, seed=0):
    """Cells: (distance to the edge of the cell 0..1, a number per cell)."""
    out, cid = np.zeros(len(P), np.float32), np.zeros(len(P), np.float32)
    off = np.array([(a, b, c) for a in (-1, 0, 1) for b in (-1, 0, 1) for c in (-1, 0, 1)], np.int64)
    for k in range(0, len(P), 60000):
        q = P[k:k + 60000].astype(np.float32) * f
        g = np.floor(q).astype(np.int64)
        n = g[:, None] + off[None]
        h = (n[..., 0] * 73856093 ^ n[..., 1] * 19349663 ^ n[..., 2] * 83492791 ^ (seed * 7919)) & 0x7FFFFFFF
        r = np.stack([(h % 1009) / 1009.0, (h // 1009 % 1013) / 1013.0, (h // 1022117 % 1019) / 1019.0], 2)
        d = np.linalg.norm(n + 0.5 + 0.8 * (r - 0.5) - q[:, None], axis=2)
        i = np.argsort(d, 1)[:, :2]
        a = np.take_along_axis(d, i, 1)
        out[k:k + 60000] = a[:, 1] - a[:, 0]
        cid[k:k + 60000] = np.take_along_axis(r[..., 0], i[:, :1], 1)[:, 0]
    return out, cid


def dots(P, f, seed=0):
    """Round spots, scattered: (distance to the middle of the nearest one in cells, a number per spot)."""
    out, cid = np.full(len(P), 9, np.float32), np.zeros(len(P), np.float32)
    for k in range(0, len(P), 60000):
        q = P[k:k + 60000].astype(np.float32) * f
        g = np.floor(q).astype(np.int64)
        for off in np.ndindex(3, 3, 3):
            n = g + np.array(off) - 1
            h = (n[:, 0] * 73856093 ^ n[:, 1] * 19349663 ^ n[:, 2] * 83492791 ^ (seed * 7919)) & 0x7FFFFFFF
            c = n + 0.5 + 0.7 * (np.stack([(h % 1009) / 1009.0, (h // 1009 % 1013) / 1013.0, (h // 1022117 % 1019) / 1019.0], 1) - 0.5)
            d = np.linalg.norm(c - q, axis=1)
            m = d < out[k:k + 60000]
            out[k:k + 60000][m] = d[m]
            cid[k:k + 60000][m] = ((h // 31) % 997)[m] / 997.0
    return out, cid


def mixc(o, rgb, k):
    """Paints a colour (sRGB) over the texels with weight k."""
    k = np.clip(np.asarray(k, np.float32), 0, 1)
    o["rgb"][:] = o["rgb"] * (1 - k[:, None]) + lin(rgb) * k[:, None]


def ball(c, r, seg=20, rings=12):
    u, v = np.meshgrid(np.linspace(0, TAU, seg + 1)[:-1], np.linspace(0.02, math.pi - 0.02, rings))
    V = np.stack([np.sin(v) * np.cos(u), np.sin(v) * np.sin(u), np.cos(v)], 2).reshape(-1, 3)
    i = np.arange(seg * rings).reshape(rings, seg)
    j = np.roll(i, -1, 1)
    Q = np.stack([i[:-1].ravel(), i[1:].ravel(), j[1:].ravel(), j[:-1].ravel()], 1)
    return c + V * r, Q


def eye(A, c, look, r, W, iris=(0.16, 0.09, 0.05), white=None, pupil=0.62, irisr=1.02, density=3.0):
    """A shiny eye with the light of the sky in it. look: where it looks; W: weights of the vertices."""
    V, Q = ball(np.asarray(c, float), r)
    l = unit(look)
    up = unit(np.array([0, 0, 1.0]) - l * l[2])
    sd = np.cross(up, l)
    c32 = np.float32(c)

    def det(P, N, o):
        d = (P - c32) / r
        a = np.arccos(np.clip(d @ np.float32(l), -1, 1))
        o["rgb"][:] = lin(white) if white is not None else lin((0.03, 0.025, 0.025))
        x, y = d @ np.float32(sd), d @ np.float32(up)
        k = np.clip((irisr - a) / 0.05, 0, 1)
        col = lin(iris) * (0.55 + 0.9 * ramp(-y, -0.4, 0.8))[:, None]
        o["rgb"][:] = o["rgb"] * (1 - k[:, None]) + col * k[:, None]
        mixc(o, (0.012, 0.012, 0.015), np.clip((pupil - a) / 0.05, 0, 1))
        mixc(o, (1, 1, 1), np.clip((0.23 - np.hypot(x + 0.26, y - 0.34)) / 0.05, 0, 1))
        mixc(o, (0.75, 0.85, 0.95), 0.7 * np.clip((0.11 - np.hypot(x - 0.28, y + 0.30)) / 0.05, 0, 1))
        o["rough"][:] = 0.05
    A.skin(V, Q, W(V), Mat((1, 1, 1), 0.05, detail=det, grain=0.0, wash=0.0), density=density)


def both(fn):
    for e, s in SIDES:
        fn(e, s)


# ================================================================ the dolphin
def dolphin(A):
    C = Critter()
    names = ["head", "neck", "mid", "s1", "s2", "s3", "s4", "fluke"]
    C.chain(names, [-0.92, -0.62, 0.10, 0.38, 0.62, 0.84, 1.05], 2)
    C.bone("jaw", "head", (0, -0.885, -0.050))
    both(lambda e, s: (C.bone("fin1_" + e, "mid" if 0 else "neck", (s * 0.135, -0.60, -0.10)), C.bone("fin2_" + e, "fin1_" + e, (s * 0.25, -0.53, -0.17))))
    L = Loft([(-1.225, .034, .027, -.054), (-1.205, .050, .042, -.053), (-1.15, .060, .053, -.049), (-1.09, .070, .064, -.040), (-1.05, .090, .090, -.020), (-1.00, .118, .122, .002), (-0.93, .140, .150, .012), (-0.80, .162, .178, .012), (-0.55, .196, .214, .002),
              (-0.25, .210, .232, -.004), (0.05, .196, .220, .000), (0.35, .156, .182, .010), (0.65, .100, .128, .016), (0.90, .056, .088, .016), (1.08, .034, .056, .012), (1.22, .020, .026, .010)], smooth=2)
    zm = lambda y: np.interp(y, [-1.31, -1.16, -1.05, -0.97, -0.90], [-.054, -.056, -.052, -.034, -.004]).astype(np.float32)  # noqa: E731
    PINK = (0.90, 0.60, 0.58)

    def paint(P, N, o):
        x, y, z = P[:, 0], P[:, 1], P[:, 2]
        a, b, c = L.at(np.clip(y, -1.3, 1.2))
        h = (z - c) / b                                              # -1 belly .. 1 back
        n = NOISE.fbm(P * np.float32(2.2), 2)
        # a dark cape over the back, light flanks, a pale belly
        edge = 0.34 - 0.24 * np.exp(-((y + 0.05) / 0.42) ** 2) + 0.20 * ramp(y, 0.3, 0.9) + 0.06 * n
        cape = ramp(h, edge - 0.20, edge + 0.22)
        belly = 1 - ramp(h, -0.62 + 0.05 * n, -0.16 + 0.10 * n)
        tail = ramp(y, 0.82, 1.1)
        o["rgb"][:] = lin((0.47, 0.57, 0.65))
        mixc(o, (0.22, 0.31, 0.40), cape)
        mixc(o, (0.93, 0.93, 0.91), belly * (1 - tail))
        mixc(o, (0.23, 0.31, 0.39), tail * 0.85)
        mixc(o, (0.27, 0.36, 0.44), ramp(L(P), 0.010, 0.050) * (y < -0.1) * (z < -0.05))
        # the beak: a paler tip below, a stripe from the eye to the fin
        mixc(o, (0.91, 0.92, 0.91), ramp(-y, 0.90, 0.99) * ramp(zm(y) + 0.004 - z, 0.0, 0.008))
        d = np.abs(z - np.interp(y, [-1.0, -0.6], [-.004, -.075]))
        mixc(o, (0.25, 0.34, 0.42), 0.55 * np.exp(-(d / 0.016) ** 2) * ramp(y, -1.02, -0.94) * (1 - ramp(y, -0.70, -0.58)) * (np.abs(N[:, 0]) > 0.4))
        # inside the mouth, the line of the smile
        ins = (y < -0.925) & (np.abs(z - zm(y)) < 0.006) & (np.abs(N[:, 2]) > 0.75)
        mixc(o, PINK, ins)
        mixc(o, (0.12, 0.16, 0.20), 0.8 * np.exp(-((z - zm(y)) / 0.0045) ** 2) * (y < -0.905) * ~ins)
        mixc(o, (0.06, 0.07, 0.09), np.clip((0.018 - np.hypot(x / 1.6, (y + 0.80) * 1.4)) / 0.004, 0, 1) * (N[:, 2] > 0.5))             # blowhole
        mixc(o, (0.19, 0.26, 0.33), 0.75 * np.clip((0.040 - np.hypot(y + 0.965, (z - 0.004) * 1.15)) / 0.016, 0, 1) * (np.abs(x) > 0.05))     # round the eye
        o["rough"][:] = 0.24 + 0.08 * n
    m = Mat((1, 1, 1), 0.25, detail=paint, grain=0.02, wash=0.5)
    F = geo.Field()
    F.add(L, (-0.25, -1.32, -0.26), (0.25, 1.25, 0.26), m, tag="body")
    F.add(lambda P: np.maximum(np.maximum(P[:, 2] - zm(P[:, 1]), P[:, 1] + 0.912), -1.0), (-0.2, -1.36, -0.3), (0.2, -0.90, 0.02), cut=True, k=0.004, tag="mouth")
    F.add(lambda P: foil(P, (0, -0.02, 0.185), (0, 0.10, 1.0), (0, 1.0, 0), 0.265, curve([-0.10, -0.02, 0.055, 0.12, 0.175, 0.225]), curve([0.225, 0.165, 0.160, 0.175, 0.205, 0.245]), 0.028, least=0.007), (-0.05, -0.2, 0.14), (0.05, 0.42, 0.48), m,
          k=0.05, tag="dorsal")
    fw = {}
    for e, s in SIDES:
        o_, sp = np.array([s * 0.125, -0.60, -0.095]), np.array([s * 0.72, 0.34, -0.52])
        fw[e] = C.limb(["fin1_" + e, "fin2_" + e], [0.030, 0.20], o_, sp, soft=0.055)
        F.add(lambda P, o_=o_, sp=sp: foil(P, o_, sp, (0, 1.0, 0.12), 0.385, curve([-0.085, -0.075, -0.050, 0.005, 0.070]), curve([0.075, 0.075, 0.085, 0.100, 0.105]), 0.022, least=0.007), np.minimum(o_, o_ + unit(sp) * 0.40) - 0.14,
              np.maximum(o_, o_ + unit(sp) * 0.40) + 0.14, m, k=0.035, tag="pec_" + e, W=fw[e])
        F.add(lambda P, s=s: foil(P, (0, 1.12, 0.010), (s, 0, 0), (0, 1.0, 0), 0.345, curve([-0.16, -0.095, -0.015, 0.055, 0.115, 0.165]), curve([0.115, 0.160, 0.165, 0.165, 0.170, 0.185]), 0.020, least=0.007), (min(0, s * 0.36), 0.93, -0.05),
              (max(0, s * 0.36), 1.34, 0.07), m, k=0.035, tag="fluke")

    def wb(P):
        W = C.along(P)
        for e, s in SIDES:
            P = np.asarray(P, float)
            g = (P[:, 0] * s > 0.05) & (P[:, 2] < -0.03) & (np.abs(P[:, 1] + 0.45) < 0.3)
            if g.any():
                q = ramp(L(P[g].astype(np.float32)), 0.003, 0.035)[:, None]               # only what stands out of the body is fin
                W[g] = W[g] * (1 - q) + fw[e](P[g]) * q
        return W
    A.sculpt(F, 0.0105, 8200, weights=wb, keep=0.02)
    G = geo.Field()
    G.add(lambda P: smax(smax(L(P, -0.0004 - 0.0070 * ramp(P[:, 1], -0.914, -0.895)), P[:, 2] - zm(P[:, 1]) + 0.0022, 0.003), P[:, 1] + 0.840, 0.01), (-0.16, -1.25, -0.16), (0.16, -0.82, 0.02), m, tag="jaw")
    G.add(lambda P: geo.ellipsoid(P, (0, -1.07, -0.0570), (0.034, 0.105, 0.009)), (-0.04, -1.18, -0.07), (0.04, -0.96, -0.04), Mat((0.86, 0.48, 0.48), 0.3, grain=0.0), tag="tongue")

    def wj(P):
        t = ramp(np.asarray(P)[:, 1], -0.94, -0.87)[:, None]
        return C.one(P, "jaw") * (1 - t) + C.along(P) * t
    A.sculpt(G, 0.0065, 1500, weights=wj, keep=0.05)
    for e, s in SIDES:
        p, n = L.skin(-0.965, s * 90, -0.0105)
        eye(A, p, (s * 0.92, -0.39, 0.05), 0.0250, C.along, iris=(0.30, 0.17, 0.09), density=4.0)
    chain = names[1:][1:]

    def swim(t, n=36, amp=1.0):
        p = t / n
        T = {"mid": (3.0 * amp * math.sin(TAU * (p + 0.02)), 0, 0), "neck": (-3.0 * amp * math.sin(TAU * (p - 0.02)), 0, 0), "head": (-2.2 * amp * math.sin(TAU * (p - 0.02)), 0, 0)}
        for i, (b, a) in enumerate(zip(("s1", "s2", "s3", "s4", "fluke"), (4.0, 6.0, 8.5, 10.0, 17.0))):
            T[b] = (-a * amp * math.sin(TAU * (p - 0.07 * (i + 1) - 0.03)), 0, 0)
        for e, s in SIDES:
            T["fin1_" + e] = (4 * math.sin(TAU * (p + 0.1)), s * (6 + 5 * math.sin(TAU * (p + 0.15))), 0)
            T["fin2_" + e] = (0, s * 4 * math.sin(TAU * (p + 0.05)), 0)
        return C.pose(T, (0, 0, 0.028 * amp * math.sin(TAU * (p + 0.27))))

    def jump(t, n=44):
        """Through the air: the body bends up, then over, then straight into the water. Frame 0 leaves the water, the last one enters."""
        p = t / (n - 1)
        b = geo.sm(np.clip(p / 0.16, 0, 1)) * (1 - 0.0) * np.interp(p, [0, 0.12, 0.45, 0.75, 1.0], [-0.9, -0.3, 1.0, 1.0, 0.35])
        w = math.sin(TAU * p * 2.0) * (1 - p) * 0.8
        T = {"mid": (0, 5 * math.sin(math.pi * p), 0), "neck": (8 * b, 0, 0), "head": (7 * b, 0, 0), "jaw": (9 * math.sin(math.pi * np.clip(p * 1.2, 0, 1)), 0, 0)}
        for q, a, u in zip(("s1", "s2", "s3", "s4", "fluke"), (9, 11, 11, 9, 14), (1, 1.3, 1.6, 1.8, 2.4)):
            T[q] = (-a * b - 3.2 * u * w, 0, 0)
        for e, s in SIDES:
            T["fin1_" + e] = (0, -s * 16 * math.sin(math.pi * p), s * -6)
        return C.pose(T)

    def nod(t, n=72):
        """Upright with the head out of the water: nods, chatters and paddles with the tail. The water is at `water` above the pivot."""
        p = t / n
        q = math.sin(TAU * 3 * p)
        T = {"mid": np.asarray(rx(-62 + 3 * math.sin(TAU * p)) @ ry(4 * math.sin(TAU * p))), "neck": (8 + 7 * q, 0, 4 * math.sin(TAU * p)), "head": (24 + 13 * q, 5 * math.sin(TAU * p), 6 * math.sin(TAU * p)), "jaw": (6 + 11 * max(math.sin(TAU * 6 * p), 0), 0, 0)}
        for i, (b, a) in enumerate(zip(("s1", "s2", "s3", "s4", "fluke"), (5, 7, 8, 8, 16))):
            T[b] = (6 * (i < 3) - a * math.sin(TAU * (2 * p - 0.09 * i)), 0, 0)
        for e, s in SIDES:
            T["fin1_" + e] = (0, -s * (14 + 12 * math.sin(TAU * 3 * p + 0.6)), 0)
        return C.pose(T, (0, 0, 0.035 * math.sin(TAU * (2 * p))))
    del chain
    return C, [("swim", 36, True, 3.0, swim), ("jump", 44, False, 5.0, jump), ("nod", 72, True, 0.0, nod)], dict(water=0.55, length=2.6)


# ================================================================ the humpback
def whale(A):
    C = Critter()
    names = ["head", "neck", "mid", "s1", "s2", "s3", "s4", "fluke"]
    C.chain(names, [-3.7, -2.0, 0.9, 2.4, 3.6, 4.7, 5.7], 2)
    both(lambda e, s: (C.bone("fin1_" + e, "neck", (s * 1.15, -2.55, -0.62)), C.bone("fin2_" + e, "fin1_" + e, (s * 2.05, -2.15, -1.05)), C.bone("fin3_" + e, "fin2_" + e, (s * 3.05, -1.65, -1.45))))
    L = Loft([(-6.45, .30, .16, -.10), (-6.30, .58, .34, -.14), (-5.9, .88, .58, -.20), (-5.2, 1.12, .86, -.24), (-4.3, 1.28, 1.13, -.22), (-3.2, 1.38, 1.32, -.14), (-2.0, 1.40, 1.38, -.04), (-0.7, 1.32, 1.32, .02), (0.6, 1.14, 1.16, .05), (1.9, .88, .93, .08),
              (3.1, .60, .70, .10), (4.2, .37, .50, .10), (5.0, .23, .34, .09), (5.7, .13, .20, .06), (6.15, .08, .09, .04)], smooth=3)
    lip = lambda y: np.interp(y, [-6.5, -6.2, -5.4, -4.6, -4.1, -3.85], [-.06, -.02, .06, .10, -.02, -.30]).astype(np.float32)  # noqa: E731
    DARK, PALE = (0.155, 0.200, 0.262), (0.88, 0.89, 0.88)

    def groove(P):
        """The folds of the throat: 1 in the valley."""
        a, b, c = L.at(P[:, 1])
        t = np.degrees(np.arctan2(P[:, 0] / a, -(P[:, 2] - c) / b))
        g = 0.5 + 0.5 * np.cos(np.radians(t) * 26)
        on = (1 - ramp(np.abs(t), 56, 70)) * (1 - ramp(P[:, 1], -0.9, 0.4)) * ramp(P[:, 1], -6.35, -6.0)
        return (g ** 3 * on).astype(np.float32), on

    def paint(P, N, o):
        x, y, z = P[:, 0], P[:, 1], P[:, 2]
        a, b, c = L.at(np.clip(y, -6.4, 6.1))
        h = (z - c) / b
        n, n2 = NOISE.fbm(P * np.float32(0.9), 3), NOISE.fbm(P * np.float32(5.0), 2)
        pec = np.abs(x) > 1.45
        o["rgb"][:] = lin(DARK)
        o["rgb"] *= (1 + 0.35 * n2)[:, None]
        mixc(o, (0.25, 0.31, 0.39), 0.55 * ramp(n, 0.0, 0.5))
        mixc(o, (0.34, 0.41, 0.48), 0.7 * np.clip((0.26 - np.hypot(y + 3.95, (z + 0.30) * 1.2)) / 0.16, 0, 1) * (np.abs(x) > 0.8))                # round the eye
        belly = (1 - ramp(h, -0.72 + 0.30 * n, -0.42 + 0.30 * n)) * ~pec * (1 - ramp(y, 2.4, 4.2))
        mixc(o, PALE, belly * 0.95)
        under = ramp(-N[:, 2], -0.2, 0.35)
        mixc(o, PALE, pec * ramp(under + 0.45 * n, 0.25, 0.55))
        mixc(o, (0.80, 0.82, 0.82), (y > 5.3) * ramp(-N[:, 2] + 0.5 * n, 0.35, 0.65) * 0.9)
        g, _ = groove(P)
        o["rgb"] *= (1 - 0.55 * g)[:, None]
        # the mouth, a long line that curls down before the eye
        mixc(o, (0.03, 0.035, 0.045), 0.95 * np.exp(-((z - lip(y)) / 0.042) ** 2) * (y < -3.85) * (np.abs(x) > 0.12))
        # barnacles and old scratches
        w, cid = worley(P, 5.0, 3)
        spot = (cid > 0.93) * ramp(w, 0.15, 0.5) * ((y < -4.9) | pec | (y > 5.6))
        mixc(o, (0.72, 0.72, 0.68), 0.8 * spot)
        o["rough"][:] = 0.34 + 0.12 * n2
    m = Mat((1, 1, 1), 0.35, detail=paint, grain=0.02, wash=0.6, bump=lambda P: -0.030 * groove(P)[0] + 0.004 * NOISE.fbm(P * np.float32(6), 2))
    F = geo.Field()
    F.add(lambda P: L(P) + 0.020 * groove(P)[0], (-1.5, -6.5, -1.6), (1.5, 6.3, 1.5), m, tag="body")
    # the splash guard before the blowhole, the small fin on its hump
    F.add(lambda P: geo.ellipsoid(P, (0, -4.25, 0.80), (0.20, 0.42, 0.16)), (-0.25, -4.7, 0.6), (0.25, -3.8, 1.0), m, k=0.20, tag="blow")
    F.add(lambda P: geo.ellipsoid(P, (0, 1.75, 0.90), (0.22, 0.75, 0.20)), (-0.3, 0.9, 0.6), (0.3, 2.6, 1.2), m, k=0.30, tag="hump")
    F.add(lambda P: foil(P, (0, 1.75, 0.95), (0, 0.45, 1.0), (0, 1.0, 0), 0.42, curve([-0.30, -0.12, 0.05, 0.20]), curve([0.42, 0.30, 0.25, 0.30]), 0.085, least=0.03, round_=0.02), (-0.15, 1.2, 0.75), (0.15, 2.6, 1.5), m, k=0.12, tag="dorsal")
    r = np.random.RandomState(4)
    for i in range(34):                                                  # knobs on the head
        y = r.uniform(-6.15, -4.6)
        s = 1 if i % 2 else -1
        if i < 14:
            p, n = L.skin(y, r.uniform(-28, 28), 0.0)
        elif i < 24:
            a, b, c = L.at(y)
            z = float(lip(y)) + 0.16
            p = np.array([s * a * math.sqrt(max(0.05, 1 - ((z - c) / b) ** 2)), y, z])
        else:
            a, b, c = L.at(y)
            z = float(lip(y)) - 0.15
            p = np.array([s * a * math.sqrt(max(0.05, 1 - ((z - c) / b) ** 2)), y, z])
        q = r.uniform(0.050, 0.078)
        F.add(lambda P, p=p, q=q: geo.sphere(P, p, q), p - q, p + q, m, k=0.05, tag="knob")
    fw = {}
    for e, s in SIDES:
        o_, sp = np.array([s * 1.10, -2.62, -0.62]), np.array([s * 0.86, 0.40, -0.40])
        fw[e] = C.limb(["fin1_" + e, "fin2_" + e, "fin3_" + e], [0.15, 1.15, 2.35], o_, sp, soft=0.45)
        wob = np.array([0.0, 0.035, 0.0, 0.05, 0.0, 0.05, 0.0, 0.045, 0.0, 0.04, 0.0, 0.03, 0.0, 0.02, 0.0])
        ld = np.interp(np.linspace(0, 1, 60), np.linspace(0, 1, 7), [-0.46, -0.46, -0.45, -0.40, -0.32, -0.16, 0.16]) - np.interp(np.linspace(0, 1, 60), np.linspace(0, 1, 15), wob) * 1.5
        F.add(lambda P, o_=o_, sp=sp, ld=ld: foil(P, o_, sp, (0, 1.0, 0.25), 3.85, ld, curve([0.42, 0.44, 0.46, 0.44, 0.42, 0.38, 0.28], 60), 0.135, least=0.034, round_=0.03), np.minimum(o_, o_ + unit(sp) * 3.95) - 0.6,
              np.maximum(o_, o_ + unit(sp) * 3.95) + 0.6, m, k=0.16, tag="pec")
        F.add(lambda P, s=s: foil(P, (0, 5.75, 0.045), (s, 0, 0), (0, 1.0, 0), 2.05, curve([-0.62, -0.42, -0.12, 0.18, 0.42, 0.66]), curve([0.42, 0.62, 0.68, 0.64, 0.62, 0.76]), 0.10, least=0.034, round_=0.03), (min(0, s * 2.1), 5.0, -0.2),
              (max(0, s * 2.1), 6.65, 0.3), m, k=0.16, tag="fluke")

    def wb(P):
        P = np.asarray(P)
        W = C.along(P)
        for e, s in SIDES:
            d = (P - [s * 1.10, -2.62, -0.62]) @ unit([s * 0.86, 0.40, -0.40])
            g = (P[:, 0] * s > 0.7) & (d > -0.3) & (P[:, 1] > -3.4) & (P[:, 1] < 0.2) & (P[:, 2] < -0.3)
            if g.any():
                q = ramp(L(P[g].astype(np.float32)), 0.02, 0.22)[:, None]
                W[g] = W[g] * (1 - q) + fw[e](P[g]) * q
        return W
    A.sculpt(F, 0.046, 13500, weights=wb, keep=0.02)
    for e, s in SIDES:
        a, b, c = L.at(-3.95)
        z = -0.30
        p = np.array([s * a * math.sqrt(1 - ((z - c) / b) ** 2) - s * 0.035, -3.95, z])
        eye(A, p, (s * 0.95, -0.30, 0.02), 0.105, C.along, iris=(0.28, 0.17, 0.10), density=3.0)

    def swim(t, n=150):
        p = t / n
        T = {"mid": (2.2 * math.sin(TAU * p), 1.6 * math.sin(TAU * (p + 0.3)), 0), "neck": (-2.0 * math.sin(TAU * (p - 0.04)), 0, 0), "head": (-1.6 * math.sin(TAU * (p - 0.04)), 0, 0)}
        for i, (b, a) in enumerate(zip(("s1", "s2", "s3", "s4", "fluke"), (3.2, 4.6, 6.0, 7.5, 15.0))):
            T[b] = (-a * math.sin(TAU * (p - 0.075 * (i + 1) - 0.02)), 0, 0)
        for e, s in SIDES:
            T["fin1_" + e] = (3 * math.sin(TAU * (p + 0.1)), s * (2 + 11 * math.sin(TAU * (p + 0.12))), s * 3 * math.sin(TAU * p))
            T["fin2_" + e] = (0, s * 8 * math.sin(TAU * (p + 0.02)), 0)
            T["fin3_" + e] = (0, s * 10 * math.sin(TAU * (p - 0.08)), 0)
        return C.pose(T, (0, 0, 0.16 * math.sin(TAU * (p + 0.27))))
    return C, [("swim", 150, True, 1.7, swim)], dict(length=13.0)


# ================================================================ the turtle
def turtle(A):
    C = Critter()
    C.spine, C.cuts = ["body"], np.array([])
    C.bone("body", None, (0, 0, 0))
    C.bone("neck", "body", (0, -0.36, -0.015))
    C.bone("head", "neck", (0, -0.46, 0.005))
    for e, s in SIDES:
        C.bone("fl1_" + e, "body", (s * 0.235, -0.285, -0.035))
        C.bone("fl2_" + e, "fl1_" + e, (s * 0.42, -0.24, -0.04))
        C.bone("fl3_" + e, "fl2_" + e, (s * 0.60, -0.15, -0.045))
        C.bone("bk_" + e, "body", (s * 0.17, 0.345, -0.045))
    solid = lambda b: (lambda P: C.one(P, b))  # noqa: E731
    C.weights = solid("body")

    oy = np.linspace(-0.475, 0.505, 80)
    ow = np.interp(oy, [-0.475, -0.455, -0.40, -0.28, -0.10, 0.08, 0.25, 0.38, 0.47, 0.505], [0.0, 0.09, 0.185, 0.285, 0.340, 0.335, 0.272, 0.175, 0.065, 0.0])
    for _ in range(14):
        ow[1:-1] = 0.25 * ow[:-2] + 0.5 * ow[1:-1] + 0.25 * ow[2:]

    def rim(P):
        """The outline of the shell from above: < 0 inside."""
        x, y = P[:, 0], P[:, 1]
        w = np.interp(y, oy, ow).astype(np.float32)
        return np.abs(x) - w, w

    cen = [(0, -0.345), (0, -0.195), (0, -0.030), (0, 0.140), (0, 0.300)] + [(s * a, b) for s in (1, -1) for a, b in ((0.165, -0.265), (0.205, -0.085), (0.190, 0.100), (0.130, 0.265))]
    ring_ = [(s * 1.04 * float(rim(np.array([[0, y, 0]], np.float32))[1][0]), y) for s in (1, -1) for y in (-0.38, -0.27, -0.15, -0.03, 0.09, 0.20, 0.31, 0.41)] + [(0, 0.50), (0, -0.475)]
    ctr = np.array(cen + ring_, np.float32)

    def scute(P):
        q = P[:, :2]
        d = np.stack([np.hypot((q[:, 0] - c[0]), (q[:, 1] - c[1]) * 1.0) for c in ctr], 1)
        i = np.argsort(d, 1)[:, :2]
        a = np.take_along_axis(d, i, 1)
        return a[:, 1] - a[:, 0], i[:, 0], a[:, 0]

    def shellp(P, N, o):
        e, i, r_ = scute(P)
        c = ctr[i]
        th = np.arctan2(P[:, 0] - c[:, 0], P[:, 1] - c[:, 1] - 0.03)
        n = NOISE.fbm(P * np.float32(14), 2)
        ray = 0.5 + 0.5 * np.sin(th * 11 + i * 1.7 + 2.0 * n)
        o["rgb"][:] = lin((0.36, 0.24, 0.11))
        mixc(o, (0.66, 0.50, 0.20), 0.85 * ray ** 2 * ramp(r_, 0.015, 0.09))
        mixc(o, (0.20, 0.13, 0.07), 0.55 * ramp(n, 0.05, 0.4))
        mixc(o, (0.80, 0.72, 0.46), 1 - ramp(e, 0.004, 0.011))
        bot = ramp(-N[:, 2], 0.0, 0.4)
        mixc(o, (0.93, 0.86, 0.62), bot)
        o["rgb"] *= (1 - 0.25 * bot * np.exp(-(((np.abs(P[:, 1] * 6.5) + 0.3) % 1.0 - 0.5) / 0.035) ** 2) * (np.abs(P[:, 0]) < 0.2))[:, None]
        o["rough"][:] = 0.30 + 0.1 * n
    shell = Mat((1, 1, 1), 0.3, detail=shellp, grain=0.02, wash=0.8, bump=lambda P: 0.0045 * ramp(scute(P)[0], 0.0, 0.020) * (P[:, 2] > -0.03))

    def skinp(P, N, o):
        w, cid = worley(P, 34.0, 1)
        o["rgb"][:] = lin((0.35, 0.40, 0.20))
        mixc(o, (0.22, 0.23, 0.12), 0.8 * (cid > 0.45))
        mixc(o, (0.88, 0.84, 0.58), 1 - ramp(w, 0.05, 0.16))
        mixc(o, (0.90, 0.86, 0.64), ramp(-N[:, 2], 0.15, 0.6))
        y, z = P[:, 1], P[:, 2]
        # the mouth, a gentle smile
        zz = 0.000 + 0.020 * ramp(y, -0.60, -0.535) - 0.004
        mixc(o, (0.16, 0.15, 0.09), np.exp(-((z - zz) / 0.0025) ** 2) * (y < -0.535))
    hide = Mat((1, 1, 1), 0.5, detail=skinp, grain=0.02, wash=0.8, bump=lambda P: 0.0012 * ramp(worley(P, 34.0, 1)[0], 0.0, 0.16))
    F = geo.Field()

    def carapace(P):
        d, w = rim(P)
        t = np.clip(np.abs(P[:, 0]) / np.maximum(w, 1e-4), 0, 1)
        yy = np.clip((P[:, 1] + 0.02) / 0.50, -1, 1)
        top = 0.195 * np.clip(1 - t ** 2.0, 0, 1) ** 0.66 * np.clip(1 - np.abs(yy + 0.10 * (1 - yy * yy)) ** 2.3, 0, 1) ** 0.62 - 0.022
        low = -0.075 * np.sqrt(np.clip(1 - t ** 4, 0, 1)) * np.sqrt(np.clip(1 - np.abs(yy) ** 4, 0, 1)) - 0.022
        dz = np.maximum(P[:, 2] - top, low - P[:, 2]) * 0.75
        return smax(dz - 0.006, d * 0.8 - 0.006, 0.016)
    F.add(carapace, (-0.36, -0.50, -0.12), (0.36, 0.53, 0.19), shell, tag="shell")
    A.sculpt(F, 0.0062, 3300, weights=solid("body"), keep=0.05)
    F = geo.Field()
    F.cap((0, -0.30, -0.020), (0, -0.47, -0.004), 0.085, 0.060, mat=hide, tag="neck")
    H = Loft([(-0.655, .012, .014, -.004), (-0.640, .030, .030, .000), (-0.600, .050, .046, .006), (-0.55, .064, .060, .010), (-0.50, .070, .066, .010), (-0.45, .062, .060, .004), (-0.40, .045, .045, -.004)], smooth=2)
    F.add(H, (-0.08, -0.67, -0.07), (0.08, -0.39, 0.09), hide, k=0.02, tag="head")
    F.cap((0, 0.42, -0.04), (0, 0.56, -0.050), 0.040, 0.010, mat=hide, tag="tail")

    def wn(P):
        P = np.asarray(P)
        a, b = ramp(-P[:, 1], 0.32, 0.40)[:, None], ramp(-P[:, 1], 0.42, 0.50)[:, None]
        return C.one(P, "body") * (1 - a) + C.one(P, "neck") * a * (1 - b) + C.one(P, "head") * a * b
    A.sculpt(F, 0.0052, 1900, weights=wn, keep=0.02)
    for e, s in SIDES:
        F = geo.Field()
        o_, sp = np.array([s * 0.20, -0.285, -0.035]), np.array([s * 0.90, 0.36, -0.02])
        F.add(lambda P, o_=o_, sp=sp: foil(P, o_, sp, (0, 1.0, 0), 0.60, curve([-0.085, -0.115, -0.135, -0.105, -0.030, 0.065]), curve([0.065, 0.070, 0.060, 0.065, 0.095, 0.130]), 0.026, least=0.0055), np.minimum(o_, o_ + unit(sp) * 0.62) - 0.17,
              np.maximum(o_, o_ + unit(sp) * 0.62) + 0.17, hide, tag="flipper")
        w = C.limb(["fl1_" + e, "fl2_" + e, "fl3_" + e], [0.035, 0.235, 0.43], np.array([s * 0.20, -0.285, -0.035]), sp, soft=0.07, base=solid("body"))
        A.sculpt(F, 0.0046, 900, weights=w, keep=0.05)
        F = geo.Field()
        o2, s2 = np.array([s * 0.14, 0.33, -0.045]), np.array([s * 0.55, 0.80, -0.06])
        F.add(lambda P, o2=o2, s2=s2: foil(P, o2, s2, (s * -0.8, 0.5, 0), 0.26, curve([-0.055, -0.070, -0.075, -0.045]), curve([0.05, 0.06, 0.060, 0.030]), 0.018, least=0.0055), np.minimum(o2, o2 + unit(s2) * 0.28) - 0.1, np.maximum(o2, o2 + unit(s2) * 0.28) + 0.1, hide,
              tag="back")
        A.sculpt(F, 0.0046, 380, weights=C.limb(["bk_" + e], [0.03], o2, s2, soft=0.04, base=solid("body")), keep=0.05)
        p, n = H.skin(-0.575, s * 68, -0.0065)
        eye(A, p, (s * 0.80, -0.58, 0.12), 0.0205, solid("head"), iris=(0.32, 0.20, 0.08), density=3.0)

    def swim(t, n=78):
        """A strong stroke down, a slow one up, like wings."""
        p = t / n
        ph = p - 0.10 * math.sin(TAU * p) / TAU * 1.6
        a = math.cos(TAU * ph)
        T = {"body": (3.5 * math.sin(TAU * (ph - 0.05)), 0, 0), "neck": (-3 * math.sin(TAU * (ph - 0.08)), 0, 4 * math.sin(TAU * p)), "head": (-4 * math.sin(TAU * (ph - 0.1)), 0, 8 * math.sin(TAU * p))}
        for e, s in SIDES:
            tw = -22 * math.sin(TAU * ph)                                    # the blade turns into the stroke
            T["fl1_" + e] = np.asarray(rz(s * 10 * math.sin(TAU * (ph + 0.05))) @ ry(s * (-30 * a + 2)) @ rx(tw * 0.5))
            T["fl2_" + e] = np.asarray(ry(s * (-20 * math.cos(TAU * (ph - 0.07)))) @ rx(tw * 0.4))
            T["fl3_" + e] = np.asarray(ry(s * (-24 * math.cos(TAU * (ph - 0.15)))) @ rx(tw * 0.3))
            T["bk_" + e] = np.asarray(rz(s * (8 + 9 * math.sin(TAU * (p + 0.2)))) @ ry(s * 8 * math.sin(TAU * p)))
        return C.pose(T, (0, 0, 0.028 * math.sin(TAU * (ph + 0.02))))
    return C, [("swim", 78, True, 0.7, swim)], dict(length=1.1)


# ================================================================ reef fish
def fish(kind):
    """Cheap: a ring mesh with thin fins, for schools of hundreds. Regions A main colour, B second."""
    def make(A):
        K = {
            "clown": dict(len=0.115, rows=[(-0.50, .035, .050, -.01), (-0.44, .085, .120, -.005), (-0.30, .125, .200, .0), (-0.10, .140, .235, .0), (0.10, .115, .205, .0), (0.26, .070, .130, .0), (0.36, .035, .085, .0)],
                          tail=(0.34, 0.50, 0.085, 0.130, 0.02), dorsal=[(-0.22, .0), (-0.15, .10), (-0.02, .115), (0.06, .075), (0.14, .13), (0.25, .075), (0.28, .0)], anal=[(0.02, .0), (0.08, .10), (0.18, .10), (0.26, .0)], pec=0.17),
            "tang": dict(len=0.25, rows=[(-0.50, .020, .035, -.03), (-0.45, .045, .090, -.02), (-0.33, .075, .190, .0), (-0.12, .088, .250, .0), (0.10, .075, .215, .0), (0.26, .040, .110, .0), (0.35, .020, .045, .0)],
                         tail=(0.33, 0.50, 0.050, 0.175, 0.07), dorsal=[(-0.30, .0), (-0.22, .050), (0.0, .070), (0.18, .070), (0.28, .045), (0.31, .0)], anal=[(-0.10, .0), (0.0, .055), (0.18, .060), (0.28, .040), (0.31, .0)], pec=0.15),
            "butterfly": dict(len=0.19, rows=[(-0.50, .014, .022, -.05), (-0.44, .022, .040, -.045), (-0.37, .045, .110, -.02), (-0.26, .064, .225, .0), (-0.06, .072, .300, .01), (0.12, .058, .265, .01), (0.26, .032, .130, .0), (0.35, .016, .050, .0)],
                              tail=(0.33, 0.49, 0.055, 0.115, 0.0), dorsal=[(-0.20, .0), (-0.12, .075), (0.06, .105), (0.20, .135), (0.27, .06), (0.29, .0)], anal=[(-0.02, .0), (0.06, .085), (0.18, .125), (0.26, .055), (0.29, .0)], pec=0.13)}[kind]
        S = K["len"]
        C = Critter()
        C.chain(["head", "mid", "t1", "t2", "fin"], [-0.20 * S, 0.08 * S, 0.22 * S, 0.36 * S], 1)
        both(lambda e, s: C.bone("pec_" + e, "mid", (s * 0.09 * S, -0.16 * S, -0.04 * S)))
        rows = np.array(K["rows"]) * S
        L = Loft(rows, smooth=2)

        def paint(P, N, o):
            x, y, z = P[:, 0] / S, P[:, 1] / S, P[:, 2] / S
            on = lambda k: np.clip(k, 0, 1)  # noqa: E731

            def dark(rgb, k):
                o["rgb"][:] = o["rgb"] * (1 - k[:, None]) + lin(rgb) * k[:, None]
            px = 0.010
            o["mask"][:] = 0
            o["mask"][:, 0] = 1
            o["rgb"][:] = 0.8
            fin_ = np.abs(x) < 0.004
            body_t = np.interp(y, rows[:, 0] / S, rows[:, 2] / S)
            h = z / np.maximum(body_t, 0.02)
            o["rgb"] *= (0.82 + 0.26 * ramp(h, -0.9, 0.5) * 1.0)[:, None]
            scale, _ = worley(P / S * np.float32([1, 1, 1]), 26.0, 2)
            o["rgb"] *= (1 - 0.10 * (1 - ramp(scale, 0.0, 0.25)) * ~fin_)[:, None]
            rays = 0.5 + 0.5 * np.sin((y * 2.2 + np.abs(z) * 0.9) * 90)
            o["rgb"] *= (1 - 0.16 * rays * fin_)[:, None]
            if kind == "clown":
                for c, w, b in ((-0.235, 0.040, 0.10), (0.045, 0.050, -0.16), (0.315, 0.022, 0.0)):
                    d = np.abs(y - c - b * (z + 0.02) ** 2 * 6) - w - 0.015 * np.cos(z * 12) * (c > 0 and c < 0.1)
                    dark((0.07, 0.06, 0.06), on((0.016 - d) / px))
                    dab(o, np.arange(len(P)), (0.97, 0.97, 0.95), region=None, k=on(0.5 - d / px))
                tip = np.where(fin_, np.minimum(np.abs(0.495 - y) * 1.0, 9), 9)
                dark((0.07, 0.06, 0.06), on((0.022 - tip) / px))
            elif kind == "tang":
                dab(o, np.arange(len(P)), (1, 1, 1), region="B", k=on(0.5 + (y - 0.345 - 0.8 * np.maximum(0.05 - np.abs(z), 0) * 0.0 + 0.0) / px))                  # the yellow tail
                d1 = np.hypot((y - 0.02) / 0.36, (z - 0.055) / 0.165) - 1
                d2 = np.hypot((y + 0.02) / 0.20, (z - 0.045) / 0.072) - 1
                k = on(0.5 - d1 * 0.16 / px) * on(0.5 + d2 * 0.10 / px) * ramp(z, -0.030, -0.012) * ramp(-y, -0.365, -0.350) * ~fin_
                dark((0.035, 0.035, 0.09), k)
                edge = fin_ & (y < 0.34)
                dark((0.035, 0.035, 0.09), edge * on((np.abs(z) - body_t - 0.035) / px))
            else:
                d = np.abs(y + 0.335 - 0.10 * z) - 0.030
                dark((0.05, 0.05, 0.06), on(0.5 - d / px))
                dab(o, np.arange(len(P)), (1, 1, 1), region="B", k=0.9 * ramp(-y, 0.10, 0.28) * (np.abs(y + 0.335 - 0.10 * z) > 0.036) * 1.0)
                d = np.hypot(y - 0.14, z - 0.16) - 0.048
                dark((0.05, 0.05, 0.06), on(0.5 - d / px))
                w = np.abs(((y * 0.9 + z * 0.5) * 14) % 1.0 - 0.5)
                o["rgb"] *= (1 - 0.16 * (w < 0.12) * (y > -0.28) * ~fin_)[:, None]
                dark((0.05, 0.05, 0.06), on(0.5 - (np.abs(y - 0.335) - 0.014) / px))
            # the eye
            ey, ez = {"clown": (-0.375, 0.035), "tang": (-0.395, 0.040), "butterfly": (-0.345, 0.035)}[kind]
            r = np.hypot(y - ey, z - ez)
            side = (np.abs(N[:, 0]) > 0.15) & ~fin_
            R_ = 0.050 if kind != "clown" else 0.056
            dab(o, np.arange(len(P)), (0.98, 0.93, 0.75), region=None, k=side * on((R_ - r) / px))
            dark((0.02, 0.02, 0.025), side * on((R_ * 0.72 - r) / px))
            dab(o, np.arange(len(P)), (1, 1, 1), region=None, k=side * on((R_ * 0.24 - np.hypot(y - ey + R_ * 0.24, z - ez - R_ * 0.28)) / px))
            o["rough"][:] = 0.32
        m = Mat((1, 1, 1), 0.3, 0.0, "A", detail=paint, grain=0.0, wash=0.0)
        # the body: rings of eight
        ys = np.array([-0.50, -0.465, -0.41, -0.33, -0.22, -0.08, 0.07, 0.20, 0.30, 0.37]) * S
        n = 10
        V = [np.array([0, -0.515 * S, rows[0, 3]])]
        for y in ys:
            a, b, c = L.at(y)
            for j in range(n):
                t = TAU * j / n
                V.append(np.array([a * math.sin(t), y, c + b * math.cos(t)]))
        V = np.array(V)
        tri = [(0, 1 + (j + 1) % n, 1 + j) for j in range(n)]
        for i in range(len(ys) - 1):
            for j in range(n):
                a, b = 1 + i * n + j, 1 + i * n + (j + 1) % n
                tri += [(a, b, b + n), (a, b + n, a + n)]
        e0 = 1 + (len(ys) - 1) * n
        tri += [(e0, e0 + j + 1, e0 + j) for j in range(1, n - 1)][:0] + [(e0, e0 + j, e0 + j + 1) for j in range(1, n - 1)]
        tri = np.array(tri)
        fn = np.cross(V[tri[:, 1]] - V[tri[:, 0]], V[tri[:, 2]] - V[tri[:, 0]])
        if np.einsum("ij,ij->i", fn, V[tri].mean(1) - [0, 0, 0]).sum() < 0:
            tri = tri[:, ::-1]
        A.skin(V, tri, C.along(V), m, density=1.0)

        def sheet(low, high, W=None):
            """A thin fin between two edges, seen from both sides."""
            low, high = np.asarray(low, float), np.asarray(high, float)
            k = len(low)
            mid = (low + high) / 2
            V = np.concatenate([low, mid, high])
            q = []
            for r_ in (0, k):
                for i in range(k - 1):
                    q += [(r_ + i, r_ + i + 1, r_ + i + 1 + k), (r_ + i, r_ + i + 1 + k, r_ + i + k)]
            q = np.array(q)
            ar = np.linalg.norm(np.cross(V[q[:, 1]] - V[q[:, 0]], V[q[:, 2]] - V[q[:, 0]]), axis=1)
            q = q[ar > 1e-10]
            VV = np.concatenate([V, V])
            T = np.concatenate([q, q[:, ::-1] + len(V)])
            A.skin(VV, T, (W or C.along)(VV), m, density=1.0)
        y0, y1, h0, h1, notch = (v * S for v in K["tail"])
        zs = np.linspace(-1, 1, 9)
        sheet([(0, y0, z * h0 * 0.8) for z in zs], [(0, y1 - notch * (1 - abs(z)) ** 0.8 - 0.030 * S * abs(z) ** 6, z * h1 * (1 - 0.06 * abs(z) ** 4)) for z in zs])
        for tab, sg in ((K["dorsal"], 1), (K["anal"], -1)):
            t = np.array(tab)
            yy = np.linspace(t[0, 0], t[-1, 0], 10)
            hh = np.interp(np.linspace(yy[0], yy[-1], 46), t[:, 0], t[:, 1])
            for _ in range(5):
                hh[1:-1] = 0.25 * hh[:-2] + 0.5 * hh[1:-1] + 0.25 * hh[2:]
            t = np.stack([yy, np.interp(yy, np.linspace(yy[0], yy[-1], 46), hh)], 1) * S
            lo_, hi_ = [], []
            for y, h in t:
                _, b, c = L.at(y)
                lo_.append((0, y, c + sg * b * 0.90))
                hi_.append((0, y + h * 0.35, c + sg * (b + h)))
            sheet(lo_, hi_)
        for e, s in SIDES:
            a, b, c = L.at(-0.16 * S)
            p = np.array([s * a * 0.93, -0.16 * S, c - 0.045 * S])
            d, w = unit((s * 0.62, 0.62, -0.30)), K["pec"] * S
            u = np.array([0, 0.25, 1.0])
            u = unit(u - d * (u @ d))
            sheet([p + u * 0.022 * S * q for q in (-1, -0.5, 0, 0.5, 1)], [p + d * w * a_ + u * w * b_ for a_, b_ in ((0.62, -0.44), (0.90, -0.26), (1.0, 0.0), (0.92, 0.24), (0.66, 0.38))], lambda P, e=e: C.one(P, "pec_" + e))

        def swim(t, n={"clown": 16, "tang": 18, "butterfly": 20}[kind]):
            p = t / n
            amp = {"clown": 1.15, "tang": 0.95, "butterfly": 0.85}[kind]
            T = {"mid": (0, 0, 3 * amp * math.sin(TAU * p)), "head": (0, 0, -5 * amp * math.sin(TAU * (p - 0.02)))}
            for i, (b, a) in enumerate(zip(("t1", "t2", "fin"), (9, 14, 22))):
                T[b] = (0, 0, a * amp * math.sin(TAU * (p - 0.11 * (i + 1))))
            for e, s in SIDES:
                T["pec_" + e] = np.asarray(rz(s * (-14 + 24 * math.sin(TAU * (p + 0.2 * (s > 0))))) @ ry(s * 12 * math.cos(TAU * p)))
            return C.pose(T, (0.010 * S * math.sin(TAU * (p + 0.3)), 0, 0))
        nf = {"clown": 16, "tang": 18, "butterfly": 20}[kind]
        return C, [("swim", nf, True, {"clown": 0.35, "tang": 0.8, "butterfly": 0.5}[kind], swim)], dict(length=S)
    return make


# ================================================================ the manta
def manta(A):
    C = Critter()
    C.spine, C.cuts = ["body"], np.array([])
    C.bone("body", None, (0, 0, 0))
    C.bone("tail1", "body", (0, 0.72, 0.0))
    C.bone("tail2", "tail1", (0, 1.25, 0.0))
    for e, s in SIDES:
        pr = "body"
        for i, x in enumerate((0.42, 0.85, 1.28, 1.70)):
            pr = C.bone(f"w{i + 1}_{e}", pr, (s * x, 0.05 + 0.10 * i, 0))
        C.bone("horn_" + e, "body", (s * 0.30, -0.80, -0.01))
    X = 2.15                                                          # half the span
    u = np.linspace(0, 1, 60)
    lead = np.interp(u, [0, 0.14, 0.20, 0.35, 0.55, 0.75, 0.90, 1.0], [-0.80, -0.82, -0.74, -0.60, -0.40, -0.10, 0.22, 0.52])
    trail = np.interp(u, [0, 0.10, 0.25, 0.45, 0.65, 0.85, 1.0], [0.84, 0.76, 0.56, 0.40, 0.38, 0.46, 0.60])
    for _ in range(4):
        for a in (lead, trail):
            a[1:-1] = 0.25 * a[:-2] + 0.5 * a[1:-1] + 0.25 * a[2:]

    def disc(P):
        x = np.abs(P[:, 0])
        t = np.clip(x / X, 0, 1)
        L_, T_ = np.interp(t, u, lead), np.interp(t, u, trail)
        v = np.clip((P[:, 1] - L_) / np.maximum(T_ - L_, 1e-4), 0, 1)
        prof = 2.0 * np.sqrt(np.clip(v, 0, 1)) * np.clip(1 - v, 0, 1) ** 0.75
        body_ = np.exp(-(x / 0.40) ** 2)
        up = (0.050 * (1 - 0.75 * t) + 0.150 * body_) * np.minimum(prof, 1.1)
        dn = (0.032 * (1 - 0.75 * t) + 0.075 * body_) * np.minimum(prof, 1.1)
        up, dn = np.maximum(up, 0.012), np.maximum(dn, 0.012)
        dz = np.maximum(P[:, 2] - up, -P[:, 2] - dn) * 0.8
        e = np.maximum(np.maximum(L_ - P[:, 1], P[:, 1] - T_), x - X) * 0.75
        return smax(dz, e, 0.018).astype(np.float32)

    def paint(P, N, o):
        x, y, z = np.abs(P[:, 0]), P[:, 1], P[:, 2]
        n = NOISE.fbm(P * np.float32(2.6), 3)
        top = ramp(N[:, 2], -0.25, 0.15)
        o["rgb"][:] = lin((0.94, 0.95, 0.95))
        # below: white, the edge of the wings dark, some spots, the gills
        t = np.clip(x / X, 0, 1)
        T_ = np.interp(t, u, trail)
        mixc(o, (0.20, 0.24, 0.30), 0.8 * ramp(y - T_ + 0.16 * t + 0.10 * n, -0.10, 0.02) * (x > 0.3) + 0.7 * ramp(t + 0.1 * n, 0.82, 0.98))
        r = np.random.RandomState(6)
        for _ in range(16):
            px, py, q = r.uniform(-0.5, 0.5), r.uniform(0.0, 0.6), r.uniform(0.018, 0.05)
            mixc(o, (0.14, 0.16, 0.20), np.clip((q - np.hypot(P[:, 0] - px, (y - py) * 0.8) - 0.02 * n) / 0.012, 0, 1) * (1 - top))
        for i in range(5):
            d = np.hypot((y + 0.42 - 0.085 * i) / 0.010, 1) * 0 + np.abs(y + 0.45 - 0.085 * i - 0.25 * (x - 0.20)) - 0.007
            mixc(o, (0.16, 0.18, 0.22), np.clip(-d / 0.005, 0, 1) * (x > 0.12) * (x < 0.30) * (1 - top))
        # above: dark blue-black with the white shoulders of a manta
        topc = np.zeros(len(P), np.float32)
        mixc(o, (0.085, 0.130, 0.205), top)
        sh = np.hypot((x - 0.50) / 0.36, (y + 0.36 - 0.45 * (x - 0.5)) / 0.145) - 1 + 0.35 * n
        mixc(o, (0.86, 0.89, 0.91), top * (1 - ramp(sh, -0.25, 0.15)) * 0.92)
        mixc(o, (0.17, 0.25, 0.36), top * (0.55 * ramp(n, 0.1, 0.5) + 0.35 * ramp(t, 0.3, 0.9)))
        # the wide mouth between the horns
        m_ = np.abs(z + 0.012) - 0.026 * np.sqrt(np.clip(1 - (P[:, 0] / 0.255) ** 2, 0, 1))
        mixc(o, (0.05, 0.05, 0.07), np.clip(0.5 - m_ / 0.006, 0, 1) * (N[:, 1] < -0.45) * (x < 0.255))
        o["rough"][:] = 0.30 + 0.08 * n
        del topc
    m = Mat((1, 1, 1), 0.3, detail=paint, grain=0.02, wash=0.4)
    F = geo.Field()
    F.add(disc, (-X - 0.02, -0.95, -0.20), (X + 0.02, 0.95, 0.28), m, tag="disc")
    F.tube([(0, 0.70, 0.0), (0, 1.10, 0.0), (0, 1.60, -0.005), (0, 1.95, -0.01)], [0.045, 0.024, 0.016, 0.011], m, tag="tail", k=0.05)
    F.add(lambda P: foil(P, (0, 0.62, 0.03), (0, 0.5, 1.0), (0, 1.0, 0), 0.10, curve([-0.10, -0.04, 0.02, 0.06]), curve([0.08, 0.07, 0.07, 0.08]), 0.02, least=0.010), (-0.05, 0.48, 0.0), (0.05, 0.86, 0.16), m, k=0.03, tag="dorsal")
    for e, s in SIDES:
        F.tube([(s * 0.335, -0.74, -0.005), (s * 0.345, -0.90, -0.020), (s * 0.315, -1.03, -0.045), (s * 0.275, -1.10, -0.070)], [0.052, 0.044, 0.034, 0.018], m, tag="horn", k=0.045)

    def w(P):
        P = np.asarray(P, float)
        W = np.zeros((len(P), len(C.names)))
        ix = C.i
        x = np.abs(P[:, 0])
        cum = [ramp(x, q - 0.20, q + 0.20) for q in (0.42, 0.85, 1.28, 1.70)]
        for e, s in SIDES:
            g = P[:, 0] * s >= 0
            for i in range(4):
                W[g, ix[f"w{i + 1}_{e}"]] = (cum[i] - (cum[i + 1] if i < 3 else 0))[g]
        W[:, ix["body"]] = 1 - cum[0]
        t1, t2 = ramp(P[:, 1], 0.70, 0.95) * (x < 0.15), ramp(P[:, 1], 1.15, 1.40) * (x < 0.15)
        W = W * (1 - t1)[:, None]
        W[:, ix["tail1"]] += t1 * (1 - t2)
        W[:, ix["tail2"]] += t1 * t2
        h = ramp(-P[:, 1], 0.80, 0.92)
        for e, s in SIDES:
            g = P[:, 0] * s > 0
            hh = h * g
            W = W * (1 - hh)[:, None]
            W[:, ix["horn_" + e]] += hh
        return W
    C.weights = w
    A.sculpt(F, 0.0135, 6200, weights=w, keep=0.02)
    for e, s in SIDES:
        eye(A, (s * 0.392, -0.715, 0.012), (s * 0.85, -0.5, 0.08), 0.026, lambda P: C.one(P, "body"), iris=(0.20, 0.14, 0.09), density=3.0)

    def swim(t, n=96):
        p = t / n
        T = {"body": (4 * math.sin(TAU * (p - 0.10)), 0, 0), "tail1": (-5 * math.sin(TAU * (p - 0.2)), 0, 3 * math.sin(TAU * p)), "tail2": (-7 * math.sin(TAU * (p - 0.3)), 0, 5 * math.sin(TAU * (p - 0.1)))}
        for e, s in SIDES:
            for i, a in enumerate((9.0, 13.0, 15.0, 17.0)):
                q = p - 0.075 * i
                T[f"w{i + 1}_{e}"] = np.asarray(ry(-s * a * (math.sin(TAU * q) + 0.12)) @ rx(-5.0 * math.cos(TAU * q)))
            T["horn_" + e] = (3 * math.sin(TAU * p), 0, s * 4 * math.sin(TAU * (p + 0.2)))
        return C.pose(T, (0, 0, -0.10 * math.sin(TAU * (p - 0.05))))
    return C, [("swim", 96, True, 1.5, swim)], dict(length=2.0, span=2 * X)


# ================================================================ the crab
def crab(A):
    C = Critter()
    C.spine, C.cuts = ["body"], np.array([])
    H = 0.058                                                          # the pivot (middle of the shell) above the ground
    C.bone("body", None, (0, 0, 0))
    both(lambda e, s: C.bone("eye_" + e, "body", (s * 0.026, -0.056, 0.022)))
    legs = {}
    for e, s in SIDES:
        for i in range(4):
            a = math.radians([-24, 4, 30, 56][i])
            o_ = np.array([s * (0.070 - 0.006 * abs(i - 1)), -0.022 + 0.022 * i, -0.010])
            d = np.array([s * math.cos(a), math.sin(a), 0])
            L_ = [0.062, 0.068, 0.066, 0.056][i]
            kn = o_ + d * L_ + [0, 0, 0.030]
            an = kn + d * L_ * 0.42 + [0, 0, -0.050]
            ft = np.array([*(an + d * 0.010)[:2], -H])
            legs[e, i] = (o_, kn, an, ft, d)
            C.bone(f"leg{i}a_{e}", "body", o_)
            C.bone(f"leg{i}b_{e}", f"leg{i}a_{e}", kn)
        C.bone("claw1_" + e, "body", (s * 0.062, -0.050, -0.002))
        C.bone("claw2_" + e, "claw1_" + e, (s * 0.100, -0.092, 0.010))
        C.bone("claw3_" + e, "claw2_" + e, (s * 0.0820, -0.142, 0.024))
    solid = lambda b: (lambda P: C.one(P, b))  # noqa: E731
    C.weights = solid("body")
    RED, DEEP, CREAM = (0.90, 0.27, 0.10), (0.66, 0.13, 0.06), (0.98, 0.80, 0.58)

    def paint(P, N, o):
        n = NOISE.fbm(P * np.float32(42), 2)
        o["rgb"][:] = lin(RED)
        mixc(o, DEEP, 0.6 * ramp(n + 0.5 * N[:, 2], 0.25, 0.9))
        mixc(o, CREAM, ramp(-N[:, 2], 0.10, 0.6) * 0.9)
        w, cid = worley(P, 150.0, 5)
        mixc(o, (1.0, 0.72, 0.45), 0.75 * (cid > 0.80) * ramp(w, 0.25, 0.5) * (N[:, 2] > 0.1) * (np.abs(P[:, 0]) < 0.075) * (np.abs(P[:, 1]) < 0.06))
        # a small smile
        x = P[:, 0]
        z = -0.0080 + 12.0 * x * x
        mixc(o, (0.28, 0.05, 0.04), np.clip((0.0013 - np.abs(P[:, 2] - z)) / 0.0005, 0, 1) * (np.abs(x) < 0.021) * (N[:, 1] < -0.5) * (np.abs(P[:, 1]) < 0.075))
        o["rough"][:] = 0.30 + 0.12 * n
    m = Mat((1, 1, 1), 0.3, detail=paint, grain=0.02, wash=0.9, bump=lambda P: 0.00035 * NOISE.fbm(P * np.float32(230), 2))
    F = geo.Field()

    def shell(P):
        x, y, z = P[:, 0], P[:, 1], P[:, 2]
        t = np.interp(y, [-0.062, -0.045, -0.010, 0.030, 0.055], [0.052, 0.076, 0.084, 0.064, 0.030]).astype(np.float32)
        top = geo.ellipsoid(P, (0, -0.004, -0.002), (0.085, 0.062, 0.033))
        return smax(top, (np.abs(x) - t - 0.004) * 0.8, 0.012) - 0.0012 * np.abs(np.sin(x * 130)) * (np.abs(z) < 0.01)
    F.add(shell, (-0.09, -0.07, -0.04), (0.09, 0.062, 0.036), m, tag="shell")
    for x in (-0.066, -0.052, 0.052, 0.066):                                          # little teeth on the front edge
        F.add(lambda P, x=x: capsule(P, np.float32((x * 0.96, -0.030 - 0.25 * (0.07 - abs(x)), 0.002)), np.float32((x * 1.10, -0.052 - 0.35 * (0.07 - abs(x)), 0.004)), 0.0055, 0.0020), (min(x * 1.2, x * 0.9) - 0.01, -0.08, -0.01), (max(x * 1.2, x * 0.9) + 0.01, 0.0, 0.015), m, k=0.004,
              tag="tooth")
    A.sculpt(F, 0.0015, 1800, weights=solid("body"), keep=0.05)
    for e, s in SIDES:
        F = geo.Field()
        for i in range(4):
            o_, kn, an, ft, d = legs[e, i]
            q = 1.0 - 0.08 * i
            F.cap(o_ - d * 0.012, kn, 0.0090 * q, 0.0078 * q, mat=m, tag="a", W=solid(f"leg{i}a_{e}"))
            F.cap(kn, an, 0.0074 * q, 0.0058 * q, mat=m, tag="b", W=solid(f"leg{i}b_{e}"))
            F.cap(an, ft, 0.0054 * q, 0.0016, mat=m, tag="b", W=solid(f"leg{i}b_{e}"))

        def wl(P, e=e, s=s):
            P = np.asarray(P, float)
            D = []
            for i in range(4):
                o_, kn, an, ft, d = legs[e, i]
                q = P.astype(np.float32)
                D.append((capsule(q, o_, kn, 0.008, 0.007), np.minimum(capsule(q, kn, an, 0.007, 0.005), capsule(q, an, ft, 0.005, 0.001))))
            best = np.argmin([np.minimum(a, b) for a, b in D], 0)
            W = np.zeros((len(P), len(C.names)))
            for i in range(4):
                g = best == i
                a, b = D[i]
                t = ramp(a - b, -0.004, 0.004)
                W[g, C.i[f"leg{i}a_{e}"]] = (1 - t)[g]
                W[g, C.i[f"leg{i}b_{e}"]] = t[g]
            return W
        A.sculpt(F, 0.0013, 1250, weights=wl, keep=0.01)
        F = geo.Field()
        F.cap((s * 0.055, -0.042, -0.004), (s * 0.100, -0.090, 0.010), 0.0115, 0.0110, mat=m, tag="arm")
        big = 1.12 if s > 0 else 0.98                                            # one claw is always bigger
        pc = np.array([s * 0.094, -0.118, 0.018])
        Rk = rz(s * 24)
        F.add(lambda P, pc=pc, Rk=Rk, big=big: geo.ellipsoid(P, pc, (0.0215 * big, 0.030 * big, 0.0165 * big), Rk), pc - 0.04, pc + 0.04, m, tag="palm", k=0.006)
        tip = lambda a, b, c: pc + Rk @ (np.array([a * s, b, c]) * big)  # noqa: E731
        F.tube([tip(0.008, -0.018, 0), tip(0.017, -0.036, 0.001), tip(0.015, -0.052, 0.002), tip(0.004, -0.064, 0.003)], np.array([0.0115, 0.0098, 0.0075, 0.0028]) * big, m, tag="fixed", k=0.006)
        w1 = C.limb(["claw1_" + e, "claw2_" + e], [-0.02, 0.066], np.array([s * 0.062, -0.050, 0]), np.array([s * 0.6, -0.75, 0.12]), soft=0.008, base=solid("body"))
        A.sculpt(F, 0.0014, 900, weights=w1, keep=0.02)
        F = geo.Field()
        F.tube([tip(-0.008, -0.012, 0.002), tip(-0.015, -0.032, 0.004), tip(-0.011, -0.048, 0.005), tip(-0.001, -0.060, 0.005)], np.array([0.0105, 0.0088, 0.0066, 0.0026]) * big, m, tag="thumb")
        A.sculpt(F, 0.0013, 320, weights=solid("claw3_" + e), keep=0.05)
        C.J["claw3_" + e] = tip(-0.008, -0.012, 0.002)
        F = geo.Field()
        F.cap((s * 0.026, -0.052, 0.016), (s * 0.029, -0.062, 0.046), 0.0058, 0.0060, mat=m, tag="stalk")
        A.sculpt(F, 0.0013, 160, weights=solid("eye_" + e), keep=0.05)
        eye(A, (s * 0.0295, -0.064, 0.0545), (s * 0.10, -0.97, 0.10), 0.0128, solid("eye_" + e), iris=(0.20, 0.45, 0.30), white=(0.96, 0.96, 0.94), pupil=0.42, irisr=0.72, density=2.0)

    def foot(T, e, i, go):
        """Puts a foot down at its place in the rest pose plus go (in the space of the body): two joints, the knee stays up."""
        o_, kn, an, ft, d = legs[e, i]
        go = ft + np.asarray(go, float) - o_
        yaw = math.atan2(go[1], go[0]) - math.atan2(d[1], d[0])
        flat = lambda v: np.array([math.hypot(v[0], v[1]), v[2]])  # noqa: E731
        k0, f0, f1 = flat(kn - o_), flat(ft - o_), flat(go)
        l1, l2 = np.hypot(*k0), np.hypot(*(f0 - k0))
        r = min(np.hypot(*f1), (l1 + l2) * 0.999)
        a = math.atan2(f1[1], f1[0]) + math.acos(np.clip((l1 * l1 + r * r - l2 * l2) / (2 * l1 * r), -1, 1))            # the thigh, up from level
        k1 = l1 * np.array([math.cos(a), math.sin(a)])
        b = math.atan2(*(f1 - k1)[::-1]) - math.atan2(*(f0 - k0)[::-1])
        a -= math.atan2(k0[1], k0[0])
        axis = np.cross(d, (0, 0, 1.0))                                              # turning about it lifts the leg
        T[f"leg{i}a_{e}"] = np.asarray(rz(math.degrees(yaw)) @ rot(axis, math.degrees(a)))
        T[f"leg{i}b_{e}"] = np.asarray(rot(axis, math.degrees(b - a)))

    def base_(p, lift=0.0):
        T = {}
        for e, s in SIDES:
            T["eye_" + e] = (6 * math.sin(TAU * (p + 0.1 * s)), s * 5 * math.sin(TAU * 2 * p), 10 * math.sin(TAU * p))
        return T

    def idle(t, n=120):
        """Breathes, waves the big claw, snips twice."""
        p = t / n
        T = base_(p)
        dz = 0.003 * math.sin(TAU * 2 * p)
        up = geo.sm(np.clip((p - 0.30) / 0.10, 0, 1)) * (1 - geo.sm(np.clip((p - 0.72) / 0.12, 0, 1)))
        wv = up * math.sin(TAU * 5 * p)
        T["claw1_l"] = np.asarray(ry(-38 * up) @ rx(-30 * up) @ rz(10 * wv))
        T["claw2_l"] = np.asarray(rx(-34 * up) @ rz(16 * wv))
        T["claw3_l"] = (0, 0, -24 * max(0, math.sin(TAU * 6 * p)) * up - 5)
        T["claw1_r"] = (5 * math.sin(TAU * (p + 0.2)), 4 * math.sin(TAU * p), 0)
        T["claw3_r"] = (0, 0, 14 * max(0, math.sin(TAU * 3 * p)) ** 4 + 4)
        T["body"] = (0, 0, 0)
        for e, s in SIDES:
            for i in range(4):                                         # the feet stay down while the body moves
                foot(T, e, i, (0, 0, -dz))
        return C.pose(T, (0, 0, dz))

    def walk(t, n=20):
        """Sideways, to its own left (+x)."""
        p = t / n
        T = base_(p)
        dz = 0.003 * math.sin(TAU * 2 * p)
        step = 0.12 * n / 30 / 2                                            # what the ground does under a foot while it stands
        for e, s in SIDES:
            for i in range(4):
                q = (p + 0.5 * ((i + (s > 0)) % 2) + 0.06 * i) % 1.0
                if q < 0.5:
                    go = (step * (0.5 - 2 * q), 0, 0)
                else:
                    u = 2 * q - 1
                    go = (step * (geo.sm(u) - 0.5), 0, 0.017 * math.sin(math.pi * u))
                foot(T, e, i, (go[0], 0, go[2] - dz))
            T["claw1_" + e] = (-10 + 4 * math.sin(TAU * (2 * p)), -s * 10, 0)
            T["claw2_" + e] = (-8, 0, 0)
            T["claw3_" + e] = (0, 0, -s * 8)
        return C.pose(T, (0, 0, dz))
    return C, [("idle", 120, True, 0.0, idle), ("walk", 20, True, 0.12, walk)], dict(length=0.14, ground=-H)


# ================================================================ the seal
def seal(A):
    C = Critter()
    names = ["head", "neck", "chest", "mid", "s1", "s2", "s3"]
    C.chain(names, [-0.60, -0.42, -0.14, 0.18, 0.40, 0.60], 3)
    for e, s in SIDES:
        C.bone("fl1_" + e, "chest", (s * 0.150, -0.28, -0.095))
        C.bone("fl2_" + e, "fl1_" + e, (s * 0.235, -0.20, -0.150))
        C.bone("bk_" + e, "s3", (s * 0.030, 0.655, -0.010))
    L = Loft([(-0.832, .022, .022, -.004), (-0.815, .046, .040, -.004), (-0.775, .066, .058, -.002), (-0.735, .084, .082, .010), (-0.68, .100, .102, .018), (-0.62, .104, .106, .016), (-0.55, .106, .108, .006), (-0.45, .130, .128, -.006), (-0.30, .176, .168, -.016), (-0.10, .208, .196, -.016),
              (0.10, .200, .188, -.016), (0.30, .156, .148, -.014), (0.48, .100, .096, -.012), (0.62, .060, .056, -.010), (0.70, .040, .036, -.010)], smooth=2)
    lipz = lambda x, y: -0.026 + 3.0 * np.minimum(np.abs(x), 0.06) ** 2 + 0.10 * np.maximum(y + 0.80, 0)  # noqa: E731

    def paint(P, N, o):
        x, y, z = P[:, 0], P[:, 1], P[:, 2]
        n, n2 = NOISE.fbm(P * np.float32(7), 2), NOISE.fbm(P * np.float32(60), 2)
        back = ramp(N[:, 2] + 0.25 * n, -0.45, 0.55)
        o["rgb"][:] = lin((0.80, 0.78, 0.72))
        mixc(o, (0.40, 0.42, 0.44), back)
        d1, c1 = dots(P + 0.006 * n2[:, None], 24.0, 3)
        d2, c2 = dots(P, 46.0, 4)
        sp = np.maximum(ramp(0.20 + 0.26 * c1 - d1, 0.0, 0.10) * (c1 > 0.25), 0.8 * ramp(0.30 - d2, 0.0, 0.12) * (c2 > 0.55))
        face = ramp(y, -0.66, -0.50)
        mixc(o, (0.19, 0.20, 0.22), 0.72 * sp * ramp(back, 0.10, 0.55) * face)
        mixc(o, (0.62, 0.63, 0.62), 0.45 * ramp(n, -0.05, 0.30) * back * face * (1 - sp))
        o["rgb"] *= (1 + 0.16 * n2)[:, None]
        # the face: a paler muzzle, a dark nose, the line of the mouth
        mz = (1 - ramp(y, -0.80, -0.745)) * (z < 0.030)
        mixc(o, (0.78, 0.75, 0.69), 0.8 * mz)
        nose = np.hypot(x / 1.35, (z - 0.020) / 0.95) - 0.0155
        mixc(o, (0.07, 0.065, 0.07), np.clip(0.5 - nose / 0.003, 0, 1) * (y < -0.795))
        d = np.abs(z - lipz(x, y))
        mixc(o, (0.16, 0.12, 0.11), np.clip((0.0028 - d) / 0.0012, 0, 1) * (y < -0.725) * (N[:, 2] < 0.6))
        mixc(o, (0.16, 0.12, 0.11), np.clip((0.0020 - np.abs(x)) / 0.0010, 0, 1) * (y < -0.80) * (z < 0.010) * (z > -0.030))
        for s in (1, -1):                                                       # the spots of the whiskers, the ears, the rings round the eyes
            for i in range(3):
                for j in range(3):
                    q = np.array([s * (0.028 + 0.010 * i), 0, -0.006 - 0.010 * j + 0.003 * i])
                    mixc(o, (0.20, 0.17, 0.16), np.clip((0.0020 - np.hypot(x - q[0], z - q[2])) / 0.0008, 0, 1) * (y < -0.765))
            mixc(o, (0.10, 0.09, 0.09), np.clip((0.0065 - np.hypot(y + 0.635, z - 0.052)) / 0.002, 0, 1) * (x * s > 0.04))
            mixc(o, (0.20, 0.19, 0.19), 0.8 * np.clip((0.034 - np.linalg.norm(P - np.float32([s * 0.056, -0.748, 0.052]), axis=1)) / 0.010, 0, 1))
        fl = np.maximum(ramp(y, 0.62, 0.70), ramp(L(P), 0.004, 0.030) * (z < -0.04) * (y > -0.45))
        mixc(o, (0.27, 0.28, 0.30), 0.7 * fl)
        o["rough"][:] = 0.30 + 0.10 * n2
    m = Mat((1, 1, 1), 0.3, detail=paint, grain=0.02, wash=0.7)
    F = geo.Field()
    F.add(L, (-0.22, -0.85, -0.23), (0.22, 0.72, 0.20), m, tag="body")
    for e, s in SIDES:                                                           # whisker pads and brows
        F.add(lambda P, s=s: geo.ellipsoid(P, (s * 0.030, -0.802, -0.008), (0.032, 0.030, 0.024)), (min(0, s * 0.07), -0.84, -0.04), (max(0, s * 0.07), -0.76, 0.03), m, k=0.014, tag="pad")
        F.add(lambda P, s=s: geo.ellipsoid(P, (s * 0.050, -0.728, 0.074), (0.026, 0.026, 0.016)), (min(0, s * 0.09), -0.77, 0.04), (max(0, s * 0.09), -0.69, 0.10), m, k=0.022, tag="brow")
    F.add(lambda P: geo.ellipsoid(P, (0, -0.822, 0.018), (0.021, 0.016, 0.015)), (-0.03, -0.845, -0.005), (0.03, -0.80, 0.04), m, k=0.008, tag="nose")
    fw = {}
    for e, s in SIDES:
        o_, sp = np.array([s * 0.130, -0.30, -0.085]), np.array([s * 0.62, 0.62, -0.42])
        fw[e] = C.limb(["fl1_" + e, "fl2_" + e], [0.025, 0.135], o_, sp, soft=0.035)
        F.add(lambda P, o_=o_, sp=sp: foil(P, o_, sp, (0, 0.8, -0.35), 0.275, curve([-0.065, -0.070, -0.068, -0.050, -0.010]), curve([0.060, 0.066, 0.072, 0.070, 0.045]), 0.022, least=0.0065), np.minimum(o_, o_ + unit(sp) * 0.29) - 0.1,
              np.maximum(o_, o_ + unit(sp) * 0.29) + 0.1, m, k=0.022, tag="flipper")
        o2, s2 = np.array([s * 0.022, 0.64, -0.010]), np.array([s * 0.34, 0.94, 0.0])
        F.add(lambda P, o2=o2, s2=s2, s=s: foil(P, o2, s2, (s * 1.0, 0, 0), 0.285, curve([-0.030, -0.036, -0.050, -0.062]), curve([0.030, 0.046, 0.070, 0.085]), 0.016, least=0.0065), np.minimum(o2, o2 + unit(s2) * 0.30) - 0.1, np.maximum(o2, o2 + unit(s2) * 0.30) + 0.1, m, k=0.022,
              tag="hind")

    def wb(P):
        P = np.asarray(P, float)
        W = C.along(P)
        for e, s in SIDES:
            g = (P[:, 0] * s > 0.08) & (P[:, 2] < -0.04) & (P[:, 1] > -0.45) & (P[:, 1] < 0.05)
            if g.any():
                q = ramp(L(P[g].astype(np.float32)), 0.003, 0.028)[:, None]
                W[g] = W[g] * (1 - q) + fw[e](P[g]) * q
            t = ramp(P[:, 1], 0.64, 0.72) * (P[:, 0] * s >= 0)
            W = W * (1 - t)[:, None]
            W[:, C.i["bk_" + e]] += t
        return W
    A.sculpt(F, 0.0062, 7200, weights=wb, keep=0.02)
    V, T = [], []
    r = np.random.RandomState(2)
    for s in (1, -1):                                                             # whiskers
        for i in range(8):
            a = np.array([s * r.uniform(0.030, 0.050), r.uniform(-0.826, -0.812), r.uniform(-0.024, 0.002)])
            d = unit((s * 1.0, r.uniform(-0.25, 0.25), r.uniform(-0.55, 0.05)))
            b, c = a + d * 0.045, a + d * 0.095 + [0, 0.012, -0.012]
            for u in (np.array([0, 0, 0.0009]), np.array([0, 0.0009, 0])):
                k = len(V)
                V += [a - u, a + u, b + u * 0.8, b - u * 0.8, c]
                T += [(k, k + 1, k + 2), (k, k + 2, k + 3), (k + 3, k + 2, k + 4), (k + 2, k + 1, k), (k + 3, k + 2, k), (k + 4, k + 2, k + 3)]
    A.skin(np.array(V), np.array(T), C.one(np.array(V), "head"), Mat((0.90, 0.88, 0.84), 0.4, grain=0.0), density=0.3)
    for e, s in SIDES:
        eye(A, (s * 0.0560, -0.7480, 0.0490), (s * 0.55, -0.82, 0.16), 0.0235, lambda P: C.one(P, "head"), iris=(0.10, 0.06, 0.04), pupil=0.75, density=3.0)
    G = 0.205                                                                      # the belly lies this far below the pivot

    def up(a, T):
        """Head and chest raised, lying on the belly."""
        for b, q in (("chest", -20), ("neck", -27), ("head", 30)):
            T[b] = (q * a, 0, 0)
        return T

    def idle(t, n=180):
        """On a rock: looks about, scratches its belly, lifts its tail."""
        p = t / n
        br = math.sin(TAU * 3 * p)
        T = up(1.0 + 0.04 * br, {})
        yaw = 28 * math.sin(TAU * p) + 8 * math.sin(TAU * 2 * p)
        T["neck"] = np.asarray(rz(yaw * 0.45) @ rx(-27 + 2 * br))
        T["head"] = np.asarray(rz(yaw * 0.55) @ rx(30 + 6 * math.sin(TAU * 2 * p + 1)) @ ry(9 * math.sin(TAU * (p + 0.2))))
        k = geo.sm(np.clip((p - 0.55) / 0.08, 0, 1)) * (1 - geo.sm(np.clip((p - 0.85) / 0.08, 0, 1)))
        for q, a in (("s1", 9), ("s2", 12), ("s3", 16)):
            T[q] = (a * (0.35 + 0.65 * k) * 1.0 - 4 * (q == "s1"), 0, 0)
        for e, s in SIDES:
            T["bk_" + e] = np.asarray(rz(-s * (6 + 14 * k * (0.6 + 0.4 * math.sin(TAU * 8 * p)))))
            T["fl1_" + e] = np.asarray(ry(s * (20)) @ rx(0)) if s < 0 else np.asarray(ry(20 - 46 * k + 14 * k * math.sin(TAU * 7 * p)))
            T["fl2_" + e] = (0, s * -16 + (s > 0) * 14 * k * math.sin(TAU * 7 * p - 0.8), 0)
        return C.pose(T, (0, 0, 0.003 * br))

    def swim(t, n=48):
        p = t / n
        T = {"mid": (3 * math.sin(TAU * p), 4 * math.sin(TAU * p + 1), 0), "chest": (-3 * math.sin(TAU * (p - 0.05)), 0, 4 * math.sin(TAU * p)), "neck": (-3 * math.sin(TAU * (p - 0.05)) - 3, 0, 4 * math.sin(TAU * p)), "head": (-2 * math.sin(TAU * p) + 2, 0, 5 * math.sin(TAU * (p + 0.1)))}
        for i, (b, a) in enumerate(zip(("s1", "s2", "s3"), (6, 10, 14))):                       # true seals wag their hind flippers from side to side
            T[b] = (0, 0, a * math.sin(TAU * (p - 0.10 * (i + 1))))
        for e, s in SIDES:
            T["bk_" + e] = (0, 0, 20 * math.sin(TAU * (p - 0.45)) - s * 5)
            T["fl1_" + e] = np.asarray(ry(s * (28 + 9 * math.sin(TAU * p))) @ rz(s * -14))
            T["fl2_" + e] = (0, s * 10 * math.sin(TAU * (p - 0.1)), 0)
        return C.pose(T, (0, 0, 0.016 * math.sin(TAU * (p + 0.2))))
    return C, [("idle", 180, True, 0.0, idle), ("swim", 48, True, 1.8, swim)], dict(length=1.75, ground=-G)


# ================================================================ the sharks: kind ones, with a big bright eye and a closed, smiling mouth
def wag(C, long, nose, amp, waves=1.0, pivot=None):
    """Swimming like a shark: a wave runs down the body from the nose (y = nose) to the tail and grows on its way. Returns (p, grow) -> ({bone: yaw}, sideways shift of the root).
    amp(u): how far the body swings at u (0 nose .. 1 tail), in body lengths. The bones follow the wave itself, so nothing kinks and the middle stays on its line."""
    cuts = np.asarray(C.cuts, float)
    ends = np.concatenate([[nose + 0.06 * long], cuts, [nose + long]])
    u = (ends - nose) / long
    A = np.array([amp(x) for x in u]) * long
    root = C.spine.index(pivot or "mid")
    u0 = (0.0 - nose) / long
    A0 = amp(u0) * long

    def at(p, grow=1.0):
        h = grow * A * np.sin(TAU * (p - waves * u))
        yaw = -np.degrees(np.arctan2(np.diff(h), np.diff(ends)))
        T = {}
        for i, b in enumerate(C.spine):
            T[b] = yaw[i] - (0.0 if i == root else yaw[i + 1] if i < root else yaw[i - 1])
        return T, grow * A0 * math.sin(TAU * (p - waves * u0)), yaw[root]
    return at


def groove(d, wide, deep):
    """A small fold in the skin: d = distance to its line."""
    return (deep * np.exp(-(d / wide) ** 2)).astype(np.float32)


class Soft(geo.Field):
    """A field whose mesh is cut from a slightly blurred grid: the thin back edges of the fins come out without teeth."""

    def grid(self, voxel, band=0.05, lo=None, hi=None):
        D, at = super().grid(voxel, band, lo, hi)
        if lo is None:
            for ax in (0, 1, 2):
                D = 0.5 * D + 0.25 * (np.roll(D, 1, ax) + np.roll(D, -1, ax))
        return D, at


def frame_of(l):
    """A rotation with l as its z axis."""
    a = np.cross((0, 0, 1.0), l)
    return geo.frame(a, l)


def shark(A, hammer=False):
    """The one a child draws: a tall back fin, a crescent tail, a pointed nose. 2.6 m. hammer: his cousin with the wide head."""
    C = Critter()
    names = ["head", "neck", "mid", "s1", "s2", "s3", "s4", "tail"]
    C.chain(names, [-0.80, -0.42, 0.10, 0.36, 0.60, 0.80, 0.98], 2)
    both(lambda e, s: (C.bone("fin1_" + e, "neck", (s * 0.165, -0.50, -0.085)), C.bone("fin2_" + e, "fin1_" + e, (s * 0.35, -0.40, -0.165))))
    L = Loft([(-1.300, .008, .006, .012), (-1.292, .026, .020, .011), (-1.27, .046, .035, .010), (-1.23, .070, .053, .008), (-1.17, .094, .073, .005), (-1.08, .126, .102, .002), (-0.98, .152, .130, .000), (-0.86, .173, .156, .000), (-0.70, .190, .182, .000), (-0.48, .204, .206, .000),
              (-0.22, .204, .214, .000), (0.05, .186, .198, .000), (0.30, .152, .166, .004), (0.52, .114, .128, .010), (0.72, .078, .090, .017), (0.88, .052, .062, .024), (1.00, .036, .046, .030), (1.08, .022, .036, .034), (1.13, .008, .018, .036)], n=260, smooth=4)
    if hammer:                                                           # a short chin under the hammer
        L = Loft([(-1.205, .010, .008, -.034), (-1.200, .036, .024, -.034), (-1.18, .070, .044, -.032), (-1.14, .103, .066, -.028), (-1.08, .131, .092, -.020), (-0.98, .156, .126, -.008), (-0.86, .173, .155, .000), (-0.70, .186, .180, .000), (-0.48, .198, .204, .000),
                  (-0.22, .198, .214, .000), (0.05, .180, .198, .000), (0.30, .148, .166, .004), (0.52, .112, .128, .010), (0.72, .078, .090, .017), (0.88, .052, .062, .024), (1.00, .036, .046, .030), (1.08, .022, .036, .034), (1.13, .008, .018, .036)], n=260, smooth=4)
    # the mouth: a line that starts low under the nose and curls up behind, a smile from every side
    zm = lambda y: np.interp(y, [-1.20, -1.12, -1.06, -1.00, -0.955, -0.915, -0.885, -0.865], [-.112, -.098, -.083, -.066, -.050, -.032, -.012, .006]).astype(np.float32)  # noqa: E731
    if hammer:
        zm = lambda y: np.interp(y, [-1.20, -1.17, -1.13, -1.08, -1.03, -0.985, -0.945, -0.915], [-.072, -.071, -.068, -.062, -.052, -.038, -.018, .004]).astype(np.float32)  # noqa: E731
    end = -0.862 - (0.050 if hammer else 0)                              # where the smile stops

    def wide(P):
        """The hammer: a flat wing across the head, swept back a little and lifted at both ends, thicker where the eyes are."""
        q = np.abs(P[:, 0]) / 0.470
        e = np.sqrt(np.clip(1 - np.clip(q, 0, 0.9995) ** 9, 1e-3, 1))
        c, t = (0.128 - 0.030 * q * q) * e, (0.040 + 0.016 * q ** 4) * e
        dy = P[:, 1] + 1.235 - 0.105 * q * q - 0.014 * np.exp(-(P[:, 0] / 0.030) ** 2) - 0.010 * np.exp(-((q - 0.52) / 0.10) ** 2)
        dz = P[:, 2] - 0.022 - 0.022 * q * q
        f = (dy / c) ** 2 + (dz / t) ** 2
        d = (f - 1) / np.maximum(2 * np.sqrt((dy / c ** 2) ** 2 + (dz / t ** 2) ** 2), 1e-3)
        return np.maximum(d, (np.abs(P[:, 0]) - 0.470)).astype(np.float32)
    slits = [(-0.735 + 0.046 * i, 0.088 - 0.007 * i) for i in range(5)]

    def folds(P):
        x, y, z = P[:, 0], P[:, 1], P[:, 2]
        g = groove(z - zm(y), 0.0055, 0.0065) * ramp(-y, -end, 0.023 - end) * (y > -1.2) * (np.abs(x) < 0.2)
        for c, half in slits:
            g = np.maximum(g, groove(y - c - 0.9 * (z + 0.01) ** 2 + 0.10 * (z + 0.01), 0.0055, 0.0075) * (1 - ramp(np.abs(z + 0.005), half - 0.018, half)) * (np.abs(x) > 0.09))
        return g

    def paint(P, N, o):
        x, y, z = P[:, 0], P[:, 1], P[:, 2]
        a, b, c = L.at(np.clip(y, -1.25, 1.00))
        h = (z - c) / b                                              # -1 belly .. 1 back
        n, n2 = NOISE.fbm(P * np.float32(3.0), 3), NOISE.fbm(P * np.float32(26.0), 2)
        out = ramp(L(P), 0.006, 0.040)                                 # what stands out of the body: the fins
        back, blue, white = (0.140, 0.225, 0.322), (0.310, 0.435, 0.540), (0.955, 0.960, 0.950)
        if hammer:
            back, blue = (0.165, 0.238, 0.242), (0.355, 0.465, 0.455)
        rim, flat = ((0.150, 0.195, 0.200), (0.265, 0.330, 0.325)) if hammer else ((0.110, 0.180, 0.270), (0.215, 0.330, 0.445))
        edge = -0.10 + 0.10 * np.exp(-((y + 0.95) / 0.22) ** 2) - 0.10 * np.exp(-((y + 0.30) / 0.35) ** 2) + 0.16 * ramp(y, 0.35, 0.95) + 0.10 * n + 0.05 * n2
        o["rgb"][:] = lin(blue)
        mixc(o, back, ramp(h, 0.10 + 0.10 * n, 0.88))
        mixc(o, white, (1 - ramp(h, edge - 0.10, edge + 0.13)) * (1 - ramp(y, 0.93, 1.06)))
        # the fins: dark above, the pectorals white below, a darker rim
        up = ramp(N[:, 2], -0.35, 0.25)
        pec = out * (np.abs(x) > 0.12) * (z < -0.02) * (y < 0.2)
        mixc(o, white, pec * (1 - up))
        mixc(o, flat, pec * up)
        top = out * (np.abs(x) < 0.06) * (z > 0.05)
        mixc(o, tuple(0.92 * v for v in flat) if hammer else (0.190, 0.300, 0.415), top * 0.9)
        mixc(o, rim, 0.75 * ramp(z, 0.40, 0.60) * top)                                 # the tip of the back fin
        mixc(o, tuple(0.84 * v for v in flat) if hammer else (0.170, 0.270, 0.375), ramp(y, 0.98, 1.12) * 0.9)
        mixc(o, rim, 0.65 * ramp(np.linalg.norm(P - np.float32([0, 1.02, 0.03]), axis=1), 0.36, 0.56) * (y > 0.95))
        if hammer:                                                       # the hammer: dark on top, white below, a fine dark front edge
            ham = ramp(-wide(P), -0.020, -0.004) * (y < -1.02)
            q = np.abs(x) / 0.470
            over = ramp((z - 0.022 - 0.022 * q * q) / (0.040 + 0.016 * q ** 4), -0.62 + 0.06 * n, -0.22 + 0.06 * n)
            mixc(o, white, ham * (1 - over))
            mixc(o, back, ham * over)
            mixc(o, blue, 0.55 * ham * over * ramp(y, -1.30, -1.12))
        o["rgb"] *= (1 + 0.10 * n + 0.07 * n2)[:, None]
        # the line along its side, the fine pores on the nose
        line = np.exp(-((h - 0.20 - 0.04 * np.sin(y * 5)) / 0.030) ** 2) * ramp(y, -0.62, -0.45) * (1 - ramp(y, 0.75, 0.95)) * (1 - out)
        mixc(o, rim if hammer else (0.17, 0.27, 0.37), 0.28 * line)
        d, cid = dots(P, 62.0, 3)
        mixc(o, (0.12, 0.19, 0.27), 0.42 * ramp(0.24 - d, 0.0, 0.10) * (cid > 0.35) * (1 - ramp(y, -1.15, -1.02)) * ramp(h, -0.15, 0.2) * (not hammer))
        # folds: the mouth and the five gills
        smile = np.exp(-((z - zm(y)) / 0.0052) ** 2) * ramp(-y, -end, 0.023 - end) * (y > -1.2) * (np.abs(x) < 0.2)
        mixc(o, (0.085, 0.115, 0.155), 0.92 * smile)
        lip = np.exp(-((z - zm(y) + 0.012) / 0.007) ** 2) * ramp(-y, 0.018 - end, 0.058 - end) * (y > -1.2) * (np.abs(x) < 0.2)
        mixc(o, (0.80, 0.70, 0.70), 0.30 * lip)
        for q, half in slits:
            g = np.exp(-((y - q - 0.9 * (z + 0.01) ** 2 + 0.10 * (z + 0.01)) / 0.0050) ** 2) * (1 - ramp(np.abs(z + 0.005), half - 0.018, half)) * (np.abs(x) > 0.09) * (1 - out)
            mixc(o, (0.115, 0.170, 0.235), 0.80 * g)
        for s in (1, -1):                                                # nostrils; the skin round the eye a little lighter
            r = np.hypot((x - s * 0.046) * 1.3 + (y + 1.200) * 0.6 * s, y + 1.200)
            mixc(o, (0.22, 0.27, 0.33), 0.8 * np.clip((0.0085 - r) / 0.004, 0, 1) * (z < 0.0) * (not hammer))
        for e, s in SIDES:
            d = np.linalg.norm(P - np.float32(EYE[e][0]), axis=1)
            mixc(o, rim if hammer else (0.150, 0.235, 0.330), 0.75 * (1 - ramp(d, 0.044, 0.060)))
        o["rough"][:] = 0.30 + 0.06 * n2
    m = Mat((1, 1, 1), 0.3, detail=paint, grain=0.02, wash=0.5)
    F = Soft()
    F.add(lambda P: L(P) + folds(P), (-0.32, -1.36, -0.32), (0.32, 1.24, 0.36), m, tag="body")            # (a wide box: what flows into the body must still feel it)
    if hammer:
        F.add(wide, (-0.58, -1.52, -0.20), (0.58, -0.95, 0.24), m, k=0.090, tag="hammer")
    for e, s in SIDES if not hammer else ():                             # a soft cheek at the end of the smile: the eye lies in a face
        F.add(lambda P, s=s: geo.ellipsoid(P, (s * 0.132, -0.865, -0.012), (0.046, 0.062, 0.050)), (min(0, s * 0.19), -0.95, -0.08), (max(0, s * 0.19), -0.79, 0.05), m, k=0.055, tag="cheek")
    EYE = {e: (L.skin(-0.990, s * 73, -0.0225)[0], unit((s * 0.90, -0.42, 0.10))) for e, s in SIDES}
    if hammer:
        EYE = {e: (np.array([s * 0.444, -1.150, 0.0445]), unit((s * 0.75, -0.65, 0.11))) for e, s in SIDES}
    tall = 0.520 if hammer else 0.455
    ball_, lid, thick = (0.0400, 0.0342, 0.0098) if hammer else (0.0425, 0.0355, 0.0085)
    for e, s in SIDES:                                                   # a soft lid all round the eye
        q, l = EYE[e]
        F.add(lambda P, q=q, l=l: geo.torus(P, q + l * 0.0165, lid, thick, frame_of(l)), q - 0.07, q + 0.07, m, k=0.016, tag="lid")
    F.add(lambda P: foil(P, (0, -0.16, 0.150), (0, 0, 1.0), (0, 1.0, 0), tall, curve([(0, -.290), (.12, -.225), (.30, -.140), (.50, -.050), (.70, .045), (.84, .118), (.93, .175), (1, .248)], 50), curve([(0, .235), (.10, .165), (.25, .122), (.45, .112), (.65, .140), (.85, .198), (1, .252)], 50), 0.040, least=0.0120,
                         round_=0.016), (-0.05, -0.50, 0.05), (0.05, 0.14, tall + 0.185), m, k=0.075, tag="dorsal")
    F.add(lambda P: foil(P, (0, 0.64, 0.080), (0, 0, 1.0), (0, 1.0, 0), 0.125, curve([(0, -.075), (.4, -.020), (.75, .030), (1, .082)], 30), curve([(0, .062), (.35, .046), (.7, .062), (1, .086)], 30), 0.016, least=0.0095, round_=0.011), (-0.03, 0.52, 0.05), (0.03, 0.76, 0.23), m, k=0.030, tag="second")
    F.add(lambda P: foil(P, (0, 0.68, -0.050), (0, 0, -1.0), (0, 1.0, 0), 0.115, curve([(0, -.068), (.4, -.018), (.75, .030), (1, .078)], 30), curve([(0, .058), (.35, .044), (.7, .058), (1, .082)], 30), 0.016, least=0.0095, round_=0.011), (-0.03, 0.56, -0.19), (0.03, 0.80, -0.02), m, k=0.030, tag="anal")
    # the tail: a crescent, the upper half longer, with the little notch
    F.add(lambda P: foil(P, (0, 1.035, 0.032), (0, 0, 1.0), (0, 1.0, 0), 0.500, curve([(0, -.060), (.09, -.120), (.15, -.098), (.26, -.018), (.45, .085), (.65, .180), (.82, .262), (.93, .325), (1, .400)], 60),
                         curve([(0, .078), (.12, .092), (.30, .150), (.50, .222), (.68, .288), (.77, .312), (.83, .318), (.90, .352), (1, .404)], 60), 0.030, least=0.0115, tipk=0.45, round_=0.016), (-0.05, 0.80, -0.12), (0.05, 1.48, 0.58), m, k=0.045, tag="upper")
    F.add(lambda P: foil(P, (0, 1.035, 0.030), (0, 0, -1.0), (0, 1.0, 0), 0.350, curve([(0, -.055), (.13, -.108), (.22, -.080), (.37, .000), (.60, .098), (.82, .178), (.93, .222), (1, .278)], 50), curve([(0, .078), (.15, .092), (.40, .140), (.70, .208), (1, .282)], 50), 0.028, least=0.0115, tipk=0.45, round_=0.016), (-0.05, 0.80, -0.38),
          (0.05, 1.36, 0.16), m, k=0.045, tag="lower")
    fw = {}
    for e, s in SIDES:
        o_, sp = np.array([s * 0.150, -0.50, -0.080]), np.array([s * 0.84, 0.36, -0.36])
        fw[e] = C.limb(["fin1_" + e, "fin2_" + e], [0.040, 0.27], o_, sp, soft=0.075)
        F.add(lambda P, o_=o_, sp=sp: foil(P, o_, sp, (0, 1.0, 0.10), 0.580, curve([(0, -.140), (.20, -.125), (.45, -.090), (.68, -.030), (.84, .030), (.94, .085), (1, .150)], 50), curve([(0, .130), (.12, .102), (.35, .088), (.60, .098), (.82, .125), (1, .155)], 50), 0.030, least=0.0115, tipk=0.45, round_=0.016), np.minimum(o_, o_ + unit(sp) * 0.58) - 0.17,
              np.maximum(o_, o_ + unit(sp) * 0.58) + 0.17, m, k=0.045, tag="pec")
        o2, s2 = np.array([s * 0.070, 0.33, -0.115]), np.array([s * 0.62, 0.55, -0.56])
        F.add(lambda P, o2=o2, s2=s2: foil(P, o2, s2, (0, 1.0, 0.1), 0.175, curve([(0, -.075), (.4, -.052), (.75, -.010), (1, .062)], 30), curve([(0, .066), (.35, .050), (.7, .056), (1, .066)], 30), 0.017, least=0.0100, round_=0.012), np.minimum(o2, o2 + unit(s2) * 0.17) - 0.08, np.maximum(o2, o2 + unit(s2) * 0.17) + 0.08, m, k=0.025,
              tag="pelvic")

    def wb(P):
        P = np.asarray(P, float)
        W = C.along(P)
        for e, s in SIDES:
            d = (P - [s * 0.150, -0.50, -0.080]) @ unit([s * 0.84, 0.36, -0.36])
            g = (P[:, 0] * s > 0.10) & (d > -0.06) & (P[:, 1] > -0.72) & (P[:, 1] < 0.10) & (P[:, 2] < 0.0)
            if g.any():
                q = ramp(L(P[g].astype(np.float32)), 0.004, 0.045)[:, None]
                W[g] = W[g] * (1 - q) + fw[e](P[g]) * q
        return W
    A.sculpt(F, 0.0060 if hammer else 0.0062, 13100 if hammer else 12500, weights=wb, keep=0.02)
    for e, s in SIDES:
        eye(A, EYE[e][0], EYE[e][1], ball_, C.along, iris=(0.33, 0.56, 0.60) if hammer else (0.34, 0.60, 0.70), white=(0.165, 0.215, 0.220) if hammer else (0.93, 0.95, 0.95), pupil=0.70 if hammer else 0.62, irisr=1.30 if hammer else 1.06, density=4.0)
    wave = wag(C, 2.62, -1.30, lambda u: 0.020 - 0.030 * u + 0.105 * u * u, waves=0.95)

    def body(p, grow=1.0, spread=0.0):
        """One moment of the swimming; spread: how far the fins are stretched out (-1 .. 1)."""
        Y, dx, _ = wave(p, grow)
        T = {b: (0, 0, v) for b, v in Y.items()}
        for e, s in SIDES:
            T["fin1_" + e] = (3 * math.sin(TAU * (p + 0.1)), -s * (10 * spread + 2.5 * s * math.sin(TAU * p)), 0)
            T["fin2_" + e] = (0, -s * (9 * spread + 2.5 * s * math.sin(TAU * (p - 0.12))), 0)
        return T, dx

    def swim(t, n=54):
        T, dx = body(t / n)
        return C.pose(T, (dx, 0, 0))

    def roll(t, n=216):
        """A lazy barrel roll over four beats of the tail; begins and ends as `swim` does at frame 0. On each side it hangs for a moment, the white belly out, and waves a fin."""
        p = t / n
        a = np.interp(p, np.linspace(0, 1, 201), ROLL)
        show = geo.sm(np.clip((p - 0.10) / 0.14, 0, 1)) * (1 - geo.sm(np.clip((p - 0.78) / 0.14, 0, 1)))
        T, dx = body(4 * p, 1 - 0.25 * show, 0.9 * show)
        for e, s in SIDES:                                               # the fin on top waves: the left one first, then the right one
            q = p if s < 0 else 1 - p
            w = geo.sm(np.clip((q - 0.18) / 0.07, 0, 1)) * (1 - geo.sm(np.clip((q - 0.42) / 0.07, 0, 1)))
            k = math.sin(TAU * 9 * p)
            f, g = T["fin1_" + e], T["fin2_" + e]
            T["fin1_" + e] = (f[0], f[1] - s * w * (14 + 15 * k), 0)
            T["fin2_" + e] = (0, g[1] - s * w * (8 + 20 * math.sin(TAU * 9 * p - 0.9)), 0)
        R_ = ry(a)
        T["mid"] = np.asarray(R_ @ rz(T["mid"][2]))
        return C.pose(T, R_ @ np.array([dx, 0, 0]) + [0, 0, 0.10 * math.sin(math.pi * p) ** 2])
    if hammer:
        return C, [("swim", 54, True, 1.4, swim)], dict(length=2.7)
    return C, [("swim", 54, True, 1.4, swim), ("roll", 216, False, 1.4, roll)], dict(length=2.6)


def hammerhead(A):
    """The cousin of the shark: the same body, a wide flat head with an eye at each end, a very tall fin."""
    return shark(A, True)


def _roll():
    """How far it has turned over during the roll (degrees): slow on both sides, quicker over the back."""
    u = np.linspace(0, 1, 201)
    v = np.interp(u, [0, 0.06, 0.22, 0.40, 0.60, 0.78, 0.94, 1.0], [0, 2, 78, 108, 252, 282, 358, 360])
    for _ in range(260):
        v[1:-1] = 0.25 * v[:-2] + 0.5 * v[1:-1] + 0.25 * v[2:]
    return v


ROLL = _roll()


def whaleshark(A):
    """The biggest fish there is, nine metres: a broad flat head with a wide smile, and rows of white dots and stripes."""
    C = Critter()
    names = ["head", "neck", "mid", "s1", "s2", "s3", "s4", "tail"]
    C.chain(names, [-2.70, -1.30, 0.70, 1.55, 2.30, 2.95, 3.55], 2, z=lambda y: 0.05)
    both(lambda e, s: (C.bone("fin1_" + e, "neck", (s * 0.92, -1.95, -0.34)), C.bone("fin2_" + e, "fin1_" + e, (s * 1.62, -1.60, -0.58))))
    L = Loft([(-4.500, .30, .07, .000), (-4.480, .50, .13, .000), (-4.42, .69, .21, .000), (-4.30, .85, .31, .005), (-4.05, .98, .44, .010), (-3.60, 1.05, .61, .015), (-2.90, 1.07, .79, .020), (-2.00, 1.04, .92, .020), (-1.00, .97, .95, .020), (0.00, .84, .86, .030),
              (1.00, .66, .69, .055), (1.90, .46, .49, .090), (2.70, .30, .33, .130), (3.25, .20, .23, .160), (3.60, .12, .16, .180), (3.80, .04, .08, .190)], n=300, smooth=4)
    # the mouth runs across the whole front and curls up at both ends
    zm = lambda y: np.interp(y, [-4.50, -4.44, -4.36, -4.26, -4.17, -4.10, -4.05], [-.085, -.078, -.060, -.030, .010, .055, .100]).astype(np.float32)  # noqa: E731
    slits = [(-2.92 + 0.20 * i, 0.40 - 0.03 * i) for i in range(5)]
    HI = 7.5                                                       # degrees between the rows of dots, half of it

    def around(P):
        """(angle from straight up in degrees, 0..180; height -1 belly .. 1 back)"""
        a, b, c = L.at(np.clip(P[:, 1], -4.30, 3.45))
        return np.degrees(np.arctan2(np.abs(P[:, 0]) / a, (P[:, 2] - c) / b)), (P[:, 2] - c) / b

    def ridges(P):
        t, _ = around(P)
        r = np.zeros(len(P), np.float32)
        for q in (30, 55, 80):
            r += np.exp(-((t - q - 3 * (P[:, 1] - 0.5) / 4) / 3.2) ** 2)
        return (r * ramp(P[:, 1], -2.9, -1.6) * (1 - ramp(P[:, 1], 2.6, 3.4))).astype(np.float32)

    def slit(P, i):
        y, z = P[:, 1], P[:, 2]
        q, half = slits[i]
        return y - q - 0.22 * (z - 0.05) ** 2 + 0.10 * (z - 0.05), (1 - ramp(np.abs(z - 0.05), half - 0.09, half)) * (np.abs(P[:, 0]) > 0.55)

    def folds(P):
        g = groove(P[:, 2] - zm(P[:, 1]), 0.020, 0.030) * ramp(-P[:, 1], 4.045, 4.10)
        for i in range(5):
            d, on = slit(P, i)
            g = np.maximum(g, groove(d, 0.020, 0.028) * on)
        return g

    def paint(P, N, o):
        x, y, z = P[:, 0], P[:, 1], P[:, 2]
        t, h = around(P)
        n, n2, n3 = NOISE.fbm(P * np.float32(0.9), 3), NOISE.fbm(P * np.float32(7.0), 2), NOISE.fbm(P * np.float32(1.7) + 9, 2)
        out = ramp(L(P), 0.03, 0.13)                                   # the fins
        back, flank, white, dot = (0.150, 0.225, 0.305), (0.265, 0.375, 0.465), (0.945, 0.955, 0.945), (0.840, 0.905, 0.910)
        o["rgb"][:] = lin(flank)
        mixc(o, back, ramp(h, 0.05 + 0.12 * n, 0.95))
        o["rgb"] *= (1 + 0.16 * n + 0.09 * n2)[:, None]
        edge = -0.44 + 0.10 * n + 0.05 * n2 + 0.22 * ramp(y, 1.6, 3.0)
        head = 1 - ramp(y, -3.35, -2.55)
        dark = ramp(h, edge - 0.02, edge + 0.20)                       # where the pattern lies
        # the body: a pale stripe down the side, a row of dots, a stripe ...
        u = (y + 0.05 * n3 + 0.02 * n2) / 0.44
        v = (t + 2.2 * n3) / (2 * HI)
        du, dv = (u - np.floor(u) - 0.5) * 0.44, (v - np.floor(v) - 0.5) * np.radians(2 * HI) * (np.interp(y, L.y, L.a) + np.interp(y, L.y, L.b)) * 0.5
        size = np.interp(y, [-3.0, 0.5, 3.4], [0.058, 0.056, 0.030]) * (1 + 0.35 * n3)
        r = np.hypot(du, dv)
        body = dark * (1 - out) * (1 - head)
        bar = np.abs(u - np.round(u)) * 0.44
        mixc(o, dot, 0.50 * body * (1 - ramp(bar, 0.010, 0.026)) * ramp(NOISE.fbm(P * np.float32(2.6) + 4, 2), -0.55, -0.15))
        mixc(o, dot, 0.95 * body * (1 - ramp(r, size - 0.012, size + 0.012)))
        # the head: many small dots, close together
        d, cid = dots(P + 0.03 * n2[:, None], 6.4, 5)
        top = ramp(h, -0.10 + 0.08 * n, 0.12)
        q = 0.15 + 0.10 * cid
        mixc(o, dot, 0.92 * head * top * (1 - out) * (1 - ramp(d, q, q + 0.10)))
        # the fins: dark above with dots, the big ones white below
        pair = (np.abs(x) > 0.22) & (z < 0.0) & (y < 2.0)                # the fins that come in twos
        pec = out * pair
        up = ramp(N[:, 2], -0.78, -0.55)
        fin = out * np.where(pair, up, 1.0)
        mixc(o, (0.205, 0.300, 0.390), fin)
        d, cid = dots(P * np.float32([1, 1, 1]), 4.6, 8)
        mixc(o, dot, 0.80 * fin * (1 - ramp(d, 0.15 + 0.10 * cid, 0.24 + 0.10 * cid)))
        mixc(o, white, (1 - ramp(h, edge - 0.12, edge + 0.10)) * (1 - out) * (1 - ramp(y, 3.0, 3.6)))
        mixc(o, white, pec * (1 - up))
        # a lighter chin and lip, the smile, the gills
        mixc(o, (0.90, 0.92, 0.91), 0.9 * (1 - ramp(z - zm(y), -0.05, -0.01)) * (1 - ramp(y, -4.10, -3.6)))
        mixc(o, (0.070, 0.095, 0.130), 0.94 * np.exp(-((z - zm(y)) / 0.019) ** 2) * ramp(-y, 4.045, 4.10))
        for i in range(5):
            d, on = slit(P, i)
            mixc(o, (0.095, 0.140, 0.190), 0.78 * np.exp(-(d / 0.018) ** 2) * on * (1 - out))
        for e, s in SIDES:
            d = np.linalg.norm(P - np.float32(EYE[e][0]), axis=1)
            mixc(o, (0.135, 0.205, 0.285), 0.85 * (1 - ramp(d, 0.150, 0.205)))
        for s in (1, -1):                                              # nostrils at the lip
            d = np.hypot((x - s * 0.40) / 1.8, z - zm(y) - 0.052)
            mixc(o, (0.16, 0.21, 0.27), 0.8 * np.clip((0.020 - d) / 0.010, 0, 1) * (y < -4.2))
        o["rough"][:] = 0.34 + 0.08 * n2
    m = Mat((1, 1, 1), 0.34, detail=paint, grain=0.02, wash=0.5)
    F = Soft()
    F.add(lambda P: L(P) + folds(P) - 0.045 * ridges(P), (-1.45, -4.60, -1.35), (1.45, 4.00, 1.45), m, tag="body")
    EYE = {e: (np.array([s * 0.925, -4.02, 0.165]), unit((s * 0.78, -0.61, 0.10))) for e, s in SIDES}
    for e, s in SIDES:                                                   # the eye stands in a soft bump, so that it is seen from the front as well
        q, l = EYE[e]
        F.add(lambda P, q=q, l=l: geo.sphere(P, q - l * 0.045, 0.150), q - 0.3, q + 0.3, m, k=0.12, tag="bump")
        F.add(lambda P, q=q, l=l: geo.torus(P, q + l * 0.066, 0.132, 0.026, frame_of(l)), q - 0.3, q + 0.3, m, k=0.045, tag="lid")
    F.add(lambda P: foil(P, (0, 0.62, 0.62), (0, 0, 1.0), (0, 1.0, 0), 1.12, curve([(0, -.62), (.12, -.50), (.30, -.31), (.50, -.10), (.70, .10), (.85, .27), (.94, .39), (1, .54)], 50), curve([(0, .52), (.10, .38), (.25, .29), (.45, .27), (.65, .33), (.85, .45), (1, .56)], 50), 0.105, least=0.036, round_=0.05),
          (-0.16, -0.2, 0.40), (0.16, 1.35, 1.90), m, k=0.20, tag="dorsal")
    F.add(lambda P: foil(P, (0, 1.95, 0.42), (0, 0, 1.0), (0, 1.0, 0), 0.52, curve([(0, -.26), (.4, -.06), (.75, .10), (1, .28)], 30), curve([(0, .22), (.35, .17), (.7, .21), (1, .29)], 30), 0.055, least=0.034, round_=0.04), (-0.10, 1.55, 0.35), (0.10, 2.35, 1.05), m, k=0.10, tag="second")
    F.add(lambda P: foil(P, (0, 2.10, -0.24), (0, 0, -1.0), (0, 1.0, 0), 0.42, curve([(0, -.22), (.4, -.05), (.75, .10), (1, .26)], 30), curve([(0, .20), (.35, .16), (.7, .20), (1, .27)], 30), 0.050, least=0.034, round_=0.04), (-0.10, 1.75, -0.78), (0.10, 2.45, -0.15), m, k=0.10, tag="anal")
    F.add(lambda P: foil(P, (0, 3.52, 0.185), (0, 0, 1.0), (0, 1.0, 0), 1.75, curve([(0, -.22), (.09, -.42), (.15, -.34), (.26, -.08), (.45, .27), (.65, .60), (.82, .87), (.93, 1.06), (1, 1.27)], 60), curve([(0, .30), (.12, .36), (.30, .54), (.50, .78), (.68, .98), (.80, 1.09), (.90, 1.17), (1, 1.29)], 60), 0.095,
                         least=0.036, tipk=0.45, round_=0.05), (-0.16, 2.80, -0.25), (0.16, 4.95, 2.05), m, k=0.15, tag="upper")
    F.add(lambda P: foil(P, (0, 3.52, 0.180), (0, 0, -1.0), (0, 1.0, 0), 1.10, curve([(0, -.20), (.13, -.38), (.22, -.28), (.37, -.02), (.60, .30), (.82, .56), (.93, .71), (1, .90)], 50), curve([(0, .30), (.15, .35), (.40, .50), (.70, .70), (1, .92)], 50), 0.090, least=0.036, tipk=0.45, round_=0.05),
          (-0.16, 2.85, -1.05), (0.16, 4.60, 0.60), m, k=0.15, tag="lower")
    fw = {}
    for e, s in SIDES:
        o_, sp = np.array([s * 0.86, -1.95, -0.32]), np.array([s * 0.84, 0.42, -0.30])
        fw[e] = C.limb(["fin1_" + e, "fin2_" + e], [0.10, 0.85], o_, sp, soft=0.26)
        F.add(lambda P, o_=o_, sp=sp: foil(P, o_, sp, (0, 1.0, 0.10), 1.85, curve([(0, -.52), (.20, -.46), (.45, -.32), (.68, -.10), (.84, .11), (.94, .29), (1, .50)], 50), curve([(0, .48), (.12, .38), (.35, .33), (.60, .36), (.82, .43), (1, .52)], 50), 0.100, least=0.036, tipk=0.45, round_=0.05),
              np.minimum(o_, o_ + unit(sp) * 1.9) - 0.6, np.maximum(o_, o_ + unit(sp) * 1.9) + 0.6, m, k=0.14, tag="pec")
        o2, s2 = np.array([s * 0.34, 1.05, -0.46]), np.array([s * 0.62, 0.55, -0.56])
        F.add(lambda P, o2=o2, s2=s2: foil(P, o2, s2, (0, 1.0, 0.1), 0.52, curve([(0, -.24), (.4, -.17), (.75, -.03), (1, .20)], 30), curve([(0, .22), (.35, .16), (.7, .18), (1, .22)], 30), 0.050, least=0.034, round_=0.04), np.minimum(o2, o2 + unit(s2) * 0.56) - 0.55, np.maximum(o2, o2 + unit(s2) * 0.56) + 0.55, m, k=0.09, tag="pelvic")

    def wb(P):
        P = np.asarray(P, float)
        W = C.along(P)
        for e, s in SIDES:
            d = (P - [s * 0.86, -1.95, -0.32]) @ unit([s * 0.84, 0.42, -0.30])
            g = (P[:, 0] * s > 0.6) & (d > -0.15) & (P[:, 1] > -2.7) & (P[:, 1] < 0.0) & (P[:, 2] < 0.0)
            if g.any():
                q = ramp(L(P[g].astype(np.float32)), 0.02, 0.16)[:, None]
                W[g] = W[g] * (1 - q) + fw[e](P[g]) * q
        return W
    A.sculpt(F, 0.0208, 15400, weights=wb, keep=0.02)
    for e, s in SIDES:
        eye(A, EYE[e][0] + EYE[e][1] * 0.028, EYE[e][1], 0.144, C.along, iris=(0.24, 0.47, 0.58), white=(0.93, 0.95, 0.95), pupil=0.66, irisr=1.13, density=3.5)
    wave = wag(C, 9.1, -4.50, lambda u: 0.010 - 0.015 * u + 0.085 * u * u, waves=0.85)

    def swim(t, n=126):
        p = t / n
        Y, dx, _ = wave(p)
        T = {b: (0, 0, v) for b, v in Y.items()}
        for e, s in SIDES:
            T["fin1_" + e] = (2 * math.sin(TAU * (p + 0.1)), -s * 3 * math.sin(TAU * (p + 0.2)), 0)
            T["fin2_" + e] = (0, -s * 4 * math.sin(TAU * (p + 0.08)), 0)
        return C.pose(T, (dx, 0, 0.05 * math.sin(TAU * p)))
    return C, [("swim", 126, True, 1.3, swim)], dict(length=9.0)


SEA = {          # name: (maker, texture size, tints, smooth shade voxel)
    "dolphin": (dolphin, 2048, None, 0.02), "whale": (whale, 2048, None, 0.09), "turtle": (turtle, 2048, None, 0.012),
    "clown": (fish("clown"), 512, ((.96, .40, .05), (.97, .97, .95)), None), "tang": (fish("tang"), 512, ((.06, .22, .80), (.98, .82, .10)), None), "butterfly": (fish("butterfly"), 512, ((.99, .82, .12), (.97, .96, .90)), None),
    "manta": (manta, 2048, None, 0.03), "crab": (crab, 1024, None, 0.004), "seal": (seal, 2048, None, 0.014),
    "shark": (shark, 2048, None, 0.02), "whaleshark": (whaleshark, 2048, None, 0.07),
    "hammerhead": (hammerhead, 2048, None, 0.02),
}


def make(n, out, size, lods):
    import asset
    import clips as K
    import paint
    fn, px, tints, vox = SEA[n]
    A = asset.Asset("sea_" + n, None, size(px))
    C, table, info = fn(A)
    A.rig = C
    fs = [p["field"] for p in A.pieces if p["field"]]
    if fs and vox:
        S = paint.Shade(fs, voxel=vox, reach=vox * 10)
        A.shade = lambda P, N: 0.35 + 0.65 * S(P, N)
    A.build(margin=0.0026 if px > 600 else 0.008)
    rows, clips, at = [], [], 0
    for name, nf, loop, v, pose in table:
        M = np.stack([pose(t) for t in range(nf)])
        M = np.concatenate([M, M[:1] if loop else M[-1:]])
        clips.append(dict(name=name, first=at, frames=nf, loop=loop, speed=v, over=0.0))
        at += len(M)
        rows.append(M)
    M = np.concatenate(rows)
    e = K.write_exr(os.path.join(out, f"sea_{n}_bones.exr"), K.to_unreal(M))
    np.save(os.path.join(asset.work(out), f"sea_{n}_bones.npy"), M.astype(np.float32))
    with open(os.path.join(out, f"sea_{n}_clips.json"), "w") as f:
        json.dump(dict(bones=C.names, rows=len(M), fps=K.FPS, clips=clips, **info), f, indent=1)
    small = px <= 600
    if tints:
        tints = [*tints, (.5, .5, .5), (.5, .5, .5)][:4]
    A.write(out, (0.45,) if small and lods else lods, dict(tints=tints, **info))
    print(f"HERO {n}: {A.tris()} triangles, {len(M)} rows, {len(C.names)} bones, texture off by {e:.2g}", flush=True)
