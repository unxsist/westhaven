"""His dog: one skeleton, six breeds, real fur, and the things that belong to it (kennel, basket, bowl, ball in the mouth, parachute, heart).

    blender -b --factory-startup --python Tools/pet/dog.py -- [--only golden,kennel] [--look] [--draft] [--out Art/Pet]

Sculpted and painted with the tools of Tools/hero (distance fields, see geo.py and asset.py). Metres, the dog looks at -Y, its left is +X, the
ground is z = 0. Nothing here moves: the game itself works out every pose (Source/Eiland/IslandPaws.cpp), with the joints that this script writes
to Source/Eiland/IslandPaws.inl. Two material slots: "skin" (M_Hero: bones and dyes) and "glass", which here means fur (M_PetFur): the same skin again,
layer upon layer, each a little further out, along the way the hair lies. TEXCOORD3.x says how far out, 0 to 1.
"""
import json
import math
import os
import sys
import time

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path[:0] = [os.path.join(os.path.dirname(HERE), "hero"), HERE]

import asset  # noqa: E402
import geo  # noqa: E402
import paint  # noqa: E402
import studio  # noqa: E402
from geo import NOISE, ramp, unit  # noqa: E402
from paint import Mat, lin  # noqa: E402
from sea import Critter, ball, dots, mixc  # noqa: E402

SIDES = (("l", 1), ("r", -1))

# ================================================================ the skeleton: name, parent, joint
JOINTS = [
    ("hips", None, (0, .200, .470)), ("loin", "hips", (0, .095, .485)), ("chest", "loin", (0, -.040, .485)), ("neck", "chest", (0, -.185, .515)), ("nape", "neck", (0, -.255, .590)), ("head", "nape", (0, -.315, .665)),
    ("jaw", "head", (0, -.385, .648)), ("tongue", "jaw", (0, -.440, .640)),
    ("ear_l", "head", (.058, -.335, .745)), ("ear_r", "head", (-.058, -.335, .745)), ("tip_l", "ear_l", (.090, -.335, .705)), ("tip_r", "ear_r", (-.090, -.335, .705)),
    ("lid_l", "head", (.0410, -.4270, .7100)), ("lid_r", "head", (-.0410, -.4270, .7100)),
    ("tail1", "hips", (0, .285, .500)), ("tail2", "tail1", (0, .335, .525)), ("tail3", "tail2", (0, .390, .558)), ("tail4", "tail3", (0, .440, .600)), ("tail5", "tail4", (0, .485, .652)),
]
for _e, _s in SIDES:
    JOINTS += [("blade_" + _e, "chest", (_s * .062, -.140, .490)), ("arm_" + _e, "blade_" + _e, (_s * .078, -.200, .365)), ("fore_" + _e, "arm_" + _e, (_s * .078, -.122, .262)), ("hand_" + _e, "fore_" + _e, (_s * .074, -.135, .085)),
               ("thigh_" + _e, "hips", (_s * .066, .205, .430)), ("shin_" + _e, "thigh_" + _e, (_s * .078, .135, .275)), ("hock_" + _e, "shin_" + _e, (_s * .076, .255, .155)), ("toes_" + _e, "hock_" + _e, (_s * .074, .236, .040))]
J = {n: np.array(p, float) for n, _, p in JOINTS}


def skeleton():
    C = Critter()
    for n, p, j in JOINTS:
        C.bone(n, p, j)
    return C


# which stretch of flesh belongs to which bone: from, to, radius. Every point of the skin goes to the nearest ones.
def flesh():
    T = [("hips", (0, .16, .46), (0, .25, .46), .085), ("loin", (0, .06, .44), (0, .13, .45), .085), ("chest", (0, -.15, .42), (0, .00, .43), .105), ("neck", (0, -.19, .50), (0, -.235, .56), .080), ("nape", (0, -.26, .60), (0, -.30, .645), .068),
         ("head", (0, -.36, .70), (0, -.54, .675), .060),
         ("tail1", J["tail1"], J["tail2"], .024), ("tail2", J["tail2"], J["tail3"], .022), ("tail3", J["tail3"], J["tail4"], .020), ("tail4", J["tail4"], J["tail5"], .018), ("tail5", J["tail5"], (0, .520, .715), .014)]
    for e, s in SIDES:
        T += [("ear_" + e, J["ear_" + e] + [s * .006, 0, -.002], J["tip_" + e], .016), ("tip_" + e, J["tip_" + e] + [s * .004, 0, -.012], J["tip_" + e] + [s * .010, -.004, -.070], .016),
              ("blade_" + e, (s * .070, -.145, .450), (s * .076, -.190, .375), .045), ("arm_" + e, J["arm_" + e], J["fore_" + e] + [0, -.010, .012], .038), ("fore_" + e, J["fore_" + e] + [0, -.004, -.014], J["hand_" + e] + [0, 0, .010], .026),
              ("hand_" + e, J["hand_" + e] + [0, -.004, -.012], (s * .073, -.180, .022), .024), ("thigh_" + e, J["thigh_" + e] + [0, -.010, -.030], J["shin_" + e] + [0, .012, .018], .058), ("shin_" + e, J["shin_" + e] + [0, .012, -.012], J["hock_" + e] + [0, -.010, .010], .028),
              ("hock_" + e, J["hock_" + e] + [0, 0, -.010], J["toes_" + e] + [0, 0, .012], .020), ("toes_" + e, J["toes_" + e] + [0, -.006, -.010], (s * .074, .190, .020), .022)]
    return T


FLESH = flesh()


def weights(C, only=None, soft=.034):
    """Nearest flesh first, with a soft border; a left leg never pulls at the right side."""
    ix = C.i

    def w(P):
        P = np.asarray(P, float)
        D = np.full((len(P), len(C.names)), 9.0)
        for b, a, c, r in FLESH:
            if only and b not in only:
                continue
            d = geo.capsule(P.astype(np.float32), a, c, r)
            if b[-2:] in ("_l", "_r"):
                s = 1 if b.endswith("l") else -1
                d = d + 1.4 * np.maximum(0.012 - P[:, 0] * s, 0)
            D[:, ix[b]] = np.minimum(D[:, ix[b]], d)
        m = D.min(1, keepdims=True)
        W = np.maximum(0, 1 - (D - m) / soft) ** 2
        return W / np.maximum(W.sum(1, keepdims=True), 1e-9)
    return w


# ================================================================ breeds
BREEDS = {
    # ear: flop, prick, fold (pricked with the tip bent over); fur: how long; muzzle: length, width; tail: how full
    "golden": dict(dutch="Goud", ear="flop", fur=1.0, muzzle=(.84, 1.04), plume=1.0, eye=(.20, .105, .045)),
    "collie": dict(dutch="Zwart-wit", ear="fold", fur=1.05, muzzle=(.88, .95), plume=1.15, eye=(.24, .13, .06)),
    "husky": dict(dutch="Grijs", ear="prick", fur=.85, muzzle=(.86, 1.0), plume=1.1, eye=(.28, .56, .80)),
    "spots": dict(dutch="Stippen", ear="flop", fur=.20, muzzle=(.84, 1.04), plume=.22, eye=(.22, .12, .06)),
    "choco": dict(dutch="Bruin", ear="flop", fur=.50, muzzle=(.82, 1.08), plume=.50, eye=(.36, .22, .08)),
    "patch": dict(dutch="Vlekken", ear="fold", fur=.45, muzzle=(.78, 1.0), plume=.45, eye=(.20, .11, .05)),
}

NOSE = (.030, .027, .030)
NOSEY = .558


