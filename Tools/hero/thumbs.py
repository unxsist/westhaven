"""Small portraits with a clear background: everything in the dressing room and the faces of the people who speak.
blender -b --factory-startup --python Tools/hero/thumbs.py -- <folder with the built parts> <folder for the pictures> [only these, as hat_10]"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
import numpy as np

import hats
import heads
import hero
import outfits
import people
import proof
import sea
import studio

FROM, TO = sys.argv[sys.argv.index("--") + 1:][:2]
ONLY = sys.argv[sys.argv.index("--") + 3:]
os.makedirs(TO, exist_ok=True)
rig, _ = hero.rig()
J, M = proof.rows_of(FROM, "hero")
first = {c["name"]: c["first"] for c in J["clips"]}


def fresh():
    proof._parts.clear()
    studio.reset()
    studio.gpu()


def snap(name, z, wide, x=0.0, res=384):
    studio.reset_done = True
    sc = bpy.context.scene
    sc.render.film_transparent = True
    sc.render.image_settings.file_format = "PNG"
    sc.render.image_settings.color_mode = "RGBA"
    studio.shoot(os.path.join(TO, name + ".png"), (x, 0, z), 30, az=0, el=2, res=(res, res), samples=64, ortho=wide, ground=False)
    print("THUMB", name, flush=True)


for i, h in enumerate(heads.HEADS):
    if ONLY and "head_%d" % i not in ONLY:
        continue
    fresh()
    proof.show(FROM, "head_" + h, proof.tints_of(FROM, "head_" + h), yaw=-24)
    snap("head_%d" % i, 1.15, 0.50 if h not in ("wavy", "plaits") else 0.56)
for i, (o, h) in enumerate(zip(outfits.OUTFITS, ("short", "short", "curly", "spiky", "ponytail", "afro", "curly", "buzz", "spiky"))):
    if ONLY and "outfit_%d" % i not in ONLY:
        continue
    fresh()
    proof.hero_row(FROM, [("head_" + h, None), ("outfit_" + o, None)], M[first["idle"] + 8], (0, 0, 0), -24, 0, rig)
    snap("outfit_%d" % i, 0.665, 1.42)
fresh()
proof.show(FROM, "head_short", proof.tints_of(FROM, "head_short"), yaw=-24)
snap("hat_0", 1.17, 0.58)
for i, k in enumerate(hats.HATS):
    if ONLY and "hat_%d" % (i + 1) not in ONLY:
        continue
    fresh()
    proof.show(FROM, "head_short", proof.tints_of(FROM, "head_short"), yaw=-24, hide=hats.HATS[k]["hide"], rig=rig)
    proof.show(FROM, "hat_" + k, proof.tints_of(FROM, "hat_" + k), yaw=-24)
    snap("hat_%d" % (i + 1), 1.19, 0.60 if k != "pirate" else 0.66, x=0.0 if k != "pirate" else 0.03)
for c in ("kees", "noor", "pim", "fenna", "pluis", "rikkie", "sanne"):
    if ONLY and "face_" + c not in ONLY:
        continue
    fresh()
    Jc, Mc = proof.rows_of(FROM, "char_" + c)
    at = next(q for q in Jc["clips"] if q["name"] == "idle")["first"] + 8
    own = proof.tints_of(FROM, "char_" + c)
    own[1] = people.PEOPLE[c]["tints"][1]                       # the colour of the loose strands
    parts = proof.show(FROM, "char_" + c, own, M=Mc[at], yaw=-20)
    top = max(v.co.z for v in parts[0].data.vertices)
    snap("face_" + c, top - 0.27, 0.62)
fresh()
Jd, Md = proof.rows_of(FROM, "sea_dolphin")
nod = next(q for q in Jd["clips"] if q["name"] == "nod")
parts = proof.show(FROM, "sea_dolphin", proof.tints_of(FROM, "sea_dolphin"), M=Md[nod["first"] + 10], yaw=-50)
zs = [v.co.z for v in parts[0].data.vertices]
xs = [v.co.x for v in parts[0].data.vertices]
snap("face_flip", max(zs) - 0.45, 1.25, x=float(np.median([x for x, z in zip(xs, zs) if z > max(zs) - 0.5])))
print("THUMBS_READY", flush=True)
