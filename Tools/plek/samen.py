"""Several parts together in one picture, on a Linux PC: blender -b --factory-startup --python samen.py -- <out folder> <name:eye:to:lens;...> <Part[@x,y,z,yaw]> ..."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
args = sys.argv[sys.argv.index("--") + 1:]
sys.argv = sys.argv[:sys.argv.index("--")]
from basis import *
import kasteel
from mathutils import Matrix
# args: <out folder> <name:eye:to:lens;name:...> parts
names = [a.split("@")[0] for a in args[2:]]
kasteel.WANT = names
parts = Parts()
kasteel.alle(parts)
if "KDraak" in names:
    import draak
    draak.alle(parts)
obs = export(parts, False, list(parts))
for a in args[2:]:
    n, _, q = a.partition("@")
    if q:
        x, y, z, yaw = [float(v) for v in q.split(",")]
        obs[n].matrix_world = Matrix.Translation((x, -y, z)) @ Matrix.Rotation(-yaw, 4, "Z")
stage(-3.0)
for shot in args[1].split(";"):
    n, a, b, l = shot.split(":")
    shoot(Path(args[0]) / (n + ".png"), [float(x) for x in a.split(",")], [float(x) for x in b.split(",")], float(l), (1000, 600), 8)
