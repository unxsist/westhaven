"""New paint for the signs of the library (Art/Library/Signs/<name of the texture>.jpg over /Game/Generated/Textures/Kit/<same name>).
The library came from a game about trains with old advertisements for beer and tobacco in it. Here they sell tea, seeds and milk.
Only the picture changes: size, colour space and compression of the texture stay as they were. A picture that is in already is left alone."""
import hashlib
from pathlib import Path
import unreal as ue

SIGNS=Path(__file__).resolve().parent.parent/"Art"/"Library"/"Signs"; KIT="/Game/Generated/Textures/Kit/"; TAG="WesthavenSign"
KEEP=("srgb","compression_settings","lod_group","mip_gen_settings","address_x","address_y","filter","virtual_texture_streaming","never_stream","max_texture_size","lod_bias","flip_green_channel")
library=ue.EditorAssetLibrary; new=0
command=lambda c: ue.SystemLibrary.execute_console_command(None,c)
command("Editor.AsyncTextureCompilation 0")          # a texture that is still being made says it is 32 by 32, and then the check of the size below checks nothing
for picture in sorted(SIGNS.glob("*.jpg")):
    path=KIT+picture.stem; stamp=hashlib.md5(picture.read_bytes()).hexdigest()
    if not library.does_asset_exist(path): continue
    texture=library.load_asset(path)
    if library.get_metadata_tag(texture,TAG)==stamp: continue
    was={k:texture.get_editor_property(k) for k in KEEP}; size=(texture.blueprint_get_size_x(),texture.blueprint_get_size_y())
    task=ue.AssetImportTask(); task.filename=str(picture); task.destination_path=KIT[:-1]; task.destination_name=picture.stem
    task.automated=True; task.replace_existing=True; task.replace_existing_settings=False; task.save=False
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture=library.load_asset(path)
    for k,v in was.items():
        if texture.get_editor_property(k)!=v: texture.set_editor_property(k,v)
    now=(texture.blueprint_get_size_x(),texture.blueprint_get_size_y())
    if now!=size: raise RuntimeError("SIGNS_FAILED %s: %s became %s"%(picture.stem,size,now))
    library.set_metadata_tag(texture,TAG,stamp)
    if not library.save_loaded_asset(texture,False): raise RuntimeError("SIGNS_FAILED "+picture.stem)
    new+=1
command("Editor.AsyncTextureCompilation 1")
ue.log("SIGNS_READY %d new"%new)
