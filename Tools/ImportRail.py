"""The railway: its surfaces, materials and models (Art/Rail, made by Tools/rail/build.py) in /Game/Rail. The models come in through ImportKit.py.
Runs after ImportShip.py, Surfaces.py, StadArt.py and PlekArt.py: stations and bridges wear the stone, slate, plaster and windows of those.
M_RailVast wears every solid thing that moves or is made for the railway: a photographed surface on the model's own coordinates times the
colour on its corners, dust where the alpha of that colour is low, rain and snow on top. A train tells by its own numbers (custom primitive data):
0 Trein: 1 for a thing with a roof (nothing gets wet or white below 3.3 m), 1 Licht: how bright the lamps inside burn, 2 Half: half its length in metres.
Log lines: RAIL_TEXTURE, RAIL_MATERIAL, RAIL_MESH, RAIL_READY; anything wrong says RAIL_FAILED and raises."""
import hashlib
import inspect
import json
import sys
from pathlib import Path
import unreal as u
sys.path.insert(0, str(Path(__file__).resolve().parent))
import ImportKit

ROOT = Path(__file__).resolve().parents[1]
DEST, SKINS, SHIP, STAD, PLEK = "/Game/Rail", "/Game/Island/Skins", "/Game/Ship/T_Ship", "/Game/Island/Stad", "/Game/Plek"
lib, ed, MP = u.EditorAssetLibrary, u.MaterialEditingLibrary, u.MaterialProperty
tools = u.AssetToolsHelpers.get_asset_tools()
OUT = {1: u.CustomMaterialOutputType.CMOT_FLOAT1, 2: u.CustomMaterialOutputType.CMOT_FLOAT2, 3: u.CustomMaterialOutputType.CMOT_FLOAT3}
SKY = lib.load_asset("/Game/Island/MPC_Sky")
content = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())) / "Rail"
lib.make_directory(DEST)
content.mkdir(parents=True, exist_ok=True)
marks_file = content / "RailArt.json"
marks = json.loads(marks_file.read_text()) if marks_file.exists() else {}
mat = None


def digest(*parts):
    h = hashlib.sha1()
    for p in parts:
        h.update(p.read_bytes() if isinstance(p, Path) else str(p).encode())
    return h.hexdigest()


def fresh(name, mark):
    return marks.get(name) == mark and lib.does_asset_exist(DEST + "/" + name)


def keep(name, mark):
    marks[name] = mark
    marks_file.write_text(json.dumps(marks, indent=0, sort_keys=True))


for f in sorted((ROOT / "Art" / "Rail" / "Tex").glob("T_Rail*.jpg")):
    mark = digest(f)
    if fresh(f.stem, mark):
        continue
    task = u.AssetImportTask()
    for k, v in dict(filename=str(f), destination_path=DEST, automated=True, replace_existing=True, save=False).items():
        task.set_editor_property(k, v)
    tools.import_asset_tasks([task])
    item = lib.load_asset(DEST + "/" + f.stem)
    if not item:
        raise RuntimeError("RAIL_FAILED import " + str(f))
    if f.stem.endswith("_N") or f.stem.endswith("_M"):
        item.set_editor_property("srgb", False)
        item.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_NORMALMAP if f.stem.endswith("_N") else u.TextureCompressionSettings.TC_MASKS)
    lib.save_loaded_asset(item, False)
    keep(f.stem, mark)
    u.log("RAIL_TEXTURE " + f.stem)


# --------------------------------------------------------------- materials
def node(kind, **props):
    n = ed.create_material_expression(mat, getattr(u, "MaterialExpression" + kind), -600, 0)
    for k, v in props.items():
        n.set_editor_property(k, v)
    return n


def link(a, b, slot):
    a, pin = a if isinstance(a, tuple) else (a, "")
    if not ed.connect_material_expressions(a, pin, b, slot):
        raise RuntimeError("RAIL_FAILED %s: input %s" % (mat.get_name(), slot))


def prop(a, slot):
    a, pin = a if isinstance(a, tuple) else (a, "")
    if not ed.connect_material_property(a, pin, slot):
        raise RuntimeError("RAIL_FAILED %s: property %s" % (mat.get_name(), slot))


def code(text, inputs, width=3, extra=None):
    n = node("Custom", code=text, output_type=OUT[width])
    entries = []
    for name in inputs:
        e = u.CustomInput()
        e.set_editor_property("input_name", name)
        entries.append(e)
    n.set_editor_property("inputs", entries)
    if extra:
        more = []
        for name, size in extra.items():
            o = u.CustomOutput()
            o.set_editor_property("output_name", name)
            o.set_editor_property("output_type", OUT[size])
            more.append(o)
        n.set_editor_property("additional_outputs", more)
    for name, source in inputs.items():
        link(source, n, name)
    return n


