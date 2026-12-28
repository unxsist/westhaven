"""His three suits: the climber who knits his own ropes (spinner), the night watch with the soft cape (uil) and the suit of enamel, like a kettle (ijzer).
Everything here is our own drawing. No signs, colours or shapes of anybody else's heroes: no web lines, no pointed ears, no light in a chest.

    blender -b --factory-startup --python Tools/hero/build.py -- --only pak_spinner,pak_helm --look        writes Art/Hero/pak_*; pak.json there is the list for Tools/ImportHero.py

Two sorts. What bends with him (spinner, uil, ijzer: a body without a head; muts, kap: what is on his head) carries all his bones and is worn like his clothes.
What does not bend (bril, masker, lamp, and the pieces of the iron suit) stands here in the pose he was made in and follows ONE bone: the game gives it the move of that bone (IslandHeldShow.cpp).
Regions: A main colour, B what stands out, C hands, feet and metal."""
import json
import math
import os

import numpy as np

import geo
from geo import NOISE, capsule, ramp, rx, ry, rz, smax, smin, unit
from hats import Hatter, ell, goggles, knit, outward, patch
from outfits import boots, gloves, legline, neckhole, seam, sleeve, trunkfolds
from paint import Mat, dab
from rig import BI, NB, SIDES
from wear import STAR5, Tailor, cotton, drape, elbowfolds, kneefolds, line, plus, poly, ribs, stitch

GAREN = (1.0, 0.89, 0.66)            # the thread he throws
HOUT = (0.62, 0.40, 0.23)
KOPER = Mat((1, 1, 1), 0.30, 0.0, "C", grain=0.02, wash=0.9)
DONKER = Mat((0.10, 0.105, 0.12), 0.62, grain=0.03)
GRIJS = Mat((0.50, 0.53, 0.57), 0.42, 0.0, grain=0.02)


# ================================================================ shared
def ster(o, P, x, z, r, on, rand=(0.97, 0.96, 0.92), region="B", rgb=(1, 1, 1), dik=0.0042, K=1.0):
    """His own star, sewn or painted on: a light rim, then the colour."""
    i = np.flatnonzero(on & (np.hypot(P[:, 0] - x, P[:, 2] - z) < r * 1.35))
    if not len(i):
        return
    d = poly((P[i, 0] - x) / r, (P[i, 2] - z) / r, STAR5) * r - 0.0045 * K
    o["rgb"][i] *= (1 - 0.42 * np.exp(-(np.maximum(d, 0) / (0.0036 * K)) ** 2))[:, None]
    dab(o, i, rand, region=None, k=np.clip(0.5 - d / 0.0009, 0, 1))
    dab(o, i, rgb, region=region, k=np.clip(0.5 - (d + dik * K) / 0.0009, 0, 1))


def hoek(T, P):
    """Round the trunk: the angle, 0 in front."""
    return np.arctan2(P[:, 0], -(P[:, 1] - 0.006 * T.k))


def schild(d, dik):
    """A shell of this thickness on the outside of a surface."""
    return np.abs(d - dik * 0.5) - dik * 0.5


# ================================================================ 1. the spinner: knitted from top to toe
def breisel(T, h=0.0011):
    """Stocking stitch over the whole body: rows of little Vs, that follow arms and legs."""
    K, J = T.k, T.J

    def fn(P):
        out = np.zeros(len(P), np.float32)
        pitch = 0.0098 * K

        def vs(u, v):
            fu = np.abs((u / pitch % 1.0) - 0.5)
            return h * K * (np.sin(np.clip(fu * 2, 0, 1) * math.pi) ** 0.5 * (0.62 + 0.38 * np.sin((v / (pitch * 0.74) + fu * 1.6) * 2 * math.pi)))
        out[:] = vs(hoek(T, P) * 0.105 * K, P[:, 2])
        for e, s in SIDES:
            sh, el, wr = J["shoulder_" + e], J["elbow_" + e], J["wrist_" + e]
            d1 = unit(wr - sh)
            q = P - sh
            t = q @ np.float32(d1)
            m = (P[:, 0] * s > sh[0] * s + 0.004 * K) & (t > 0)
            if m.any():
                a, b = unit(np.cross(d1, (0, 1.0, 0))), np.array([0, 1.0, 0])
                ax = q[m] - t[m, None] * np.float32(d1)
                out[m] = vs(np.arctan2(ax @ np.float32(b), ax @ np.float32(a)) * 0.040 * K, t[m])
            m = (P[:, 2] < J["hip_l"][2] - 0.05 * K) & (P[:, 0] * s > 0)
            if m.any():
                c = J["knee_" + e]
                out[m] = vs(np.arctan2(P[m, 0] - c[0], P[m, 1] - c[1]) * 0.058 * K, P[m, 2])
        return out
    return fn


def spinner(rig, B, A):
    """A knitted suit with a round yoke of patterns, a scarf that streams behind him, and reels of thread round his forearms."""
    T = Tailor(rig)
    K, J, F = T.k, T.J, T.F
    kn = breisel(T)
    nek = np.float32([0, 0.010 * K, T.zn + 0.012 * K])

    def det(P, N, o):
        o["rgb"] *= (0.84 + 130 / K * kn(P))[:, None]
        # the yoke: rings round his neck, with a row of tents, a row of little diamonds and a border
        q = P - nek
        s_ = np.linalg.norm(q, axis=1) / K
        a = np.arctan2(q[:, 0], -q[:, 1] - 0.35 * np.minimum(q[:, 2], 0))
        up = P[:, 2] > T.zn - 0.175 * K
        n = 26
        w = np.abs((a / (2 * math.pi) * n) % 1.0 - 0.5) * 2              # 0 on the middle of a tent, 1 between two
        edge = 0.108 + 0.018 * (1 - w)
        dab(o, np.arange(len(P)), (1, 1, 1), region="B", k=np.clip(0.5 - (s_ - edge) / 0.0010, 0, 1) * up)
        line(o, np.where(up, s_ - 0.0935, 1), 0.0030, GAREN, region=None)
        line(o, np.where(up, s_ - 0.0800, 1), 0.0022, (1, 1, 1), region="C")
        u = ((a / (2 * math.pi) * n + 0.5) % 1.0 - 0.5) * (2 * math.pi * 0.140 / n)
        d = np.abs(u) + np.abs(s_ - 0.1400) - 0.0062
        i = np.flatnonzero(up & (d < 0.002))
        dab(o, i, GAREN, region=None, k=np.clip(0.5 - d[i] / 0.0008, 0, 1))
        for e, s in SIDES:                                               # a stripe down the sides of his legs and two rings on his arms
            dy, out = legline(T, P, N, e)
            line(o, np.where(out & (P[:, 2] < T.zh + 0.02 * K), dy, 1), 0.0105 * K, (1, 1, 1), region="B")
            line(o, np.where(out & (P[:, 2] < T.zh + 0.02 * K), np.abs(dy) - 0.0150 * K, 1), 0.0018 * K, GAREN, region=None)
            t, _, _, near = sleeve(T, P, N, e)
            line(o, np.where(near, t - 0.118 * K, 1), 0.0060 * K, (1, 1, 1), region="B")
            line(o, np.where(near, t - 0.132 * K, 1), 0.0022 * K, GAREN, region=None)
            c = J["knee_" + e] + [0, 0, 0.004 * K]                       # a patch on each knee
            d = np.maximum(np.hypot((P[:, 0] - c[0]) / 0.031, (P[:, 2] - c[2]) / 0.036) - K, 0 * P[:, 0] - 1) * 0.033
            f = (N[:, 1] < -0.15) & (P[:, 0] * s > 0)
            dab(o, np.arange(len(P)), (1, 1, 1), region="C", k=np.clip(0.5 - np.where(f, d, 1) / 0.0009, 0, 1))
            stitch(o, np.where(f, d + 0.0042 * K, 1), np.arctan2(P[:, 0] - c[0], P[:, 2] - c[2]) * 0.030 * K, GAREN)
        ster(o, P, 0, T.zn - 0.146 * K, 0.047 * K, N[:, 1] < -0.25, K=K)
        ster(o, P, 0, T.zn - 0.178 * K, 0.066 * K, N[:, 1] > 0.25, K=K)
    wol = Mat((1, 1, 1), 0.92, 0.0, "A", detail=det, bump=kn, grain=0.05, wash=1.25)
    g = 0.0085 * K
    T.legs(wol, grow=g, grow_end=g, seat=0.0075 * K, disp=lambda e: plus(kneefolds(rig, e, h=0.0016, stack=False), drape(0.0008 * K, 18, 2)), endz=J["ankle_l"][2] + 0.060 * K)
    t = T.top(wol, grow=g, hem=T.zh - 0.02 * K, disp=plus(trunkfolds(T, T.zh, 0.40, True), drape(0.0008 * K, 14, 1)), sdisp=lambda e: elbowfolds(rig, e, h=0.0018, cuff=False), sgrow=0.0080 * K)
    T.band(T.zh + 0.058 * K, T.zh + 0.084 * K, Mat((1, 1, 1), 0.92, 0.0, "B", grain=0.05), grow=0.0125 * K, rib=True, tag="belt", rnd=0.007)
    neckhole(T, 0.0435)
    # the reels round his forearms: a wooden disc at both ends, and between them his thread, wound on neatly
    hout = Mat(HOUT, 0.5, grain=0.12, bump=lambda P: 0.0002 * NOISE.fbm(P * np.float32([40, 40, 400]), 2))
    for e, s in SIDES:
        wr, el = J["wrist_" + e], J["elbow_" + e]
        d = np.float32(unit(wr - el))
        r = rig.r["wrist"]
        a, b = wr - d * 0.078 * K, wr - d * 0.010 * K
        mid = np.float32((a + b) / 2)

        def as_(P, mid=mid, d=d):
            q = P - mid
            t = q @ d
            return t, np.linalg.norm(q - t[:, None] * d, axis=1)

        def wond(P, as_=as_, r=r):
            t, rad = as_(P)
            u = t / (0.031 * K)
            return smax(rad - (r + 0.0215 * K + 0.0030 * K * (1 - u * u)) - 0.0013 * K * np.abs(np.sin(t * math.pi / (0.0068 * K) + np.zeros_like(t))), np.abs(t) - 0.030 * K, 0.002 * K)

        def wd(P, N, o, as_=as_):
            t, rad = as_(P)
            o["rgb"] *= (0.62 + 0.38 * np.abs(np.sin(t * math.pi / (0.0068 * K))))[:, None]
        lo, hi = np.minimum(a, b) - 0.07 * K, np.maximum(a, b) + 0.07 * K
        F.add(wond, lo, hi, Mat(GAREN, 0.9, detail=wd, grain=0.05), tag="reel")
        for q in (-1, 1):
            F.add(lambda P, q=q, as_=as_, r=r: smax(as_(P)[1] - (r + 0.0315 * K), np.abs(as_(P)[0] - q * 0.0335 * K) - 0.0046 * K, 0.0035 * K), lo, hi, hout, tag="disc", k=0.001)
        F.add(lambda P, as_=as_, r=r: smax(np.abs(as_(P)[1] - (r + 0.0315 * K)) - 0.0022 * K, np.abs(np.abs(as_(P)[0]) - 0.0335 * K) - 0.0022 * K, 0.002 * K), lo, hi, Mat((1, 1, 1), 0.6, 0.0, "B"), tag="disc", k=0.001)
    # the scarf: a thick roll round his neck, with the knot at his left shoulder; the ends are made below
    sj = Mat((1, 1, 1), 0.93, 0.0, "B", grain=0.06, wash=1.3)

    def rol(P):
        q = P - np.float32([0, 0.012 * K, T.zn - 0.002 * K])
        a = np.arctan2(q[:, 0], -q[:, 1])
        z = q[:, 2] + 0.018 * K * np.cos(a) - 0.004 * K
        rad = np.hypot(q[:, 0], q[:, 1] / 1.04)
        d1 = np.hypot(rad - 0.066 * K, z - 0.012 * K) - 0.0185 * K
        d2 = np.hypot(rad - 0.074 * K, z + 0.012 * K) - 0.0170 * K
        return smin(d1, d2, 0.004 * K) - 0.0014 * K * np.sin(a * 44 + z / K * 160)

    def rold(P, N, o):
        q = P - np.float32([0, 0.012 * K, T.zn - 0.002 * K])
        a = np.arctan2(q[:, 0], -q[:, 1])
        o["rgb"] *= (0.82 + 0.18 * np.sin(a * 44 + (q[:, 2] + 0.018 * K * np.cos(a)) / K * 160))[:, None]
    F.add(rol, (-0.105 * K, -0.095 * K, T.zn - 0.055 * K), (0.105 * K, 0.115 * K, T.zn + 0.052 * K), sj.but(detail=rold), tag="scarf", W=lambda P: rig.weights(P))
    kp = np.array([0.066 * K, 0.070 * K, T.zn - 0.012 * K])
    F.ell(kp, (0.021 * K, 0.021 * K, 0.024 * K), sj, R=rx(-20), disp=lambda P: 0.0016 * K * np.sin(P[:, 2] / K * 420), pad=0.004, tag="scarf", W="chest")
    A.sculpt(F, 0.0025 * K, 14500)
    T.field()
    boots(T, "C", shaft=0.052, strap=False, wide=0.004, sole=Mat((1, 1, 1), 0.8, 0.0, "B"), sole_h=0.016, grow=0.0010, rough=0.75, detail=lambda P, N, o: [
        stitch(o, np.where(P[:, 0] * s > 0, P[:, 1] - J["ball_" + e][1] - 0.012 * K, 1), P[:, 2], GAREN) for e, s in SIDES] and None)
    for e, s in SIDES:                                                   # the socks turned down over them
        an = J["ankle_" + e]
        c, R_ = np.float32([an[0], an[1] + 0.003 * K, an[2] + 0.066 * K]), rig.r["ankle"] + 0.0200 * K
        T.F.add(lambda P, c=c, R_=R_: smax(np.abs(np.hypot(P[:, 0] - c[0], P[:, 1] - c[1]) - R_) - 0.0085 * K, np.abs(P[:, 2] - c[2]) - 0.0150 * K, 0.0075 * K) - 0.0011 * K * np.sin(np.arctan2(P[:, 0] - c[0], P[:, 1] - c[1]) * 34),
                c - [0.08 * K, 0.08 * K, 0.03 * K], c + [0.08 * K, 0.08 * K, 0.03 * K], Mat((1, 1, 1), 0.92, 0.0, "B", grain=0.05), tag="sock")
    A.sculpt(T.F, 0.0021 * K, 2400)
    gloves(A, B, rig, "C", shaft=0.012, rough=0.85)
    # two ends of the scarf, on the bones of the cape: the long one to his knees, the short one over it
    for (u0, w, eind, off, t0) in ((0.62, 0.30, 4.0, 0.000, 0.10), (0.34, 0.26, 2.55, 0.010, 0.15)):
        V, Q, uv, rij, dwars = strook(rig, u0, w, t0, eind, off)

        def cd(P, N, o, u0=u0, w=w, eind=eind):
            v, u = rijen(rig, P)
            x = (u - u0) / w
            o["rgb"] *= (0.86 + 0.14 * np.sin(x * math.pi * 11))[:, None]
            for a, b, c in ((0.16, 0.055, GAREN), (0.34, 0.055, GAREN), (0.25, 0.05, None)):
                line(o, v - (eind - a * 1.35 - 0.1), b * 0.5, c or (1, 1, 1), region=None if c else "C", soft=0.004)
        A.skin(V, Q, kaap_w(rig)(V), Mat((1, 1, 1), 0.92, 0.0, "B", detail=cd, grain=0.05), density=0.8)


