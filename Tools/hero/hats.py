"""The hero's hats. Each fits every head: the hair above the rim is drawn in under the hat by the material (HideHair), see tuck().
Regions: A main colour, B second colour."""
import math

import numpy as np

import face as F_
import geo
from geo import NOISE, ramp, rot, rx, ry, rz, smax, smin, unit
from hair import Hair, Skull
from paint import Mat, dab
from rig import BI
from wear import BOLT, BRASS, DARK, STAR5, STEEL, WHITE, cotton, decal, line, poly, stitch, text

# ---------------------------------------------------------------- hair under a hat
BLOCK_C, BLOCK_R = np.array([0.0, -0.028, 0.250]), np.array([0.1145, 0.1390, 0.1390])       # the hatter's block: the skull and a thin layer of hair


def tucked(P, mode):
    """How far a point of the hair (head space) is drawn in: mode 1 = a hat (everything above its rim), 2 = a helmet (everything above the neck), 3 = a closed
    helmet (all of it, plaits and long hair too)."""
    P = np.asarray(P, float)
    rim = P[:, 2] - (0.262 - 0.22 * P[:, 1] - 0.50 * np.maximum(P[:, 1] - 0.130, 0))            # (lower for a ponytail, so it comes out under the brim)
    if mode >= 1.5:
        rim = P[:, 2] - 0.090
    if mode >= 2.5:
        rim = P[:, 2] + 9.0
    return geo.sm((rim + 0.014) / 0.028)


def tuck(V, flag, rig, mode):
    """The material's HideHair: hair goes in to the block. V in the space of the figure. Returns the points and how much they were tucked."""
    q = (V - rig.H0) / rig.head_k
    w = tucked(q, mode) * (np.asarray(flag) > 0.5)
    d = q - BLOCK_C
    r = np.sqrt(((d / BLOCK_R) ** 2).sum(1))
    t = BLOCK_C + d / np.maximum(r, 1.0)[:, None]
    q = q + (t - q) * w[:, None]
    return rig.H0 + q * rig.head_k, w


# ---------------------------------------------------------------- helpers
def patch(fn, nu, nv, u=(0, 1), v=(0, 1)):
    """A sheet from a function (u, v) -> point: V, quads."""
    U, W = np.meshgrid(np.linspace(*u, nu), np.linspace(*v, nv))
    V = np.array([fn(a, b) for a, b in zip(U.ravel(), W.ravel())], float)
    i = np.arange(nu * nv).reshape(nv, nu)
    return V, np.stack([i[:-1, :-1].ravel(), i[:-1, 1:].ravel(), i[1:, 1:].ravel(), i[1:, :-1].ravel()], 1)


def outward(V, Q, c):
    n = np.cross(V[Q[:, 1]] - V[Q[:, 0]], V[Q[:, 2]] - V[Q[:, 0]])
    m = V[Q].mean(1) - c
    return Q if np.einsum("ij,ij->i", n, m).mean() > 0 else Q[:, ::-1]


class Hatter:
    """The field in head space, with the dome everything starts from."""

    def __init__(self, A, rig, skull):
        self.A, self.rig, self.S = A, rig, skull
        self.F = geo.Field()
        self.F.W = "head"
        self.h = Hair(self.F, rig, skull)
        self.add = self.h.add

    def det(self, fn):
        return self.h.detail(fn)

    def glass(self, V, Q, c=(0, -0.02, 0.24)):
        V = np.asarray(V, float)
        Q = outward(V, Q, np.asarray(c, float))
        self.A.skin(self.h.w(V), Q, self.rig.one(V, "head"), None, glass=True)

    def done(self, voxel, tris, **kw):
        self.A.sculpt(self.F, voxel * self.rig.head_k, tris, **kw)


def rimz(P, z0=0.262, k=0.22):
    """Height above the plane of a hat's rim: low at the back, high on the forehead."""
    return P[:, 2] - (z0 - k * P[:, 1])


def ell(c, r):
    c, r = np.float32(c), np.float32(r)
    return lambda P: geo.ellipsoid(P, c, r)


# ================================================================ the hats
def cap(H):
    """A baseball cap with a star."""
    dome = ell((0, -0.020, 0.262), (0.1245, 0.1520, 0.1370))

    def det(P, N, o):
        a = np.degrees(np.arctan2(P[:, 0], -(P[:, 1] + 0.02)))
        top = P[:, 2] > 0.30
        for c in (0, 60, 120, 180):                             # six panels
            d = np.minimum(np.abs(np.abs(a) - c), 999) * math.pi / 180 * np.hypot(P[:, 0], P[:, 1] + 0.02)
            m = np.exp(-(d / 0.0012) ** 2) * 0.35 * (rimz(P) > 0.004)
            o["rgb"] *= (1 - m)[:, None]
            stitch(o, d - 0.0045, P[:, 2], (0.9, 0.9, 0.9), k=0.35)
        for c in (30, 90, 150):                                  # eyelets
            for s in (1, -1):
                t = math.radians(c * s)
                q = np.float32([math.sin(t) * 0.088, -0.02 - math.cos(t) * 0.108, 0.356])
                d = np.linalg.norm(P - q, axis=1)
                dab(o, (d < 0.0048) & top, (0.80, 0.80, 0.80), region="A")
                dab(o, (d < 0.0024) & top, (0.08, 0.08, 0.08), region=None)
        f = (P[:, 1] < -0.06)
        d = poly(P[:, 0] / 0.030, (P[:, 2] - 0.328) / 0.030, STAR5) * 0.030 - 0.003
        on = np.flatnonzero(f)
        dab(o, on, WHITE, region=None, k=np.clip(0.5 - d[on] / 0.0008, 0, 1))
        d2 = d + 0.0052
        dab(o, on, (1, 1, 1), region="B", k=np.clip(0.5 - d2[on] / 0.0008, 0, 1))
    m = cotton(region="A", detail=H.det(det), rough=0.82)
    H.add(lambda P: smax(dome(P), -rimz(P), 0.006), (-0.13, -0.18, 0.20), (0.13, 0.14, 0.41), m, tag="dome")
    H.add(lambda P: smax(dome(P) - 0.0030, np.abs(rimz(P) - 0.008) - 0.008, 0.004), (-0.135, -0.18, 0.20), (0.135, 0.145, 0.33), m.but(detail=None, rgb=(0.9, 0.9, 0.9)), tag="band", k=0.002)
    H.add(lambda P: geo.ellipsoid(P, (0, -0.02, 0.4005), (0.0105, 0.0105, 0.0055)), (-0.012, -0.032, 0.39), (0.012, -0.008, 0.41), cotton(region="B"), tag="button")

    def visor(P):
        # it starts all along the rim of the band, and bends down on its way out
        u, v = P[:, 0] / 0.1275, -(P[:, 1] + 0.020) / 0.1550
        rho = np.hypot(u, v)
        out = np.maximum(rho - 1, 0) * 0.145
        z = 0.2655 + 0.22 * (0.020 + 0.155 * v / np.maximum(rho, 0.2)) - 0.10 * out - 3.2 * out ** 2 - 3.0 * P[:, 0] ** 2 * ramp(out, 0.0, 0.045)
        d = np.abs(P[:, 2] - z) * 0.90 - 0.0030
        e = np.hypot(P[:, 0] / 1.0, np.minimum(P[:, 1] + 0.135, 0) / 0.98 * 0.92)
        d = smax(d, (e - 0.104), 0.004)
        return smax(d, np.maximum(P[:, 1] + 0.085, (0.95 - rho) * 0.14), 0.004)

    def vd(P, N, o):
        e = np.hypot(P[:, 0], np.minimum(P[:, 1] + 0.135, 0) * 0.94)
        for c in (0.098, 0.090, 0.082, 0.074):
            stitch(o, e - c, np.arctan2(P[:, 0], -P[:, 1] - 0.12) * 0.1, (0.85, 0.85, 0.85), k=0.4)
        o["rgb"][N[:, 2] < -0.2] *= 0.82
    H.add(visor, (-0.112, -0.258, 0.225), (0.112, -0.075, 0.32), cotton(region="B", detail=H.det(vd), rough=0.8), tag="visor", k=0.003)
    H.done(0.0021, 2600)


