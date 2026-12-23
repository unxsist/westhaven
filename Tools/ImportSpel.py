"""Import the meadow opposite the fair (Art/Spel, made by Tools/spel/build.py) into /Game/Spel. See ImportKit.py."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import ImportKit
ImportKit.run("Spel", other={"water": "/Game/House/MI_House_Water"})

# The go-kart takes the colour that is chosen: its picture with a mask (Tools/spel/kart.py) in the lacquer of the other cars (M_ModPaintMap).
import hashlib
import unreal as u
lib, ed = u.EditorAssetLibrary, u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
file = Path(__file__).resolve().parents[1] / "Art" / "Spel" / "T_SpelKartLak.png"
mark = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())) / "Spel" / "ImportKart.txt"
want = hashlib.sha1(file.read_bytes() + b"2").hexdigest() if file.exists() else ""
if want and not (mark.exists() and mark.read_text() == want):
    task = u.AssetImportTask()
    for k, v in dict(filename=str(file), destination_path="/Game/Spel", destination_name="T_SpelKartLak", automated=True, replace_existing=True, save=True).items():
        task.set_editor_property(k, v)
    tools.import_asset_tasks([task])
    lak = lib.load_asset("/Game/Spel/T_SpelKartLak")
    lak.set_editor_property("srgb", True); lak.set_editor_property("never_stream", True); lib.save_loaded_asset(lak, False)

    def coat(name, parent, picture, mask):
        path = "/Game/Spel/" + name
        item = lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(name, "/Game/Spel", u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
        ed.set_material_instance_parent(item, lib.load_asset("/Game/Island/Mods/" + parent))
        green = u.LinearColor(.016, .76, .045, 1.)
        ed.set_material_instance_vector_parameter_value(item, "Tint", green); ed.set_material_instance_vector_parameter_value(item, "From", green)
        ed.set_material_instance_texture_parameter_value(item, "Map", picture); ed.set_material_instance_scalar_parameter_value(item, "Mask", mask)
        ed.update_material_instance(item); lib.save_loaded_asset(item, False)
        return item
    # The spoiler takes the colour all over. It wears the same master as the body: by that TakesPaint knows it (IslandWorld.cpp).
    worn = {"body_msh": coat("MI_SpelKartLak", "M_ModPaintMap", lak, 1.), "spoiler": coat("MI_SpelKartVleugel", "M_ModPaintMap", u.load_asset("/Engine/EngineResources/WhiteSquareTexture"), 0.)}
    done = 0
    for name in ("SM_Kart", "SM_Kart_Low"):
        path = "/Game/Island/Mods/Kart/" + name
        model = lib.load_asset(path) if lib.does_asset_exist(path) else None
        if not model:
            u.log_error("SPEL_FAILED %s is not there" % name); continue
        for index, entry in enumerate(model.get_editor_property("static_materials")):
            item = next((v for k, v in worn.items() if k in str(entry.material_slot_name).lower()), None)
            if item:
                model.set_material(index, item); done += 1
            u.log("SPEL_KART %s slot %d %s" % (name, index, entry.material_slot_name))
        lib.save_loaded_asset(model, False)
    if done >= 4:
        mark.write_text(want); u.log("SPEL_KART_READY %d" % done)
    else:
        u.log_error("SPEL_FAILED only %d slots of the kart took the lacquer" % done)
