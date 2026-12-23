"""The hero's heads: one friendly face, nine haircuts. Regions: A skin, B hair (and eyebrows), C iris, D hair band, ribbons."""
import math

import numpy as np

import face as F_
import geo
from geo import NOISE, ramp, rot, rx, ry, rz, smax, smin, unit
from hair import C, Hair, Skull, hairline

C_ = C
from paint import Mat, dab
from rig import BI, NB, SIDES

# where hair that swings hangs on the head (head space): the same for every head, so one set of movements fits all
TAIL = np.array([(0, 0.098, 0.318), (0, 0.150, 0.295), (0, 0.172, 0.215), (0, 0.160, 0.120)])
BACK = np.array([(0, 0.070, 0.150), (0, 0.098, 0.060), (0, 0.112, -0.050)])
PLAIT = {e: np.array([(s * 0.112, 0.040, 0.185), (s * 0.172, 0.032, 0.125), (s * 0.190, 0.024, 0.020)]) for e, s in SIDES}


def chains(rig):
    h = lambda p: rig.H0 + p * rig.head_k  # noqa: E731
    rig.chains = dict(tail=h(TAIL), back=h(BACK), plait_l=h(PLAIT["l"]), plait_r=h(PLAIT["r"]))


def seat(rig, shape):
    """Puts the landmarks of a face on the rig: the clips need the eyes and the lids."""
    f = F_.face(**shape)
    rig.eyes, rig.eye_r = np.array([rig.H0 + e * rig.head_k for e in f["eyes"]]), f["eye_r"] * rig.head_k
    u, d = lid_edges(f)
    rig.lid = (float(np.interp(0, *u)) - float(np.interp(0, *d)) + 1.0 - 10.0, 10.0)
    if rig.kind == "child":
        chains(rig)
    return f


def lid_edges(f):
    """The edge of the upper and the lower lid: elevation (degrees) at azimuths across the left eye."""
    c, r = f["eyes"][0], f["eye_r"]
    vs = np.unique(np.concatenate([f["vs"][i] for i in (27, 28, 37)]))
    d = f["V"][vs] - c
    d = d[(f["V"][vs][:, 0] > 0)]
    n = np.linalg.norm(d, axis=1)
    d, n = d[(n > r * 0.99) & (n < r * 1.12) & (d[:, 1] < 0)], n[(n > r * 0.99) & (n < r * 1.12) & (d[:, 1] < 0)]
    az = np.degrees(np.arctan2(d[:, 0], -d[:, 1]))
    el = np.degrees(np.arcsin(np.clip(d[:, 2] / n, -1, 1)))
    xs = np.arange(-60, 61, 7.5)
    up, dn = [], []
    for x in xs:
        i = np.abs(az - x) < 6
        a = el[i & (el > 4)]
        b = el[i & (el <= 4)]
        up.append(a.min() if len(a) else np.nan)
        dn.append(b.max() if len(b) else np.nan)
    res = []
    for q in (up, dn):
        q = np.array(q)
        ok = ~np.isnan(q)
        q = np.interp(xs, xs[ok], q[ok])
        q[1:-1] = 0.25 * q[:-2] + 0.5 * q[1:-1] + 0.25 * q[2:]
        res.append((xs, q))
    return res


def face_weights(f, rig):
    """The face on its own little bones: jaw, corners of the mouth, lids, brows; the neck on the rig's."""
    P = f["V"]
    W = rig.weights(rig.H0 + P * rig.head_k)
    n = len(P)
    top = ramp(P[:, 2], 0.075, 0.12)                 # everything above the neck is head
    keep = np.zeros_like(W)
    keep[:, BI["head"]] = 1
    W = W * (1 - top[:, None]) + keep * top[:, None]
    mz = f["mouth_z"]
    up, lo = np.zeros(n, bool), np.zeros(n, bool)
    up[f["vs"][47]] = True
    lo[f["vs"][48]] = True
    inner = f["inner"]
    # the line from the mouth to the hinge of the jaw
    front = -P[:, 1]
    line = np.interp(front, [0.0, 0.05, 0.12, 0.15], [0.185, 0.168, mz + 0.004, mz])
    corner = np.abs(P[:, 0])
    jaw = ramp(line - P[:, 2], -0.004, 0.026) * ramp(front, 0.01, 0.06) * ramp(P[:, 2], 0.060, 0.100)
    jaw[lo] = 1.0 * (1 - ramp(corner[lo], 0.030, 0.050)) + 0.5 * ramp(corner[lo], 0.030, 0.050)
    jaw[up] = 0.5 * ramp(corner[up], 0.030, 0.050)
    jaw[inner] = ramp(mz - P[inner, 2], -0.004, 0.010)
    s = F_._smooth_vert(jaw, f["counts"], f["flat"], 5)
    free = ~(up | lo | inner)
    jaw[free] = s[free]
    add = {"jaw": jaw}
    for e, sg in SIDES:
        c = np.array([sg * 0.044, -0.138, mz + 0.004])
        d2 = ((P - c) ** 2 / np.array([1.1, 2.0, 1.0]) ** 2).sum(1)
        add["smile_" + e] = np.exp(-d2 / (2 * 0.013 ** 2)) * np.where(inner, 0.0, 1.0) * 0.9
        b = np.array([sg * 0.048, -0.140, 0.270])
        d2 = ((P - b) ** 2 / np.array([2.0, 2.0, 1.0]) ** 2).sum(1)
        add["brow_" + e] = np.exp(-d2 / (2 * 0.011 ** 2)) * 0.75
        c, r = f["eyes"][0 if sg > 0 else 1], f["eye_r"]
        d = P - c
        n_ = np.linalg.norm(d, axis=1)
        el = np.degrees(np.arctan2(d[:, 2], -d[:, 1]))
        near = (1 - ramp(n_ / r, 1.10, 1.34)) * (1 - ramp(np.abs(d[:, 0]) / r, 0.80, 1.02)) * (d[:, 1] < 0.3 * r) * (P[:, 0] * sg > 0)
        mid = 2.0
        add["lidu_" + e] = near * ramp(el, mid, mid + 4) * (1 - ramp(el, 52, 88))
        add["lidd_" + e] = near * ramp(-el, -mid, -mid + 4) * (1 - ramp(-el, 40, 70))
    tot = np.zeros(n)
    for v in add.values():
        tot += v
    sc = np.where(tot > 1, 1 / np.maximum(tot, 1e-9), 1.0)
    W *= (1 - np.minimum(tot, 1.0))[:, None]
    for b, v in add.items():
        W[:, BI[b]] += v * sc
    return W / W.sum(1, keepdims=True)


