"""The hero's movements as numbers the game itself can work with: Source/Eiland/IslandPoses.inl.

The figures of the town play their movements from a texture; the hero is put together by the game, every picture anew, out of the same clips
(IslandAlive.cpp): one flows into the other bone by bone, and on top he looks at things, breathes, blinks and leans. For that every bone is
kept as its turn against its parent, in Unreal's space of the mesh (centimetres, he looks along +Y). Half bones are not kept: the game makes them.
"""
import os

import numpy as np

import clips as C
import rig as R

PARENT = {"pelvis": None, "spine": "pelvis", "chest": "spine", "neck": "chest", "head": "neck", "jaw": "head", "cape1l": "chest", "cape1m": "chest", "cape1r": "chest", "prop": "chest", "tail1": "head", "tail2": "tail1", "tail3": "tail2", "back1": "head",
          "back2": "back1"}
HALF = {"neckmid": ("chest", "neck")}
for _e in "lr":
    for _b in ("smile", "lidu", "lidd", "eye", "brow"):
        PARENT[f"{_b}_{_e}"] = "head"
    PARENT.update({f"clav_{_e}": "chest", f"uarm_{_e}": f"clav_{_e}", f"farm_{_e}": f"uarm_{_e}", f"hand_{_e}": f"farm_{_e}", f"thigh_{_e}": "pelvis", f"shin_{_e}": f"thigh_{_e}", f"foot_{_e}": f"shin_{_e}", f"toe_{_e}": f"foot_{_e}",
                   f"plait1_{_e}": "head", f"plait2_{_e}": f"plait1_{_e}"})
    for _f in R.FINGERS:
        PARENT[f"{_f}1_{_e}"], PARENT[f"{_f}2_{_e}"] = f"hand_{_e}", f"{_f}1_{_e}"
    HALF.update({f"shmid_{_e}": (f"clav_{_e}", f"uarm_{_e}"), f"elmid_{_e}": (f"uarm_{_e}", f"farm_{_e}"), f"wrmid_{_e}": (f"farm_{_e}", f"hand_{_e}"), f"himid_{_e}": ("pelvis", f"thigh_{_e}"), f"knmid_{_e}": (f"thigh_{_e}", f"shin_{_e}")})
for _c in "lmr":
    for _r in (2, 3, 4):
        PARENT[f"cape{_r}{_c}"] = f"cape{_r - 1}{_c}"


def rests(rig):
    """The joint every bone turns about, in the sculpt."""
    J, o = rig.J, {}
    for b in ("pelvis", "spine", "chest", "neck", "head", "jaw"):
        o[b] = J[b]
    o["neckmid"] = J["neck"]
    for i, (e, s) in enumerate(R.SIDES):
        c = rig.eyes[0] if s > 0 else rig.eyes[1]
        o.update({f"eye_{e}": c, f"lidu_{e}": c, f"lidd_{e}": c, f"smile_{e}": c * 0, f"brow_{e}": c + np.array([0, -0.02, 0.05]) * rig.head_k, f"clav_{e}": J["clav_" + e], f"shmid_{e}": J["shoulder_" + e], f"uarm_{e}": J["shoulder_" + e],
                  f"elmid_{e}": J["elbow_" + e], f"farm_{e}": J["elbow_" + e], f"wrmid_{e}": J["wrist_" + e], f"hand_{e}": J["wrist_" + e], f"himid_{e}": J["hip_" + e], f"thigh_{e}": J["hip_" + e], f"knmid_{e}": J["knee_" + e],
                  f"shin_{e}": J["knee_" + e], f"foot_{e}": J["ankle_" + e], f"toe_{e}": J["ball_" + e]})
        for f in R.FINGERS:
            for n in "12":
                o[f"{f}{n}_{e}"] = rig.fingers[f"{f}{n}_{e}"]
        ch = rig.chains.get("plait_" + e)
        for n in (0, 1):
            o[f"plait{n + 1}_{e}"] = ch[n] if ch is not None else J["head"]
    for nm, k in (("tail", 3), ("back", 2)):
        for n in range(k):
            o[f"{nm}{n + 1}"] = rig.chains[nm][n] if nm in rig.chains else J["head"]
    for c in "lmr":
        for r in range(1, 5):
            o[f"cape{r}{c}"] = rig.cape[c][r - 1] if rig.cape else J["chest"]
    o["prop"] = J["chest"]
    return np.array([np.asarray(o[b], float) for b in R.BONES]) @ np.diag([1.0, -1.0, 1.0]) * 100.0