def coat(breed):
    """The colours of a coat: fn(P) -> linear rgb. P in the rest pose."""
    def mix(c, rgb, k):
        k = np.clip(np.asarray(k, np.float32), 0, 1)[:, None]
        return c * (1 - k) + lin(rgb) * k

    def fn(P):
        P = np.asarray(P, np.float32)
        x, y, z = np.abs(P[:, 0]), P[:, 1], P[:, 2]
        n, f = NOISE.fbm(P * np.float32(6.0), 2), NOISE.fbm(P * np.float32(34.0), 2)
        c = np.ones((len(P), 3), np.float32)
        head = (1 - ramp(y, -.345, -.300)) * ramp(z, .57, .62)
        legs = 1 - ramp(z, .13, .24)
        paws = 1 - ramp(z, .060, .105)
        belly = (1 - ramp(z + .03 * n, .345, .405)) * ramp(y, -.17, -.05) * (1 - ramp(y, .13, .20)) * (1 - ramp(x, .055, .085))
        tail = ramp(y, .27, .31) * ramp(z, .48, .50)
        tip = ramp(y, .43, .50) * tail
        chest = (1 - ramp(y + .02 * n, -.215, -.165)) * (1 - ramp(z, .52, .60)) * ramp(z, .25, .30) * (1 - ramp(x, .045, .085))
        muz = 1 - ramp(y, -.485, -.440)
        ear = ramp(x, .062, .078) * ramp(z, .60, .62) * head
        back = ramp(z + .02 * n, .470, .520) * (1 - head)
        if breed == "golden":
            c[:] = lin((.92, .66, .34))
            c = mix(c, (.96, .76, .45), np.maximum.reduce([belly, chest * .9, .60 * legs, .55 * muz * head]))
            c = mix(c, (.97, .82, .56), .7 * tail * (1 - ramp(z - .9 * (y - .285), .48, .52)))
            c = mix(c, (.76, .45, .19), .65 * ear + .25 * back)
            c = mix(c, (.97, .82, .57), .55 * paws)
        elif breed == "collie":
            c[:] = lin((.045, .045, .052))
            white = np.maximum.reduce([ramp(.034 + .012 * n - x, -.006, .006) * head * ramp(-y, .345, .375), ramp(-y, .452, .478) * head, chest, belly, paws, 1 - ramp(z + .02 * n, .15, .19), tip,
                                       ramp(-y, .185, .205) * (1 - ramp(-y, .255, .285)) * (1 - head) * ramp(z, .30, .34)])
            c = mix(c, (.95, .94, .91), white)
        elif breed == "husky":
            c[:] = lin((.33, .34, .37))
            c = mix(c, (.15, .16, .18), .6 * back + .5 * tip)
            mask = np.maximum.reduce([muz * ramp(.75 - z, .03, .05), ramp(.708 - z, -.004, .012) * head, np.exp(-((x - .030) / .013) ** 2 - ((z - .742) / .012) ** 2) * head * ramp(-y, .385, .41)])
            white = np.maximum.reduce([mask, chest, belly, 1 - ramp(z + .02 * n, .30, .37), ramp(.43 - z, 0, .03) * (1 - ramp(-y, -.16, -.10)) * .7, tail * (1 - ramp(z - .9 * (y - .285), .48, .515))])
            c = mix(c, (.95, .95, .94), white)
            c = mix(c, (.16, .16, .18), .75 * np.exp(-(x / .010) ** 2) * head * ramp(z, .735, .75))
        elif breed == "spots":
            c[:] = lin((.95, .94, .92))
            d, cid = dots(P + .004 * f[:, None], 21.0, 7)
            d2, cid2 = dots(P, 33.0, 11)
            k = np.maximum(ramp(.18 + .22 * cid - d, -.02, .03) * (cid > .22), ramp(.22 + .10 * cid2 - d2, -.02, .03) * (cid2 > .62))
            k = np.maximum(k * (1 - .8 * muz * head), .95 * ear * ramp(n, -.35, -.15))
            c = mix(c, (.045, .042, .045), k)
        elif breed == "choco":
            c[:] = lin((.27, .135, .070))
            c = mix(c, (.36, .20, .11), np.maximum.reduce([.7 * belly, .5 * chest, .4 * muz * head, .3 * legs]))
            c = mix(c, (.19, .090, .048), .7 * ear + .3 * back)
        elif breed == "patch":
            c[:] = lin((.95, .93, .89))
            s = np.sign(P[:, 0])
            eyes = ramp(.020 + x, .030, .042) * head * (1 - muz) * np.where(s > 0, 1.0, ramp(y, -.43, -.40))
            c = mix(c, (.62, .34, .15), np.maximum(eyes, ear))
            q = NOISE.fbm(P * np.float32((4.2, 4.2, 3.2)) + np.float32((3.1, .4, 1.7)), 2)
            saddle = ramp(q + .75 * ramp(z, .42, .52) - .62, .0, .05) * (1 - head) * (1 - legs)
            c = mix(c, (.13, .085, .065), saddle * ramp(y, -.10, -.06))
            c = mix(c, (.62, .34, .15), saddle * (1 - ramp(y, -.10, -.06)) * .9)
            c = mix(c, (.13, .085, .065), tail * (1 - tip))
        c *= (1 + .10 * f + .06 * n)[:, None]
        return np.clip(c, .004, 1)
    return fn


def lipline(y):
    """The height of the mouth along the muzzle: it rises to the corner, a smile."""
    return np.interp(y, [-.545, -.520, -.470, -.430, -.395, -.36], [.643, .640, .636, .642, .658, .680]).astype(np.float32)


CORNER = -.398


