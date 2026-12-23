"""Makes the models: blender -b --factory-startup --python Tools/tocht/maak.py -- [module or name...] [klad]. Writes only what changed. Several of these may run beside each other with other names."""
import sys, time, traceback
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import basis
MODULES = ("draak", "hal", "gang", "spoor", "poort", "spul", "water", "lucht", "boom", "stad")
wil = [a for a in (sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []) if a != "klad"]
basis.KLAD = "klad" in sys.argv
import bpy
bpy.ops.wm.read_factory_settings(use_empty=True)
for m in MODULES:
    if wil and m not in wil and not any(w[:1].isupper() for w in wil): continue
    for naam, f in __import__(m).maak().items():
        if wil and m not in wil and naam not in wil: continue
        t = time.time()
        try: basis.schrijf({naam: f()}); print("MADE %-14s %.0f s" % (naam, time.time() - t), flush=True)
        except Exception: print("BAD", naam); traceback.print_exc()
