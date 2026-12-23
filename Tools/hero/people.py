"""The people of the story: each one mesh with its own colours, its own skeleton and its own clips (idle, talk, wave, cheer, walk, point)."""
import json
import math
import os

import numpy as np

import body
import face as F_
import geo
import hats
import heads
import outfits as O
import rig as R
from geo import NOISE, capsule, ramp, rx, ry, rz, smax, smin, unit
from hair import Hair, Skull, hairline
from paint import Mat, dab
from rig import BI, NB, SIDES
from wear import BOLT, BRASS, DARK, RUBBER, STEEL, WHITE, Tailor, cotton, drape, elbowfolds, kneefolds, line, plus, poly, stitch


# ================================================================ clothes only they wear
def coat_weights(rig, hem, wide=0.105):
    """A long coat: the trunk above the hips, below them both legs, with a soft change from the left to the right one."""
    K, zh = rig.k, rig.J["hip_l"][2]

    def w(V):
        W = rig.weights(V)
        t = ramp(zh + 0.09 * K - V[:, 2], 0.0, 0.26 * K) * 0.88
        l = ramp(V[:, 0], -wide * K, wide * K)
        S = np.zeros((len(V), NB))
        S[:, BI["pelvis"]], S[:, BI["thigh_l"]], S[:, BI["thigh_r"]] = 1 - t, t * l, t * (1 - l)
        a = ramp(V[:, 2], zh + 0.02 * K, zh + 0.10 * K)[:, None]
        return W * a + S * (1 - a)
    return w


def under_coat(rig, hem):
    """Trousers under a long coat: under it they move as the coat does, so a thigh never comes through it; below the hem as legs."""
    K = rig.k
    cw = coat_weights(rig, hem)

    def w(V):
        a = ramp(V[:, 2], hem + 0.012 * K, hem + 0.060 * K)[:, None]
        return rig.weights(V) * (1 - a) + cw(V) * a
    return w


def long_coat(T, mat, hem, grow=0.018, flare=0.050, **kw):
    """A coat to halfway the thighs (or lower), open below."""
    K = T.k
    z1 = T.zh + 0.16 * K

    def gz(z):
        return (grow + flare * ramp(z1 - z, 0.0, z1 - hem) ** 1.15) * K
    W = coat_weights(T.R, hem)
    t = T.top(mat, grow=grow * K, flare=gz, hem=hem, W=W, **kw)
    w = 0.34 * K
    disp = kw.get("disp")

    def hollow(P):
        d = T.trunk(P, lambda z: gz(z) - 0.0085 * K)                # the inside follows the folds of the outside, or a deep fold goes through
        if disp is not None:
            d = d - disp(P)
        return smax(d, P[:, 2] - T.zh + 0.02 * K, 0.01 * K)
    T.F.add(hollow, (-w, -0.26 * K, hem - 0.03), (w, 0.26 * K, T.zh), cut=True, tag="hollow", k=0.002)
    t["gz"] = gz
    t["disp"] = disp
    t["W"] = W
    return t


def button(T, x, z, g, r=0.0085, mat=BRASS, W=None):
    K = T.k
    y = T.front(z, g)
    W = W if W is not None else "chest" if z > T.J["spine"][2] + 0.08 * K else None          # on a coat: the coat's own weights, or it slides over it
    T.F.add(lambda P: geo.ellipsoid(P, (x, y, z), (r * K, 0.0042 * K, r * K)), (x - r * K, y - 0.006 * K, z - r * K), (x + r * K, y + 0.006 * K, z + r * K), mat, tag="button", W=W)


def raincoat(T):
    """Opa Kees: a yellow oilskin with a big collar, a flap over the buttons and pockets."""
    K, F, zn, zh = T.k, T.F, T.zn, T.zh
    hem = zh - 0.20 * K
    Y = (0.96, 0.71, 0.07)

    def det(P, N, o):
        O.armseams(T, P, o, 0.4)
        O.seam(o, P[:, 2] - hem - 0.022 * K, 0.0014 * K, 0.35)
        fr = N[:, 1] < -0.1
        for c in (-0.030, 0.030):
            O.seam(o, P[:, 0] - c * K, 0.0014 * K, 0.40, fr & (P[:, 2] < zn - 0.05 * K))
        O.seam(o, P[:, 2] - zn + 0.16 * K + 0.12 * np.abs(P[:, 0]), 0.0016 * K, 0.35, N[:, 1] > 0.2)
        for e, s in SIDES:                                        # pocket flaps
            a, b = s * P[:, 0] - 0.092 * K, P[:, 2] - (zh + 0.010 * K) - 0.16 * (s * P[:, 0] - 0.092 * K)
            q = np.maximum(np.abs(a) - 0.044 * K, np.abs(b) - 0.016 * K)
            O.seam(o, q, 0.0020 * K, 0.6, fr & (q < 0.004 * K))
    m = Mat(Y, 0.36, detail=det, grain=0.03, wash=1.2)
    t = long_coat(T, m, hem, grow=0.021, flare=0.060, disp=plus(O.trunkfolds(T, hem, 1.35), drape(0.0032 * K, 11, 3)), sdisp=lambda e: plus(elbowfolds(T.R, e, h=0.0060), drape(0.0022 * K, 18, 5)), sgrow=0.0185 * K)
    T.cuffs(t["ends"], m.but(detail=None, rgb=(0.93, 0.67, 0.06)), 0.030, shrink=-0.0015, plain=True)
    gz, dp = t["gz"], t["disp"]
    for z in np.linspace(zh - 0.07 * K, zn - 0.10 * K, 5):                # on the cloth as it lies, folds and all
        on = np.array([[0.0, T.front(z, gz(z)), z]], np.float32)
        button(T, 0.0, z, gz(z) + float(dp(on)[0]) + 0.0015 * K, r=0.0100, W=t["W"])
    # the collar: two wide wings that lie on the coat, open in a V at the front
    coat = geo.Field()
    coat.parts = list(F.parts)
    c0 = np.float32((0, 0.004 * K, zn + 0.012 * K))

    def wings(P):
        q = P - c0
        a = np.degrees(np.arctan2(np.abs(q[:, 0]), -q[:, 1]))          # 0 = in front, 180 = behind
        far = np.interp(a, [0, 22, 34, 60, 100, 140, 180], [0.142, 0.150, 0.146, 0.128, 0.120, 0.118, 0.122]).astype(np.float32) * K
        d = np.abs(coat.eval(P) - 0.0075 * K) - 0.0042 * K
        d = smax(d, np.linalg.norm(q, axis=1) - far, 0.004 * K)
        v = 0.006 * K + 0.36 * np.maximum(zn + 0.004 * K - P[:, 2], 0) - np.abs(P[:, 0])
        return smax(d, np.where(q[:, 1] < 0, v, -0.05).astype(np.float32), 0.004 * K)

    def hemline(P, N, o):
        q = P - c0
        a = np.degrees(np.arctan2(np.abs(q[:, 0]), -q[:, 1]))
        far = np.interp(a, [0, 22, 34, 60, 100, 140, 180], [0.142, 0.150, 0.146, 0.128, 0.120, 0.118, 0.122]) * K
        O.seam(o, np.linalg.norm(q, axis=1) - far + 0.0085 * K, 0.0013 * K, 0.35)
    F.add(wings, c0 - [0.17 * K, 0.17 * K, 0.16 * K], c0 + [0.17 * K, 0.17 * K, 0.06 * K], m.but(detail=hemline, rgb=(0.93, 0.67, 0.06)), tag="collar", bias=0.001)
    # a thick blue jumper underneath: its yoke and its rolled neck
    knit = Mat((0.11, 0.17, 0.32), 0.9, grain=0.08, bump=lambda P: 0.0007 * np.sin(np.arctan2(P[:, 0], P[:, 1]) * 60).astype(np.float32))
    F.add(lambda P: geo.capsule(P * np.float32((1, 1.05, 1)), (0, 0.016 * K, zn - 0.045 * K), (0, 0.010 * K, zn + 0.010 * K), 0.098 * K, 0.074 * K), (-0.12 * K, -0.11 * K, zn - 0.10 * K), (0.12 * K, 0.13 * K, zn + 0.09 * K), knit, tag="jumper")
    O.collar(T, knit, h=0.046, r=0.0475, lean=8, thick=0.0085)
    O.neckhole(T, 0.041)