# ================================================================ the sculpt
def body(A, breed):
    B = BREEDS[breed]
    ml, mw = B["muzzle"]
    C = A.rig
    col = coat(breed)
    Y = lambda y: -.430 + (y + .430) * ml  # noqa: E731

    def skinpaint(P, N, o):
        x, y, z = P[:, 0], P[:, 1], P[:, 2]
        o["rgb"][:] = col(P)
        o["rough"][:] = .72
        face = y < -.36
        # the pads of the toes and the claws
        mixc(o, (.085, .070, .070), ramp(-N[:, 2], .75, .92) * (z < .012))
        # inside the mouth, the lips
        zz = lipline(y)
        ins = face & (np.abs(z - zz) < .006) & (np.abs(N[:, 2]) > .72) & (y < CORNER)
        mixc(o, (.70, .34, .36), ins)
        mixc(o, (.055, .045, .050), .92 * np.exp(-((z - zz) / .0036) ** 2) * (y < CORNER + .010) * (y > -.552) * ~ins)
        # dark rims round the eyes, a line below the nose
        for s in (1, -1):
            d = np.linalg.norm(P - np.float32([s * .0410, -.4270, .7100]), axis=1)
            mixc(o, (.040, .034, .036), np.clip((.0262 - d) / .0025, 0, 1))
        mixc(o, (.07, .06, .06), .8 * np.clip((.0014 - np.abs(x)) / .0008, 0, 1) * (y < Y(-.535)) * (z < .672) * (z > .640))
        if breed in ("collie", "husky", "patch"):
            mixc(o, (.78, .50, .48), .35 * (np.abs(x) > .04) * (y < -.34) * (z > .755) * ramp(-N[:, 1], .4, .8))          # the inside of the ear

    m = Mat((1, 1, 1), .7, detail=skinpaint, grain=0.0, wash=.6)

    def nosepaint(P, N, o):
        o["rgb"][:] = lin(NOSE if breed != "choco" else (.16, .075, .055))
        o["rough"][:] = .28
        for s in (1, -1):
            q = np.hypot((P[:, 0] - s * .0085) / 1.25, P[:, 2] - .6835 + .22 * np.abs(P[:, 0] - s * .0085))
            mixc(o, (.004, .004, .004), np.clip((.0042 - q) / .0016, 0, 1) * (P[:, 1] < Y(-.556)))
    mn = Mat((1, 1, 1), .28, detail=nosepaint, grain=0.0, wash=.6, bump=lambda P: .00035 * NOISE.fbm(P * np.float32(260), 2))

    F = geo.Field()
    F.mat = m
    # trunk
    F.ell((0, -.105, .412), (.092, .150, .122), tag="ribs")
    F.ell((0, .035, .432), (.080, .170, .092), k=.07)
    F.ell((0, .190, .452), (.082, .112, .096), k=.07)
    F.ell((0, -.205, .425), (.066, .060, .082), k=.05)                              # the breast
    F.cap((0, -.165, .480), (0, -.300, .640), .080, .063, k=.06)                    # neck
    # head
    F.ell((0, -.362, .700), (.078, .088, .071), k=.035)
    for e, s in SIDES:
        F.ell((s * .044, -.390, .664), (.038, .054, .040), k=.030)                  # cheeks
        F.ell((s * .0360, -.4120, .7500), (.0290, .0220, .0110), R=geo.ry(s * 20), k=.020)              # brows, high and round
        F.ell((s * .0185 * mw, Y(-.500), .6560), (.0245 * mw, .050 * ml, .0245), k=.018)   # the lips hang a little over
    F.ell((0, Y(-.478), .6720), (.0385 * mw, .088 * ml, .0310), k=.026)             # muzzle
    F.ell((0, Y(-.535), .6690), (.0290 * mw, .026, .0265), k=.016)
    for e, s in SIDES:
        F.ell((s * .0410, -.4320, .7105), (.0250, .0215, .0245), k=.007, cut=True)  # room for the eyes
    F.ell((0, Y(-.5580), .6850), (.0205, .0135, .0140), mn, k=.004, bias=.004, tag="nose")
    # ears
    for e, s in SIDES:
        if B["ear"] == "flop":
            R = geo.ry(-s * 13) @ geo.rx(-6)
            F.ell((s * .0705, -.338, .742), (.022, .028, .013), k=.018)
            F.ell((s * .0935, -.342, .694), (.0095, .0360, .0600), R=R, k=.012)
        else:
            tip = np.array([s * .071, -.338, .860]) if B["ear"] == "prick" else np.array([s * .074, -.346, .822])
            foot = np.array([s * .047, -.338, .750])

            def prick(P, tip=tip, foot=foot):
                ax = unit(tip - foot)
                L = np.linalg.norm(tip - foot)
                q = P - np.float32(foot)
                t = q @ np.float32(ax)
                u = np.clip(t / L, -.3, 1)
                fw = unit(np.array([np.sign(tip[0]) * .42, -1.0, .18]))               # the hollow looks forward and out
                fw = unit(fw - ax * (fw @ ax))
                sd = np.cross(ax, fw)
                a, b = q @ np.float32(sd), q @ np.float32(fw)
                wid = .0385 * np.sqrt(np.clip(1 - np.clip(u, 0, 1) ** 1.7, 0, 1)) * (1 - .15 * u) + .004
                out = np.hypot(a / wid, b / .016 + .35 * (a / wid) ** 2) - 1
                return (np.maximum(out * .0115, np.maximum(t - L, -t - .022))).astype(np.float32)
            lo, hi = np.minimum(tip, foot) - .05, np.maximum(tip, foot) + .05
            F.add(prick, lo, hi, k=.010, tag="ear")
            if B["ear"] == "fold":
                R = geo.rx(38) @ geo.ry(s * 8)
                F.ell((s * .077, -.368, .812), (.0200, .0085, .0240), R=R, k=.012)
            F.ell((s * .052, -.3640, .786), (.0155, .0105, .0300), R=geo.ry(s * 14), k=.008, cut=True)
    # tail
    tp = [J["tail1"] - [0, .02, .008], J["tail1"], J["tail2"], J["tail3"], J["tail4"], J["tail5"], (0, .520, .715)]
    F.tube(tp, [.030, .027, .0235, .0205, .0180, .0145, .0085], k=.030, tag="tail")
    # legs
    for e, s in SIDES:
        a, f, h = J["arm_" + e], J["fore_" + e], J["hand_" + e]
        F.ell((s * .070, -.168, .402), (.036, .062, .098), k=.040, group=1)
        F.cap(a + [0, .004, -.004], f + [0, .002, .004], .046, .034, k=.030)
        F.cap(f, h, .0300, .0205, k=.016)
        F.cap(f + [0, .014, .006], f + [0, .010, -.020], .020, .016, k=.016)          # the elbow
        F.ell(h + [0, 0, 0], (.0220, .0230, .0230), k=.012)
        F.cap(h, (s * .0735, -.158, .036), .0200, .0215, k=.012)
        F.ell((s * .0735, -.171, .0225), (.0285, .0390, .0225), k=.014)
        for i, dx in enumerate((-.0180, -.0062, .0062, .0180)):
            F.ell((s * .0735 + dx, -.196 - (.006 if i in (1, 2) else 0), .0165), (.0092, .0185, .0150), k=.0045)
        t, k_, q, o_ = J["thigh_" + e], J["shin_" + e], J["hock_" + e], J["toes_" + e]
        F.ell((s * .064, .182, .372), (.040, .080, .112), R=geo.rx(-14), k=.045, group=1)
        F.cap(t + [0, .004, -.02], k_ + [0, .012, .004], .058, .036, k=.035)
        F.cap(k_ + [0, .010, 0], q + [0, -.004, 0], .0350, .0170, k=.020)
        F.ell(q + [0, .006, .002], (.0165, .0190, .0190), k=.012)
        F.cap(q, o_, .0170, .0180, k=.010)
        F.ell((s * .074, .211, .0215), (.0265, .0390, .0215), k=.014)
        for i, dx in enumerate((-.0165, -.0057, .0057, .0165)):
            F.ell((s * .074 + dx, .188 - (.006 if i in (1, 2) else 0), .0160), (.0086, .0180, .0145), k=.0045)
    # the mouth: a cut that follows the lips, with the jaw a piece of its own below
    F.add(lambda P: np.maximum(np.maximum(P[:, 2] - lipline(P[:, 1]), -(P[:, 2] - .585)), np.maximum(P[:, 1] - CORNER, np.abs(P[:, 0]) - .075)), (-.08, -.62, .58), (.08, CORNER + .01, .68), cut=True, k=.004, tag="mouth")
    A.sculpt(F, .0046, 15000, weights=weights(C, [b for b, *_ in FLESH]), keep=.02)

    # the jaw
    G = geo.Field()
    top = lambda P: P[:, 2] - lipline(P[:, 1]) + .0004  # noqa: E731
    G.add(lambda P: geo.smax(np.minimum(geo.smin(geo.ellipsoid(P, (0, Y(-.478), .6430), (.0300 * mw, .077 * ml, .0235)), geo.ellipsoid(P, (0, -.405, .650), (.040, .050, .034)), .02), 9), top(P), .003), (-.06, -.60, .60), (.06, -.34, .68), m, tag="jaw")
    A.sculpt(G, .0036, 1800, weights=lambda P: C.one(P, "jaw") * (1 - ramp(np.asarray(P)[:, 1], -.395, -.365))[:, None] + C.one(P, "head") * ramp(np.asarray(P)[:, 1], -.395, -.365)[:, None], keep=.05)
    H = geo.Field()
    H.add(lambda P: geo.ellipsoid(P, (0, Y(-.482), .6385), (.0205 * mw, .062 * ml, .0060)) - .0008 * (np.abs(P[:, 0]) < .002), (-.04, -.58, .62), (.04, -.40, .66), Mat((.86, .40, .42), .35, grain=.02), tag="tongue")
    A.sculpt(H, .0026, 700, weights=lambda P: C.one(P, "tongue"), keep=.05)
    # a few white teeth: the two long ones above and a row in front
    for e, s in SIDES:
        for dx, dy, r, lg in ((.0190, -.532, .0034, .0120), (.0120, -.543, .0024, .0055), (.0050, -.547, .0026, .0060)):
            c = np.array([s * dx * mw, Y(dy), lipline(np.array([Y(dy)]))[0] + .002])
            V, Q = ball(np.zeros(3), 1.0, 10, 7)
            V = V * [r, r, lg * .5] + c + [0, 0, lg * .12]
            A.skin(V, Q, C.one(V, "head"), Mat((.96, .94, .88), .25, grain=0.0), density=.8)

    # eyes: large, dark and shiny, with a lid that closes over them
    iris = B["eye"]
    for e, s in SIDES:
        c = np.array([s * .0410, -.4270, .7100])
        look = unit((s * .30, -1.0, .04))
        V, Q = ball(c, .0208, 28, 18)
        up = unit(np.array([0, 0, 1.0]) - look * look[2])
        sd = np.cross(up, look)

        def det(P, N, o, c=np.float32(c), look=look, up=up, sd=sd):
            d = (P - c) / .0208
            a = np.arccos(np.clip(d @ np.float32(look), -1, 1))
            o["rgb"][:] = lin((.90, .88, .84))
            X, Z = d @ np.float32(sd), d @ np.float32(up)
            k = np.clip((1.17 - a) / .05, 0, 1)
            ring = lin(iris) * (.55 + 1.0 * ramp(-Z, -.4, .8))[:, None]
            o["rgb"][:] = o["rgb"] * (1 - k[:, None]) + ring * k[:, None]
            mixc(o, (.02, .015, .015), np.clip((a - 1.02) / .06, 0, 1) * np.clip((1.23 - a) / .05, 0, 1))
            mixc(o, (.006, .006, .008), np.clip((.68 - a) / .05, 0, 1))
            mixc(o, (1, 1, 1), np.clip((.20 - np.hypot(X + .24, Z - .30)) / .05, 0, 1))
            mixc(o, (.75, .85, .95), .7 * np.clip((.09 - np.hypot(X - .24, Z + .26)) / .05, 0, 1))
            o["rough"][:] = .05
        A.skin(V, Q, C.one(V, "head"), Mat((1, 1, 1), .05, detail=det, grain=0.0, wash=0.0), density=3.0)
        # the lid: a cap of a slightly larger ball, open it looks up
        n1, n2 = 22, 8
        u, v = np.meshgrid(np.linspace(-math.pi / 2, math.pi / 2, n1), np.linspace(0, 1, n2))
        # rolled back: from just above the pupil over the top to behind
        az, el = u, math.radians(56) + v * math.radians(100)
        L = np.stack([np.sin(az), -np.cos(az) * np.cos(el), np.cos(az) * np.sin(el)], 2).reshape(-1, 3)
        turn = np.stack([sd, -look, up], 1)
        V = c + (L * [1, 1, 1] @ turn.T) * .0222
        i = np.arange(n1 * n2).reshape(n2, n1)
        Q = np.stack([i[:-1, :-1].ravel(), i[:-1, 1:].ravel(), i[1:, 1:].ravel(), i[1:, :-1].ravel()], 1)
        N0 = np.cross(V[Q[:, 1]] - V[Q[:, 0]], V[Q[:, 3]] - V[Q[:, 0]])
        if np.einsum("ij,ij->i", N0, V[Q].mean(1) - c).mean() < 0:
            Q = Q[:, ::-1]

        def lidpaint(P, N, o, c=np.float32(c)):
            o["rgb"][:] = col(np.repeat(np.float32([[s * .052, -.405, .738]]), len(P), 0)) * .8
            edge = ramp(-(P - c) @ np.float32(up) / .0222 + 1.02, .0, .22) * ((P - c) @ np.float32(look) > 0)
            mixc(o, (.035, .030, .032), edge)
            o["rough"][:] = .6
        A.skin(V, Q, C.one(V, "lid_" + e), Mat((1, 1, 1), .6, detail=lidpaint, grain=0.0, wash=0.0), density=1.2)

    # the collar, in the colour he chooses (region A), with a golden medal
    R = geo.align((0, 0, 1), unit((0, -.62, .74)))
    cc = np.array([0, -.222, .560])
    K = geo.Field()
    lea = Mat((1, 1, 1), .55, region="A", grain=.03, bump=lambda P: .0006 * np.sin(P[:, 0] * 900) * np.sin((P[:, 1] + P[:, 2]) * 900))

    def band(P):
        q = (P - np.float32(cc)) @ np.float32(R)
        rr = np.hypot(q[:, 0] / .0860, q[:, 1] / .0925)
        return np.maximum(np.abs((rr - 1) * .0892) - .0040, np.abs(q[:, 2]) - .0115).astype(np.float32) - .0016
    K.add(band, cc - .115, cc + .115, lea, tag="collar")
    gold = Mat((.98, .74, .22), .25, metal=1.0, grain=0.0)
    medal = cc + R @ np.array([0, -.096, -.020])
    Rm = geo.rx(62)
    K.add(lambda P: np.maximum(np.hypot(*((P - np.float32(medal)) @ np.float32(Rm)).T[:2]) - .0170, np.abs(((P - np.float32(medal)) @ np.float32(Rm))[:, 2]) - .0030) - .0012, medal - .025, medal + .025, gold, tag="medal")
    wn = weights(C, ["neck", "nape", "chest"], soft=.05)
    A.sculpt(K, .0034, 2600, weights=lambda P: C.one(P, "neck") if False else wn(np.repeat(cc[None], len(P), 0)), keep=.02)
    return F