def knit(pitch=0.0105, h=0.0011):
    """Stocking stitch: rows of little Vs."""
    def fn(P):
        a = np.arctan2(P[:, 0], -(P[:, 1] + 0.02))
        r = 0.125
        u = a * r / pitch
        fu = np.abs((u % 1.0) - 0.5)
        v = P[:, 2] / (pitch * 0.72) + fu * 1.6
        return (h * (np.sin(np.clip(fu * 2, 0, 1) * math.pi) ** 0.5 * (0.65 + 0.35 * np.sin(v * 2 * math.pi)))).astype(np.float32)
    return fn


def beanie(H):
    """A knitted hat with a turned-up edge and a pompom."""
    kn = knit()

    def kd(P, N, o):
        o["rgb"] *= (0.80 + 190 * kn(P))[:, None]
        for z, reg in ((0.331, "B"), (0.349, "B")):
            line(o, rimz(P, 0.262) - (z - 0.262), 0.0052, (1, 1, 1), region=reg)
    wool = Mat((1, 1, 1), 0.92, 0.0, "A", detail=H.det(kd), grain=0.06, wash=1.2)
    dome = ell((0, -0.016, 0.268), (0.1255, 0.1525, 0.1480))
    H.add(lambda P: smax(dome(P) - 0.0016 * NOISE(P * np.float32(26)), -rimz(P, 0.264), 0.006), (-0.135, -0.185, 0.21), (0.135, 0.15, 0.43), wool, bump=kn, tag="dome")
    rib = lambda P: (0.0016 * np.abs(np.sin(np.arctan2(P[:, 0], -(P[:, 1] + 0.016)) * 34))).astype(np.float32)  # noqa: E731
    H.add(lambda P: smax(dome(P) - 0.0082, np.abs(rimz(P, 0.264) - 0.0165) - 0.0185, 0.013) - rib(P), (-0.145, -0.19, 0.20), (0.145, 0.155, 0.35),
          Mat((0.97, 0.97, 0.97), 0.92, 0.0, "A", detail=H.det(lambda P, N, o: o["rgb"].__imul__((0.80 + 130 * rib(P))[:, None])), grain=0.05), tag="fold")
    fl = lambda P: 0.0045 * NOISE(P * np.float32(95)) + 0.0035 * NOISE(P * np.float32(170))  # noqa: E731
    H.add(lambda P: geo.sphere(P, np.float32([0, -0.012, 0.438]), 0.030) - fl(P), (-0.04, -0.052, 0.395), (0.04, 0.03, 0.48),
          Mat((1, 1, 1), 0.95, 0.0, "B", detail=H.det(lambda P, N, o: o["rgb"].__imul__((0.86 + 45 * fl(P))[:, None])), grain=0.08), tag="pom")
    H.done(0.0021, 2800)


