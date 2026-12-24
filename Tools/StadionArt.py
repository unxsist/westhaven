"""The stadium in the project: the two teams, his match shirt, their movements and the backs with name and number (Art/Stadion, made by Tools/stadion) in /Game/Stadion.
Runs inside the Unreal editor, after ImportHero.py (the players are made and dressed in the same way as the hero and the people of the town):
  UnrealEditor-Cmd.exe Eiland.uproject -run=pythonscript -script=<...>/Tools/StadionArt.py -nullrhi -unattended -nop4 -nosplash -stdout
A file comes in again when it changed. HERO_ONLY=s_noor,o_shirt: just these. Log lines: HERO ..., STADION_READY; anything wrong raises at the end.

M_Speler is M_Hero with two things more. Custom data 9: which back (0 to 15 of T_StadionRug, below zero none), 10..12 and 13..15: the two colours of
his team. Without those (his own shirt on the hero): TintA and TintB, and the back that the parameters CellIs, Grid and Backs say.
"""
import os
from pathlib import Path

import unreal as u

ROOT_ = Path(__file__).resolve().parents[1]
os.environ["HERO_ART"] = str(ROOT_ / "Art" / "Stadion")
source = (ROOT_ / "Tools" / "ImportHero.py").read_text(encoding="utf8")


def swap(old, new, times=None):
    global source
    n = source.count(old)
    if n == 0 or (times and n != times):
        raise RuntimeError(f"STADION_FAILED ImportHero.py has changed: {n} times {old[:60]!r}")
    source = source.replace(old, new)


source = source[:source.rindex("\nmain()")] + "\n"
swap('DEST = "/Game/Generated/Hero"', 'DEST = "/Game/Stadion"', 1)
swap('ART / "hero.json"', 'ART / "spelers.json"', 1)
swap('ART / "town.json"', 'ART / "none.json"')
swap('M_Hero', 'M_Speler')
swap('"town": (0, 0, 0, 1)', '"town": (0, 0, 0, 1), "s": (0, 0, 0, 1), "o": (0, 0, 0, 1)', 1)
swap('RECIPE = "4"                     #', 'RECIPE = "stadion3"               #')
# ---- the dye: his team's two colours, and the back
swap('float3 dye = (M.r * A + M.g * B', '''if (CA.x > -0.5) { A = CA; B = CB; }
// The shirt: broad stripes over the whole body, a band for the goalkeeper, a calm field on the back; the sleeves stay plain. Centimetres on the figure at rest.
{
    float kit = M.r + M.g, ax = abs(Rest.x), wide = max(fwidth(Rest.x) + fwidth(Rest.y), 0.02);
    float along = ((ax - 11.4) + (91.1 - Rest.y)) * 0.7071, off = abs((ax - 11.4) - (91.1 - Rest.y)) * 0.7071;
    if (kit > 0.3 && Rest.y > 55.4 && Rest.y < 93.8 && ax < 16.0 && !(along > 1.0 && off < 6.4))
    {
        float st = Back.w > 0.5 ? saturate((3.2 - abs(Rest.y - 78.0)) / wide + 0.5) : saturate((1.5 - abs(frac(Rest.x / 6.0 + 0.5) - 0.5) * 6.0) / wide + 0.5);
        float field = max(ax - Back.x - 0.5, abs(Rest.y - Back.y) - Back.z - 0.5);
        if (RestN < -0.15) st *= saturate(field / wide + 0.5);
        M.g = kit * st; M.r = kit - M.g;
    }
}
if (Cell > -0.5 && RestN < -0.20 && M.r > 0.3)
{
    float2 q = float2(0.5 - Rest.x / (2.0 * Back.x), 0.5 - (Rest.y - Back.y) / (2.0 * Back.z));
    float2 e = max(abs(q - 0.5) - 0.5, 0.0);
    if (e.x + e.y <= 0.0)
    {
        float2 at = (float2(fmod(Cell + 0.01, Grid), floor((Cell + 0.01) / Grid)) + saturate(q)) / Grid;
        float2 far = fwidth(Rest) / (2.0 * Back.xz * Grid);
        float ink = Texture2DSampleLevel(Backs, BacksSampler, at, max(0.0, log2(max(far.x, far.y) * 1024.0 * (Grid > 1.5 ? 1.0 : 0.25)) - 0.35)).r * M.r;
        M.r -= ink; M.g += ink;
    }
}
float3 dye = (M.r * A + M.g * B''', 1)
swap('("Skin", skin, "RGBA"), ("Gild", gild)], [("ORough", F1)])', '("Skin", skin, "RGBA"), ("Gild", gild), *worn(g)], [("ORough", F1)])', 1)
swap('def masters(first):', '''def worn(g):
    """What M_Speler knows more: the two colours and the back. The place on the shirt is that of the figure at rest, so it goes along with every fold."""
    def three(i):
        a = g.node("AppendVector")
        g.link(g.data(i, -1.0), a, "A")
        g.link(g.data(i + 1, -1.0), a, "B")
        b = g.node("AppendVector")
        g.link(a, b, "A")
        g.link(g.data(i + 2, -1.0), b, "B")
        return b
    place = g.node("ComponentMask", r=True, g=False, b=True, a=False)
    g.link(g.node("PreSkinnedPosition"), place)
    side = g.node("ComponentMask", r=False, g=True, b=False, a=False)
    g.link(g.node("PreSkinnedNormal"), side)
    pix = []
    for e in (place, side):
        i = g.node("VertexInterpolator")
        g.link(e, i)
        pix.append(i)
    cell = g.custom("return D > -0.5 ? D : Own;", "SpelerCell", F1, [("D", g.data(9, -1.0)), ("Own", g.number("CellIs", -1.0))])
    return [("CA", three(10)), ("CB", three(13)), ("Cell", cell), ("Rest", pix[0]), ("RestN", pix[1]), ("Back", g.node("VectorParameter", parameter_name="Back", default_value=u.LinearColor(9.0, 70.0, 9.0, 0.0)), "RGBA"),
            ("Grid", g.number("Grid", 4.0)), ("Backs", g.node("TextureObjectParameter", parameter_name="Backs", texture=BACKS, sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS))]


def masters(first):''', 1)
swap('more = {"NeckAt": (*p["neck"], float(man["neck_bone"]))} if p.get("neck") else {}', 'more = dict({"NeckAt": (*p["neck"], float(man["neck_bone"]))} if p.get("neck") else {}, Back=(*p["back"], 1.0 if p.get("keeper") else 0.0))', 1)

