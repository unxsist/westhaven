"""Moves for two, and a few for hide and seek and tag: high five, hug, dancing hand in hand, a selfie together, throwing and catching,
pushing a swing, piggyback, thumb up, come along, laughing, counting with the hands over the eyes, sneaking, a tap, scooping up snow.
Rows 30 and on of EClip. The hands of both are put on each other in the game (IslandDuo.h); what is here is everything else: the weight, the
knees, the back, the face, and hands that are already nearly there."""
import math

import clips as C
import numpy as np
from clips import blinks, crouch, planted, relaxed, s1, sm
from more import A, reach, sway
from rig import SIDES, keys, pose


def copy(P, **kw):
    return pose(P, **kw)


def step(rig, P, ahead=0.10, first="l", wide=0.012, heel=0.0):
    """One foot ahead of the other; the heel of the hind one may be up."""
    for e, s in SIDES:
        y = -ahead if e == first else ahead * 0.55
        f, r, t = planted(rig, y, 0 if e == first else heel)
        P["foot_" + e], P["frot_" + e], P["toe_" + e] = A(f) + [s * wide, 0, 0], A([r[0], s * 7, 0], float), A(t, float)
    return P


def ease(t, a, b):
    return sm(min(max((t - a) / (b - a), 0.0), 1.0))


def five(rig, n=36):
    """A high five: up with the hand, clap at row 14, and it bounces away over his head."""
    a = relaxed(smile=0.7)
    w = step(rig, relaxed(pos=(-0.012, 0.030, -0.022), rot=(-2, -12, 0), spine=(0, -5, 0), chest=(-5, -9, 0), neck=(0, 9, 0), head=(-4, 14, 0), smile=1.1, jaw=6, brow=1.2, clav_r=(16, -4)), 0.05, "l")
    w["arm_r"], w["hand_r"], w["fist_r"], w["spread_r"], w["thumb_r"] = A([118, 40, -20, 74.0]), A([-18, 0, 30.0]), A(0.02), A(0.9), A(-0.1)
    w["arm_l"] = A([18, 20, 0, 48.0])
    h = step(rig, relaxed(pos=(0.004, -0.050, 0.004), rot=(7, 9, 0), spine=(3, 5, 0), chest=(2, 10, 0), neck=(-4, -8, 0), head=(-13, -9, 0), smile=1.35, jaw=14, brow=1.3, clav_r=(18, 8)), 0.09, "l", heel=26)
    reach(h, "r", (0.085, -0.310, 1.235), pole=(0.8, 0.35, -0.6), frame=1)
    h["arm_r"], h["hand_r"], h["aim_r"] = A([128, 10, 0, 22.0]), A([-10, 0, 90.0]), A([0, -1.0, 0, 1.0])
    h["fist_r"], h["spread_r"], h["thumb_r"] = A(0.0), A(0.7), A(-0.1)
    h["arm_l"] = A([-26, 24, 0, 40.0])
    f = copy(h, pos=(0, -0.020, -0.012), rot=(1, 2, 0), chest=(-5, 3, 0), head=(-9, 0, 4), arm_r=(150, 30, 0, 46), smile=1.4, jaw=17, clav_r=(16, 2))
    f["ik_r"], f["fist_r"], f["spread_r"], f["thumb_r"], f["aim_r"], f["hand_r"] = A(0.0), A(0.85), A(0.0), A(0.7), A([0, 0, 0, 0.0]), A([10, 0, 30.0])
    f["arm_l"] = A([22, 22, 0, 62.0])
    g = copy(f, pos=(0, 0, -0.040), arm_r=(64, 22, 0, 108), chest=(4, 0, 0), head=(-3, 0, 2), smile=1.3, jaw=8)
    ks = [(0, a), (7, w), (9, w), (14, h), (16, h), (21, f), (27, g), (n - 1, a)]
    return dict(fn=lambda t: keys(t, ks, loop=False), n=n, loop=False)


