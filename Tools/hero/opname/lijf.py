"""Real recorded people on his body. A recording (.bvh) becomes turns of HIS bones: every bone goes where the same bone of the actor goes,
and his legs, that are shorter and otherwise divided, are bent until his ankles are where the ankles of the actor are, at his size.

Space: that of the sculpt (metres, right-handed, he looks along -y, his left is +x, up is +z), as everything in Tools/hero.
"""
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.dirname(HERE)]
import bvh  # noqa: E402
import rig as R  # noqa: E402

C = np.array([[1., 0, 0], [0, 0, -1.], [0, 1., 0]])               # from y up, z ahead (the recordings) to z up, -y ahead
KEEP = ["pelvis", "spine", "chest", "neck", "head"] + [b + "_" + e for e in "lr" for b in ("clav", "uarm", "farm", "hand", "thigh", "shin", "foot", "toe")]
UP = dict(spine="pelvis", chest="spine", neck="chest", head="neck")
for _e in "lr":
    UP.update({f"clav_{_e}": "chest", f"uarm_{_e}": f"clav_{_e}", f"farm_{_e}": f"uarm_{_e}", f"hand_{_e}": f"farm_{_e}", f"thigh_{_e}": "pelvis", f"shin_{_e}": f"thigh_{_e}", f"foot_{_e}": f"shin_{_e}", f"toe_{_e}": f"foot_{_e}"})
# whose turn each of his bones takes over: ACCAD (Ohio State), and Xsens (100STYLE)
ACCAD = dict(pelvis="Hips", spine="Spine", chest="Spine1", neck="Neck", head="Head")
ERIC = dict(pelvis="root", spine="upperback", chest="thorax", neck="neck", head="head")
XSENS = dict(pelvis="Hips", spine="Chest2", chest="Chest4", neck="Neck", head="Head")
for _e, _n in (("l", "Left"), ("r", "Right")):
    ACCAD.update({f"clav_{_e}": _n + "Shoulder", f"uarm_{_e}": _n + "Arm", f"farm_{_e}": _n + "ForeArm", f"hand_{_e}": _n + "Hand", f"thigh_{_e}": _n + "UpLeg", f"shin_{_e}": _n + "Leg", f"foot_{_e}": _n + "Foot", f"toe_{_e}": _n + "ToeBase"})
    _s = _n[0].lower(); ERIC.update({f"clav_{_e}": _s + "shoulderjoint", f"uarm_{_e}": _s + "humerus", f"farm_{_e}": _s + "radius", f"hand_{_e}": _s + "hand", f"thigh_{_e}": _s + "femur", f"shin_{_e}": _s + "tibia", f"foot_{_e}": _s + "foot", f"toe_{_e}": _s + "toes"})
    XSENS.update({f"clav_{_e}": _n + "Collar", f"uarm_{_e}": _n + "Shoulder", f"farm_{_e}": _n + "Elbow", f"hand_{_e}": _n + "Wrist", f"thigh_{_e}": _n + "Hip", f"shin_{_e}": _n + "Knee", f"foot_{_e}": _n + "Ankle", f"toe_{_e}": _n + "Toe"})


def unit(v):
    return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-12)


def align(a, b):
    """The shortest turn that takes direction a to b (both (3,) or (n, 3))."""
    a, b = np.broadcast_arrays(unit(np.asarray(a, float)), unit(np.asarray(b, float)))
    v = np.cross(a, b); c = np.sum(a * b, -1)[..., None, None]
    K = np.zeros(a.shape + (3,)); K[..., 0, 1], K[..., 0, 2], K[..., 1, 0], K[..., 1, 2], K[..., 2, 0], K[..., 2, 1] = -v[..., 2], v[..., 1], v[..., 2], -v[..., 0], -v[..., 1], v[..., 0]
    return np.eye(3) + K + K @ K / np.maximum(1 + c, 1e-9)


def quat(M):
    """(x, y, z, w) of turns (..., 3, 3): from the largest of the four, so that it is right for every turn."""
    m = M; d = np.stack([m[..., 0, 0] - m[..., 1, 1] - m[..., 2, 2], m[..., 1, 1] - m[..., 0, 0] - m[..., 2, 2], m[..., 2, 2] - m[..., 0, 0] - m[..., 1, 1], m[..., 0, 0] + m[..., 1, 1] + m[..., 2, 2]], -1); big = d.argmax(-1)
    a, b, c = m[..., 2, 1] - m[..., 1, 2], m[..., 0, 2] - m[..., 2, 0], m[..., 1, 0] - m[..., 0, 1]; xy, xz, yz = m[..., 0, 1] + m[..., 1, 0], m[..., 0, 2] + m[..., 2, 0], m[..., 1, 2] + m[..., 2, 1]
    rows = np.stack([np.stack([1 + d[..., 0], xy, xz, a], -1), np.stack([xy, 1 + d[..., 1], yz, b], -1), np.stack([xz, yz, 1 + d[..., 2], c], -1), np.stack([a, b, c, 1 + d[..., 3]], -1)], -2)
    return unit(np.take_along_axis(rows, big[..., None, None], -2)[..., 0, :])


