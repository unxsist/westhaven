"""The hero's outfits (each a body without a head). Regions: A main colour, B second colour, C shoes, D skin.
Every outfit has something to see from behind: that is how he is looked at most."""
import math

import numpy as np

import body as B_
import geo
from geo import NOISE, capsule, ramp, rot, rx, ry, rz, smax, smin, unit
from paint import Mat, dab, lin
from rig import BI, NB, SIDES
from wear import (BOLT, BRASS, DARK, RUBBER, STAR5, STEEL, THREAD, WHITE, Tailor, badge, cotton, decal, denim, drape, elbowfolds, folds, kneefolds, line, plus, poly, ribs, stitch, text, weave)


def skin_mat(nails=True):
    def detail(P, N, o):
        # warmer knuckles, elbows and knees; everything else even
        o["rgb"] *= np.array([1.0, 0.985, 0.97], np.float32) + 0.02 * NOISE(P * np.float32(40))[:, None]
    return Mat((1, 1, 1), 0.55, 0.0, "D", detail=detail, grain=0.015, wash=0.8)


def hands(A, B, rig, mat, grow=0.0020, cut=0.0, dens=1.25, what="hand"):
    """Hands (or whole bare arms) from the skin."""
    for e, s in SIDES:
        reg = B_.region(B, rig, f"{what}_{e}", cut * rig.k)
        N = B_.quad_normals(reg["V"], reg["Q"])
        reach = (reg["V"] - rig.J["wrist_" + e]) @ unit(rig.J["wrist_" + e] - rig.J["elbow_" + e])
        g = grow * rig.k * ramp(reach, -0.02, 0.03)
        W = B_.hand_weights(reg, rig)
        A.skin(reg["V"] + N * g[:, None], reg["Q"], W, mat(e) if callable(mat) and not isinstance(mat, Mat) else mat, uv=reg["uv"], density=dens)


def bare_legs(A, B, rig, mat, cut=0.02, dens=1.0, foot=False, low=0.0, hem=None, top=None):
    """The skin of the legs. hem: how high above the knee the shorts end; above that the leg is slimmer, so it never comes through the cloth."""
    for e, s in SIDES:
        reg = B_.region(B, rig, "leg_" + e, cut * rig.k)
        # inside shorts the thighs keep clear of the slit between the legs
        v = reg["V"]
        hi = ramp(v[:, 2], rig.J["knee_" + e][2] + 0.05 * rig.k, rig.J["knee_" + e][2] + 0.11 * rig.k)
        x = s * smax(s * v[:, 0], np.full(len(v), 0.0105 * rig.k), 0.008 * rig.k)
        v = np.stack([v[:, 0] + (x - v[:, 0]) * hi, v[:, 1], v[:, 2]], 1)
        if hem is not None:
            kn, hp = rig.J["knee_" + e], rig.J["hip_" + e]
            ax = kn + (hp - kn) * ((v[:, 2:3] - kn[2]) / (hp[2] - kn[2]))
            f = 1 - 0.13 * ramp(v[:, 2], kn[2] + (hem + 0.004) * rig.k, kn[2] + (hem + 0.028) * rig.k)
            v[:, :2] = ax[:, :2] + (v[:, :2] - ax[:, :2]) * f[:, None]
        reg = dict(reg, V=v)
        if not foot:
            c = reg["V"][reg["Q"]].mean(1)
            sel = c[:, 2] > rig.J["ankle_" + e][2] + (low - 0.006) * rig.k
            if top is not None:                             # under a skirt there is no more leg than can be seen
                sel &= c[:, 2] < rig.J["knee_" + e][2] + top * rig.k
            reg = dict(reg, Q=reg["Q"][sel], uv=reg["uv"][sel])
            used = np.unique(reg["Q"])
            back = np.full(len(reg["V"]), -1)
            back[used] = np.arange(len(used))
            reg["V"], reg["Q"] = reg["V"][used], back[reg["Q"]]
        A.skin(reg["V"], reg["Q"], rig.weights(reg["V"]), mat, uv=reg["uv"], density=dens)


def sneakers(T, main=None, stripe=(0.98, 0.76, 0.12), sole=None, lace=None):
    """Fat trainers: a thick pale sole, a light upper, on both sides a panel in his own colour with a yellow stripe through it."""
    K, J = T.k, T.J
    chunk = 0.012 * K
    top = 0.036 * K
    pale = (0.93, 0.92, 0.89)

    def det(P, N, o):
        for e, s in SIDES:
            i = P[:, 0] * s > 0
            an, ball = J["ankle_" + e], J["ball_" + e]
            y, z = P[:, 1] - an[1], P[:, 2] - top
            side = i & (np.abs(N[:, 0]) > 0.22)
            # the panel: low at the toe, up to the ankle behind
            up = np.interp(y, [-0.125 * K, -0.085 * K, -0.030 * K, 0.010 * K, 0.060 * K], [0.006, 0.019, 0.029, 0.036, 0.026]) * K
            d = np.maximum(np.maximum(z - up, -(y + 0.106 * K)), y - 0.038 * K)
            on = side & (d < 0)
            dab(o, on, (1, 1, 1), region="C", rough=0.55)
            q = y + 0.034 * K + 0.85 * z                             # the stripe leans forward
            st = side & (d < -0.0008 * K) & (np.abs(q) < 0.0085 * K)
            dab(o, st, stripe, region=None, rough=0.45)
            st = side & (d < -0.0008 * K) & (np.abs(np.abs(q) - 0.0104 * K) < 0.0015 * K)
            dab(o, st, (0.96, 0.96, 0.94), region=None, rough=0.5)
            stitch(o, np.where(side, d - 0.0028 * K, 1.0), y + z, (0.62, 0.62, 0.62), k=0.7)
            heel = i & (y > 0.034 * K) & (np.abs(z - 0.018 * K) < 0.011 * K)
            dab(o, heel, (1, 1, 1), region="C", rough=0.55)
            o["rgb"][i] *= (1 - 0.30 * np.exp(-(z[i] / (0.0020 * K)) ** 2))[:, None]
    m = main or Mat(pale, 0.55, 0.0, None, detail=det, grain=0.03, wash=1.25)

    def tread(P, N, o):
        low = P[:, 2] < 0.0065 * K
        dab(o, low, (0.55, 0.55, 0.57), region=None, rough=0.8)
        o["rgb"] *= (1 - 0.22 * np.exp(-((P[:, 2] - 0.0175 * K) / (0.0016 * K)) ** 2))[:, None]
    T.shoes(m, sole or Mat((0.95, 0.94, 0.91), 0.62, grain=0.03, detail=tread, wash=1.2), grow=0.0092, sole_h=0.036, chunk=chunk, lift=0.006, cap=Mat((0.90, 0.89, 0.86), 0.55, grain=0.02), lace=lace or Mat((0.98, 0.98, 0.96), 0.85, grain=0.02), trim=Mat((0.80, 0.80, 0.80), 0.8, 0.0, "C"))


def zipper(T, z0, z1, grow, mat=STEEL, pull=True, width=0.0042, tape=(0.12, 0.12, 0.13)):
    K = T.k
    zs = np.linspace(z0, z1, 14)
    pts = np.array([[0, T.front(z, grow(z) if callable(grow) else grow) + 0.0012 * K, z] for z in zs])
    tp = Mat(tape, 0.85, grain=0.02)

    def teeth(P, N, o):
        i = np.abs(P[:, 0]) < 0.0026 * K
        t = np.sin(P[:, 2] * 2 * np.pi / (0.0046 * K)) * np.sign(P[:, 0] + 1e-9) > -0.2
        dab(o, i & t, (0.78, 0.79, 0.80), rough=0.3, metal=1.0)
    # the cloth under it shows the same tape: where a fold comes up through the band, the zip still runs on
    for q in T.F.parts:
        if q["mat"] is not None and q["mat"].region and not q["cut"] and q["hi"][2] > z0 and q["lo"][2] < z1:
            def under(P, N, o, old=q["mat"].detail):
                if old:
                    old(P, N, o)
                on = (np.abs(P[:, 0]) < width * K * 1.6) & (P[:, 2] > z0) & (P[:, 2] < z1) & (P[:, 1] < -0.02 * K) & (N[:, 1] < -0.1)
                dab(o, on, tape, rough=0.85, metal=0.0, region=None)
                i = on & (np.abs(P[:, 0]) < 0.0026 * K) & (np.sin(P[:, 2] * 2 * np.pi / (0.0046 * K)) * np.sign(P[:, 0] + 1e-9) > -0.2)
                dab(o, i, (0.78, 0.79, 0.80), rough=0.3, metal=1.0, region=None)
            q["mat"] = q["mat"].but(detail=under)
    T.F.ribbon(pts, width * K * 1.6, 0.0022 * K, (0, -1, 0), tp.but(detail=teeth), tag="zip", bias=0.0015,
               bump=lambda P: 0.0006 * (np.abs(P[:, 0]) < 0.0026 * K) * np.sin(P[:, 2] * 2 * np.pi / (0.0046 * K)))
    if pull:
        p = pts[-1] if z1 < T.J["neck"][2] - 0.03 * K else pts[-2]
        T.F.box(p + [0, -0.0030 * K, 0], (0.0042 * K, 0.0026 * K, 0.0055 * K), 0.0012 * K, mat, tag="pull")
        T.F.box(p + [0, -0.0045 * K, -0.013 * K], (0.0026 * K, 0.0012 * K, 0.0085 * K), 0.001 * K, mat, tag="pull")


def pants_detail(T, pockets=True, outseam=THREAD):
    """Jeans: side seams in thread, back pockets, faded thighs."""
    K, J = T.k, T.J
    kn = J["knee_l"][2]

    def fade(P):
        f = 0.0
        for e, s in SIDES:
            c = J["knee_" + e]
            f = f + 0.34 * np.exp(-(((P[:, 0] - c[0]) / (0.034 * K)) ** 2 + ((P[:, 2] - kn - 0.09 * K) / (0.11 * K)) ** 2)) * (P[:, 1] < c[1])
        return f

    def seam(P, N, o):
        for e, s in SIDES:
            m = P[:, 0] * s > 0
            c = np.interp(P[:, 2], [J["ankle_" + e][2], kn, J["hip_" + e][2]], [J["ankle_" + e][1], J["knee_" + e][1], J["hip_" + e][1]])
            d = P[:, 1] - c - 0.002 * K
            out = m & (N[:, 0] * s > 0.6)
            o["rgb"][out] *= (1 - 0.35 * np.exp(-(d[out] / (0.0011 * K)) ** 2))[:, None]
            stitch(o, np.where(out, d - 0.0036 * K, 1), P[:, 2], outseam)
            stitch(o, np.where(out, d + 0.0036 * K, 1), P[:, 2], outseam)
        if pockets:
            for s in (1, -1):
                u, v = (P[:, 0] - s * 0.052 * K), (P[:, 2] - (T.zh + 0.030 * K))
                bk = P[:, 1] > 0.02 * K
                d = poly(u, v, np.array([(-.030, .034), (.030, .034), (.030, -.018), (0, -.034), (-.030, -.018)]) * K)
                d = np.where(bk, d, 1.0)
                o["rgb"] *= (1 - 0.30 * np.exp(-(d / (0.0010 * K)) ** 2))[:, None]
                stitch(o, d + 0.0030 * K, u + v, outseam)
                stitch(o, np.where(d < -0.003 * K, v - 0.020 * K - 0.10 * np.abs(u), 1), u, outseam)
    return fade, seam


