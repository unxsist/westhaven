"""Photographs of a whole crossing in its own land, without the game: blender -b --factory-startup -t 2 --python schets.py -- <dump of werk/schets>
<folder> [nacht] [muur] <view> ... A view: s,side,up:s,side,up[:lens] in metres along the road (from, to). `muur` shows what stops him instead."""
import math
import sys
from pathlib import Path
sys.argv, ARGS = sys.argv[:1], sys.argv[sys.argv.index("--") + 1:]
exec(compile((Path(__file__).resolve().parent / "bouw.py").read_text().split("GROEPEN =")[0].replace("__file__", repr(__file__)), "bouw", "exec"))
import bpy
from mathutils import Euler, Matrix, Vector
DELEN = {}
for g in ("fjord", "eilandjes", "wad", "tunnels", "delta", "viaduct", "weg", "landing", "palmen", "touw", "race", "das", "strand", "uitzicht"):
    if (Path(__file__).resolve().parent / (g + ".py")).exists():
        DELEN.update(__import__(g).DELEN)
rows = Path(ARGS[0]).read_text().split("\n")
out = Path(ARGS[1])
out.mkdir(parents=True, exist_ok=True)
nacht, muur = "nacht" in ARGS, "muur" in ARGS
views = [a for a in ARGS[2:] if ":" in a]
hdr = rows[1].split()
nx, ny, x0, y0, st = int(hdr[1]), int(hdr[2]), *map(float, hdr[3:6])
cells = [[c.split(":") for c in r.split()] for r in rows[2:2 + ny]]
H = np.array([[float(c[0]) for c in r] for r in cells])
B = np.array([[int(c[1]) for c in r] for r in cells])
maker.stage(-60, water=True)
bpy.data.objects.remove(bpy.data.objects["ground"])
sc = bpy.context.scene
sc.view_settings.exposure = -1.7 if not nacht else 1.2
if nacht:
    sc.world.node_tree.nodes["Background"].inputs[1].default_value = .015
KLEUREN = dict(enumerate(["#c9bd93", "#7fa24d", "#5f8a3f", "#4d7445", "#f1f4f6", "#d9a866", "#4f8f3a", "#6d7f48", "#3b3a3c", "#9a7f8c", "#8fb050", "#a9a79c", "#c2b25c", "#4c7a3e", "#e8d9a4", "#9aa388", "#b3ad72"]))
gx, gy = np.gradient(H, st)
steep = np.hypot(gx, gy)
base = np.array([rgb(KLEUREN.get(int(b), "#7fa24d"))[:3] for b in B.ravel()]).reshape(ny, nx, 3)
rots = np.clip((steep - .7) / .5, 0, 1)[..., None]
C = base * (1 - rots) + rgb("#8f8b84")[:3] * rots
strand = np.clip((1.6 - H) / 1.2, 0, 1)[..., None]
C = C * (1 - strand) + rgb("#e3d6b0")[:3] * strand
X, Y = np.meshgrid(x0 + np.arange(nx) * st, y0 + np.arange(ny) * st)
P = np.stack([X, Y, H], 2)
land = Part()
Cc = np.ones((ny - 1, nx - 1, 4))
Cc[..., :3] = (C[:-1, :-1] + C[1:, 1:]) / 2
cx, cy = x0 + nx * st / 2, y0 + ny * st / 2
land.sheet(P - [cx, cy, 0], "verf", Cc.astype(F), None, True, flip=True)
ob = to_blender(land, "land", material)
gat = np.array([[len(c) > 2 and c[2] == "1" for c in r] for r in cells])            # the mouths of the tunnels
if gat.any():
    import bmesh
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    weg_ = []
    for f in bm.faces:
        c = f.calc_center_median()
        i, j = int((c.x + cx - x0) / st), int((-c.y + cy - y0) / st)
        if 0 <= i < nx and 0 <= j < ny and gat[j, i]:
            weg_.append(f)
    bmesh.ops.delete(bm, geom=weg_, context="FACES")
    bm.to_mesh(ob.data)
    bm.free()
