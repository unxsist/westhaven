"""The skeleton of every person: where the joints are, how skin and cloth follow them, and the solver that turns a pose into bones.

Axes: Blender's, metres, looking at -Y, up +Z, +X the figure's left. Bones are 3x4 matrices that take a point of the sculpt (arms held
45 degrees down, legs straight) to where it is in a frame. Between two bones of a limb sits a half bone (shoulder, elbow, wrist, hip,
knee, neck) that turns half as far: a bent elbow stays round instead of folding like paper.
"""
import math

import numpy as np

from geo import align, ramp, rot, rx, ry, rz, sm, unit

SIDES = (("l", 1), ("r", -1))
FINGERS = ("th", "in", "mi", "ri", "pi")


def _bones():
    b = ["pelvis", "spine", "chest", "neckmid", "neck", "head", "jaw", "smile_l", "smile_r", "lidu_l", "lidu_r", "lidd_l", "lidd_r", "eye_l", "eye_r", "brow_l", "brow_r"]
    for e, _ in SIDES:
        b += [x + "_" + e for x in ("clav", "shmid", "uarm", "elmid", "farm", "wrmid", "hand")]
        b += [f + n + "_" + e for f in FINGERS for n in ("1", "2")]
        b += [x + "_" + e for x in ("himid", "thigh", "knmid", "shin", "foot", "toe")]
    b += ["tail1", "tail2", "tail3", "back1", "back2", "plait1_l", "plait2_l", "plait1_r", "plait2_r"]
    b += [f"cape{r}{c}" for r in range(1, 5) for c in "lmr"]
    b += ["prop"]
    return b


BONES = _bones()
BI = {b: i for i, b in enumerate(BONES)}
NB = len(BONES)
BINDARM = 45.0


