"""The people of the town: thirty of them, in the style of the hero and his friends, on three shared skeletons (a man, a woman, a child), so one
texture of movements serves them all. The main and the second colour of their clothes are left open: the material gives everybody his own.
What they hold (a telephone, an ice cream, a cup, a camera) is a small mesh of its own on the same bones."""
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
import people as Pe
import rig as R
from geo import NOISE, capsule, ramp, rx, ry, rz, smax, smin, unit
from hair import Hair, Skull
from paint import Mat, dab
from rig import BI, NB, SIDES
from wear import BOLT, BRASS, DARK, RUBBER, STAR5, STEEL, THREAD, WHITE, Tailor, cotton, denim, drape, elbowfolds, kneefolds, line, plus, poly, stitch, weave

HEIGHT = dict(man=1.76, woman=1.68, child=1.30)
_r = {}


def rig(kind):
    if kind not in _r:
        k = HEIGHT[kind] / (1.30 if kind == "child" else 1.72)
        r = R.Rig(kind, HEIGHT[kind], (1.0 if kind == "child" else 1.16) * k)
        B = body.body(r)
        heads.seat(r, dict(child={}, man=F_.MAN, woman=F_.WOMAN)[kind])
        heads.chains(r)
        _r[kind] = (r, B)
    return _r[kind]


# ================================================================ clothes, for every size
def adult(T):
    return T.R.kind != "child"


def trousers(T, kind="jeans", **kw):
    K, e_ = T.k, T.J["ankle_l"][2]
    if kind == "jeans":
        fade, seam = O.pants_detail(T)
        T.legs(denim("B", fade=fade, seam=seam), grow=0.0130 * K, grow_end=0.0200 * K, disp=lambda e: plus(kneefolds(T.R, e, h=0.0046), drape(0.0018 * K, 16, 2)), endz=e_ - 0.012 * K, seat=0.004 * K)
    elif kind == "slim":
        T.legs(O.nylon("B", rough=0.62), grow=0.0045 * K, grow_end=0.0040 * K, disp=lambda e: kneefolds(T.R, e, h=0.0016), endz=e_ + 0.020 * K, seat=0.001 * K)
    elif kind == "work":
        def bands(P, N, o):
            for z in (T.J["knee_l"][2] - 0.075 * K, T.J["knee_l"][2] - 0.115 * K):
                line(o, P[:, 2] - z, 0.0110 * K, (0.86, 0.88, 0.86), region=None, rough=0.25)
        T.legs(cotton(region="B", rough=0.85, detail=bands), grow=0.0150 * K, grow_end=0.0230 * K, disp=lambda e: plus(kneefolds(T.R, e, h=0.0050), drape(0.0022 * K, 15, 2)), endz=e_ - 0.010 * K, seat=0.004 * K)
    else:
        def crease(P, N, o):
            for e, s in SIDES:
                d, out = O.legline(T, P, N, e)
                O.seam(o, d, 0.0014 * K, 0.35, out)
        T.legs(cotton(region="B", rough=0.85, detail=crease), grow=0.0115 * K, grow_end=0.0190 * K, disp=lambda e: plus(kneefolds(T.R, e, h=0.0040), drape(0.0016 * K, 16, 2)), endz=e_ - 0.010 * K, seat=0.003 * K)
    return False


def shorts(T, **kw):
    K = T.k

    def sd(P, N, o):
        for e, s in SIDES:
            d, out = O.legline(T, P, N, e)
            O.seam(o, d, 0.0013 * K, 0.35, out)
            stitch(o, np.where(P[:, 0] * s > 0, P[:, 2] - (T.J["knee_" + e][2] + 0.057 * K), 1), P[:, 1] + P[:, 0], (1, 1, 1), k=0.4)
        O.seam(o, P[:, 0], 0.0012 * K, 0.3)
    T.legs(cotton(region="B", detail=sd, rough=0.85), grow=0.017 * K, end="short", disp=lambda e: plus(kneefolds(T.R, e, stack=False, h=0.0036), drape(0.0018 * K, 18, 4)), hollow=0.014 * K, endz=T.J["knee_l"][2] + 0.045 * K, wall=0.0115)
    return True


def skirt(T, hem=None, grow=0.012, flare=0.075, mat=None, pleats=9, top=None, belt=True, **kw):
    K = T.k
    hem = T.J["knee_l"][2] + 0.03 * K if hem is None else hem
    top = T.zh + kw.get("under", 0.115) * K if top is None else top
    gz = lambda z: (grow + flare * ramp(top - z, 0.0, top - hem) ** 0.9) * K  # noqa: E731
    m = mat or cotton(region="B", rough=0.85, detail=lambda P, N, o: stitch(o, P[:, 2] - hem - 0.014 * K, np.arctan2(P[:, 0], P[:, 1]) * 0.15, (1, 1, 1), k=0.4))
    W = Pe.coat_weights(T.R, hem, wide=0.115)

    def wave(P):
        a = np.arctan2(P[:, 0], P[:, 1])
        return 0.0105 * K * np.sin(a * pleats + 0.8 * np.sin(a * 3)) * ramp(top - 0.02 * K - P[:, 2], 0.0, 0.20 * K)

    def fn(P):
        d = T.trunk(P, gz) - wave(P)
        return smax(smax(d, P[:, 2] - top, 0.006 * K), hem - P[:, 2], 0.004 * K)

    def hollow(P):
        return smax(T.trunk(P, lambda z: gz(z) - 0.0100 * K) - wave(P), P[:, 2] - T.zh + 0.01 * K, 0.01 * K)
    w = 0.36 * K
    T.F.add(fn, (-w, -0.28 * K, hem - 0.01), (w, 0.28 * K, top + 0.01), m, tag="skirt", W=W)
    T.F.add(hollow, (-w, -0.28 * K, hem - 0.03), (w, 0.28 * K, T.zh), cut=True, tag="hollow", k=0.002)
    if belt:
        T.band(top - 0.034 * K, top - 0.004 * K, m.but(detail=None) if mat is None else mat, grow=0.0205 * K, k=0.004 * K, rnd=0.005)
    return True


def bare(T, A, B, arms="hand", legs=False, long_=False):
    r = T.R
    cut = dict(hand=0.0, arm=0.050)[arms]
    O.hands(A, B, r, O.skin_mat(), cut=cut, what=arms, dens=0.9)
    if legs:
        O.bare_legs(A, B, r, O.skin_mat(), cut=0.155 if not long_ else 0.11, dens=0.7, low=0.045, hem=0.045 if not long_ else 0.0, top=0.075 if long_ else None)


def socks(T, rgb=(0.95, 0.95, 0.94), h=0.070):
    K = T.k
    for e, s in SIDES:
        an = T.J["ankle_" + e]
        a, b = an + [0, 0, -0.01 * K], an + [0, 0.002 * K, h * K]
        T.F.add(lambda P, a=a, b=b: smax(capsule(P, a, b, T.R.r["ankle"] + 0.002 * K, T.R.r["ankle"] + 0.0085 * K), P[:, 2] - b[2], 0.006 * K), a - 0.06 * K, b + 0.06 * K, cotton(rgb, None), tag="sock")


def prints(T, kind):
    """What is on a shirt."""
    K = T.k

    def fn(P, N, o):
        O.armseams(T, P, o, 0.32)
        z = P[:, 2] - T.zn
        if kind == "stripes":
            k = np.clip((0.0085 * K - np.abs((z / K) % 0.034 - 0.017) * K) / 0.0009, 0, 1) * ((P[:, 2] > T.zh) | (np.abs(P[:, 0]) > 0.1 * K))
            dab(o, np.arange(len(P)), WHITE, region=None, k=k)
        elif kind == "check":
            for d, w in ((z, 0.040), (P[:, 0] + 0.3 * P[:, 1], 0.040)):
                line(o, ((d / (w * K)) % 1.0 - 0.5) * w * K, 0.0080 * K, (0.96, 0.95, 0.92), region=None, k=0.55)
                line(o, (((d + 0.02 * K) / (w * K)) % 1.0 - 0.5) * w * K, 0.0016 * K, (0.12, 0.14, 0.2), region=None, k=0.7)
        elif kind == "flowers":
            q = P / (0.052 * K)
            c = np.floor(q)
            h = np.sin(c @ np.float32((12.9898, 78.233, 37.719))) * 43758.5453
            j = np.stack([h % 1.0, (h * 1.7) % 1.0, (h * 2.3) % 1.0], 1) * 0.35 + 0.32
            v = q - c - j
            r = np.linalg.norm(v, axis=1)
            a = np.arctan2(v[:, 0] + v[:, 1] * 0.5, v[:, 2])
            d = r - 0.24 - 0.10 * np.cos(5 * a)
            pick = np.stack([np.where((h * 3.1) % 1.0 < 0.5, 0.98, 0.99), np.where((h * 3.1) % 1.0 < 0.5, 0.93, 0.80), np.where((h * 3.1) % 1.0 < 0.5, 0.90, 0.22)], 1)
            on = d < 0
            from paint import lin
            o["rgb"][on] = lin(pick)[on]
            o["mask"][on] = 0
            dab(o, r < 0.10, (0.95, 0.55, 0.10), region=None)
        elif kind == "star":
            O.sign(o, P, N, STAR5, 0, T.zn - 0.150 * K * (1.35 if adult(T) else 1), 0.055 * K * (1.3 if adult(T) else 1), "front", (0.99, 0.80, 0.15), edge=(1, 1, 1), width=0.004)
            O.sign(o, P, N, STAR5, 0, T.zn - 0.150 * K * (1.35 if adult(T) else 1), 0.062 * K * (1.3 if adult(T) else 1), "back", (0.99, 0.80, 0.15), edge=(1, 1, 1), width=0.004)
        elif kind == "bolt":
            for side in ("front", "back"):
                O.sign(o, P, N, BOLT, 0, T.zn - 0.150 * K * (1.35 if adult(T) else 1), 0.062 * K * (1.3 if adult(T) else 1), side, WHITE)
        elif kind == "yoke":
            q = (T.zn - 0.105 * K * (1.3 if adult(T) else 1)) - P[:, 2]
            dab(o, np.arange(len(P)), WHITE, region=None, k=np.clip(0.5 - q / 0.0009, 0, 1))
        elif kind == "sun":
            for side in ("front", "back"):
                O.disc(o, P, N, 0, T.zn - 0.150 * K * (1.35 if adult(T) else 1), 0.040 * K * (1.3 if adult(T) else 1), side, (0.99, 0.72, 0.16), ring=(1, 1, 1))
        elif kind == "club":                              # the supporters: black and white, top to bottom
            x = P[:, 0] / ((0.0245 if not adult(T) else 0.034) * K)
            st = np.abs(((x + 0.5) % 2.0) - 1.0)
            tr = np.abs(N[:, 1]) > 0.25
            dab(o, np.arange(len(P)), (0.95, 0.95, 0.94), region=None)
            dab(o, np.arange(len(P)), (0.05, 0.05, 0.06), region=None, k=np.clip(0.5 + (st - 0.5) * 0.03 * K / 0.0009, 0, 1) * tr)
            for e, s in SIDES:
                t, dy, out, near = O.sleeve(T, P, N, e)
                line(o, np.where(near & O.armside(T, P, e), t - 0.078 * K, 1), 0.0075 * K, (0.05, 0.05, 0.06), region=None)
    return fn


def rims(T, ends, m):
    """The turned-up edge of a short sleeve: thick enough to come out whole."""
    K = T.k
    for e, (c, d, r) in ends.items():
        c, d = c - d * 0.005 * K, np.float32(d)

        def fn(P, c=np.float32(c), d=d, r=r + 0.0010 * K):
            q = P - c
            h = q @ d
            return smax(np.abs(np.sqrt(np.maximum((q * q).sum(1) - h * h, 0)) - r) - 0.0046 * K, np.abs(h) - 0.0085 * K, 0.003 * K)
        T.F.add(fn, c - r - 0.02 * K, c + r + 0.02 * K, m, k=0.004 * K, tag="rim")


