"""The cows: black and white, and red and white with small horns. One body, two coats, five clips."""
import math

import numpy as np

import asset
import geo
import paint
from beast import SIDES, TAU, Beast, bump, eyeball, finish, gait, s1, tuft
from geo import NOISE, ramp, rot, rx, ry, rz, unit
from paint import Mat, lin
from sea import mixc

JOINTS = [
    ("hips", None, (0, .56, 1.12)), ("loin", "hips", (0, .24, 1.12)), ("chest", "loin", (0, -.16, 1.10)), ("neck", "chest", (0, -.58, 1.12)), ("nape", "neck", (0, -.80, 1.26)), ("head", "nape", (0, -.98, 1.39)),
    ("jaw", "head", (0, -1.07, 1.30)), ("ear_l", "head", (.125, -1.00, 1.455)), ("ear_r", "head", (-.125, -1.00, 1.455)), ("lid_l", "head", (.112, -1.150, 1.420)), ("lid_r", "head", (-.112, -1.150, 1.420)),
    ("tail1", "hips", (0, .90, 1.27)), ("tail2", "tail1", (0, .965, 1.02)), ("tail3", "tail2", (0, .975, .74)),
]
for _e, _s in SIDES:
    JOINTS += [("arm_" + _e, "chest", (_s * .165, -.52, .90)), ("fore_" + _e, "arm_" + _e, (_s * .180, -.40, .70)), ("hand_" + _e, "fore_" + _e, (_s * .175, -.455, .41)), ("hoof_" + _e, "hand_" + _e, (_s * .175, -.440, .130)),
               ("thigh_" + _e, "hips", (_s * .165, .60, .98)), ("shin_" + _e, "thigh_" + _e, (_s * .195, .44, .74)), ("hock_" + _e, "shin_" + _e, (_s * .175, .70, .50)), ("toe_" + _e, "hock_" + _e, (_s * .175, .655, .130))]
J = {n: np.array(p, float) for n, _, p in JOINTS}


def flesh():
    T = [("hips", (0, .48, 1.0), (0, .74, 1.05), .26), ("loin", (0, .14, .94), (0, .36, .96), .30), ("chest", (0, -.42, .95), (0, -.06, .92), .31), ("neck", (0, -.62, 1.08), (0, -.74, 1.16), .20), ("nape", (0, -.82, 1.25), (0, -.93, 1.33), .15),
         ("head", (0, -1.06, 1.40), (0, -1.40, 1.24), .10), ("tail1", (0, .92, 1.25), (0, .965, 1.02), .03), ("tail2", J["tail2"], J["tail3"], .025), ("tail3", J["tail3"], (0, .98, .42), .045)]
    for e, s in SIDES:
        T += [("ear_" + e, (s * .15, -1.0, 1.455), (s * .30, -1.0, 1.43), .03), ("arm_" + e, (s * .18, -.50, .86), (s * .185, -.42, .74), .09), ("fore_" + e, (s * .18, -.41, .66), (s * .175, -.45, .45), .055),
              ("hand_" + e, (s * .175, -.455, .38), (s * .175, -.44, .17), .045), ("hoof_" + e, (s * .175, -.445, .10), (s * .175, -.47, .03), .055),
              ("thigh_" + e, (s * .17, .58, .92), (s * .195, .48, .76), .13), ("shin_" + e, (s * .195, .47, .71), (s * .178, .67, .53), .07), ("hock_" + e, (s * .175, .695, .47), (s * .175, .66, .17), .045), ("toe_" + e, (s * .175, .65, .10), (s * .175, .625, .03), .055)]
    return T


LEGS = {"fl": ("arm_l", "fore_l", "hand_l", "hoof_l", -.460), "fr": ("arm_r", "fore_r", "hand_r", "hoof_r", -.460), "hl": ("thigh_l", "shin_l", "hock_l", "toe_l", .635), "hr": ("thigh_r", "shin_r", "hock_r", "toe_r", .635)}
COATS = {"bont": dict(dark=(.055, .050, .052), light=(.93, .91, .87), seed=(3.1, .4, 1.7), share=-.12, horns=False, muzzle=(.80, .57, .52)),
         "rood": dict(dark=(.46, .215, .095), light=(.94, .91, .85), seed=(7.7, 2.9, .2), share=-.10, horns=True, muzzle=(.84, .62, .55)),
         "vlek": dict(dark=(.060, .055, .058), light=(.94, .92, .88), seed=(1.3, 5.6, 9.1), share=.06, horns=False, muzzle=(.80, .58, .53))}