def crown(H):
    """A king's crown: gold points with gems, velvet inside, a band of ermine."""
    gold = Mat((0.95, 0.73, 0.28), 0.26, 1.0, grain=0.03, wash=0.8)
    C0, rx0, ry0 = np.float32([0, -0.022, 0]), 0.119, 0.1455

    def polar(P):
        q = P - C0
        return np.arctan2(q[:, 0] / rx0, -q[:, 1] / ry0), (np.hypot(q[:, 0] / rx0, q[:, 1] / ry0) - 1) * 0.130
    n = 8

    def band(P):
        a, r = polar(P)
        z = rimz(P, 0.270, 0.12)
        f = np.abs(((a * n / (2 * math.pi)) + 0.5) % 1.0 - 0.5) * 2           # 0 on a point, 1 between two
        top = 0.036 + 0.052 * np.clip(1 - f * 1.12, 0, 1) ** 1.15
        lean = r - 0.16 * np.maximum(z - 0.02, 0)
        d = np.abs(lean) - 0.0042
        return smax(smax(d, (z - top) * 0.72, 0.004), -z, 0.003)
    H.add(band, (-0.155, -0.20, 0.25), (0.155, 0.15, 0.40), gold, tag="gold")
    H.add(lambda P: np.hypot(polar(P)[1] - 0.004, rimz(P, 0.270, 0.12) - 0.033) - 0.0036, (-0.145, -0.19, 0.26), (0.145, 0.14, 0.36), gold, tag="gold", k=0.002)
    fur = lambda P: 0.0022 * NOISE(P * np.float32(110)) + 0.0012 * NOISE(P * np.float32(210))  # noqa: E731

    def spots(P, N, o):
        a, r = polar(P)
        z = rimz(P, 0.270, 0.12)
        for j, (zz, sh) in enumerate(((0.012, 0.0), (-0.002, 0.5))):
            u = ((a * 11 / (2 * math.pi) + sh) % 1.0 - 0.5) * 2 * math.pi * 0.130 / 11
            d = np.hypot(u / 0.0032, (z - zz) / 0.0062) - 1
            dab(o, d < 0, (0.08, 0.07, 0.07), region=None)
    H.add(lambda P: np.hypot(polar(P)[1] - 0.001, (rimz(P, 0.270, 0.12) - 0.004) * 0.72) - 0.0125 - fur(P), (-0.155, -0.20, 0.24), (0.155, 0.15, 0.34),
          Mat((0.95, 0.94, 0.90), 0.95, detail=H.det(spots), grain=0.08, wash=1.2), tag="ermine", bias=0.0005)
    H.add(lambda P: smax(ell((0, -0.022, 0.270), (0.116, 0.142, 0.132))(P) - 0.0035 * np.abs(np.sin(polar(P)[0] * 4)) * ramp(P[:, 2], 0.40, 0.33), 0.285 - P[:, 2], 0.004), (-0.13, -0.17, 0.27), (0.13, 0.13, 0.415),
          Mat((1, 1, 1), 0.85, 0.0, "A", grain=0.06, wash=1.3), tag="velvet")
    H.add(lambda P: geo.sphere(P, np.float32([0, -0.022, 0.412]), 0.0135), (-0.02, -0.04, 0.39), (0.02, 0.0, 0.43), gold, tag="knob", k=0.003)
    gem = Mat((1, 1, 1), 0.10, 0.0, "B", grain=0.0, wash=0.3)
    for i in range(n):
        a = i * 2 * math.pi / n
        d = np.array([math.sin(a) * rx0, -math.cos(a) * ry0, 0])
        o = unit([math.sin(a) / rx0, -math.cos(a) / ry0, 0])
        z = 0.270 - 0.12 * (d[1] - 0.022)
        c = d + C0 + o * 0.0070 + [0, 0, z + 0.050]
        R = geo.frame(np.cross([0, 0, 1.0], o), [0, 0, 1.0])
        H.add(lambda P, c=c, R=R: geo.ellipsoid(P, c, (0.0082, 0.0055, 0.0105), R), c - 0.013, c + 0.013, gem, tag="gem")
        t = d * 1.0 + C0 + o * 0.0125 + [0, 0, z + 0.0885]
        H.add(lambda P, t=t: geo.sphere(P, t, 0.0078), t - 0.01, t + 0.01, gold, tag="ball", k=0.002)
    H.done(0.0019, 3600)


def shell(outer, inner, P, k=0.002):
    return smax(outer(P), -inner(P), k)


def racing(H):
    """A racing helmet, the visor up."""
    c, ro, ri = (0, -0.020, 0.232), (0.1535, 0.1760, 0.1700), (0.1400, 0.1620, 0.1560)
    out, inn = ell(c, ro), ell(c, ri)

    def window(P):
        z = P[:, 2] - 0.2300
        w = 0.1180 - 0.10 * np.maximum(-z, 0)
        d = np.maximum(np.abs(P[:, 0]) - w, np.abs(z) - 0.060 + 0.9 * P[:, 0] ** 2)
        q = np.stack([np.maximum(np.abs(P[:, 0]) - w + 0.030, 0), np.maximum(np.abs(z) - 0.030 + 0.9 * P[:, 0] ** 2, 0)], 1)
        d = np.maximum(np.linalg.norm(q, axis=1) - 0.030, -1).astype(np.float32)
        return np.maximum(d, P[:, 1] + 0.045)

    def base(P):
        d = out(P)
        ch = geo.ellipsoid(P, (0, -0.095, 0.142), (0.092, 0.100, 0.052))           # the chin bar comes forward
        return smin(d, ch, 0.030)

    def body(P):
        d = smax(base(P), -inn(P), 0.003)
        d = smax(d, -smin(inn(P), geo.ellipsoid(P, (0, -0.088, 0.145), (0.080, 0.088, 0.060)), 0.02), 0.003)
        d = smax(d, -window(P), 0.005)
        return smax(d, 0.094 + 0.10 * np.maximum(P[:, 1], 0) - P[:, 2], 0.006)

    def det(P, N, o):
        up = P[:, 2] > 0.20
        x = np.abs(P[:, 0])
        dab(o, np.arange(len(P)), (1, 1, 1), region="B", k=np.clip(0.5 - (x - 0.030) / 0.0008, 0, 1) * up)
        line(o, np.where(up, x - 0.0355, 1), 0.0024, WHITE, region=None)
        z = P[:, 2] - 0.160 - 0.10 * P[:, 1]                         # a band around the jaw
        line(o, np.where(~up | (P[:, 1] > 0), z, 1), 0.0095, (1, 1, 1), region="B")
        line(o, np.where(~up | (P[:, 1] > 0), z - 0.0150, 1), 0.0022, WHITE, region=None)
        for s in (1, -1):                                             # the number at the sides
            q = np.hypot(P[:, 1] - 0.045, P[:, 2] - 0.262)
            on = np.flatnonzero((P[:, 0] * s > 0.06) & (q < 0.045))
            dab(o, on, WHITE, region=None, k=np.clip(0.5 - (q[on] - 0.036) / 0.0008, 0, 1))
            k = np.clip((decal(-s * (P[on, 1] - 0.045) / 0.052 * -1, (P[on, 2] - 0.262) / 0.052, text("7")) - 0.3) / 0.4, 0, 1)
            dab(o, on, (0.07, 0.07, 0.08), region=None, k=k)
        ins = np.einsum("ij,ij->i", N, P - np.float32(c)) < 0
        dab(o, ins, (0.12, 0.12, 0.13), region=None, rough=0.9)
    m = Mat((1, 1, 1), 0.20, 0.0, "A", detail=H.det(det), grain=0.01, wash=0.8)
    H.add(body, (-0.16, -0.205, 0.085), (0.16, 0.165, 0.41), m, tag="shell")
    rub = Mat((0.07, 0.07, 0.075), 0.6, grain=0.02)
    H.add(lambda P: smax(smax(np.abs(window(P)) - 0.0042, np.abs(out(P)) - 0.0055, 0.002), P[:, 1] + 0.052, 0.002), (-0.13, -0.205, 0.15), (0.13, -0.045, 0.31), rub, tag="seal", bias=0.001)
    H.add(lambda P: smax(np.abs(base(P) + 0.004) - 0.0065, np.abs(P[:, 2] - 0.094 - 0.10 * np.maximum(P[:, 1], 0)) - 0.0055, 0.002), (-0.155, -0.20, 0.08), (0.155, 0.16, 0.12), rub, tag="edge")
    for s in (1, -1):                                        # hinges and air holes
        H.add(lambda P, s=s: geo.capsule(P, (s * 0.146, -0.040, 0.262), (s * 0.160, -0.040, 0.262), 0.0150, 0.0130), (min(s * 0.12, s * 0.18), -0.06, 0.24), (max(s * 0.12, s * 0.18), -0.02, 0.285), STEEL, tag="hinge")
        H.add(lambda P, s=s: geo.box(P, (s * 0.026, -0.192, 0.134), (0.013, 0.012, 0.0045), 0.003), (s * 0.026 - 0.02, -0.21, 0.125), (s * 0.026 + 0.02, -0.175, 0.145), rub, tag="vent")
    H.done(0.0024, 3400)
    # the visor, turned up around the hinges
    piv = np.array([0, -0.040, 0.262])
    R = rx(-60)

    def vis(u, v):
        a, e = math.radians(u), v
        z = -0.032 + e
        s = math.sqrt(max(1 - (z / ro[2]) ** 2, 0))
        p = np.array([(ro[0] + 0.0035) * math.sin(a) * s, c[1] - (ro[1] + 0.0035) * math.cos(a) * s, c[2] + z])
        q = piv + R @ (p - piv)
        q[2] += 0.004
        return q
    V, Q = patch(vis, 25, 7, (-78, 78), (-0.028, 0.072))
    H.glass(V, Q, c)