def tee(T, what="", sleeve="short", grow=0.0125, mat=None, **kw):
    K = T.k
    big = 1.35 if adult(T) else 1.0
    m = mat or cotton(region="A", detail=prints(T, what))
    t = T.top(m, grow=grow * K, hem=T.zh - 0.012 * K, sleeve=sleeve, disp=plus(O.trunkfolds(T, T.zh, 1.0 * big), drape(0.0024 * K, 13, 7)), sdisp=(lambda e: drape(0.0020 * K, 26, 3)) if sleeve == "short" else (lambda e: plus(elbowfolds(T.R, e, h=0.0044), drape(0.0014 * K, 18, 5))), sgrow=0.0145 * K,
              sleeve_end=(0.090 if not adult(T) else 0.125) * K if sleeve == "short" else 0.0, wall=0.0090)
    if sleeve == "short":
        rims(T, t["ends"], m)
    if sleeve == "long":
        T.cuffs(t["ends"], cotton(region="A", rgb=(0.84, 0.84, 0.84)), 0.022)
        T.band(T.zh - 0.012 * K, T.zh + 0.016 * K, cotton(region="A", rgb=(0.84, 0.84, 0.84)), grow=0.0150 * K, rib=True, k=0.005 * K)
    O.collar(T, cotton(region="A", rgb=(0.86, 0.86, 0.86)), h=0.010, r=0.0535, lean=14, thick=0.0042, zoff=-0.006)
    O.neckhole(T, 0.046)
    return "arm" if sleeve == "short" else "hand"


def shirt(T, what="check", sleeve="long", **kw):
    """With a collar and buttons."""
    K = T.k
    base = prints(T, what)

    def det(P, N, o):
        base(P, N, o)
        fr = N[:, 1] < -0.1
        O.seam(o, P[:, 0] - 0.0110 * K, 0.0016 * K, 0.45, fr)
        for z in np.linspace(T.zh + 0.03 * K, T.zn - 0.075 * K, 6):
            d = np.hypot(P[:, 0], P[:, 2] - z) - 0.0055 * K
            dab(o, fr & (d < 0), (0.95, 0.95, 0.93), region=None, rough=0.3)
    r = tee(T, sleeve=sleeve, mat=cotton(region="A", detail=det), grow=0.0135)
    n = T.zn
    s = {"child": 1.0, "man": 1.42, "woman": 1.20}[T.R.kind]
    for q in (1, -1):
        y = lambda z: T.front(z, 0.0135 * K) - 0.004 * K  # noqa: E731
        T.F.ribbon([(q * 0.055 * K * s, 0.005 * K, n + 0.018 * K), (q * 0.040 * K * s, -0.040 * K * s, n + 0.010 * K), (q * 0.022 * K * s, y(n - 0.030 * K), n - 0.028 * K)], [0.016 * K * s, 0.018 * K * s, 0.006 * K * s], 0.0036 * K, (q * 0.4, -1.0, 0.6), cotton(region="A", rgb=(1.02, 1.02, 1.02)), tag="collar")
    return r


def sweater(T, what="", **kw):
    return tee(T, what, sleeve="long", grow=0.0165)


def hoodie(T, what="", **kw):
    K, n = T.k, T.zn
    s = {"child": 1.0, "man": 1.38, "woman": 1.18}[T.R.kind]
    r = sweater(T, what)
    T.F.parts = [p for p in T.F.parts if p["tag"] != "collar" and not (p["cut"] and p["tag"] == "")] if False else T.F.parts
    c = cotton(region="A", rgb=(0.97, 0.97, 0.97))

    def hoodf(P):
        d = geo.ellipsoid(P, (0, 0.070 * K * s, n - 0.012 * K), (0.104 * K * s, 0.060 * K * s, 0.066 * K * s), rx(-18))
        d = smin(d, geo.ellipsoid(P, (0, 0.094 * K * s, n - 0.062 * K * s), (0.062 * K * s, 0.036 * K * s, 0.050 * K * s), rx(-8)), 0.05 * K) - 0.0044 * K * NOISE.fbm(P * np.float32(20), 2)
        return smax(d, -geo.ellipsoid(P, (0, 0.048 * K * s, n + 0.030 * K), (0.084 * K * s, 0.066 * K * s, 0.052 * K * s), rx(-14)), 0.014 * K)
    T.F.add(hoodf, (-0.13 * K * s, -0.02 * K, n - 0.15 * K * s), (0.13 * K * s, 0.17 * K * s, n + 0.08 * K * s), c, k=0.012 * K, tag="hood", bias=0.002)
    rim = [(-0.026, -0.080, -0.028), (-0.052, -0.058, -0.006), (-0.078, -0.016, 0.012), (-0.086, 0.030, 0.022), (-0.070, 0.078, 0.028), (-0.036, 0.104, 0.030), (0, 0.112, 0.031)]
    rim = np.array(rim + [(-x, y, z) for x, y, z in rim[-2::-1]]) * K * s + [0, 0, n]
    T.F.tube(rim, [0.0125 * K * s] + [0.0165 * K * s] * (len(rim) - 2) + [0.0125 * K * s], c, k=0.010 * K, tag="rim")
    O.neckhole(T, 0.042)
    return r


def jacket(T, what="", region="A", second="B", collar=True, **kw):
    """A zipped jacket of thin cloth, or a padded one."""
    K = T.k
    puff = what == "puffer"

    def det(P, N, o):
        O.armseams(T, P, o, 0.4)
        if what == "post":
            z = P[:, 2] - (T.zn - 0.150 * K)
            line(o, z, 0.0120 * K, (0.96, 0.96, 0.95), region=None, rough=0.4)
            line(o, z - 0.018 * K, 0.0045 * K, (0.92, 0.35, 0.08), region=None)
            O.write(o, P, N, "POST", 0, T.zn - 0.225 * K, 0.15 * K, "back", (0.96, 0.96, 0.95))
        if what == "sport":
            for e, s in SIDES:
                t, dy, o2, near = O.sleeve(T, P, N, e)
                for c in (-0.0085, 0.0085):
                    line(o, np.where(o2, dy - c * K, 1), 0.0042 * K, WHITE, region=None)
    bmp = None
    fold = plus(O.trunkfolds(T, T.zh, 1.4), drape(0.0028 * K, 13, 9))
    if puff:
        def quilt(P):
            return 0.0068 * K * np.abs(np.sin((P[:, 2] - T.zh) * math.pi / (0.052 * K))) ** 0.6 + 0.0020 * K * NOISE.fbm(P * np.float32(24), 2)
        fold = quilt
    m = O.nylon(region, detail=det, rough=0.48 if not puff else 0.42)
    hem = T.zh - 0.006 * K
    t = T.top(m, grow=(0.0185 if not puff else 0.0215) * K, hem=hem + 0.014 * K, disp=fold, sdisp=(lambda e: plus(elbowfolds(T.R, e, h=0.0050), drape(0.0018 * K, 20, 5))) if not puff else (lambda e: lambda P: 0.0062 * K * np.abs(np.sin(((P - T.J["shoulder_" + e]) @ unit(T.J["wrist_" + e] - T.J["shoulder_" + e])) * math.pi / (0.050 * K))) ** 0.6),
              blouse=0.008 * K, sgrow=(0.0170 if not puff else 0.0195) * K)
    rib = cotton(region=region, rgb=(0.78, 0.78, 0.78))
    T.band(hem, hem + 0.024 * K, rib, grow=0.0185 * K, rib=True, k=0.005 * K)
    T.cuffs(t["ends"], rib, 0.022)
    del bmp
    O.zipper(T, hem, T.zn - 0.006 * K, lambda z: 0.0215 * K + 0.006 * K * np.exp(-((z - hem - 0.05 * K) / (0.032 * K)) ** 2) + (0.003 * K if puff else 0), tape=(0.16, 0.17, 0.2))
    O.collar(T, m.but(detail=None, rgb=(0.94, 0.94, 0.94)), h=0.036, r=0.0545, lean=12, gap=0.008, thick=0.0060)
    O.neckhole(T)
    return "hand"


def coat(T, hem=-0.20, **kw):
    """A long coat with buttons."""
    K = T.k
    hem = T.zh + hem * K

    def det(P, N, o):
        O.armseams(T, P, o, 0.3)
        O.seam(o, P[:, 0] - 0.012 * K, 0.0018 * K, 0.5, N[:, 1] < -0.1)
        O.seam(o, P[:, 2] - hem - 0.020 * K, 0.0012 * K, 0.3)
    m = Mat((1, 1, 1), 0.92, 0.0, "A", detail=det, grain=0.08, wash=1.3, bump=weave(0.0050, 0.0002))
    t = Pe.long_coat(T, m, hem, grow=0.0185, flare=0.056, disp=plus(O.trunkfolds(T, hem, 1.25), drape(0.0028 * K, 11, 3)), sdisp=lambda e: plus(elbowfolds(T.R, e, h=0.0052), drape(0.0018 * K, 18, 5)), sgrow=0.0165 * K)
    T.cuffs(t["ends"], m.but(detail=None, rgb=(0.90, 0.90, 0.90)), 0.022, shrink=-0.0010, plain=True)
    gz, dp = t["gz"], t["disp"]
    for z in np.linspace(T.zh - 0.05 * K, T.zn - 0.11 * K, 4):
        on = np.array([[0.0, T.front(z, gz(z)), z]], np.float32)
        Pe.button(T, 0.0, z, gz(z) + float(dp(on)[0]) + 0.0015 * K, r=0.0095, mat=Mat((0.25, 0.16, 0.10), 0.35), W=t["W"])
    O.collar(T, m.but(detail=None, rgb=(0.95, 0.95, 0.95)), h=0.030, r=0.0560, lean=16, gap=0.010, thick=0.0075)
    O.neckhole(T, 0.044)
    return "hand"


def dress(T, what="flowers", hem=None, sleeve="short", **kw):
    K = T.k
    hem = T.J["knee_l"][2] + 0.030 * K if hem is None else hem
    m = cotton(region="A", detail=prints(T, what), rough=0.85)
    r = tee(T, sleeve=sleeve, mat=m, grow=0.0100)
    T.F.parts = [p for p in T.F.parts if p["tag"] != "x"]
    skirt(T, hem=hem, grow=0.0110, flare=0.085, mat=m, pleats=8, top=T.zh + 0.150 * K, belt=False)
    T.band(T.zh + 0.118 * K, T.zh + 0.142 * K, cotton(region="A", rgb=(0.80, 0.80, 0.80)), grow=0.0135 * K, k=0.004 * K)
    return r


def vest(T, **kw):
    """Bright yellow with silver bands, over a shirt."""
    K = T.k
    tee(T, "", sleeve="long")
    hem = T.zh + 0.004 * K

    def det(P, N, o):
        for z in (0.10, 0.20):
            line(o, P[:, 2] - T.zh - z * K * (1.25 if adult(T) else 1), 0.0150 * K, (0.86, 0.88, 0.88), region=None, rough=0.22)
        for s in (1, -1):
            line(o, np.where(P[:, 2] > T.zh + 0.2 * K, P[:, 0] - s * 0.080 * K, 1), 0.0130 * K, (0.86, 0.88, 0.88), region=None, rough=0.22)
        O.seam(o, P[:, 0], 0.0022 * K, 0.6, N[:, 1] < -0.1)
    m = Mat((0.86, 0.98, 0.10), 0.6, detail=det, grain=0.03)
    f = plus(O.trunkfolds(T, hem, 1.3), drape(0.0028 * K, 12, 4))
    w = 0.30 * K

    def fn(P):
        d = T.shoulders(P, T.trunk(P, 0.0225 * K), 0.0225 * K) - f(P)
        d = smax(d, hem - P[:, 2], 0.006 * K)
        d = smax(d, P[:, 2] - T.zn + 0.012 * K, 0.008 * K)
        return smax(d, np.abs(P[:, 0]) - T.J["shoulder_l"][0] - 0.004 * K, 0.006 * K)
    T.F.add(fn, (-w, -0.24 * K, hem - 0.01), (w, 0.24 * K, T.zn + 0.04 * K), m, tag="vest", bias=0.001)
    O.neckhole(T, 0.050)
    return "hand"


