"""Quick look at parts, on a Linux PC: blender -b --factory-startup --python kijk.py -- <module> <out folder> <Part:x,y,z:ax,ay,az[:lens]> ..."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *
args = sys.argv[sys.argv.index("--") + 1:]
mod = __import__(args[0])
parts = Parts()
mod.alle(parts)
want = [a.split(":")[0] for a in args[2:]]
sub = Parts({k: v for k, v in parts.items() if k in want})
obs = export(sub, False, getattr(mod, "LOOSE", ()))
stage(-.02)
for a in args[2:]:
    q = a.split(":")
    for n, o in obs.items():
        o.hide_render = n != q[0]
    v = [tuple(float(x) for x in s.split(",")) for s in q[1:3]]
    shoot(Path(args[1]) / ("%s.png" % q[0]), v[0], v[1], float(q[3]) if len(q) > 3 else 35, (800, 500), 12)