# ---------------------------------------------------------------- what hangs on the bones of the cape
def rijen(rig, P):
    """Where points of a cape are: down (0 at his shoulders, 4 at the hem) and across (-1 .. 1, left is +)."""
    C = rig.cape
    v = np.interp(-P[:, 2], -C["m"][:, 2], np.arange(5))
    return v, np.clip(P[:, 0] / np.interp(v, np.arange(5), C["l"][:, 0]), -1.2, 1.2)


def kaap_w(rig):
    """Every point follows the joints it hangs between, evenly: a joint (0 at the shoulders, 1, 2, 3) is the head of bone 1, 2, 3, 4. So the cloth stretches evenly when he spreads his wings."""
    def w(P):
        v, u = rijen(rig, P)
        u = np.clip(u, -1, 1)
        cw = np.stack([np.clip(u, 0, 1), 1 - np.abs(u), np.clip(-u, 0, 1)], 1)
        W = np.zeros((len(P), NB))
        i = np.clip(np.floor(v).astype(int), 0, 3)
        f = np.clip(v - i, 0, 1) * (i < 3)
        top = ramp(0.16 - v, 0.0, 0.16)
        for c, n in enumerate("lmr"):
            for k in range(4):
                m = i == k
                W[m, BI[f"cape{k + 1}{n}"]] += (1 - f[m]) * cw[m, c]
                if k < 3:
                    W[m, BI[f"cape{k + 2}{n}"]] += f[m] * cw[m, c]
        W *= (1 - top)[:, None]
        W[:, BI["chest"]] += top
        return W
    return w


def vel(P, th):
    """A sheet of points (rows, columns, 3) as cloth with two sides and an edge: (V, quads)."""
    nz, nx = P.shape[:2]
    n = np.cross(np.gradient(P, axis=1), np.gradient(P, axis=0))
    n /= np.maximum(np.linalg.norm(n, axis=2, keepdims=True), 1e-9)
    if n[..., 1].mean() < 0:
        n = -n
    out, inn = (P + n * th).reshape(-1, 3), (P - n * th).reshape(-1, 3)
    idx = np.arange(nx * nz).reshape(nz, nx)
    Q = np.stack([idx[:-1, :-1].ravel(), idx[:-1, 1:].ravel(), idx[1:, 1:].ravel(), idx[1:, :-1].ravel()], 1)
    fn = np.cross(out[Q[:, 1]] - out[Q[:, 0]], out[Q[:, 2]] - out[Q[:, 0]])[:, 1].mean()
    Q = Q if fn > 0 else Q[:, ::-1]
    o = nx * nz
    ring = np.concatenate([idx[0], idx[1:, -1], idx[-1, -2::-1], idx[-2:0:-1, 0]])
    nr = np.roll(ring, -1)
    side = np.stack([ring, nr, nr + o, ring + o], 1)
    side = side[:, ::-1] if fn > 0 else side
    return np.concatenate([out, inn]), np.concatenate([Q, Q[:, ::-1] + o, side])


def vlak(rig, v, u):
    """The point of the cape at (v down, u across)."""
    from heads import bez
    C = rig.cape
    t = np.clip(v / 4, 0, 1)
    m, l = bez(C["m"], np.ravel(t)).reshape(np.shape(t) + (3,)), bez(C["l"], np.ravel(t)).reshape(np.shape(t) + (3,))
    return np.stack([u * l[..., 0], m[..., 1] + (l[..., 1] - m[..., 1]) * np.abs(u) ** 2.2, m[..., 2] + (l[..., 2] - m[..., 2]) * u * u], -1)


def rond(v):
    """How wide the cape of the owl still is there: below it rounds off like a leaf, without corners."""
    q = np.clip((v - 2.35) / 1.65, 0, 1)
    return 0.40 + 0.60 * np.sqrt(np.maximum(1 - q ** 2.2, 0))


def strook(rig, u0, w, t0, eind, off):
    """One end of a scarf: a strip of the cape, with a fringe of points."""
    K = rig.k
    nz, nx = 19, 9
    v = np.linspace(t0, eind, nz)[:, None] * np.ones((1, nx))
    x = np.linspace(-1, 1, nx)[None, :]
    breed = np.interp(np.linspace(0, 1, nz), [0, 0.12, 1], [0.35, 0.80, 1.0])[:, None]
    v[-1] += 0.10 * np.where(np.arange(nx) % 2 == 1, 1, -0.35)
    P = vlak(rig, np.minimum(v, 4), u0 + x * w * 0.5 * breed)
    P[..., 1] += off * K + 0.010 * K + 0.004 * K * np.cos(x * math.pi)
    P[..., 2] -= np.maximum(v - 4, 0) * 0.11 * K
    V, Q = vel(P, 0.0032 * K)
    return V, Q, None, v, x