class Rig:
    """The joints of one figure. kind: child, man, woman."""

    def __init__(self, kind="child", height=1.30, head_k=1.0, arm=None, **over):
        self.kind, self.height = kind, height
        J = {}
        k = height / 1.30
        if kind == "child":
            z = dict(ankle=0.066, knee=0.318, hip=0.570, pelvis=0.600, spine=0.690, chest=0.790, clav=0.915, neck=0.948)
            hipw, shw, ua, fa = 0.064, 0.114, 0.180, 0.160
            self.foot = (0.052, 0.074, 0.128)     # heel behind, ball and tip before the ankle
            self.r = dict(uarm=0.034, elbow=0.0285, farm=0.029, wrist=0.0215, thigh=0.060, knee=0.043, calf=0.043, ankle=0.030, hand=0.93)
        else:
            k = height / 1.72
            m = kind == "man"
            z = dict(ankle=0.082, knee=0.470, hip=0.865, pelvis=0.905, spine=1.02, chest=1.145, clav=1.325, neck=1.372)
            hipw, shw, ua, fa = (0.086, 0.176, 0.272, 0.240) if m else (0.084, 0.146, 0.258, 0.228)
            self.foot = (0.070, 0.105, 0.178)
            self.r = dict(uarm=0.046, elbow=0.038, farm=0.039, wrist=0.028, thigh=0.084, knee=0.058, calf=0.056, ankle=0.039, hand=1.14) if m else \
                dict(uarm=0.037, elbow=0.031, farm=0.032, wrist=0.0235, thigh=0.084, knee=0.054, calf=0.052, ankle=0.036, hand=1.0)
        for n in z:
            z[n] *= k
        hipw, shw, ua, fa = hipw * k, shw * k, ua * k, fa * k
        self.foot = tuple(f * k for f in self.foot)
        for n in self.r:
            if n != "hand":
                self.r[n] *= k
        self.r["hand"] *= k
        for n, v in over.items():
            if n in self.r:
                self.r[n] = v
        self.k = k
        self.reach = k * (1.0 if kind == "child" else 1.5)
        self.sag = {"child": 13.0, "man": 7.0, "woman": 8.0}[kind]         # degrees the shoulders hang with the arms down
        self.head_k = head_k
        self.H0 = np.array([0.0, 0.010 * k, height - 0.385 * k])           # where head space sits
        J["pelvis"] = np.array([0, 0.004 * k, z["pelvis"]])
        J["spine"] = np.array([0, 0.008 * k, z["spine"]])
        J["chest"] = np.array([0, 0.012 * k, z["chest"]])
        J["neck"] = np.array([0, 0.016 * k, z["neck"]])
        J["head"] = self.H0 + np.array([0, 0.0, 0.118]) * head_k
        J["jaw"] = self.H0 + np.array([0, -0.030, 0.172]) * head_k
        a = math.radians(BINDARM)
        for e, s in SIDES:
            J["clav_" + e] = np.array([s * 0.018 * k, 0.0, z["clav"]])
            J["shoulder_" + e] = np.array([s * shw, 0.012 * k, z["clav"] - {"child": 0.004, "man": 0.030, "woman": 0.022}[kind] * k])
            J["elbow_" + e] = J["shoulder_" + e] + ua * np.array([s * math.sin(a), 0.030, -math.cos(a)])
            J["wrist_" + e] = J["elbow_" + e] + fa * np.array([s * math.sin(a), -0.090, -math.cos(a)])
            J["hip_" + e] = np.array([s * hipw, 0.004 * k, z["hip"]])
            J["knee_" + e] = np.array([s * (hipw + 0.004 * k), -0.004 * k, z["knee"]])
            J["ankle_" + e] = np.array([s * (hipw + 0.006 * k), 0.014 * k, z["ankle"]])
            y = J["ankle_" + e][1]
            J["heel_" + e] = np.array([s * (hipw + 0.002 * k), y + self.foot[0], 0.0])
            J["ball_" + e] = np.array([s * (hipw + 0.010 * k), y - self.foot[1], 0.016 * k])
            J["tip_" + e] = np.array([s * (hipw + 0.012 * k), y - self.foot[2], 0.0])
        self.J = J
        self.L = dict(uarm=np.linalg.norm(J["elbow_l"] - J["shoulder_l"]), farm=np.linalg.norm(J["wrist_l"] - J["elbow_l"]), thigh=np.linalg.norm(J["knee_l"] - J["hip_l"]),
                      shin=np.linalg.norm(J["ankle_l"] - J["knee_l"]))
        self.fingers = {}         # set by body.hands(): {"in1_l": joint, ...}
        self.palm = {}            # "l": rest frame of the hand
        self.eyes = None          # set by whoever puts the head on: (centres, radius)
        self.cape = None          # {"l": [5 points], "m": ..., "r": ...}
        self.chains = {}          # "tail": [points], "back": ..., "plait_l": ...
        self.propjoint = np.zeros(3)
        self._rest()

    def _rest(self):
        """The rest frames: what hangs straight down (0, 0, -1) with its front at -Y goes to where the bone is in the sculpt."""
        J = self.J
        F = {}
        for e, s in SIDES:
            d = unit(J["elbow_" + e] - J["shoulder_" + e])
            F["uarm_" + e] = align(ry(-s * BINDARM) @ np.array([0, 0, -1.0]), d) @ ry(-s * BINDARM)
            F["farm_" + e] = align(d, unit(J["wrist_" + e] - J["elbow_" + e])) @ F["uarm_" + e]
            F["hand_" + e] = self.palm.get(e, F["farm_" + e])
            F["thigh_" + e] = align((0, 0, -1.0), unit(J["knee_" + e] - J["hip_" + e]))
            F["shin_" + e] = align(F["thigh_" + e] @ np.array([0, 0, -1.0]), unit(J["ankle_" + e] - J["knee_" + e])) @ F["thigh_" + e]
        self.F = F

    # ------------------------------------------------------------ weights
    def weights(self, P, mode="cloth", trunk_only=False):
        """How points of the body, or of cloth around it, follow the bones: (n, NB)."""
        P = np.asarray(P, np.float64)
        J, k, r = self.J, self.k, self.r
        W = np.zeros((len(P), NB))
        z, x = P[:, 2], P[:, 0]

        def half(a):
            return np.maximum(0, 1 - 2 * a), 1 - np.abs(2 * a - 1), np.maximum(0, 2 * a - 1)
        # trunk, by height
        a1 = ramp(z, J["spine"][2] - 0.045 * k, J["spine"][2] + 0.045 * k)
        a2 = ramp(z, J["chest"][2] - 0.05 * k, J["chest"][2] + 0.05 * k)
        zn = z + 0.35 * (P[:, 1] - J["neck"][1])          # the neck leans forward
        zn0, zn1 = J["neck"][2] - 0.012 * k, J["head"][2] + 0.006
        an = np.clip((zn - zn0) / (zn1 - zn0), 0, 1)
        tr = {"pelvis": 1 - a1, "spine": a1 * (1 - a2), "chest": a1 * a2}
        up = tr["chest"].copy()
        near = 1 - ramp(np.hypot(x, P[:, 1] - 0.01), 0.075 * k + 0.02, 0.12 * k + 0.03)
        an = an * near
        n0, n1, n2 = np.maximum(0, 1 - 2 * an), 1 - np.abs(2 * an - 1), np.maximum(0, 2 * an - 1)
        tr["chest"], tr["neck"], tr["head"] = up * n0, up * n1, up * n2
        left = 1.0
        for e, s in SIDES:
            # the shoulder blade takes the outer chest along
            c = ramp(s * x, 0.030 * k, 0.095 * k) * ramp(z, J["clav_" + e][2] - 0.085 * k, J["clav_" + e][2] - 0.015 * k) * n0
            cl = tr["chest"] * c * 0.75
            # the arm
            sh, el, wr = J["shoulder_" + e], J["elbow_" + e], J["wrist_" + e]
            d1, d2 = unit(el - sh), unit(wr - el)
            t = (P - sh) @ d1
            off = np.linalg.norm(P - sh - np.clip(t, 0, None)[:, None] * d1, axis=1)
            rr = r["uarm"] + 0.012 * k
            w = 0.052 * k
            # under the arm the flank is near: it stays with the trunk, or the shirt becomes a wing when the arm goes up
            g_ = unit(np.array([-s, 0, 0]) - d1 * (-s * d1[0]))
            u = np.clip(((P - sh) @ g_) / np.maximum(off, 1e-6), 0, 1)
            a = ramp(t, -w, w * 1.05) * (1 - ramp(off, rr * (1.35 - 0.25 * u), rr * (2.4 - 0.85 * u)))
            lim = rr * (1.9 - 0.34 * u) + 0.25 * (t - 0.11 * k)
            a = np.where(t > 0.11 * k, 1 - ramp(off, lim * (1 - 0.18 * u), lim * 1.06), a) if not trunk_only else a * 0.55 * (t < 0.12 * k)
            q0, q1, q2 = half(a)
            arm = {}
            nb = unit(d1 + d2)
            te = (P - el) @ nb
            b = ramp(te, -r["elbow"] * 1.45, r["elbow"] * 1.45)
            b0, b1, b2 = half(b)
            tw = np.clip(((P - el) @ d2) / self.L["farm"], 0, 1.2)
            c_ = ramp(tw, 0.45, 1.02)
            c0, c1, c2 = half(c_)
            arm["uarm_" + e] = b0
            arm["elmid_" + e] = b1
            arm["farm_" + e] = b2 * c0
            arm["wrmid_" + e] = b2 * c1
            arm["hand_" + e] = b2 * c2
            rest = q0
            W[:, BI["clav_" + e]] += cl * rest
            tr["chest"] = tr["chest"] * (1 - c * 0.75)
            for b_ in list(tr):
                tr[b_] = tr[b_] * rest
            W[:, BI["shmid_" + e]] += q1
            for b_, v in arm.items():
                W[:, BI[b_]] += v * q2
            for e2, _ in SIDES:
                if e2 != e:
                    W[:, BI["clav_" + e2]] *= rest
            left = left * rest
        # the legs
        hz = J["hip_l"][2]
        drop = ramp(-(z - hz) + 0.22 * np.maximum(np.abs(x) - J["hip_l"][0], 0) - 0.05 * np.abs(P[:, 1]), -0.052 * k, 0.062 * k)
        for e, s in SIDES:
            # in the seat the two legs share, below the crotch each keeps its own cloth
            wd = np.interp(hz + CROTCH * k - z, [-0.030 * k, 0.018 * k], [0.018 * k, 0.0022 * k])
            side = ramp(s * x, -wd, wd)
            a = drop * side
            hp, kn, an_ = J["hip_" + e], J["knee_" + e], J["ankle_" + e]
            q0, q1, q2 = half(drop)
            kz = ramp(-(z - kn[2]), -r["knee"] * 1.35, r["knee"] * 1.35)
            b0, b1, b2 = half(kz)
            fz = ramp(-(z - an_[2]) + 0.55 * np.maximum(an_[1] - 0.03 * k - P[:, 1], 0), -0.022 * k, 0.020 * k)
            ty = ramp(-(P[:, 1] - J["ball_" + e][1]), -0.020 * k, 0.020 * k) * fz
            if mode == "boot":
                pass
            base = left * side
            W[:, BI["himid_" + e]] += base * q1 * tr_sum(tr, left)
            W[:, BI["thigh_" + e]] += base * q2 * b0
            W[:, BI["knmid_" + e]] += base * q2 * b1
            W[:, BI["shin_" + e]] += base * q2 * b2 * (1 - fz)
            W[:, BI["foot_" + e]] += base * q2 * b2 * fz * (1 - ty)
            W[:, BI["toe_" + e]] += base * q2 * b2 * fz * ty
            del a, hp
        q0 = np.maximum(0, 1 - 2 * drop)
        for b_, v in tr.items():
            W[:, BI[b_]] += v * q0
        W /= np.maximum(W.sum(1, keepdims=True), 1e-9)
        return W

    def one(self, P, bone):
        W = np.zeros((len(P), NB))
        W[:, BI[bone]] = 1
        return W


