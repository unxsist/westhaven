"""Hens, a cock and ducks: a brown hen, a white hen, a cock; a drake with a green head and a brown duck. Two bodies, five coats."""
import math

import numpy as np

import asset
import geo
import paint
from beast import SIDES, TAU, Beast, bump, eyeball, finish, gait, s1
from geo import NOISE, ramp, rot, rx, ry, rz
from paint import Mat, lin
from sea import mixc

NAMES = [("hen", "bruin"), ("hen", "wit"), ("hen", "haan"), ("duck", "man"), ("duck", "vrouw")]
HEN = {"bruin": dict(body=(.52, .245, .095), edge=(.30, .125, .050), neck=(.70, .38, .13), tail=(.20, .095, .055), cock=False),
       "wit": dict(body=(.93, .91, .86), edge=(.74, .70, .63), neck=(.95, .93, .88), tail=(.90, .88, .83), cock=False),
       "haan": dict(body=(.40, .125, .050), edge=(.20, .055, .030), neck=(.86, .47, .10), tail=(.028, .085, .075), cock=True)}


def lap(u, v, wide=.62):
    """Feathers lying over each other like tiles on a roof, tips to +v: (0 at the rim of a feather .. 1 at its root, a number per feather)."""
    best, num = np.full(len(u), -1.0, np.float32), np.zeros(len(u), np.float32)
    j0 = np.floor(v)
    for k in (0, 1, 2):                                                                  # the row behind first: the one in front lies over it
        j = j0 - k
        off = .5 * np.mod(j, 2)
        i = np.floor(u - off + .5)
        d = np.hypot((u - i - off) / wide, (v - j) / 1.75)
        on = d < 1
        best[on], num[on] = (1 - d)[on], np.mod(np.sin(i[on] * 12.9898 + j[on] * 78.233) * 43758.5453, 1)
    return np.clip(best, 0, 1), num


def scales(P, size, axis=(0, .20), neck=None):
    """Feathers round a body that lies along y, and down a neck: size is how broad one is."""
    x, y, z = P[:, 0], P[:, 1], P[:, 2]
    r = np.hypot(x - axis[0], z - axis[1])
    a, i = lap(np.arctan2(x - axis[0], axis[1] - z) * np.float32(.085) / size, (y + .10 * r) / size)
    if neck is not None:
        zc, slope, y0 = neck
        w = ramp(z + .6 * (-y - .10), zc - .012, zc + .012)
        yc = y0 + slope * (z - zc)
        b, k = lap(np.arctan2(x, y - yc) * np.float32(.036) / (size * .62), -z / (size * .75))
        a, i = a * (1 - w) + b * w, np.where(w > .5, k, i)
    return a, i


# A hen is lower and rounder than her bones were drawn: everything goes through this.
LOW_A = [0, .018, .090, .140, .190, .275, .340, .392, .470]
LOW_B = [0, .018, .062, .094, .134, .212, .258, .300, .378]


def low(p):
    return (p[0], p[1], float(np.interp(p[2], LOW_A, LOW_B)))


# ================================================================ the hen
HJ = [("hips", None, (0, .02, .215)), ("chest", "hips", (0, -.05, .225)), ("neck", "chest", (0, -.095, .275)), ("nape", "neck", (0, -.110, .340)), ("head", "nape", (0, -.112, .392)), ("jaw", "head", (0, -.135, .388)),
      ("lid_l", "head", (.0165, -.1275, .4045)), ("lid_r", "head", (-.0165, -.1275, .4045)), ("tail1", "hips", (0, .115, .265)), ("tail2", "tail1", (0, .165, .310)),
      ("wing_l", "chest", (.066, -.060, .255)), ("wing_r", "chest", (-.066, -.060, .255))]
for _e, _s in SIDES:
    HJ += [("thigh_" + _e, "hips", (_s * .040, .020, .190)), ("shin_" + _e, "thigh_" + _e, (_s * .044, -.018, .140)), ("hock_" + _e, "shin_" + _e, (_s * .042, .030, .090)), ("toe_" + _e, "hock_" + _e, (_s * .042, .004, .018))]


HJ = [(n, p, low(q)) for n, p, q in HJ]


