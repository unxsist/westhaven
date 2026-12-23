"""Every movement, as poses per frame (30 a second), and the textures of bones the material plays them from.

Figures stand on their pivot and look at -Y. Walking clips stay in place: the ground runs backwards under them at `speed`.
In the water the surface is WATER above the pivot in all three swimming clips, so they blend without a jump.
"""
import json
import math
import os

import numpy as np

import rig as R
from geo import rx, sm
from rig import SIDES, add, keys, mix, pose

FPS = 30
WATER = 0.90                    # metres above the pivot (a figure of 1.30)
TAU = 2 * math.pi


def s1(p, ph=0.0):
    return math.sin(TAU * (p + ph))


def c1(p, ph=0.0):
    return math.cos(TAU * (p + ph))


def blinks(t, at, n, w=2.6):
    """How far the lids are closed at frame t, with blinks around the frames `at` of a loop of n."""
    b = 0.0
    for a in at:
        d = abs(((t - a + n / 2) % n) - n / 2)
        b = max(b, 1 - sm(max(d - 0.8, 0) / w))
    return float(b)


# ---------------------------------------------------------------- feet that stay where they are put
def grounded(rig, P):
    """Between two poses a foot that rolls would dip through the floor: this lifts it until its lowest point is on it."""
    k = rig.reach
    for e, s in SIDES:
        an = rig.J["ankle_" + e]
        Rf = R.E3(P["frot_" + e])
        Rt = Rf @ rx(-float(P["toe_" + e]))
        bl = Rf @ (rig.J["ball_" + e] - an)
        z = min((Rf @ (rig.J["heel_" + e] - an))[2], bl[2] - 0.016 * rig.k, (bl + Rt @ (rig.J["tip_" + e] - rig.J["ball_" + e]))[2])
        low = an[2] + P["foot_" + e][2] * k + z
        if low < 0:
            P["foot_" + e] = P["foot_" + e] - [0, 0, low / k]
    return P


def planted(rig, y, pitch, x=0.0, z=0.0, yaw=0.0):
    """A foot whose flat place is y behind where it stands, rolled over its ball (pitch > 0: the heel is up) or its heel (pitch < 0).
    Returns foot, frot, toe for a pose."""
    k = rig.reach
    an = np.array([0, 0, rig.J["ankle_l"][2]])
    piv = np.array([0, -rig.foot[1], 0.012 * rig.k]) if pitch > 0 else np.array([0, rig.foot[0] - 0.012 * rig.k, 0.004])
    d = piv + rx(pitch) @ (an - piv) - an
    return (x, y + d[1] / k, z + d[2] / k), (pitch, yaw, 0), (pitch * 0.92 if pitch > 0 else 0.0)


def gait(rig, n, speed, stance, lift, heel=-16, push=46, width=0.0, swing_pitch=None, high=0.0, ahead=0.52):
    """The feet of a walk or run. speed in metres a second of this figure. Returns fn(phase) -> pose values for both feet."""
    T = n / FPS
    k = rig.reach
    run = speed * T * stance / k                        # how far the ground carries a foot
    a, b = -run * ahead, run * (1 - ahead)
    vT = speed * T / k

    def one(p):
        p = p % 1.0
        if p < stance:
            u = p / stance
            y = a + run * u
            pt = heel * (1 - sm(u / 0.16)) if u < 0.16 else push * sm((u - 0.52) / 0.48) ** 1.25 if u > 0.52 else 0.0
            return planted(rig, y, pt)
        u = (p - stance) / (1 - stance)
        # from the last place on the ground to the next, leaving and arriving with the speed of the ground
        m = vT * (1 - stance)
        h00, h10, h01, h11 = 2 * u ** 3 - 3 * u ** 2 + 1, u ** 3 - 2 * u ** 2 + u, -2 * u ** 3 + 3 * u ** 2, u ** 3 - u ** 2
        y = h00 * b + h10 * m * 0.92 + h01 * a + h11 * m * 0.95
        pt = push * (1 - sm(u / 0.62)) + (heel * sm((u - 0.55) / 0.45) if u > 0.55 else 0.0)
        if swing_pitch:
            pt += swing_pitch * math.sin(math.pi * u) ** 2
        f, r, t = planted(rig, y, pt)
        z = lift * math.sin(math.pi * u) ** 1.1 * (1 - 0.35 * u) * 1.35
        return (f[0], f[1], f[2] + z + high * math.sin(math.pi * u) ** 2), r, t * (1 - sm(u / 0.4))

    def fn(p):
        out = {}
        for e, s, ph in (("l", 1, 0.0), ("r", -1, 0.5)):
            f, r, t = one(p + ph)
            out["foot_" + e] = np.array([f[0] - s * width, f[1], f[2]])
            out["frot_" + e] = np.array([r[0], s * -4.0, 0.0])
            out["toe_" + e] = np.array(t)
        return out
    return fn


def walk(rig, n=26, speed=1.02, bounce=0.020, armswing=30, lean=3, happy=0.35, lift=0.075, sway=1.0, arms=None, ahead=0.46, low=0.030):
    feet = gait(rig, n, speed, 0.60, lift, width=0.016, ahead=ahead)
    low *= 1.0 if rig.kind == "child" else 0.6                          # grown-ups have legs enough for their steps: they walk tall

    def fn(t):
        p = t / n
        P = pose(**{k: v for k, v in feet(p).items()})
        # left heel lands at p = 0; the body is lowest just after, highest when the legs pass
        P["pos"] = np.array([0.013 * sway * s1(p, -0.05), 0.0, -low - bounce * c1(2 * p, -0.07)])
        P["rot"] = np.array([lean * 0.5, -7.0 * c1(p) * 1.0, 2.6 * sway * s1(p, -0.02)])
        P["spine"] = np.array([lean * 0.4, 5 * c1(p), -2.6 * sway * s1(p, -0.02)])
        P["chest"] = np.array([1.2 * c1(2 * p, -0.1), 9 * c1(p, -0.02), -2.0 * sway * s1(p, -0.04)])
        P["neck"] = np.array([-lean * 0.5, -4 * c1(p, -0.03), 0.6 * s1(p)])
        P["head"] = np.array([-lean * 0.4 - 1.6 * c1(2 * p, -0.16), -3.0 * c1(p, -0.04), 2.2 * sway * s1(p, -0.06)])
        for e, sg in SIDES:
            a = -sg * c1(p, -0.035)                                     # the arm goes with the other leg
            P["arm_" + e] = np.array([armswing * a * (1.0 if a > 0 else 0.85) + 1, 13.5 + 1.5 * abs(a), 8, 20 + 15 * max(a, 0) + 5 * c1(p, -0.09) * -sg])
            P["hand_" + e] = np.array([5 + 7 * -sg * s1(p, -0.10), 0, 18])
            P["fist_" + e] = np.array(0.30)
            P["clav_" + e] = np.array([1.5 * c1(2 * p), 3 * a])
            P["knee_" + e] = np.array(7.0)
        P["smile"] = np.array(happy)
        P["blink"] = np.array(blinks(t, [n * 0.3], n) if n > 60 else 0.0)
        if arms:
            arms(P, p)
        return P
    return dict(fn=fn, n=n, loop=True, speed=speed)


