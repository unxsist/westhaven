"""Slits in a wall: a storey that does not reach the next floor leaves a strip through which he looks into (and through) the house. Every side is looked at straight from
outside on a grid of 10 cm; a strip of at most half a metre high and at least 1.5 m long that lies more than half a metre behind the wall right above AND right below it is
named.   blender -b --factory-startup --python Tools/gevel/kier.py -- [names, or a part of them] nofbx"""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import numpy as np
import build
import blind
blind.S = .10
S, HOOG, LANG, DIEP_ = .10, 5, 15, .5


def kieren(p):
    uit = []
    for naam, over, os_, kant, us in blind.KANT:
        r = blind.diepte(p, over, os_, kant, us)
        if r is None:
            continue
        D, M, _, u0 = r
        nu, nz = D.shape
        onder, boven = np.full_like(D, -1e9), np.full_like(D, -1e9)
        for k in range(1, HOOG + 1):
            onder[:, k:] = np.maximum(onder[:, k:], np.where(M[:, :-k], D[:, :-k], -1e9))
            boven[:, :-k] = np.maximum(boven[:, :-k], np.where(M[:, k:], D[:, k:], -1e9))
        open_ = (D < np.minimum(onder, boven) - DIEP_) & (np.abs(onder - boven) < .25) & (onder > -1e8)
        for j in range(3, nz - 3):
            rij, i = open_[:, j], 0
            while i < nu:
                if not rij[i]:
                    i += 1
                    continue
                e, mis = i, 0                                   # a post or a pipe before it does not end it
                k = i
                while k < nu and mis < 4:
                    mis = 0 if rij[k] else mis + 1
                    e = k + 1 if rij[k] else e
                    k += 1
                if rij[i:e].sum() >= LANG:
                    uit.append((("front", "right", "back", "left")[naam], round(j * S, 1), round(u0 + i * S, 1), round(u0 + e * S, 1), round(float(np.median((np.minimum(onder, boven) - D)[i:e, j].clip(0, 99))), 1)))
                i = e + 1
    return uit


if __name__ == "__main__":
    n = 0
    for naam, p in build.parts.items():
        K = kieren(p)
        n += bool(K)
        if K:
            print("KIER %s %d strips: %s" % (naam, len(K), "; ".join("%s z %.1f from %.1f to %.1f, %.1f deep" % k for k in K[:14])), flush=True)
    print("KIER_READY %d parts, %d with slits" % (len(build.parts), n), flush=True)