def coat(k):
    B = COATS[k]

    def fn(P):
        """0 light, 1 dark."""
        P = np.asarray(P, np.float32)
        x, y, z = np.abs(P[:, 0]), P[:, 1], P[:, 2]
        f = NOISE.fbm(P * np.float32(26), 2)
        q = NOISE.fbm(P * np.float32((2.2, 2.0, 2.3)) + np.float32(B["seed"]), 2) + .020 * f
        d = ramp(q, B["share"] - .015, B["share"] + .015)
        head = ramp(-y, .86, .98) * ramp(z, 1.02, 1.10)
        blaze = ramp(.040 + .022 * np.sin(y * 9) + .008 * f + .05 * ramp(-y, 1.20, 1.32) - x, -.006, .006) * ramp(-y, 1.02, 1.06)
        d = d * (1 - head) + head * (1 - blaze)
        muz = ramp(-y + .02 * f, 1.30, 1.33) * head
        d = d * (1 - muz)
        d = d * ramp(z + .03 * f, .50, .56)                                          # white stockings
        d = d * (1 - (1 - ramp(z + .03 * f, .64, .70)) * ramp(y, -.40, -.30) * (1 - ramp(x, .16, .22)))   # and a white belly
        d = d * (1 - ramp(y, .93, .95) * (1 - ramp(z, .66, .72)))                        # the tip of the tail
        return d
    return fn


