"""Put his dog, its fur, its kennel and the rest in the project: /Game/Generated/Pet.

Runs inside the Unreal editor, after ImportHero.py (it borrows its functions and its material M_Hero):
    UnrealEditor-Cmd.exe Eiland.uproject -run=pythonscript "-script=<project>/Tools/ImportPet.py" -nullrhi -unattended ...
It reads Art/Pet/pet_*.json and the files named there (made by Tools/pet/dog.py). Only what changed is imported again (PET_AGAIN=1: everything).
Ready when the log says EILAND_PET_READY.

The bones of a dog are not rows of a file: the game works them out in every picture (IslandPaws.cpp) and puts them in a small texture of two rows,
now and the picture before. M_PetFur draws the second part of the mesh: sixteen skins over each other, each a bit further out along the hair. TEXCOORD3.x says
how far, TEXCOORD3.y how long the hair is there, and the noise says which hairs still reach that far. M_PetLock draws the third part: loose locks over the coat.
"""
import json
import os
from pathlib import Path

import unreal as u

HERE = Path(__file__).resolve()
PET = HERE.parents[1] / "Art" / "Pet"
text = HERE.with_name("ImportHero.py").read_text(encoding="utf8")
text = text[:text.rindex("\nmain()")]
text = text.replace('DEST = "/Game/Generated/Hero"', 'DEST = "/Game/Generated/Pet"').replace('ART / "hero.json"', 'PETS / "pets.json"')
assert "PETS /" in text and "/Game/Generated/Pet" in text, "ImportHero.py changed: look at ImportPet.py again"
parts = []
for f in sorted(PET.glob("pet_*.json")):
    p = json.loads(f.read_text(encoding="utf8"))
    dog = p.get("kind") == "dog"
    if dog:                                                # room for every pose: lying, jumping, swimming
        p["low"], p["high"] = (-62.0, -100.0, -62.0), (62.0, 100.0, 122.0)
    elif p.get("kind") == "gull":                          # wings up, wings down
        p["low"], p["high"] = (-75.0, -75.0, -65.0), (75.0, 75.0, 100.0)
    else:
        p["low"], p["high"] = (0.0, 0.0, 0.0), (0.0, 0.0, 0.0)
    p["glass"], p["bones"] = dog and p.get("fur", 0) > 0, "pet"
    p["tints"] = (p.get("tints") or []) + [[0.5, 0.5, 0.5]] * (4 - len(p.get("tints") or []))
    parts.append(p)
(PET / "pets.json").write_text(json.dumps({"parts": parts, "head_bone": 5}), encoding="utf8")
H = {"__file__": str(HERE.with_name("ImportHero.py")), "__name__": "hero_tools", "PETS": PET}
os.environ["HERO_ART"] = str(PET)
if os.environ.get("PET_AGAIN"):
    os.environ["HERO_AGAIN"] = "1"
exec(compile(text, "ImportHero.py", "exec"), H)            # noqa: S102
del os.environ["HERO_ART"]
H["SCREEN"] = (1.0, 0.16, 0.05)
load, lib, MP, F1, F3 = H["load"], H["lib"], H["MP"], H["F1"], H["F3"]
plain_texture, plain_instance = H["texture"], H["instance"]
bones = load("/Game/Generated/Hero/Textures/T_hero_bones")
solid = load("/Game/Generated/Hero/Materials/M_Hero")
if not bones or not solid:
    raise RuntimeError("ImportHero.py has to run first")


strandmap = load("/Game/Generated/Hero/Textures/T_hair_strands")
if not strandmap:
    raise RuntimeError("ImportHero.py has to run first: no T_hair_strands")


def texture(file, name, kind):
    return bones if kind == "bones" else strandmap if kind == "strands" else plain_texture(file, name, kind)


