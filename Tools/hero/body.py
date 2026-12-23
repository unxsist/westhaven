"""The skin under the clothes: Blender Studio's stylised bodies (base/body_m, body_f; one topology) bent and scaled onto a Rig.

body(rig) gives the whole skin in the rig's rest pose; limb regions are cut from it (hands, bare arms, bare legs, feet) and the rig
learns its finger joints from it.
"""
import numpy as np

from face import base, edges
from geo import align, capsule, ramp, sm, unit
from rig import NB, SIDES, BI

# the rings between the face sets of the base mesh give its joints
RING = {"shoulder": (259, 260), "elbow": (262, 263), "wrist": (273, 359), "hip": (256, 258), "knee": (256, 257), "ankle": (257, 288), "ball": (316, 317),
        "in0": (273, 278), "in1": (278, 283), "in2": (282, 283), "mi0": (273, 277), "mi1": (277, 279), "mi2": (272, 279), "ri0": (273, 280), "ri1": (274, 280), "ri2": (274, 275),
        "pi0": (273, 281), "pi1": (281, 286), "pi2": (276, 286), "th0": (285, 359), "th1": (284, 285)}
FSET = {"in": (278, 283, 282), "mi": (277, 279, 272), "ri": (280, 274, 275), "pi": (281, 286, 276), "th": (285, 284)}


def _mean(fem):
    m, f = base("body_m"), base("body_f")
    Vm, Vf = m["V"].astype(float).copy(), f["V"].astype(float).copy()
    for V in (Vm, Vf):
        V[:, 0] -= (V[:, 0].min() + V[:, 0].max()) / 2
    Q = m["f"].reshape(-1, 4).astype(np.int32)
    return Vm, Vf, Q, m["fs"], m["uv"]


def _joints(V, Q, fs):
    sets = {}
    J = {}
    for n, (a, b) in RING.items():
        for x in (a, b):
            if x not in sets:
                sets[x] = np.unique(Q[fs == x])
        c = np.intersect1d(sets[a], sets[b])
        c = c[V[c, 0] > 0.004]
        J[n] = V[c].mean(0)
    J["wrist"] = 0.45 * V[np.intersect1d(sets[262], sets[273])][V[np.intersect1d(sets[262], sets[273]), 0] > 0].mean(0) + 0.55 * J["wrist"] if 262 in sets else J["wrist"]
    s260 = sets[260][V[sets[260], 0] > 0]
    J["shoulder"] = V[s260].mean(0) * [0.96, 1, 1] + [0, 0, 0.012]
    for f in ("in", "mi", "ri", "pi"):
        tip = np.unique(Q[fs == FSET[f][2]])
        tip = tip[V[tip, 0] > 0]
        d = unit(J[f + "2"] - J[f + "1"])
        J[f + "3"] = V[tip][np.argmax((V[tip] - J[f + "2"]) @ d)]
    tip = np.unique(Q[fs == 284])
    tip = tip[V[tip, 0] > 0]
    d = unit(J["th1"] - J["th0"])
    J["th3"] = V[tip][np.argmax((V[tip] - J["th1"]) @ d)]
    tip = np.unique(Q[fs == 319])
    tip = tip[V[tip, 0] > 0]
    J["tip"] = V[tip][np.argmin(V[tip, 1])]
    return J


def _handframe(J):
    """down = along the fingers, front = the thumb's side."""
    d = unit(0.5 * (J["mi0"] + J["ri0"]) - J["wrist"])
    side = J["in0"] - J["pi0"]
    side = unit(side - (side @ d) * d)
    z, y = -d, -side
    return np.stack([np.cross(y, z), y, z], 1)


