"""Put the hero, the people of the story and the sea animals in the project: /Game/Generated/Hero.

Runs inside the Unreal editor:
    UnrealEditor-Cmd.exe Eiland.uproject -run=pythonscript "-script=<project>/Tools/ImportHero.py" -nullrhi -unattended -nop4 -nosplash -stdout -FullStdOutLogOutput
It reads Art/Hero/hero.json and the files named there (made by Tools/hero/build.py). Only what changed is imported again.
    HERO_ONLY=head_short,sea_crab   just these parts        HERO_AGAIN=1   everything again
Ready when the log says EILAND_HERO_READY.

M_Hero: the mesh carries its bones (TEXCOORD1 and 2: four times bone number + weight), the poses are rows of a texture (three texels a bone: its
3 x 4 matrix in centimetres). Seven custom data floats, the same as the other figures: 0 random, 1 shade, 2 row A, 3 row A last frame, 4 row B,
5 row B last frame, 6 blend; and for the people of the town 7 and 8: how far the head is turned and lifted (radians). Parameters: TintA..TintD,
HideHair (0..3), Wet (0..1), Gild (1: of gold, the statue on the square), NeckAt (where the head turns), Vary (1, 1: the first and the second colour come from a palette, by float 0).
"""
import hashlib
import json
import os
from pathlib import Path

import unreal as u

ROOT = Path(__file__).resolve().parents[1]
ART = Path(os.environ.get("HERO_ART", str(ROOT / "Art" / "Hero")))
DEST = "/Game/Generated/Hero"
RECIPE = "4"                     # raise this to make the materials again
MESHRECIPE = "4"                 # and this for the meshes
ONLY = [x for x in os.environ.get("HERO_ONLY", "").split(",") if x]
AGAIN = bool(os.environ.get("HERO_AGAIN"))

lib = u.EditorAssetLibrary
ed = u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
meshes = u.get_editor_subsystem(u.StaticMeshEditorSubsystem) or u.new_object(u.StaticMeshEditorSubsystem)        # (in a commandlet nobody has made it yet)
MP = u.MaterialProperty
F1, F3 = u.CustomMaterialOutputType.CMOT_FLOAT1, u.CustomMaterialOutputType.CMOT_FLOAT3
man = json.loads((ART / "hero.json").read_text(encoding="utf8"))
if (ART / "town.json").exists():
    man["parts"] += json.loads((ART / "town.json").read_text(encoding="utf8"))["parts"]          # the people of the town and their things (Tools/hero/town.py)
if (ART / "blok.json").exists():
    man["parts"] += json.loads((ART / "blok.json").read_text(encoding="utf8"))["parts"]          # himself as a figure of blocks, for the island of blocks (Tools/hero/blok.py)
count = dict(textures=0, meshes=0, kept=0)


def stamp(*files):
    h = hashlib.md5()
    for f in files:
        h.update(Path(f).read_bytes())
    return h.hexdigest()


def load(path):
    return u.load_asset(path) if lib.does_asset_exist(path) else None


def fresh(asset, mark):
    return asset is not None and not AGAIN and lib.get_metadata_tag(asset, "hero_source") == mark


def keep(asset, mark):
    lib.set_metadata_tag(asset, "hero_source", mark)
    if not lib.save_loaded_asset(asset, False):
        raise RuntimeError("cannot save " + asset.get_path_name())


def bring(file, folder, name=None):
    t = u.AssetImportTask()
    for k, v in dict(filename=str(file), destination_path=folder, automated=True, replace_existing=True, save=False).items():
        t.set_editor_property(k, v)
    if name:
        t.set_editor_property("destination_name", name)
    tools.import_asset_tasks([t])
    return [u.load_asset(p) for p in t.get_editor_property("imported_object_paths")]


def put(asset, **props):
    for k, v in props.items():
        try:
            asset.set_editor_property(k, v)
        except Exception as e:  # noqa: BLE001
            u.log_warning(f"HERO {asset.get_name()}: {k} not set ({e})")


# ================================================================ textures
C = u.TextureCompressionSettings
KINDS = {
    "colour": dict(srgb=True, compression_settings=C.TC_BC7),
    "surface": dict(srgb=False, compression_settings=C.TC_MASKS),
    "regions": dict(srgb=False, compression_settings=C.TC_BC7),
    "normal": dict(srgb=False, compression_settings=C.TC_NORMALMAP, flip_green_channel=True),
    "strands": dict(srgb=False, compression_settings=C.TC_BC7, do_scale_mips_for_alpha_coverage=True, alpha_coverage_thresholds=u.Vector4(0.5, 0.0, 0.0, 0.0)),
    "bones": dict(srgb=False, compression_settings=C.TC_HDR_F32, mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS, filter=u.TextureFilter.TF_BILINEAR, never_stream=True, address_x=u.TextureAddress.TA_CLAMP,
                  address_y=u.TextureAddress.TA_CLAMP, power_of_two_mode=u.TexturePowerOfTwoSetting.NONE, compression_no_alpha=False),
}


