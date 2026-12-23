"""Makes the animals: blender -b --factory-startup --python Tools/dieren/build.py -- <name[:variant]> ... [--draft] [--size 2048] [--look] [--only-look] [--poses frames.txt az dist z]
Writes Art/Dieren/dier_<name>.glb/_lod*/_col/_orm/_nrm/.json; pictures in Art/Dieren/work."""
import importlib
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.join(os.path.dirname(HERE), "pet")]
import dierkit as K  # noqa: E402
import numpy as np  # noqa: E402

av = sys.argv[sys.argv.index("--") + 1:]
num = lambda k, d: type(d)(av[av.index(k) + 1]) if k in av else d  # noqa: E731
names = []
for a in av:
    if a.startswith("--"):
        break
    names.append(a)
draft, out = "--draft" in av, os.path.join(K.ROOT, "Art", "Dieren")
size = num("--size", 1024 if draft else 2048)
os.makedirs(out, exist_ok=True)
K.asset.work(out)
for n in names:
    t0 = time.time()
    mod, _, variant = n.partition(":")
    m = importlib.import_module(mod)
    label = "dier_" + (variant or mod)
    if "--only-look" not in av and "--poses" not in av:
        K.studio.reset()
        A, B = m.make(size, .62 if draft else 1.0, **(dict(variant=variant) if variant else {}))
        K.wrap(A)
        if hasattr(A, 'light'):                             # white fur keeps its light
            dark, A.shade = A.shade, lambda P, N, a=A: a.light + (1 - a.light) * a.dark(P, N)
            A.dark = dark
        most = max(p['W'].shape[1] for p in A.pieces)       # joints that came later (wings): nothing of what was made before hangs on them
        for p in A.pieces:
            p['W'] = np.pad(p['W'], ((0, 0), (0, most - p['W'].shape[1])))
        A.build(margin=.0016)
        K.write(B, A, out, getattr(A, "groom", None), **getattr(A, "how", {}))
        print(f"DIER {label} built in {time.time() - t0:.0f} s", flush=True)
    if "--look" in av or "--only-look" in av:
        K.look(out, label, getattr(m, "LOOKS_" + variant.upper(), None) or m.LOOKS, boy=getattr(m, "BOY", None))
    if "--poses" in av:
        i = av.index("--poses")                             # several files with commas between them: each its own strip
        for one in av[i + 1].split(","):
            fr = [np.array([float(q) for q in l.split()[1:]], np.float32).reshape(-1, 3, 4) for l in open(one) if l.startswith("F")]
            K.look(out, label, [((0, 0, float(av[i + 4])), float(av[i + 3]), float(av[i + 2]), 7)], res=(480, 360), samples=8, tag="_" + os.path.splitext(os.path.basename(one))[0], frames=fr)
    print(f"DIER {label} ready {time.time() - t0:.0f} s", flush=True)