def pilotcap(H):
    """A leather flying cap with ear flaps, goggles pushed up on the forehead."""
    B = H.bare

    def line_(P):
        """Below 0 where the cap is: the edge runs over the forehead, down before the ears, to the straps."""
        a = np.degrees(np.arctan2(P[:, 0], -(P[:, 1] + 0.02)))
        zc = np.interp(np.abs(a), [0, 35, 55, 66, 74, 96, 116, 130, 180], [0.302, 0.300, 0.286, 0.240, 0.150, 0.118, 0.150, 0.162, 0.160]).astype(np.float32)
        return zc - P[:, 2]

    def capf(P):
        d = B.d(P) - 0.0175
        for s in (1, -1):
            d = smin(d, geo.ellipsoid(P, (s * 0.112, -0.008, 0.196), (0.0300, 0.042, 0.054)), 0.020)
        return smax(d, line_(P), 0.008)

    def det(P, N, o):
        x = np.abs(P[:, 0])
        hi = P[:, 2] > 0.22
        for c in (0.0, 0.052):
            d = x - c - (0.06 * (P[:, 2] - 0.39) if c else 0)
            o["rgb"] *= (1 - 0.42 * np.exp(-(d / 0.0013) ** 2) * hi)[:, None]
            for q in (-0.0055, 0.0055):
                stitch(o, np.where(hi, d - q, 1), P[:, 1] + P[:, 2], (0.85, 0.66, 0.40), k=0.6)
        n = NOISE.fbm(P * np.float32(30), 3)
        o["rgb"] *= (1 + 0.18 * n)[:, None]
        for s in (1, -1):                                        # the round ear pieces
            d = np.hypot(P[:, 1] + 0.008, P[:, 2] - 0.196)
            m = P[:, 0] * s > 0.10
            o["rgb"] *= (1 - 0.40 * np.exp(-((d - 0.030) / 0.0014) ** 2) * m)[:, None]
            for i in range(6):
                a = i * math.pi / 3
                dab(o, m & (np.hypot(P[:, 1] + 0.008 - 0.014 * math.cos(a), P[:, 2] - 0.196 - 0.014 * math.sin(a)) < 0.0026), (0.10, 0.07, 0.05), region=None)
    lea = Mat((1, 1, 1), 0.46, 0.0, "A", detail=H.det(det), grain=0.05, wash=1.3)
    H.add(capf, (-0.155, -0.185, 0.10), (0.155, 0.135, 0.405), lea, bump=lambda P: 0.00022 * NOISE.fbm(P * np.float32(260), 2), tag="cap")
    fur = lambda P: 0.0022 * NOISE(P * np.float32(100)) + 0.0014 * NOISE(P * np.float32(190))  # noqa: E731
    H.add(lambda P: np.hypot(line_(P) * 0.82, capf(P) + 0.001) - 0.0075 - fur(P), (-0.16, -0.19, 0.095), (0.16, 0.14, 0.33), Mat((0.94, 0.88, 0.76), 0.95, grain=0.08, wash=1.3), tag="fur", bias=0.0008)
    for s in (1, -1):                                          # chin straps, hanging open
        pts = [(s * 0.118, -0.018, 0.140), (s * 0.126, -0.028, 0.110), (s * 0.122, -0.036, 0.082)]
        H.add(lambda P, pts=pts: geo.ribbon(P, pts, 0.0080, 0.0018, (s, 0, 0.2)), np.min(pts, 0) - 0.015, np.max(pts, 0) + 0.015, lea.but(detail=None, rgb=(0.85, 0.85, 0.85)), tag="strap", k=0.003)
        H.add(lambda P, pts=pts: geo.box(P, pts[2], (0.004, 0.0095, 0.007), 0.002), np.array(pts[2]) - 0.014, np.array(pts[2]) + 0.014, BRASS, tag="buckle")
    goggles(H, (0, -0.1475, 0.3315), -33, lift=0.020)
    H.done(0.0021, 4200)