def hen_flesh():
    T = [("hips", (0, .02, .21), (0, .09, .235), .055), ("chest", (0, -.045, .21), (0, -.02, .215), .06), ("neck", (0, -.092, .280), (0, -.106, .325), .035), ("nape", (0, -.110, .345), (0, -.112, .380), .025), ("head", (0, -.115, .402), (0, -.150, .398), .02),
         ("tail1", (0, .125, .275), (0, .155, .305), .02), ("tail2", (0, .170, .315), (0, .200, .370), .02), ("jaw", (0, -.150, .386), (0, -.165, .384), .003)]
    for e, s in SIDES:
        T += [("wing_" + e, (s * .078, -.05, .235), (s * .066, .08, .225), .012), ("thigh_" + e, (s * .041, .012, .178), (s * .044, -.010, .150), .022), ("shin_" + e, (s * .044, -.012, .132), (s * .042, .022, .098), .012),
              ("hock_" + e, (s * .042, .027, .080), (s * .042, .008, .030), .006), ("toe_" + e, (s * .042, .004, .012), (s * .042, -.035, .006), .012)]
    return [(n, low(a), low(b), r) for n, a, b, r in T]


HLEGS = {"l": ("thigh_l", "shin_l", "hock_l", "toe_l", .0), "r": ("thigh_r", "shin_r", "hock_r", "toe_r", .0)}