H["KINDS"]["fur"] = dict(srgb=False, compression_settings=u.TextureCompressionSettings.TC_BC7, mip_gen_settings=u.TextureMipGenSettings.TMGS_SHARPEN2)
H["texture"] = texture
for d in ("Textures", "Materials", "Meshes"):
    lib.make_directory(f"/Game/Generated/Pet/{d}")
noise = plain_texture("fur_noise.png", "T_fur_noise", "fur")


def instance(parent, name, pics, tints=None, numbers=None, skin=None, vectors=None):
    if name.endswith("_Glass"):
        i = name[3:-6]
        pics = {"Bones": bones, "Colour": load(f"/Game/Generated/Pet/Textures/T_{i}_C"), "Fur": noise}
    if name.endswith("_Hair"):
        i = name[3:-5]
        pics, tints = {"Bones": bones, "Colour": load(f"/Game/Generated/Pet/Textures/T_{i}_C"), "Strands": strandmap}, None
    return plain_instance(parent, name, pics, tints, numbers, skin, vectors)


H["instance"] = instance

FUR = r"""
// A hair is a cone: the further out, the fewer of them still reach. Wet, the coat lies down and sticks together in strands.
float h = saturate(Uv3.x), lng = saturate(Uv3.y);
float lay = saturate(Wet);
float high = h / lerp(1.0, 0.42, lay);
float soft = saturate(lng * 2.2);
float k = Fine.r;
ODepth = lerp(0.62, 1.10, pow(h, 0.8)) * lerp(0.92, 1.08, Fine.g) * lerp(1.0, 0.55, lay);
return k - lerp(high * high * 0.92, high * 0.95, soft) + 0.5 + 0.06 * (1.0 - h);
"""
MARK = "petfur5"
LOCK = r"""
// A lock of hair with the colour of the coat where it grows: deep at the root, light and warm at the tip.
float t = saturate(UV.y * 0.95 + (Rnd - 0.5) * 0.2);
float3 c = Col * lerp(0.74, 1.20, t) * (0.66 + 0.46 * Tex.g) * (0.86 + 0.18 * Tex.b) * (0.92 + 0.16 * Rnd);
ORough = lerp(0.62 + 0.10 * Rnd, 0.28, saturate(Wet));
float d = frac(52.9829189 * frac(dot(Parameters.SvPosition.xy + 5.588238 * float(View.StateFrameIndexMod8), float2(0.06711056, 0.00583715))));
OMask = Tex.r + (d - 0.5) * 0.55;
return saturate(c * lerp(1.0, 0.45, saturate(Wet)));
"""


def lock():
    """The loose locks over the fur."""
    m = load("/Game/Generated/Pet/Materials/M_PetLock")
    if H["fresh"](m, MARK):
        return m
    S = u.MaterialSamplerType
    g = H["Graph"]("M_PetLock", blend_mode=u.BlendMode.BLEND_MASKED, two_sided=True, shading_model=u.MaterialShadingModel.MSM_DEFAULT_LIT, opacity_mask_clip_value=0.5, tangent_space_normal=False, used_with_instanced_static_meshes=True)
    g.bundle()
    n, t = g.moved(bones)
    uv3 = g.node("TextureCoordinate", coordinate_index=3)
    at = g.custom("return float2(A.x, (frac(A.y) - 0.02) / 0.96);", "PetLockPlace", u.CustomMaterialOutputType.CMOT_FLOAT2, [("A", uv3)])
    rnd = g.custom("return (floor(A.y) + 0.5) / 16.0;", "PetLockNumber", F1, [("A", uv3)])
    col = g.picture("Colour", load("/Game/Generated/Pet/Textures/T_pet_golden_C"), S.SAMPLERTYPE_COLOR)
    g.link(at, col, ("UVs", "Coordinates", "UV"))
    tex = g.picture("Strands", strandmap, S.SAMPLERTYPE_LINEAR_COLOR)
    wet = g.number("Wet", 0.0)
    c = g.custom(LOCK, "PetLock", F3, [("Tex", tex, "RGB"), ("Col", col, "RGB"), ("UV", g.node("TextureCoordinate", coordinate_index=0)), ("Rnd", rnd), ("Wet", wet)], [("ORough", F1), ("OMask", F1)])
    g.out(c, MP.MP_BASE_COLOR)
    g.out(c, MP.MP_ROUGHNESS, "ORough")
    g.out(c, MP.MP_OPACITY_MASK, "OMask")
    g.out(g.number("HairSpecular", 0.30), MP.MP_SPECULAR)
    # lit like the coat under it: with hair shading of its own every lock was a dark patch in the shade and a white one in the sun
    g.out(g.custom("return normalize(N + T * 0.0001 + N * (Rnd - 0.5) * 0.0001);", "PetLockWay", F3, [("N", n), ("T", t), ("Rnd", rnd)]), MP.MP_NORMAL)
    return g.done(MARK)