def run(rig, n=18, speed=2.9, lean=10, bounce=0.028, stance=0.31, push=56, arm=52, elbow=88, lift=0.16, high=0.05, ahead=0.42, low=0.034, curl=58, wide=20):
    feet = gait(rig, n, speed, stance, lift, heel=-7, push=push, width=0.020, swing_pitch=curl, high=high, ahead=ahead)

    def fn(t):
        p = t / n
        P = pose(**feet(p))
        mid = stance / 2                                                  # the middle of the left foot's time on the ground
        P["pos"] = np.array([0.008 * c1(p - mid), -0.012, -low - bounce * c1(2 * (p - mid))])
        P["rot"] = np.array([lean * 0.6 + 1.5 * c1(2 * (p - mid)), -9 * c1(p, -0.02), 2.0 * c1(p - mid)])
        P["spine"] = np.array([lean * 0.35, 7 * c1(p, -0.02), -1.5 * c1(p - mid)])
        P["chest"] = np.array([2.5 * c1(2 * (p - mid), -0.06), 14 * c1(p, -0.03), -2 * c1(p - mid)])
        P["neck"] = np.array([-lean * 0.4, -6 * c1(p, -0.04), 0])
        P["head"] = np.array([-lean * 0.5 - 2.5 * c1(2 * (p - mid), -0.10), -5 * c1(p, -0.05), 1.6 * c1(p - mid, -0.05)])
        for e, sg in SIDES:
            a = -sg * c1(p, -0.05)
            P["arm_" + e] = np.array([arm * a - 4 if a < 0 else arm * 0.78 * a - 4, wide - 3 * abs(a), 4 + 12 * max(a, 0) ** 2, elbow + 12 * a])         # the hands pass beside the hips
            P["hand_" + e] = np.array([6, 0, 14])
            P["fist_" + e] = np.array(0.62)
            P["thumb_" + e] = np.array(0.6)
            P["clav_" + e] = np.array([2 + 2 * c1(2 * (p - mid)), 5 * a])
            P["knee_" + e] = np.array(4.0)
        P["smile"], P["jaw"], P["brow"] = np.array(0.7), np.array(5.0), np.array(0.3)
        return P
    return dict(fn=fn, n=n, loop=True, speed=speed)


def relaxed(**kw):
    """Standing easy, a little of everything bent."""
    b = dict(arm_b=(2, 10.5, 10, 17), hand_b=(6, 0, 22), fist_b=0.26, thumb_b=0.25, knee_b=10, smile=0.35)
    b.update(kw)
    return pose(**b)


def idle(rig, n=180, wide=0.012, turn=1.0, lively=1.0):
    def fn(t):
        p = t / n
        br = s1(p * 3)                                                     # three breaths
        sh = 0.5 * math.tanh(2.6 * s1(p)) / math.tanh(2.6)                # the weight goes from one leg to the other
        # looks to his left, to the front, to his right and up, with the eyes ahead of the head
        ks = [(0.0, (0, 0)), (0.10, (0, 0)), (0.19, (26, -3)), (0.34, (24, -2)), (0.43, (2, 0)), (0.54, (0, 1)), (0.64, (-24, -4)), (0.78, (-20, -9)), (0.88, (0, 0))]
        look = lambda q: keys(q, [(a, dict(v=np.array(b, float))) for a, b in ks])["v"] * turn  # noqa: E731
        h, g = look(p), look(p + 0.016)
        P = relaxed()
        P["pos"] = np.array([0.026 * sh, 0.0, -0.0055 - 0.0010 * abs(sh) + 0.0016 * br])     # the leg he stands on nearly straight, the other one loose
        P["rot"] = np.array([1.0, 0.10 * h[0], -3.4 * sh])
        P["spine"] = np.array([0.5 - 0.5 * br, 0.05 * h[0], 2.6 * sh])
        P["chest"] = np.array([-1.0 - 1.4 * br, 0.10 * h[0], 2.2 * sh])
        P["neck"] = np.array([0.5 + 0.8 * br, 0.28 * h[0], -0.6 * sh])
        P["head"] = np.array([0.5 * h[1] + 0.6 * br, 0.50 * h[0], -1.6 * sh + 2.0 * s1(p, 0.2)])
        P["gaze"] = np.array([np.clip((g[0] - h[0]) * 1.1 + 0.10 * h[0], -22, 22), -h[1] * 0.4])
        for e, sg in SIDES:
            w = sg * sh
            P["foot_" + e] = np.array([sg * wide, sg * -0.010, 0])
            P["frot_" + e] = np.array([0, sg * 9.0, 0])
            P["clav_" + e] = np.array([0.8 + 1.0 * br, 0.8])
            P["arm_" + e] = np.array([2 + 2.0 * s1(p, 0.1 * sg) + 1.2 * br - 1.5 * w, 10.5 + 1.0 * br + 3.5 * w, 10, 17 + 3 * s1(p * 2, 0.15 * sg)])
            P["hand_" + e] = np.array([6 + 3 * s1(p * 2, 0.3), 0, 22])
            P["fist_" + e] = np.array(0.26 + 0.10 * lively * max(s1(p * 2, 0.25 * sg), 0) ** 2)
            P["knee_" + e] = np.array(9.0)
        P["blink"] = np.array(blinks(t, [22, 80, 84 + 2, 128, 166], n))
        P["smile"] = np.array(0.35 + 0.15 * s1(p, 0.1))
        P["brow"] = np.array(0.6 * max(s1(p, -0.45), 0) ** 2)
        return P
    return dict(fn=fn, n=n, loop=True)


