"""A maquette: the whole stadium put together in Blender with the numbers of IslandPlek.inl and IslandStadionBouw.inl, to judge the square,
the tunnel and the rooms from where he stands before the game is built. Only for looking, nothing in the game reads it.
    blender -b --python maquette.py -- <folder> [night] <name:x,y,z:x,y,z[:lens]> ...      (metres of the world; the ground is at 3)"""
import random
import sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import bouw
import stadion as plek
from bouw import *
from mathutils import Vector

X, G, FRONT = 761., 3., 41.5
args = sys.argv[sys.argv.index("--") + 1:]
out, args = (HERE.parents[1] / args[0]).resolve(), args[1:]          # inside this work folder
night = "night" in args
views = [a.split(":") for a in args if a != "night"]

mine, old = Parts(), Parts()
bouw.alle(mine, {"Tunnel", "Binnen", "Keuze", "HendelVoet", "Hendel", "Pop0", "Pop1", "Pop2", "Beker", "Halo", "Led10", "Led11", "Bus", "Snack", "IJskraam", "Sokkel", "SjaalHek",
                 "DraaiHek", "DraaiArm", "DraaiBoog", "LampBoog", "Straal", "Muur0", "Muur1", "Muur2", "MuurGroot0", "MuurGroot1", "Kooi", "Fietsen", "Tegel", "TegelSter"})
plek.alle(old)
OB = {"6" + k: v for k, v in basis.export(mine, False, LOOSE).items()}
OB.update(basis.export(old, False, plek.LOOSE))
for o in OB.values():
    o.hide_render = True
seen = 0


def put(name, x, y, z, yaw=0., sx=1.):
    """One of them, yaw in degrees as the game has it."""
    global seen
    ob = OB[name].copy()
    bpy.context.scene.collection.objects.link(ob)
    ob.hide_render = False
    ob.location = (x, -y, z)
    ob.rotation_euler = (0, 0, -math.radians(yaw))
    ob.scale = (sx, 1, 1)
    seen += 1
    return ob


def front(fx, fy, yaw):
    a = math.radians(yaw)
    c, s = math.cos(a), math.sin(a)
    return lambda along, deep, z: (fx + along * c - deep * s, fy + along * s + deep * c, z)


def plate(x, y, z, w, d, col, rough=.8):
    me = bpy.data.meshes.new("plate")
    me.from_pydata([(x - w / 2, -y - d / 2, z), (x + w / 2, -y - d / 2, z), (x + w / 2, -y + d / 2, z), (x - w / 2, -y + d / 2, z)], [], [(0, 1, 2, 3)])
    ob = bpy.data.objects.new("plate", me)
    m = bpy.data.materials.new("plate")
    m.use_nodes = True
    m.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (*col, 1)
    m.node_tree.nodes["Principled BSDF"].inputs["Roughness"].default_value = rough
    me.materials.append(m)
    bpy.context.scene.collection.objects.link(ob)


# ---- the bowl (IslandPlek.inl)
seats = []
for s in (1., -1.):
    yaw = 0. if s > 0 else 180.
    at = front(X, s * FRONT, yaw)
    for j in range(-6, 7):
        gap = s < 0 and j == 0
        if not gap:
            put("Vak%d" % (abs(j) % 2), *at(j * 10., 0., G), yaw)
        for i in range(20):
            up, n = i > 9, i % 10
            deep, z = (10.6 if up else 1.4) + n * .95 + .42, G + (7.9 + n * .62 if up else .75 + n * .45)
            for k in range(14):
                p = at(j * 10. - 3.49 + k * .62, deep, z)
                if not (gap and -FRONT - 8. < p[1] < -FRONT and abs(p[0] - X) < 2.7):
                    seats.append((p, yaw))
    put("VakEind", *at(65., 0., G), yaw)
    put("VakEind", *at(-65.35, 0., G), yaw)
    put("Naam", *at(0., 23.45, G + 14.6), yaw)
east, west = front(X + 64.5, 0., -90.), front(X - 63.5, 0., 90.)


def bank(at, yaw, along, thin):
    for i in range(13):
        for k in range(15):
            seats.append((at(along + (-4. + k * .63) * thin, 1.4 + i * .95 + .42, G + .75 + i * .52), yaw))


for i in range(8):
    put("Kop%d" % (i % 2), *east(-38.5 + i * 11., 0., G), -90.)
    bank(east, -90., -38.5 + i * 11., 1.)
for s in (-1., 1.):
    for i in range(3):
        along = s * (16.333 + i * 10.667)
        put("KopW%d" % (i % 2), *west(along, 0., G), 90., .9697)
        bank(west, 90., along, .9697)
for at, yaw, a, b in ((east, -90., 44., -44.35), (west, 90., 43., -43.35)):
    put("KopEind", *at(a, 0., G), yaw)
    put("KopEind", *at(b, 0., G), yaw)
