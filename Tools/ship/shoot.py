"""Photographs out/ship.blend. usage: blender -b --python shoot.py -- [night] [size=1600x900] [samples=64] view ..."""
import math
import sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import bpy
import numpy as np
from mathutils import Vector
import layout as L
import look
from kit import *

ROOT = HERE.parents[1]
OUT = ROOT / "out"
argv = sys.argv[sys.argv.index("--") + 1:]
opt = dict(a.split("=") for a in argv if "=" in a)
NIGHT = "night" in argv
W, H = (int(v) for v in opt.get("size", "1600x900").split("x"))
Q = L.ZQ
E = 1.7                          # height of the camera above the floor
VIEWS = {
    # name: (where, looks at, lens) in the game's axes
    "harbour": ((-110, -640, 14), (0, -60, 26), 40),
    "bay": ((-520, -260, 12), (0, -10, 24), 30),
    "far": ((-900, -700, 30), (0, 0, 24), 45),
    "air": ((-230, -330, 190), (0, -10, 30), 32),
    "air2": ((190, 250, 130), (0, 20, 36), 30),
    "above": ((-70, 40, 150), (0, 20, 43), 26),
    "bow": ((-58, -262, 9), (0, -150, 22), 30),
    "side": ((-330, 0, 35), (0, 0, 30), 30),
    "quay": ((52, -158, Q + E), (14, -60, 22), 20),
    "quay2": ((46, 30, Q + E), (28, -30, 10), 22),
    "gang": ((34, 22, Q + E), (33, -8, 8.0), 24),
    "park_lot": ((74, -116, Q + E), (40, -30, 18), 20),
    "terminal": ((36, -90, Q + E), (60, -20, 9), 20),
    "stern": ((60, 330, 22), (0, 160, 24), 32),
    "stern2": ((0, 181, 21 + E), (0, 120, 30), 18),
    "stage": ((5, 156, 21 + E), (-1, 120, 27), 18),
    "top": ((0, 33.5, 43 + E), (0, 80, 48), 18),
    "top2": ((-4, -24.5, 43 + 2.2), (0, -80, 46), 18),
    "pool": ((10, -86, 43 + E), (-2, -50, 44), 18),
    "sun": ((21, -42, 47 + E), (-6, -84, 44), 18),
    "slides": ((-18, 106, 43 + E), (0, 72, 50), 17),
    "slides2": ((-14, 40, 43 + E + .3), (2, 76, 51), 17),
    "tower": ((3.5, 71, 56 + E), (-18, 96, 43), 18),
    "dive": ((1.5, 39, 43 + E), (11, 56, 48), 18),
    "dive10": ((6.7, 54.5, 53 + E), (9, 42, 44), 18),
    "sport": ((-11, 106, 43 + E), (6, 124, 47), 18),
    "park": ((0, 25, 21 + E), (0, -20, 28), 16),
    "parkdown": ((-8.0, 24, 44.6 + E), (2.5, 2, 24), 18),
    "wheel": ((-9.5, -8, 43 + E), (-14, 16, 52), 18),
    "golf": ((9.8, 30, 43 + E), (15, 8, 44), 18),
    "dome": ((0, -93.5, 43 + E), (0, -116, 48), 16),
    "dome2": ((16, -126, 43 + E), (-6, -102, 48), 17),
    "bridge": ((0, -127.2, 37.5 + E), (0, -139, 38.6), 16),
    "bridge2": ((10, -133.5, 37.5 + E), (-14, -134, 38.4), 17),
    "heli": ((-13, -141, 21 + E), (2, -165, 22), 17),
    "corner": ((-13, -146, 21 + E), (-22.6, -131, 21.6), 18),
    "heli2": ((0, -172, 21 + E), (0, -138, 33), 16),
    "prom": ((0, 33.5, 9 + E + .3), (0, 0, 13.5), 16),
    "prom2": ((-6.5, -30, 9 + E), (4, 10, 13), 17),
    "ice": ((7.4, 12.8, 9 + E), (15, 12.8, 10.6), 18),
    "toys": ((7.6, -3.5, 9 + E), (14.5, -4.2, 10.3), 18),
    "lobby": ((22.5, -15.5, 9 + E), (9, -22, 11), 17),
    "carousel": ((-6.5, 22.5, 9 + E), (1, 13, 11.6), 18),
    "look": ((-25.8, -13.3, 43 + E), (-30.5, -19, 43.2), 18),
    "balcony": ((-40, -10, 33), (-24, 0, 32), 26),
    "balcony2": ((-30, -3, 33.2), (-23, 1, 32.6), 24),
    "quayend": ((40, -205, 4.6), (28, -185, 3.6), 20),
    "toe": ((17, -191, 3.2), (28.2, -206, -1.2), 24),
    "boats": ((36, 34, 9), (24, 16, 16), 26),
}