def goggles(H, c, tilt, lift=0.020, rim=BRASS, w=0.046, r=0.0375, strap="B", lens=True):
    """Two round glasses with a strap round the head."""
    R = rx(tilt)
    c = np.asarray(c, float)
    pad = Mat((0.12, 0.09, 0.07), 0.75, grain=0.03)
    for s in (1, -1):
        e = c + R @ np.array([s * w, 0.004, 0])
        Re = R @ rz(s * 13)
        ax = Re @ np.array([0, -1.0, 0])
        H.add(lambda P, e=e, ax=ax: smax(geo.capsule(P, e + ax * -0.03, e + ax * 0.03, r + 0.0030), np.maximum((P - np.float32(e)) @ np.float32(ax) - 0.0035, -(P - np.float32(e)) @ np.float32(ax) - 0.022), 0.004), e - 0.06, e + 0.06, pad, tag="pad")
        Rt = geo.align((0, 0, 1), ax)
        H.add(lambda P, e=e, ax=ax, Rt=Rt: geo.torus(P, e + ax * 0.0055, r, 0.0048, Rt), e - 0.06, e + 0.06, rim, tag="rim")
        H.F.parts and H.add(lambda P, e=e, ax=ax: geo.capsule(P, e + ax * 0.0040, e + ax * 0.06, r - 0.0042), e - 0.06, e + 0.06, cut=True, k=0.001)
        inner = Mat((0.16, 0.22, 0.26), 0.12, 0.0, grain=0.0)
        H.add(lambda P, e=e, ax=ax: geo.ellipsoid(P, e + ax * 0.0010, (r - 0.002, r - 0.002, 0.0030), geo.align((0, 0, 1), ax)), e - 0.06, e + 0.06, inner, tag="lens", bias=-0.0005)
        if lens:
            def dome(u, v, e=e, ax=ax, Rt=Rt):
                q = np.array([math.cos(u) * v, math.sin(u) * v, 0.0065 + 0.0085 * (1 - (v / (r - 0.002)) ** 2)])
                return e + Rt @ q
            V, Q = patch(dome, 17, 5, (0, 2 * math.pi), (0.0005, r - 0.002))
            H.glass(V, Q, e - ax * 0.05)
    br = c + R @ np.array([0, -0.004, 0])
    H.add(lambda P: geo.capsule(P, br - R @ np.array([0.012, 0, 0]), br + R @ np.array([0.012, 0, 0]), 0.0048), br - 0.03, br + 0.03, rim, tag="bridge", k=0.004)
    # the strap follows the head
    S = H.bare
    sm_ = Mat((1, 1, 1), 0.75, 0.0, strap, grain=0.04)
    n = np.array([0, math.sin(math.radians(strap_tilt(c))), math.cos(math.radians(strap_tilt(c)))])
    o_ = c + [0, 0.02, 0]

    def st(P):
        d = np.abs(S.d(P) - lift) - 0.0022
        h = np.abs((P - np.float32(o_)) @ np.float32(n)) - 0.0105
        d = smax(d, h, 0.002)
        return smax(d, -(P[:, 1] + 0.100), 0.002)
    H.add(st, (-0.16, -0.105, 0.15), (0.16, 0.15, 0.40), sm_, tag="gstrap", bias=0.0006)


def strap_tilt(c):
    return 20.0


def snorkel(H):
    """A diving mask over the eyes and a snorkel beside the head."""
    c = np.array([0, -0.1440, 0.2120])
    fr = Mat((1, 1, 1), 0.42, 0.0, "A", grain=0.02)
    rub = Mat((1, 1, 1), 0.55, 0.0, "B", grain=0.02)
    S = H.S

    def outline(P, g=0.0):
        """In the plane of the glass: a wide pane with a pocket for the nose."""
        x, z = np.abs(P[:, 0]), P[:, 2] - c[2]
        q = np.stack([np.maximum(x - 0.058, 0), np.maximum(np.abs(z - 0.004) - 0.014, 0)], 1)
        d = np.linalg.norm(q, axis=1) - 0.036
        nose = np.hypot(x * 0.92, np.where(z < -0.004, (z + 0.004) * 0.72, z + 0.004)) - 0.0345
        return smin(d, nose.astype(np.float32), 0.022) - g

    def bend(P):
        return P[:, 1] - 3.2 * P[:, 0] ** 2             # the mask curves round the face
    y0, y1 = -0.176, -0.078
    H.add(lambda P: smax(smax(np.abs(outline(P)) - 0.0048, (y0 - bend(P)), 0.003), bend(P) - y1 - 0.02, 0.002), (-0.12, -0.20, 0.145), (0.12, -0.02, 0.275), rub, tag="skirt")
    H.add(lambda P: smax(np.abs(outline(P) - 0.001) - 0.0078, np.abs(bend(P) - y0 - 0.004) - 0.0075, 0.004), (-0.12, -0.20, 0.145), (0.12, -0.10, 0.275), fr, tag="frame", k=0.001)
    # nothing of the mask inside the face
    H.add(lambda P: S.d(P) + 0.002, (-0.14, -0.19, 0.10), (0.14, 0.1, 0.30), cut=True, k=0.001)
    B = H.bare

    def st(P):
        d = np.abs(B.d(P) - 0.0225) - 0.0024
        h = np.abs(P[:, 2] - 0.218 - 0.10 * (P[:, 1] + 0.05)) - (0.0120 - 0.004 * ramp(P[:, 1], 0.0, -0.08))
        return smax(smax(d, h, 0.002), -(P[:, 1] + 0.082), 0.002)
    H.add(st, (-0.16, -0.09, 0.17), (0.16, 0.14, 0.28), rub, tag="strap")
    for s in (1, -1):
        e = np.array([s * 0.112, -0.083, 0.2155])
        H.add(lambda P, e=e: geo.box(P, e, (0.0080, 0.0110, 0.0135), 0.004), e - 0.02, e + 0.02, fr, tag="buckle", k=0.002)
    # the snorkel on the left: from the mouthpiece round the cheek, up behind the strap
    from heads import bez
    p = bez(np.array([(0.030, -0.172, 0.112), (0.070, -0.158, 0.098), (0.116, -0.098, 0.116), (0.146, -0.052, 0.180), (0.152, -0.028, 0.262), (0.150, -0.016, 0.350), (0.146, 0.002, 0.432)]), np.linspace(0, 1, 18))
    H.add(lambda P: geo.tube(P, p, [0.0118] * 18)[0] - 0.0011 * np.sin(geo.tube(P, p, [0.01] * 18)[1] * 160) * (geo.tube(P, p, [0.01] * 18)[1] < 0.42) * (geo.tube(P, p, [0.01] * 18)[1] > 0.10), p.min(0) - 0.014, p.max(0) + 0.014, fr, tag="tube")
    H.add(lambda P: geo.tube(P, p[-4:], [0.0128] * 4)[0], p[-4] - 0.014, p[-1] + 0.02, Mat((0.98, 0.45, 0.10), 0.45, grain=0.02), tag="top", bias=0.0005)
    t = unit(p[-1] - p[-2])
    H.add(lambda P: geo.capsule(P, p[-1] - t * 0.01, p[-1] + t * 0.05, 0.0086), p[-1] - 0.02, p[-1] + 0.06, cut=True, k=0.001)
    H.add(lambda P: geo.ellipsoid(P, p[0] + [-0.004, 0.004, 0.001], (0.016, 0.010, 0.012)), p[0] - 0.02, p[0] + 0.02, rub, tag="mouthpiece", k=0.005)
    e = p[8]
    H.add(lambda P: geo.box(P, e + [-0.010, 0.002, 0], (0.011, 0.0065, 0.010), 0.003), e - 0.025, e + 0.025, rub, tag="clip", k=0.002)
    H.done(0.0020, 3600)

    def pane(u, v):
        a = 2 * math.pi * u
        # the outline found along a ray
        s = 0.12
        for _ in range(30):
            q = np.array([[math.cos(a) * s, 0, c[2] + 0.002 + math.sin(a) * s]], np.float32)
            s -= float(outline(q)[0]) * 0.8
        x, z = math.cos(a) * s * v, c[2] + 0.002 + math.sin(a) * s * v
        return np.array([x, y0 + 0.003 + 3.2 * x * x, z])
    V, Q = patch(pane, 41, 5, (0, 1), (0.004, 1.0))
    H.glass(V, Q, (0, 0.1, 0.21))