CROTCH = -0.052                            # where the legs part, from the hips (times the size)


def tr_sum(tr, left):
    return 1.0


def top4(W):
    """The four strongest bones of every point, packed as index + weight (0 .. 0.999): what the material reads."""
    W = np.asarray(W, np.float64)
    i = np.argsort(-W, 1)[:, :4]
    w = np.take_along_axis(W, i, 1)
    w[w < 0.004] = 0
    w /= np.maximum(w.sum(1, keepdims=True), 1e-9)
    W2 = np.zeros_like(W)
    np.put_along_axis(W2, i, w, 1)
    return i, w, W2


def skin(V, W, M):
    """V (n, 3), W (n, bones), M (frames, bones, 3, 4) or (bones, 3, 4) -> moved points."""
    one = M.ndim == 3
    if one:
        M = M[None]
    Vh = np.concatenate([V, np.ones((len(V), 1))], 1)
    used = np.flatnonzero(W.max(0) > 1e-6)
    out = np.zeros((len(M), len(V), 3))
    for b in used:
        m = np.flatnonzero(W[:, b] > 1e-6)
        out[:, m] += W[m, b][None, :, None] * np.einsum("fij,vj->fvi", M[:, b], Vh[m])
    return out[0] if one else out


# ---------------------------------------------------------------- poses
ZERO = {
    "pos": (0, 0, 0), "rot": (0, 0, 0), "spine": (0, 0, 0), "chest": (0, 0, 0), "neck": (0, 0, 0), "head": (0, 0, 0),
    "clav_l": (0, 0), "clav_r": (0, 0),
    # arms by angles: forward swing, out to the side, twist, elbow
    "arm_l": (0, 8, 0, 14), "arm_r": (0, 8, 0, 14),
    # arms by a point: where the wrist goes (metres for a child of 1.30, in the frame of `reachin`: 0 chest, 1 world, 2 head), how much, and where the elbow points
    "to_l": (0, 0, 0), "to_r": (0, 0, 0), "ik_l": 0.0, "ik_r": 0.0, "pole_l": (0.6, 0.6, -0.6), "pole_r": (-0.6, 0.6, -0.6), "in_l": 0.0, "in_r": 0.0,
    # hands: bend towards the palm, to the side (thumb up), turned (0 palm to the body, 90 palm back)
    "hand_l": (0, 0, 10), "hand_r": (0, 0, 10),
    # or by what the palm looks at: a direction (in the frame of `in`; its length is how much it counts, 0 .. 1) and how much of it the wrist
    # may do by bending. The forearm turns no further than a forearm can.
    "aim_l": (0, 0, 0, 0), "aim_r": (0, 0, 0, 0),
    # fingers: curl of the four, thumb, spread, index straight
    "fist_l": 0.22, "fist_r": 0.22, "thumb_l": 0.2, "thumb_r": 0.2, "spread_l": 0.0, "spread_r": 0.0, "index_l": 0.0, "index_r": 0.0, "mid_l": 0.0, "mid_r": 0.0,
    # legs: the foot is placed (offset from where it stands, metres for a child) and the knee follows; or by angles: forward, out, twist, knee, foot down
    "foot_l": (0, 0, 0), "foot_r": (0, 0, 0), "frot_l": (0, 0, 0), "frot_r": (0, 0, 0), "toe_l": 0.0, "toe_r": 0.0, "knee_l": 8.0, "knee_r": 8.0,
    "leg_l": (0, 4, 0, 5, 0), "leg_r": (0, 4, 0, 5, 0), "legfk": 0.0,
    # the face
    "blink": 0.0, "gaze": (0, 0), "jaw": 0.0, "smile": 0.0, "brow": 0.0, "browtilt": 0.0,
}


