"""The sheet with the faces of the players (Art/Ready/Dashboard/T_WesthavenKoppen.png, made by Tools/spelers/koppen.py) into /Game/Island/Scenery.
the build script <workshop> imp Spelers.py"""
from pathlib import Path
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
task = u.AssetImportTask()
for k, v in dict(filename=str(root / "Art/Ready/Dashboard/T_WesthavenKoppen.png"), destination_path="/Game/Island/Scenery", destination_name="T_WesthavenKoppen", automated=True, replace_existing=True, save=False).items():
    task.set_editor_property(k, v)
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
tex = u.load_asset("/Game/Island/Scenery/T_WesthavenKoppen")
for k, v in dict(srgb=True, compression_settings=u.TextureCompressionSettings.TC_BC7, compression_no_alpha=False, lod_group=u.TextureGroup.TEXTUREGROUP_UI, mip_gen_settings=u.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,
                 address_x=u.TextureAddress.TA_CLAMP, address_y=u.TextureAddress.TA_CLAMP, never_stream=True).items():
    tex.set_editor_property(k, v)
u.EditorAssetLibrary.save_loaded_asset(tex, False)
u.log("KOPPEN %d x %d" % (tex.blueprint_get_size_x(), tex.blueprint_get_size_y()))