# ================================================================ the wardrobe
def hoodie(rig, B, A):
    """Zip hoodie with a star on the back, jeans with turned-up hems, sneakers."""
    T = Tailor(rig)
    F, K, J = T.F, T.k, T.J
    fade, seam = pants_detail(T)
    jeans = denim("B", fade=fade, seam=seam)
    ends = T.legs(jeans, grow=0.0170 * K, grow_end=0.0270 * K, disp=lambda e: plus(kneefolds(rig, e, h=0.0046), drape(0.0018 * K, 15, 2)), endz=0.072 * K, hollow=0.012 * K)
    for e, s in SIDES:                                      # a big pocket with a flap on each thigh
        h, kn = J["hip_" + e], J["knee_" + e]
        c = h + (kn - h) * 0.56 + np.array([s * (rig.r["thigh"] * 0.92 + 0.0105 * K), 0.002 * K, 0])

        def sewn(P, N, o, c=c, half=(0.034, 0.040)):
            d = np.maximum(np.abs(P[:, 1] - c[1]) - half[0] * K, np.abs(P[:, 2] - c[2]) - half[1] * K)
            stitch(o, d + 0.0045 * K, P[:, 1] + P[:, 2], THREAD)
        pk = denim("B", (0.96, 0.96, 0.96), seam=sewn)
        fl = denim("B", (0.90, 0.90, 0.90), seam=lambda P, N, o, c=c: sewn(P, N, o, c + [0, 0, 0.036 * K], (0.037, 0.0145)))
        F.box(c, (0.0085 * K, 0.034 * K, 0.040 * K), 0.006 * K, pk, R=ry(s * 4), tag="cargo", k=0.004 * K)
        F.box(c + [s * 0.0055 * K, 0, 0.036 * K], (0.0080 * K, 0.037 * K, 0.0145 * K), 0.005 * K, fl, R=ry(s * 4), tag="cargo", k=0.003 * K)
        F.cap(c + [s * 0.0130 * K, 0, 0.0285 * K], c + [s * 0.0158 * K, 0, 0.0285 * K], 0.0042 * K, 0.0042 * K, STEEL, tag="snap")
    for e, (c, r) in ends.items():                         # the turned-up hem shows the light inside of the denim
        inner = Mat((1.18, 1.18, 1.18), 0.9, 0, "B", grain=0.10, detail=lambda P, N, o, c=c: stitch(o, P[:, 2] - c[2] - 0.026 * K, np.arctan2(P[:, 0] - c[0], P[:, 1] - c[1]) * 0.05))
        F.add(lambda P, c=c, r=r: smax(capsule(P, c + [0, 0, -0.05 * K], c + [0, 0, 0.07 * K], r + 0.0060 * K, r + 0.0070 * K), np.abs(P[:, 2] - c[2] - 0.014 * K) - 0.0165 * K, 0.007 * K) - 0.0010 * K *
              NOISE(P * np.float32(60)), c - [r + 0.02, r + 0.02, 0.005 * K], c + [r + 0.02, r + 0.02, 0.036 * K], inner, tag="turnup")
        F.cap(c + [0, 0, 0.010 * K], c - [0, 0, 0.03 * K], r - 0.004 * K, r - 0.003 * K, cut=True, k=0.002)
    clothes = T.field()
    sneakers(T)
    A.sculpt(T.F, 0.0021 * K, 2600, density=1.15)
    T.F = clothes

    hem = T.zh + 0.006 * K
    belly = lambda P: (P[:, 1] < 0.01) & (np.abs(P[:, 0]) < 0.085 * K)  # noqa: E731

    def print_(P, N, o):
        back = (P[:, 1] > 0.02 * K) & (N[:, 1] > 0.3)
        c, r = np.array([0, T.zn - 0.186 * K]), 0.090 * K
        d = poly(P[:, 0] / r, (P[:, 2] - c[1]) / r, STAR5) * r - 0.005 * K
        # a star of felt, sewn on: a dark rim under it, a stitch along its edge
        o["rgb"][back] *= (1 - 0.40 * np.exp(-(np.maximum(d[back], 0) / (0.0040 * K)) ** 2))[:, None]
        on = np.flatnonzero(back & (d < 0.002))
        for inset, col in ((0.0, (0.97, 0.97, 0.95)), (0.0036, (0.07, 0.13, 0.36)), (0.0092, (0.99, 0.77, 0.08))):
            dab(o, on, col, region=None, rough=0.8, k=np.clip(0.5 - (d[on] + inset * K) / 0.0009, 0, 1))
        # two white bands from the neck over the shoulder down to the cuff
        for e, s in SIDES:
            t_, dy, o2, near = sleeve(T, P, N, e)
            for w in (-0.0076, 0.0076):
                line(o, np.where(o2, dy - w * K, 1.0), 0.0056 * K, (0.96, 0.96, 0.94), region=None)
        # the yoke: a seam from shoulder to shoulder, sewn twice
        y = P[:, 2] - (T.zn - 0.066 * K) - 0.35 * np.abs(P[:, 0]) ** 1.5
        yk = (P[:, 1] > 0.0) & (np.abs(P[:, 0]) < 0.125 * K)
        o["rgb"][yk] *= (1 - 0.40 * np.exp(-(y[yk] / (0.0018 * K)) ** 2))[:, None]
        # seams of the shoulders and sides
        for e, s in SIDES:
            d1 = unit(J["elbow_" + e] - J["shoulder_" + e])
            a = (P - J["shoulder_" + e]) @ d1 + 0.004 * K
            near = (P[:, 2] > J["shoulder_" + e][2] - 0.10 * K) & (P[:, 0] * s > 0.06 * K)
            o["rgb"][near] *= (1 - 0.45 * np.exp(-(a[near] / (0.0019 * K)) ** 2))[:, None]
            stitch(o, np.where(near, a - 0.0050 * K, 1.0), P[:, 1] + P[:, 2], (0.62, 0.62, 0.62), k=0.5)
    fleece = cotton(region="A", detail=print_, bump=weave(0.0040, 0.00016))
    rib = cotton(region="A", rgb=(0.80, 0.79, 0.80))
    g = 0.0165 * K
    body_folds = folds((0, 0, hem), (0, 0, T.zn), [(0.10, 0.0042 * K, 0.011 * K, 0.010 * K, 40, 1.0), (0.22, 0.0032 * K, 0.013 * K, -0.014 * K, 200, 0.9), (0.36, 0.0022 * K, 0.016 * K, 0.020 * K, 110, 0.7),
                                                     (0.38, 0.0022 * K, 0.016 * K, -0.020 * K, -110, 0.7), (0.60, 0.0020 * K, 0.018 * K, 0.05 * K, 75, 0.5), (0.60, 0.0020 * K, 0.018 * K, -0.05 * K, -75, 0.5)])
    t = T.top(fleece, grow=g, hem=hem + 0.020 * K, sleeve="long", disp=plus(body_folds, drape(0.0020 * K, 11, 1)), sdisp=lambda e: plus(elbowfolds(rig, e, h=0.0046), drape(0.0012 * K, 15, 5)), blouse=0.012 * K)
    T.band(hem, hem + 0.030 * K, rib, grow=0.0195 * K, rib=True, k=0.006 * K)
    T.cuffs(t["ends"], rib, 0.030)
    # kangaroo pocket: a raised panel with slanted openings
    zp0, zp1 = hem + 0.030 * K, hem + 0.118 * K
    pts = np.array([(-.074, 0), (.074, 0), (.074, .040), (.047, .088), (-.047, .088), (-.074, .040)]) * K

    def pocket(P):
        d2 = poly(P[:, 0], P[:, 2] - zp0, pts)
        return smax(T.trunk(P, t["grow"]) - 0.0062 * K - body_folds(P) * 0.8, d2.astype(np.float32), 0.004 * K)

    def pdet(P, N, o):
        d2 = poly(P[:, 0], P[:, 2] - zp0, pts)
        stitch(o, d2 + 0.0040 * K, P[:, 0] * 0.8 + P[:, 2], (0.62, 0.62, 0.62), k=0.5)
    F.add(pocket, (-0.085 * K, -0.16 * K, zp0 - 0.004), (0.085 * K, 0.0, zp1 + 0.004), cotton(region="A", detail=pdet, rgb=(0.97, 0.97, 0.97)), k=0.001, tag="pocket")
    for s in (1, -1):                                   # the openings
        a, b = np.array([s * .0735, 0, .041]) * K, np.array([s * .0475, 0, .0875]) * K
        a, b = (np.array([q[0], T.front(zp0 + q[2], g) * math.sqrt(max(1 - (q[0] / (0.120 * K)) ** 2, 0.2)) + 0.002 * K, zp0 + q[2]]) for q in (a, b))
        F.cap(a + [s * 0.001, 0, 0], b + [s * 0.001, 0, 0], 0.0030 * K, cut=True, k=0.002)
    zipper(T, hem + 0.002 * K, T.zn - 0.040 * K, lambda z: g + 0.0045 * K + (0.003 * K if zp0 < z < zp1 else 0))
    # the hood lies on his back, its rim runs round the neck to the zip
    n = T.zn
    hole = np.array([0, 0.064 * K, n + 0.026 * K]), np.array([0.083, 0.068, 0.064]) * K, rx(-24)

    def lining(P, N, o):                                 # the inside of the hood lies in the shade
        r = np.linalg.norm(((P - hole[0]) @ np.asarray(hole[2], np.float32)) / hole[1], axis=1)
        k = np.clip((1.12 - r) / 0.08, 0, 1) * (P[:, 1] > 0.02 * K)
        o["rgb"] *= (1 - 0.34 * k)[:, None]
        # the seam over the middle of the hood
        o["rgb"] *= (1 - 0.30 * np.exp(-(P[:, 0] / (0.0016 * K)) ** 2) * (P[:, 1] > 0.05 * K))[:, None]
    hood = cotton(region="A", bump=weave(0.0040, 0.00016), detail=lining)
    F.W = lambda P: rig.weights(P)

    def hoodf(P):
        d = geo.ellipsoid(P, (0, 0.074 * K, n - 0.022 * K), (0.106 * K, 0.064 * K, 0.066 * K), rx(-24))
        d = smin(d, geo.ellipsoid(P, (0, 0.100 * K, n - 0.078 * K), (0.066 * K, 0.040 * K, 0.052 * K), rx(-8)), 0.05 * K)
        low = np.clip((n - 0.030 * K - P[:, 2]) / (0.03 * K), 0, 1)
        d = d - 0.0030 * K * NOISE.fbm(P * np.float32(18), 2) - 0.0026 * K * low * np.sin((P[:, 2] - 3.2 * P[:, 0] ** 2 + 0.02 * NOISE(P * np.float32(12))) * 2 * np.pi / (0.034 * K))
        return smax(d, -geo.ellipsoid(P, tuple(hole[0]), tuple(hole[1]), hole[2]), 0.014 * K)
    F.add(hoodf, (-0.13 * K, -0.02 * K, n - 0.16 * K), (0.13 * K, 0.19 * K, n + 0.08 * K), hood, k=0.012 * K, tag="hood", bias=0.002)
    # its edge: a thick roll that comes over the shoulders and falls to a point between the shoulder blades
    rim = [(-0.010, -0.083, -0.048), (-0.028, -0.080, -0.024), (-0.056, -0.058, 0.002), (-0.082, -0.016, 0.022), (-0.094, 0.030, 0.022), (-0.086, 0.078, 0.004), (-0.052, 0.119, -0.022), (0, 0.137, -0.040)]
    rim = np.array(rim + [(-x, y, z) for x, y, z in rim[-2::-1]]) * K + [0, 0, n]
    F.tube(rim, [0.0125 * K, 0.0165 * K] + [0.0195 * K] * 11 + [0.0165 * K, 0.0125 * K], hood, k=0.009 * K, tag="rim")
    cord = Mat((0.95, 0.95, 0.93), 0.8, grain=0.03, bump=lambda P: 0.0005 * np.sin(P[:, 2] * 2600))
    for s in (1, -1):
        y = lambda z: T.front(n - z * K, g) - 0.0030 * K  # noqa: E731     they lie on the chest
        F.tube([(s * 0.019 * K, -0.090 * K, n - 0.034 * K), (s * 0.021 * K, y(0.060) - 0.002 * K, n - 0.060 * K), (s * 0.0225 * K, y(0.090), n - 0.090 * K), (s * 0.024 * K, y(0.125), n - 0.125 * K)], 0.0028 * K, cord, tag="cord", bias=0.0012)
        F.cap((s * 0.024 * K, y(0.125), n - 0.125 * K), (s * 0.0245 * K, y(0.138), n - 0.138 * K), 0.0036 * K, 0.0036 * K, STEEL, tag="cord", bias=0.0012)
    F.W = None
    # room for the neck
    F.cap((0, 0.012 * K, n - 0.05 * K), (0, -0.012 * K, n + 0.09 * K), 0.040 * K, 0.050 * K, cut=True, k=0.006 * K)
    A.sculpt(F, 0.0025 * K, 15000)
    hands(A, B, rig, skin_mat())