put("Voorkant", X - 63.5, 0., G, 90.)
put("Scherm", *east(0., 12.3, G + 9.2), -90.)
put("LedRij", *east(0., 0., G), -90.)
for s in (-1., 1.):
    for t in (-1., 1.):
        put("Mast", X + s * 69., t * 54., G, math.degrees(math.atan2(-s * 69., t * 54.)))
        put("Hoek", X + s * 69., t * 54., G, s * t * 22.)
        put("Kassa", X + s * 77.4, t * 46.5, G, -90. if s > 0 else 90.)
for k in range(2):
    s = 1. if k else -1.
    put("Doel", X + s * 52.5, 0., G + .16, 0. if k else 180.)
    put("DoelNet", X + s * 52.5, 0., G + .16, 0. if k else 180.)
    for t in (-1., 1.):
        put("HoekVlag", X + s * 52.6, t * 34.1, G + .16, t * s * 40.)
    put("Bank", X + s * 11., -39.6, G + .16, 180.)
    for j in range(5):
        put("VlagMast", X - 83., s * (11.6 + 7.5 * j), G, 58. + j * 5.)
# ---- the supporters, in black and white and a few in colour
rnd = random.Random(4)
shirts = []
for c in ((.02, .02, .022), (.85, .84, .8), (.02, .02, .022), (.85, .84, .8), (.5, .05, .04), (.1, .2, .45), (.8, .6, .2)):
    m = bpy.data.materials.new("shirt")
    m.use_nodes = True
    m.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (*c, 1)
    shirts.append(m)
fans = []
for m in shirts:
    for f in ("Fan0", "Fan1"):
        ob = OB[f].copy()
        ob.data = OB[f].data.copy()
        ob.data.materials.clear()
        ob.data.materials.append(m)
        fans.append(ob)
for p, yaw in seats:
    if rnd.random() < .78:
        ob = rnd.choice(fans).copy()
        ob.hide_render = False
        bpy.context.scene.collection.objects.link(ob)
        ob.location = (p[0], -p[1], p[2])
        ob.rotation_euler = (0, 0, -math.radians(yaw))
# ---- the pitch in stripes and its lines
plate(X, 0., G - .01, 700., 500., (.13, .20, .07))
for i in range(12):
    plate(X - 52.5 + 4.375 + i * 8.75, 0., G + .16, 8.75, 76., (.075, .19, .035) if i % 2 else (.10, .25, .05))
for s in (-1, 1):
    plate(X, s * 34., G + .17, 105., .12, (.9, .9, .9))
    plate(X + s * 52.5, 0., G + .17, .12, 68., (.9, .9, .9))
    plate(X + s * 57.5, 0., G + .155, 9., 80., (.09, .22, .045))
    plate(X, s * 39., G + .155, 126., 7., (.09, .22, .045))
plate(X, 0., G + .17, .12, 68., (.9, .9, .9))
plate(650., 0., G + .01, 12., 180., (.05, .05, .055))
plate(761., -90., G + .01, 400., 21., (.05, .05, .055))


# ---- round six (IslandStadionBouw.inl)
def hall(a, d, z):
    return X - a, -FRONT - d, G + z


FLOOR = .172
put("6Tunnel", X, -FRONT, G, 180.)
put("6Binnen", X, -FRONT, G, 180.)
put("6Keuze", *hall(-2.1 + .03, 10.05, .95), 90.)
lever = hall(-1.62, 7.55, FLOOR)
put("6HendelVoet", *lever, 90.)
put("6Hendel", lever[0], lever[1], lever[2] + .92, 90.)
for k in range(3):
    put("6Pop%d" % k, X + 3.95 + k * 1.15, -FRONT + 1.05, G + .16)