def mat(q):
    x, y, z, w = [q[..., i] for i in range(4)]
    return np.stack([np.stack([1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], -1), np.stack([2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], -1), np.stack([2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)], -1)], -2)


def smooth(q):
    """The same turns without a change of sign in between (first axis: time)."""
    s = np.cumprod(np.where(np.sum(q[1:] * q[:-1], -1) < 0, -1., 1.), 0); q = q.copy(); q[1:] *= s[..., None]; return q


def spline(x, t):
    """Values x at whole numbers 0 .. n-1, read at t: a curve through them without a corner (Catmull-Rom)."""
    n = len(x); i = np.clip(np.floor(t).astype(int), 0, n - 2); u = (t - i).reshape((-1,) + (1,) * (x.ndim - 1)); g = lambda k: x[np.clip(i + k, 0, n - 1)]  # noqa: E731
    a, b, c, d = g(-1), g(0), g(1), g(2); return b + .5 * u * (c - a + u * (2 * a - 5 * b + 4 * c - d + u * (3 * (b - c) + d - a)))


def axisturn(ax, deg):
    r = np.radians(deg); c, s = np.cos(r), np.sin(r); return {"x": np.array([[1, 0, 0], [0, c, -s], [0, s, c]]), "y": np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]]), "z": np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]])}[ax]


class Figure:
    """His joints at rest, by the names of KEEP."""
    def __init__(self, rig):
        J = rig.J; o = {b: J[b] for b in ("pelvis", "spine", "chest", "neck", "head")}
        for e in "lr": o.update({f"clav_{e}": J["clav_" + e], f"uarm_{e}": J["shoulder_" + e], f"farm_{e}": J["elbow_" + e], f"hand_{e}": J["wrist_" + e], f"thigh_{e}": J["hip_" + e], f"shin_{e}": J["knee_" + e], f"foot_{e}": J["ankle_" + e], f"toe_{e}": J["ball_" + e]})
        self.rest = {k: np.asarray(v, float) for k, v in o.items()}; self.rig = rig; r = self.rest
        self.mid = (r["thigh_l"] + r["thigh_r"]) / 2; self.thigh = np.linalg.norm(r["shin_l"] - r["thigh_l"]); self.shin = np.linalg.norm(r["foot_l"] - r["shin_l"]); self.ankle = r["foot_l"][2]


def load(path, names, first=0, last=None):
    """A recording in his space (metres): G by his names, P the joints of the actor by his names, fps."""
    M = bvh.read(path, first, last); N = M["names"]; off = M["off"]; out = dict(fps=1 / M["dt"], n=M["n"], G={}, P={}, dir={})
    k = .01
    for b, s in names.items():
        j = N.index(s); out["G"][b] = C @ M["G"][:, j] @ C.T; out["P"][b] = M["P"][:, j] @ C.T * k; kid = [i for i, p in enumerate(M["parents"]) if p == j]
        if kid: out["dir"][b] = C @ off[kid[0]]
    return out


def names(path):
    return XSENS if "100STYLE" in path else ERIC if "eric" in os.path.basename(path) else ACCAD


def yaw(M):
    """Which way he looks (radians, 0 = along -y), from turns (n, 3, 3)."""
    return np.arctan2(-M[..., 0, 1], M[..., 1, 1])


def upright(S, i):
    """The turns to take off, from a picture (or a slice of pictures) in which the actor stands straight: there he stands as the sculpt does."""
    o = {}
    for b in ("pelvis", "spine", "chest", "neck", "head", "clav_l", "clav_r", "foot_l", "foot_r", "toe_l", "toe_r"):
        g = mat(unit(smooth(quat(np.atleast_3d(S["G"][b][i]).reshape(-1, 3, 3))).mean(0))); y = np.degrees(yaw(g if b[:3] not in ("foo", "toe") else mat(unit(smooth(quat(S["G"]["pelvis"][i].reshape(-1, 3, 3))).mean(0))))); o[b] = g.T @ axisturn("z", y)
    return o