def labcoat(T):
    """Professor Pluis: a white coat over a shirt with a purple tie."""
    K, F, zn, zh = T.k, T.F, T.zn, T.zh
    hem = zh - 0.22 * K
    zv = zn - 0.275 * K                                           # where the lapels meet
    gs = 0.0060 * K

    def vee(P, a=0.0):
        """Negative inside the opening at the front."""
        return (np.abs(P[:, 0]) - 0.40 * (P[:, 2] - zv) - 0.004 * K) * 0.93 + a

    def det(P, N, o):
        O.armseams(T, P, o, 0.28)
        fr = N[:, 1] < -0.1
        O.seam(o, P[:, 0] - 0.0105 * K, 0.0016 * K, 0.55, fr & (P[:, 2] < zv))
        O.seam(o, P[:, 2] - hem - 0.020 * K, 0.0011 * K, 0.22)
        O.seam(o, P[:, 0], 0.0013 * K, 0.35, (N[:, 1] > 0.2) & (P[:, 2] < zh + 0.12 * K))
        # a few colourful splashes of an experiment
        for x, z, r, c in ((-0.10, zh - 0.10 * K, 0.010, (.45, .75, .35)), (-0.078, zh - 0.135 * K, 0.006, (.45, .75, .35)), (0.085, zh + 0.145 * K, 0.0055, (.80, .45, .70))):
            d = np.hypot(P[:, 0] - x * K, P[:, 2] - z) - r * K * (1 + 0.25 * np.sin(5 * np.arctan2(P[:, 2] - z, P[:, 0] - x * K)))
            dab(o, np.arange(len(P)), c, region=None, k=0.55 * np.clip(0.5 - d / (0.0015 * K), 0, 1) * fr)
    m = Mat((0.90, 0.91, 0.92), 0.80, detail=det, grain=0.03, wash=1.1)
    t = long_coat(T, m, hem, grow=0.0185, flare=0.052, disp=plus(O.trunkfolds(T, hem, 1.1), drape(0.0026 * K, 12, 8)), sdisp=lambda e: plus(elbowfolds(T.R, e, h=0.0048), drape(0.0018 * K, 20, 5)), sgrow=0.0155 * K)
    T.cuffs(t["ends"], m.but(detail=None), 0.016, shrink=-0.0008, plain=True)
    w = 0.16 * K
    F.add(lambda P: smax(vee(P), P[:, 1] - 0.0, 0.004 * K), (-w, -0.26 * K, zv), (w, 0.0, zn + 0.06 * K), cut=True, tag="vee", k=0.003 * K)

    def shirt(P, N, o):
        line(o, ((P[:, 0] / (0.011 * K)) % 1.0 - 0.5) * 0.011 * K, 0.0010 * K, (0.36, 0.55, 0.80), region=None)
    sm_ = cotton((0.52, 0.72, 0.90), detail=shirt)
    F.add(lambda P: smax(smax(T.trunk(P, gs), P[:, 2] - zn + 0.004 * K, 0.01 * K), zv - 0.03 * K - P[:, 2], 0.004), (-0.2 * K, -0.2 * K, zv - 0.04 * K), (0.2 * K, 0.1, zn + 0.02), sm_, tag="shirt")
    P_ = (0.45, 0.17, 0.62)

    def tied(P, N, o):
        d = (P[:, 0] * 0.8 + P[:, 2]) / (0.030 * K) % 1.0
        line(o, (d - 0.5) * 0.030 * K, 0.0032 * K, (0.80, 0.62, 0.92), region=None)
    tie = Mat(P_, 0.55, detail=tied, grain=0.03)
    zs = np.linspace(zn - 0.030 * K, zv - 0.004 * K, 8)
    yf = lambda z: T.front(z, gs)  # noqa: E731
    F.ribbon([(0, yf(z) - 0.0060 * K, z) for z in zs], np.linspace(0.012, 0.028, 8) * K, 0.0050 * K, (0, -1.0, 0.1), tie, tag="tie")
    F.box((0, yf(zn - 0.016 * K) - 0.008 * K, zn - 0.013 * K), (0.0155 * K, 0.0085 * K, 0.0135 * K), 0.005 * K, tie, tag="knot")
    for q in (1, -1):
        # the points of the shirt's collar, then the lapels of the coat
        F.ribbon([(q * 0.052 * K, -0.026 * K, zn + 0.018 * K), (q * 0.032 * K, yf(zn - 0.004 * K) - 0.002 * K, zn + 0.004 * K), (q * 0.030 * K, yf(zn - 0.03 * K) - 0.0045 * K, zn - 0.026 * K)], [0.015 * K, 0.016 * K, 0.006 * K], 0.0032 * K,
                 (0, -1.0, 0.6), cotton((0.58, 0.77, 0.93)), tag="collar")
        gz = t["gz"]
        lp = [(q * 0.012 * K, zv - 0.006 * K, 0.006), (q * 0.052 * K, zv + 0.080 * K, 0.019), (q * 0.089 * K, zv + 0.165 * K, 0.027), (q * 0.104 * K, zv + 0.235 * K, 0.014)]
        F.ribbon([(x, T.front(z, gz(z)) + (0.10 * abs(x) / (0.1 * K)) ** 2 * K * 1.6 - 0.003 * K, z) for x, z, _ in lp], [w_ * K for *_, w_ in lp], 0.0045 * K, (q * 0.35, -1.0, 0.1), m.but(detail=None, rgb=(0.95, 0.96, 0.97)), tag="lapel")
    F.tube([(0.098 * K, -0.020 * K, zn - 0.010 * K), (0.084 * K, 0.052 * K, zn + 0.012 * K), (0, 0.088 * K, zn + 0.020 * K), (-0.084 * K, 0.052 * K, zn + 0.012 * K), (-0.098 * K, -0.020 * K, zn - 0.010 * K)], 0.0150 * K, m.but(detail=None, rgb=(0.95, 0.96, 0.97)), tag="collar")
    O.collar(T, cotton((0.58, 0.77, 0.93)), h=0.030, r=0.0465, lean=10, thick=0.0045)
    for z in (zv - 0.030 * K, zv - 0.110 * K, zv - 0.190 * K):
        button(T, -0.002, z, t["gz"](z) + 0.001 * K, r=0.0075, mat=Mat((0.30, 0.30, 0.34), 0.35), W=t["W"])
    for e, s in SIDES:                                            # patch pockets
        z = zh - 0.015 * K
        x = s * 0.098 * K
        y = T.front(z, t["gz"](z)) + 0.030 * K
        F.box((x, y, z), (0.044 * K, 0.0070 * K, 0.052 * K), 0.005 * K, m.but(detail=None, rgb=(0.92, 0.93, 0.94)), R=rz(s * 27) @ rx(-9), tag="pocket", k=0.002 * K, W=coat_weights(T.R, hem))
    # a chest pocket with pens
    z = zn - 0.150 * K
    c = np.array([0.094 * K, T.front(z, 0.0185 * K) + 0.0165 * K, z])
    F.box(c, (0.030 * K, 0.0045 * K, 0.032 * K), 0.003 * K, m.but(detail=None, rgb=(0.93, 0.94, 0.95)), R=rz(26), tag="pocket")
    for i, col in enumerate(((.85, .15, .15), (.12, .35, .75), (.15, .55, .25))):
        a = c + rz(26) @ np.array([(i - 1) * 0.013 * K, -0.0035 * K, 0.026 * K])
        F.cap(a, a + [0, 0, 0.018 * K], 0.0042 * K, mat=Mat(col, 0.35), tag="pen")
    O.neckhole(T, 0.040)