n = 0
for z in (1.22, 1.82, .62, 2.42):
    for i in range(18):
        k = (-(i + 1) // 2 if i % 2 else i // 2) + 8
        if n < 11:
            put("6Beker", *hall(-14.6 + .3 + (k + .5) * (14.6 - 2.1 - .9) / 18., 22.2 - .42, z))
        n += 1
put("6Beker", *hall(-8.5, 16.6, FLOOR + 1.03))
put("6Halo", X, 0., G)
for s in (1., -1.):
    for j in range(-6, 7):
        if s > 0 or j:
            put("6Led10", X + j * 10., s * FRONT, G, 0. if s > 0 else 180.)
    for i in range(3):
        put("6Led11", X - 63.5, s * (16.333 + i * 10.667), G, 90.)


def pave(x0, x1, y0, y1):
    plate((x0 + x1) / 2, (y0 + y1) / 2, G + .06, x1 - x0, y1 - y0, (.30, .29, .28))


for s in (-1., 1.):
    edge = 78. if s < 0 else 75.7
    for x0, x1, q0, q1 in ((657., 681.6, 9.3, edge), (681.6, X + 79.5, 64.3, edge), (681.6, X - 65., 43.8, 64.3), (X + 65., X + 79.5, 43.8, 64.3), (X + 79.5, X + 88.5, 0., edge)):
        pave(x0, x1, min(s * q0, s * q1), max(s * q0, s * q1))
put("6Bus", 664.8, -21., G + .05)
put("6Snack", 660.2, -66., G + .05, -90.)
put("6IJskraam", 660.2, 38.5, G + .05, -90.)
for y in (-36., -54., 62.):
    put("Kassa", 660., y, G + .05, -90.)
put("6Sokkel", 669., -48., G + .05)
for s in (-1., 1.):
    px, py = 675.4, s * 15.35
    put("6DraaiBoog", px, py, G + .05, 90.)
    for k in range(4):
        q = py - 2.32 + k * 1.22
        put("6DraaiHek", px, q, G + .05, 90.)
        put("6DraaiArm", px, q, G + .05, 90.)
    for k in range(2 if s < 0 else 4, 8):
        put("6LampBoog", 663.2, s * (7. + k * 8. + (1. if s > 0 else 0.)), G + .05, s * 90. if k < 7 else s * 90. + 180.)
for i in range(13):
    y = -35. - i * 3.
    if i % 5 != 4 and abs(y + 36.) >= 3.9 and abs(y + 54.) >= 3.9:
        put("6SjaalHek", 657.6, y, G + .05, 90.)
for i in range(14):
    y = 33.5 + i * 3.
    if i % 5 != 4 and abs(y - 62.) >= 3.9:
        put("6SjaalHek", 657.6, y, G + .05, 90.)
for k, y in enumerate((-36., -54., 62.)):
    put("6Muur%d" % k, 657.82, y, G + .35, 90.)
put("6MuurGroot0", 689., -44.28, G + 5., 180.)
put("6MuurGroot1", 689., 44.28, G + 5., 0.)
for x in (664., 668.4, 672.8, 677.2):
    put("6Fietsen", x, -74.6, G + .05, 0.)
    if x > 666.:
        put("6Fietsen", x, 72.4, G + .05, 180.)
put("6Kooi", 667., 25., G + .05, -90.)
stones = [(673.5, -21.6 - k * 1.35) for k in range(20)] + [(669. + 3.5 * math.cos(k * PI / 6), -48. - 3.5 * math.sin(k * PI / 6)) for k in range(12)]
for i, (x, y) in enumerate(stones):
    put("6Tegel", x, y, G + .06, -90.)
    if i < 9:
        put("6TegelSter", x, y, G + .06, -90.)
print("PLACED", seen, "SEATS", len(seats), flush=True)

basis.stage(G - .02, night=night) if hasattr(basis, "stage") else stage(G - .02, night=night)
sc = bpy.context.scene
sc.cycles.device = "CPU"                                      # the driver of the card fell over after two pictures
sc.render.use_persistent_data = True
glow = {"lamp": 9., "glow": 4., "led": 1.2, "keus": .8, "beeld": .8, "straal": 0., "glowpaint": 1.}
for m in bpy.data.materials:
    if m.name.split(".")[0] in glow and m.use_nodes and m.node_tree.nodes.get("Principled BSDF"):
        b = m.node_tree.nodes["Principled BSDF"]
        src = b.inputs["Base Color"].links[0].from_socket if b.inputs["Base Color"].links else None
        b.inputs["Emission Color"].default_value = (1, .93, .82, 1)
        if src and m.name.split(".")[0] not in ("lamp",):
            m.node_tree.links.new(src, b.inputs["Emission Color"])
        b.inputs["Emission Strength"].default_value = glow[m.name.split(".")[0]] * (1.5 if night else .7)
sc.view_settings.exposure = .6 if night else -2.1
if night:
    for s in (-1, 1):
        for t in (-1, 1):
            li = bpy.data.objects.new("mast", bpy.data.lights.new("mast", "SPOT"))
            li.data.energy, li.data.spot_size, li.data.shadow_soft_size = 260000., 1.2, 1.5
            li.location = (X + s * 69., -t * 54., 48.)
            li.rotation_euler = (Vector((X + s * 14., -t * 8., 3.)) - li.location).to_track_quat("-Z", "Y").to_euler()
            sc.collection.objects.link(li)
for x, y, z, w in ((*hall(0., 10., 2.8), 60.), (*hall(0., 17.5, 3.), 90.), (*hall(5.6, 16.2, 3.1), 140.), (*hall(11.2, 17.2, 3.1), 140.), (*hall(-5.6, 17.2, 3.1), 120.), (*hall(-11.2, 17.2, 3.1), 120.)):
    li = bpy.data.objects.new("room", bpy.data.lights.new("room", "POINT"))
    li.data.energy, li.data.shadow_soft_size = w * (1. if night else 3.), .25
    li.location = (x, -y, z)
    sc.collection.objects.link(li)
for v in views:
    a, b = (tuple(float(k) for k in s.split(",")) for s in v[1:3])
    shoot(out / (v[0] + ".jpg"), a, b, float(v[3]) if len(v) > 3 else 22, (1280, 536), 20)
