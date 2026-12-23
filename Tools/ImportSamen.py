"""Import the models of playing together (Art/Samen, made by Tools/samen/schat.py) into /Game/Samen. They wear no materials of their own:
the name of each slot says what it gets in the game (IslandSamenSchatShow.cpp, Bring).
Log lines: SAMEN_MESH, SAMEN_READY; anything wrong says SAMEN_FAILED."""
from pathlib import Path
import unreal as u

root = Path(__file__).resolve().parents[1] / "Art" / "Samen"
lib = u.EditorAssetLibrary
lib.make_directory("/Game/Samen")
bad = 0
for file in sorted(root.glob("SM_*.fbx")):
    opts = u.FbxImportUI()
    for k, v in dict(import_mesh=True, import_as_skeletal=False, import_materials=False, import_textures=False,
                     automated_import_should_detect_type=False, mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH).items():
        opts.set_editor_property(k, v)
    data = opts.get_editor_property("static_mesh_import_data")
    for k, v in dict(combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False, import_uniform_scale=1.,
                     normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():
        data.set_editor_property(k, v)
    path = "/Game/Samen/" + file.stem
    if lib.does_asset_exist(path):
        lib.delete_asset(path)
    task = u.AssetImportTask()
    for k, v in dict(filename=str(file), destination_path="/Game/Samen", automated=True, replace_existing=True, save=True, options=opts).items():
        task.set_editor_property(k, v)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    mesh = lib.load_asset(path)
    if not mesh:
        u.log_error("SAMEN_FAILED no mesh from " + file.name)
        bad += 1
        continue
    b = mesh.get_bounding_box()
    slots = [str(m.get_editor_property("material_slot_name")) for m in mesh.get_editor_property("static_materials")]
    lib.save_loaded_asset(mesh, False)
    u.log("SAMEN_MESH %s %.0f..%.0f %.0f..%.0f %.0f..%.0f %s" % (file.stem, b.min.x, b.max.x, b.min.y, b.max.y, b.min.z, b.max.z, " ".join(slots)))
u.log("SAMEN_READY" if not bad else "SAMEN_FAILED")