def tracksuit(T, main="A", second="B"):
    """Rikkie Raket: a shiny track suit with a lightning bolt."""
    K, J, F = T.k, T.J, T.F

    def det(P, N, o):
        for e, s in SIDES:
            d, out = O.legline(T, P, N, e)
            m = out & (P[:, 2] < T.zh + 0.01 * K)
            t, dy, o2, near = O.sleeve(T, P, N, e)
            for c in (-0.0085, 0.0085):
                line(o, np.where(m, d - c * K, 1), 0.0038 * K, (1, 1, 1), region=second)
                line(o, np.where(o2, dy - c * K, 1), 0.0038 * K, (1, 1, 1), region=second)
        # a coloured yoke, and the bolt: small in front, big on the back
        z = P[:, 2] - (T.zn - 0.085 * K) - 0.35 * np.abs(P[:, 0])
        yk = (np.abs(P[:, 0]) < 0.12 * K) & (P[:, 2] > T.zn - 0.14 * K)
        dab(o, yk, (1, 1, 1), region=second, k=np.clip(0.5 + z[yk] / 0.0009, 0, 1))
        O.sign(o, P, N, BOLT, 0.054 * K, T.zn - 0.118 * K, 0.030 * K, "front", (1.0, 0.82, 0.10), edge=(0.08, 0.12, 0.10), width=0.002)
        O.sign(o, P, N, BOLT, 0.0, T.zn - 0.165 * K, 0.076 * K, "back", (1.0, 0.82, 0.10), edge=(0.08, 0.12, 0.10), width=0.003)
        O.armseams(T, P, o, 0.2)
    m = O.nylon(main, detail=det, rough=0.42)
    T.legs(m, grow=0.0150 * K, grow_end=0.0165 * K, disp=lambda e: plus(kneefolds(T.R, e, h=0.0048), drape(0.0024 * K, 18, 2)), endz=J["ankle_l"][2] - 0.004 * K)
    hem = T.zh - 0.004 * K
    t = T.top(m, grow=0.0165 * K, hem=hem + 0.016 * K, disp=plus(O.trunkfolds(T, T.zh, 1.2), drape(0.0026 * K, 15, 9)), sdisp=lambda e: plus(elbowfolds(T.R, e, h=0.0048), drape(0.0018 * K, 22, 5)), blouse=0.009 * K, sgrow=0.0160 * K)
    rib = cotton(region=second, rgb=(0.95, 0.95, 0.95))
    T.band(hem, hem + 0.024 * K, rib, grow=0.0170 * K, rib=True, k=0.005 * K)
    T.cuffs(t["ends"], rib, 0.022)
    O.zipper(T, hem, T.zn - 0.004 * K, lambda z: 0.0200 * K + 0.006 * K * np.exp(-((z - hem - 0.05 * K) / (0.032 * K)) ** 2), tape=(0.95, 0.95, 0.95))
    O.collar(T, O.nylon(second, rgb=(0.97, 0.97, 0.97), rough=0.45), h=0.036, r=0.0545, lean=12, gap=0.008, thick=0.005)
    O.neckhole(T)


# ================================================================ heads
def beard(h, rig, f, length=0.055, side=True):
    """A full, combed beard with a moustache."""
    S, mz = h.S, f["mouth_z"]
    r = h.r

    def jawed(P):
        """Below the lips it goes with the jaw."""
        q = h.h(np.asarray(P, np.float32))
        w = ramp(mz + 0.006 - q[:, 2], 0.0, 0.022) * ramp(-q[:, 1], 0.030, 0.085)
        W = np.zeros((len(P), NB))
        W[:, BI["jaw"]], W[:, BI["head"]] = w, 1 - w
        return W
    # the felt underneath, up to the sideburns, free of the mouth

    def felt(P):
        a = np.abs(P[:, 0])
        up = np.interp(a, [0, 0.022, 0.040, 0.058, 0.080, 0.098], [mz - 0.016, mz - 0.013, mz + 0.004, mz + 0.016, mz + 0.034, mz + 0.085]).astype(np.float32)
        d = S.d(P) - 0.0085 * ramp(up - P[:, 2], -0.002, 0.016)
        d = smax(d, P[:, 2] - up, 0.006)
        d = smax(d, (P[:, 1] - 0.5 * (a - 0.085)) - 0.004, 0.008)                # not behind the ears
        return smax(d, 0.074 - P[:, 2], 0.006)

    def strands(P, N, o):
        a = np.degrees(np.arctan2(P[:, 0], -(P[:, 1] + 0.02)))
        l = 0.5 + 0.30 * np.sin(a * 1.9 + 6 * P[:, 2] * 8) + 0.25 * np.sin(a * 4.3 + 1.0)
        o["rgb"] *= (0.80 + 0.20 * np.clip(l, 0, 1))[:, None]
    h.add(felt, (-0.14, -0.20, 0.06), (0.14, 0.03, 0.26), h.mat.but(rgb=(0.86, 0.86, 0.86), detail=h.detail(strands)), W=jawed, tag="felt")
    rows = [(0.214, 62, 84), (0.199, 57, 84), (0.185, 51, 83), (0.171, 44, 81), (0.157, 35, 78), (0.144, 25, 73), (0.133, 23, 68), (0.1225, 9, 64), (0.114, 0, 54), (0.104, 0, 42)]
    for j, (z, a0, a1) in enumerate(rows):
        n = max(2, int((a1 - a0) / (7.5 if a0 > 40 else 8.5)) + 1)
        for s in (1, -1):
            for i in range(n):
                a = a0 + (a1 - a0) * i / max(n - 1, 1) + r.uniform(-2, 2)
                if a0 == 0 and i == 0 and s < 0:
                    continue
                t = math.radians(a) * s
                p = S.onto((0.115 * math.sin(t), -0.02 - 0.125 * math.cos(t), z + r.uniform(-0.003, 0.003) + (mz - 0.142)), 0.004)
                L = (length * (1.15 - 0.35 * a / 80) + r.uniform(-0.005, 0.008)) * (0.62 if j < 4 else 1.0)
                pts, nor = h.comb(p, lambda q, u, s=s, a=a: np.array([-q[0] * 4.0 * (a / 80) - q[0] * 2.5 * u, -0.30 + 0.25 * u, -1.0]), L, lambda u: 0.006 + 0.010 * math.sin(min(u * 1.3, 1) * math.pi * 0.7), n=7, follow=lambda u: 1 - 0.85 * u)
                h.lock(pts, nor, 0.0098 if j < 4 else 0.0120, 0.0056 if j < 4 else 0.0070, tip=0.10, tone=(0.70, 0.97), W=jawed, k=0.004, gr=0.14)
    moustache(h, f, 0.054, width=0.0150)