def night_materials():
    """The materials were made for the day: set the lights to the night."""
    for m in bpy.data.materials:
        spec = look.TABLE.get(m.name)
        if not spec:
            continue
        b = m.node_tree.nodes.get("Principled BSDF")
        if not b:
            continue
        s = b.inputs["Emission Strength"]
        k = spec["kind"]
        if s.links:
            n = s.links[0].from_node
            v = dict(solid=spec.get("glow", 0), window=spec.get("power", 1), mirror=2.0).get(k, 0)
            n.inputs[1].default_value = v
        elif k in ("light", "picture"):
            s.default_value = spec["dark"]


def person(x, y, z, yaw=0):
    """1.25 m tall, for the scale."""
    p = Part()
    p.boxes([[-.12, .12, -.11, -.02, 0, .55], [-.12, .12, .02, .11, 0, .55]], "fabric", "#2b4a7a", .03)
    p.box(-.10, .10, -.17, .17, .52, .95, "fabric", "#e3262e", .05)
    p.boxes([[-.06, .06, -.25, -.18, .52, .92], [-.06, .06, .18, .25, .52, .92]], "fabric", "#e3262e", .03)
    p.ball((0, 0, 1.10), .135, "paint", "#e0b08c", 16, 10)
    p.ball((-.015, 0, 1.135), .14, "paint", "#5a3a22", 16, 10)
    q = Part().put(p, [(x, y, z)], yaw)
    to_blender(q, "person", look.material)


