"""The fair, in Blender: the rollercoaster De Draak (coaster.py) and everything round it (rides.py).
usage: blender -b --python build.py -- [fbx] [shots]
fbx: write Art/Park/SM_Park*.fbx and stats.json, imported by Tools/ImportPark.py. Run Tools/park/track.py first when the line changes."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from base import *
import coaster
argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
coaster.make()
try:
    import rides
    rides.make()
except ImportError as e:
    print("no rides yet", e)
import log
log.make()
export("Park", parts, origins, fbx="fbx" in argv)
(ROOT / "Art" / "Park" / "origins.json").write_text(json.dumps({k: v for k, v in origins.items()}, indent=1)) if "fbx" in argv else None
