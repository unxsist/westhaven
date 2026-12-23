"""The horses: a chestnut with a cream mane, a bay with a black one, a dapple grey. One body, three coats, five clips."""
import math

import numpy as np

import asset
import geo
import paint
from beast import SIDES, TAU, Beast, bump, eyeball, finish, gait, s1, tuft
from geo import NOISE, ramp, rot, rx, ry, rz
from paint import Mat, lin
from sea import mixc, worley

JOINTS = [
    ("hips", None, (0, .56, 1.24)), ("loin", "hips", (0, .22, 1.25)), ("chest", "loin", (0, -.18, 1.20)), ("neck", "chest", (0, -.58, 1.24)), ("nape", "neck", (0, -.82, 1.50)), ("head", "nape", (0, -.985, 1.725)),
    ("jaw", "head", (0, -1.075, 1.560)), ("ear_l", "head", (.058, -.975, 1.815)), ("ear_r", "head", (-.058, -.975, 1.815)), ("lid_l", "head", (.100, -1.118, 1.652)), ("lid_r", "head", (-.100, -1.118, 1.652)),
    ("tail1", "hips", (0, .885, 1.315)), ("tail2", "tail1", (0, .985, 1.10)), ("tail3", "tail2", (0, 1.005, .80)),
]
for _e, _s in SIDES:
    JOINTS += [("arm_" + _e, "chest", (_s * .165, -.52, 1.02)), ("fore_" + _e, "arm_" + _e, (_s * .170, -.415, .860)), ("hand_" + _e, "fore_" + _e, (_s * .160, -.455, .490)), ("hoof_" + _e, "hand_" + _e, (_s * .160, -.450, .165)),
               ("thigh_" + _e, "hips", (_s * .150, .595, 1.08)), ("shin_" + _e, "thigh_" + _e, (_s * .180, .425, .850)), ("hock_" + _e, "shin_" + _e, (_s * .155, .760, .560)), ("toe_" + _e, "hock_" + _e, (_s * .155, .725, .170))]
J = {n: np.array(p, float) for n, _, p in JOINTS}
FY, HY = -.495, .690


def flesh():
    T = [("hips", (0, .48, 1.13), (0, .76, 1.14), .25), ("loin", (0, .12, 1.08), (0, .34, 1.10), .27), ("chest", (0, -.42, 1.07), (0, -.06, 1.06), .28), ("neck", (0, -.61, 1.22), (0, -.77, 1.40), .17), ("nape", (0, -.83, 1.50), (0, -.93, 1.64), .13),
         ("head", (0, -1.05, 1.68), (0, -1.36, 1.38), .09), ("tail1", (0, .90, 1.30), (0, .985, 1.10), .03), ("tail2", J["tail2"], J["tail3"], .03), ("tail3", J["tail3"], (0, 1.01, .40), .045)]
    for e, s in SIDES:
        T += [("ear_" + e, (s * .060, -.972, 1.845), (s * .066, -.965, 1.95), .02), ("arm_" + e, (s * .165, -.50, .99), (s * .170, -.43, .89), .09), ("fore_" + e, (s * .170, -.42, .82), (s * .160, -.452, .53), .055),
              ("hand_" + e, (s * .160, -.455, .46), (s * .160, -.450, .20), .04), ("hoof_" + e, (s * .160, -.460, .135), (s * .160, -.505, .03), .055),
              ("thigh_" + e, (s * .155, .575, 1.02), (s * .178, .46, .875), .13), ("shin_" + e, (s * .178, .455, .82), (s * .158, .735, .585), .07), ("hock_" + e, (s * .155, .757, .53), (s * .155, .728, .21), .042), ("toe_" + e, (s * .155, .715, .14), (s * .155, .680, .03), .055)]
    return T


LEGS = {"fl": ("arm_l", "fore_l", "hand_l", "hoof_l", FY), "fr": ("arm_r", "fore_r", "hand_r", "hoof_r", FY), "hl": ("thigh_l", "shin_l", "hock_l", "toe_l", HY), "hr": ("thigh_r", "shin_r", "hock_r", "toe_r", HY)}
COATS = {"vos": dict(body=(.545, .235, .085), low=(.545, .235, .085), mane=(.90, .77, .53), nose=(.62, .42, .36), socks=(1, 1, 1, 0), blaze=.050),
         "bruin": dict(body=(.335, .150, .070), low=(.045, .036, .034), mane=(.052, .044, .044), nose=(.11, .085, .08), socks=(0, 0, 0, 1), blaze=.022),
         "schimmel": dict(body=(.72, .715, .71), low=(.34, .335, .345), mane=(.86, .85, .83), nose=(.30, .27, .275), socks=(0, 0, 0, 0), blaze=0.0)}
