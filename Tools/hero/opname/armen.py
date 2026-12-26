"""His arms: from other recordings than his legs. The woman who runs so well for him holds her elbows wide and her hands at her chin, and that is not how
a boy runs; the man of the same collection lets them go along his body. So: every arm as two directions (upper arm, forearm) in the frame of the trunk of
whoever moves, by the phase of his stride, left and right laid on top of each other as a wave that goes round; and that on the trunk of the boy.

The frame: z up along the trunk (from the middle of the hips to the middle of the shoulders), y the way he goes, x to the outside. Not the way his chest looks: hers
turns twice as far as his in a stride, and carried his hands along across his belly. Phase 0: the foot on the side of this arm comes down."""
import numpy as np

import lijf as L
import pas

unit = L.unit
# stride: (recording, from, to, the loop whose legs tell the time), and what a boy with short arms and a wide jumper makes of it (see swing())
RUN, SETS, STOPS, WALK = ("Male1_C03_Run", 0, 9, "ren"), ("Male1_C05_WalkToRun", 1.4, 9, "draf"), ("Male1_C02_RunToStand", 0, 1.3, "rem"), ("Female1_B03_Walk1", 1., 6.5, "stap")
STRIDES = dict(
    Walk=(WALK, dict(out=12, wide=.4, far=1.15)), Jog=(SETS, dict(out=14, wide=.4, ahead=5, far=.85, bend=-2, bends=.85)), Run=(RUN, dict(out=15, wide=.4, ahead=9)),
    Sprint=(RUN, dict(out=16, wide=.4, ahead=10, far=1.2, bend=8)), Off=(RUN, dict(out=15, wide=.4, ahead=9, far=1.1)), Halt=(STOPS, dict(out=14, wide=.3, ahead=18, far=.45, bend=-18, bends=.5)))


def trunk(J, turns=0.):
    """J: joints by name, in the space of the sculpt (he looks along -y, left is +x). Turns (n, 3, 3): columns left, back, up. turns: how much it turns with his shoulders, 0 .. 1."""
    hip = (J["thigh_l"] + J["thigh_r"]) / 2; sh = (J["uarm_l"] + J["uarm_r"]) / 2; z = unit(sh - hip); x = unit((J["uarm_l"] - J["uarm_r"]) * [1, 1, 0]); w = hip[-1] - hip[0]; goes = unit(np.array([-w[1], w[0], 0]) if np.hypot(*w[:2]) > .5 else x.mean(0)); goes = goes * np.sign(x.mean(0) @ goes); x = goes + (x - goes) * turns; x = unit(x - z * np.sum(x * z, 1, keepdims=True)); return np.stack([x, np.cross(z, x), z], -1)


def joints(F, G, hips):
    r = F.rest; at = {"pelvis": hips + np.einsum("nij,j->ni", G["pelvis"], r["pelvis"] - F.mid)}
    for b in L.KEEP[1:]: at[b] = at[L.UP[b]] + np.einsum("nij,j->ni", G[L.UP[b]], r[b] - r[L.UP[b]])
    return at


def arms(J, turns=0.):
    """Per side (n, 2, 3): upper arm and forearm; x to the outside, y ahead, z up."""
    T = trunk(J, turns); o = []
    for e, s in (("l", 1), ("r", -1)): o.append(np.stack([np.einsum("nji,nj->ni", T, unit(J[b + e] - J[a + e])) * [s, -1, 1] for a, b in (("uarm_", "farm_"), ("farm_", "hand_"))], 1))
    return o


def beat(J, w=None, dt=1.):
    """The time of his legs: left foot before right foot, as one wave. (turns per picture, phase at the first picture)"""
    T = trunk(J); y = np.cross([0, 0, 1.], T[:, :, 0]); s = np.sum((J["foot_r"] - J["foot_l"]) * unit(y * [1, 1, 0]), 1); n = len(s); t = np.arange(n); best = None
    for f in ([w] if w else np.linspace(.8, 2.2, 281) * dt):
        A = np.stack([np.cos(2 * np.pi * f * t), np.sin(2 * np.pi * f * t), np.ones(n)], 1); c, *_ = np.linalg.lstsq(A, s, rcond=None); r = np.sum((A @ c - s) ** 2)
        if best is None or r < best[0]: best = (r, f, -np.arctan2(c[1], c[0]) / 2 / np.pi)
    return best[1], best[2], 1 - best[0] / np.sum((s - s.mean()) ** 2)