def quat(M):
    """Rotations (n, 3, 3) -> (n, 4) x y z w, in the hand they are given in."""
    m = np.asarray(M, float)
    q = np.empty((len(m), 4))
    t = np.stack([m[:, 0, 0] - m[:, 1, 1] - m[:, 2, 2], m[:, 1, 1] - m[:, 0, 0] - m[:, 2, 2], m[:, 2, 2] - m[:, 0, 0] - m[:, 1, 1], m[:, 0, 0] + m[:, 1, 1] + m[:, 2, 2]], 1)
    k = t.argmax(1)
    v = np.sqrt(np.maximum(t[np.arange(len(m)), k] + 1, 1e-12)) / 2
    f = 0.25 / v
    a = {(2, 1): m[:, 2, 1], (1, 2): m[:, 1, 2], (0, 2): m[:, 0, 2], (2, 0): m[:, 2, 0], (1, 0): m[:, 1, 0], (0, 1): m[:, 0, 1]}
    for i in range(4):
        s = k == i
        if not s.any():
            continue
        g = {c: x[s] for c, x in a.items()}
        V, F = v[s], f[s]
        if i == 0:
            q[s] = np.stack([V, (g[0, 1] + g[1, 0]) * F, (g[2, 0] + g[0, 2]) * F, (g[2, 1] - g[1, 2]) * F], 1)
        elif i == 1:
            q[s] = np.stack([(g[0, 1] + g[1, 0]) * F, V, (g[1, 2] + g[2, 1]) * F, (g[0, 2] - g[2, 0]) * F], 1)
        elif i == 2:
            q[s] = np.stack([(g[2, 0] + g[0, 2]) * F, (g[1, 2] + g[2, 1]) * F, V, (g[1, 0] - g[0, 1]) * F], 1)
        else:
            q[s] = np.stack([(g[2, 1] - g[1, 2]) * F, (g[0, 2] - g[2, 0]) * F, (g[1, 0] - g[0, 1]) * F, V], 1)
    return q / np.linalg.norm(q, axis=1, keepdims=True)


def turn(q):
    x, y, z, w = q.T
    return np.stack([np.stack([1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], 1), np.stack([2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], 1),
                     np.stack([2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)], 1)], 1)