# ---------------------------------------------------------------- shared by the outfits
def sleeve(T, P, N, e):
    """Along and across a sleeve: (metres from the shoulder, metres across the outer line, on the outside?)."""
    s = 1 if e == "l" else -1
    J = T.J
    sh, el, wr = J["shoulder_" + e], J["elbow_" + e], J["wrist_" + e]
    d1, d2 = unit(el - sh), unit(wr - el)
    L1 = np.linalg.norm(el - sh)
    t1 = (P - sh) @ d1
    t = np.where(t1 < L1, t1, L1 + (P - el) @ d2)
    ax = np.where((t1 < L1)[:, None], sh + np.clip(t1, None, L1)[:, None] * d1, el + ((P - el) @ d2)[:, None] * d2)
    out = unit((math.cos(math.radians(45)) * s, 0, math.sin(math.radians(45))))
    off = P - ax
    near = (P[:, 0] * s > 0.5 * J["shoulder_l"][0]) & (np.einsum("ij,ij->i", off, off) < (0.10 * T.k) ** 2) & (t1 > -0.03 * T.k)
    return t, off[:, 1], (off @ out > 0) & near, near


def armside(T, P, e):
    """On the arm, not on the flank next to it."""
    s = 1 if e == "l" else -1
    sh, el = T.J["shoulder_" + e], T.J["elbow_" + e]
    d1 = unit(el - sh)
    q = P - sh - ((P - sh) @ d1)[:, None] * d1
    return (np.linalg.norm(q, axis=1) < T.R.r["uarm"] + 0.030 * T.k) & (P[:, 0] * s > 0.085 * T.k * (1 if T.R.kind == "child" else 1.4))


def legline(T, P, N, e):
    """Across the outer line of a trouser leg."""
    s = 1 if e == "l" else -1
    J = T.J
    c = np.interp(P[:, 2], [J["ankle_" + e][2], J["knee_" + e][2], J["hip_" + e][2], J["hip_" + e][2] + 0.12 * T.k], [J["ankle_" + e][1], J["knee_" + e][1], J["hip_" + e][1] + 0.004 * T.k, 0.006 * T.k])
    return P[:, 1] - c, (P[:, 0] * s > 0) & (N[:, 0] * s > 0.45)


def seam(o, d, w=0.0012, k=0.30, where=None):
    m = np.exp(-(d / w) ** 2) * k
    if where is not None:
        m = m * where
    o["rgb"] *= (1 - m)[:, None]


def armseams(T, P, o, k=0.28):
    for e, s in SIDES:
        d1 = unit(T.J["elbow_" + e] - T.J["shoulder_" + e])
        a = (P - T.J["shoulder_" + e]) @ d1 + 0.004 * T.k
        seam(o, a, 0.0013 * T.k, k, (P[:, 2] > T.J["shoulder_" + e][2] - 0.10 * T.k) & (P[:, 0] * s > 0.5 * T.J["shoulder_l"][0]))


def write(o, P, N, word, x, z, size, side="back", rgb=WHITE, region=None, rough=None, tilt=0.0):
    """A word or number on the chest or the back; size: width of it (of the longer side)."""
    sg = -1.0 if side == "back" else 1.0
    u, v = sg * (P[:, 0] - x) / size, (P[:, 2] - z) / size
    if tilt:
        c, s = math.cos(math.radians(tilt)), math.sin(math.radians(tilt))
        u, v = u * c + v * s, v * c - u * s
    on = (N[:, 1] * (1 if side == "back" else -1) > 0.25) & (np.abs(u) < 0.5) & (np.abs(v) < 0.5)
    if on.any():
        k = np.clip((decal(u[on], v[on], text(word)) - 0.3) / 0.4, 0, 1)
        dab(o, np.flatnonzero(on), rgb, region=region, k=k, rough=rough)


def sign(o, P, N, pts, x, z, size, side="back", rgb=WHITE, edge=None, width=0.004, region=None):
    """A polygon (star, bolt) on the chest or the back."""
    sg = -1.0 if side == "back" else 1.0
    on = np.flatnonzero((N[:, 1] * (1 if side == "back" else -1) > 0.25) & (np.abs(P[:, 0] - x) < size * 1.2) & (np.abs(P[:, 2] - z) < size * 1.3))
    if len(on):
        d = poly(sg * (P[on, 0] - x) / size, (P[on, 2] - z) / size, pts) * size
        if edge is not None:
            dab(o, on, edge, region=None, k=np.clip(0.5 - (d - width) / 0.0008, 0, 1))
        dab(o, on, rgb, region=region, k=np.clip(0.5 - d / 0.0008, 0, 1))


def disc(o, P, N, x, z, r, side="back", rgb=WHITE, region=None, ring=None):
    on = np.flatnonzero(N[:, 1] * (1 if side == "back" else -1) > 0.25)
    d = np.hypot(P[on, 0] - x, P[on, 2] - z) - r
    dab(o, on, rgb, region=region, k=np.clip(0.5 - d / 0.0008, 0, 1))
    if ring is not None:
        dab(o, on, ring, region=None, k=np.clip((0.0025 - np.abs(d + 0.006)) / 0.0008, 0, 1))


def leather(region="A", rgb=(1, 1, 1), detail=None, rough=0.44, **kw):
    def det(P, N, o):
        n = NOISE.fbm(P * np.float32(26), 3)
        o["rgb"] *= (1 + 0.16 * n)[:, None]
        o["rough"] += 0.10 * n
        if detail:
            detail(P, N, o)
    return Mat(rgb, rough, 0.0, region, detail=det, grain=0.05, bump=lambda P: 0.00022 * NOISE.fbm(P * np.float32(260), 2), wash=1.2, **kw)


def nylon(region="A", rgb=(1, 1, 1), detail=None, rough=0.55, **kw):
    return Mat(rgb, rough, 0.0, region, detail=detail, grain=0.03, wash=1.1, **kw)


def trunkfolds(T, hem, amt=1.0, waist=False):
    K, n = T.k, T.zn
    it = [(0.12, 0.0036, 0.011, 0.010, 40, 1.0), (0.26, 0.0030, 0.013, -0.014, 200, 0.9), (0.38, 0.0022, 0.016, 0.020, 110, 0.7), (0.40, 0.0022, 0.016, -0.020, -110, 0.7), (0.62, 0.0020, 0.018, 0.05, 75, 0.5),
          (0.62, 0.0020, 0.018, -0.05, -75, 0.5)]
    if waist:
        it = [(0.05, 0.0040, 0.010, 0.008, 20, 1.0), (0.12, 0.0034, 0.010, -0.010, 190, 1.0), (0.20, 0.0026, 0.012, 0.014, 90, 0.8)] + it[2:]
    return folds((0, 0, hem), (0, 0, n), [(a, h * K * amt, w * K, t * K, p, f) for a, h, w, t, p, f in it])


def gloves(A, B, rig, region="B", rgb=(1, 1, 1), shaft=0.045, rough=0.55, F=None, line_=WHITE):
    """Gloves: the hands, a little thicker, with seams, and a cuff on the field F."""
    K = rig.k
    T_ = rig

    def mat(e):
        j, wr, d = rig.palm[e] if e in rig.palm else np.eye(3), rig.J["wrist_" + e], unit(rig.J["wrist_" + e] - rig.J["elbow_" + e])

        def det(P, N, o):
            t = (P - wr) @ d
            q = (P - wr) @ np.float32(j)
            o["rgb"] *= (1 + 0.06 * NOISE.fbm(P * np.float32(50), 2))[:, None]
            seam(o, t - 0.030 * K, 0.0011 * K, 0.35)
            bk = N @ np.float32(j[:, 0])
            for x in (-0.012, 0.0, 0.012):
                seam(o, q[:, 1] - x * K, 0.0010 * K, 0.25 * (np.abs(bk) > 0.4), (t > 0.03 * K) & (t < 0.075 * K))
        return Mat(rgb, rough, 0.0, region, detail=det, grain=0.03)
    hands(A, B, rig, mat, grow=0.0046, cut=0.004)
    if F is not None:
        for e, s in SIDES:
            wr, d = rig.J["wrist_" + e], unit(rig.J["wrist_" + e] - rig.J["elbow_" + e])
            a, b = wr - d * shaft * K, wr + d * 0.004 * K
            r0, r1 = rig.r["wrist"] + 0.016 * K, rig.r["wrist"] + 0.0085 * K
            F.add(lambda P, a=a, b=b, d=d: smax(capsule(P, a, b, r0, r1), np.abs((P - (a + b) / 2) @ d) - np.linalg.norm(b - a) / 2, 0.005 * K), np.minimum(a, b) - 0.06 * K, np.maximum(a, b) + 0.06 * K,
                  Mat(rgb, rough, 0.0, region, grain=0.03), tag="glove", k=0.001)
            F.add(lambda P, c=b, d=d: geo.torus(P, c - d * 0.008 * K, r1 - 0.0005 * K, 0.0022 * K, geo.align((0, 0, 1), d)), b - 0.06 * K, b + 0.06 * K, Mat(line_, 0.6), tag="glove")


