"""The buildings with a face, in Blender: blender -b --factory-startup --python build.py -- [names, or a part of them] [nofbx]
With alleennieuw a model that is the same as its stats/ is not written, also when its file is not there (a machine that only gets the stats).
Writes Art/Gevel/SM_Gevel<Name>.fbx (only what changed), stats/<Name>.json and vorm/<Name>.json; then run vorm.py. all.sh does everything."""
import sys
import time
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from bouw import *
import importlib
argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
fbx = "nofbx" not in argv
wil = [a for a in argv if a not in ("nofbx", "grond", "alleennieuw")]
gebouwen, parts = [], Parts()
import bouw
for mod in ("slank", "wolken", "villa", "berg", "berg2", "smal", "steiger", "verre", "verre2", "verre3", "verre4", "water", "erf", "oever", "huizen_", "blokken", "publiek", "diensten", "groot", "torens", "nieuw", "los", "lijnen", "flank", "klein", "schuiten", "speeltuin", "speeltuin2", "giraf", "rij", "feest", "feest2", "bezoek", "zalen", "spel"):
    if not (HERE / (mod + ".py")).exists():
        continue
    M = importlib.import_module(mod)
    for maak in M.lijst() if hasattr(M, "lijst") else []:
        naam, f = maak
        if wil and not any(w.lower() in naam.lower() for w in wil):
            continue
        t = time.time()
        g = f()
        for x in g if isinstance(g, (list, tuple)) else [g]:
            if isinstance(x, Gebouw):
                gebouwen.append(x)
                parts[x.naam] = x.p
            else:
                parts[x[0]] = x[1]
        print("BUILT %-14s %.1f s" % (naam, time.time() - t), flush=True)
if __name__ == "__main__":
    schrijf_vorm(gebouwen)
    export(parts, fbx)
    print("GEVEL_READY %d parts, %d tris" % (len(parts), sum(p.tris() for p in parts.values())), flush=True)