def number(name, value):
    return node("ScalarParameter", parameter_name=name, default_value=value)


def told(name, index):
    """A number that the game gives each thing itself; zero when it does not."""
    return node("ScalarParameter", parameter_name=name, default_value=0., use_custom_primitive_data=True, primitive_data_index=index)


def colour(name, r, g, b):
    return node("VectorParameter", parameter_name=name, default_value=u.LinearColor(r, g, b, 1))


# Where snow always lies, as a picture of the whole world (Tools/gevel/sneeuwgrens.cpp): the one of the towns when it is there, else the copy that came along.
SNOW = next(f for f in (ROOT / "Art/Stad/Tex/T_StadSneeuwgrens.png", ROOT / "Art/Rail/Tex/T_RailSneeuwgrens.png") if f.exists())
if not fresh("T_RailSneeuwgrens", digest(SNOW)):
    task = u.AssetImportTask()
    for k, v in dict(filename=str(SNOW), destination_path=DEST, destination_name="T_RailSneeuwgrens", automated=True, replace_existing=True, save=False).items():
        task.set_editor_property(k, v)
    tools.import_asset_tasks([task])
    item = lib.load_asset(DEST + "/T_RailSneeuwgrens")
    if not item:
        raise RuntimeError("RAIL_FAILED import " + str(SNOW))
    for k, v in dict(srgb=False, compression_settings=u.TextureCompressionSettings.TC_GRAYSCALE, mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS, address_x=u.TextureAddress.TA_CLAMP, address_y=u.TextureAddress.TA_CLAMP).items():
        item.set_editor_property(k, v)
    lib.save_loaded_asset(item, False)
    keep("T_RailSneeuwgrens", digest(SNOW))
    u.log("RAIL_TEXTURE T_RailSneeuwgrens")


def dial(name):
    return node("CollectionParameter", collection=SKY, parameter_name=name)


def frost():
    """Snow here: what fell from the sky, and what always lies in the snow country and high up (IslandSim's Snowline, as a picture)."""
    line = node("TextureObject", texture=lib.load_asset(DEST + "/T_RailSneeuwgrens"), sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_GRAYSCALE)
    return code("""float line_=Line.SampleLevel(LineSampler,(WP.xy*.01+float2(6400,4900))/float2(12800,9800),0).r*900.-100.;
return max(Fallen,smoothstep(0.,1.,(WP.z*.01-line_)/62.));""", {"WP": node("WorldPosition"), "Line": line, "Fallen": dial("Snow")}, 1)


