"""Pictures of the play meadow, to judge the models by (build.py ... shots [name ...]). Each scene has a place of its own, so that they do not stand in each other's way."""
import math
from pathlib import Path
import bpy
import numpy as np
import look
from maker import place, stage, shoot
OUT = Path(__file__).resolve().parents[2] / "tmp" / "spel"


def scatter(obs, keep):
    for n, o in obs.items():
        o.hide_render = n not in keep


def pins(obs, at, high, run, skip=(), faces="ABC"):
    k = high / 3.; q = 0; made = []
    for row in range(4):
        for j in range(row + 1):
            if q not in skip:
                o = place(obs["Pin" + faces[q % len(faces)]], at[0] + run + row * .8021 * .8660254 * high, at[1] + (j - row * .5) * .8021 * high, 0, copy=True); o.scale = (k, k, k); o.hide_render = False; made.append(o)
            q += 1
    return made


def make(obs, names):
    for n in ("Cube", "Light"):
        if n in bpy.data.objects: bpy.data.objects.remove(bpy.data.objects[n])
    stage(-.004); look.gpu(); S = (1100, 620); bpy.context.scene.view_settings.exposure = -2.2
    want = lambda n: not names or n in names
    if want("lane"):
        scatter(obs, ("Lane", "Ball", "Cradle", "Handle"))
        obs["Ball"].location = (0, 0, 1.1); obs["Handle"].location = (-.3, 0, .95); m = pins(obs, (0, 0), 3., 34.)
        shoot(OUT / "lane1.jpg", (-8, 1.6, 3.2), (34, 0, 1.6), 24, S); shoot(OUT / "lane2.jpg", (24, 3, 2.6), (37, 0, 2.2), 22, S); shoot(OUT / "lane3.jpg", (12, -26, 11), (20, 0, 1), 24, S); shoot(OUT / "sling.jpg", (6.2, 2.9, 1.9), (-3, 0, 1.35), 26, S)
        for o in m: bpy.data.objects.remove(o)
    if want("faces"):
        scatter(obs, ("PinA", "PinB", "PinC"))
        for i, f in enumerate("ABC"): place(obs["Pin" + f], 0, (i - 1) * 1.5, 0)
        shoot(OUT / "faces.jpg", (-4.6, 0, 2.5), (0, 0, 2.15), 32, S)
        for f in "ABC": place(obs["Pin" + f], 0, 0, 0)
    if want("hall"):
        scatter(obs, ("Hall",)); m = pins(obs, (0, 0), .38, 11.) + pins(obs, (0, -1.9), .38, 11.)
        shoot(OUT / "hall1.jpg", (-12, -7, 3.2), (3, -1, 1.4), 28, S); shoot(OUT / "hall2.jpg", (-3.2, .42, 1.78), (11, 0, .1), 26, S)
        for o in m: bpy.data.objects.remove(o)
    if want("board"):
        scatter(obs, ("BoardFoot", "Board")); b = obs["Board"]; b.location = (0, 0, .85 - .145); b.rotation_euler = (0, math.atan2(.51, 2.7), 0)
        shoot(OUT / "board.jpg", (0.6, -8.6, 2.6), (0, 0, .9), 28, S)
    if want("tub"):
        scatter(obs, ("Tub", "Plank", "Disc", "Pool") + tuple(n for n in obs if n.startswith("Hat"))); place(obs["Plank"], 8.5 + .72, 0, 1.505); place(obs["Disc"], 8.3, 1.75, 2.15); place(obs["Pool"], 8.5, 0, 1.12)
        for i, n in enumerate(sorted(n for n in obs if n.startswith("Hat"))): place(obs[n], 2.2, (i - 3) * .6, .4 + .0 * i)
        shoot(OUT / "tub1.jpg", (-2.6, .5, 2.2), (8.5, .45, 1.75), 24, S); shoot(OUT / "tub2.jpg", (11.2 - 5, -4.5, 3.), (8.5, 0, 1.6), 24, S); shoot(OUT / "hats.jpg", (4.6, 0, 1.6), (2.2, 0, .5), 34, S)
    if want("mud"):
        scatter(obs, ("Mud", "Pail", "Knot")); place(obs["Pail"], 1.35, 0, 3.5); place(obs["Knot"], 0, 0, .85); o = place(obs["Pail"], -1.35, 0, 3.5, copy=True); o.hide_render = False
        shoot(OUT / "mud.jpg", (1., -9.2, 3.6), (0, .3, 1.2), 28, S); bpy.data.objects.remove(o)
    if want("gate"):
        scatter(obs, ("Gate", "Square")); place(obs["Gate"], 21.4, -25.95, -.045, math.pi); place(obs["Square"], 0, 0, 0)
        shoot(OUT / "gate.jpg", (33, -26, 2.2), (20, -25.5, 3.), 26, S); shoot(OUT / "gate2.jpg", (12, -27.5, 1.7), (21.4, -25.95, 3.9), 26, S); shoot(OUT / "square.jpg", (24, -36, 24), (4, -4, 0), 24, S)
    print("SHOTS done", flush=True)
    if want("kart"):
        names = ("Peel", "Banana", "Rocket", "Flame", "Bag", "BalloonA", "BalloonB", "BalloonC", "Bunch", "Duck", "Pad"); scatter(obs, names)
        for n, (x, y, z) in dict(Peel=(0, -2.2, 0), Banana=(0, -1.0, .1), Rocket=(0, .1, .3), Flame=(-.45, .1, .3), Bag=(0, 1.2, .3), BalloonA=(2.4, -4.1, 0), BalloonB=(2.4, -.2, 0), BalloonC=(2.4, 4.1, 0), Bunch=(1.5, 2.6, 0), Duck=(.4, 3.4, 0), Pad=(-3.4, 0, 0)).items(): place(obs[n], x, y, z)
        shoot(OUT / "kart1.jpg", (-9.5, -1.2, 3.4), (0, 0, .7), 30, S); shoot(OUT / "kart2.jpg", (-3.4, -4.6, 1.9), (0, -1.0, .3), 34, S); shoot(OUT / "kart3.jpg", (4.2, 5.4, 1.9), (.6, 2.8, .7), 34, S)
    if want("swing"):
        scatter(obs, ("SwingFrame", "SwingArm", "Hay", "Cushion", "HatHay", "HatHen")); o = obs["SwingArm"]; o.location = (0, 0, 4.6); o.rotation_euler = (0, -.6, 0); place(obs["Cushion"], 12.6, 0, 0); place(obs["HatHay"], 2.6, 2.6, .5); place(obs["HatHen"], 2.6, 3.4, .5)
        shoot(OUT / "swing1.jpg", (6., 13.5, 3.2), (4.5, 0, 1.9), 40, S); shoot(OUT / "swing2.jpg", (4.6, 6.6, 1.9), (0, 0, 2.2), 40, S); shoot(OUT / "swing3.jpg", (10.4, 6.8, 2.2), (12.0, 0, .6), 40, S); shoot(OUT / "swing4.jpg", (4.4, 5., 1.3), (2.6, 3., .6), 26, S)
    if want("cow"):
        scatter(obs, ("CowFront", "CowHead", "CowMid", "CowRear", "Sheep", "Flop", "Koebaan")); place(obs["Koebaan"], 0, 0, 0); place(obs["CowFront"], 1.5, 0, 0); place(obs["CowHead"], 1.97, 0, .836); place(obs["CowRear"], .45, 0, 0)
        o = obs["CowMid"]; o.location = (.60, 0, .54); o.scale = (.75, 1.0, 1.0); place(obs["Sheep"], 1.2, -2.6, 0); place(obs["Flop"], -.6, .4, .04)
        shoot(OUT / "cow1.jpg", (4.6, 4.6, 1.7), (1.1, 0, .65), 40, S); shoot(OUT / "cow2.jpg", (-3.6, 3.4, 1.6), (.8, 0, .7), 40, S); shoot(OUT / "cow3.jpg", (4.6, .9, 1.4), (1.7, -.6, .8), 40, S); shoot(OUT / "cow4.jpg", (9., 9.5, 3.4), (5., -1.5, .8), 30, S); shoot(OUT / "cow5.jpg", (25., 9., 3.6), (29., -1.5, .5), 34, S)