# ================================================================ 2. the owl: a night watch
def uil(rig, B, A):
    """A quilted suit with a light breast full of drops, a reel of rope on his hip, a woolly ruff and a wide soft cape."""
    T = Tailor(rig)
    K, J, F = T.k, T.J, T.F

    def blad(u, v, pitch):
        """Quilting: rows of round leaves, each row half a leaf further. The distance to the nearest seam (in the size of a leaf)."""
        r = np.floor(v / pitch)
        d = np.full(len(u), 9.0)
        for k in (0, 1):
            c = (r + k) * pitch
            x = ((u / pitch + 0.5 * ((r + k) % 2)) % 1.0 - 0.5) * pitch
            q = np.hypot(x, (v - c) * 0.9) - 0.56 * pitch
            d = np.minimum(d, np.where(v < c + 0.2 * pitch, np.abs(q), 9.0)) if k else np.where(v < c + pitch, np.abs(q), d)
        return d

    def borst(P):
        """The light breast: wide at the top, round below."""
        z = (P[:, 2] - (T.zh + 0.052 * K)) / K
        return np.where(z > 0.115, np.abs(P[:, 0]) / K - (0.066 - 0.10 * np.maximum(z - 0.19, 0)), np.hypot(P[:, 0] / K, (z - 0.115) * 0.62) - 0.066)

    def det(P, N, o):
        voor = N[:, 1] < -0.05
        d = np.where(voor, borst(P), 1.0) * K
        # the quilt, everywhere but on the breast
        a = hoek(T, P) * 0.112 * K
        q = blad(a, -P[:, 2], 0.042 * K)
        romp = (np.abs(P[:, 0]) < T.at(np.clip(P[:, 2], T.zh, None))[0] + 0.020 * K) & (P[:, 2] > T.zh - 0.05 * K)
        o["rgb"] *= (1 - 0.30 * np.exp(-(q / (0.0012 * K)) ** 2) * romp * (d > 0))[:, None]
        for e, s in SIDES:
            t, dy, out, near = sleeve(T, P, N, e)
            q = blad(np.arctan2(dy, P[:, 2] - J["shoulder_" + e][2]) * 0.042 * K, t, 0.036 * K)
            o["rgb"] *= (1 - 0.26 * np.exp(-(q / (0.0011 * K)) ** 2) * (near & ~romp & (t > 0.02 * K) & (t < 0.125 * K)))[:, None]
            dl, out = legline(T, P, N, e)
            line(o, np.where(out & (P[:, 2] < T.zh + 0.02 * K), dl, 1), 0.0060 * K, (1, 1, 1), region="B")
            line(o, np.where(near, t - 0.150 * K, 1), 0.0050 * K, (1, 1, 1), region="B")
        # the breast, with drops that lie in rows
        dab(o, np.arange(len(P)), (1, 1, 1), region="B", k=np.clip(0.5 - d / 0.0010, 0, 1))
        r = np.floor(P[:, 2] / (0.021 * K))
        x = ((P[:, 0] / (0.0225 * K) + 0.5 * (r % 2)) % 1.0 - 0.5) * 0.0225 * K
        z = P[:, 2] - (r + 0.5) * 0.021 * K
        dr = np.hypot(x, z * 0.62) - (0.0032 - 0.10 * z / K * 0.35) * K
        i = np.flatnonzero((d < -0.0075 * K) & (dr < 0.002))
        dab(o, i, (0.86, 0.86, 0.86), region="C", k=np.clip(0.5 - dr[i] / 0.0008, 0, 1) * 0.8)
        stitch(o, np.where(voor, d + 0.0036 * K, 1), P[:, 2] + P[:, 0], (0.55, 0.42, 0.30))
        ster(o, P, 0, T.zn - 0.128 * K, 0.050 * K, N[:, 1] < -0.25, region="C", K=K)
    pak = Mat((1, 1, 1), 0.80, 0.0, "A", detail=det, grain=0.05, wash=1.25)
    dons = lambda P: 0.0013 * K * NOISE.fbm(P * np.float32(26), 2)  # noqa: E731
    g = 0.0095 * K
    T.legs(pak, grow=0.0085 * K, grow_end=0.0080 * K, seat=0.0080 * K, disp=lambda e: plus(kneefolds(rig, e, h=0.0022, stack=False), dons), endz=J["ankle_l"][2] + 0.085 * K)
    T.top(pak, grow=g, hem=T.zh - 0.02 * K, disp=plus(trunkfolds(T, T.zh, 0.45, True), dons), sdisp=lambda e: plus(elbowfolds(rig, e, h=0.0024, cuff=False), dons), sgrow=0.0095 * K)
    leer = Mat((1, 1, 1), 0.50, 0.0, "C", grain=0.05, wash=1.2, bump=lambda P: 0.00018 * NOISE.fbm(P * np.float32(240), 2))
    T.band(T.zh + 0.026 * K, T.zh + 0.050 * K, leer, grow=0.0145 * K, tag="belt", rnd=0.004)
    # the reel with his rope, on his right hip, a little to the front: there it is clear of the cape and of his arm
    ra = np.float32(unit((-0.80, -0.60, 0.0)))
    rc = np.float32([ra[0] * (T.at(T.zh + 0.04 * K)[0] + 0.026 * K), ra[1] * (T.at(T.zh + 0.04 * K)[1] + 0.026 * K), T.zh + 0.030 * K])

    def rol(P):
        q = P - rc
        t = q @ ra
        return t, np.linalg.norm(q - t[:, None] * ra, axis=1)
    lo, hi = rc - 0.07 * K, rc + 0.07 * K
    touw = Mat((0.80, 0.55, 0.32), 0.85, grain=0.06, detail=lambda P, N, o: o["rgb"].__imul__((0.66 + 0.34 * np.abs(np.sin(rol(P)[0] * math.pi / (0.0078 * K))))[:, None]))
    F.add(lambda P: smax(rol(P)[1] - 0.0330 * K - 0.0016 * K * np.abs(np.sin(rol(P)[0] * math.pi / (0.0078 * K))), np.abs(rol(P)[0]) - 0.020 * K, 0.002 * K), lo, hi, touw, tag="reel", W="pelvis")
    for q in (-1, 1):
        F.add(lambda P, q=q: smax(rol(P)[1] - 0.0430 * K, np.abs(rol(P)[0] - q * 0.0215 * K) - 0.0038 * K, 0.003 * K), lo, hi, leer.but(rough=0.35), tag="reel", W="pelvis", k=0.001)
    F.add(lambda P: smax(rol(P)[1] - 0.0120 * K, np.abs(rol(P)[0] - 0.027 * K) - 0.0060 * K, 0.004 * K), lo, hi, Mat((1, 1, 1), 0.4, 0.0, "B"), tag="reel", W="pelvis", k=0.001)
    neckhole(T, 0.0435)
    hals(T, rig, Mat((1, 1, 1), 0.80, 0.0, "A", grain=0.05, wash=1.25), "neck")
    # the ruff: soft and thick, like down
    pl = lambda P: 0.0034 * NOISE(P * np.float32(78)) + 0.0024 * NOISE(P * np.float32(150))  # noqa: E731

    def kraag(P):
        q = P - np.float32([0, 0.016 * K, T.zn - 0.012 * K])
        a = np.arctan2(q[:, 0], -q[:, 1])
        z = q[:, 2] + 0.024 * K * np.cos(a)
        rad = np.hypot(q[:, 0] * 0.90, q[:, 1])
        return np.hypot(rad - 0.074 * K, z * 0.92) - (0.0270 + 0.0040 * np.sin(a * 9)) * K - pl(P)
    F.add(kraag, (-0.125 * K, -0.115 * K, T.zn - 0.075 * K), (0.125 * K, 0.135 * K, T.zn + 0.055 * K), Mat((1, 1, 1), 0.96, 0.0, "B", grain=0.07, wash=1.25, detail=lambda P, N, o: o["rgb"].__imul__((0.88 + 34 * pl(P))[:, None])), tag="ruff",
          W=lambda P: rig.weights(P))
    A.sculpt(F, 0.0025 * K, 13500)
    T.field()
    boots(T, "C", shaft=0.080, strap=False, wide=0.004, sole=Mat((0.20, 0.16, 0.15), 0.7), sole_h=0.015, grow=0.0010, rough=0.5)
    for e, s in SIDES:
        an = J["ankle_" + e]
        c, R_ = np.float32([an[0], an[1] + 0.004 * K, an[2] + 0.092 * K]), rig.r["calf"] + 0.0170 * K
        T.F.add(lambda P, c=c, R_=R_: smax(np.abs(np.hypot(P[:, 0] - c[0], P[:, 1] - c[1]) - R_ - 0.10 * (P[:, 2] - c[2])) - 0.0050 * K, np.abs(P[:, 2] - c[2]) - 0.0160 * K, 0.004 * K), c - [0.085 * K, 0.085 * K, 0.03 * K], c + [0.085 * K, 0.085 * K, 0.03 * K],
                leer.but(rgb=(0.80, 0.80, 0.80)), tag="cuff")
    A.sculpt(T.F, 0.0021 * K, 2200)
    F = T.F = geo.Field()
    gloves(A, B, rig, "C", shaft=0.050, F=F, line_=(0.95, 0.80, 0.55))
    A.sculpt(F, 0.0021 * K, 900)
    # the cape
    nz, nx = 23, 21
    v = np.linspace(0, 4, nz)[:, None] * np.ones((1, nx))
    u = np.linspace(-1, 1, nx)[None, :] * np.ones((nz, 1))
    P = vlak(rig, v, u * np.interp(v, [0, 0.8, 4], [1.0, 1.05, 1.08]) * rond(v))
    P[..., 1] += 0.012 * K * (0.12 + 0.88 * v / 4) * np.cos(u * math.pi * 3.0) * (0.35 + 0.65 * v / 4) + 0.012 * K * ramp(0.8 - v, 0.0, 0.8)
    V, Q = vel(P, 0.0022 * K)

    def cd(P, N, o):
        v, u = rijen(rig, P)
        back = N[:, 1] > 0
        o["rgb"] *= (1 + 0.05 * NOISE.fbm(P * np.float32([60, 60, 8]), 2))[:, None]
        q = blad(P[:, 0], -P[:, 2], 0.062 * K)
        o["rgb"] *= (1 - 0.30 * np.exp(-(q / (0.0014 * K)) ** 2) * back)[:, None]
        o["rgb"] *= (1.20 - 0.095 * v)[:, None]                         # darker towards the hem, like the evening
        # inside: the light of a lantern on straw, with little stars
        dab(o, ~back, (0.90, 0.90, 0.90), region="B")
        cel = 0.052 * K
        r = np.floor(P[:, 2] / cel)
        x, z = ((P[:, 0] / cel + 0.5 * (r % 2)) % 1.0 - 0.5) * cel, P[:, 2] - (r + 0.5) * cel
        i = np.flatnonzero(~back & (np.hypot(x, z) < 0.012 * K))
        dab(o, i, (1, 1, 1), region="C", k=np.clip(0.5 - (poly(x[i] / (0.0085 * K), z[i] / (0.0085 * K), STAR5) * 0.0085 * K) / 0.0008, 0, 1))
        ster(o, P, 0, rig.cape["m"][2][2] + 0.016 * K, 0.074 * K, back, K=K)
        rand = np.minimum((np.interp(v, [0, 0.8, 4], [1.0, 1.05, 1.08]) * rond(v) - np.abs(u)) * 0.17, (4 - v) * 0.12) * K                     # a border that follows the edge
        line(o, np.where(back & (v > 0.5), rand - 0.0165 * K, 1), 0.0042 * K, (1, 1, 1), region="B")
    A.skin(V, Q, kaap_w(rig)(V), Mat((1, 1, 1), 0.86, 0.0, "A", detail=cd, grain=0.04), density=0.9)