def skin_paint(f, rig, look):
    H0, k = rig.H0.astype(np.float32), rig.head_k
    mz = f["mouth_z"]
    eyes, er = f["eyes"].astype(np.float32), f["eye_r"]
    nose = f["nose"]
    girl = look.get("lash", 0.5)
    up = lid_edges(f)[0]
    rs = np.random.RandomState(look.get("seed", 3))
    fr = []
    if look.get("freckles"):
        for _ in range(64):
            a, b = rs.uniform(-1, 1), rs.normal(0, 1)
            fr.append((a * 0.070, 0.186 + b * 0.008 - 0.010 * abs(a), rs.uniform(0.0008, 0.0017)))

    def mul(o, w, c):
        o["rgb"] *= 1 + w[:, None] * (np.asarray(c, np.float32) - 1)

    def det(P, N, o):
        q = (P - H0) / k
        ax = np.abs(q[:, 0])
        g = lambda c, s: np.exp(-(((np.stack([ax, q[:, 1], q[:, 2]], 1) - np.float32(c)) / np.float32(s)) ** 2).sum(1) / 2)  # noqa: E731
        o["rgb"] *= 1.0 + 0.02 * NOISE.fbm(q * np.float32(60), 2)[:, None]
        mul(o, g((0.062, -0.118, 0.166), (0.017, 0.03, 0.012)) * look.get("blush", 0.8), (1.02, 0.76, 0.72))
        mul(o, g((0, nose[1], nose[2] + 0.002), (0.013, 0.02, 0.010)) * 0.45, (1.02, 0.82, 0.78))
        mul(o, ramp(ax, 0.105, 0.125) * ramp(q[:, 2], 0.15, 0.17) * 0.5, (1.02, 0.80, 0.76))
        if fr:
            w = np.zeros(len(q), np.float32)
            m = (q[:, 1] < -0.08) & (np.abs(q[:, 2] - 0.185) < 0.04)
            for x, z, r in fr:
                w[m] = np.maximum(w[m], np.clip((r - np.hypot(q[m, 0] - x, q[m, 2] - z)) / 0.0005, 0, 1))
            mul(o, w * 0.55, (0.72, 0.55, 0.45))
        # lips: a little redder, a darker line between them
        t = np.clip(ax / 0.046, 0, 1.3)
        zl = mz + look.get("smile", 1.0) * 0.0075 * t * t
        hgt = np.where(q[:, 2] > zl, 0.0052, 0.0075) * np.sqrt(np.clip(1 - t * t, 0, 1)) + 1e-5
        lip = np.clip(1.5 - np.abs(q[:, 2] - zl) / hgt, 0, 1) * (t < 1) * (q[:, 1] < -0.10)
        mul(o, geo.sm(lip) * look.get("lips", 0.7), look.get("lipc", (0.98, 0.60, 0.56)))
        o["rough"] -= 0.14 * geo.sm(lip)
        # the edge of the lids: a dark line above, rosy below
        for e in (0, 1):
            sg = 1 if e == 0 else -1
            d = (q - eyes[e]) * np.float32([sg, 1, 1])
            r = np.linalg.norm(d, axis=1)
            m = (r < er * 1.16) & (d[:, 1] < 0.2 * er)
            if not m.any():
                continue
            az = np.degrees(np.arctan2(d[m, 0], -d[m, 1]))
            el = np.degrees(np.arcsin(np.clip(d[m, 2] / np.maximum(r[m], 1e-6), -1, 1)))
            edge = np.interp(az, *up)
            a = np.clip(1 - (el - edge) / (3.2 + 4.0 * girl), 0, 1) ** 0.8 * (el > 2) * ramp(np.abs(az), 72, 55)
            a = np.maximum(a, (el > 4) * (np.einsum("ij,ij->i", N[m] * np.float32([sg, 1, 1]), d[m]) < 0) * (1 - ramp(el - edge, 3.0, 8.0)))      # only the rim: the rest shows when the lid is closed
            a = np.clip(a * (0.84 + 0.16 * girl), 0, 1)[:, None]
            o["rgb"][m] *= 1 - a * (1 - np.float32([0.075, 0.055, 0.05]))
            lowr = (el <= 4) * np.clip(1 - (r[m] / er - 1.01) / 0.06, 0, 1)
            x = o["rgb"][m]
            o["rgb"][m] = x * (1 + lowr[:, None] * 0.6 * (np.float32([1.0, 0.66, 0.62]) - 1))
            crease = np.exp(-((el - edge - 19) / 3.0) ** 2) * (el > 5) * ramp(np.abs(az), 70, 35)
            o["rgb"][m] *= (1 - 0.16 * crease)[:, None]
    return Skin(Mat((1, 1, 1), 0.50, 0.0, "A", detail=det, grain=0.0, wash=0.55), f, rig)


class Skin:
    """The skin of a face; inside the mouth it is dark red."""
    wants_uv = True

    def __init__(self, mat, f, rig):
        self.H0, self.k = rig.H0.astype(np.float32), rig.head_k
        self.mat = mat
        self.eyes, self.er = f["eyes"].astype(np.float32), f["eye_r"]
        P, counts = f["V"], f["counts"]
        deep = np.isin(f["fs"], [49])
        st = np.concatenate([[0], np.cumsum(counts)[:-1]])
        c = np.add.reduceat(P[f["flat"]], st) / counts[:, None]
        deep |= np.isin(f["fs"], [47, 48]) & (c[:, 1] > -0.1290)
        self.deep = np.concatenate([np.flatnonzero(counts >= k + 2) for k in range(1, counts.max() - 1)])
        self.deep = deep[self.deep]

    def at(self, p, tri, bary):
        ins = self.deep[tri]
        base = self.mat.detail

        def det(P, N, o):
            base(P, N, o)
            o["rgb"][ins] = np.float32([0.36, 0.050, 0.045])
            o["rough"][ins] = 0.35
        m = self.mat.but(detail=det)
        m.lift = self.lift
        return m

    def lift(self, P):
        """The lids: seen when they are closed, so not in the shade of the fold they lie in when they are open."""
        q = (P - self.H0) / self.k
        w = np.zeros(len(P), np.float32)
        for c in self.eyes:
            d = q - c
            r = np.linalg.norm(d, axis=1) / self.er
            el = np.degrees(np.arctan2(d[:, 2], -d[:, 1]))
            w = np.maximum(w, (1 - ramp(r, 1.14, 1.30)) * (1 - ramp(np.abs(d[:, 0]) / self.er, 0.9, 1.15)) * ramp(el, 2, 8) * (d[:, 1] < 0.5 * self.er))
        return 0.9 * w


class EyePaint:
    """An eye, drawn on the disc of its UV."""
    wants_uv = True

    def __init__(self, sg, look):
        self.sg, self.look = sg, look

    def at(self, p, tri, bary):
        uv = np.einsum("ij,ijk->ik", bary, p["uvd"][p["tri"][tri]])
        look = self.look

        def det(P, N, o):
            x, y = uv[:, 0] * 2 - 1, uv[:, 1] * 2 - 1
            a = F_.eye_angle(x, y)                          # degrees from the middle of the pupil
            g = a / np.maximum(np.hypot(x, y), 1e-5)
            x, y = x * g / 105.0, y * g / 105.0
            th = np.arctan2(y, x)
            R = look.get("iris", 28.0)
            # white: warmer towards the corners, darker under the upper lid
            w = np.float32([0.90, 0.90, 0.89])[None] * (1 - 0.10 * ramp(a, 45, 85))[:, None]
            w = w * (1 - 0.30 * ramp(y * 105, 18, 44))[:, None]
            o["rgb"][:] = geo.sm(w) * 0 + w
            o["mask"][:] = 0
            edge = np.clip((R - a) / 1.6, 0, 1)
            ray = 0.10 * np.sin(th * 23 + 3 * np.sin(th * 5)) + 0.07 * np.sin(th * 41 + 1)
            lum = 0.66 + 0.42 * ramp(-y * 105, -12, R) + ray * ramp(a, 9, 16)
            lum = lum * (1 - 0.72 * ramp(a, R - 5.5, R - 0.5))                    # the dark ring
            lum = lum * (0.55 + 0.45 * ramp(a, 11, 18))
            lum = lum * (1 - 0.42 * ramp(y * 105, 8, 30))                       # the shade of the lid
            i = edge > 0
            o["rgb"][i] = o["rgb"][i] * (1 - edge[i, None]) + edge[i, None] * (0.8 * lum[i, None])
            o["mask"][i, 2] = edge[i]
            pup = np.clip((look.get("pupil", 12.5) - a) / 1.4, 0, 1)
            dab(o, np.arange(len(a)), (0.02, 0.02, 0.025), region=None, k=pup)
            # the light of the sky in it: what makes an eye alive
            hx, hy = x * 105 - self.sg * 0 - 8.5, y * 105 - 9.5
            hl = np.clip((6.4 - np.hypot(hx, hy * 1.08)) / 1.5, 0, 1)
            h2 = np.clip((2.9 - np.hypot(x * 105 + 9.5, y * 105 + 9.0)) / 1.4, 0, 1) * 0.65
            dab(o, np.arange(len(a)), (1.0, 1.0, 1.0), region=None, k=np.maximum(hl, h2))
            o["rough"][:] = 0.06
        return Mat((1, 1, 1), 0.06, 0.0, None, detail=det, grain=0.0, wash=0.0)