NAMES = [("horse", k) for k in COATS]


def crest(y):
    """The top of the neck: how high it is at y."""
    return np.interp(-y, [.36, .50, .62, .76, .90, 1.00, 1.05], [1.420, 1.478, 1.585, 1.702, 1.806, 1.838, 1.812])


def sculpt(A, k):
    B, C = COATS[k], A.rig

    def hide(P, N, o):
        x, y, z = P[:, 0], P[:, 1], P[:, 2]
        n, f = NOISE.fbm(P * np.float32(4.0), 2), NOISE.fbm(P * np.float32((130, 60, 60)), 2)
        o["rgb"][:] = lin(B["body"])
        low = 1 - ramp(z + .05 * n, .50, .80)
        o["rgb"][:] = o["rgb"] * (1 - low[:, None]) + lin(B["low"]) * low[:, None]
        if k == "schimmel":
            # dapples: small light rounds that melt into a darker coat, most of all on the rump and the belly; no hard edges, or he is a giraffe
            d, _ = worley(P + .020 * np.stack([NOISE.fbm(P * np.float32(16) + q, 3) for q in (0, 7, 13)], 1), 15.0, 5)
            soft = np.clip(1 - (d + .12) / .85, 0, 1) ** 1.6
            net = soft * ramp(z, .60, .95) * (1 - ramp(-y, .45, .95)) * np.clip(.55 + 1.1 * NOISE.fbm(P * np.float32(3) + 3, 2), .15, 1)
            mixc(o, (.52, .52, .54), .55 * net)
            mixc(o, (.56, .56, .58), .40 * ramp(y, .15, .55) * ramp(z, .8, 1.0))                   # the hindquarters a shade darker
            mixc(o, (.42, .42, .44), .45 * ramp(-y, 1.18, 1.36) * ramp(z, 1.2, 1.3))
        o["rgb"] *= (1 + .07 * f + .10 * n)[:, None]
        o["rgb"] *= (1 - .18 * ramp(z, 1.22, 1.40) * ramp(y, -.45, -.2))[:, None]                # a darker back
        for i, (s, back) in enumerate(((1, 0), (-1, 0), (1, 1), (-1, 1))):
            if B["socks"][i]:
                mixc(o, (.93, .90, .85), (1 - ramp(z + .02 * f, .28 + .05 * i, .30 + .05 * i)) * (s * x > 0) * ((y > 0) == bool(back)))
        o["rough"][:] = .82                                                                         # short hair: soft light, no lacquer
        if B["blaze"]:
            w = B["blaze"] * (1 + .35 * np.sin(y * 22) + .15 * f)
            front = ramp(-y * .72 + z * .69, 1.93, 1.96) * ramp(-y, 1.04, 1.08) * (1 - ramp(-y, 1.375, 1.395))
            mixc(o, (.94, .91, .86), ramp(w - np.abs(x), -.004, .004) * front)
        nose = ramp(-y - .6 * (z - 1.40) + .008 * f, 1.352, 1.392) * (z < 1.5)
        mixc(o, B["nose"], .9 * nose)
        o["rough"][:] = o["rough"] * (1 - nose) + .55 * nose
        for s in (1, -1):
            q = np.hypot((y + 1.408) * 1.0, (z - 1.412) * .75 + .35 * (y + 1.408))
            mixc(o, (.05, .03, .03), np.clip((.0215 - q) / .006, 0, 1) * (s * x > .018))
            e = np.linalg.norm(P - np.float32([s * .100, -1.118, 1.652]), axis=1)
            mixc(o, (.040, .032, .032), np.clip((.046 - e) / .006, 0, 1))
        zz = np.interp(-y, [1.28, 1.34, 1.42, 1.46], [1.345, 1.322, 1.322, 1.330])
        mixc(o, (.05, .03, .03), .85 * np.exp(-((z - zz) / .0045) ** 2) * ramp(-y, 1.285, 1.300))
        ear = (z > 1.83) * ramp(-N[:, 1], .35, .75) * (np.abs(x) > .02)
        mixc(o, (.30, .20, .17) if k != "schimmel" else (.55, .44, .42), .7 * ear)
    m = Mat((1, 1, 1), .6, detail=hide, grain=0.0, wash=.65, bump=lambda P: .0004 * NOISE.fbm(P * np.float32((150, 150, 34)), 2) + .002 * NOISE.fbm(P * np.float32(6), 2))

    def hairy(P, N, o):
        f = NOISE.fbm(P * np.float32((90, 90, 18)), 2)
        o["rgb"][:] = lin(B["mane"])
        o["rgb"] *= (1 + .30 * f)[:, None]
        o["rough"][:] = .62
    hm = Mat((1, 1, 1), .6, detail=hairy, grain=0.0, wash=.5, bump=lambda P: .003 * NOISE.fbm(P * np.float32((90, 90, 16)), 2))

    def horny(P, N, o):
        n = NOISE.fbm(P * np.float32((20, 20, 140)), 2)
        o["rgb"][:] = lin((.27, .235, .20))
        o["rgb"] *= (1 + .22 * n)[:, None]
        mixc(o, (.45, .40, .33), ramp(P[:, 2], .070, .095))
        o["rough"][:] = .38
    hoofm = Mat((1, 1, 1), .4, detail=horny, grain=0.0, wash=.6)
    F = geo.Field()
    F.mat = m
    # the trunk
    F.ell((0, -.36, 1.070), (.225, .33, .310), tag="chest")
    F.ell((0, .06, 1.055), (.262, .50, .285), k=.15)
    F.ell((0, .54, 1.120), (.250, .36, .265), k=.15)
    F.cap((0, -.40, 1.300), (0, .20, 1.265), .105, .115, k=.12)                               # withers and back
    F.ell((0, .56, 1.270), (.155, .26, .110), k=.10)                                          # the croup
    F.ell((0, .82, 1.200), (.150, .110, .150), k=.09)
    for e, s in SIDES:
        F.ell((s * .125, .66, 1.110), (.130, .230, .240), k=.10)                              # hindquarters
        F.ell((s * .130, -.46, 1.090), (.105, .170, .250), k=.10)                             # shoulders
        F.ell((s * .070, -.655, 1.080), (.085, .085, .120), k=.07)                            # the breast
        F.ell((s * .055, -.10, 1.065), (.215, .34, .290), k=.14)
    # neck: deep, with a proud arch
    F.cap((0, -.52, 1.215), (0, -.78, 1.470), .200, .140, k=.12)
    F.cap((0, -.76, 1.460), (0, -.965, 1.690), .145, .102, k=.10)
    F.tube([(0, -.40, 1.365), (0, -.62, 1.490), (0, -.80, 1.640), (0, -.95, 1.745)], [.070, .072, .066, .055], k=.07)
    # the head
    F.ell((0, -1.045, 1.665), (.098, .125, .125), k=.055)
    F.cap((0, -1.080, 1.660), (0, -1.355, 1.430), .092, .062, k=.050)
    F.ell((0, -1.385, 1.392), (.066, .062, .066), k=.040)                                     # the soft nose
    F.ell((0, -1.375, 1.345), (.046, .048, .034), k=.026)                                     # and chin
    F.cap((0, -1.070, 1.570), (0, -1.310, 1.385), .072, .044, k=.045)                         # the jaw
    for e, s in SIDES:
        F.ell((s * .055, -1.060, 1.580), (.048, .098, .098), k=.040)                          # cheeks
        F.ell((s * .086, -1.092, 1.700), (.032, .050, .020), R=rx(-38) @ ry(s * 20), k=.026)  # brows
        F.ell((s * .103, -1.120, 1.652), (.034, .040, .037), k=.010, cut=True)
        F.ell((s * .040, -1.412, 1.415), (.026, .026, .030), k=.018)                          # nostrils: a soft rim round a hollow
        F.ell((s * .056, -1.420, 1.413), (.014, .015, .021), k=.010, cut=True)
        R = ry(s * 7) @ rz(s * -16) @ rx(-6)
        F.cap((s * .060, -.972, 1.835), (s * .070, -.960, 1.935), .031, .010, k=.022, tag="ear")
        F.ell((s * .066, -.994, 1.872), (.018, .017, .050), R=R, k=.008, cut=True)
    # the roll the mane grows from, the forelock, the dock
    ys = np.linspace(-.42, -1.02, 9)
    F.tube([(0, y, float(crest(y)) - .010) for y in ys], [.012, .020, .024, .026, .026, .026, .026, .024, .020], hm, k=.012, bias=.004, tag="mane")
    F.ell((0, -1.045, 1.790), (.034, .034, .020), hm, k=.012, bias=.003, tag="mane")
    F.tube([(0, .855, 1.310), (0, .925, 1.305), (0, .972, 1.22), (0, .990, 1.08), (0, 1.000, .92), (0, 1.005, .72), (0, 1.008, .52)], [.045, .045, .050, .058, .062, .056, .030], hm, k=.020, bias=.004, tag="tail",)
    # legs
    for e, s in SIDES:
        a, f, h, q = (J[b + e] for b in ("arm_", "fore_", "hand_", "hoof_"))
        F.cap(a + [0, .02, .02], f + [0, -.005, .01], .120, .080, k=.09)
        F.cap(f, h + [0, 0, .02], .073, .046, k=.05)
        F.ell(h + [0, -.006, 0], (.047, .052, .062), k=.026)
        F.cap(h, q, .0375, .0350, k=.022)
        F.ell(q + [0, .004, 0], (.044, .050, .044), k=.022)
        F.cap(q + [0, -.004, -.01], (s * .160, FY + .012, .085), .037, .042, k=.018)
        t, n, o_, r = (J[b + e] for b in ("thigh_", "shin_", "hock_", "toe_"))
        F.ell((s * .150, .545, .970), (.105, .200, .235), R=rx(-14), k=.10)
        F.cap(n + [0, .02, .02], o_ + [0, -.02, .02], .094, .046, k=.06)
        F.ell(o_ + [0, .010, .006], (.040, .055, .068), R=rx(18), k=.028)
        F.cap(o_, r, .0385, .0350, k=.024)
        F.ell(r + [0, .004, 0], (.043, .050, .044), k=.022)
        F.cap(r + [0, -.004, -.01], (s * .155, HY + .012, .085), .037, .042, k=.018)
        for x0, y0 in ((s * .160, FY), (s * .155, HY)):
            def hoof(P, c=np.float32((x0, y0, 0))):
                q_ = P - c
                z = q_[:, 2]
                w = np.interp(z, [0, .095], [1.0, .72]).astype(np.float32)
                e_ = np.hypot(q_[:, 0] / (.058 * w), (q_[:, 1] + .012 - .030 * z / .095) / (.066 * w)) - 1
                return np.maximum(np.maximum(e_ * .045, z - .095), -z + .001).astype(np.float32)
            F.add(hoof, (x0 - .08, y0 - .10, 0), (x0 + .08, y0 + .09, .096), hoofm, k=.004, bias=.003, tag="hoof")
    A.sculpt(F, .0112, 15000, weights=C.weights, keep=.02, snap=0)
    lids = {}
    for e, s in SIDES:
        c = J["lid_" + e] + [-s * .004, 0, 0]
        lids[e] = eyeball(A, C, c, (s * .86, -.50, .06), .0365, (.15, .080, .038), tuple(.55 * q for q in B["body"]), pupil=.82, lash=.026, open_=52, irisr=1.36)
    # mane, forelock, tail
    way = lambda q: C.weights(q, only=("chest", "neck", "nape", "head"))  # noqa: E731
    dye = (0, 1.055, 1.10)
    ys = np.linspace(-.46, -1.00, 14)
    roots = [(.010, y, float(crest(y)) + .006) for y in ys]
    tuft(A, C, roots, [(1.0, -.05, .75)] * 14, [(.62, -.10, -.55)] * 14, .34, .030, way, 230, dye, seed=1, droop=.42)
    left = [(-x, y, z) for x, y, z in roots]
    tuft(A, C, left, [(-1.0, -.05, .75)] * 14, [(-.62, -.10, -.50)] * 14, .25, .030, way, 170, dye, seed=2, droop=.42)
    tuft(A, C, [(0, y, float(crest(y)) + .012) for y in ys], [(0, -.2, 1.0)] * 14, [(.10, -.55, .62)] * 14, .10, .024, way, 90, dye, seed=6, droop=.9)
    tuft(A, C, [(.02, -1.035, 1.812), (-.02, -1.035, 1.812), (0, -1.055, 1.806)], [(0, -.6, .8)] * 3, [(.15, -.72, -.55), (-.15, -.72, -.55), (.02, -.75, -.60)], .20, .017, "head", 34, dye, seed=3, droop=.30)
    hang = lambda q: C.weights(q, only=("tail1", "tail2", "tail3"))  # noqa: E731
    pts = [(0, .930, 1.30), (0, .985, 1.20), (0, 1.02, 1.06), (0, 1.03, .92), (0, 1.03, .78)]
    for i, ((x, y, z), L) in enumerate(zip(pts, (.42, .46, .46, .44, .40))):
        a = np.linspace(-.6, math.pi + .6, 9)
        ring = [(x + .045 * math.cos(q), y - .02 + .045 * math.sin(q), z) for q in a]
        tuft(A, C, ring, [(math.cos(q), math.sin(q), .1) for q in a], [(.16 * math.cos(q), .22 + .10 * math.sin(q), -1.0) for q in a], L, .026, hang, 34, dye, seed=5 + i, droop=.25)
    return F, lids


