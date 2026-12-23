"""The sheep: a cloud of wool on dark legs. White with a white face, white with a black face, and one brown one."""
import math
import os

import numpy as np

import asset
import geo
import paint
from beast import SIDES, TAU, Beast, bump, eyeball, finish, gait, s1
from geo import NOISE, ramp, rot, rx, ry, rz, unit
from paint import Mat, lin
from sea import mixc, worley

JOINTS = [
    ("hips", None, (0, .26, .520)), ("loin", "hips", (0, .10, .525)), ("chest", "loin", (0, -.08, .520)), ("neck", "chest", (0, -.275, .560)), ("nape", "neck", (0, -.365, .650)), ("head", "nape", (0, -.430, .730)),
    ("jaw", "head", (0, -.480, .690)), ("ear_l", "head", (.062, -.440, .765)), ("ear_r", "head", (-.062, -.440, .765)), ("lid_l", "head", (.054, -.520, .748)), ("lid_r", "head", (-.054, -.520, .748)),
    ("tail1", "hips", (0, .405, .560)), ("tail2", "tail1", (0, .450, .480)),
]
for _e, _s in SIDES:
    JOINTS += [("arm_" + _e, "chest", (_s * .090, -.225, .430)), ("fore_" + _e, "arm_" + _e, (_s * .095, -.165, .330)), ("hand_" + _e, "fore_" + _e, (_s * .092, -.190, .190)), ("hoof_" + _e, "hand_" + _e, (_s * .092, -.184, .060)),
               ("thigh_" + _e, "hips", (_s * .090, .265, .460)), ("shin_" + _e, "thigh_" + _e, (_s * .100, .195, .350)), ("hock_" + _e, "shin_" + _e, (_s * .092, .310, .230)), ("toe_" + _e, "hock_" + _e, (_s * .092, .288, .060))]
J = {n: np.array(p, float) for n, _, p in JOINTS}


def flesh():
    T = [("hips", (0, .22, .50), (0, .34, .50), .15), ("loin", (0, .07, .48), (0, .14, .48), .16), ("chest", (0, -.18, .48), (0, -.03, .48), .16), ("neck", (0, -.29, .55), (0, -.345, .62), .10), ("nape", (0, -.37, .66), (0, -.405, .70), .08),
         ("head", (0, -.47, .74), (0, -.60, .68), .05), ("tail1", (0, .41, .55), (0, .445, .49), .03), ("tail2", (0, .45, .47), (0, .455, .41), .03)]
    for e, s in SIDES:
        T += [("ear_" + e, (s * .075, -.44, .765), (s * .150, -.44, .745), .015), ("arm_" + e, (s * .094, -.215, .41), (s * .096, -.175, .35), .045), ("fore_" + e, (s * .095, -.17, .31), (s * .092, -.188, .21), .028),
              ("hand_" + e, (s * .092, -.19, .175), (s * .092, -.184, .08), .022), ("hoof_" + e, (s * .092, -.186, .045), (s * .092, -.20, .015), .026),
              ("thigh_" + e, (s * .092, .255, .43), (s * .099, .21, .36), .065), ("shin_" + e, (s * .10, .205, .335), (s * .094, .30, .245), .034), ("hock_" + e, (s * .092, .306, .215), (s * .092, .29, .08), .022), ("toe_" + e, (s * .092, .286, .045), (s * .092, .275, .015), .026)]
    return T


LEGS = {"fl": ("arm_l", "fore_l", "hand_l", "hoof_l", -.192), "fr": ("arm_r", "fore_r", "hand_r", "hoof_r", -.192), "hl": ("thigh_l", "shin_l", "hock_l", "toe_l", .280), "hr": ("thigh_r", "shin_r", "hock_r", "toe_r", .280)}
COATS = {"wit": dict(wool=(.965, .945, .885), face=(.93, .89, .82), leg=(.90, .86, .79), ear=(.86, .66, .60)),
         "zwartkop": dict(wool=(.97, .95, .89), face=(.075, .068, .070), leg=(.085, .075, .075), ear=(.20, .15, .15)),
         "bruin": dict(wool=(.42, .285, .19), face=(.20, .125, .085), leg=(.17, .11, .08), ear=(.42, .28, .24))}
NAMES = [("sheep", k) for k in COATS]


