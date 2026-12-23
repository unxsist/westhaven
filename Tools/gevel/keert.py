"""Which surfaces are seen from behind: in the game those are holes, or black (the roof of grass of Turf1, 23 December).
blender -b --factory-startup --python keert.py -- [names] nofbx. Looks at every model from above, from four sides and slanting down from four corners; what is nearest there
must face the one who looks. Prints KEERT <model> <material> <m2> <from where> <a place>."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from build import *
TWEE = {"leaf", "flora", "doek"}                             # worn on both sides
PX, rng_ = .10, np.random.default_rng(1)
KIJK = {"above": (0, 0, 1), "front": (0, 1, 0), "back": (0, -1, 0), "left": (-1, 0, 0), "right": (1, 0, 0), "frontleft": (-1, 1, 1), "frontright": (1, 1, 1), "backleft": (-1, -1, 1), "backright": (1, -1, 1)}


def punten(p):
    p.pack()
    Q, N, M, namen = [], [], [], []
    for k, (mat, l) in enumerate(p.mats.items()):
        namen.append(mat)
        for P, T, *_ in l:
            A, B, C = P[T[:, 0]], P[T[:, 1]], P[T[:, 2]]
            n = np.cross(B - A, C - A)
            a = np.linalg.norm(n, axis=1)
            ok = a > 1e-10
            A, B, C, n, a = A[ok], B[ok], C[ok], n[ok] / a[ok][:, None], a[ok] / 2
            m = np.ceil(a / (PX * PX * .16)).astype(int)
            i = np.repeat(np.arange(len(a)), m)
            u, v = rng_.random(len(i)), rng_.random(len(i))
            f = u + v > 1
            u[f], v[f] = 1 - u[f], 1 - v[f]
            Q.append(A[i] + (B - A)[i] * u[:, None] + (C - A)[i] * v[:, None]), N.append(n[i]), M.append(np.full(len(i), k))
    return np.concatenate(Q), np.concatenate(N), np.concatenate(M), namen


def kijk(naam, p):
    Q, N, M, namen = punten(p)
    twee = np.array([m in TWEE for m in namen])
    erg = {}
    for waar, d in KIJK.items():
        d = unit(np.array(d, float))
        r = unit(np.cross((0, 0, 1.) if abs(d[2]) < .9 else (0, 1., 0), d))
        u = np.cross(d, r)
        x, y = np.floor(Q @ r / PX).astype(np.int64), np.floor(Q @ u / PX).astype(np.int64)
        sleutel, z, n = (x + 40000) * 100000 + y + 40000, Q @ d, N @ d
        o = np.lexsort((-z, sleutel))
        s = sleutel[o]
        eerst = np.concatenate([[True], s[1:] != s[:-1]])
        groep = np.cumsum(eerst) - 1
        top = z[o][eerst][groep]
        # In a cell of the picture: is anything within 6 cm of the nearest turned to us? Then it is a sheet with two sides or a thin board.
        dicht = z[o] > top - .06
        goed = np.zeros(groep[-1] + 1, bool)
        np.logical_or.at(goed, groep[dicht], (n[o] > -.02)[dicht] | twee[M[o]][dicht])
        i = o[eerst][~goed]
        i = i[n[i] < -.12]
        for k in np.unique(M[i]):
            j = i[M[i] == k]
            opp = len(j) * PX * PX
            if opp > erg.get(namen[k], (0,))[0]:
                erg[namen[k]] = (opp, waar, np.median(Q[j], axis=0))
    for mat, (opp, waar, q) in sorted(erg.items(), key=lambda e: -e[1][0]):
        if opp > .25:
            print("KEERT %-14s %-10s %7.2f m2 from %-10s near (%.1f, %.1f, %.1f)" % (naam, mat, opp, waar, *q), flush=True)


if __name__ == "__main__" or True:
    for naam, p in parts.items():
        kijk(naam, p)
    print("KEERT_READY %d" % len(parts), flush=True)
