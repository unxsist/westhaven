"""Everybody else's movements as numbers the game can work with: Source/Eiland/IslandVolk.inl.

The people of the town and his friends play their movements from a texture (town_*_bones.exr, char_*_bones.exr). Whoever is close to him is put
together by the game instead, every picture anew, just like the hero (IslandVolk.cpp): their feet stay where they stand, they look at him, they
hold out a hand. It starts from exactly the same movements, so nobody sees the change. What is kept: every bone as its turn against its parent
(poses.py), of which only those that ever turn in that figure; twice as few rows wherever nobody can see it.
"""
import os

import numpy as np

import poses as P
import rig as R

KEPT = [i for i, b in enumerate(R.BONES) if b not in P.HALF]
MOVES = ["pelvis", "smile_l", "smile_r", "brow_l", "brow_r"]                    # the order of the hero's
FAR = 300.0


def apart(rig, M):
    """(turns against the parent (rows, kept, 4), how far each joint is from where the figure at rest has it, against its parent (rows, kept, 3), rest)."""
    rest = P.rests(rig)
    M = M.astype(np.float64)
    at = np.einsum("fbij,bj->fbi", M[..., :3], rest) + M[..., 3]
    Q, D = [], []
    for i in KEPT:
        p = P.PARENT[R.BONES[i]]
        if p is None:
            L, d = M[:, i, :, :3], at[:, i] - rest[i]
        else:
            j = R.BI[p]
            L = np.einsum("fji,fjk->fik", M[:, j, :, :3], M[:, i, :, :3])
            d = np.einsum("fji,fj->fi", M[:, j, :, :3], at[:, i] - at[:, j]) - (rest[i] - rest[j])
        q = P.quat(L)
        q[q[:, 3] < 0] *= -1
        Q.append(q)
        D.append(d)
    return np.stack(Q, 1), np.stack(D, 1), rest


def together(rest, arm, Q, S):
    """What the game makes of it: matrices for the skin, (rows, bones, 3, 4), only the kept ones."""
    n = len(Q)
    B = np.zeros((n, R.NB, 3, 4))
    A = np.zeros((n, R.NB, 3))
    mv = [R.BI[b] for b in MOVES]
    for k, i in enumerate(KEPT):
        p = P.PARENT[R.BONES[i]]
        L = P.turn(Q[:, k])
        d = arm[k] + (S[:, mv.index(i)] if i in mv else 0)
        if p is None:
            X, a = L, np.broadcast_to(d, (n, 3))
        else:
            j = R.BI[p]
            X = np.einsum("fij,fjk->fik", B[:, j, :, :3], L)
            a = A[:, j] + np.einsum("fij,fj->fi", B[:, j, :, :3], np.broadcast_to(d, (n, 3)))
        B[:, i, :, :3], A[:, i], B[:, i, :, 3] = X, a, a - np.einsum("fij,j->fi", X, rest[i])
    return B


def between(a, b, t):
    b = np.where((a * b).sum(-1, keepdims=True) < 0, -b, b)
    q = a + (b - a) * t
    return q / np.linalg.norm(q, axis=-1, keepdims=True)


def figure(name, rig, M, clips, k):
    Q, D, rest = apart(rig, M)
    mv = [R.BI[b] for b in MOVES]
    arm, worst = np.zeros((len(KEPT), 3)), 0.0
    for n, i in enumerate(KEPT):
        p = P.PARENT[R.BONES[i]]
        base = rest[i] - (rest[R.BI[p]] if p else 0)
        if i in mv:
            arm[n] = base
        else:
            still = D[:, n].mean(0)
            worst = max(worst, float(np.abs(D[:, n] - still).max()))
            arm[n] = base + still
    if worst > 0.05:
        raise RuntimeError(f"{name}: a joint leaves its place ({worst:.2f} cm)")
    S = np.stack([D[:, KEPT.index(i)] for i in mv], 1)
    rows, shifts, strips, off = [], [], [], 0.0
    big = [i for i in KEPT if not R.BONES[i].startswith(("cape", "lid", "eye", "prop"))]        # he blinks by himself (IslandVolk.cpp)
    for c in clips:
        f, n = c["first"], c["frames"]
        span = n if c["loop"] else n - 1                                       # the row after a loop is its first again
        for every in (3, 2, 1):
            steps = max(1, int(np.ceil(span / every)))
            x = np.linspace(0, span, steps + 1)
            lo = np.minimum(np.floor(x).astype(int), span)
            hi, t = np.minimum(lo + 1, span), (x - lo)
            q = between(Q[f + lo], Q[f + hi], t[:, None, None])
            s = S[f + lo] + (S[f + hi] - S[f + lo]) * t[:, None, None]
            y = np.arange(span + 1) * steps / max(1, span)
            lo = np.minimum(np.floor(y + 1e-9).astype(int), steps)
            hi, t = np.minimum(lo + 1, steps), np.clip(y - lo, 0, 1)
            made = together(rest, arm, between(q[lo], q[hi], t[:, None, None]), s[lo] + (s[hi] - s[lo]) * t[:, None, None])
            true = M[f:f + span + 1].astype(np.float64)
            e = max(float(np.linalg.norm(np.einsum("fij,j->fi", made[:, i, :, :3] - true[:, i, :, :3], rest[i] + np.array([0, 0, -8.0])) + made[:, i, :, 3] - true[:, i, :, 3], axis=1).max()) for i in big)
            if e < 0.45 or every == 1:
                break
        off = max(off, e)
        strips.append((len(rows), steps, n, bool(c["loop"]), float(c["speed"] or 0), every, e))
        rows += list(q)
        shifts += list(s)
    q, s = np.array(rows), np.array(shifts)
    q[q[..., 3] < 0] *= -1
    lives = [n for n in range(len(KEPT)) if np.abs(q[:, n] - q[0, n]).max() > 2e-3]
    return dict(name=name, k=k, rest=rest, arm=arm, still=q[0], lives=lives, turns=np.clip(np.round(q[:, lives, :3] * 32767), -32767, 32767).astype(int),
                shifts=np.clip(np.round(s * 32767 / FAR), -32767, 32767).astype(int), strips=strips, off=off)


