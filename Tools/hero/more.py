"""More movements: small things the hero does by himself, and what the people of the town are busy with.
Everything stands on clips.py: a clip is fn(frame) -> pose, 30 a second."""
import math

import numpy as np

import clips as C
import rig as R
from clips import blinks, c1, planted, relaxed, s1
from geo import sm
from rig import SIDES, keys, pose

A = np.array


def reach(P, e, at, pole=(0.7, 0.4, -0.6), frame=0.0):
    """The wrist of one arm goes to a point (0 chest, 1 world, 2 head)."""
    s = 1 if e == "l" else -1
    P["ik_" + e], P["in_" + e] = A(1.0), A(float(frame))
    P["to_" + e] = A([s * at[0], at[1], at[2]], float)
    P["pole_" + e] = A([s * pole[0], pole[1], pole[2]], float)


def sway(P, p, n=1, amt=1.0):
    """Breath, and the weight from one leg to the other."""
    br, sh = s1(p * n * 3), 0.5 * math.tanh(2.6 * s1(p * n)) / math.tanh(2.6)
    P["pos"] = P["pos"] + A([0.024 * sh * amt, 0, -0.0055 - 0.001 * abs(sh) + 0.0015 * br])
    P["rot"] = P["rot"] + A([0, 0, -3.0 * sh * amt])
    P["spine"] = P["spine"] + A([-0.5 * br, 0, 2.4 * sh * amt])
    P["chest"] = P["chest"] + A([-1.3 * br, 0, 2.0 * sh * amt])
    P["head"] = P["head"] + A([0.6 * br, 0, -1.4 * sh * amt])
    return br, sh