# ================================================================ 3. the iron suit: what he wears under the pieces
def hals(T, rig, mat, tag, golf=0.0):
    """A high collar round his neck, up into the hood or the helmet: no bare neck comes out when he looks round."""
    K = T.k
    F = T.F

    def buis(P):
        d = smin(geo.capsule(P, (0, 0.006 * K, T.zn - 0.012 * K), (0, 0.002 * K, T.zn + 0.075 * K), 0.0600 * K, 0.0570 * K),
                 geo.capsule(P, (0, 0.006 * K, T.zn - 0.012 * K), (0, 0.004 * K, T.zn + 0.030 * K), 0.0780 * K, 0.0600 * K), 0.008 * K)
        return smax(d - golf * K * np.sin(P[:, 2] / (0.0125 * K) * 2 * math.pi), P[:, 2] - (T.zn + 0.070 * K), 0.004)
    F.add(buis, (-0.09 * K, -0.09 * K, T.zn - 0.03 * K), (0.09 * K, 0.10 * K, T.zn + 0.08 * K), mat, tag=tag, W=lambda P: rig.weights(P))


def ijzer(rig, B, A):
    """A padded suit with bellows at the joints; the enamel goes over it."""
    T = Tailor(rig)
    K, J, F = T.k, T.J, T.F
    from wear import folds

    def balg(a, b, n, h, w):
        return folds(np.asarray(a), np.asarray(b), [(i / (n - 1), h * K, w * K, 0, 0, 1.0) for i in range(n)], loud=1.0)

    def det(P, N, o):
        z = P[:, 2]
        romp = np.abs(P[:, 0]) < T.at(np.clip(z, T.zh, None))[0] + 0.018 * K
        a = hoek(T, P)
        seam(o, np.where(romp, (np.abs((a / (2 * math.pi) * 14) % 1.0 - 0.5)) * 0.05 * K, 1), 0.0013 * K, 0.34)
        for e, s in SIDES:
            for c, r in ((J["elbow_" + e], 0.050), (J["shoulder_" + e], 0.046)):
                dab(o, np.arange(len(P)), (0.36, 0.38, 0.42), region=None, k=np.clip(0.5 - (np.linalg.norm(P - np.float32(c), axis=1) - r * K) / 0.0015, 0, 1) * ~romp)
            c = J["knee_" + e]
            dab(o, np.arange(len(P)), (0.36, 0.38, 0.42), region=None, k=np.clip(0.5 - (np.abs(z - c[2]) - 0.044 * K) / 0.0015, 0, 1) * (P[:, 0] * s > 0) * (z < T.zh - 0.05 * K))
    pak = Mat((1, 1, 1), 0.72, 0.0, "B", detail=det, grain=0.04, wash=1.25)
    g = 0.0100 * K
    arm = lambda e: balg(J["shoulder_" + e] + (J["elbow_" + e] - J["shoulder_" + e]) * 0.62, J["elbow_" + e] + (J["wrist_" + e] - J["elbow_" + e]) * 0.34, 6, 0.0034, 0.0052)  # noqa: E731
    been = lambda e: balg(J["knee_" + e] + [0, 0, 0.044 * K], J["knee_" + e] - [0, 0, 0.044 * K], 6, 0.0038, 0.0056)  # noqa: E731
    T.legs(pak, grow=g, grow_end=0.0080 * K, seat=0.0090 * K, disp=been, endz=J["ankle_l"][2] + 0.050 * K)
    T.top(pak, grow=g, hem=T.zh - 0.02 * K, disp=trunkfolds(T, T.zh, 0.35, True), sdisp=arm, sgrow=0.0090 * K)
    neckhole(T, 0.0435)
    F.add(lambda P: geo.torus(P, (0, 0.010 * K, T.zn + 0.004 * K), 0.058 * K, 0.0085 * K, rx(8), 1.0, 1.04), (-0.08 * K, -0.08 * K, T.zn - 0.02 * K), (0.08 * K, 0.10 * K, T.zn + 0.03 * K), GRIJS, tag="collar", W=lambda P: rig.weights(P))
    hals(T, rig, GRIJS, "neck", 0.0024)
    A.sculpt(F, 0.0026 * K, 8200)
    T.field()
    boots(T, "B", shaft=0.050, strap=False, sole=DONKER, sole_h=0.012, grow=0.0, rough=0.7)
    A.sculpt(T.F, 0.0024 * K, 1500)
    F = T.F = geo.Field()
    gloves(A, B, rig, "B", shaft=0.020, F=F, rough=0.7, line_=(0.5, 0.52, 0.56))
    A.sculpt(F, 0.0022 * K, 500)


# ================================================================ on his head (it bends with nothing, but it sits on him like a hat)
MUTS, KAP = ((0, -0.022, 0.243), (0.1320, 0.1605, 0.1600)), ((0, -0.020, 0.245), (0.1345, 0.1630, 0.1620))        # the round of the two hoods, head space


def muts(H):
    """The hood of the spinner: knitted, open round his face, with a thick rolled edge and a comb of loops over the top."""
    kn = knit(0.0100, 0.0011)
    dome = ell(*MUTS)
    nek = lambda P: geo.capsule(P, (0, 0.012, 0.20), (0, 0.020, 0.070), 0.108, 0.092)  # noqa: E731

    def gezicht(P):
        """Where his face looks out."""
        return np.maximum(geo.ellipsoid(P, (0, -0.16, 0.192), (0.1040, 0.150, 0.1180)), P[:, 1] + 0.010).astype(np.float32)

    vorm = lambda P: smin(smin(dome(P), nek(P), 0.035), H.S.d(P) - 0.0125, 0.02)  # noqa: E731

    def huls(P):
        d = vorm(P)
        d = smax(d, -gezicht(P), 0.006)
        return smax(d, 0.066 - P[:, 2], 0.006)

    def det(P, N, o):
        o["rgb"] *= (0.80 + 170 * kn(P))[:, None]
        z = rimhoogte(P)
        for c, w, reg in ((0.108, 0.0050, "B"), (0.122, 0.0020, None)):
            line(o, z - c, w, (1, 1, 1) if reg else GAREN, region=reg)
    rimhoogte = lambda P: P[:, 2] - 0.232 + 0.10 * P[:, 1]  # noqa: E731
    H.add(huls, (-0.15, -0.20, 0.055), (0.15, 0.155, 0.415), Mat((1, 1, 1), 0.92, 0.0, "A", detail=H.det(det), grain=0.05, wash=1.2), bump=kn, tag="hood")
    rib = lambda P: 0.0017 * np.sin(np.arctan2(P[:, 0], P[:, 2] - 0.196) * 46 + P[:, 1] * 60)  # noqa: E731
    H.add(lambda P: np.hypot(gezicht(P) - 0.002, vorm(P) - 0.002) - 0.0135 - rib(P), (-0.145, -0.215, 0.045), (0.135, 0.02, 0.36),
          Mat((1, 1, 1), 0.92, 0.0, "B", detail=H.det(lambda P, N, o: o["rgb"].__imul__((0.86 + 80 * rib(P))[:, None])), grain=0.05), tag="edge")
    # the comb: seven loops of thick yarn, from his forehead to the back of his head
    for i in range(8):
        a = math.radians(-46 + 19.5 * i)
        up, along = np.array([0, math.sin(a), math.cos(a)]), np.array([0, math.cos(a), -math.sin(a)])
        r = 0.150 + 0.004 * math.cos(a)
        c = np.array(MUTS[0]) + up * np.array([0, 0.1605, 0.160]) + up * 0.004
        R_ = geo.align((0, 0, 1), unit(np.array([1.0, 0, 0]) * (0.55 if i % 2 else -0.55) + along * 0.84))
        h = 0.0215 * (1 - 0.32 * abs(i - 3.2) / 4)
        H.add(lambda P, c=c, up=up, R_=R_, h=h: geo.torus(P, c + up * h * 0.62, h, 0.0082, R_) - 0.0006 * np.sin(P[:, 2] * 900 + P[:, 1] * 700), c - 0.055, c + 0.055, Mat((1, 1, 1), 0.92, 0.0, "B", grain=0.06), tag="comb", k=0.002)
    H.done(0.0021, 5200)


def kap(H):
    """The hood of the owl: soft, with a heart-shaped light edge round his face, falling back in a fold."""
    dome = ell(*KAP)
    nek = lambda P: geo.capsule(P, (0, 0.014, 0.20), (0, 0.030, 0.060), 0.112, 0.104)  # noqa: E731

    def gezicht(P):
        """Two rounds next to each other and a point below: a heart."""
        x = np.abs(P[:, 0])
        d = np.hypot(x - 0.040, P[:, 2] - 0.222) - 0.068
        d = smin(d, np.hypot(x, P[:, 2] - 0.158) - 0.069, 0.045)
        return np.maximum(d, P[:, 1] + 0.012).astype(np.float32)
    vouw = lambda P: 0.0030 * np.sin((P[:, 1] * 26 + 5 * P[:, 0] ** 2 * 40) + 1.2) * np.clip((P[:, 1] - 0.02) / 0.05, 0, 1)  # noqa: E731

    def vol(P):
        d = smin(smin(dome(P), nek(P), 0.045), H.S.d(P) - 0.0125, 0.02)
        return smin(d, geo.ellipsoid(P, (0, 0.112, 0.205), (0.062, 0.052, 0.080), rx(-18)), 0.05) - vouw(P)       # the fold behind

    def det(P, N, o):
        o["rgb"] *= (1 - 0.32 * np.exp(-(P[:, 0] / 0.0013) ** 2) * (P[:, 1] > -0.1))[:, None]
        stitch(o, np.abs(P[:, 0]) - 0.0048, P[:, 1] + P[:, 2], (0.80, 0.70, 0.60))
        q = np.abs(((P[:, 2] - 1.1 * np.abs(P[:, 0])) / 0.040) % 1.0 - 0.5) * 0.040
        o["rgb"] *= (1 - 0.24 * np.exp(-(q / 0.0012) ** 2) * (np.abs(P[:, 0]) > 0.02))[:, None]
    H.add(lambda P: smax(smax(vol(P), -gezicht(P), 0.006), 0.062 - P[:, 2], 0.006), (-0.15, -0.20, 0.05), (0.15, 0.195, 0.42), Mat((1, 1, 1), 0.84, 0.0, "A", detail=H.det(det), grain=0.05, wash=1.25), tag="hood")
    pl = lambda P: 0.0020 * NOISE(P * np.float32(95)) + 0.0014 * NOISE(P * np.float32(180))  # noqa: E731
    H.add(lambda P: np.hypot(gezicht(P) - 0.001, smin(smin(dome(P), nek(P), 0.045), H.S.d(P) - 0.0125, 0.02) - 0.001) - 0.0120 - pl(P), (-0.145, -0.215, 0.045), (0.14, 0.02, 0.35), Mat((1, 1, 1), 0.95, 0.0, "B", grain=0.07, wash=1.2), tag="edge")
    H.done(0.0021, 4200)