def hug(rig, n=84):
    """Arms wide, round the other, a squeeze and three pats, and off again. Holds from row 20 to 64."""
    a = relaxed(smile=0.8)
    w = step(rig, relaxed(pos=(0, -0.006, -0.012), chest=(-7, 0, 0), head=(-7, 0, 0), smile=1.3, jaw=11, brow=1.2, clav_b=(6, 2)), 0.05, "l")
    w["arm_l"], w["arm_r"] = A([52, 58, 0, 26.0]), A([72, 60, 0, 26.0])
    h = step(rig, relaxed(pos=(0, -0.040, -0.004), rot=(8, 0, 0), spine=(3, 0, 0), chest=(1, 0, 0), neck=(-2, 0, 5), head=(-7, 12, 13), smile=1.25, jaw=0, brow=0.7, clav_b=(8, 12)), 0.08, "l", heel=18)
    reach(h, "r", (-0.015, -0.268, 0.115), pole=(0.95, 0.10, 0.1))
    reach(h, "l", (-0.010, -0.262, -0.055), pole=(0.95, 0.10, -0.5))
    for e, s in SIDES:
        h["hand_" + e], h["aim_" + e], h["fist_" + e] = A([24, 0, 0.0]), A([-0.35 * s, 0.9, 0, 1.0]), A(0.20)
    for q in (w,):
        for e in "lr":
            q["fist_" + e], q["spread_" + e] = A(0.05), A(0.5)
    ks = [(0, a), (9, w), (13, w), (21, h), (64, h), (74, copy(w, chest=(-2, 0, 0), jaw=5, pos=(0, 0.004, -0.01), arm_b=(30, 34, 0, 40))), (n - 1, a)]

    def fn(t):
        P = keys(t, ks, loop=False)
        u = ease(t, 19, 25) * (1 - ease(t, 60, 66))
        q = s1((t - 20) / 44.0 * 2)
        P["pos"] = P["pos"] + A([0.014 * q * u, 0, 0.004 * u * s1((t - 20) / 22.0)])
        P["rot"] = P["rot"] + A([0, 0, 3.0 * q * u])
        P["head"] = P["head"] + A([0, 0, 2.5 * q * u])
        pat = ease(t, 32, 35) * (1 - ease(t, 54, 57))                       # three pats on the back
        P["hand_r"] = P["hand_r"] - A([15 * pat * (0.5 - 0.5 * math.cos(2 * math.pi * (t - 33) / 7.0)), 0, 0])
        P["blink"] = A(max(0.98 * ease(t, 20, 26) * (1 - ease(t, 56, 62)), blinks(t, [5, 74], n)))
        return P
    return dict(fn=fn, n=n, loop=False)


