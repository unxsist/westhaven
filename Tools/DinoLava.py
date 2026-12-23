"""The streams of fire on the volcano of Dino-eiland: a black crust that drifts down and tears open, dark along the edges.

Called at the end of DinoArt.py, or alone. Texture coordinates: x across the stream from -1 to 1, y metres along it.
"""
import unreal as u

lib, ed, MP = u.EditorAssetLibrary, u.MaterialEditingLibrary, u.MaterialProperty
WHERE = "/Game/Generated/Dino/Materials"
lib.make_directory(WHERE)
path = WHERE + "/M_DinoLava"
mat = lib.load_asset(path) if lib.does_asset_exist(path) else None
if mat:
    ed.delete_all_material_expressions(mat)
else:
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset("M_DinoLava", WHERE, u.Material, u.MaterialFactoryNew())
mat.set_editor_property("two_sided", True)


def node(kind, **props):
    n = ed.create_material_expression(mat, getattr(u, "MaterialExpression" + kind), -600, 0)
    for k, v in props.items():
        n.set_editor_property(k, v)
    return n


def link(a, b, slot, out=""):
    if not ed.connect_material_expressions(a, out, b, slot):
        raise RuntimeError("M_DinoLava: " + slot)


def code(text, inputs, width, extra=()):
    kinds = {1: u.CustomMaterialOutputType.CMOT_FLOAT1, 2: u.CustomMaterialOutputType.CMOT_FLOAT2, 3: u.CustomMaterialOutputType.CMOT_FLOAT3}
    n = node("Custom", code=text, output_type=kinds[width])
    entries = []
    for name in inputs:
        e = u.CustomInput()
        e.set_editor_property("input_name", name)
        entries.append(e)
    n.set_editor_property("inputs", entries)
    more = []
    for name, size in extra:
        o = u.CustomOutput()
        o.set_editor_property("output_name", name)
        o.set_editor_property("output_type", kinds[size])
        more.append(o)
    n.set_editor_property("additional_outputs", more)
    for name, (source, out) in inputs.items():
        link(source, n, name, out)
    return n


rock = lib.load_asset("/Game/Island/Scenery/aerial_rocks_02_Diffuse")
uv = node("TextureCoordinate", coordinate_index=0)


def look(across, along, speed, shift):
    at = code("return float2(UV.x*%f+%f,UV.y*%f-View.GameTime*%f);" % (across, shift, along, speed), {"UV": (uv, "")}, 2)
    t = node("TextureSample", texture=rock)
    t.set_editor_property("sampler_type", u.MaterialSamplerType.SAMPLERTYPE_COLOR if rock.get_editor_property("srgb") else u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    link(at, t, "UVs")
    return t, "RGB"


night = node("CollectionParameter", collection=lib.load_asset("/Game/Island/MPC_Sky"), parameter_name="Night")
fire = code("""
float n=(A.r*.55+B.r*.45)*1.9-.35;
float side=abs(UV.x);
float open=smoothstep(.56,.20,n+smoothstep(.30,1.,side)*.85);
float core=smoothstep(.42,.05,side+(n-.4)*.9)*open;
float3 hot=lerp(float3(.80,.018,.001),float3(1.,.085,.004),open);
hot=lerp(hot,float3(1.,.24,.018),core*core);
Glow=hot*(.04+open*lerp(1.15,1.7,Night)+core*core*.75)*(.9+.1*sin(View.GameTime*1.3+UV.y*.6));
return lerp(float3(.030,.025,.024),float3(.25,.07,.02),open);""",
            {"A": look(.16, .085, .012, .1), "B": look(.31, .19, .026, .55), "UV": (uv, ""), "Night": (night, "")}, 3, (("Glow", 3),))
ed.connect_material_property(fire, "", MP.MP_BASE_COLOR)
ed.connect_material_property(fire, "Glow", MP.MP_EMISSIVE_COLOR)
rough = node("Constant", r=0.85)
ed.connect_material_property(rough, "", MP.MP_ROUGHNESS)
ed.recompile_material(mat)
if not lib.save_loaded_asset(mat, False):
    raise RuntimeError("M_DinoLava not saved")
u.log("EILAND_DINO_LAVA_READY")