# ================================================================ what follows one bone
AS = np.array([0, -0.012, 0.236])                 # head space: the axis through his ears that goggles, mask and visor turn on (the game knows it as well: IslandHeldShow.cpp)


def ogen():
    import face as F_
    return np.asarray(F_.face()["eyes"], float)


def bril(H):
    """Round climbing goggles, as big as saucers, on a knitted band. Through the glass you see his own eyes."""
    e = ogen()
    ze, xe = e[:, 2].mean() + 0.002, np.abs(e[:, 0]).mean() + 0.0035
    ye = zoek(H.S.d, 0.030, ze + 0.022) + 0.012
    r = 0.0370
    leer = Mat((0.30, 0.22, 0.18), 0.7, grain=0.05)
    for s in (1, -1):
        ax = unit(np.array([s * 0.24, -1.0, 0.02]))
        c = np.array([s * xe, ye - 0.030, ze])
        a, b = c - ax * 0.040, c + ax * 0.004
        Rt = geo.align((0, 0, 1), ax)
        lo, hi = c - 0.075, c + 0.075

        def koker(P, a=np.float32(a), b=np.float32(b), ax=np.float32(ax)):
            q = P - a
            t = q @ ax
            L = float((b - a) @ ax)
            rad = np.linalg.norm(q - t[:, None] * ax, axis=1)
            return smax(np.abs(rad - r - 0.0010) - 0.0038, np.abs(t - L / 2) - L / 2, 0.002)
        H.add(lambda P, koker=koker: smax(koker(P), 0.0075 - H.S.d(P), 0.002), lo, hi, leer, tag="cup")
        H.add(lambda P, p=c + ax * 0.004, Rt=Rt: geo.torus(P, p, r + 0.0010, 0.0066, Rt), lo, hi, Mat((1, 1, 1), 0.32, 0.0, "C", grain=0.02), tag="rim", bias=0.0004)

        def glas(u, v, p=c + ax * 0.004, Rt=Rt):
            return p + Rt @ np.array([math.cos(u) * v, math.sin(u) * v, 0.0105 * (1 - (v / r) ** 2)])
        V, Q = patch(glas, 21, 6, (0, 2 * math.pi), (0.0005, r))
        H.glass(V, Q, c - ax * 0.05)
    y = ye - 0.028
    H.add(lambda P: geo.capsule(P, (-0.012, y, ze + 0.006), (0.012, y, ze + 0.006), 0.0058), (-0.03, y - 0.02, ze - 0.02), (0.03, y + 0.02, ze + 0.03), Mat((1, 1, 1), 0.32, 0.0, "C"), tag="bridge", k=0.003)
    dome = ell(*MUTS)
    rib = lambda P: 0.0008 * np.sin((P[:, 2] - ze) * 2 * math.pi / 0.0068)  # noqa: E731
    H.add(lambda P: smax(smax(np.abs(dome(P) - 0.0040 - 0.0125 * ramp(-P[:, 1], 0.03, 0.085)) - 0.0034 - rib(P), np.abs(P[:, 2] - ze) - 0.0125, 0.003), -(P[:, 1] - ye + 0.014), 0.003), (-0.16, ye - 0.03, ze - 0.02), (0.16, 0.165, ze + 0.02),
          Mat((1, 1, 1), 0.9, 0.0, "B", grain=0.05, detail=H.det(lambda P, N, o: o["rgb"].__imul__((0.86 + 170 * rib(P))[:, None]))), tag="band")
    H.done(0.0019, 3000)


def masker(H):
    """The face of an owl: a light disc like a heart, a little beak, and two round amber glasses to look through."""
    e = ogen()
    ze, xe = e[:, 2].mean(), np.abs(e[:, 0]).mean()
    S, dome = H.S, ell(*KAP)

    def hart(P):
        x = np.abs(P[:, 0])
        d = np.hypot(x - 0.043, P[:, 2] - ze - 0.010) - 0.062
        return smin(d, np.hypot(x, P[:, 2] - ze + 0.024) - 0.034, 0.035)
    gat = lambda P: np.hypot(np.abs(P[:, 0]) - xe, P[:, 2] - ze) - 0.0290  # noqa: E731
    huid = lambda P: S.d(P) - 0.0165 - 0.008 * np.exp(-((np.abs(P[:, 0]) - xe) ** 2 + (P[:, 2] - ze) ** 2) / 0.0018)  # noqa: E731

    def schijf(P):
        d = smax(np.abs(huid(P)) - 0.0040, hart(P), 0.004)
        return smax(smax(d, -gat(P), 0.003), P[:, 1] + 0.012, 0.003)

    def det(P, N, o):
        x, z = np.abs(P[:, 0]) - xe, P[:, 2] - ze
        a, r = np.arctan2(z, x), np.hypot(x, z)
        o["rgb"] *= (1 - 0.13 * np.clip(np.sin(a * 38 + 2 * np.sin(r * 160)), 0, 1) * np.clip((r - 0.034) / 0.012, 0, 1))[:, None]      # fine down round the eyes
        d = hart(P)
        dab(o, np.arange(len(P)), (1, 1, 1), region="C", k=np.clip(0.5 + (d + 0.0085) / 0.0010, 0, 1))
        dab(o, np.arange(len(P)), (0.62, 0.62, 0.62), region="A", k=np.exp(-((r - 0.036) / 0.0055) ** 2) * 0.75)
        dab(o, np.einsum("ij,ij->i", N, P - np.float32([0, -0.02, 0.22])) < 0, (0.42, 0.33, 0.27), region=None, rough=0.9)
    H.add(schijf, (-0.12, -0.20, 0.13), (0.12, 0.0, 0.31), Mat((1, 1, 1), 0.62, 0.0, "B", detail=H.det(det), grain=0.04), tag="disc")
    for s in (1, -1):
        y = zoek(huid, s * xe, ze)
        c = np.array([s * xe, y - 0.002, ze])
        ax = unit(np.array([s * 0.20, -1.0, 0.0]))
        Rt = geo.align((0, 0, 1), ax)
        H.add(lambda P, c=c, Rt=Rt: geo.torus(P, c, 0.0290, 0.0046, Rt), c - 0.05, c + 0.05, Mat((1, 1, 1), 0.30, 0.0, "C", grain=0.02), tag="rim")

        def glas(u, v, c=c, Rt=Rt):
            return c + Rt @ np.array([math.cos(u) * v, math.sin(u) * v, 0.0075 * (1 - (v / 0.0285) ** 2)])
        V, Q = patch(glas, 17, 5, (0, 2 * math.pi), (0.0005, 0.0285))
        H.glass(V, Q, c - ax * 0.05)
    yb = zoek(huid, 0, ze - 0.030)
    H.add(lambda P: smax(geo.capsule(P, (0, yb + 0.004, ze - 0.012), (0, yb - 0.0125, ze - 0.046), 0.0105, 0.0032) * 1.0, np.abs(P[:, 0]) - 0.011, 0.004), (-0.02, yb - 0.03, ze - 0.06), (0.02, yb + 0.03, ze + 0.01), Mat((1, 1, 1), 0.35, 0.0, "C", grain=0.03),
          tag="beak", k=0.003)
    H.add(lambda P: smax(smax(np.abs(dome(P) - 0.0030 - 0.0120 * ramp(-P[:, 1], 0.0, 0.050)) - 0.0022, np.abs(P[:, 2] - ze - 0.012) - 0.0085, 0.002), -(P[:, 1] + 0.085), 0.002), (-0.165, -0.09, ze - 0.02), (0.165, 0.165, ze + 0.04), Mat((1, 1, 1), 0.55, 0.0, "C", grain=0.05), tag="band")
    H.done(0.0020, 3000)


def zoek(fn, x, z):
    """The outside of a surface in front of his face."""
    y = -0.26
    for _ in range(40):
        y += max(float(fn(np.float32([[x, y, z]]))[0]), 0.0001) * 0.9
    return y


# ---- the iron suit: a round helmet with one wide window, enamel with copper nails
HELM, DIK = ((0, -0.018, 0.232), (0.1500, 0.1700, 0.1660)), 0.0085


def ruit(P):
    """The window: wide and round at the ends."""
    x, z = np.abs(P[:, 0]), P[:, 2] - 0.212
    return np.maximum(np.hypot(np.maximum(x - 0.056, 0), z) - 0.0520, P[:, 1] + 0.020).astype(np.float32)


def helm(H):
    c, r = HELM
    out, inn = ell(c, r), ell(c, np.array(r) - DIK)

    def bol(P):
        return smin(out(P), geo.capsule(P, (0, -0.028, 0.13), (0, -0.034, 0.090), 0.120, 0.121), 0.025)      # wide in front: his chin is in it

    def det(P, N, o):
        q = P - np.float32(c)
        ins = np.einsum("ij,ij->i", N, q) < 0
        band = np.where(q[:, 1] > -0.09, np.abs(P[:, 0]) - 0.0200, 1)
        dab(o, np.arange(len(P)), (1, 1, 1), region="B", k=np.clip(0.5 - band / 0.0009, 0, 1) * (P[:, 2] > 0.16))
        line(o, np.where(P[:, 2] > 0.16, np.abs(P[:, 0]) - 0.0265, 1), 0.0016, (0.97, 0.97, 0.95), region=None)
        ster(o, P, 0, 0.250, 0.036, (N[:, 1] > 0.3) & ~ins, region="C")
        dab(o, ins, (0.80, 0.82, 0.84), region=None, rough=0.85)
    email = Mat((1, 1, 1), 0.20, 0.0, "A", detail=H.det(det), grain=0.008, wash=0.9)
    H.add(lambda P: smax(smax(smax(bol(P), -smin(inn(P), geo.capsule(P, (0, -0.028, 0.14), (0, -0.034, 0.05), 0.1105, 0.1120), 0.02), 0.002), -ruit(P), 0.004), 0.080 - P[:, 2], 0.004), (-0.165, -0.20, 0.068), (0.165, 0.165, 0.405), email, tag="shell")
    H.add(lambda P: smax(np.abs(ruit(P)) - 0.0075, np.abs(bol(P)) - 0.0075, 0.005), (-0.13, -0.205, 0.14), (0.13, -0.005, 0.29), Mat((1, 1, 1), 0.30, 0.0, "B", grain=0.01), tag="frame", bias=0.0005)
    H.add(lambda P: geo.torus(P, (0, -0.034, 0.085), 0.1185, 0.0095, None, 1.0, 1.0), (-0.14, -0.175, 0.068), (0.14, 0.11, 0.103), KOPER, tag="ring")
    for k in range(10):                                                     # copper nails round the window
        a = 2 * math.pi * (k + 0.5) / 10
        x, z = 0.056 * np.sign(math.cos(a)) * min(1, abs(math.cos(a)) * 1.6) + 0.0660 * math.cos(a), 0.212 + 0.0660 * math.sin(a)
        y = zoek(bol, x, z)
        H.add(lambda P, p=np.float32([x, y, z]): geo.sphere(P, p, 0.0056), (x - 0.01, y - 0.01, z - 0.01), (x + 0.01, y + 0.01, z + 0.01), KOPER, tag="nail")
    for s in (1, -1):                                                       # round covers over his ears: what the window turns on
        x = s * 0.146
        H.add(lambda P, x=x, s=s: smax(geo.capsule(P, (x, AS[1], AS[2]), (x + s * 0.016, AS[1], AS[2]), 0.0330, 0.0300), np.abs(P[:, 0] - x - s * 0.006) - 0.0125, 0.005), (x - 0.03, -0.055, 0.19), (x + 0.03, 0.03, 0.28), Mat((1, 1, 1), 0.25, 0.0, "B"), tag="ear")
        H.add(lambda P, x=x, s=s: geo.sphere(P, np.float32([x + s * 0.016, AS[1], AS[2]]), 0.0125), (x - 0.03, -0.03, 0.21), (x + 0.04, 0.01, 0.26), KOPER, tag="ear")
    # on top the whistle of a kettle
    zt = c[2] + r[2]
    H.add(lambda P: geo.capsule(P, (0, c[1], zt - 0.004), (0, c[1], zt + 0.012), 0.0200, 0.0150), (-0.03, -0.05, zt - 0.02), (0.03, 0.02, zt + 0.035), KOPER, tag="whistle", k=0.004)
    H.add(lambda P: smax(geo.capsule(P, (0, c[1], zt + 0.014), (0, c[1], zt + 0.042), 0.0095, 0.0125), P[:, 2] - zt - 0.040, 0.003), (-0.03, -0.05, zt), (0.03, 0.02, zt + 0.06), KOPER, tag="whistle", k=0.002)
    H.add(lambda P: geo.capsule(P, (0, c[1], zt + 0.036), (0, c[1], zt + 0.06), 0.0070), (-0.02, -0.04, zt + 0.02), (0.02, 0.01, zt + 0.07), cut=True)
    H.done(0.0022, 5200)