# ================================================================ the fur
def groom(P, N, breed):
    """Which way the hair lies there (unit vectors) and how long it is, in metres."""
    B = BREEDS[breed]
    P, N = np.asarray(P, float), np.asarray(N, float)
    x, y, z = np.abs(P[:, 0]), P[:, 1], P[:, 2]
    s = np.sign(P[:, 0])
    head = (1 - ramp(y, -.345, -.290)) * ramp(z, .58, .63)
    muz = 1 - ramp(y, -.470, -.430)
    tail = ramp(y, .27, .31) * ramp(z, .47, .50)
    low = 1 - ramp(z, .14, .27)
    front = 1 - ramp(y, -.02, .06)
    ear = ramp(x, .066, .080) * ramp(z, .61, .63) * head if B["ear"] == "flop" else ramp(z, .765, .780) * head
    G = np.zeros_like(P)
    G[:] = (0, 1.0, -.45)                                                      # backwards and down
    G[:, 0] = s * .25
    G = G * (1 - low)[:, None] + np.array([0, .30, -1.0]) * low[:, None]
    fore = ramp(-N[:, 1], .30, .75) * (1 - ramp(y, -.16, -.08)) * (1 - head)               # down over the chest, a little outwards
    G = G * (1 - fore)[:, None] + np.stack([.35 * np.clip(P[:, 0] / .06, -1, 1), np.full(len(P), .1), np.full(len(P), -1.0)], 1) * fore[:, None]
    hd = np.stack([s * .55, np.full(len(P), 1.0), -.35 + .6 * (z > .72)], 1)
    G = G * (1 - head)[:, None] + hd * head[:, None]
    G = G * (1 - ear)[:, None] + (np.array([0, .1, -1.0]) if B["ear"] == "flop" else np.array([0, .25, 1.0])) * ear[:, None]
    td = unit(np.array([0, .62, .70]))
    G = G * (1 - tail)[:, None] + (td + np.array([0, .35, -.50])) * tail[:, None]
    G -= N * np.einsum("ij,ij->i", G, N)[:, None]
    G /= np.maximum(np.linalg.norm(G, axis=1, keepdims=True), 1e-6)
    L = np.full(len(P), .030)
    neck = ramp(-y, .150, .200) * (1 - head) * ramp(z, .40, .46)
    L += .022 * neck + .020 * ramp(.40 - z, 0, .05) * (1 - low) + .022 * (1 - ramp(y, -.215, -.17)) * (1 - ramp(z, .50, .56)) * (1 - head)
    L = L * (1 - low) + .0075 * low
    # feathers: the back of the forelegs, the breeches
    L += .026 * ramp(N[:, 1], .35, .9) * ramp(z, .10, .17) * (1 - ramp(z, .30, .36)) * front * (x > .04)
    L += .026 * ramp(N[:, 1], .2, .8) * ramp(z, .20, .28) * (1 - ramp(z, .46, .50)) * (y > .18)
    hl = .0125 + .020 * ramp(x, .048, .066) * (1 - ramp(z, .655, .70)) * ramp(y, -.43, -.38)
    hl = hl * (1 - muz) + .0050 * muz
    L = L * (1 - head) + hl * head
    L = np.where(ear > .5, .014 + (.012 if B["ear"] == "flop" else -.004) * ramp(.72 - z, 0, .08), L)
    L *= B["fur"]
    tl = (.052 + .030 * ramp(y, .30, .42)) * B["plume"] * (.75 + .35 * ramp(-N[:, 2], -.2, .8))
    L = L * (1 - tail) + tl * tail
    # nothing on the nose, the eyes, the lips and the soles; short round the collar
    d = np.min([np.linalg.norm(P - np.array([q * .0410, -.4270, .7100]), axis=1) for q in (1, -1)], 0)
    L *= ramp(d, .0250, .043)
    L *= 1 - ramp(-y, NOSEY - .012, NOSEY - .004) * ramp(z, .664, .672)
    L *= 1 - np.exp(-((z - lipline(y)) / .006) ** 2) * (y < CORNER + .012) * .95
    L *= 1 - ramp(-N[:, 2], .6, .85) * (z < .015)
    L = np.maximum(L, .0034 * (L > .0012))
    R = geo.align((0, 0, 1), unit((0, -.62, .74)))
    q = (P - np.array([0, -.222, .560])) @ R
    L *= .25 + .75 * ramp(np.abs(q[:, 2]), .006, .030) if B["fur"] > .3 else 1.0
    return G, L


