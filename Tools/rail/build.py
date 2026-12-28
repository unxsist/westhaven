"""The railway, in Blender: the trains, the line and the stations.
usage: blender -b --factory-startup --python build.py -- [fbx] [kijk] [stoom] [snel] [panorama] [goederen] [lijn] [halte] [lucht]
Without names: everything. fbx: write Art/Rail/*.fbx, stats.json (Tools/ImportRail.py brings them in) and Source/Eiland/IslandRailPlan.inl.
kijk: small previews in shots/kijk (no graphics card needed; proef/kijk.cpp).
Game axes, metres. Every piece that goes along the line runs along +x with the top of the rails at z 0; right of the line is +y."""
import importlib
import json
import sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from werk import *
import vlak

argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
ALL = [m for m in ("stoom", "snel", "panorama", "goederen", "lijn", "halte", "lucht", "brug", "tweede", "goud", "hef", "eiland", "eiland2", "eiland3", "eiland4", "eiland5", "eiland6", "eiland7") if (HERE / (m + ".py")).exists()]
names = [m for m in ALL if any(a.startswith(m) for a in argv)] or ALL
seats = {}
for m in names:
    mod, parts = importlib.import_module(m), Parts()
    mod.make(parts, seats)
    if "ruw" not in argv:
        for name, p in parts.items():
            moved, left = vlak.lift(p)
            if moved:
                print("VLAK %-20s %5d faces lifted, %d clashes left" % (name, moved, left), flush=True)
    if "kijk" in argv:
        mod.views(parts, ROOT / "shots" / "kijk")
    if "fbx" in argv:
        export(parts, True, getattr(mod, "LOOSE", ()))
    else:
        shell_check(parts, getattr(mod, "LOOSE", ()))
        print("TRIS", m, sum(p.tris() for p in parts.values()), flush=True)
seen()


def table(seats):
    """What the game must know of the models: seats, heads of cows, clocks, names, lamps and solids of the stations. Kept piece by piece in Art/Rail/plan.json."""
    file = ART / "plan.json"
    old = json.loads(file.read_text()) if file.exists() else {}
    for k, v in seats.items():
        if k == "PLAN":
            for i, p in v.items():
                old["Halte%d" % i] = p
        elif v:
            old[k] = v
    old = json.loads(json.dumps(old, default=float))
    file.write_text(json.dumps(old, indent=0, sort_keys=True))
    if len(old) < 20:
        return print("PLAN not complete yet:", len(old), flush=True)
    f = lambda *a: ",".join("0" if abs(x) < 1e-3 else ("%.3f" % x).rstrip("0") + "f" if abs(x - round(x)) > 1e-4 else "%d.f" % round(x) for x in a)
    o = ["// Made by Tools/rail/build.py (fbx) from the models; do not edit. Metres in the axes of the model.",
         "// Seats: x, y, height of the cushion, the way one looks (degrees, 0 along the train)."]
    o += ["struct Zit { float x,y,z,yaw; };"]
    for k in ("Steam", "Express", "ExpressEngine", "PanoramaTuin", "PanoramaIJs", "PanoramaSpeel", "COWS"):
        r = [list(q) for q in old[k]]
        if k == "COWS":
            r = [[a, b, c, math.degrees(d)] for a, b, c, d in r]
        o.append("inline constexpr Zit %s[]={%s};" % ("Koeien" if k == "COWS" else "Zit" + k, ",".join("{%s}" % f(*q) for q in r)))
    o += ["// The stations: clocks (x, y, z, degrees, size), lamps, posts and things that stand in the way (x, y, radius), half its length, its depth, and where the name hangs (x, y, z, size).",
          "struct Klokje { float x,y,z,yaw,size; }; struct Paal { float x,y,r; };",
          "struct Gebouw { float half,depth; float sign[4]; std::vector<Klokje> clocks; std::vector<Paal> lamps,posts; };",
          "inline const Gebouw Gebouwen[15]={"]
    for i in range(15):
        p = old["Halte%d" % i]
        o.append("    {%s,{%s},{%s},{%s},{%s}}," % (f(p["half"], p["depth"]), f(*p["sign"]), ",".join("{%s}" % f(*c) for c in p["clocks"]), ",".join("{%s}" % f(*c) for c in p["lights"]), ",".join("{%s}" % f(*c) for c in p["solid"])))
    o[-1] = o[-1].rstrip(",") + "};"
    (ROOT / "Source" / "Eiland" / "IslandRailPlan.inl").write_text("\n".join(o) + "\n")
    print("PLAN written", flush=True)


if "fbx" in argv:
    table(seats)