def vizier(H):
    """The glass of the helmet, with a handle: it goes up over the top."""
    c, r = np.array(HELM[0]), np.array(HELM[1]) - 0.0045

    def vis(a, v):
        s = 0.16
        p = np.array([math.cos(a), math.sin(a)])
        for _ in range(40):
            s -= float(ruit(np.float32([[p[0] * s, -0.15, 0.212 + p[1] * s]]))[0]) * 0.7
        x, z = p[0] * s * v, 0.212 + p[1] * s * v - c[2]
        return c + [x, -math.sqrt(max(1 - (x / r[0]) ** 2 - (z / r[2]) ** 2, 0.02)) * r[1], z]
    V, Q = patch(vis, 41, 8, (0, 2 * math.pi), (0.003, 1.0))
    H.glass(V, Q, c)
    y = zoek(ell(HELM[0], r), 0, 0.160)
    H.add(lambda P: smax(geo.capsule(P, (-0.022, y - 0.004, 0.166), (0.022, y - 0.004, 0.166), 0.0065), -(P[:, 2] - 0.05), 0.002), (-0.04, y - 0.02, 0.15), (0.04, y + 0.02, 0.18), KOPER, tag="grip")
    H.done(0.0020, 300)


def lamp(rig, B, A):
    """The lantern of the owl, on his left hip: a glass between two copper lids, with a ring to carry it. The light in it is the game's."""
    T = Tailor(rig)
    K, F = T.k, T.F
    F.W = "pelvis"
    c = lampplek(T)
    x, y, z = c
    koper = KOPER
    F.cap((x, y, z - 0.034 * K), (x, y, z - 0.028 * K), 0.0230 * K, 0.0210 * K, koper, tag="lid")
    F.cap((x, y, z + 0.028 * K), (x, y, z + 0.040 * K), 0.0215 * K, 0.0100 * K, koper, tag="lid", k=0.002)
    for i in range(4):
        a = math.pi * (i + 0.5) / 2
        F.cap((x + 0.0215 * K * math.cos(a), y + 0.0215 * K * math.sin(a), z - 0.030 * K), (x + 0.0215 * K * math.cos(a), y + 0.0215 * K * math.sin(a), z + 0.030 * K), 0.0026 * K, 0.0026 * K, koper, tag="bar")
    F.add(lambda P: geo.torus(P, (x, y, z + 0.062 * K), 0.0150 * K, 0.0030 * K, ry(90)), (x - 0.01 * K, y - 0.025 * K, z + 0.04 * K), (x + 0.01 * K, y + 0.025 * K, z + 0.085 * K), koper, tag="ring")
    F.ell((x, y, z - 0.004 * K), (0.0085 * K, 0.0085 * K, 0.0135 * K), Mat((1.0, 0.80, 0.42), 0.6), tag="flame")
    F.cap((x, y, z - 0.028 * K), (x, y, z - 0.014 * K), 0.0050 * K, 0.0040 * K, Mat((0.3, 0.25, 0.2), 0.8), tag="wick")

    A.sculpt(F, 0.0017 * K, 1500)

    def glas(a, v):
        return np.array([x + 0.0190 * K * math.cos(a), y + 0.0190 * K * math.sin(a), z + v * K])
    V, Q = patch(glas, 21, 3, (0, 2 * math.pi), (-0.030, 0.030))
    A.skin(V, outward(V, Q, c), rig.one(V, "pelvis"), None, glass=True)


def lampplek(T):
    K = T.k
    return np.array([(T.at(T.zh + 0.03 * K)[0] + 0.036 * K), 0.030 * K, T.zh - 0.010 * K])


# ---- the pieces of enamel
def email(detail=None, region="A"):
    return Mat((1, 1, 1), 0.20, 0.0, region, detail=detail, grain=0.008, wash=0.9)


RAND = Mat((1, 1, 1), 0.28, 0.0, "B", grain=0.01)


def nagels(F, pts, r):
    for p in pts:
        p = np.asarray(p, float)
        F.add(lambda P, p=np.float32(p): geo.sphere(P, p, r), p - r * 1.2, p + r * 1.2, KOPER, tag="nail")


def borst(rig, B, A):
    """The front and back in one: round as a kettle, a rim of the second colour at his neck, his arms and his waist, and his star."""
    T = Tailor(rig)
    K, J, F = T.k, T.J, T.F
    F.W = "chest"
    lo = T.zh + 0.118 * K
    bol = lambda z: 0.0215 * K + 0.0120 * K * np.exp(-((z - T.zn + 0.120 * K) / (0.060 * K)) ** 2)  # noqa: E731

    def romp(P):
        return smin(T.trunk(P, bol), geo.ellipsoid(P, (0, T.front(T.zn - 0.115 * K, 0.0) + 0.030 * K, T.zn - 0.118 * K), (0.098 * K, 0.062 * K, 0.080 * K)), 0.03 * K)

    def gaten(P):
        """What is left open: his neck, his arms, his waist."""
        d = capsule(P, (0, 0.012 * K, T.zn - 0.05 * K), (0, 0.004 * K, T.zn + 0.10 * K), 0.066 * K, 0.076 * K)
        for e, s in SIDES:
            sh = J["shoulder_" + e]
            d = np.minimum(d, capsule(P, sh + np.array([-s * 0.012 * K, 0, 0]), sh + np.array([s * 0.12 * K, 0, -0.10 * K]), 0.0500 * K, 0.075 * K))
        return np.minimum(np.minimum(d, P[:, 2] - lo), T.zn + 0.004 * K - P[:, 2])

    def det(P, N, o):
        ins = np.einsum("ij,ij->i", N, P - np.float32([0, 0.004 * K, 0]) * [1, 1, 0] - np.stack([0 * P[:, 0], 0 * P[:, 0], P[:, 2]], 1)) < 0
        ster(o, P, 0, T.zn - 0.128 * K, 0.052 * K, (N[:, 1] < -0.3) & ~ins, region="C", K=K)
        a = P[:, 2] - (lo + 0.030 * K)
        line(o, np.where(~ins, a, 1), 0.0075 * K, (1, 1, 1), region="B")
        line(o, np.where(~ins, a - 0.0125 * K, 1), 0.0016 * K, (1, 1, 1), region="C")
        dab(o, ins, (0.55, 0.57, 0.60), region=None, rough=0.9)
    F.add(lambda P: smax(schild(romp(P), 0.0070 * K), -gaten(P), 0.003 * K), (-0.17 * K, -0.17 * K, lo - 0.01 * K), (0.17 * K, 0.17 * K, T.zn + 0.02 * K), email(det), tag="shell")
    F.add(lambda P: np.hypot(gaten(P), romp(P) - 0.004 * K) - 0.0072 * K, (-0.17 * K, -0.17 * K, lo - 0.02 * K), (0.17 * K, 0.17 * K, T.zn + 0.02 * K), RAND, tag="rim", bias=0.0004)
    q = []
    for a in np.radians([-62, -38, 38, 62, 118, 142, 218, 242]):
        z = lo + 0.030 * K
        d = np.array([math.sin(a), -math.cos(a), 0])
        r = 0.05 * K
        for _ in range(40):
            r -= float(romp(np.float32([d * r + [0, 0, z]]))[0]) * 0.8
        q.append(d * (r + 0.0072 * K) + [0, 0, z])
    nagels(F, q, 0.0052 * K)
    A.sculpt(F, 0.0023 * K, 5200)


