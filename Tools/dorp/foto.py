"""Pictures of the models: blender -b --factory-startup [-t 2] --python foto.py -- <out> [names] [nacht] [dicht] [cpu] [hoek=grad] [s=samples]"""
import sys, os
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
argv = sys.argv[sys.argv.index("--") + 1:]
vl = {a for a in argv if a in ("nacht", "dicht", "cpu", "achter")}
kv = dict(a.split("=") for a in argv if "=" in a)
uit, wil = argv[0], [a for a in argv[1:] if a not in vl and "=" not in a]
sys.argv = sys.argv[:sys.argv.index("--") + 1] + wil + ["nofbx"]
os.environ["DORP_DEUR"] = "1"                                                     # the front doors hang in the model on the picture
from build import *
from maker import stage, shoot
nacht = "nacht" in vl
stage(0.0, night=nacht)
sc = bpy.context.scene
sc.view_settings.exposure = -.6 if nacht else -2.6
if "cpu" not in vl:
    pr = bpy.context.preferences.addons["cycles"].preferences
    try:
        pr.compute_device_type = "HIP"
        pr.get_devices()
        for d in pr.devices:
            d.use = d.type == "HIP" and "RX" in d.name
        sc.cycles.device = "GPU"
    except Exception as e:
        print("CPU", e)
sc.render.image_settings.file_format = "JPEG"
sc.render.image_settings.quality = 88
os.makedirs(uit, exist_ok=True)
S = int(kv.get("s", 12 if "cpu" in vl else 40))
maat = (760, 540) if "cpu" in vl else (1400, 960)
obs = {n: to_blender(p.pack(), "SM_Dorp" + n, materiaal) for n, p in parts.items()}
for name, ob in obs.items():
    for o in obs.values():
        o.hide_render = o is not ob
    P = np.concatenate([c[0] for l in parts[name].mats.values() for c in l])
    lo, hi = P.min(0), P.max(0)
    if lo[2] < -1.2 and name[:4] not in ("Gron", "Slee", "Rail", "Rots"):                          # what hangs is held up for the picture
        ob.location.z = -float(lo[2])
        hi, lo = hi - [0, 0, lo[2]], lo - [0, 0, lo[2]]
    m, w, h = (lo[0] + hi[0]) / 2, max(hi[0] - lo[0], 1.5), hi[2]
    t = "-n" if nacht else ""
    print("TRIS", name, parts[name].tris(), [round(float(v), 2) for v in (*lo, *hi)], flush=True)
    if "dicht" in vl:
        shoot(os.path.join(uit, name + "-c%s.jpg" % t), (m + w * .16, hi[1] + max(4.5, w * .32), 2.0), (m, 0, min(2.2, h * .4)), 22, maat, S)
        continue
    d = max(w * 1.02, h * 1.0, 4)
    s = -1 if "achter" in vl else 1
    shoot(os.path.join(uit, name + "-a%s.jpg" % t), (m + d * .62 * s, hi[1] * .5 + d * .95 * s, max(2.4, h * .32)), (m, (lo[1] + hi[1]) * .3, h * .44), 26, maat, S)