def fur():
    m = load("/Game/Generated/Pet/Materials/M_PetFur")
    if H["fresh"](m, MARK):
        return m
    S = u.MaterialSamplerType
    g = H["Graph"]("M_PetFur", blend_mode=u.BlendMode.BLEND_MASKED, tangent_space_normal=False, used_with_instanced_static_meshes=True, opacity_mask_clip_value=0.5)
    n, t = g.moved(bones)
    col = g.picture("Colour", load("/Game/Generated/Pet/Textures/T_pet_golden_C"), S.SAMPLERTYPE_COLOR)
    at = g.node("TextureCoordinate", coordinate_index=0, u_tiling=8.0, v_tiling=8.0)
    fine = g.picture("Fur", noise, S.SAMPLERTYPE_LINEAR_COLOR)
    g.link(at, fine, ("UVs", "Coordinates", "UV"))
    wet = g.number("Wet", 0.0)
    mask = g.custom(FUR, "PetFur", F1, [("Uv3", g.node("TextureCoordinate", coordinate_index=3)), ("Fine", fine, "RGB"), ("Wet", wet)], [("ODepth", F1)])
    g.out(mask, MP.MP_OPACITY_MASK)
    g.out(g.custom("return saturate(Col * D * 1.06);", "PetFurColour", F3, [("Col", col, "RGB"), ("D", mask, "ODepth")]), MP.MP_BASE_COLOR)
    g.out(g.custom("return lerp(0.78, 0.34, saturate(Wet));", "PetFurRough", F1, [("Wet", wet)]), MP.MP_ROUGHNESS)
    g.out(g.number("FurSpecular", 0.28), MP.MP_SPECULAR)
    g.out(g.custom("return normalize(N + T * 0.0001);", "PetFurNormal", F3, [("N", n), ("T", t)]), MP.MP_NORMAL)
    return g.done(MARK)


H["KINDS"]["face"] = dict(srgb=True, compression_settings=u.TextureCompressionSettings.TC_BC7, mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS, never_stream=True, compression_no_alpha=False)
for f in sorted(PET.glob("face_pet_*.png")):               # the portraits of the dressing room
    plain_texture(f.name, "T_" + f.stem, "face")

first = "pet_golden"
plain_texture(first + "_col.jpg", f"T_{first}_C", "colour")
coat, tuft = fur(), lock()
bad = []
for p in parts:
    try:
        H["part"](p, solid, coat, tuft)
    except Exception as e:  # noqa: BLE001
        if p.get("kind") != "dog" and "bones did not come through" in str(e):      # a kennel has no bones: the engine leaves those empty sets out
            continue
        bad.append(p["id"])
        u.log_error(f"PET {p['id']}: {e}")
if lib.does_directory_exist("/Game/Generated/Pet/_in"):
    lib.delete_directory("/Game/Generated/Pet/_in")
if bad:
    raise RuntimeError(f"PET parts that failed: {bad}")
u.log(f"EILAND_PET_READY {len(parts)} parts {H['count']}")