def moustache(h, f, length=0.046, curl=0.0, thick=0.0085, width=0.0115, tone=(0.74, 0.98)):
    """From under the nose to both sides, over the upper lip: one full brush on either side, combed outwards. curl: the points turn up."""
    S, z0 = h.S, f["mouth_z"] + 0.0155
    q = length / 0.046
    xs = np.array([-0.0030, 0.010, 0.020, 0.030, 0.0385, 0.0450, 0.0485]) * q
    zs = np.array([0.0005, 0.0015, -0.0010, -0.0060, -0.0105, -0.0120, -0.0110]) * q
    rs = np.array([0.90, 1.00, 1.00, 0.84, 0.58, 0.34, 0.14]) * width * 0.86
    if curl:
        zs = zs + curl * q * np.array([0, 0, 0, 0.0010, 0.0045, 0.0100, 0.0170])
    for s in (1, -1):
        pts = np.array([S.onto((s * x, -0.140, z0 + z), 0.0026 + 0.0016 * i / 6 + (0.0050 if i == 6 and curl else 0)) for i, (x, z) in enumerate(zip(xs, zs))])
        t = np.linspace(0, 1, 19)
        u = np.linspace(0, 1, 7)
        pts = np.stack([np.interp(t, u, pts[:, c]) for c in range(3)], 1)
        for _ in range(2):
            pts[1:-1] = 0.25 * pts[:-2] + 0.5 * pts[1:-1] + 0.25 * pts[2:]
        rad = np.interp(t, u, rs)

        def across(P, pts=pts, s=s):
            """-1 .. 1 over the height of the brush: the strands run along it."""
            ax = np.abs(P[:, 0])
            o = np.argsort(np.abs(pts[:, 0]))
            return (P[:, 2] - np.interp(ax, np.abs(pts[o, 0]), pts[o, 2])) / np.interp(ax, np.abs(pts[o, 0]), np.maximum(rad[o], 0.003))

        def fn(P, pts=pts, rad=rad, across=across):
            d = geo.tube(P, pts, rad)[0]
            a = across(P)
            return (d + 0.0011 * np.abs(np.sin(a * 4.2 + 0.6)) * (d < 0.01)).astype(np.float32)

        def det(P, N, o, across=across):
            a = across(P)
            l = 0.5 + 0.26 * np.sin(a * 13 + 0.7) + 0.20 * np.sin(a * 29 + 2.1) + 0.14 * np.sin(a * 53)
            o["rgb"] *= (tone[0] + (tone[1] - tone[0]) * np.clip(l, 0, 1))[:, None]
        r = width + 0.003
        h.add(fn, pts.min(0) - r, pts.max(0) + r, h.mat.but(detail=h.detail(det)), k=0.0012, tag="moustache", W="head", bump=lambda P, across=across: (0.00030 * np.sin(across(P) * 21)).astype(np.float32))


def wild(h, rig):
    """The professor: bare on top, at the sides and the back it stands out in all directions."""
    S, r = h.S, h.r
    line_ = lambda phi: np.interp(np.abs(phi), [0, 40, 60, 75, 95, 125, 180], [0.371, 0.366, 0.325, 0.236, 0.222, 0.180, 0.142]).astype(np.float32)  # noqa: E731
    h.cap(lambda P: 0.004 + 0.007 * ramp(P[:, 1], -0.06, 0.02), line=line_, tone=0.70, soft=0.012, flow=lambda P: 50 * np.arctan2(P[:, 0], P[:, 1] - 0.03))
    lim = lambda a: np.interp(abs(a), [0, 46, 62, 76, 95, 130, 180], [95, 72, 40, 6, -2, -18, -24])  # noqa: E731
    for a, e in scalp(h, 78, lim, 7):
        p = S.at(a, e, 0.003)
        n = S.n(p)
        w = np.array([r.uniform(-0.3, 0.3), 0.22 + r.uniform(-0.2, 0.2), 0.50 + r.uniform(-0.45, 0.35)])
        d0, d1 = unit(n * 0.95 + w * 0.6), unit(n * 0.75 + w + np.array([0, 0.1, -0.25]))
        d2 = unit(d1 + np.array([r.uniform(-0.8, 0.8), 0.2, r.uniform(-0.3, 0.6)]))
        L = (0.088 if e < 45 else 0.052) + r.uniform(-0.014, 0.016)
        q = np.array([p - d0 * 0.004, p + d0 * L * 0.36, p + d0 * L * 0.36 + d1 * L * 0.36, p + d0 * L * 0.36 + d1 * L * 0.36 + d2 * L * 0.32])
        pts = heads.bez(q, np.linspace(0, 1, 8))
        tn = np.gradient(pts, axis=0)
        sd = unit(np.cross(d0, unit(r.normal(size=3))))
        h.lock(pts, np.cross(sd, tn), 0.0165, 0.0095, tip=0.06, root=0.95, fat=0.2, tone=(0.62, 1.0), k=0.006, gr=0.18, cuts=2.0)
    return 5600


def scalp(h, n, el0, seed):
    return heads.scalp_points(h, n, el0, seed=seed)


def specs(H, f, r=0.0345, rim=Mat((0.16, 0.10, 0.07), 0.35), wide=1.02):
    """Big round glasses."""
    ey = f["eyes"][0]
    y = -0.1560
    R_ = {}
    for s in (1, -1):
        c = np.array([s * ey[0] * wide, y, ey[2] - 0.003])
        R0 = rz(s * 9) @ rx(-4)
        A_ = R0 @ geo.align((0, 0, 1), (0, -1.0, 0))
        R_[s] = (c, R0)
        H.add(lambda P, c=c, A_=A_: geo.torus(P, c, r, 0.0030, A_), c - 0.05, c + 0.05, rim, tag="rim")

        def lens(u, v, c=c, A_=A_):
            return c + A_ @ np.array([math.cos(u) * v, math.sin(u) * v, 0.0035 * (1 - (v / r) ** 2)])
        V, Q = hats.patch(lens, 21, 4, (0, 2 * math.pi), (0.0005, r - 0.001))
        H.glass(V, Q, c + [0, 0.05, 0])
        a = c + R0 @ np.array([s * r, 0, 0.004])
        H.F.parts and H.add(lambda P, a=a, s=s: geo.tube(P, np.float32([a, a + [s * 0.012, 0.020, 0.004], [s * 0.1215, -0.060, ey[2] + 0.008], [s * 0.1230, -0.004, ey[2] + 0.006], [s * 0.118, 0.016, ey[2] - 0.022]]), np.float32([0.0032, 0.0034, 0.0030, 0.0028, 0.0034]))[0],
                            np.minimum(a, [s * 0.13, 0.03, ey[2] - 0.03]) - 0.01, np.maximum(a, [s * 0.13, 0.03, ey[2] + 0.02]) + 0.01, rim, tag="temple")
    a, b = (R_[s][0] + R_[s][1] @ np.array([-s * r, 0, 0.004]) for s in (1, -1))
    H.add(lambda P: geo.tube(P, np.float32([a, (a + b) / 2 + [0, -0.004, 0.005], b]), np.float32([0.0030] * 3))[0], np.minimum(a, b) - 0.012, np.maximum(a, b) + 0.012, rim, tag="bridge")


