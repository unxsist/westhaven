"""Put the animals he rides on and meets in the project: /Game/Generated/Dieren.

Runs inside the Unreal editor, after ImportHero.py (it borrows its functions and its material M_Hero):
    UnrealEditor-Cmd.exe Eiland.uproject -run=pythonscript "-script=<project>/Tools/DierenArt.py" -nullrhi -unattended ...
It reads Art/Dieren/dier_*.json and the files named there (made by Tools/dieren/build.py). Only what changed is imported again (DIEREN_AGAIN=1: everything).
Ready when the log says EILAND_DIEREN_READY.

The bones are not rows of a file: the game works them out in every picture (IslandDinoBody.cpp) and puts them in a texture. M_DierFur and M_DierLock are the fur and the
loose locks of the dogs (ImportPet.py) with two numbers more: `Tile`, how often the picture of the hairs repeats, and `Deep`, how dark it is between them.
"""
import json
import os
from pathlib import Path

import unreal as u

HERE = Path(__file__).resolve()
ART = HERE.parents[1] / "Art" / "Dieren"
DEST = "/Game/Generated/Dieren"
text = HERE.with_name("ImportHero.py").read_text(encoding="utf8")
text = text[:text.rindex("\nmain()")]
text = text.replace('DEST = "/Game/Generated/Hero"', f'DEST = "{DEST}"').replace('ART / "hero.json"', 'BEASTS / "beasts.json"')
assert "BEASTS /" in text and DEST in text, "ImportHero.py changed: look at DierenArt.py again"
parts = []
for f in sorted(ART.glob("dier_*.json")):
    p = json.loads(f.read_text(encoding="utf8"))
    if p.get("bones"):                                     # room for every pose: head up, wings up, lying, jumping
        lo, hi = p["low"], p["high"]
        r = max(hi[1], -lo[1]) * 118.0
        w = max(hi[0] * 112.0, r * .62)
        up = hi[2] * (190.0 if hi[0] > hi[1] else 135.0)
        p["low"], p["high"] = (-w, -r, -.32 * up), (w, r, up)
        p["glass"] = p.get("fur", 0) > 0
    else:
        p["low"], p["high"], p["glass"] = (0.0, 0.0, 0.0), (0.0, 0.0, 0.0), False
    p["still"], p["bones"] = not p.get("bones"), "dier"
    p["tints"] = (p.get("tints") or []) + [[0.5, 0.5, 0.5]] * (4 - len(p.get("tints") or []))
    parts.append(p)
(ART / "beasts.json").write_text(json.dumps({"parts": parts, "head_bone": 5}), encoding="utf8")
H = {"__file__": str(HERE.with_name("ImportHero.py")), "__name__": "hero_tools", "BEASTS": ART}
os.environ["HERO_ART"] = str(ART)
if os.environ.get("DIEREN_AGAIN"):
    os.environ["HERO_AGAIN"] = "1"
exec(compile(text, "ImportHero.py", "exec"), H)            # noqa: S102
del os.environ["HERO_ART"]
load, lib, MP, F1, F3 = H["load"], H["lib"], H["MP"], H["F1"], H["F3"]
plain_texture, plain_instance = H["texture"], H["instance"]
bones, solid, strandmap = (load("/Game/Generated/Hero/" + q) for q in ("Textures/T_hero_bones", "Materials/M_Hero", "Textures/T_hair_strands"))
if not bones or not solid or not strandmap:
    raise RuntimeError("ImportHero.py has to run first")
H["texture"] = lambda file, name, kind: bones if kind == "bones" else strandmap if kind == "strands" else plain_texture(file, name, kind)
H["KINDS"]["fur"] = dict(srgb=False, compression_settings=u.TextureCompressionSettings.TC_BC7, mip_gen_settings=u.TextureMipGenSettings.TMGS_SHARPEN2)
for d in ("Textures", "Materials", "Meshes"):
    lib.make_directory(f"{DEST}/{d}")