def pose(*base, **kw):
    """A pose: the standing one, or a copy of `base`, with changes. Values for the left side can be given for both with the suffix _b:
    arm_b=(...) sets arm_l and arm_r."""
    p = {k: np.asarray(v, float) for k, v in ZERO.items()} if not base else {k: v.copy() for k, v in base[0].items()}
    for k, v in kw.items():
        if k.endswith("_b"):
            v = np.asarray(v, float)
            p[k[:-2] + "_l"] = v.copy()
            w = v.copy()
            if k in ("to_b", "pole_b", "foot_b", "aim_b"):
                w[0] = -w[0]
            p[k[:-2] + "_r"] = w
        else:
            if k not in p:
                raise KeyError(k)
            p[k] = np.asarray(v, float)
    return p


def mirror(p):
    q = {}
    for k, v in p.items():
        v = v.copy()
        if k in ("pos",):
            v[0] = -v[0]
        elif k in ("rot", "spine", "chest", "neck", "head"):
            v[1:] = -v[1:]
        elif k == "gaze":
            v[0] = -v[0]
        n = k
        if k.endswith("_l"):
            n = k[:-2] + "_r"
        elif k.endswith("_r"):
            n = k[:-2] + "_l"
        if n[:-2] in ("to", "pole", "foot", "aim"):
            v[0] = -v[0]
        q[n] = v
    return q