def apron(T, **kw):
    """A baker: a white jacket and an apron to the knees."""
    K = T.k
    r = shirt(T, "", "long", **{k: v for k, v in kw.items() if k not in ("what", "sleeve")})
    hem = T.J["knee_l"][2] + 0.07 * K
    zt = T.zn - 0.13 * K * (1.3 if adult(T) else 1)
    W = Pe.coat_weights(T.R, hem, wide=0.115)
    gz = lambda z: (0.0205 + 0.016 * ramp(T.zh + 0.05 * K - z, 0, 0.3 * K)) * K  # noqa: E731

    def fn(P):
        d = np.abs(T.trunk(P, gz) - 0.003 * K * NOISE.fbm(P * np.float32(12), 2)) - 0.0030 * K
        x = np.interp(P[:, 2], [T.zh + 0.10 * K, zt], [0.20 * K, 0.075 * K])
        d = smax(d, np.abs(P[:, 0]) - x, 0.004 * K)
        d = smax(d, P[:, 1] - 0.02 * K, 0.004 * K)
        return smax(smax(d, P[:, 2] - zt, 0.004 * K), hem - P[:, 2], 0.004 * K)
    m = Mat((0.96, 0.96, 0.94), 0.85, detail=lambda P, N, o: O.seam(o, P[:, 2] - T.zh - 0.02 * K, 0.0018 * K, 0.4, np.abs(P[:, 0]) < 0.07 * K), grain=0.03, bump=weave())
    T.F.add(fn, (-0.24 * K, -0.30 * K, hem - 0.01), (0.24 * K, 0.04 * K, zt + 0.01), m, tag="apron", W=W, bias=0.001)
    T.band(T.zh + 0.085 * K, T.zh + 0.100 * K, m.but(detail=None), grow=0.0215 * K, tag="string", rnd=0.003)
    return r


def dungarees(T, what="check", **kw):
    """A farmer: a bib with straps over a checked shirt (the trousers are separate)."""
    K = T.k
    r = shirt(T, what, "long")
    b = 1.3 if adult(T) else 1.0
    zt = T.zn - 0.125 * K * b
    m = denim("B")

    def bib(P):
        d = np.abs(T.trunk(P, 0.0190 * K) - 0.002 * K * NOISE.fbm(P * np.float32(14), 2)) - 0.0034 * K
        x = np.interp(P[:, 2], [T.zh + 0.09 * K, zt], [0.17 * K, 0.082 * K])
        fr = np.where(P[:, 1] < 0, np.abs(P[:, 0]) - x, np.abs(P[:, 0]) - x * np.interp(P[:, 2], [T.zh + 0.10 * K, zt], [1.0, 0.5]))
        top = np.where(P[:, 1] < 0, zt, zt - 0.03 * K)
        return smax(smax(smax(d, fr, 0.004 * K), P[:, 2] - top, 0.004 * K), T.zh + 0.02 * K - P[:, 2], 0.004 * K)
    T.F.add(bib, (-0.24 * K, -0.28 * K, T.zh), (0.24 * K, 0.26 * K, zt + 0.01), m, tag="bib", bias=0.001)
    T.band(T.zh + 0.075 * K, T.zh + 0.100 * K, m, grow=0.0205 * K, tag="waist", rnd=0.004)
    for s_ in (1, -1):
        f = lambda z: T.front(z, 0.0195 * K)  # noqa: E731
        T.F.ribbon([(s_ * 0.060 * K * b, f(zt - 0.02 * K) - 0.002 * K, zt - 0.02 * K), (s_ * 0.074 * K * b, f(T.zn - 0.07 * K) - 0.004 * K, T.zn - 0.07 * K), (s_ * 0.082 * K * b, -0.010 * K, T.zn - 0.004 * K)], [0.0150 * K] * 3, 0.0032 * K, (0, -0.8, 0.6), m, tag="strap")
        T.F.cap((s_ * 0.060 * K * b, f(zt - 0.018 * K) - 0.008 * K, zt - 0.018 * K), (s_ * 0.060 * K * b, f(zt - 0.018 * K) - 0.012 * K, zt - 0.018 * K), 0.0095 * K, 0.0095 * K, BRASS, tag="button")
    return r


def cardigan(T, **kw):
    """Knitted, open over a light shirt."""
    K = T.k

    def det(P, N, o):
        O.armseams(T, P, o, 0.3)
        w = 0.030 * K + 0.10 * np.maximum(P[:, 2] - T.zh - 0.10 * K, 0)
        k = np.clip(0.5 - (np.abs(P[:, 0]) - w) / 0.0009, 0, 1) * (N[:, 1] < -0.05)
        dab(o, np.arange(len(P)), (0.95, 0.94, 0.90), region=None, k=k)
        d = np.abs(np.abs(P[:, 0]) - w - 0.008 * K) - 0.008 * K
        o["rgb"][(d < 0) & (N[:, 1] < -0.05)] *= 0.80
    return tee(T, sleeve="long", mat=Mat((1, 1, 1), 0.93, 0.0, "A", detail=det, grain=0.08, wash=1.3, bump=lambda P: (0.0009 * np.sin(P[:, 2] * 700) * np.sin(np.arctan2(P[:, 0], P[:, 1]) * 90)).astype(np.float32)), grow=0.0175)


def runner(T, **kw):
    """A shirt for running, with a number."""
    K = T.k

    def det(P, N, o):
        O.armseams(T, P, o, 0.25)
        for e, s in SIDES:
            d = np.abs(P[:, 0]) - 0.105 * K * (1.2 if adult(T) else 1)
        line(o, d, 0.0075 * K, WHITE, region=None)
        z = T.zn - 0.170 * K * (1.2 if adult(T) else 1)
        pl = np.maximum(np.abs(P[:, 0]) - 0.068 * K, np.abs(P[:, 2] - z) - 0.044 * K)
        on = (pl < 0) & (np.abs(N[:, 1]) > 0.25)
        dab(o, on, WHITE, region=None)
        for side in ("front", "back"):
            O.write(o, P, N, "24", 0, z, 0.09 * K, side, (0.10, 0.12, 0.2))
    return tee(T, mat=O.nylon("A", detail=det, rough=0.6))


def scarf(T, rgbs=((0.05, 0.05, 0.06), (0.95, 0.95, 0.94)), hang=True, **kw):
    K, n = T.k, T.zn
    s = {"child": 1.0, "man": 1.40, "woman": 1.18}[T.R.kind]

    def det(P, N, o):
        a = np.arctan2(P[:, 0], -P[:, 1])
        k = ((np.where(P[:, 2] > n - 0.05 * K * s, a * 3.0, P[:, 2] / (0.030 * K * s) * math.pi)) % (2 * math.pi)) < math.pi
        dab(o, k, rgbs[0], region=None)
    m = Mat(rgbs[1], 0.93, detail=det, grain=0.06, bump=lambda P: (0.0009 * np.sin(P[:, 2] * 900 + P[:, 0] * 500)).astype(np.float32))
    T.F.ring((0, -0.002 * K, n + 0.004 * K), 0.066 * K * s, 0.0195 * K * s, m, R=rx(14), sy=1.05, tag="scarf")
    if hang:
        y = lambda z: T.front(z, 0.020 * K) - 0.006 * K  # noqa: E731
        zs = np.linspace(n - 0.02 * K, n - 0.24 * K * s, 7)
        T.F.ribbon([(0.030 * K * s, y(z), z) for z in zs], [0.024 * K * s] * 7, 0.0075 * K, (0, -1.0, 0.1), m, tag="scarf", W="chest")


# ---------------------------------------------------------------- hats they wear
def straw(H):
    dome = hats.ell((0, -0.020, 0.268), (0.1290, 0.1560, 0.1250))
    m = Mat((0.93, 0.80, 0.52), 0.75, grain=0.06, bump=lambda P: (0.0010 * np.sin(np.hypot(P[:, 0], P[:, 1] + 0.02) * 900) + 0.0008 * np.sin(P[:, 2] * 900)).astype(np.float32))
    H.add(lambda P: smax(dome(P), -hats.rimz(P), 0.008), (-0.14, -0.19, 0.20), (0.14, 0.15, 0.41), m, tag="dome")

    def brim(P):
        r = np.hypot(P[:, 0], (P[:, 1] + 0.02) / 1.08)
        d = np.abs(hats.rimz(P) - 0.004 + 0.030 * ramp(r, 0.15, 0.24) + 0.006 * np.sin(np.arctan2(P[:, 0], P[:, 1]) * 3)) * 0.9 - 0.0030
        return smax(smax(d, r - 0.222, 0.004), 0.112 - r, 0.004)
    H.add(brim, (-0.24, -0.28, 0.16), (0.24, 0.24, 0.35), m, tag="brim", k=0.004)
    H.add(lambda P: smax(dome(P) - 0.0030, np.abs(hats.rimz(P) - 0.020) - 0.011, 0.003), (-0.14, -0.19, 0.20), (0.14, 0.15, 0.36), cotton((0.80, 0.12, 0.14)), tag="band")
    return 2600


def cowboy(H, rgb=(0.44, 0.27, 0.15)):
    """A felt hat with a dent in it and the brim turned up at the sides."""
    m = Mat(rgb, 0.88, grain=0.08, wash=1.3)

    def fn(P):
        q = P - np.float32((0, -0.020, 0))
        z = hats.rimz(P)
        crown = smax(geo.ellipsoid(P, (0, -0.020, 0.300), (0.1240, 0.1500, 0.140)), -z, 0.006)
        crown = smax(crown, -geo.ellipsoid(P, (0, -0.020, 0.452), (0.034, 0.125, 0.040)), 0.022)
        r = np.hypot(q[:, 0], q[:, 1] / 1.10)
        up = 0.075 * ramp(np.abs(q[:, 0]), 0.125, 0.235) ** 1.6 - 0.030 * ramp(np.abs(q[:, 1]), 0.15, 0.26)
        brim = smax(smax(np.abs(z - 0.006 - up) * 0.82 - 0.0036, r - 0.232, 0.004), 0.105 - r, 0.004)
        return smin(crown, brim, 0.008)
    H.add(fn, (-0.26, -0.31, 0.15), (0.26, 0.27, 0.46), m, tag="hat")
    dome = hats.ell((0, -0.020, 0.300), (0.1265, 0.1525, 0.1425))
    H.add(lambda P: smax(dome(P), np.abs(hats.rimz(P) - 0.024) - 0.011, 0.003), (-0.14, -0.19, 0.20), (0.14, 0.15, 0.38), Mat((0.16, 0.09, 0.05), 0.5), tag="band")
    return 3000


def helmet(H, rgb=(0.98, 0.78, 0.10)):
    """A builder's helmet."""
    dome = hats.ell((0, -0.018, 0.268), (0.1360, 0.1640, 0.1380))
    m = Mat(rgb, 0.28, grain=0.02)

    def fn(P):
        d = dome(P) - 0.0045 * ramp(0.018 - np.abs(P[:, 0]), 0.0, 0.006) * ramp(P[:, 2], 0.30, 0.34)
        d = smax(d, -hats.rimz(P) + 0.006, 0.005)
        e = np.hypot(P[:, 0], np.minimum(P[:, 1] + 0.135, 0))
        v = smax(smax(np.abs(hats.rimz(P) - 0.008 + 1.2 * np.maximum(-P[:, 1] - 0.15, 0) ** 1.4) - 0.0035, e - 0.108, 0.004), P[:, 1] + 0.09, 0.004)
        r = smax(np.abs(hats.rimz(P) - 0.008) - 0.0050, dome(P) - 0.0075, 0.003)
        return smin(smin(d, v, 0.008), r, 0.004)
    H.add(fn, (-0.15, -0.26, 0.20), (0.15, 0.16, 0.42), m, tag="helmet")
    return 2600