def texture(file, name, kind):
    path = f"{DEST}/Textures/{name}"
    mark = stamp(ART / file) + kind
    tex = load(path)
    if fresh(tex, mark):
        return tex
    tex = next((a for a in bring(ART / file, f"{DEST}/Textures", name) if isinstance(a, u.Texture2D)), None)
    if tex is None:
        raise RuntimeError("no texture from " + file)
    put(tex, virtual_texture_streaming=False, **KINDS[kind])
    if kind != "bones":
        put(tex, lod_group=u.TextureGroup.TEXTUREGROUP_CHARACTER_NORMAL_MAP if kind == "normal" else u.TextureGroup.TEXTUREGROUP_CHARACTER)
    count["textures"] += 1
    keep(tex, mark)
    return tex


# ================================================================ materials
BONES = r"""
// Where this point of the mesh is now. Positions in centimetres in the space of the mesh; the tuck of the hair is reckoned as in Tools/hero/hats.py.
float3 p = P;
float4 raw = float4(UV1.x, UV1.y, UV2.x, UV2.y);
float4 ix = floor(raw + 0.0001);
float4 w = max(raw - ix, 0.0);
float tk = 0.0;
if (Hide > 0.5 && Flag > 0.5)
{
    float3 q = float3(p.x, -p.y, p.z) * 0.01 - float3(0.0, 0.010, 0.915);
    float rim = q.z - (0.262 - 0.22 * q.y - 0.50 * max(q.y - 0.130, 0.0));
    if (Hide > 1.5) rim = q.z - 0.090;
    if (Hide > 2.5) rim = 9.0;
    tk = smoothstep(0.0, 1.0, (rim + 0.014) / 0.028);
    float3 c = float3(0.0, -0.028, 0.250);
    float3 d = q - c;
    float r = length(d / float3(0.1145, 0.1390, 0.1390));
    q = lerp(q, c + d / max(r, 1.0), tk);
    q += float3(0.0, 0.010, 0.915);
    p = float3(q.x, -q.y, q.z) * 100.0;
}
w *= (1.0 - tk) / max(w.x + w.y + w.z + w.w, 0.0001);
float4 m0 = float4(1, 0, 0, 0), m1 = float4(0, 1, 0, 0), m2 = float4(0, 0, 1, 0);
if (RowA > -0.5)
{
    uint tw, th;
    Bones.GetDimensions(tw, th);
    float2 inv = 1.0 / float2(tw, th);
    m0 = 0; m1 = 0; m2 = 0;
    float part[5] = { w.x, w.y, w.z, w.w, tk };
    float bone[5] = { ix.x, ix.y, ix.z, ix.w, HeadBone };
    for (int s = 0; s < 2; s++)
    {
        float share = s == 0 ? 1.0 - saturate(Blend) : saturate(Blend);
        if (share < 0.002) continue;
        float v = (clamp(s == 0 ? RowA : RowB, 0.0, th - 1.0) + 0.5) * inv.y;
        for (int i = 0; i < 5; i++)
        {
            float k = part[i] * share;
            if (k < 0.0002) continue;
            float x = bone[i] * 3.0 + 0.5;
            m0 += k * Texture2DSampleLevel(Bones, BonesSampler, float2(x * inv.x, v), 0);
            m1 += k * Texture2DSampleLevel(Bones, BonesSampler, float2((x + 1.0) * inv.x, v), 0);
            m2 += k * Texture2DSampleLevel(Bones, BonesSampler, float2((x + 2.0) * inv.x, v), 0);
        }
    }
}
OTuck = tk;
ONormal = normalize(float3(dot(m0.xyz, N), dot(m1.xyz, N), dot(m2.xyz, N)));
OTangent = float3(dot(m0.xyz, T), dot(m1.xyz, T), dot(m2.xyz, T));
float3 at = float3(dot(m0.xyz, p) + m0.w, dot(m1.xyz, p) + m1.w, dot(m2.xyz, p) + m2.w);
if (RowB > -0.5 && abs(Look) + abs(Nod) > 0.004)
{
    // the head turns to whoever is worth looking at
    float turn = Flag > 0.5 ? 1.0 : smoothstep(NeckAt.z - 1.5, NeckAt.z + 6.0, p.z);
    if (turn > 0.001)
    {
        uint tw, th;
        Bones.GetDimensions(tw, th);
        float2 inv = 1.0 / float2(tw, th);
        float v = (clamp(RowB, 0.0, th - 1.0) + 0.5) * inv.y, x = NeckAt.w * 3.0 + 0.5;
        float4 n0 = Texture2DSampleLevel(Bones, BonesSampler, float2(x * inv.x, v), 0);
        float4 n1 = Texture2DSampleLevel(Bones, BonesSampler, float2((x + 1.0) * inv.x, v), 0);
        float4 n2 = Texture2DSampleLevel(Bones, BonesSampler, float2((x + 2.0) * inv.x, v), 0);
        float3 pivot = float3(dot(n0.xyz, NeckAt.xyz) + n0.w, dot(n1.xyz, NeckAt.xyz) + n1.w, dot(n2.xyz, NeckAt.xyz) + n2.w);
        float sy, cy, sx, cx;
        sincos(Look * turn, sy, cy);
        sincos(Nod * turn, sx, cx);
        float3x3 lift = float3x3(1, 0, 0, 0, cx, -sx, 0, sx, cx);
        float3x3 round = float3x3(cy, -sy, 0, sy, cy, 0, 0, 0, 1);
        float3x3 way = mul(round, lift);
        at = pivot + mul(way, at - pivot);
        ONormal = mul(way, ONormal);
        OTangent = mul(way, OTangent);
    }
}
return at - P;
"""