def body(rig, fem=None, hand=1.0, muscle=0.0):
    """The skin on this rig. fem: 0 the male base, 1 the female one. Sets rig.fingers and rig.palm."""
    if fem is None:
        fem = {"child": 0.8, "man": 0.15, "woman": 1.0}[rig.kind]
    Vm, Vf, Q, fs, uv = _mean(fem)
    Jm, Jf = _joints(Vm, Q, fs), _joints(Vf, Q, fs)
    hk = rig.r["hand"] * 0.152 / np.linalg.norm(Jf["mi3"] - Jf["wrist"]) * hand      # hand length, wrist to fingertip
    out = []
    JR = {}
    for V, J, w in ((Vm, Jm, 1 - fem), (Vf, Jf, fem)):
        if w <= 0:
            continue
        hk = rig.r["hand"] * 0.152 / np.linalg.norm(J["mi3"] - J["wrist"]) * hand
        N = np.zeros_like(V)
        left = V[:, 0] >= -1e-6
        for e, s in SIDES:
            sel = left if s > 0 else ~left
            P = V[sel] * [s, 1, 1]
            N[sel] = _limbs(P, J, rig, hk, s, e, JR if w >= 0.5 else {})
        out.append((w, N))
    V = sum(w * N for w, N in out)
    for e, s in SIDES:
        rig.palm[e] = JR["palm_" + e]
        for f in ("th", "in", "mi", "ri", "pi"):
            rig.fingers[f + "1_" + e] = JR[f + "0_" + e]
            rig.fingers[f + "2_" + e] = JR[f + "1_" + e]
        rig.J["mid_" + e] = JR["mi3_" + e]
        rig.J["knuckle_" + e] = JR["mi0_" + e]
    rig._rest()
    return dict(V=V, Q=Q, fs=fs, uv=uv)


