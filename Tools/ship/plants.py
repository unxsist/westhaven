"""Turns the downloaded CC0 plants (Poly Haven, glTF) into Tools/ship/plants.npz for the builder.
usage: python -I plants.py <folder with the downloads>"""
import json
import sys
from pathlib import Path
import numpy as np

DL = Path(sys.argv[1])
OUT = Path(__file__).resolve().parent / "plants.npz"
# plant: folder, quadrant of the Flora sheet (column, row), meshes to use
SETS = dict(fern=("fern_02", 0, 0, ("fern_02",)), calathea=("calathea_orbifolia_01", 1, 0, ("calathea_orbifolia_01",)),
            anthurium=("anthurium_botany_01", 0, 1, ("anthurium_botany_01",)), pachira=("pachira_aquatica_01", 1, 1, ("pachira_aquatica_01_leaves",)),
            trunk=("pachira_aquatica_01", 0, 0, ("pachira_aquatica_01_bark",)))
out = {}
for key, (folder, qx, qy, mats) in SETS.items():
    g = json.loads((DL / folder / (folder + ".gltf")).read_text())
    raw = (DL / folder / (folder + ".bin")).read_bytes()

    def get(i):
        a = g["accessors"][i]
        v = g["bufferViews"][a["bufferView"]]
        t = {5121: np.uint8, 5123: np.uint16, 5125: np.uint32, 5126: np.float32}[a["componentType"]]
        n = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}[a["type"]]
        o = v.get("byteOffset", 0) + a.get("byteOffset", 0)
        return np.frombuffer(raw, t, a["count"] * n, o).reshape(-1, n) if n > 1 else np.frombuffer(raw, t, a["count"], o)
    k = 0
    for m in g["meshes"]:
        for p in m["primitives"]:
            if g["materials"][p["material"]]["name"] not in mats:
                continue
            P = get(p["attributes"]["POSITION"])[:, [0, 2, 1]]
            N = get(p["attributes"]["NORMAL"])[:, [0, 2, 1]]
            U = get(p["attributes"]["TEXCOORD_0"]).astype(np.float64)
            T = get(p["indices"]).astype(np.int32).reshape(-1, 3)[:, ::-1]
            if key != "trunk":
                U = np.stack([U[:, 0] * .5 + qx * .5, 1 - (U[:, 1] * .5 + qy * .5)], 1)
            else:
                U = np.stack([U[:, 0], 1 - U[:, 1]], 1)
            for s, v in (("P", P.astype(np.float32)), ("N", N.astype(np.float32)), ("U", U.astype(np.float32)), ("T", T)):
                out["%s%d_%s" % (key, k, s)] = v
            print(key, k, len(T), "tris", P.min(0).round(2), P.max(0).round(2))
            k += 1
np.savez_compressed(OUT, **out)