def firehat(H):
    """A firefighter's helmet with a comb, a brim that is long at the back and a gold badge."""
    dome = ell((0, -0.020, 0.264), (0.1300, 0.1570, 0.1400))

    def det(P, N, o):
        line(o, rimz(P, 0.268) - 0.020, 0.0088, (1, 1, 1), region="B")
        line(o, rimz(P, 0.268) - 0.020, 0.0034, (0.82, 0.84, 0.86), region=None, rough=0.25)
        a = np.arctan2(P[:, 0], -(P[:, 1] + 0.02))
        for c in (45, 90, 135):
            d = (np.abs(np.degrees(a)) - c) * math.pi / 180 * 0.12
            o["rgb"] *= (1 - 0.25 * np.exp(-(d / 0.0016) ** 2) * (rimz(P, 0.268) > 0.032))[:, None]
    sh = Mat((1, 1, 1), 0.24, 0.0, "A", detail=H.det(det), grain=0.01, wash=0.9)
    H.add(lambda P: smax(dome(P), -rimz(P, 0.262), 0.006), (-0.14, -0.19, 0.2), (0.14, 0.15, 0.41), sh, tag="dome")

    def brim(P):
        a = np.arctan2(P[:, 0], -(P[:, 1] + 0.020))
        back = 0.5 - 0.5 * np.cos(a)
        w = 0.034 + 0.034 * back ** 2.2
        r = (np.hypot(P[:, 0] / 0.1300, (P[:, 1] + 0.020) / 0.1570) - 1) * 0.143
        z = rimz(P, 0.268) - 0.002 + (0.16 + 0.42 * back) * np.maximum(r, 0)
        d = np.abs(z) * 0.94 - 0.0034
        d = smax(d, r - w, 0.005)
        roll = np.hypot(r - w, z) - 0.0052
        return smin(smax(d, -r - 0.010, 0.002), roll, 0.003)
    H.add(brim, (-0.22, -0.245, 0.15), (0.22, 0.235, 0.33), sh.but(detail=None), tag="brim", k=0.010)

    def comb(P):
        q = P - np.float32([0, -0.020, 0.264])
        r = (np.hypot(q[:, 1] / 0.1570, q[:, 2] / 0.1400) - 1) * 0.148
        d = np.hypot(q[:, 0], np.maximum(r, 0) * 0.62) - 0.0092
        return smax(d.astype(np.float32), -(q[:, 2] - 0.045 - 0.1 * q[:, 1]), 0.010)
    H.add(comb, (-0.02, -0.195, 0.28), (0.02, 0.16, 0.43), sh.but(detail=None), tag="comb", k=0.006)
    # the badge
    c = np.array([0, -0.180, 0.336])
    R = rx(-17)
    gold = Mat((0.96, 0.76, 0.28), 0.28, 1.0, grain=0.02)
    shp = np.array([(-0.8, 0.85), (-0.35, 0.95), (0, 1.12), (0.35, 0.95), (0.8, 0.85), (0.86, 0.1), (0.55, -0.55), (0, -1.0), (-0.55, -0.55), (-0.86, 0.1)]) * 0.036

    def bd(P):
        q = (P - np.float32(c)) @ np.float32(R)
        return smax(poly(q[:, 0], q[:, 2], shp).astype(np.float32), np.abs(q[:, 1] - 4.0 * q[:, 0] ** 2) - 0.0040, 0.003)

    def bp(P, N, o):
        q = (P - np.float32(c)) @ np.float32(R)
        d = poly(q[:, 0], q[:, 2], shp)
        f = N[:, 1] < -0.3
        dab(o, f & (d < -0.0055), (1, 1, 1), region="A", metal=0.0, rough=0.35)
        fl = poly(q[:, 0] / 0.021, (q[:, 2] + 0.002) / 0.021, [(0, 1.15), (0.28, 0.55), (0.50, 0.75), (0.72, 0.0), (0.45, -0.75), (0, -1.0), (-0.45, -0.75), (-0.72, 0.0), (-0.42, 0.42), (-0.20, 0.30)]) * 0.021
        dab(o, f & (fl < 0), (0.99, 0.82, 0.25), region=None, metal=0.0, rough=0.4)
        f2 = poly(q[:, 0] / 0.010, (q[:, 2] + 0.011) / 0.010, [(0, 1.2), (0.6, 0.1), (0.4, -0.8), (0, -1.0), (-0.4, -0.8), (-0.6, 0.1)]) * 0.010
        dab(o, f & (f2 < 0), (0.98, 0.50, 0.12), region=None, metal=0.0, rough=0.4)
    H.add(bd, c - 0.05, c + 0.05, gold.but(detail=H.det(bp)), tag="badge", bias=0.0005)
    H.done(0.0022, 3200)


