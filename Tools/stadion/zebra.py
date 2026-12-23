"""The mascot of the stadium: a zebra in a golden shirt with a scarf, somebody in a big soft suit, on the bones of the children of the teams, so
that it can do all their movements (passen.py). Everything has its own colours: M_Speler dyes nothing on it. Made by spelers.py (o_zebra)."""
import numpy as np

import geo
import paint
from geo import capsule, ellipsoid, smax, smin
from paint import Mat, dab
from rig import SIDES
from wear import Tailor, line, star

FUR, INK, GOLD = (.95, .945, .925), (.045, .045, .050), (.97, .70, .06)


def bars(o, w, pitch, soft=.14, share=.02, k=1.0):
    """Black stripes: w in metres along the pattern."""
    s = np.sin(2 * np.pi * w / pitch)
    a = np.clip((s - share) / soft + .5, 0, 1) * k
    i = a > 0
    if i.any():
        dab(o, i, INK, k=a[i])


def fluff(amp=.0011, freq=70.):
    return lambda P: amp * geo.NOISE.fbm(P * freq * np.float32((1, 1, .45)), 2)


def ringed(a, b, pitch, shift=0.):
    a, b = np.asarray(a, float), np.asarray(b, float)
    d = (b - a) / np.linalg.norm(b - a)

    def det(P, N, o):
        bars(o, (P - a) @ d + .010 * geo.NOISE(P * 13.) + shift, pitch)
    return Mat(FUR, .92, detail=det, bump=fluff(), grain=.03)