def shades(H, c=(0, -0.1560, 0.3330), tilt=-26, w=0.0400):
    """Cool sunglasses, pushed up."""
    R0 = rx(tilt)
    c = np.asarray(c, float)
    fr = Mat((0.95, 0.30, 0.10), 0.25, grain=0.0)

    def lensd(P, N, o):
        q = (P - np.float32(c)) @ np.float32(R0)
        o["rgb"] *= (0.5 + 1.6 * ramp(q[:, 2], -0.02, 0.02))[:, None]
    gl = Mat((0.10, 0.13, 0.22), 0.05, 0.25, detail=H.det(lensd), grain=0.0, wash=0.0)
    for s in (1, -1):
        e = c + R0 @ np.array([s * w, 0.0, 0])
        Re = R0 @ rz(s * 14)
        shape = lambda P, e=e, Re=Re, s=s: (P - np.float32(e)) @ np.float32(Re)  # noqa: E731

        def out(q, g):
            x, z = q[:, 0] * s, q[:, 2]
            return np.maximum(np.hypot(np.maximum(np.abs(x) - 0.0165, 0), np.maximum(np.abs(z - 0.12 * x) - 0.0065, 0)) - 0.0145 - g, -1)
        H.add(lambda P, shape=shape, out=out: smax(np.abs(out(shape(P), 0.0015)) - 0.0026, np.abs(shape(P)[:, 1] + 2.0 * shape(P)[:, 0] ** 2) - 0.0032, 0.0015), e - 0.045, e + 0.045, fr, tag="frame")
        H.add(lambda P, shape=shape, out=out: smax(out(shape(P), 0.0), np.abs(shape(P)[:, 1] + 0.0005) - 0.0013, 0.0008), e - 0.045, e + 0.045, gl, tag="lens")
        a = e + Re @ np.array([s * 0.0320, 0, 0.004])
        b = np.array([s * 0.126, -0.030, 0.285])
        H.add(lambda P, a=a, b=b: geo.tube(P, np.float32([a, a + (b - a) * 0.15 + [s * 0.006, 0, 0.002], b]), np.float32([0.0034, 0.0036, 0.0034]))[0], np.minimum(a, b) - 0.012, np.maximum(a, b) + 0.012, fr, tag="temple")
    m = c + R0 @ np.array([0, -0.001, 0.006])
    H.add(lambda P: geo.capsule(P, m - [0.010, 0, 0], m + [0.010, 0, 0], 0.0030), m - 0.02, m + 0.02, fr, tag="bridge")


def captain(H):
    """A captain's cap: a navy crown with a gold badge and cord, a shiny black peak."""
    rimz = hats.rimz
    navy = Mat((0.065, 0.085, 0.19), 0.85, grain=0.05, wash=1.1)
    R0 = rx(-11)
    c = np.array([0, -0.022, 0.352])

    def crown(P):
        q = (P - np.float32(c)) @ np.float32(R0)
        d = geo.ellipsoid(q, (0, 0, 0), (0.158, 0.172, 0.046))
        d = smin(d, smax(geo.ellipsoid(P, np.float32((0, -0.020, 0.262)), (0.1275, 0.1550, 0.150)), np.maximum(-rimz(P), P[:, 2] - 0.36), 0.004), 0.030)
        return d - 0.0012 * np.cos(np.arctan2(q[:, 0], q[:, 1]) * 9) * ramp(np.hypot(q[:, 0], q[:, 1]), 0.10, 0.15)

    def cd(P, N, o):
        q = (P - np.float32(c)) @ np.float32(R0)
        e = np.abs(q[:, 2] - 0.004)
        o["rgb"] *= (1 - 0.35 * np.exp(-(e / 0.0015) ** 2) * (np.hypot(q[:, 0], q[:, 1]) > 0.13))[:, None]
    H.add(lambda P: smax(crown(P), -rimz(P) + 0.004, 0.005), (-0.17, -0.21, 0.20), (0.17, 0.17, 0.42), navy.but(detail=H.det(cd)), tag="crown")
    band = Mat((0.045, 0.055, 0.12), 0.75, grain=0.04, bump=lambda P: 0.0005 * np.sin(P[:, 2] * 1500).astype(np.float32))
    H.add(lambda P: smax(geo.ellipsoid(P, np.float32((0, -0.020, 0.262)), (0.1300, 0.1575, 0.160)), np.abs(rimz(P) - 0.015) - 0.015, 0.003), (-0.14, -0.19, 0.20), (0.14, 0.15, 0.34), band, tag="band", bias=0.0005)

    def peak(P):
        z = 0.2955 - 2.0 * P[:, 0] ** 2 + 0.34 * (P[:, 1] + 0.150) - 1.4 * np.minimum(P[:, 1] + 0.150, 0) ** 2
        d = np.abs(P[:, 2] - z) * 0.88 - 0.0028
        e = np.hypot(P[:, 0], np.minimum(P[:, 1] + 0.128, 0) / 0.86)
        return smax(smax(d, e - 0.1060, 0.003), P[:, 1] + 0.095, 0.004)
    H.add(peak, (-0.115, -0.235, 0.20), (0.115, -0.085, 0.31), Mat((0.035, 0.035, 0.045), 0.12, grain=0.0), tag="peak", k=0.002)
    gold = Mat((0.90, 0.68, 0.24), 0.30, 1.0, grain=0.03)
    S = lambda a, z: np.array([0.1325 * math.sin(a), -0.020 - 0.1605 * math.cos(a), z])  # noqa: E731
    for q in (0.0022, -0.0022):                                   # the cord over the peak, two strands twisted
        pts = [S(a, 0.262 - 0.22 * (-0.020 - 0.1605 * math.cos(a)) + 0.0085) + [0, 0, q * math.cos(a * 34)] - np.array([math.sin(a), -math.cos(a), 0]) * -q * math.sin(a * 34) for a in np.linspace(-1.25, 1.25, 60)]
        H.add(lambda P, pts=np.float32(pts): geo.tube(P, pts, np.full(60, 0.0027, np.float32))[0], np.min(pts, 0) - 0.004, np.max(pts, 0) + 0.004, gold, tag="cord")
    for s in (1, -1):
        p = S(s * 1.25, 0.262 - 0.22 * (-0.020 - 0.1605 * math.cos(1.25)) + 0.0085)
        H.add(lambda P, p=p: geo.ellipsoid(P, p, (0.0065, 0.0065, 0.0065)), p - 0.008, p + 0.008, gold, tag="knob")
    # the anchor in its wreath
    b = np.array([0, -0.1905, 0.3400])
    Rb = rx(-14)

    def badge(P):
        q = (P - np.float32(b)) @ np.float32(Rb)
        x, z = q[:, 0], q[:, 2]
        sh = np.maximum(np.abs(x) - 0.0020, np.abs(z - 0.001) - 0.0135)
        ring_ = np.abs(np.hypot(x, z - 0.0165) - 0.0036) - 0.0014
        bar = np.maximum(np.abs(z - 0.0095) - 0.0015, np.abs(x) - 0.0065)
        arm = np.maximum(np.abs(np.hypot(x, z + 0.001) - 0.0118) - 0.0020, z + 0.004)
        d2 = np.minimum(np.minimum(sh, ring_), np.minimum(bar, arm))
        a = np.arctan2(x, -z)
        wr = np.maximum(np.abs(np.hypot(x, z) - 0.0225) - 0.0030 - 0.0012 * np.sin(a * 16), np.abs(a) - 2.4)
        return smax(np.minimum(d2, wr), np.abs(q[:, 1]) - 0.0030, 0.0012)
    H.add(badge, b - [0.03, 0.012, 0.03], b + [0.03, 0.012, 0.03], gold, tag="badge", bias=0.001)


