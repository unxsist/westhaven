"""The movements of football, for the children of the two teams: poses on the skeleton of Tools/hero, 30 a second.

Figures stand on their pivot and look at -Y. The match itself (IslandVoetbal.cpp) moves them over the pitch, lifts them (hop) and lays a
goalkeeper over (tilt): a dive is made standing up here, stretched out, and turned by the game."""
import math

import numpy as np

import clips as C
import more
from clips import blinks, c1, planted, relaxed, s1
from geo import sm
from more import reach
from rig import SIDES, keys, pose

A = np.array


def feet(rig, P, l=(0, 0, 0), r=(0, 0, 0), pl=0.0, pr=0.0):
    """Both feet: from where they stand to the side, back and up, and how far the heel is up."""
    for e, q, a in (("l", l, pl), ("r", r, pr)):
        f, rr, tt = planted(rig, 0.0, a)
        P["foot_" + e], P["frot_" + e], P["toe_" + e] = A(f) + A(q, float), A(rr, float), A(tt)
    return P


def ready(**kw):
    """On his toes: knees bent, arms loose, eyes on the ball."""
    b = dict(pos=(0, 0.016, -0.050), rot=(9, 0, 0), spine=(4, 0, 0), chest=(2, 0, 0), neck=(-5, 0, 0), head=(-7, 0, 0), arm_b=(10, 26, 6, 46), hand_b=(4, 0, 20), fist_b=0.35, smile=0.5, brow=0.35, knee_b=12, foot_b=(0.045, 0, 0))
    b.update(kw)
    return pose(**b)