# ================================================================ the boy, when nobody asks him anything
def pockets(rig, n=150):
    """Hands in his pockets, rocking from his heels to his toes, whistling."""
    def fn(t):
        p = t / n
        r = s1(2 * p) * sm((0.5 - abs(p - 0.5)) / 0.12)
        P = relaxed(smile=0.5, jaw=2.0, spine=(-1, 0, 0), chest=(-2, 0, 0), clav_b=(5, 3))
        sway(P, p, 1, 0.5)
        up = max(r, 0)
        for e, s in SIDES:
            f, q, tt = planted(rig, 0.0, 17 * up if up > 0 else 9 * r)
            P["foot_" + e], P["frot_" + e], P["toe_" + e] = A(f) + [s * 0.012, 0, 0], A([q[0], s * 10, 0]), A(tt)
            P["arm_" + e] = A([-9 + 2 * r, 21, 6, 40 - 3 * r], float)
            P["hand_" + e], P["fist_" + e], P["thumb_" + e] = A([8.0, 0, 12]), A(0.55), A(0.1)
        P["pos"] = P["pos"] + A([0, 0.010 * r, 0.018 * up])
        P["rot"] = P["rot"] + A([2.0 * r, 0, 0])
        P["head"] = P["head"] + A([-4 - 3 * r, 16 * s1(p, 0.1), 5 * s1(p, 0.3)])
        P["gaze"] = A([8 * s1(p, 0.14), 4.0])
        P["blink"] = A(blinks(t, [18, 70, 118], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def hop(rig, n=66):
    """Cannot stand still: three little hops, from one leg to the other, and a wiggle."""
    def fn(t):
        p = t / n
        k = (t % (n / 3)) / (n / 3)
        side = [1, -1, 1][min(int(3 * p), 2)] * sm(min(k, 1 - k) / 0.18)
        h = max(math.sin(math.pi * np.clip((k - 0.22) / 0.52, 0, 1)), 0) * 0.070
        dn = math.exp(-((k - 0.12) / 0.08) ** 2) + math.exp(-((k - 0.86) / 0.07) ** 2)
        P = relaxed(smile=1.1, jaw=6 + 60 * h, brow=0.8, pos=(0.020 * side, 0.010 * dn, h - 0.045 * dn), rot=(7 * dn - 3 * (h > 0), 0, 5 * side), spine=(3 * dn, 0, 5 * side), chest=(0, 0, 4 * side), head=(-6 * dn, 0, -8 * side))
        for e, s in SIDES:
            free = max(-s * side, 0)
            pt = 40 * min(h / 0.03, 1)
            f, q, tt = planted(rig, 0.0, pt)
            P["foot_" + e] = A(f) + [s * 0.012, 0.050 * free * min(h / 0.03, 1), h * 0.98 + 0.050 * free * min(h / 0.03, 1)]
            P["frot_" + e], P["toe_" + e] = A([q[0] + 18 * free * min(h / 0.03, 1), s * 7, 0]), A(tt * (1 - min(h / 0.04, 1)))
            hs = 0.070 * (h / 0.070) ** 2                                # (the arms do not know the moment he leaves the ground)
            P["arm_" + e] = A([14 + 300 * hs, 22 + 420 * hs, 0, 52 + 260 * hs])
            P["fist_" + e] = A(0.5)
        P["blink"] = A(blinks(t, [30], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def stretch(rig, n=84):
    """Arms up, on his toes, a big yawn."""
    top = pose(pos=(0, -0.006, 0.026), rot=(-2, 0, 0), spine=(-6, 0, 0), chest=(-9, 0, 0), neck=(-4, 0, 0), head=(-16, 0, 4), arm_b=(150, 20, 0, 22), clav_b=(18, 0), hand_b=(-20, 0, 70), fist_b=0.75, thumb_b=0.6, smile=0.3, jaw=25, brow=1.3, blink=1.0)
    for e, s in SIDES:
        f, r, tt = planted(rig, 0.0, 24)
        top["foot_" + e], top["frot_" + e], top["toe_" + e] = A(f) + [s * 0.012, 0, 0], A(r, float), A(tt)
    low = relaxed(arm_b=(24, 30, 0, 96), chest=(3, 0, 0), jaw=8, blink=0.6)
    side = {k: v.copy() for k, v in top.items()}
    side["spine"], side["chest"] = A([-5, 0, 9.0]), A([-8, 0, 9.0])
    ks = [(0, relaxed(jaw=3)), (12, low), (28, top), (42, side), (54, top), (70, relaxed(smile=0.9, jaw=4)), (83, relaxed(smile=0.6))]
    return dict(fn=lambda t: keys(t, ks, loop=False), n=n, loop=False)


def wipe(rig, n=64):
    """Out of the water: both hands over his face, and the drops shaken out of his hair."""
    def fn(t):
        p = t / n
        u = sm(p / 0.19) * (1 - sm((p - 0.46) / 0.30))                      # the hands at his face
        rub = s1(t / 10.0)
        shake = sm((p - 0.58) / 0.12) * (1 - sm((p - 0.86) / 0.12))
        w = math.sin(t * 1.55)
        P = relaxed(pos=(0, 0.012 * shake, -0.030 * shake - 0.012 * u), rot=(6 * u + 12 * shake, 0, 0), spine=(4 * u, 0, 0), chest=(5 * u, 4 * w * shake, 0), neck=(6 * u + 6 * shake, 10 * w * shake, 0), head=(8 * u + 8 * shake, 30 * w * shake, 9 * w * shake),
                    smile=0.4 + 0.7 * shake, jaw=2 + 6 * shake, brow=0.3, knee_b=12)
        for e, s in SIDES:
            q = P["arm_" + e].copy()
            reach(P, e, (0.052 + 0.012 * rub * s, -0.186 - 0.17 * (1 - u), 0.118 + 0.018 * rub), pole=(0.75, -0.25, -0.75), frame=2)
            P["ik_" + e] = A(u)
            P["arm_" + e] = q + [10 * shake, 16 * shake, 0, 12 * shake]
            P["hand_" + e] = A([6 + 8 * u, 16 * u, 22])
            P["aim_" + e] = A([0, 1, 0, 0.6]) * [u, u, u, 1]                 # the palms on his face
            P["fist_" + e], P["thumb_" + e] = A(0.14), A(0.1)
        P["blink"] = A(float(np.clip(max(u * 1.4, shake), 0, 1)))
        return P
    return dict(fn=fn, n=n, loop=False)


def skid(rig, n=16):
    """Stopping from a run: heels in the ground, leaning back, arms wide."""
    a = pose(pos=(0, 0.030, -0.080), rot=(-15, 6, 0), spine=(8, 4, 0), chest=(6, 6, 0), neck=(4, -6, 0), head=(4, -8, 0), arm_l=(42, 48, 0, 34), arm_r=(20, 56, 0, 40), hand_b=(-16, 0, 60), fist_b=0.1, spread_b=0.8, smile=0.8, jaw=7, brow=1.0, knee_b=6)
    f, r, tt = planted(rig, -0.190, -22)
    a["foot_l"], a["frot_l"] = A(f), A(r, float)
    f, r, tt = planted(rig, -0.060, -8)
    a["foot_r"], a["frot_r"] = A(f), A(r, float)
    b = relaxed(pos=(0, 0.010, -0.030), rot=(4, 0, 0), smile=0.8, arm_b=(12, 22, 0, 26))
    f, r, tt = planted(rig, -0.060, 0)
    b["foot_l"] = A(f)
    return dict(fn=lambda t: keys(t, [(0, a), (6, a), (11, b), (n - 1, relaxed(smile=0.6))], loop=False), n=n, loop=False)


def balance(rig, n=48):
    """Arms wide on something narrow."""
    def fn(t):
        p = t / n
        a, b = s1(p), s1(2 * p, 0.2)
        P = relaxed(rot=(0, 0, 5 * a), spine=(2, 0, -7 * a), chest=(0, 0, -7 * a), head=(9, 3 * b, 7 * a), pos=(0.012 * a, 0, -0.026), smile=0.7, jaw=4, brow=0.9, knee_b=8, gaze=(0, -8))
        for e, s in SIDES:
            P["arm_" + e] = A([4 + 4 * b, 88 + 14 * a * s + 4 * b, 0, 12])
            P["hand_" + e] = A([-10 + 8 * b, 0, 0])
            P["aim_" + e] = A([0, -0.15, -0.98, 0.3])
            P["fist_" + e], P["spread_" + e] = A(0.05), A(0.7)
        P["blink"] = A(blinks(t, [30], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def hips(rig, n=150):
    """Proud: hands on his hips, chest out, a nod."""
    def fn(t):
        p = t / n
        P = relaxed(smile=1.0, brow=0.5, chest=(-6, 0, 0), spine=(-2, 0, 0), clav_b=(3, -2))
        br, sh = sway(P, p, 1, 0.8)
        for e, s in SIDES:
            x, z = {"child": (0.150, 0.655), "woman": (0.120, 0.672), "man": (0.124, 0.668)}[rig.kind]
            reach(P, e, (x, -0.012, z), pole=(1.0, 0.45, -0.05), frame=1)
            P["to_" + e] = P["to_" + e] + P["pos"]
            P["hand_" + e], P["fist_" + e], P["thumb_" + e] = A([34, 0, 60.0]), A(0.5), A(0.0)
            P["foot_" + e], P["frot_" + e] = A([s * 0.050, 0, 0]), A([0, s * 13, 0])
        nod = 7 * math.exp(-((t - 60) / 4.0) ** 2) + 5 * math.exp(-((t - 72) / 4.0) ** 2)
        P["head"] = P["head"] + A([-5 + nod, 14 * s1(p, 0.05), 3 * s1(p, 0.4)])
        P["blink"] = A(blinks(t, [25, 88, 131], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def clap(rig, n=40, high=0.0):
    """Claps his hands, bouncing in his knees."""
    def fn(t):
        q = (t % 10) / 10.0
        o = 0.5 - 0.5 * math.cos(2 * math.pi * q)
        p = t / n
        P = relaxed(smile=1.15, jaw=7, brow=0.9, pos=(0.010 * s1(p), 0, -0.012 + 0.009 * o), spine=(0, 0, 2 * s1(p)), chest=(-4, 3 * s1(p), 0), head=(-6 + 3 * o, 0, 5 * s1(p)), foot_b=(0.012, 0, 0))
        for e, s in SIDES:
            reach(P, e, (0.016 + 0.090 * o, -0.200, 0.000 + high + (0.006 if s > 0 else 0.0)), pole=(0.55, 0.45, -0.8))
            P["hand_" + e] = A([0, 6 - 8 * o, 0])
            P["aim_" + e] = A([-s, 0, 0, 1.0 - 0.35 * o])                   # palm against palm
            P["fist_" + e], P["thumb_" + e] = A(0.06), A(0.2)
        P["blink"] = A(blinks(t, [21], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def kick(rig, n=22):
    """A ball away with the right foot: struck at frame 9."""
    back = pose(legfk=0.0, pos=(0.022, -0.020, -0.030), rot=(8, -14, 3), spine=(2, 8, 0), chest=(2, 14, 0), head=(12, 6, 0), arm_l=(52, 40, 0, 24), arm_r=(-34, 36, 0, 24), smile=0.8, brow=0.5, jaw=3)
    f, r, tt = planted(rig, 0.0, 0)
    back["foot_l"] = A([0.0, -0.060, 0.0])
    back["foot_r"], back["frot_r"] = A([0.010, 0.220, 0.170]), A([70.0, 0, 0])
    hit = pose(pos=(0.026, -0.060, -0.012), rot=(-6, 12, 3), spine=(6, -6, 0), chest=(8, -14, 0), head=(12, 2, 0), arm_l=(-22, 46, 0, 22), arm_r=(48, 40, 0, 26), smile=1.0, jaw=8, brow=0.9)
    hit["foot_l"] = A([0.0, -0.060, 0.0])
    hit["foot_r"], hit["frot_r"] = A([0.0, -0.330, 0.130]), A([10.0, 0, 0])
    far = {k: v.copy() for k, v in hit.items()}
    far["foot_r"], far["frot_r"], far["rot"] = A([0.0, -0.400, 0.270]), A([-18.0, 0, 0]), A([-10.0, 14, 3])
    end = relaxed(smile=1.0, jaw=5)
    return dict(fn=lambda t: keys(t, [(0, relaxed()), (5, back), (9, hit), (12, far), (n - 1, end)], loop=False), n=n, loop=False)


def whistle(rig, n=30):
    """Two fingers in his mouth."""
    def fn(t):
        p = t / (n - 1)
        u = sm(p / 0.32) * (1 - sm((p - 0.68) / 0.32))
        P = relaxed(chest=(-5 * u, 0, 0), neck=(-3 * u, 0, 0), head=(-6 * u, 0, 0), smile=0.35 - 0.8 * u, jaw=3 * u, brow=0.9 * u)
        q = P["arm_r"].copy()
        reach(P, "r", (0.034, -0.200 - 0.05 * (1 - u), -0.052), pole=(0.65, -0.35, -0.8), frame=2)
        P["ik_r"], P["arm_r"] = A(u), q
        P["hand_r"] = A([38 * u, 0, 22])
        P["aim_r"] = A([0.15 * u, u, 0.1 * u, 0.3])
        P["fist_r"], P["index_r"], P["thumb_r"] = A(0.26 + 0.6 * u), A(1.0 * u), A(0.3)
        P["blink"] = A(0.35 * u)
        return P
    return dict(fn=fn, n=n, loop=False)


# ================================================================ the people of the town
def stand2(rig, n=170):
    """Arms folded, watching what goes on."""
    def fn(t):
        p = t / n
        P = relaxed(smile=0.6, chest=(-2, 0, 0))
        sway(P, p, 1, 1.0)
        reach(P, "l", (-0.028, -0.150, 0.020), pole=(0.9, 0.15, -0.6))
        reach(P, "r", (-0.040, -0.176, -0.008), pole=(0.9, 0.15, -0.6))
        P["hand_l"], P["hand_r"] = A([10, 0, 58.0]), A([10, 0, 58.0])
        P["fist_b"[:-1] + "l"], P["fist_r"] = A(0.35), A(0.35)
        for e, s in SIDES:
            P["foot_" + e], P["frot_" + e] = A([s * 0.030, 0, 0]), A([0, s * 12, 0])
        P["head"] = P["head"] + A([2 * s1(2 * p), 22 * math.tanh(2 * s1(p, 0.1)), 3 * s1(p)])
        P["gaze"] = A([9 * s1(p, 0.14), 0])
        P["blink"] = A(blinks(t, [20, 61, 118, 150], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def phone(rig, n=160):
    """Looks at a telephone, types with a thumb, smiles about something."""
    def fn(t):
        p = t / n
        P = relaxed(smile=0.35 + 0.6 * max(s1(p), 0), neck=(9, 0, 0), head=(16 + 2 * s1(2 * p), -3, 2 * s1(p)), chest=(3, 0, 0), gaze=(0, -12))
        sway(P, p, 1, 0.9)
        reach(P, "r", (0.030, -0.215, -0.020 + 0.004 * s1(3 * p)), pole=(0.75, 0.3, -0.8))
        P["hand_r"] = A([-26, 4, -58.0])
        P["fist_r"], P["thumb_r"], P["index_r"] = A(0.42), A(0.25 + 0.25 * max(s1(12 * p), 0)), A(0.0)
        P["blink"] = A(blinks(t, [33, 90, 140], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def photo(rig, n=150):
    """Holds something up with both hands and takes a picture, looks at it, and again."""
    up = relaxed(smile=0.7, head=(-2, 0, 4), pos=(0, 0.006, -0.004))
    for e, s in SIDES:
        reach(up, e, (0.062, -0.250, 0.150), pole=(0.9, 0.2, -0.7))
        up["hand_" + e], up["fist_" + e], up["thumb_" + e] = A([-20, 0, -30.0]), A(0.5), A(0.3)
    low = {k: v.copy() for k, v in up.items()}
    for e, s in SIDES:
        reach(low, e, (0.055, -0.215, -0.010), pole=(0.9, 0.3, -0.7))
    low["head"], low["neck"], low["smile"] = A([17.0, 0, 0]), A([8.0, 0, 0]), A(1.0)
    kn = {k: v.copy() for k, v in up.items()}
    kn["pos"], kn["rot"], kn["chest"] = A([0, 0.020, -0.070]), A([6.0, 0, 0]), A([-2.0, 0, 6.0])
    ks = [(0, up), (40, up), (58, low), (88, low), (106, kn), (134, kn)]

    def fn(t):
        P = keys(t, ks, loop=True, n=n)
        P["blink"] = A(blinks(t, [66, 82, 120], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def eat(rig, n=130):
    """An ice cream, lick by lick."""
    def fn(t):
        p = t / n
        k = (t % (n / 2)) / (n / 2)
        u = sm((k - 0.10) / 0.16) * (1 - sm((k - 0.52) / 0.16))
        lick = max(s1(t / 11.0), 0) * u
        P = relaxed(smile=0.6 + 0.5 * (1 - u), jaw=8 * u - 4 * lick, neck=(4 * u, 0, 0), head=(4 * u + 5 * lick, 9 * (1 - u) * s1(p), 2), brow=0.3 * u, gaze=(0, -8 * u))
        sway(P, p, 1, 0.9)
        lo, hi = A([0.040, -0.200, 0.010]), A([0.012, -0.200, 0.128])
        reach(P, "r", lo + (hi - lo) * u, pole=(0.8, 0.1, -0.8))
        P["hand_r"] = A([-4, 10, 4.0])
        P["fist_r"], P["thumb_r"] = A(0.62), A(0.55)
        P["blink"] = A(blinks(t, [20, 90], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def jog(rig):
    """A steady run of a grown-up."""
    k = rig.reach
    c = C.run(rig, n=21, speed=2.55 * (1.0 if k > 1.2 else 0.8), lean=6, bounce=0.026, stance=0.36, push=46, arm=30, elbow=88, lift=0.13, high=0.0)
    return c


def push(rig, speed=1.05):
    """Walks behind a pram: both hands on the bar."""
    c = C.walk(rig, n=32, speed=speed * (1.0 if rig.kind != "child" else 0.9), armswing=0, sway=0.8, lean=4, bounce=0.012)
    fn = c["fn"]
    z = 0.735 if rig.kind != "child" else 0.80

    def g(t):
        P = fn(t)
        for e, s in SIDES:
            reach(P, e, (0.135, -0.250, z), pole=(0.8, 0.5, -0.6), frame=1)
            P["hand_" + e], P["fist_" + e], P["thumb_" + e] = A([0, -14, 76.0]), A(0.80), A(0.6)
        P["head"] = P["head"] + A([7.0, 0, 0])
        return P
    return dict(c, fn=g)


def brolly(rig, stands=False):
    """Out in the rain under an umbrella: the right hand before the shoulder and still, the middle of it over the head, the other arm goes along."""
    c = stand2(rig) if stands else C.walk(rig, n=31, speed=1.18) if rig.kind != "child" else C.walk(rig, n=25, speed=1.05, ahead=0.44, low=0.036)
    fn, n = c["fn"], c["n"]

    def g(t):
        P = fn(t)
        small = rig.kind == "child"    # so that the middle of the umbrella is over his head (looked for in tmp/zoek.py)
        reach(P, "r", (0.107, -0.224, 0.019 + 0.004 * s1(2 * t / n)) if small else (0.110, -0.209, -0.027 + 0.004 * s1(2 * t / n)), pole=(0.14, 0.25, -0.8) if small else (0.37, 0.25, -0.8))
        P["hand_r"] = A([-1.8, -10.8, -4.5]) if small else A([4.6, 1.7, -13.1])
        P["fist_r"], P["thumb_r"] = A(0.74), A(0.62)
        if stands:                     # and now and then a look at the sky: is it over yet?
            u = sm((t / n - 0.42) / 0.10) * (1 - sm((t / n - 0.66) / 0.10))
            P["head"], P["gaze"] = P["head"] + A([-13.0 * u, 0, 9.0 * u]), A([0, 8.0 * u])
        return P
    return dict(c, fn=g)


SITS = 0.42                   # the seat of a bench, metres above the ground, for a grown-up of 1.72


def sit(rig, n=160, talks=False):
    """On a bench or a chair at the table, a hand that talks."""
    k = rig.reach
    seat = (SITS if rig.kind != "child" else 0.40) / k

    def fn(t):
        p = t / n
        P = pose(legfk=0.0, pos=(0, 0, 0), rot=(-3, 0, 0), spine=(3, 0, 0), chest=(-1, 6 * s1(p), 0), smile=0.7, brow=0.2, knee_b=9, clav_b=(1, 0))
        P["pos"] = A([0, 0.0, seat + 0.085 - rig.J["pelvis"][2] / k])
        d = 0.30 if rig.kind != "child" else 0.235
        for e, s in SIDES:
            P["foot_" + e], P["frot_" + e] = A([s * 0.030, -d + (0.05 if s > 0 else 0) * s1(p, 0.2) ** 2, 0]), A([0, s * 9, 0])
            reach(P, e, (0.085, -0.255 if rig.kind != "child" else -0.200, seat + 0.215), pole=(0.9, 0.5, -0.4), frame=1)
            P["hand_" + e], P["fist_" + e] = A([4, 0, 84.0]), A(0.25)
        P["head"] = A([1 + 2 * s1(2 * p), 24 * math.tanh(2.2 * s1(p, 0.05)), 4 * s1(p, 0.3)], float)
        P["gaze"] = A([7 * s1(p, 0.09), 0])
        if talks:
            u = sm((s1(p, 0.1) + 0.2) / 0.5)
            q = A([0.150 + 0.03 * s1(6 * p), -0.255, seat + 0.42 + 0.04 * s1(5 * p, 0.2)])
            P["to_r"] = P["to_r"] * (1 - u) + A([-q[0], q[1], q[2]]) * u
            P["hand_r"] = P["hand_r"] * (1 - u) + A([0, 0, -72.0]) * u
            P["jaw"] = A(max(0.0, 7 * s1(t / 7.0) * u))
            P["chest"] = P["chest"] + A([4 * u, 0, 0])
            P["smile"] = A(0.8)
        else:
            lift = sm((s1(p, -0.25) - 0.55) / 0.3)                        # a sip from a cup
            P["to_l"] = P["to_l"] * (1 - lift) + A([0.035, -0.170, seat + 0.605 if rig.kind != "child" else seat + 0.52]) * lift
            P["hand_l"] = P["hand_l"] * (1 - lift) + A([0, 0, 10.0]) * lift
            P["fist_l"] = A(0.25 + 0.45 * lift)
            P["head"] = P["head"] * (1 - 0.8 * lift) + A([-5.0, 0, 0]) * lift
        P["blink"] = A(blinks(t, [24, 77, 130], n))
        return P
    return dict(fn=fn, n=n, loop=True, seat=seat * k)


def seatdrive(rig, n=120):
    """In a car of the traffic: both hands on the wheel, the eyes on the road, now and then a look aside."""
    k = rig.reach
    seat = (SITS if rig.kind != "child" else 0.40) / k

    def fn(t):
        p = t / n
        w = 5.0 * s1(p) + 3.0 * s1(3 * p, 0.2)                              # degrees: a wheel is never still
        P = pose(legfk=0.0, pos=(0, 0, 0), rot=(-9, 0, 0), spine=(2, 0, 0), chest=(3, 0, 0), smile=0.5, brow=0.2, knee_b=9, clav_b=(2, 0))
        P["pos"] = A([0, 0.0, seat + 0.085 - rig.J["pelvis"][2] / k])
        for e, s in SIDES:
            P["foot_" + e], P["frot_" + e] = A([s * 0.030, (-0.400 if rig.kind != "child" else -0.275) - (0.02 if s < 0 else 0), 0.17]), A([-18, s * 8, 0])
            a = math.radians(74 * s + w)
            reach(P, e, (0.150 * math.sin(a) * s, -0.262 - 0.045 * math.cos(a), seat + 0.250 + 0.130 * math.cos(a)), pole=(0.75, 0.2, -0.7), frame=1)
            P["hand_" + e], P["fist_" + e], P["thumb_" + e] = A([-4, 12, 60.0]), A(0.80), A(0.55)
        look = sm((s1(p, 0.15) - 0.75) / 0.2)
        P["head"] = A([1 + 1.0 * s1(2 * p), 26 * look + 3 * s1(p, 0.4), 1.5 * s1(p)], float)
        P["gaze"] = A([10 * look, 0])
        P["blink"] = A(blinks(t, [22, 81], n))
        return P
    return dict(fn=fn, n=n, loop=True, seat=seat * k)


def seatride(rig, n=170):
    """A passenger: the hands in the lap, looks out of the window, and now and then at who sits beside them."""
    base = sit(rig, n)["fn"]
    seat = (SITS if rig.kind != "child" else 0.40) / rig.reach

    def fn(t):
        p = t / n
        P = {q: v.copy() if hasattr(v, "copy") else v for q, v in base(0.0).items()}
        for e, s in SIDES:
            reach(P, e, (0.052, -0.240 if rig.kind != "child" else -0.185, seat + 0.155), pole=(0.9, 0.5, -0.4), frame=1)
            P["hand_" + e], P["fist_" + e] = A([6, 0, 70.0]), A(0.35)
        out, near = sm((s1(p) + 0.1) / 0.5), sm((s1(p, 0.52) - 0.6) / 0.3)
        P["head"] = A([1 + 2 * s1(3 * p), -34 * out + 30 * near, 2 * s1(p, 0.3)], float)
        P["chest"] = A([-1 + 0.8 * s1(4 * p), -5 * out + 4 * near, 0], float)
        P["gaze"] = A([-9 * out + 8 * near, 0])
        P["blink"] = A(blinks(t, [18, 66, 121], n))
        return P
    return dict(fn=fn, n=n, loop=True, seat=seat * rig.reach)


def scatter(rig, n=100):
    """Throws a handful of bread to the ducks."""
    a = relaxed(chest=(4, 0, 0), head=(12, 0, 0), smile=0.7)
    b = {k: v.copy() for k, v in a.items()}
    a["arm_r"], a["fist_r"], a["hand_r"] = A([22, 12, 0, 92.0]), A(0.8), A([0, 0, -50.0])
    b["arm_r"], b["fist_r"], b["hand_r"] = A([62, 26, 0, 18.0]), A(0.05), A([-10, 0, -40.0])
    b["chest"], b["rot"] = A([8, 14.0, 0]), A([4, 6.0, 0])
    w = {k: v.copy() for k, v in a.items()}
    w["arm_r"], w["chest"] = A([-14, 22, 0, 60.0]), A([2, -14.0, 0])
    for q in (a, b, w):
        q["arm_l"], q["hand_l"], q["fist_l"] = A([26, 10, 0, 86.0]), A([0, 0, -40.0]), A(0.5)
    ks = [(0, a), (20, a), (30, w), (37, b), (52, b), (70, a)]

    def fn(t):
        P = keys(t, ks, loop=True, n=n)
        P["blink"] = A(blinks(t, [12, 60], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def swingpush(rig, n=72):
    """Pushes a swing: once for every time it comes back."""
    a = relaxed(chest=(2, 0, 0), rot=(4, 0, 0), smile=0.9)
    b = {k: v.copy() for k, v in a.items()}
    for e, s in SIDES:
        reach(a, e, (0.125, -0.150, 0.030), pole=(0.55, 0.45, -0.8))
        reach(b, e, (0.125, -0.290, 0.050), pole=(0.55, 0.45, -0.8))
        for q in (a, b):
            q["hand_" + e], q["fist_" + e], q["aim_" + e] = A([-6, 0, 0]), A(0.08), A([0, -1.0, 0.1, 1.0])
        a["foot_" + e], b["foot_" + e] = A([0, -0.10 if s > 0 else 0.10, 0]), A([0, -0.10 if s > 0 else 0.10, 0])
    b["pos"], b["rot"] = A([0, -0.050, -0.020]), A([12.0, 0, 0])
    ks = [(0, a), (16, a), (26, b), (34, b), (50, a)]

    def fn(t):
        P = keys(t, ks, loop=True, n=n)
        P["blink"] = A(blinks(t, [44], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def pedal(rig, n=30):
    """On a bicycle: hands on the bars, feet round. The saddle is at SADDLE, the middle of the pedals at the pivot's x = 0, CRANK high."""
    k = rig.reach
    sad, crank, r = (0.86, 0.29, 0.165) if rig.kind != "child" else (0.62, 0.22, 0.120)

    def fn(t, bow=0.0):
        p = t / n
        bow = bow or lean
        P = pose(legfk=0.0, rot=(bow, 0, 1.2 * s1(p)), spine=(3 + 0.3 * (bow - 16), 0, 0), chest=(2 + 0.2 * (bow - 16), 0, 0), neck=(-6 - 0.6 * (bow - 16), 0, 0), head=(-9 - 0.6 * (bow - 16), 0, 0), smile=0.8, brow=0.3, knee_b=4)
        P["pos"] = A([0, 0.135 / k * (1 if rig.kind != "child" else 0.8), (sad + 0.070 * (1 if rig.kind != "child" else 0.8) - rig.J["pelvis"][2]) / k])
        for e, s in SIDES:
            a = 2 * math.pi * (p + (0 if s > 0 else 0.5))
            y, z = -math.sin(a) * r, math.cos(a) * r
            tip = 23 + 15 * math.cos(a)                                     # over the top the heel is up
            an = A([0, 0, rig.J["ankle_l"][2]])
            piv = A([0, -rig.foot[1], 0.0])
            off = C.rx(tip) @ (an - piv) + piv
            P["foot_" + e] = A([s * 0.018, (y + off[1] + rig.foot[1] - 0.02) / k, (z + crank + 0.02 + off[2] - an[2]) / k])
            P["frot_" + e] = A([tip, 0, 0.0])
            reach(P, e, (0.165, (-0.475 if rig.kind != "child" else -0.330) / k, ((1.06 if rig.kind != "child" else 0.80)) / k), pole=(0.9, 0.5, -0.4), frame=1)
            P["hand_" + e], P["fist_" + e], P["thumb_" + e] = A([0, -6, 0]), A(0.82), A(0.7)
            P["aim_" + e] = A([0, -0.55, -0.83, 0.6])                       # over the bars
        P["blink"] = A(blinks(t, [12], n))
        return P
    # he bends forward until his hands reach the bars with the elbows a little bent
    S, lean = R.Solver(rig), 16.0
    arm = rig.L["uarm"] + rig.L["farm"]
    for lean in range(12, 42, 2):
        S.solve(fn(0, lean))
        if max(float(np.linalg.norm(S.at["wrist_" + e] - S.at["shoulder_" + e])) for e in "lr") < 0.955 * arm:
            break
    return dict(fn=fn, n=n, loop=True)


HERO = [("pockets", pockets), ("hop", hop), ("stretch", stretch), ("wipe", wipe), ("skid", skid), ("balance", balance), ("hips", hips), ("clap", clap), ("kick", kick), ("whistle", whistle)]
TOWN = [("idle", lambda r: C.idle(r, n=180)), ("stand", stand2), ("hips", hips), ("talk", C.talk), ("phone", phone), ("photo", photo), ("eat", eat), ("wave", C.wave), ("cheer", C.cheer), ("clap", clap), ("dance", C.dance), ("point", C.point), ("hop", hop),
        ("walk", lambda r: C.walk(r, n=31, speed=1.18) if r.kind != "child" else C.walk(r, n=25, speed=1.05, ahead=0.44, low=0.036)), ("jog", jog), ("push", push), ("sit", sit), ("sittalk", lambda r: sit(r, n=140, talks=True)), ("scatter", scatter), ("swing", swingpush), ("kick", kick), ("pedal", pedal), ("skate", balance),
        ("seatdrive", seatdrive), ("seatride", seatride), ("brolly", brolly), ("brollystand", lambda r: brolly(r, True))]                   # new ones only at the end: the rows before them stay where they are

import duo  # noqa: E402  (needs reach and sway from above)

HERO = HERO + duo.HERO                                             # rows 30 and on: only at the end, the rows before them stay where they are

import still  # noqa: E402

HERO = HERO + still.HERO

import straat  # noqa: E402

TOWN = TOWN + straat.TOWN                                          # (the rows before them stay where they are)
