"""Every material slot of the house. Read by blend.py (test renders) and, as Art/House/materials.json,
by Tools/ImportHouse.py. Albedo of 'pbr' = vertex colour x texture x 2 (textures have a mean of .5).
size: metres per tile. rough: factor and offset on the texture's roughness, or one value without texture.
day/dark: how bright a lamp is by day and at night."""
import json
from pathlib import Path


def pbr(tex, size, rough=(1., 0.), normal=1., metal=0., macro=.12, **k):
    return dict(kind="pbr", tex=tex, size=size, rough=list(rough), normal=normal, metal=metal, macro=macro, **k)


def flat(rough, metal=0., **k):
    return dict(kind="flat", rough=rough, metal=metal, **k)


def glow(day, dark, **k):
    return dict(kind="glow", day=day, dark=dark, **k)


def pic(tex, rough=.45, day=0., dark=0., **k):
    return dict(kind="pic", tex=tex, rough=rough, day=day, dark=dark, **k)


MATS = {
    "Plaster": pbr("Plaster", 1.7, normal=.45, macro=.05), "Wood": pbr("Wood", 1.1, (.9, 0.), .7), "WoodGloss": pbr("Wood", 1.1, (.35, .05), .3),
    "Stone": pbr("Stone", 1.8, (1., .08), .8), "Rock": pbr("Rock", .9, (.7, .5), 1.6, macro=.15), "Trav": pbr("Trav", 2.2, (1.5, .24), .5),
    "Marble": pbr("Marble", 1.8, (1., .1), .3), "Granite": pbr("Granite", .8, (1., .16), .5), "Concrete": pbr("Concrete", 1.6, (1., .1), .8), "Epoxy": pbr("Concrete", 1.6, (.45, .02), .25),
    "Fabric": pbr("Fabric", .45, normal=1.), "Plush": pbr("Plush", .5, (1., .3), 1.3), "Towel": pbr("Towel", .35, (1., .15), 1.2), "Leather": pbr("Leather", .55, (1., .04), .8),
    "Mosaic": pbr("Mosaic", .62, (1., 0.), 1.), "Tile": pbr("Tile", .7, (1., 0.), 1.), "Turf": pbr("Turf", 1.4, (1., .2), 1.2),
    "Plain": flat(.48), "Satin": flat(.3), "Gloss": flat(.1, coat=1.), "Lak": flat(.1, coat=1., two=True), "Metal": flat(.3, 1.), "Chrome": flat(.07, 1.), "Frame": flat(.38, .4),
    "Lamp": glow(.9, 9.), "Strip": glow(.5, 7.), "Neon": glow(1.6, 8.), "Stars": glow(.04, 2.6),
    "Pics": pic("Pics", .5), "PicsGlow": pic("Pics", .25, 1.1, 2.2), "RoadRug": pic("RoadRug", .92), "Screen": pic("Screen", .2, 1.3, 2.2), "Foto": pic("Screen", .34, .05, .30),
    "Aquarium": dict(kind="aquarium", tex="Aquarium", day=1.4, dark=2.6), "Fish": dict(kind="fish", rough=.35),
    "Glass": dict(kind="glass", tint=[.55, .66, .68], opacity=.10), "Clear": dict(kind="glass", tint=[.8, .9, .92], opacity=.06, near=True), "Frost": dict(kind="glass", tint=[.86, .9, .92], opacity=.82), "BlueGlass": dict(kind="glass", tint=[.05, .42, .8], opacity=.5),
    "Spray": dict(kind="glass", tint=[.86, .93, 1.], opacity=.55), "Water": dict(kind="water"), "Leaf": dict(kind="leaf", rough=.55),
}


def write(extra=None):
    out = Path(__file__).resolve().parents[2] / "Art" / "House" / "materials.json"
    table = dict(MATS); table.update(extra or {})
    out.write_text(json.dumps(table, indent=1, sort_keys=True), encoding="ascii")
    return table