def bikehelmet(H):
    dome = hats.ell((0, -0.018, 0.272), (0.1360, 0.1680, 0.1380))

    def det(P, N, o):
        a = np.abs(P[:, 0])
        k = (np.abs((a / 0.045) % 1.0 - 0.5) < 0.20) & (P[:, 2] > 0.32)
        dab(o, k, (0.06, 0.06, 0.07), region=None, rough=0.8)
    H.add(lambda P: smax(dome(P) - 0.006 * np.cos(P[:, 0] / 0.045 * 2 * math.pi) * ramp(P[:, 2], 0.30, 0.34), -hats.rimz(P) + 0.016, 0.008), (-0.155, -0.21, 0.20), (0.155, 0.17, 0.43), Mat((1, 1, 1), 0.35, 0.0, "A", detail=H.det(det), grain=0.02), tag="helmet")
    return 2600


def toque(H):
    """A baker's hat."""
    m = Mat((0.97, 0.97, 0.95), 0.85, grain=0.03)
    dome = hats.ell((0, -0.020, 0.262), (0.1270, 0.1545, 0.150))
    H.add(lambda P: smax(dome(P), np.abs(hats.rimz(P) - 0.022) - 0.026, 0.004), (-0.14, -0.19, 0.20), (0.14, 0.15, 0.37), m, tag="band")

    def puff(P):
        a = np.arctan2(P[:, 0], P[:, 1] + 0.02)
        return geo.ellipsoid(P, (0, -0.010, 0.405), (0.150, 0.160, 0.062)) - 0.006 * np.cos(a * 11)
    H.add(puff, (-0.17, -0.19, 0.33), (0.17, 0.17, 0.48), m, tag="puff", k=0.012)
    return 2800


def flatcap(H):
    m = Mat((1, 1, 1), 0.93, 0.0, "B", grain=0.10, wash=1.3, detail=H.det(lambda P, N, o: o["rgb"].__imul__((0.86 + 0.14 * np.sign(np.sin(P[:, 0] * 420) * np.sin((P[:, 1] + P[:, 2]) * 420)))[:, None])))

    def fn(P):
        d = geo.ellipsoid(P, (0, -0.040, 0.318), (0.138, 0.172, 0.062), rx(14))
        d = smin(d, smax(hats.ell((0, -0.020, 0.262), (0.1265, 0.1540, 0.140))(P), np.maximum(-hats.rimz(P), P[:, 2] - 0.34), 0.004), 0.02)
        return smax(d, -hats.rimz(P), 0.005)
    H.add(fn, (-0.15, -0.24, 0.20), (0.15, 0.15, 0.40), m, tag="cap")
    return 2300


def postcap(H):
    hats.cap(H)


# ================================================================ Christmas: the Kerstman and his elves
def _wool(rgb=(0.97, 0.96, 0.93), k=1.0):
    return Mat(rgb, 0.96, grain=0.08, wash=1.25, bump=lambda P: 0.0018 * k * np.abs(NOISE(P * np.float32(120))) + 0.0012 * k * NOISE(P * np.float32(80)))


def kerstjas(T, **kw):
    """A red coat with white fur along the hem, the front and the cuffs, and a wide black belt with a gold buckle."""
    K, F = T.k, T.F
    hem = T.zh - 0.175 * K

    def det(P, N, o):
        O.armseams(T, P, o, 0.3)
    red = Mat((1, 1, 1), 0.90, 0.0, "A", detail=det, grain=0.07, wash=1.25, bump=weave(0.0050, 0.0002))
    t = Pe.long_coat(T, red, hem, grow=0.0190, flare=0.060, disp=plus(O.trunkfolds(T, hem, 1.1), drape(0.0030 * K, 11, 3)), sdisp=lambda e: plus(elbowfolds(T.R, e, h=0.0050), drape(0.0018 * K, 18, 5)), sgrow=0.0180 * K)
    fur, gz, dp, W = _wool(), t["gz"], t["disp"], t["W"]
    fl = lambda P: 0.0030 * K * NOISE(P * np.float32(52 / K)) + 0.0016 * K * NOISE(P * np.float32(110 / K))  # noqa: E731
    w = 0.36 * K

    def hemband(P):
        d = T.trunk(P, lambda z: gz(z) + 0.0125 * K) - dp(P)
        return smax(np.abs(d + 0.010 * K) - 0.0120 * K, np.abs(P[:, 2] - hem - 0.026 * K) - 0.030 * K, 0.016 * K) - fl(P)
    F.add(hemband, (-w, -0.32 * K, hem - 0.012 * K), (w, 0.32 * K, hem + 0.070 * K), fur, tag="fur", W=W, k=0.002, bias=0.002)

    def placket(P):
        d = T.trunk(P, lambda z: gz(z) + 0.0100 * K) - dp(P)
        d = smax(d, np.abs(P[:, 0]) - 0.0230 * K, 0.012 * K)
        d = smax(d, P[:, 1], 0.004)
        return smax(d, smax(hem - P[:, 2], P[:, 2] - T.zn + 0.030 * K, 0.004), 0.010 * K) - fl(P)
    F.add(placket, (-0.035 * K, -0.32 * K, hem), (0.035 * K, 0.0, T.zn), fur, tag="fur", W=W, k=0.002, bias=0.002)
    T.cuffs(t["ends"], fur, 0.040, shrink=-0.0110, plain=True)
    z = T.zh + 0.070 * K
    g = float(gz(z)) + 0.0125 * K
    T.band(z - 0.0230 * K, z + 0.0230 * K, Mat((0.045, 0.040, 0.040), 0.38), grow=g, tag="belt", rnd=0.004, W=W)
    y = T.front(z, g) - 0.0025 * K
    F.box((0, y, z), (0.0360 * K, 0.0050 * K, 0.0310 * K), 0.006 * K, BRASS, tag="buckle", W=W)
    F.box((0, y - 0.0045 * K, z), (0.0235 * K, 0.0045 * K, 0.0185 * K), 0.004 * K, Mat((0.05, 0.045, 0.045), 0.4), tag="buckle", W=W)
    s_ = {"child": 1.0, "man": 1.36, "woman": 1.18}[T.R.kind]
    S, n = 1.0 if T.R.kind == "child" else 1.35, T.zn
    pts = [(-0.018, -0.094, -0.050), (-0.046, -0.084, -0.026), (-0.066, -0.052, -0.004), (-0.076, -0.004, 0.006), (-0.066, 0.046, 0.014), (-0.036, 0.074, 0.018), (0, 0.082, 0.019)]
    pts = np.array(pts + [(-x, y_, z_) for x, y_, z_ in pts[-2::-1]]) * K * [s_, s_, S] + [0, 0, n - 0.002 * K]
    rr = np.array([0.018, 0.0205, 0.021, 0.021, 0.021, 0.022, 0.0225]) * K * (0.5 + 0.5 * S)
    rr = np.concatenate([rr, rr[-2::-1]])
    F.add(lambda P: geo.tube(P, pts, rr)[0] - fl(P), pts.min(0) - 0.03 * K, pts.max(0) + 0.03 * K, fur, tag="fur", bias=0.001)
    O.neckhole(T)
    return "hand"


def punten(T, **kw):
    """An elf's tunic: green, the hem cut into points, a red collar of points and a belt."""
    K, F = T.k, T.F
    hem = T.zh - 0.075 * K

    def det(P, N, o):
        O.armseams(T, P, o, 0.3)
        line(o, P[:, 2] - hem - 0.052 * K - 0.030 * K * np.abs(np.sin(np.arctan2(P[:, 0], -P[:, 1]) * 5.0)), 0.0050 * K, (1, 1, 1), region="B")
    m = Mat((1, 1, 1), 0.92, 0.0, "A", detail=det, grain=0.08, wash=1.3, bump=weave(0.0050, 0.0002))
    t = Pe.long_coat(T, m, hem, grow=0.0150, flare=0.062, disp=plus(O.trunkfolds(T, hem, 1.0), drape(0.0024 * K, 12, 3)), sdisp=lambda e: elbowfolds(T.R, e, h=0.0040), sgrow=0.0130 * K)
    gz, W = t["gz"], t["W"]
    w = 0.36 * K
    F.add(lambda P: P[:, 2] - hem - 0.046 * K * np.abs(np.sin(np.arctan2(P[:, 0], -P[:, 1]) * 5.0)), (-w, -0.32 * K, hem - 0.02), (w, 0.32 * K, hem + 0.05 * K), cut=True, tag="points", k=0.003)
    T.cuffs(t["ends"], cotton(region="B"), 0.030, shrink=-0.0050, plain=True)
    z = T.zh + 0.072 * K
    g = float(gz(z)) + 0.0080 * K
    T.band(z - 0.0130 * K, z + 0.0130 * K, Mat((0.20, 0.11, 0.05), 0.5), grow=g, tag="belt", rnd=0.003, W=W)
    F.box((0, T.front(z, g) - 0.002 * K, z), (0.0190 * K, 0.0040 * K, 0.0170 * K), 0.004 * K, BRASS, tag="buckle", W=W)
    s_ = {"child": 1.0, "man": 1.36, "woman": 1.18}[T.R.kind]

    def kraag(P):
        """A flat collar of eight points round the neck."""
        q = P - np.float32([0, 0.006 * K, T.zn - 0.012 * K])
        a, r_ = np.arctan2(q[:, 0], -q[:, 1]), np.hypot(q[:, 0], q[:, 1])
        out = (0.064 + 0.034 * np.abs(np.cos(a * 4.0))) * K * s_
        d = np.abs(q[:, 2] + 0.62 * np.maximum(r_ - 0.045 * K * s_, 0) - 0.010 * K) - 0.0055 * K
        return smax(smax(d, (r_ - out) * 0.8, 0.004 * K), 0.036 * K * s_ - r_, 0.004 * K)
    e = 0.12 * K * s_
    F.add(kraag, (-e, -e, T.zn - 0.09 * K), (e, e, T.zn + 0.03 * K), cotton(region="B", rough=0.9), tag="collar", bias=0.001)
    O.neckhole(T)
    return "hand"