def rows1(a):
    return a / np.maximum(np.linalg.norm(a, axis=1, keepdims=True), 1e-9)


def put_face(A, rig, shape, look):
    """Skin, eyes, lashes, brows and teeth. Returns the face and its skull."""
    f = F_.face(**shape)
    H0, k = rig.H0, rig.head_k
    sk = Skull(f)
    Wf = face_weights(f, rig)
    p = A.skin(H0 + f["V"] * k, (f["counts"], f["flat"]), Wf, skin_paint(f, rig, look), uv=f["uv"], density=look.get("density", 1.5))
    # a closed lid is a piece of a ball: its skin, folded away when the eye is open, has the normals for that
    N = geo.vertex_normals(p["V"], p["tri"])
    for i, (e, sg) in enumerate(SIDES):
        d = (p["V"] - H0) / k - f["eyes"][i]
        w = np.clip(p["W"][:, BI["lidu_" + e]] * 1.25, 0, 1)[:, None]
        N = N * (1 - w) + rows1(d) * w
    p["N"] = rows1(N).astype(np.float32)
    # the eyes
    V, tri, uvd = F_.eyeball(f["eye_r"] * k, rings=10, seg=24)
    for i, (e, sg) in enumerate(SIDES):
        Rz = rz(5.0 * sg)
        p = A.skin(V @ Rz.T + H0 + f["eyes"][i] * k, tri, rig.one(V, "eye_" + e), EyePaint(sg, look), uv=uvd[tri], density=look.get("density", 1.5) * 0.9)
        p["uvd"] = uvd
    # brows, lashes, teeth
    Fd = geo.Field()
    h = Hair(Fd, rig, sk, seed=5)
    bz, bw = look.get("brow_z", 0.2745), look.get("brow_w", 0.0040)
    tilt = look.get("brow_tilt", 0.0)
    hairmat = h.mat.but(rgb=(0.86, 0.86, 0.86))
    for e, s in SIDES:
        xs = np.linspace(0.021, 0.080, 8)
        arch = look.get("brow_arch", 0.0065)
        zs = bz + arch * np.sin(np.clip((xs - 0.016) / 0.062, 0, 1) * np.pi * 0.86) - 0.004 * ((xs - 0.021) / 0.059) ** 2 + tilt * (xs - 0.05)
        pts = [sk.onto((s * x, -0.14 + 0.02 * (x / 0.08) ** 2, z), 0.0008) for x, z in zip(xs, zs)]
        nor = [sk.n(p) for p in pts]
        h.lock(pts, nor, bw * 1.15, 0.0026, tip=0.25, root=0.52, fat=0.38, tone=(0.80, 0.80), W="brow_" + e, mat=hairmat, gr=0.0, seed=2)
    lash = look.get("lash", 0.5)
    (xs, el), _ = lid_edges(f)
    dark = Mat((0.07, 0.045, 0.04), 0.6, grain=0.0, wash=0.0)
    for i, (e, s) in enumerate(SIDES):
        c, r = f["eyes"][i], f["eye_r"]
        az = np.linspace(-46, 58, 13)
        ee = np.interp(az, xs, el)
        a, b = np.radians(az), np.radians(ee + 0.8)
        out = np.stack([s * np.sin(a) * np.cos(b), -np.cos(a) * np.cos(b), np.sin(b)], 1)
        t = (az + 46) / 104
        L = r * (0.02 + lash * (0.10 + 0.16 * t ** 1.5)) * np.interp(t, [0, 0.12, 0.90, 1], [0.2, 1, 1, 0.45])
        p0 = c + out * r * 1.025
        p1 = p0 + (out * np.array([1.0, 1, 0.5]) + np.array([s * 0.25 * 1, 0, 0.20])) * L[:, None]
        V_, F2 = [], []
        n = len(az)
        th = 0.0011
        for j in range(n):
            up = np.array([0, 0, 1.0])
            V_ += [p0[j] + up * th, p0[j] - up * th, p1[j] + up * th * 0.35]
        for j in range(n - 1):
            q = 3 * j
            quad = [(q, q + 3, q + 5, q + 2), (q + 1, q + 2, q + 5, q + 4), (q, q + 1, q + 4, q + 3)]
            F2 += [x if s > 0 else x[::-1] for x in quad]
        V_ = np.array(V_)
        Wl = rig.one(V_, "lidu_" + e)
        go = np.repeat(1 - ramp(np.abs(p0[:, 0] - c[0]) / r, 0.80, 1.02), 3)        # at the corners the lid stays where it is
        Wl[:, BI["lidu_" + e]], Wl[:, BI["head"]] = go, 1 - go
        A.skin(H0 + V_ * k, np.array(F2), Wl, dark, density=0.5)
    A.sculpt(Fd, 0.0016 * k, 420, density=0.9, keep=0.0)
    # the mouth: a clean row of upper teeth and a tongue, each its own piece, or they would stretch when the jaw opens
    mz = f["mouth_z"]
    ivory = Mat((0.96, 0.95, 0.92), 0.22, grain=0.0, wash=0.3, detail=lambda P, N, o: o["rgb"].__imul__((1 - 0.10 * np.exp(-((((P[:, 0] - H0[0]) / k / 0.0078 + 0.0) % 1.0 - 0.5) / 0.05) ** 2))[:, None]))
    y0, z0 = f["lipy"] + 0.0115, mz - 0.0010

    def teeth(P):
        y = P[:, 1] - y0 - 12.0 * P[:, 0] ** 2
        zc = P[:, 2] - z0 - 4.5 * P[:, 0] ** 2
        d = smax(np.abs(y) - 0.0026, np.abs(zc) - 0.0072, 0.002)
        return smax(d, np.abs(P[:, 0]) - 0.030, 0.004).astype(np.float32)
    h = Hair(geo.Field(), rig, sk, seed=5)
    h.add(teeth, (-0.034, y0 - 0.006, z0 - 0.012), (0.034, y0 + 0.020, z0 + 0.018), ivory, W=lambda P: 0.85 * rig.one(P, "head") + 0.15 * rig.one(P, "jaw"), tag="teeth")
    A.sculpt(h.F, 0.0012 * k, 320, density=0.7, keep=0.0)
    h = Hair(geo.Field(), rig, sk, seed=5)
    h.add(lambda P: geo.ellipsoid(P, (0, -0.098, mz - 0.0135), (0.020, 0.028, 0.0060)), (-0.026, -0.132, mz - 0.024), (0.026, -0.064, mz - 0.002), Mat((0.80, 0.34, 0.34), 0.35, grain=0.0), W="jaw", tag="tongue")
    A.sculpt(h.F, 0.0016 * k, 140, density=0.5, keep=0.0)
    return f, sk


