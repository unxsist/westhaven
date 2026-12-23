"""Build the house. Pure layout:  python build.py --inl          (writes Source/Eiland/IslandHouse.inl)
In Blender:                    blender -b -P build.py -- [--fbx] [--shots day:court,bay night:court] [--only a,b] [--samples 64]
"""
import sys, importlib, json, time
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
ROOT = HERE.parents[1]
args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]


def opt(name, default=None):
    return args[args.index(name) + 1] if name in args else default


from plan import Plan

MODULES = [m for m in ("shell", "outside", "garden", "slide", "ground", "first", "roof") if (HERE / (m + ".py")).exists()]


def assemble(only=None):
    P = Plan()
    for m in only or MODULES:
        t = time.time(); importlib.import_module(m).build(P); print("BUILD %s %.1fs" % (m, time.time() - t), flush=True)
    sort_glass(P)
    return P


def sort_glass(P):
    """Nanite draws no see-through material, and one such slot switches it off for the whole mesh:
    everything of glass and water moves to Glass (seen from afar) or GlassIn (rooms). Doors keep their own panes."""
    from mats import MATS
    from kit import Mesh
    see = {n for n, v in MATS.items() if v["kind"] in ("glass", "water")}
    for n in list(P.meshes):
        m = P.meshes[n]
        if P.inside.get(n) is None or n in ("Glass", "GlassIn") or not (see & set(m.parts)):
            continue
        to = P.mesh("GlassIn", True) if P.inside[n] else P.mesh("Glass")
        for mat in sorted(see & set(m.parts)):
            t = Mesh("t"); t.parts[mat] = m.parts.pop(mat); to.add(t)


if __name__ == "__main__":
    only = opt("--only"); P = assemble(only.split(",") if only else None)
    total = {True: 0, False: 0}
    for n, m in P.meshes.items():
        t = m.tris(); total[P.inside.get(n, True)] += t
        print("MESH %-14s %-7s %8d tris  %2d slots" % (n, {True: "inside", False: "outside", None: "part"}[P.inside.get(n)], t, len(m.parts)))
    print("TOTAL outside %d inside %d   slabs %d pieces %d lamps %d doors %d nooks %d" % (total[False], total[True], len(P.slabs), len(P.pieces), len(P.lamps), len(P.doors), len(P.nooks)))
    if "--inl" in args:
        (ROOT / "Source" / "Eiland" / "IslandHouse.inl").write_text(P.inl(), encoding="ascii"); print("INL written")
        live = [p for p in P.pieces if P.meshes[p[0]].parts]                 # the same data for the proof pictures in Unreal
        (ROOT / "work" / "house" / "layout.json").write_text(json.dumps(dict(pieces=live, doors=P.doors, lamps=P.game_lamps(), nooks=P.nooks, slabs=[s[:6] for s in P.slabs], basins=P.basins)), encoding="ascii")
    if "--fbx" in args or "--shots" in args:
        import blend
        blend.run(P, args, opt)