def astronaut(H):
    """A round space helmet with a clear window."""
    c, r = np.array([0, -0.024, 0.232]), np.array([0.178, 0.190, 0.184])
    out, inn = ell(c, r), ell(c, r - 0.011)

    def win(P):
        q = P - np.float32(c)
        z = q[:, 2] - 0.006
        w = np.stack([np.maximum(np.abs(q[:, 0]) - 0.052, 0), np.maximum(np.abs(z) - 0.034, 0)], 1)
        return np.maximum(np.linalg.norm(w, axis=1) - 0.078, q[:, 1] + 0.030).astype(np.float32)

    def det(P, N, o):
        q = P - np.float32(c)
        ins = np.einsum("ij,ij->i", N, q) < 0
        z = q[:, 2] - 0.075
        line(o, np.where(q[:, 1] > 0.02, z, 1), 0.0075, (1, 1, 1), region="B")
        line(o, np.where(q[:, 1] > 0.02, z - 0.016, 1), 0.0026, (1, 1, 1), region="B")
        d = poly(-q[:, 0] / 0.034, (q[:, 2] - 0.010) / 0.034, STAR5) * 0.034 - 0.002
        b = q[:, 1] > 0.10
        dab(o, np.flatnonzero(b), (1, 1, 1), region="B", k=np.clip(0.5 - d[b] / 0.0009, 0, 1))
        dab(o, ins, (0.86, 0.87, 0.89), region=None, rough=0.85)
    H.add(lambda P: smax(smax(smax(out(P), -inn(P), 0.002), -win(P), 0.005), 0.082 - P[:, 2], 0.006), (-0.19, -0.22, 0.075), (0.19, 0.175, 0.425), Mat((1, 1, 1), 0.26, 0.0, "A", detail=H.det(det), grain=0.01, wash=0.8), tag="shell")
    grey = Mat((0.55, 0.57, 0.60), 0.35, 0.6, grain=0.02)
    H.add(lambda P: smax(np.abs(win(P)) - 0.0062, np.abs(out(P)) - 0.0070, 0.004), (-0.17, -0.225, 0.10), (0.17, -0.045, 0.37), Mat((1, 1, 1), 0.35, 0.0, "B", grain=0.01), tag="frame", bias=0.0006)
    H.add(lambda P: geo.torus(P, (0, 0.000, 0.086), 0.1105, 0.0110, None, 1.0, 1.06), (-0.14, -0.14, 0.06), (0.14, 0.14, 0.11), grey, tag="ring")
    H.add(lambda P: smax(smax(geo.torus(P, (0, 0.000, 0.100), 0.135, 0.030, None, 1.0, 1.06), -inn(P), 0.003), np.abs(P[:, 2] - 0.094) - 0.012, 0.004), (-0.18, -0.18, 0.07), (0.18, 0.18, 0.12), Mat((1, 1, 1), 0.3, 0.0, "A", grain=0.01), tag="base", k=0.004)
    for s in (1, -1):
        x = s * 0.170
        H.add(lambda P, x=x, s=s: smax(geo.capsule(P, (x, 0.000, 0.232), (x + s * 0.012, 0.000, 0.232), 0.032, 0.029), np.abs(P[:, 0] - x - s * 0.006) - 0.014, 0.005), (x - 0.04, -0.04, 0.19), (x + 0.04, 0.04, 0.275), Mat((1, 1, 1), 0.35, 0.0, "B"), tag="pod")
        H.add(lambda P, x=x, s=s: geo.capsule(P, (x + s * 0.012, 0, 0.232), (x + s * 0.020, 0, 0.232), 0.0150, 0.0130), (x - 0.03, -0.02, 0.21), (x + 0.04, 0.02, 0.25), grey, tag="pod")
    H.add(lambda P: geo.capsule(P, (0.180, 0.004, 0.262), (0.188, 0.010, 0.385), 0.0038, 0.0030), (0.17, -0.005, 0.25), (0.20, 0.02, 0.395), grey, tag="antenna")
    H.add(lambda P: geo.sphere(P, np.float32([0.1885, 0.010, 0.392]), 0.0092), (0.175, 0, 0.38), (0.20, 0.02, 0.405), Mat((0.96, 0.25, 0.15), 0.25), tag="antenna", k=0.002)
    H.done(0.0026, 3400)

    def vis(u, v):
        a = u * 2 * math.pi
        # rounded window, projected on the sphere
        x0 = np.array([math.cos(a), math.sin(a)])
        s = 0.16
        for _ in range(30):
            q = np.float32([[c[0] + x0[0] * s, c[1] - 0.15, c[2] + 0.006 + x0[1] * s]])
            s -= float(win(q)[0]) * 0.8
        x, z = x0[0] * s * v, 0.006 + x0[1] * s * v
        y = -math.sqrt(max(1 - (x / (r[0] - 0.002)) ** 2 - (z / (r[2] - 0.002)) ** 2, 0.02)) * (r[1] - 0.002)
        return c + [x, y, z]
    V, Q = patch(vis, 41, 8, (0, 1), (0.003, 1.0))
    H.glass(V, Q, c)


