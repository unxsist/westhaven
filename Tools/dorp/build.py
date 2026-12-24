"""Makes the models of this kit: blender -b --factory-startup -t 2 --python Tools/dorp/build.py -- [names...] [nofbx]. Without names: everything that changed."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
from basis import *
import importlib
MODULES = [m for m in ("winter", "winter2", "land", "goudhuis", "goudmijn", "bergtop", "boerderij", "baan", "kust", "zon", "zonrug", "schat", "vulkaan") if (Path(__file__).parent / (m + ".py")).exists()]
wil = [a for a in argv if a != "nofbx"]
gebouwen, parts = [], {}


def probeer(f):
    """One mistake does not stop the others."""
    import time, traceback
    t = time.time()
    try:
        r = f()
        print("MAAK %-14s %.1f s" % (f.__name__, time.time() - t), flush=True)
        return r
    except Exception:
        print("FOUT", f.__name__, *[l for l in traceback.format_exc().splitlines() if "dorp" in l or "Error" in l][-5:], sep="\n  ", flush=True)


def erbij(nieuw):
    """Two scripts that make a model of the same name: the second would quietly win."""
    for n in set(nieuw) & set(parts):
        print("BAD two models are called", n, flush=True)
    parts.update(nieuw)


for m in MODULES:
    mod = importlib.import_module(m)
    for f in getattr(mod, "GEBOUWEN", ()):
        if not wil or f.__name__ in wil:
            g = probeer(f)
            if g is None:
                continue
            for x in (g if isinstance(g, (list, tuple)) else (g,)):
                x.module = m
                gebouwen.append(x)
                erbij({x.naam: x.p})
    for f in getattr(mod, "DINGEN", ()):                  # things without walls: a function that gives {name: Part}
        if not wil or f.__name__ in wil:
            erbij(probeer(f) or {})
# the houses of the west have rooms of their own behind the panes: no fridge, no television
WEST = {"kamer": "kamerwest", "kamerbreed": "kamerwinkel"}
for m in ("goudhuis", "goudmijn"):
    if m in MODULES:
        for g in gebouwen:
            if g.module == m:
                g.p.mats = {WEST.get(k, k): v for k, v in g.p.mats.items()}
if __name__ == "__main__":
    uitvoer(gebouwen, parts, "nofbx" not in argv)