def boots(T, region="C", shaft=0.085, grow=0.0035, sole=None, detail=None, rough=0.42, rgb=(1, 1, 1), strap=True, sole_h=0.022, wide=0.0):
    K, J = T.k, T.J

    def det(P, N, o):
        o["rgb"] *= (1 + 0.10 * NOISE.fbm(P * np.float32(30), 2))[:, None]
        for e, s in SIDES:
            an, ball = J["ankle_" + e], J["ball_" + e]
            i = P[:, 0] * s > 0
            seam(o, P[:, 1] - (ball[1] + 0.022 * K) - 0.25 * (P[:, 2] - 0.03 * K), 0.0011 * K, 0.32, i & (P[:, 2] < an[2] + 0.005 * K))
            seam(o, P[:, 1] - (an[1] + 0.020 * K), 0.0011 * K, 0.25, i & (np.abs(N[:, 0]) > 0.3))
        if detail:
            detail(P, N, o)
    m = Mat(rgb, rough, 0.0, region, detail=det, grain=0.04, bump=lambda P: 0.00018 * NOISE.fbm(P * np.float32(240), 2))
    T.shoes(m, sole or Mat((0.13, 0.13, 0.14), 0.7, grain=0.03), kind="boot", grow=grow, shaft=shaft, sole_h=sole_h, wide=wide)
    if strap:
        for e, s in SIDES:
            an, up = J["ankle_" + e], T.upper[e]
            z0 = an[2] + 0.016 * K
            T.F.add(lambda P, up=up, an=an: smax(up(P) - 0.0032 * K, np.abs(P[:, 2] - z0 + 0.22 * (P[:, 1] - an[1])) - 0.0065 * K, 0.002 * K), an - [0.07 * K, 0.08 * K, 0.04 * K], an + [0.07 * K, 0.07 * K, 0.06 * K],
                    m.but(rgb=(0.80, 0.80, 0.80), detail=None), tag="strap")
            q = np.array([[an[0] + s * 0.060 * K, an[1] - 0.006 * K, z0 + 0.0013 * K]], np.float32)
            x = float(up(q)[0])
            T.F.box((q[0][0] - s * (x - 0.004 * K), q[0][1], q[0][2]), (0.0028 * K, 0.0085 * K, 0.0080 * K), 0.002 * K, STEEL, tag="buckle")


def belt(T, z, grow, h=0.011, mat=None, buckle=STEEL, size=0.015):
    K = T.k
    T.band(z - h * K, z + h * K, mat or Mat((0.10, 0.09, 0.09), 0.5), grow=grow, tag="belt", rnd=0.003)
    if buckle is not None:
        y = T.front(z, grow) - 0.001 * K
        T.F.box((0, y, z), (size * K, 0.0032 * K, (h + 0.004) * K), 0.003 * K, buckle, tag="buckle")
        T.F.box((0, y - 0.003 * K, z), ((size - 0.0045) * K, 0.0030 * K, (h - 0.001) * K), 0.002 * K, Mat((0.12, 0.11, 0.11), 0.5), tag="buckle")


def neckhole(T, r=0.042, up=0.09):
    K, n = T.k, T.zn
    s = {"child": 1.0, "man": 1.45, "woman": 1.22}[T.R.kind]
    T.F.cap((0, 0.012 * K, n - 0.045 * K), (0, -0.008 * K, n + up * K), r * s * K, (r + 0.006) * s * K, cut=True, k=0.005 * K)


def collar(T, mat, h=0.030, grow=0.0, r=0.050, lean=8, thick=0.0055, gap=0.0, zoff=0.0):
    """A standing collar: a ring round the neck, open in front by `gap`."""
    K, n = T.k, T.zn
    s = {"child": 1.0, "man": 1.42, "woman": 1.20}[T.R.kind]
    c = np.array([0, 0.010 * K, n + zoff * K])
    R = rx(lean)

    def fn(P):
        q = (P - np.float32(c)) @ np.float32(R)
        rad = np.hypot(q[:, 0], q[:, 1] / 1.02)
        z = q[:, 2]
        d = np.abs(rad - (r * s * K + grow * K + 0.10 * z)) - thick * K
        d = smax(d, np.abs(z - h * 0.25 * K) - h * 0.75 * K, 0.006 * K)
        if gap:
            d = smax(d, gap * K - np.maximum(np.abs(q[:, 0]), (q[:, 1]) * 10), 0.005 * K)
        return d
    e = r * s * K + 0.03 * K
    T.F.add(fn, c - [e, e, h * K], c + [e, e, h * 1.4 * K], mat, k=0.004 * K, tag="collar")


# ================================================================ more of the wardrobe
def tee(rig, B, A):
    """T-shirt with a bolt, shorts with a stripe, sneakers and socks."""
    T = Tailor(rig)
    K, J, F = T.k, T.J, T.F

    def sd(P, N, o):
        for e, s in SIDES:
            d, out = legline(T, P, N, e)
            for c in (-0.0075, 0.0075):
                line(o, np.where(out, d - c * K, 1), 0.0032 * K, WHITE, region=None)
            hem = P[:, 2] - (J["knee_" + e][2] + 0.045 * K)
            stitch(o, np.where(P[:, 0] * s > 0, hem - 0.012 * K, 1), P[:, 1] + P[:, 0], (1, 1, 1), k=0.4)
        seam(o, P[:, 0], 0.0012 * K, 0.3)
    T.legs(cotton(region="B", detail=sd, rough=0.8), grow=0.016 * K, end="short", disp=lambda e: plus(kneefolds(rig, e, stack=False, h=0.0034), drape(0.0016 * K, 22, 4)), hollow=0.014 * K)
    g = 0.0125 * K

    def print_(P, N, o):
        armseams(T, P, o)
        sign(o, P, N, BOLT, 0, T.zn - 0.140 * K, 0.066 * K, "back", WHITE)
        # the chest: two stripes and a small bolt
        fr = N[:, 1] < 0.6
        z = P[:, 2] - (T.zn - 0.148 * K)
        for c in (0.0, -0.022):
            line(o, np.where(np.abs(P[:, 0]) < 0.115 * K, z - c * K, 1) + 10 * ~fr, 0.0068 * K, WHITE, region=None)
        for e, s in SIDES:
            t, dy, out, near = sleeve(T, P, N, e)
            line(o, np.where(near & armside(T, P, e), t - 0.078 * K, 1), 0.0045 * K, WHITE, region=None)
    t = T.top(cotton(region="A", detail=print_), grow=g, hem=T.zh - 0.012 * K, sleeve="short", disp=plus(trunkfolds(T, T.zh, 0.9), drape(0.0022 * K, 16, 7)), sdisp=lambda e: drape(0.0020 * K, 30, 3), sgrow=0.014 * K)
    collar(T, cotton(region="B", rgb=(0.95, 0.95, 0.95)), h=0.010, r=0.0535, lean=14, thick=0.0042, zoff=-0.006)
    neckhole(T, 0.046)
    A.sculpt(F, 0.0028 * K, 6200)
    T.field()
    sneakers(T)
    for e, s in SIDES:                                       # socks
        an = J["ankle_" + e]
        so = cotton((0.95, 0.95, 0.94), None, bump=ribs(an, an + [0, 0, 0.1]), detail=lambda P, N, o: line(o, P[:, 2] - (an[2] + 0.064 * K), 0.0045 * K, (1, 1, 1), region="A"))
        a, b = an + [0, 0, -0.01 * K], an + [0, 0.002 * K, 0.076 * K]
        T.F.add(lambda P, a=a, b=b: smax(capsule(P, a, b, rig.r["ankle"] + 0.002 * K, rig.r["ankle"] + 0.0085 * K), P[:, 2] - b[2], 0.006 * K), a - 0.05 * K, b + 0.05 * K, so, tag="sock")
    A.sculpt(T.F, 0.0021 * K, 3200, density=1.1)
    hands(A, B, rig, skin_mat(), cut=0.045, what="arm", dens=0.95)
    bare_legs(A, B, rig, skin_mat(), cut=0.155, dens=0.8, low=0.045, hem=0.045)


def racesuit(T, number="7", name=None, main="A", second="B", logos=True, stars=False):
    """A racing driver's overall: stripes down the arms and legs, a belt, shoulder flaps, a number on the back."""
    K, J, F = T.k, T.J, T.F
    S = 1.0 if T.R.kind == "child" else 1.35

    def paint_(P, N, o):
        hem = T.zh
        for e, s in SIDES:
            d, out = legline(T, P, N, e)
            m = out & (P[:, 2] < hem + 0.30 * K)
            line(o, np.where(m, d, 1), 0.0150 * K * S, WHITE if second is None else (1, 1, 1), region=second)
            for c in (-0.0190, 0.0190):
                line(o, np.where(m, d - c * K * S, 1), 0.0016 * K, WHITE, region=None)
            t, dy, out, near = sleeve(T, P, N, e)
            line(o, np.where(out, dy, 1), 0.0130 * K * S, WHITE if second is None else (1, 1, 1), region=second)
            for c in (-0.0166, 0.0166):
                line(o, np.where(out, dy - c * K * S, 1), 0.0014 * K, WHITE, region=None)
            # quilting at the elbow and the knee
            kn = J["knee_" + e]
            i = (P[:, 0] * s > 0) & (N[:, 1] < -0.2) & (np.abs(P[:, 2] - kn[2]) < 0.040 * K * S)
            seam(o, ((P[:, 2] - kn[2]) / (0.013 * K * S) % 1.0 - 0.5) * 0.013 * K * S, 0.0011 * K, 0.35, i)
        z = T.zn - 0.140 * K * S
        if number:
            disc(o, P, N, 0, z, 0.052 * K * S, "back", WHITE)
            write(o, P, N, number, 0, z, 0.066 * K * S, "back", (0.07, 0.07, 0.08))
        if name:
            write(o, P, N, name, 0, T.zn - 0.060 * K * S, 0.11 * K * S, "back", WHITE)
        # a chequered band across the chest
        zc = T.zn - 0.112 * K * S
        q = 0.0115 * K * S
        i = (N[:, 1] < -0.15) & (np.abs(P[:, 2] - zc) < q) & (np.abs(P[:, 0]) < 0.100 * K * S) & (np.abs(P[:, 0]) > 0.010 * K)
        ck = (np.floor(P[:, 0] / q) + np.floor((P[:, 2] - zc) / q)) % 2 == 0
        dab(o, i & ck, (0.06, 0.06, 0.07), region=None)
        dab(o, i & ~ck, WHITE, region=None)
        disc(o, P, N, 0.058 * K * S, T.zn - 0.070 * K * S, 0.0145 * K * S, "front", WHITE, ring=(0.1, 0.1, 0.12))
        sign(o, P, N, STAR5, 0.058 * K * S, T.zn - 0.070 * K * S, 0.0095 * K * S, "front", (0.95, 0.72, 0.15))
        armseams(T, P, o)
    m = nylon(main, detail=paint_)
    T.legs(m, grow=0.0105 * K, grow_end=0.0135 * K, disp=lambda e: plus(kneefolds(T.R, e, h=0.0036 * S), drape(0.0014 * K, 24, 2)), endz=J["ankle_l"][2] + 0.010 * K)
    t = T.top(m, grow=0.0125 * K, hem=T.zh - 0.020 * K, disp=plus(trunkfolds(T, T.zh, 0.8 * S, True), drape(0.0016 * K, 18, 1)), sdisp=lambda e: plus(elbowfolds(T.R, e, h=0.0034 * S), drape(0.0012 * K, 24, 5)))
    T.cuffs(t["ends"], cotton(region=main, rgb=(0.8, 0.8, 0.8)), 0.020)
    zipper(T, T.zh + 0.02 * K, T.zn - 0.016 * K, 0.0165 * K, tape=(0.10, 0.10, 0.11))
    for e, s in SIDES:                                         # shoulder flaps
        sh = J["shoulder_" + e]
        a, b = np.array([s * 0.052 * K * S, 0.012 * K, T.zn - 0.010 * K * S]), sh + [s * 0.016 * K * S, 0, 0.040 * K * S]
        F.ribbon([a, (a + b) / 2 + [0, 0, 0.004 * K], b], 0.0165 * K * S, 0.0030 * K, (0, 0, 1), nylon(second or main, rgb=(0.95, 0.95, 0.95)), tag="flap")
    belt(T, T.zh + 0.085 * K * S, 0.0185 * K, h=0.0125, mat=nylon(second or main, rgb=(0.97, 0.97, 0.97)))
    collar(T, nylon(second or main, rgb=(0.97, 0.97, 0.97)), h=0.024, r=0.052, lean=10, gap=0.008)
    neckhole(T)


