"""Builds the parts of the crossings: blender -b --factory-startup --python bouw.py -- [fbx] [Name or group ...]
Without `fbx` nothing is written (a check). Groups are the modules below; a name is one part. `foto <folder> <Part:eye:to[:lens]> ...` photographs."""
import importlib.util
import sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent / "plek"), str(HERE.parent / "stad")]
spec = importlib.util.spec_from_file_location("basis_plek", HERE.parent / "plek" / "basis.py")
mod = importlib.util.module_from_spec(spec)
sys.modules["basis_plek"] = mod
spec.loader.exec_module(mod)
sys.path[:0] = [str(HERE)]
for k in [k for k in sys.modules if k == "basis"]:
    del sys.modules[k]
from basis import *

GROEPEN = [m for m in ("fjord", "eilandjes", "wad", "tunnels", "delta", "viaduct", "weg", "landing", "palmen", "touw", "race", "das", "strand", "uitzicht", "rivier") if (HERE / (m + ".py")).exists()]
args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
fbx = "fbx" in args
foto = args.index("foto") if "foto" in args else None
want = [a for a in args[:foto] if a != "fbx"]
shots = args[foto + 2:] if foto is not None else []
names = set(want) | {a.split(":")[0] for a in shots}
parts = Parts()
loose = []
for g in GROEPEN:
    m = __import__(g)
    loose += list(getattr(m, "LOOSE", ()))
    for n, f in m.DELEN.items():
        if n in names or (n not in getattr(m, "SCHETS", ()) and (not names or g in names)):
            parts[n] = f()
obs = export(parts, fbx, loose)
if foto is not None:
    out = Path(args[foto + 1])
    out.mkdir(parents=True, exist_ok=True)
    stage(-.02)
    for i, a in enumerate(shots):
        q = a.split(":")
        for n, o in obs.items():
            o.hide_render = n != q[0]
        v = [tuple(float(x) for x in s.split(",")) for s in q[1:3]]
        shoot(out / ("%s_%d.png" % (q[0], i)), v[0], v[1], float(q[3]) if len(q) > 3 else 35, (640, 400), 6)