def _limbs(P, J, rig, hk, s, e, JR):
    """One half of the base body (mirrored to the left) onto the rig's side e."""
    G = rig.J
    r = rig.r
    r0 = dict(uarm=0.052, elbow=0.040, farm=0.042, wrist=0.027, thigh=0.083, knee=0.047, calf=0.050, ankle=0.034)
    wide = {n: r[n] / r0[n] for n in r0}

    def seg(P, a0, b0, a1, b1, k0, k1):
        d0, d1 = b0 - a0, b1 - a1
        l0, l1 = np.linalg.norm(d0), np.linalg.norm(d1)
        u0, u1 = d0 / l0, d1 / l1
        R = align(u0, u1)
        q = P - a0
        t = q @ u0
        tt = np.clip(t / l0, -0.25, 1.25)[:, None]
        rad = q - t[:, None] * u0
        kk = k0 + (k1 - k0) * np.clip(tt, 0, 1)
        return a1 + (rad * kk) @ R.T + (t / l0 * l1)[:, None] * u1
    sc = np.array([1.0 if s > 0 else -1.0, 1, 1])
    g = lambda n: G[n + "_" + e] * sc  # noqa: E731
    # trunk: by height, only roughly right (it is always under cloth)
    zt = [J["hip"][2], J["shoulder"][2], J["shoulder"][2] + 0.12]
    zn = [G["hip_l"][2], G["shoulder_l"][2], G["shoulder_l"][2] + 0.12 * rig.k]
    T = P.copy()
    T[:, 2] = np.interp(P[:, 2], zt, zn, left=None) + np.where(P[:, 2] < zt[0], (P[:, 2] - zt[0]) * (zn[1] - zn[0]) / (zt[1] - zt[0]), 0)
    T[:, 0] *= G["shoulder_l"][0] / J["shoulder"][0]
    T[:, 1] = 0.01 + (P[:, 1] - J["shoulder"][1]) * (G["shoulder_l"][0] / J["shoulder"][0])
    # arm
    ua = seg(P, J["shoulder"], J["elbow"], g("shoulder"), g("elbow"), wide["uarm"], wide["elbow"])
    fa = seg(P, J["elbow"], J["wrist"], g("elbow"), g("wrist"), wide["elbow"], wide["wrist"])
    # hand: rigid, scaled
    F0 = _handframe(J)
    d1 = unit(g("wrist") - g("elbow"))
    # the hand goes on in the line of the forearm, thumb to the front
    f = np.array([0.15, -1.0, 0.1])
    f = unit(f - (f @ d1) * d1)
    z, y = -d1, -f
    F1 = np.stack([np.cross(y, z), y, z], 1)
    Rh = F1 @ F0.T
    ha = g("wrist") + (P - J["wrist"]) @ Rh.T * hk
    for n in ("in0", "in1", "mi0", "mi1", "ri0", "ri1", "pi0", "pi1", "th0", "th1", "mi3", "in3"):
        JR[n + "_" + e] = (g("wrist") + Rh @ (J[n] - J["wrist"]) * hk) * sc
    if s > 0:
        JR["palm_" + e] = F1
    else:
        S_ = np.diag([-1.0, 1, 1])
        JR["palm_" + e] = S_ @ F1 @ S_
    # legs
    th = seg(P, J["hip"], J["knee"], g("hip"), g("knee"), wide["thigh"], wide["knee"])
    sh = seg(P, J["knee"], J["ankle"], g("knee"), g("ankle"), wide["knee"], wide["ankle"])
    fk = rig.foot[2] / (J["ankle"][1] - J["tip"][1])
    ft = P - J["ankle"]
    ft = ft * np.array([min(fk * 1.02, wide["ankle"] * 1.12), fk, G["ankle_l"][2] / J["ankle"][2]])
    ang = np.arctan2(J["tip"][0] - J["ankle"][0], J["ankle"][1] - J["tip"][1]) * 0.75
    c_, s_ = np.cos(-ang), np.sin(-ang)
    ft = ft @ np.array([[c_, -s_, 0], [s_, c_, 0], [0, 0, 1]]).T + g("ankle")
    # blending
    nrm = lambda a, b: unit(b - a)  # noqa: E731
    t1 = (P - J["shoulder"]) @ nrm(J["shoulder"], J["elbow"])
    off = np.linalg.norm(P - J["shoulder"] - t1[:, None] * nrm(J["shoulder"], J["elbow"]), axis=1)
    aw = ramp(t1, -0.04, 0.07) * (1 - ramp(off, 0.08, 0.14))
    aw = np.where((P[:, 2] > 0.62) & (P[:, 0] > 0.20), 1.0, aw)
    e1 = ramp((P - J["elbow"]) @ unit(nrm(J["shoulder"], J["elbow"]) + nrm(J["elbow"], J["wrist"])), -0.035, 0.035)
    w1 = ramp((P - J["wrist"]) @ nrm(J["elbow"], J["wrist"]), -0.045, 0.012)
    arm = ua * (1 - e1)[:, None] + (fa * (1 - w1)[:, None] + ha * w1[:, None]) * e1[:, None]
    lw = ramp(J["hip"][2] - P[:, 2], -0.06, 0.05) * (P[:, 0] < 0.30)
    k1 = ramp(J["knee"][2] - P[:, 2], -0.05, 0.05)
    f1 = ramp(J["ankle"][2] - P[:, 2], -0.030, 0.012)
    leg = th * (1 - k1)[:, None] + (sh * (1 - f1)[:, None] + ft * f1[:, None]) * k1[:, None]
    X = T * (1 - aw)[:, None] + arm * aw[:, None]
    X = X * (1 - lw)[:, None] + leg * lw[:, None]
    X[:, 0] *= s if s > 0 else -1.0
    return X