def hen(A, k):
    B, C = HEN[k], A.rig
    cock = B["cock"]
    JJ = {n: np.array(p) for n, _, p in HJ}

    tile = lambda P: scales(P, .0215, (0, .165), (.232, -.25, -.098))  # noqa: E731

    def plumes(P, N, o):
        x, y, z = P[:, 0], P[:, 1], np.interp(P[:, 2], LOW_B, LOW_A).astype(np.float32)
        a, i = tile(P)
        f = NOISE.fbm(P * np.float32((260, 70, 160)), 2)
        o["rgb"][:] = lin(B["body"])
        nk = ramp(z + .8 * (-y - .10), .275, .315) * (y < -.02)
        mixc(o, B["edge"], .75 * (1 - ramp(a, .05, .24)) * (1 - .6 * nk))
        mixc(o, B["neck"], nk * .85)
        tl = ramp(y, .118, .150) * ramp(z, .245, .275)
        mixc(o, B["tail"], tl)
        if k == "haan":
            mixc(o, (.80, .42, .09), .9 * ramp(y, .02, .08) * ramp(z, .245, .265) * (1 - tl))                  # the golden saddle
            mixc(o, (.030, .060, .055), (1 - ramp(z, .165, .19)) * (1 - nk))
        o["rgb"] *= (1 + .16 * f + .26 * (i - .5) * (1 - tl) + .10 * (a - .4))[:, None]
        o["rough"][:] = .64 if k != "haan" else .50
        for s in (1, -1):
            e = np.linalg.norm(P - EYE * [s, 1, 1], axis=1)
            mixc(o, (.80, .10, .07), np.clip((.0165 - e) / .003, 0, 1))                       # the red round its eye
    EYE = np.float32(low((.0195, -.1275, .4045)))
    m = Mat((1, 1, 1), .62, detail=plumes, grain=0.0, wash=.6, bump=lambda P: .0016 * ramp(tile(P)[0], .0, .22) + .0005 * NOISE.fbm(P * np.float32((300, 60, 160)), 2))
    red = Mat((.83, .085, .060), .50, grain=.06, wash=.5, bump=lambda P: .0004 * NOISE.fbm(P * np.float32(400), 2))
    horn = Mat((.90, .62, .20), .38, grain=.05, wash=.4)
    leg = Mat((.88, .60, .18), .52, grain=.05, wash=.6, bump=lambda P: .0004 * np.sin(P[:, 2] * 1500) * (P[:, 2] < .1))
    F = geo.Field()
    F.mat = m
    Z = low
    F.ell(Z((0, .010, .215)), (.080, .122, .074), R=rx(-6), tag="body")
    F.ell(Z((0, -.060, .215)), (.070, .070, .070), k=.03)                                     # a full breast
    F.ell(Z((0, .085, .250)), (.052, .072, .050), R=rx(-34), k=.035)
    F.cap(Z((0, -.080, .260)), Z((0, -.108, .335)), .050, .033, k=.03)
    F.cap(Z((0, -.106, .330)), Z((0, -.113, .392)), .033, .0265, k=.012)
    F.ell(Z((0, -.118, .402)), (.0250, .0315, .0255), k=.008)
    for e, s in SIDES:
        F.ell(Z((s * .078, .012, .232)), (.015, .088, .044), R=rz(s * 6) @ rx(-10), k=.004, bias=-.001, tag="wing")
        F.ell(Z((s * .070, .085, .238)), (.011, .044, .019), R=rz(s * 13) @ rx(-14), k=.006)
        F.ell(Z((s * .040, .008, .172)), (.034, .038, .036), k=.016)                         # trousers
        a, b, c, d = (JJ[q + e] for q in ("thigh_", "shin_", "hock_", "toe_"))
        F.cap(b + [0, .006, .010], c + [0, -.004, .004], .016, .0080, k=.010)
        F.cap(c, d, .0066, .0058, leg, k=.004)
        for ang_, L in ((-26, .046), (0, .055), (26, .046)):                                  # three toes forward, one back
            w = rz(ang_ * 1.0) @ np.array([0, -1.0, 0])
            t = d + [0, 0, -.010] + w * L
            F.cap(d + [0, 0, -.006], (t[0], t[1], .0055), .0056, .0040, leg, k=.004)
            F.cap((t[0], t[1], .0055), (t[0] + w[0] * .009, t[1] + w[1] * .009, .003), .0034, .0010, horn, k=.002)
        F.cap(d + [0, .002, -.004], d + [0, .026, -.0125], .0050, .0034, leg, k=.004)
        F.ell(EYE * [s, 1, 1] + [s * .002, 0, 0], (.0070, .0095, .0095), k=.002, cut=True)
    # beak, comb, wattles
    h0 = EYE[2] - .4045
    F.cap((0, -.142, .3985 + h0), (0, -.172, .3905 + h0), .0105, .0020, horn, k=.003)
    F.cap((0, -.142, .3925 + h0), (0, -.163, .3870 + h0), .0080, .0018, horn, k=.002)
    big = 1.55 if cock else 1.0
    for y, h, r in ((-.146, .010, .0055), (-.131, .019, .0070), (-.114, .022, .0076), (-.097, .017, .0070), (-.083, .008, .0055)):
        F.ell((0, y, .421 + h0 + h * .5 * big), (.0034, r * (1 + .25 * (big - 1)), .008 + h * .55 * big), red, k=.004, tag="comb")
    F.box((0, -.116, .4225 + h0), (.0030, .030, .007), .003, red, k=.006)
    for e, s in SIDES:
        F.ell((s * .0095, -.141, .372 + h0 - .007 * (big - 1)), (.0050, .0095, .0140 * big), red, k=.004, tag="wattle")
    # the tail: a fan of feathers
    root = np.array(Z((0, .100, .262)))
    if cock:                                                                             # long shining sickles
        for sx, L, up in ((.004, 1.0, 1.0), (-.004, 1.05, .93), (.013, .90, .84), (-.013, .88, .90), (.021, .78, .66), (-.021, .80, .62), (.0, .95, 1.10), (.010, .72, 1.02), (-.010, .74, .98), (.026, .62, .45), (-.026, .60, .48)):
            pts = [root + q for q in ((sx * .5, .0, .0), (sx * 1.0, .040 * L, .060 * up), (sx * 1.6, .085 * L, .108 * up), (sx * 2.2, .135 * L, .118 * up), (sx * 2.6, .178 * L, .085 * up), (sx * 2.9, .200 * L, .030 * up))]
            F.tube(pts, [.008, .0105, .0115, .0100, .0070, .0025], k=.005, tag="tail")
    else:
        for a in np.linspace(-62, 62, 9):
            R = rx(46) @ rz(-a * .55)
            c = root + R @ np.array([0, .050, 0])
            F.ell(c, (.0145, .060, .0055), R=R @ ry(a * .5), k=.004, tag="tail")
    A.sculpt(F, .0030, 5200, weights=C.weights, keep=.02, snap=0)
    lids = {}
    for e, s in SIDES:
        lids[e] = eyeball(A, C, EYE * [s, 1, 1] - [s * .0005, .0004, 0], (s * .92, -.38, .05), .0082, (.88, .42, .06), (.80, .16, .10), pupil=.52, open_=58, irisr=1.5, density=5.0)
    return F, lids