def main(figs, root):
    """figs: [(name, rig, M in Unreal's space, clips, how many times as tall as the hero)]."""
    out = [figure(*f) for f in figs]
    w = ["// Made by Tools/hero/volk.py (blender -b --python Tools/hero/moves.py). Do not edit by hand.",
         "// The people of the town and his friends, bone by bone against its parent: for whoever is close to him (IslandVolk.cpp). Bones and their order: IslandPoses.inl.",
         "#pragma once", '#include "CoreMinimal.h"', "namespace IslandVolk", "{",
         "struct FStrip { int16 First,Steps,Frames; bool Loop; float Speed; };          // where a movement begins, in how many steps it is kept, how many pictures of 1/30 s it lasts",
         "struct FFigure", "{", "    const TCHAR* Name; float Tall;                       // how many times as big as the hero", "    const float (*Rest)[3];                              // where every joint is in the model at rest, centimetres",
         "    const float (*Arm)[3];                               // and from the joint before it (IslandPoses::Keep)", "    const float (*Still)[4];                             // how a bone that never turns stands",
         "    const uint8* Lives; int Count;                       // those that do turn", "    const int16* Turns; const int16* Shifts;             // rows: x, y, z of every one of them (w is never below zero), and the five that leave their place",
         "    const FStrip* Strips; int Clips;", "};"]
    num = lambda x: ("%.3f" % x).rstrip("0").rstrip(".") if abs(x) >= 5e-4 else "0"  # noqa: E731
    for f in out:
        n = f["name"]
        for nm, a, c in (("Rest", f["rest"], 3), ("Arm", f["arm"], 3)):
            w.append(f"static const float {nm}_{n}[][{c}]={{" + ",".join("{" + ",".join(num(x) for x in r) + "}" for r in a) + "};")
        w.append(f"static const float Still_{n}[][4]={{" + ",".join("{" + ",".join(("%.5f" % x).rstrip("0").rstrip(".") if abs(x) > 5e-6 else "0" for x in r) + "}" for r in f["still"]) + "};")
        w.append(f"static const uint8 Lives_{n}[]={{{','.join(map(str, f['lives']))}}};")
        for nm, a in (("Turns", f["turns"]), ("Shifts", f["shifts"])):
            w.append(f"static const int16 {nm}_{n}[]={{")
            w += [",".join(map(str, r)) + "," for r in a.reshape(len(a), -1)]
            w.append("};")
        w.append(f"static const FStrip Strips_{n}[]={{" + ",".join("{%d,%d,%d,%s,%sf}" % (a, b, c, "true" if d else "false", ("%.3f" % e)) for a, b, c, d, e, _, _ in f["strips"]) + "};")
    w.append("static const FFigure Figures[]={")
    for f in out:
        n = f["name"]
        w.append(f"    {{TEXT(\"{n}\"),{f['k']:.4f}f,Rest_{n},Arm_{n},Still_{n},Lives_{n},{len(f['lives'])},Turns_{n},Shifts_{n},Strips_{n},{len(f['strips'])}}},")
        print(f"HERO volk {n}: {len(f['turns'])} rows, {len(f['lives'])} bones, off by {f['off']:.2f} cm at most", flush=True)
    w += ["};", "}"]
    p = os.path.join(root, "Source", "Eiland", "IslandVolk.inl")
    with open(p, "w", newline="\n") as g:
        g.write("\n".join(w) + "\n")
    print(f"HERO volk: {p}, {os.path.getsize(p) / 1e6:.1f} MB", flush=True)