noise = plain_texture("fur_noise.png", "T_dier_fur", "fur")
by = {p["id"]: p for p in parts}


def instance(parent, name, pics, tints=None, numbers=None, skin=None, vectors=None):
    for end in ("_Glass", "_Hair"):
        if name.endswith(end):
            i = name[3:-len(end)]
            colour = load(f"{DEST}/Textures/T_{i}_C")
            if end == "_Glass":
                pics, numbers = {"Bones": bones, "Colour": colour, "Fur": noise}, {"Tile": float(by[i].get("fine", 8.0)), "Deep": float(by[i].get("deep", .5))}
            else:
                pics, tints, numbers = {"Bones": bones, "Colour": colour, "Strands": strandmap}, None, {"Deep": float(by[i].get("deep", .5))}
    return plain_instance(parent, name, pics, tints, numbers, skin, vectors)


H["instance"] = instance
FUR = r"""
// A hair is a cone: the further out, the fewer of them still reach. Wet, the coat lies down and sticks together in strands.
float h = saturate(Uv3.x), lng = saturate(Uv3.y);
float lay = saturate(Wet);
float high = h / lerp(1.0, 0.42, lay);
float soft = saturate(lng * 2.2);
float k = Fine.r;
ODepth = lerp(Deep + 0.12, 1.08, pow(h, 0.8)) * lerp(0.93, 1.07, Fine.g) * lerp(1.0, 0.55, lay);
return k - lerp(high * high * 0.92, high * 0.95, soft) + 0.5 + 0.06 * (1.0 - h);
"""
LOCK = r"""
// A lock of hair with the colour of the coat where it grows: deep at the root, light and warm at the tip.
float t = saturate(UV.y * 0.95 + (Rnd - 0.5) * 0.2);
float3 c = Col * lerp(0.50 + 0.48 * Deep, 1.12, t) * lerp(1.0, 0.66 + 0.46 * Tex.g, 1.25 - Deep) * (0.88 + 0.16 * Tex.b) * (0.93 + 0.14 * Rnd);
ORough = lerp(0.62 + 0.10 * Rnd, 0.28, saturate(Wet));
float d = frac(52.9829189 * frac(dot(Parameters.SvPosition.xy + 5.588238 * float(View.StateFrameIndexMod8), float2(0.06711056, 0.00583715))));
OMask = Tex.r + (d - 0.5) * 0.55;
return saturate(c * lerp(1.0, 0.45, saturate(Wet)));
"""
MARK = "dierfur1" + str(len(FUR) + len(LOCK))


def lock(first):
    m = load(f"{DEST}/Materials/M_DierLock")
    if H["fresh"](m, MARK):
        return m
    S = u.MaterialSamplerType
    g = H["Graph"]("M_DierLock", blend_mode=u.BlendMode.BLEND_MASKED, two_sided=True, shading_model=u.MaterialShadingModel.MSM_DEFAULT_LIT, opacity_mask_clip_value=0.5, tangent_space_normal=False, used_with_instanced_static_meshes=True)
    g.bundle()
    n, t = g.moved(bones)
    uv3 = g.node("TextureCoordinate", coordinate_index=3)
    at = g.custom("return float2(A.x, (frac(A.y) - 0.02) / 0.96);", "DierLockPlace", u.CustomMaterialOutputType.CMOT_FLOAT2, [("A", uv3)])
    rnd = g.custom("return (floor(A.y) + 0.5) / 16.0;", "DierLockNumber", F1, [("A", uv3)])
    col = g.picture("Colour", first, S.SAMPLERTYPE_COLOR)
    g.link(at, col, ("UVs", "Coordinates", "UV"))
    tex = g.picture("Strands", strandmap, S.SAMPLERTYPE_LINEAR_COLOR)
    wet = g.number("Wet", 0.0)
    c = g.custom(LOCK, "DierLock", F3, [("Tex", tex, "RGB"), ("Col", col, "RGB"), ("UV", g.node("TextureCoordinate", coordinate_index=0)), ("Rnd", rnd), ("Wet", wet), ("Deep", g.number("Deep", 0.5))], [("ORough", F1), ("OMask", F1)])
    g.out(c, MP.MP_BASE_COLOR)
    g.out(c, MP.MP_ROUGHNESS, "ORough")
    g.out(c, MP.MP_OPACITY_MASK, "OMask")
    g.out(g.number("HairSpecular", 0.30), MP.MP_SPECULAR)
    g.out(g.custom("return normalize(N + T * 0.0001 + N * (Rnd - 0.5) * 0.0001);", "DierLockWay", F3, [("N", n), ("T", t), ("Rnd", rnd)]), MP.MP_NORMAL)
    return g.done(MARK)