def shells(A, breed, tris, layers):
    """The body skin again and again, each time a little further out along the hair."""
    n = len(A.pieces[0]["tri"]) + len(A.pieces[1]["tri"])
    m = dict(V=A.mesh["V"], N=A.mesh["N"], W=A.mesh["W"], flag=A.mesh["flag"], tri=A.mesh["tri"][:n], UV=A.mesh["UV"][:n])
    used = np.unique(m["tri"])
    back = np.full(len(m["V"]), -1)
    back[used] = np.arange(len(used))
    m = dict(V=m["V"][used], N=m["N"][used], W=m["W"][used], flag=m["flag"][used], tri=back[m["tri"]], UV=m["UV"])
    if tris < len(m["tri"]):
        m = asset.lod(m, tris)
    V, N, tri = m["V"], m["N"], m["tri"]
    global NOSEY
    NOSEY = .430 + (.5580 - .430) * BREEDS[breed]["muzzle"][0]
    G, L = groom(V, N, breed)
    keep = L[tri].max(1) > .0012
    tri, UV = tri[keep], m["UV"][keep]
    out = dict(V=[], N=[], W=[], flag=[], tri=[], UV=[], long=[])
    for k in range(1, layers + 1):
        h = k / layers
        lay = .42 + .25 * min(1.0, B_fur(breed))
        Q = V + (N * (h * (1 - .45 * h))[..., None] if np.ndim(h) else N * h * (1 - .45 * h)) * L[:, None] * (1.05 - .35 * lay) + G * L[:, None] * (lay * (.35 * h + .65 * h * h))
        Q = Q + np.array([0, 0, -1.0]) * (L[:, None] * .16 * h * h * (L[:, None] > .02))
        nn = N + G * .55 * h
        nn /= np.linalg.norm(nn, axis=1, keepdims=True)
        out["tri"].append(tri + len(V) * (k - 1))
        out["V"].append(Q)
        out["N"].append(nn)
        out["W"].append(m["W"])
        out["UV"].append(UV)
        out["flag"].append(np.full(len(V), h))
        out["long"].append(np.minimum(L / .03, 1.0))
    o = {k: np.concatenate(v) for k, v in out.items()}
    T = np.zeros((len(o["tri"]), 3, 4))
    T[..., 0] = 1
    T[..., 3] = 1
    o["T"] = T
    return o


def B_fur(breed):
    return BREEDS[breed]["fur"]


def locks(A, breed, count):
    """Loose locks over the coat: cards with hairs on them (Tools/hero/strands.py), lying the way the hair lies, longer than the coat, in bunches.
    TEXCOORD3.x is where the coat has its colour (u), TEXCOORD3.y the same (v) plus sixteen times a number per lock."""
    import strands
    n = len(A.pieces[0]["tri"]) + len(A.pieces[1]["tri"])
    V, N, W, tri, UV = A.mesh["V"], A.mesh["N"], A.mesh["W"], A.mesh["tri"][:n], A.mesh["UV"][:n]
    r = np.random.RandomState(41)
    C3 = V[tri].mean(1)
    fn = np.cross(V[tri[:, 1]] - V[tri[:, 0]], V[tri[:, 2]] - V[tri[:, 0]])
    area = np.linalg.norm(fn, axis=1) / 2
    G, L = groom(C3, fn / np.maximum(area[:, None] * 2, 1e-12), breed)
    crown = (C3[:, 1] < -.30) & (C3[:, 2] > .60)
    want = area * np.where(crown, np.clip((L - .0088) / .003, 0, 1) * 1.3, np.clip((L - .0085) / .012, 0, 1) * (1 + 1.5 * np.clip((L - .034) / .03, 0, 1)))
    # the collar stays in sight: no lock begins on it or just above it
    Rc = geo.align((0, 0, 1), unit((0, -.62, .74)))
    up = ((C3 - np.array([0, -.222, .560])) @ Rc)[:, 2]
    want *= ~((up > -.012) & (up < .055) & (C3[:, 1] < -.12))
    if want.sum() < 1e-5:
        return None
    count = int(count * min(1.0, want.sum() / .30))
    pick = r.choice(len(tri), count, p=want / want.sum())
    used = np.unique(tri)
    KV, KN = V[used].astype(np.float32), N[used].astype(np.float32)
    seg = 4
    b = r.dirichlet((1, 1, 1), count)
    P0 = np.einsum("ij,ijk->ik", b, V[tri[pick]])
    # bunches: some locks reach further, together with their neighbours
    big = np.clip(.5 + .9 * NOISE.fbm(P0.astype(np.float32) * np.float32(26), 2), 0, 1)
    c = P0.copy()
    pts, nor = [], []
    for k in range(seg + 1):
        s = k / seg
        d = ((c[:, None].astype(np.float32) - KV[None]) ** 2).sum(-1) if count * len(KV) < 3e7 else np.stack([((KV - q) ** 2).sum(1) for q in c.astype(np.float32)])
        i = d.argmin(1)
        nn = KN[i].astype(float)
        g, l = groom(KV[i], nn, breed)
        l = np.maximum(l, L[pick] * .6)
        if k == 0:
            long = L[pick] * r.uniform(1.4, 2.2, count) * (.75 + .60 * big)
            u0 = ((P0 - np.array([0, -.222, .560])) @ Rc)[:, 2]
            long = np.where((u0 >= .055) & (u0 < .16), np.minimum(long, np.maximum(u0 - .020, .02)), long)       # and none hangs over it
            sway = np.cross(nn, g) * r.normal(0, .22, count)[:, None]
        h = l * (.30 + .75 * s * (1 - .30 * s)) * (.85 + .45 * big)
        base = KV[i] + (c - KV[i]) - nn * np.einsum("ij,ij->i", c - KV[i], nn)[:, None]
        pts.append(base + nn * h[:, None] + np.array([0, 0, -1.0]) * (l * .30 * s * s)[:, None] - g * (.0 if k else .004))
        nor.append(nn + g * .45 * s)
        g2 = g + sway
        c = base + g2 / np.linalg.norm(g2, axis=1, keepdims=True) * (long / seg)[:, None]
    pts, nor = np.stack(pts, 1), np.stack(nor, 1)
    X = strands.Cards(None, seed=5)
    v = np.linspace(0, 1, seg + 1)
    puv = np.einsum("ij,ijk->ik", b, UV[pick])
    w0 = np.einsum("ij,ijk->ik", b, W[tri[pick]])
    for i in range(count):
        half = np.interp(v, [0, .25, .7, 1], [.7, 1, .9, .55]) * np.clip(long[i] * .17, .0035, .0105) * r.uniform(.8, 1.25)
        X.ribbon(lambda q: q, pts[i], nor[i], half, r.choice(strands.STRAIGHT + strands.STRAIGHT + strands.WAVE + strands.LOOSE), lambda q, i=i: np.repeat(w0[i][None], len(q), 0), u0=.03, arch=.30)
    k = X.done()
    each = 3 * (seg + 1)
    k["flag"] = np.repeat(puv[:, 0], each)
    pic = A.img["rgb"]
    k["col"] = np.repeat(pic[np.clip(((1 - puv[:, 1]) * pic.shape[0]).astype(int), 0, pic.shape[0] - 1), np.clip((puv[:, 0] * pic.shape[1]).astype(int), 0, pic.shape[1] - 1)], each, 0)
    k["rnd"] = np.repeat(.02 + .96 * (1 - puv[:, 1]) + np.floor(r.uniform(0, 16, count)), each)
    return k


_prim = asset.prim


def two(path, m, fur, lock=None):
    """Both slots keep their texture coordinates."""
    def both(x, glass=False):
        o = _prim(x, False)
        if "long" in x:                                          # TEXCOORD3.y: how long the hair is there, 1 = 3 cm
            o["TEXCOORD_3"][:, 1] = _prim(dict(x, flag=x["long"]), False)["TEXCOORD_3"][:, 0]
        return o
    asset.prim = both
    try:
        asset.write_glb(path, m, fur, lock)
    finally:
        asset.prim = _prim


def finish(A, out, fur=None, lods=(.40, .14), info=None, shell=(5200, 14, 2600, 8), locked=1500):
    """Textures, the mesh with its levels, and the sidecar."""
    side = None
    os.makedirs(out, exist_ok=True)
    f = lambda s: os.path.join(out, A.name + s)  # noqa: E731
    asset.save_image(f("_col.jpg"), paint.srgb(A.img["rgb"]), q=94)
    asset.save_image(f("_orm.jpg"), A.img["orm"], q=93)
    asset.save_image(f("_nrm.png"), A.img["nrm"])
    h = A.size // 2
    asset.save_image(f("_mask.png"), A.img["mask"].reshape(h, 2, h, 2, 4).mean((1, 3)))
    m = A.mesh
    F0 = shells(A, fur, shell[0], shell[1]) if fur else None
    K = locks(A, fur, locked) if fur else None
    two(f(".glb"), m, F0, K) if fur else asset.write_glb(f(".glb"), m, None)
    files = []
    import strands
    for i, k in enumerate(lods, 1):
        d = asset.lod(m, int(len(m["tri"]) * k))
        if fur:
            two(f(f"_lod{i}.glb"), d, shells(A, fur, shell[2] if i == 1 else 1000, shell[3] if i == 1 else 4), None if K is None else strands.lighter(K, .45 if i == 1 else .16, 1.4 if i == 1 else 2.2))
        else:
            asset.write_glb(f(f"_lod{i}.glb"), d, None)
        files.append(A.name + f"_lod{i}.glb")
    lo, hi = m["V"].min(0), m["V"].max(0)
    side = dict(id=A.name, tris=len(m["tri"]), fur=0 if F0 is None else len(F0["tri"]), strands=0 if K is None else len(K["tri"]), size=A.size, lods=files, low=lo.round(4).tolist(), high=hi.round(4).tolist(), **(info or {}))
    with open(f(".json"), "w") as fh:
        json.dump(side, fh, indent=1)
    np.savez_compressed(os.path.join(asset.work(out), A.name + "_mesh.npz"), V=m["V"], tri=m["tri"], UV=m["UV"], N=m["N"], W=m["W"], **({} if F0 is None else {"f" + k: F0[k] for k in ("V", "tri", "UV", "N", "W", "flag")}), **({} if K is None else {"k" + k: K[k] for k in ("V", "tri", "UV", "N", "W", "flag", "rnd", "T", "col")}))
    print(f"PET {A.name}: {len(m['tri'])} triangles, fur {side['fur']}, locks {side['strands']}", flush=True)
    return side


