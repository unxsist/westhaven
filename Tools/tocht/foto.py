"""Pictures of the models: blender -b --factory-startup -t 2 --python Tools/tocht/foto.py -- <out> <view> [klad] [s=samples] [b=width]. Views below."""
import sys, os
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import basis
from basis import *
import bpy
argv = sys.argv[sys.argv.index("--") + 1:]
kv = dict(a.split("=") for a in argv if "=" in a); los = [a for a in argv if "=" not in a]
basis.KLAD = "klad" in los
uit, beeld = los[0], los[1]
bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
sc.render.engine = "CYCLES"; sc.cycles.samples = int(kv.get("s", 24)); sc.cycles.use_denoising = True; sc.cycles.max_bounces = 3; sc.cycles.use_adaptive_sampling = True
b = int(kv.get("b", 960)); sc.render.resolution_x, sc.render.resolution_y = b, int(b * .6)
if "gpu" in los:
    pr = bpy.context.preferences.addons["cycles"].preferences
    pr.compute_device_type = "HIP"; pr.get_devices()
    for d in pr.devices: d.use = d.type == "HIP" and "RX" in d.name
    sc.cycles.device = "GPU"
sc.view_settings.view_transform = "AgX"; sc.view_settings.exposure = float(kv.get("e", 0))
sc.render.image_settings.file_format = "JPEG"; sc.render.image_settings.quality = 90
w = bpy.data.worlds.new("w"); sc.world = w; w.use_nodes = True
w.node_tree.nodes["Background"].inputs[0].default_value = (.42, .50, .62, 1); w.node_tree.nodes["Background"].inputs[1].default_value = float(kv.get("w", .55))


def licht(at, watt, kl=(1, .85, .7), maat=2.):
    l = bpy.data.lights.new("l", "AREA"); l.energy = watt; l.color = kl; l.size = maat
    o = bpy.data.objects.new("l", l); o.location = (at[0], -at[1], at[2]); sc.collection.objects.link(o); return o


def kijk(ob, naar):
    from mathutils import Vector
    d = Vector((naar[0], -naar[1], naar[2])) - ob.location
    ob.rotation_euler = d.to_track_quat("-Z", "Y").to_euler()


def zon(richting, kracht=3., kl=(1, .93, .82)):
    l = bpy.data.lights.new("z", "SUN"); l.energy = kracht; l.color = kl; l.angle = .05
    o = bpy.data.objects.new("z", l); o.location = (0, 0, 50); sc.collection.objects.link(o)
    from mathutils import Vector
    o.rotation_euler = Vector((richting[0], -richting[1], richting[2])).to_track_quat("-Z", "Y").to_euler()


def schiet(naam, oog, naar, fov=55.):
    c = bpy.data.cameras.new("c"); c.angle = math.radians(fov); c.clip_end = 2000
    o = bpy.data.objects.new("c", c); o.location = (oog[0], -oog[1], oog[2]); sc.collection.objects.link(o); kijk(o, naar); sc.camera = o
    os.makedirs(uit, exist_ok=True); sc.render.filepath = os.path.join(os.path.abspath(uit), naam + ".jpg"); bpy.ops.render.render(write_still=True); print("SHOT", naam, flush=True)


def vlak(z, r=200., kl=(.10, .085, .08)):
    p = Part(); p.add("rots", np.array([[-r, -r, z], [r, -r, z], [r, r, z], [-r, r, z]]), [[0, 1, 2], [0, 2, 3]], None, None, np.array([*kl, 1.], np.float32)); return p


if "snel" in los:
    # Only the triangles and the views: tmp/plaat draws them on the processor (snel.sh).
    os.makedirs(uit, exist_ok=True); regels = []; brokken = []
    def lin(c): c = np.clip(np.asarray(c, np.float32), 0, 1); return np.where(c < .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)
    def schrijf(parts, **kw):
        for naam in sorted(parts):
            p = parts[naam].pack(); print("PART %-14s %8d tris" % (naam, p.tris()), sorted(p.mats), flush=True)
            for l in p.mats.values():
                for P, T, N, U, C in l:
                    C = np.asarray(C, np.float32); C = np.repeat(C[:, None], 3, 1) if C.ndim == 2 else C
                    brokken.append(np.concatenate([np.asarray(P, np.float32)[T], np.asarray(N, np.float32), lin(C[..., :3]), C[..., 3:]], 2).astype(np.float32).reshape(-1, 10))
    def licht(at, watt, kl=(1, .85, .7), maat=2.): regels.append("light %g %g %g %g %g %g %g" % (*at, watt, *kl))
    def zon(richting, kracht=3., kl=None): regels.append("sun %g %g %g %g" % (*richting, kracht))
    def schiet(naam, oog, naar, fov=55.): regels.append("%s %g %g %g %g %g %g %g %d %d" % (naam, *oog, *naar, fov, b, int(b * .6)))
exec((Path(__file__).resolve().parent / "beelden.py").read_text())
globals()["beeld_" + beeld]()

if "snel" in los:
    np.concatenate(brokken).tofile(os.path.join(uit, "m.tri")); Path(uit, "views.txt").write_text("\n".join(regels) + "\n"); print("DUMPED", sum(len(q) for q in brokken) // 3)