def puntmuts(H, fur=True, bend=1.0, length=1.0, stripes=False):
    """A long pointed hat that falls to one side, with a white edge and a pompom (Kerstman) or a coloured edge and a bell (elf)."""
    dome = hats.ell((0, -0.016, 0.268), (0.1265, 0.1535, 0.1500))
    felt = Mat((1, 1, 1), 0.92, 0.0, "A", detail=H.det(lambda P, N, o: o["rgb"].__imul__((0.93 + 0.07 * NOISE(P * np.float32(22)))[:, None])), grain=0.08, wash=1.2)
    H.add(lambda P: smax(dome(P) - 0.0018 * NOISE(P * np.float32(24)), -hats.rimz(P, 0.264), 0.006), (-0.14, -0.19, 0.20), (0.14, 0.155, 0.43), felt, tag="dome")
    t = np.linspace(0, 1, 15)[:, None]
    a, b, c, d = np.array([0, -0.010, 0.350]), np.array([0.010 * bend, 0.010, 0.350 + 0.150 * length]), np.array([0.120 * bend, 0.050, 0.350 + 0.215 * length]), np.array([0.205 * bend, 0.075, 0.350 + 0.045 * length])
    pts = (1 - t) ** 3 * a + 3 * t * (1 - t) ** 2 * b + 3 * t ** 2 * (1 - t) * c + t ** 3 * d
    rr = np.interp(t[:, 0], [0, 0.25, 0.6, 1.0], [0.1130, 0.0860, 0.0480, 0.0130])
    fold = lambda P: 0.0045 * NOISE(P * np.float32([14, 14, 30]))  # noqa: E731
    H.add(lambda P: geo.tube(P, pts, rr)[0] - fold(P), pts.min(0) - 0.12, pts.max(0) + 0.10, felt, tag="cone", k=0.020)
    fl = lambda P: 0.0050 * NOISE(P * np.float32(60)) + 0.0030 * NOISE(P * np.float32(130))  # noqa: E731
    if fur:
        H.add(lambda P: smax(dome(P) - 0.0190, np.abs(hats.rimz(P, 0.264) - 0.0190) - 0.0220, 0.020) - fl(P), (-0.165, -0.21, 0.19), (0.165, 0.175, 0.36), _wool(), tag="edge")
        H.add(lambda P: geo.sphere(P, np.float32(d + [0.004, 0, -0.022]), 0.0400) - fl(P), d - 0.075, d + 0.06, _wool(), tag="pom")
    else:
        zig = lambda P: 0.016 * np.abs(np.sin(np.arctan2(P[:, 0], -(P[:, 1] + 0.016)) * 6.0))  # noqa: E731
        H.add(lambda P: smax(dome(P) - 0.0100, np.abs(hats.rimz(P, 0.264) - 0.0180 - 0.5 * zig(P)) - 0.0160 - 0.5 * zig(P), 0.006), (-0.15, -0.195, 0.19), (0.15, 0.16, 0.37), Mat((1, 1, 1), 0.92, 0.0, "B", grain=0.06), tag="edge")
        H.add(lambda P: geo.sphere(P, np.float32(d + [0.002, 0, -0.012]), 0.0230), d - 0.05, d + 0.04, BRASS, tag="bell")
    return 4600


def kerstbaard(h, rig, f):
    """White, full and long, down to his chest."""
    return Pe.beard(h, rig, f, length=0.105)


def elfmuts(H):
    return puntmuts(H, fur=False, bend=-0.8, length=0.92)


def kerstbril(H, f):
    n = puntmuts(H)
    Pe.specs(H, f, r=0.0300, rim=BRASS)
    return n


def hogehoed(H):
    """The director's top hat: black, with a red band."""
    dome = hats.ell((0, -0.016, 0.268), (0.1265, 0.1535, 0.1500))
    silk = Mat((0.035, 0.032, 0.040), 0.42, grain=0.03)

    def pipe(P):
        z = hats.rimz(P)
        wide = 0.1180 + 0.030 * np.clip((P[:, 2] - 0.30) / 0.22, 0, 1) ** 1.6
        r = np.hypot(P[:, 0], (P[:, 1] + 0.018) / 1.18)
        return smax(smax(r - wide, P[:, 2] - 0.520, 0.010), -z, 0.004)
    H.add(pipe, (-0.17, -0.22, 0.20), (0.17, 0.18, 0.54), silk, tag="dome")

    def brim(P):
        r = np.hypot(P[:, 0], (P[:, 1] + 0.018) / 1.14)
        d = np.abs(hats.rimz(P) - 0.004 - 0.030 * ramp(np.abs(P[:, 0]), 0.13, 0.20)) * 0.9 - 0.0042
        return smax(smax(d, r - 0.190, 0.004), 0.112 - r, 0.004)
    H.add(brim, (-0.21, -0.25, 0.17), (0.21, 0.21, 0.34), silk, tag="brim", k=0.004)
    H.add(lambda P: smax(pipe(P) - 0.0030, np.abs(hats.rimz(P) - 0.026) - 0.018, 0.003), (-0.17, -0.22, 0.20), (0.17, 0.18, 0.38), cotton((0.80, 0.05, 0.06)), tag="band")
    return 2800


def NOSE(f):
    """The tip of the nose: what sticks out farthest between the mouth and the eyes."""
    V = f["V"]
    on = (np.abs(V[:, 0]) < 0.012) & (V[:, 2] < f["eyes"][0][2]) & (V[:, 2] > f["mouth_z"] + 0.006)
    return V[on][V[on][:, 1].argmin()].astype(np.float32)


def clownneus(H, f):
    """A small yellow hat on one side, and the red nose."""
    c = np.float32([0.055, -0.020, 0.405])
    felt = Mat((0.98, 0.76, 0.08), 0.85, grain=0.05)
    H.add(lambda P: smax(np.hypot(P[:, 0] - c[0] - 0.10 * (P[:, 2] - c[2]), P[:, 1] - c[1]) - 0.062 + 0.10 * (P[:, 2] - c[2]), np.abs(P[:, 2] - c[2] - 0.045) - 0.050, 0.010), c - [0.09, 0.09, 0.02], c + [0.10, 0.09, 0.12], felt, tag="dome")
    H.add(lambda P: smax(np.abs(P[:, 2] - c[2] - 0.10 * (P[:, 0] - c[0])) - 0.0050, np.hypot(P[:, 0] - c[0], P[:, 1] - c[1]) - 0.098, 0.004), c - [0.11, 0.11, 0.03], c + [0.11, 0.11, 0.03], felt, tag="brim")
    H.add(lambda P: smax(np.hypot(P[:, 0] - c[0], P[:, 1] - c[1]) - 0.0655, np.abs(P[:, 2] - c[2] - 0.014) - 0.010, 0.003), c - [0.08, 0.08, 0.02], c + [0.08, 0.08, 0.04], cotton((0.10, 0.45, 0.85)), tag="band")
    tip = NOSE(f)
    H.add(lambda P: geo.sphere(P, np.float32(tip), 0.0215), tip - 0.03, tip + 0.03, Mat((0.90, 0.02, 0.02), 0.22), tag="nose")
    return 2400


# ================================================================ who they are
GREY, WHITEH = (.62, .62, .63), (.90, .90, .89)
L1, L2, M1, M2, D1, D2 = (.95, .77, .66), (.90, .69, .56), (.80, .58, .43), (.70, .48, .33), (.52, .33, .22), (.38, .24, .16)
BLACK, BROWN, DARKB, BLOND, RED = (.06, .045, .04), (.26, .15, .08), (.14, .085, .05), (.84, .62, .30), (.62, .24, .07)
MANL, WOML, BOYL, GIRLL = dict(lash=0.25, lips=0.55, brow_w=0.0062, brow_arch=0.0085, brow_tilt=-0.10), dict(heads.GIRL, lips=0.85), dict(heads.BOY), dict(heads.GIRL)
OLD = dict(age=0.9, cheek=0.8)


def P(kind, name, hair, skin, haircol, iris=(.26, .16, .09), shape=None, look=None, top=(tee, {}), low=(trousers, {}), shoe=(.90, .89, .86), dyes=((.85, .20, .16), (.20, .32, .52)), extra=(), hat=None, hatdye=None, hide=0, beard=None, hatface=False, strands=None, size=1.0, tail=False, shoes="sneaker",
      vary=(1, 1), belly=0.0, role="town"):
    base = dict(child={}, man=F_.MAN, woman=F_.WOMAN)[kind]
    lk = dict(child=BOYL, man=MANL, woman=WOML)[kind] if look is None else look
    return dict(kind=kind, name=name, hair=hair, tints=(skin, haircol, iris, dyes[0]), shape=dict(base, **(shape or {})), look=dict(lk), top=top, low=low, shoe=shoe, dyes=dyes, extra=extra, hat=hat, hatdye=hatdye, hide=hide, beard=beard, hatface=hatface, strands=strands, size=size, shoes=shoes, vary=vary,
                belly=belly, role=role)


def glasses(H, f):
    Pe.specs(H, f, r=0.0300, rim=Mat((0.12, 0.10, 0.12), 0.3))
    return 1300


def sunnies(H, f):
    Pe.shades(H, c=(0, -0.1600, f["eyes"][0][2] + 0.002), tilt=-4)
    return 1400