def hen_table(C, lids):
    NOSE = np.array(low((0, -.172, .3905)))
    names = ("neck", "nape", "head")

    def blink(T, p, at):
        k = max(math.exp(-((p - a) / .008) ** 2) for a in at)
        for e, _ in SIDES:
            n, ax = lids[e]
            T[n] = np.asarray(rot(ax, 62 * k))
    still = {q: (0, 0, 0, 0) for q in HLEGS}

    def idle(t, n=180):
        """Its head stands still and jumps, as with every hen."""
        p = t / n
        T = {}
        ys = [0, 38, 30, -35, -46, 12, 0]
        at = [0, .10, .27, .42, .58, .76, .93]
        yaw = sum((b - a) * float(geo.sm(np.clip((p - c) / .022, 0, 1))) for a, b, c in zip(ys[:-1], ys[1:], at[1:]))
        roll = 14 * bump(p, .30, .40, .02) - 14 * bump(p, .60, .74, .02)
        T["neck"], T["nape"], T["head"] = (2 * s1(p), 0, yaw * .25), (0, 0, yaw * .25), (0, roll, yaw * .5)
        fl = bump(p, .80, .90, .02)                                                     # shakes its feathers
        for e, s in SIDES:
            T["wing_" + e] = np.asarray(ry(-s * (3 + 16 * fl * abs(s1(p * 26)))))
        T["tail1"] = (3 * s1(p * 3) - 8 * fl, 0, 9 * fl * s1(p * 24))
        blink(T, p, (.08, .34, .50, .70, .97))
        return C.step(T, (0, 0, .0008 * s1(p * 4)), still)

    def peck(t, n=120):
        """Scratches twice, steps back, and pecks."""
        p = t / n
        T = {}
        s_ = bump(p, .02, .30, .02)
        kick = max(0, s1(p * 12.5)) * s_
        down = .30 + .70 * bump(p, .36, .94, .04)
        peckz = .5 + .5 * math.cos(TAU * (p - .40) * 9) if .36 < p < .94 else 0.0
        C.reach(T, names, (1.0, .30, -.25), NOSE, "head", .012 + (1 - down) * .24 + .040 * (1 - peckz) * (p > .36) * (p < .94), (0, 0, -.006))
        T["head"] = (T["head"][0], 8 * s1(p * 3) * down, 10 * s1(p * 2) * down)
        T["hips"] = (6 * down, 0, 0)
        T["tail1"] = (-6 * down + 3 * s1(p * 4), 0, 0)
        for e, s in SIDES:
            T["wing_" + e] = np.asarray(ry(-s * (3 + 4 * kick)))
        blink(T, p, (.34, .97))
        return C.step(T, (0, 0, -.006), {"l": (.045 * kick, .014 * kick, 30 * kick, 0), "r": (.0, 0, 0, 0)})

    def walk(t, n=16, v=.30, st=.60, lift=.030):
        p = t / n
        bob = s1(p * 2, .05)
        T = {"hips": (1.5 * s1(p * 2), 4 * s1(p, .1), 4 * s1(p)), "neck": (4 + 13 * bob, 0, -2 * s1(p)), "nape": (-7 * bob, 0, 0), "head": (-3 - 6 * bob, 0, -2 * s1(p)), "tail1": (3 * s1(p * 2, .2), 0, 0)}
        return C.step(T, (0, 0, -.004 + .003 * s1(p * 2, .3)), {q: gait(p + a, n, v, st, lift, f, 24) for q, a, f in (("l", 0, 34), ("r", .5, 34))})

    def run(t, n=9, v=2.4, st=.24, lift=.050):
        """Head low, wings half open: a hen in a hurry."""
        p = t / n
        T = {"hips": (12 + 2 * s1(p * 2), 7 * s1(p, .1), 6 * s1(p)), "neck": (30 + 5 * s1(p * 2), 0, -3 * s1(p)), "nape": (-6, 0, 0), "head": (-32 - 4 * s1(p * 2), 0, -3 * s1(p)), "tail1": (-10 + 5 * s1(p * 2, .2), 0, 0)}
        for e, s in SIDES:
            T["wing_" + e] = np.asarray(ry(-s * (34 + 20 * s1(p * 2, .1))) @ rz(s * 14))
        return C.step(T, (0, 0, .002 + .007 * s1(p * 2, .1)), {q: gait(p + a, n, v, st, lift, f, 30, .03) for q, a, f in (("l", 0, 46), ("r", .5, 46))})
    return [("idle", 180, True, 0.0, idle), ("walk", 16, True, .30, walk), ("run", 9, True, 2.4, run), ("peck", 120, True, 0.0, peck)]


# ================================================================ the duck
DJ = [("hips", None, (0, .03, .150)), ("chest", "hips", (0, -.06, .150)), ("neck", "chest", (0, -.125, .185)), ("nape", "neck", (0, -.150, .245)), ("head", "nape", (0, -.158, .295)), ("jaw", "head", (0, -.190, .290)),
      ("lid_l", "head", (.0195, -.1790, .3165)), ("lid_r", "head", (-.0195, -.1790, .3165)), ("tail1", "hips", (0, .155, .175)), ("tail2", "tail1", (0, .200, .190)),
      ("wing_l", "chest", (.078, -.075, .190)), ("wing_r", "chest", (-.078, -.075, .190))]