def racing(rig, B, A):
    T = Tailor(rig)
    racesuit(T)
    gloves(A, B, rig, "B", F=T.F)
    A.sculpt(T.F, 0.0028 * T.k, 8200)
    T.field()
    boots(T, "C", shaft=0.030, sole=RUBBER, sole_h=0.014, grow=0.001)
    A.sculpt(T.F, 0.0022 * T.k, 2200)


def bomber(T, region="A", fur=(0.93, 0.87, 0.74), patch=True, furry=True):
    """A leather flying jacket with a woolly collar and a patch of an aeroplane on the back."""
    K, J, F = T.k, T.J, T.F
    S = 1.0 if T.R.kind == "child" else 1.35
    hem = T.zh + 0.012 * K

    def plane(o, P, N, x, z, r, side):
        sg = -1.0 if side == "back" else 1.0
        disc(o, P, N, x, z, r, side, (0.16, 0.36, 0.62), ring=(0.95, 0.80, 0.35))
        on = np.flatnonzero((N[:, 1] * (1 if side == "back" else -1) > 0.25) & (np.hypot(P[:, 0] - x, P[:, 2] - z) < r))
        if not len(on):
            return
        u, v = sg * (P[on, 0] - x) / r, (P[on, 2] - z) / r
        c, s_ = math.cos(math.radians(28)), math.sin(math.radians(28))
        u, v = u * c + v * s_, v * c - u * s_
        body = np.hypot(np.maximum(np.abs(u) - 0.42, 0), v * 1.0) - 0.10 * (1 - 0.45 * (u < 0) * np.abs(u))
        wing = poly(u, v, [(0.20, 0.03), (-0.02, 0.60), (-0.20, 0.60), (-0.10, 0.03), (-0.10, -0.03), (-0.20, -0.60), (-0.02, -0.60), (0.20, -0.03)])
        tail = poly(u, v, [(-0.38, 0), (-0.48, 0.24), (-0.60, 0.24), (-0.54, 0), (-0.60, -0.24), (-0.48, -0.24)])
        d = np.minimum(np.minimum(body, wing), tail) * r
        dab(o, on, WHITE, region=None, k=np.clip(0.5 - d / 0.0008, 0, 1))
        cl = np.hypot(u + 0.45, v - 0.62) - 0.14
        dab(o, on, (0.85, 0.92, 0.97), region=None, k=np.clip(0.5 - np.minimum(cl, np.hypot(u + 0.25, v - 0.70) - 0.11) * r / 0.0008, 0, 1) * 0.9)

    def det(P, N, o):
        armseams(T, P, o, 0.4)
        if patch:
            plane(o, P, N, 0, T.zn - 0.150 * K * S, 0.060 * K * S, "back")
            plane(o, P, N, 0.056 * K * S, T.zn - 0.098 * K * S, 0.0170 * K * S, "front")
        zc = T.zn - 0.085 * K * S                                     # a yoke
        seam(o, P[:, 2] - zc - 0.10 * np.abs(P[:, 0]), 0.0013 * K, 0.35, (N[:, 1] > 0.2) & (np.abs(P[:, 0]) < 0.1 * K * S) & (np.hypot(P[:, 0], P[:, 2] - T.zn + 0.150 * K * S) > 0.064 * K * S))
        for e, s in SIDES:                                        # slanted pockets
            a = (P[:, 2] - hem - 0.070 * K * S) - 1.3 * (s * P[:, 0] - 0.062 * K * S)
            i = (N[:, 1] < -0.3) & (np.abs(P[:, 2] - hem - 0.072 * K * S) < 0.026 * K * S) & (P[:, 0] * s > 0)
            seam(o, a, 0.0022 * K, 0.7, i)
            stitch(o, np.where(i, a - 0.007 * K, 1), P[:, 2], (0.85, 0.62, 0.35), k=0.5)
    L = leather(region, detail=det)
    t = T.top(L, grow=0.0185 * K, hem=hem + 0.020 * K, disp=plus(trunkfolds(T, T.zh, 1.15 * S), drape(0.0024 * K, 15, 9)), sdisp=lambda e: plus(elbowfolds(T.R, e, h=0.0046 * S), drape(0.0016 * K, 22, 5)), blouse=0.011 * K,
              sgrow=0.0175 * K)
    rib = cotton(region=region, rgb=(0.72, 0.72, 0.72))
    T.band(hem, hem + 0.028 * K, rib, grow=0.0195 * K, rib=True, k=0.006 * K)
    T.cuffs(t["ends"], rib, 0.026)
    zipper(T, hem, T.zn - 0.030 * K, lambda z: 0.0225 * K + 0.008 * K * np.exp(-((z - hem - 0.05 * K) / (0.032 * K)) ** 2), mat=BRASS, tape=(0.16, 0.10, 0.07))
    if furry:                                                # sheepskin, folded open
        s_ = {"child": 1.0, "man": 1.36, "woman": 1.18}[T.R.kind]
        n = T.zn
        wool = Mat(fur, 0.95, grain=0.10, wash=1.3, bump=lambda P: 0.0016 * np.abs(NOISE(P * np.float32(150))) + 0.0012 * NOISE(P * np.float32(90)))
        pts = [(-0.018, -0.094, -0.066), (-0.046, -0.084, -0.036), (-0.066, -0.052, -0.010), (-0.076, -0.004, 0.006), (-0.066, 0.046, 0.014), (-0.036, 0.074, 0.018), (0, 0.082, 0.019)]
        pts = np.array(pts + [(-x, y, z) for x, y, z in pts[-2::-1]]) * K * [s_, s_, S] + [0, 0, n - 0.002 * K]
        rr = np.array([0.013, 0.0185, 0.020, 0.020, 0.020, 0.021, 0.0215]) * K * (0.5 + 0.5 * S)
        rr = np.concatenate([rr, rr[-2::-1]])
        F.add(lambda P: geo.tube(P, pts, rr)[0] - 0.0022 * K * NOISE(P * np.float32(75)), pts.min(0) - 0.03 * K, pts.max(0) + 0.03 * K, wool, tag="fur", bias=0.001)
    neckhole(T)
    return hem


def pilot(rig, B, A):
    T = Tailor(rig)
    K, J = T.k, T.J

    def pd(P, N, o):
        for e, s in SIDES:
            d, out = legline(T, P, N, e)
            seam(o, np.where(out, d, 1), 0.0012 * K, 0.3)
            for q in (-0.034, 0.034):                                        # thigh pockets
                pass
    T.legs(cotton(region="B", detail=pd, rough=0.85), grow=0.0115 * K, grow_end=0.012 * K, disp=lambda e: plus(kneefolds(rig, e), drape(0.0015 * K, 24, 2)), endz=J["ankle_l"][2] + 0.030 * K)
    for e, s in SIDES:                                          # patch pockets on the thighs
        h, kn = J["hip_" + e], J["knee_" + e]
        c = h + (kn - h) * 0.52 + np.array([s * (rig.r["thigh"] + 0.0042 * K), -0.004 * K, 0])
        T.F.box(c, (0.0050 * K, 0.028 * K, 0.032 * K), 0.004 * K, cotton(region="B", rgb=(0.96, 0.96, 0.96)), R=ry(s * 5), tag="pocket", k=0.003 * K)
        T.F.box(c + [s * 0.003 * K, 0, 0.030 * K], (0.0050 * K, 0.0295 * K, 0.010 * K), 0.004 * K, cotton(region="B", rgb=(0.90, 0.90, 0.90)), R=ry(s * 5), tag="pocket")
    bomber(T)
    A.sculpt(T.F, 0.0028 * K, 9200)
    T.field()
    boots(T, "C", shaft=0.036, sole=Mat((0.30, 0.20, 0.12), 0.7), rough=0.40)
    A.sculpt(T.F, 0.0022 * K, 2200)
    hands(A, B, rig, skin_mat())


def wetsuit(T, long_=False, region="A", panel="B", trim="C"):
    """Neoprene: a shorty for children, or a long suit. Panels at the sides, a zip on the back with a cord."""
    K, J, F = T.k, T.J, T.F
    S = 1.0 if T.R.kind == "child" else 1.35

    def det(P, N, o):
        z, n = P[:, 2], T.zn
        side = np.abs(P[:, 0]) - T.at(z)[0] * (0.66 + 0.16 * np.cos((z - T.zh) / (n - T.zh) * 2 * np.pi))
        tr = (z < n - 0.075 * K * S) & (np.abs(P[:, 0]) < T.at(np.clip(z, T.zh, None))[0] * 1.25 + 0.02 * K)
        low = z < T.zh + 0.015 * K
        k = np.clip(0.5 + side / 0.0009, 0, 1) * tr * ~low
        for e, s in SIDES:
            d, out = legline(T, P, N, e)
            k = np.maximum(k, np.clip(0.5 + (0.024 * K * S - np.abs(d)) / 0.0009, 0, 1) * out * low)
        dab(o, np.arange(len(P)), (1, 1, 1), region=panel, k=k)
        edge = np.where(tr & ~low, side, 1)
        for e, s in SIDES:
            d, out = legline(T, P, N, e)
            edge = np.where(out & low, np.abs(d) - 0.024 * K * S, edge)
        line(o, edge, 0.0021 * K, (1, 1, 1), region=trim)
        armseams(T, P, o)
        # a fin-shaped wave on the chest, a big one on the back
        for sd, x0, z0, r in (("front", 0.0, n - 0.130 * K * S, 0.040 * K * S), ("back", 0.0, n - 0.165 * K * S, 0.056 * K * S)):
            sg = -1 if sd == "back" else 1
            on = np.flatnonzero((N[:, 1] * (1 if sd == "back" else -1) > 0.25) & (np.hypot(P[:, 0] - x0, z - z0) < r * 1.4))
            if not len(on):
                continue
            u, v = sg * (P[on, 0] - x0) / r, (z[on] - z0) / r
            fin = np.maximum(np.hypot(u + 0.20, v + 0.60) - 1.15, 0.85 - np.hypot(u - 0.55, v + 0.35 - 0.15))
            fin = np.maximum(fin, -0.42 - v)
            wav = np.abs(v + 0.62 - 0.10 * np.sin(u * 5.5)) - 0.075
            wav = np.maximum(wav, np.abs(u) - 0.85)
            dab(o, on, WHITE, region=None, k=np.clip(0.5 - np.minimum(fin, wav) * r / 0.0008, 0, 1))
    neo = Mat((1, 1, 1), 0.50, 0.0, region, detail=det, grain=0.02, wash=1.1)
    g = 0.0042 * K
    for_legs = dict(end="long", endz=J["ankle_l"][2] + 0.020 * K) if long_ else dict(end="short", endz=J["knee_l"][2] + 0.075 * K)
    T.legs(neo, grow=g if long_ else 0.0095 * K, grow_end=g, seat=0.0035 * K, disp=lambda e: kneefolds(T.R, e, h=0.0014 * S, stack=False) if long_ else None, hollow=0.0 if long_ else 0.006 * K, **for_legs)
    t = T.top(neo, grow=g, hem=T.zh - 0.02 * K, sleeve="long" if long_ else "short", disp=trunkfolds(T, T.zh, 0.35 * S, True), sdisp=(lambda e: elbowfolds(T.R, e, h=0.0014 * S, cuff=False)) if long_ else None,
              sleeve_end=0.0 if long_ else 0.080 * K, sgrow=g)
    for e, (c, d, r) in t["ends"].items():
        F.add(lambda P, c=c, d=d, r=r: geo.torus(P, c - d * 0.002 * K, r - 0.001 * K, 0.0026 * K, geo.align((0, 0, 1), d)), c - r - 0.02, c + r + 0.02, Mat((1, 1, 1), 0.5, 0, trim), tag="trim")
    zp = [np.array([0, T.backy(z, 0.0075 * K) if z < T.zn - 0.07 * K * S else T.backy(T.zn - 0.07 * K * S, 0.0075 * K) - (z - T.zn + 0.07 * K * S) * 0.45, z]) for z in np.linspace(T.zh + 0.13 * K * S, T.zn - 0.012 * K, 12)]
    F.ribbon(zp, 0.0050 * K, 0.0018 * K, (0, 1, 0.1), DARK, tag="zip", bias=0.001)
    F.box(zp[-1] + [0, 0.003 * K, -0.006 * K], (0.004 * K, 0.003 * K, 0.006 * K), 0.001 * K, STEEL, tag="zip")
    F.tube([zp[-1] + [0, 0.004 * K, -0.010 * K], zp[-3] + [0.004 * K, 0.006 * K, 0], zp[-6] + [0.002 * K, 0.0055 * K, 0]], 0.0022 * K, Mat((1, 1, 1), 0.6, 0, trim), tag="cord")
    collar(T, neo.but(detail=None), h=0.019, r=0.0545, lean=12, thick=0.0040, zoff=-0.003)
    neckhole(T, 0.0475)


