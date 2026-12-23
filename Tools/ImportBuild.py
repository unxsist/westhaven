"""Import the things of the toy box (Art/Build, made by Tools/build/build.py) into /Game/Build. See ImportKit.py."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import ImportKit
ImportKit.run("Build")

# The see-through example: the shape in one clear colour, brighter at its edges. `Tint` says whether it fits.
import unreal as u
lib, ed, MP = u.EditorAssetLibrary, u.MaterialEditingLibrary, u.MaterialProperty
if not lib.does_asset_exist("/Game/Build/M_BuildGhost"):
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset("M_BuildGhost", "/Game/Build", u.Material, u.MaterialFactoryNew())
    mat.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("translucency_lighting_mode", u.TranslucencyLightingMode.TLM_SURFACE)
    made = [0]

    def node(kind, **props):
        n = ed.create_material_expression(mat, getattr(u, "MaterialExpression" + kind), -700 + 180 * (made[0] % 4), 160 * (made[0] // 4))
        made[0] += 1
        for k, v in props.items():
            n.set_editor_property(k, v)
        return n

    def two(kind, a, b):
        n = node(kind)
        ed.connect_material_expressions(a, "", n, "A")
        ed.connect_material_expressions(b, "", n, "B")
        return n
    tint = node("VectorParameter", parameter_name="Tint", default_value=u.LinearColor(.25, .75, 1., 1.))
    glow = node("ScalarParameter", parameter_name="Glow", default_value=.5)
    clear = node("ScalarParameter", parameter_name="Clear", default_value=.42)
    rim = node("Fresnel", exponent=2.2, base_reflect_fraction=.12)
    ed.connect_material_property(tint, "", MP.MP_BASE_COLOR)
    ed.connect_material_property(two("Multiply", two("Multiply", tint, glow), two("Add", rim, node("Constant", r=.35))), "", MP.MP_EMISSIVE_COLOR)
    ed.connect_material_property(two("Add", clear, two("Multiply", rim, node("Constant", r=.45))), "", MP.MP_OPACITY)
    ed.connect_material_property(node("Constant", r=.45), "", MP.MP_ROUGHNESS)
    ed.recompile_material(mat)
    if not lib.save_loaded_asset(mat, False):
        raise RuntimeError("BUILD_FAILED M_BuildGhost")
    u.log("BUILD_GHOST ready")