# ================================================================ the seven
class Held:
    """Head space somewhere else: a helmet in the hand. Rather like a Rig for the Hatter."""

    def __init__(self, rig, H0, k, R_, bone):
        self.H0, self.head_k, self.head_R, self.bone, self.rig = np.asarray(H0, float), k, R_, bone, rig
        self.kind, self.k = rig.kind, rig.k

    def one(self, P, bone):
        return self.rig.one(P, self.bone)


SKIN, WARM, TAN = (.91, .70, .57), (.93, .72, .60), (.78, .54, .39)


def headed(A, rig, p):
    """Face, hair and hat of one of them."""
    sh, look, t = p["shape"], p["look"], p["tints"]
    A.dye = dict(skin=0, tints=t)
    f, sk = heads.put_face(A, rig, sh, look)
    bare = Skull(F_.face(**dict(sh, ear=0.25)))
    if p.get("hair"):
        Fd = geo.Field()
        Fd.W = "head"
        h = Hair(Fd, rig, sk, seed=11)
        h.bare = h.S = bare
        tris = p["hair"](h, rig)
        for q in Fd.parts:
            if q["mat"] is not None and q["mat"].region == "B":
                q["mat"] = q["mat"].but(rough=0.72)
        A.sculpt(Fd, p.get("hairvox", 0.0024) * rig.head_k, tris, flag=1.0, keep=0.02)
        if p.get("strands", True):
            import strands
            A.strands = strands.dress(h, rig, "x", **dict(dict(per=3, longer=(0.0, 0.12)), **(p.get("strands") or {}))).done()
    if p.get("beard"):
        Fd = geo.Field()
        Fd.W = "head"
        h = Hair(Fd, rig, bare, seed=7)
        tris = p["beard"](h, rig, f)
        A.sculpt(Fd, 0.0024 * rig.head_k, tris or 4200, keep=0.01)
    if p.get("hat"):
        A.dye = [*p.get("hatdye", t[:2]), (.5, .5, .5), (.5, .5, .5)]
        H = hats.Hatter(A, rig, sk)
        H.bare = bare
        n = p["hat"](H, f) if p.get("hatface") else p["hat"](H)
        if not p.get("hatdone"):
            H.done(0.0024, n or 4200, density=0.9)
    return f


def kees(A, rig, B, p):
    headed(A, rig, p)
    A.dye = [(.5,) * 3, (.12, .15, .24), (.95, .72, .10), p["tints"][0]]
    T = Tailor(rig, belly=0.026)
    K = T.k
    T.legs(cotton(region="B", rough=0.85), grow=0.0095 * K, grow_end=0.002 * K, seat=0.002 * K, disp=lambda e: plus(kneefolds(rig, e, h=0.0046), drape(0.0020 * K, 18, 2)), endz=rig.J["ankle_l"][2] + 0.175 * K)
    A.sculpt(T.field(), 0.0040 * K, 2600, density=0.7, weights=under_coat(rig, T.zh - 0.20 * K))
    raincoat(T)
    A.sculpt(T.field(), 0.0036 * K, 9800)

    def rim(P, N, o):
        dab(o, P[:, 2] > rig.J["ankle_l"][2] + 0.178 * K, (0.95, 0.95, 0.92), region=None)
    O.boots(T, "C", shaft=0.190, strap=False, detail=rim, grow=0.006, rough=0.30, sole=Mat((0.90, 0.88, 0.80), 0.6))
    A.sculpt(T.field(), 0.0030 * K, 2600)
    O.hands(A, B, rig, O.skin_mat())


def noor(A, rig, B, p):
    headed(A, rig, p)
    A.dye = [(.84, .08, .08), (.95, .95, .93), (.10, .10, .12), p["tints"][0]]
    T = Tailor(rig)
    O.racesuit(T, "1", "NOOR", stars=False)
    O.gloves(A, B, rig, "B", F=T.F)
    A.sculpt(T.field(), 0.0036 * T.k, 9600)
    O.boots(T, "C", shaft=0.022, sole=RUBBER, sole_h=0.016, grow=0.002, wide=-0.009)
    A.sculpt(T.field(), 0.0029 * T.k, 2400)
    # the helmet hangs from her left hand, held by the edge of its visor
    hk = rig.head_k * 0.98
    F = rig.F["hand_l"]
    wr = rig.J["wrist_l"]
    # in the frame of the hanging hand: down = along the fingers, -y to the front, +x away from the body. The chin bar lies in the fist,
    # across the palm; the rest hangs below it, a little outwards, the visor up and out.
    d, g = np.array([0, 0.793, 0.608]), np.array([0, -0.608, 0.793])
    R_ = F @ ry(-22) @ (np.outer((0, -1.0, 0), (1.0, 0, 0)) + np.outer((0, 0, -1.0), d) + np.outer((1.0, 0, 0), g))
    grip = wr + F @ np.array([-0.026, 0.0, -0.080]) * rig.k
    q = np.array([0.0, -0.170, 0.150])
    held = Held(rig, grip - R_ @ q * hk, hk, R_, "hand_l")
    A.dye = [(.84, .08, .08), (.95, .95, .93), (.5,) * 3, (.5,) * 3]
    H = hats.Hatter(A, held, Skull(F_.face()))
    H.bare = H.S
    H.F.W = "hand_l"                                             # it goes with the hand, not with the head
    hats.racing(H)


def pim(A, rig, B, p):
    headed(A, rig, p)
    A.dye = [(.40, .23, .12), (.55, .47, .32), (.26, .15, .08), p["tints"][0]]
    T = Tailor(rig, belly=0.006)
    K, J = T.k, T.J
    T.legs(cotton(region="B", rough=0.85), grow=0.0135 * K, grow_end=0.0025 * K, disp=lambda e: plus(kneefolds(rig, e, h=0.0052), drape(0.0022 * K, 18, 2)), endz=J["ankle_l"][2] + 0.078 * K)
    for e, s in SIDES:
        h, kn = J["hip_" + e], J["knee_" + e]
        c = h + (kn - h) * 0.55 + np.array([s * (rig.r["thigh"] * 0.94 + 0.0042 * K), -0.004 * K, 0])
        T.F.box(c, (0.0060 * K, 0.036 * K, 0.044 * K), 0.005 * K, cotton(region="B", rgb=(0.96, 0.96, 0.96)), R=ry(s * 4), tag="pocket", k=0.004 * K)
        T.F.box(c + [s * 0.004 * K, 0, 0.040 * K], (0.0058 * K, 0.038 * K, 0.013 * K), 0.005 * K, cotton(region="B", rgb=(0.90, 0.90, 0.90)), R=ry(s * 4), tag="pocket")
    O.bomber(T)
    # a white silk scarf
    silk = Mat((0.93, 0.92, 0.88), 0.45, grain=0.02, wash=1.1)
    n = T.zn
    T.F.ring((0, -0.004 * K, n - 0.004 * K), 0.066 * K, 0.0165 * K, silk, R=rx(16), sy=1.05, tag="scarf")
    A.sculpt(T.field(), 0.0036 * K, 10500)
    O.boots(T, "C", shaft=0.080, sole=Mat((0.30, 0.20, 0.12), 0.7), rough=0.36, grow=0.004)
    A.sculpt(T.field(), 0.0030 * K, 2500)
    O.hands(A, B, rig, O.skin_mat())


def fenna(A, rig, B, p):
    headed(A, rig, p)
    A.dye = [(.085, .115, .24), (.96, .88, .14), (.09, .09, .10), p["tints"][0]]
    O.firefighter(rig, B, A)