def ketel(rig, B, A):
    """On his back: a little copper kettle between two round housings, open below and above, where the turbines turn."""
    T = Tailor(rig)
    K, F = T.k, T.F
    F.W = "chest"
    y0 = T.backy(T.zn - 0.12 * K, 0.030 * K)

    def kd(P, N, o):
        line(o, P[:, 2] - (T.zn - 0.118 * K), 0.0085 * K, (1, 1, 1), region="B")
    F.ell((0, y0 + 0.022 * K, T.zn - 0.118 * K), (0.044 * K, 0.040 * K, 0.066 * K), KOPER.but(detail=kd), tag="kettle")
    F.cap((0, y0 + 0.022 * K, T.zn - 0.056 * K), (0, y0 + 0.022 * K, T.zn - 0.040 * K), 0.018 * K, 0.012 * K, RAND, tag="lid", k=0.002)
    F.box((0, y0 + 0.000 * K, T.zn - 0.118 * K), (0.074 * K, 0.010 * K, 0.030 * K), 0.006 * K, GRIJS, tag="frame", k=0.004)
    for s in (1, -1):
        c, ax = turbine(T, s)
        R_ = geo.align((0, 0, 1), ax)

        def huis(P, c=np.float32(c), ax=np.float32(ax)):
            q = P - c
            t = q @ ax
            r = np.linalg.norm(q - t[:, None] * ax, axis=1)
            return smax(np.abs(r - (0.0555 * K - 0.10 * t - 1.6 / K * t * t)) - 0.0042 * K, np.abs(t) - 0.040 * K, 0.004 * K)

        def hd(P, N, o, c=np.float32(c), ax=np.float32(ax)):
            q = P - c
            t = q @ ax
            r = np.linalg.norm(q - t[:, None] * ax, axis=1)
            line(o, t - 0.004 * K, 0.0085 * K, (1, 1, 1), region="B")
            dab(o, r < 0.0520 * K, (0.20, 0.21, 0.23), region=None, rough=0.6)
        F.add(huis, c - 0.085 * K, c + 0.085 * K, email(hd), tag="house")
        for q, rr in ((0.040, 0.0497), (-0.040, 0.0575)):
            F.add(lambda P, p=c + ax * q * K, R_=R_, rr=rr: geo.torus(P, p, rr * K, 0.0062 * K, R_), c - 0.09 * K, c + 0.09 * K, RAND if q < 0 else KOPER, tag="ring", bias=0.0004)
        for k in range(3):                                      # three thin arms that hold the middle
            a = 2 * math.pi * k / 3 + 0.4
            d = R_ @ np.array([math.cos(a), math.sin(a), 0])
            F.cap(c + ax * 0.026 * K, c + ax * 0.026 * K + d * 0.052 * K, 0.0030 * K, 0.0030 * K, GRIJS, tag="arm")
        F.cap((0, y0 + 0.012 * K, T.zn - 0.118 * K), c - np.array([s * 0.050 * K, 0, 0]), 0.012 * K, 0.012 * K, GRIJS, tag="arm")
    A.sculpt(F, 0.0023 * K, 6800)


def turbine(T, s):
    """The middle of a housing and the way it blows from: straight down when he hovers, a little outwards."""
    K = T.k
    return np.array([s * 0.098 * K, T.backy(T.zn - 0.12 * K, 0.030 * K) + 0.042 * K, T.zn - 0.112 * K]), unit(np.array([-s * 0.14, -0.20, 1.0]))


def rotor(rig, B, A):
    """The wheel in the housings: seven blades and a copper nose. It stands on its own axis: the game turns it."""
    K, F = rig.k, geo.Field()
    F.W = "chest"
    F.cap((0, 0, -0.012 * K), (0, 0, 0.014 * K), 0.0130 * K, 0.0080 * K, KOPER, tag="nose")
    for k in range(7):
        a = 2 * math.pi * k / 7
        Rz = rz(math.degrees(a))
        F.add(lambda P, M=np.float32(Rz @ rx(34)), Rz=np.float32(Rz): smax(geo.box(P @ Rz @ np.float32(rx(34)), (0.029 * K, 0, 0), (0.0195 * K, 0.0125 * K, 0.0012 * K), 0.001 * K), np.linalg.norm(P[:, :2], axis=1) - 0.0475 * K, 0.002), (-0.052 * K, -0.052 * K, -0.014 * K), (0.052 * K, 0.052 * K, 0.014 * K),
              email(region="B"), tag="blade", k=0.001)
    A.sculpt(F, 0.0014 * K, 1800, weights=lambda V: rig.one(V, "chest"))


def riem(rig, B, A):
    """Round his hips: a wide rim with two round plates at the sides."""
    T = Tailor(rig)
    K, J, F = T.k, T.J, T.F
    F.W = "pelvis"
    z = T.zh + 0.052 * K
    F.add(lambda P: smax(schild(T.trunk(P, 0.0180 * K), 0.0085 * K), np.abs(P[:, 2] - z) - 0.0190 * K, 0.006 * K), (-0.17 * K, -0.15 * K, z - 0.03 * K), (0.17 * K, 0.15 * K, z + 0.03 * K), email(region="B"), tag="belt")
    F.add(lambda P: smax(np.abs(np.abs(P[:, 2] - z) - 0.0170 * K) - 0.0028 * K, np.abs(T.trunk(P, 0.0180 * K) - 0.0085 * K) - 0.0032 * K, 0.002 * K), (-0.17 * K, -0.15 * K, z - 0.03 * K), (0.17 * K, 0.15 * K, z + 0.03 * K), KOPER, tag="belt")
    y = T.front(z, 0.0265 * K)
    F.cap((0, y + 0.004 * K, z), (0, y - 0.005 * K, z), 0.0240 * K, 0.0215 * K, email(), tag="plate")
    for s in (1, -1):
        x = s * (T.at(z)[0] + 0.024 * K)
        F.add(lambda P, x=x, s=s: smax(geo.sphere(P, np.float32([x - s * 0.030 * K, 0.008 * K, z - 0.020 * K]), 0.0530 * K), -(P[:, 0] * s - abs(x) + 0.004 * K), 0.004 * K), (x - 0.05 * K, -0.05 * K, z - 0.08 * K), (x + 0.05 * K, 0.07 * K, z + 0.04 * K), email(), tag="hip")
    A.sculpt(F, 0.0023 * K, 2600)


def schouder(e):
    def make(rig, B, A):
        """A round cap over his shoulder."""
        T = Tailor(rig)
        K, J, F = T.k, T.J, T.F
        s = 1 if e == "l" else -1
        F.W = "uarm_" + e
        sh, el = J["shoulder_" + e], J["elbow_" + e]
        d = np.float32(unit(el - sh))
        c = np.float32(sh + np.array([s * 0.006 * K, 0.002 * K, 0.004 * K]))
        bol = lambda P: geo.ellipsoid(P, c, (0.0560 * K, 0.0600 * K, 0.0580 * K))  # noqa: E731
        snede = lambda P: np.maximum((P - c) @ d - 0.030 * K, -((P - c) @ np.float32([s, 0, 0.55])) - 0.014 * K)  # noqa: E731
        F.add(lambda P: smax(schild(bol(P), 0.0068 * K), snede(P), 0.003 * K), c - 0.08 * K, c + 0.08 * K, email(), tag="cap")
        F.add(lambda P: np.hypot(snede(P), bol(P) - 0.0036 * K) - 0.0062 * K, c - 0.08 * K, c + 0.08 * K, RAND, tag="rim", bias=0.0004)
        o_ = np.float32(unit((s, 0, 0.55)))
        nagels(F, [c + o_ * 0.0625 * K], 0.0120 * K)
        A.sculpt(F, 0.0021 * K, 1800)
    return make


def koker(A, F, K, a, b, r0, r1, bone, tris, knop=None, detail=None):
    """A tube of enamel round an arm or a leg, with a rim at both ends."""
    F.W = bone
    a, b = np.float32(a), np.float32(b)
    L = float(np.linalg.norm(b - a))
    d = (b - a) / L

    def om(P):
        t = (P - a) @ d
        return t, np.linalg.norm(P - a - t[:, None] * d, axis=1) - (r0 + (r1 - r0) * np.clip(t / L, 0, 1) + 0.10 * K * np.clip(t / L, 0, 1) * (1 - np.clip(t / L, 0, 1)) * 0.35)
    lo, hi = np.minimum(a, b) - max(r0, r1) - 0.02 * K, np.maximum(a, b) + max(r0, r1) + 0.02 * K
    F.add(lambda P: smax(schild(om(P)[1], 0.0065 * K), np.abs(om(P)[0] - L / 2) - L / 2, 0.003 * K), lo, hi, email(detail), tag="tube")
    F.add(lambda P: np.hypot(np.abs(om(P)[0] - L / 2) - L / 2, om(P)[1] - 0.0033 * K) - 0.0060 * K, lo, hi, RAND, tag="rim", bias=0.0004)
    if knop is not None:
        nagels(F, knop, 0.0068 * K)
    A.sculpt(F, 0.0021 * K, tris)


def arm(e):
    def make(rig, B, A):
        """Round his forearm."""
        K, J, F = rig.k, rig.J, geo.Field()
        el, wr = J["elbow_" + e], J["wrist_" + e]
        d = unit(wr - el)
        L = np.linalg.norm(wr - el)
        koker(A, F, K, el + d * 0.36 * L, wr - d * 0.004 * K, rig.r["elbow"] + 0.0165 * K, rig.r["wrist"] + 0.0190 * K, "farm_" + e, 1800)
    return make


def hand(e):
    def make(rig, B, A):
        """A plate over the back of his hand."""
        K, J, F = rig.k, rig.J, geo.Field()
        F.W = "hand_" + e
        wr, d = J["wrist_" + e], unit(J["wrist_" + e] - J["elbow_" + e])
        f = np.asarray(rig.palm[e] if e in rig.palm else np.eye(3))                      # its columns: x to the back of the hand or the palm, z away from the fingers
        s = 1 if e == "l" else -1
        rug = f[:, 0] if f[:, 0] @ np.array([s, 0, 0.3]) > 0 else -f[:, 0]
        c = wr + d * 0.036 * K + rug * 0.0100 * K
        R_ = np.stack([rug, np.cross(d, rug), d], 1)
        F.add(lambda P: smax(schild(geo.ellipsoid(P, c, (0.0190 * K, 0.0330 * K, 0.0400 * K), R_), 0.0055 * K), -((P - np.float32(c)) @ np.float32(rug)) + 0.001 * K, 0.003 * K), c - 0.055 * K, c + 0.055 * K, email(), tag="plate")
        F.add(lambda P: np.hypot(geo.ellipsoid(P, c, (0.0190 * K, 0.0330 * K, 0.0400 * K), R_) - 0.0028 * K, (P - np.float32(c)) @ np.float32(rug) - 0.001 * K) - 0.0046 * K, c - 0.055 * K, c + 0.055 * K, RAND, tag="rim", bias=0.0004)
        nagels(F, [c + rug * 0.0245 * K], 0.0080 * K)
        A.sculpt(F, 0.0018 * K, 1100)
    return make


def scheen(e):
    def make(rig, B, A):
        """Round his shin, with a round cap before his knee."""
        K, J, F = rig.k, rig.J, geo.Field()
        kn, an = J["knee_" + e], J["ankle_" + e]
        c = np.float32(kn + np.array([0, -0.004 * K, -0.012 * K]))
        F.W = "shin_" + e
        F.add(lambda P: smax(schild(geo.ellipsoid(P, c, (0.0520 * K, 0.0610 * K, 0.0430 * K)), 0.0060 * K), P[:, 1] - c[1] + 0.024 * K, 0.004 * K), c - 0.08 * K, c + 0.08 * K, email(region="B"), tag="knee")
        nagels(F, [c + np.array([0, -0.0665 * K, 0])], 0.0090 * K)
        koker(A, F, K, kn + (an - kn) * 0.30 + [0, 0.004 * K, 0], kn + (an - kn) * 0.80, rig.r["calf"] + 0.0190 * K, rig.r["ankle"] + 0.0290 * K, "shin_" + e, 2600)
    return make