def dog(breed, out, draft):
    A = asset.Asset("pet_" + breed, skeleton(), 1024 if draft else 2048)
    F = body(A, breed)
    S = paint.Shade([F], voxel=.012, reach=.10)
    A.shade = lambda P, N: .40 + .60 * S(P, N)
    A.build()
    return finish(A, out, fur=breed, info=dict(kind="dog", dutch=BREEDS[breed]["dutch"], tints=[(.85, .12, .10)]))


# ================================================================ its things
def wood(rgb, f=1.0):
    def det(P, N, o):
        g = NOISE.fbm(P * np.float32((9 * f, 60, 60)), 3)
        o["rgb"][:] = lin(rgb) * (1 + .30 * g + .10 * NOISE(P * np.float32(5)))[:, None]
        o["rough"][:] = .62 + .1 * g
    return Mat((1, 1, 1), .65, detail=det, grain=0.0, wash=1.0, bump=lambda P: .0008 * NOISE.fbm(P * np.float32((9 * f, 70, 70)), 2))


def kennel(A):
    """A little house with a red roof, a round door and a bone over it. The door looks at -Y; 1.0 wide, 1.2 deep."""
    F = geo.Field()
    W, D, H, TH = .50, .60, .62, .022
    plank = wood((.80, .58, .34))
    for i in range(6):                                                       # walls of lying planks
        z = .06 + H * (i + .5) / 6
        for s in (1, -1):
            F.box((s * W, 0, z), (TH, D, H / 12 - .003), .006, plank)
            F.box((0, s * D, z), (W, TH, H / 12 - .003), .006, plank)
    for s in (1, -1):                                                        # gables
        F.add(lambda P, s=s: np.maximum(np.maximum(np.abs(P[:, 1] - s * D) - TH, .66 - P[:, 2]), (P[:, 2] - 1.02) * .78 + np.abs(P[:, 0]) * .62 - .0).astype(np.float32), (-.6, s * D - .04, .6), (.6, s * D + .04, 1.05), plank)
        for t in (1, -1):
            F.box((s * W, t * D, .36), (.034, .034, .34), .008, wood((.95, .93, .88)))
    F.box((0, 0, .035), (W + .03, D + .03, .028), .008, wood((.55, .38, .22)))
    F.add(lambda P: np.maximum(np.maximum(geo.smin(np.hypot(P[:, 0], P[:, 2] - .36) - .235, np.maximum(np.abs(P[:, 0]) - .235, P[:, 2] - .36), .01), .075 - P[:, 2]), np.abs(P[:, 1] + D) - .06).astype(np.float32), (-.3, -D - .07, .05), (.3, -D + .07, .62), cut=True, k=.006)
    F.add(lambda P: np.maximum(np.maximum(np.abs(geo.smin(np.hypot(P[:, 0], P[:, 2] - .36) - .255, np.maximum(np.abs(P[:, 0]) - .255, P[:, 2] - .36), .01)) - .022, .06 - P[:, 2]), np.abs(P[:, 1] + D + .012) - .030).astype(np.float32), (-.3, -D - .06, .05), (.3, -D + .04, .66), wood((.95, .93, .88)), k=.003)
    A.sculpt(F, .011, 9000, weights=lambda P: np.ones((len(P), 1)), keep=.01)
    G = geo.Field()
    for s in (1, -1):                                                        # the roof: overlapping red shingles
        a = math.radians(38.5)
        along = np.array([s * math.cos(a), 0, -math.sin(a)])
        up = np.array([s * math.sin(a), 0, math.cos(a)])
        R = np.stack([along, np.array([0, 1.0, 0]), up], 1)
        for r in range(6):
            c = np.array([0, 0, 1.055]) + along * (.065 + r * .118) + up * (.012 + .004 * (r % 2))
            for q in range(9):
                y = (q - 4 + (.5 if r % 2 else 0)) * .155
                if abs(y) > .72:
                    continue
                G.box(c + [0, y, 0], (.072, .074, .011), .007, Mat((.80, .15, .11), .60, grain=.14), R=R @ geo.ry(-s * 4.5))
    G.cap((0, -.70, 1.085), (0, .70, 1.085), .030, mat=Mat((.66, .11, .09), .55, grain=.05))
    A.sculpt(G, .0085, 9000, weights=lambda P: np.ones((len(P), 1)), keep=.005)
    B = geo.Field()
    bone = Mat((.97, .95, .89), .45, grain=.03)
    y = -D - .045
    B.cap((-.085, y, .775), (.085, y, .775), .020, mat=bone)
    for s in (1, -1):
        for t in (1, -1):
            B.ell((s * .100, y, .775 + t * .021), (.029, .022, .027), bone, k=.010)
    A.sculpt(B, .0045, 1200, weights=lambda P: np.ones((len(P), 1)))
    C = geo.Field()                                                          # a blanket inside
    C.ell((0, .02, .085), (.43, .52, .045), Mat((.22, .42, .72), .95, grain=.12, bump=lambda P: .002 * np.sin(P[:, 0] * 190) * np.sin(P[:, 1] * 190)))
    A.sculpt(C, .014, 900, weights=lambda P: np.ones((len(P), 1)))


def basket(A):
    """A wicker basket with a cushion, .84 by .64."""
    ONE = lambda P: np.ones((len(P), 1))  # noqa: E731
    F = geo.Field()

    def wicker(P, N, o):
        a = np.arctan2(P[:, 1] / .32, P[:, 0] / .42)
        w = np.sin(a * 46) * np.sign(np.sin(P[:, 2] * 2 * np.pi / .030))
        o["rgb"][:] = lin((.70, .47, .24)) * (1 + .28 * w + .18 * NOISE.fbm(P * np.float32(30), 2))[:, None]
    wm = Mat((1, 1, 1), .75, detail=wicker, grain=0.0, bump=lambda P: .0035 * np.sin(np.arctan2(P[:, 1] / .32, P[:, 0] / .42) * 46) * np.sign(np.sin(P[:, 2] * 2 * np.pi / .030)) + .0015 * np.abs(np.sin(P[:, 2] * np.pi / .015)))

    def wall(P):
        r = np.hypot(P[:, 0] / .42, P[:, 1] / .32)
        low = .15 * np.exp(-((P[:, 0]) / .16) ** 2) * (P[:, 1] < 0)                # lower in front, so that it can step in
        top = .215 - .6 * low
        lean = (P[:, 2] - .1) * .18
        return np.maximum(np.abs((r - 1) * .36 - lean) - .017, np.maximum(P[:, 2] - top, .010 - P[:, 2])).astype(np.float32) - .006
    F.add(wall, (-.50, -.40, 0), (.50, .40, .25), wm)
    F.add(lambda P: np.maximum(np.hypot(P[:, 0] / .41, P[:, 1] / .31) * .36 - .36, np.abs(P[:, 2] - .022) - .014).astype(np.float32), (-.45, -.35, 0), (.45, .35, .05), wm)
    A.sculpt(F, .0075, 7000, weights=ONE, keep=.01)
    G = geo.Field()

    def check(P, N, o):
        a, b = np.sin(P[:, 0] * 2 * np.pi / .11) > 0, np.sin(P[:, 1] * 2 * np.pi / .11) > 0
        o["rgb"][:] = lin((.82, .16, .14))
        o["rgb"][a ^ b] = lin((.95, .90, .84))
        o["rgb"][a & b] = lin((.62, .09, .09))
    cu = Mat((1, 1, 1), .92, detail=check, grain=.05, bump=lambda P: .0012 * NOISE.fbm(P * np.float32(90), 2))
    G.ell((0, 0, .082), (.375, .285, .055), cu, disp=lambda P: .012 * NOISE.fbm(P * np.float32(8), 2), pad=.02)
    A.sculpt(G, .008, 2200, weights=ONE)


