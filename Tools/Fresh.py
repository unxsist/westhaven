"""For a project that begins with nothing. On the PC where Westhaven is made some pictures were brought in long ago, by scripts that have changed since, and from
a library of another project that is not public. Whoever builds from the public code has neither: this puts in their place what stands in Art.
What is in the project already is never touched. Runs inside the editor, called by GenerateAssets.py between Surfaces.py and Nature.py. Log: FRESH."""
import ast
import re
from pathlib import Path
import unreal as u

HERE = Path(__file__).resolve()
ART = HERE.parents[1] / "Art"
lib, tools, made = u.EditorAssetLibrary, u.AssetToolsHelpers.get_asset_tools(), 0


def bring(file, folder, name, kind="D"):
    """One picture: D colours, N the slope of the surface (green up, as polyhaven.com makes them), ORM shade, roughness and metal."""
    global made
    path = folder + "/" + name
    if lib.does_asset_exist(path) or not file.exists():
        return
    task = u.AssetImportTask()
    for k, v in (("filename", str(file)), ("destination_path", folder), ("destination_name", name), ("automated", True), ("save", False)):
        task.set_editor_property(k, v)
    tools.import_asset_tasks([task])
    item = lib.load_asset(path)
    if not item:
        raise RuntimeError("FRESH_FAILED " + str(file))
    if kind != "D":
        item.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_NORMALMAP if kind == "N" else u.TextureCompressionSettings.TC_MASKS)
        item.set_editor_property("srgb", False)
    if kind == "N":
        item.set_editor_property("flip_green_channel", True)
    lib.save_loaded_asset(item, False)
    made += 1


# The stars of the sky dome.
bring(ART / "Ready" / "Sky" / "Stars.png", "/Game/Island/Scenery", "Stars")
# Grounds, bricks, roofs and wood (LibraryArt.py). Nature.py says under which names it wears the bricks and roofs.
files = ast.literal_eval(re.search(r"^FILES=(\{.*?^\})", HERE.with_name("Nature.py").read_text(encoding="utf8"), re.S | re.M)[1])
skins = {}
for name, row in files.items():
    skins.setdefault(row[0], []).append(name)
for file in sorted((ART / "Library").glob("*_D.jpg")):
    name = file.stem[:-2]
    for kind in ("D", "N", "ORM"):
        source = file.with_name("%s_%s.jpg" % (name, kind))
        if name in skins:
            for skin in skins[name]:
                bring(source, "/Game/Island/Skins", "T_%s_%s" % (skin, kind), kind)
        else:
            bring(source, "/Game/Generated/Textures/World/" + name, "T_%s_%s" % (name, kind), kind)
u.log("FRESH %d pictures" % made)
