"""Import our own additions to the rides and the garage hall (Art/Ride, made by Tools/ritten/build.py) into /Game/Ride. See ImportKit.py.
The hall has three materials that the ship does not have: light that is always on, a floor like a mirror, and thin window panes."""
import sys
from pathlib import Path
import unreal as u
sys.path.insert(0, str(Path(__file__).resolve().parent))
import ImportKit

DEST, RECIPE = "/Game/Ride", "3"
lib, ed, MP = u.EditorAssetLibrary, u.MaterialEditingLibrary, u.MaterialProperty
SKY = lib.load_asset("/Game/Island/MPC_Sky")
lib.make_directory(DEST)
mark = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())) / "Ride" / "recipe.txt"


def node(mat, kind, y=0, **props):
    item = ed.create_material_expression(mat, getattr(u, "MaterialExpression" + kind), -520, y)
    for key, value in props.items():
        item.set_editor_property(key, value)
    return item


def wire(a, b, slot, pin=""):
    if not ed.connect_material_expressions(a, pin, b, slot):
        raise RuntimeError("input " + slot)


def out(a, prop, pin=""):
    if not ed.connect_material_property(a, pin, prop):
        raise RuntimeError("property " + str(prop))


def code(mat, text, inputs, width=3, y=0):
    kinds = {1: u.CustomMaterialOutputType.CMOT_FLOAT1, 3: u.CustomMaterialOutputType.CMOT_FLOAT3}
    item = node(mat, "Custom", y, code=text, output_type=kinds[width])
    entries = []
    for name in inputs:
        entry = u.CustomInput()
        entry.set_editor_property("input_name", name)
        entries.append(entry)
    item.set_editor_property("inputs", entries)
    for name, value in inputs.items():
        a, pin = value if isinstance(value, tuple) else (value, "")
        wire(a, item, name, pin)
    return item


def night(mat, y=0):
    return node(mat, "CollectionParameter", y, collection=SKY, parameter_name="Night")


def strip(mat):
    """A tube of light: white in the middle of the day, softer when the eye has opened up for the dark."""
    c = node(mat, "VertexColor")
    out(c, MP.MP_BASE_COLOR)
    out(code(mat, "return C*C*lerp(11.,3.2,Night);", {"C": c, "Night": night(mat, 300)}), MP.MP_EMISSIVE_COLOR)


def floor(mat):
    """Poured floor under a thick varnish: a little cloudy in the depth, fine flakes, tiles of four metres."""
    c, uv = node(mat, "VertexColor"), node(mat, "TextureCoordinate", 200)
    P = node(mat, "WorldPosition", 400)
    names = {"C": c, "P": P, "U": uv, "D": node(mat, "PixelDepth", 600)}
    out(code(mat, """float2 q=P.xy*.011; float n=sin(q.x*1.3+1.7*sin(q.y*.9))*sin(q.y*1.7+1.3*sin(q.x*1.1))*.5+.5;
float2 f=abs(frac(U)-.5); float seam=smoothstep(.4965,.4985,max(f.x,f.y));
float3 k=floor(P*.9); float h=frac(sin(dot(k,float3(12.9898,78.233,37.719)))*43758.5453);
return C*(.86+.26*n)*(1.-.55*seam)+smoothstep(.985,1.,h)*.10*saturate(1.-D/2600.);""", names), MP.MP_BASE_COLOR)
    out(code(mat, """float2 q=P.xy*.006; float n=sin(q.x*2.1+2.*sin(q.y*1.3))*sin(q.y*2.7+1.7*sin(q.x*1.9))*.5+.5;
float2 f=abs(frac(U)-.5); float seam=smoothstep(.4965,.4985,max(f.x,f.y)); return lerp(.055+.05*n,.5,seam);""", {"P": P, "U": uv}, 1, 900), MP.MP_ROUGHNESS)
    out(node(mat, "Constant", 1100, r=.75), MP.MP_SPECULAR)


def pane(mat):
    c = node(mat, "Constant3Vector", 0, constant=u.LinearColor(.02, .03, .035, 1))
    out(c, MP.MP_BASE_COLOR)
    out(node(mat, "Constant", 200, r=.04), MP.MP_ROUGHNESS)
    out(node(mat, "Constant", 300, r=1.), MP.MP_SPECULAR)
    out(code(mat, "return lerp(.05,.55,saturate(F));", {"F": node(mat, "Fresnel", 500, exponent=4.0, base_reflect_fraction=.0)}, 1, 400), MP.MP_OPACITY)