def mix(a, b, t):
    return {k: a[k] * (1 - t) + b[k] * t for k in a}


def add(a, **kw):
    """The pose with amounts added."""
    p = {k: v.copy() for k, v in a.items()}
    for k, v in kw.items():
        if k.endswith("_b"):
            v = np.asarray(v, float)
            w = v.copy()
            if k in ("to_b", "pole_b", "foot_b", "aim_b"):
                w[0] = -w[0]
            p[k[:-2] + "_l"] = p[k[:-2] + "_l"] + v
            p[k[:-2] + "_r"] = p[k[:-2] + "_r"] + w
        else:
            p[k] = p[k] + np.asarray(v, float)
    return p


def keys(t, ks, loop=True, n=1.0):
    """A pose at time t from key poses [(time, pose), ...] through a smooth curve that does not overshoot (per value)."""
    T = np.array([k[0] for k in ks], float)
    m = len(ks)
    if loop:
        t = t % n
    else:
        t = min(max(t, T[0]), T[-1])
    i = int(np.searchsorted(T, t, "right")) - 1
    if loop:
        idx = [(i - 1) % m, i % m, (i + 1) % m, (i + 2) % m]
        tt = [T[idx[0]] - (n if i - 1 < 0 else 0), T[idx[1]] - (n if i < 0 else 0), T[idx[2]] + (n if i + 1 >= m else 0), T[idx[3]] + (n if i + 2 >= m else 0)]
    else:
        i = min(i, m - 2)
        idx = [max(i - 1, 0), i, i + 1, min(i + 2, m - 1)]
        tt = [T[j] for j in idx]
    h = tt[2] - tt[1]
    u = (t - tt[1]) / max(h, 1e-9)
    out = {}
    h00, h10, h01, h11 = 2 * u ** 3 - 3 * u ** 2 + 1, u ** 3 - 2 * u ** 2 + u, -2 * u ** 3 + 3 * u ** 2, u ** 3 - u ** 2
    for k in ks[0][1]:
        p0, p1, p2, p3 = (ks[j][1][k] for j in idx)
        d1 = (p2 - p1) / max(h, 1e-9)
        d0 = (p1 - p0) / max(tt[1] - tt[0], 1e-9) if tt[1] > tt[0] else d1 * 0
        d2 = (p3 - p2) / max(tt[3] - tt[2], 1e-9) if tt[3] > tt[2] else d1 * 0
        m1 = np.where(d0 * d1 > 0, 2 * d0 * d1 / np.where(np.abs(d0 + d1) < 1e-12, 1, d0 + d1), 0)
        m2 = np.where(d1 * d2 > 0, 2 * d1 * d2 / np.where(np.abs(d1 + d2) < 1e-12, 1, d1 + d2), 0)
        out[k] = h00 * p1 + h10 * h * m1 + h01 * p2 + h11 * h * m2
    return out


def E3(a):
    """pitch (forward), yaw (to his left), roll (to his left)."""
    return rz(a[1]) @ ry(a[2]) @ rx(a[0])


def half_rot(Ra, Rb):
    """Halfway between two rotations."""
    D = Ra.T @ Rb
    c = min(max((np.trace(D) - 1) / 2, -1.0), 1.0)
    a = math.degrees(math.acos(c))
    if a < 1e-6:
        return Ra
    if a > 179.0:
        return Ra
    ax = np.array([D[2, 1] - D[1, 2], D[0, 2] - D[2, 0], D[1, 0] - D[0, 1]])
    return Ra @ rot(ax, a / 2)


def ik2(a, c, l1, l2, pole):
    v = c - a
    d = float(np.linalg.norm(v))
    al = v / max(d, 1e-9)
    d = min(max(d, abs(l1 - l2) + 1e-3), (l1 + l2) * 0.9995)
    x = (l1 * l1 - l2 * l2 + d * d) / (2 * d)
    h = math.sqrt(max(l1 * l1 - x * x, 0.0))
    p = np.asarray(pole, float) - (np.asarray(pole, float) @ al) * al
    p = unit(p) if np.linalg.norm(p) > 1e-6 else np.array([0, -1.0, 0])
    return a + al * x + p * h, a + al * d