def body(T, rig):
    F, K, J = T.F, rig.k, rig.J
    # ---- the golden shirt over a round belly
    hem = J["hip_l"][2] - .010 * K

    def torso(P):
        d = T.trunk(P, .030 * K)
        d = smin(d, ellipsoid(P, (0, -.012 * K, .715 * K), (.148 * K, .132 * K, .165 * K)), .05 * K)
        return smax(d, hem - P[:, 2], .012 * K)

    def shirt(P, N, o):
        x, y, z = P[:, 0], P[:, 1], P[:, 2]
        front = N[:, 1] < -.15
        s = -star(x / (.066 * K), (z - .775 * K) / (.066 * K))              # below zero inside
        dab(o, front & (s < .16), INK)
        dab(o, front & (s < 0), FUR)
        back = N[:, 1] > .15                                       # a football on his back
        r = np.hypot(x, z - .775 * K) / K
        dab(o, back & (r < .078), INK)
        dab(o, back & (r < .072), FUR)
        ang = np.arctan2(x, z - .775 * K)
        dab(o, back & (star(x / (.026 * K), (z - .775 * K) / (.026 * K), 5, .82) > 0), INK)
        for i in range(5):
            t = i * 2 * np.pi / 5
            cx, cz = .056 * K * np.sin(t), .775 * K + .056 * K * np.cos(t)
            dab(o, back & (r < .072) & (np.hypot(x - cx, z - cz) < .016 * K), INK)
        del ang
        line(o, z - hem - .016 * K, .0075 * K, INK)
        line(o, z - hem - .034 * K, .0030 * K, INK)
    gold = Mat(GOLD, .72, detail=shirt, grain=.03)
    F.add(torso, (-.20 * K, -.20 * K, hem - .02), (.20 * K, .20 * K, 1.0 * K), gold, tag="shirt")
    for e, s in SIDES:
        sh, el, wr = J["shoulder_" + e], J["elbow_" + e], J["wrist_" + e]
        cut = sh + (el - sh) * .62
        d = (el - sh) / np.linalg.norm(el - sh)

        def cuff(P, N, o, sh=sh, d=d, L=np.linalg.norm(cut - sh)):
            line(o, (P - sh) @ d - L - .036 * K, .009 * K, INK)
        F.cap(sh, cut, .058 * K, .064 * K, gold.but(detail=cuff), k=.035 * K, tag="sleeve")
        F.cap(sh + (el - sh) * .4, el, .050 * K, .050 * K, ringed(sh, el, .062 * K), k=.004 * K, tag="arm")
        F.cap(el, wr, .050 * K, .056 * K, ringed(el, wr, .062 * K, .02), k=.012 * K, tag="arm")
        # mitts: black hooves with a thumb, a white pad inside
        dw = (wr - el) / np.linalg.norm(wr - el)
        c = wr + dw * .056 * K
        R = geo.align((0, 0, -1.), dw)
        W = "hand_" + e
        hoof = Mat(INK, .38, grain=.02)
        F.ell(c, (.044 * K, .058 * K, .068 * K), hoof, R=R, k=.006 * K, W=W, tag="hoof")
        t = c + np.array([-s * .004, -.050, .012]) * K
        F.cap(t, t + (dw * .030 + np.array([0, -.022, 0])) * K, .021 * K, .023 * K, hoof, k=.014 * K, W=W, tag="hoof")
        F.ring(wr + dw * .004 * K, .050 * K, .013 * K, Mat(FUR, .92, bump=fluff(.002, 60.)), R=geo.align((0, 0, 1.), dw), k=.004 * K, W=W, tag="tuft")
        # ---- legs: black shorts, striped fur, golden boots
        hp, kn, an = J["hip_" + e], J["knee_" + e], J["ankle_" + e]
        mid = hp + (kn - hp) * .62

        def side(P, N, o, s=s, z0=mid[2]):
            dab(o, (np.abs(P[:, 1] - .004) < .012 * K) & (N[:, 0] * s > .4), GOLD)
            line(o, P[:, 2] - z0 + .055 * K, .006 * K, GOLD)
        F.cap(hp, mid, .078 * K, .080 * K, Mat(INK, .8, detail=side, grain=.03), k=.020 * K, tag="shorts")
        F.cap(mid, kn, .060 * K, .056 * K, ringed(hp, kn, .066 * K, .012), k=.004 * K, tag="leg")
        F.cap(kn, an, .056 * K, .048 * K, ringed(kn, an, .066 * K, .03), k=.010 * K, tag="leg")
        heel, tip = J["heel_" + e], J["tip_" + e]
        m = (heel + tip) / 2

        def boot(P, N, o, y0=tip[1], z1=.030 * K):
            dab(o, P[:, 2] < z1, FUR)
            line(o, P[:, 2] - z1, .0028 * K, INK)
            for q in (.052, .068, .084):
                dab(o, (np.abs(P[:, 1] - y0 - q * K) < .0045 * K) & (N[:, 2] > .35), FUR)
        F.add(lambda P, m=m: smax(ellipsoid(P, (m[0], m[1] - .004 * K, .040 * K), (.055 * K, .132 * K, .066 * K)), -P[:, 2] + .001, .008 * K),
              (m[0] - .07 * K, m[1] - .15 * K, 0), (m[0] + .07 * K, m[1] + .14 * K, .12 * K), Mat(GOLD, .42, detail=boot, grain=.02), k=.010 * K, tag="boot")
        F.ring((an[0], an[1], .098 * K), .042 * K, .011 * K, Mat(FUR, .92, bump=fluff(.002, 60.)), k=.004 * K, tag="tuft")
    # ---- the tail
    F.tube(np.array([(0, .118, .640), (0, .185, .640), (0, .232, .585), (0, .245, .510)]) * K, np.array([.017, .015, .014, .015]) * K, ringed((0, .1, .66), (0, .25, .5), .040 * K), k=.012 * K, W="pelvis", tag="tail")
    F.ell(np.array((0, .247, .455)) * K, np.array((.030, .030, .062)) * K, Mat(INK, .95, bump=fluff(.004, 45.)), k=.010 * K, W="pelvis", tag="tail")

    # ---- the scarf
    def bands(P, N, o):
        w = np.arctan2(P[:, 0], -P[:, 1]) * .10
        bars(o, np.where(P[:, 2] > .895 * K, w, P[:, 2]), .050 * K, .10)
    wool = Mat(FUR, .95, detail=bands, bump=fluff(.0014, 90.), grain=.05)
    F.ring((0, .006 * K, .945 * K), .088 * K, .036 * K, wool, sy=.92, k=.004 * K, W="chest", tag="scarf")
    # its end lies on his belly, wherever that goes: a layer over the shirt
    def end(P, lo=.742 * K, hi=.945 * K, half=.034 * K, comb=False):
        x, z = P[:, 0] - .060 * K - (.94 * K - P[:, 2]) * .06, P[:, 2]
        d = np.maximum(np.maximum(np.abs(x) - half, np.maximum(z - hi, lo - z)), P[:, 1] + .02 * K)
        if comb:
            d = np.maximum(d, np.abs((x / (.0113 * K)) % 1 - .5) * .0113 * K - .0040 * K)
        return smax(np.abs(torso(P) - .013 * K) - (.0085 if comb else .0125) * K, d, (.003 if comb else .008) * K)
    box = (-.02 * K, -.24 * K, .69 * K), (.14 * K, 0, .97 * K)
    F.add(end, *box, wool, k=.002 * K, tag="scarf")
    F.add(lambda P: end(P, .708 * K, .748 * K, comb=True), *box, Mat(FUR, .95), k=.001 * K, tag="scarf")


