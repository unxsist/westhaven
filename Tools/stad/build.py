"""The town kit, in Blender: shops, houses and everything on the pavement. usage: blender -b --factory-startup --python build.py [-- steeg achter ...: only these]
Writes Art/Stad/SM_Stad<Name>.fbx (only what changed) and stats.json."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from gereed import *
import winkels
import huizen
parts = Parts()
only = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
if not only:
    winkels.alle(parts)
    huizen.alle(parts)
for extra in only or ("hoeken", "straat", "spelen", "dak", "woningen", "goud", "strand", "speelgoed", "boerderij", "achter", "zijkant", "steeg", "hof", "lagune", "visser", "koepel", "vrolijk"):
    if (HERE / (extra + ".py")).exists():
        __import__(extra).alle(parts)
export(parts)