for _e, _s in SIDES:
    DJ += [("thigh_" + _e, "hips", (_s * .048, .030, .125)), ("shin_" + _e, "thigh_" + _e, (_s * .050, .005, .095)), ("hock_" + _e, "shin_" + _e, (_s * .046, .040, .066)), ("toe_" + _e, "hock_" + _e, (_s * .046, .018, .014))]


def duck_flesh():
    T = [("hips", (0, .03, .145), (0, .11, .160), .06), ("chest", (0, -.06, .140), (0, -.03, .145), .065), ("neck", (0, -.125, .195), (0, -.145, .235), .03), ("nape", (0, -.151, .252), (0, -.157, .285), .024), ("head", (0, -.165, .312), (0, -.235, .295), .022),
         ("tail1", (0, .165, .178), (0, .195, .188), .018), ("tail2", (0, .205, .192), (0, .235, .205), .015)]
    for e, s in SIDES:
        T += [("wing_" + e, (s * .088, -.06, .180), (s * .055, .13, .190), .012), ("thigh_" + e, (s * .049, .024, .116), (s * .050, .010, .100), .02), ("shin_" + e, (s * .050, .010, .090), (s * .047, .034, .071), .010),
              ("hock_" + e, (s * .046, .037, .058), (s * .046, .020, .022), .006), ("toe_" + e, (s * .046, .016, .010), (s * .046, -.030, .005), .016)]
    return T


DLEGS = {"l": ("thigh_l", "shin_l", "hock_l", "toe_l", .010), "r": ("thigh_r", "shin_r", "hock_r", "toe_r", .010)}
WATER = .118                                                                            # how deep it lies when it swims