def sculpt(A, k):
    B = COATS[k]
    C = A.rig
    dark = coat(k)

    def hide(P, N, o):
        x, y, z = P[:, 0], P[:, 1], P[:, 2]
        d = dark(P)[:, None]
        n, f = NOISE.fbm(P * np.float32(5.0), 2), NOISE.fbm(P * np.float32((130, 46, 70)), 2)
        o["rgb"][:] = lin(B["light"]) * (1 - d) + lin(B["dark"]) * d
        o["rgb"] *= (1 + .10 * f + .07 * n)[:, None]
        mixc(o, (.58, .52, .42), .30 * (1 - ramp(z, .10, .46)) * (1 - d[:, 0]))             # a little dust on the legs
        o["rough"][:] = .80
        # the muzzle: bare, pink and damp
        mz = ramp(-y + .25 * (z - 1.225) + .010 * f, 1.432, 1.452)
        mixc(o, B["muzzle"], mz)
        sp = NOISE.fbm(P * np.float32(60), 2)
        mixc(o, (.22, .17, .17), .55 * mz * ramp(sp, .36, .44))
        o["rough"][:] = o["rough"] * (1 - mz) + .34 * mz
        for s in (1, -1):
            q = np.hypot((np.abs(s * x - .050)) / 1.25, (z - 1.262 - .35 * (s * x - .050)) * 1.35) + 3.0 * np.maximum(.024 - s * x, 0)
            mixc(o, (.10, .05, .05), np.clip((.0185 - q) / .005, 0, 1) * (s * x > .02) * (y < -1.44))
        # the mouth, a kind line that goes up at its end
        zz = np.interp(-y, [1.20, 1.28, 1.40, 1.52], [1.212, 1.184, 1.166, 1.160])
        mixc(o, (.10, .06, .06), .9 * np.exp(-((z - zz) / .0055) ** 2) * ramp(-y, 1.195, 1.215) * (N[:, 2] < .75))
        for s in (1, -1):
            e = np.linalg.norm((P - np.float32([s * .112, -1.150, 1.420])) * [1, .85, 1.1], axis=1)
            mixc(o, (.045, .038, .040), np.clip((.049 - e) / .006, 0, 1))
        ear = ramp(np.abs(x), .155, .185) * (z > 1.34) * ramp(-N[:, 1], .25, .65)
        mixc(o, (.80, .58, .53), .62 * ear)
    m = Mat((1, 1, 1), .8, detail=hide, grain=0.0, wash=.75, bump=lambda P: .0011 * NOISE.fbm(P * np.float32((150, 42, 80)), 2) + .004 * NOISE.fbm(P * np.float32(7), 2))

    def horny(P, N, o):
        n = NOISE.fbm(P * np.float32((30, 30, 120)), 2)
        o["rgb"][:] = lin((.21, .185, .165))
        o["rgb"] *= (1 + .25 * n)[:, None]
        mixc(o, (.42, .37, .31), ramp(P[:, 2], .055, .085))
        o["rough"][:] = .42
    hoofm = Mat((1, 1, 1), .4, detail=horny, grain=0.0, wash=.6)
    F = geo.Field()
    F.mat = m
    # the trunk: a deep chest, a round belly, a level back
    F.ell((0, -.36, .925), (.262, .36, .345), tag="chest")
    F.ell((0, .06, .885), (.330, .52, .330), k=.16)
    F.ell((0, .50, .960), (.285, .38, .305), k=.16)
    F.cap((0, -.44, 1.175), (0, .78, 1.180), .125, .115, k=.13)                             # the back
    F.ell((0, .80, 1.13), (.15, .13, .16), k=.10)
    for e, s in SIDES:
        F.ell((s * .205, .42, 1.200), (.075, .10, .060), k=.11)                                # hip bones
        F.ell((s * .105, .83, 1.185), (.050, .070, .060), k=.08)
        F.ell((s * .170, -.47, .960), (.115, .19, .270), k=.12)                                # shoulders
        F.ell((s * .060, -.12, .920), (.262, .40, .335), k=.16)
    # neck, dewlap
    F.cap((0, -.56, 1.090), (0, -.96, 1.330), .218, .138, k=.13)
    F.cap((0, -.62, .960), (0, -.92, 1.200), .115, .075, k=.12)
    F.ell((0, -.640, .860), (.046, .17, .140), k=.10)
    # the head: broad between the eyes, a long friendly nose
    F.ell((0, -1.055, 1.405), (.132, .150, .130), k=.07)
    F.ell((0, -1.000, 1.500), (.085, .070, .060), k=.05)                                        # the poll
    F.cap((0, -1.12, 1.385), (0, -1.40, 1.245), .112, .080, k=.055)
    F.ell((0, -1.425, 1.226), (.096, .074, .066), k=.050)                                       # the muzzle
    F.ell((0, -1.452, 1.250), (.088, .050, .040), k=.030)
    F.cap((0, -1.06, 1.300), (0, -1.38, 1.180), .092, .066, k=.045)                             # the jaw
    for e, s in SIDES:
        F.ell((s * .080, -1.080, 1.330), (.055, .105, .090), k=.050)                            # cheeks
        F.ell((s * .098, -1.128, 1.474), (.040, .052, .022), R=ry(s * 24), k=.032)              # brows
        F.ell((s * .117, -1.153, 1.420), (.040, .046, .042), k=.012, cut=True)
        F.ell((s * .050, -1.500, 1.262), (.018, .020, .011), R=ry(-s * 24), k=.012, cut=True)   # nostrils
        # ears: a leaf that opens to the front, a little down
        R = ry(s * 8) @ rz(s * -10)
        F.ell((s * .235, -1.000, 1.452), (.108, .026, .058), R=R, k=.030, tag="ear")
        F.ell((s * .245, -1.030, 1.455), (.082, .024, .038), R=R, k=.012, cut=True)
        if B["horns"]:
            hm = Mat((.86, .80, .68), .35, grain=.05, detail=lambda P, N, o: mixc(o, (.22, .18, .15), ramp(P[:, 2], 1.60, 1.665)))
            F.tube([(s * .080, -.985, 1.490), (s * .150, -.985, 1.530), (s * .185, -1.00, 1.600), (s * .175, -1.02, 1.668)], [.028, .026, .019, .008], hm, k=.008, tag="horn")
    # udder
    ud = Mat((.88, .66, .60), .55, grain=.03, wash=.8)
    F.ell((0, .36, .625), (.150, .175, .115), ud, k=.05, bias=.004, tag="udder")
    for e, s in SIDES:
        for y in (.27, .42):
            F.cap((s * .070, y, .56), (s * .074, y, .495), .022, .016, ud, k=.016, bias=.004)
    # tail
    F.tube([(0, .86, 1.250), (0, .915, 1.245), (0, .950, 1.17), (0, .965, 1.02), (0, .972, .85), (0, .975, .70)], [.045, .036, .028, .023, .020, .018], k=.030, tag="tail")
    F.ell((0, .980, .58), (.036, .036, .115), k=.030, disp=lambda P: .004 * np.sin(np.arctan2(P[:, 0], P[:, 1] - .98) * 9 + P[:, 2] * 14), pad=.01, tag="tuft")
    # legs
    for e, s in SIDES:
        a, f, h, q = (J[b + e] for b in ("arm_", "fore_", "hand_", "hoof_"))
        F.cap(a + [0, .02, .02], f + [0, -.005, .01], .130, .082, k=.09)
        F.cap(f, h, .074, .052, k=.05)
        F.ell(h + [0, -.006, 0], (.056, .058, .062), k=.030)
        F.cap(h, q, .046, .042, k=.025)
        F.ell(q, (.052, .055, .050), k=.025)
        F.cap(q + [0, -.004, -.01], (s * .175, -.458, .070), .045, .047, k=.02)
        t, n, o_, r = (J[b + e] for b in ("thigh_", "shin_", "hock_", "toe_"))
        F.ell((s * .165, .555, .875), (.110, .205, .250), R=rx(-10), k=.10)
        F.cap(n + [0, .02, .03], o_ + [0, -.01, .01], .098, .050, k=.06)
        F.ell(o_ + [0, .012, .005], (.045, .058, .066), k=.030)
        F.cap(o_, r, .046, .041, k=.025)
        F.ell(r, (.050, .054, .048), k=.025)
        F.cap(r + [0, -.004, -.01], (s * .175, .640, .070), .044, .046, k=.02)
        for y0 in (-.462, .636):                                                              # cloven hoofs
            for d in (-1, 1):
                def claw(P, c=np.float32((s * .175 + d * .029, y0, 0)), d=d):
                    q_ = P - c
                    z = q_[:, 2]
                    w = np.interp(z, [0, .09], [1.0, .74]).astype(np.float32)
                    e_ = np.hypot(q_[:, 0] / (.0305 * w), (q_[:, 1] + .018 * (1 - z / .09)) / (.072 * w)) - 1
                    return np.maximum(np.maximum(e_ * .028, z - .088), -z + .001).astype(np.float32)
                F.add(claw, (s * .175 + d * .029 - .05, y0 - .11, 0), (s * .175 + d * .029 + .05, y0 + .09, .09), hoofm, k=.004, bias=.003, tag="hoof")
    A.sculpt(F, .0115, 15000, weights=C.weights, keep=.02, snap=0)
    lids = {}
    for e, s in SIDES:
        c = J["lid_" + e] + [-s * .004, 0, 0]
        lc = B["dark"]
        lids[e] = eyeball(A, C, c, (s * .80, -.58, .06), .0405, (.17, .095, .045), lc, pupil=.80, lash=.034, open_=52, irisr=1.32)
    # a curl on the forehead and the brush of the tail
    r = np.random.RandomState(4)
    roots = [(.0, -1.04, 1.545), (.03, -1.05, 1.540), (-.03, -1.05, 1.540), (0, -1.07, 1.53), (.045, -1.02, 1.54), (-.045, -1.02, 1.54)]
    tuft(A, C, roots, [(0, -.5, .8)] * 6, [(q[0] * 8, -1.0, -.25) for q in roots], .105, .013, "head", 46, (0, -.98, 1.555), seed=1, droop=.5)
    ring = [(.030 * math.cos(a), .980 + .030 * math.sin(a), .66) for a in np.linspace(0, TAU, 9)[:-1]]
    tuft(A, C, ring, [(q[0] * 30, (q[1] - .98) * 30, .1) for q in ring], [(q[0] * 5, (q[1] - .98) * 5, -1.0) for q in ring], .27, .024, "tail3", 70, (0, 1.015, .56), seed=2, droop=.6)
    del r
    return F, lids


