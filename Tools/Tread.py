"""The mark a sliding tyre leaves (M_Tread, IslandMotion.cpp TrackTyres). A flat strip that only darkens what lies under it, so
it is right on asphalt, bricks, grass, sand and snow, by day and by night. Two numbers belong to each strip itself:
0 how strong it is, 1 how long it is in metres (it overlaps its neighbours by 7 cm at both ends, where the two fade into each other)."""
import unreal as u

ed, lib, MP = u.MaterialEditingLibrary, u.EditorAssetLibrary, u.MaterialProperty
PATH = "/Game/Island/M_Tread"

if lib.does_asset_exist(PATH):
    mat = lib.load_asset(PATH)
    ed.delete_all_material_expressions(mat)
else:
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset("M_Tread", "/Game/Island", u.Material, u.MaterialFactoryNew())
mat.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property("two_sided", True)


def node(kind, y, **values):
    item = ed.create_material_expression(mat, getattr(u, "MaterialExpression" + kind), -600, y)
    for key, value in values.items():
        item.set_editor_property(key, value)
    return item


def wire(a, b, pin):
    if not ed.connect_material_expressions(a, "", b, pin):
        raise RuntimeError("M_Tread: " + pin)


inputs = {
    "Q": node("TextureCoordinate", 0),
    "W": node("WorldPosition", 120),
    "Power": node("ScalarParameter", 240, parameter_name="Power", default_value=0., use_custom_primitive_data=True, primitive_data_index=0),
    "Length": node("ScalarParameter", 360, parameter_name="Length", default_value=.5, use_custom_primitive_data=True, primitive_data_index=1),
}
mark = node("Custom", 500, output_type=u.CustomMaterialOutputType.CMOT_FLOAT1, code="""
float side=abs(Q.y-.5)*2., metres=Q.x*Length;
float across=smoothstep(1.,.62,side)*(.80+.20*smoothstep(.25,.6,side));
float tread=1.-.16*smoothstep(.55,.95,abs(sin(side*9.4)));
float along=saturate(metres/.14)*saturate((Length-metres)/.14);
float2 g=W.xy*.021; float worn=.86+.14*sin(g.x*3.1+1.9*sin(g.y*2.3))*sin(g.y*3.7+1.3*sin(g.x*1.9));
return Power*across*tread*along*worn;""")
entries = []
for name in inputs:
    entry = u.CustomInput()
    entry.set_editor_property("input_name", name)
    entries.append(entry)
mark.set_editor_property("inputs", entries)
for name, item in inputs.items():
    wire(item, mark, name)
if not ed.connect_material_property(mark, "", MP.MP_OPACITY):
    raise RuntimeError("M_Tread opacity")
if not ed.connect_material_property(node("Constant3Vector", 700, constant=u.LinearColor(.006, .0055, .005, 1)), "", MP.MP_EMISSIVE_COLOR):
    raise RuntimeError("M_Tread colour")
ed.recompile_material(mat)
if not lib.save_loaded_asset(mat, False):
    raise RuntimeError(PATH)
u.log("TREAD_READY")