def main(out, root):
    import hero
    rig, _ = hero.rig()
    M = C.to_unreal(np.load(os.path.join(out, "work", "hero_bones.npy")).astype(np.float64)).astype(np.float64)
    rest = rests(rig)
    n = len(M)
    at = np.einsum("fbij,bj->fbi", M[..., :3], rest) + M[..., 3]                  # where the joints are
    keep, moves, Q, D = [], [], [], []
    for i, b in enumerate(R.BONES):
        if b in HALF:
            continue
        p = PARENT[b]
        if p is None:
            L, d = M[:, i, :, :3], at[:, i] - rest[i]
        else:
            j = R.BI[p]
            Rp = M[:, j, :, :3]
            L = np.einsum("fji,fjk->fik", Rp, M[:, i, :, :3])
            d = np.einsum("fji,fj->fi", Rp, at[:, i] - np.einsum("fij,j->fi", Rp, rest[i]) - M[:, j, :, 3])
        q = quat(L)
        for f in range(1, n):
            if q[f] @ q[f - 1] < 0:
                q[f] = -q[f]
        big = float(np.abs(d).max())
        keep.append(i)
        moves.append(big > 0.02)
        Q.append(q)
        D.append(d)
    # what the game will make of it, and how far that is off
    q16 = np.clip(np.round(np.stack(Q, 1) * 32767), -32767, 32767).astype(int)
    lim = 300.0
    d16 = np.clip(np.round(np.stack([d for d, m in zip(D, moves) if m], 1) * (32767 / lim)), -32767, 32767).astype(int)
    B = np.zeros_like(M)
    mv = 0
    for k, i in enumerate(keep):
        q = q16[:, k] / 32767.0
        L = turn(q / np.linalg.norm(q, axis=1, keepdims=True))
        d = 0
        if moves[k]:
            d = d16[:, mv] * (lim / 32767)
            mv += 1
        p = PARENT[R.BONES[i]]
        if p is None:
            X, a = L, rest[i] + d
        else:
            j = R.BI[p]
            X = np.einsum("fij,fjk->fik", B[:, j, :, :3], L)
            a = np.einsum("fij,fj->fi", B[:, j, :, :3], np.broadcast_to(rest[i] + d, (n, 3))) + B[:, j, :, 3]
        B[:, i, :, :3], B[:, i, :, 3] = X, a - np.einsum("fij,j->fi", X, rest[i])
    off = [float(np.abs(np.einsum("fij,j->fi", B[:, i, :, :3] - M[:, i, :, :3], rest[i] + 8) + B[:, i, :, 3] - M[:, i, :, 3]).max()) for i in keep]
    halves = []
    for b, (p, c) in HALF.items():
        a = quat(np.einsum("fji,fjk->fik", M[:, R.BI[p], :, :3], M[:, R.BI[c], :, :3]))
        a[a[:, 3] < 0] *= -1
        h = a + [0, 0, 0, 1.0]
        h /= np.linalg.norm(h, axis=1, keepdims=True)
        X = np.einsum("fij,fjk->fik", M[:, R.BI[p], :, :3], turn(h))
        halves.append(float(np.abs(X - M[:, R.BI[b], :, :3]).max()))
    print(f"HERO poses: {n} rows, {len(keep)} bones, {sum(moves)} of them move away from their place ({[R.BONES[i] for i, m in zip(keep, moves) if m]}), off by {max(off):.3f} cm ({R.BONES[keep[int(np.argmax(off))]]}), half bones by {max(halves):.4f}", flush=True)
    if max(off) > 0.12 or max(halves) > 0.05:
        raise RuntimeError("the numbers for the game do not make the same figure")
    w = []
    add = w.append
    cn = lambda b: "".join(x.capitalize() for x in b.split("_"))  # noqa: E731
    add("// Made by Tools/hero/poses.py (blender -b --python Tools/hero/build.py). Do not edit by hand.\n// Every clip of the hero, bone by bone against its parent: used by IslandAlive.cpp only.\n#pragma once\n#include \"CoreMinimal.h\"\n\nnamespace IslandPoses\n{")
    add(f"enum EBone : int {{ {', '.join(cn(b) for b in R.BONES)}, Bones }};")
    add(f"constexpr int Rows={n}, Kept={len(keep)}, Moving={sum(moves)};\nconstexpr float Far={lim:.1f}f;                         // cm at 32767")
    add("struct FKeep { uint8 Bone; int8 Parent; int8 Moves; };                 // Moves: its number among those that leave their place, or -1")
    add(f"constexpr float LidUp={rig.lid[0]:.2f}f, LidLow={rig.lid[1]:.2f}f;                  // degrees between open and shut")
    k2 = np.cumsum(moves) - 1
    add("static const FKeep Keep[Kept]={" + ",".join(f"{{{i},{-1 if PARENT[R.BONES[i]] is None else R.BI[PARENT[R.BONES[i]]]},{k2[k] if moves[k] else -1}}}" for k, i in enumerate(keep)) + "};")
    add(f"struct FHalf {{ uint8 Bone,From,To; }};\nstatic const FHalf Halves[{len(HALF)}]={{" + ",".join(f"{{{R.BI[b]},{R.BI[p]},{R.BI[c]}}}" for b, (p, c) in HALF.items()) + "};")
    add("static const FVector3f Rest[Bones]={" + ",".join("FVector3f(%.3ff,%.3ff,%.3ff)" % tuple(r) for r in rest) + "};")
    for nm, a, cols in (("Turns", q16.reshape(n, -1), len(keep) * 4), ("Shifts", d16.reshape(n, -1), sum(moves) * 3)):
        add(f"static const int16 {nm}[Rows][{cols}]={{")
        for r in a:
            add("{" + ",".join(map(str, r)) + "},")
        add("};")
    add("}")
    p = os.path.join(root, "Source", "Eiland", "IslandPoses.inl")
    with open(p, "w", newline="\n") as f:
        f.write("\n".join(w) + "\n")
    print(f"HERO poses: {p}, {os.path.getsize(p) / 1e6:.1f} MB", flush=True)