def duck(A, k):
    C, man = A.rig, k == "man"
    JJ = {n: np.array(p) for n, _, p in DJ}

    tile = lambda P: scales(P, .0200, (0, .140))  # noqa: E731

    def plumes(P, N, o):
        x, y, z = np.abs(P[:, 0]), P[:, 1], P[:, 2]
        a, i = tile(P)
        f = NOISE.fbm(P * np.float32((240, 60, 160)), 2)
        n = NOISE.fbm(P * np.float32((420, 420, 420)), 2)
        head = ramp(z + .35 * (-y - .14), .232, .236)
        if man:
            o["rgb"][:] = lin((.70, .69, .67))
            o["rgb"] *= (1 + .10 * np.sin(NOISE.fbm(P * np.float32(60), 2) * 9 + z * 900))[:, None]     # fine grey pencil lines
            mixc(o, (.33, .165, .095), ramp(-y + .10 * z, .110, .120) * (1 - head))                      # chestnut breast
            back = ramp(z + .10 * f * .1, .196, .206) * ramp(y, -.07, -.03)
            mixc(o, (.42, .36, .31), .8 * back)
            mixc(o, (.035, .040, .038), ramp(y, .150, .162) * (1 - ramp(y, .190, .200)))
            mixc(o, (.93, .92, .89), ramp(y, .192, .202))
            mixc(o, (.95, .94, .91), ramp(z + .35 * (-y - .14), .220, .224) * (1 - head))                # the white ring
            mixc(o, (.018, .165, .085), head)                                                         # the green head, blue in some light
            mixc(o, (.030, .085, .200), .55 * head * ramp(NOISE.fbm(P * np.float32(22), 2), -.05, .3))
            o["rough"][:] = .62 * (1 - head) + .26 * head
        else:
            o["rgb"][:] = lin((.60, .445, .285))
            mixc(o, (.225, .135, .080), .80 * ramp(a, .12, .20) * (1 - ramp(a, .52, .62)))
            mixc(o, (.66, .52, .36), head)
            mixc(o, (.24, .15, .09), head * ramp(n, .02, .25) * .7)
            line = np.exp(-((z - .3175 - .10 * (y + .18)) / .0045) ** 2) * head
            mixc(o, (.17, .105, .065), line)
            mixc(o, (.20, .13, .08), head * ramp(z, .330, .340))
            o["rough"][:] = .64
        # the blue mirror in its wing: a soft patch of folded feathers with a little white before and behind, no sticker
        u = (z - .163 + .12 * (y - .075)) / .0115
        v = (y - .075 - .006 * u) / .027
        e = np.sqrt(u * u + np.abs(v) ** 2.6)
        on = np.clip((1.12 - e) * 3.2, 0, 1) * (x > .055)
        mixc(o, (.80, .78, .73), .85 * on * np.clip((np.abs(v) - .66) / .14, 0, 1))
        mixc(o, (.030, .085, .30), .92 * on * np.clip((.74 - np.abs(v)) / .12, 0, 1) * (.72 + .28 * f))
        o["rgb"] *= (1 + .14 * f + (.05 if man else .22) * (i - .5) * (1 - head))[:, None]
    m = Mat((1, 1, 1), .62, detail=plumes, grain=0.0, wash=.6, bump=lambda P: .0012 * ramp(tile(P)[0], .0, .22) * (P[:, 2] < .22) + .0004 * NOISE.fbm(P * np.float32((300, 60, 160)), 2))

    def beak(P, N, o):
        o["rgb"][:] = lin((.86, .72, .16) if man else (.80, .44, .13))
        for s in (1, -1):
            q = np.hypot((P[:, 1] + .207) / 1.8, P[:, 2] - .306)
            mixc(o, (.10, .08, .04), np.clip((.0022 - q) / .001, 0, 1) * (s * P[:, 0] > 0))
        mixc(o, (.20, .14, .05), .8 * np.exp(-((P[:, 2] - .2935 - .05 * (P[:, 1] + .24)) / .0012) ** 2) * (np.abs(P[:, 0]) > .004))
        mixc(o, (.12, .10, .06), ramp(-P[:, 1], .243, .249))
        o["rough"][:] = .34
    bm = Mat((1, 1, 1), .34, detail=beak, grain=.03, wash=.3)
    leg = Mat((.93, .46, .10), .45, grain=.05, wash=.5)
    F = geo.Field()
    F.mat = m
    F.ell((0, .020, .150), (.092, .165, .072), tag="body")
    F.ell((0, -.075, .150), (.076, .080, .070), k=.03)
    F.ell((0, .120, .165), (.060, .085, .045), R=rx(-10), k=.03)
    F.ell((0, .200, .186), (.030, .050, .012), R=rx(-20), k=.02)                               # the tail, a little up
    F.cap((0, -.100, .180), (0, -.150, .245), .050, .029, k=.035)
    F.cap((0, -.148, .240), (0, -.158, .300), .028, .026, k=.012)
    F.ell((0, -.168, .315), (.0275, .0350, .0275), k=.010)
    F.cap((0, -.192, .306), (0, -.222, .298), .0145, .0120, bm, k=.004)
    F.ell((0, -.228, .2965), (.0155, .0260, .0068), bm, R=rx(-8), k=.006)
    F.ell((0, -.220, .2895), (.0125, .0250, .0045), bm, R=rx(-8), k=.003)
    if man:                                                                              # the curl on his tail
        F.tube([(0, .185, .196), (0, .205, .214), (0, .200, .230), (0, .186, .228)], [.006, .006, .005, .003], Mat((.03, .035, .033), .5), k=.004)
    for e, s in SIDES:
        F.ell((s * .086, .010, .172), (.017, .112, .038), R=rz(s * 8) @ rx(-7), k=.004, bias=-.001, tag="wing")
        F.ell((s * .064, .118, .188), (.013, .062, .016), R=rz(s * 16) @ rx(-8), k=.006)
        F.ell((s * .0245, -.1800, .3165), (.0060, .0085, .0085), k=.002, cut=True)
        b, c, d = (JJ[q + e] for q in ("shin_", "hock_", "toe_"))
        F.ell((s * .048, .020, .105), (.024, .030, .026), k=.014)
        F.cap(b, c, .012, .0080, m, k=.008)
        F.cap(c, d, .0075, .0065, leg, k=.004)

        def web(P, d=np.float32((s * .046, .018, 0)), s=s):
            q = P - d
            u = -q[:, 1]
            half = np.interp(u, [-.008, .0, .052, .058], [.004, .008, .031, .030])
            edge = .003 * np.cos(q[:, 0] / .031 * TAU)
            top = .0040 + .0025 * np.exp(-((np.abs(q[:, 0]) - .55 * half) / .003) ** 2)
            return np.maximum(np.maximum(np.abs(q[:, 0]) - half, u - .056 - edge), np.maximum(q[:, 2] - top, -q[:, 2] + .0005)).astype(np.float32)
        F.add(web, (s * .046 - .036, -.045, 0), (s * .046 + .036, .030, .012), leg, k=.003, tag="web")
    A.sculpt(F, .0032, 5200, weights=C.weights, keep=.02, snap=0)
    lids = {}
    for e, s in SIDES:
        lids[e] = eyeball(A, C, np.array([s * .0205, -.1795, .3165]), (s * .93, -.34, .06), .0070, (.10, .055, .03), (.02, .12, .07) if man else (.42, .31, .20), pupil=.80, open_=58, irisr=1.5, density=5.0)
    return F, lids