# ---------------------------------------------------------------- jumping
def crouch(**kw):
    b = dict(pos=(0, 0.030, -0.130), rot=(20, 0, 0), spine=(10, 0, 0), chest=(6, 0, 0), neck=(-8, 0, 0), head=(-18, 0, 0), arm_b=(-34, 14, 0, 22), hand_b=(0, 0, 20), fist_b=0.45, knee_b=10, foot_b=(0.012, 0, 0), smile=0.3)
    b.update(kw)
    return pose(**b)


def airpose(a=0.0):
    """Off the ground: one knee up, arms out."""
    return pose(legfk=1, leg_l=(52 + 4 * a, 5, 0, 70 + 6 * a, 20), leg_r=(2 - 6 * a, 5, 0, 38 + 8 * a, 34), arm_l=(38, 52 + 8 * a, 0, 40), arm_r=(30, 62 + 8 * a, 0, 34), hand_b=(-10, 0, 40), fist_b=0.1, spread_b=0.6, rot=(4, 0, 0),
                chest=(-4, 0, 0), head=(-3, 0, 0), smile=1.0, jaw=11, brow=1.0, pos=(0, 0, 0.0))


def jump(rig, n=10):
    """Down and off: the feet leave the ground at frame 7."""
    up = pose(pos=(0, -0.012, 0.030), rot=(5, 0, 0), chest=(-8, 0, 0), head=(-10, 0, 0), arm_b=(58, 40, 0, 30), fist_b=0.2, smile=1.0, jaw=8, brow=1.0, knee_b=6, clav_b=(6, 4))
    for e, _ in SIDES:
        f, r, t = planted(rig, 0.0, 44)
        up["foot_" + e], up["frot_" + e], up["toe_" + e] = np.array(f), np.array(r, float), np.array(t)

    def fn(t):
        f = keys(t, [(0, relaxed()), (3, crouch()), (7, up), (n - 1, airpose())], loop=False)
        return f
    return dict(fn=fn, n=n, loop=False)


def air(rig, n=24):
    def fn(t):
        p = t / n
        P = airpose(s1(p))
        P["arm_l"] += [4 * c1(p), 5 * s1(p, 0.2), 0, 5 * c1(p)]
        P["arm_r"] += [-4 * c1(p), 5 * s1(p, 0.4), 0, -5 * c1(p)]
        P["rot"] += [1.5 * c1(p), 0, 1.5 * s1(p)]
        return P
    return dict(fn=fn, n=n, loop=True)


def land(rig, n=16):
    """The feet touch at frame 0; he gives way and comes up."""
    low = crouch(pos=(0, 0.022, -0.150), arm_b=(22, 46, 0, 30), fist_b=0.2, spread_b=0.4, rot=(24, 0, 0))
    first = pose(pos=(0, 0.0, -0.030), rot=(8, 0, 0), arm_b=(34, 60, 0, 28), fist_b=0.1, smile=0.8, jaw=5, brow=0.6, knee_b=8, foot_b=(0.012, 0, 0))
    return dict(fn=lambda t: keys(t, [(0, first), (5, low), (11, relaxed(pos=(0, 0.004, 0.0), chest=(-3, 0, 0), smile=0.8)), (n - 1, relaxed(smile=0.6))], loop=False), n=n, loop=False)


def fall(rig, n=48):
    """Skydiving: flat on the belly, arms and legs wide, the air pushes everything up. His middle is 0.65 above the pivot."""
    def fn(t):
        p = t / n
        a, b = s1(p), c1(p)
        P = pose(legfk=1, rot=(84 + 3 * a, 0, 3.5 * b), pos=(0.006 * b, 0.10, 0.05 + 0.014 * s1(p, 0.1)), spine=(-9, 0, 0), chest=(-10, 0, 0), neck=(-18, 0, 0), head=(-26, 0, 2 * a), fist_b=0.05, spread_b=1.0, smile=1.0, jaw=13, brow=1.0)
        for e, sg in SIDES:
            f = s1(p * 2, 0.17 * sg)
            P["arm_" + e] = np.array([-14 + 5 * f, 112 + 4 * s1(p, 0.25 * sg), 0, 52 + 5 * f])
            P["hand_" + e] = np.array([-20 + 7 * s1(p * 4, 0.2 * sg), 0, 78])
            P["leg_" + e] = np.array([-14 + 4 * s1(p * 2, 0.3 + 0.2 * sg), 24 + 3 * a, 0, 44 + 5 * s1(p * 2, 0.2 * sg), 38])
        return P
    return dict(fn=fn, n=n, loop=True, air=-9.0)


GRIP = (0.175, -0.030, 1.205)         # where the hands hold the risers (metres above the pivot, a figure of 1.30)


def chute(rig, n=90):
    """Hanging under a parachute, hands on the lines, legs dangling."""
    def fn(t):
        p = t / n
        P = pose(legfk=1, ik_b=1.0, in_b=1.0, to_b=GRIP, pole_b=(0.8, 0.25, -0.4), hand_b=(0, 0, 60), fist_b=0.95, thumb_b=0.8, clav_b=(14, 2), rot=(-3 + 2 * s1(p), 2 * s1(p, 0.3), 2.0 * s1(p, 0.1)), pos=(0, 0, 0.0), spine=(1, 0, 0),
                 chest=(-2, 4 * s1(p, 0.2), 0), neck=(2, 0, 0), head=(7 + 4 * s1(p, 0.55), 22 * s1(p), 0), gaze=(8 * s1(p, 0.04), -6), smile=0.9, jaw=3, brow=0.5)
        for e, sg in SIDES:
            q = p + (0.0 if sg > 0 else 0.42)
            P["leg_" + e] = np.array([20 + 12 * s1(q), 5, 0, 34 + 12 * s1(q, -0.14), 22 + 6 * s1(q, -0.2)])
        P["blink"] = np.array(blinks(t, [20, 63], n))
        return P
    return dict(fn=fn, n=n, loop=True)