NOSE = np.array([0, -1.405, 1.325])


def table(C, lids):
    names = ("neck", "nape", "head")

    def blink(T, p, at):
        k = max(math.exp(-((p - a) / .008) ** 2) for a in at)
        for e, _ in SIDES:
            n, ax = lids[e]
            T[n] = np.asarray(rot(ax, 62 * k))

    def swish(T, p, a=1.0, n=2):
        T["tail1"], T["tail2"], T["tail3"] = (0, 8 * a * s1(p * n), 0), (3, 13 * a * s1(p * n, -.10), 0), (4, 16 * a * s1(p * n, -.22), 0)

    def ears(T, p, turn=(), back=0.0):
        """They turn like little dishes, each on its own."""
        for e, s in SIDES:
            f = max([bump(p, a, b, .03) for a, b, q in turn if q == e] or [0])
            T["ear_" + e] = np.asarray(rz(s * (75 * f + 8 * s1(p * 2, .2 * s))) @ rx(back + 4 * s1(p * 3, .1 * s)))

    def idle(t, n=240):
        p = t / n
        T = {}
        look_ = 30 * bump(p, .10, .34, .06) - 28 * bump(p, .54, .80, .06)
        nod = bump(p, .40, .50, .03) * s1((p - .40) * 20)                               # tosses its head once
        br = s1(p * 4)
        T["loin"] = (.4 * br, 0, 0)
        T["neck"], T["nape"] = (3 + 2 * s1(p) + 5 * nod, 0, look_ * .35), (2 * s1(p, .3) + 5 * nod, 0, look_ * .3)
        T["head"] = (2 * s1(p * 2, .1) + 8 * nod, 5 * s1(p, .15), look_ * .45)
        T["jaw"] = (2 * max(0, s1(p * 9)) * bump(p, .60, .78), 0, 0)
        ears(T, p, ((.05, .20, "l"), (.28, .36, "r"), (.56, .70, "r"), (.72, .86, "l")))
        swish(T, p, .5 + .9 * bump(p, .30, .52), 5)
        blink(T, p, (.08, .34, .37, .60, .86))
        rest = bump(p, .16, .90, .06)                                                 # one hind leg rests on its toe
        T["hips"] = (0, 1.6 * rest, 0)
        return C.step(T, (0, 0, .002 * br - .006 * rest), {"fl": (0, 0, 0, 0), "fr": (0, 0, 0, 0), "hl": (-.055 * rest, .012 * rest, 32 * rest, 0), "hr": (0, 0, 0, 0)})

    def graze(t, n=240):
        p = t / n
        T = {"chest": (9.0, 0, 0), "loin": (1 + .5 * s1(p * 3), 0, 0)}
        yaw = 12 * s1(p, .1) + 5 * s1(p * 3)
        T["neck"], T["nape"], T["head"] = (0, 0, yaw * .5), (0, 0, yaw * .3), (0, 4 * s1(p * 2), yaw * .5)
        tear = max(0.0, s1(p * 6)) ** 3
        C.reach(T, names, (1.0, .15, -.85), NOSE, "head", .035 + .030 * tear + .010 * s1(p * 2, .3), (0, 0, -.045), 138.0)
        T["head"] = (T["head"][0] - 6 * tear, T["head"][1], T["head"][2])
        T["jaw"] = (4 + 4 * s1(p * 13), 0, 3 * s1(p * 13, .25))
        ears(T, p, ((.10, .22, "r"), (.45, .60, "l"), (.76, .88, "r")))
        swish(T, p, .5 + .9 * bump(p, .62, .85), 5)
        blink(T, p, (.2, .48, .83))
        return C.step(T, (0, 0, -.045), {"fl": (-.24, 0, 0, 0), "fr": (.10, 0, 0, 0), "hl": (0, 0, 0, 0), "hr": (.03, 0, 0, 0)})

    def walk(t, n=36, v=1.30, st=.62, lift=.10):
        p = t / n
        T = {"hips": (.7 * s1(p * 2), 1.6 * s1(p, .1), 1.6 * s1(p)), "loin": (0, -.8 * s1(p, .1), -1.6 * s1(p)), "chest": (-.8 * s1(p * 2, .1), -1.0 * s1(p, .35), 0),
             "neck": (6 + 3.6 * s1(p * 2, .15), 0, 1.4 * s1(p)), "nape": (1.6 * s1(p * 2, .05), 0, 0), "head": (-3 - 3.2 * s1(p * 2, .05), 0, -1.4 * s1(p))}
        ears(T, p)
        swish(T, p, .7, 1)
        return C.step(T, (0, 0, -.022 + .012 * s1(p * 2, .4)), {k: gait(p + q, n, v, st, lift, f, 24) for k, q, f in (("hl", 0, -40), ("fl", .25, 56), ("hr", .5, -40), ("fr", .75, 56))})

    def run(t, n=20, v=3.3, st=.40, lift=.17):
        """A springy trot: the legs in diagonal pairs, the neck proud."""
        p = t / n
        T = {"hips": (1.6 * s1(p * 2, .1), 0, 1.4 * s1(p)), "loin": (-1.2 * s1(p * 2, .1), 0, -1.4 * s1(p)), "chest": (-1.2 * s1(p * 2, .2), 0, 0),
             "neck": (-7 + 3.4 * s1(p * 2, .2), 0, 0), "nape": (5 + 1.6 * s1(p * 2, .1), 0, 0), "head": (7 - 3 * s1(p * 2, .1), 0, 0)}
        ears(T, p, back=6)
        T["tail1"], T["tail2"], T["tail3"] = (34 + 5 * s1(p * 2), 5 * s1(p), 0), (4 + 6 * s1(p * 2, -.1), 8 * s1(p, -.1), 0), (-14 + 8 * s1(p * 2, -.2), 11 * s1(p, -.2), 0)
        return C.step(T, (0, 0, -.018 + .034 * s1(p * 2, .12)), {k: gait(p + q, n, v, st, lift, f, 30) for k, q, f in (("hl", 0, -50), ("fr", .02, 84), ("hr", .5, -50), ("fl", .52, 84))})
    return [("idle", 240, True, 0.0, idle), ("walk", 36, True, 1.30, walk), ("run", 20, True, 3.3, run), ("graze", 240, True, 0.0, graze)]


def make(k, out, size):
    C = Beast(JOINTS, flesh(), .080, LEGS)
    A = asset.Asset("farm_horse_" + k, C, size)
    F, lids = sculpt(A, k)
    S = paint.Shade([F], voxel=.028, reach=.28)
    A.shade = lambda P, N: .42 + .58 * S(P, N)
    A.build()
    return finish(A, C, out, table(C, lids), dict(kind="horse", length=2.4))


# rows: idle 0, walk 241, run 278, graze 299
LOOK = [(0, (0, -.2, 1.0), 7.0, 62, 7), (0, (0, -1.10, 1.62), 2.4, 32, 4), (420, (0, -.2, .85), 7.0, 118, 10), (250, (0, -.2, .95), 7.0, 90, 4), (283, (0, -.2, .95), 7.0, 70, 5), (60, (0, -.1, 1.0), 7.0, 150, 9)]
