"""Put the beasts of the farm in the project: /Game/Generated/Farm.

Runs inside the Unreal editor, after ImportHero.py and ImportPet.py (it borrows their functions and their materials M_Hero and M_PetLock):
    UnrealEditor-Cmd.exe Eiland.uproject -run=pythonscript "-script=<project>/Tools/ImportFarm.py" -nullrhi -unattended ...
It reads Art/Farm/farm_*.json and the files named there (made by Tools/farm/farm.py). Only what changed is imported again (FARM_AGAIN=1: everything).
Ready when the log says EILAND_FARM_READY.

M_Hero draws the hide, M_Wool the coat of a sheep (skins over each other, as M_PetFur does for the dog, but white to the root and curled), M_PetLock
manes and tails. Every beast has its poses in a picture of its own; Tools/Folk.py tells the game which rows are for walking, grazing and lying.
"""
import json
import os
from pathlib import Path

import unreal as u

HERE = Path(__file__).resolve()
FARM = HERE.parents[1] / "Art" / "Farm"
text = HERE.with_name("ImportHero.py").read_text(encoding="utf8")
text = text[:text.rindex("\nmain()")]
text = text.replace('DEST = "/Game/Generated/Hero"', 'DEST = "/Game/Generated/Farm"').replace('ART / "hero.json"', 'BEASTS / "farms.json"')
assert "BEASTS /" in text and "/Game/Generated/Farm" in text, "ImportHero.py changed: look at ImportFarm.py again"
parts = []
for f in sorted(FARM.glob("farm_*.json")):
    p = json.loads(f.read_text(encoding="utf8"))
    p["glass"], p["bones"], p["tints"] = p.get("fur", 0) > 0, p["id"], [[0.5, 0.5, 0.5]] * 4
    parts.append(p)
if not parts:
    raise RuntimeError("no beasts in Art/Farm")
(FARM / "farms.json").write_text(json.dumps({"parts": parts, "head_bone": 5}), encoding="utf8")
H = {"__file__": str(HERE.with_name("ImportHero.py")), "__name__": "hero_tools", "BEASTS": FARM}
os.environ["HERO_ART"] = str(FARM)
if os.environ.get("FARM_AGAIN"):
    os.environ["HERO_AGAIN"] = "1"
exec(compile(text, "ImportHero.py", "exec"), H)            # noqa: S102
del os.environ["HERO_ART"]
H["SCREEN"] = (1.0, 0.13, 0.045)
load, lib, MP, F1, F3 = H["load"], H["lib"], H["MP"], H["F1"], H["F3"]
plain_texture, plain_instance = H["texture"], H["instance"]
solid, lock = load("/Game/Generated/Hero/Materials/M_Hero"), load("/Game/Generated/Pet/Materials/M_PetLock")
strandmap = load("/Game/Generated/Hero/Textures/T_hair_strands")
if not solid or not lock or not strandmap:
    raise RuntimeError("ImportHero.py and ImportPet.py have to run first")
for d in ("Textures", "Materials", "Meshes"):
    lib.make_directory(f"/Game/Generated/Farm/{d}")
H["KINDS"]["fur"] = dict(srgb=False, compression_settings=u.TextureCompressionSettings.TC_BC7, mip_gen_settings=u.TextureMipGenSettings.TMGS_SHARPEN2)
curls = plain_texture("fur_noise.png", "T_farm_wool", "fur")


def texture(file, name, kind):
    return strandmap if kind == "strands" else plain_texture(file, name, kind)


def instance(parent, name, pics, tints=None, numbers=None, skin=None, vectors=None):
    colour = lambda i: load(f"/Game/Generated/Farm/Textures/T_{i}_C")  # noqa: E731
    if name.endswith("_Glass"):
        pics = {"Bones": pics["Bones"], "Colour": colour(name[3:-6]), "Fur": curls}
    if name.endswith("_Hair"):
        pics, tints = {"Bones": pics["Bones"], "Colour": colour(name[3:-5]), "Strands": strandmap}, None
    return plain_instance(parent, name, pics, tints, numbers, skin, vectors)


H["texture"], H["instance"] = texture, instance

WOOL = r"""
// Every curl is a soft cone: the further out, the fewer still reach. In the hollows between them it is a little darker and warmer, never grey.
float h = saturate(Uv3.x), lng = saturate(Uv3.y);
float lay = saturate(Wet);
float high = h / lerp(1.0, 0.6, lay);
float soft = saturate(lng * 2.2);
ODepth = lerp(0.80, 1.14, pow(h, 0.7)) * lerp(0.95, 1.05, Fine.g) * lerp(1.0, 0.72, lay);
return Fine.r - lerp(high * high * 0.92, high * 0.95, soft) + 0.5 + 0.06 * (1.0 - h);
"""
MARK = "wool3"


def wool():
    m = load("/Game/Generated/Farm/Materials/M_Wool")
    if H["fresh"](m, MARK):
        return m
    S = u.MaterialSamplerType
    first = next(p["id"] for p in parts if p["glass"])
    g = H["Graph"]("M_Wool", blend_mode=u.BlendMode.BLEND_MASKED, tangent_space_normal=False, used_with_instanced_static_meshes=True, opacity_mask_clip_value=0.5)
    n, t = g.moved(plain_texture(first + "_bones.exr", f"T_{first}_bones", "bones"))
    col = g.picture("Colour", plain_texture(first + "_col.jpg", f"T_{first}_C", "colour"), S.SAMPLERTYPE_COLOR)
    fine = g.picture("Fur", curls, S.SAMPLERTYPE_LINEAR_COLOR)
    g.link(g.node("TextureCoordinate", coordinate_index=0, u_tiling=8.0, v_tiling=8.0), fine, ("UVs", "Coordinates", "UV"))
    wet = g.number("Wet", 0.0)
    mask = g.custom(WOOL, "Wool", F1, [("Uv3", g.node("TextureCoordinate", coordinate_index=3)), ("Fine", fine, "RGB"), ("Wet", wet)], [("ODepth", F1)])
    g.out(mask, MP.MP_OPACITY_MASK)
    g.out(g.custom("float3 c = Col * D;\nreturn saturate(lerp(c * float3(1.04, 1.0, 0.92), c, saturate(D * 1.6 - 0.8)));", "WoolColour", F3, [("Col", col, "RGB"), ("D", mask, "ODepth")]), MP.MP_BASE_COLOR)
    g.out(g.custom("return lerp(0.86, 0.45, saturate(Wet));", "WoolRough", F1, [("Wet", wet)]), MP.MP_ROUGHNESS)
    g.out(g.number("FurSpecular", 0.18), MP.MP_SPECULAR)
    g.out(g.custom("return normalize(N + T * 0.0001);", "WoolNormal", F3, [("N", n), ("T", t)]), MP.MP_NORMAL)
    return g.done(MARK)


coat = wool()
bad = []
for p in parts:
    try:
        H["part"](p, solid, coat, lock)
    except Exception as e:  # noqa: BLE001
        bad.append(p["id"])
        u.log_error(f"FARM {p['id']}: {e}")
if lib.does_directory_exist("/Game/Generated/Farm/_in"):
    lib.delete_directory("/Game/Generated/Farm/_in")
if bad:
    raise RuntimeError(f"FARM parts that failed: {bad}")
u.log(f"EILAND_FARM_READY {len(parts)} parts {H['count']}")
