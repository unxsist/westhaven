"""What the artists on the squares do: juggling, playing a guitar, and a bow afterwards. For all three skeletons of the town, at the end of its list.
The balls are not in here: IslandArtiest.inl lets them fly from one hand to the other, in the same time (BEAT) and between the same places (hold)."""
import math

import numpy as np

from clips import blinks, planted, relaxed, s1
from geo import sm
from more import A, reach, sway
from rig import SIDES

BEAT = 18                                 # pictures for one round of a hand; each hand half a round after the other
GRASP = 0.60                              # that share of a round the hand carries the ball
NEAR, WIDE, AHEAD, HIGH = 0.10, 0.27, 0.36, 1.06           # metres for a man of 1.76: where the hand lets go, where it catches, before him, and how high


def hold(ph):
    """The way of a hand in one round, 0 = the ball leaves it: (how far out, how much lower or higher)."""
    ph = ph % 1.0
    free = 1 - GRASP
    if ph < free:
        u = ph / free
        return NEAR + (WIDE - NEAR) * sm(u), 0.035 * math.sin(math.pi * u)
    u = (ph - free) / GRASP
    return WIDE + (NEAR - WIDE) * sm(u), -0.085 * math.sin(math.pi * u)


def juggle(rig, n=180):
    """Five balls: his eyes are up there, his knees go along, and his hands do it by themselves."""
    k, big = rig.reach, rig.height / 1.76

    def fn(t):
        p = t / n
        beat = 2 * math.pi * t / (BEAT / 2)
        P = relaxed(smile=1.0, jaw=3 + 3 * max(s1(3 * p), 0), brow=0.8, spine=(-4, 0, 0), chest=(-5, 3 * s1(2 * p), 0), neck=(-6, 0, 0), knee_b=14, clav_b=(1, 3))
        sway(P, p, 2, 0.9)
        P["pos"] = P["pos"] + A([0.010 * s1(5 * p), 0, -0.006 - 0.005 * math.cos(beat)])
        P["head"] = A([-19 + 2.5 * math.cos(beat + 0.8), 5 * s1(10 * p), 3 * s1(2 * p)])
        P["gaze"] = A([9 * math.sin(math.pi * t / (BEAT / 2)), 11 + 4 * math.cos(beat)])
        for e, s in SIDES:
            x, z = hold(t / BEAT + (0.5 if s > 0 else 0.0))
            reach(P, e, (x * big / k, -AHEAD * big / k, (HIGH + z) * big / k), pole=(0.75, 0.75, -0.9), frame=1)
            P["fist_" + e], P["thumb_" + e], P["spread_" + e] = A(0.22), A(0.15), A(0.4)
            P["aim_" + e] = A([0, 0, 1.0, 0.55])                              # palms up
        P["blink"] = A(blinks(t, [31, 97, 160], n))
        return P
    return dict(fn=fn, n=n, loop=True)


# The guitar lies before his belly, in the frame of his chest (metres of a child of 1.30 times reach): the middle of the box, and which way the neck goes.
GUITAR, NECK, FACE = A([-0.030, -0.146, -0.122]), A([0.900, -0.060, 0.440]), A([0.03, -1.0, 0.16])
SIZE = 0.88                                                                  # of the guitar
FRET, STRUM = 0.262, -0.015                                               # along the neck from the middle of the box: his left hand, and the right one on the strings


def axes():
    a = NECK / np.linalg.norm(NECK)
    c = FACE - (FACE @ a) * a
    c /= np.linalg.norm(c)
    return a, np.cross(c, a), c                                           # along the neck, across it (up), out of the front