def scene():
    sc = bpy.context.scene
    look.gpu()
    sc.render.engine = "CYCLES"
    sc.cycles.samples = int(opt.get("samples", 64))
    sc.cycles.use_denoising = True
    sc.cycles.max_bounces = 8
    sc.cycles.transparent_max_bounces = 16
    sc.cycles.sample_clamp_indirect = 6
    sc.view_settings.view_transform = "AgX"
    sc.view_settings.look = "AgX - Medium High Contrast" if not NIGHT else "None"
    sc.view_settings.exposure = float(opt.get("ev", "0.0" if not NIGHT else "0.6"))
    sc.render.resolution_x, sc.render.resolution_y = W, H
    sc.render.image_settings.file_format = "JPEG"
    sc.render.image_settings.quality = 90
    w = bpy.data.worlds.new("w")
    sc.world = w
    w.use_nodes = True
    nt = w.node_tree
    bg = nt.nodes["Background"]
    if NIGHT:
        bg.inputs[0].default_value = (.055, .09, .20, 1)
        bg.inputs[1].default_value = .28
    else:
        s = nt.nodes.new("ShaderNodeTexSky")
        try:
            s.sky_type = "MULTIPLE_SCATTERING"
        except Exception:
            s.sky_type = "NISHITA"
        s.sun_disc = False
        s.sun_elevation, s.sun_rotation = math.radians(38), math.radians(200)
        nt.links.new(s.outputs[0], bg.inputs[0])
        bg.inputs[1].default_value = .17
    d = bpy.data.lights.new("sun", "SUN")
    d.energy, d.angle = (3.6, math.radians(.6)) if not NIGHT else (.05, math.radians(1))
    d.color = (1, .95, .87) if not NIGHT else (.6, .75, 1)
    o = bpy.data.objects.new("sun", d)
    # afternoon: from the south-west and above
    v = Vector((-.62, -.42, .78)) if not NIGHT else Vector((-.4, .5, .8))
    o.rotation_euler = (-v).to_track_quat("-Z", "Y").to_euler()
    sc.collection.objects.link(o)
    # the sea and the land
    def plane(name, x0, x1, y0, y1, z, col, rough, bump=0.):
        me = bpy.data.meshes.new(name)
        me.from_pydata([(x0, -y1, z), (x1, -y1, z), (x1, -y0, z), (x0, -y0, z)], [], [(0, 1, 2, 3)])
        m = bpy.data.materials.new(name)
        m.use_nodes = True
        b = m.node_tree.nodes["Principled BSDF"]
        b.inputs["Base Color"].default_value = (*col, 1)
        b.inputs["Roughness"].default_value = rough
        if bump:
            n = m.node_tree.nodes.new("ShaderNodeTexNoise")
            n.inputs["Scale"].default_value = .12
            n.inputs["Detail"].default_value = 8
            c = m.node_tree.nodes.new("ShaderNodeTexCoord")
            m.node_tree.links.new(c.outputs["Object"], n.inputs["Vector"])
            bp = m.node_tree.nodes.new("ShaderNodeBump")
            bp.inputs["Strength"].default_value = bump
            bp.inputs["Distance"].default_value = 1.2
            m.node_tree.links.new(n.outputs[0], bp.inputs["Height"])
            m.node_tree.links.new(bp.outputs[0], b.inputs["Normal"])
        me.materials.append(m)
        ob = bpy.data.objects.new(name, me)
        sc.collection.objects.link(ob)
    plane("sea", -6000, 6000, -6000, 6000, 0, (.012, .075, .10), .08, .35)
    plane("land", 85, 2500, -900, 1200, 2.9, (.10, .17, .05), .9)
    plane("land2", 28.4, 85, -900, -190, 2.9, (.10, .17, .05), .9)
    plane("land3", 28.4, 85, 190, 1200, 2.9, (.10, .17, .05), .9)
    for b in L.BASINS:
        p = Part()
        n = 2
        p.plate(rect(b["x0"], b["x1"], b["y0"], b["y1"]), (), b["level"], 0, "water", WHITE)
        to_blender(p, "water_" + b["name"], look.material)
    if NIGHT:
        night_materials()
        for x, y, z, reach, r, g, bl, power in L.LAMPS:
            d = bpy.data.lights.new("lamp", "POINT")
            d.energy, d.color, d.shadow_soft_size = power * .9 / L.CANDELA, (r, g, bl), .3     # the look these were tuned with (L.CANDELA)
            o = bpy.data.objects.new("lamp", d)
            o.location = (x, -y, z)
            sc.collection.objects.link(o)
    else:
        for x, y, z, reach, r, g, bl, power in L.LAMPS:
            if z < 21 and abs(x) < 24 or (abs(y + 131) < 6 and z < 42):
                d = bpy.data.lights.new("lamp", "POINT")
                d.energy, d.color, d.shadow_soft_size = power * .9 / L.CANDELA, (r, g, bl), .3
                o = bpy.data.objects.new("lamp", d)
                o.location = (x, -y, z)
                sc.collection.objects.link(o)
    for n, x, y, z, yaw, reach in L.NOOKS:
        person(x, y, z, yaw)


def shoot(name):
    sc = bpy.context.scene
    p, t, lens = VIEWS[name]
    c = bpy.data.cameras.new(name)
    c.lens, c.clip_end, c.clip_start = lens, 12000, .05
    o = bpy.data.objects.new(name, c)
    a, b = Vector((p[0], -p[1], p[2])), Vector((t[0], -t[1], t[2]))
    o.location = a
    o.rotation_euler = (b - a).to_track_quat("-Z", "Y").to_euler()
    sc.collection.objects.link(o)
    sc.camera = o
    sc.render.filepath = str(OUT / ("%s%s.jpg" % (name, "_nacht" if NIGHT else "")))
    bpy.ops.render.render(write_still=True)
    print("SHOT", name, flush=True)


bpy.ops.wm.open_mainfile(filepath=str(OUT / "ship.blend"))
scene()
for a in argv:
    if a in VIEWS:
        shoot(a)
    elif a == "all":
        for v in VIEWS:
            shoot(v)