# ================================================================ haircuts
def swing_back(rig):
    """Hair that hangs over the neck: the head's at the top, its own two bones below."""
    z0, z1, z2 = rig.H0[2] + 0.165 * rig.head_k, rig.H0[2] + 0.075 * rig.head_k, rig.H0[2] - 0.015 * rig.head_k
    back = rig.H0[1]

    def w(P):
        W = np.zeros((len(P), NB))
        b = ramp(P[:, 1] - back, -0.06, 0.02)                   # strands beside the face stay with the head
        a = ramp(-P[:, 2], -z0, -z1) * b
        c = ramp(-P[:, 2], -z1, -z2)
        W[:, BI["head"]] = 1 - a
        W[:, BI["back1"]] = a * (1 - c)
        W[:, BI["back2"]] = a * c
        return W
    return w


def swing_tail(rig):
    pts = rig.H0 + TAIL * rig.head_k

    def w(P):
        _, t, _ = geo.tube(P.astype(np.float32), pts, [0.01] * 4)
        W = np.zeros((len(P), NB))
        q = np.interp(t, [0.02, 0.18, 0.42, 0.60, 0.80], [0, 1, 1.15, 2, 3])
        for i, b in enumerate(("head", "tail1", "tail2", "tail3")):
            W[:, BI[b]] = np.clip(1 - np.abs(np.minimum(q, 3) - i), 0, 1)
        return W
    return w


def swing_plait(rig, e):
    pts = rig.H0 + PLAIT[e] * rig.head_k

    def w(P):
        _, t, _ = geo.tube(P.astype(np.float32), pts, [0.01] * 3)
        W = np.zeros((len(P), NB))
        q = np.interp(t, [0.03, 0.22, 0.45, 0.75], [0, 1, 1.2, 2])
        for i, b in enumerate(("head", "plait1_" + e, "plait2_" + e)):
            W[:, BI[b]] = np.clip(1 - np.abs(np.minimum(q, 2) - i), 0, 1)
        return W
    return w


def scalp_points(h, n, el0, az=(-180, 180), seed=1, lift=0.004):
    """Roots spread evenly over the scalp above an elevation (degrees; may depend on azimuth)."""
    r = np.random.RandomState(seed)
    out = []
    g = math.pi * (3 - math.sqrt(5))
    for i in range(n * 3):
        z = 1 - (i + 0.5) / (n * 1.6)
        if z < -0.6:
            break
        a = math.degrees(i * g) % 360 - 180 + r.uniform(-4, 4)
        e = math.degrees(math.asin(z))
        lim = el0(a) if callable(el0) else el0
        if e > lim and az[0] <= a <= az[1]:
            out.append((a, e))
    return out


def short(h, rig):
    """Short, combed from the crown forward and to the side, with a lifted fringe."""
    S = h.S
    whorl = S.at(172, 48)

    def thick(P):
        return 0.0045 + 0.0075 * ramp(P[:, 2], 0.22, 0.31)
    h.cap(thick, flow=lambda P: 46 * np.arctan2(P[:, 0] - whorl[0], -(P[:, 1] - whorl[1])) + 60 * P[:, 2], tone=0.66)
    lim = lambda a: np.interp(abs(a), [0, 40, 70, 90, 130, 180], [33, 32, 12, 14, -6, -22])  # noqa: E731
    for a, e in sorted(scalp_points(h, 84, lim, seed=4), key=lambda q: q[1]):
        p = S.at(a, e)
        fr = ramp(-p[1], 0.02, 0.11) * ramp(p[2], 0.30, 0.335)
        hi = ramp(p[2], 0.27, 0.34)

        def flow(q, t, fr=fr):
            v = unit(q - whorl)
            o = float(ramp(q[0], 0.030, 0.075))                  # round the temple they turn down and back, or they stick out there
            side = np.array([0.75 * (1 - o), -0.40 + 1.1 * o, 0.25 - 1.15 * o])
            return v * (1 - fr) + side * fr * 1.2 + np.array([0.25 * hi, 0, -0.9 * (1 - hi)])
        L = 0.052 + 0.018 * hi + 0.012 * fr + h.r.uniform(-0.006, 0.006)
        lf = (lambda t, fr=fr, hi=hi: 0.007 + 0.004 * hi + (0.018 * fr + 0.007 * hi) * math.sin(min(t * 1.15, 1) * math.pi * 0.8))
        pts, nor = h.comb(p, flow, L, lf, n=8)
        h.lock(pts, nor, 0.0125 + 0.0035 * hi, 0.0062 + 0.0018 * hi, tip=0.12)
    # the quiff in front
    for i, x in enumerate(np.linspace(-0.062, 0.050, 8)):
        p = S.at(math.degrees(math.atan2(x, 0.09)), 44 - 4 * abs(x) / 0.06, 0.006)
        w = ramp(x, 0.0, 0.05)                                  # towards the temple they lie down, or the last one sticks out
        pts, nor = h.comb(p, lambda q, t, w=w: np.array([0.85 * (1 - ramp(q[0], 0.040, 0.085)), -0.55 + (1.0 + 0.9 * w) * t, 0.55 - (0.9 + 0.7 * w) * t]), 0.075 - 0.014 * w, lambda t, w=w: 0.010 + (0.024 - 0.015 * w) * math.sin(min(t * 1.2, 1) * math.pi * 0.75), n=9)
        h.lock(pts, nor, 0.0150, 0.0085, tip=0.12, tone=(0.66, 0.96))
    return 5200


def curly(h, rig):
    """A mop of fat shining curls, one over the other: rolls on top, small rings in the neck."""
    S = h.S
    h.cap(lambda P: 0.008 + 0.010 * ramp(P[:, 2], 0.18, 0.30), tone=0.34, flow=lambda P: 90 * P[:, 0] + 160 * P[:, 2])
    lim = lambda a: np.interp(abs(a), [0, 40, 66, 84, 112, 180], [36, 30, 14, 14, -24, -38])  # noqa: E731
    r = h.r
    for layer, (count, out) in enumerate(((86, 0.000), (46, 0.012))):
        for a, e in scalp_points(h, count, lim, seed=2 + 9 * layer):
            hi = ramp(e, -16, 40)
            if layer and hi < 0.25:
                continue
            q = r.uniform(0.88, 1.20)
            rad, wide, thick = (0.0125 + 0.0100 * hi) * q, (0.0090 + 0.0072 * hi) * q, (0.0044 + 0.0024 * hi) * q
            p = S.at(a, e, 0.002 + rad * 0.30 + out * (0.4 + hi))
            n = S.n(p)
            side = unit(np.cross(n, np.array([0, 0, 1.0]) + 0.55 * r.normal(size=3)))       # a roll lies along the head and stands out of it
            ax = unit(side + n * r.uniform(-0.55, 0.55) + np.array([0, 0, r.uniform(-0.35, 0.2)]))
            h.roll(p, ax, rad, wide, thick, turns=r.uniform(1.10, 1.6), phase=r.uniform(0, 6))
    for x in (-0.058, -0.026, 0.010, 0.046):                        # some over the forehead
        p = S.at(math.degrees(math.atan2(x, 0.11)), 30 + r.uniform(0, 7), 0.013)
        h.roll(p, unit((r.uniform(-0.6, 0.6), -0.2, -1)), 0.0165, 0.0115, 0.0056, turns=1.45, phase=r.uniform(0, 6))
    return 24000