def woolly(P):
    """How far there is wool here, 0..1."""
    P = np.asarray(P)
    x, y, z = np.abs(P[:, 0]), P[:, 1], P[:, 2]
    k = ramp(z, .265, .325)                                                                 # not on the legs
    face = ramp(-y, .455, .490) * ramp(z, .56, .62)
    k = k * (1 - face)
    ear = ramp(x, .068, .080) * ramp(-y, .37, .40) * ramp(z, .66, .70)
    cap = ramp(z + .55 * (y + .50), .785, .805) * ramp(-y, .40, .43) * (1 - ramp(-y, .515, .545)) * (1 - ramp(x, .052, .070))
    return np.maximum(k * (1 - ear), cap)


def sculpt(A, k):
    B, C = COATS[k], A.rig

    def lumps(P):
        a, _ = worley(P, 21.0, 4)
        return (.016 * ramp(a, .0, .55) + .010 * NOISE.fbm(P * np.float32(7), 2)).astype(np.float32)

    def fleece(P, N, o):
        w = ramp(woolly(P), .35, .65)[:, None]
        n, f = NOISE.fbm(P * np.float32(9), 2), NOISE.fbm(P * np.float32(70), 2)
        a, _ = worley(P, 60.0, 9)
        o["rgb"][:] = lin(B["wool"]) * w + lin(B["face"] if False else B["leg"]) * (1 - w)
        head = ramp(-P[:, 1], .40, .43) * ramp(P[:, 2], .56, .62)
        o["rgb"][:] = o["rgb"] * (1 - head[:, None] * (1 - w)) + lin(B["face"]) * head[:, None] * (1 - w)
        o["rgb"] *= (1 + (.10 * n + .10 * f))[:, None]
        o["rgb"] *= (1 - w * .14 * (1 - ramp(a, .02, .22))[:, None])
        mixc(o, (.70, .60, .46), .30 * w[:, 0] * (1 - ramp(P[:, 2], .30, .42)))                 # the wool below is a little dirty
        o["rough"][:] = .88
    m = Mat((1, 1, 1), .88, detail=fleece, grain=0.0, wash=.8, bump=lambda P: .0050 * ramp(worley(P, 60.0, 9)[0], .0, .45) * ramp(woolly(P), .3, .7))

    def facepaint(P, N, o):
        x, y, z = P[:, 0], P[:, 1], P[:, 2]
        f = NOISE.fbm(P * np.float32((220, 90, 120)), 2)
        o["rgb"][:] = lin(B["face"])
        o["rgb"] *= (1 + .10 * f)[:, None]
        o["rough"][:] = .80
        nose = ramp(-y + .35 * z, .872, .880)
        mixc(o, (.80, .53, .50) if k == "wit" else (.045, .040, .042), nose * .85)
        o["rough"][:] = o["rough"] * (1 - nose) + .42 * nose
        for s in (1, -1):
            q = np.hypot((s * x - .017) - .5 * (z - .690), (z - .690) * 1.8)
            mixc(o, (.05, .03, .03), np.clip((.0105 - q) / .003, 0, 1) * (y < -.615) * (s * x > 0))
            e = np.linalg.norm(P - np.float32([s * .054, -.520, .748]), axis=1)
            mixc(o, (.05, .04, .04), np.clip((.0245 - e) / .003, 0, 1))
        zz = np.interp(-y, [.53, .57, .64], [.668, .655, .650])
        mixc(o, (.09, .05, .05), .9 * np.exp(-((z - zz) / .0026) ** 2) * ramp(-y, .535, .545) * (N[:, 2] < .7))
        mixc(o, (.09, .05, .05), .8 * np.clip((.0016 - np.abs(x)) / .001, 0, 1) * (z < .680) * (z > .650) * (y < -.62))
        ear = ramp(np.abs(x), .072, .085) * ramp(-N[:, 1], .2, .6)
        mixc(o, B["ear"], .8 * ear * (y > -.50))
    fm = Mat((1, 1, 1), .8, detail=facepaint, grain=0.0, wash=.7)
    hoofm = Mat((.13, .11, .10), .42, grain=.05)
    F = geo.Field()
    F.mat = m
    F.ell((0, .02, .500), (.195, .340, .190), disp=lumps, pad=.03, tag="wool")
    F.ell((0, -.17, .505), (.180, .190, .190), k=.06, disp=lumps, pad=.03)
    F.ell((0, .24, .515), (.185, .180, .180), k=.06, disp=lumps, pad=.03)
    F.cap((0, -.245, .560), (0, -.375, .665), .125, .092, k=.05, disp=lumps, pad=.03)
    F.ell((0, -.425, .800), (.056, .062, .036), k=.022, disp=lumps, pad=.03)                    # the wool on its head
    F.tube([(0, .37, .565), (0, .425, .550), (0, .452, .480), (0, .456, .415)], [.036, .036, .034, .026], k=.02)
    # head
    F.ell((0, -.455, .742), (.068, .072, .066), fm, k=.020, tag="face")
    F.cap((0, -.500, .728), (0, -.605, .680), .055, .040, fm, k=.026)
    F.ell((0, -.618, .678), (.036, .026, .031), fm, k=.014)
    F.cap((0, -.470, .690), (0, -.590, .658), .040, .028, fm, k=.018)
    for e, s in SIDES:
        F.ell((s * .046, -.500, .777), (.022, .028, .010), fm, R=ry(s * 24), k=.014)
        F.ell((s * .058, -.522, .748), (.020, .023, .021), fm, k=.005, cut=True)
        R = ry(s * 14) @ rz(s * -12)
        F.ell((s * .118, -.440, .752), (.058, .013, .027), fm, R=R, k=.014, tag="ear")
        F.ell((s * .122, -.4545, .752), (.045, .011, .018), fm, R=R, k=.005, cut=True)
    for e, s in SIDES:
        a, f, h, q = (J[b + e] for b in ("arm_", "fore_", "hand_", "hoof_"))
        F.cap(a, f, .070, .050, k=.04)
        F.cap(f, h, .035, .0245, k=.02)
        F.ell(h, (.0265, .0275, .030), k=.012)
        F.cap(h, q, .0215, .0200, k=.010)
        F.cap(q, (s * .092, -.190, .034), .0225, .0225, k=.010)
        t, n, o_, r = (J[b + e] for b in ("thigh_", "shin_", "hock_", "toe_"))
        F.ell((s * .092, .245, .400), (.060, .105, .115), R=rx(-10), k=.05, disp=lumps, pad=.03)
        F.cap(n + [0, .01, .01], o_, .046, .0245, k=.02)
        F.ell(o_ + [0, .004, 0], (.0225, .0280, .032), k=.012)
        F.cap(o_, r, .0220, .0200, k=.010)
        F.cap(r, (s * .092, .281, .034), .0225, .0225, k=.010)
        for y0 in (-.194, .279):
            for d in (-1, 1):
                def claw(P, c=np.float32((s * .092 + d * .0135, y0, 0))):
                    q_ = P - c
                    z = q_[:, 2]
                    w = np.interp(z, [0, .042], [1.0, .74]).astype(np.float32)
                    e_ = np.hypot(q_[:, 0] / (.0145 * w), (q_[:, 1] + .009 * (1 - z / .042)) / (.034 * w)) - 1
                    return np.maximum(np.maximum(e_ * .013, z - .041), -z + .0005).astype(np.float32)
                F.add(claw, (s * .092 + d * .0135 - .025, y0 - .052, 0), (s * .092 + d * .0135 + .025, y0 + .042, .042), hoofm, k=.002, bias=.002, tag="hoof")
    A.sculpt(F, .0062, 11000, weights=C.weights, keep=.02)
    lids = {}
    for e, s in SIDES:
        lids[e] = eyeball(A, C, J["lid_" + e] + [-s * .002, 0, 0], (s * .78, -.62, .04), .0200, (.55, .36, .10) if k != "bruin" else (.30, .17, .07), B["face"], pupil=.72, open_=50, irisr=1.30)
    return F, lids


