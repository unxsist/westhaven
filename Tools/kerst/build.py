"""The Christmas kit, in Blender. usage: blender -b --factory-startup --python Tools/kerst/build.py -- [fbx] [shots[=Name,Name]]
fbx: write Art/Kerst/SM_Kerst<Name>.fbx and stats.json (imported by Tools/KerstArt.py). shots: photographs in shots/kerst."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *

argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
parts = Parts()
for module in ("bomen", "dingen", "slee", "werkplaats", "circus", "sporen"):
    if (HERE / (module + ".py")).exists(): __import__(module).alle(parts)
kind = "Kerst"
if "fbx" in argv: maker.export(kind, parts, {}, True)
want = next((a.split("=")[1].split(",") for a in argv if a.startswith("shots=")), None)
if want or "shots" in argv:
    obs = {k: v for k, v in maker.export(kind, Parts({k: v for k, v in parts.items() if want is None or k in want}), {}, False).items()}
    stage()
    x = 0.
    out = ROOT / "shots" / "kerst"
    for ob in obs.values(): ob.hide_render = True
    for name, ob in obs.items():
        ob.hide_render = False
        d = ob.dimensions
        x += d.x / 2 + 1.5
        place(ob, x, 0, max(0., -min(v[2] for v in ob.bound_box)))
        s = max(d.x, d.z * 1.35, d.y) * .95
        shoot(out / (name + ".png"), (x + s * .55, s * 1.05, d.z * .5 + s * .30), (x, 0, d.z * .5), size=(760, 640), samples=20)
        x += d.x / 2 + 1.5
        ob.hide_render = True