DYE = r"""
// Dyed, not painted: the folds and prints of the texture stay, and in the folds a dye is deeper.
float3 s = Col / 0.8;
float l = clamp(dot(s, 1.0 / 3.0), 0.05, 1.0);
float sum = M.r + M.g + M.b + M.a;
if (Vary.x > 0.5)
{
    static const float3 top[12] = { float3(0.60, 0.030, 0.022), float3(0.86, 0.17, 0.012), float3(0.90, 0.52, 0.020), float3(0.055, 0.30, 0.060), float3(0.014, 0.23, 0.24), float3(0.020, 0.13, 0.46),
                                    float3(0.022, 0.036, 0.16), float3(0.20, 0.050, 0.34), float3(0.80, 0.10, 0.25), float3(0.78, 0.74, 0.66), float3(0.16, 0.45, 0.62), float3(0.36, 0.11, 0.045) };
    A = top[(uint)(frac(Rnd * 37.13) * 11.99)];
}
if (Vary.y > 0.5)
{
    static const float3 low[8] = { float3(0.030, 0.085, 0.24), float3(0.016, 0.040, 0.12), float3(0.085, 0.17, 0.33), float3(0.42, 0.30, 0.17), float3(0.045, 0.048, 0.055), float3(0.16, 0.16, 0.15), float3(0.10, 0.12, 0.050), float3(0.26, 0.11, 0.050) };
    B = low[(uint)(frac(Rnd * 91.7) * 7.99)];
}
float3 dye = (M.r * A + M.g * B + M.b * C + M.a * D) / max(sum, 0.0001);
float skin = saturate(M.r * Skin.x + M.a * Skin.w) * step(Orm.b, 0.9);
// Cloth in this sun washes out: a little deeper and fuller, and the folds shade themselves.
dye = lerp(max(lerp(dot(dye, float3(0.30, 0.59, 0.11)).xxx, dye, 1.14), 0.0) * 0.84, dye * float3(0.86, 0.76, 0.73), skin);
float3 c = lerp(Col, pow(max(dye, 0.0001), 1.0 + 0.28 * (1.0 - l)) * s, saturate(sum));
c *= lerp(0.50, 1.0, saturate(Orm.r * 1.05)) * lerp(1.0, lerp(0.86, 1.04, l), 1.0 - skin);
c *= Shade > 0.01 ? Shade : 1.0;
float soak = saturate(Wet) * saturate(Orm.g * 1.4 - 0.2);
ORough = lerp(Orm.g, 0.16, saturate(Wet) * 0.75);
c *= lerp(1.0, 0.66, soak);
// The statue on the square is of gold from head to foot, and its eyes and folds are only light and dark.
if (Gild > 0.5)
{
    ORough = 0.24 + 0.22 * Orm.g;
    c = float3(0.95, 0.60, 0.17) * (0.34 + 0.62 * saturate(l * 1.1)) * lerp(0.45, 1.0, Orm.r);
}
return c;
"""

STRANDS = r"""
// Hairs on a card: dark at the root, lighter where the sun gets at them, every bunch a little different.
float3 root = pow(max(Dye, 0.0001), 1.10) * 0.55;
float3 tip = Dye * float3(1.42, 1.22, 1.05) + 0.008;
float t = saturate(UV.y * 0.9 + (Rnd - 0.5) * 0.25);
float3 c = lerp(root, tip, t) * (0.34 + 0.80 * Tex.g) * (0.70 + 0.34 * Tex.b) * (0.84 + 0.34 * Rnd);
c *= Shade > 0.01 ? Shade : 1.0;
ORough = lerp(0.40 + 0.10 * Rnd, 0.22, saturate(Wet));
float d = frac(52.9829189 * frac(dot(Parameters.SvPosition.xy + 5.588238 * float(View.StateFrameIndexMod8), float2(0.06711056, 0.00583715))));
OMask = (Tex.r - (Tuck > 0.35 ? 1.0 : 0.0)) + (d - 0.5) * 0.55;
return c * lerp(1.0, 0.45, saturate(Wet));
"""

# what a surface is, from what it is made of: 1 skin, 2 cloth, 0 the rest
KIND = r"""
float3 r = float3(M.r * Skin.x + M.a * Skin.w, 0.0, 0.0);
float cast = Gild > 0.5 ? 0.0 : 1.0;
float skin = saturate(r.x) * step(0.05, 1.0 - Orm.b) * cast;
float cloth = saturate((Orm.g - 0.70) / 0.12) * (1.0 - skin) * step(Orm.b, 0.3) * cast;
OSkin = skin;
OCloth = cloth;
OSub = lerp(Col * 1.15 + 0.015, float3(0.24, 0.060, 0.040) * saturate(Col.r * 1.35), skin);
return skin > 0.5 ? 1.0 : (cloth > 0.3 && Wet < 0.5 ? 2.0 : 0.0);
"""

