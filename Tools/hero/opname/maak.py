"""Real recorded movement for the hero: Source/Eiland/IslandOpname.inl. From recordings with an open licence (see BRONNEN.md) to his bones:
strides that go round, how a foot swings and rolls in each of them, how he stands, comes to rest, and leaps.

  python Tools/hero/opname/maak.py            (a few seconds; the recordings themselves lie in bron/, see BRONNEN.md for where they come from)
"""
import os
import sys

import numpy as np

import armen
import lijf as L
import lus
import pas
import poses
import rig as R

TO = np.diag([1., -1., 1.])                                        # from the sculpt to Unreal's space of the mesh
# name: [(loop, weight)], how much of the going up and down stays (his feet go quicker than those of the actor), toes out (degrees)
STRIDES = [("Walk", [("stap", .55), ("vrolijk", .45)], .9, 6), ("Jog", [("draf", .65), ("drafE", .35)], .85, 5), ("Run", [("ren", 1.)], .8, 3), ("Sprint", [("ren", .45), ("spurt", .55)], .7, 2), ("Off", [("weg", 1.)], .7, 4), ("Halt", [("rem", 1.)], .8, 5)]
CHEST = (24, 6)                                                    # the most his shoulders turn, and tip to the side, in a stride (degrees)
# name, recording, from, to, pictures a second, goes round, how much faster
CLIPS = [("Stand", "Neutral_ID", 8.2, 15., 30, True, 1.), ("Rest", "Female1_C02_RunToStand", 1.12, 2.75, 60, False, 1.35), ("Leap", "Female1_C19_RunToHopToWalk", 1.0, 1.66, 60, False, 1.)]


def yawed(M): return float(np.arctan2(-M[0, 1], M[1, 1]))


def local(G):
    """Against its parent, in Unreal's hand, (n, bones, 4) x y z w."""
    o = []
    for b in L.KEEP:
        g = TO @ G[b] @ TO
        if b in L.UP: g = np.swapaxes(TO @ G[L.UP[b]] @ TO, 1, 2) @ g
        o.append(L.smooth(L.quat(g)))
    return np.stack(o, 1)


def pelvis(F, G, hips):
    """How far the pelvis is from where it rests, centimetres."""
    r = F.rest["pelvis"]; return (hips + np.einsum("nij,j->ni", G["pelvis"], r - F.mid) - r) @ TO * 100.


def toes_out(G, deg):
    for e, s in (("l", 1), ("r", -1)):
        now = np.array([yawed(L.axisturn("x", 0) @ g) for g in G["foot_" + e]]); fore = np.einsum("nij,j->ni", G["foot_" + e], np.array([0, -1., 0])); y = np.arctan2(fore[:, 0], -fore[:, 1]); T = np.stack([L.axisturn("z", d) for d in np.degrees(np.radians(deg) * s - np.median(y)) * np.ones(len(now))])
        for b in ("foot_", "toe_"): G[b + e] = T @ G[b + e]


def strides(F):
    made = {k: lus.stride(F, v) for k, v in lus.LOOPS.items() if any(k == n for s in STRIDES for n, _ in s[1])}; out = []; legs = {k: armen.joints(F, *v[:2]) for k, v in made.items()}; A = armen.Arms(F, made["ren"][0])
    for name, parts, bob, toe in STRIDES:
        q0 = {b: L.smooth(L.quat(made[parts[0][0]][0][b])) for b in L.KEEP}; G = {b: L.mat(L.unit(sum(w * lus.same(L.smooth(L.quat(made[n][0][b])), q0[b]) for n, w in parts))) for b in L.KEEP}
        sh = sum(w * made[n][1] for n, w in parts); W = {k: sum(w * np.asarray(made[n][2][k]) for n, w in parts) for k in ("duty", "front", "back", "side", "go", "high", "out", "tip", "turn", "roll", "long", "time")}
        sh[:, 2] = sh[:, 2].mean() + (sh[:, 2] - sh[:, 2].mean()) * bob; W["yaw"] = np.radians(toe); toes_out(G, toe)
        W["go"] = np.maximum.accumulate(np.clip(W["go"] / W["go"].max(), 0, 1)); W["go"][0], W["go"][-1] = 0, 1; W["high"][0] = W["high"][-1] = 0
        armen.calm(G, *CHEST); A.put(G, sh, *armen.stride(name, legs, lus.ROWS)[:2])
        out.append((name, G, sh, W))
    return out, A


def clip(F, A, name, src, a, b, fps, loop, fast):
    T = pas.Take(F, src, a, b, turn=False); mean = np.degrees(yawed(L.mat(L.unit(L.smooth(L.quat(T.G["pelvis"]))[-60 if name == "Rest" else 0:].mean(0)))))
    if name == "Leap": w = T.hips[-1] - T.hips[0]; mean = np.degrees(np.arctan2(w[0], -w[1]))
    T.rotate(-mean); T.feet(); n = int(round((T.n - 1) / T.fps / fast * fps)) + 1; at = np.linspace(0, T.n - 1, n); G = {k: L.mat(L.unit(L.spline(L.smooth(L.quat(g)), at))) for k, g in T.G.items()}; h = L.spline(T.hips, at)
    if name == "Leap": h = np.tile([0, 0, .545], (n, 1))
    else:
        feet = np.mean([f[-30:, :2].mean(0) for f in T.flat], 0) if name == "Rest" else np.mean([f[:, :2].mean(0) for f in T.flat], 0); h[:, :2] -= feet
        if name == "Rest": h[:, :2] *= np.linspace(0, 1, n)[:, None] ** .5 * .6                                  # where he is belongs to the game
    toes_out(G, 7); arms(A, name, G, h, np.arange(n) / fps)
    if loop:                                                                # the end runs over into the beginning
        m = int(.8 * fps); k = np.linspace(0, 1, m); k = (k * k * (3 - 2 * k))
        for b2 in G: q = L.smooth(L.quat(G[b2])); e = lus.same(q[-m:], q[:m]); G[b2] = L.mat(L.unit(np.concatenate([q[:m] * k[:, None] + e * (1 - k)[:, None], q[m:-m]])))
        h = np.concatenate([h[:m] * k[:, None] + h[-m:] * (1 - k)[:, None], h[m:-m]])
    return G, h