def haze(mat):
    """A propeller at speed: a thin grey veil with a brighter rim, and two soft shadows of blades that creep round."""
    P = node(mat, "TransformPosition", 0)
    P.set_editor_property("transform_source_type", u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD)
    P.set_editor_property("transform_type", u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
    wire(node(mat, "WorldPosition", 100), P, "")
    out(node(mat, "Constant3Vector", 200, constant=u.LinearColor(.16, .17, .18, 1)), MP.MP_BASE_COLOR)
    out(node(mat, "Constant", 300, r=.6), MP.MP_ROUGHNESS)
    out(code(mat, """float r=length(P.yz)*.01,a=atan2(P.z,P.y); float b=pow(saturate(.5+.5*cos(a*2.+T*2.6)),6.)+pow(saturate(.5+.5*cos(a*2.+T*2.6+2.1)),6.);
return smoothstep(1.,.96,r)*smoothstep(.05,.2,r)*(.10+.12*smoothstep(.86,.97,r)+.13*b);""", {"P": P, "T": node(mat, "Time", 500)}, 1, 400), MP.MP_OPACITY)


def spin(mat):
    """A rim at speed: rings of dull silver, as thick as the ride says (its own number 0, IslandPerks.cpp)."""
    P = node(mat, "TransformPosition", 0)
    P.set_editor_property("transform_source_type", u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD)
    P.set_editor_property("transform_type", u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
    wire(node(mat, "WorldPosition", 100), P, "")
    out(code(mat, "float r=length(P.xz)*.01; float b=.5+.5*sin(r*24.+1.5*sin(r*9.)); return float3(.30,.31,.33)*(.55+.6*b+.9*smoothstep(.86,.95,r));", {"P": P}, 3, 300), MP.MP_BASE_COLOR)
    out(node(mat, "Constant", 350, r=.36), MP.MP_ROUGHNESS)
    out(node(mat, "Constant", 380, r=.35), MP.MP_METALLIC)
    fast = node(mat, "ScalarParameter", 500, parameter_name="Fast", default_value=0., use_custom_primitive_data=True, primitive_data_index=0)
    out(code(mat, "float r=length(P.xz)*.01; return A*smoothstep(1.,.965,r)*smoothstep(.10,.24,r)*lerp(.80,.94,smoothstep(.5,.9,r));", {"P": P, "A": fast}, 1, 400), MP.MP_OPACITY)


try:
    LIT = u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING
except AttributeError:
    LIT = u.TranslucencyLightingMode.TLM_SURFACE
fresh = mark.exists() and mark.read_text() == RECIPE
for name, build, props in (("strip", strip, {}), ("floor", floor, {}), ("pane", pane, dict(blend_mode=u.BlendMode.BLEND_TRANSLUCENT, translucency_lighting_mode=LIT, two_sided=True)),
                           ("haze", haze, dict(blend_mode=u.BlendMode.BLEND_TRANSLUCENT, translucency_lighting_mode=LIT, two_sided=True)),
                           ("spin", spin, dict(blend_mode=u.BlendMode.BLEND_TRANSLUCENT, translucency_lighting_mode=LIT, two_sided=True))):
    path = DEST + "/MI_" + name
    if lib.does_asset_exist(path):
        if fresh:
            continue
        mat = lib.load_asset(path)
        ed.delete_all_material_expressions(mat)
    else:
        mat = u.AssetToolsHelpers.get_asset_tools().create_asset("MI_" + name, DEST, u.Material, u.MaterialFactoryNew())
    for key, value in props.items():
        mat.set_editor_property(key, value)
    if name not in ("pane", "haze", "spin"):
        mat.set_editor_property("used_with_nanite", True)
        mat.set_editor_property("used_with_instanced_static_meshes", True)
    build(mat)
    ed.recompile_material(mat)
    if not lib.save_loaded_asset(mat, False):
        raise RuntimeError(path)
    u.log("RIDE_MATERIAL " + name)
mark.parent.mkdir(parents=True, exist_ok=True)
mark.write_text(RECIPE)
ImportKit.run("Ride", own=("strip", "floor", "pane", "haze", "spin"), clear=("pane", "haze", "spin"))