NOSE = np.array([0, -1.44, 1.155])


def table(C, lids, calm=0.0):
    names = ("neck", "nape", "head")

    def blink(T, p, at):
        k = max(math.exp(-((p - a) / .008) ** 2) for a in at)
        for e, _ in SIDES:
            n, ax = lids[e]
            T[n] = np.asarray(rot(ax, 62 * k))

    def swish(T, p, a=1.0, n=2):
        w = a * s1(p * n)
        T["tail1"] = (0, 9 * w, 0)
        T["tail2"] = (4, 13 * a * s1(p * n, -.10), 0)
        T["tail3"] = (6, 17 * a * s1(p * n, -.20), 0)

    def ears(T, p, flick=()):
        for e, s in SIDES:
            f = max([bump(p, a, a + .010, .010) for a, q in flick if q == e] or [0])
            T["ear_" + e] = np.asarray(ry(s * (4 * s1(p, .2 * s) + 26 * f)) @ rz(s * (6 * s1(p * 2, .1) - 22 * f)))

    def idle(t, n=240):
        p = t / n
        T = {}
        look_ = 26 * bump(p, .12, .36, .07) - 24 * bump(p, .55, .82, .07)
        br = s1(p * 4)
        T["loin"] = (.5 * br, 0, 0)
        T["neck"] = (4 + 1.5 * s1(p), 0, look_ * .35)
        T["nape"] = (2 * s1(p, .3), 0, look_ * .35)
        T["head"] = (2 * s1(p * 2, .1) + 4 * bump(p, .4, .5), 5 * s1(p, .15), look_ * .45)
        chew = max(0.0, 1 - 1.4 * bump(p, .02, .10))
        T["jaw"] = (chew * (3.5 + 3.5 * s1(p * 11)), 0, chew * 5 * s1(p * 11, .25))
        ears(T, p, ((.18, "l"), (.22, "l"), (.61, "r"), (.65, "r"), (.9, "l")))
        swish(T, p, .55 + .75 * bump(p, .40, .60), 5)
        blink(T, p, (.08, .34, .37, .60, .86))
        return C.step(T, (0, 0, .002 * br), {k: (0, 0, 0, 0) for k in LEGS})

    def graze(t, n=240):
        p = t / n
        T = {"chest": (10.0, 0, 0), "loin": (1.5 + .6 * s1(p * 3), 0, 0)}
        yaw = 13 * s1(p, .1) + 5 * s1(p * 3)
        T["neck"] = (0, 0, yaw * .5)
        T["nape"] = (0, 0, yaw * .3)
        T["head"] = (0, 4 * s1(p * 2), yaw * .5)
        tear = max(0.0, s1(p * 5)) ** 3                                                # it tears the grass off with a small jerk
        C.reach(T, names, (1.0, .15, -.60), NOSE, "head", .035 + .030 * tear + .010 * s1(p * 2, .3), (0, 0, -.030))
        T["head"] = (T["head"][0] - 5 * tear, T["head"][1], T["head"][2])
        T["jaw"] = (4 + 4 * s1(p * 12), 0, 4 * s1(p * 12, .25))
        ears(T, p, ((.15, "r"), (.19, "r"), (.52, "l"), (.78, "r")))
        swish(T, p, .5 + .9 * bump(p, .62, .85), 5)
        blink(T, p, (.2, .48, .83))
        return C.step(T, (0, 0, -.030), {"fl": (-.10, 0, 0, 0), "fr": (.07, 0, 0, 0), "hl": (0, 0, 0, 0), "hr": (.02, 0, 0, 0)})

    def walk(t, n=40, v=.93, st=.64, lift=.095):
        p = t / n
        T = {"hips": (.6 * s1(p * 2), 1.6 * s1(p, .1), 1.4 * s1(p)), "loin": (0, -.8 * s1(p, .1), -1.4 * s1(p)), "chest": (-.8 * s1(p * 2, .1), -1.0 * s1(p, .35), 0),
             "neck": (7 + 3.2 * s1(p * 2, .15), 0, 1.5 * s1(p)), "nape": (1.5 * s1(p * 2, .05), 0, 0), "head": (-3 - 3.0 * s1(p * 2, .05), 0, -1.5 * s1(p))}
        ears(T, p)
        swish(T, p, .7, 1)
        return C.step(T, (0, 0, -.018 + .010 * s1(p * 2, .4)), {k: gait(p + q, n, v, st, lift, f, 24) for k, q, f in (("hl", 0, -34), ("fl", .25, 52), ("hr", .5, -34), ("fr", .75, 52))})

    def run(t, n=24, v=1.9, st=.46, lift=.13):
        p = t / n
        T = {"hips": (2.4 * s1(p * 2, .1), 0, 1.2 * s1(p)), "loin": (-1.6 * s1(p * 2, .1), 0, -1.2 * s1(p)), "chest": (-1.6 * s1(p * 2, .2), 0, 0),
             "neck": (2 + 5 * s1(p * 2, .2), 0, 0), "nape": (2 * s1(p * 2, .1), 0, 0), "head": (-4 - 5 * s1(p * 2, .1), 0, 0), "jaw": (2, 0, 0)}
        for e, s in SIDES:
            T["ear_" + e] = np.asarray(ry(s * (10 + 12 * s1(p * 2, .3))))
        T["tail1"], T["tail2"], T["tail3"] = (-24, 6 * s1(p), 0), (-14 + 6 * s1(p * 2), 9 * s1(p, -.1), 0), (-8, 12 * s1(p, -.2), 0)
        return C.step(T, (0, 0, -.02 + .028 * s1(p * 2, .15)), {k: gait(p + q, n, v, st, lift, f, 30) for k, q, f in (("hl", 0, -44), ("fr", .04, 74), ("hr", .5, -44), ("fl", .54, 74))})

    def lie(t, n=240):
        p = t / n
        br = s1(p * 4)
        look_ = 30 * bump(p, .15, .42, .07) - 26 * bump(p, .62, .86, .07)
        T = {"hips": (0, 5, 0), "loin": (.6 * br, -2, 3), "neck": (-2 + 1.5 * s1(p), 0, look_ * .4), "nape": (0, 0, look_ * .3), "head": (2 + 2 * s1(p * 2, .1), 4 * s1(p, .15), look_ * .45)}
        T["jaw"] = (3.5 + 3.5 * s1(p * 11), 0, 5 * s1(p * 11, .25))                                                # chewing the cud
        ears(T, p, ((.2, "l"), (.24, "l"), (.5, "r"), (.54, "r"), (.92, "l")))
        for e, s in SIDES:
            T["arm_" + e], T["fore_" + e], T["hand_" + e], T["hoof_" + e] = (-26, s * 6, 0), (-54, 0, 0), (160, 0, 0), (14, 0, 0)
            T["thigh_" + e], T["shin_" + e], T["hock_" + e], T["toe_" + e] = np.asarray(ry(-s * 16) @ rx(-34)), (38, 0, 0), (-92, 0, 0), (8, 0, 0)
        T["tail1"], T["tail2"], T["tail3"] = (-4, 6, 0), (6, 22 + 3 * s1(p * 3), 0), (8, 52 + 12 * s1(p * 5) * bump(p, .3, .6), 0)
        blink(T, p, (.1, .13, .45, .7, .9))
        return C.pose(T, (0, 0, -.515 + .003 * br))
    return [("idle", 240, True, 0.0, idle), ("walk", 40, True, .93, walk), ("run", 24, True, 1.9, run), ("graze", 240, True, 0.0, graze), ("lie", 240, True, 0.0, lie)]


def make(k, out, size):
    C = Beast(JOINTS, flesh(), .085, LEGS)
    A = asset.Asset("farm_cow_" + k, C, size)
    F, lids = sculpt(A, k)
    S = paint.Shade([F], voxel=.028, reach=.28)
    A.shade = lambda P, N: .40 + .60 * S(P, N)
    A.build()
    return finish(A, C, out, table(C, lids), dict(kind="cow", length=2.4))


NAMES = [("cow", k) for k in COATS]
LOOK = [(0, (0, -.25, .80), 6.6, 62, 9), (0, (0, -1.15, 1.35), 2.6, 32, 5), (400, (0, -.2, .70), 6.8, 118, 12), (255, (0, -.2, .75), 6.6, 90, 4), (290, (0, -.2, .75), 6.6, 70, 6), (620, (0, -.2, .5), 6.0, 50, 14)]