def fur(first):
    m = load(f"{DEST}/Materials/M_DierFur")
    if H["fresh"](m, MARK):
        return m
    S = u.MaterialSamplerType
    g = H["Graph"]("M_DierFur", blend_mode=u.BlendMode.BLEND_MASKED, tangent_space_normal=False, used_with_instanced_static_meshes=True, opacity_mask_clip_value=0.5)
    n, t = g.moved(bones)
    col = g.picture("Colour", first, S.SAMPLERTYPE_COLOR)
    at = g.custom("return A * Tile;", "DierFurPlace", u.CustomMaterialOutputType.CMOT_FLOAT2, [("A", g.node("TextureCoordinate", coordinate_index=0)), ("Tile", g.number("Tile", 8.0))])
    fine = g.picture("Fur", noise, S.SAMPLERTYPE_LINEAR_COLOR)
    g.link(at, fine, ("UVs", "Coordinates", "UV"))
    wet = g.number("Wet", 0.0)
    mask = g.custom(FUR, "DierFur", F1, [("Uv3", g.node("TextureCoordinate", coordinate_index=3)), ("Fine", fine, "RGB"), ("Wet", wet), ("Deep", g.number("Deep", 0.5))], [("ODepth", F1)])
    g.out(mask, MP.MP_OPACITY_MASK)
    g.out(g.custom("return saturate(Col * D * 1.06);", "DierFurColour", F3, [("Col", col, "RGB"), ("D", mask, "ODepth")]), MP.MP_BASE_COLOR)
    g.out(g.custom("return lerp(0.78, 0.34, saturate(Wet));", "DierFurRough", F1, [("Wet", wet)]), MP.MP_ROUGHNESS)
    g.out(g.number("FurSpecular", 0.28), MP.MP_SPECULAR)
    g.out(g.custom("return normalize(N + T * 0.0001);", "DierFurNormal", F3, [("N", n), ("T", t)]), MP.MP_NORMAL)
    return g.done(MARK)


bad = []
first = next(p for p in parts if not p["still"])
one = plain_texture(first["id"] + "_col.jpg", f"T_{first['id']}_C", "colour")
coat, tuft = fur(one), lock(one)
for p in parts:
    big = p["high"][2] > 150.0                             # a big animal keeps its fine shape longer: it fills the picture from far away
    H["SCREEN"] = (1.0, 0.34, 0.13, 0.045) if big else (1.0, 0.20, 0.07, 0.03)
    try:
        H["part"](p, solid, coat, tuft)
    except Exception as e:  # noqa: BLE001
        if p["still"] and "bones did not come through" in str(e):     # a thing has no bones: the engine leaves those empty sets out
            continue
        bad.append(p["id"])
        u.log_error(f"DIER {p['id']}: {e}")
if lib.does_directory_exist(f"{DEST}/_in"):
    lib.delete_directory(f"{DEST}/_in")
if bad:
    raise RuntimeError(f"DIEREN parts that failed: {bad}")
u.log(f"EILAND_DIEREN_READY {len(parts)} parts {H['count']}")