def dress(F, S, lean=None):
    """The recording S on the figure F: G by bone (n, 3, 3), and where the middle of his hips is (n, 3), at his size. lean: turns taken off (standing straight), by bone."""
    r = F.rest; n = S["n"]; G = {}; lean = lean or {}
    for b in KEEP:
        g = S["G"][b]
        if b[:-2] in ("uarm", "farm"):
            kid = {"uarm": "farm", "farm": "hand"}[b[:-2]] + b[-2:]; g = g @ align(r[kid] - r[b], S["dir"][b])
        elif b[:-2] == "hand": g = g @ align(r[b] - r["farm" + b[-2:]], S["dir"]["farm" + b[-2:]])
        if b in lean: g = g @ lean[b]
        G[b] = g
    P = S["P"]; mid = (P["thigh_l"] + P["thigh_r"]) / 2; leg = np.mean([np.median(np.linalg.norm(P[f"shin_{e}"] - P[f"thigh_{e}"], axis=1) + np.linalg.norm(P[f"foot_{e}"] - P[f"shin_{e}"], axis=1)) for e in "lr"])
    k = (F.thigh + F.shin) / leg; S["k"] = k; hips = mid * k; tall = np.percentile(np.minimum(P["foot_l"][:, 2], P["foot_r"][:, 2]), 8) * k; hips[:, 2] += F.ankle - tall
    for e in "lr":
        hip = hips + np.einsum("nij,j->ni", G["pelvis"], r["thigh_" + e] - F.mid)
        want = P["foot_" + e] * k; want[:, 2] += F.ankle - tall                       # where the ankle of the actor is, at his size
        side = want - hip; own = (P["foot_" + e] - P["thigh_" + e]) * k; d = own * .6 + side * .4                       # between the leg as it is bent and the place it reaches
        l = np.linalg.norm(d, axis=1); most = (F.thigh + F.shin) * .998; d = d * np.minimum(1, most / l)[:, None]; l = np.minimum(l, most)
        kn = unit(P["shin_" + e] - P["thigh_" + e]); w = unit(d); bow = kn - w * np.sum(kn * w, 1, keepdims=True); fore = np.einsum("nij,j->ni", S["G"]["thigh_" + e], np.array([0, -1., 0])); fore -= w * np.sum(fore * w, 1, keepdims=True); bow = unit(unit(bow) * np.minimum(1, np.linalg.norm(bow, axis=1, keepdims=True) / .12) + fore * .25)
        a = (F.thigh ** 2 - F.shin ** 2 + l * l) / (2 * l); h = np.sqrt(np.maximum(0, F.thigh ** 2 - a * a)); knee = w * a[:, None] + bow * h[:, None]
        for b, v, rest in (("thigh_" + e, knee, r["shin_" + e] - r["thigh_" + e]), ("shin_" + e, d - knee, r["foot_" + e] - r["shin_" + e])):
            z = unit(-v); y = -(bow - z * np.sum(bow * z, 1, keepdims=True)); y = unit(y); x = np.cross(y, z); now = np.stack([x, y, z], -1)
            z = unit(-rest); y = np.array([0, 1., 0]); y = unit(y - z * (y @ z)); x = np.cross(y, z); G[b] = now @ np.stack([x, y, z], -1).T
    return G, hips


def bones(F, G, hips):
    """All bones of the sculpt as 3 x 4 (n, NB, 3, 4), the fingers with the hand: for looking at it."""
    import poses
    r = F.rest; n = len(hips); at = {"pelvis": hips + np.einsum("nij,j->ni", G["pelvis"], r["pelvis"] - F.mid)}
    for b in KEEP[1:]: at[b] = at[UP[b]] + np.einsum("nij,j->ni", G[UP[b]], r[b] - r[UP[b]])
    M = np.zeros((n, R.NB, 3, 4)); have = {}
    for b in R.BONES:
        src = b
        while src not in KEEP and src in poses.PARENT: src = poses.PARENT[src]
        if b in poses.HALF:
            p, c = poses.HALF[b]; q = quat(np.swapaxes(G[p], 1, 2) @ G[c]); q[q[:, 3] < 0] *= -1; q += [0, 0, 0, 1.]; g = G[p] @ mat(unit(q)); a = at[c]; rr = r[c]
        else: g, a, rr = G[src], at[src], r[src]
        M[:, R.BI[b], :, :3] = g; M[:, R.BI[b], :, 3] = a - np.einsum("nij,j->ni", g, rr)
    return M