def spiky(h, rig):
    """Tufts that stand up and lean forward; short at the sides."""
    S = h.S
    h.cap(lambda P: 0.0045 + 0.0085 * ramp(P[:, 2], 0.23, 0.32), tone=0.62, flow=lambda P: 55 * np.arctan2(P[:, 0], P[:, 1] - 0.03))
    r = h.r
    whorl = S.at(178, 52)
    lim = lambda a: np.interp(abs(a), [0, 40, 62, 72, 90, 130, 180], [60, 50, 24, 13, 15, -6, -22])  # noqa: E731
    for a, e in sorted(scalp_points(h, 84, lim, seed=4), key=lambda q: q[1]):       # the sides and the back lie down
        if e > 46:
            continue
        p = S.at(a, e)
        pts, nor = h.comb(p, lambda q, t: unit(q - whorl) + np.array([0, -0.25 * (abs(a) < 110), -0.9]), 0.045 + r.uniform(-0.004, 0.006), lambda t: 0.0065 + 0.006 * t * t, n=7)
        h.lock(pts, nor, 0.0120, 0.0060, tip=0.06, tone=(0.60, 0.92))
    rows = [(-0.124, 5, 0.058, 1.0), (-0.098, 5, 0.054, 1.0), (-0.070, 5, 0.060, 1.0), (-0.036, 5, 0.066, 0.8), (0.000, 5, 0.064, 0.5), (0.034, 4, 0.054, 0.15), (0.062, 3, 0.038, -0.3)]
    for j, (y, n, wx, fwd) in enumerate(rows):                                   # on top they stand, in rows from the forehead to the crown
        for i in range(n):
            x = (i - (n - 1) / 2) / max((n - 1) / 2, 1) * wx + 0.006 * (j % 2) + r.uniform(-0.003, 0.003)
            z = 0.378 - 3.2 * (y + 0.01) ** 2 - 4.5 * x * x
            p = S.onto((x, y, z), 0.002)
            m = S.n(p)
            d0 = unit(m * 0.7 + np.array([0, -0.55 * fwd, 0.85]))
            d1 = unit(np.array([x * 6.5 + 0.22, -0.55 * fwd + 0.15, 0.95]))
            d2 = unit(np.array([x * 4.0 + 0.50, -0.95 * fwd - 0.05, 0.55]))
            L = (0.078 if j < 5 else 0.062) + r.uniform(-0.006, 0.006) - 0.25 * abs(x)
            q = [p - d0 * 0.004, p + d0 * L * 0.36, p + d0 * L * 0.36 + d1 * L * 0.36, p + d0 * L * 0.36 + d1 * L * 0.36 + d2 * L * 0.34]
            pts = bez(np.array(q), np.linspace(0, 1, 9))
            T = np.gradient(pts, axis=0)
            sd = unit(np.cross(unit(d0 + d2), np.array([r.uniform(-0.3, 0.3), 1.0, 0.1])))
            nor = np.cross(sd, T)
            h.lock(pts, nor, 0.0215, 0.0140, tip=0.03, root=1.0, fat=0.14, tone=(0.56, 1.02), k=0.011, gr=0.20, cuts=2.0)
    return 5600


def hang(h, p0, az, low, lift=0.018, over=0.026, n=16, wave=0.0, ph=0.0, freq=13.0, gather=0.0, r0=0.104, y0=0.012, el=(30, 4)):
    """A lock that falls from its root over the side of the head and then straight down to the height `low`."""
    B = h.bare
    u = math.radians(az)
    ear = math.exp(-((abs(az) - 92) / 34.0) ** 2)
    q = [np.asarray(p0, float)]
    lf = lift + (over - lift) * ear
    q.append(B.at(az, el[0], lift + 0.3 * (lf - lift)))
    q.append(B.at(az, el[1], lf))
    e = q[-1]
    d = np.array([math.sin(u), -math.cos(u), 0])
    g = np.array([d[0] * (1 - 0.55 * gather), d[1] * (1 - gather) + gather, 0])
    for z in np.linspace(e[2], low, 4)[1:]:
        t = (e[2] - z) / max(e[2] - low, 1e-6)
        c = np.array([0, y0, 0]) + unit(d * (1 - t) + g * t) * (r0 + 0.010 * t)
        w = min(t * 1.4, 1.0)
        q.append(np.array([e[0] * (1 - w) + c[0] * w, e[1] * (1 - w) + c[1] * w, z]))
    t = np.linspace(0, 1, n)
    pts = bez(np.array(q), t)
    T = np.gradient(pts, axis=0)
    T /= np.linalg.norm(T, axis=1, keepdims=True)
    nor = np.array([B.n(p) if p[2] > 0.16 else unit((p[0], p[1] - y0, 0.0)) for p in pts])
    nor = np.stack([np.convolve(np.pad(nor[:, i], 2, mode="edge"), [0.1, 0.2, 0.4, 0.2, 0.1], "valid") for i in range(3)], 1)
    side = np.cross(T, nor)
    side /= np.maximum(np.linalg.norm(side, axis=1, keepdims=True), 1e-9)
    if wave:
        a = geo.sm((t - 0.25) / 0.35) * wave
        pts = pts + side * (a * np.sin(t * freq + ph))[:, None] + nor * (a * 0.45 * np.cos(t * freq + ph))[:, None]
    return pts, nor


def wavy(h, rig):
    """Long waves down to the shoulder blades, parted on one side."""
    S = h.S
    px = 0.024
    h.cap(lambda P: 0.0090 + 0.004 * ramp(P[:, 2], 0.25, 0.33) - 0.006 * np.exp(-((P[:, 0] - px) / 0.0035) ** 2) * (P[:, 1] < 0.06) * (P[:, 2] > 0.28), flow=lambda P: 230 * P[:, 1] + 70 * np.sin(P[:, 2] * 40), tone=0.66, ears=False,
          line=lambda phi: hairline(phi, front=0.314, temple=0.284, burn=0.175, ear=0.150, nape=0.120))
    w = swing_back(rig)
    r = h.r
    for lay in (0, 1, 2):
        for s in (1, -1):
            n = 8 - (lay == 2)
            for i in range(n):
                f = (i + 0.5 * (lay == 1)) / (n - 1)
                az = s * (58 + 120 * min(f, 1.0))
                y = -0.098 + 0.175 * min(f, 1.0) + 0.006 * lay
                z = 0.384 - 2.6 * (y + 0.01) ** 2
                p0 = S.onto((px + s * (0.004 + 0.016 * lay), y, z), 0.009 + 0.002 * lay)
                low = np.interp(abs(az), [58, 80, 105, 180], [0.052, 0.010, -0.055, -0.085]) + 0.012 * lay + r.uniform(-0.012, 0.010)
                pts, nor = hang(h, p0, az, low, lift=0.014 + 0.0035 * lay, over=0.029 + 0.003 * lay, wave=0.0125 + r.uniform(0, 0.004), ph=1.1 * i + 2.0 * lay + (0 if s > 0 else 2.2), freq=17.0, gather=0.45, r0=0.100 + 0.005 * lay, n=17,
                                y0=0.020)
                pts[:, 1] = np.where((pts[:, 2] < 0.06) & (np.abs(pts[:, 0]) < 0.13), np.maximum(pts[:, 1], np.interp(pts[:, 2], [-0.10, -0.02, 0.06], [0.122, 0.114, 0.0]) * (abs(az) > 95) + pts[:, 1] * (abs(az) <= 95)), pts[:, 1])
                h.lock(pts, nor, 0.0205, 0.0090, tip=0.16, root=0.60, fat=0.62, W=w, tone=(0.62, 0.95), gr=0.16, k=0.005)
    for i in range(9):                                        # a full fringe: out of the parting, low over the forehead, and away past the temple
        f = i / 8
        p = S.onto((px - 0.001 - 0.010 * f, -0.060 - 0.066 * f, 0.37 - 0.036 * f), 0.012 - 0.002 * f)
        pts, nor = h.comb(p, lambda q, t, f=f: np.array([-0.45 - 0.75 * geo.sm(t / 0.35) + 0.60 * geo.sm((t - 0.70) / 0.3), -0.95 + 1.7 * t,
                                                         -0.20 - 0.80 * f * (1 - geo.sm(t / 0.42)) - 0.12 * f - 0.26 * t - 0.95 * geo.sm((t - 0.66) / 0.34)]), 0.215 - 0.010 * f, lambda t: 0.0125 + 0.0045 * math.sin(t * 3.1), n=15)
        h.lock(pts, nor, 0.0190, 0.0078, tip=0.10, tone=(0.66, 0.97))
    for i in range(6):                                        # and the lighter side of it
        f = i / 5
        p = S.onto((px + 0.002 + 0.001 * f, -0.060 - 0.066 * f, 0.37 - 0.034 * f), 0.012 - 0.002 * f)
        pts, nor = h.comb(p, lambda q, t, f=f: np.array([0.45 + 0.60 * geo.sm(t / 0.35) - 0.45 * geo.sm((t - 0.70) / 0.3), -0.80 + 1.7 * t,
                                                         -0.22 - 0.75 * f * (1 - geo.sm(t / 0.45)) - 0.20 * f - 0.35 * t - 0.95 * geo.sm((t - 0.60) / 0.4)]), 0.170 - 0.010 * f, lambda t: 0.0125 + 0.0045 * math.sin(t * 3.1), n=13)
        h.lock(pts, nor, 0.0170, 0.0072, tip=0.10, tone=(0.66, 0.97))
    return 8200