stubble = lambda h, rig, f: Pe.beard(h, rig, f, length=0.026)  # noqa: E731
tash = lambda h, rig, f: Pe.moustache(h, f, 0.050, width=0.0135) or 900  # noqa: E731
SHORTY = dict(shape=dict(jaw=0.95))
TOWN = {
    # children
    "lotte": P("child", "Lotte", heads.plaits, L1, BLOND, (.20, .42, .62), look=dict(GIRLL, freckles=1, seed=31), top=(dress, dict(what="flowers")), low=None, dyes=((.92, .36, .50), (.3, .3, .5)), shoe=(.86, .16, .20)),
    "sem": P("child", "Sem", heads.afro, D1, BLACK, look=dict(BOYL, lash=0.6, lips=0.6, seed=32), top=(tee, dict(what="star")), low=(shorts, {}), dyes=((.10, .48, .78), (.88, .52, .12)), shoe=(.95, .75, .15)),
    "emma": P("child", "Emma", heads.ponytail, L2, BROWN, (.24, .40, .24), look=dict(GIRLL, seed=33), top=(hoodie, {}), low=(trousers, {}), dyes=((.52, .32, .72), (.22, .34, .55)), shoe=(.92, .40, .60)),
    "daan": P("child", "Daan", heads.short, L1, RED, (.25, .45, .35), look=dict(BOYL, freckles=1, seed=34), top=(sweater, dict(what="stripes")), low=(trousers, dict(kind="chino")), dyes=((.14, .42, .30), (.45, .34, .22)), hat=glasses, hatface=True),
    "mila": P("child", "Mila", heads.bob, M1, BLACK, look=dict(GIRLL, seed=35), top=(tee, dict(what="sun")), low=(skirt, {}), dyes=((.98, .76, .18), (.16, .48, .66)), shoe=(.95, .95, .93)),
    "bram": P("child", "Bram", heads.buzz, M2, DARKB, look=dict(BOYL, seed=36), top=(tee, dict(what="club")), low=(shorts, {}), dyes=((.9, .9, .9), (.07, .07, .08)), extra=((scarf, dict(hang=False)),), shoe=(.10, .10, .12), vary=(0, 0), role="fan"),
    "zoey": P("child", "Zoey", heads.wavy, D2, BLACK, look=dict(GIRLL, lips=0.9, seed=37), top=(jacket, dict(what="puffer")), low=(trousers, dict(kind="slim")), dyes=((.96, .56, .10), (.30, .22, .44)), shoe=(.95, .95, .93)),
    # women
    "sofie": P("woman", "Sofie", heads.wavy, L2, BROWN, (.30, .42, .26), look=dict(WOML, seed=41), top=(sweater, dict(what="yoke")), low=(trousers, {}), dyes=((.10, .52, .54), (.24, .36, .58))),
    "amira": P("woman", "Amira", heads.bob, M1, BLACK, look=dict(WOML, seed=42, lips=1.0), top=(coat, {}), low=(trousers, dict(kind="slim")), dyes=((.82, .30, .22), (.12, .13, .18)), shoe=(.30, .18, .12)),
    "roos": P("woman", "Roos", heads.ponytail, L1, BLOND, (.22, .44, .62), look=dict(WOML, seed=43, freckles=1), top=(runner, {}), low=(trousers, dict(kind="slim")), dyes=((.95, .32, .52), (.13, .14, .22)), shoe=(.98, .80, .15), role="jog"),
    "oma": P("woman", "Oma Riet", heads.bob, L1, WHITEH, (.34, .46, .56), shape=OLD, look=dict(WOML, seed=44, lash=0.4), top=(cardigan, {}), low=(skirt, dict(hem=0.36, grow=0.003, under=0.022, belt=False)), dyes=((.52, .40, .70), (.36, .38, .48)), hat=glasses, hatface=True, shoe=(.32, .22, .18)),
    "yara": P("woman", "Yara", heads.afro, D1, BLACK, look=dict(WOML, seed=45, lips=1.0), top=(dress, dict(what="sun", sleeve="short")), low=None, dyes=((.98, .70, .14), (.3, .3, .5)), shoe=(.95, .94, .90)),
    "eva": P("woman", "Eva", heads.wavy, L2, RED, (.26, .46, .34), look=dict(WOML, seed=46, freckles=1), top=(dress, dict(what="flowers")), low=None, dyes=((.16, .46, .76), (.3, .3, .5)), hat=straw, hide=1, shoe=(.90, .80, .62)),
    "bakker": P("woman", "Bakkerin", heads.short, L1, BROWN, shape=dict(cheek=0.8), look=dict(WOML, seed=47), top=(apron, dict(what="")), low=(trousers, dict(kind="chino")), dyes=((.40, .62, .80), (.24, .26, .34)), hat=toque, hide=1, vary=(0, 0), role="baker"),
    "noa": P("woman", "Noa", heads.short, M1, DARKB, look=dict(WOML, seed=48), top=(tee, dict(what="bolt")), low=(shorts, {}), dyes=((.13, .64, .52), (.20, .24, .34)), hat=bikehelmet, hide=2, hatdye=((.95, .30, .20), (.1, .1, .1)), role="bike"),
    "fien": P("woman", "Fien", heads.ponytail, M2, BLACK, look=dict(WOML, seed=49), top=(tee, dict(what="club")), low=(trousers, {}), dyes=((.9, .9, .9), (.16, .20, .30)), extra=((scarf, {}),), vary=(0, 0), role="fan"),
    # men
    "tom": P("man", "Tom", heads.short, L2, BROWN, look=dict(MANL, seed=51), top=(shirt, dict(what="check")), low=(trousers, {}), dyes=((.74, .16, .14), (.20, .32, .54)), beard=stubble, shoe=(.46, .30, .18)),
    "karim": P("man", "Karim", heads.curly, M1, BLACK, look=dict(MANL, seed=52, brow_w=0.0072), top=(jacket, dict(what="sport")), low=(trousers, {}), dyes=((.12, .36, .70), (.16, .18, .24))),
    "opa": P("man", "Opa Jan", None, L1, WHITEH, (.34, .46, .56), shape=dict(OLD, nose=1.1), look=dict(MANL, seed=53, brow_w=0.0074, brow_z=0.2665), top=(cardigan, {}), low=(trousers, dict(kind="chino")), dyes=((.30, .42, .30), (.42, .34, .26)), hat=flatcap, beard=tash, shoe=(.28, .17, .10)),
    "post": P("man", "Postbode", heads.short, M2, DARKB, look=dict(MANL, seed=54), top=(jacket, dict(what="post")), low=(trousers, dict(kind="chino")), dyes=((.12, .30, .68), (.12, .16, .30)), hat=postcap, hide=1, hatdye=((.12, .30, .68), (.92, .35, .08)), vary=(0, 0), role="post"),
    "bouw": P("man", "Bouwvakker", heads.buzz, L2, BROWN, look=dict(MANL, seed=55), top=(vest, {}), low=(trousers, dict(kind="work")), dyes=((.92, .45, .10), (.16, .22, .36)), hat=helmet, hide=2, beard=stubble, shoe=(.72, .46, .18), vary=(1, 0), role="build"),
    "luuk": P("man", "Luuk", heads.spiky, L1, BLOND, (.22, .44, .62), look=dict(MANL, seed=56), top=(runner, {}), low=(shorts, {}), dyes=((.98, .48, .10), (.13, .14, .22)), shoe=(.30, .80, .40), role="jog"),
    "henk": P("man", "Henk", heads.buzz, L2, GREY, look=dict(MANL, seed=57), shape=dict(cheek=0.8), top=(tee, dict(what="club")), low=(trousers, {}), dyes=((.9, .9, .9), (.18, .26, .42)), extra=((scarf, {}),), beard=tash, vary=(0, 0), belly=0.030, role="fan"),
    "toer": P("man", "Toerist", heads.short, L1, GREY, look=dict(MANL, seed=58), top=(shirt, dict(what="flowers", sleeve="short")), low=(shorts, {}), dyes=((.10, .56, .72), (.80, .70, .50)), hat=straw, hide=1, belly=0.026, shoe=(.62, .44, .28), role="photo"),
    "jay": P("man", "Jay", heads.afro, D2, BLACK, look=dict(MANL, seed=59, lips=0.6), top=(hoodie, {}), low=(trousers, {}), dyes=((.98, .76, .16), (.15, .17, .24)), shoe=(.95, .95, .93)),
    "cowboy": P("man", "Cowboy", heads.short, L2, BROWN, look=dict(MANL, seed=61), top=(shirt, dict(what="check")), low=(trousers, {}), dyes=((.20, .40, .62), (.20, .28, .44)), extra=((scarf, dict(rgbs=((.78, .12, .10), (.86, .18, .14)), hang=False)),), hat=cowboy, hide=1, beard=stubble, shoes="boots", shoe=(.42, .24, .12), role="west"),
    "sheriff": P("man", "Sheriff", heads.short, M1, GREY, look=dict(MANL, seed=62), top=(coat, dict(hem=-0.14)), low=(trousers, dict(kind="chino")), dyes=((.46, .30, .18), (.24, .20, .18)), hat=cowboy, hide=1, beard=tash, belly=0.018, shoes="boots", shoe=(.24, .14, .08), vary=(0, 0), role="west"),
    "dame": P("woman", "Dame", heads.wavy, L2, DARKB, look=dict(WOML, seed=63), top=(dress, dict(what="flowers", hem=0.13, sleeve="long")), low=None, dyes=((.56, .22, .36), (.3, .3, .5)), hat=straw, hide=1, shoe=(.30, .18, .12), role="west"),
    "boer": P("man", "Boer", heads.short, L1, RED, look=dict(MANL, seed=64, freckles=1), top=(dungarees, {}), low=(trousers, {}), dyes=((.80, .20, .14), (.22, .34, .56)), hat=straw, hide=1, beard=stubble, belly=0.022, shoes="boots", shoe=(.16, .34, .20), role="farm"),
    "piet": P("man", "Piet", heads.short, D1, GREY, look=dict(MANL, seed=60), top=(coat, dict(hem=-0.16)), low=(trousers, dict(kind="chino")), dyes=((.25, .30, .44), (.20, .20, .24)), extra=((scarf, dict(rgbs=((.70, .14, .12), (.88, .80, .62)))),), hat=glasses, hatface=True, beard=stubble, shoe=(.22, .14, .10)),
    # Christmas. Always at the end: the table for the game counts on the places.
    "kerstman": P("man", "De Kerstman", heads.wavy, L1, (.97, .97, .97), (.20, .42, .66), shape=dict(OLD, cheek=1.25, nose=1.12), look=dict(MANL, seed=71, brow_w=0.0090), top=(kerstjas, {}), low=(trousers, dict(kind="chino")), dyes=((.74, .018, .022), (.62, .014, .018)), hat=kerstbril, hatface=True, hide=1, hatdye=((.74, .018, .022), (.9, .9, .9)), beard=kerstbaard, belly=0.052, shoes="boots", shoe=(.05, .045, .045), vary=(0, 0), size=1.08, role="kerst"),
    "elfpip": P("child", "Elf Pip", heads.short, L1, RED, (.18, .50, .30), look=dict(BOYL, freckles=1, seed=72), shape=dict(ear=1.35), top=(punten, {}), low=(trousers, dict(kind="slim")), dyes=((.05, .42, .12), (.80, .05, .04)), hat=elfmuts, hide=1, hatdye=((.05, .42, .12), (.80, .05, .04)), shoes="boots", shoe=(.80, .08, .05), vary=(0, 0), size=0.92, role="kerst"),
    "elfsaar": P("child", "Elf Saar", heads.plaits, D1, BLACK, look=dict(GIRLL, seed=73), shape=dict(ear=1.35), top=(punten, {}), low=(trousers, dict(kind="slim")), dyes=((.76, .05, .05), (.05, .42, .12)), hat=elfmuts, hide=1, hatdye=((.76, .05, .05), (.05, .42, .12)), shoes="boots", shoe=(.06, .36, .12), vary=(0, 0), size=0.92, role="kerst"),
    "elfjip": P("child", "Elf Jip", heads.curly, M1, BLOND, (.24, .40, .24), look=dict(BOYL, seed=74), shape=dict(ear=1.35), top=(punten, {}), low=(trousers, dict(kind="slim")), dyes=((.10, .30, .72), (.95, .70, .12)), hat=elfmuts, hide=1, hatdye=((.10, .30, .72), (.95, .70, .12)), shoes="boots", shoe=(.92, .62, .10), vary=(0, 0), size=0.92, role="kerst"),
    # The circus that comes through the old town.
    "directeur": P("man", "De circusdirecteur", heads.short, M1, DARKB, look=dict(MANL, seed=75), top=(coat, dict(hem=-0.17)), low=(trousers, dict(kind="chino")), dyes=((.78, .03, .04), (.93, .92, .88)), hat=hogehoed, hide=1, beard=stubble, belly=0.030, shoes="boots", shoe=(.05, .045, .045), vary=(0, 0), size=1.06, role="kerst"),
    "clown": P("man", "Clown Pepijn", heads.afro, L1, (.95, .32, .04), (.18, .42, .66), shape=dict(cheek=1.2), look=dict(MANL, seed=76, lips=1.0), top=(sweater, dict(what="stripes")), low=(trousers, {}), dyes=((.93, .10, .12), (.10, .42, .86)), hat=clownneus, hatface=True, shoe=(.96, .74, .06), vary=(0, 0), role="kerst"),
    "clownin": P("woman", "Clown Pien", heads.curly, M1, (.10, .62, .90), (.24, .50, .24), look=dict(WOML, seed=77), top=(shirt, dict(what="flowers")), low=(trousers, {}), dyes=((.98, .72, .08), (.86, .12, .46)), hat=clownneus, hatface=True, shoe=(.16, .62, .24), vary=(0, 0), role="kerst"),
}


