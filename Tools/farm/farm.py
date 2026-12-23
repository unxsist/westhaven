"""The beasts of the farm, the meadows and the ponds.

    blender -b --factory-startup --python Tools/farm/farm.py -- [--only cow_bont,sheep_wit] [--look] [--draft] [--out Art/Farm]

Sculpted and painted with the tools of Tools/hero (distance fields). Tools/ImportFarm.py puts them in the project, Tools/Folk.py tells the game which rows they play.
"""
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE]
import beast  # noqa: E402
import studio  # noqa: E402

KINDS = {}
for name, px in (("cow", 2048), ("sheep", 2048), ("horse", 2048), ("poultry", 1024)):
    try:
        mod = __import__(name)
    except ImportError:
        continue
    KINDS.update({f"{p}_{k}": (mod, f"{p}_{k}" if name == "poultry" else k, px) for p, k in mod.NAMES})


def main():
    av = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    out = av[av.index("--out") + 1] if "--out" in av else os.path.join(beast.ROOT, "Art", "Farm")
    only = av[av.index("--only") + 1].split(",") if "--only" in av else list(KINDS)
    os.makedirs(out, exist_ok=True)
    if not os.path.exists(os.path.join(out, "fur_noise.png")) or "--noise" in av:
        import sheep
        studio.reset()
        sheep.noise(out)
    for n in only:
        mod, k, size = KINDS[n]
        t = time.time()
        studio.reset()
        if "--seen" not in av:
            mod.make(k, out, 1024 if "--draft" in av else size)
        print(f"FARM {n} {time.time() - t:.0f} s", flush=True)
        if "--look" in av:
            shots = mod.LOOK[n.split("_")[0]] if isinstance(mod.LOOK, dict) else mod.LOOK
            beast.look(out, "farm_" + n, shots)
    print("FARM DONE", flush=True)


if __name__ == "__main__":
    main()