def swim(rig, B, A):
    T = Tailor(rig)
    wetsuit(T)
    A.sculpt(T.F, 0.0026 * T.k, 5200)
    hands(A, B, rig, skin_mat(), cut=0.050, what="arm", dens=1.0)
    bare_legs(A, B, rig, skin_mat(), cut=0.150, dens=0.95, foot=True, hem=0.075)


def cape_weights(rig):
    """Every point of the cape between the two rows and columns of bones next to it."""
    C = rig.cape
    P3 = np.stack([C["l"], C["m"], C["r"]])                    # (3, 5, 3)

    def w(P):
        W = np.zeros((len(P), NB))
        z = P[:, 2]
        zs = P3[1][:, 2]
        v = np.interp(-z, -zs, np.arange(5))                    # 0 at the shoulders, 4 at the hem
        xw = np.interp(v, np.arange(5), P3[0][:, 0])
        u = np.clip(P[:, 0] / xw, -1, 1)
        cw = np.stack([np.clip(u, 0, 1), 1 - np.abs(u), np.clip(-u, 0, 1)], 1)
        q = v + 0.5
        r = np.clip(q, 0, 4)
        i = np.minimum(np.floor(r).astype(int), 3)
        f = geo.sm(r - i)
        for c, n in enumerate("lmr"):
            for k in range(4):
                m = i == k
                a = BI["chest"] if k == 0 else BI[f"cape{k}{n}"]
                W[m, a] += (1 - f[m]) * cw[m, c]
                W[m, BI[f"cape{k + 1}{n}"]] += f[m] * cw[m, c]
        return W
    return w


def cape_sheet(rig, nx=17, nz=19, waves=0.011):
    """A cape with soft vertical folds, both sides: (V, quads, uv)."""
    C = rig.cape
    from heads import bez
    ts = np.linspace(0, 1, nz)
    m, l = bez(C["m"], ts), bez(C["l"], ts)
    k = rig.k
    rows = []
    for j, t in enumerate(ts):
        u = np.linspace(-1, 1, nx)
        x = u * l[j, 0]
        y = m[j, 1] + (l[j, 1] - m[j, 1]) * np.abs(u) ** 2.2
        y = y + waves * k * (0.15 + 0.85 * t) * np.cos(u * math.pi * 3.0) * (0.35 + 0.65 * t)
        z = m[j, 2] + (l[j, 2] - m[j, 2]) * u * u + 0.004 * k * np.cos(u * math.pi * 3.0) * (t > 0.97)
        rows.append(np.stack([x, y, z], 1))
    V = np.array(rows)
    n = np.zeros_like(V)
    du, dv = np.gradient(V, axis=1), np.gradient(V, axis=0)
    n = np.cross(du, dv)
    n /= np.linalg.norm(n, axis=2, keepdims=True)
    if n[..., 1].mean() < 0:
        n = -n
    th = 0.0016 * k
    out, inn = (V + n * th).reshape(-1, 3), (V - n * th).reshape(-1, 3)
    idx = np.arange(nx * nz).reshape(nz, nx)
    a, b, c, d = idx[:-1, :-1].ravel(), idx[:-1, 1:].ravel(), idx[1:, 1:].ravel(), idx[1:, :-1].ravel()
    Q = np.stack([a, b, c, d], 1)
    fn = np.cross(out[Q[:, 1]] - out[Q[:, 0]], out[Q[:, 2]] - out[Q[:, 0]])[:, 1].mean()
    Qo = Q if fn > 0 else Q[:, ::-1]
    o = nx * nz
    ring = np.concatenate([idx[0], idx[1:, -1], idx[-1, -2::-1], idx[-2:0:-1, 0]])
    nr = np.roll(ring, -1)
    side = np.stack([ring, nr, nr + o, ring + o], 1)
    if fn > 0:
        pass
    else:
        side = side[:, ::-1]
    side = side[:, ::-1]
    return np.concatenate([out, inn]), np.concatenate([Qo, Qo[:, ::-1] + o, side]), (nx, nz)


def superhero(rig, B, A):
    """A bright suit with a cape, boots and gloves: A suit, B cape and trunks, C boots, gloves and the sign."""
    T = Tailor(rig)
    K, J, F = T.k, T.J, T.F
    z0 = T.zn - 0.120 * K

    def det(P, N, o):
        z = P[:, 2]
        # the trunks
        d = T.zh - 0.016 * K - 0.75 * np.maximum(np.abs(P[:, 0]) - 0.040 * K, 0) * -1 - z
        top = T.zh + 0.080 * K
        tr = np.maximum(d, z - top)
        dab(o, np.arange(len(P)), (1, 1, 1), region="B", k=np.clip(0.5 - tr / 0.0009, 0, 1))
        seam(o, d, 0.0013 * K, 0.35, z < top)
        # the sign on the chest: a star in a circle
        on = np.flatnonzero((N[:, 1] < -0.2) & (np.abs(P[:, 0]) < 0.085 * K) & (np.abs(z - z0) < 0.08 * K))
        if len(on):
            q = np.hypot(P[on, 0], z[on] - z0) - 0.050 * K
            dab(o, on, WHITE, region=None, k=np.clip(0.5 - q / 0.0008, 0, 1), rough=0.45)
            dab(o, on, (1, 1, 1), region="B", k=np.clip(0.5 - (q + 0.0055 * K) / 0.0008, 0, 1))
            st = poly(P[on, 0] / (0.040 * K), (z[on] - z0 - 0.002 * K) / (0.040 * K), STAR5) * 0.040 * K
            dab(o, on, (0.99, 0.84, 0.22), region=None, k=np.clip(0.5 - st / 0.0008, 0, 1), rough=0.45)
        # seams that follow the muscles
        seam(o, np.where(z < z0 - 0.07 * K, np.abs(P[:, 0]) - 0.052 * K - 0.15 * (z - T.zh - 0.08 * K), 1), 0.0011 * K, 0.25, (N[:, 1] < 0) & (z > top))
        armseams(T, P, o, 0.2)
        x = (P[:, 0] + P[:, 2]) / (0.0042 * K)
        y = (P[:, 2] - P[:, 0]) / (0.0042 * K)
        o["rgb"] *= (1 + 0.035 * np.sin(x * math.pi) * np.sin(y * math.pi))[:, None]
    suit = Mat((1, 1, 1), 0.48, 0.0, "A", detail=det, grain=0.02, wash=1.1)
    g = 0.0040 * K
    T.legs(suit, grow=g, grow_end=g, seat=0.0035 * K, disp=lambda e: kneefolds(rig, e, h=0.0010, stack=False), endz=J["ankle_l"][2] + 0.112 * K)
    chest = lambda P: 0.0040 * K * (np.exp(-(((np.abs(P[:, 0]) - 0.044 * K) / (0.034 * K)) ** 2 + ((P[:, 2] - T.zn + 0.105 * K) / (0.030 * K)) ** 2)) * (P[:, 1] < 0))  # noqa: E731
    T.top(suit, grow=g, hem=T.zh - 0.02 * K, disp=plus(chest, trunkfolds(T, T.zh, 0.22, True)), sdisp=lambda e: elbowfolds(rig, e, h=0.0011, cuff=False), sgrow=0.0045 * K)
    gold = Mat((0.97, 0.78, 0.18), 0.42, 0.0, grain=0.02)
    T.band(T.zh + 0.071 * K, T.zh + 0.093 * K, gold, grow=0.0085 * K, tag="belt", rnd=0.004)
    F.ell((0, T.front(T.zh + 0.082 * K, 0.008 * K), T.zh + 0.082 * K), (0.019 * K, 0.0065 * K, 0.0155 * K), gold.but(rough=0.3), tag="buckle")
    collar(T, suit.but(detail=None), h=0.016, r=0.0475, lean=8, thick=0.0035)
    # the cape's clasps and its roll round the shoulders
    cl = Mat((1, 1, 1), 0.72, 0.0, "B", grain=0.04)
    for s in (1, -1):
        F.ell((s * 0.058 * K, T.front(T.zn - 0.034 * K, 0.0) + 0.010 * K, T.zn - 0.030 * K), (0.0105 * K, 0.006 * K, 0.0105 * K), gold.but(rough=0.3), tag="clasp")
        pts = np.array([(s * 0.058, -0.052, -0.029), (s * 0.084, -0.022, -0.004), (s * 0.090, 0.030, 0.000), (s * 0.066, 0.072, -0.004), (0, 0.088, -0.002)]) * K + [0, 0, T.zn]
        F.tube(pts, np.array([0.0085, 0.0125, 0.014, 0.014, 0.0145]) * K, cl, disp=None, tag="roll") if False else F.add(
            lambda P, pts=pts: geo.tube(P, pts, np.array([0.0085, 0.0125, 0.014, 0.014, 0.0145]) * K)[0] - 0.0016 * K * np.sin(geo.tube(P, pts, [0.01] * 5)[1] * 16 + P[:, 2] * 120), pts.min(0) - 0.02 * K, pts.max(0) + 0.02 * K, cl, tag="roll")
    neckhole(T, 0.0435)
    gloves(A, B, rig, "C", shaft=0.055, F=F, line_=(0.97, 0.78, 0.18))
    A.sculpt(F, 0.0026 * K, 6200)
    T.field()
    boots(T, "C", shaft=0.120, strap=False, wide=0.006, sole=Mat((0.16, 0.15, 0.16), 0.6), sole_h=0.014, grow=0.0005, rough=0.38)
    for e, s in SIDES:                                       # a gold rim
        an = J["ankle_" + e]
        T.F.add(lambda P, an=an: geo.torus(P, (an[0], an[1] + 0.002 * K, an[2] + 0.139 * K), rig.r["calf"] + 0.0155 * K, 0.0042 * K, rx(-6)), an + [-0.08 * K, -0.08 * K, 0.10 * K], an + [0.08 * K, 0.08 * K, 0.18 * K], gold, tag="rim")
    A.sculpt(T.F, 0.0022 * K, 2000)
    V, Q, _ = cape_sheet(rig)

    def cd(P, N, o):
        o["rgb"] *= (1 + 0.05 * NOISE.fbm(P * np.float32([60, 60, 8]), 2))[:, None]
        back = N[:, 1] > 0
        c = rig.cape["m"][2]
        on = np.flatnonzero(back & (np.abs(P[:, 0]) < 0.10 * K) & (np.abs(P[:, 2] - c[2]) < 0.12 * K))
        if len(on):
            d = poly(P[on, 0] / (0.078 * K), (P[on, 2] - c[2]) / (0.078 * K), STAR5) * 0.078 * K - 0.004 * K
            dab(o, on, (0.97, 0.80, 0.18), region=None, k=np.clip(0.5 - d / 0.0009, 0, 1))
        dab(o, ~back, (0.82, 0.82, 0.82), region="B")
        z1 = np.interp(np.abs(P[:, 0]), [0, rig.cape["l"][4][0]], [rig.cape["m"][4][2], rig.cape["l"][4][2]])
        stitch(o, P[:, 2] - z1 - 0.010 * K, P[:, 0], (0.97, 0.80, 0.18), k=0.7)
    A.skin(V, Q, cape_weights(rig)(V), Mat((1, 1, 1), 0.70, 0.0, "B", detail=cd, grain=0.03), density=0.8)