def bowl(A):
    ONE = lambda P: np.ones((len(P), 1))  # noqa: E731
    F = geo.Field()

    def blue(P, N, o):
        o["rgb"][:] = lin((.15, .42, .80))
        r = np.hypot(P[:, 0], P[:, 1])
        a = np.arctan2(P[:, 1], P[:, 0])
        bone = np.abs(np.mod(a, np.pi / 3) - np.pi / 6)
        k = np.maximum((np.abs(P[:, 2] - .040) < .006) * (bone < .16), np.hypot((bone - .17) * .13, np.abs(P[:, 2] - .040) - .007) < .0085) * (r > .10)
        mixc(o, (.97, .95, .90), k)
        mixc(o, (.96, .95, .92), (r < .112) * (P[:, 2] > .03))
    m = Mat((1, 1, 1), .22, detail=blue, grain=0.0)
    F.add(lambda P: np.maximum(np.hypot(P[:, 0], P[:, 1]) - (.150 - .40 * P[:, 2]), np.abs(P[:, 2] - .040) - .036).astype(np.float32) * .9 - .004, (-.17, -.17, 0), (.17, .17, .09), m)
    F.ell((0, 0, .082), (.106, .106, .050), m, cut=True, k=.006)
    A.sculpt(F, .0045, 2600, weights=ONE)
    G = geo.Field()
    r = np.random.RandomState(4)
    for i in range(90):
        a, q = r.uniform(0, 6.28), .088 * math.sqrt(r.uniform(0, 1))
        G.ell((q * math.cos(a), q * math.sin(a), .052 + .022 * (1 - (q / .09) ** 2) + r.uniform(-.004, .006)), (.011, .011, .009), Mat((.52 + .1 * r.uniform(-1, 1), .30, .14), .8, grain=.15))
    A.sculpt(G, .0038, 2600, weights=ONE, keep=0.0)


def chute(A):
    """Its own little parachute. The pivot is the dog's back; the canopy hangs 1.5 m above."""
    ONE = lambda P: np.ones((len(P), 1))  # noqa: E731
    cols = ((.93, .18, .14), (.98, .80, .16), (.16, .50, .88), (.97, .96, .93))
    n, rings = 48, 9
    V, F = [], []
    u = np.linspace(0, 1, rings)
    for k in u:
        t = k * math.radians(82)
        for i in range(n):
            a = 2 * math.pi * i / n
            g = 1 - .075 * abs(math.cos(a * 4)) ** 3 * k ** 2
            V.append((.78 * math.sin(t) * g * math.cos(a), .78 * math.sin(t) * g * math.sin(a), 1.28 + .62 * math.cos(t) + .05 * k * k * (abs(math.cos(a * 4)) < .4)))
    V = np.array(V)
    idx = np.arange(n * rings).reshape(rings, n)
    nx = np.roll(idx, -1, 1)
    Q = np.stack([idx[:-1].ravel(), idx[1:].ravel(), nx[1:].ravel(), nx[:-1].ravel()], 1)

    def stripes(P, N, o):
        a = np.floor((np.arctan2(P[:, 1], P[:, 0]) / (2 * np.pi) + 1 / 16) * 8).astype(int) % 4
        o["rgb"][:] = np.stack([lin(c) for c in cols])[a]
        o["rough"][:] = .7
    mat = Mat((1, 1, 1), .7, detail=stripes, grain=.03, wash=.3)
    A.skin(V, Q, ONE(V), mat)
    W = V + (V - [0, 0, 1.28]) * -.012
    A.skin(W, Q[:, ::-1], ONE(W), mat, density=.7)
    K = geo.Field()
    white = Mat((.95, .95, .95), .8, grain=0.0)
    for i in range(8):
        a = 2 * math.pi * (i + .5) / 8 * 1.0 - math.pi / 8
        top = np.array([.775 * math.cos(a), .775 * math.sin(a), 1.365])
        K.cap(top, (.10 * math.copysign(1, math.cos(a)), .14 * math.copysign(1, math.sin(a) + 1e-6), .03), .0045, mat=white)
    A.sculpt(K, .0060, 2400, weights=ONE, keep=0.0)


def heart(A):
    F = geo.Field()

    def h(P):
        x, z = np.abs(P[:, 0]) / .1, P[:, 2] / .1 + .12
        d = (x * x + z * z * 1.0)
        a = np.arctan2(x, z)
        r = 1.0 * (.62 + .50 * np.abs(np.sin(a * 1.0)) ** 1.0 * (z > -2)) * np.where(z > 0, 1, 1)
        q = np.sqrt(x * x + (z - .75 * np.sqrt(x + 1e-6) + .18) ** 2)
        return np.hypot(np.maximum(q * .085 - .035, -.02) + .02, P[:, 1] * 1.15).astype(np.float32) - .052 + 0 * (d + r)
    F.add(h, (-.16, -.08, -.16), (.16, .08, .16), Mat((.96, .13, .22), .28, grain=0.0))
    A.sculpt(F, .006, 1400, weights=lambda P: np.ones((len(P), 1)))


THINGS = {"kennel": (kennel, 2048), "basket": (basket, 1024), "bowl": (bowl, 512), "chute": (chute, 1024), "heart": (heart, 256)}


