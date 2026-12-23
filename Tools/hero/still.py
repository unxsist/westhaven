"""What he does while nobody asks him anything, on top of the few in more.py: many small different ones, so that he is never twice the same
in a picture. Rocking with his hands behind his back, swinging his arms, scratching his head, peering with a hand over his eyes, down on his
haunches to look at something small, shivering, a hand out for rain or snow, being an aeroplane, kicking a stone, playing a guitar that is
not there. At the end of EClip (IslandAlive.cpp says when which one comes)."""
import math

import numpy as np

import clips as C
from clips import blinks, crouch, planted, relaxed, s1, sm
from duo import copy, ease
from more import A, reach, sway
from rig import SIDES, keys, pose


def heels(rig, n=120):
    """Hands behind his back, rocking from his heels to his toes, looking about for something nice."""
    def fn(t):
        p = t / n
        r = s1(3 * p) * sm((0.5 - abs(p - 0.5)) / 0.10)
        P = relaxed(smile=0.7, brow=0.4, spine=(-2, 0, 0), chest=(-5, 0, 0), clav_b=(-2, -12))
        up = max(r, 0)
        for e, s in SIDES:
            f, q, tt = planted(rig, 0.0, 21 * up if up > 0 else 11 * r)
            P["foot_" + e], P["frot_" + e], P["toe_" + e] = A(f) + [s * 0.004, 0, 0], A([q[0], s * 6, 0]), A(tt)
            P["arm_" + e] = A([-34 - 2 * r, 9, 30, 38], float)
            P["hand_" + e], P["fist_" + e] = A([10, 0, 30.0]), A(0.45)
        P["pos"] = P["pos"] + A([0, 0.011 * r, 0.020 * up])
        P["rot"] = P["rot"] + A([2.2 * r, 0, 0])
        P["head"] = P["head"] + A([-6 - 3 * r, 24 * s1(p, 0.05), 4 * s1(p, 0.3)])
        P["gaze"] = A([10 * s1(p, 0.08), 3.0])
        P["blink"] = A(blinks(t, [22, 81], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def arms(rig, n=90):
    """Swings his arms to and fro and past his sides, a little bend in the knees each time: waiting is boring."""
    def fn(t):
        p = t / n
        k = sm((0.5 - abs(p - 0.5)) / 0.12)
        q = s1(3 * p) * k
        P = relaxed(smile=0.6, jaw=2, chest=(-2 + 3 * q, 7 * q, 0), spine=(0, 4 * q, 0), head=(-3, -8 * q + 10 * s1(p) * k, 3 * s1(p, 0.2)), pos=(0, 0, -0.012 - 0.008 * abs(s1(3 * p, 0.25)) * k), knee_b=10)
        sway(P, p, 1, 0.4)
        for e, s in SIDES:
            a = q * s
            P["arm_" + e] = A([6 + 46 * a, 16 + 5 * abs(a), 10 - 16 * max(a, 0), 20 + 22 * max(a, 0)], float)
            P["hand_" + e], P["fist_" + e] = A([6 - 8 * a, 0, 22]), A(0.30)
        P["blink"] = A(blinks(t, [15, 62], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def scratch(rig, n=84):
    """How did that go again? Scratches the back of his head and looks up for the answer; then he knows."""
    a = relaxed()
    b = relaxed(pos=(0.012, 0, -0.008), rot=(0, 0, -3), chest=(-4, -5, 2), neck=(-2, 0, 3), head=(-10, 12, 9), smile=0.1, brow=0.9, jaw=1, clav_r=(16, -4), gaze=(10, 9))
    reach(b, "r", (0.088, 0.045, 0.150), pole=(0.95, -0.05, 0.5), frame=2)
    b["hand_r"], b["fist_r"], b["thumb_r"], b["spread_r"] = A([18, 0, 20.0]), A(0.32), A(0.2), A(0.3)
    c = relaxed(smile=1.2, brow=1.2, jaw=7, head=(-4, 0, 0), chest=(-5, 0, 0), arm_r=(42, 24, 0, 112))
    c["fist_r"], c["index_r"], c["thumb_r"] = A(0.9), A(1.0), A(0.7)
    c["hand_r"] = A([-6, 0, 60.0])
    ks = [(0, a), (14, b), (50, b), (62, c), (70, c), (n - 1, a)]

    def fn(t):
        P = keys(t, ks, loop=False)
        u = ease(t, 13, 18) * (1 - ease(t, 46, 52))
        P["to_r"] = P["to_r"] + A([0.010 * math.sin(t * 1.15) * u, 0, 0.018 * math.cos(t * 1.15) * u])
        P["head"] = P["head"] + A([0, -16 * ease(t, 28, 38) * (1 - ease(t, 48, 56)), 0])
        P["blink"] = A(blinks(t, [12, 40, 58], n))
        return P
    return dict(fn=fn, n=n, loop=False)


def peer(rig, n=110):
    """A hand over his eyes against the sun: what is that over there? From left to right, and up on his toes."""
    a = relaxed()
    b = relaxed(pos=(0, -0.014, -0.004), rot=(4, 0, 0), chest=(-3, 0, 0), neck=(6, 0, 0), head=(-4, 0, 0), smile=0.4, brow=-0.2, clav_l=(14, 4), arm_r=(10, 20, 0, 34))
    reach(b, "l", (0.070, -0.176, 0.176), pole=(0.95, 0.1, 0.2), frame=2)
    b["hand_l"], b["fist_l"], b["thumb_l"], b["aim_l"] = A([8, 0, 0.0]), A(0.05), A(0.05), A([-0.2, -0.2, -0.95, 0.9])
    ks = [(0, a), (12, b), (n - 14, b), (n - 1, a)]

    def fn(t):
        P = keys(t, ks, loop=False)
        u = ease(t, 10, 20) * (1 - ease(t, n - 22, n - 12))
        w = math.sin(2 * math.pi * (t - 14) / 74.0) * u
        up = ease(t, 58, 66) * (1 - ease(t, 82, 90))
        P["rot"] = P["rot"] + A([0, 12 * w, 0])
        P["chest"] = P["chest"] + A([0, 13 * w, 0])
        P["head"] = P["head"] + A([0, 22 * w, 0])
        for e, s in SIDES:
            f, q, tt = planted(rig, 0.0, 20 * up)
            P["foot_" + e], P["frot_" + e], P["toe_" + e] = A(f) + [s * 0.010, 0, 0], A([q[0], s * 8, 0]), A(tt)
        P["pos"] = P["pos"] + A([0, 0, 0.019 * up])
        P["blink"] = A(blinks(t, [16, 57, 95], n))
        return P
    return dict(fn=fn, n=n, loop=False)


def squat(rig, n=140):
    """Something small on the ground: down on his haunches, a finger that dares to touch it, and up again."""
    a = relaxed(smile=0.6)
    b = crouch(pos=(0, 0.075, -0.262), rot=(30, 0, 0), spine=(14, 0, 0), chest=(8, 0, 0), neck=(2, 0, 0), head=(4, 6, 0), smile=0.7, brow=0.9, clav_b=(0, 10))
    for e, s in SIDES:
        f, r, tt = planted(rig, 0.02 if s > 0 else -0.05, 30 if s > 0 else 6)
        b["foot_" + e], b["frot_" + e], b["toe_" + e], b["knee_" + e] = A(f) + [s * 0.030, 0, 0], A([r[0], s * 16, 0.0]), A(tt, float), A(22.0)
    b["arm_l"] = A([44, 18, 0, 62.0])
    b["fist_l"] = A(0.4)
    c = copy(b, head=(6, -6, 4), smile=1.1, brow=1.2, jaw=5)
    reach(c, "r", (0.050, -0.330, 0.120), pole=(0.9, 0.4, 0.1), frame=1)
    for q in (b, c):
        q["fist_r"], q["index_r"], q["thumb_r"], q["hand_r"] = A(0.92), A(1.0), A(0.8), A([10, 0, 0.0])
    b["arm_r"] = A([52, 20, 0, 70.0])
    ks = [(0, a), (18, b), (34, b), (46, c), (92, c), (106, b), (126, a), (n - 1, a)]

    def fn(t):
        P = keys(t, ks, loop=False)
        u = ease(t, 46, 50) * (1 - ease(t, 88, 92))
        P["to_r"] = P["to_r"] + A([0.026 * math.sin(t * 0.26) * u, -0.014 * math.sin(t * 0.52) * u, 0.016 * abs(math.sin(t * 0.40)) * u])
        P["head"] = P["head"] + A([0, 5 * math.sin(t * 0.13), 5 * math.sin(t * 0.09)])
        P["blink"] = A(blinks(t, [20, 58, 100], n))
        return P
    return dict(fn=fn, n=n, loop=False)


def shiver(rig, n=96):
    """Brrr: shoulders up, rubbing his arms, from one foot to the other."""
    def fn(t):
        p = t / n
        k = sm((0.5 - abs(p - 0.5)) / 0.10)
        q = s1(4 * p)
        j = math.sin(t * 2.3) * 0.5 * k
        P = relaxed(smile=0.1, jaw=2.5 + 2.0 * math.sin(t * 2.3) * k, brow=0.6, rot=(5 * k, 0, 2.4 * q * k), spine=(5 * k, 0, 0), chest=(6 * k, j, 0), neck=(4 * k, 0, 0), head=(-6 * k, 10 * s1(p), j), pos=(0.012 * q * k, 0, -0.020 * k), clav_b=(16 * k, 8 * k), knee_b=12)
        r = 0.030 * math.sin(2 * math.pi * t / 13.0)
        for e, s in SIDES:
            rest = P["arm_" + e].copy()
            reach(P, e, (-0.085, -0.150 - (0.026 if s > 0 else 0.0), 0.045 - (0.045 if s < 0 else 0.0) + r * s), pole=(0.75, 0.25, -0.95))
            P["ik_" + e] = A(float(k))
            P["arm_" + e] = rest
            P["hand_" + e], P["fist_" + e], P["thumb_" + e] = A([6, 0, 10.0]), A(0.30), A(0.1)
            P["aim_" + e] = A([-0.3 * s, 0.95, 0, 0.8 * k])
            up = max(q * s, 0) ** 2 * k
            f, a, tt = planted(rig, 0.0, 26 * up)
            P["foot_" + e], P["frot_" + e], P["toe_" + e] = A(f) + [s * -0.004, 0, 0.010 * up], A([a[0], s * 3, 0]), A(tt)
        P["blink"] = A(blinks(t, [30, 52, 77], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def drops(rig, n=104):
    """A hand out, palm up, and his face to the sky: it rains! It snows!"""
    a = relaxed()
    b = relaxed(pos=(0, 0.010, -0.004), rot=(-3, 0, 0), spine=(-2, 0, 0), chest=(-7, -4, 0), neck=(-6, 0, 0), head=(-20, 6, 4), smile=1.1, brow=1.2, jaw=10, clav_r=(4, 10))
    reach(b, "r", (0.085, -0.330, 0.035), pole=(0.85, 0.45, -0.6))
    b["hand_r"], b["fist_r"], b["spread_r"], b["thumb_r"], b["aim_r"] = A([-14, 0, 0.0]), A(0.12), A(0.35), A(0.0), A([0, -0.1, 1.0, 1.0])
    c = copy(b, head=(9, -12, 0), neck=(7, 0, 0), chest=(1, -5, 0), smile=1.3, jaw=5)
    reach(c, "r", (0.060, -0.290, 0.020), pole=(0.85, 0.45, -0.6))
    ks = [(0, a), (15, b), (46, b), (57, c), (76, c), (88, copy(a, smile=1.2, jaw=6)), (n - 1, a)]

    def fn(t):
        P = keys(t, ks, loop=False)
        u = ease(t, 16, 24) * (1 - ease(t, 42, 50))
        P["head"] = P["head"] + A([0, 10 * math.sin(t * 0.17) * u, 0])
        P["blink"] = A(max(blinks(t, [10, 30, 34, 60], n), 0.45 * u))                  # drops in his face
        return P
    return dict(fn=fn, n=n, loop=False)


def plane(rig, n=100):
    """Arms wide: he is an aeroplane, and leans into the bend."""
    a = relaxed(smile=1.0)

    def fn(t):
        p = t / n
        k = ease(t, 0, 14) * (1 - ease(t, n - 14, n - 1))
        w = math.sin(2 * math.pi * (t - 10) / 40.0) * ease(t, 10, 22) * (1 - ease(t, n - 24, n - 12))
        P = keys(0, [(0, a), (1, a)], loop=False)
        P["pos"] = P["pos"] + A([0.018 * w, 0, -0.030 * k - 0.016 * abs(w)])
        P["rot"] = P["rot"] + A([8 * k, 9 * w, -9 * w])
        P["spine"] = P["spine"] + A([3 * k, 4 * w, -8 * w])
        P["chest"] = P["chest"] + A([-6 * k, 5 * w, -9 * w])
        P["head"] = P["head"] + A([-8 * k, 6 * w, 14 * w])
        P["smile"], P["jaw"], P["brow"] = A(1.0 + 0.3 * k), A(8.0 * k * (0.6 + 0.4 * abs(math.sin(t * 0.9)))), A(0.9 * k)
        for e, s in SIDES:
            P["arm_" + e] = P["arm_" + e] * (1 - k) + A([4.0, 86.0, 0, 6.0]) * k
            P["hand_" + e] = P["hand_" + e] * (1 - k)
            P["aim_" + e] = A([0, -0.1, -1.0, 0.7 * k])
            P["fist_" + e], P["spread_" + e] = A(0.26 * (1 - k) + 0.02 * k), A(0.25 * k)
            P["foot_" + e] = P["foot_" + e] + A([s * 0.030 * k, 0, 0])
            P["knee_" + e] = A(10 + 8 * k)
        P["blink"] = A(blinks(t, [30, 71], n))
        return P
    return dict(fn=fn, n=n, loop=False)


def stone(rig, n=70):
    """A little stone before his foot: he looks down, and kicks it away with the side of his shoe."""
    a = relaxed()
    b = relaxed(neck=(9, 0, 0), head=(17, -4, 0), smile=0.3, chest=(3, 0, 0))
    w = copy(b, pos=(0.030, -0.006, -0.014), rot=(3, -8, 0), arm_l=(20, 20, 0, 26), arm_r=(-18, 20, 0, 24))
    f, r, tt = planted(rig, 0.10, 30)
    w["foot_r"], w["frot_r"], w["toe_r"] = A(f) + [0, 0, 0.022], A([26, -8, 0], float), A(8.0)
    h = copy(b, pos=(0.032, 0.012, -0.010), rot=(-4, 12, 0), chest=(-2, -8, 0), neck=(4, 0, 0), head=(4, -4, 0), arm_l=(-20, 22, 0, 24), arm_r=(24, 24, 0, 28), smile=0.9, brow=0.8)
    h["foot_r"], h["frot_r"], h["toe_r"] = A([-0.010, -0.160, 0.050]), A([-16, -14, 0], float), A(0.0)
    e = copy(a, neck=(0, 0, 0), head=(-2, -14, 0), smile=0.9)
    ks = [(0, a), (12, b), (22, b), (30, w), (36, h), (41, h), (50, e), (60, e), (n - 1, a)]

    def fn(t):
        P = keys(t, ks, loop=False)
        P["blink"] = A(blinks(t, [8, 46], n))
        return P
    return dict(fn=fn, n=n, loop=False)


def guitar(rig, n=120):
    """A guitar that is not there, and his whole body plays along."""
    def fn(t):
        p = t / n
        k = ease(t, 0, 12) * (1 - ease(t, n - 14, n - 1))
        b = 2 * math.pi * t / 15.0                                               # a beat every half second
        d = abs(math.sin(b / 2))
        w = math.sin(b / 4)
        P = relaxed(smile=1.0 + 0.4 * k, jaw=3 + 9 * k * d, brow=0.9 * k, pos=(0.016 * w * k, 0.012 * k, -0.046 * k - 0.016 * d * k), rot=(-5 * k, -10 * k, 4 * w * k), spine=(-3 * k, 0, 3 * w * k), chest=(-6 * k + 3 * d * k, -4 * k, 0),
                    neck=(3 * k, 0, 0), head=(2 * k - 12 * k * d, 8 * k, 8 * w * k), clav_b=(2, 6 * k), knee_b=10 + 12 * k)
        for e, s in SIDES:
            rest = P["arm_" + e].copy()
            if s > 0:                                                               # the neck of it: his left hand slides up and down
                reach(P, e, (0.215, -0.185 + 0.02 * math.sin(b / 8), 0.055 + 0.030 * math.sin(b / 8)), pole=(0.9, 0.35, -0.8))
                P["hand_" + e], P["fist_" + e], P["thumb_" + e], P["aim_" + e] = A([0, 0, 0.0]), A(0.55 + 0.2 * math.sin(b)), A(0.5), A([-0.5, 0.75, 0.4, 0.7 * k])
            else:                                                                   # and the strings, at his belly
                reach(P, e, (0.030, -0.205, -0.135 + 0.055 * math.sin(b)), pole=(0.95, 0.35, -0.3))
                P["hand_" + e], P["fist_" + e], P["thumb_" + e], P["aim_" + e] = A([12 * math.sin(b), 0, 0.0]), A(0.62), A(0.65), A([0, 0.95, 0.1, 0.6 * k])
            P["ik_" + e] = A(float(k))
            P["arm_" + e] = rest
            f, q, tt = planted(rig, -0.050 * k if s > 0 else 0.045 * k, (18 * d * k) if s > 0 else 0)
            P["foot_" + e], P["frot_" + e], P["toe_" + e] = A(f) + [s * 0.040 * k, 0, 0], A([q[0], s * 14, 0], float), A(tt, float)
        P["blink"] = A(max(blinks(t, [10, 108], n), sm(math.sin(2 * math.pi * p) * 2 - 0.6) * k))
        return P
    return dict(fn=fn, n=n, loop=False)


HERO = [("heels", heels), ("arms", arms), ("scratch", scratch), ("peer", peer), ("squat", squat), ("shiver", shiver), ("drops", drops), ("plane", plane), ("stone", stone), ("guitar", guitar)]