def fireman(T, word="BRANDWEER", main="A", band="B"):
    """A firefighter's coat and trousers with reflecting bands."""
    K, J, F = T.k, T.J, T.F
    S = 1.0 if T.R.kind == "child" else 1.35
    silver = (0.80, 0.82, 0.84)

    def tape(o, d, w, where):
        """A dyed band with a silver middle."""
        dd = np.where(where, d, 1.0)
        line(o, dd, w, (1, 1, 1), region=band)
        line(o, dd, w * 0.46, silver, region=None, rough=0.28)

    def legsd(P, N, o):
        for e, s in SIDES:
            tape(o, P[:, 2] - (J["ankle_" + e][2] + 0.070 * K * S), 0.0150 * K * S, P[:, 0] * s > 0)
            kn = J["knee_" + e]
            i = (P[:, 0] * s > 0) & (N[:, 1] < -0.1) & (np.abs(P[:, 2] - kn[2] - 0.004 * K) < 0.046 * K * S) & (np.abs(P[:, 0] - kn[0]) < 0.036 * K * S)
            o["rgb"][i] *= 0.74
            d, out = legline(T, P, N, e)
            seam(o, np.where(out, d, 1), 0.0012 * K, 0.3)

    hem = T.zh - 0.060 * K * S

    def coat(P, N, o):
        z = P[:, 2]
        tr = np.abs(P[:, 0]) < T.at(np.clip(z, T.zh, None))[0] + 0.030 * K
        tape(o, z - hem - 0.028 * K * S, 0.0150 * K * S, tr)
        tape(o, z - (T.zn - 0.150 * K * S), 0.0150 * K * S, tr & (z < T.zn - 0.10 * K * S))
        for e, s in SIDES:
            t, dy, out, near = sleeve(T, P, N, e)
            L = np.linalg.norm(J["wrist_" + e] - J["elbow_" + e]) + np.linalg.norm(J["elbow_" + e] - J["shoulder_" + e])
            tape(o, t - (L - 0.062 * K * S), 0.0135 * K * S, near & (P[:, 2] < J["shoulder_" + e][2] - 0.03 * K))
            # braces of tape over the shoulders, behind
        armseams(T, P, o)
        write(o, P, N, word, 0, T.zn - 0.090 * K * S, 0.182 * K * S, "back", (0.96, 0.90, 0.35), rough=0.4)
        write(o, P, N, "112", 0.052 * K * S, T.zn - 0.092 * K * S, 0.030 * K * S, "front", (0.96, 0.90, 0.35))
    T.legs(nylon(main, detail=legsd, rough=0.75), grow=0.0150 * K, grow_end=0.0230 * K, disp=lambda e: plus(kneefolds(T.R, e, h=0.0046 * S), drape(0.0020 * K, 20, 2)), endz=J["ankle_l"][2] + 0.014 * K, hollow=0.012 * K)
    t = T.top(nylon(main, detail=coat, rough=0.75), grow=0.0215 * K, hem=hem, disp=plus(trunkfolds(T, T.zh, 1.0 * S), drape(0.0024 * K, 15, 1)), sdisp=lambda e: plus(elbowfolds(T.R, e, h=0.0044 * S), drape(0.0016 * K, 22, 5)),
              sgrow=0.0185 * K, hemr=0.004)
    for e, (c, d, r) in t["ends"].items():
        F.cap(c - d * 0.016 * K, c + d * 0.03, r - 0.006 * K, r - 0.005 * K, cut=True, k=0.002)
    # the flap over the zip with snap hooks, pockets
    y = lambda z, g: T.front(z, g)  # noqa: E731
    zs = np.linspace(hem + 0.004 * K, T.zn - 0.030 * K, 14)
    F.ribbon([(0.004 * K, y(max(z, T.zh), 0.0235 * K), z) for z in zs], 0.0165 * K * S, 0.0030 * K, (0, -1, 0), nylon(main, rgb=(0.92, 0.92, 0.92), rough=0.75), tag="flap")
    for z in np.linspace(hem + 0.075 * K * S, T.zn - 0.075 * K * S, 3):
        F.box((0.004 * K, y(max(z, T.zh), 0.0280 * K), z), (0.0140 * K * S, 0.0028 * K, 0.0055 * K * S), 0.002 * K, STEEL, tag="hook")
    for s in (1, -1):
        zc = hem + 0.085 * K * S
        c = np.array([s * 0.066 * K * S, 0, zc])
        gy = T.front(max(zc, T.zh), 0.022 * K) + 0.016 * K * S
        F.box((c[0], gy, zc), (0.026 * K * S, 0.011 * K, 0.026 * K * S), 0.006 * K, nylon(main, rgb=(0.95, 0.95, 0.95), rough=0.75), R=rz(s * 27), tag="pocket", k=0.004 * K)
        F.box((c[0] * 1.01, gy - 0.004 * K, zc + 0.020 * K * S), (0.0275 * K * S, 0.011 * K, 0.010 * K * S), 0.004 * K, nylon(main, rgb=(0.88, 0.88, 0.88), rough=0.75), R=rz(s * 27), tag="pocket")
    collar(T, nylon(band, rough=0.75), h=0.036, r=0.056, lean=12, thick=0.0070, gap=0.010)
    neckhole(T)


def firefighter(rig, B, A):
    T = Tailor(rig)
    fireman(T)
    A.sculpt(T.F, 0.0028 * T.k, 9000)
    T.field()
    K, J = T.k, T.J

    def stripe(P, N, o):
        for e, s in SIDES:
            an, ball = J["ankle_" + e], J["ball_" + e]
            line(o, np.where(P[:, 0] * s > 0, P[:, 2] - an[2] - 0.028 * K, 1), 0.0060 * K, (0.95, 0.80, 0.20), region=None)
            dab(o, (P[:, 0] * s > 0) & (P[:, 1] < ball[1] - 0.010 * K) & (P[:, 2] < 0.05 * K), (0.95, 0.80, 0.20), region=None)
    boots(T, "C", shaft=0.016, strap=False, detail=stripe, grow=0.004, rough=0.34)
    A.sculpt(T.F, 0.0022 * K, 2000)
    hands(A, B, rig, skin_mat())


