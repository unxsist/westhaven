"""What does he see from behind? Rays from 24 places round every model, as the export writes it: a hit on the wrong side of a face is a hole in the game.
blender -b --factory-startup --python Tools/gevel/gaten.py -- [names, or a part of them] nofbx [zonder]      GAAT <name> <share of what he sees> : material, square metres, where"""
import sys
import math
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
zonder = 'zonder' in sys.argv                # before the turning tool
if zonder:
    sys.argv.remove('zonder')
import build
import numpy as np
from kant import kant, lappen, TWEE
from mathutils.bvhtree import BVHTree
from mathutils import Vector
from collections import defaultdict
totaal = 0
for naam, p in sorted(build.parts.items()):
    if naam.startswith("Flank"):
        continue
    p = p.pack() if zonder else kant(p.pack(), naam, stil=True)
    Ps, Ts, mat, twin, off = [], [], [], [], 0
    for m, l in p.mats.items():
        for c in l:
            P, T = np.asarray(c[0], float), np.asarray(c[1])
            Ps.append(P), Ts.append(T + off), mat.extend([m] * len(T)), twin.append(lappen(P, T)[2])
            off += len(P)
    P, T, twin = np.concatenate(Ps), np.concatenate(Ts), np.concatenate(twin)
    n = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]])
    tree = BVHTree.FromPolygons(P.tolist(), T.tolist(), all_triangles=True)
    used = P[np.unique(T)]
    lo, hi = used.min(0), used.max(0)
    if hi[2] > 3.:
        lo[2] = max(lo[2], -.3)                      # he stands on the ground, not beside the foundations
    mid, r = (lo + hi) / 2, float(np.linalg.norm((hi - lo)[:2])) / 2
    raak = fout = 0
    waar = defaultdict(lambda: [0., np.zeros(3), None])
    for k in range(24):
        a = 2 * math.pi * (k + .37) / 24
        ver = max(9., r * 2.1) if k % 2 else max(5., r * 1.25)
        eye = np.array([mid[0] + ver * math.cos(a), mid[1] + ver * math.sin(a), lo[2] + (2.4 if k % 3 else max(2.4, (hi[2] - lo[2]) * 1.15))])
        kijk = np.array([mid[0], mid[1], lo[2] + (hi[2] - lo[2]) * .42]) - eye
        kijk /= np.linalg.norm(kijk)
        rechts = np.cross(kijk, (0, 0, 1.))
        rechts /= np.linalg.norm(rechts)
        op = np.cross(rechts, kijk)
        cel = 2 * .85 / 72
        for i in range(72):
            for j in range(54):
                d = kijk + rechts * ((i + .5) * cel - .85) + op * ((j + .5) * cel - .64)
                d /= np.linalg.norm(d)
                o, over = Vector(eye), 0.
                for _ in range(4):                     # through what shows both sides or is glass he looks on
                    hit, _n, t, far = tree.ray_cast(o, Vector(d))
                    if t is None or mat[t] != "glass":
                        break
                    over += far + .002
                    o = hit + Vector(d) * .002
                if t is None or mat[t] in TWEE or twin[t]:
                    continue
                raak += 1
                if float(n[t] @ d) > 0:
                    fout += 1
                    q = np.array(hit)
                    w = waar[(mat[t], round(q[0] / 2.5), round(q[1] / 2.5), round(q[2] / 2.5))]
                    w[0] += 1
                    w[1] += q
                    w[2] = eye if w[2] is None else w[2]
    totaal += fout
    if fout:
        L = sorted(waar.items(), key=lambda e: -e[1][0])
        per = defaultdict(int)
        for (m, *_), w in waar.items():
            per[m] += int(w[0])
        print("GAAT %-14s %5.2f%%  %s ; %s" % (naam, 100. * fout / max(1, raak), " ".join("%s %d" % e for e in sorted(per.items(), key=lambda e: -e[1])),
              "; ".join("%s %d at (%.2f %.2f %.2f) from (%.1f %.1f %.1f)" % (k[0], w[0], *(w[1] / w[0]), *w[2]) for k, w in L[:4])), flush=True)
print("GAAT_READY %d" % totaal, flush=True)