def laars(e):
    def make(rig, B, A):
        """A round boot over his own."""
        T = Tailor(rig)
        K, J = T.k, T.J
        s = 1 if e == "l" else -1
        boots(T, "A", shaft=0.028, strap=False, sole=Mat((1, 1, 1), 0.4, 0.0, "B"), sole_h=0.024, grow=0.0100, wide=0.0085, rough=0.20)
        T.F.parts = [p for p in T.F.parts if (p["lo"][0] + p["hi"][0]) * s > 0]
        an = J["ankle_" + e]
        up = T.upper[e]
        T.F.add(lambda P: smax(up(P) - 0.0050 * K, np.abs(P[:, 1] - J["ball_" + e][1] - 0.030 * K - 0.35 * (P[:, 2] - 0.03 * K)) - 0.0085 * K, 0.003 * K), an - [0.09 * K, 0.15 * K, 0.06 * K], an + [0.09 * K, 0.08 * K, 0.05 * K], RAND, tag="strap", bias=0.0003)
        A.sculpt(T.F, 0.0023 * K, 2200, weights=lambda V: rig.one(V, "foot_" + e))
    return make


# ================================================================ the list
# ================================================================ 4. his dog: a little cape on its collar
# The dog of Tools/pet/dog.py: it looks along -y. The line in the middle of the cloth as it lies on its back, from the collar to the tail (IslandHeldHond.cpp has the same five points).
HOND = np.array([(0, -.152, .622), (0, -.060, .592), (0, .045, .580), (0, .150, .588), (0, .252, .590)])


def hondkaap(rig, B, A):
    """A sheet over its back that hangs down a little on both sides. Bone 0 goes with the collar, 1 to 4 are the lengths between the five points; none of them are his own bones."""
    nz, nx = 25, 25
    v = np.linspace(0, 4, nz)[:, None] * np.ones((1, nx))
    u = np.linspace(-1, 1, nx)[None, :] * np.ones((nz, 1))
    q = np.clip((v - 2.9) / 1.1, 0, 1)
    u = u * (0.30 + 0.70 * np.sqrt(np.maximum(1 - q ** 2.6, 0)))          # round corners at the hem
    a = np.radians(np.interp(v, [0, 0.5, 1.4, 4], [74, 76, 80, 84])) * u
    rx_, rz_ = np.interp(v, [0, 0.6, 1, 2, 3, 4], [.094, .108, .124, .138, .152, .162]), np.interp(v, [0, 1, 4], [.092, .100, .108])
    y, z = np.interp(v, np.arange(5), HOND[:, 1]), np.interp(v, np.arange(5), HOND[:, 2])
    golf = 0.0055 * np.cos(u * math.pi * 3.5) * np.clip(v / 4, 0, 1)
    P = np.stack([(rx_ + golf) * np.sin(a), y - .036 * (1 - np.cos(a)) * np.clip(1 - v, 0, 1), z - (rz_ + golf) * (1 - np.cos(a)) + golf * np.cos(a)], -1)
    n = np.cross(np.gradient(P, axis=1), np.gradient(P, axis=0))
    n /= np.maximum(np.linalg.norm(n, axis=2, keepdims=True), 1e-9)
    n = -n if n[nz // 2, nx // 2, 2] < 0 else n
    uit, onder = (P + n * 0.0024).reshape(-1, 3), (P - n * 0.0024).reshape(-1, 3)
    idx = np.arange(nx * nz).reshape(nz, nx)
    Q = np.stack([idx[:-1, :-1].ravel(), idx[:-1, 1:].ravel(), idx[1:, 1:].ravel(), idx[1:, :-1].ravel()], 1)
    goed = np.cross(uit[Q[:, 1]] - uit[Q[:, 0]], uit[Q[:, 2]] - uit[Q[:, 0]])[:, 2].mean() > 0
    Q = Q if goed else Q[:, ::-1]
    o = nx * nz
    ring = np.concatenate([idx[0], idx[1:, -1], idx[-1, -2::-1], idx[-2:0:-1, 0]])
    nr = np.roll(ring, -1)
    rand = np.stack([ring, nr, nr + o, ring + o], 1)
    V, Q = np.concatenate([uit, onder]), np.concatenate([Q, Q[:, ::-1] + o, rand[:, ::-1] if goed else rand])

    def plek(P):
        return np.interp(P[:, 1], HOND[:, 1], np.arange(5))

    def gewicht(P, v=None):
        v = plek(P) if v is None else v
        W = np.zeros((len(P), NB))
        for k in range(1, 5):
            W[:, k] = np.clip(1.0 - np.abs(v - (k - 0.5)), 0, 1)
        W[:, 1] += np.clip(0.5 - v, 0, 1)
        W[:, 4] += np.clip(v - 3.5, 0, 1)
        top = ramp(0.22 - v, 0.0, 0.22)
        W *= (1 - top)[:, None]
        W[:, 0] += top
        return W / W.sum(1, keepdims=True)

    def cd(P, N, o):
        v = plek(P)
        boven = N[:, 2] > 0
        o["rgb"] *= (1 + 0.05 * NOISE.fbm(P * np.float32([60, 60, 60]), 2))[:, None]
        dab(o, ~boven, (0.92, 0.92, 0.92), region="B")
        # his star in the middle, and a border along the hem and the sides
        w = np.interp(v, [0, 0.6, 1, 2, 3, 4], [.094, .108, .124, .138, .152, .162])
        hoek_ = np.arcsin(np.clip(P[:, 0] / w, -1, 1))
        Pl = np.stack([hoek_ * w, np.zeros(len(P)), -(P[:, 1] - HOND[3][1] + 0.028)], 1)
        ster(o, Pl, 0, 0, 0.062, boven, region="B")
        breed = np.radians(np.interp(v, [0, 0.5, 1.4, 4], [74, 76, 80, 84])) * w * (0.30 + 0.70 * np.sqrt(np.maximum(1 - np.clip((v - 2.9) / 1.1, 0, 1) ** 2.6, 0)))
        rn = np.minimum(breed - np.abs(hoek_ * w), (HOND[4][1] - P[:, 1]))
        line(o, np.where(boven & (v > 0.25), rn - 0.0125, 1), 0.0042, (1, 1, 1), region="B")
    A.skin(V, Q, gewicht(V, np.concatenate([v.ravel(), v.ravel()])), Mat((1, 1, 1), 0.84, 0.0, "A", detail=cd, grain=0.04), density=1.1)
    # two wooden buttons where it is fastened to the collar
    F = geo.Field()
    for s in (1, -1):
        c = np.float32([s * .0885, -.196, .578])
        F.add(ell(c, (.0085, .0135, .0135)), c - .03, c + .03, Mat((1, 1, 1), 0.45, 0.0, "C", grain=0.05), tag="knop", W=lambda P: gewicht(P, np.zeros(len(P))))
    A.sculpt(F, 0.0016, 700)


SKIN = (.89, .68, .55)
KLEUR = {"spinner": ((.12, .65, .63), (.95, .55, .16), (.23, .165, .335)), "uil": ((.29, .23, .47), (.91, .83, .65), (.78, .455, .23)), "ijzer": ((.875, .91, .895), (.185, .50, .72), (.79, .50, .235))}
PAK = {               # name: (maker, sort, colours, size of the pictures)
    "spinner": (spinner, "lijf", "spinner", 2048), "uil": (uil, "lijf", "uil", 2048), "ijzer": (ijzer, "lijf", "ijzer", 1024),
    "muts": (muts, "hoed", "spinner", 1024), "kap": (kap, "hoed", "uil", 1024),
    "bril": (bril, "hoofd", "spinner", 512), "masker": (masker, "hoofd", "uil", 1024), "lamp": (lamp, "stuk", "uil", 512),
    "helm": (helm, "hoofd", "ijzer", 1024), "vizier": (vizier, "hoofd", "ijzer", 256),
    "borst": (borst, "stuk", "ijzer", 1024), "ketel": (ketel, "stuk", "ijzer", 1024), "rotor": (rotor, "stuk", "ijzer", 256), "riem": (riem, "stuk", "ijzer", 512),
    "hond": (hondkaap, "dier", "uil", 512),
    **{f"{n}{e}": (f(e), "stuk", "ijzer", 512) for n, f in (("schouder", schouder), ("arm", arm), ("hand", hand), ("scheen", scheen), ("laars", laars)) for e in "lr"}}


def make(name, out, size, lods):
    import asset
    import hero
    import paint
    rig, B = hero.rig()
    fn, sort, kleur, px = PAK[name]
    A = asset.Asset("pak_" + name, rig, size(px))
    if sort in ("hoed", "hoofd"):
        import face as F_
        from hair import Skull
        H = Hatter(A, rig, Skull(F_.face()))
        H.bare = Skull(F_.face(ear=0.25))
        fn(H)
    else:
        fn(rig, B, A)
    A.shade = paint.Shade([p["field"] for p in A.pieces if p["field"]], voxel=0.008 if sort == "lijf" else 0.006)
    A.build().write(out, lods if sort in ("lijf", "hoed") else (), dict(tints=[*KLEUR[kleur], SKIN], hide={"muts": 3, "kap": 3}.get(name, 0)))


def main(out, root):
    """Art/Hero/pak.json: what there is, for the import."""
    lo, hi = {}, {}
    parts = []
    for n, (fn, sort, kleur, px) in PAK.items():
        f = os.path.join(out, f"pak_{n}.json")
        if not os.path.exists(f):
            continue
        s = json.load(open(f))
        a, b = s["rest"]["min"], s["rest"]["max"]
        low, high = [a[0] * 100, -b[1] * 100, a[2] * 100], [b[0] * 100, -a[1] * 100, b[2] * 100]
        if sort == "lijf":
            low, high = [-95.0, -95.0, -30.0], [95.0, 95.0, 175.0]
        elif sort == "hoed":
            low, high = [-60.0, -65.0, 20.0], [60.0, 65.0, 175.0]
        elif sort == "dier":
            low, high = [-70.0, -90.0, -20.0], [70.0, 90.0, 130.0]
        else:
            low, high = [x - 1.0 for x in low], [x + 1.0 for x in high]
        parts.append(dict(id="pak_" + n, kind="pak", name=n, dutch=n, bones="hero", tints=s["tints"], hide=s.get("hide", 0), glass=s["glass"], strands=0, lods=[x["mesh"] for x in s["lods"]], low=[round(x, 1) for x in low], high=[round(x, 1) for x in high]))
    with open(os.path.join(out, "pak.json"), "w") as f:
        json.dump(dict(parts=parts), f, indent=1)
    print(f"HERO pak: {len(parts)} parts", flush=True)
