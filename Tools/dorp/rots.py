"""The red rock of the gold town as walls: Art/Dorp/ruw/rots.npz (the skin that goudmijn.py makes) -> Art/Dorp/ruw/rots.json, blocks [x, y, half x, half y, top].
tmp/venv/bin/python Tools/dorp/rots.py  (numpy, shapely)"""
import json
from pathlib import Path
import numpy as np
from shapely import Polygon, Point, prepare
RUW = Path(__file__).resolve().parents[2] / "Art/Dorp/ruw"
CEL = 2.0


def main():
    R = np.load(RUW / "rots.npz")["R"]
    m = len(R)
    lagen = [(Polygon(R[i][:, :2]).buffer(0), float(R[i][:, 2].mean())) for i in range(4, m, 6)]
    for p, _ in lagen:
        prepare(p)
    lo, hi = R.reshape(-1, 3).min(0)[:2], R.reshape(-1, 3).max(0)[:2]
    nx, ny = (np.ceil((hi - lo) / CEL)).astype(int)
    top = np.zeros((ny, nx))
    for j in range(ny):
        for i in range(nx):
            q = Point(lo[0] + (i + .5) * CEL, lo[1] + (j + .5) * CEL)
            for p, z in lagen:
                if p.contains(q):
                    top[j, i] = max(top[j, i], z)
    laag = np.round(top / 3.) * 3.                          # steps of three metres, so that neighbours can go together
    vrij, uit = top > 0, []
    for j in range(ny):
        for i in range(nx):
            if not vrij[j, i]:
                continue
            i1 = i
            while i1 + 1 < nx and vrij[j, i1 + 1] and laag[j, i1 + 1] == laag[j, i]:
                i1 += 1
            j1 = j
            while j1 + 1 < ny and all(vrij[j1 + 1, i:i1 + 1]) and all(laag[j1 + 1, i:i1 + 1] == laag[j, i]):
                j1 += 1
            vrij[j:j1 + 1, i:i1 + 1] = False
            uit.append([round(float(v), 2) for v in (lo[0] + (i + i1 + 1) / 2 * CEL, lo[1] + (j + j1 + 1) / 2 * CEL, (i1 - i + 1) * CEL / 2, (j1 - j + 1) * CEL / 2, top[j:j1 + 1, i:i1 + 1].max())])
    (RUW / "rots.json").write_text(json.dumps(uit))
    print(len(uit), "blocks", nx, ny)


main()