def wave(name, a, b, legs, order=2):
    """The arm of this recording by phase: coefficients (2 * order + 1, 6). legs: joints of the loop that has his legs (its phase 0 is phase 0)."""
    p = pas.one(name + ".bvh"); S = L.load(p, L.names(p)); i, j = int(a * S["fps"]), min(S["n"], int(b * S["fps"]) + 1); J = {k: v[i:j] for k, v in S["P"].items()}
    f, p0, fit = beat(J, dt=1 / S["fps"]); _, q0, _ = beat(legs, 1 / len(legs["foot_l"])); t = np.arange(j - i) * f + p0 - q0; A = arms(J); X = np.concatenate([basis(t, order), basis(t + .5, order)]); Y = np.concatenate([A[0].reshape(-1, 6), A[1].reshape(-1, 6)])
    c = np.linalg.solve(X.T @ X + 1e-2 * np.eye(X.shape[1]), X.T @ Y); return c, dict(strides=(j - i) * f, per=f * S["fps"], fit=fit, rest=np.sqrt(np.mean((X @ c - Y) ** 2)))


def basis(t, order): return np.stack([np.ones(len(t))] + [g(2 * np.pi * k * t) for k in range(1, order + 1) for g in (np.cos, np.sin)], 1)


def read(c, t): v = (basis(t, (len(c) - 1) // 2) @ c).reshape(-1, 2, 3); return unit(v)


def angles(v):
    """Directions (n, 2, 3) as four angles (degrees): ahead, out to the side, bend of the elbow, and which way the forearm goes (0 ahead, minus is in)."""
    u, f = v[:, 0], v[:, 1]; al = np.arctan2(u[:, 1], -u[:, 2]); be = np.arcsin(np.clip(u[:, 0], -1, 1)); fore, out = across(al, be); th = np.arccos(np.clip(np.sum(u * f, 1), -1, 1)); return np.degrees(np.stack([al, be, th, np.arctan2(np.sum(f * out, 1), np.sum(f * fore, 1))], 1))


def across(al, be): o = np.zeros_like(al); return np.stack([o, np.cos(al), np.sin(al)], 1), np.stack([np.cos(be), -np.sin(be) * np.sin(al), np.sin(be) * np.cos(al)], 1)


def directions(g):
    """Back again: upper arm, forearm, and the way across in which the elbow bends."""
    al, be, th, ps = np.radians(g).T; fore, out = across(al, be); u = np.stack([np.sin(be), np.cos(be) * np.sin(al), -np.cos(be) * np.cos(al)], 1); d = fore * np.cos(ps)[:, None] + out * np.sin(ps)[:, None]; return u, u * np.cos(th)[:, None] + d * np.sin(th)[:, None], d


def swing(g, out=None, wide=1., ahead=0., far=1., bend=0., bends=1.):
    """out: how far the upper arm stands from his body on average, wide: how much of its going in and out stays; ahead: degrees further forward, far: how much of the swing; bend(s): the same for the elbow."""
    g = g.copy(); m = g.mean(0); g[:, 0] = m[0] + ahead + (g[:, 0] - m[0]) * far; g[:, 1] = (m[1] if out is None else out) + (g[:, 1] - m[1]) * wide; g[:, 2] = np.maximum(6, m[2] + bend + (g[:, 2] - m[2]) * bends); return g


RUST = -6.                                                        # how high his shoulders are at rest (degrees of the collarbone; minus is down)


def collar(g, side):
    """His collarbone against his chest, from where this arm is. Those of the recording belong to the arms of the recording: she runs with her elbows up, and
    lifted his shoulder seven centimetres, up against his chin, over an arm that hangs down. A shoulder goes a little ahead and back with the arm, and up only for an arm that is raised."""
    ahead, out = g[:, 0], g[:, 1]; high = np.maximum(0, np.degrees(np.arccos(np.clip(np.cos(np.radians(ahead)) * np.cos(np.radians(out)), -1, 1))) - 60)
    z, y = np.clip(ahead * .13, -7, 7) * -side, (RUST + .35 * high) * -side; return np.stack([L.axisturn("z", a) @ L.axisturn("y", b) for a, b in zip(z, y)])


def calm(G, yaw, roll):
    """His chest turns less than hers (his head is big and sits low: at 37 degrees one shoulder is under his chin and the other behind his back). yaw, roll: the most, in degrees, either way.
    Half of what is taken off is taken off his back below it as well."""
    C = G["chest"]; f, l = -C[:, :, 1], C[:, :, 0]; y = np.degrees(np.arctan2(f[:, 0], -f[:, 1])); p = np.degrees(np.arcsin(np.clip(-f[:, 2], -1, 1))); z = np.stack([L.axisturn("z", a) for a in y]); q = np.stack([L.axisturn("x", a) for a in p]); rest = np.einsum("nji,njk->nik", z @ q, C)
    o = np.degrees(np.arctan2(rest[:, 0, 2], rest[:, 0, 0])); less = lambda v, most: v * min(1., most / max(np.abs(v).max(), 1e-6))  # noqa: E731
    new = np.stack([L.axisturn("z", a) for a in less(y, yaw)]) @ q @ np.stack([L.axisturn("y", a) for a in less(o, roll)]); d = L.quat(new @ np.swapaxes(C, 1, 2)); d = d * np.where(d[:, 3:] < 0, -1, 1); G["chest"] = new; G["spine"] = L.mat(L.unit(d + [0, 0, 0, 1.])) @ G["spine"]


class Arms:
    """How the arm of the boy is made: which way its elbow turns, measured on recordings that were put on him bone by bone."""
    def __init__(self, F, G):
        """G: a stride on him with bent arms."""
        self.F = F; r = F.rest; self.h, self.palm = {}, {}
        for e in "lr":
            u = np.einsum("nij,j->ni", G["uarm_" + e], unit(r["farm_" + e] - r["uarm_" + e])); f = np.einsum("nij,j->ni", G["farm_" + e], unit(r["hand_" + e] - r["farm_" + e])); h = unit(np.cross(u, f))
            self.h[e] = [unit(np.einsum("nji,nj->ni", G[b + e], h).mean(0)) for b in ("uarm_", "farm_")]; self.palm[e] = L.mat(unit(L.smooth(L.quat(np.swapaxes(G["farm_" + e], 1, 2) @ G["hand_" + e])).mean(0)))

    def put(self, G, hips, left, right, turns=0., palm=None):
        """left, right: angles (n, 4), or None for as it was."""
        for e, g in (("l", left), ("r", right)):
            if g is not None: G["clav_" + e] = G["chest"] @ collar(g, 1 if e == "l" else -1)
        F, r = self.F, self.F.rest; T = trunk(joints(F, G, hips), turns)
        for e, s, g in (("l", 1, left), ("r", -1, right)):
            if g is None: continue
            u, f, d = (np.einsum("nij,nj->ni", T, v * [s, -1, 1]) for v in directions(g)); h = unit(np.cross(u, d))
            for b, kid, v, h0 in (("uarm_", "farm_", u, self.h[e][0]), ("farm_", "hand_", f, self.h[e][1])):
                v0 = unit(r[kid + e] - r[b + e]); y0 = unit(h0 - v0 * (h0 @ v0)); y = unit(h - v * np.sum(h * v, 1, keepdims=True)); A = np.stack([v, y, np.cross(v, y)], -1); G[b + e] = A @ np.stack([v0, y0, np.cross(v0, y0)], -1).T
            G["hand_" + e] = G["farm_" + e] @ (self.palm[e] if palm is None else palm[e])


def stride(name, legs, n):
    """The two arms of a stride (angles, n rows each). legs: joints of the loops, by their names."""
    (rec, a, b, l), how = STRIDES[name]; c, info = wave(rec, a, b, legs[l]); t = np.arange(n) / n; g = [swing(angles(read(c, t + p)), **how) for p in (0, .5)]; return g[0], g[1], info