def pirate(H):
    """A pirate captain's hat: the brim turned up in front and behind, a golden anchor and a feather."""
    H.h.R, H.h.H0 = rx(-8), H.h.H0 + np.array([0, -0.033, 0.007]) * H.h.k              # worn a little to the back, so the eyebrows show
    dome = ell((0, -0.018, 0.262), (0.1260, 0.1530, 0.1450))
    felt = Mat((1, 1, 1), 0.86, 0.0, "A", grain=0.07, wash=1.2)
    H.add(lambda P: smax(dome(P), -rimz(P, 0.266, 0.10), 0.006), (-0.14, -0.18, 0.22), (0.14, 0.15, 0.415), felt, tag="dome")
    W = 0.222

    def plan(P):
        """Distance to the lens-shaped edge of the brim, seen from above (minus inside)."""
        x = np.clip(np.abs(P[:, 0]) / W, 0, 0.999)
        w = np.where(P[:, 1] < -0.018, 0.168, 0.160) * (1 - x ** 2.2) ** 0.72 + 0.004
        return (np.abs(P[:, 1] + 0.018) - w) * (0.80 + 0.20 * (1 - x))

    def top(P):
        x = np.abs(P[:, 0]) / W
        f = P[:, 1] < -0.018
        return np.where(f, 0.452 - 0.135 * x ** 1.5 + 0.030 * np.clip((x - 0.75) / 0.25, 0, 1) ** 2, 0.410 - 0.095 * x ** 1.5 + 0.030 * np.clip((x - 0.75) / 0.25, 0, 1) ** 2) + 0.004 * np.sin(x * 9)

    def flaps(P):
        lean = plan(P) - 0.10 * (P[:, 2] - 0.30)
        d = np.abs(lean) - 0.0036
        d = smax(d, P[:, 2] - top(P), 0.003)
        return smax(smax(d, 0.276 - 0.10 * P[:, 1] * 0 - P[:, 2], 0.004), np.abs(P[:, 0]) - W, 0.004)
    H.add(flaps, (-0.235, -0.225, 0.26), (0.235, 0.18, 0.47), felt, tag="flaps")
    H.add(lambda P: smax(smax(np.abs(P[:, 2] - 0.2795) - 0.0040, plan(P), 0.004), np.abs(P[:, 0]) - W, 0.003), (-0.235, -0.2, 0.265), (0.235, 0.17, 0.30), felt, tag="brim", k=0.010)
    gold = Mat((0.93, 0.72, 0.28), 0.40, 0.75, grain=0.04)

    def trim(P):
        lean = plan(P) - 0.10 * (P[:, 2] - 0.30)
        return smax(np.hypot(lean, P[:, 2] - top(P)) - 0.0068, np.abs(P[:, 0]) - W - 0.004, 0.003).astype(np.float32)
    H.add(trim, (-0.24, -0.23, 0.28), (0.24, 0.185, 0.47), gold, tag="trim", bias=0.0005)
    for s in (1, -1):                                          # knobs where the two flaps meet
        H.add(lambda P, s=s: geo.capsule(P, (s * 0.222, -0.018, 0.285), (s * 0.226, -0.018, 0.344), 0.0085, 0.0075), (min(s * 0.20, s * 0.24), -0.03, 0.27), (max(s * 0.20, s * 0.24), -0.005, 0.36), gold, tag="knob")
    # the anchor
    ax, az, k = 0.0, 0.365, 1.25
    seg = [((0, 0.030), (0, -0.030), 0.0050), ((-0.017, 0.016), (0.017, 0.016), 0.0042)]

    def anchor(P):
        x, z = (P[:, 0] - ax) / k, (P[:, 2] - az) / k
        d = np.full(len(P), 1.0)
        for (x0, z0), (x1, z1), r in seg:
            e = np.array([x1 - x0, z1 - z0])
            t = np.clip(((x - x0) * e[0] + (z - z0) * e[1]) / (e @ e), 0, 1)
            d = np.minimum(d, np.hypot(x - x0 - e[0] * t, z - z0 - e[1] * t) - r)
        d = np.minimum(d, np.abs(np.hypot(x, z - 0.038) - 0.0085) - 0.0034)
        a = np.hypot(x, z + 0.002)
        arc = np.maximum(np.abs(a - 0.0290) - 0.0046, z + 0.010)
        d = np.minimum(d, arc)
        for s in (1, -1):
            d = np.minimum(d, poly(s * x, z, np.array([(0.019, -0.012), (0.037, -0.016), (0.031, 0.004)])) - 0.0010)
        lean = plan(P) - 0.10 * (P[:, 2] - 0.30)
        return smax((d * k).astype(np.float32), np.maximum(np.abs(lean) - 0.0072, P[:, 1] + 0.018), 0.003)
    H.add(anchor, (-0.06, -0.225, 0.30), (0.06, -0.13, 0.45), gold.but(rgb=(0.98, 0.80, 0.34)), tag="anchor", bias=0.001)
    # the feather
    from heads import bez
    q = bez(np.array([(0.085, -0.150, 0.315), (0.125, -0.120, 0.395), (0.175, -0.050, 0.452), (0.230, 0.040, 0.470), (0.268, 0.110, 0.440)]), np.linspace(0, 1, 14))
    nor = np.array([unit((-0.5, -0.45, 0.75))] * 14)
    H.h.mat = Mat((1, 1, 1), 0.80, 0.0, "B", grain=0.03, wash=1.2)
    H.h.lock(q, nor, 0.0300, 0.0058, tip=0.18, root=0.18, fat=0.55, tone=(0.80, 1.0), gr=0.25, cuts=0.5, W="head", k=0.0, seed=3)
    H.add(lambda P: geo.tube(P, q, np.linspace(0.0028, 0.0012, 14))[0] - 0.0035, q.min(0) - 0.01, q.max(0) + 0.01, Mat((0.93, 0.90, 0.82), 0.6), tag="quill", bias=-0.0002)
    H.done(0.0023, 3800)


def santa(H):
    """The hat of the Kerstman (town.py has the pattern): red, with a white edge and a pompom that hangs to one side."""
    import town
    H.done(0.0021, town.puntmuts(H))


HATS = {        # hide: the HideHair value that belongs with it (0 = the hair stays as it is, 1 = under a hat, 2 = in a helmet, 3 = in a closed helmet)
    "cap": dict(make=cap, hide=1, tints=((.85, .16, .13), (.95, .95, .93))),
    "racing": dict(make=racing, hide=2, tints=((.85, .12, .10), (.12, .13, .16))),
    "pilot": dict(make=pilotcap, hide=2, tints=((.40, .24, .14), (.16, .13, .12))),
    "snorkel": dict(make=snorkel, hide=0, tints=((.98, .76, .10), (.08, .10, .13))),
    "crown": dict(make=crown, hide=1, tints=((.62, .06, .12), (.10, .35, .85))),
    "beanie": dict(make=beanie, hide=1, tints=((.16, .40, .62), (.95, .95, .92))),
    "fire": dict(make=firehat, hide=1, tints=((.84, .10, .08), (.95, .85, .15))),
    "astronaut": dict(make=astronaut, hide=3, tints=((.95, .95, .94), (.90, .32, .10))),
    "pirate": dict(make=pirate, hide=1, tints=((.10, .10, .13), (.85, .12, .12))),
    "santa": dict(make=santa, hide=1, tints=((.80, .05, .04), (.95, .95, .92))),
}


def hat(A, rig, name):
    f = F_.face()
    H = Hatter(A, rig, Skull(f))
    H.bare = Skull(F_.face(ear=0.25)) if name in ("pilot", "snorkel") else H.S
    HATS[name]["make"](H)