def region(B, rig, what, cut=0.0, grow=0.0):
    """A piece of the skin as (V, quads, uv, fs): what = "hand_l", "arm_l" (from `cut` metres past the shoulder to the fingers), "leg_l" (down from `cut` metres
    below the hip, with the foot), "foot_l"."""
    V, Q, fs = B["V"], B["Q"], B["fs"]
    J = rig.J
    kind, e = what.split("_")
    s = 1 if e == "l" else -1
    c = V[Q].mean(1)
    if kind in ("hand", "arm"):
        d = unit(J["elbow_" + e] - J["shoulder_" + e])
        d2 = unit(J["wrist_" + e] - J["elbow_" + e])
        far = (c - J["shoulder_" + e]) @ d
        off = np.linalg.norm(c - J["shoulder_" + e] - far[:, None] * d, axis=1)
        # close to the bones of the arm: the flank next to it stays out
        el, wr = J["elbow_" + e], J["wrist_" + e]
        def seg(a, b):  # noqa: E306
            h = np.clip((c - a) @ (b - a) / ((b - a) @ (b - a)), 0, 1)
            return np.linalg.norm(c - a - h[:, None] * (b - a), axis=1)
        near = np.minimum(seg(J["shoulder_" + e], el), seg(el, wr))
        sel = (far > cut) & (c[:, 0] * s > 0.5 * J["shoulder_l"][0]) & (off < 0.30 * rig.k) & (c[:, 2] > 0.35 * rig.height)
        sel &= (near < rig.r["uarm"] + 0.018 * rig.k) | ((c - wr) @ d2 > -0.02 * rig.k) & (near < 0.22 * rig.k)
        if kind == "hand":
            sel &= (c - J["wrist_" + e]) @ d2 > -cut
    else:
        sel = (c[:, 2] < J["hip_" + e][2] - cut) & (c[:, 0] * s > 0) & (np.abs(c[:, 0]) < 0.16 * rig.k)
        if kind == "foot":
            sel = (c[:, 2] < J["ankle_" + e][2] + cut) & (c[:, 0] * s > 0) & (np.abs(c[:, 0]) < 0.22 * rig.k)
    Q2 = Q[sel]
    used = np.unique(Q2)
    back = np.full(len(V), -1)
    back[used] = np.arange(len(used))
    V2 = V[used].copy()
    Q2 = back[Q2]
    uv = B["uv"].reshape(-1, 4, 2)[sel]
    if grow:
        V2 = V2 + grow * quad_normals(V2, Q2)
    return dict(V=V2, Q=Q2, uv=uv, fs=fs[sel], used=used, side=e)


def quad_normals(V, Q):
    from geo import vertex_normals
    return vertex_normals(V, np.concatenate([Q[:, [0, 1, 2]], Q[:, [0, 2, 3]]]))


def hand_weights(reg, rig, W=None):
    """Weights of a hand or arm region: the rig's own for the arm, the fingers by their chains."""
    V, Q, fs, e = reg["V"], reg["Q"], reg["fs"], reg["side"]
    W = rig.weights(V) if W is None else W
    hand = W[:, BI["hand_" + e]].copy()
    d2 = unit(rig.J["wrist_" + e] - rig.J["elbow_" + e])
    reach = (V - rig.J["wrist_" + e]) @ d2
    hand = np.where(reach > 0.02 * rig.k, 1.0, hand)
    far = reach > 0.02 * rig.k
    W[far] = 0
    W[far, BI["hand_" + e]] = 1
    for f, sets in FSET.items():
        idx = np.unique(Q[np.isin(fs, sets)])
        if not len(idx):
            continue
        j1, j2 = rig.fingers[f + "1_" + e], rig.fingers[f + "2_" + e]
        d = unit(j2 - j1)
        r = (0.0075 if f != "th" else 0.011) * rig.r["hand"]
        P = V[idx]
        a = ramp((P - j1) @ d, -1.3 * r, 1.0 * r)
        b = ramp((P - j2) @ d, -1.1 * r, 1.1 * r)
        W[idx] = 0
        W[idx, BI["hand_" + e]] = (1 - a)
        W[idx, BI[f + "1_" + e]] = a * (1 - b)
        W[idx, BI[f + "2_" + e]] = a * b
    return W


def body_sdf(rig, what=("trunk",)):
    return None