# ---------------------------------------------------------------- what they hold
def held(T, what):
    """In the right hand, on the bone of the hand. In its hanging frame: -z along the fingers, -y to the front, x away from the body."""
    from gear import cyl
    r, K = T.R, T.k * (1 if adult(T) else 1.0)
    wr, F = r.J["wrist_r"], r.F["hand_r"]
    s = r.r["hand"]
    grip = np.array([0.020, -0.010, -0.082]) * s

    def at(p):
        return wr + F @ (np.asarray(p, float) * s + grip)
    X = T.F
    X.W = "hand_r"
    if what == "phone":
        c = at((0.012, -0.012, -0.020))

        def scr(P, N, o):
            q = (P - np.float32(c)) @ np.float32(F)
            on = (np.abs(q[:, 1]) < 0.030 * s) & (np.abs(q[:, 2]) < 0.062 * s) & (q[:, 0] > 0.0)
            dab(o, on, (0.55, 0.78, 0.98), region=None, rough=0.1)
        X.box(c, (0.0050 * s, 0.036 * s, 0.070 * s), 0.004 * s, Mat((0.06, 0.06, 0.08), 0.25, detail=scr), R=F, tag="phone")
    elif what == "camera":
        c = at((0.020, -0.050, 0.0))
        d = Mat((0.09, 0.09, 0.10), 0.5)
        X.box(c, (0.030 * s, 0.062 * s, 0.042 * s), 0.008 * s, d, R=F, tag="camera")
        cyl(X, c, c + F @ np.array([-0.075 * s, 0, 0]), 0.030 * s, 0.031 * s, d.but(rgb=(0.15, 0.15, 0.17)), tag="lens")
    elif what == "ice":
        up = F @ unit((0.1, -1.0, 0.15))                          # the thumb side is up when the arm is bent
        a = at((0, 0.016, 0))
        waf = Mat((0.86, 0.60, 0.28), 0.8, bump=lambda P: (0.0012 * np.abs(np.sin(P[:, 2] * 420) * np.sin(P[:, 0] * 420))).astype(np.float32))
        X.cap(a - up * 0.050 * s, a + up * 0.060 * s, 0.006 * s, 0.027 * s, waf, tag="cone")
        X.add(lambda P: geo.sphere(P, np.float32(a + up * 0.078 * s), 0.034 * s) - 0.002 * NOISE(P * np.float32(70)), a + up * 0.078 * s - 0.05, a + up * 0.078 * s + 0.05, Mat((0.98, 0.72, 0.78), 0.45), tag="scoop", k=0.002)
        X.add(lambda P: geo.sphere(P, np.float32(a + up * 0.122 * s), 0.029 * s) - 0.002 * NOISE(P * np.float32(70)), a + up * 0.122 * s - 0.05, a + up * 0.122 * s + 0.05, Mat((0.98, 0.94, 0.80), 0.45), tag="scoop", k=0.002)
    elif what == "cup":
        F2, w2 = r.F["hand_l"], r.J["wrist_l"]
        X.W = "hand_l"
        a = w2 + F2 @ (np.array([-0.020, -0.010, -0.082]) * s)
        up = F2 @ np.array([0.0, -1.0, 0.0])
        cyl(X, a - up * 0.050 * s, a + up * 0.052 * s, 0.026 * s, 0.034 * s, Mat((0.95, 0.94, 0.90), 0.45, detail=lambda P, N, o: line(o, (P - np.float32(a)) @ np.float32(up), 0.018 * s, (0.72, 0.20, 0.14), region=None)), tag="cup")
        cyl(X, a + up * 0.052 * s, a + up * 0.058 * s, 0.036 * s, 0.035 * s, Mat((0.30, 0.18, 0.10), 0.5), tag="lid")
    elif what == "bag":
        a = at((0.0, 0.0, -0.030))
        c = a + np.array([0, 0, -0.0]) + F @ np.array([0, 0, -0.20 * s])
        X.box(c, (0.045 * s, 0.115 * s, 0.135 * s), 0.008 * s, Mat((0.90, 0.72, 0.46), 0.85, grain=0.05, detail=lambda P, N, o: dab(o, np.linalg.norm(P - np.float32(c), axis=1) < 0.075 * s, (0.80, 0.18, 0.16), region=None)), R=F, tag="bag")
        X.tube([a + F @ (np.array([0, y, z]) * s) for y, z in ((-0.055, -0.075), (-0.050, 0.010), (0.050, 0.010), (0.055, -0.075))], 0.0045 * s, Mat((0.75, 0.56, 0.32), 0.8), tag="string")
    elif what == "hoop":
        # A stick with a great ring for soap bubbles: it stands up out of his fist, and the ring goes flat through the air when he sweeps.
        up = F @ unit((0.06, -1.0, 0.12))
        a = at((0, 0.010, 0))
        side = unit(np.cross(up, F @ np.array([1.0, 0, 0])))
        m = a + up * 0.60
        X.cap(a - up * 0.10, a + up * 0.42, 0.0085, 0.0075, Mat((0.98, 0.80, 0.16), 0.35), tag="stick")
        X.tube([m + (up * math.cos(q) + side * math.sin(q)) * 0.175 for q in np.linspace(0, 2 * math.pi, 29)], 0.0085, Mat((0.92, 0.16, 0.42), 0.35), tag="ring")
    elif what == "brolly":
        # Open, straight up from the hand when the arm is bent. Eight panels in two colours that everybody has of his own (Vary).
        up = F @ unit((0.06, -1.0, 0.12))
        a = at((0, 0.010, 0))
        side = unit(np.cross(up, F @ np.array([1.0, 0, 0])))
        out_ = np.cross(side, up)
        W, H = (0.50, 0.19) if adult(T) else (0.40, 0.155)
        rise = 0.86 if adult(T) else 0.68
        top, Rr = a + up * rise, (W * W + H * H) / (2 * H)
        c0 = top - up * Rr

        def polar(P):
            q = P - np.float32(c0)
            return q @ np.float32(up), np.arctan2(q @ np.float32(side), q @ np.float32(out_)), np.linalg.norm(q, axis=1)

        def dome(P):
            h, w, d = polar(P)
            sag = 0.020 * np.abs(np.cos(4 * w)) + 0.012 * np.clip((Rr - h) / H, 0, 1) * np.abs(np.cos(4 * w))        # tight over the ribs, hollow between them
            shell = np.abs(d + sag - Rr) - 0.0048
            return np.maximum(shell, (Rr - H + 0.030 * (1 - np.abs(np.cos(4 * w)))) - h).astype(np.float32)

        def panels(P, N, o):
            h, w, d = polar(P)
            k = np.floor((w / np.pi + 1) * 4 + 0.5).astype(int) % 2
            inside = d < Rr - 0.018 * np.abs(np.cos(4 * w)) - 0.001
            dab(o, k == 0, (0.80, 0.80, 0.80), region="A")
            dab(o, k == 1, (0.80, 0.80, 0.80), region="B")
            dab(o, inside, None, rough=0.9)
        X.add(dome, top - W * 1.15, top + W * 1.15, Mat((0.80, 0.80, 0.80), 0.42, detail=panels), tag="canopy")
        steel = Mat((0.62, 0.64, 0.68), 0.35)
        cyl(X, a + up * 0.05 * s, top - up * 0.004, 0.0062, 0.0062, steel, tag="shaft")
        cyl(X, top - up * 0.010, top + up * 0.045, 0.0075, 0.0050, steel, tag="tip")
        X.cap(a - up * 0.075 * s, a + up * 0.060 * s, 0.0135 * s, 0.0125 * s, Mat((0.24, 0.12, 0.06), 0.5), tag="handle")
    elif what == "guitar":
        guitar(T)
    X.W = None


def guitar(T):
    """On the bone of his chest, where straat.py has his two hands: box, hole, neck, head and six strings."""
    import more  # noqa: F401  (first: straat needs it)
    import straat
    r, X = T.R, T.F
    k = r.reach * straat.SIZE
    a, b, c = straat.axes()
    M = np.float32(np.stack([a, b, c], 1))
    o = np.float32(r.J["chest"] + straat.GUITAR * r.reach)
    X.W = "chest"
    loc = lambda P: (P - o) @ M / np.float32(k)  # noqa: E731
    out = lambda u, v, w: o + M @ np.float32([u, v, w]) * k  # noqa: E731

    def flat(q):
        """The outline of the box, seen from the front."""
        low, top = np.hypot(q[:, 0] + 0.062, q[:, 1]) - 0.142, np.hypot(q[:, 0] - 0.112, q[:, 1]) - 0.108
        return smin(low, top, 0.030)

    def body(P):
        q = loc(P)
        d, w = flat(q) + 0.010, np.abs(q[:, 2]) - 0.034
        return (np.minimum(np.maximum(d, w), 0) + np.hypot(np.maximum(d, 0), np.maximum(w, 0)) - 0.010).astype(np.float32) * np.float32(k)

    def paint_(P, N, u_):
        q = loc(P)
        e, h = flat(q), np.hypot(q[:, 0] - 0.050, q[:, 1])
        front = q[:, 2] > 0.030
        dab(u_, ~front, (0.42, 0.17, 0.06), region=None)
        dab(u_, front & (e > -0.010), (0.93, 0.86, 0.70), region=None)
        dab(u_, front & (h < 0.050), (0.60, 0.20, 0.08), region=None)
        dab(u_, front & (h < 0.043), (0.04, 0.02, 0.01), region=None, rough=0.9)
        dab(u_, front & (np.abs(q[:, 0] + 0.085) < 0.009) & (np.abs(q[:, 1]) < 0.052), (0.10, 0.05, 0.03), region=None)
        s_ = front & (np.abs(((q[:, 1] / 0.0062) + 0.5) % 1.0 - 0.5) < 0.10) & (np.abs(q[:, 1]) < 0.0186) & (q[:, 0] > -0.085)
        dab(u_, s_, (0.92, 0.92, 0.88), region=None)
    X.add(body, o - 0.33 * k, o + 0.33 * k, Mat((0.90, 0.56, 0.20), 0.28, grain=0.05, detail=paint_), tag="box")

    def frets(P, N, u_):
        q = loc(P)
        dab(u_, q[:, 2] > 0.036, (0.09, 0.05, 0.03), region=None)
        dab(u_, (q[:, 2] > 0.036) & (np.abs((q[:, 0] / 0.021) % 1.0 - 0.5) < 0.06), (0.80, 0.78, 0.70), region=None)
        dab(u_, (q[:, 2] > 0.036) & (np.abs(((q[:, 1] / 0.0062) + 0.5) % 1.0 - 0.5) < 0.10) & (np.abs(q[:, 1]) < 0.0186), (0.92, 0.92, 0.88), region=None)
    X.box(out(0.315, 0, 0.032), np.array([0.150, 0.0225, 0.0115]) * k, 0.007 * k, Mat((0.42, 0.17, 0.06), 0.4, detail=frets), R=M, tag="neck")
    X.box(out(0.500, 0, 0.024), np.array([0.046, 0.0330, 0.0100]) * k, 0.006 * k, Mat((0.30, 0.10, 0.04), 0.35), R=M, tag="neck")
    for i in range(3):
        for s_ in (-1, 1):
            u = 0.472 + 0.027 * i
            X.cap(out(u, s_ * 0.030, 0.024), out(u, s_ * 0.050, 0.024), 0.0062 * k, 0.0085 * k, Mat((0.93, 0.90, 0.82), 0.3), tag="pegs")


# ---------------------------------------------------------------- what they put on when it is cold
def winter(T, A, what):
    """wol: a knitted hat with a pompom, ear flaps and a thick scarf; das: only the scarf, for whoever has a hat of his own. The hair above the rim goes in under the hat
    by the material (HideHair 1), as it does with the hats of the hero."""
    r, K = T.R, T.k
    s = {"child": 1.0, "man": 1.40, "woman": 1.18}[r.kind]
    if what == "wol":
        H = hats.Hatter(A, r, Skull(F_.face(**dict(child={}, man=F_.MAN, woman=F_.WOMAN)[r.kind])))
        kn = hats.knit()

        def kd(P, N, o):
            o["rgb"] *= (0.80 + 190 * kn(P))[:, None]
            a = np.arctan2(P[:, 0], -(P[:, 1] + 0.016))
            q = hats.rimz(P, 0.262)                          # two lines and a row of little diamonds between them
            line(o, q - 0.0700, 0.0045, (1, 1, 1), region="B")
            line(o, q - 0.1180, 0.0045, (1, 1, 1), region="B")
            u = (a / (2 * math.pi) * 12) % 1.0 - 0.5
            d = np.abs(u) * 2 * math.pi / 12 * 0.115 + np.abs(q - 0.0940)
            dab(o, d < 0.0135, (1, 1, 1), region="B")
        wool = Mat((1, 1, 1), 0.92, 0.0, "A", detail=H.det(kd), grain=0.06, wash=1.2)
        dome = hats.ell((0, -0.016, 0.268), (0.1290, 0.1560, 0.1500))
        H.add(lambda P: smax(dome(P) - 0.0016 * NOISE(P * np.float32(26)), -hats.rimz(P, 0.264), 0.006), (-0.14, -0.19, 0.21), (0.14, 0.155, 0.43), wool, bump=kn, tag="dome")
        rib = lambda P: (0.0018 * np.abs(np.sin(np.arctan2(P[:, 0], -(P[:, 1] + 0.016)) * 26))).astype(np.float32)  # noqa: E731
        edge = Mat((0.97, 0.97, 0.97), 0.92, 0.0, "B", detail=H.det(lambda P, N, o: o["rgb"].__imul__((0.80 + 120 * rib(P))[:, None])), grain=0.05)
        H.add(lambda P: smax(dome(P) - 0.0090, np.abs(hats.rimz(P, 0.264) - 0.0165) - 0.0195, 0.013) - rib(P), (-0.15, -0.195, 0.19), (0.15, 0.16, 0.36), edge, tag="fold")
        fl = lambda P: 0.0050 * NOISE(P * np.float32(95)) + 0.0035 * NOISE(P * np.float32(170))  # noqa: E731
        H.add(lambda P: geo.sphere(P, np.float32([0, -0.012, 0.446]), 0.0350) - fl(P), (-0.05, -0.062, 0.40), (0.05, 0.04, 0.50),
              Mat((1, 1, 1), 0.95, 0.0, "B", detail=H.det(lambda P, N, o: o["rgb"].__imul__((0.86 + 45 * fl(P))[:, None])), grain=0.08), tag="pom")
        H.done(0.0030, 1500)

    def det(P, N, o):
        a = np.arctan2(P[:, 0], -P[:, 1])
        k = ((np.where(P[:, 2] > T.zn - 0.05 * K * s, a * 2.5, P[:, 2] / (0.036 * K * s) * math.pi)) % (2 * math.pi)) < math.pi
        dab(o, k, (1, 1, 1), region="B")
    m = Mat((1, 1, 1), 0.94, 0.0, "A", detail=det, grain=0.08, bump=lambda P: (0.0012 * np.sin(P[:, 2] * 700 + P[:, 0] * 400) * np.sin(P[:, 0] * 520 + P[:, 1] * 520)).astype(np.float32))
    n = T.zn
    T.F.ring((0, -0.004 * K, n + 0.004 * K), 0.071 * K * s, 0.0235 * K * s, m, R=rx(14), sy=1.08, tag="scarf")
    y = lambda z: T.front(z, 0.026 * K) - 0.010 * K  # noqa: E731
    for x, low, w in ((0.028, 0.20, 0.026), (0.002, 0.15, 0.024)):
        zs = np.linspace(n - 0.02 * K, n - low * K * s, 7)
        T.F.ribbon([(x * K * s, y(z) - (0.006 * K if low > 0.18 else 0), z) for z in zs], [w * K * s] * 7, 0.0085 * K, (0, -1.0, 0.1), m, tag="scarf", W="chest")