# ---------------------------------------------------------------- in the water
def tread(rig, n=54):
    """Upright in deep water, the surface at WATER: hands scull, legs pedal."""
    def fn(t):
        p = t / n
        P = pose(legfk=1, pos=(0, 0.02, 0.012 * s1(2 * p, 0.1)), rot=(9, 3 * s1(p), 0), spine=(3, 0, 0), chest=(-3, 4 * s1(p, 0.1), 0), neck=(-5, 0, 0), head=(-5 + 2 * s1(2 * p, 0.3), 6 * s1(p, 0.2), 3 * s1(p)), smile=0.8, jaw=3, brow=0.4)
        for e, sg in SIDES:
            q = 2 * p + (0 if sg > 0 else 0.0)
            # sculling: flat hands sweep out and in just below the surface
            sw = s1(q)
            P["ik_" + e], P["in_" + e] = np.array(1.0), np.array(0.0)
            P["to_" + e] = np.array([sg * (0.235 + 0.085 * sw), -0.165 + 0.045 * sw, 0.015 + 0.016 * c1(2 * q)])
            P["pole_" + e] = np.array([sg * 0.9, 0.3, -0.55])
            P["hand_" + e] = np.array([-4 + 10 * c1(q), 0, 0])
            P["aim_" + e] = np.array([sg * 0.30 * c1(q), 0, -0.95, 0.5])                  # flat on the water, tilted into the stroke
            P["fist_" + e], P["spread_" + e], P["thumb_" + e] = np.array(0.08), np.array(0.1), np.array(0.1)
            r = p + (0 if sg > 0 else 0.5)
            P["leg_" + e] = np.array([34 + 24 * s1(r), 10, 0, 48 + 30 * s1(r, -0.22), 30 + 14 * s1(r, -0.3)])
        P["blink"] = np.array(blinks(t, [30], n))
        return P
    return dict(fn=fn, n=n, loop=True, water=WATER)


def crawl(rig, n=34, speed=1.35):
    """Front crawl: the back just out of the water, breathing to the left every stroke. The left hand goes in at p = 0."""
    def fn(t):
        p = t / n
        roll = 30 * s1(p, -0.47)                                              # the shoulder of the arm that comes over is up
        P = pose(legfk=1, rot=(86, 0, 0), pos=(0, 0.135, WATER - 0.600 - 0.075 + 0.008 * s1(2 * p)), smile=0.2, knee_b=0)
        # he rolls round his long axis: yaw of the chest in his own frame
        P["spine"] = np.array([-2, roll * 0.35, 0])
        P["chest"] = np.array([-3, roll * 0.65, 0])
        br = sm((c1(p, -0.60) - 0.30) / 0.62)                                # turns to breathe while the left arm comes out
        P["neck"] = np.array([-14, -roll * 0.45 + 22 * br, 0])
        P["head"] = np.array([-16, -roll * 0.55 + 34 * br, 0])
        P["jaw"] = np.array(9 * br)
        for e, sg in SIDES:
            q = (p + (0.0 if sg > 0 else 0.5)) % 1.0
            # in his own frame (chest): up = towards the head, back = up out of the water. 0: the hand goes in far ahead and reaches; .25 the
            # forearm hangs down and pulls, the elbow stays high; .56 out at the hip; then the elbow leads over the water, the hand hangs under it
            ks = [(0.00, (0.105, 0.000, 0.445)), (0.12, (0.095, -0.030, 0.488)), (0.25, (0.130, -0.170, 0.360)), (0.38, (0.105, -0.250, 0.130)), (0.49, (0.120, -0.150, -0.110)),
                  (0.57, (0.190, 0.000, -0.165)), (0.67, (0.285, 0.080, -0.010)), (0.79, (0.310, 0.075, 0.200)), (0.90, (0.215, 0.050, 0.380))]
            w = keys(q, [(a, dict(v=np.array(b))) for a, b in ks])["v"]
            el = keys(q, [(a, dict(v=np.array(b))) for a, b in [(0.00, (0.9, 0.6, 0.0)), (0.24, (0.9, 0.45, 0.1)), (0.45, (0.9, 0.5, 0.0)), (0.62, (0.6, 1.0, 0.1)), (0.80, (0.75, 0.8, 0.0))]])["v"]
            hp = keys(q, [(a, dict(v=np.array(b))) for a, b in [(0.00, (0.1, -1.0, -0.1)), (0.22, (0.0, -0.8, -0.6)), (0.38, (0.0, 0.0, -1.0)), (0.50, (-0.2, 0.3, -0.9)), (0.60, (-0.7, 0.1, -0.7)), (0.78, (-0.4, -0.2, -0.9)), (0.92, (0.1, -0.8, -0.6))]])["v"]
            P["ik_" + e], P["in_" + e] = np.array(1.0), np.array(0.0)
            P["to_" + e] = np.array([sg * w[0], w[1], w[2]])
            over = sm((q - 0.50) / 0.10) * (1 - sm((q - 0.90) / 0.08))
            P["pole_" + e] = np.array([sg * el[0], el[1], el[2]])
            P["hand_" + e] = np.array([10 * over, 0, 0])
            P["aim_" + e] = np.array([sg * hp[0], hp[1], hp[2], 0.35 * (1 - over)])
            P["fist_" + e], P["thumb_" + e] = np.array(0.06 + 0.2 * over), np.array(0.1)
            P["clav_" + e] = np.array([20 * sm((w[2] - 0.05) / 0.3), 0])
            k = 3 * p + (0 if sg > 0 else 0.5)                               # six kicks to a stroke
            P["leg_" + e] = np.array([1 + 13 * s1(k), 3, 0, 14 + 13 * s1(k, -0.20), 52 + 8 * s1(k, -0.3)])
        return P
    return dict(fn=fn, n=n, loop=True, speed=speed, water=WATER, medium="water")


