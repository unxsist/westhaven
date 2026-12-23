"""Import the rides of round six (Art/Wagens, made by Tools/wagens/build.py) into /Game/Wagens. See ImportKit.py.
They wear the ship's materials and one of their own: cloth that flutters by itself (flags, a towel, a carpet, sails)."""
import sys
from pathlib import Path
import unreal as u
sys.path.insert(0, str(Path(__file__).resolve().parent))
import ImportKit

DEST, RECIPE = "/Game/Wagens", "2"
lib, ed, MP = u.EditorAssetLibrary, u.MaterialEditingLibrary, u.MaterialProperty
lib.make_directory(DEST)
mark = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())) / "Wagens" / "recipe.txt"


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


def turned(mat, a, there, y):
    """A direction from the world into the piece itself, or back."""
    S, T = u.MaterialVectorCoordTransformSource, u.MaterialVectorCoordTransform
    pick = lambda E, names: next(getattr(E, n) for n in names if hasattr(E, n))  # noqa: E731
    e = node(mat, "Transform", y, transform_source_type=pick(S, ("TRANSFORMSOURCE_WORLD",) if there else ("TRANSFORMSOURCE_LOCAL",)),
             transform_type=pick(T, ("TRANSFORM_LOCAL",) if there else ("TRANSFORM_WORLD",)))
    wire(a, e, "")
    return e


# The waves run over the cloth by its own measures (U, metres), never by its place in the world: it may drive as fast as it likes.
WAVE = """float free=1.-C; float a=U.x*5.1+U.y*3.7-T*4.6-Run;
float w=sin(a)+.45*sin(a*1.83+U.y*2.6+1.3);"""


def cloth(mat):
    c, uv, t = node(mat, "VertexColor"), node(mat, "TextureCoordinate", 150), node(mat, "Time", 300)
    size = node(mat, "ScalarParameter", 400, parameter_name="Size", default_value=6., use_custom_primitive_data=True, primitive_data_index=8)
    run = node(mat, "ScalarParameter", 500, parameter_name="Run", default_value=0., use_custom_primitive_data=True, primitive_data_index=9)
    n = turned(mat, node(mat, "VertexNormalWS", 600), True, 650)
    inputs = {"C": (c, "A"), "U": uv, "T": t, "Run": run}
    # Both faces of a carpet go the same way: which way is up is asked of the piece, not of the face.
    push = code(mat, WAVE + "float3 k=N*(dot(N,float3(.31,.53,.79))<0.?-1.:1.); return k*w*free*Size*.7;", dict(inputs, N=n, Size=size), 3, 700)
    out(turned(mat, push, False, 800), MP.MP_WORLD_POSITION_OFFSET)
    out(code(mat, WAVE + "float2 q=frac(U*float2(170.,150.)); return pow(max(Col,0.),2.2)*(1.+.16*w*free)*lerp(.94,1.03,step(.5,q.x)*step(.5,q.y));", dict(inputs, Col=(c, "")), 3, 900), MP.MP_BASE_COLOR)
    out(node(mat, "Constant", 1000, r=.84), MP.MP_ROUGHNESS)
    out(node(mat, "Constant", 1050, r=.25), MP.MP_SPECULAR)


# A lamp that listens: the same numbers as the bodies of the other cars (SIGNALS in ImportMods.py, IslandShine.cpp). What it is stands in the alpha.
LAMP = """float a=C; float k=a<.2?.7+15.*Head:a<.4?.35+3.2*Tail+13.*Brake:a<.6?.3+13.*Left:.3+13.*Right;
return pow(max(Col,0.),2.2)*k;"""


def signal(mat):
    c = node(mat, "VertexColor")
    ask = lambda name, i: node(mat, "ScalarParameter", 200 + 90 * i, parameter_name=name, default_value=0., use_custom_primitive_data=True, primitive_data_index=i)  # noqa: E731
    out(code(mat, LAMP, {"C": (c, "A"), "Col": (c, ""), "Head": ask("Head", 0), "Brake": ask("Brake", 1), "Tail": ask("Tail", 2), "Left": ask("Left", 4), "Right": ask("Right", 5)}, 3, 700), MP.MP_EMISSIVE_COLOR)
    out(code(mat, "return pow(max(Col,0.),2.2)*.55;", {"Col": (c, "")}, 3, 800), MP.MP_BASE_COLOR)
    out(node(mat, "Constant", 900, r=.12), MP.MP_ROUGHNESS)


fresh = mark.exists() and mark.read_text() == RECIPE
for name, make in (("cloth", cloth), ("signal", signal)):
    path = DEST + "/MI_" + name
    if fresh and lib.does_asset_exist(path):
        continue
    if lib.does_asset_exist(path):
        mat = lib.load_asset(path)
        ed.delete_all_material_expressions(mat)
    else:
        mat = u.AssetToolsHelpers.get_asset_tools().create_asset("MI_" + name, DEST, u.Material, u.MaterialFactoryNew())
    for key, value in dict(two_sided=name == "cloth", used_with_nanite=True, used_with_instanced_static_meshes=True, **({"max_world_position_offset_displacement": 30.} if name == "cloth" else {})).items():
        mat.set_editor_property(key, value)
    make(mat)
    ed.recompile_material(mat)
    if not lib.save_loaded_asset(mat, False):
        raise RuntimeError(path)
    u.log("WAGENS_MATERIAL " + name)
    mark.parent.mkdir(parents=True, exist_ok=True)
    mark.write_text(RECIPE)
ImportKit.run("Wagens", own=("cloth", "signal"))
