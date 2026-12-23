"""What the rides of round six cost in memory: loads every mesh of /Game/Wagens and lets the engine say its size (obj list). the build script wagens imp MeetWagens.py, then
Select-String 'SM_Wagens' in Import-MeetWagens.log. Changes nothing."""
import unreal as u
lib = u.EditorAssetLibrary
many = 0
for path in lib.list_assets("/Game/Wagens", recursive=True):
    a = lib.load_asset(path)
    if isinstance(a, u.StaticMesh):
        many += 1
        u.log("WAGENS_MESH %s tris %d verts %d nanite %s lods %d" % (a.get_name(), a.get_num_triangles(0), u.EditorStaticMeshLibrary.get_number_verts(a, 0),
              a.get_editor_property("nanite_settings").get_editor_property("enabled"), a.get_num_lods()))
# A commandlet has no subsystems of the editor and perhaps no world: the engine itself answers as well.
u.SystemLibrary.execute_console_command(None, "obj list class=StaticMesh -alphasort")
u.log("WAGENS_MEASURED %d" % many)
