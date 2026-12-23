"""The drawn triangles of the whole house, read only:  blender -b -P Tools/klein/dump.py -- tmp/huis.npz   (the court needs the triangulation of Blender)
Writes nothing into Art/ or Source/."""
import sys, time, json, shutil
from pathlib import Path
HERE = Path(__file__).resolve().parent
# A copy in tmp/, with the artwork of the common tree beside it: the generator looks for its models two folders up, and here Art/ only holds what is mine.
B = HERE.parents[1] / "tmp" / "bouw"; ART = HERE.parents[2] / "zes" / "Art"
shutil.rmtree(B / "Tools", ignore_errors=True); shutil.copytree(HERE.parent / "house", B / "Tools" / "house")
if not (B / "Art").exists(): (B / "Art").symlink_to(ART)
sys.path.insert(0, str(B / "Tools" / "house"))
import numpy as np
OUT = sys.argv[-1]
import build
P = build.assemble()
V, M, names = [], [], []
def take(name, mesh, place=None):
    for mat, part in mesh.parts.items():
        i = len(names); names.append(name + "|" + mat); tri = triangles(mesh, mat)
        V.append(tri.astype(np.float32)); M.append(np.full(len(tri), i, np.int32))
def triangles(mesh, mat):
    d = mesh.parts[mat]; pts = np.concatenate(d["P"])
    q = np.concatenate(d["q"]) if d["q"] else np.zeros((0, 4), int); t = np.concatenate(d["t"]) if d["t"] else np.zeros((0, 3), int)
    return pts[np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]], t])]
for n, m in P.meshes.items():
    take(n, m)
np.savez(OUT, v=np.concatenate(V), m=np.concatenate(M))
Path(OUT).with_suffix(".json").write_text(json.dumps(dict(names=names, pieces=P.pieces, doors=P.doors, inside={k: v for k, v in P.inside.items()}, basins=P.basins, slabs=[list(s) for s in P.slabs]), default=float))
print("TRIANGLES", sum(map(len, V)), "PARTS", len(names))