def combed_back(h, rig, root, tone=0.72):
    root = np.asarray(root, float)
    flow = lambda P: 42 * np.arctan2(P[:, 0] - root[0], np.hypot(P[:, 1] - root[1], 0.0) * np.sign(root[1] - P[:, 1]) + (P[:, 2] - root[2]) * 0.8)  # noqa: E731
    return h.cap(lambda P: 0.0080 + 0.0035 * ramp(P[:, 2], 0.24, 0.33), flow=flow, tone=tone, groove=0.0010, soft=0.012)


def ponytail(h, rig):
    """A high ponytail with a coloured band."""
    S = h.S
    r = h.r
    root = TAIL[0]
    combed_back(h, rig, root)
    lim = lambda a: np.interp(abs(a), [0, 40, 66, 90, 130, 180], [42, 36, 16, 14, -12, -22])  # noqa: E731
    for a, e in scalp_points(h, 52, lim, seed=6):
        p = S.at(a, e, 0.008)
        far = np.linalg.norm(p - root)
        if far < 0.045:
            continue
        pts, nor = h.comb(p, lambda q, t: root - q, min(far * 0.95, 0.12), lambda t: 0.0085 + 0.004 * math.sin(t * math.pi), n=9)
        h.lock(pts, nor, 0.0135, 0.0050, tip=0.35, root=0.55, tone=(0.74, 0.80), gr=0.16)
    d = unit(TAIL[1] - TAIL[0])
    R = geo.align((0, 0, 1), d)
    soft = Mat((1, 1, 1), 0.85, 0.0, "D", grain=0.05)
    w = swing_tail(rig)
    h.band(TAIL[0] + d * 0.012, 0.0175, 0.0088, R, soft, W="head")
    ts = np.linspace(0, 1, 12)
    cv = bez(np.array([TAIL[0] - d * 0.01, TAIL[0] + d * 0.035, TAIL[1] + [0, 0.018, 0.002], TAIL[2], TAIL[3], TAIL[3] + [0, -0.022, -0.030]]), ts)
    for i in range(11):
        a = i * 2 * math.pi / 8 if i < 8 else i * 2.1
        m = 1.0 if i < 8 else 0.35
        L = 1.0 - 0.10 * (i % 3) / 2
        c2 = bez(cv, ts * L)
        spread = np.interp(ts, [0, 0.12, 0.45, 0.8, 1], [0.006, 0.014, 0.030, 0.024, 0.008]) * m
        off = np.stack([np.cos(a + 0.5 * ts) * spread, np.sin(a + 0.5 * ts) * spread * 0.75, np.sin(a + 0.5 * ts) * spread * 0.5], 1)
        pts = c2 + off
        n = off / np.maximum(np.linalg.norm(off, axis=1, keepdims=True), 1e-9)
        h.lock(pts, n, 0.0185, 0.0105, tip=0.10, root=0.45, fat=0.45, W=w, tone=(0.64, 0.98), gr=0.14)
    grown = getattr(rig, "kind", "child") == "woman"
    for s in (1, -1):                                         # loose strands beside the face
        for az, el, L, w in ((46, 34, 0.172, 0.0105), (54, 24, 0.150, 0.0095)) if grown else ((46, 34, 0.115, 0.0082),):
            p = S.at(s * az, el, 0.008)
            pts, nor = h.comb(p, lambda q, t, s=s: np.array([s * (0.55 - (0.95 if grown else 0.8) * t), -0.10 + (0.15 if grown else 0.5) * t, -1.0]), L, lambda t: 0.010 + 0.006 * math.sin(t * 2.6), n=12,
                              follow=(lambda t: 1 - 0.8 * t) if grown else 1.0)
            h.lock(pts, nor, w, 0.0052, tip=0.08, tone=(0.7, 0.98))
    fringe(h, 6, 0.016, L=0.062)
    return 6000


def fringe(h, n, px, L=0.06, x0=-0.050, x1=0.050, sweep=-0.8, el=43, w=0.0130):
    S = h.S
    for i, x in enumerate(np.linspace(x0, x1, n)):
        p = S.at(math.degrees(math.atan2(x, 0.10)), el + 3 - 60 * abs(x), 0.008)
        s = np.sign(x - px) * 0.7 if sweep is None else sweep
        pts, nor = h.comb(p, lambda q, t, s=s: np.array([s * (0.5 + 0.5 * t), -0.5, -0.9]), L + 0.008 * math.sin(i * 2.2), lambda t: 0.010 + 0.004 * math.sin(t * 3), n=8)
        h.lock(pts, nor, w, 0.0055, tip=0.14, tone=(0.68, 0.96))


def bez(P, t):
    """A smooth curve through the points P (Catmull-Rom), at t 0..1."""
    P = np.asarray(P, float)
    n = len(P) - 1
    x = np.clip(np.asarray(t, float), 0, 1) * n
    i = np.minimum(x.astype(int), n - 1)
    f = (x - i)[:, None]
    g = lambda j: P[np.clip(j, 0, n)]  # noqa: E731
    a, b, c, d = g(i - 1), g(i), g(i + 1), g(i + 2)
    return 0.5 * (2 * b + (c - a) * f + (2 * a - 5 * b + 4 * c - d) * f ** 2 + (3 * b - a - 3 * c + d) * f ** 3)


