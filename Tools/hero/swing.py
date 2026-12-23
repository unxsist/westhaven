"""Hair and capes that swing: small chains of points on springs, pulled along by the head or the chest, gravity, wind and water."""
import numpy as np

from geo import align, unit
from rig import BI

G = 9.8


def skinpt(M, p):
    return M[:, :3] @ p + M[:, 3]


CHAINS = {"tail": ("head", ["tail1", "tail2", "tail3"]), "back": ("head", ["back1", "back2"]), "plait_l": ("head", ["plait1_l", "plait2_l"]), "plait_r": ("head", ["plait1_r", "plait2_r"])}
# how stiff (pull back to the shape of the sculpt, per second squared), how slow (per second), how much the air takes it along
FEEL = {"tail": (190, 22.0, 1.1), "back": (240, 30.0, 0.9), "plait_l": (210, 22.0, 0.7), "plait_r": (210, 22.0, 0.7), "cape": (26, 3.2, 2.2)}


def swing(rig, M, clip, passes=4, sub=6):
    """Fills in the matrices of the swinging bones in M (frames, bones, 3, 4), in place."""
    n = len(M)
    loop = clip["loop"]
    dt = 1.0 / 30 / sub
    wet = clip.get("medium") == "water" or clip.get("water")
    v = clip.get("speed", 0.0)
    wind = np.array([0, v, 0.0])
    if clip.get("air"):
        wind = np.array([0, 0, -clip["air"]])
    grav = np.array([0, 0, -G]) * (0.15 if wet else 1.0)
    sets = []
    for nm, (root, bones) in CHAINS.items():
        if nm in rig.chains:
            sets.append((nm, root, bones, np.asarray(rig.chains[nm], float), FEEL[nm]))
    if rig.cape is not None:
        for c in "lmr":
            sets.append(("cape" + c, "chest", [f"cape{r}{c}" for r in range(1, 5)], np.asarray(rig.cape[c], float), FEEL["cape"]))
    order = []
    if loop:
        for p in range(passes):
            order += [(f, p == passes - 1) for f in range(n)]
    else:
        order = [(0, False)] * 24 + [(f, True) for f in range(n)]
    state = {}
    k = rig.k if rig.kind == "child" else rig.k * 1.34
    rest_len = {s[0]: np.linalg.norm(np.diff(s[3], axis=0), axis=1) for s in sets}

    def drive(f, g, a):
        """The bones the chains hang on, between two frames."""
        return {b: M[f, BI[b]] * (1 - a) + M[g, BI[b]] * a for b in ("head", "chest", "pelvis", "spine", "thigh_l", "thigh_r", "shin_l", "shin_r")}
    prev = order[0][0]
    tsim = 0.0
    for f, keep in order:
        for s_ in range(sub):
            a = (s_ + 1) / sub
            D = drive(prev, f, a)
            tsim += dt
            # what they may not go through: the head, the trunk, the legs
            balls = []
            cq = skinpt(D["head"], rig.H0 + np.array([0, -0.028, 0.245]) * rig.head_k)
            balls.append((cq, cq, 0.118 * rig.head_k, "hair"))
            ch, pe = skinpt(D["chest"], rig.J["chest"] + [0, 0, 0.06 * k]), skinpt(D["pelvis"], rig.J["pelvis"])
            balls.append((ch, pe, 0.094 * k, "all"))
            for e in "lr":
                hp, kn, an = skinpt(D["thigh_" + e], rig.J["hip_" + e]), skinpt(D["thigh_" + e], rig.J["knee_" + e]), skinpt(D["shin_" + e], rig.J["ankle_" + e])
                balls.append((hp, kn, 0.074 * k, "cape"))
                balls.append((kn, an, 0.056 * k, "cape"))
            for nm, root, bones, P0, (K, damp, drag) in sets:
                A = D[root]
                T = P0 @ A[:, :3].T + A[:, 3]                          # where the sculpt would have it
                if nm not in state:
                    state[nm] = [T.copy(), np.zeros_like(T), T.copy()]
                X, V, T0 = state[nm]
                VT = (T - T0) / dt                                     # hair brakes against the head, a cape against the air
                cape = nm.startswith("cape")
                old = X.copy()
                w = wind
                if cape and (v or clip.get("air")) and not wet:          # flutter
                    sp = max(v, 6.0 if clip.get("air") else 0.0)
                    fl = np.sin(TAU_ * tsim * (3.0 if not loop else round(3.0 * n / 30) * 30 / n) + np.arange(len(X)) * 1.1 + {"l": 0.0, "m": 0.9, "r": 1.9}[nm[-1]])
                    w = wind[None] + np.stack([0.06 * fl * sp, 0.03 * fl * sp, 0.10 * fl * sp], 1)
                # the sculpt already hangs under gravity when he stands: only what is different counts
                down = A[:, :3] @ np.array([0, 0, -1.0])
                g = grav - down * G * (0.15 if wet else 1.0) * (0.75 if cape else 1.0)
                if wet and not cape:                                   # hair out of the water is heavy and lies down, under water it trails
                    g = np.where(X[:, 2:] > (clip.get("water") or 9.0), -6.0, 0.6) * np.array([[0, 0, 1.0]])
                    K = K * 0.40
                acc = K * (T - X) * (np.linspace(1.0, 0.42, len(X)) if cape else np.linspace(1.0, 0.7, len(X)))[:, None] - damp * (V if cape else V - VT) + g + drag * (3.0 if wet else 1.0) * (w - V) * (np.linspace(0.3, 1.0, len(X))[:, None])
                V = V + acc * dt
                X = X + V * dt
                X[0] = T[0]
                if not cape:                                           # hair bends, it does not fold up
                    reach_ = np.concatenate([[0], np.cumsum(rest_len[nm])]) * 0.62
                    d = X - T
                    L = np.linalg.norm(d, axis=1)
                    X = T + d * np.minimum(1, reach_ / np.maximum(L, 1e-9))[:, None]
                for _ in range(4):
                    for i in range(1, len(X)):                         # the links keep their length
                        d = X[i] - X[i - 1]
                        L = np.linalg.norm(d)
                        X[i] = X[i - 1] + d * (rest_len[nm][i - 1] / max(L, 1e-9))
                    for a0, b0, r, who in balls:
                        if who == "hair" and cape or who == "cape" and not cape:
                            continue
                        r2 = r + (0.016 * k if cape else 0.006)
                        if who == "hair" and nm == "tail":
                            r2 += 0.006
                        ba = b0 - a0
                        for i in range(1, len(X)):
                            h = np.clip((X[i] - a0) @ ba / max(ba @ ba, 1e-9), 0, 1)
                            c = a0 + ba * h
                            d = X[i] - c
                            L = np.linalg.norm(d)
                            if L < r2:
                                X[i] = c + d * (r2 / max(L, 1e-9))
                    if cape:
                        fl_ = 0.03 if "seat" not in clip else clip["seat"]
                        X[:, 2] = np.maximum(X[:, 2], fl_)
                V = (X - old) / dt * 0.995
                state[nm] = [X, V, T]
        if keep:
            for nm, root, bones, P0, _ in sets:
                X = state[nm][0]
                Rp = M[f, BI[root], :, :3]
                for i, b in enumerate(bones):
                    d0 = Rp @ unit(P0[i + 1] - P0[i])
                    Rn = align(d0, unit(X[i + 1] - X[i])) @ Rp
                    M[f, BI[b], :, :3] = Rn
                    M[f, BI[b], :, 3] = X[i] - Rn @ P0[i]
                    Rp = Rn
        prev = f


TAU_ = 2 * np.pi