def head(F, H, K):
    """In the space of the figure; H: the joint of the head. All of it follows one bone."""
    F.W = "head"
    z0 = H[2] - 1.033 * K

    def at(x, y, z):
        return np.array((x * K, y * K + H[1] - .010 * K, z * K + z0))
    nose, mid = at(0, -.225, 1.112), at(0, 0, 1.205)[2]

    def face(P, N, o):
        x, y, z = P[:, 0], P[:, 1], P[:, 2]
        d = np.linalg.norm((P - nose) * np.float32((1.15, 1., 1.)), axis=1)
        k = np.clip((d - .125 * K) / (.02 * K), 0, 1)
        b = np.clip((y - nose[1] - .21 * K) / (.17 * K), 0, 1)                   # behind the ears they go round him instead of away from his nose
        b = b * b * (3 - 2 * b)
        far = np.where(d < .27 * K, d, .27 * K + .07 * K * np.tanh((d - .27 * K) / (.07 * K)))
        bars(o, far + .30 * np.abs(x) * (1 - b) - (z - mid) * .95 * b + .012 * geo.NOISE(P * 9.), .058 * K, .16, .10, k)
        q = np.clip((.112 * K - d) / (.018 * K), 0, 1)                       # the soft grey nose
        i = q > 0
        dab(o, i, (.25, .24, .26), k=q[i])
        for s in (-1, 1):                                                     # nostrils
            c = at(s * .036, 0, 1.140)
            dab(o, (((x - c[0]) / (.0145 * K)) ** 2 + ((z - c[2]) / (.0105 * K)) ** 2 < 1) & (y < nose[1] - .035 * K), (.05, .04, .05))
        # a big laugh
        c = at(0, 0, 1.094)
        u, v = (x - c[0]) / (.074 * K), (z - c[2]) / (.052 * K)
        front = y < nose[1] + .005 * K
        curve = v - .42 * u * u
        m = front & (u * u + v * v < 1.) & (curve < 0)
        dab(o, m, (.36, .05, .07), rough=.5)
        dab(o, m & (u * u * .8 + ((v + .95) / .62) ** 2 < 1.), (.95, .42, .48), rough=.45)
        dab(o, m & (curve > -.20) & (np.abs(u) < .80), (.97, .97, .95), rough=.35)
        line(o, np.where(front & (np.abs(u) < 1.08) & (v < .7), curve * .052 * K, 1), .0035 * K, INK)
        # blushing cheeks
        for s in (-1, 1):
            c = at(s * .118, -.105, 1.150)
            r = np.linalg.norm(P - c, axis=1)
            dab(o, r < .06 * K, (.98, .55, .60), k=(.75 * np.clip((.034 * K - r) / (.016 * K), 0, 1))[r < .06 * K])
    fur = Mat(FUR, .92, detail=face, bump=fluff(.0009, 80.), grain=.03)
    F.ell(at(0, .020, 1.205), np.array((.148, .150, .158)) * K, fur, tag="head")
    F.cap(at(0, -.080, 1.152), at(0, -.205, 1.112), .106 * K, .094 * K, fur, k=.060 * K, tag="head")
    F.cap(at(0, .030, 1.070), at(0, .010, .980), .085 * K, .080 * K, fur, k=.04 * K, tag="head")
    for s in (-1, 1):
        c = at(s * .066, -.104, 1.268)

        def eye(P, N, o, c=c, s=s):
            x, z = P[:, 0] - c[0], P[:, 2] - c[2]
            px = -s * .009 * K                                                # they look at whoever stands before him
            r = np.hypot((x - px) / .84, z + .002 * K)
            dab(o, r < .0330 * K, (.20, .10, .045), rough=.12)
            dab(o, r < .0255 * K, (.015, .012, .015), rough=.10)
            dab(o, np.hypot(x - px + .010 * K, z - .013 * K) < .0085 * K, (1, 1, 1), rough=.1)
            dab(o, np.hypot(x - px - .009 * K, z + .012 * K) < .0040 * K, (1, 1, 1), rough=.1)
        F.ell(c, np.array((.047, .040, .056)) * K, Mat((.97, .97, .96), .14, detail=eye, grain=.0, wash=.3), k=0., bias=.0008, tag="eye")
        F.tube([at(s * .040, -.077, 1.322), at(s * .069, -.090, 1.331), at(s * .101, -.092, 1.309)], np.array([.0070, .0095, .0065]) * K, Mat(INK, .9), k=.004 * K, tag="brow")
        R = geo.ry(s * 24) @ geo.rx(-8)
        e = at(s * .118, .040, 1.388)

        def inner(P, N, o, e=e, R=R):
            q = (P - e) @ R
            dab(o, (q[:, 1] < -.004 * K) & ((q[:, 0] / (.026 * K)) ** 2 + ((q[:, 2] + .006 * K) / (.056 * K)) ** 2 < 1), (.96, .60, .62))
            dab(o, q[:, 2] > .050 * K, INK)
        F.ell(e, np.array((.043, .024, .080)) * K, Mat(FUR, .92, detail=inner, bump=fluff(.0009, 80.)), R=R, k=.022 * K, tag="ear")
    # ---- the mane: a brush from the forehead down to the neck
    pts = [at(0, -.075, 1.372), at(0, -.010, 1.412), at(0, .075, 1.405), at(0, .145, 1.345), at(0, .180, 1.255), at(0, .172, 1.150), at(0, .135, 1.060)]
    ry_ = np.array([.018, .036, .044, .046, .044, .038, .024]) * K

    def brush(P):
        d, t = geo.tube(P, np.asarray(pts), ry_)[:2]
        teeth = .0065 * K * np.abs(np.sin(t * 46.))
        return smax(d + teeth, np.abs(P[:, 0]) - .021 * K, .010 * K)

    def alternating(P, N, o):
        t = geo.tube(P, np.asarray(pts), ry_)[1]
        bars(o, t, .135, .12, -.25)
    lo, hi = np.min(pts, 0) - .05 * K, np.max(pts, 0) + .05 * K
    F.add(brush, lo, hi, Mat(FUR, .95, detail=alternating, bump=fluff(.0016, 60.)), k=.006 * K, tag="mane")
    F.W = None