DOWN = np.array([0, 0, -1.0])
TURN = 92.0                                # degrees: how far a forearm turns the palm in or out


def limb_frame(d, front):
    """The rotation that takes (0,0,-1) to d and (0,-1,0) as close as can be to `front`."""
    d = unit(d)
    f = np.asarray(front, float)
    f = f - (f @ d) * d
    f = unit(f) if np.linalg.norm(f) > 1e-6 else unit(np.cross(d, (1.0, 0, 0)))
    z = -d
    y = -f
    return np.stack([np.cross(y, z), y, z], 1)


class Solver:
    def __init__(self, rig):
        self.rig = rig
        rig._rest()
        self.over = 0.0

    def solve(self, p):
        """One pose -> (NB, 3, 4)."""
        G, J = self.rig, self.rig.J
        k = G.reach                                  # poses are in metres for a child of 1.30
        M = np.zeros((NB, 3, 4))
        M[:, :3, :3] = np.eye(3)
        at = {}

        def put(b, R, rest, new):
            M[BI[b], :, :3] = R
            M[BI[b], :, 3] = new - R @ rest
        Rp = E3(p["rot"])
        pel = J["pelvis"] + p["pos"] * k
        put("pelvis", Rp, J["pelvis"], pel)
        Rs = Rp @ E3(p["spine"])
        sp = pel + Rp @ (J["spine"] - J["pelvis"])
        put("spine", Rs, J["spine"], sp)
        Rc = Rs @ E3(p["chest"])
        ch = sp + Rs @ (J["chest"] - J["spine"])
        put("chest", Rc, J["chest"], ch)
        Rn = Rc @ E3(p["neck"])
        nk = ch + Rc @ (J["neck"] - J["chest"])
        put("neck", Rn, J["neck"], nk)
        put("neckmid", half_rot(Rc, Rn), J["neck"], nk)
        Rh = Rn @ E3(p["head"])
        hd = nk + Rn @ (J["head"] - J["neck"])
        put("head", Rh, J["head"], hd)
        at.update(pelvis=pel, spine=sp, chest=ch, neck=nk, head=hd, Rp=Rp, Rc=Rc, Rh=Rh, Rs=Rs)

        def onhead(q):
            return hd + Rh @ (q - J["head"])
        put("jaw", Rh @ rx(float(p["jaw"])), J["jaw"], onhead(J["jaw"]))
        hk = G.head_k
        for e, s in SIDES:
            sml = float(p["smile"])
            put("smile_" + e, Rh, np.zeros(3), onhead(np.zeros(3) + hk * sml * np.array([s * 0.0035, 0.0015, 0.0055])))
            put("brow_" + e, Rh @ np.eye(3), np.zeros(3), onhead(hk * np.array([0, -0.0005, 0.001]) * float(p["brow"])))
            if G.eyes is not None:
                c = G.eyes[0] if s > 0 else G.eyes[1]
                put("eye_" + e, Rh @ rz(float(p["gaze"][0])) @ rx(-float(p["gaze"][1])), c, onhead(c))
                b = float(np.clip(p["blink"], -0.3, 1.0))
                put("lidu_" + e, Rh @ rx(b * G.lid[0]), c, onhead(c))
                put("lidd_" + e, Rh @ rx(-b * G.lid[1]), c, onhead(c))
                if float(p["browtilt"]):
                    bc = c + np.array([0, -0.02, 0.05]) * hk
                    put("brow_" + e, Rh @ ry(s * float(p["browtilt"])), bc, onhead(bc + hk * np.array([0, -0.0005, 0.001]) * float(p["brow"])))
        for e, s in SIDES:
            up, fwd = p["clav_" + e]
            Rcl = Rc @ ry(-s * up) @ rz(-s * fwd)
            cl = ch + Rc @ (J["clav_" + e] - J["chest"])
            sh = cl + Rcl @ (J["shoulder_" + e] - J["clav_" + e])
            fl, ab, tw, bend = p["arm_" + e]
            U = Rcl @ rx(-fl) @ ry(-s * ab) @ rz(-s * tw)
            if G.sag:
                # the figures were sculpted with the arms out; with the arms down the shoulders hang as well, or they stay square
                du = Rc.T @ U @ DOWN
                g = sm(float(np.clip(p["ik_" + e], 0, 1)))
                if g > 1e-4:
                    fr, q = float(p["in_" + e]), p["to_" + e] * k
                    du = du * (1 - g) + g * unit(Rc.T @ ((ch + Rc @ q if fr < 0.5 else (J["pelvis"] * [1, 1, 0] + q if fr < 1.5 else hd + Rh @ q)) - sh))
                high = math.degrees(math.acos(float(np.clip(-unit(du)[2], -1, 1))))
                Rcl = Rcl @ ry(s * G.sag * (1 - sm(float(np.clip((high - 30) / 75, 0, 1)))))
                sh = cl + Rcl @ (J["shoulder_" + e] - J["clav_" + e])
            put("clav_" + e, Rcl, J["clav_" + e], cl)
            lu, lf = G.L["uarm"], G.L["farm"]
            el = sh + U @ DOWN * lu
            Uf = U @ rx(-bend)
            wr = el + Uf @ DOWN * lf
            g = float(np.clip(p["ik_" + e], 0, 1))
            if g > 1e-4:
                fr = float(p["in_" + e])
                q = p["to_" + e] * k
                tg = ch + Rc @ q if fr < 0.5 else (J["pelvis"] * [1, 1, 0] + q if fr < 1.5 else hd + Rh @ q)
                pl = p["pole_" + e]
                pl = Rc @ pl if fr < 0.5 or fr > 1.5 else pl
                T_ = wr + (tg - wr) * sm(g)
                pw = (el - sh) / lu * (1 - sm(g)) + unit(pl) * sm(g)
                el, wr2 = ik2(sh, T_, lu, lf, pw)
                self.over = max(self.over, float(np.linalg.norm(wr2 - T_)))
                wr = wr2
                fd = unit(wr - el)
                ud = unit(el - sh)
                fr_ = fd - (fd @ ud) * ud
                if np.linalg.norm(fr_) < 0.05:
                    fr_ = U @ np.array([0, -1.0, 0])
                U = limb_frame(ud, fr_)
                bend = math.degrees(math.acos(min(max(float(ud @ fd), -1), 1)))
                Uf = U @ rx(-bend)
            wf, wd, pr = p["hand_" + e]
            w_ = float(np.linalg.norm(p["aim_" + e][:3]))
            if w_ > 1e-3:
                v = p["aim_" + e][:3] / w_
                fr = float(p["in_" + e])
                v = Uf.T @ (Rc @ v if fr < 0.5 else v if fr < 1.5 else Rh @ v)
                w_ = min(w_, 1.0)
                pr += (min(max(math.degrees(math.atan2(-s * v[1], -s * v[0])) * -s, -TURN), TURN) - pr) * w_
                wf += min(max(math.degrees(math.asin(min(max(float(v[2]), -1), 1))), -56), 60) * w_ * float(p["aim_" + e][3])
            # the forearm itself turns with the hand: most of it near the wrist
            Uh = Uf @ rz(-s * pr) @ ry(s * wf) @ rx(-wd)
            Uf2 = Uf @ rz(-s * pr * 0.55)
            Ru = U @ G.F["uarm_" + e].T
            Rf = Uf2 @ G.F["farm_" + e].T
            Rhd = Uh @ G.F["hand_" + e].T
            put("uarm_" + e, Ru, J["shoulder_" + e], sh)
            put("shmid_" + e, half_rot(Rcl, Ru), J["shoulder_" + e], sh)
            put("farm_" + e, Rf, J["elbow_" + e], el)
            put("elmid_" + e, half_rot(Ru, Rf), J["elbow_" + e], el)
            put("hand_" + e, Rhd, J["wrist_" + e], wr)
            put("wrmid_" + e, half_rot(Rf, Rhd), J["wrist_" + e], wr)
            at["wrist_" + e], at["shoulder_" + e], at["elbow_" + e], at["Uh_" + e], at["Rhand_" + e] = wr, sh, el, Uh, Rhd
            if G.fingers:
                P_ = G.F["hand_" + e]
                fist, th, spr, idx = (float(p[n + "_" + e]) for n in ("fist", "thumb", "spread", "index"))
                mid = float(p["mid_" + e])                    # the middle finger straight as well: two fingers up
                for fi, f in enumerate(FINGERS):
                    j1, j2 = G.fingers[f + "1_" + e], G.fingers[f + "2_" + e]
                    if f == "th":
                        ax1 = P_ @ np.array([0, 0.25, -1.0]) * s
                        A = rot(ax1, 34 * th) @ rot(P_ @ np.array([0, 1.0, 0.0]), s * -22 * th)
                        B = rot(ax1, 46 * th)
                    else:
                        c = fist * (1 - (idx if f == "in" else mid if f == "mi" else 0.0))
                        ax = P_ @ np.array([0, 1.0, 0.0])
                        sp_ = (2.2 - fi) * 7.0 * spr
                        A = rot(P_ @ np.array([-1.0, 0, 0]), sp_) @ rot(ax, s * (82 + 4 * fi) * c)
                        B = rot(ax, s * (88 + 6 * fi) * c)
                    a1 = wr + Rhd @ (j1 - J["wrist_" + e])
                    put(f + "1_" + e, Rhd @ A, j1, a1)
                    put(f + "2_" + e, Rhd @ A @ B, j2, a1 + Rhd @ A @ (j2 - j1))
        fk = float(np.clip(p["legfk"], 0, 1))
        for e, s in SIDES:
            hip = pel + Rp @ (J["hip_" + e] - J["pelvis"])
            lt, ls = G.L["thigh"], G.L["shin"]
            fr = p["frot_" + e]
            # placed foot
            Rf_ = E3((fr[0], fr[1], fr[2]))
            an = J["ankle_" + e] + p["foot_" + e] * k
            kd = rz(s * float(p["knee_" + e])) @ rz(0.5 * p["rot"][1]) @ np.array([0, -1.0, 0])
            kn, an2 = ik2(hip, an, lt, ls, kd)
            if fk < 0.5:
                self.over = max(self.over, float(np.linalg.norm(an2 - an)))
            Rft = Rf_
            if fk > 1e-4:
                fl, ab, tw, bend, pit = p["leg_" + e]
                U = Rp @ rx(-fl) @ ry(-s * ab) @ rz(s * tw)
                kn2 = hip + U @ DOWN * lt
                Us = U @ rx(bend)
                an3 = kn2 + Us @ DOWN * ls
                w = sm(fk)
                if w > 0.999:
                    kn, an2 = kn2, an3
                else:
                    T_ = an2 + (an3 - an2) * w
                    pl = unit(kn - hip) * (1 - w) + unit(kn2 - hip) * w
                    kn, an2 = ik2(hip, T_, lt, ls, pl)
                Rft = half_rot2(Rf_, Us @ rx(pit), w)
                front = half_rot2(np.eye(3), U, w) @ np.array([0, -1.0, 0])
            else:
                front = kd
            td, sd_ = unit(kn - hip), unit(an2 - kn)
            fr_ = td - (td @ sd_) * sd_                     # the knee points where the thigh and shin bend away from
            side = kn - (hip + (an2 - hip) * float((kn - hip) @ (an2 - hip)) / max(float((an2 - hip) @ (an2 - hip)), 1e-9))
            f_ = side if np.linalg.norm(side) > 0.012 * k else front
            del fr_
            Ut = limb_frame(td, f_)
            bn = math.degrees(math.acos(min(max(float(td @ sd_), -1), 1)))
            Us = Ut @ rx(bn)
            Rt, Rk = Ut @ G.F["thigh_" + e].T, Us @ G.F["shin_" + e].T
            put("thigh_" + e, Rt, J["hip_" + e], hip)
            put("himid_" + e, half_rot(Rp, Rt), J["hip_" + e], hip)
            put("shin_" + e, Rk, J["knee_" + e], kn)
            put("knmid_" + e, half_rot(Rt, Rk), J["knee_" + e], kn)
            put("foot_" + e, Rft, J["ankle_" + e], an2)
            bl = an2 + Rft @ (J["ball_" + e] - J["ankle_" + e])
            put("toe_" + e, Rft @ rx(-float(p["toe_" + e])), J["ball_" + e], bl)
            at["hip_" + e], at["knee_" + e], at["ankle_" + e], at["Rfoot_" + e] = hip, kn, an2, Rft
        for b in BONES[BI["tail1"]:BI["prop"]]:               # whatever swings starts out stiff (swing.py moves it)
            M[BI[b]] = M[BI["head"]] if not b.startswith("cape") else M[BI["chest"]]
        M[BI["prop"]] = M[BI["chest"]]
        self.at = at
        return M

    def run(self, poses):
        return np.stack([self.solve(p) for p in poses]), None


def half_rot2(Ra, Rb, w):
    D = Ra.T @ Rb
    c = min(max((np.trace(D) - 1) / 2, -1.0), 1.0)
    a = math.degrees(math.acos(c))
    if a < 1e-6:
        return Ra
    ax = np.array([D[2, 1] - D[1, 2], D[0, 2] - D[2, 0], D[1, 0] - D[0, 1]])
    if np.linalg.norm(ax) < 1e-9:
        return Ra if w < 0.5 else Rb
    return Ra @ rot(ax, a * w)
