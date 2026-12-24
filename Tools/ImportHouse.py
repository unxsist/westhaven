"""Import his house (Art/House, made by Tools/house/build.py) into /Game/House.
Runs inside the Unreal editor:
  UnrealEditor-Cmd.exe Eiland.uproject -run=pythonscript -script=<...>/Tools/ImportHouse.py -nullrhi -unattended -nop4 -nosplash -stdout
A texture or mesh is imported again when its file changes; materials when RECIPE or Art/House/materials.json change.
Needs /Game/Island/MPC_Sky (Surfaces.py): its dial Night lights the lamps, the screens and the stars on his ceiling.
The slot names Screen and Aquarium stay, so the game can put another picture on his television (parameter Picture).
Log lines: HOUSE_TEXTURE, HOUSE_MATERIAL, HOUSE_MESH, HOUSE_READY; anything wrong says HOUSE_FAILED and raises at the end."""
import hashlib
import json
from pathlib import Path
import sys
import unreal as u

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "Tools"))
import Sneeuw                                                  # noqa: E402  the snow that lies on it
source = root / "Art" / "House"
dest = "/Game/House"
assets = u.AssetToolsHelpers.get_asset_tools()
lib = u.EditorAssetLibrary
ed = u.MaterialEditingLibrary
MP = u.MaterialProperty
content = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())) / "House"
RECIPE = "3"                                                  # raise this to build all materials again
TABLE = json.loads((source / "materials.json").read_text(encoding="utf8"))
STATS = json.loads((source / "manifest.json").read_text(encoding="utf8"))
USED = sorted({s for v in STATS.values() for s in v["slots"]})                  # the table also holds slots no mesh uses (any more)
SEE = {k for k, v in TABLE.items() if v["kind"] in ("glass", "water")}       # Nanite cannot draw these
problems = []

lib.make_directory(dest)
content.mkdir(parents=True, exist_ok=True)
sky = lib.load_asset("/Game/Island/MPC_Sky")
if not sky:
    raise RuntimeError("HOUSE_FAILED /Game/Island/MPC_Sky is missing: run GenerateAssets.py first")


def digest(*parts):
    h = hashlib.sha1()
    for p in parts:
        h.update(p.read_bytes() if isinstance(p, Path) else str(p).encode())
    return h.hexdigest()


marks_file = content / "ImportHouse.json"
marks = json.loads(marks_file.read_text()) if marks_file.exists() else {}


def fresh(name, mark):
    return marks.get(name) == mark and lib.does_asset_exist(dest + "/" + name)


def keep(name, mark):
    marks[name] = mark
    marks_file.write_text(json.dumps(marks, indent=0, sort_keys=True))


def settings(item, **props):
    for k, v in props.items():
        try:
            item.set_editor_property(k, v)
        except Exception as problem:
            u.log_warning("HOUSE_SETTING %s %s: %s" % (item, k, problem))


# ---------------------------------------------------------------- textures
def bring(file, options=None):
    task = u.AssetImportTask()
    for k, v in dict(filename=str(file), destination_path=dest, automated=True, replace_existing=True, save=True).items():
        task.set_editor_property(k, v)
    if options:
        task.set_editor_property("options", options)
    assets.import_asset_tasks([task])
    paths = task.get_editor_property("imported_object_paths")
    if not paths:
        raise RuntimeError("Unable to import " + str(file))
    return lib.load_asset(paths[0])


def wanted():
    """The textures that a slot really uses, with what they are for."""
    use = {}
    for spec in (TABLE[s] for s in USED if s in TABLE):
        kind = spec["kind"]
        if kind == "pbr":
            for end in ("C", "N", "ORM"):
                use["T_%s_%s" % (spec["tex"], end)] = end
        elif kind in ("pic", "aquarium"):
            use["T_" + spec["tex"]] = "C"
        elif kind == "prop":
            for key, what in (("c", "CA" if spec.get("alpha") and not spec.get("a") else "C"), ("n", "N"), ("orm", "ORM"), ("a", "ORM")):
                if spec.get(key):
                    use[spec[key]] = what
            use.setdefault("T_Flat_N", "N"); use.setdefault("T_Flat_ORM", "ORM")
    return use