def duck_table(C, lids):
    NOSE = np.array([0, -.250, .290])
    names = ("neck", "nape", "head")

    def blink(T, p, at):
        k = max(math.exp(-((p - a) / .008) ** 2) for a in at)
        for e, _ in SIDES:
            n, ax = lids[e]
            T[n] = np.asarray(rot(ax, 62 * k))

    def paddle(T, p, k=1.0):
        """The feet under water: push, fold, forward."""
        for e, a in (("l", 0), ("r", .5)):
            q = (p + a) % 1.0
            w = float(geo.sm(q / .45)) if q < .45 else 1 - float(geo.sm((q - .45) / .55))
            T["thigh_" + e], T["shin_" + e] = (30, 0, 0), (-10 + 26 * k * (w - .5), 0, 0)
            T["hock_" + e] = (30 * k * (w - .5), 0, 0)
            T["toe_" + e] = (-25 + 60 * k * w if q < .45 else 50 * k * w, 0, 0)

    def look(p, seq, at):
        return sum((b - a) * float(geo.sm(np.clip((p - c) / .05, 0, 1))) for a, b, c in zip(seq[:-1], seq[1:], at))

    def swim(t, n=120):
        p = t / n
        yaw = look(p, [0, 26, -22, 0], [.12, .46, .80])
        T = {"hips": (1.2 * s1(p * 2), 2.0 * s1(p, .2), 0), "neck": (3 * s1(p * 4), 0, yaw * .3), "nape": (0, 0, yaw * .3), "head": (-3 * s1(p * 4), 0, yaw * .5)}
        wag = bump(p, .60, .70, .02)
        T["tail1"], T["tail2"] = (4 * s1(p * 2, .3), 0, 14 * wag * s1(p * 20)), (0, 0, 14 * wag * s1(p * 20, -.1))
        for e, s in SIDES:
            T["wing_" + e] = np.asarray(ry(-s * (1 + 5 * wag * abs(s1(p * 20)))))
        paddle(T, p * 4)
        blink(T, p, (.10, .44, .78))
        return C.pose(T, (0, 0, -WATER + .004 * s1(p * 2, .1)))

    def dabble(t, n=180):
        """Head under, tail up; a shake when it comes back."""
        p = t / n
        d = float(geo.sm(np.clip((p - .10) / .10, 0, 1)) * (1 - geo.sm(np.clip((p - .62) / .10, 0, 1))))
        sh = bump(p, .76, .90, .03)
        T = {"hips": (76 * d, 0, 0), "chest": (6 * d, 0, 0), "neck": (22 * d + 4 * d * s1(p * 9), 0, 16 * sh * s1(p * 22)), "nape": (8 * d, 0, 0), "head": (-10 * d + 6 * d * s1(p * 9, .2), 10 * sh * s1(p * 22, .1), 22 * sh * s1(p * 22)),
             "tail1": (10 * d, 0, 16 * (sh + .5 * d) * s1(p * 18)), "tail2": (0, 0, 14 * sh * s1(p * 18, -.1))}
        for e, s in SIDES:
            T["wing_" + e] = np.asarray(ry(-s * (2 + 12 * sh * abs(s1(p * 22)))))
        paddle(T, p * (9 if d > .5 else 4), 1.0)
        blink(T, p, (.07, .74, .95))
        return C.pose(T, (0, 0, -WATER + .012 * d + .003 * s1(p * 3)))
    still = {q: (0, 0, 0, 0) for q in DLEGS}

    def idle(t, n=180):
        p = t / n
        yaw = look(p, [0, 34, -30, 0], [.14, .48, .82])
        wag = bump(p, .36, .46, .02)
        T = {"neck": (2 * s1(p * 2), 0, yaw * .3), "nape": (0, 0, yaw * .3), "head": (0, 9 * bump(p, .20, .40, .03), yaw * .5), "tail1": (0, 0, 16 * wag * s1(p * 30)), "tail2": (0, 0, 14 * wag * s1(p * 30, -.1))}
        for e, s in SIDES:
            T["wing_" + e] = np.asarray(ry(-s * (1 + 6 * wag * abs(s1(p * 30)))))
        blink(T, p, (.10, .45, .79))
        return C.step(T, (0, 0, .0008 * s1(p * 4)), still)

    def waddle(t, n=16, v=.40, st=.62, lift=.022):
        p = t / n
        T = {"hips": (2 * s1(p * 2), 9 * s1(p, .08), 8 * s1(p)), "chest": (0, -3 * s1(p, .08), -4 * s1(p)), "neck": (3 + 5 * s1(p * 2, .1), -3 * s1(p, .08), -2 * s1(p)), "head": (-3 - 3 * s1(p * 2, .1), -3 * s1(p, .08), -2 * s1(p)), "tail1": (0, 0, -12 * s1(p))}
        return C.step(T, (0, 0, -.004 + .003 * s1(p * 2, .3)), {q: gait(p + a, n, v, st, lift, f, 20) for q, a, f in (("l", 0, 26), ("r", .5, 26))})

    def run(t, n=9, v=1.9, st=.30, lift=.034):
        p = t / n
        T = {"hips": (-6 + 2 * s1(p * 2), 11 * s1(p, .08), 9 * s1(p)), "neck": (18 + 4 * s1(p * 2), -4 * s1(p), -4 * s1(p)), "head": (-12, -4 * s1(p), -4 * s1(p)), "tail1": (0, 0, -16 * s1(p))}
        for e, s in SIDES:
            T["wing_" + e] = np.asarray(ry(-s * (40 + 26 * s1(p * 2, .1))) @ rz(s * 16))
        return C.step(T, (0, 0, .004 * s1(p * 2, .1)), {q: gait(p + a, n, v, st, lift, f, 26, .01) for q, a, f in (("l", 0, 34), ("r", .5, 34))})

    def nibble(t, n=150):
        """On land: the beak through the grass."""
        p = t / n
        T = {"hips": (5, 0, 0)}
        yaw = 24 * s1(p * 2)
        T["neck"], T["nape"], T["head"] = (0, 0, yaw * .4), (0, 0, yaw * .3), (0, 0, yaw * .4)
        up = bump(p, .55, .75, .04)
        C.reach(T, names, (1.0, .30, -.10), NOSE, "head", .012 + .010 * abs(s1(p * 14)) + .24 * up, (0, 0, -.004))
        T["tail1"] = (0, 0, 8 * s1(p * 12) * (1 - up))
        blink(T, p, (.54, .66, .77))
        return C.step(T, (0, 0, -.004), still)
    return [("swim", 120, True, .35, swim), ("dabble", 180, True, 0.0, dabble), ("idle", 180, True, 0.0, idle), ("waddle", 16, True, .40, waddle), ("run", 9, True, 1.9, run), ("nibble", 150, True, 0.0, nibble)]


