"""Movement proof: blender -b --python Tools/dino/strip.py -- out.jpg kind frames.txt az dist res : the finished mesh in the poses that the game's own mover worked out."""
import json, math, os, sys
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import kit  # noqa
import proof  # noqa
import bpy
av = sys.argv[sys.argv.index("--") + 1:]
out = os.path.join(kit.ROOT, "Art", "Dino")
for job in av:
    dst, kind, txt, az, dist, tz = job.split(",")
    F = [np.array([float(v) for v in l.split()[1:]], np.float32).reshape(-1, 3, 4) for l in open(txt) if l.startswith("F")]
    kit.studio.reset(); proof._parts.clear()
    z = np.load(os.path.join(out, "work", "dino_" + kind + "_mesh.npz"))
    side = json.load(open(os.path.join(out, "dino_" + kind + ".json")))
    V, W = z["V"].astype(np.float32), z["W"].astype(np.float32)
    mat = proof.material(out, "dino_" + kind, [(.5, .5, .5)] * 4)
    size = max(side["high"][1] - side["low"][1], side["high"][2]) if "high" in side else 5
    for i, B in enumerate(F):
        P = np.einsum("nk,kij,nj->ni", W, B, np.concatenate([V, np.ones((len(V), 1), np.float32)], 1))
        for o in [o for o in bpy.data.objects if o.name.startswith("a")]:
            bpy.data.objects.remove(o, do_unlink=True)
        kit.studio.mesh("a", P, z["tri"], uv=z["UV"].reshape(-1, 2), mats=[mat])
        kit.studio.shoot(dst.replace(".jpg", f"_{i}.jpg"), (0, 0, float(tz)), float(dist), az=float(az), el=8, lens=50, res=(480, 360), samples=8, bg=(.62, .76, .95))
print("STRIP ok")