def dive(rig, n=46, speed=1.3):
    """Under water: breast stroke arms and a frog kick, then a long glide. His middle is 0.65 above the pivot."""
    def fn(t):
        p = t / n
        # one stroke: glide 0 .. 0.25, arms sweep out and back 0.25 .. 0.55, legs draw up, all shoot forward and kick 0.6 .. 0.85
        ar = [(0.00, (0.060, -0.055, 0.478)), (0.22, (0.068, -0.058, 0.470)), (0.38, (0.270, -0.080, 0.300)), (0.52, (0.215, -0.190, 0.070)), (0.62, (0.068, -0.195, 0.130)), (0.78, (0.060, -0.120, 0.390)), (0.88, (0.060, -0.060, 0.468))]
        w = keys(p, [(a, dict(v=np.array(b))) for a, b in ar])["v"]
        lg = [(0.00, (0, 4, 4, 60)), (0.36, (2, 5, 8, 58)), (0.58, (58, 30, 108, 10)), (0.66, (60, 40, 112, -18)), (0.76, (24, 40, 34, 6)), (0.86, (2, 14, 8, 45))]
        l = keys(p, [(a, dict(v=np.array(b, float))) for a, b in lg])["v"]
        up = keys(p, [(a, dict(v=np.array(b, float))) for a, b in [(0.0, (0, 0)), (0.30, (1, 0)), (0.50, (-11, 1)), (0.66, (-5, 0.5)), (0.82, (5, 0))]])["v"]
        P = pose(legfk=1, rot=(86 + up[0], 0, 0), pos=(0, 0.11, 0.05 + 0.014 * up[1]), spine=(-4 + 0.3 * up[0], 0, 0), chest=(-5 + 0.4 * up[0], 0, 0), neck=(-16, 0, 0), head=(-22 - 0.4 * up[0], 4 * s1(p), 0), smile=0.6, brow=0.4, ik_b=1.0,
                 in_b=0.0, fist_b=0.05, thumb_b=0.1, jaw=0)
        out = sm((w[0] - 0.06) / 0.15)
        for e, sg in SIDES:
            P["to_" + e] = np.array([sg * w[0], w[1], w[2]])
            P["pole_" + e] = np.array([sg * 0.95, 0.10, 0.10])
            P["hand_" + e] = np.array([-4, 0, 0])
            P["aim_" + e] = np.array([sg * 0.75 * out, -1.0 + 0.45 * out, -0.75 * out, 0.4])
            P["leg_" + e] = np.array([l[0], l[1], -18 * sm((l[2] - 30) / 60), l[2], l[3]])
            P["clav_" + e] = np.array([18 * sm((w[2] - 0.1) / 0.3), 0])
        P["blink"] = np.array(blinks(t, [8], n))
        return P
    return dict(fn=fn, n=n, loop=True, speed=speed, water=None, medium="water")