PROPS = [(k, w) for k in ("man", "woman", "child") for w in ("phone", "ice")] + [("man", "camera"), ("man", "cup"), ("woman", "cup"), ("woman", "bag"), ("man", "bag"), ("woman", "camera"), ("man", "brolly"), ("woman", "brolly"), ("child", "brolly")] + [(k, w) for k in ("man", "woman", "child") for w in ("wol", "das")] + [("man", "guitar"), ("woman", "hoop")]


def shoes(T, p, A):
    K, c = T.k, p["shoe"]
    if p["shoes"] == "boots":
        O.boots(T, "C", shaft=0.05)
    else:
        m = Mat(c, 0.55, grain=0.03, wash=1.2, detail=lambda P, N, o: [stitch(o, np.where(np.abs(N[:, 0]) > 0.3, P[:, 1] - T.J["ankle_l"][1] + q * K + 0.6 * P[:, 2], 1), P[:, 2], (1, 1, 1), width=0.0022 * K, pitch=0.002, k=0.5) for q in (0.030, 0.044)] and None)
        T.shoes(m, Mat((0.94, 0.93, 0.90), 0.62, grain=0.03, wash=1.2), grow=0.003, sole_h=0.028, chunk=0.006 * K, lift=0.003, cap=None, lace=Mat((0.97, 0.97, 0.95), 0.85), trim=m.but(detail=None))


def make(n, out, size, lods):
    import asset
    import paint
    p = TOWN[n]
    r, B = rig(p["kind"])
    K = r.k
    A = asset.Asset("town_" + n, r, size(1024))
    Pe.headed(A, r, dict(p, hairvox=0.0030, hatdone=p["hat"] in (postcap,), strands=dict(dict(per=2, longer=(0.0, 0.12)), **(p["strands"] or {})), hatdye=p["hatdye"] or p["dyes"]))
    A.dye = [None, None, p["shoe"], p["tints"][0]]
    T = Tailor(r, belly=p["belly"])
    legs = False
    if p["low"]:
        legs = p["low"][0](T, **p["low"][1])
        A.sculpt(T.field(), 0.0040 * K, 2200, density=0.9)
    fn, kw = p["top"]
    arms = fn(T, **kw)
    for f, k2 in p["extra"]:
        f(T, **k2)
    A.sculpt(T.field(), 0.0036 * K, 6200 if fn not in (dress, coat, apron, kerstjas, punten) else 7600)
    shoes(T, p, A)
    if legs or not p["low"]:
        socks(T)
    A.sculpt(T.field(), 0.0030 * K, 1900)
    bare(T, A, B, arms, legs or not p["low"], long_=not p["low"] or p["low"][0] is skirt)
    A.shade = paint.Shade([q["field"] for q in A.pieces if q["field"]], voxel=0.010)
    A.build()
    if p["hide"]:
        m = A.mesh
        V, w = hats.tuck(m["V"], m["flag"], r, p["hide"])
        m["V"] = V
        m["W"] = m["W"] * (1 - w[:, None])
        m["W"][:, BI["head"]] += w
        m["flag"] = np.zeros_like(m["flag"])
        Pe.tuckstrands(A, r, p["hide"])
    A.write(out, lods, dict(full=p["name"], hide=0, kind=p["kind"], role=p["role"], size=p["size"], tints=[*p["dyes"], (.5,) * 3, p["tints"][0]], hairtint=p["tints"][1], vary=p["vary"]))
    print(f"HERO {n}: {A.tris()} triangles", flush=True)


def makeprop(n, out, size, lods):
    import asset
    import paint
    kind, what = n.split("-")
    r, B = rig(kind)
    A = asset.Asset("hold_" + n, r, size(256))
    big, warm, wood = what == "brolly", what in ("wol", "das"), what == "guitar"
    dyes = ((.90, .16, .12), (.98, .92, .84)) if big or warm else ((.5,) * 3,) * 2
    if warm or wood:
        A = asset.Asset("hold_" + n, r, size(512))
    A.dye = [*dyes, (.5,) * 3, (.5,) * 3]
    T = Tailor(r)
    if warm:
        winter(T, A, what)
    else:
        held(T, what)
    A.sculpt(T.F, (0.0052 if big else 0.0034 if warm or wood else 0.0022) * T.k, 2400 if wood else 1700 if big or warm else 900)
    A.shade = paint.Shade([q["field"] for q in A.pieces if q["field"]], voxel=0.012 if big else 0.006)
    A.build().write(out, (0.4,) if lods else (), dict(kind=kind, what=what, tints=[*dyes, (.5,) * 3, (.5,) * 3], hide=0, **(dict(vary=(1, 1)) if big or warm else {})))


def main(out, root):
    """The movements of the three skeletons, and the table for the game."""
    import asset
    import clips as C
    import more
    import table
    man = dict(parts=[], clips={}, rows={}, head_bone=R.BI["head"])
    for kind in ("man", "woman", "child"):
        r, _ = rig(kind)
        M, info = C.bake(r, more.TOWN)
        M = C.tuck(M, r)
        e = C.write_exr(os.path.join(out, f"town_{kind}_bones.exr"), C.to_unreal(M))
        np.save(os.path.join(asset.work(out), f"town_{kind}_bones.npy"), M.astype(np.float32))
        for c in info:
            c.pop("marks", None)
            if c["over"] > 0.03:
                print(f"HERO   town {kind} {c['name']}: a hand or foot falls {c['over'] * 100:.1f} cm short", flush=True)
        man["clips"][kind], man["rows"][kind] = info, len(M)
        print(f"HERO town {kind}: {len(info)} clips, {len(M)} rows, off by {e:.2g}", flush=True)
    import gear
    names = ["town_" + n for n in TOWN] + [f"hold_{k}-{w}" for k, w in PROPS] + ["gear_" + n for n in gear.GEAR]
    for i in names:
        if not os.path.exists(os.path.join(out, i + ".json")):
            print("HERO   not there yet: " + i, flush=True)
            continue
        s = table.read(out, i)
        if s["kind"] == "gear":
            lo, hi = np.array(s["rest"]["min"]) - 0.02, np.array(s["rest"]["max"]) + 0.02
            s["kind"] = "man"
        else:
            M = np.load(os.path.join(out, "work", f"town_{s['kind']}_bones.npy"))
            lo, hi = table.moving(out, i, M[::3])
        man["parts"].append(dict(id=i.replace("-", "_"), file=i, kind=i.split("_")[0], rig=s["kind"], bones="town_" + s["kind"], tints=s["tints"], hairtint=s.get("hairtint"), vary=s.get("vary", (0, 0)), role=s.get("role", s.get("what")), neck=[round(float(x) * 100 * (-1 if a == 1 else 1), 2) for a, x in enumerate(rig(s["kind"])[0].J["neck"])] if i[:4] == "town" else None, glass=s["glass"], strands=s.get("strands", 0), lods=[x["mesh"] for x in s["lods"]],
                                 tris=s["tris"], low=table.unreal(lo, hi)[0], high=table.unreal(lo, hi)[1], size=s.get("size", 1.0)))
    with open(os.path.join(out, "town.json"), "w") as f:
        json.dump(man, f, indent=1)
    L = ["// Made by Tools/hero/town.py (blender -b --python Tools/hero/build.py). Do not edit by hand.\n// The people of the town: who there are, and the rows of their movements (the same for a man, a woman and a child but for the numbers).\n#pragma once\n#include \"CoreMinimal.h\"\n\nnamespace IslandTown\n{"]
    cam = table.camel
    L.append("enum class EDo : uint8 { " + ", ".join(cam(c["name"]) for c in man["clips"]["man"]) + ", Count };")
    L.append("enum class ERole : uint8 { Town, Fan, Jog, Baker, Bike, Post, Build, Photo, West, Farm, Kerst };")
    L.append("struct FRows { int16 First,Frames; bool Loop; float Speed; };                 // metres a second at size 1")
    L.append("static const FRows Rows[3][int(EDo::Count)]={")
    for kind in ("man", "woman", "child"):
        L.append("    {" + ",".join("{%d,%d,%s,%s}" % (c["first"], c["frames"], "true" if c["loop"] else "false", table.num(c["speed"] or 0)) for c in man["clips"][kind]) + "},")
    L.append("};\nstruct FPerson { const TCHAR* Mesh; uint8 Rig; ERole Role; float Tall; };       // Rig: 0 man, 1 woman, 2 child\nstatic const FPerson People[]={")
    rigs = dict(man=0, woman=1, child=2)
    for q in man["parts"]:
        if q["kind"] == "town":
            L.append(f'    {{TEXT("/Game/Generated/Hero/Meshes/SM_{q["id"]}.SM_{q["id"]}"),{rigs[q["rig"]]},ERole::{cam(q["role"])},{table.num(HEIGHT[q["rig"]])}}},')
    L.append("};\nenum class EHold : uint8 { Phone, Ice, Camera, Cup, Bag, Brolly, Wol, Das, Guitar, Hoop, Count };\nstruct FHold { const TCHAR* Mesh; uint8 Rig; EHold What; };\nstatic const FHold Holds[]={")
    for q in man["parts"]:
        if q["kind"] == "hold":
            L.append(f'    {{TEXT("/Game/Generated/Hero/Meshes/SM_{q["id"]}.SM_{q["id"]}"),{rigs[q["rig"]]},EHold::{cam(q["role"])}}},')
    L.append("};\nenum class EGear : uint8 { " + ", ".join(cam(q["role"]) for q in man["parts"] if q["kind"] == "gear") + ", Count };\nstatic const TCHAR* const Gear[]={")
    for q in man["parts"]:
        if q["kind"] == "gear":
            L.append(f'    TEXT("/Game/Generated/Hero/Meshes/SM_{q["id"]}.SM_{q["id"]}"),')
    L.append("};\nconstexpr float Bench=" + table.num(more.SITS) + ";             // the height of a seat, in metres\n}")
    with open(os.path.join(root, "Source", "Eiland", "IslandTownsfolk.inl"), "w", newline="\n") as f:
        f.write("\n".join(L) + "\n")
    print(f"HERO town: {len(man['parts'])} parts in the table", flush=True)