def stand(rig, n=120):
    """Waiting for it: his weight from one foot to the other, a look left and right."""
    def fn(t):
        p = t / n
        a, b = s1(p * 2), s1(p * 4, 0.1)
        P = ready(pos=(0.030 * a, 0.012, -0.034 - 0.008 * b), rot=(7, 0, -3.0 * a), spine=(3, 0, 2.4 * a), chest=(1, 3 * s1(p), 2.0 * a), head=(-6, 15 * math.tanh(2 * s1(p, 0.1)), 0))
        for e, s in SIDES:
            up = max(-s * a - 0.55, 0) * 2.0
            f, r, tt = planted(rig, 0.0, 15 * up)
            P["foot_" + e], P["frot_" + e], P["toe_" + e] = A(f) + [s * 0.045, 0, 0], A(r, float), A(tt)
            P["arm_" + e] = P["arm_" + e] + [4 * b, 3 * a * s, 0, 5 * b]
        P["blink"] = A(blinks(t, [22, 71, 104], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def passing(rig, n=14):
    """With the inside of his right foot: it leaves at frame 4."""
    a = pose(pos=(0.030, -0.010, -0.036), rot=(6, -16, 3), chest=(3, 12, 0), head=(12, 8, 0), arm_l=(34, 38, 0, 24), arm_r=(-20, 36, 0, 24), smile=0.6)
    feet(rig, a, (0, -0.050, 0), (-0.010, 0.170, 0.080))
    a["frot_r"] = A([18.0, 34, 0])
    b = pose(pos=(0.032, -0.052, -0.026), rot=(3, 6, 3), chest=(4, -10, 0), head=(10, 2, 0), arm_l=(-10, 42, 0, 20), arm_r=(30, 38, 0, 24), smile=0.8, jaw=3)
    feet(rig, b, (0, -0.050, 0), (0.020, -0.210, 0.060))
    b["frot_r"] = A([2.0, 48, 0])
    e = {k: v.copy() for k, v in b.items()}
    e["foot_r"] = A([0.030, -0.290, 0.120])
    ks = [(0, ready()), (2, a), (4, b), (7, e), (n - 1, ready(smile=0.8))]
    return dict(fn=lambda t: keys(t, ks, loop=False), n=n, loop=False)


def shooting(rig, n=22):
    """Everything he has: a long step, the leg right through, and he comes off the ground. It leaves at frame 5."""
    a = pose(pos=(0.030, -0.010, -0.050), rot=(14, -24, 5), spine=(2, 10, 0), chest=(2, 18, 0), head=(10, 8, 0), arm_l=(64, 52, 0, 18), arm_r=(-44, 44, 0, 22), smile=0.5, brow=0.6, jaw=3)
    feet(rig, a, (0, -0.090, 0), (0.010, 0.300, 0.290))
    a["frot_r"] = A([92.0, 0, 0])
    b = pose(pos=(0.034, -0.090, -0.020), rot=(-7, 14, 5), spine=(8, -8, 0), chest=(10, -16, 0), head=(12, 2, 0), arm_l=(-28, 56, 0, 18), arm_r=(56, 46, 0, 22), smile=0.9, jaw=10, brow=0.9)
    feet(rig, b, (0, -0.090, 0), (0.0, -0.330, 0.110), pl=8)
    b["frot_r"] = A([34.0, 0, 0])
    c = {k: v.copy() for k, v in b.items()}
    c["pos"], c["rot"], c["foot_r"], c["frot_r"] = A([0.026, -0.110, 0.050]), A([-16.0, 24, 4]), A([-0.060, -0.470, 0.480]), A([-34.0, 0, 0])
    feet_l = planted(rig, 0.0, 42)
    c["foot_l"], c["frot_l"], c["toe_l"] = A(feet_l[0]) + [0, -0.080, 0.035], A(feet_l[1], float), A(feet_l[2])
    d = pose(pos=(0.0, -0.060, -0.045), rot=(6, 6, 0), chest=(2, -6, 0), arm_b=(20, 44, 0, 30), smile=1.0, jaw=6, brow=0.9)
    feet(rig, d, (0.01, -0.020, 0), (-0.01, -0.110, 0.0))
    ks = [(0, ready()), (2.5, a), (5, b), (9, c), (15, d), (n - 1, ready(smile=1.0, brow=0.8))]
    return dict(fn=lambda t: keys(t, ks, loop=False), n=n, loop=False)


def heading(rig, n=20):
    """Up, bent like a bow, and his forehead through it at frame 7. The game lifts him."""
    low = C.crouch(pos=(0, 0.010, -0.100), arm_b=(-30, 30, 0, 40))
    bow = pose(legfk=1, pos=(0, 0.0, 0.02), rot=(-10, 0, 0), spine=(-12, 0, 0), chest=(-14, 0, 0), neck=(-14, 0, 0), head=(-16, 0, 0), arm_b=(50, 72, 0, 50), clav_b=(10, 0), leg_b=(-14, 8, 0, 72, 36), smile=0.3, brow=1.0)
    hit = pose(legfk=1, pos=(0, -0.02, 0.02), rot=(12, 0, 0), spine=(14, 0, 0), chest=(14, 0, 0), neck=(18, 0, 0), head=(20, 0, 0), arm_b=(-26, 52, 0, 70), leg_b=(26, 8, 0, 42, 24), smile=0.6, brow=0.2, blink=0.7)
    down = C.crouch(pos=(0, 0.010, -0.090), arm_b=(16, 44, 0, 36), smile=0.9)
    ks = [(0, low), (4, bow), (7, hit), (10, hit), (15, down), (n - 1, ready(smile=0.9))]
    return dict(fn=lambda t: keys(t, ks, loop=False), n=n, loop=False)


def overhead(rig, n=48):
    """The kick of kicks: backwards, high in the air, over his own head. The foot meets it at frame 9; he lands on his back, lies there laughing and jumps up."""
    low = C.crouch(pos=(0, 0.030, -0.120), rot=(-8, 0, 0), arm_b=(-34, 34, 0, 30))
    go = pose(legfk=1, pos=(0, 0.10, 0.060), rot=(-50, 0, 0), spine=(6, 0, 0), chest=(6, 0, 0), neck=(14, 0, 0), head=(16, 0, 0), arm_b=(40, 78, 0, 20), leg_l=(96, 6, 0, 46, 10), leg_r=(10, 6, 0, 60, 30), smile=0.6, brow=1.0, jaw=6)
    hit = pose(legfk=1, pos=(0, 0.16, 0.115), rot=(-104, 0, 0), spine=(8, 0, 0), chest=(8, 0, 0), neck=(16, 0, 0), head=(18, 0, 0), arm_b=(-6, 84, 0, 12), leg_l=(24, 8, 0, 74, 20), leg_r=(112, 2, 0, 4, 26), smile=0.9, brow=1.2, jaw=14)
    air = pose(legfk=1, pos=(0, 0.18, -0.10), rot=(-100, 0, 0), spine=(10, 0, 0), chest=(8, 0, 0), neck=(18, 0, 0), head=(16, 0, 0), arm_b=(-20, 72, 0, 10), leg_l=(50, 8, 0, 60, 14), leg_r=(78, 6, 0, 24, 16), smile=0.9, jaw=12, brow=1.0)
    lie = pose(legfk=1, pos=(0, 0.20, -0.468), rot=(-88, 0, 0), spine=(4, 0, 0), chest=(2, 0, 0), neck=(16, 0, 0), head=(20, 0, 0), arm_b=(-8, 74, 0, 26), fist_b=0.1, leg_l=(38, 10, 0, 64, 4), leg_r=(30, 12, 0, 46, 8), smile=1.2, jaw=14, brow=0.9)
    lie2 = {k: v.copy() for k, v in lie.items()}
    lie2["head"], lie2["arm_l"], lie2["arm_r"] = A([24.0, 6, 0]), A([120.0, 30, 0, 20]), A([120.0, 30, 0, 20])
    sits = pose(legfk=1, pos=(0, 0.14, -0.450), rot=(-14, 0, 0), spine=(10, 0, 0), chest=(8, 0, 0), arm_b=(-30, 30, 0, 14), leg_b=(82, 10, 0, 104, 10), smile=1.1, jaw=8, brow=0.8)
    up = C.crouch(pos=(0, 0.030, -0.140), smile=1.1)
    ks = [(0, low), (4, go), (9, hit), (13, air), (18, lie), (25, lie2), (32, lie), (38, sits), (43, up), (n - 1, ready(smile=1.2, jaw=6))]
    return dict(fn=lambda t: keys(t, ks, loop=False), n=n, loop=False)


def sliding(rig, n=35):
    """Along the grass on his hip, one leg out."""
    s = pose(legfk=1, pos=(0.02, 0.08, -0.400), rot=(-46, 14, 16), spine=(12, 0, -8), chest=(12, 0, -8), neck=(12, 0, 0), head=(10, 0, 0), arm_l=(20, 74, 0, 20), arm_r=(-52, 40, 0, 10), leg_l=(66, 14, 0, 106, 10), leg_r=(66, 4, 0, 8, -10), smile=0.7, jaw=6, brow=0.8)
    s2 = {k: v.copy() for k, v in s.items()}
    s2["leg_r"], s2["head"] = A([58.0, 6, 0, 16, 0]), A([4.0, 8, 0])
    sit = pose(legfk=1, pos=(0, 0.10, -0.430), rot=(-12, 0, 0), spine=(10, 0, 0), chest=(6, 0, 0), arm_b=(-34, 30, 0, 14), leg_b=(80, 10, 0, 100, 8), smile=0.9, jaw=4)
    ks = [(0, ready(rot=(-6, 0, 0))), (4, s), (18, s2), (24, sit), (30, C.crouch(pos=(0, 0.020, -0.130))), (n - 1, ready())]
    return dict(fn=lambda t: keys(t, ks, loop=False), n=n, loop=False)


def diving(rig, n=14):
    """From his toes to a long stretch, both hands at the ball. (The game lays him over.)"""
    low = C.crouch(pos=(0, 0.004, -0.120), arm_b=(40, 50, 0, 50))
    far = pose(legfk=1, pos=(0, 0, 0.0), rot=(0, 0, 0), spine=(-5, 0, 0), chest=(-6, 0, 0), neck=(-6, 0, 0), head=(-10, 0, 0), arm_b=(168, 8, 0, 6), clav_b=(24, 6), hand_b=(-8, 0, 0), aim_b=(0, -1, 0, 0.6), fist_b=0.0, spread_b=0.9, leg_l=(-8, 4, 0, 10, 50), leg_r=(18, 6, 0, 46, 40), jaw=9, brow=1.2, smile=0.4)
    ks = [(0, ready(arm_b=(30, 46, 0, 60))), (3, low), (8, far), (n - 1, far)]
    return dict(fn=lambda t: keys(t, ks, loop=False), n=n, loop=False)


def lying(rig, n=60):
    """After the dive: he looks up from the grass. (Laid over by the game.)"""
    def fn(t):
        p = t / n
        P = pose(legfk=1, spine=(4, 0, 0), chest=(4, 0, 0), neck=(-2, 0, 0), head=(-10, 16 * s1(p), 0), arm_b=(140 + 4 * s1(p), 14, 0, 26), clav_b=(16, 0), fist_b=0.2, leg_l=(20, 4, 0, 40, 30), leg_r=(34, 8, 0, 66, 30), smile=0.6, jaw=4, brow=0.7)
        P["blink"] = A(blinks(t, [30], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def holding(rig, n=90):
    """The ball in both arms, against his chest."""
    def fn(t):
        p = t / n
        P = relaxed(pos=(0.012 * s1(p), 0.004, -0.012 + 0.003 * s1(3 * p)), rot=(1, 0, -1.6 * s1(p)), chest=(-4 - 1.0 * s1(3 * p), 0, 1.2 * s1(p)), head=(-2, 24 * math.tanh(2 * s1(p, 0.1)), 0), smile=0.9, brow=0.5, foot_b=(0.040, 0, 0))
        for e, s in SIDES:
            reach(P, e, (0.140, -0.290, 0.775 + 0.003 * s1(3 * p)), pole=(0.9, 0.35, -0.5), frame=1)
            P["hand_" + e], P["aim_" + e], P["fist_" + e], P["spread_" + e] = A([0, 0, 0]), A([-s * 0.9, -0.1, 0.1, 0.5]), A(0.18), A(0.5)
        P["blink"] = A(blinks(t, [33], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def throwing(rig, n=18):
    """Over his shoulder, far: gone at frame 6."""
    a = pose(pos=(0, 0.030, -0.040), rot=(-10, -26, 0), chest=(-6, -20, 0), head=(6, 30, 0), arm_r=(40, 118, 60, 92), arm_l=(84, 24, 0, 12), hand_r=(-20, 0, 0), smile=0.5, brow=0.6)
    feet(rig, a, (0.02, -0.120, 0.0), (0.0, 0.100, 0.0), pr=20)
    b = pose(pos=(0, -0.050, -0.040), rot=(14, 20, 0), chest=(12, 18, 0), head=(-8, -20, 0), arm_r=(128, 26, 0, 14), arm_l=(-20, 34, 0, 40), smile=0.9, jaw=8, brow=0.9)
    feet(rig, b, (0.02, -0.120, 0.0), (0.0, 0.100, 0.0), pr=44)
    c = {k: v.copy() for k, v in b.items()}
    c["arm_r"], c["rot"] = A([40.0, 14, 0, 20]), A([20.0, 26, 0])
    ks = [(0, ready()), (3, a), (6, b), (10, c), (n - 1, ready(smile=0.8))]
    return dict(fn=lambda t: keys(t, ks, loop=False), n=n, loop=False)


def hugging(rig, n=32):
    """In a ring with the others: arms over their shoulders, up and down together."""
    k = n / 2

    def fn(t):
        q = (t % k) / k
        h = max(math.sin(math.pi * np.clip((q - 0.20) / 0.56, 0, 1)), 0)
        dn = math.exp(-((q - 0.06) / 0.10) ** 2) + math.exp(-((q - 0.90) / 0.09) ** 2)
        P = pose(pos=(0.010 * s1(t / n), 0.010, 0.085 * h - 0.055 * dn), rot=(12 + 4 * dn, 0, 3 * s1(t / n)), spine=(5, 0, 0), chest=(2, 0, 0), neck=(-6, 0, 0), head=(-6 - 6 * h, 9 * s1(t / n), 0), arm_b=(30, 84, 0, 26), clav_b=(10, 6), hand_b=(4, 0, 0), fist_b=0.25,
                 smile=1.3, jaw=12 + 6 * h, brow=1.0, knee_b=10)
        for e, s in SIDES:
            f, r, tt = planted(rig, 0.0, 40 * min(h / 0.35, 1))
            P["foot_" + e], P["frot_" + e], P["toe_" + e] = A(f) + [s * 0.030, 0.020 * h, 0.100 * h], A(r, float), A(tt * (1 - min(h, 1)))
        return P
    return dict(fn=fn, n=n, loop=True)


def kneeling(rig, n=66):
    """On both knees over the grass, his arms wide and his face to the stands; then up."""
    a = pose(legfk=1, pos=(0, 0.02, -0.262), rot=(-16, 0, 0), spine=(-6, 0, 0), chest=(-10, 0, 0), neck=(-8, 0, 0), head=(-14, 0, 0), arm_b=(34, 104, 0, 14), clav_b=(10, 0), fist_b=0.85, leg_b=(16, 16, 0, 112, 60), smile=1.3, jaw=18, brow=1.3)
    b = {k: v.copy() for k, v in a.items()}
    b["arm_l"], b["arm_r"], b["rot"] = A([60.0, 118, 0, 20]), A([60.0, 118, 0, 20]), A([-22.0, 0, 0])
    ks = [(0, ready(rot=(-4, 0, 0))), (5, a), (16, b), (28, a), (40, b), (50, a), (58, C.crouch(pos=(0, 0.02, -0.150))), (n - 1, ready(smile=1.2))]
    return dict(fn=lambda t: keys(t, ks, loop=False), n=n, loop=False)


def rolling(rig, n=45):
    """Off his feet: over his head like in the gym, and up again with both arms in the air."""
    a = pose(legfk=1, pos=(0, -0.06, -0.200), rot=(62, 0, 0), spine=(20, 0, 0), chest=(20, 0, 0), neck=(20, 0, 0), head=(24, 0, 0), arm_b=(110, 24, 0, 34), leg_b=(40, 8, 0, 70, 30), smile=0.4, brow=1.1, jaw=8)
    b = pose(legfk=1, pos=(0, -0.20, -0.300), rot=(170, 0, 0), spine=(28, 0, 0), chest=(26, 0, 0), neck=(26, 0, 0), head=(30, 0, 0), arm_b=(100, 26, 0, 70), leg_b=(100, 8, 0, 110, 20), smile=0.5, brow=0.8)
    c = pose(legfk=1, pos=(0, -0.34, -0.440), rot=(275, 0, 0), spine=(28, 0, 0), chest=(24, 0, 0), neck=(24, 0, 0), head=(26, 0, 0), arm_b=(70, 26, 0, 60), leg_b=(104, 10, 0, 112, 10), smile=0.9, brow=0.9)
    d = pose(legfk=1, pos=(0, -0.42, -0.440), rot=(346, 0, 0), spine=(14, 0, 0), chest=(10, 0, 0), arm_b=(50, 40, 0, 30), leg_b=(82, 12, 0, 88, 8), smile=1.1, jaw=10, brow=1.0)
    d2 = {k: v.copy() for k, v in d.items()}
    d2["head"], d2["arm_l"], d2["arm_r"] = A([-10.0, 10, 0]), A([20.0, 64, 0, 40]), A([20.0, 64, 0, 40])
    e = C.crouch(pos=(0, -0.34, -0.150), smile=1.1)
    e["rot"] = e["rot"] + [360, 0, 0]
    f = ready(arm_b=(140, 40, 0, 12), clav_b=(12, 0), smile=1.3, jaw=10, brow=1.1)
    f["rot"], f["pos"] = f["rot"] + [360, 0, 0], f["pos"] + [0, -0.34, 0]
    f["foot_l"], f["foot_r"] = f["foot_l"] + [0, -0.34, 0], f["foot_r"] + [0, -0.34, 0]
    e["foot_l"], e["foot_r"] = e["foot_l"] + [0, -0.34, 0], e["foot_r"] + [0, -0.34, 0]
    ks = [(0, ready(rot=(20, 0, 0))), (4, a), (9, b), (14, c), (19, d), (29, d2), (36, e), (n - 1, f)]

    def fn(t):
        P = keys(t, ks, loop=False)
        back = 0.34 * sm((t - 30) / 14.0)                 # he ends where he began: the game leaves him standing there
        P["pos"] = P["pos"] + [0, back, 0]
        for e_ in "lr":
            P["foot_" + e_] = P["foot_" + e_] + [0, back, 0]
        return P
    return dict(fn=fn, n=n, loop=False)


def lifting(rig, n=44):
    """The cup, high over his head, for everybody to see."""
    def fn(t):
        p = t / n
        h = abs(s1(p))
        P = pose(pos=(0.012 * s1(p), 0.004, -0.020 + 0.018 * h), rot=(-5, 0, 2 * s1(p)), spine=(-4, 0, 0), chest=(-7, 10 * s1(p), 0), neck=(-8, 0, 0), head=(-14, 8 * s1(p), 0), arm_b=(158 + 6 * h, 10, 0, 14 - 6 * h), clav_b=(18, 0), hand_b=(0, 0, 0), aim_b=(-0.8, 0, 0.2, 0.5), fist_b=0.55, smile=1.4, jaw=16, brow=1.2, foot_b=(0.050, 0, 0))
        P["blink"] = A(blinks(t, [30], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def bowing(rig, n=62):
    """Thank you! Deep, arms wide."""
    a = relaxed(arm_b=(30, 70, 0, 20), chest=(-6, 0, 0), smile=1.0, jaw=4)
    b = pose(pos=(0, 0.080, -0.030), rot=(52, 0, 0), spine=(18, 0, 0), chest=(14, 0, 0), neck=(10, 0, 0), head=(6, 0, 0), arm_b=(20, 74, 0, 16), smile=0.9)
    ks = [(0, relaxed()), (12, a), (28, b), (38, b), (52, a), (n - 1, relaxed(smile=0.8))]
    return dict(fn=lambda t: keys(t, ks, loop=False), n=n, loop=False)


def juggling(rig, n=36):
    """Keeps it up: a tap of the right foot, a tap of the left."""
    def fn(t):
        p = t / n
        P = ready(pos=(0.030 * c1(p), 0.012, -0.030), rot=(2, 0, -3 * c1(p)), head=(16, 0, 0), arm_b=(12, 52, 0, 34), smile=0.8, jaw=2)
        for e, s in SIDES:
            u = max(math.cos(2 * math.pi * p) * s, 0) ** 2                  # his weight is on the left foot while the right one taps
            o = "r" if e == "l" else "l"
            P["foot_" + o] = A([(-s) * 0.045, -0.170 * u, 0.190 * u])
            P["frot_" + o] = A([-6.0 * u, 0, 0])
        return P
    return dict(fn=fn, n=n, loop=True)


def guarding(rig, n=60):
    """The goalkeeper when it comes near: low, wide, hands open."""
    def fn(t):
        p = t / n
        b = s1(2 * p)
        P = ready(pos=(0.016 * s1(p), 0.020, -0.092 - 0.010 * b), rot=(16, 0, -2 * s1(p)), arm_b=(34 + 3 * b, 56, 0, 44), hand_b=(-10, 0, 0), aim_b=(0, -1, 0, 0.6), fist_b=0.05, spread_b=0.8, foot_b=(0.095, 0, 0), brow=0.6)
        P["blink"] = A(blinks(t, [30], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def running_back(rig, n=20):
    """Backwards, with his eyes on the ball."""
    c = C.run(rig, n=n, speed=2.2, lean=-2, arm=26, elbow=70, lift=0.10, high=0.0, push=24, curl=26, stance=0.36)
    fn = c["fn"]
    return dict(c, fn=lambda t: fn((n - t) % n))


STOEL = 0.435                    # of the drums, in metres: drumstel() in avond.py. His hands and the sticks: IslandStadionAvondShow.cpp has the same numbers
RUST, SLAG = (0.170, -0.215, 0.735), (0.170, -0.255, 0.615)


def _achter(rig, p, l, r, head=0.0, jaw=0.0):
    """Behind the drums: seated, feet on the pedals, each hand between waiting (0) and the skin (1), or up over his head (-1)."""
    k = rig.reach
    seat = STOEL / k
    P = pose(legfk=0.0, pos=(0, 0, 0), rot=(4, 0, 0), spine=(4, 0, 0), chest=(2, 0, 0), smile=1.0, brow=0.6, knee_b=22, clav_b=(3, 0), head=(8, 0, 0))
    P["pos"] = A([0, 0.0, seat + 0.085 - rig.J["pelvis"][2] / k])
    for e, s, q in (("l", 1, l), ("r", -1, r)):
        P["foot_" + e], P["frot_" + e] = A([s * 0.060, -0.255, 0.0]), A([0, s * 12, 0])
        a, b = A(RUST) / k, A(SLAG if q >= 0 else (0.190, -0.170, 1.120)) / k
        reach(P, e, tuple(a + (b - a) * abs(q)), pole=(0.9, 0.5, -0.5), frame=1)
        P["hand_" + e], P["fist_" + e] = A([12 * q, 0, 78.0]), A(0.9)
    P["head"] = A([9 + 6 * head, 6 * s1(p), 3 * s1(p, 0.25)], float)
    P["jaw"] = A(jaw)
    return P


def drum_rust(rig, n=64):
    """At his drums, four beats of 112 a minute: his head and his hands go along."""
    def fn(t):
        p = t / n
        b = max(0.0, c1(p * 4)) ** 3
        P = _achter(rig, p, 0.30 * max(0, c1(p * 4)) ** 4, 0.30 * max(0, -c1(p * 4)) ** 4, b, 4 + 5 * b)
        P["blink"] = A(blinks(t, [21, 50], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def _slag(rig, side, n=11):
    """One stroke: it is on the skin at frame 3."""
    def fn(t):
        up, on = np.interp(t, [0, 1.4, 3, 4.5, n - 1], [0, -0.42, 0, 0, 0]), np.interp(t, [0, 1.6, 3, 5, n - 1], [0, 0, 1.0, 0.55, 0.05])
        q = up + on
        P = _achter(rig, 0.1, q if side > 0 else 0.12, q if side < 0 else 0.12, on, 6 + 8 * on)
        P["chest"] = P["chest"] + A([5 * on, 9 * side * on, 0])
        return P
    return dict(fn=fn, n=n, loop=False)


def skating(rig, n=44, speed=4.2):
    """On skates: a long stroke to the left, a long stroke to the right; the arms swing along, his back low."""
    def fn(t):
        p = t / n
        a = s1(p)
        P = pose(pos=(0.075 * a, 0.020, -0.085 + 0.020 * abs(a)), rot=(17, 0, -7 * a), spine=(6, 0, 3 * a), chest=(5, 13 * a, 0), neck=(-7, 0, 0), head=(-10, -11 * a, 3 * a), smile=1.0, jaw=3, brow=0.6)
        for e, s in SIDES:
            u = sm((-s * a - 0.10) / 0.55)                             # this leg pushes off and swings back: out, behind, off the ice
            f, r, tt = planted(rig, 0.0, 14 * u)
            P["foot_" + e] = A(f) + [s * (0.020 + 0.170 * u), 0.030 + 0.170 * u, 0.055 * sm((u - 0.45) / 0.5)]
            P["frot_" + e], P["toe_" + e] = A(r, float) + [0, s * 20 * u, 0], A(tt)
            P["arm_" + e] = A([-34 * s * a + 6, 34, 0, 46.0])
        P["fist_l"] = P["fist_r"] = A(0.5)
        P["blink"] = A(blinks(t, [12], n))
        return P
    return dict(fn=fn, n=n, loop=True, speed=speed)


def gliding(rig, n=70):
    """Standing on the ice, gliding on: knees bent, arms out a little, not quite sure of it."""
    def fn(t):
        p = t / n
        a, b = s1(p), s1(2 * p, 0.2)
        return ready(pos=(0.022 * a, 0.016, -0.060), rot=(11 + 2 * b, 0, -3 * a), arm_l=(6 + 6 * b, 58 + 7 * a, 0, 22), arm_r=(6 - 6 * b, 58 - 7 * a, 0, 22), foot_b=(0.040, 0, 0), smile=1.0, jaw=4)
    return dict(fn=fn, n=n, loop=True)


def keyboards(rig, n=64):
    """Plays the keyboard: hands that hop over the keys, his hips dance along. Four beats."""
    k = rig.reach

    def fn(t):
        p = t / n
        a, b = s1(p * 2), abs(s1(p * 4))
        P = relaxed(pos=(0.030 * a, 0.006, -0.040 * b), rot=(4, 0, -5 * a), chest=(3, 8 * a, 3 * a), head=(10 - 14 * sm((s1(p, 0.1) - 0.2) / 0.4), 14 * s1(p), 4 * a), smile=1.2, jaw=4, brow=0.7, knee_b=14, foot_b=(0.035, 0, 0))
        for e, s in SIDES:
            reach(P, e, ((0.150 + 0.070 * s1(p * 2, 0.13 if s > 0 else 0.4)) / k, -0.255 / k, (0.955 + 0.030 * abs(s1(p * 8, 0.0 if s > 0 else 0.25))) / k), pole=(0.9, 0.5, -0.3), frame=1)
            P["hand_" + e], P["fist_" + e], P["spread_" + e] = A([0, 0, 84.0]), A(0.30), A(0.5)
        P["blink"] = A(blinks(t, [25, 52], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def singing(rig, n=128):
    """At the microphone: one hand on the stand, the other with the people. Eight beats."""
    k = rig.reach

    def fn(t):
        p = t / n
        a, b = s1(p * 4), abs(s1(p * 8))
        up = sm((s1(p, -0.1) - 0.1) / 0.5)
        P = relaxed(pos=(0.036 * a, -0.010, -0.034 * b), rot=(5, 0, -5 * a), chest=(-4 * up, 10 * s1(p * 2), 3 * a), head=(-8 - 8 * up, 10 * s1(p), 6 * a), arm_l=(60 + 92 * up + 8 * a, 34 + 14 * a * up, 0, 30 - 14 * up), smile=1.1, jaw=7 + 9 * abs(s1(p * 6)) * (0.4 + 0.6 * up), brow=0.9, knee_b=14, foot_b=(0.045, 0, 0))
        reach(P, "r", (0.030 / k, -0.215 / k, 0.900 / k), pole=(0.9, 0.5, -0.5), frame=1)
        P["fist_r"], P["hand_r"] = A(0.8), A([0, 0, 20.0])
        P["blink"] = A(blinks(t, [40, 97], n))
        return P
    return dict(fn=fn, n=n, loop=True)


# In the order of enum EPas in IslandStadionSpelers.inl. New ones only at the end.
PASSEN = [("sta", stand), ("loop", C.walk), ("draf", C.run), ("sprint", dict(C.HERO)["sprint"]), ("achteruit", running_back), ("pass", passing), ("schot", shooting), ("kop", heading), ("omhaal", overhead), ("sliding", sliding),
          ("duik", diving), ("lig", lying), ("vast", holding), ("gooi", throwing), ("juich", C.cheer), ("kring", hugging), ("knie", kneeling), ("klap", more.clap), ("zwaai", C.wave), ("wijs", C.point), ("rek", more.stretch),
          ("koprol", rolling), ("beker", lifting), ("hoog", juggling), ("buig", bowing), ("keeper", guarding), ("dans", C.dance),
          ("drumrust", drum_rust), ("drumr", lambda rig: _slag(rig, -1)), ("druml", lambda rig: _slag(rig, 1)), ("schaats", skating), ("glij", gliding), ("toets", keyboards), ("zing", singing)]