def arms(A, name, G, h, t):
    """Standing: beside his thighs. Coming to rest: what is left of the swing is gone in less than half a second. Leaping: ahead and behind, not out."""
    turns = float(name != "Leap"); J = armen.joints(A.F, G, h); T = armen.trunk(J, turns); lean = np.degrees(np.arcsin(-T[:, 1, 2])); g = []
    for v in armen.arms(J, turns):
        a = armen.angles(v); m = a.mean(0)
        if name == "Leap": a = armen.swing(a, out=15, wide=.15, far=.6, bends=.3); a[:, 0] = 38 * np.tanh(a[:, 0] / 50); a[:, 2] -= m[2] - 58; a[:, 3] = np.clip(a[:, 3], -20, 5)
        else:
            k = .55 if name == "Stand" else .5 * np.exp(-t / .16); a[:, 0] = lean - 7 + (np.clip(a[:, 0] - m[0], -10, 10) if name == "Stand" else np.clip(a[:, 0], -30, 30)) * k; a[:, 1] = 13 + np.clip((a[:, 1] - m[1]) * k * .8, -5, 5); a[:, 2] = 14 + (np.clip(a[:, 2] - m[2], -12, 12) if name == "Stand" else a[:, 2] - m[2]) * k; a[:, 3] = -8
        g.append(a)
    A.put(G, h, *g, turns=turns)


def main():
    import hero
    F = L.Figure(hero.rig()[0]); S, A = strides(F); rows, hips, feet, clips = [], [], [], []
    for name, G, sh, W in S:
        rows.append(local(G)); hips.append(pelvis(F, G, sh)); rows.append(rows[-1][:1]); hips.append(hips[-1][:1])
        f = lambda k: ",".join(f"{x + 0.:.5f}f" for x in W[k])  # noqa: E731
        feet.append(f"{{{W["duty"]:.4f}f,{W["front"]:.4f}f,{W["back"]:.4f}f,{W["side"]:.4f}f,{W["yaw"]:.4f}f,{{{f('go')}}},{{{f('high')}}},{{{f('out')}}},{{{f('tip')}}},{{{f('turn')}}},{{{f('roll')}}}}}"); print(f"{name:7} duty {W['duty']:.2f} front {W['front']:.2f} back {W['back']:.2f} side {W['side']:.3f} high {W['high'].max():.2f} hips {sh[:,2].min():.3f}-{sh[:,2].max():.3f}")
    first = len(S) * (lus.ROWS + 1)
    for c in CLIPS:
        G, h = clip(F, A, *c); q = local(G); p = pelvis(F, G, h); clips.append(f"{{{first},{len(q)},{c[4]}.f,{'true' if c[5] else 'false'}}}"); rows += [q, q[:1] if c[5] else q[-1:]]; hips += [p, p[:1] if c[5] else p[-1:]]; first += len(q) + 1; print(c[0], len(q), "pictures", f"hips {h[:,2].min():.3f}-{h[:,2].max():.3f} x {h[:,0].min():.3f}..{h[:,0].max():.3f}")
    Q = np.concatenate(rows); H = np.concatenate(hips); Q = np.clip(np.round(Q * 32767), -32767, 32767).astype(int).reshape(len(Q), -1); H = np.clip(np.round(H * 100), -32767, 32767).astype(int)
    nl = "\n"; text = f"""// Made by Tools/hero/opname/maak.py from recordings of real people. Do not edit by hand. Sources and licences: Tools/hero/opname/BRONNEN.md.
// Movement: "Open Motion Project", Advanced Computing Center for the Arts and Design (ACCAD), The Ohio State University, CC BY 3.0;
// "The 100STYLE Dataset", Ian Mason, CC BY 4.0. Changed: put on the body of a child, steps averaged and joined into strides.
#pragma once
#include "CoreMinimal.h"

namespace IslandOpname
{{
constexpr int Rows={len(Q)}, Bones={len(L.KEEP)}, Beat={lus.ROWS};                    // Beat: pictures in a stride; one more follows, the first again
enum EStride : int {{ {', '.join(s[0] for s in S)}, Strides }};
enum EClip : int {{ {', '.join(c[0] for c in CLIPS)}, Clips }};
struct FClip {{ int First,Frames; float Fps; bool Loop; }};
static const FClip Films[Clips]={{{','.join(clips)}}};
static const uint8 Bone[Bones]={{{','.join(str(R.BI[b]) for b in L.KEEP)}}};
static const island::tred::Tread Feet[Strides]={{
{(','+nl).join(feet)}}};
static const int16 Hips[Rows][3]={{{','.join('{'+','.join(map(str, r))+'}' for r in H)}}};             // of the pelvis, tenths of a millimetre from where it rests
static const int16 Turns[Rows][Bones*4]={{
{(','+nl).join('{'+','.join(map(str, r))+'}' for r in Q)}}};
}}
"""
    p = os.path.join(L.HERE, "..", "..", "..", "Source", "Eiland", "IslandOpname.inl"); open(p, "w").write(text); print(f"{len(Q)} rows, {os.path.getsize(p)//1024} KB of text, {Q.size*2//1024} KB in the program")


if __name__ == "__main__": main()
