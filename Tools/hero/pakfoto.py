"""Pictures of the three suits on his own body, with a clear background: his face in each for the wheel and the dressing room (Art/Held/T_HeldGezicht1..3.png), and to look at: all three
standing, and one in its six sets of colours.
blender -b --factory-startup --python Tools/hero/pakfoto.py -- <folder with the built parts> <folder for the pictures> [gezicht] [staand] [kleuren]"""
import math
import os
import re
import sys

HIER = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HIER)
import bpy
import numpy as np

import hero
import pak
import proof
import rig as R
import studio
from geo import rx

FROM, TO, *WIL = sys.argv[sys.argv.index("--") + 1:]
FROM, TO = os.path.abspath(FROM), os.path.abspath(TO)
os.makedirs(TO, exist_ok=True)
rig, _ = hero.rig()
J, M = proof.rows_of(FROM, "hero")
idle = M[next(c for c in J["clips"] if c["name"] == "idle")["first"] + 8]
rust = np.zeros_like(idle)
rust[:, 0, 0] = rust[:, 1, 1] = rust[:, 2, 2] = 1
SUIT = [("spinner", ["spinner", "muts", "bril"], 3), ("uil", ["uil", "kap", "masker", "lamp"], 3),
        ("ijzer", ["ijzer", "helm", "vizier", "borst", "ketel", "riem"] + [n + e for n in ("schouder", "arm", "hand", "scheen", "laars") for e in "lr"], 3)]
BOT = dict(bril="head", masker="head", helm="head", vizier="head")


def kleuren():
    """The six sets of each suit as the game has them (IslandHeldKleed.cpp)."""
    lin = lambda h: [(h >> k & 255) / 255 for k in (16, 8, 0)]                  # paint.compose makes them linear itself  # noqa: E731
    t = open(os.path.join(HIER, "..", "..", "Source", "Eiland", "IslandHeldKleed.cpp"), encoding="utf8").read()
    t = t[t.index("Kleuren[3][6]"):]
    rows = [[lin(int(x, 16)) for x in m] for m in re.findall(r"\{0x(\w+),0x(\w+),0x(\w+),0x\w+\}", t)[:18]]
    return [rows[i * 6:i * 6 + 6] for i in range(3)]


def zet(suit, set_, pose, at=(0, 0, 0), yaw=0.0, op=0.0):
    """One suit on him. op: how far his mask is up."""
    naam, delen, hide = SUIT[suit]
    kl = kleuren()[suit][set_]
    proof.show(FROM, "head_short", proof.tints_of(FROM, "head_short"), M=pose, at=at, yaw=yaw, hide=hide, rig=rig)
    for d in delen:
        n = "pak_" + d
        P = pose
        if op and d in ("bril", "masker", "vizier"):           # turned up round the axis through his ears
            P = pose.copy()
            as_ = np.array([0, -0.002, 1.151])
            D = rx(-math.degrees(op))
            for i in range(len(P)):
                P[i, :, :3], P[i, :, 3] = pose[i, :, :3] @ D, pose[i, :, :3] @ (as_ - D @ as_) + pose[i, :, 3]
        proof.show(FROM, n, [*kl, pak.SKIN], M=P, at=at, yaw=yaw)


def klaar(res, name, target, wide, el=2, grond=False, samples=64):
    for m in bpy.data.materials:                            # his eyes are to be seen behind the glass
        if "glass" in m.name.lower() and m.use_nodes and m.node_tree.nodes.get("Principled BSDF"):
            m.node_tree.nodes["Principled BSDF"].inputs["Alpha"].default_value = 0.14
    sc = bpy.context.scene
    sc.render.film_transparent = not grond
    sc.render.image_settings.file_format = "PNG"
    sc.render.image_settings.color_mode = "RGBA"
    studio.shoot(os.path.join(TO, name + ".png"), target, 30, az=0, el=el, res=res, samples=samples, ortho=wide, ground=grond)
    print("PAKFOTO", name, flush=True)


def leeg():
    studio.reset()
    studio.gpu()


if not WIL or "gezicht" in WIL:
    for i, (z, w) in enumerate(((1.158, .50), (1.150, .47), (1.165, .52))):
        leeg()
        zet(i, 0, rust, yaw=-22)
        klaar((384, 384), f"T_HeldGezicht{i + 1}", (0, 0, z), w)
if not WIL or "staand" in WIL:
    leeg()
    for i in range(3):
        zet(i, 0, idle, at=(i * 1.9 - 1.9, 0, 0), yaw=-24)
        zet(i, 0, idle, at=(i * 1.9 - 1.0, 0, 0), yaw=205)
    klaar((2200, 720), "staand", (0.0, 0, .68), 5.0, el=4, grond=True, samples=48)
if not WIL or "kleuren" in WIL:
    leeg()
    for i in range(3):
        for k in range(6):
            zet(i, k, idle, at=(k * .95 - 2.4, 0, -i * 1.62), yaw=-20, op=.8 if k % 2 else 0)
    klaar((1500, 1350), "kleuren", (0, 0, -.95), 5.6, el=0, samples=32)
