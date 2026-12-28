"""The one picture that the wheel adds: the magic pencil as a sticker like the others. Art/Pen/Textures/T_Pen_Potlood.png (256 x 256; drawn by the image
tool of the Codex subscription and cut loose by Tools/CutPotlood.py) -> /Game/Pen/T_Pen_Potlood, which is always cooked. Without it the old drawn pencil stands there.
  UnrealEditor-Cmd.exe Eiland.uproject -run=pythonscript -script=<...>/Tools/ImportWiel.py -nullrhi -unattended -nop4 -nosplash -stdout"""
from pathlib import Path
import unreal as u

file = Path(__file__).resolve().parents[1] / "Art/Pen/Textures/T_Pen_Potlood.png"
if not file.exists():
    raise SystemExit("WIEL_FAILED no picture")
task = u.AssetImportTask()
for k, v in dict(filename=str(file), destination_path="/Game/Pen", automated=True, replace_existing=True, save=False).items():
    task.set_editor_property(k, v)
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
item = u.EditorAssetLibrary.load_asset("/Game/Pen/T_Pen_Potlood")
for k, v in dict(compression_settings=u.TextureCompressionSettings.TC_BC7, lod_group=u.TextureGroup.TEXTUREGROUP_UI, never_stream=True).items():
    item.set_editor_property(k, v)
u.EditorAssetLibrary.save_loaded_asset(item, False)
u.log("WIEL_READY T_Pen_Potlood %dx%d" % (item.blueprint_get_size_x(), item.blueprint_get_size_y()))