def plaits(h, rig):
    """Two plaits with ribbons, a parting in the middle."""
    S = h.S
    for s in (1, -1):
        pass
    h.cap(lambda P: 0.0082 + 0.0030 * ramp(P[:, 2], 0.24, 0.33) - 0.0065 * np.exp(-(P[:, 0] / 0.0035) ** 2) * (P[:, 1] < 0.09) * (P[:, 2] > 0.25), tone=0.72, groove=0.0010,
          flow=lambda P: 30 * np.arctan2(P[:, 1] - 0.045, P[:, 2] - 0.17) * np.sign(P[:, 0]))
    lim = lambda a: np.interp(abs(a), [0, 40, 66, 90, 130, 180], [40, 34, 22, 18, -8, -22])  # noqa: E731
    for a, e in scalp_points(h, 60, lim, seed=12):
        p = S.at(a, e, 0.008)
        s = 1 if p[0] > 0 else -1
        if abs(p[0]) < 0.010:
            continue
        root = PLAIT["l" if s > 0 else "r"][0] + [0, 0.006, 0.012]
        far = np.linalg.norm(p - root)
        if far < 0.03:
            continue
        pts, nor = h.comb(p, lambda q, t, root=root: (root - q) + np.array([0, 0, 0.35 * (1 - t) * far]), min(far, 0.14), lambda t: 0.0085 + 0.003 * math.sin(t * math.pi), n=10)
        h.lock(pts, nor, 0.0130, 0.0048, tip=0.35, root=0.55, tone=(0.74, 0.82), gr=0.16)
    rib = Mat((1, 1, 1), 0.55, 0.0, "D", grain=0.03)
    for e, s in SIDES:
        w = swing_plait(rig, e)
        cv = np.concatenate([PLAIT[e][:1] + [[-s * 0.012, 0, 0.010]], PLAIT[e][:1] + [[s * 0.022, -0.002, -0.004]], PLAIT[e][1:2], (PLAIT[e][1:2] + PLAIT[e][2:]) / 2 + [[s * 0.008, 0, 0]], PLAIT[e][2:]])
        n = 46
        t = np.linspace(0, 1, n)
        c = bez(cv, t)
        T = np.gradient(c, axis=0)
        T /= np.linalg.norm(T, axis=1, keepdims=True)
        o1 = np.cross(T, np.array([0, 1.0, 0]))
        o1 /= np.linalg.norm(o1, axis=1, keepdims=True)
        o2 = np.cross(T, o1)
        size = np.interp(t, [0, 0.15, 0.7, 1], [0.85, 1.0, 0.86, 0.60])
        for j in range(3):                                # the real braid: three strands in a figure of eight
            a = t * 2 * math.pi * 4.2 + j * 2 * math.pi / 3
            pts = c + o1 * (np.sin(a) * 0.0115 * size)[:, None] + o2 * (np.sin(2 * a) * 0.0068 * size)[:, None]
            h.lock(pts, o2 + o1 * 0.001, 0.0106, 0.0092, tip=0.55, root=0.9, fat=0.6, W=w, tone=(0.70, 0.94), k=0.0006, gr=0.12)
        end, d = c[-1], T[-1]
        R = geo.align((0, 0, 1), d)
        h.band(end, 0.0085, 0.0048, R, rib, W=w)
        for q in (1, -1):                                # a bow
            lp = [end, end + [q * 0.013, -0.010, 0.013], end + [q * 0.031, -0.008, 0.013], end + [q * 0.031, -0.006, -0.005], end + [q * 0.012, -0.010, -0.004], end]
            h.add(lambda P, lp=lp: geo.ribbon(P, bez(lp, np.linspace(0, 1, 12)), 0.0075, 0.0016, (0, 1, 0)), end - 0.05, end + 0.05, rib, W=w, tag="bow")
            lp2 = [end + [0, -0.006, 0], end + [q * 0.012, -0.010, -0.016], end + [q * 0.016, -0.008, -0.034]]
            h.add(lambda P, lp=lp2: geo.ribbon(P, lp, [0.005, 0.0065, 0.0075], 0.0014, (0, 1, 0.1)), end - 0.05, end + 0.05, rib, W=w, tag="bow")
        for j in range(5):                                # the tuft below the ribbon
            a = j * 2 * math.pi / 5
            off = np.array([math.cos(a), math.sin(a), 0])
            pts = [end + d * 0.002 * 0, end + d * 0.014 + off * 0.007, end + d * 0.030 + off * 0.0085, end + d * 0.046 + off * 0.003]
            h.lock(bez(pts, np.linspace(0, 1, 7)), [off] * 7, 0.0085, 0.0062, tip=0.08, W=w, tone=(0.72, 0.98))
    for s in (1, -1):
        for i in range(4):
            p = S.onto((s * (0.004 + 0.012 * i), -0.118 + 0.003 * i, 0.335), 0.009)
            pts, nor = h.comb(p, lambda q, t, s=s: np.array([s * (0.55 + 0.6 * t), -0.4 + 0.4 * t, -0.9 + 0.1 * t]), 0.066 + 0.006 * i, lambda t: 0.010 + 0.004 * math.sin(t * 3), n=8)
            h.lock(pts, nor, 0.0115, 0.0052, tip=0.12, tone=(0.70, 0.96))
    return 7600


def afro(h, rig):
    """A big round cloud of tiny curls."""
    S = h.S
    n1 = lambda P: NOISE(P * np.float32(62)) * 0.0048 + NOISE(P * np.float32(120) + 9) * 0.0030  # noqa: E731

    def fn(P):
        d = geo.ellipsoid(P, (0, 0.004, 0.282), (0.170, 0.160, 0.142))
        d = smin(d, geo.ellipsoid(P, (0, 0.050, 0.200), (0.128, 0.094, 0.090)), 0.05) - n1(P)
        phi = np.degrees(np.arctan2(P[:, 0], -(P[:, 1] + 0.02)))
        d = smax(d, hairline(phi, front=0.312, temple=0.290, burn=0.222, ear=0.205, nape=0.125) - P[:, 2] - 0.06 * np.maximum(S.d(P), 0) * 0, 0.030)
        for s in (1, -1):
            d = smax(d, -geo.ellipsoid(P, (s * 0.135, -0.022, 0.196), (0.050, 0.034, 0.036)), 0.016)
        return d

    def cell(P):
        a, b, c = NOISE(P * np.float32(190)), NOISE(P * np.float32(190) + 31), NOISE(P * np.float32(330) + 7)
        return np.abs(a) + np.abs(b) * 0.8 + 0.35 * np.abs(c)

    def det(P, N, o):
        o["rgb"] *= (0.46 + 0.50 * np.clip(cell(P), 0, 1) + 0.16 * NOISE(P * np.float32(62)))[:, None]
    h.add(fn, (-0.19, -0.18, 0.10), (0.19, 0.18, 0.44), h.mat.but(detail=h.detail(det), rough=0.80), bump=lambda P: 0.0022 * np.clip(cell(P), 0, 1), tag="afro")
    return 4600


def buzz(h, rig):
    """Very short, with two lines shaved at the side."""
    def det(P, N, o):
        s = NOISE(P * np.float32(520)) * 0.5 + NOISE(P * np.float32(300) + 5) * 0.4
        o["rgb"] *= (0.86 + 0.34 * s)[:, None]
        for j in (0, 1):
            d = np.abs(P[:, 2] - (0.262 + 0.012 * j) - 0.55 * (P[:, 1] + 0.05) - 0.4 * np.maximum(P[:, 1], -0.02))
            a = np.clip((0.0017 - d) / 0.0006, 0, 1) * (P[:, 0] > 0.05) * (P[:, 1] < 0.060)
            dab(o, np.arange(len(P)), (0.98, 0.98, 0.98), region="A", k=a * 0.85)
    c = h.cap(0.0042, flow=lambda P: P[:, 0] * 0, soft=0.004, groove=0.0)
    c["mat"] = h.mat.but(detail=h.detail(det), rough=0.85, wash=0.8)
    c["bump"] = lambda P: 0.00035 * NOISE(P * np.float32(520))
    return 1800