space = {"__file__": str(ROOT_ / "Tools" / "ImportHero.py"), "__name__": "stadion_hero", "BACKS": None}
exec(compile(source, "ImportHero.py for the stadium", "exec"), space)
lib = u.EditorAssetLibrary
KINDS, bring_in = space["KINDS"], space["texture"]
KINDS["backs"] = dict(srgb=False, compression_settings=u.TextureCompressionSettings.TC_MASKS, power_of_two_mode=u.TexturePowerOfTwoSetting.NONE)
HERO = "/Game/Generated/Hero/Textures/"


def texture(file, name, kind):
    """The hairs and the bones of the hero are there already."""
    if name in ("T_hero_bones", "T_hair_strands"):
        tex = u.load_asset(HERO + name)
        if tex is None:
            raise RuntimeError("STADION_FAILED no " + HERO + name)
        return tex
    return bring_in(file, name, kind)


space["texture"] = texture


def main():
    man, ART, DEST = space["man"], space["ART"], space["DEST"]
    for d in ("Textures", "Materials", "Meshes"):
        lib.make_directory(f"{DEST}/{d}")
    space["BACKS"] = bring_in("T_StadionRug.png", "T_StadionRug", "backs")
    todo = [p for p in man["parts"] if not space["ONLY"] or p["id"] in space["ONLY"]]
    f = man["parts"][0]
    first = {"Colour": texture(f["id"] + "_col.jpg", f"T_{f['id']}_C", "colour"), "Surface": texture(f["id"] + "_orm.jpg", f"T_{f['id']}_S", "surface"), "Normal": texture(f["id"] + "_nrm.png", f"T_{f['id']}_N", "normal"),
             "Regions": texture(f["id"] + "_mask.png", f"T_{f['id']}_R", "regions"), "Strands": texture("", "T_hair_strands", "strands"), "Bones": texture("speler_bones.exr", "T_speler_bones", "bones")}
    solid, glass, hair = space["masters"](first)
    texture("held_bones.exr", "T_held_bones", "bones")                    # the same movements for the hero himself: in the replay, and for what he cannot do otherwise
    bad = []
    for p in todo:
        try:
            space["part"](p, solid, glass, hair)
        except Exception as e:  # noqa: BLE001
            bad.append(p["id"])
            u.log_error(f"HERO {p['id']}: {e}")
    if lib.does_directory_exist(f"{DEST}/_in"):
        lib.delete_directory(f"{DEST}/_in")
    if bad:
        raise RuntimeError(f"STADION_FAILED parts: {bad}")
    u.log(f"STADION_READY {len(todo)} figures, {space['count']}")


main()