def textures():
    for name, what in sorted(wanted().items()):
        file = next((source / "Textures" / (name + e) for e in (".jpg", ".png") if (source / "Textures" / (name + e)).exists()), None)
        if not file:
            problems.append("texture %s is missing" % name)
            continue
        mark = digest("1", what, file)
        if fresh(name, mark):
            continue
        item = bring(file)
        if what == "N":
            settings(item, srgb=False, compression_settings=u.TextureCompressionSettings.TC_NORMALMAP)
        elif what == "ORM":
            settings(item, srgb=False, compression_settings=u.TextureCompressionSettings.TC_MASKS)
        elif what == "CA":                                    # leaves stay full in the distance
            settings(item, do_scale_mips_for_alpha_coverage=True, alpha_coverage_thresholds=u.Vector4(0, 0, 0, .4))
        elif name in ("T_Pics", "T_Screen", "T_Aquarium", "T_RoadRug"):
            settings(item, compression_settings=u.TextureCompressionSettings.TC_BC7)
        lib.save_loaded_asset(item, False)
        keep(name, mark)
        u.log("HOUSE_TEXTURE " + name)
    # The pictures on the buttons (plaatjes.py): drawn by the screen itself, no material asks for them.
    name, file = "T_House_Plaatjes", source / "Textures/T_House_Plaatjes.png"
    if file.exists() and not fresh(name, digest("1", "UI", file)):
        item = bring(file)
        settings(item, compression_settings=u.TextureCompressionSettings.TC_BC7, lod_group=u.TextureGroup.TEXTUREGROUP_UI, never_stream=True)
        lib.save_loaded_asset(item, False)
        keep(name, digest("1", "UI", file))
        u.log("HOUSE_TEXTURE " + name)


# --------------------------------------------------------------- materials
TILE = "return float2(UV.x/Size, 1.-(1.-UV.y)/Size);"         # UV0 is in metres; keep the joints where the kit put them
BUMP = "return normalize(float3(N.xy*Strength, N.z));"
# The colour on the corners is stored as it looks on a screen: back to light.
LIGHT = "float3 c=V.rgb; return lerp(c/12.92, pow((c+.055)/1.055, 2.4), step(.04045, c));"
WAVES = """float2 p=P.xy*.01; float2 g=0;
g+=float2(1.,.3)*cos(dot(p,float2(1.,.3))*7.1+T*2.1)*.5;
g+=float2(-.5,1.)*cos(dot(p,float2(-.5,1.))*9.7+T*2.7)*.4;
g+=float2(.8,-.9)*cos(dot(p,float2(.8,-.9))*15.3-T*3.4)*.25;
g+=float2(.2,1.)*cos(dot(p,float2(.2,1.))*23.-T*4.2)*.15;
return normalize(float3(-g*.07,1.));"""
# Each fish swims its own flat ring (Tools/house/furniture.py, fish): M is the middle of the ring and R its phase and radius, in metres.
SWIM = """float2 m=float2(M.x,1.-M.y); float a0=R.x, r=1.-R.y, f=.3;
float a=a0+T*.34/max(r,.4)*(.8+.4*frac(a0*3.7));
float2 c0=m+r*float2(cos(a0),f*sin(a0)), c1=m+r*float2(cos(a),f*sin(a));
float h0=atan2(f*cos(a0),-sin(a0)), h1=atan2(f*cos(a),-sin(a));
float2 d=P.xy*.01-c0; float2 b=float2(d.x*cos(h0)+d.y*sin(h0), -d.x*sin(h0)+d.y*cos(h0));
b.y+=sin(T*9.+a0*5.+b.x*9.)*(.012+.10*saturate(.02-b.x));
float2 q=c1+float2(b.x*cos(h1)-b.y*sin(h1), b.x*sin(h1)+b.y*cos(h1));
return float3(q*100.-P.xy, sin(T*.5+a0*2.)*4.);"""