def astronaut(rig, B, A):
    """A white space suit with a life-support pack: A suit, B bands and pack, C boots and gloves."""
    T = Tailor(rig)
    K, J, F = T.k, T.J, T.F
    grey = Mat((0.55, 0.57, 0.60), 0.45, 0.4, grain=0.02)

    def det(P, N, o):
        for e, s in SIDES:
            t, dy, out, near = sleeve(T, P, N, e)
            for c in (0.072, 0.094):
                line(o, np.where(near, t - c * K, 1), 0.0062 * K, (1, 1, 1), region="B")
            z = P[:, 2] - J["hip_" + e][2]
            for c in (-0.118, -0.140):
                line(o, np.where(P[:, 0] * s > 0, z - c * K, 1), 0.0062 * K, (1, 1, 1), region="B")
        armseams(T, P, o, 0.2)
        # a flag-like patch and the name of the mission
        disc(o, P, N, 0.062 * K, T.zn - 0.074 * K, 0.0175 * K, "front", (0.12, 0.22, 0.48), ring=(0.95, 0.80, 0.30))
        sign(o, P, N, STAR5, 0.062 * K, T.zn - 0.074 * K, 0.0095 * K, "front", WHITE)
    suit = nylon("A", detail=det, rough=0.72)

    def rings(a, b, n, h, w):                             # the bellows at the joints
        a, b = np.asarray(a), np.asarray(b)
        return folds(a, b, [(i / (n - 1), h * K, w * K, 0, 0, 1.0) for i in range(n)])
    arm = lambda e: plus(rings(J["shoulder_" + e] + (J["elbow_" + e] - J["shoulder_" + e]) * 0.74, J["elbow_" + e] + (J["wrist_" + e] - J["elbow_" + e]) * 0.28, 5, 0.0046, 0.0058), drape(0.0018 * K, 20, 5))  # noqa: E731
    leg = lambda e: plus(rings(J["knee_" + e] + [0, 0, 0.050 * K], J["knee_" + e] - [0, 0, 0.050 * K], 6, 0.0050, 0.0062), drape(0.0020 * K, 18, 2))  # noqa: E731
    T.legs(suit, grow=0.0215 * K, grow_end=0.0270 * K, disp=leg, endz=J["ankle_l"][2] + 0.026 * K, seat=0.016 * K)
    t = T.top(suit, grow=0.0250 * K, hem=T.zh - 0.02 * K, disp=plus(trunkfolds(T, T.zh, 0.9, True), drape(0.0020 * K, 16, 1)), sdisp=arm, sgrow=0.0235 * K, sleeve_end=0.004 * K)
    T.band(T.zh + 0.066 * K, T.zh + 0.094 * K, nylon("B", rough=0.6), grow=0.0285 * K, rnd=0.005, tag="belt")
    for e, (c, d, r) in t["ends"].items():                   # the rings the gloves lock on
        F.add(lambda P, c=c, d=d, r=r: smax(np.abs(geo.length(np.cross(P - c, np.float32(d))) - (r + 0.0005 * K)) - 0.0060 * K, np.abs((P - c) @ np.float32(d) - 0.001 * K) - 0.0085 * K, 0.002 * K), c - r - 0.03 * K, c + r + 0.03 * K,
              grey, tag="ring")
    # neck ring
    n = T.zn
    F.add(lambda P: geo.torus(P, (0, 0.010 * K, n + 0.000 * K), 0.077 * K, 0.0085 * K, rx(6), 1.0, 1.0), (-0.1 * K, -0.1 * K, n - 0.03 * K), (0.1 * K, 0.12 * K, n + 0.03 * K), grey, tag="neckring")
    F.add(lambda P: geo.torus(P, (0, 0.010 * K, n - 0.012 * K), 0.079 * K, 0.0060 * K, rx(6), 1.0, 1.0), (-0.1 * K, -0.1 * K, n - 0.04 * K), (0.1 * K, 0.12 * K, n + 0.03 * K), nylon("B"), tag="neckring")
    # control box on the chest

    def panel(P, N, o):
        z = P[:, 2] - (T.zn - 0.150 * K)
        x = P[:, 0]
        f = N[:, 1] < -0.5
        d = np.maximum(np.abs(x + 0.016 * K) - 0.0150 * K, np.abs(z - 0.006 * K) - 0.0090 * K)
        dab(o, f & (d < 0), (0.10, 0.42, 0.55), region=None, rough=0.15)
        g_ = f & (d < 0) & (np.abs(z - 0.006 * K - 0.004 * K * np.sin(x * 420)) < 0.0011 * K)
        dab(o, g_, (0.55, 1.0, 0.85), region=None)
        for i, c in enumerate(((0.90, 0.20, 0.16), (0.98, 0.78, 0.15), (0.25, 0.75, 0.35))):
            dab(o, f & (np.hypot(x - (0.011 + 0.0125 * i) * K, z - 0.008 * K) < 0.0048 * K), c, region=None, rough=0.25)
            dab(o, f & (np.maximum(np.abs(x - (0.011 + 0.0125 * i) * K) - 0.0042 * K, np.abs(z + 0.008 * K) - 0.0025 * K) < 0), (0.25, 0.27, 0.30), region=None)
    yb = T.front(T.zn - 0.150 * K, 0.025 * K)
    F.box((0, yb - 0.006 * K, T.zn - 0.150 * K), (0.046 * K, 0.0125 * K, 0.023 * K), 0.005 * K, Mat((0.88, 0.89, 0.90), 0.45, detail=panel, grain=0.02), tag="panel")
    # the pack, with a stripe, lamps and two hoses to the chest

    def packd(P, N, o):
        z = P[:, 2] - (T.zn - 0.135 * K)
        b = N[:, 1] > 0.5
        line(o, np.where(b, z - 0.052 * K, 1), 0.0080 * K, (1, 1, 1), region="B")
        line(o, np.where(b, z + 0.066 * K, 1), 0.0035 * K, (1, 1, 1), region="B")
        seam(o, np.where(b, np.abs(P[:, 0]) - 0.046 * K, 1), 0.0012 * K, 0.4, np.abs(z) < 0.042 * K)
        if b.any():
            sign(o, P, N, STAR5, 0, T.zn - 0.145 * K, 0.030 * K, "back", (1, 1, 1), region="B")
    pk = Mat((0.93, 0.94, 0.95), 0.45, detail=packd, grain=0.02)
    yk = T.backy(T.zn - 0.14 * K, 0.025 * K)
    F.box((0, yk + 0.026 * K, T.zn - 0.135 * K), (0.078 * K, 0.034 * K, 0.098 * K), 0.016 * K, pk, tag="pack")
    F.box((0, yk + 0.030 * K, T.zn - 0.026 * K), (0.050 * K, 0.024 * K, 0.014 * K), 0.008 * K, grey, tag="pack")
    for s in (1, -1):
        F.ell((s * 0.056 * K, yk + 0.050 * K, T.zn - 0.048 * K), (0.010 * K, 0.010 * K, 0.010 * K), Mat((0.95, 0.35, 0.15), 0.2), tag="lamp")
        F.cap((s * 0.090 * K, yk + 0.018 * K, T.zn - 0.20 * K), (s * 0.090 * K, yk + 0.018 * K, T.zn - 0.095 * K), 0.0165 * K, 0.0165 * K, Mat((1, 1, 1), 0.35, 0.0, "B"), tag="tank")
        hose = [(s * 0.084 * K, yk + 0.010 * K, T.zn - 0.150 * K), (s * 0.140 * K, 0.030 * K, T.zn - 0.175 * K), (s * 0.128 * K, yb + 0.045 * K, T.zn - 0.178 * K), (s * 0.072 * K, yb - 0.004 * K, T.zn - 0.166 * K), (s * 0.044 * K, yb - 0.006 * K, T.zn - 0.156 * K)]
        from heads import bez
        hp = bez(hose, np.linspace(0, 1, 13))
        F.add(lambda P, hp=hp: geo.tube(P, hp, [0.0075 * K] * 13)[0] - 0.0011 * K * np.sin(geo.tube(P, hp, [0.01] * 13)[1] * 150), hp.min(0) - 0.012 * K, hp.max(0) + 0.012 * K, Mat((0.42, 0.44, 0.47), 0.6), tag="hose")
    neckhole(T, 0.052)
    A.sculpt(F, 0.0028 * K, 9800)
    T.field()
    boots(T, "C", shaft=0.024, grow=0.009, sole=Mat((0.30, 0.31, 0.33), 0.75), sole_h=0.028, rough=0.6)
    A.sculpt(T.F, 0.0022 * K, 2000)
    gloves(A, B, rig, "C", rough=0.7)


def football(rig, B, A):
    """Football kit: striped shirt with number 10, shorts, long socks, boots with studs."""
    T = Tailor(rig)
    K, J, F = T.k, T.J, T.F

    def sd(P, N, o):
        for e, s in SIDES:
            d, out = legline(T, P, N, e)
            line(o, np.where(out, d, 1), 0.0085 * K, (1, 1, 1), region="A")
        write(o, P, N, "10", -0.052 * K, J["knee_l"][2] + 0.085 * K, 0.026 * K, "front", (1, 1, 1), region="A")
    T.legs(nylon("B", detail=sd, rough=0.62), grow=0.0175 * K, end="short", disp=lambda e: plus(kneefolds(rig, e, stack=False, h=0.0034), drape(0.0020 * K, 22, 4)), hollow=0.014 * K, endz=J["knee_l"][2] + 0.052 * K)

    def shirt(P, N, o):
        x = P[:, 0] / (0.0245 * K)
        st = np.abs(((x + 0.5) % 2.0) - 1.0)
        tr = (np.abs(P[:, 0]) < 0.0735 * K) & (np.abs(N[:, 1]) > 0.30)       # plain flanks and sleeves
        k = np.clip(0.5 + (st - 0.5) * 0.0245 * K / 0.0009, 0, 1) * tr
        back = N[:, 1] > 0.25
        z0 = T.zn - 0.158 * K
        plate = np.maximum(np.abs(P[:, 0]) - 0.064 * K, np.abs(P[:, 2] - z0) - 0.054 * K)      # calm ground behind the number
        k = np.where(back & (plate < 0.0), 0, k)
        dab(o, np.arange(len(P)), (1, 1, 1), region="B", k=k)
        write(o, P, N, "10", 0, z0, 0.104 * K, "back", WHITE)
        disc(o, P, N, 0.050 * K, T.zn - 0.088 * K, 0.0150 * K, "front", WHITE, ring=(0.1, 0.1, 0.12))
        sign(o, P, N, STAR5, 0.050 * K, T.zn - 0.088 * K, 0.0095 * K, "front", (0.95, 0.70, 0.12))
        for e, s in SIDES:
            t, dy, out, near = sleeve(T, P, N, e)
            line(o, np.where(near & armside(T, P, e), t - 0.086 * K, 1), 0.0060 * K, (1, 1, 1), region="B")
        armseams(T, P, o)
    T.top(nylon("A", detail=shirt, rough=0.66, bump=weave(0.0040, 0.0001)), grow=0.0135 * K, hem=T.zh - 0.016 * K, sleeve="short", disp=plus(trunkfolds(T, T.zh, 1.0), drape(0.0024 * K, 16, 7)), sdisp=lambda e: drape(0.0020 * K, 30, 3), sgrow=0.0165 * K,
          sleeve_end=0.096 * K)
    collar(T, nylon("B"), h=0.011, r=0.0535, lean=14, thick=0.0042, zoff=-0.006)
    neckhole(T, 0.046)
    A.sculpt(F, 0.0028 * K, 6400)
    T.field()

    def shoe(P, N, o):
        for e, s in SIDES:
            an = J["ankle_" + e]
            for c in (0.0, 0.012, 0.024):
                d = (P[:, 1] - an[1] + 0.030 * K + c * K) + 0.6 * (P[:, 2] - 0.035 * K)
                line(o, np.where((P[:, 0] * s > 0) & (np.abs(N[:, 0]) > 0.35) & (P[:, 2] < 0.066 * K), d, 1), 0.0030 * K, WHITE, region=None)
    stud = Mat((0.95, 0.95, 0.94), 0.5)
    m = Mat((1, 1, 1), 0.40, 0.0, "C", detail=shoe, grain=0.03)
    T.shoes(m, stud, cap=None, lace=Mat((0.95, 0.95, 0.93), 0.85), trim=m.but(rgb=(0.85, 0.85, 0.85), detail=None), sole_h=0.015)
    for e, s in SIDES:
        an, kn = J["ankle_" + e], J["knee_" + e]
        cf = kn + (an - kn) * 0.30 + [0, 0.006 * K, 0]

        def sk(P, N, o, an=an, kn=kn):
            for c in (0.034, 0.050):
                line(o, P[:, 2] - (kn[2] - c * K), 0.0048 * K, (1, 1, 1), region="B")
        r = rig.r
        top = kn[2] - 0.020 * K
        T.F.add(lambda P, an=an, cf=cf, kn=kn: smax(smin(capsule(P, kn + [0, 0.004 * K, 0], cf + [0, 0.005 * K, 0], r["knee"] + 0.0075 * K, r["calf"] + 0.0085 * K), capsule(P, cf + [0, 0.005 * K, 0], an, r["calf"] + 0.0085 * K, r["ankle"] + 0.0045 * K), 0.02 * K), P[:, 2] - top, 0.004 * K),
                np.minimum(an, kn) - 0.07 * K, np.maximum(an, kn) + 0.07 * K, cotton(region="A", detail=sk, bump=ribs(an, kn, 0.005, 0.0004)), tag="sock", bias=0.0005)
        T.F.add(lambda P, an=an, kn=kn: np.maximum(geo.ellipsoid(P, (kn[0], cf[1] - r["calf"] - 0.002 * K, (an[2] + top) / 2 + 0.01 * K), (0.026 * K, 0.010 * K, 0.060 * K)), -1), an - 0.1 * K, kn + 0.06 * K, cotton(region="A", rgb=(0.97, 0.97, 0.97)), k=0.012 * K, tag="sock")
    A.sculpt(T.F, 0.0021 * K, 3800, density=1.05)
    hands(A, B, rig, skin_mat(), cut=0.050, what="arm", dens=0.95)
    bare_legs(A, B, rig, skin_mat(), cut=0.165, dens=0.7, low=0.205, hem=0.052)


SKIN = (.89, .68, .55)
OUTFITS = {       # name: (maker, default tints: main, second, shoes, skin)
    "hoodie": (hoodie, ((.80, .11, .10), (.23, .335, .50), (.10, .24, .62), SKIN)),
    "tee": (tee, ((.13, .50, .74), (.20, .22, .28), (.86, .22, .16), SKIN)),
    "racing": (racing, ((.85, .12, .10), (.95, .95, .93), (.10, .10, .12), SKIN)),
    "pilot": (pilot, ((.42, .25, .14), (.22, .28, .40), (.30, .18, .10), SKIN)),
    "swim": (swim, ((.10, .16, .26), (.10, .55, .68), (.98, .62, .12), SKIN)),
    "superhero": (superhero, ((.20, .16, .52), (.96, .42, .08), (.96, .42, .08), SKIN)),
    "firefighter": (firefighter, ((.11, .14, .24), (.93, .88, .18), (.08, .08, .09), SKIN)),
    "astronaut": (astronaut, ((.94, .94, .93), (.90, .32, .10), (.72, .74, .78), SKIN)),
    "football": (football, ((.95, .45, .08), (.12, .14, .22), (.12, .14, .16), SKIN)),
}