NORMAL = r"""
float3 n = normalize(N);
float3 t = normalize(T - n * dot(T, n));
float side = dot(cross(Parameters.TangentToWorld[2], Parameters.TangentToWorld[0]), Parameters.TangentToWorld[1]) < 0.0 ? -1.0 : 1.0;
float3 b = cross(n, t) * side;
return normalize(t * Map.x + b * Map.y + n * Map.z);
"""


class Graph:
    def __init__(self, name, **props):
        path = f"{DEST}/Materials/{name}"
        self.mat = load(path)
        if self.mat is None:
            self.mat = tools.create_asset(name, f"{DEST}/Materials", u.Material, u.MaterialFactoryNew())
        else:
            ed.delete_all_material_expressions(self.mat)
        self.y = 0
        put(self.mat, **props)

    def node(self, kind, **props):
        e = ed.create_material_expression(self.mat, getattr(u, "MaterialExpression" + kind), -900 + 300 * (self.y % 3), self.y * 60)
        self.y += 1
        for k, v in props.items():
            e.set_editor_property(k, v)
        return e

    def link(self, a, b, pin="", out=""):
        pins = pin if isinstance(pin, tuple) else (pin,)
        if not any(ed.connect_material_expressions(a, out, b, p) for p in pins):
            raise RuntimeError(f"{a.get_name()}.{out} does not fit {b.get_name()}.{pin}")
        return b

    # the shading model and the extra numbers of cloth and hair only go through one node with all of them
    PINS = {"MP_BASE_COLOR": "BaseColor", "MP_METALLIC": "Metallic", "MP_SPECULAR": "Specular", "MP_ROUGHNESS": "Roughness", "MP_NORMAL": "Normal", "MP_WORLD_POSITION_OFFSET": "WorldPositionOffset", "MP_OPACITY": "Opacity",
            "MP_OPACITY_MASK": "OpacityMask", "MP_SUBSURFACE_COLOR": "SubsurfaceColor", "MP_AMBIENT_OCCLUSION": "AmbientOcclusion", "MP_EMISSIVE_COLOR": "EmissiveColor"}

    def bundle(self):
        self.all = self.node("MakeMaterialAttributes")
        put(self.mat, use_material_attributes=True)

    def out(self, a, prop, pin=""):
        if getattr(self, "all", None):
            to = prop if isinstance(prop, str) else self.PINS[next(k for k in self.PINS if getattr(MP, k) == prop)]
            self.link(a, self.all, to, pin)
        elif not ed.connect_material_property(a, pin, prop):
            raise RuntimeError(f"{a.get_name()}.{pin} does not fit {prop}")

    def custom(self, code, name, kind, inputs, outputs=()):
        e = self.node("Custom", code=code, output_type=kind, description=name)
        pins = []
        for i in inputs:
            p = u.CustomInput()
            p.set_editor_property("input_name", i[0])
            pins.append(p)
        e.set_editor_property("inputs", pins)
        extra = []
        for n, t in outputs:
            o = u.CustomOutput()
            o.set_editor_property("output_name", n)
            o.set_editor_property("output_type", t)
            extra.append(o)
        if extra:
            e.set_editor_property("additional_outputs", extra)
        for i in inputs:
            self.link(i[1], e, i[0], i[2] if len(i) > 2 else "")
        return e

    def number(self, name, v):
        return self.node("ScalarParameter", parameter_name=name, default_value=v)

    def colour(self, name, c):
        return self.node("VectorParameter", parameter_name=name, default_value=u.LinearColor(*c, 1.0))

    def picture(self, name, tex, sampler):
        return self.node("TextureSampleParameter2D", parameter_name=name, texture=tex, sampler_type=sampler)

    def turn(self, src, a, b, out=""):
        """A direction from one space to another."""
        S, T = u.MaterialVectorCoordTransformSource, u.MaterialVectorCoordTransform
        pick = lambda E, names: next(getattr(E, n) for n in names if hasattr(E, n))  # noqa: E731
        own_s, own_t = ("TRANSFORMSOURCE_INSTANCE", "TRANSFORMSOURCE_PARTICLE_WORLD"), ("TRANSFORM_INSTANCE", "TRANSFORM_PARTICLE_WORLD")
        e = self.node("Transform", transform_source_type=pick(S, own_s if a == "own" else ("TRANSFORMSOURCE_WORLD",)), transform_type=pick(T, own_t if b == "own" else ("TRANSFORM_WORLD",)))
        return self.link(src, e, "", out)

    def data(self, i, default=0.0):
        return self.node("PerInstanceCustomData", data_index=i, const_default_value=default)

    def moved(self, bones):
        """World position offset; returns the normal and the tangent as they are now, in the pixels."""
        def row(now, before):
            s = self.node("PreviousFrameSwitch")
            self.link(self.data(now), s, ("Current Frame", "CurrentFrame"))
            self.link(self.data(before), s, ("Previous Frame", "PreviousFrame"))
            return s
        uv = lambda i: self.node("TextureCoordinate", coordinate_index=i)  # noqa: E731
        flag = self.node("ComponentMask", r=True, g=False, b=False, a=False)
        self.link(uv(3), flag)
        tex = self.node("TextureObjectParameter", parameter_name="Bones", texture=bones, sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        v = self.custom(BONES, "HeroBones", F3, [("P", self.node("PreSkinnedPosition")), ("N", self.node("PreSkinnedNormal")), ("T", self.turn(self.node("VertexTangentWS"), "world", "own")), ("UV1", uv(1)), ("UV2", uv(2)), ("Flag", flag),
                                                 ("RowA", row(2, 3)), ("RowB", row(4, 5)), ("Blend", self.data(6)), ("Hide", self.number("HideHair", 0.0)), ("HeadBone", self.number("HeadBone", float(man["head_bone"]))), ("Bones", tex), ("Look", self.data(7)), ("Nod", self.data(8)),
                                                 ("NeckAt", self.node("VectorParameter", parameter_name="NeckAt", default_value=u.LinearColor(0.0, 0.0, 90.0, 4.0)), "RGBA")],
                        [("ONormal", F3), ("OTangent", F3), ("OTuck", F1)])
        self.out(self.turn(v, "own", "world"), MP.MP_WORLD_POSITION_OFFSET)
        pix = []
        for o in ("ONormal", "OTangent"):
            i = self.node("VertexInterpolator")
            self.link(self.turn(v, "own", "world", o), i)
            pix.append(i)
        self.bones = v
        return pix

    def done(self, mark):
        if getattr(self, "all", None) and not ed.connect_material_property(self.all, "", MP.MP_MATERIAL_ATTRIBUTES):
            raise RuntimeError(self.mat.get_name() + ": the bundle does not fit")
        ed.layout_material_expressions(self.mat)
        ed.recompile_material(self.mat)
        bad = [str(e) for e in (ed.get_material_errors(self.mat) if hasattr(ed, "get_material_errors") else [])]
        if bad:
            raise RuntimeError(f"{self.mat.get_name()}: {bad[:4]}")
        keep(self.mat, mark)
        u.log("HERO material " + self.mat.get_path_name())
        return self.mat


def masters(first):
    """first: the textures of one part; a master wants something of the right sort in every place."""
    S = u.MaterialSamplerType
    mark = "recipe" + RECIPE + str(man["head_bone"])
    both = dict(tangent_space_normal=False, used_with_instanced_static_meshes=True)
    solid, glass, hair = (load(f"{DEST}/Materials/M_Hero" + x) for x in ("", "Glass", "Hair"))
    if not fresh(solid, mark + " gild"):
        SM = u.MaterialShadingModel
        g = Graph("M_Hero", shading_model=SM.MSM_FROM_MATERIAL_EXPRESSION, **both)
        g.bundle()
        n, t = g.moved(first["Bones"])
        col, orm, nrm, reg = (g.picture("Colour", first["Colour"], S.SAMPLERTYPE_COLOR), g.picture("Surface", first["Surface"], S.SAMPLERTYPE_MASKS), g.picture("Normal", first["Normal"], S.SAMPLERTYPE_NORMAL),
                              g.picture("Regions", first["Regions"], S.SAMPLERTYPE_LINEAR_COLOR))
        tints = [(k, g.colour("Tint" + k, (0.5, 0.5, 0.5))) for k in "ABCD"]
        skin = g.node("VectorParameter", parameter_name="SkinIs", default_value=u.LinearColor(1.0, 0.0, 0.0, 0.0))
        gild = g.number("Gild", 0.0)
        c = g.custom(DYE, "HeroDye", F3, [("Col", col, "RGB"), ("M", reg, "RGBA"), ("Orm", orm, "RGB"), *tints, ("Shade", g.data(1, 1.0)), ("Wet", g.number("Wet", 0.0)), ("Rnd", g.data(0)),
                                          ("Vary", g.node("VectorParameter", parameter_name="Vary", default_value=u.LinearColor(0.0, 0.0, 0.0, 0.0)), "RGBA"), ("Skin", skin, "RGBA"), ("Gild", gild)], [("ORough", F1)])
        g.out(c, MP.MP_BASE_COLOR)
        g.out(c, MP.MP_ROUGHNESS, "ORough")
        g.out(g.custom("return Gild > 0.5 ? 0.92 : Orm.b;", "HeroMetal", F1, [("Orm", orm, "RGB"), ("Gild", gild)]), MP.MP_METALLIC)
        g.out(orm, MP.MP_AMBIENT_OCCLUSION, "R")
        g.out(g.custom(NORMAL, "HeroNormal", F3, [("N", n), ("T", t), ("Map", nrm, "RGB")]), MP.MP_NORMAL)
        # skin lets light in, cloth has a soft bloom at its edge, the rest is as it was
        k = g.custom(KIND, "HeroKind", F1, [("Col", c), ("M", reg, "RGBA"), ("Orm", orm, "RGB"), ("Skin", skin, "RGBA"), ("Wet", g.number("Wet", 0.0)), ("Gild", gild)], [("OSkin", F1), ("OCloth", F1), ("OSub", F3)])
        three = [g.node("ShadingModel", shading_model=x) for x in (SM.MSM_DEFAULT_LIT, SM.MSM_PREINTEGRATED_SKIN, SM.MSM_CLOTH)]
        far = g.node("If", const_b=1.5)
        g.link(k, far, "A")
        g.link(three[2], far, ("A > B", "AGreaterThanB"))
        near = g.node("If", const_b=0.5)
        g.link(k, near, "A")
        g.link(three[1], near, ("A > B", "AGreaterThanB"))
        g.link(three[0], near, ("A == B", "AEqualsB"))
        g.link(three[0], near, ("A < B", "ALessThanB"))
        g.link(near, far, ("A == B", "AEqualsB"))
        g.link(near, far, ("A < B", "ALessThanB"))
        g.out(far, "ShadingModel")
        g.out(k, MP.MP_SUBSURFACE_COLOR, "OSub")
        g.out(g.custom("return S * Amount;", "HeroSoft", F1, [("S", k, "OSkin"), ("Amount", g.number("SkinSoft", 0.55))]), MP.MP_OPACITY)
        g.out(g.custom("return S * Amount;", "HeroFuzz", F1, [("S", k, "OCloth"), ("Amount", g.number("Fuzz", 0.22))]), "ClearCoat")
        solid = g.done(mark + " gild")          # its own mark: the statue of gold came later, and nothing that hangs on RECIPE has to be made again for it
    if not fresh(hair, mark):
        g = Graph("M_HeroHair", blend_mode=u.BlendMode.BLEND_MASKED, two_sided=True, shading_model=u.MaterialShadingModel.MSM_HAIR, opacity_mask_clip_value=0.5, **both)
        g.bundle()
        n, t = g.moved(first["Bones"])
        tuck = g.node("VertexInterpolator")
        g.link(g.bones, tuck, "", "OTuck")
        tex = g.picture("Strands", first["Strands"], S.SAMPLERTYPE_LINEAR_COLOR)
        rnd = g.node("ComponentMask", r=False, g=True, b=False, a=False)
        g.link(g.node("TextureCoordinate", coordinate_index=3), rnd)
        c = g.custom(STRANDS, "HeroStrands", F3, [("Tex", tex, "RGB"), ("Dye", g.colour("TintB", (0.2, 0.1, 0.05))), ("UV", g.node("TextureCoordinate", coordinate_index=0)), ("Rnd", rnd), ("Tuck", tuck), ("Shade", g.data(1, 1.0)), ("Wet", g.number("Wet", 0.0))],
                     [("ORough", F1), ("OMask", F1)])
        g.out(c, MP.MP_BASE_COLOR)
        g.out(c, MP.MP_ROUGHNESS, "ORough")
        g.out(c, MP.MP_OPACITY_MASK, "OMask")
        g.out(g.number("HairSpecular", 0.35), MP.MP_SPECULAR)
        g.out(g.number("Scatter", 0.35), MP.MP_METALLIC)
        g.out(g.number("Backlit", 0.6), "ClearCoat")
        g.out(g.custom("return normalize(T + N * 0.0001 + N * (Rnd - 0.5) * 0.16);", "HeroStrandWay", F3, [("N", n), ("T", t), ("Rnd", rnd)]), MP.MP_NORMAL)
        hair = g.done(mark)
    if not fresh(glass, mark):
        L = u.TranslucencyLightingMode
        g = Graph("M_HeroGlass", blend_mode=u.BlendMode.BLEND_TRANSLUCENT, translucency_lighting_mode=getattr(L, "TLM_SURFACE_PER_PIXEL_LIGHTING", None) or L.TLM_SURFACE, **both)
        n, t = g.moved(first["Bones"])
        unit = g.custom("return normalize(N + T * 0.0001);", "HeroGlassNormal", F3, [("N", n), ("T", t)])
        g.out(g.colour("GlassTint", (0.50, 0.66, 0.74)), MP.MP_BASE_COLOR)
        g.out(g.number("GlassRough", 0.05), MP.MP_ROUGHNESS)
        g.out(g.number("GlassSpecular", 0.9), MP.MP_SPECULAR)
        g.out(unit, MP.MP_NORMAL)
        g.out(g.custom("float f = 1.0 - saturate(dot(N, V));\nreturn lerp(O, 0.65, f * f * f);", "HeroGlassOpacity", F1, [("N", unit), ("V", g.node("CameraVectorWS")), ("O", g.number("Opacity", 0.10))]), MP.MP_OPACITY)
        glass = g.done(mark)
    bel = load(f"{DEST}/Materials/M_HeroBel")
    if not fresh(bel, mark):
        # A soap bubble (IslandArtiest): hardly there in the middle, the sky in its skin, and at the edge the colours of a thin film that run round it.
        L = u.TranslucencyLightingMode
        g = Graph("M_HeroBel", blend_mode=u.BlendMode.BLEND_TRANSLUCENT, translucency_lighting_mode=getattr(L, "TLM_SURFACE_PER_PIXEL_LIGHTING", None) or L.TLM_SURFACE)
        n = g.node("VertexNormalWS")
        f = g.custom("return 1.0 - saturate(abs(dot(normalize(N), V)));", "BelEdge", F1, [("N", n), ("V", g.node("CameraVectorWS"))])
        film = g.custom("float3 n = normalize(N);\nfloat w = F * 1.9 + 0.30 * sin(n.z * 5.0 + T * 0.9 + n.x * 3.0) + 0.16 * sin(n.y * 7.0 - T * 0.6);\nreturn 0.52 + 0.48 * cos(6.2832 * (w + float3(0.0, 0.33, 0.67)));", "BelFilm", F3,
                        [("N", n), ("F", f), ("T", g.node("Time"))])
        g.out(film, MP.MP_BASE_COLOR)
        g.out(g.number("Rough", 0.03), MP.MP_ROUGHNESS)
        g.out(g.number("Shine", 1.0), MP.MP_SPECULAR)
        g.out(n, MP.MP_NORMAL)
        g.out(g.custom("return lerp(0.055, 0.74, F * F * F);", "BelThere", F1, [("F", f)]), MP.MP_OPACITY)
        g.done(mark)
    return solid, glass, hair


def instance(parent, name, pics, tints=None, numbers=None, skin=None, vectors=None):
    path = f"{DEST}/Materials/{name}"
    mi = load(path)
    mark = json.dumps([sorted((k, t.get_path_name()) for k, t in pics.items()), tints, numbers, skin, vectors, RECIPE])
    if fresh(mi, mark):
        return mi
    if mi is None:
        mi = tools.create_asset(name, f"{DEST}/Materials", u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    else:
        ed.clear_all_material_instance_parameters(mi)
    ed.set_material_instance_parent(mi, parent)
    for k, t in pics.items():
        ed.set_material_instance_texture_parameter_value(mi, k, t)
    for k, c in zip("ABCD", tints or []):          # (a name the parent does not have is passed over)
        lin = [x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4 for x in c]
        ed.set_material_instance_vector_parameter_value(mi, "Tint" + k, u.LinearColor(*lin, 1.0))
    for k, v in (numbers or {}).items():
        ed.set_material_instance_scalar_parameter_value(mi, k, v)
    for k, v in (vectors or {}).items():
        ed.set_material_instance_vector_parameter_value(mi, k, u.LinearColor(*v))
    if skin:
        ed.set_material_instance_vector_parameter_value(mi, "SkinIs", u.LinearColor(*skin))
    ed.update_material_instance(mi)
    keep(mi, mark)
    return mi


# ================================================================ meshes
SCREEN = (1.0, 0.28, 0.10)       # a lower level when the figure is this small on the screen (a person: about 9 and 25 metres away)


def settle(mesh, level):
    b = meshes.get_lod_build_settings(mesh, level)
    put(b, generate_lightmap_u_vs=False, use_full_precision_u_vs=True, recompute_normals=False, recompute_tangents=False, remove_degenerates=False, distance_field_resolution_scale=0.0)
    meshes.set_lod_build_settings(mesh, level, b)


def mesh_from(file, name):
    """A .glb as a mesh of that name, without the materials that come with it."""
    into = f"{DEST}/_in/{name}"
    if lib.does_directory_exist(into):
        lib.delete_directory(into)
    got = [a for a in bring(file, into) if isinstance(a, u.StaticMesh)]
    if not got:
        raise RuntimeError("no mesh in " + str(file))
    return got[0], into


def slots_of(mesh):
    return [str(s.get_editor_property("material_slot_name")) for s in mesh.get_editor_property("static_materials")]


def wear(mesh, own):
    for k, s in enumerate(slots_of(mesh)):
        mesh.set_material(k, own.get(next((w for w in ("glass", "strand") if w in s.lower()), ""), own[""]))


def part(p, solid, glass, hair):
    i, f = p["id"], p.get("file", p["id"])
    files = [ART / (f + ".glb")] + [ART / x for x in p["lods"]]
    pics = {"Colour": texture(f + "_col.jpg", f"T_{i}_C", "colour"), "Surface": texture(f + "_orm.jpg", f"T_{i}_S", "surface"), "Normal": texture(f + "_nrm.png", f"T_{i}_N", "normal"),
            "Regions": texture(f + "_mask.png", f"T_{i}_R", "regions"), "Bones": texture(p["bones"] + "_bones.exr", f"T_{p['bones']}_bones", "bones")}
    kind = i.split("_")[0]
    more = {"NeckAt": (*p["neck"], float(man["neck_bone"]))} if p.get("neck") else {}
    vary = {"Vary": (*p["vary"], 0.0, 0.0)} if p.get("vary") and any(p["vary"]) else {}
    skin = {"head": (1, 0, 0, 0), "outfit": (0, 0, 0, 1), "town": (0, 0, 0, 1), "char": (0, 0, 0, 1), "blokhead": (1, 0, 0, 0), "blokheadh": (1, 0, 0, 0), "blokoutfit": (0, 0, 0, 1)}.get(kind, (0, 0, 0, 0))
    own = {"": instance(solid, "MI_" + i, pics, p["tints"], skin=skin, vectors=dict(more, **vary))}
    if p["glass"]:
        own["glass"] = instance(glass, f"MI_{i}_Glass", {"Bones": pics["Bones"]}, vectors=more)
    if p.get("strands"):
        dye = p["tints"] if not p.get("hairtint") else [p["hairtint"]] * 2
        own["strand"] = instance(hair, f"MI_{i}_Hair", {"Bones": pics["Bones"], "Strands": texture("hair_strands.png", "T_hair_strands", "strands")}, dye, vectors=more)
    path = f"{DEST}/Meshes/SM_{i}"
    mark = stamp(*files) + json.dumps([p["low"], p["high"], MESHRECIPE])
    mesh = load(path)
    if fresh(mesh, mark):
        count["kept"] += 1
        return
    src, into = mesh_from(files[0], i)
    if mesh is not None:
        lib.delete_asset(path)
    if not lib.rename_asset(src.get_path_name().split(".")[0], path):
        raise RuntimeError("cannot name " + path)
    mesh = u.load_asset(path)
    n = mesh.get_editor_property("nanite_settings")
    if n.get_editor_property("enabled"):                   # Nanite would make new points that carry no bones
        n.set_editor_property("enabled", False)
        mesh.set_editor_property("nanite_settings", n)
    settle(mesh, 0)
    wear(mesh, own)
    used = 1
    for k, f in enumerate(files[1:], 1):
        low, where = mesh_from(f, f"{i}_{k}")
        wear(low, own)                                     # the same materials: then the levels share the slots, and a tint holds at every distance
        if meshes.set_lod_from_static_mesh(mesh, k, low, 0, True) == k:
            settle(mesh, k)
            used = k + 1
        else:
            u.log_warning(f"HERO {i}: level {k} was not taken")
        lib.delete_directory(where)
    if used > 1:
        meshes.set_lod_screen_sizes(mesh, list(SCREEN[:used]))
    meshes.remove_collisions(mesh)
    slots = slots_of(mesh)
    if len(slots) != len(own):
        raise RuntimeError(f"{len(slots)} material slots for {len(own)} materials: {slots}")
    # the bounds must hold every pose, or a swimming child is culled while it is still in the picture
    box = mesh.get_bounding_box()
    lo, hi = p["low"], p["high"]
    put(mesh, negative_bounds_extension=u.Vector(*[max(a - b, 0.0) for a, b in zip((box.min.x, box.min.y, box.min.z), lo)]), positive_bounds_extension=u.Vector(*[max(b - a, 0.0) for a, b in zip((box.max.x, box.max.y, box.max.z), hi)]))
    lib.delete_directory(into)
    count["meshes"] += 1
    keep(mesh, mark)
    sets, exact = meshes.get_num_uv_channels(mesh, 0), meshes.get_lod_build_settings(mesh, 0).get_editor_property("use_full_precision_u_vs")
    if sets < 4 or not exact:
        raise RuntimeError(f"the bones did not come through: {sets} uv sets, full precision {exact}")
    u.log(f"HERO mesh {i}: {[mesh.get_num_triangles(k) for k in range(mesh.get_num_lods())]} triangles, shown from {list(SCREEN[:used])} of the screen, slots {slots}, box {[round(v, 1) for v in (box.min.x, box.min.y, box.min.z, box.max.x, box.max.y, box.max.z)]}")


def main():
    for d in ("Textures", "Materials", "Meshes"):
        lib.make_directory(f"{DEST}/{d}")
    todo = [p for p in man["parts"] if not ONLY or p["id"] in ONLY or p["id"].split("_")[0] in ONLY]
    f = next(p for p in man["parts"] if p["id"] == "head_short")
    first = {"Colour": texture(f["id"] + "_col.jpg", f"T_{f['id']}_C", "colour"), "Surface": texture(f["id"] + "_orm.jpg", f"T_{f['id']}_S", "surface"), "Normal": texture(f["id"] + "_nrm.png", f"T_{f['id']}_N", "normal"),
             "Regions": texture(f["id"] + "_mask.png", f"T_{f['id']}_R", "regions"), "Strands": texture("hair_strands.png", "T_hair_strands", "strands"), "Bones": texture("hero_bones.exr", "T_hero_bones", "bones")}
    solid, glass, hair = masters(first)
    bad = []
    for p in todo:
        try:
            part(p, solid, glass, hair)
        except Exception as e:  # noqa: BLE001
            bad.append(p["id"])
            u.log_error(f"HERO {p['id']}: {e}")
    if lib.does_directory_exist(f"{DEST}/_in"):
        lib.delete_directory(f"{DEST}/_in")
    if bad:
        raise RuntimeError(f"HERO parts that failed: {bad}")
    u.log(f"EILAND_HERO_READY {len(todo)} parts, {count['textures']} textures and {count['meshes']} meshes brought in, {count['kept']} kept")


main()