def pluis(A, rig, B, p):
    headed(A, rig, p)
    A.dye = None
    T = Tailor(rig)
    K = T.k
    T.legs(cotton((0.36, 0.30, 0.27), detail=lambda P, N, o: line(o, ((P[:, 0] / (0.020 * K)) % 1.0 - 0.5) * 0.020 * K, 0.0012 * K, (0.50, 0.43, 0.38), region=None, k=0.6)), grow=0.0100 * K, grow_end=0.020 * K, seat=0.002 * K,
           disp=lambda e: plus(kneefolds(rig, e, h=0.0048), drape(0.0020 * K, 18, 2)), endz=rig.J["ankle_l"][2] - 0.022 * K)
    A.sculpt(T.field(), 0.0038 * K, 3600, density=0.8, weights=under_coat(rig, T.zh - 0.22 * K))
    labcoat(T)
    A.sculpt(T.field(), 0.0034 * K, 10500)
    lea = Mat((0.22, 0.11, 0.07), 0.28, grain=0.04)
    T.shoes(lea, Mat((0.10, 0.07, 0.06), 0.6), kind="sneaker", cap=lea.but(rgb=(0.19, 0.09, 0.06)), lace=Mat((0.10, 0.06, 0.05), 0.8), trim=lea.but(rgb=(0.17, 0.08, 0.05)))
    A.sculpt(T.field(), 0.0028 * K, 2400)
    A.dye = [(.5,) * 3] * 3 + [p["tints"][0]]
    O.hands(A, B, rig, O.skin_mat())


def rikkie(A, rig, B, p):
    headed(A, rig, p)
    A.dye = [(.07, .50, .22), (.97, .97, .94), (.95, .45, .08), p["tints"][0]]
    T = Tailor(rig)
    tracksuit(T)
    A.sculpt(T.field(), 0.0028 * T.k, 8600)
    O.sneakers(T)
    A.sculpt(T.field(), 0.0022 * T.k, 2600)
    O.hands(A, B, rig, O.skin_mat())


def sanne(A, rig, B, p):
    headed(A, rig, p)
    A.dye = [(.07, .22, .50), (.10, .60, .82), (.98, .62, .12), p["tints"][0]]
    T = Tailor(rig)
    O.wetsuit(T, long_=True)
    O.belt(T, T.zh + 0.075 * T.k, 0.0090 * T.k, h=0.016, mat=Mat((0.05, 0.05, 0.06), 0.6), size=0.020)
    for s, y in ((1, 0.0), (-1, 0.0)):                           # leads on the belt
        z = T.zh + 0.075 * T.k
        x = T.at(z)[0] + 0.010 * T.k
        T.F.box((s * x, y, z), (0.013 * T.k, 0.030 * T.k, 0.022 * T.k), 0.006 * T.k, Mat((0.95, 0.55, 0.10), 0.5), tag="lead")
    A.sculpt(T.field(), 0.0035 * T.k, 9000)
    O.boots(T, "A", shaft=0.070, strap=False, sole=Mat((0.08, 0.08, 0.09), 0.7), grow=0.0035, rough=0.55, rgb=(0.55, 0.55, 0.55), sole_h=0.012)
    A.sculpt(T.field(), 0.0030 * T.k, 2300)
    O.hands(A, B, rig, O.skin_mat())


def pimhat(H):
    hats.pilotcap(H)


def rings(H):
    """Her diving goggles, pushed up on the forehead."""
    hats.goggles(H, (0, -0.1405, 0.3290), -33, lift=0.019, rim=Mat((0.98, 0.62, 0.10), 0.35, grain=0.0), w=0.0455, r=0.0370)
    return 3000


GLASSES = Mat((0.20, 0.10, 0.06), 0.30, grain=0.02)
PEOPLE = {
    "kees": dict(make=kees, kind="man", height=1.74, head=1.17, name="Opa Kees",
                 shape=dict(F_.MAN, age=1.0, cheek=0.9, nose=1.10, nose_w=1.15, eye=1.0, smile=1.15), look=dict(lash=0.12, lips=0.35, brow_w=0.0078, brow_z=0.2700, seed=21, blush=1.0, freckles=0),
                 tints=((.87, .62, .50), (.93, .93, .91), (.22, .42, .62), (.5, .5, .5)), hair=heads.short, beard=lambda h, rig, f: beard(h, rig, f), hat=captain, hide=1),
    "noor": dict(make=noor, kind="woman", height=1.67, head=1.15, name="Snelle Noor",
                 shape=dict(F_.WOMAN), look=dict(heads.GIRL, seed=22, lips=0.9), tints=(TAN, (.085, .055, .045), (.32, .18, .09), (.84, .08, .08)), hair=heads.ponytail, hide=0, tail=True),
    "pim": dict(make=pim, kind="man", height=1.78, head=1.15, name="Piloot Pim",
                shape=dict(F_.MAN, chin=1.35, nose=1.05, smile=1.2), look=dict(lash=0.2, lips=0.4, brow_w=0.0062, seed=23), tints=((.90, .67, .53), (.22, .12, .065), (.18, .36, .24), (.5, .5, .5)),
                beard=lambda h, rig, f: moustache(h, f, 0.058, curl=1.0, thick=0.0095, width=0.0125, tone=(0.78, 1.05)) or 900, hat=pimhat, hatdye=((.33, .19, .10), (.12, .09, .08)), hide=2, hatdone=True),
    "fenna": dict(make=fenna, kind="woman", height=1.70, head=1.15, name="Brandweervrouw Fenna",
                  shape=dict(F_.WOMAN, jaw=0.97, cheek=0.7), look=dict(heads.GIRL, seed=24, freckles=1), tints=(WARM, (.46, .20, .08), (.22, .44, .30), (.5, .5, .5)), hair=heads.wavy, hat=hats.firehat, hatdye=((.84, .07, .06), (.95, .85, .15)), hide=1, hatdone=True, back=True),
    "pluis": dict(make=pluis, kind="man", height=1.72, head=1.18, name="Professor Pluis",
                  shape=dict(F_.MAN, age=0.7, chin=1.0, jaw=0.97, nose=1.15, eye=1.08, neck=0.95, smile=1.2), look=dict(lash=0.15, lips=0.4, brow_w=0.0070, brow_z=0.2790, brow_tilt=0.10, seed=25), tints=((.93, .74, .63), (.93, .93, .94), (.36, .50, .58), (.5, .5, .5)),
                  hair=wild, beard=lambda h, rig, f: moustache(h, f, 0.054, width=0.0185) or 900, hat=lambda H, f: specs(H, f, rim=GLASSES) or 1500, hatface=True, hide=0),
    "rikkie": dict(make=rikkie, kind="child", height=1.36, head=1.04, name="Rikkie Raket",
                   shape=dict(smile=1.25, chin=0.9, jaw=0.97, nose=0.80), look=dict(heads.BOY, freckles=1, seed=26, brow_tilt=0.14, brow_w=0.0054), tints=((.94, .74, .61), (.92, .36, .05), (.24, .50, .22), (.5, .5, .5)), hair=heads.spiky,
                   hat=lambda H, f: shades(H) or 1600, hatface=True, hide=0),
    "sanne": dict(make=sanne, kind="woman", height=1.68, head=1.15, name="Duikster Sanne",
                  shape=dict(F_.WOMAN, cheek=0.6), look=dict(heads.GIRL, seed=27, freckles=1, lash=0.8), tints=((.89, .66, .51), (.94, .76, .42), (.16, .42, .62), (.5, .5, .5)), hair=heads.short, hat=rings, hatdye=((.98, .62, .10), (.06, .07, .09)), hide=0),
}
_rigs = {}