def make(name, out, size):
    kind, k = name.split("_")
    hen_ = kind == "hen"
    C = Beast(HJ if hen_ else DJ, hen_flesh() if hen_ else duck_flesh(), .022, HLEGS if hen_ else DLEGS)
    A = asset.Asset("farm_" + name, C, size)
    F, lids = (hen if hen_ else duck)(A, k)
    S = paint.Shade([F], voxel=.0075, reach=.07)
    A.shade = lambda P, N: .45 + .55 * S(P, N)
    A.build()
    return finish(A, C, out, hen_table(C, lids) if hen_ else duck_table(C, lids), dict(kind=kind, length=.4 if hen_ else .48), lods=(.45, .16))


# hen: idle 0, walk 181, run 198, peck 208 .. duck: swim 0, dabble 121, idle 302, waddle 483, run 500, nibble 510
LOOK = {"hen": [(0, (0, 0, .17), 1.5, 62, 9), (0, (0, -.12, .28), .70, 40, 6), (270, (0, 0, .14), 1.5, 118, 12), (185, (0, 0, .17), 1.5, 90, 4), (202, (0, 0, .17), 1.5, 60, 8), (60, (0, 0, .17), 1.5, 150, 14)],
        "duck": [(330, (0, 0, .17), 1.7, 62, 9), (330, (0, -.16, .28), .75, 40, 6), (180, (0, 0, .05), 1.7, 90, 12), (487, (0, 0, .17), 1.7, 90, 4), (504, (0, 0, .17), 1.7, 60, 8), (560, (0, 0, .15), 1.7, 130, 14)]}