# ---------------------------------------------------------------- gestures
def wave(rig, n=60):
    def fn(t):
        p = t / n
        q = s1(3 * p)
        # the upper arm out to the side and turned outward, so the forearm stands up; it swings, and the hand comes a little after it
        P = relaxed(smile=1.0, jaw=4, brow=0.9, pos=(0.012, 0, -0.004 + 0.002 * s1(3 * p, 0.2)), rot=(0, 0, -2.5), spine=(0, 0, 2 + 1.0 * q), chest=(-2, -5, 3 + 1.2 * q), neck=(0, 2, 2), head=(-2, 3, 5 + 2.5 * q), foot_b=(0.010, 0, 0), frot_l=(0, 8, 0), frot_r=(0, -8, 0))
        P["arm_r"] = np.array([28, 94 + 5 * q, -74 + 4 * q, 92 - 21 * q])
        P["clav_r"] = np.array([10, 2])
        P["hand_r"] = np.array([0, 11 * s1(3 * p, -0.09), 0])
        P["aim_r"] = np.array([0.0, -1.0, 0.0, 0.8])                 # the palm looks at whoever he waves at
        P["fist_r"], P["spread_r"], P["thumb_r"] = np.array(0.04), np.array(0.8), np.array(-0.1)
        P["arm_l"] += [2 * q, 1.5 * q, 0, 2 * q]
        P["blink"] = np.array(blinks(t, [40], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def cheer(rig, n=44):
    """Two jumps with both arms up."""
    k = n / 2

    def fn(t):
        q = (t % k) / k
        # 0: in the knees; leaves the ground at .22, lands at .78
        low = crouch(pos=(0, 0.016, -0.085), rot=(10, 0, 0), spine=(4, 0, 0), chest=(0, 0, 0), head=(-10, 0, 0), arm_b=(70, 46, 0, 74), fist_b=0.9, thumb_b=0.9, smile=1.0, jaw=10, brow=1.0)
        top = pose(legfk=0.0, pos=(0, 0, 0.135), rot=(-3, 0, 0), chest=(-7, 0, 0), head=(-12, 0, 0), arm_b=(146, 26, 0, 14), clav_b=(16, 3), fist_b=0.9, thumb_b=0.9, smile=1.2, jaw=17, brow=1.4, knee_b=14)
        off = pose(pos=(0, -0.004, 0.028), rot=(0, 0, 0), chest=(-5, 0, 0), head=(-10, 0, 0), arm_b=(136, 28, 0, 22), clav_b=(14, 3), fist_b=0.9, thumb_b=0.9, smile=1.2, jaw=15, brow=1.2, knee_b=8)
        for e, sg in SIDES:
            f, r, tt = planted(rig, 0.0, 40)
            off["foot_" + e], off["frot_" + e], off["toe_" + e] = np.array(f) + [sg * 0.012, 0, 0], np.array(r, float), np.array(tt)
            top["foot_" + e], top["frot_" + e] = np.array([sg * 0.035, 0.050, 0.185]), np.array([46.0, 0, 0])
            low["foot_" + e] = np.array([sg * 0.012, 0, 0])
        dn = {a: b.copy() for a, b in off.items()}
        P = grounded(rig, keys(q, [(0.0, low), (0.22, off), (0.48, top), (0.76, dn)], loop=True))
        sd = 1 if t < k else -1
        P["head"] = P["head"] + [0, 0, 7 * sd * math.sin(math.pi * q)]
        P["rot"] = P["rot"] + [0, 10 * sd * math.sin(math.pi * q) ** 2, 0]
        P["blink"] = np.array(0.0)
        return P
    return dict(fn=fn, n=n, loop=True, air_frames=[int(k * 0.22) + 1, int(k * 0.76)])


def dance(rig, n=108):
    """Side steps with rolling arms, a disco point to both sides, a turn of the hips."""
    beat = n / 8.0

    def fn(t):
        b = t / beat                                                    # 0 .. 8 beats
        dip = abs(math.sin(math.pi * b)) ** 1.4                        # down on every beat
        P = relaxed(smile=1.1, jaw=5, brow=0.8)
        part = 0 if b < 4 else 1
        q = b % 4
        side = s1(b / 2 - 0.25) if True else 0                       # hips left and right, two beats
        P["pos"] = np.array([0.052 * side, 0.004, -0.040 - 0.032 * (1 - dip)])
        P["rot"] = np.array([4, 8 * side, -9 * side])
        P["spine"] = np.array([0, -4 * side, 9 * side])
        P["chest"] = np.array([-2 - 3 * dip, -8 * side, 6 * side])
        P["neck"] = np.array([0, 0, -2 * side])
        P["head"] = np.array([-2 + 5 * (1 - dip), 8 * side, -6 * side])
        for e, sg in SIDES:
            up = max(-sg * side, 0)                                     # the free foot taps
            P["foot_" + e] = np.array([sg * 0.030, 0, 0.0])
            f, r, tt = planted(rig, 0.0, 34 * up ** 1.3)
            P["foot_" + e] = np.array(f) + [sg * 0.032, 0, 0]
            P["frot_" + e], P["toe_" + e] = np.array([r[0], sg * 12, 0.0]), np.array(tt)
            P["knee_" + e] = np.array(12.0 + 10 * up)
        # arms: first they roll round each other, then they point up to one side and the other
        roll = dict(ik_b=1.0, in_b=0.0)
        a = TAU * b
        A = {k2: v.copy() for k2, v in P.items()}
        B = {k2: v.copy() for k2, v in P.items()}
        for e, sg in SIDES:
            A["ik_" + e], A["in_" + e] = np.array(1.0), np.array(0.0)
            ph = a + (0 if sg > 0 else math.pi)
            A["to_" + e] = np.array([sg * 0.045, -0.215 - 0.052 * math.cos(ph), 0.055 + 0.060 * math.sin(ph)])
            A["pole_" + e] = np.array([sg * 1.0, 0.15, -0.25])
            A["hand_" + e] = np.array([10, 0, 60])
            A["fist_" + e], A["thumb_" + e] = np.array(0.85), np.array(0.8)
            s2 = -side * sg                                             # > 0: this arm is the one up
            u = sm((s2 + 0.55) / 1.3)
            B["arm_" + e] = np.array([28 + 36 * u, 34 + 104 * u, 30 * u, 62 - 46 * u])
            B["hand_" + e] = np.array([0, 0, 50])
            B["fist_" + e], B["index_" + e], B["thumb_" + e] = np.array(0.9), np.array(0.95 * u), np.array(0.8)
            B["clav_" + e] = np.array([12 * u, 0])
        del roll
        w = sm((b - 3.4) / 1.0) * (1 - sm((b - 7.2) / 0.8)) if b > 3.4 else 0.0
        P = mix(A, B, w)
        P["blink"] = np.array(blinks(t, [50, 97], n))
        return P
    return dict(fn=fn, n=n, loop=True)


def point(rig, n=70):
    """Points ahead, shakes the finger at it twice, looks back with a grin."""
    up = relaxed(rot=(2, 8, -1), spine=(1, 3, 0), chest=(2, 8, 2), neck=(-2, -6, 0), head=(-3, -10, 3), smile=0.9, jaw=6, brow=1.0, pos=(-0.008, -0.010, -0.005))
    up["arm_r"], up["hand_r"], up["fist_r"], up["index_r"], up["thumb_r"], up["clav_r"] = np.array([86, 6, 4, 8.0]), np.array([0, 4, 62.0]), np.array(0.92), np.array(1.0), np.array(0.75), np.array([6, 12.0])
    back = {k: v.copy() for k, v in up.items()}
    back["arm_r"], back["jaw"] = np.array([74, 8, 4, 34.0]), np.array(1.0)
    wind = relaxed(chest=(-3, -8, 0), smile=0.5, brow=0.5)
    wind["arm_r"] = np.array([20, 14, 10, 80.0])
    ks = [(0, relaxed()), (7, wind), (15, up), (24, back), (31, up), (39, back), (46, up), (56, up), (66, relaxed())]

    def fn(t):
        P = keys(t, ks, loop=True, n=n)
        P["blink"] = np.array(blinks(t, [11, 60], n))
        P["head"] = P["head"] + [0, 14 * math.exp(-((t - 53) / 5.0) ** 2), 0]
        return P
    return dict(fn=fn, n=n, loop=True, hold=[15, 56])


def talk(rig, n=150, big=1.0, hips=1.0):
    """Tells a story with both hands: opens them, counts, points at himself, nods."""
    c = relaxed(foot_b=(0.010, 0, 0))
    # positions of the wrists in front of the chest: (left, right)
    K = [
        (0, (0.140, -0.170, -0.085), (0.140, -0.165, -0.095), 50, 46, 0.25, 0.25),
        (14, (0.225, -0.215, 0.050), (0.220, -0.210, 0.040), -88, -86, 0.06, 0.06),        # "you know what?" palms up and out
        (26, (0.235, -0.200, 0.010), (0.225, -0.205, 0.020), -90, -84, 0.10, 0.06),
        (40, (0.120, -0.190, -0.060), (0.095, -0.215, 0.085), 40, 20, 0.30, 0.55),         # one hand up, the finger
        (52, (0.120, -0.185, -0.075), (0.110, -0.225, 0.135), 40, 25, 0.30, 0.60),
        (64, (0.125, -0.190, -0.060), (0.100, -0.215, 0.080), 36, 20, 0.25, 0.60),
        (78, (0.035, -0.155, 0.030), (0.130, -0.180, -0.060), 70, 40, 0.15, 0.25),          # hand on the heart
        (92, (0.045, -0.155, 0.020), (0.205, -0.215, 0.030), 66, -80, 0.15, 0.08),
        (108, (0.250, -0.150, 0.075), (0.250, -0.150, 0.070), -30, -30, 0.02, 0.02),             # so big!
        (122, (0.262, -0.140, 0.100), (0.262, -0.140, 0.095), -40, -40, 0.02, 0.02),
        (136, (0.160, -0.180, -0.050), (0.155, -0.175, -0.060), 30, 30, 0.18, 0.18),
    ]
    idx = {40: 0.9, 52: 1.0, 64: 0.9}
    ks = []
    for t, l, r, pl, pr, fl, fr in K:
        ks.append((t * n / 150.0, dict(l=np.array(l), r=np.array(r), pl=np.array(float(pl)), pr=np.array(float(pr)), fl=np.array(fl), fr=np.array(fr), ix=np.array(idx.get(t, 0.0)))))

    def fn(t):
        p = t / n
        q = keys(t, ks, loop=True, n=n)
        P = {k: v.copy() for k, v in c.items()}
        bob = s1(5 * p)
        P["pos"] = np.array([0.016 * hips * s1(p), 0, -0.0055 - 0.0015 * abs(s1(p)) + 0.002 * bob])
        P["rot"] = np.array([1.5, 4 * s1(p, 0.1), -2.5 * s1(p) * hips])
        P["spine"] = np.array([1 + 1.5 * s1(2 * p, 0.2), 2 * s1(p, 0.1), 2 * s1(p)])
        P["chest"] = np.array([0.5 + 2.0 * s1(2 * p, 0.12), 5 * s1(2 * p, 0.3), 1.6 * s1(p)])
        P["neck"] = np.array([1 + 1.5 * bob, 3 * s1(2 * p, 0.25), 0])
        P["head"] = np.array([-1 + 3.2 * s1(5 * p, -0.08) + 2 * s1(3 * p), 7 * s1(2 * p, 0.2), 5 * s1(3 * p, 0.4)])
        for e, sg, w, pr, fi in (("l", 1, q["l"], q["pl"], q["fl"]), ("r", -1, q["r"], q["pr"], q["fr"])):
            P["ik_" + e], P["in_" + e] = np.array(1.0), np.array(0.0)
            P["to_" + e] = np.array([sg * (0.10 + (w[0] - 0.10) * big), w[1], w[2] + 0.004 * s1(5 * p, 0.1 * sg)])
            P["pole_" + e] = np.array([sg * 0.75, 0.45, -0.75])
            P["hand_" + e] = np.array([-6 + 8 * s1(5 * p, 0.2), 0, float(pr)])
            P["fist_" + e] = fi
            P["spread_" + e] = np.array(0.5 * (1 - float(fi)))
        P["index_r"] = q["ix"]
        # the mouth: syllables, with pauses for breath
        sy = abs(s1(9 * p * 0.5)) ** 0.8 * (0.55 + 0.45 * s1(4 * p, 0.3)) * (0 if 0.467 < p < 0.507 or p > 0.96 or p < 0.02 else 1)
        P["jaw"] = np.array(1.0 + 11 * max(sy, 0))
        P["smile"] = np.array(0.5 + 0.3 * s1(2 * p))
        P["brow"] = np.array(0.5 + 0.7 * s1(3 * p, 0.1))
        P["blink"] = np.array(blinks(t, [10, 47, 74, 118, 121], n))
        return P
    return dict(fn=fn, n=n, loop=True)


# ---------------------------------------------------------------- sitting
SEAT = 0.25                          # height of the seat above the pivot
WHEEL = dict(at=(0, -0.262, 0.590), r=0.100, tilt=28)      # the steering wheel: its middle, radius and how far it leans back from upright


def seated(**kw):
    b = dict(legfk=1, pos=(0, 0.055, SEAT + 0.082 - 0.570), rot=(-9, 0, 0), spine=(3, 0, 0), chest=(4, 0, 0), neck=(1, 0, 0), head=(0, 0, 0), leg_b=(86, 7, 0, 58, -6), smile=0.6)
    b.update(kw)
    return pose(**b)


def wheel_hand(turn, sg, spread=76):
    """Where a hand holds the wheel when it is turned (degrees, + = to the left): a place at ten to two."""
    a = math.radians(spread * sg - turn)                         # from the top, clockwise seen by the driver's left +x
    x, z = math.sin(a) * WHEEL["r"], math.cos(a) * WHEEL["r"]
    t = math.radians(WHEEL["tilt"])
    c = np.array(WHEEL["at"])
    # the wrist is a hand behind the rim
    return c + np.array([x * 1.0, -z * math.sin(t), z * math.cos(t)]) + np.array([sg * 0.010, 0.058, -0.010])


def driver(turn, t=0.0, n=60):
    p = t / n
    P = seated(ik_b=1.0, in_b=1.0, pole_b=(0.75, 0.3, -0.8), fist_b=0.80, thumb_b=0.55)
    for e, sg in SIDES:
        P["to_" + e] = wheel_hand(turn, sg)
        P["hand_" + e] = np.array([-4, 14 - sg * turn * 0.20, 62])
    P["rot"] += [0.6 * s1(2 * p), 0, -0.06 * turn]
    P["chest"] += [0.8 * s1(p), 0.05 * turn, -0.08 * turn]
    P["head"] += [1.0 * s1(2 * p, 0.2), 0.16 * turn, -0.10 * turn]
    P["gaze"] = np.array([0.14 * turn, 0.0])
    return P


def drive(rig, n=60):
    """Driving straight on, with the small movements of a wheel that is never still."""
    def fn(t):
        p = t / n
        P = driver(5.0 * s1(p) + 2.5 * s1(3 * p, 0.2), t, n)
        P["pos"] += [0, 0, 0.0025 * s1(4 * p)]
        P["blink"] = np.array(blinks(t, [34], n))
        P["head"] += [0, 3 * s1(p, 0.1), 0]
        return P
    return dict(fn=fn, n=n, loop=True, seat=SEAT + 0.03)


def steer(rig, n=31):
    """Not a movement but a range: frame 0 = the wheel fully to the left, 15 = straight, 30 = fully to the right."""
    return dict(fn=lambda t: driver(62.0 * (1 - t / 15.0), 0, 60), n=n, loop=False, seat=SEAT + 0.03)


def passenger(rig, n=90):
    """Sits and holds on: one hand at the side of the seat, one at the edge of the car, looks about and enjoys it."""
    def fn(t):
        p = t / n
        j = 0.004 * s1(4 * p) + 0.003 * s1(7 * p, 0.3)
        P = seated(ik_b=1.0, in_b=1.0, smile=1.1, jaw=5 + 4 * s1(p, 0.2), brow=0.8, leg_l=(84, 6, 0, 64, -2), leg_r=(88, 9, 0, 52, -8))
        P["pos"] += [0.004 * s1(p), 0, j]
        P["rot"] += [0, 0, 3 * s1(p)]
        P["chest"] += [0, 5 * s1(p, 0.1), -3 * s1(p)]
        P["neck"] = np.array([0, 8 * s1(p, 0.05), 0])
        P["head"] = np.array([-2 + 3 * s1(2 * p), 17 * s1(p), -2 * s1(p)])
        P["gaze"] = np.array([10 * s1(p, 0.04), 0])
        P["to_l"], P["to_r"] = np.array([0.205, -0.065, 0.352 + j]), np.array([-0.165, -0.215, 0.520 + j])
        P["pole_l"], P["pole_r"] = np.array([0.8, 0.7, 0.0]), np.array([-0.8, 0.2, -0.8])
        P["hand_l"], P["hand_r"] = np.array([8, 0, 40.0]), np.array([12, 0, 86.0])
        P["fist_l"], P["fist_r"], P["thumb_l"], P["thumb_r"] = np.array(0.55), np.array(0.72), np.array(0.4), np.array(0.5)
        P["blink"] = np.array(blinks(t, [25, 70], n))
        return P
    return dict(fn=fn, n=n, loop=True, seat=SEAT + 0.03)


HERO = [("idle", idle), ("walk", walk), ("run", run), ("sprint", lambda r: run(r, n=15, speed=5.2, lean=17, bounce=0.026, low=0.030, ahead=0.38, curl=72, wide=24, stance=0.205, push=60, arm=66, elbow=96, lift=0.22, high=0.08)), ("jump", jump), ("air", air), ("land", land),
        ("fall", fall), ("chute", chute), ("tread", tread), ("crawl", crawl), ("dive", dive), ("wave", wave), ("cheer", cheer), ("dance", dance), ("point", point), ("talk", talk), ("drive", drive), ("steer", steer), ("ride", passenger)]


# ================================================================ frames, swinging parts, textures
def bake(rig, table, swing=True):
    """All clips of a figure: (matrices (rows, bones, 3, 4) in the sculpt's space, clip list with first rows)."""
    import swing as sw
    S = R.Solver(rig)
    rows, out, at = [], [], 0
    for name, make in table:
        c = make(rig)
        S.over = 0.0
        M, marks = [], []
        for t in range(c["n"]):
            M.append(S.solve(c["fn"](t)))
            marks.append({k: np.array(v) for k, v in S.at.items()})
        M = np.stack(M)
        if swing and (rig.chains or rig.cape is not None):
            sw.swing(rig, M, c)
        # one row more: the first again when it loops, the last when it does not, so a row halfway between frames is always there
        M = np.concatenate([M, M[:1] if c["loop"] else M[-1:]])
        info = dict(name=name, first=at, frames=c["n"], loop=bool(c["loop"]), speed=round(float(c.get("speed", 0.0)), 3), over=round(S.over, 4))
        for k in ("hold", "air_frames"):
            if k in c:
                info[k] = c[k]
        rows.append(M)
        out.append(info)
        at += len(M)
        c["marks"] = marks
    return np.concatenate(rows), out


HEADSIDE = ["head", "jaw", "smile_l", "smile_r", "lidu_l", "lidu_r", "lidd_l", "lidd_r", "eye_l", "eye_r", "brow_l", "brow_r", "tail1", "tail2", "tail3", "back1", "back2", "plait1_l", "plait2_l", "plait1_r", "plait2_r"]


def tuck(M, rig):
    """A short, full neck: the head and all that hangs on it sink along the neck. The hero's own is done in IslandAlive.cpp (Joint)."""
    M = M.copy()
    down = M[:, R.BI["neck"], :, 2] * -(0.028 if rig.kind == "child" else 0.016) * rig.k
    at = M[..., 3]                                        # a view: where every bone is
    at[:, [R.BI[b] for b in HEADSIDE]] += down[:, None, :]
    return M


def to_unreal(M):
    """Bone matrices for Unreal's local space: centimetres, y the other way."""
    F = np.diag([1.0, -1.0, 1.0])
    o = np.zeros(M.shape, np.float32)
    o[..., :3] = F @ M[..., :3] @ F
    o[..., 3] = (M[..., 3] @ F) * 100.0
    return o


def write_exr(path, M):
    """Rows of frames, three texels a bone (the rows of its matrix), 32 bit: no rounding in fingers and faces."""
    import bpy
    f, b = M.shape[:2]
    a = M.reshape(f, b * 3, 4)
    im = bpy.data.images.new("bones", b * 3, f, alpha=True, float_buffer=True, is_data=True)
    im.alpha_mode = "CHANNEL_PACKED"
    im.pixels.foreach_set(np.ascontiguousarray(a[::-1], np.float32).ravel())     # row 0 on top
    sc = bpy.data.scenes.new("_exr")
    st = sc.render.image_settings
    st.file_format, st.color_mode, st.color_depth = "OPEN_EXR", "RGBA", "32"
    if hasattr(st, "exr_codec"):
        st.exr_codec = "ZIP"
    sc.view_settings.view_transform = "Raw" if "Raw" in [v.identifier for v in type(sc.view_settings).bl_rna.properties["view_transform"].enum_items] else "Standard"
    im.save_render(path, scene=sc)
    bpy.data.scenes.remove(sc)
    bpy.data.images.remove(im)
    # read it back: what the engine gets must be what was put in
    im = bpy.data.images.load(path)
    im.alpha_mode = "CHANNEL_PACKED"
    im.colorspace_settings.name = "Non-Color"
    q = np.empty(f * b * 12, np.float32)
    im.pixels.foreach_get(q)
    bpy.data.images.remove(im)
    err = float(np.abs(q.reshape(f, b * 3, 4)[::-1] - a).max())
    if err > 1e-3:
        raise RuntimeError(f"bone texture {path}: off by {err}")
    return err


def main(out, root):
    import hero
    rig, _ = hero.rig()
    import more
    M, info = bake(rig, HERO + more.HERO)
    e = write_exr(os.path.join(out, "hero_bones.exr"), to_unreal(M))
    import asset
    np.save(os.path.join(asset.work(out), "hero_bones.npy"), M.astype(np.float32))
    with open(os.path.join(out, "hero_clips.json"), "w") as f:
        json.dump(dict(bones=R.BONES, rows=len(M), fps=FPS, clips=info, water=WATER, seat=SEAT, wheel=WHEEL, grip=GRIP, height=rig.height), f, indent=1)
    print(f"HERO clips: {len(info)} clips, {len(M)} rows, texture off by {e:.2g}", flush=True)
    for c in info:
        if c["over"] > 0.012:
            print(f"HERO   {c['name']}: a hand or foot falls {c['over'] * 100:.1f} cm short", flush=True)