def duet(rig, n=72):
    """Dancing face to face, both hands held: from side to side, a hop on every beat; the arms go up and down in turn. Whoever is opposite
    runs a quarter of a round (18 rows) behind, and so goes the same way in the world."""
    def fn(t):
        p = t / n                                                          # four beats
        b = 4 * p
        side = s1(p * 2)                                                    # there and back in two beats
        dip = abs(math.sin(math.pi * b)) ** 1.3
        P = relaxed(smile=1.3, jaw=8 + 4 * s1(p, 0.3), brow=1.0, spine=(1, 0, 6 * side), chest=(-4, 5 * s1(p), 4 * side), head=(-6 + 5 * (1 - dip), 0, -9 * side))
        P["pos"] = A([0.060 * side, 0.004, -0.044 + 0.040 * dip])
        P["rot"] = A([4, 5 * side, -7 * side])
        for e, s in SIDES:
            up = max(-s * side, 0)
            f, r, tt = planted(rig, -0.02, 36 * up ** 1.2)
            P["foot_" + e] = A(f) + [s * 0.034, -0.02 * up, 0.028 * up ** 2]
            P["frot_" + e], P["toe_" + e], P["knee_" + e] = A([r[0], s * 10, 0]), A(tt, float), A(12.0 + 8 * up)
            reach(P, e, (0.165, -0.245, 0.010 + 0.075 * s * s1(p * 2, 0.02) + 0.012 * dip), pole=(0.75, 0.35, -0.8))
            P["hand_" + e], P["fist_" + e], P["thumb_" + e] = A([-6, 0, 40.0]), A(0.52), A(0.45)
            P["aim_" + e] = A([-0.25 * s, -0.45, -0.75, 0.7])
        P["blink"] = A(blinks(t, [22, 58], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def selfie(rig, n=96):
    """One arm out with the camera, the head to the side, and the other hand makes two fingers."""
    def fn(t):
        p = t / n
        q = s1(2 * p)
        P = relaxed(smile=1.35, jaw=7 + 3 * s1(3 * p), brow=0.9 + 0.5 * s1(p, 0.2), pos=(-0.022, 0.006, -0.010 + 0.004 * q), rot=(-1, -10, 2), spine=(-2, -4, 2), chest=(-6, -4, 2), neck=(0, 5, 3), head=(-4 + 1.5 * q, 7 + 2 * s1(p), 7 + 3 * s1(p, 0.2)), clav_r=(10, 6))
        step(rig, P, 0.03, "r", wide=0.020)
        reach(P, "r", (0.115, -0.405, 1.225 + 0.006 * q), pole=(0.8, 0.2, -0.7), frame=1)
        P["hand_r"], P["fist_r"], P["thumb_r"], P["aim_r"] = A([-6, 0, 30.0]), A(0.55), A(0.15), A([0.25, 0.95, 0.0, 0.5])
        reach(P, "l", (0.262, -0.120, 0.150 + 0.008 * s1(3 * p)), pole=(0.8, 0.1, -0.9))
        P["hand_l"], P["aim_l"] = A([0, 0, 90.0]), A([0, -1.0, 0, 1.0])
        P["fist_l"], P["index_l"], P["thumb_l"], P["spread_l"] = A(0.92), A(1.0), A(0.85), A(2.2)
        P["mid_l"] = A(1.0)
        P["gaze"] = A([-9.0, 3.0])
        P["blink"] = A(blinks(t, [30, 78], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def toss(rig, n=30):
    """Throws a ball with both hands, from the chest: it leaves them at row 12."""
    a = relaxed(smile=0.7)
    b = step(rig, relaxed(pos=(0, 0.034, -0.060), rot=(4, 0, 0), spine=(2, 0, 0), chest=(2, 0, 0), head=(-7, 0, 0), smile=0.8, brow=0.6), 0.06, "l")
    c = step(rig, relaxed(pos=(0, -0.062, 0.006), rot=(10, 0, 0), spine=(4, 0, 0), chest=(3, 0, 0), head=(-15, 0, 0), smile=1.2, jaw=12, brow=1.0, clav_b=(6, 14)), 0.10, "l", heel=34)
    d = copy(c, pos=(0, -0.052, -0.016), jaw=6)
    for e, s in SIDES:
        reach(b, e, (0.108, -0.150, -0.045), pole=(0.9, 0.35, -0.5))
        reach(c, e, (0.130, -0.395, 0.090), pole=(0.8, 0.2, -0.7))
        reach(d, e, (0.170, -0.345, 0.030), pole=(0.8, 0.2, -0.7))
        b["hand_" + e], b["aim_" + e] = A([-12, 0, 0.0]), A([-0.8 * s, -0.5, 0.1, 0.8])
        c["hand_" + e], c["aim_" + e] = A([-30, 0, 0.0]), A([-0.50 * s, -0.62, -0.60, 1.0])
        d["hand_" + e], d["aim_" + e] = A([10, 0, 0.0]), A([-0.3 * s, -0.5, -0.8, 1.0])
        for q, v in ((b, 0.22), (c, 0.02), (d, 0.10)):
            q["fist_" + e], q["thumb_" + e], q["spread_" + e] = A(v), A(-0.1), A(0.8)
    ks = [(0, a), (6, b), (8, b), (13, c), (17, d), (n - 1, a)]
    return dict(fn=lambda t: keys(t, ks, loop=False), n=n, loop=False)


def catch(rig, n=30):
    """Catches a ball with both hands: they are ready at row 5, close at row 10 and give with it."""
    a = relaxed(smile=0.7)
    b = step(rig, relaxed(pos=(0, 0.004, -0.050), rot=(8, 0, 0), spine=(3, 0, 0), chest=(1, 0, 0), head=(-10, 0, 0), smile=0.9, jaw=7, brow=1.2, clav_b=(4, 8)), 0.06, "l")
    c = copy(b, pos=(0, 0.030, -0.072), rot=(4, 0, 0), chest=(5, 0, 0), head=(-1, 0, 0), smile=1.3, jaw=4, brow=0.8)
    d = copy(c, pos=(0, 0.010, -0.020), rot=(0, 0, 0), chest=(-1, 0, 0), head=(3, 0, 0), smile=1.35, jaw=9)
    for e, s in SIDES:
        reach(b, e, (0.120, -0.330, 0.045), pole=(0.9, 0.2, -0.6))
        reach(c, e, (0.105, -0.180, -0.035), pole=(0.95, 0.35, -0.4))
        reach(d, e, (0.108, -0.195, -0.055), pole=(0.95, 0.35, -0.4))
        b["hand_" + e], b["aim_" + e] = A([-12, 0, 0.0]), A([-0.55 * s, -0.75, 0.1, 0.9])
        for q in (c, d):
            q["hand_" + e], q["aim_" + e] = A([4, 0, 0.0]), A([-1.0 * s, -0.15, 0.1, 0.9])
        for q, v in ((b, 0.10), (c, 0.26), (d, 0.26)):
            q["fist_" + e], q["thumb_" + e], q["spread_" + e] = A(v), A(-0.1), A(0.7)
    ks = [(0, a), (5, b), (9, b), (14, c), (21, d), (n - 1, d)]
    return dict(fn=lambda t: keys(t, ks, loop=False), n=n, loop=False)


def shove(rig, n=44):
    """Pushes a swing: his hands are on the back that comes at row 8, he gives with it, and lets go at row 22."""
    a = step(rig, relaxed(smile=0.9), 0.05, "l")
    b = step(rig, relaxed(pos=(0, -0.012, -0.018), rot=(6, 0, 0), chest=(0, 0, 0), head=(-8, 0, 0), smile=1.0, brow=0.6, clav_b=(4, 6)), 0.10, "l")
    c = step(rig, relaxed(pos=(0, 0.050, -0.046), rot=(2, 0, 0), chest=(4, 0, 0), head=(-6, 0, 0), smile=0.9, brow=0.5), 0.10, "l")
    d = step(rig, relaxed(pos=(0, -0.085, -0.012), rot=(15, 0, 0), spine=(4, 0, 0), chest=(2, 0, 0), head=(-18, 0, 0), smile=1.35, jaw=11, brow=1.0, clav_b=(4, 14)), 0.12, "l", heel=36)
    for e, s in SIDES:
        reach(b, e, (0.112, -0.310, 0.030), pole=(0.75, 0.3, -0.7))
        reach(c, e, (0.120, -0.165, 0.010), pole=(0.75, 0.4, -0.7))
        reach(d, e, (0.112, -0.400, 0.055), pole=(0.75, 0.2, -0.7))
        for q in (b, c, d):
            q["hand_" + e], q["aim_" + e], q["fist_" + e], q["thumb_" + e], q["spread_" + e] = A([-34, 0, 0.0]), A([0, -0.78, -0.62, 1.0]), A(0.03), A(0.0), A(0.5)
    ks = [(0, a), (7, b), (14, c), (22, d), (26, d), (n - 1, a)]
    return dict(fn=lambda t: keys(t, ks, loop=False), n=n, loop=False)


def carry(rig, n=60):
    """Somebody on his back: bent forward, his hands under both knees. Only his back and his arms matter when he walks."""
    def fn(t):
        p = t / n
        P = relaxed(pos=(0, 0.040, -0.030 + 0.003 * s1(2 * p)), rot=(13, 0, 1.5 * s1(p)), spine=(7, 0, 0), chest=(4 - 1.2 * s1(2 * p), 0, 0), neck=(-9, 0, 0), head=(-13, 6 * s1(p, 0.2), 0), smile=1.0, jaw=3, brow=0.6, knee_b=12, clav_b=(4, -4))
        for e, s in SIDES:
            P["foot_" + e], P["frot_" + e] = A([s * 0.020, 0, 0]), A([0, s * 9, 0.0])
            reach(P, e, (0.150, -0.085, -0.175), pole=(0.75, 0.9, -0.2))
            P["hand_" + e], P["aim_" + e], P["fist_" + e], P["thumb_" + e] = A([14, 0, 20.0]), A([-0.25 * s, 0.15, 0.95, 0.8]), A(0.45), A(0.35)
        P["blink"] = A(blinks(t, [38], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def cling(rig, n=60):
    """On somebody's back: knees at his sides, both arms over his shoulders, chin beside his ear. The pivot is under the seat, as when he sits."""
    def fn(t):
        p = t / n
        P = pose(legfk=1, pos=(0, 0.0, C.SEAT + 0.082 - 0.570), rot=(14, 0, 1.2 * s1(p)), spine=(5, 0, 0), chest=(4 - s1(2 * p), 0, 0), neck=(-6, 0, 4), head=(-10 + 1.5 * s1(2 * p), 7 * s1(p, 0.3), 7), smile=1.3, jaw=7 + 3 * s1(p), brow=1.0, leg_b=(62, 24, 0, 74, 14), clav_b=(8, 12))
        for e, s in SIDES:
            reach(P, e, (0.050 if s > 0 else 0.030, -0.285, 0.020 if s > 0 else -0.010), pole=(0.9, 0.0, -0.5))
            P["hand_" + e], P["aim_" + e], P["fist_" + e], P["thumb_" + e] = A([22, 0, 0.0]), A([-0.3 * s, 0.95, 0, 0.9]), A(0.45), A(0.3)
        P["blink"] = A(blinks(t, [17, 49], n))
        return P
    return dict(fn=fn, n=n, loop=True, seat=C.SEAT + 0.03)


def thumb(rig, n=48):
    """Thumb up."""
    a = relaxed(smile=0.6)
    b = relaxed(pos=(0.010, 0, -0.018), rot=(0, 4, 0), chest=(-4, 5, -2), head=(-1, -4, -7), smile=1.3, jaw=5, brow=1.0, clav_r=(6, 6))
    w = copy(b, pos=(0, 0.008, -0.030), chest=(1, -5, 0), head=(4, 2, 0), smile=1.0)
    reach(b, "r", (0.085, -0.330, 0.075), pole=(0.85, 0.3, -0.6))
    reach(w, "r", (0.120, -0.150, -0.060), pole=(0.85, 0.5, -0.5))
    for q in (b, w):
        q["hand_r"], q["aim_r"], q["fist_r"], q["thumb_r"] = A([6, 14, 0.0]), A([1.0, 0, 0, 0.8]), A(1.0), A(-0.55)
    c = copy(b, pos=(0.010, 0, -0.030), head=(5, -4, -6))
    ks = [(0, a), (6, w), (11, b), (16, c), (20, b), (25, c), (29, b), (36, b), (n - 1, a)]

    def fn(t):
        P = keys(t, ks, loop=False)
        P["blink"] = A(blinks(t, [22], n))
        return P
    return dict(fn=fn, n=n, loop=False)


def come(rig, n=62):
    """'Come!': reaches out and swings his whole arm to him, three times."""
    a = relaxed(smile=0.6)
    o = step(rig, relaxed(pos=(0, -0.030, -0.012), rot=(5, 9, 0), chest=(2, 9, 0), head=(-8, -13, 0), smile=1.1, jaw=9, brow=1.2, clav_r=(10, 8)), 0.06, "l")
    i = copy(o, pos=(0, 0.018, -0.020), rot=(-2, -7, 0), chest=(-4, -9, 0), head=(-3, 10, 6), jaw=5)
    o["arm_r"], o["hand_r"], o["fist_r"], o["spread_r"] = A([84, 24, -16, 10.0]), A([-22, 0, -50.0]), A(0.03), A(0.5)
    i["arm_r"], i["hand_r"], i["fist_r"], i["spread_r"] = A([62, 34, -30, 122.0]), A([44, 0, -50.0]), A(0.42), A(0.1)
    ks = [(0, a), (8, o), (15, i), (22, o), (29, i), (36, o), (44, i), (n - 1, a)]

    def fn(t):
        P = keys(t, ks, loop=False)
        P["blink"] = A(blinks(t, [32], n))
        return P
    return dict(fn=fn, n=n, loop=False)


def laugh(rig, n=84):
    """Laughs so hard that he has to hold his belly: doubles up, throws his head back, wipes nothing, hurts nowhere."""
    a = relaxed(smile=0.9)
    b = relaxed(pos=(0, 0.045, -0.050), rot=(20, 0, 0), spine=(9, 0, 0), chest=(7, 0, 0), neck=(-3, 0, 0), head=(-8, 0, 0), smile=1.5, jaw=17, brow=0.9, knee_b=14)
    c = relaxed(pos=(0, -0.018, -0.014), rot=(-6, 0, 0), spine=(-5, 0, 0), chest=(-7, 0, 0), neck=(-4, 0, 0), head=(-15, 0, 5), smile=1.5, jaw=20, brow=1.3)
    for q, y, z in ((b, -0.175, -0.150), (c, -0.170, -0.165)):
        reach(q, "l", (0.022, y, z), pole=(0.9, 0.35, -0.3))
        reach(q, "r", (0.035, y - 0.022, z + 0.045), pole=(0.9, 0.35, -0.3))
        for e, s in SIDES:
            q["hand_" + e], q["aim_" + e], q["fist_" + e] = A([16, 0, 0.0]), A([-0.25 * s, 0.95, 0, 0.9]), A(0.25)
            q["foot_" + e], q["frot_" + e] = A([s * 0.022, 0, 0]), A([0, s * 10, 0.0])
    ks = [(0, a), (9, c), (20, c), (31, b), (47, b), (58, c), (68, c), (n - 1, a)]

    def fn(t):
        P = keys(t, ks, loop=False)
        u = ease(t, 4, 10) * (1 - ease(t, 66, 78))
        j = abs(math.sin(math.pi * t / 5.0))                               # ha ha ha
        P["chest"] = P["chest"] + A([3.6 * j * u, 0, 0])
        P["head"] = P["head"] - A([2.6 * j * u, 0, 0])
        P["pos"] = P["pos"] + A([0, 0, 0.007 * j * u])
        P["jaw"] = P["jaw"] - A(6.0 * j * u)
        for e in "lr":
            P["clav_" + e] = P["clav_" + e] + A([7 * j * u, 0])
        P["blink"] = A(max(0.80 * ease(t, 7, 12) * (1 - ease(t, 60, 72)), 0))
        return P
    return dict(fn=fn, n=n, loop=False)


def peep(rig, n=90):
    """Hands over his eyes, counting; between two counts he spreads his fingers a moment to see."""
    def fn(t):
        p = t / n
        q = (3 * p) % 1.0
        nod = math.exp(-((q - 0.2) / 0.11) ** 2)
        P = relaxed(smile=0.9, jaw=9 * nod, pos=(0.014 * s1(p), 0.004, -0.012 - 0.006 * nod), rot=(3, 0, -1.6 * s1(p)), chest=(3, 0, 1.5 * s1(p)), neck=(4, 0, 0), head=(9 + 5 * nod, 0, 2 * s1(p)), clav_b=(8, 8))
        for e, s in SIDES:
            P["foot_" + e], P["frot_" + e] = A([s * 0.008, 0, 0]), A([0, s * 5, 0.0])
            reach(P, e, (0.074, -0.178, 0.012), pole=(0.95, -0.1, -0.55), frame=2)
            P["hand_" + e], P["aim_" + e], P["fist_" + e], P["thumb_" + e] = A([8, 22, 0.0]), A([-0.18 * s, 1.0, 0.0, 0.9]), A(0.10), A(0.1)
        P["blink"] = A(1.0)
        return P
    return dict(fn=fn, n=n, loop=True)


def sneak(rig, n=44):
    """On tiptoe, bent over, hands up before his chest. A gait: 44 rows for two steps."""
    def fn(t):
        p = t / n
        P = crouch(pos=(0.016 * s1(p, 0.25), 0.034, -0.105 + 0.010 * s1(2 * p, 0.1)), rot=(17, 4 * s1(p), 2 * s1(p)), spine=(9, -3 * s1(p), 0), chest=(4, -4 * s1(p), 0), neck=(-8, 0, 0), head=(-15, 15 * s1(p, 0.1), 0), smile=0.9, brow=1.1, jaw=0, clav_b=(12, 5))
        for e, s in SIDES:
            q = (p + (0 if s > 0 else 0.5)) % 1.0
            if q < 0.60:                                                    # on the ground: from ahead to behind
                u = q / 0.60
                f, r, tt = planted(rig, 0.150 * (2 * u - 1), 16 + 20 * u ** 3)
                P["foot_" + e], P["frot_" + e], P["toe_" + e] = A(f), A(r, float), A(tt, float)
            else:
                u = sm((q - 0.60) / 0.40)
                f0, r0, t0 = planted(rig, 0.150, 36)
                f1, r1, t1 = planted(rig, -0.150, 16)
                up = math.sin(math.pi * (q - 0.60) / 0.40)
                P["foot_" + e] = A(f0) * (1 - u) + A(f1) * u + [0, 0, 0.105 * up ** 1.2]
                P["frot_" + e], P["toe_" + e] = A(r0) * (1 - u) + A(r1) * u, A(t0 * (1 - u) + t1 * u)
            P["foot_" + e] = P["foot_" + e] + [s * 0.004, 0, 0]
            reach(P, e, (0.112, -0.205 - 0.028 * s * s1(p), 0.030 + 0.016 * s * s1(p, 0.2)), pole=(0.85, 0.45, -0.7))
            P["hand_" + e], P["fist_" + e], P["thumb_" + e], P["aim_" + e] = A([30, 0, 70.0]), A(0.34), A(0.1), A([0, -0.4, -0.9, 0.6])
        P["blink"] = A(blinks(t, [30], n))
        return P
    return dict(fn=fn, n=n, loop=True, speed=0.300 / (0.60 * n / 30.0) * rig.reach)


def tag(rig, n=26):
    """'You're it!': a lunge and a tap with his right hand, at row 9."""
    a = relaxed(smile=0.8)
    b = relaxed(pos=(0, 0.020, -0.030), rot=(4, -8, 0), chest=(0, -10, 0), head=(-4, 12, 0), arm_r=(20, 26, 0, 84), smile=1.0, jaw=5, brow=0.8, fist_r=0.1)
    c = step(rig, relaxed(pos=(0, -0.080, -0.030), rot=(12, 11, 0), spine=(3, 5, 0), chest=(2, 11, 0), head=(-14, -13, 0), smile=1.35, jaw=14, brow=1.2, clav_r=(6, 14), arm_l=(-28, 30, 0, 44)), 0.13, "l", heel=36)
    reach(c, "r", (0.040, -0.420, 0.020), pole=(0.8, 0.2, -0.7))
    c["hand_r"], c["aim_r"], c["fist_r"], c["spread_r"], c["thumb_r"] = A([-20, 0, 0.0]), A([0, -0.8, -0.5, 1.0]), A(0.04), A(0.4), A(0.0)
    d = copy(c, pos=(0, -0.010, -0.020), rot=(2, 2, 0), chest=(-3, 2, 0), head=(-6, 0, 0))
    reach(d, "r", (0.110, -0.230, 0.030), pole=(0.85, 0.4, -0.7))
    d["aim_r"] = A([0.7, -0.35, -0.45, 0.7])
    for e, s in SIDES:
        d["foot_" + e], d["frot_" + e], d["toe_" + e] = b["foot_" + e], b["frot_" + e], b["toe_" + e]
    ks = [(0, a), (4, b), (9, c), (11, c), (17, d), (n - 1, a)]
    return dict(fn=lambda t: keys(t, ks, loop=False), n=n, loop=False)


def scoop(rig, n=62):
    """Down on his haunches, both hands through the snow, up again, and he presses it into a ball. The ball is round at row 50."""
    a = relaxed(smile=0.7)
    b = crouch(pos=(0, 0.075, -0.262), rot=(40, 0, 0), spine=(16, 0, 0), chest=(10, 0, 0), neck=(-6, 0, 0), head=(-10, 0, 0), smile=0.9, brow=0.5, clav_b=(0, 14))
    c = copy(b)
    d = relaxed(pos=(0, 0.010, -0.022), chest=(3, 0, 0), neck=(6, 0, 0), head=(13, 0, 0), smile=1.1, brow=0.4)
    for e, s in SIDES:
        f, r, tt = planted(rig, 0.02 if s > 0 else -0.05, 30 if s > 0 else 6)
        for q in (b, c):
            q["foot_" + e], q["frot_" + e], q["toe_" + e] = A(f) + [s * 0.030, 0, 0], A([r[0], s * 14, 0.0]), A(tt, float)
            q["knee_" + e] = A(20.0)
        reach(b, e, (0.150, -0.330, 0.085), pole=(0.8, 0.5, -0.1), frame=1)
        reach(c, e, (0.046, -0.300, 0.085), pole=(0.8, 0.5, -0.1), frame=1)
        reach(d, e, (0.046, -0.215, -0.040), pole=(0.9, 0.3, -0.5))
        for q in (b, c):
            q["hand_" + e], q["aim_" + e], q["fist_" + e] = A([18, 0, 0.0]), A([-0.9 * s, 0.2, 0.2, 1.0]), A(0.28)
        d["hand_" + e], d["aim_" + e], d["fist_" + e] = A([6, 0, 0.0]), A([-1.0 * s, 0, 0.0, 1.0]), A(0.36)
    ks = [(0, a), (12, b), (15, b), (21, c), (24, c), (38, d), (50, d), (n - 1, copy(d, chest=(0, 0, 0), neck=(2, 0, 0), head=(2, 0, 0)))]

    def fn(t):
        P = keys(t, ks, loop=False)
        u = ease(t, 37, 40) * (1 - ease(t, 49, 53))                         # presses and turns it, three times
        q = math.sin(2 * math.pi * (t - 36) / 5.0)
        for e, s in SIDES:
            P["to_" + e] = P["to_" + e] + A([0, 0.012 * q * s * u, 0.014 * math.cos(2 * math.pi * (t - 36) / 5.0) * s * u])
        P["blink"] = A(blinks(t, [29], n))
        return P
    return dict(fn=fn, n=n, loop=False)


HERO = [("five", five), ("hug", hug), ("duet", duet), ("selfie", selfie), ("toss", toss), ("catch", catch), ("shove", shove), ("carry", carry), ("cling", cling), ("thumb", thumb), ("come", come), ("laugh", laugh), ("peep", peep), ("sneak", sneak),
        ("tag", tag), ("scoop", scoop)]