def rig(n):
    """The skeleton of one of them, with its skin."""
    if n not in _rigs:
        p = PEOPLE[n]
        k = p["height"] / (1.30 if p["kind"] == "child" else 1.72)
        r = R.Rig(p["kind"], p["height"], p["head"] * k)
        B = body.body(r)
        heads.seat(r, p["shape"])
        r.chains = {}
        if p.get("tail") or p.get("back"):
            heads.chains(r)
            r.chains = {a: r.chains[a] for a in (["tail"] if p.get("tail") else []) + (["back"] if p.get("back") else [])}
        _rigs[n] = (r, B)
    return _rigs[n]


# ================================================================ how they move
def clips_of(n):
    import clips as C

    def holding(make):
        """Noor: the left arm keeps hold of the helmet."""
        def f(r):
            c = make(r)
            fn = c["fn"]

            def g(t):
                P = fn(t)
                a = P["arm_l"]
                P["ik_l"] = np.array(0.0)
                P["arm_l"] = np.array([a[0] * 0.35, 25.0, 4.0, 10.0])
                P["hand_l"], P["fist_l"], P["thumb_l"], P["index_l"] = np.array([0, 0, 4.0]), np.array(0.86), np.array(0.55), np.array(0.0)
                return P
            return dict(c, fn=g)
        return f

    def lifted(make):
        """She cheers with the helmet in the air."""
        def f(r):
            c = make(r)
            fn = c["fn"]

            def g(t):
                P = fn(t)
                P["hand_l"], P["fist_l"], P["thumb_l"] = np.array([0, 0, 30.0]), np.array(0.86), np.array(0.55)
                P["arm_l"] = P["arm_l"] + np.array([0, 10.0, 0, 0])
                return P
            return dict(c, fn=g)
        return f

    def hips(make, both=True, chin=-3):
        """Standing with the hands on the hips."""
        def f(r):
            c = make(r)
            fn = c["fn"]

            def g(t):
                P = fn(t)
                q = P["pos"]
                for e, s in SIDES:
                    if not both and s > 0:
                        continue
                    P["ik_" + e], P["in_" + e] = np.array(1.0), np.array(1.0)
                    P["to_" + e] = np.array([s * (0.148 if r.kind == "child" else 0.118), -0.020, 0.640 if r.kind == "child" else 0.662]) + q
                    P["pole_" + e] = np.array([s * 1.0, 0.35, -0.1])
                    P["hand_" + e] = np.array([34, 0, 62.0])
                    P["fist_" + e], P["thumb_" + e] = np.array(0.50), np.array(0.0)
                P["head"] = P["head"] + [chin, 0, 0]
                return P
            return dict(c, fn=g)
        return f
    idle, talk, wave, cheer, walk, point = C.idle, C.talk, C.wave, C.cheer, C.walk, C.point
    adult = lambda n_=31, v=1.18, **kw: (lambda r: C.walk(r, n=n_, speed=v, **kw))  # noqa: E731
    T = {
        "kees": [("idle", lambda r: idle(r, n=200, turn=0.8)), ("talk", lambda r: talk(r, n=168, big=0.95)), ("wave", wave), ("cheer", cheer), ("walk", adult(34, 0.95, sway=1.5, armswing=22, lean=5, bounce=0.016)), ("point", point)],
        "noor": [("idle", holding(idle)), ("talk", holding(talk)), ("wave", holding(wave)), ("cheer", lifted(cheer)), ("walk", holding(adult(29, 1.30, armswing=30, sway=1.2))), ("point", holding(point))],
        "pim": [("idle", hips(lambda r: idle(r, n=190), both=False)), ("talk", lambda r: talk(r, big=1.08)), ("wave", wave), ("cheer", cheer), ("walk", adult(31, 1.20, sway=1.2)), ("point", point)],
        "fenna": [("idle", lambda r: idle(r, n=180)), ("talk", talk), ("wave", wave), ("cheer", cheer), ("walk", adult(30, 1.22)), ("point", point)],
        "pluis": [("idle", lambda r: idle(r, n=160, turn=1.15, lively=1.6)), ("talk", lambda r: talk(r, n=126, big=1.18)), ("wave", lambda r: wave(r, n=50)), ("cheer", cheer), ("walk", adult(27, 1.15, armswing=26, lean=7, bounce=0.026)), ("point", point)],
        "rikkie": [("idle", hips(lambda r: idle(r, n=170), chin=-5)), ("talk", lambda r: talk(r, n=138, big=1.1)), ("wave", wave), ("cheer", cheer), ("walk", lambda r: walk(r, n=25, speed=1.05, sway=1.4, armswing=32, bounce=0.022, happy=0.8, ahead=0.44, low=0.036)), ("point", point)],
        "sanne": [("idle", lambda r: idle(r, n=180)), ("talk", talk), ("wave", wave), ("cheer", cheer), ("walk", adult(30, 1.20, sway=1.2)), ("point", point)],
    }
    return T[n]


def tuckstrands(A, rig, mode):
    """The loose hairs that would come through the hat: gone."""
    k = A.strands
    if k is None:
        return
    q = (k["V"] - rig.H0) / rig.head_k
    w = hats.tucked(q, mode)
    top = np.zeros(int(k["card"].max()) + 1)
    np.maximum.at(top, k["card"], w[k["tri"]].max(1))
    keep = top[k["card"]] < 0.35
    if keep.sum() < 8:
        A.strands = None
        return
    tri = k["tri"][keep]
    used = np.unique(tri)
    back = np.full(len(k["V"]), -1)
    back[used] = np.arange(len(used))
    A.strands = dict({a: k[a][used] for a in ("V", "N", "T", "UV", "W", "rnd", "flag")}, tri=back[tri], card=k["card"][keep])


def make(n, out, size, lods):
    import asset
    import clips as C
    import paint
    p = PEOPLE[n]
    r, B = rig(n)
    A = asset.Asset("char_" + n, r, size(2048))
    p["make"](A, r, B, p)
    A.shade = paint.Shade([q["field"] for q in A.pieces if q["field"]], voxel=0.009)
    A.build()
    if p["hide"]:                                                 # the hair under the hat, for good
        m = A.mesh
        V, w = hats.tuck(m["V"], m["flag"], r, p["hide"])
        m["V"] = V
        m["W"] = m["W"] * (1 - w[:, None])
        m["W"][:, BI["head"]] += w
        m["flag"] = np.zeros_like(m["flag"])
        tuckstrands(A, r, p["hide"])
    M, info = C.bake(r, clips_of(n))
    M = C.tuck(M, r)
    e = C.write_exr(os.path.join(out, f"char_{n}_bones.exr"), C.to_unreal(M))
    np.save(os.path.join(asset.work(out), f"char_{n}_bones.npy"), M.astype(np.float32))
    for c in info:
        c.pop("marks", None)
    with open(os.path.join(out, f"char_{n}_clips.json"), "w") as f:
        json.dump(dict(bones=R.BONES, rows=len(M), fps=C.FPS, clips=info, height=p["height"]), f, indent=1)
    for c in info:
        if c["over"] > 0.02:
            print(f"HERO   {n} {c['name']}: a hand or foot falls {c['over'] * 100:.1f} cm short", flush=True)
    A.write(out, lods, dict(full=p["name"], hide=0, tints=[(.5, .5, .5)] * 3 + [p["tints"][0]]))
    print(f"HERO {n}: {A.tris()} triangles, {len(M)} rows, texture off by {e:.2g}", flush=True)