# the water: a clear sheet
sea = Part()
tij = max([0.] + [float(r.split()[1]) for r in rows if r.startswith("W ")])       # the flood stands on the Wadweg only; here the whole sea rises
sea.box(x0 - cx - 2500, x0 - cx + nx * st + 2500, y0 - cy - 2500, y0 - cy + ny * st + 2500, -.3, tij, "zee", WHITE, 0)
m = bpy.data.materials.new("zee")
m.use_nodes = True
b = m.node_tree.nodes["Principled BSDF"]
b.inputs["Base Color"].default_value = (.03, .16, .19, 1)
b.inputs["Roughness"].default_value = .12
b.inputs["Alpha"].default_value = .62
plek_material = material
to_blender(sea, "zee", lambda s: m)
weg = np.array([[float(v) for v in r.split()[1:]] for r in rows if r.startswith("R ")])
half = weg[0, 5]
k = np.radians(weg[:, 4])
side = np.stack([-np.sin(k), np.cos(k), 0 * k], 1)
mid = weg[:, 1:4] - [cx, cy, 0]
asf = Part()
asf.sheet(np.stack([mid - side * half + [0, 0, .08], mid + side * half + [0, 0, .08]], 1), "asfalt", rgb("#4a4c50"), None, True, flip=True)
for i in range(0, len(mid) - 1, 3):
    a, b_ = mid[i] + [0, 0, .1], mid[i + 1] + [0, 0, .1]
    asf.sheet(np.array([[a - side[i] * .08, a + side[i] * .08], [b_ - side[i] * .08, b_ + side[i] * .08]]), "verf", rgb("#f0f0ea"), None, False, flip=True)
bpy.data.materials.new("asfalt").use_nodes = True
bpy.data.materials["asfalt"].node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (.06, .062, .068, 1)
to_blender(asf, "weg", material)
if muur:
    q = Part()
    for r in rows:
        if r.startswith("B "):
            x, y, hx, hy, lo, hi, t, dek = map(float, r.split()[1:])
            q.boxes([[x - cx - hx, x - cx + hx, y - cy - hy, y - cy + hy, max(lo, hi - 60), hi]], "verf", "#4fb05a" if dek else "#e05a3a", 0, rotz(math.radians(t)))
    to_blender(q, "muren", material)
gemaakt, mist = {}, set()
FLIP = Matrix.Diagonal((1, -1, 1, 1))
for r in rows:
    if not r.startswith("S ") or muur:
        continue
    f = r.split()
    v = list(map(float, f[2:]))
    if f[1] not in DELEN:
        mist.add(f[1])
        continue
    if f[1] not in gemaakt:
        gemaakt[f[1]] = to_blender(DELEN[f[1]]().pack(), "deel" + f[1], material)
        gemaakt[f[1]].hide_render = True
    o = bpy.data.objects.new(f[1], gemaakt[f[1]].data)
    sc.collection.objects.link(o)
    # Unreal's turn: yaw about z, then pitch (nose up), then roll, in axes with y south
    R = draai(v[3], v[4], v[5]) @ np.diag(v[6:9])
    M = np.eye(4)
    M[:3, :3], M[:3, 3] = R, [v[0] - cx, v[1] - cy, v[2]]
    o.matrix_world = FLIP @ Matrix(M.tolist()) @ FLIP
print("MISSING", sorted(mist), flush=True)
if nacht or "lampen" in ARGS:
    for r in rows:
        if r.startswith("K "):
            v = list(map(float, r.split()[1:]))
            l = bpy.data.objects.new("lamp", bpy.data.lights.new("lamp", "POINT"))
            l.data.energy, l.data.color, l.data.shadow_soft_size = v[6] * .6, v[3:6], .3
            l.location = (v[0] - cx, -(v[1] - cy), v[2])
            sc.collection.objects.link(l)


def plek_(t):
    s, z, h = map(float, t.split(","))
    i = np.interp(s, weg[:, 0], np.arange(len(weg)))
    a = int(min(i, len(weg) - 2))
    u = i - a
    p = mid[a] * (1 - u) + mid[a + 1] * u + (s - np.clip(s, weg[0, 0], weg[-1, 0])) * np.array([math.cos(k[a]), math.sin(k[a]), 0])
    return p + side[a] * z + [0, 0, h]


for i, a in enumerate(views):
    q = a.split(":")
    shoot(out / ("%d.png" % i), plek_(q[0]), plek_(q[1]), float(q[2]) if len(q) > 2 else 24, (720, 405), 6)
