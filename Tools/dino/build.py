"""Makes the dinosaurs: blender -b --factory-startup --python Tools/dino/build.py -- <names|all> [--draft] [--size 4096] [--look] [--only-look]
Writes Art/Dino/dino_<name>.glb/_lod*.glb/_col.jpg/_orm.jpg/_nrm.png/.json; pictures in Art/Dino/work."""
import importlib
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import kit  # noqa: E402

av = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
names = [a for a in av if not a.startswith("--") and not a.isdigit()]
draft = "--draft" in av
size = int(av[av.index("--size") + 1]) if "--size" in av else (1024 if draft else 4096)
out = os.path.join(kit.ROOT, "Art", "Dino")
for n in names:
    t0 = time.time()
    mod, _, variant = n.partition(":")
    m = importlib.import_module(mod)
    label = variant or mod
    if "--only-look" not in av:
        kit.studio.reset()
        kw = dict(variant=variant) if variant else {}
        A, B = m.make(size, .62 if draft else 1.0, **kw)
        kit.wrap(A)
        A.build(margin=.0016)
        B.write(A, out)
        print(f"DINO {label} built in {time.time() - t0:.0f} s", flush=True)
    if "--look" in av or "--only-look" in av:
        shots = getattr(m, "LOOKS_" + variant.upper(), None) if variant else m.LOOKS
        shots = shots or m.LOOKS
        kit.look(out, "dino_" + label, shots, boy=getattr(m, "BOY", (2.2, -2.2, 0)))
        for k, tags in enumerate(getattr(m, "POSES", []) if not variant else []):
            kit.look(out, "dino_" + label, tags[1], turn=tags[0], tag=f"_p{k}")
    print(f"DINO {label} ready {time.time() - t0:.0f} s", flush=True)