def bob(h, rig):
    """A straight bob with a fringe and a hair clip."""
    S = h.S
    h.cap(lambda P: 0.012 + 0.004 * ramp(P[:, 2], 0.22, 0.32), ears=False, tone=0.66, flow=lambda P: 70 * np.arctan2(P[:, 0], -(P[:, 1] - 0.0)), line=lambda phi: hairline(phi, burn=0.150, ear=0.140, nape=0.120))
    r = h.r
    for lay in (0, 1):
        for i, a in enumerate(np.linspace(56 + 5 * lay, 304 - 5 * lay, 25 - lay)):
            az = a if a <= 180 else a - 360
            p0 = S.at(az, 66 - 9 * lay, 0.011 + 0.003 * lay)
            low = 0.100 + 0.010 * ramp(abs(az), 120, 180) + 0.004 * lay + r.uniform(-0.002, 0.002)
            pts, nor = hang(h, p0, az, low, lift=0.017 + 0.003 * lay, over=0.034 + 0.003 * lay, r0=0.101 + 0.004 * lay, n=13, y0=0.006)
            pts[-3:, :2] *= np.array([0.985, 0.965, 0.93])[:, None]                # the ends turn in
            h.lock(pts, nor, 0.0180, 0.0080, tip=0.50, root=0.6, fat=0.6, tone=(0.68, 0.90), gr=0.08, k=0.005)
    for lay in (0, 1):                                         # fringe
        for x in np.linspace(-0.066, 0.066, 11):
            p = S.onto((x * 0.55, -0.075 - 0.010 * lay, 0.365), 0.013)
            pts, nor = h.comb(p, lambda q, t, x=x: np.array([x * 5.5, -1.0 + 0.9 * t, -0.25 - 1.0 * t]), 0.112 - 0.006 * lay, lambda t, lay=lay: 0.013 + 0.003 * lay + 0.004 * math.sin(t * 3), n=10)
            h.lock(pts, nor, 0.0125, 0.0055, tip=0.50, root=0.7, fat=0.6, tone=(0.70, 0.93), gr=0.08)
    clip = Mat((1, 1, 1), 0.35, 0.0, "D", grain=0.0)
    p = S.onto((-0.078, -0.085, 0.292), 0.026)
    n = S.n(p)
    t = unit(np.cross(n, (0, 1, 0.5)))
    for q in (1, -1):
        h.add(lambda P, q=q: geo.ellipsoid(P, p + t * q * 0.011, (0.0115, 0.0035, 0.0080), geo.frame(t, np.cross(t, n))), p - 0.03, p + 0.03, clip, tag="clip", k=0.002)
    h.add(lambda P: geo.sphere(P, p + n * 0.001, 0.0048), p - 0.01, p + 0.01, clip.but(rgb=(0.9, 0.9, 0.9)), tag="clip")
    return 6600


BOY, GIRL = dict(lash=0.30, lips=0.45, brow_w=0.0046, seed=3), dict(lash=1.0, lips=0.75, brow_w=0.0034, brow_arch=0.0078, seed=5)
HEADS = {       # name: (haircut, face, look, default tints: skin, hair, iris, band)
    "short": (short, {}, BOY, ((.89, .68, .55), (.30, .17, .09), (.16, .36, .60), (.8, .2, .2))),
    "curly": (curly, {}, dict(BOY, freckles=1), ((.90, .70, .58), (.52, .25, .10), (.22, .46, .28), (.8, .2, .2))),
    "spiky": (spiky, {}, dict(BOY), ((.92, .73, .60), (.88, .66, .30), (.20, .44, .70), (.8, .2, .2))),
    "wavy": (wavy, dict(jaw=0.95), GIRL, ((.90, .69, .56), (.42, .23, .12), (.36, .24, .12), (.9, .4, .6))),
    "ponytail": (ponytail, dict(jaw=0.95), dict(GIRL, freckles=1), ((.93, .74, .62), (.86, .62, .28), (.20, .46, .66), (.92, .25, .45))),
    "plaits": (plaits, dict(jaw=0.95), dict(GIRL, seed=9, freckles=1), ((.92, .72, .60), (.70, .28, .10), (.26, .50, .34), (.20, .62, .80))),
    "afro": (afro, dict(lips=0.80, nose_w=1.0), dict(BOY, lash=0.6, lips=0.6), ((.45, .27, .17), (.10, .065, .05), (.26, .14, .07), (.95, .75, .2))),
    "buzz": (buzz, dict(lips=0.75, nose_w=0.95), BOY, ((.62, .40, .27), (.10, .07, .055), (.28, .16, .08), (.8, .2, .2))),
    "bob": (bob, dict(jaw=0.96, eye_open=0.95), GIRL, ((.91, .73, .58), (.07, .055, .06), (.22, .12, .07), (.95, .30, .35))),
}


def head(A, rig, name):
    cut, shape, look, _ = HEADS[name]
    f, sk = put_face(A, rig, shape, look)
    Fd = geo.Field()
    Fd.W = "head"
    h = Hair(Fd, rig, sk, seed=sum(map(ord, name)))
    h.bare = h.S = Skull(F_.face(**dict(shape, ear=0.25)))        # the head without ears: hair is combed past them, not over them
    tris = cut(h, rig)
    for q in Fd.parts:                                            # the sculpt is what lies under the hairs: darker, dull
        if q["mat"] is not None and q["mat"].region == "B" and q.get("tag") != "curl":
            q["mat"] = q["mat"].but(rough=0.72)
    A.sculpt(Fd, 0.0022 if name not in ("curly", "plaits") else 0.0019, tris, flag=1.0, keep=0.02)
    A.strands = hairs(h, rig, name)
    return f


def hairs(h, rig, name):
    """The loose hairs over a haircut."""
    import strands
    kw = dict(short=dict(per=4, longer=(0.0, 0.26)), spiky=dict(per=4, longer=(0.0, 0.16), loose=0.5), curly=dict(), wavy=dict(per=4, longer=(0.0, 0.08)), ponytail=dict(per=3, longer=(0.0, 0.12)), plaits=dict(per=3, longer=(0.0, 0.08), loose=0.2),
              bob=dict(per=3, longer=(-0.02, 0.03), loose=0.1), afro={}, buzz={}).get(name, dict(per=3))
    C = strands.dress(h, rig, name, **kw)
    if name == "afro":                                  # a cloud: short curls out of the surface everywhere
        S = h.S
        n = 1500 if name == "afro" else 420
        P, N = [], []
        for a, e in scalp_points(h, n, (lambda a: np.interp(abs(a), [0, 40, 66, 84, 112, 180], [30, 26, 12, 12, -28, -40])), seed=8):
            u = np.array([math.sin(math.radians(a)) * math.cos(math.radians(e)), -math.cos(math.radians(a)) * math.cos(math.radians(e)), math.sin(math.radians(e))])
            s = 0.25
            for _ in range(40):                                    # down to the sculpt itself
                s -= float(h.F.eval((h.w(C_ + u * s))[None].astype(np.float32))[0]) / h.k * 0.8
            P.append(C_ + u * s)
            N.append(u)
        strands.fuzz(C, h, rig, P, N, 0.026 if name == "afro" else 0.024, 0.024, spread=0.45, kinds=strands.FUZZ + strands.WAVE)
    return C.done()