def build(A, rig, draft=False):
    K = rig.k
    T = Tailor(rig)
    body(T, rig)
    vox = (.0040 if draft else .0026) * K
    A.sculpt(T.F, vox, 9000, density=1.0)
    F = geo.Field()
    head(F, rig.J["head"], K)
    A.sculpt(F, vox, 9500, density=1.25)
    A.shade = paint.Shade([q["field"] for q in A.pieces if q["field"]], voxel=.010)


def look(OUT, M, clips):
    """Pictures: all round, and in some of the movements."""
    import os

    import proof
    import studio
    studio.reset()
    studio.gpu()
    c = {x["name"]: x for x in clips}
    tints = [(.05, .05, .055), (.95, .95, .94), (.5, .5, .5), (.9, .7, .6)]
    for i, y in enumerate((-20, -90, 160, 25)):
        proof.show(OUT, "o_zebra", tints, M=M[c["sta"]["first"] + 20], at=((i - 2.5) * 1.05, 0, 0), yaw=y)
    for i, (n, f) in enumerate((("zwaai", 14), ("juich", 12), ("dans", 30), ("dans", 74), ("klap", 10), ("wijs", 20), ("hoog", 12), ("draf", 6))):
        q = ((i + 2 - 2.5) * 1.05, 0, 0) if i < 2 else ((i - 2 - 2.5) * 1.05, 0, -1.75)
        proof.show(OUT, "o_zebra", tints, M=M[c[n]["first"] + f], at=q if i >= 2 else ((i + 4 - 2.5) * 1.05, 0, 0), yaw=-20 if n != "draf" else -70)
    proof.sheet(os.path.join(OUT, "kijk", "zebra.png"), 6.4, 1.75, -1.85, res=2000, samples=24)
