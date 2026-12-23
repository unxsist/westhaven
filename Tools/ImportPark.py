"""Import the fair (Art/Park) into /Game/Park. See ImportKit.py. Its pictures (Art/Park/T_ParkPictures.jpg, made by
Tools/park/pictures.py) get a material of their own first: plain paint with a picture on it."""
import hashlib
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import unreal as u
import ImportKit

lib, ed = u.EditorAssetLibrary, u.MaterialEditingLibrary
FILE = Path(__file__).resolve().parents[1] / "Art" / "Park" / "T_ParkPictures.jpg"
TEXTURE, POSTER = "/Game/Park/T_ParkPictures", "/Game/Park/M_ParkPicture"


def poster():
    mark = hashlib.sha1(FILE.read_bytes()).hexdigest()
    image = lib.load_asset(TEXTURE) if lib.does_asset_exist(TEXTURE) else None
    if not image or lib.get_metadata_tag(image, "Mark") != mark:
        task = u.AssetImportTask()
        for k, v in dict(filename=str(FILE), destination_path="/Game/Park", destination_name="T_ParkPictures", automated=True, replace_existing=True, save=False).items():
            task.set_editor_property(k, v)
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        image = lib.load_asset(TEXTURE)
        if not image:
            raise RuntimeError("PARK_FAILED the pictures did not import")
        image.set_editor_property("srgb", True)
        image.set_editor_property("virtual_texture_streaming", False)
        lib.set_metadata_tag(image, "Mark", mark)
        lib.save_loaded_asset(image, False)
    if lib.does_asset_exist(POSTER):
        return
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset("M_ParkPicture", "/Game/Park", u.Material, u.MaterialFactoryNew())
    pic = ed.create_material_expression(mat, u.MaterialExpressionTextureSample, -500, 0)
    pic.set_editor_property("texture", image)
    pic.set_editor_property("sampler_type", u.MaterialSamplerType.SAMPLERTYPE_COLOR)
    ed.connect_material_property(pic, "RGB", u.MaterialProperty.MP_BASE_COLOR)
    faint = ed.create_material_expression(mat, u.MaterialExpressionMultiply, -250, 200)       # by night the bulbs round it light it
    faint.set_editor_property("const_b", .10)
    ed.connect_material_expressions(pic, "RGB", faint, "A")
    ed.connect_material_property(faint, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    for value, y, slot in ((.42, 350, u.MaterialProperty.MP_ROUGHNESS), (.4, 430, u.MaterialProperty.MP_SPECULAR)):
        c = ed.create_material_expression(mat, u.MaterialExpressionConstant, -250, y)
        c.set_editor_property("r", value)
        ed.connect_material_property(c, "", slot)
    mat.set_editor_property("used_with_nanite", True)
    mat.set_editor_property("used_with_instanced_static_meshes", True)
    ed.recompile_material(mat)
    lib.save_loaded_asset(mat, False)
    u.log("PARK_POSTER ready")


poster()
ImportKit.run("Park", other={"water": "/Game/House/MI_House_Water", "poster": POSTER})        # the pool of his own garden