def thing(n, out, draft):
    class One:
        names, i = ["root"], {"root": 0}

        def weights(self, P):
            return np.ones((len(P), 1))
    fn, px = THINGS[n]
    A = asset.Asset("pet_" + n, One(), px // 2 if draft else px)
    fn(A)
    fs = [p["field"] for p in A.pieces if p["field"]]
    if n in ("kennel", "basket", "bowl"):
        S = paint.Shade(fs, voxel=.02 if n == "kennel" else .009, reach=.16 if n == "kennel" else .08)
        A.shade = lambda P, N: .30 + .70 * S(P, N)
    A.build()
    return finish(A, out, lods=(.35,), info=dict(kind="thing", tints=[]))


# ================================================================ pictures
HEAD = 1.18          # the game draws the head this much larger (IslandPaws.cpp): friendlier


def rest():
    """Standing, with the larger head."""
    C = skeleton()
    M = C.pose({})
    big, at = {"head"}, J["head"]
    for n, p, _ in JOINTS:
        if p in big:
            big.add(n)
    for n in big:
        M[C.i[n], :, :3] *= HEAD
        M[C.i[n], :, 3] = at - HEAD * at
    return M


def look(out, name, shots=None, turn=None, fur=True, res=(760, 620)):
    """The finished mesh with its textures and its fur, as the engine shows it."""
    import bpy
    import proof
    studio.reset()
    proof._parts.clear()
    z = np.load(os.path.join(out, "work", name + "_mesh.npz"))
    V, N = z["V"], z["N"]
    M = None
    if turn is not None and z["W"].shape[1] > 1:
        import rig
        M = turn
        V = rig.skin(V, z["W"], M)[0] if rig.skin(V, z["W"], M).ndim == 3 else rig.skin(V, z["W"], M)
    ob = studio.mesh("a", V, z["tri"], uv=z["UV"].reshape(-1, 2), mats=[proof.material(out, name, [(.85, .12, .10)] * 4)])
    if turn is None:
        ob.data.normals_split_custom_set_from_vertices([tuple(x) for x in N.tolist()])
    if fur and "fV" in z.files:
        FV = z["fV"]
        if M is not None:
            import rig
            q = rig.skin(FV, z["fW"], M)
            FV = q[0] if q.ndim == 3 else q
        f = studio.mesh("f", FV, z["ftri"], uv=z["fUV"].reshape(-1, 2), mats=[furmat(out, name)])
        a = f.data.attributes.new("h", "FLOAT", "POINT")
        a.data.foreach_set("value", z["flag" if "flag" in z.files else "fflag"].astype(np.float32))
        if turn is None:
            f.data.normals_split_custom_set_from_vertices([tuple(x) for x in z["fN"].tolist()])
    if fur and "kV" in z.files:
        KV = z["kV"]
        if M is not None:
            import rig
            q = rig.skin(KV, z["kW"], M)
            KV = q[0] if q.ndim == 3 else q
        f = studio.mesh("k", KV, z["ktri"], uv=(z["kUV"] * [1, -1] + [0, 1])[z["ktri"]].reshape(-1, 2), mats=[lockmat(out)])
        a = f.data.attributes.new("col", "FLOAT_COLOR", "POINT")
        a.data.foreach_set("color", np.concatenate([z["kcol"], np.ones((len(KV), 1))], 1).astype(np.float32).ravel())
    files = []
    for i, (target, dist, az, el) in enumerate(shots or [((0, -.02, .40), 2.6, 55, 8), ((0, -.45, .69), 1.1, 18, 4)]):
        p = os.path.join(out, "work", f"look_{name}_{i}.jpg")
        studio.shoot(p, target, dist, az=az, el=el, lens=70, res=res, samples=20)
        files.append(p)
    del bpy
    return files


def lockmat(out):
    import bpy
    m = bpy.data.materials.new("locks")
    m.use_nodes = True
    nt = m.node_tree
    b = nt.nodes["Principled BSDF"]
    b.inputs["Roughness"].default_value = .55
    uv = nt.nodes.new("ShaderNodeUVMap")
    uv.uv_map = "uv"
    t = nt.nodes.new("ShaderNodeTexImage")
    t.image = bpy.data.images.load(os.path.join(ROOT, "Art", "Hero", "hair_strands.png"), check_existing=True)
    t.image.colorspace_settings.name = "Non-Color"
    nt.links.new(uv.outputs[0], t.inputs[0])
    sp, su = nt.nodes.new("ShaderNodeSeparateColor"), nt.nodes.new("ShaderNodeSeparateXYZ")
    nt.links.new(t.outputs[0], sp.inputs[0])
    nt.links.new(uv.outputs[0], su.inputs[0])

    def math_(op, a, x, c=None):
        n = nt.nodes.new("ShaderNodeMath")
        n.operation = op
        nt.links.new(a, n.inputs[0])
        if hasattr(x, "links") or not isinstance(x, (int, float)):
            nt.links.new(x, n.inputs[1])
        else:
            n.inputs[1].default_value = x
        if c is not None:
            n.inputs[2].default_value = c
        return n.outputs[0]
    nt.links.new(math_("GREATER_THAN", sp.outputs[0], .5), b.inputs["Alpha"])
    k = math_("MULTIPLY", math_("MULTIPLY_ADD", su.outputs[1], -.72, 1.22), math_("MULTIPLY_ADD", sp.outputs[1], .60, .55))
    c = nt.nodes.new("ShaderNodeAttribute")
    c.attribute_name = "col"
    mx = nt.nodes.new("ShaderNodeVectorMath")
    mx.operation = "SCALE"
    nt.links.new(c.outputs[0], mx.inputs[0])
    nt.links.new(k, mx.inputs[3])
    nt.links.new(mx.outputs[0], b.inputs["Base Color"])
    return m


def furmat(out, name):
    import bpy
    m = bpy.data.materials.new("fur_" + name)
    m.use_nodes = True
    nt = m.node_tree
    b = nt.nodes["Principled BSDF"]
    b.inputs["Roughness"].default_value = .75
    uv = nt.nodes.new("ShaderNodeUVMap")
    uv.uv_map = "uv"
    t = nt.nodes.new("ShaderNodeTexImage")
    t.image = bpy.data.images.load(os.path.join(out, name + "_col.jpg"), check_existing=True)
    nt.links.new(uv.outputs[0], t.inputs[0])
    h = nt.nodes.new("ShaderNodeAttribute")
    h.attribute_name = "h"
    n = nt.nodes.new("ShaderNodeTexImage")
    n.image = bpy.data.images.load(os.path.join(out, "fur_noise.png"), check_existing=True)
    n.image.colorspace_settings.name = "Non-Color"
    s = nt.nodes.new("ShaderNodeVectorMath")
    s.operation = "SCALE"
    s.inputs[3].default_value = 8.0
    nt.links.new(uv.outputs[0], s.inputs[0])
    nt.links.new(s.outputs[0], n.inputs[0])
    sp = nt.nodes.new("ShaderNodeSeparateColor")
    nt.links.new(n.outputs[0], sp.inputs[0])
    gt = nt.nodes.new("ShaderNodeMath")
    gt.operation = "GREATER_THAN"
    nt.links.new(sp.outputs[0], gt.inputs[0])
    nt.links.new(h.outputs["Fac"], gt.inputs[1])
    nt.links.new(gt.outputs[0], b.inputs["Alpha"])
    sh = nt.nodes.new("ShaderNodeMath")
    sh.operation = "MULTIPLY_ADD"
    sh.inputs[1].default_value = .55
    sh.inputs[2].default_value = .50
    nt.links.new(h.outputs["Fac"], sh.inputs[0])
    mx = nt.nodes.new("ShaderNodeVectorMath")
    mx.operation = "SCALE"
    nt.links.new(t.outputs[0], mx.inputs[0])
    nt.links.new(sh.outputs[0], mx.inputs[3])
    nt.links.new(mx.outputs[0], b.inputs["Base Color"])
    bpy.context.scene.cycles.transparent_max_bounces = 24
    return m


def noise(out):
    """The hairs: in red how tall the hair at that spot is (thin towards its tip, in tufts), in green a number per hair. It repeats without a seam."""
    n = 512
    r = np.random.RandomState(11)
    g = 64                                                                     # hairs across
    best = np.zeros((n, n), np.float32)
    num = np.zeros((n, n), np.float32)
    y, x = np.mgrid[0:n, 0:n].astype(np.float32) / n * g
    off = r.uniform(.12, .88, (g, g, 2)).astype(np.float32)
    tall = r.uniform(.45, 1.0, (g, g)).astype(np.float32)
    k = np.fft.fftfreq(g) * g
    tuft = np.real(np.fft.ifft2(np.fft.fft2(r.normal(size=(g, g))) * np.exp(-(k[:, None] ** 2 + k[None] ** 2) / (2 * 9 ** 2))))
    tuft = (tuft - tuft.min()) / (tuft.max() - tuft.min())
    tall = np.clip(tall * (.50 + .70 * tuft), .12, 1.0)
    own = r.uniform(0, 1, (g, g)).astype(np.float32)
    for dy in (-1, 0, 1):
        for dx in (-1, 0, 1):
            j, i = np.floor(y).astype(int) + dy, np.floor(x).astype(int) + dx
            jj, ii = j % g, i % g
            d = np.hypot(y - j - off[jj, ii, 0], x - i - off[jj, ii, 1])
            h = tall[jj, ii] * np.clip(1 - (d / .78) ** 1.6, 0, 1)
            m = h > best
            best[m], num[m] = h[m], own[jj, ii][m]
    a = np.stack([best, num, np.zeros_like(best)], 2)
    asset.save_image(os.path.join(out, "fur_noise.png"), a)


def table():
    """The joints for the game: Source/Eiland/IslandPaws.inl."""
    names = [n for n, _, _ in JOINTS]
    L = ["// Made by Tools/pet/dog.py. Do not edit by hand.", "// The skeleton of the dog as it stands: the parent of each bone and its joint, metres; it looks at -Y, its left is +X.",
         "enum class Bone : int { " + ", ".join(n.title().replace("_", "") for n in names) + ", Count };",
         "struct Joint { int parent; double x,y,z; };", "constexpr Joint Joints[]={"]
    for n, p, j in JOINTS:
        L.append("    {%d,%.4f,%.4f,%.4f},   // %s" % (names.index(p) if p else -1, *j, n))
    L.append("};")
    L.append("constexpr int Breeds=%d;" % len(BREEDS))
    L.append("constexpr const char* BreedId[]={%s};" % ",".join('"pet_%s"' % b for b in BREEDS))
    with open(os.path.join(ROOT, "Source", "Eiland", "IslandPaws.inl"), "w") as f:
        f.write("\n".join(L) + "\n")


def main():
    av = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    out = av[av.index("--out") + 1] if "--out" in av else os.path.join(ROOT, "Art", "Pet")
    only = av[av.index("--only") + 1].split(",") if "--only" in av else list(BREEDS) + list(THINGS)
    draft = "--draft" in av
    os.makedirs(out, exist_ok=True)
    asset.work(out)
    if "--table" in av or not os.path.exists(os.path.join(out, "fur_noise.png")):
        studio.reset()
        noise(out)
        table()
    for n in only:
        if not n:
            continue
        t0 = time.time()
        studio.reset()
        if "--seen" not in av:
            (dog if n in BREEDS else thing)(n, out, draft)
        print(f"PET {n} {time.time() - t0:.0f} s", flush=True)
        if "--look" in av:
            if n in BREEDS:
                look(out, "pet_" + n, turn=rest())
            else:
                look(out, "pet_" + n, shots=[((0, 0, {"kennel": .5, "chute": 1.0}.get(n, .05)), {"kennel": 4.2, "chute": 5.5, "basket": 2.2, "bowl": .9, "heart": .8}[n], 35, 22)], res=(640, 560))
    print("PET DONE", flush=True)


if __name__ == "__main__":
    main()