def local():
    """The place in the thing itself, in centimetres."""
    n = node("TransformPosition", transform_source_type=u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD, transform_type=u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
    link(node("WorldPosition"), n, "")
    return n


def facing():
    n = node("Transform", transform_source_type=u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD, transform_type=u.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
    link(node("VertexNormalWS"), n, "")
    return n


def texture(path, coords=None, parameter=None):
    tex = lib.load_asset(path)
    if not tex:
        raise RuntimeError("RAIL_FAILED missing " + path)
    n = node("TextureSampleParameter2D" if parameter else "TextureSample", texture=tex)
    if parameter:
        n.set_editor_property("parameter_name", parameter)
    n.set_editor_property("sampler_source", u.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    mode = tex.get_editor_property("compression_settings")
    n.set_editor_property("sampler_type", u.MaterialSamplerType.SAMPLERTYPE_NORMAL if mode == u.TextureCompressionSettings.TC_NORMALMAP else
                          u.MaterialSamplerType.SAMPLERTYPE_MASKS if mode == u.TextureCompressionSettings.TC_MASKS else
                          u.MaterialSamplerType.SAMPLERTYPE_COLOR if tex.get_editor_property("srgb") else u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    if coords:
        link(coords, n, "UVs" if "UVs" in [str(x) for x in ed.get_material_expression_input_names(n)] else "Coordinates")
    return n


def solid():
    """See the top of this file."""
    uv, up, vc, here = node("TextureCoordinate"), node("VertexNormalWS"), node("VertexColor"), local()
    d, n, m = texture(SHIP + "Paint_D", uv, "Map"), texture(SHIP + "Paint_N", uv, "Bump"), texture(SHIP + "Paint_M", uv, "Packed")
    fine = texture("/Game/Island/Scenery/aerial_rocks_02_Diffuse", code("float3 a=abs(N); float2 p=a.z>.62?L.xy:a.x>a.y?L.yz:L.xz; return p/240.;", {"L": here, "N": facing()}, 2))
    s = code("""
float3 even=D*Inv; float lum=dot(even,float3(.33,.34,.33));
float3 c=pow(max(C,0.),2.2)*Tint*lerp(1.,lerp(even,lum.xxx,Grey),Pattern);
float wild=saturate(Fine.g*2.1-.45), z=L.z*.01, open=lerp(1.,smoothstep(3.22,3.34,z),saturate(Trein));
float dirt=saturate(1.-A)*saturate(.45+1.1*wild)*Dust;
c=lerp(c,float3(.150,.112,.074)*lerp(.8,1.25,wild),saturate(dirt*.85));
float cap=saturate(Snow*1.3-.1+(wild-.5)*.3)*smoothstep(.42,.80,N.z)*open*Cap, wet=Wet*saturate(N.z+.35)*open*(1.-cap);
Rough=lerp(lerp(lerp(saturate(Gloss*lerp(1.,M.g/max(Mid,.05),.65)),.9,dirt*.8),.62,cap),.13,wet*.7);
Metal=Shine*(1.-cap)*(1.-dirt*.8);
c=lerp(c*lerp(1.,lerp(.66,1.,max(Shine,1.-Gloss)),wet),float3(.86,.90,.97),cap);
// the lamps inside a carriage: every surface that looks into the room, brighter near the ceiling
float in_=saturate(Trein)*smoothstep(1.06,1.16,z)*smoothstep(3.42,3.30,z)*step(abs(L.x)*.01,Half)*max(step(abs(L.y)*.01,1.335),step(NL.y*sign(L.y),-.05));
Glow=c*(in_*Licht*float3(1.,.80,.54)*lerp(.62,1.35,saturate((z-1.05)/2.2))*(1.-.55*Shine)+lerp(Day,Dark,Night));
return c;""", {"D": (d, "RGB"), "M": (m, "RGB"), "C": (vc, ""), "A": (vc, "A"), "Fine": (fine, "RGB"), "N": up, "NL": facing(), "L": here, "Inv": colour("Inv", 1.107, 1.107, 1.128), "Tint": colour("Tint", 1., 1., 1.),
                 "Grey": number("Grey", 0.), "Pattern": number("Pattern", 1.), "Gloss": number("Rough", .5), "Mid": number("Mid", .36), "Shine": number("Metal", 0.), "Dust": number("Dust", 1.), "Cap": number("Cap", 1.),
                 "Day": number("Day", 0.), "Dark": number("Dark", 0.), "Trein": told("Trein", 0), "Licht": told("Licht", 1), "Half": told("Half", 2),
                 "Wet": dial("Wet"), "Snow": frost(), "Night": dial("Night")}, 3, {"Rough": 1, "Metal": 1, "Glow": 3})
    prop((s, "return"), MP.MP_BASE_COLOR)
    prop((s, "Rough"), MP.MP_ROUGHNESS)
    prop((s, "Metal"), MP.MP_METALLIC)
    prop((s, "Glow"), MP.MP_EMISSIVE_COLOR)
    prop((m, "R"), MP.MP_AMBIENT_OCCLUSION)
    prop(code("return normalize(float3(N.xy*Deep,N.z));", {"N": (n, "RGB"), "Deep": number("Deep", 1.)}), MP.MP_NORMAL)


def shine():
    """Lamps that always burn: soft by day, never so bright at night that they lose their colour."""
    vc = node("VertexColor")
    prop((vc, ""), MP.MP_BASE_COLOR)
    prop(code("return pow(max(C,0.),2.2)*lerp(Day,Dark,Night);", {"C": (vc, ""), "Day": number("Day", 2.2), "Dark": number("Dark", 4.5), "Night": dial("Night")}), MP.MP_EMISSIVE_COLOR)
    prop(node("Constant", r=.4), MP.MP_ROUGHNESS)


def fire():
    """Burning coal and flames: the light creeps through it. Vuur (custom primitive data 3): how much more it burns just now."""
    vc, wp = node("VertexColor"), node("WorldPosition")
    here = local()
    prop(code("return pow(max(C,0.),2.2)*.2;", {"C": (vc, "")}), MP.MP_BASE_COLOR)
    prop(code("""float3 q=L*.055; float n=sin(q.x*1.7+T*3.1+2.*sin(q.y*1.3-T*2.2))*sin(q.y*2.1+T*2.6+1.6*sin(q.z*1.9+T*3.7))*.5+.5;
return pow(max(C,0.),2.2)*lerp(float3(1.,.45,.2),float3(1.,1.,.8),n)*(1.2+4.8*n*n)*(1.+2.2*Vuur);""", {"C": (vc, ""), "L": here, "T": node("Time"), "Vuur": told("Vuur", 3)}), MP.MP_EMISSIVE_COLOR)
    prop(node("Constant", r=.9), MP.MP_ROUGHNESS)


def pane():
    """A window you look through; it mirrors the sky at a slant."""
    vc = node("VertexColor")
    prop(code("return C*C*.05;", {"C": (vc, "")}), MP.MP_BASE_COLOR)
    prop(node("Constant", r=.03), MP.MP_ROUGHNESS)
    prop(node("Constant", r=1.), MP.MP_SPECULAR)
    prop(code("return lerp(.05,.50,saturate(F));", {"F": node("Fresnel", exponent=4., base_reflect_fraction=.0)}, 1), MP.MP_OPACITY)


def roof():
    """The big panes of a glass station: they mirror the light of the sky and the sun without asking every lamp and mirror in the neighbourhood, because
    at 3440 x 1440 they fill half the picture, two or three behind one another."""
    vc, sees = node("VertexColor"), node("Fresnel", exponent=4., base_reflect_fraction=.0)
    prop(code("""float up=saturate(R.z*.5+.5); float3 sky=Air*lerp(.35,1.15,up)*lerp(float3(1.,1.,1.),float3(.86,.95,1.12),up);
float hit=saturate(dot(normalize(R),normalize(To))); return min(sky*lerp(.9,1.,saturate(C))+Sun*(pow(hit,900.)*.9+pow(hit,60.)*.004),60000.);""",
              {"R": node("ReflectionVectorWS"), "Air": node("SkyAtmosphereDistantLightScatteredLuminance"), "To": node("SkyAtmosphereLightDirection", light_index=0),
               "Sun": node("SkyAtmosphereLightIlluminance", light_index=0), "C": (vc, "")}), MP.MP_EMISSIVE_COLOR)
    prop(code("return lerp(.05,.50,saturate(F));", {"F": sees}, 1), MP.MP_OPACITY)


HELP = digest(*[inspect.getsource(f) for f in (node, code, told, frost, local, facing, texture)])
try:
    LIT = u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING
except AttributeError:
    LIT = u.TranslucencyLightingMode.TLM_SURFACE
for name, build, props in (("M_RailVast", solid, {}), ("MI_schijn", shine, {}), ("MI_vuur", fire, {}), ("MI_glas", pane, dict(blend_mode=u.BlendMode.BLEND_TRANSLUCENT, translucency_lighting_mode=LIT, two_sided=True)),
                           ("MI_glasdak", roof, dict(blend_mode=u.BlendMode.BLEND_TRANSLUCENT, shading_model=u.MaterialShadingModel.MSM_UNLIT, two_sided=True))):
    mark = digest(HELP, inspect.getsource(build), sorted((k, str(v)) for k, v in props.items()))
    if fresh(name, mark):
        continue
    if lib.does_asset_exist(DEST + "/" + name):
        mat = lib.load_asset(DEST + "/" + name)
        ed.delete_all_material_expressions(mat)
    else:
        mat = tools.create_asset(name, DEST, u.Material, u.MaterialFactoryNew())
    for k, v in props.items():
        mat.set_editor_property(k, v)
    mat.set_editor_property("used_with_instanced_static_meshes", True)
    if not props:
        mat.set_editor_property("used_with_nanite", True)
    build()
    ed.recompile_material(mat)
    if not lib.save_loaded_asset(mat, False):
        raise RuntimeError("RAIL_FAILED " + name)
    keep(name, mark)
    u.log("RAIL_MATERIAL " + name)


def instance(slot, parent, scalars, maps, vectors):
    name = "MI_" + slot
    mark = digest(parent, sorted(scalars.items()), sorted(maps.items()), sorted(vectors.items()))
    if fresh(name, mark):
        return
    item = lib.load_asset(DEST + "/" + name) if lib.does_asset_exist(DEST + "/" + name) else tools.create_asset(name, DEST, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    ed.set_material_instance_parent(item, lib.load_asset(parent))
    for k, v in scalars.items():
        ed.set_material_instance_scalar_parameter_value(item, k, float(v))
    for k, v in maps.items():
        tex = lib.load_asset(v)
        if not tex:
            raise RuntimeError("RAIL_FAILED missing " + v)
        ed.set_material_instance_texture_parameter_value(item, k, tex)
    for k, v in vectors.items():
        ed.set_material_instance_vector_parameter_value(item, k, u.LinearColor(*v, 1))
    ed.update_material_instance(item)
    lib.save_loaded_asset(item, False)
    keep(name, mark)
    u.log("RAIL_MATERIAL " + name)


OWN = ["schijn", "vuur", "glas"]


def wear(slot, sheet, mean, mid, tint=(1., 1., 1.), **scalars):
    """mean: the average colour of the photograph, so that the colour on the model stays what it was; mid: its average roughness."""
    base = sheet if sheet.startswith("/") else SHIP + sheet
    instance(slot, DEST + "/M_RailVast", dict(scalars, Mid=mid), {"Map": base + "_D", "Bump": base + "_N", "Packed": base + "_M"}, {"Inv": tuple(1. / max(v, .02) for v in mean), "Tint": tint})
    OWN.append(slot)


P, S, WD, TK = (.903, .903, .887), (.602, .602, .616), (.341, .212, .108), (.284, .168, .089)
wear("lak", "Paint", P, .358, Rough=.21, Deep=.35)
wear("messing", "Steel", S, .241, (.89, .55, .16), Rough=.20, Metal=1., Pattern=.25, Deep=.3, Dust=.6)
wear("chroom", "Steel", S, .241, (.80, .82, .84), Rough=.15, Metal=1., Pattern=.25, Deep=.25, Dust=.7)
wear("ijzer", "Paint", P, .358, Rough=.46, Pattern=1., Deep=.9)
wear("hout", "Wood", WD, .382, Rough=.27, Grey=.35, Deep=.5, Cap=.0)
wear("plankhout", "Teak", TK, .628, Rough=.66, Grey=.8, Pattern=.55, Deep=.7)
wear("kool", "Rock", (.315, .230, .153), .816, (.75, .76, .80), Rough=.42, Grey=1., Deep=1.)
wear("ballast", DEST + "/T_RailGrind", (.0812, .0802, .0756), .78, Rough=.92, Grey=.3, Deep=1.2)
wear("spoorstaal", "Steel", S, .241, Rough=.36, Metal=.9, Grey=1., Pattern=.6, Dust=.9)
wear("biels", "Bark", (.336, .294, .246), .70, Rough=.86, Grey=.6, Pattern=.8)
wear("beton", "Concrete", (.246, .229, .184), .737, Rough=.82, Grey=.7, Pattern=.8)
wear("tegel", "Paving", (.566, .538, .500), .94, Rough=.72, Grey=.7, Pattern=.7, Deep=.8)
wear("stof", "Fabric", (.712, .712, .712), .85, Rough=.9, Cap=.6)
wear("zand", "Concrete", (.246, .229, .184), .737, Rough=.95, Grey=.6, Pattern=.6, Deep=1.6)
wear("sneeuw", "Paint", P, .358, (.93, .96, 1.02), Rough=.62, Pattern=.3, Deep=.6, Day=.06)
wear("gras", "Turf", (.276, .293, .236), .82, Rough=.92, Grey=.4, Pattern=.9)
wear("bord", "Paint", P, .358, Rough=.40, Deep=.2, Day=.05, Dark=.55)
wear("nacht", "Paint", P, .358, Rough=.30, Deep=.25, Dark=1.5)                      # paint that shines by itself after dark: a ball, a gate, a sign that has to be seen from the sea


def wall(slot, base, mean, span, packed, **more):
    instance(slot, PLEK + "/M_PlekMuur", dict(SpanX=span[0], SpanY=span[1], **more), {"Map": base + "_D", "Bump": base + "_N", "Packed": packed}, {"Tint": tuple(1. / v for v in mean)})
    OWN.append(slot)


wall("metselsteen", SKINS + "/T_BrickBuff", (.30, .30, .30), (233., 225.), PLEK + "/T_PlekMuur_M", Grey=.9, Moss=.12, Day=.05)
wall("pleister", STAD + "/T_StadStuc", (.68, .652, .63), (300., 300.), PLEK + "/T_PlekMuur_M", Grey=.5, Moss=.08, Day=.05, Deep=.6)
wall("blok", PLEK + "/T_PlekBlok", (.19, .15, .102), (420., 420.), PLEK + "/T_PlekBlok_M", Grey=.4, Moss=.22, Day=.05)
wall("steen", PLEK + "/T_PlekSteen", (.38, .246, .138), (520., 520.), PLEK + "/T_PlekSteen_M", Grey=.5, Moss=.25, Day=.05)
wall("leien", PLEK + "/T_PlekLei", (.168, .162, .143), (100., 100.), PLEK + "/T_PlekLei_M", Own=1., Grey=.8, Moss=.10, Day=.05)

ImportKit.run("Rail", own=OWN, clear=("glas",), other={"brugstaal": PLEK + "/MI_Plek_staal", "pannen": SKINS + "/M_RoofClay", "kamer": STAD + "/M_StadKamer"})