def groom(P, N):
    """Wool stands out and hangs a little."""
    G = np.zeros_like(P)
    G[:, 2] = -1.0
    G -= N * np.einsum("ij,ij->i", G, N)[:, None]
    G /= np.maximum(np.linalg.norm(G, axis=1, keepdims=True), 1e-6)
    L = .030 * ramp(woolly(P), .35, .75) * (1 - .35 * ramp(-P[:, 1], .36, .42))
    return G, L, .030


def noise(out):
    """The wool from above: curls in red (how high it is there), a number per curl in green. It repeats without a seam. The same kind of picture as Art/Pet/fur_noise.png."""
    n, r = 512, np.random.RandomState(21)
    g = 13                                                                     # curls across
    y, x = np.mgrid[0:n, 0:n].astype(np.float32) / n * g
    off, own, tall = r.uniform(.15, .85, (g, g, 2)).astype(np.float32), r.uniform(0, 1, (g, g)).astype(np.float32), r.uniform(.62, 1.0, (g, g)).astype(np.float32)
    turn = r.uniform(0, 6.28, (g, g)).astype(np.float32)
    best, num = np.zeros((n, n), np.float32), np.zeros((n, n), np.float32)
    for dy in (-1, 0, 1):
        for dx in (-1, 0, 1):
            j, i = np.floor(y).astype(int) + dy, np.floor(x).astype(int) + dx
            jj, ii = j % g, i % g
            a, b = y - j - off[jj, ii, 0], x - i - off[jj, ii, 1]
            d, th = np.hypot(a, b), np.arctan2(a, b)
            curl = .5 + .5 * np.sin(th * 1.0 + d * 11.0 + turn[jj, ii])                 # every curl winds up like a shell
            h = tall[jj, ii] * np.sqrt(np.clip(1 - (d / .90) ** 2, 0, 1)) * (.86 + .14 * curl)
            m = h > best
            best[m], num[m] = h[m], own[jj, ii][m]
    # every curl is a bunch of fine hairs: little cones side by side, the curl says how far they come
    h2 = 74
    y, x = np.mgrid[0:n, 0:n].astype(np.float32) / n * h2
    off, tall = r.uniform(.1, .9, (h2, h2, 2)).astype(np.float32), r.uniform(.45, 1.0, (h2, h2)).astype(np.float32)
    hair = np.zeros((n, n), np.float32)
    for dy in (-1, 0, 1):
        for dx in (-1, 0, 1):
            j, i = np.floor(y).astype(int) + dy, np.floor(x).astype(int) + dx
            jj, ii = j % h2, i % h2
            hair = np.maximum(hair, tall[jj, ii] * np.clip(1.12 - np.hypot(y - j - off[jj, ii, 0], x - i - off[jj, ii, 1]) * 1.15, 0, 1))
    asset.save_image(os.path.join(out, "fur_noise.png"), np.stack([np.clip((.42 + .58 * best) * (.25 + .80 * hair), 0, 1), num, np.zeros_like(best)], 2).astype(np.float32))