class Graph:
    """Small helper around one material."""

    def __init__(self, mat):
        self.mat, self.y = mat, 0

    def node(self, kind, **props):
        item = ed.create_material_expression(self.mat, getattr(u, "MaterialExpression" + kind), -700, self.y)
        self.y += 140
        for k, v in props.items():
            item.set_editor_property(k, v)
        return item

    def wire(self, a, b, slot):
        a, pin = a if isinstance(a, tuple) else (a, "")
        if not ed.connect_material_expressions(a, pin, b, slot):
            raise RuntimeError("input " + slot)

    def out(self, a, prop):
        a, pin = a if isinstance(a, tuple) else (a, "")
        if not ed.connect_material_property(a, pin, prop):
            raise RuntimeError("property " + str(prop))

    def two(self, kind, a, b, **props):
        item = self.node(kind, **props)
        self.wire(a, item, "A")
        self.wire(b, item, "B")
        return item

    def times(self, a, *rest):
        for b in rest:
            a = self.two("Multiply", a, b)
        return a

    def value(self, v):
        return self.node("Constant", r=float(v))

    def number(self, name, v):
        return self.node("ScalarParameter", parameter_name=name, default_value=float(v))

    def mix(self, a, b, t):
        item = self.two("LinearInterpolate", a, b)
        self.wire(t, item, "Alpha")
        return item

    def code(self, text, wide, **inputs):
        item = self.node("Custom", code=text, output_type={1: u.CustomMaterialOutputType.CMOT_FLOAT1, 2: u.CustomMaterialOutputType.CMOT_FLOAT2, 3: u.CustomMaterialOutputType.CMOT_FLOAT3}[wide])
        pins = []
        for name in inputs:
            p = u.CustomInput()
            p.set_editor_property("input_name", name)
            pins.append(p)
        item.set_editor_property("inputs", pins)
        for name, a in inputs.items():
            self.wire(a, item, name)
        return item

    def night(self):
        return self.node("CollectionParameter", collection=sky, parameter_name="Night")

    def lit(self):
        """How bright something that gives light is now."""
        return self.mix(self.number("Day", 1), self.number("Dark", 5), self.night())

    def picture(self, name, texture, what="C", uv=None):
        item = self.node("TextureSampleParameter2D", parameter_name=name, texture=lib.load_asset(dest + "/" + texture))
        item.set_editor_property("sampler_type", {"C": u.MaterialSamplerType.SAMPLERTYPE_COLOR, "N": u.MaterialSamplerType.SAMPLERTYPE_NORMAL,
                                                  "ORM": u.MaterialSamplerType.SAMPLERTYPE_MASKS}[what])
        # One shared sampler: the slots of a big room together would run out of them.
        item.set_editor_property("sampler_source", u.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
        if uv:
            self.wire(uv, item, "Coordinates" if "Coordinates" in [str(n) for n in ed.get_material_expression_input_names(item)] else "UVs")
        return item

    def tint(self):
        return self.code(LIGHT, 3, V=(self.node("VertexColor"), ""))

    def snow(self):
        return Sneeuw.cap(self.node, self.wire, sky)

    def white(self, a, cap):
        return self.code(Sneeuw.WHITE, 3, C=a, Cap=cap)

    def dull(self, a, cap):
        return self.code(Sneeuw.DULL, 1, R=a, Cap=cap)

    def plain(self, a, cap):
        return self.code(Sneeuw.PLAIN, 1, M=a, Cap=cap)

    def metres(self):
        return self.code(TILE, 2, UV=self.node("TextureCoordinate"), Size=self.number("Size", 1))


def pbr(g):
    uv = g.metres()
    c, n, m = g.picture("Map", "T_Plaster_C", "C", uv), g.picture("Bump", "T_Plaster_N", "N", uv), g.picture("Packed", "T_Plaster_ORM", "ORM", uv)
    far = g.picture("Map", "T_Plaster_C", "C", g.times(uv, g.value(.137)))        # the same picture very large, so that nothing looks tiled
    spread = g.code("return 1.+(X-.5)*2.*Macro;", 1, X=(far, "G"), Macro=g.number("Macro", .1))
    cap = g.snow()
    g.out(g.white(g.times((c, "RGB"), g.tint(), g.value(2.), spread), cap), MP.MP_BASE_COLOR)
    g.out(g.code(BUMP, 3, N=(n, "RGB"), Strength=g.number("Relief", 1)), MP.MP_NORMAL)
    g.out((m, "R"), MP.MP_AMBIENT_OCCLUSION)
    g.out(g.dull(g.code("return saturate(R*Rough+Offset);", 1, R=(m, "G"), Rough=g.number("Rough", 1), Offset=g.number("Offset", 0)), cap), MP.MP_ROUGHNESS)
    g.out(g.plain(g.number("Metal", 0), cap), MP.MP_METALLIC)


def flat(g):
    cap = g.snow()
    g.out(g.white(g.tint(), cap), MP.MP_BASE_COLOR)
    g.out(g.dull(g.number("Rough", .5), cap), MP.MP_ROUGHNESS)
    g.out(g.plain(g.number("Metal", 0), cap), MP.MP_METALLIC)


def gloss(g):
    flat(g)                                                   # clear coat 1 and its roughness .1 are the engine's own defaults
    for name, v in (("MP_CUSTOM_DATA0", 1.), ("MP_CUSTOM_DATA1", .06)):
        if hasattr(MP, name):
            g.out(g.value(v), getattr(MP, name))


def glow(g):
    c = g.tint()
    g.out(g.times(c, g.value(.6)), MP.MP_BASE_COLOR)
    g.out(g.value(.35), MP.MP_ROUGHNESS)
    g.out(g.times(c, g.lit()), MP.MP_EMISSIVE_COLOR)


def pic(g):
    d = g.picture("Picture", "T_Pics")
    b = g.times((d, "RGB"), g.tint())
    g.out(b, MP.MP_BASE_COLOR)
    g.out(g.number("Rough", .5), MP.MP_ROUGHNESS)
    g.out(g.times(b, g.lit()), MP.MP_EMISSIVE_COLOR)


def aquarium(g):
    # The far wall of the tank: the painted reef, breathing a little, with light that plays over it.
    uv, t = g.node("TextureCoordinate"), g.node("Time")
    move = g.code("return UV+float2(sin(UV.y*14.+T*.9),cos(UV.x*11.+T*.7))*.0035;", 2, UV=uv, T=t)
    d = g.picture("Picture", "T_Aquarium", "C", move)
    play = g.code("""float2 p=UV*float2(26.,11.); float v=0;
v+=sin(p.x+T*.8+sin(p.y*1.3+T*.6)*1.4); v+=sin(p.y*1.7-T*.7+sin(p.x*.9-T*.5)*1.6); v+=sin((p.x+p.y)*.8+T*.9);
return .86+.34*pow(saturate(1.-abs(v)*.55),3.)*(1.-UV.y*.6);""", 1, UV=uv, T=t)
    b = g.times((d, "RGB"), g.tint())
    g.out(b, MP.MP_BASE_COLOR)
    g.out(g.value(.4), MP.MP_ROUGHNESS)
    g.out(g.times(b, play, g.lit()), MP.MP_EMISSIVE_COLOR)


def fish(g):
    c = g.tint()
    g.out(c, MP.MP_BASE_COLOR)
    g.out(g.value(.35), MP.MP_ROUGHNESS)
    g.out(g.times(c, g.value(.45)), MP.MP_EMISSIVE_COLOR)     # they swim in lit water
    to = g.node("TransformPosition", transform_source_type=u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD, transform_type=u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
    g.wire(g.node("WorldPosition", world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS), to, "")
    step = g.code(SWIM, 3, P=to, M=g.node("TextureCoordinate", coordinate_index=1), R=g.node("TextureCoordinate", coordinate_index=2), T=g.node("Time"))
    back = g.node("Transform", transform_source_type=u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL, transform_type=u.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    g.wire(step, back, "")
    g.out(back, MP.MP_WORLD_POSITION_OFFSET)


def glass(g):
    """A thin pane, the same from both sides: clear head-on, sky in it along its length. The rooms behind it are only there when he is near
    (Piece::inside, 150 m); from the other side of the bay the panes themselves turn dark by day and warm by night, so the house is never hollow."""
    c = g.node("VectorParameter", parameter_name="Tint", default_value=u.LinearColor(.55, .66, .68, 1))
    far = g.code("return saturate((D-9000.)/5000.)*Far;", 1, D=g.node("PixelDepth"), Far=g.number("Far", 0))
    g.out(g.times(g.mix(c, g.node("Constant3Vector", constant=u.LinearColor(.035, .05, .06, 1)), far), g.number("Body", .25)), MP.MP_BASE_COLOR)
    g.out(g.value(.04), MP.MP_ROUGHNESS)
    g.out(g.value(1), MP.MP_SPECULAR)
    rim = g.node("Fresnel", exponent=4.0, base_reflect_fraction=.0)
    near = g.mix(g.number("Opacity", .16), g.number("Rim", .72), rim)
    g.out(g.mix(near, g.value(.86), far), MP.MP_OPACITY)
    warm = g.times(g.node("Constant3Vector", constant=u.LinearColor(1., .62, .30, 1)), far, g.night(), g.value(1.5))
    g.out(g.two("Add", warm, g.times(c, g.number("Shine", 0))), MP.MP_EMISSIVE_COLOR)


def water(g):
    n = g.code(WAVES, 3, P=g.node("WorldPosition"), T=g.node("Time"))
    g.out(n, MP.MP_NORMAL)
    g.out(g.node("Constant3Vector", constant=u.LinearColor(.02, .16, .20, 1)), MP.MP_BASE_COLOR)
    g.out(g.value(.06), MP.MP_ROUGHNESS)
    g.out(g.value(.9), MP.MP_SPECULAR)
    rim = g.node("Fresnel", exponent=3.0, base_reflect_fraction=.0)
    g.out(g.mix(g.value(.42), g.value(.9), rim), MP.MP_OPACITY)
    g.out(g.times(g.node("Constant3Vector", constant=u.LinearColor(.05, .45, .6, 1)), g.night(), g.value(.5)), MP.MP_EMISSIVE_COLOR)


def leaf(g):
    c = g.tint()
    g.out(g.white(c, g.snow()), MP.MP_BASE_COLOR)
    g.out(g.value(.55), MP.MP_ROUGHNESS)
    g.out(g.value(.35), MP.MP_SPECULAR)
    g.out(g.times(c, g.value(.6)), MP.MP_SUBSURFACE_COLOR)


def prop(g, plant=False):
    d, n, m = g.picture("Map", "T_Plaster_C"), g.picture("Bump", "T_Plaster_N", "N"), g.picture("Packed", "T_Plaster_ORM", "ORM")
    b = g.times((d, "RGB"), g.tint())
    g.out(g.white(b, g.snow()), MP.MP_BASE_COLOR)
    g.out((n, "RGB"), MP.MP_NORMAL)
    g.out((m, "R"), MP.MP_AMBIENT_OCCLUSION)
    g.out((m, "G"), MP.MP_ROUGHNESS)
    if plant:
        g.out(g.times(b, g.value(.7)), MP.MP_SUBSURFACE_COLOR)
        g.out((d, "A"), MP.MP_OPACITY_MASK)
    else:
        g.out((m, "B"), MP.MP_METALLIC)


SEEN, MASKED = u.BlendMode.BLEND_TRANSLUCENT, u.BlendMode.BLEND_MASKED
try:
    PANE = u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING
except AttributeError:
    PANE = u.TranslucencyLightingMode.TLM_SURFACE
FOLIAGE = u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE
MASTERS = {
    "pbr": ("M_HousePbr", pbr, {}),
    "flat": ("M_HouseFlat", flat, {}),
    "gloss": ("M_HouseGloss", gloss, dict(shading_model=u.MaterialShadingModel.MSM_CLEAR_COAT)),
    "lak": ("M_HouseLak", gloss, dict(shading_model=u.MaterialShadingModel.MSM_CLEAR_COAT, two_sided=True)),               # toys: thin sheets, seen from inside through every slit
    "glow": ("M_HouseGlow", glow, {}),
    "pic": ("M_HousePicture", pic, {}),
    "aquarium": ("M_HouseAquarium", aquarium, {}),
    "fish": ("M_HouseFish", fish, dict(two_sided=True)),
    "glass": ("M_HouseGlass", glass, dict(blend_mode=SEEN, translucency_lighting_mode=PANE, two_sided=True)),
    "water": ("M_HouseWater", water, dict(blend_mode=SEEN, translucency_lighting_mode=PANE, tangent_space_normal=False)),
    "leaf": ("M_HouseLeaf", leaf, dict(shading_model=FOLIAGE, two_sided=True)),
    "prop": ("M_HouseProp", prop, {}),
    "plant": ("M_HousePlant", lambda g: prop(g, True), dict(shading_model=FOLIAGE, two_sided=True, blend_mode=MASKED, opacity_mask_clip_value=.4)),
}


def master(kind):
    name, build, props = MASTERS[kind]
    mark = digest(RECIPE, name, Sneeuw.CAP if kind in ("pbr", "flat", "gloss", "lak", "leaf", "prop", "plant") else "")
    path = dest + "/" + name
    if fresh(name, mark):
        return lib.load_asset(path)
    if lib.does_asset_exist(path):
        mat = lib.load_asset(path)
        ed.delete_all_material_expressions(mat)
    else:
        mat = assets.create_asset(name, dest, u.Material, u.MaterialFactoryNew())
    for k, v in props.items():
        mat.set_editor_property(k, v)
    if props.get("blend_mode") != SEEN:
        mat.set_editor_property("used_with_nanite", True)
    ed.set_base_material_usage(mat, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)          # balloons, pancakes, plates: drawn many at a time, else they turn grey
    build(Graph(mat))
    ed.recompile_material(mat)
    if not lib.save_loaded_asset(mat, False):
        raise RuntimeError(path)
    keep(name, mark)
    u.log("HOUSE_MATERIAL " + name)
    return mat


def materials():
    made = {}
    for slot in USED:
        if slot not in TABLE:
            problems.append("slot %s is not in materials.json" % slot)
            continue
        spec = TABLE[slot]
        kind = spec["kind"]
        if kind == "flat" and spec.get("coat"):
            kind = "lak" if spec.get("two") else "gloss"
        if kind == "prop" and spec.get("alpha"):
            kind = "plant"
        parent = master(kind)
        name = "MI_House_" + slot
        path = dest + "/" + name
        item = lib.load_asset(path) if lib.does_asset_exist(path) else \
            assets.create_asset(name, dest, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
        made[slot] = item
        mark = digest(RECIPE, json.dumps(spec, sort_keys=True))
        if marks.get(name) == mark:
            continue
        ed.set_material_instance_parent(item, parent)
        scalars, maps = {}, {}
        if kind == "pbr":
            scalars = dict(Size=spec["size"], Rough=spec["rough"][0], Offset=spec["rough"][1], Relief=spec["normal"], Metal=spec["metal"], Macro=spec["macro"])
            maps = dict(Map="T_%s_C" % spec["tex"], Bump="T_%s_N" % spec["tex"], Packed="T_%s_ORM" % spec["tex"])
        elif kind in ("flat", "gloss", "lak"):
            scalars = dict(Rough=spec["rough"], Metal=spec["metal"])
        elif kind == "glow":
            scalars = dict(Day=spec["day"], Dark=spec["dark"])
        elif kind == "pic":
            scalars = dict(Day=spec["day"], Dark=spec["dark"], Rough=spec["rough"])
            maps = dict(Picture="T_" + spec["tex"])
        elif kind == "aquarium":
            scalars = dict(Day=spec["day"], Dark=spec["dark"])
        elif kind == "glass":
            thin = spec["opacity"] < .2
            scalars = dict(Opacity=spec["opacity"], Rim=.72 if thin else .95, Body=.25 if thin else 1., Far=1. if slot == "Glass" else 0., Shine=spec.get("shine", 0))
            ed.set_material_instance_vector_parameter_value(item, "Tint", u.LinearColor(*spec["tint"], 1))
        elif kind in ("prop", "plant"):
            maps = dict(Map=spec["c"], Bump=spec.get("n") or "T_Flat_N", Packed=spec.get("orm") or "T_Flat_ORM")      # flat, roughness .5
        for k, v in scalars.items():
            ed.set_material_instance_scalar_parameter_value(item, k, float(v))
        for k, v in maps.items():
            if v:
                ed.set_material_instance_texture_parameter_value(item, k, lib.load_asset(v if v.startswith("/") else dest + "/" + v))
        ed.update_material_instance(item)
        lib.save_loaded_asset(item, False)
        keep(name, mark)
    u.log("HOUSE_MATERIAL %d slots" % len(made))
    return made


# ------------------------------------------------------------------ meshes
def import_mesh(file, scale):
    opts = u.FbxImportUI()
    for k, v in dict(import_mesh=True, import_as_skeletal=False, import_materials=False, import_textures=False, automated_import_should_detect_type=False,
                     mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH).items():
        opts.set_editor_property(k, v)
    data = opts.get_editor_property("static_mesh_import_data")
    for k, v in dict(combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False, import_uniform_scale=scale,
                     normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,
                     vertex_color_import_option=u.VertexColorImportOption.REPLACE).items():
        data.set_editor_property(k, v)
    return bring(file, opts)


def off(model, want):
    """Largest difference in centimetres between the box of the model and that of the plan (metres, the game's own axes)."""
    b = model.get_bounding_box()
    got = (b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z)
    return max(abs(g - 100. * w) for g, w in zip(got, want))


def meshes(made):
    count = nanite = tris = 0
    for mesh in sorted(STATS):
        info = STATS[mesh]
        file = source / (mesh + ".fbx")
        if not file.exists():
            problems.append("%s is missing" % file)
            continue
        mark = digest("2", file)
        path, stale = dest + "/" + mesh, False
        old = lib.load_asset(path) if lib.does_asset_exist(path) else None
        if old:
            stale = not {str(e.material_slot_name) for e in old.get_editor_property("static_materials")} <= set(info["slots"])
        if fresh(mesh, mark) and not stale:
            count += 1
            continue
        if stale:                                              # importing over it would keep the slots the model no longer has: start clean
            old = None
            if not lib.delete_asset(path):
                problems.append("%s could not be replaced" % path)
                continue
        model = import_mesh(file, 1.0)
        if off(model, info["box"]) > 2.:                       # the exporter's units can differ: correct the scale once
            b, want = model.get_bounding_box(), info["box"]
            span, real = max(b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z), max(want[i + 3] - want[i] for i in range(3)) * 100.
            model = import_mesh(file, real / span)
        miss = off(model, info["box"])
        if miss > 2.:
            problems.append("%s lies %.0f cm from where the plan wants it" % (mesh, miss))
        slots = [str(e.material_slot_name) for e in model.get_editor_property("static_materials")]
        for i, slot in enumerate(slots):
            if slot in made:
                model.set_material(i, made[slot])
            else:
                problems.append("%s has an unknown slot %s" % (mesh, slot))
        solid = not any(s in SEE or s == "Fish" for s in slots)
        n = model.get_editor_property("nanite_settings")
        n.set_editor_property("enabled", solid)
        if solid:
            for k, v in (("fallback_target", getattr(u.NaniteFallbackTarget, "PERCENT_TRIANGLES", None)), ("fallback_percent_triangles", .12 if info["tris"] > 20000 else .5)):
                if v is not None:
                    settings(n, **{k: v})
        model.set_editor_property("nanite_settings", n)
        body = model.get_editor_property("body_setup")
        if body:                                               # the plan has the collision, not the model
            settings(body, collision_trace_flag=u.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX)
        if mesh == "SM_Fish":                                  # they swim outside the box of the model
            settings(model, positive_bounds_extension=u.Vector(130, 60, 20), negative_bounds_extension=u.Vector(130, 60, 20))
        lib.save_loaded_asset(model, False)
        keep(mesh, mark)
        count += 1
        nanite += solid
        tris += info["tris"]
        u.log("HOUSE_MESH %s %d slots, %d tris, nanite %d, off by %.1f cm" % (mesh, len(slots), model.get_num_triangles(0), model.get_num_nanite_triangles() if solid else 0, miss))
    return count


textures()
count = meshes(materials())
for p in problems:
    u.log_error("HOUSE_FAILED " + p)
if problems:
    raise RuntimeError("HOUSE_FAILED %d problems" % len(problems))
u.log("HOUSE_READY %d" % count)