def strum(rig, n=144):
    """Eight beats: his foot taps, his head nods, his left hand looks for another chord every four."""
    a, b, c = axes()

    def fn(t):
        p = t / n
        w = 2 * math.pi * t / 18.0
        d = 0.5 - 0.5 * math.cos(w)
        P = relaxed(smile=0.9, jaw=max(0.0, 9 * s1(4 * p) * (0.4 + 0.6 * s1(8 * p) ** 2)), brow=0.5, spine=(2, 0, 0), chest=(1, 0, 0), knee_b=9, clav_b=(1, 5))
        sway(P, p, 2, 1.2)
        P["pos"] = P["pos"] + A([0, 0, -0.006 - 0.008 * d])
        P["head"] = P["head"] + A([5 + 5 * d, 14 * math.tanh(2 * s1(p, 0.1)), 5 * s1(2 * p)])
        P["gaze"] = A([9 * s1(p, 0.14), -2.0])
        up = max(0.0, math.sin(w)) ** 0.7
        f, q, tt = planted(rig, 0.0, -9 * up)                                    # the toes of his right foot
        P["foot_r"], P["frot_r"], P["toe_r"] = A(f) + [-0.030, -0.020, 0], A([q[0], -12, 0], float), A(tt, float)
        chord = 0.045 * sm((s1(2 * p) + 0.15) / 0.3)
        at = GUITAR + a * (FRET - chord) - c * 0.005 - b * 0.048                        # the hand comes from under the neck
        reach(P, "l", (at[0], at[1], at[2]), pole=(0.75, 0.30, -0.95))
        P["fist_l"], P["thumb_l"], P["aim_l"] = A(0.60 + 0.10 * s1(4 * p)), A(0.55), A([*(b * 0.75 - c * -0.15), 0.6])
        k = math.sin(w) + 0.25 * math.sin(2 * w)
        at = GUITAR + a * (STRUM - 0.062) + c * 0.046 + b * (0.022 + 0.054 * k)
        reach(P, "r", (-at[0], at[1], at[2]), pole=(0.95, 0.10, -0.25))
        P["fist_r"], P["thumb_r"], P["aim_r"] = A(0.45), A(0.55), A([*(-c * 0.95), 0.55])
        P["blink"] = A(blinks(t, [22, 70, 121], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def bow(rig, n=66):
    """Thank you, thank you! One hand before his belly, the other one far out behind him."""
    def fn(t):
        u = sm(t / 20) * (1 - sm((t - 38) / 22))
        P = relaxed(smile=0.9 + 0.3 * u, brow=0.5, pos=(0, 0.075 * u, -0.030 * u), rot=(34 * u, 0, 0), spine=(18 * u, 0, 0), chest=(9 * u, 0, 0), neck=(6 * u, 0, 0), head=(7 * u - 5 * (1 - u), 0, 0), knee_b=9 + 8 * u)
        rest = {e: P["arm_" + e].copy() for e, _ in SIDES}
        reach(P, "r", (0.010, -0.170, -0.150), pole=(0.9, 0.2, -0.5))
        P["ik_r"], P["arm_r"] = A(float(sm(t / 14) * (1 - sm((t - 44) / 18)))), rest["r"]
        P["aim_r"] = A([0, 0.9, 0.1, 0.5]) * u
        P["arm_l"] = rest["l"] * (1 - u) + A([-32, 58, 10, 16]) * u
        P["blink"] = A(float(sm((t - 12) / 6) * (1 - sm((t - 40) / 6))))
        return P
    return dict(fn=fn, n=n, loop=False)


SOAP = 156                                # pictures of one great sweep
# Where his right hand is (metres of a man of 1.76: out to his right, ahead, up), and what his body does: how far he bends, and how far he turns to his left.
WAY = [(0, .32, .34, 1.02, 3, -10), (18, .39, .36, 1.15, 8, -22), (30, .40, .36, 1.00, 16, -28), (39, .43, .33, 1.00, 16, -30), (50, .43, .33, 1.17, 7, -31), (66, .48, .26, 1.12, 4, -32), (82, .47, .30, 1.42, -3, -22),
       (98, .20, .46, 1.55, -6, 2), (114, -.09, .46, 1.46, -4, 24), (128, -.10, .42, 1.20, 1, 22), (142, .14, .38, 1.05, 2, 6), (SOAP, .32, .34, 1.02, 3, -10)]


def way(t):
    """Through all of these, round and smooth."""
    W = A(WAY, float)
    T, Q, n = W[:, 0], W[:, 1:], len(W) - 1
    t = t % SOAP
    i = min(int(np.searchsorted(T, t, side="right")) - 1, n - 1)

    def slope(k):
        a, b = (k - 1, k + 1) if 0 < k < n else (n - 1, 1)
        return (Q[b] - Q[a]) / ((T[b] - T[a]) if 0 < k < n else (T[n] - T[n - 1] + T[1] - T[0]))
    h = T[i + 1] - T[i]
    u = (t - T[i]) / h
    return (2 * u ** 3 - 3 * u * u + 1) * Q[i] + (u ** 3 - 2 * u * u + u) * h * slope(i) + (3 * u * u - 2 * u ** 3) * Q[i + 1] + (u ** 3 - u * u) * h * slope(i + 1)


def soap(rig, n=SOAP):
    """Giant soap bubbles: the ring into the bucket before him, stirred, and then one wide sweep over his head from right to left."""
    k, big = rig.reach, rig.height / 1.76

    def fn(t):
        p = t / n
        x, y, z, bend, turn = way(t)
        dips, sweep = sm((t - 2) / 19) * (1 - sm((t - 47) / 20)), sm((t - 60) / 18) * (1 - sm((t - 122) / 20))
        P = relaxed(smile=0.85 + 0.3 * sweep, jaw=9 * sweep, brow=0.4 + 0.8 * sweep, spine=(bend * 0.45, turn * 0.35, 0), chest=(bend * 0.40, turn * 0.5, 0), neck=(-2 - 6 * sweep, -turn * 0.2, 0), knee_b=9 + 15 * dips, clav_b=(1, 4))
        sway(P, p, 1, 1.0)
        P["pos"] = P["pos"] + A([-0.012 * math.sin(math.radians(turn * 3)), 0.030 * dips, -0.012 - 0.050 * dips])
        P["rot"] = A([bend * 0.28, 0, 0])
        P["head"] = P["head"] + A([10 * dips - 14 * sweep, 0.5 * turn, 0])
        P["gaze"] = A([0.35 * turn, -6 * dips + 7 * sweep])
        reach(P, "r", (x * big / k, -y * big / k, z * big / k), pole=(0.80 + 0.5 * dips, 0.55, -0.55 + 0.75 * dips), frame=1)
        P["fist_r"], P["thumb_r"] = A(0.80), A(0.62)
        # His palm to the left, so the ring goes flat through the air; and over to thumb down, as if he pours, for the bucket.
        a, b, c = A([0.75, -0.10, 0.10]), A([0.10, -0.20, -1.1]), A([-0.85, -0.35, 0.50])
        q = (1 - dips) ** 2 * a + 2 * dips * (1 - dips) * b + dips ** 2 * c
        P["aim_r"] = A([*(q / np.linalg.norm(q) * 0.85), 0.6 - 0.6 * dips])
        reach(P, "l", (0.20 + 0.12 * sweep, -0.10 - 0.02 * sweep, -0.24 + 0.12 * sweep), pole=(0.9, 0.5, -0.4))
        P["ik_l"] = A(0.55 + 0.45 * sweep)
        P["spread_l"], P["fist_l"] = A(0.5 * sweep), A(0.25 * (1 - sweep))
        P["blink"] = A(blinks(t, [12, 58, 137], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def rug(rig, n=168):
    """On a picnic rug in the grass, legs crossed: a story with one hand, a laugh, and a look at whoever sits beside him."""
    k, child = rig.reach, rig.kind == "child"
    low = (0.092 if child else 0.118) / k                            # his hips above the rug

    def fn(t):
        p = t / n
        tells, laughs = sm((s1(p, 0.02) - 0.10) / 0.45), sm((s1(p, 0.55) - 0.62) / 0.25)
        P = relaxed(smile=0.75 + 0.45 * laughs, jaw=max(0.0, 7 * s1(t / 7.0)) * tells * (1 - laughs) + 11 * laughs, brow=0.4 + 0.6 * laughs, spine=(21 - 9 * laughs, 3 * s1(p), 0), chest=(9 - 8 * laughs + 0.6 * s1(6 * p), 5 * s1(p, 0.1), 1.5 * s1(p)), clav_b=(1, 2))
        P["pos"], P["rot"] = A([0.006 * s1(p), 0.0, low - rig.J["pelvis"][2] / k]), A([-13, 0, 1.6 * s1(p)])
        for e, s in SIDES:
            far = (0.215 if s > 0 else 0.135) if child else (0.238 if s > 0 else 0.118)                             # the left shin lies before the right one
            at = A([-s * 0.055, -far * (1.0 if child else 0.98), 0.052 if s > 0 else 0.044]) - rig.J["ankle_" + e] / k
            P["foot_" + e], P["frot_" + e], P["knee_" + e] = at, A([9, -s * 41, s * 72], float), A(64.0)          # on their outer edge
            reach(P, e, (0.150 if child else 0.175, -0.170, low + (0.060 if child else 0.045)), pole=(0.55, 0.85, -0.3), frame=1)      # his hands on his knees
            P["fist_" + e], P["aim_" + e] = A(0.22), A([0, 0, -1.0, 0.6])
        q = A([0.130 + 0.030 * s1(6 * p), -0.225, low + 0.165 + 0.040 * s1(5 * p, 0.2)])
        P["to_r"] = P["to_r"] * (1 - tells) + A([-q[0], q[1], q[2]]) * tells
        P["aim_r"] = A([0, 0, -1.0, 0.6]) * (1 - tells) + A([0.35, -0.25, 0.9, 0.5]) * tells
        P["spread_r"] = A(0.5 * tells)
        P["head"] = A([-13 - 9 * laughs + 2 * s1(2 * p), 27 * math.tanh(2.0 * s1(p, 0.12)), 5 * s1(p, 0.3)], float)
        P["gaze"] = A([7 * s1(p, 0.16), 0])
        P["blink"] = A(blinks(t, [19, 66, 118, 151], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def kite(rig, n=150):
    """The line of a kite in both hands: he looks up at it, gives way when it pulls, takes a step back and hauls it in again."""
    k, big = rig.reach, rig.height / 1.76
    near = 0.23 if rig.kind == "child" else 0.29

    def fn(t):
        p = t / n
        pull = 0.5 + 0.5 * s1(2 * p, 0.05) * (0.7 + 0.3 * s1(p))        # 1: the wind is stronger
        jerk = sm((s1(5 * p, 0.3) - 0.5) / 0.4)
        P = relaxed(smile=1.0 + 0.2 * jerk, jaw=6 + 6 * jerk, brow=0.9, spine=(-2 - 3 * pull, 5 * s1(p), 0), chest=(-5 - 4 * pull, 4 * s1(p, 0.1), 0), neck=(-6, 0, 0), knee_b=12 + 10 * pull, clav_b=(3, 5))
        P["pos"], P["rot"] = A([0.014 * s1(p), 0.030 + 0.022 * pull, -0.016 - 0.020 * pull]), A([-3 - 3 * pull, 0, 0])
        P["foot_l"], P["frot_l"] = A([0.030, -0.085, 0]), A([0, 9, 0], float)
        P["foot_r"], P["frot_r"] = A([-0.030, 0.085, 0]), A([0, -20, 0], float)
        P["head"], P["gaze"] = A([-19 + 3 * s1(2 * p), 9 * s1(p, 0.07), 4 * s1(p, 0.2)], float), A([6 * s1(2 * p, 0.1), 9.0])
        haul = 0.5 + 0.5 * s1(4 * p)                                       # one hand over the other
        for e, s in SIDES:
            u = haul if s > 0 else 1 - haul
            reach(P, e, (0.045 * big / k, -(near + 0.02 * pull - 0.10 * u) * big / k, (1.21 + 0.05 * pull - 0.12 * u + (0.05 if s > 0 else 0.0)) * big / k), pole=(0.85, 0.45, -0.8), frame=1)
            P["fist_" + e], P["thumb_" + e], P["aim_" + e] = A(0.85), A(0.7), A([-0.8, 0.1, -0.5, 0.45])
        P["blink"] = A(blinks(t, [35, 101], n))
        return P
    return dict(fn=fn, n=n, loop=True)


TOWN = [("juggle", juggle), ("strum", strum), ("bow", bow), ("soap", soap), ("rug", rug), ("kite", kite)]