NOSE = np.array([0, -.622, .640])


def table(C, lids):
    names = ("neck", "nape", "head")

    def blink(T, p, at):
        k = max(math.exp(-((p - a) / .008) ** 2) for a in at)
        for e, _ in SIDES:
            n, ax = lids[e]
            T[n] = np.asarray(rot(ax, 62 * k))

    def ears(T, p, flick=(), down=0.0):
        for e, s in SIDES:
            f = max([bump(p, a, a + .010, .010) for a, q in flick if q == e] or [0])
            T["ear_" + e] = np.asarray(ry(s * (down + 5 * s1(p, .2 * s) + 24 * f)) @ rz(s * (8 * s1(p * 2, .1) - 22 * f)))

    def wag(T, p, a, n):
        T["tail1"], T["tail2"] = (0, 10 * a * s1(p * n), 0), (0, 18 * a * s1(p * n, -.12), 0)

    def idle(t, n=210):
        p = t / n
        T = {}
        look_ = 32 * bump(p, .10, .36, .05) - 30 * bump(p, .54, .80, .05)
        br = s1(p * 5)
        T["neck"], T["nape"] = (2 * s1(p), 0, look_ * .3), (2 * s1(p, .3), 0, look_ * .3)
        T["head"] = (3 * s1(p * 2, .1) + 5 * bump(p, .4, .5), 6 * s1(p, .15), look_ * .5)
        T["jaw"] = (4 + 4 * s1(p * 13), 0, 5 * s1(p * 13, .25))
        ears(T, p, ((.18, "l"), (.24, "r"), (.61, "r"), (.66, "l"), (.9, "l")))
        wag(T, p, bump(p, .38, .55), 14)
        blink(T, p, (.08, .34, .37, .60, .86))
        return C.step(T, (0, 0, .0015 * br), {k: (0, 0, 0, 0) for k in LEGS})

    def graze(t, n=210):
        p = t / n
        T = {"chest": (11.0, 0, 0), "loin": (2, 0, 0)}
        yaw = 16 * s1(p, .1) + 6 * s1(p * 3)
        T["neck"], T["nape"], T["head"] = (0, 0, yaw * .4), (0, 0, yaw * .3), (0, 5 * s1(p * 2), yaw * .5)
        tear = max(0.0, s1(p * 7)) ** 3
        C.reach(T, names, (1.0, .12, -.78), NOSE, "head", .022 + .016 * tear + .006 * s1(p * 2, .3), (0, 0, -.022))
        T["head"] = (T["head"][0] - 6 * tear, T["head"][1], T["head"][2])
        T["jaw"] = (4 + 4 * s1(p * 14), 0, 5 * s1(p * 14, .25))
        ears(T, p, ((.15, "r"), (.19, "r"), (.52, "l"), (.78, "r")), 6)
        wag(T, p, .3 + .8 * bump(p, .60, .75), 14)
        blink(T, p, (.2, .48, .83))
        return C.step(T, (0, 0, -.022), {"fl": (-.045, 0, 0, 0), "fr": (.03, 0, 0, 0), "hl": (0, 0, 0, 0), "hr": (.012, 0, 0, 0)})

    def walk(t, n=21, v=.88, st=.62, lift=.050):
        p = t / n
        T = {"hips": (1.0 * s1(p * 2), 2 * s1(p, .1), 1.6 * s1(p)), "loin": (0, -1 * s1(p, .1), -1.6 * s1(p)), "chest": (-1.2 * s1(p * 2, .1), -1.0 * s1(p, .35), 0), "neck": (4 + 3 * s1(p * 2, .15), 0, 2 * s1(p)), "head": (-3 * s1(p * 2, .05), 0, -2 * s1(p))}
        ears(T, p)
        wag(T, p, .6, 1)
        return C.step(T, (0, 0, -.008 + .005 * s1(p * 2, .4)), {k: gait(p + q, n, v, st, lift, f, 24) for k, q, f in (("hl", 0, -34), ("fl", .25, 52), ("hr", .5, -34), ("fr", .75, 52))})

    def run(t, n=13, v=2.7, st=.34, lift=.085):
        """Bounding: the hind legs together, then the front ones."""
        p = t / n
        a = 9 * s1(p, .06)
        T = {"hips": (a, 0, 0), "loin": (-.9 * a - 3 * s1(p, .3), 0, 0), "chest": (-.8 * a, 0, 0), "neck": (-4 + 7 * s1(p, .20), 0, 0), "nape": (3 * s1(p, .1), 0, 0), "head": (-4 * s1(p, .12), 0, 0)}
        for e, s in SIDES:
            T["ear_" + e] = np.asarray(ry(s * (-4 + 20 * s1(p, .3))))
        T["tail1"], T["tail2"] = (-22 + 10 * s1(p), 0, 0), (-14 + 10 * s1(p, -.1), 0, 0)
        return C.step(T, (0, 0, .012 + .030 * s1(p, -.05)), {k: gait(p + q, n, v, st, lift, f, 26) for k, q, f in (("hl", .0, -48), ("hr", .08, -48), ("fl", .52, 70), ("fr", .62, 70))})

    def lie(t, n=210):
        p = t / n
        br = s1(p * 5)
        look_ = 34 * bump(p, .15, .42, .05) - 30 * bump(p, .62, .86, .05)
        T = {"loin": (.6 * br, 0, 0), "neck": (-2 + 2 * s1(p), 0, look_ * .3), "nape": (0, 0, look_ * .3), "head": (2 + 2 * s1(p * 2, .1), 5 * s1(p, .15), look_ * .5), "jaw": (4 + 4 * s1(p * 13), 0, 5 * s1(p * 13, .25))}
        ears(T, p, ((.2, "l"), (.25, "l"), (.5, "r"), (.54, "r"), (.92, "l")))
        for e, s in SIDES:
            T["arm_" + e], T["fore_" + e], T["hand_" + e], T["hoof_" + e] = (-28, s * 4, 0), (-50, 0, 0), (158, 0, 0), (14, 0, 0)
            T["thigh_" + e], T["shin_" + e], T["hock_" + e], T["toe_" + e] = np.asarray(ry(-s * 10) @ rx(-34)), (40, 0, 0), (-94, 0, 0), (8, 0, 0)
        wag(T, p, .3, 3)
        blink(T, p, (.1, .13, .45, .7, .9))
        return C.pose(T, (0, 0, -.265 + .0015 * br))
    return [("idle", 210, True, 0.0, idle), ("walk", 21, True, .88, walk), ("run", 13, True, 2.7, run), ("graze", 210, True, 0.0, graze), ("lie", 210, True, 0.0, lie)]


def make(k, out, size):
    C = Beast(JOINTS, flesh(), .040, LEGS)
    A = asset.Asset("farm_sheep_" + k, C, size)
    F, lids = sculpt(A, k)
    S = paint.Shade([F], voxel=.014, reach=.14)
    A.shade = lambda P, N: .62 + .38 * S(P, N)
    A.build()
    return finish(A, C, out, table(C, lids), dict(kind="sheep", length=1.2), wool=((0,), groom, [(3600, 9), (1500, 5)], .30))


LOOK = [(0, (0, -.08, .45), 3.4, 62, 9), (0, (0, -.47, .72), 1.3, 30, 5), (330, (0, -.1, .35), 3.4, 118, 12), (218, (0, -.1, .42), 3.4, 90, 4), (237, (0, -.1, .42), 3.4, 70, 6), (520, (0, -.1, .3), 3.2, 50, 14)]
